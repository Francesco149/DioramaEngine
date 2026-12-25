/* rh_scrub.c — keep system-DLL stack garbage out of retail state.
 *
 * Retail may read uninitialized stack (OpenSummoners measured it: a palette builder copied
 * stack bytes a DirectDraw call had left there into the heap — different every run). SYSTEM
 * STACK: every external call retail makes on the MAIN thread through its IAT runs on a separate
 * stack [STACK_FLOOR, SYS_TOP) inside the same TEB stack bounds: the thunk copies 16 argument
 * dwords there, calls the target with its return address = post, and post restores retail's
 * ESP + the callee's own pop count (stdcall/cdecl alike) and returns to retail. DLL code never
 * touches the retail stack. Callbacks into retail during an external call (WndProc from
 * DispatchMessage) run on the system stack; their nested external calls go direct.
 * Calls made while ESP is outside [SYS_TOP, RETAIL_HI) (already the system stack, or the sound
 * fiber's own stack) go direct; calls from the hook stack (retail code a port function called)
 * switch like calls from retail's stack. Direct3D 9 COM calls switch to this stack in their rh_d3dpx.c proxy thunks
 * (below D3D_TOP; the per-Present scrub then clears below retail's saved ESP). --scrub-kb 0
 * disables the IAT part. (OpenSummoners origin.)
 *
 *   thunk:  if (tid != main || esp < SYS_TOP || esp >= RETAIL_HI) jmp target
 *           save ret/esp; copy [esp+4..+68) → SYS_TOP-64; push post; esp = sys; jmp target
 *   post:   ecx = esp - esp_at_call (4 + callee pops); esp = retail_esp + ecx; jmp saved ret */
#include "rhost.h"
#ifndef DE_GAME_YSF
#include "gactor.h"
#endif

static volatile uint32_t g_jmp, g_main_tid;
static uint8_t *g_code, *g_post;
static long g_nthunks;
#define CODE_LO 0x5f010000u

static uint8_t *emit32(uint8_t *p, uint32_t v) { *(uint32_t *)p = v; return p + 4; }

/* zero the dead stack downward from hi, page by page, until two consecutive pages are already
 * clean (the stack starts all-zero and every scrub restores that, so garbage is one contiguous
 * run below the call site — adaptive depth: shallow calls cost ~1 page check) */
#define STACK_FLOOR 0x58010000u
static uint64_t g_scrubbed_pages;
static void __attribute__((noinline, used)) scrub_pages(uint32_t hi, uint32_t floor)
{
    hi &= ~3u;
    int clean = 0;
    while (hi > floor && clean < 2) {
        uint32_t lo = (hi - 1) & ~0xfffu;
        if (lo < floor) lo = floor;
        volatile uint32_t *p = (volatile uint32_t *)(uintptr_t)lo, *e = (volatile uint32_t *)(uintptr_t)hi;
        int dirty = 0;
        uint32_t fill = O.stack_fill;   /* experiment (--stack-fill): a page of 0s or fill words counts as clean */
        for (volatile uint32_t *q = p; q < e; q++) if (*q && *q != fill) { dirty = 1; break; }
        if (dirty) {
            if (!fill) memset((void *)(uintptr_t)lo, 0, hi - lo);
            else for (volatile uint32_t *q = p; q < e; q++) *q = fill;
            clean = 0; g_scrubbed_pages++;
        }
        else clean++;
        hi = lo;
    }
}
static volatile uint32_t g_save_esp;
#define SYS_TOP   0x58700000u
_Static_assert(SYS_TOP < 0x58800000u, "system stack below the retail stack");       /* system stack [STACK_FLOOR, SYS_TOP); guard gap below RETAIL_LO */
#define RETAIL_LO 0x58800000u       /* retail's own stack [RETAIL_LO, 0x59000000) */
#define RETAIL_HI 0x59000000u       /* [SYS_TOP, RETAIL_LO): the hook stack (rh_hooks.c) */
static volatile uint32_t g_depth, g_ret[64], g_resp[64], g_scall[64];

static void build_post(void)
{
    uint8_t *p = g_post = g_code;
    /* mov ecx,[g_depth]; dec ecx; mov [g_depth],ecx */
    *p++ = 0x8B; *p++ = 0x0D; p = emit32(p, (uint32_t)(uintptr_t)&g_depth);
    *p++ = 0x49;
    *p++ = 0x89; *p++ = 0x0D; p = emit32(p, (uint32_t)(uintptr_t)&g_depth);
    /* push eax (on the sys stack, below anything live) */
    *p++ = 0x50;
    /* mov eax, esp; add eax, 4  → esp as it was on return */
    *p++ = 0x89; *p++ = 0xE0;
    *p++ = 0x83; *p++ = 0xC0; *p++ = 0x04;
    /* sub eax, [g_scall + ecx*4] → 4 + callee pops */
    *p++ = 0x2B; *p++ = 0x04; *p++ = 0x8D; p = emit32(p, (uint32_t)(uintptr_t)g_scall);
    /* add eax, [g_resp + ecx*4] → retail esp after the call */
    *p++ = 0x03; *p++ = 0x04; *p++ = 0x8D; p = emit32(p, (uint32_t)(uintptr_t)g_resp);
    /* mov [g_save_esp], eax */
    *p++ = 0xA3; p = emit32(p, (uint32_t)(uintptr_t)&g_save_esp);
    /* mov eax,[g_ret + ecx*4]; mov [g_jmp], eax */
    *p++ = 0x8B; *p++ = 0x04; *p++ = 0x8D; p = emit32(p, (uint32_t)(uintptr_t)g_ret);
    *p++ = 0xA3; p = emit32(p, (uint32_t)(uintptr_t)&g_jmp);
    /* pop eax; mov esp,[g_save_esp]; jmp [g_jmp] */
    *p++ = 0x58;
    *p++ = 0x8B; *p++ = 0x25; p = emit32(p, (uint32_t)(uintptr_t)&g_save_esp);
    *p++ = 0xFF; *p++ = 0x25; p = emit32(p, (uint32_t)(uintptr_t)&g_jmp);
    g_code = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
}

/* --dev-census: per thunk a call counter (the import's name for the report) */
#define CENSUS_MAX 1024
static uint32_t g_census[CENSUS_MAX]; static const char *g_census_name[CENSUS_MAX]; static int g_ncensus;
static const char *g_thunk_name;
static void *thunk(uint32_t target)
{
    if (!g_code) {
        g_code = VirtualAlloc((void *)(uintptr_t)CODE_LO, 0x40000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        if (g_code != (uint8_t *)(uintptr_t)CODE_LO) rh_fatal("rh_scrub: cannot map thunks at %08x", CODE_LO);
        build_post();
    }
    if (g_code + 96 > (uint8_t *)(uintptr_t)(CODE_LO + 0x40000)) rh_fatal("rh_scrub: thunk space exhausted");
    uint8_t *s = g_code, *p = s;
    if (O.dev_census && g_ncensus < CENSUS_MAX) {   /* inc dword [g_census + i*4] (flags are dead at a call) */
        g_census_name[g_ncensus] = g_thunk_name;
        *p++ = 0xFF; *p++ = 0x05; p = emit32(p, (uint32_t)(uintptr_t)&g_census[g_ncensus++]);
    }
    /* push eax; mov eax, fs:[0x24]; cmp eax, main; jne direct_pop */
    *p++ = 0x50;
    *p++ = 0x64; *p++ = 0xA1; p = emit32(p, 0x24);
    *p++ = 0x3D; p = emit32(p, g_main_tid);
    *p++ = 0x75; uint8_t *j1 = p++;
    /* cmp esp, SYS_TOP; jb direct_pop   (already on the system stack: nested, or a fiber's own stack)
     * cmp esp, RETAIL_HI; jae direct_pop  — retail's stack AND the hook stack (retail code a port
     * function called: draw callbacks under the port's flush) switch, like pure retail would */
    *p++ = 0x81; *p++ = 0xFC; p = emit32(p, SYS_TOP);
    *p++ = 0x72; uint8_t *j2 = p++;
    *p++ = 0x81; *p++ = 0xFC; p = emit32(p, RETAIL_HI);
    *p++ = 0x73; uint8_t *j3 = p++;
    /* push ecx; push esi; push edi   (retail stack, above-esp writes only) */
    *p++ = 0x51; *p++ = 0x56; *p++ = 0x57;
    /* mov ecx,[g_depth]; mov eax,[esp+16] (ret); mov [g_ret+ecx*4],eax */
    *p++ = 0x8B; *p++ = 0x0D; p = emit32(p, (uint32_t)(uintptr_t)&g_depth);
    *p++ = 0x8B; *p++ = 0x44; *p++ = 0x24; *p++ = 0x10;
    *p++ = 0x89; *p++ = 0x04; *p++ = 0x8D; p = emit32(p, (uint32_t)(uintptr_t)g_ret);
    /* lea eax,[esp+16]; mov [g_resp+ecx*4],eax   (retail esp at entry: points at the ret addr) */
    *p++ = 0x8D; *p++ = 0x44; *p++ = 0x24; *p++ = 0x10;
    *p++ = 0x89; *p++ = 0x04; *p++ = 0x8D; p = emit32(p, (uint32_t)(uintptr_t)g_resp);
    /* mov dword [g_scall+ecx*4], SYS_TOP-68 ; inc ecx; mov [g_depth],ecx */
    *p++ = 0xC7; *p++ = 0x04; *p++ = 0x8D; p = emit32(p, (uint32_t)(uintptr_t)g_scall); p = emit32(p, SYS_TOP - 68);
    *p++ = 0x41;
    *p++ = 0x89; *p++ = 0x0D; p = emit32(p, (uint32_t)(uintptr_t)&g_depth);
    /* copy 16 dwords: lea esi,[esp+20]; mov edi, SYS_TOP-64; mov ecx,16; cld; rep movsd */
    *p++ = 0x8D; *p++ = 0x74; *p++ = 0x24; *p++ = 0x14;
    *p++ = 0xBF; p = emit32(p, SYS_TOP - 64);
    *p++ = 0xB9; p = emit32(p, 16);
    *p++ = 0xFC;
    *p++ = 0xF3; *p++ = 0xA5;
    /* mov dword [SYS_TOP-68], post */
    *p++ = 0xC7; *p++ = 0x05; p = emit32(p, SYS_TOP - 68); p = emit32(p, (uint32_t)(uintptr_t)g_post);
    /* pop edi; pop esi; pop ecx; pop eax; mov esp, SYS_TOP-68; jmp target */
    *p++ = 0x5F; *p++ = 0x5E; *p++ = 0x59; *p++ = 0x58;
    *p++ = 0xBC; p = emit32(p, SYS_TOP - 68);
    *p++ = 0xE9; p = emit32(p, target - ((uint32_t)(uintptr_t)p + 4));
    /* direct_pop: pop eax; jmp target */
    uint8_t *dp = p;
    *j1 = (uint8_t)(dp - (j1 + 1)); *j2 = (uint8_t)(dp - (j2 + 1)); *j3 = (uint8_t)(dp - (j3 + 1));
    *p++ = 0x58;
    *p++ = 0xE9; p = emit32(p, target - ((uint32_t)(uintptr_t)p + 4));
    g_code = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
    g_nthunks++;
    return s;
}

/* the caller behind a return address seen under a thunk (rh_api.c) */
uint32_t rh_scrub_caller(uint32_t ret) { return ret == (uint32_t)(uintptr_t)g_post && g_depth && g_depth <= 64 ? g_ret[g_depth - 1] : ret; }
static int is_thunk(void *p) { uint32_t v = (uint32_t)(uintptr_t)p; return v >= CODE_LO && v < CODE_LO + 0x40000; }

/* wrap every IAT slot (after all overrides are installed) */
void rh_scrub_iat(void)
{
    if (!O.scrub_kb) return;
    g_main_tid = GetCurrentThreadId();
    IMAGE_NT_HEADERS32 *nt = (void *)(0x400000 + ((IMAGE_DOS_HEADER *)0x400000)->e_lfanew);
    IMAGE_IMPORT_DESCRIPTOR *d = (void *)(0x400000 + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    extern void *rh_scrub_skip[];
    int n = 0;
    for (; d->Name; d++) {
        IMAGE_THUNK_DATA32 *iat = (void *)(0x400000 + d->FirstThunk);
        IMAGE_THUNK_DATA32 *ilt = (void *)(0x400000 + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk));
        for (; iat->u1.Function; iat++, ilt++) {
            void *f = (void *)(uintptr_t)iat->u1.Function;
            static char nb[CENSUS_MAX][64];
            if (O.dev_census && g_ncensus < CENSUS_MAX) {
                if (ilt->u1.Ordinal & IMAGE_ORDINAL_FLAG32) snprintf(nb[g_ncensus], 64, "%s#%u", (const char *)(0x400000 + d->Name), (unsigned)(ilt->u1.Ordinal & 0xffff));
                else snprintf(nb[g_ncensus], 64, "%s!%s", (const char *)(0x400000 + d->Name), ((IMAGE_IMPORT_BY_NAME *)(0x400000 + ilt->u1.AddressOfData))->Name);
                g_thunk_name = nb[g_ncensus];
            }
            int skip = 0;
            for (int i = 0; rh_scrub_skip[i]; i++) if (rh_scrub_skip[i] == rh_api_inner(f)) skip = 1;
            if (skip || is_thunk(f)) continue;
            iat->u1.Function = (uint32_t)(uintptr_t)thunk((uint32_t)(uintptr_t)f);
            n++;
        }
    }
    rh_log("scrub: %d IAT slots wrapped (external calls run on the system stack %08x..%08x)\n", n, STACK_FLOOR, SYS_TOP);
}

long rh_scrub_thunks(void) { return g_nthunks; }
void rh_scrub_census(void)
{
    for (int i = 0; i < g_ncensus; i++) if (g_census[i]) rh_log("census: %s %u\n", g_census_name[i], g_census[i]);
    rh_log("census: %d IAT slots counted (calls from every thread and stack; skipped / never-wrapped slots absent)\n", g_ncensus);
}

/* ---- scrub-after: retail functions that drive system COM objects through raw vtables ----
 * The movie class (Object_425A10, DirectShow + DirectDraw) calls quartz/amstream/ddraw methods
 * on retail's stack; their worker threads make the code path (and the garbage it leaves below
 * ESP) run-dependent, and retail reads uninitialized stack: FUN_00437d30 copies 4 vertices out
 * of a 3-vertex local, the 4th from such garbage (newgame-intro frame 1). Each listed entry
 * point's call sites get a thunk: the return address is swapped for a shared post stub, which
 * moves to the system stack, zeroes every dirty page below retail's ESP (deep scan: stops after
 * 8 clean pages), and returns with the callee's eax/edx. */
static const uint32_t SCRUB_AFTER[] = ED_SCRUB_AFTER;
static volatile uint32_t g_adepth;
void rh_scrub_depths(uint32_t d[2], int put) { if (put) { g_depth = d[0]; g_adepth = d[1]; } else { d[0] = g_depth; d[1] = g_adepth; } }   /* rh_perturb.c */
static volatile uint32_t g_aret[64], g_asv_eax, g_asv_edx, g_asv_esp;
static uint8_t *g_apost;
static long g_after_calls, g_gate_calls;
/* zero retail's dead stack below hi (page by page, until 8 consecutive clean pages) */
static void zero_dead(uint32_t hi)
{
    hi &= ~3u;
    int clean = 0;
    uint32_t fill = O.stack_fill;
    while (hi > RETAIL_LO && clean < 8) {
        uint32_t lo = (hi - 1) & ~0xfffu;
        if (lo < RETAIL_LO) lo = RETAIL_LO;
        volatile uint32_t *p = (volatile uint32_t *)(uintptr_t)lo, *e = (volatile uint32_t *)(uintptr_t)hi;
        int dirty = 0;
        for (volatile uint32_t *q = p; q < e; q++) if (*q && *q != fill) { dirty = 1; break; }
        if (dirty) {
            if (!fill) memset((void *)(uintptr_t)lo, 0, hi - lo);
            else for (volatile uint32_t *q = p; q < e; q++) *q = fill;
            clean = 0; g_scrubbed_pages++;
        } else clean++;
        hi = lo;
    }
}
static volatile uint16_t g_acw[64];   /* --d3d-probe: the x87 word at each scrub-after entry (its depth slot) */
static void __cdecl __attribute__((used)) scrub_dead(uint32_t hi)
{
    g_after_calls++;
    if (O.d3d_probe) {   /* system COM code that changes the x87 word (DirectShow / xvid: engine quirk #5) */
        uint16_t cw; __asm__ volatile("fnstcw %0" : "=m"(cw));
        uint32_t i = g_adepth - 1;
        static uint32_t seen[64][2]; static int nseen;
        int dup = 0;
        for (int k = 0; k < nseen; k++) if (seen[k][0] == g_aret[i] && seen[k][1] == ((uint32_t)g_acw[i] << 16 | cw)) dup = 1;
        if (!dup && g_acw[i] != cw) {
            if (nseen < 64) { seen[nseen][0] = g_aret[i]; seen[nseen][1] = (uint32_t)g_acw[i] << 16 | cw; nseen++; }
            rh_log("probe: x87 cw %04x -> %04x across the scrub-after call returning to %08x (frame %u)\n", g_acw[i], cw, g_aret[i], g_frame);
        }
    }
    zero_dead(hi);
}
static void __cdecl __attribute__((used)) scrub_gate(uint32_t hi) { g_gate_calls++; zero_dead(hi); }
/* retail call gates, hybrid side (rh_hooks.c): the dead stack below a gated call, zeroed exactly as
 * the scrub-before stubs zero it in every run */
void rh_scrub_gate(uint32_t hi) { scrub_gate(hi); }
long rh_scrub_gate_calls(void) { return g_gate_calls; }
static void build_after_post(void)
{
    uint8_t *p = g_apost = g_code;
    *p++ = 0x81; *p++ = 0xFC; p = emit32(p, RETAIL_LO);                           /* cmp esp,RETAIL_LO */
    *p++ = 0x72; uint8_t *j = p++;                                                 /* jb restore (on the system stack already) */
    *p++ = 0xA3; p = emit32(p, (uint32_t)(uintptr_t)&g_asv_eax);                 /* mov [eax_sv],eax */
    *p++ = 0x89; *p++ = 0x15; p = emit32(p, (uint32_t)(uintptr_t)&g_asv_edx);     /* mov [edx_sv],edx */
    *p++ = 0x89; *p++ = 0x25; p = emit32(p, (uint32_t)(uintptr_t)&g_asv_esp);     /* mov [esp_sv],esp */
    *p++ = 0xBC; p = emit32(p, SYS_TOP - 0x200);                                   /* mov esp, sys */
    *p++ = 0xFF; *p++ = 0x35; p = emit32(p, (uint32_t)(uintptr_t)&g_asv_esp);     /* push [esp_sv] */
    *p++ = 0xE8; p = emit32(p, (uint32_t)(uintptr_t)scrub_dead - ((uint32_t)(uintptr_t)p + 4));
    *p++ = 0x8B; *p++ = 0x25; p = emit32(p, (uint32_t)(uintptr_t)&g_asv_esp);     /* mov esp,[esp_sv] */
    *p++ = 0xA1; p = emit32(p, (uint32_t)(uintptr_t)&g_asv_eax);                  /* mov eax,[eax_sv] */
    *p++ = 0x8B; *p++ = 0x15; p = emit32(p, (uint32_t)(uintptr_t)&g_asv_edx);     /* mov edx,[edx_sv] */
    *j = (uint8_t)(p - (j + 1));                                                   /* restore: */
    *p++ = 0x8B; *p++ = 0x0D; p = emit32(p, (uint32_t)(uintptr_t)&g_adepth);      /* mov ecx,[depth] */
    *p++ = 0x49;                                                                   /* dec ecx */
    *p++ = 0x89; *p++ = 0x0D; p = emit32(p, (uint32_t)(uintptr_t)&g_adepth);      /* mov [depth],ecx */
    *p++ = 0xFF; *p++ = 0x34; *p++ = 0x8D; p = emit32(p, (uint32_t)(uintptr_t)g_aret);   /* push [aret+ecx*4] */
    *p++ = 0xC3;                                                                   /* ret */
    g_code = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
}
static void *after_thunk(uint32_t target)
{
    uint8_t *s = g_code, *p = s;
    *p++ = 0x50; *p++ = 0x51;                                                      /* push eax; push ecx */
    *p++ = 0x8B; *p++ = 0x0D; p = emit32(p, (uint32_t)(uintptr_t)&g_adepth);      /* mov ecx,[depth] */
    *p++ = 0x8B; *p++ = 0x44; *p++ = 0x24; *p++ = 0x08;                            /* mov eax,[esp+8] (ret) */
    *p++ = 0x89; *p++ = 0x04; *p++ = 0x8D; p = emit32(p, (uint32_t)(uintptr_t)g_aret);   /* mov [aret+ecx*4],eax */
    if (O.d3d_probe) { *p++ = 0xD9; *p++ = 0x3C; *p++ = 0x4D; p = emit32(p, (uint32_t)(uintptr_t)g_acw); }   /* fnstcw [acw+ecx*2] */
    *p++ = 0x41;                                                                   /* inc ecx */
    *p++ = 0x89; *p++ = 0x0D; p = emit32(p, (uint32_t)(uintptr_t)&g_adepth);      /* mov [depth],ecx */
    *p++ = 0xC7; *p++ = 0x44; *p++ = 0x24; *p++ = 0x08; p = emit32(p, (uint32_t)(uintptr_t)g_apost);   /* mov [esp+8],post */
    *p++ = 0x59; *p++ = 0x58;                                                      /* pop ecx; pop eax */
    *p++ = 0xE9; p = emit32(p, target - ((uint32_t)(uintptr_t)p + 4));             /* jmp target */
    g_code = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
    return s;
}
void rh_scrub_after_install(void)
{
    if (!O.scrub_kb || strcmp(g_ed->tag, ED_TAG)) return;
    if (!g_code) {
        g_code = VirtualAlloc((void *)(uintptr_t)CODE_LO, 0x40000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        if (g_code != (uint8_t *)(uintptr_t)CODE_LO) rh_fatal("rh_scrub: cannot map thunks at %08x", CODE_LO);
        build_post();
    }
    build_after_post();
    int sites = 0, n = 0;
    for (const uint32_t *v = SCRUB_AFTER; *v; v++, n++) sites += redirect_calls(*v, after_thunk(*v));
    rh_log("scrub: %d retail entry points scrub retail's dead stack on return (%d call sites)\n", n, sites);
}
long rh_scrub_after_calls(void) { return g_after_calls; }

/* ---- scrub-before: retail call sites a port function may make instead of retail (rh_hooks.c retail
 * call gates). Every run zeroes retail's dead stack below the callee's frame right before these
 * calls, so the callee — retail code, which reads uninitialized stack, and system COM code it calls
 * directly (the movie's DirectShow) — finds the same stack whether retail or a port function made
 * the call (the gate makes it at the same ESP). E8 sites: the call is retargeted to a stub that
 * zeroes below its entry ESP and jumps on to the original target; the indirect draw-callback site
 * is replaced whole. Stubs live in their own fixed range (scrub_code; hooks install first, so a stub's final jmp may
 * reach a hook's stub). */
#ifdef DE_GAME_YSF
int rh_scrub_code(uint32_t r[2][2]) { r[0][0] = CODE_LO; r[0][1] = CODE_LO + 0x40000u; return 1; }
#endif
#ifndef DE_GAME_YSF   /* the sites belong to Ys VI's port (its gates); Felghana: ysf/hooks.c, by the function that reads */
typedef struct { uint32_t va; uint8_t kind; } scrub_site;   /* kind 0: E8 call; 1: the flush's callback call; 2: a virtual
                                                               * delete `mov r,[r+4]; push 1; call r` (va: the call); 3: a
                                                               * virtual call `lea ecx,[r+r]; mov eax,[edx]; call eax` (va:
                                                               * the call); 4: a virtual tail call `mov ecx,[ecx]; mov edx,
                                                               * [ecx]; mov eax,[edx]; jmp eax` (va: its first byte); 5: a
                                                               * virtual update `mov r,[r+8]; (mov ecx,r;) call r`, 5 or 7
                                                               * bytes (va: the call); 6: a tail call `jmp rel32` (E9); 7: a
                                                               * jump-table tail call `jmp [eax*4+t]` (FF 24 85); 8: `mov edx,
                                                               * [eax*4+t]; jmp edx` (va: the mov) */
static const scrub_site SCRUB_BEFORE_DX9[] = {
    { 0x4ddb13u, 0 },   /* flush, type-3 batch → 0x4e3e80 (mesh material) */
    { 0x4e4ad2u, 0 },   /* 0x4e4aa0 → 0x4e3e80 */
    { 0x4dd9dcu, 0 },   /* flush → 0x4f17f0 (resolve) */
    { 0x4ddce5u, 1 },   /* flush, type-0 record: push ecx; push ebp; call edx; add esp,8 */
    { 0x4258bau, 0 },   /* channel draw 0x425500 → 0x4dfcd0 (the text layout; its tag values start uninitialized) */
    { 0x42590fu, 0 },   /* channel draw 0x425500 → 0x4e0720 (text quads) — both ported now, the scrub keeps the corpus */
    { 0x498d75u, 0 },   /* title 0x498a20 → 0x49f300 (the second overlay; never reached in the corpus) */
    { 0x401d09u, 0 },   /* 0x401cd0 → 0x401540 (an archive's load: retail's file layer, gated) */
    { 0x4461edu, 0 },   /* frame-pre 0x4461d0 → 0x436900 (the object pools' reset) */
    { 0x446314u, 0 },   /* frame-pre 0x4461d0 → 0x4405c0 (the map change) */
    /* the map change 0x4405c0's unported callees (gload.c g_gload_calls) */
    { 0x4406a7u, 0 }, { 0x4406e7u, 0 },   /* → 0x4d54f0 (the sounds' fade) */
    /* the map load 0x43fac0 (gload.c): its unported callees */
    { 0x43fdb5u, 0 }, { 0x43fe0cu, 0 }, { 0x43fe64u, 0 }, { 0x43fea9u, 0 }, { 0x43fef1u, 0 }, { 0x43ff39u, 0 }, { 0x43ff81u, 0 },   /* → 0x498350 */
    { 0x43fe2cu, 0 }, { 0x43fdd4u, 0 }, { 0x43fd57u, 0 },
    { 0x440151u, 0 }, { 0x440223u, 0 },
    /* the music's start 0x43df10 (gload.c): its fade, its start */
    { 0x43df7eu, 0 },
    /* GoWndDialog's update 0x49b390 (gwnddialog.c): its picks */
    { 0x49b663u, 0 }, { 0x49b6a0u, 0 },
    /* GoWndZzz's update 0x4a0ad0 (gwndzzz.c): the demo window's map, the time attack's begin; the stage advance 0x4a0a20 and
     * its end 0x4a0980: the records, the map lookup, the map change's start, the records' file */
    { 0x4a0e85u, 0 }, { 0x4a0e8fu, 0 }, { 0x4a0a38u, 0 }, { 0x4a0a54u, 0 }, { 0x4a0ab4u, 0 }, { 0x4a0ac6u, 0 }, { 0x4a09eeu, 0 },
    { 0x4a0a02u, 0 },
    /* GoXx's subs (gxx.c): sub 15's hit test 0x46f0a0, sub 16's hit test */
    { 0x4b7e58u, 0 }, { 0x4b7443u, 0 },
    /* GoActor's draw step 0x452c10 (gactdraw.c): the shadow */
    { 0x45358au, 0 },
    /* the enemy AIs (genemy_f.c): their spawns, particles, objects */
    { 0x458560u, 0 },
    { 0x45e700u, 0 }, { 0x462476u, 0 },
    { 0x466113u, 0 },
    /* the damage chain (gdamage.c): the sounds' / blood / effects' / popups' calls, the particle hit */
    { 0x48fb39u, 0 },
    /* GoXx subs 1 0x4ad530 / 26 0x4a20d0 (gxx.c): the item's splash / drop / use / stats calls; the mirror's draws */
    { 0x4ae0f5u, 0 }, { 0x4ae192u, 0 }, { 0x4ae1d2u, 0 }, { 0x4a236au, 0 },
    { 0x4a241eu, 0 }, { 0x4a2449u, 0 },
    /* the player's death 0x44ecf0 (gactpl.c): the game over; its life
     * 0x452550 and state 1's 0x452680: the player state 0x450ad0 */
    { 0x452669u, 0 }, { 0x45271bu, 0 },
    /* the player controller (gplstate.c): an item's use, the statuses' 0x44f620 / revival, the sound environment, the .aso load */
    { 0x4d5da3u, 0 }, { 0x4020d4u, 0 },
    /* the banner's set-up 0x4b7180 (gplitem.c): its texture load 0x4de640; the dialog's layout 0x49a500 (gwnddialognew.c): the
     * text object 0x4df590 */
    { 0x4b7396u, 0 }, { 0x49a597u, 0 },
    /* actor placement (gactnew.c): the cursor's placement 0x4d3c40; the .sct load 0x43d210 and its scratch block 0x4c1de0 */
    { 0x434ca1u, 0 }, { 0x43f707u, 0 }, { 0x43f762u, 0 }, { 0x43f951u, 0 },
    /* GoXx sub 11's set-up 0x4b0680 (glocus.c): sub 13's set-up 0x4afb30 — kept although both are ports now: pure retail runs
     * them (leg-11's Ericcil dash) and the corpus is blessed with these scrubs */
    { 0x4b0fd7u, 0 }, { 0x4b1312u, 0 },
    /* the interpreter's callees, half B (gscr_*.c): scene file loads / releases, set-ups, the busy lock, windows, achievements;
     * the interpreter's call of the exits' load (its template's dead-stack bytes) */
    { 0x43ed6cu, 0 }, { 0x43edbfu, 0 }, { 0x43ee47u, 0 }, { 0x43eecfu, 0 }, { 0x43f0d7u, 0 }, { 0x43f1a4u, 0 }, { 0x43f1fbu, 0 }, { 0x43f2a9u, 0 },
    { 0x44035du, 0 }, { 0x4403b7u, 0 }, { 0x440504u, 0 }, { 0x4405a5u, 0 }, { 0x42e568u, 0 }, { 0x42e56du, 0 }, { 0x4a200cu, 0 }, { 0x4a7a7cu, 0 },
    { 0x49754au, 0 }, { 0x49756eu, 0 }, { 0x49782au, 0 }, { 0x496fc5u, 0 }, { 0x4c01ddu, 0 }, { 0x4c01ffu, 0 }, { 0x4c026du, 0 }, { 0x4c02cdu, 0 },
    { 0x4c032du, 0 }, { 0x4917f9u, 0 },
    /* the interpreter's callees, half A (gscr_act.c, gscr_obj.c, gscr_sys.c, gscr_wnd.c): their gates (the bosses, loaders,
     * windows, the clear save; 0x40c2b0's tail jmps kind 6) */
    { 0x4956abu, 0 }, { 0x4956cau, 0 }, { 0x4a3d4fu, 0 }, { 0x49681du, 0 }, { 0x496c08u, 0 }, { 0x4968f0u, 0 }, { 0x496987u, 0 }, { 0x496b8du, 0 },
    { 0x496b0bu, 0 }, { 0x496a89u, 0 }, { 0x496832u, 0 }, { 0x496c1du, 0 }, { 0x496905u, 0 }, { 0x49699cu, 0 }, { 0x496ba2u, 0 }, { 0x496b20u, 0 },
    { 0x496a9eu, 0 }, { 0x4968aau, 0 }, { 0x496c5eu, 0 }, { 0x49691fu, 0 }, { 0x4969b6u, 0 }, { 0x496bb9u, 0 }, { 0x496b3au, 0 }, { 0x496ab8u, 0 },
    { 0x490e09u, 0 }, { 0x43f374u, 0 }, { 0x4409d6u, 0 }, { 0x43fa17u, 0 }, { 0x43f3ccu, 0 }, { 0x43f471u, 0 }, { 0x440a25u, 0 }, { 0x440a62u, 0 },
    { 0x43fa6bu, 0 }, { 0x43fa8cu, 0 }, { 0x4c023du, 0 }, { 0x4c029du, 0 }, { 0x4c02fdu, 0 }, { 0x4c035eu, 0 }, { 0x4c037au, 0 }, { 0x4c03adu, 0 },
    { 0x4c016du, 0 }, { 0x4c0180u, 0 }, { 0x40c2e4u, 6 }, { 0x40c2fau, 6 }, { 0x40c30eu, 6 }, { 0x40c324u, 6 }, { 0x49d738u, 0 },
    /* the script interpreter 0x491660 (gscript_vm.c): the Steam / Galaxy stats 0x4c03c0, the ini write 0x42e600 */
    { 0x49244fu, 0 }, { 0x4924b3u, 0 }, { 0x4924e2u, 0 }, { 0x492f6bu, 0 }, { 0x493771u, 0 }, { 0x493813u, 0 }, { 0x49346du, 0 },
    /* the effect spawner 0x429a20 (geffect.c): its GoXx branches */
    { 0x429d95u, 0 },
    /* state 0 0x452730 (gactor.c): its death / life, hit test, 0x44b810, landing */
    { 0x452780u, 0 }, { 0x452787u, 0 }, { 0x4527abu, 0 }, { 0x4527fau, 0 }, { 0x45283du, 0 },
    /* the dispatchers (gdispatch.c): GoScript's 0x494700, GoWndDemo's 0x49a050, GoActor's 0x448f20, GoXx's 0x4ae610 */
    { 0x494712u, 6 }, { 0x49a060u, 6 }, { 0x49a065u, 6 }, { 0x448f26u, 8 }, { 0x4ae61du, 7 },
    /* the main menu's / the shop's window updates 0x49c730 / 0x49d620 (gwnd.c): their steps */
    { 0x49c755u, 0 }, { 0x49d674u, 0 },
    /* GoParticle's update 0x48ff70 (gupdate.c): its step, 0x48fe50, the hit test */
    { 0x48ffd3u, 0 }, { 0x49008au, 0 },
    /* GoEffect's update 0x4284b0 (rfx.c): its one-time check */
    { 0x42863cu, 0 },
    /* the main menu's toggle 0x446380 (gframe.c): GoWndMain2's constructor and opening */
    { 0x446411u, 0 }, { 0x44642du, 0 },
    /* the script start 0x43e070 (gscript.c): GoScript's constructor, set-up, interpreter */
    { 0x43eaf1u, 0 }, { 0x43eb1eu, 0 }, { 0x43eb25u, 0 },
    /* the stats update 0x42ecf0 (pstats.c): the level-up's popup */
    { 0x4408a0u, 0 },   /* → 0x4dc250 (the texture sweep) */
    /* the regions' virtual resets (gregion.c g_gregion_calls) */
    { 0x4397ffu, 3 }, { 0x43b2a1u, 3 }, { 0x43aab0u, 3 },   /* 0x4397e0, 0x43b290, 0x43aaa0's loops */
    { 0x4391edu, 4 },   /* 0x4391e0's tail call */
      /* the camera regions' update 0x43a240 → 0x4d67c0 (the 3D sound's listener) */
    { 0x43ad6eu, 0 }, { 0x43ad8bu, 0 }, { 0x43ad94u, 0 },   /* the exit 0x43acd0 → its GoScript's 0x490b30 0x490bc0 0x491020 */
    { 0x4390d9u, 0 },   /* the step 0x4390c0 → 0x438230 (the game's update) */
    { 0x43dedau, 0 },   /* the fade-done 0x43ded0 → 0x43dcb0 (the map change's start) */
    /* the frame 0x40ae90 (gframe.c pump_frame): every call site */
    { 0x40aebbu, 0 }, { 0x40aec5u, 0 }, { 0x40aedbu, 0 }, { 0x40af6fu, 0 }, { 0x40afcbu, 0 }, { 0x40affeu, 0 }, { 0x40b03eu, 0 },
    { 0x40b043u, 0 }, { 0x40b048u, 0 }, { 0x40b04du, 0 },
    /* the game's update 0x438230 (gupdate.c): its unported callees and its 24 virtual updates */
    { 0x438300u, 0 },
    { 0x43833bu, 5 }, { 0x438672u, 5 }, { 0x43872cu, 5 }, { 0x438766u, 5 }, { 0x438788u, 5 }, { 0x4387aau, 5 }, { 0x4387c3u, 5 },
    { 0x43891eu, 5 }, { 0x438d39u, 5 }, { 0x438d68u, 5 }, { 0x438d95u, 5 }, { 0x438dc4u, 5 }, { 0x438df4u, 5 }, { 0x438e24u, 5 },
    { 0x438e54u, 5 }, { 0x438e84u, 5 }, { 0x438eb4u, 5 }, { 0x438ee6u, 5 }, { 0x438f14u, 5 }, { 0x438f56u, 5 }, { 0x438f86u, 5 },
    { 0x438fb4u, 5 }, { 0x438fe4u, 5 }, { 0x439014u, 5 },
    /* the dead-object sweep 0x436500's virtual deletes (gobj.c ORDER) */
    { 0x43653au, 2 }, { 0x436560u, 2 }, { 0x43658eu, 2 }, { 0x4365b5u, 2 }, { 0x4365d5u, 2 }, { 0x4365f5u, 2 },
    { 0x436615u, 2 }, { 0x43664au, 2 }, { 0x43667fu, 2 }, { 0x4366bau, 2 }, { 0x4366efu, 2 }, { 0x43672au, 2 },
    { 0x43675fu, 2 }, { 0x43679au, 2 }, { 0x4367cfu, 2 }, { 0x43680au, 2 }, { 0x436831u, 2 }, { 0x436851u, 2 },
    { 0x436871u, 2 }, { 0x436891u, 2 }, { 0x4368b1u, 2 }, { 0x4368d1u, 2 }, { 0x4368f1u, 2 },
    /* the pools' reset 0x436900's */
    { 0x436964u, 2 }, { 0x4369a6u, 2 }, { 0x436a04u, 2 }, { 0x436a47u, 2 }, { 0x436a82u, 2 }, { 0x436abeu, 2 },
    { 0x436af9u, 2 }, { 0x436b49u, 2 }, { 0x436bb4u, 2 }, { 0x436c14u, 2 }, { 0x436c74u, 2 }, { 0x436cd4u, 2 },
    { 0x436d34u, 2 }, { 0x436d94u, 2 }, { 0x436df4u, 2 }, { 0x436e54u, 2 }, { 0x436ea0u, 2 }, { 0x436ed7u, 2 },
    { 0x436f0fu, 2 }, { 0x436f46u, 2 }, { 0x436f7eu, 2 }, { 0x436fb5u, 2 }, { 0x436fedu, 2 },
    /* the pause menu's panels (gmpanel.c / gmlist.c / gmitem.c, rh_gmenu.inc): the save files, the cursor warp, the volumes,
     * the texture cache */
    { 0x41df21u, 0 }, { 0x41df72u, 0 }, { 0x41e329u, 0 }, { 0x41d62fu, 0 }, { 0x41f560u, 0 }, { 0x41f572u, 0 }, { 0x41f5f1u, 0 },
    { 0x41f606u, 0 }, { 0x41711bu, 0 }, { 0x41713cu, 0 }, { 0x40b8f3u, 0 }, { 0x40fd08u, 0 }, { 0x4105c1u, 0 }, { 0x40f47eu, 0 },
    { 0x4118f0u, 0 }, { 0x4186cfu, 0 }, { 0x4186e6u, 0 }, { 0x4188bbu, 0 }, { 0x4188e2u, 0 }, { 0x418de0u, 0 }, { 0x419f1fu, 0 },
    { 0x419f36u, 0 }, { 0x41a208u, 0 }, { 0x41a22fu, 0 }, { 0x41a642u, 0 },
    /* the shop window (gshop.c / gshopp.c / gshopu.c, rh_gshop.inc): Steam's items stat, the cSprite loaders, the texture
     * cache, the cursor warps, the upgrade animation's blits / images / texture, the text object's set-up */
    { 0x49ca8fu, 0 }, { 0x49cac4u, 0 }, { 0x49cacbu, 0 }, { 0x49cad2u, 0 }, { 0x49caefu, 0 }, { 0x49cb80u, 0 }, { 0x4224d2u, 0 },
    { 0x40bbfdu, 0 }, { 0x40c95du, 0 }, { 0x40c96fu, 0 }, { 0x40ca2bu, 0 }, { 0x40ca3du, 0 }, { 0x40ca52u, 0 }, { 0x40caaeu, 0 },
    { 0x40caceu, 0 }, { 0x40d0a7u, 0 }, { 0x40d0e0u, 0 }, { 0x424537u, 0 }, { 0x424b45u, 0 }, { 0x424c07u, 0 }, { 0x424cadu, 0 },
    { 0x424d59u, 0 }, { 0x424dffu, 0 },
    /* GoBoss2's set-up 0x472c60 (gboss2.c, rh_gboss.inc): the model, its flags, the animation, the mirror's target */
    { 0x472cbcu, 0 }, { 0x472cddu, 0 }, { 0x472d81u, 0 }, { 0x472fe1u, 0 },
    /* gboot.c (rh_gboot.inc) */
    { 0x4062dcu, 0 }, { 0x4c7710u, 0 }, { 0x4d8c91u, 0 }, { 0x4d8cb2u, 0 }, { 0x4da146u, 0 }, { 0x4da191u, 0 }, { 0x4da46du, 0 },
    { 0x4dcb36u, 0 }, { 0x4dc908u, 0 }, { 0x4dc99du, 0 }, { 0x4d0647u, 0 }, { 0x4cfcd6u, 0 },
    /* gaudio.c (rh_gaudio.inc): operator new */
    { 0x4d4b55u, 0 }, { 0x4d51eeu, 0 }, { 0x4d51fbu, 0 }, { 0x4d5210u, 0 }, { 0x4d5226u, 0 }, { 0x4d522cu, 0 }, { 0x4d5245u, 0 },
    { 0x4ee7afu, 0 },
    /* gmisc2.c (rh_gmisc2.inc): the text object, the device reset's
     * texture inits, the model release */
    { 0x49a192u, 0 }, { 0x497c2du, 0 }, { 0x497c66u, 0 }, { 0x497cf9u, 0 }, { 0x497f46u, 0 }, { 0x4302e5u, 0 }, { 0x4302f5u, 0 }, { 0x430306u, 0 }, { 0x430317u, 0 },
    { 0x430327u, 0 }, { 0x430338u, 0 }, { 0x43035au, 0 }, { 0x4dc30fu, 0 },
    /* gres.c (rh_gres.inc): _aligned_malloc / free, operator delete / new */
    { 0x4e8b60u, 0 }, { 0x4e85c2u, 0 }, { 0x4ead4au, 0 }, { 0x4e9572u, 0 }, { 0x4e8c92u, 0 }, { 0x4eaf7cu, 0 },
    /* the classes' destructors (gdtor.c, rh_gdtor.inc) */
    { 0x48ef42u, 0 }, { 0x48ef4fu, 0 }, { 0x48ef5cu, 0 }, { 0x48ef68u, 0 }, { 0x48ef74u, 0 }, { 0x48ef80u, 0 }, { 0x48ef9fu, 0 },
    { 0x491607u, 0 }, { 0x498703u, 0 }, { 0x498709u, 0 }, { 0x49baedu, 0 }, { 0x49bb06u, 0 }, { 0x49c9e9u, 0 }, { 0x49ca34u, 0 },
    /* the pools' 25 mempool builds (gobj.c pool_build, rh_gpools.inc): rand, the two mallocs, _aligned_malloc */
    { 0x431c15u, 0 }, { 0x431c3cu, 0 }, { 0x431c4fu, 0 }, { 0x431c67u, 0 }, { 0x431d35u, 0 }, { 0x431d62u, 0 }, { 0x431d75u, 0 },
    { 0x431d8du, 0 }, { 0x431e55u, 0 }, { 0x431e82u, 0 }, { 0x431e95u, 0 }, { 0x431eadu, 0 }, { 0x431f75u, 0 }, { 0x431fa2u, 0 },
    { 0x431fb5u, 0 }, { 0x431fcdu, 0 }, { 0x432095u, 0 }, { 0x4320c2u, 0 }, { 0x4320d5u, 0 }, { 0x4320edu, 0 }, { 0x4321b5u, 0 },
    { 0x4321dfu, 0 }, { 0x4321f2u, 0 }, { 0x43220au, 0 }, { 0x4322d5u, 0 }, { 0x432302u, 0 }, { 0x432315u, 0 }, { 0x43232du, 0 },
    { 0x4323f5u, 0 }, { 0x432422u, 0 }, { 0x432435u, 0 }, { 0x43244du, 0 }, { 0x432515u, 0 }, { 0x432542u, 0 }, { 0x432555u, 0 },
    { 0x43256du, 0 }, { 0x432635u, 0 }, { 0x432662u, 0 }, { 0x432675u, 0 }, { 0x43268du, 0 }, { 0x432755u, 0 }, { 0x432782u, 0 },
    { 0x432795u, 0 }, { 0x4327adu, 0 }, { 0x432875u, 0 }, { 0x4328a2u, 0 }, { 0x4328b5u, 0 }, { 0x4328cdu, 0 }, { 0x432995u, 0 },
    { 0x4329c2u, 0 }, { 0x4329d5u, 0 }, { 0x4329edu, 0 }, { 0x432ab5u, 0 }, { 0x432ae2u, 0 }, { 0x432af5u, 0 }, { 0x432b0du, 0 },
    { 0x432bd5u, 0 }, { 0x432c02u, 0 }, { 0x432c15u, 0 }, { 0x432c2du, 0 }, { 0x432cf5u, 0 }, { 0x432d1fu, 0 }, { 0x432d32u, 0 },
    { 0x432d4au, 0 }, { 0x432e15u, 0 }, { 0x432e42u, 0 }, { 0x432e55u, 0 }, { 0x432e6du, 0 }, { 0x432f35u, 0 }, { 0x432f62u, 0 },
    { 0x432f75u, 0 }, { 0x432f8du, 0 }, { 0x433055u, 0 }, { 0x433082u, 0 }, { 0x433095u, 0 }, { 0x4330adu, 0 }, { 0x433175u, 0 },
    { 0x4331a2u, 0 }, { 0x4331b5u, 0 }, { 0x4331cdu, 0 }, { 0x433295u, 0 }, { 0x4332c2u, 0 }, { 0x4332d5u, 0 }, { 0x4332edu, 0 },
    { 0x4333b5u, 0 }, { 0x4333e0u, 0 }, { 0x4333f3u, 0 }, { 0x43340bu, 0 }, { 0x4334d5u, 0 }, { 0x433502u, 0 }, { 0x433515u, 0 },
    { 0x43352du, 0 }, { 0x4335f5u, 0 }, { 0x433622u, 0 }, { 0x433635u, 0 }, { 0x43364du, 0 }, { 0x433715u, 0 }, { 0x433740u, 0 },
    { 0x433753u, 0 }, { 0x43376bu, 0 },
    /* the boot data loaders (gdata.c, rh_gdata.inc) */
    { 0x440c71u, 0 }, { 0x440d9fu, 0 }, { 0x440de6u, 0 }, { 0x440e01u, 0 }, { 0x44194au, 0 }, { 0x441974u, 0 }, { 0x441b08u, 0 },
    { 0x4433f2u, 0 }, { 0x443450u, 0 }, { 0x44346du, 0 }, { 0x4435ffu, 0 }, { 0x427f2au, 0 }, { 0x427f47u, 0 }, { 0x428019u, 0 },
    { 0x42803au, 0 }, { 0x4280d5u, 0 }, { 0x42a0e8u, 0 }, { 0x42a107u, 0 }, { 0x42a1c1u, 0 }, { 0x42a22cu, 0 }, { 0x429e5au, 0 },
    { 0x429e74u, 0 }, { 0x42a042u, 0 }, { 0x440fc7u, 0 }, { 0x441034u, 0 }, { 0x441065u, 0 }, { 0x441077u, 0 }, { 0x441267u, 0 },
    { 0x4412ddu, 0 }, { 0x44130eu, 0 }, { 0x441320u, 0 }, { 0x44150bu, 0 }, { 0x441576u, 0 }, { 0x4415a1u, 0 }, { 0x4415b7u, 0 },
    { 0x44179bu, 0 }, { 0x4417fbu, 0 }, { 0x441826u, 0 }, { 0x44183cu, 0 },
    /* gmisc.c (rh_gmisc.inc): GoWndMain2's opening, GoScript's set-up, the map change's start, GoXx's destructor */
    { 0x49bc97u, 0 }, { 0x49bca8u, 0 }, { 0x49bd24u, 0 }, { 0x490c5cu, 0 }, { 0x490c9au, 0 }, { 0x43dd39u, 0 }, { 0x43dd3fu, 0 },
    { 0x4a2aebu, 0 }, { 0x4a2c0eu, 0 },
    /* GoBoss1's set-up / destructor, GoBoss2's destructor (gboss1.c / gboss2.c, rh_gboss.inc) */
    { 0x472239u, 0 }, { 0x472280u, 0 }, { 0x472880u, 0 }, { 0x47290cu, 0 }, { 0x46f816u, 0 }, { 0x46f822u, 0 }, { 0x46f847u, 0 },
    { 0x472b96u, 0 }, { 0x472ba2u, 0 }, { 0x472bbau, 0 },
    /* GoBoss4 (gboss4.c, rh_gboss.inc): GoXx sub 28's set-up, the motion set-up, the mirror's target / frees, the controllers */
    { 0x47b69bu, 0 }, { 0x47b8f4u, 0 }, { 0x47baf9u, 0 }, { 0x478b31u, 0 }, { 0x478e31u, 0 }, { 0x4787f7u, 0 }, { 0x47898cu, 0 },
    { 0x478998u, 0 }, { 0x4789c1u, 0 }, { 0x495aa1u, 0 },
    /* GoBoss3 (gboss3.c, rh_gboss.inc): the animation, the mirror's target / frees, the controller, the script queue */
    { 0x475aaau, 0 }, { 0x475d6eu, 0 }, { 0x47585bu, 0 }, { 0x475867u, 0 }, { 0x475883u, 0 }, { 0x495a61u, 0 },
    /* the save files (gsave.c, rh_gsave.inc): the save directory, the File class */
    { 0x43c367u, 0 }, { 0x43c671u, 0 }, { 0x43c6dbu, 0 }, { 0x43c6f1u, 0 }, { 0x43c707u, 0 }, { 0x43c7b5u, 0 }, { 0x43c8ffu, 0 },
    { 0x43c93cu, 0 }, { 0x43c955u, 0 }, { 0x43c998u, 0 }, { 0x43c9b1u, 0 }, { 0x43cb8du, 0 }, { 0x43cbffu, 0 }, { 0x43cc17u, 0 },
    { 0x43cc2eu, 0 }, { 0x43cc46u, 0 }, { 0x43cc5du, 0 },
    /* the title / demo windows (gwnddemo.c, rh_gwnddemo.inc) */
    { 0x4983ddu, 0 }, { 0x498e08u, 0 }, { 0x498e2du, 0 }, { 0x498e46u, 0 }, { 0x498ebdu, 0 }, { 0x498ed1u, 0 }, { 0x498edau, 0 },
    { 0x498f1au, 0 }, { 0x498f2eu, 0 }, { 0x498f37u, 0 }, { 0x498f5au, 0 }, { 0x498f80u, 0 }, { 0x498fddu, 0 }, { 0x499b30u, 0 },
    { 0x499b4fu, 0 }, { 0x499b5au, 0 }, { 0x49959fu, 0 }, { 0x499931u, 0 }, { 0x499988u, 0 }, { 0x499a53u, 0 }, { 0x4a3bd0u, 0 },
    { 0x42e77fu, 0 }, { 0x42e79eu, 0 }, { 0x42e7beu, 0 }, { 0x48f224u, 0 }, { 0x48f29du, 0 }, { 0x48f57du, 0 }, { 0x48f635u, 0 },
    { 0x48f689u, 0 }, { 0x48f6d3u, 0 }, { 0x499962u, 0 },
    /* the game tables (gtables.c, rh_gtables.inc) */
    { 0x445dc4u, 0 }, { 0x445dc9u, 0 }, { 0x445dceu, 0 }, { 0x445df4u, 0 }, { 0x445df9u, 0 }, { 0x445dfeu, 0 }, { 0x445e03u, 0 },
    { 0x445f35u, 0 }, { 0x445f44u, 0 }, { 0x44603cu, 0 }, { 0x446041u, 0 }, { 0x446052u, 0 }, { 0x443fa9u, 0 }, { 0x443ecau, 0 },
    { 0x443f08u, 0 }, { 0x448762u, 0 }, { 0x4487c0u, 0 }, { 0x448c14u, 0 },
    /* the resource cache and the model loader (gcache.c / gmodel.c, rh_gcache.inc) */
    { 0x4db524u, 0 }, { 0x4dc733u, 0 }, { 0x4de79bu, 0 }, { 0x4de7fdu, 0 }, { 0x4de88au, 0 }, { 0x4de8fcu, 0 }, { 0x4de95eu, 0 },
    { 0x4dea07u, 0 }, { 0x4dead1u, 0 }, { 0x4deb13u, 0 }, { 0x4deb33u, 0 }, { 0x4dec06u, 0 }, { 0x4e803eu, 0 }, { 0x4e80d8u, 0 },
    { 0x4e7fd3u, 0 }, { 0x4e7a2bu, 0 }, { 0x4e760au, 0 }, { 0x4e77bbu, 0 }, { 0x4e75efu, 0 }, { 0x4e7631u, 0 }, { 0x4e7d4fu, 0 },
    { 0x4e7d67u, 0 }, { 0x4e7d96u, 0 }, { 0x4e7daau, 0 }, { 0x4e7de5u, 0 }, { 0x4e7dffu, 0 }, { 0x4e7e0bu, 0 }, { 0x4e7e25u, 0 },
    { 0x4e7e2eu, 0 }, { 0x4e7e6bu, 0 },
    { 0, 0 } };
static volatile uint32_t g_bsv_eax, g_bsv_ecx, g_bsv_edx, g_bsv_esp;
static uint8_t *emit_gate_scrub(uint8_t *p)
{   /* on retail's stack only: save regs, zero below ESP from the system stack, restore */
    *p++ = 0x81; *p++ = 0xFC; p = emit32(p, RETAIL_LO); *p++ = 0x72; uint8_t *j1 = p++;      /* cmp esp,LO; jb skip */
    *p++ = 0x81; *p++ = 0xFC; p = emit32(p, RETAIL_HI); *p++ = 0x73; uint8_t *j2 = p++;      /* cmp esp,HI; jae skip */
    *p++ = 0xA3; p = emit32(p, (uint32_t)(uintptr_t)&g_bsv_eax);                         /* mov [eax_sv],eax */
    *p++ = 0x89; *p++ = 0x0D; p = emit32(p, (uint32_t)(uintptr_t)&g_bsv_ecx);             /* mov [ecx_sv],ecx */
    *p++ = 0x89; *p++ = 0x15; p = emit32(p, (uint32_t)(uintptr_t)&g_bsv_edx);             /* mov [edx_sv],edx */
    *p++ = 0x89; *p++ = 0x25; p = emit32(p, (uint32_t)(uintptr_t)&g_bsv_esp);             /* mov [esp_sv],esp */
    *p++ = 0xBC; p = emit32(p, SYS_TOP - 0x200);                                           /* mov esp, sys */
    *p++ = 0xFF; *p++ = 0x35; p = emit32(p, (uint32_t)(uintptr_t)&g_bsv_esp);             /* push [esp_sv] */
    *p++ = 0xB8; p = emit32(p, (uint32_t)(uintptr_t)scrub_gate);                           /* mov eax,scrub_gate */
    *p++ = 0xFF; *p++ = 0xD0;                                                              /* call eax (position-independent: */
    *p++ = 0x8B; *p++ = 0x25; p = emit32(p, (uint32_t)(uintptr_t)&g_bsv_esp);             /*  the stub is copied) mov esp,[esp_sv] */
    *p++ = 0xA1; p = emit32(p, (uint32_t)(uintptr_t)&g_bsv_eax);                          /* mov eax,[eax_sv] */
    *p++ = 0x8B; *p++ = 0x0D; p = emit32(p, (uint32_t)(uintptr_t)&g_bsv_ecx);             /* mov ecx,[ecx_sv] */
    *p++ = 0x8B; *p++ = 0x15; p = emit32(p, (uint32_t)(uintptr_t)&g_bsv_edx);             /* mov edx,[edx_sv] */
    *j1 = (uint8_t)(p - (j1 + 1)); *j2 = (uint8_t)(p - (j2 + 1));
    return p;
}
/* the scrub-before stubs: their own fixed RWX range (0x5f050000.., above the IAT thunks; the stub page at 0x5f000000 holds
 * 64 KB — GoActor's template states alone add ~750 sites). Retail never keeps their addresses: its patched call sites
 * jump through them, the return address stays retail's. */
#define BCODE_LO 0x5f050000u
#define BCODE_SZ 0x30000u
static uint8_t *g_bcode;
int rh_scrub_code(uint32_t r[2][2]) { r[0][0] = CODE_LO; r[0][1] = CODE_LO + 0x40000u; r[1][0] = BCODE_LO; r[1][1] = BCODE_LO + BCODE_SZ; return g_bcode ? 2 : 1; }   /* rh_perturb.c */
static uint8_t *scrub_code(const uint8_t *code, size_t n)
{
    if (!g_bcode) {
        g_bcode = VirtualAlloc((void *)(uintptr_t)BCODE_LO, BCODE_SZ, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        if (g_bcode != (uint8_t *)(uintptr_t)BCODE_LO) rh_fatal("rh_scrub: cannot map the scrub-before stubs at %08x", BCODE_LO);
    }
    if ((uintptr_t)g_bcode + n > BCODE_LO + BCODE_SZ) rh_fatal("rh_scrub: the scrub-before stubs' range is full");
    uint8_t *p = g_bcode;
    memcpy(p, code, n);
    g_bcode = (uint8_t *)(((uintptr_t)p + n + 15) & ~(uintptr_t)15);
    return p;
}
static int scrub_before_site(const scrub_site *t)
{
    static const uint8_t cb_orig[7] = { 0x51, 0x55, 0xFF, 0xD2, 0x83, 0xC4, 0x08 };
    {
        uint8_t *q = (uint8_t *)(uintptr_t)t->va, code[96], *p = code;
        if (t->kind == 0) {
            if (q[0] != 0xE8) { rh_log("scrub-before @%08x: not a call — skipped\n", t->va); return 0; }
            uint32_t tgt = t->va + 5 + *(int32_t *)(q + 1);              /* the current target (a hook stub, maybe) */
            p = emit_gate_scrub(p);
            *p++ = 0xE9; p += 4;                                           /* jmp tgt (fixed up below) */
            uint8_t *c = scrub_code(code, (size_t)(p - code));
            *(int32_t *)(c + (p - code) - 4) = (int32_t)(tgt - ((uint32_t)(uintptr_t)c + (uint32_t)(p - code)));
            *(int32_t *)(q + 1) = (int32_t)((uint32_t)(uintptr_t)c - (t->va + 5));
        } else if (t->kind == 2) {
            q -= 5;
            if (q[0] != 0x8B || q[2] != 0x04 || q[3] != 0x6A || q[4] != 0x01 || q[5] != 0xFF || (q[6] & 0xF8) != 0xD0) {
                rh_log("scrub-before @%08x: not a virtual delete — skipped\n", t->va); return 0;
            }
            p = emit_gate_scrub(p);
            memcpy(p, q, 7); p += 7;                                       /* mov r,[r+4]; push 1; call r */
            *p++ = 0xE9; p += 4;                                           /* jmp va+2 */
            uint8_t *c = scrub_code(code, (size_t)(p - code));
            *(int32_t *)(c + (p - code) - 4) = (int32_t)(t->va + 2 - ((uint32_t)(uintptr_t)c + (uint32_t)(p - code)));
            q[0] = 0xE9; *(int32_t *)(q + 1) = (int32_t)((uint32_t)(uintptr_t)c - (t->va - 5 + 5)); q[5] = 0x90; q[6] = 0x90;
        } else if (t->kind == 3) {
            q -= 5;
            if (q[0] != 0x8D || q[1] != 0x0C || q[3] != 0x8B || q[4] != 0x02 || q[5] != 0xFF || q[6] != 0xD0) {
                rh_log("scrub-before @%08x: not a virtual call — skipped\n", t->va); return 0;
            }
            p = emit_gate_scrub(p);
            memcpy(p, q, 7); p += 7;                                       /* lea ecx,[r+r]; mov eax,[edx]; call eax */
            *p++ = 0xE9; p += 4;                                           /* jmp va+2 */
            uint8_t *c = scrub_code(code, (size_t)(p - code));
            *(int32_t *)(c + (p - code) - 4) = (int32_t)(t->va + 2 - ((uint32_t)(uintptr_t)c + (uint32_t)(p - code)));
            q[0] = 0xE9; *(int32_t *)(q + 1) = (int32_t)((uint32_t)(uintptr_t)c - (t->va - 5 + 5)); q[5] = 0x90; q[6] = 0x90;
        } else if (t->kind == 5) {
            const uint8_t *c5 = q - 3, *c7 = q - 5;
            const int five = c5[0] == 0x8B && (c5[1] & 0xC0) == 0x40 && c5[2] == 0x08 && c5[3] == 0xFF && (c5[4] & 0xF8) == 0xD0;
            const int seven = c7[0] == 0x8B && (c7[1] & 0xC0) == 0x40 && c7[2] == 0x08 && c7[3] == 0x8B && (c7[4] & 0xC0) == 0xC0 &&
                              c7[5] == 0xFF && (c7[6] & 0xF8) == 0xD0;
            if (!five && !seven) { rh_log("scrub-before @%08x: not a virtual update — skipped\n", t->va); return 0; }
            const int len = five ? 5 : 7;
            uint8_t *w = q - (len - 2);
            p = emit_gate_scrub(p);
            memcpy(p, w, (size_t)len); p += len;                          /* mov r,[r+8]; (mov ecx,r;) call r */
            *p++ = 0xE9; p += 4;                                           /* jmp va+2 */
            uint8_t *c = scrub_code(code, (size_t)(p - code));
            *(int32_t *)(c + (p - code) - 4) = (int32_t)(t->va + 2 - ((uint32_t)(uintptr_t)c + (uint32_t)(p - code)));
            w[0] = 0xE9; *(int32_t *)(w + 1) = (int32_t)((uint32_t)(uintptr_t)c - ((uint32_t)(uintptr_t)w + 5));
            for (int i = 5; i < len; i++) w[i] = 0x90;
        } else if (t->kind == 6) {
            if (q[0] != 0xE9) { rh_log("scrub-before @%08x: not a tail jmp — skipped\n", t->va); return 0; }
            uint32_t tgt = t->va + 5 + *(int32_t *)(q + 1);
            p = emit_gate_scrub(p);
            *p++ = 0xE9; p += 4;                                           /* jmp tgt (fixed up below) */
            uint8_t *c = scrub_code(code, (size_t)(p - code));
            *(int32_t *)(c + (p - code) - 4) = (int32_t)(tgt - ((uint32_t)(uintptr_t)c + (uint32_t)(p - code)));
            *(int32_t *)(q + 1) = (int32_t)((uint32_t)(uintptr_t)c - (t->va + 5));
        } else if (t->kind == 7 || t->kind == 8) {
            const int len = t->kind == 7 ? 7 : 9;
            if (t->kind == 7 ? (q[0] != 0xFF || q[1] != 0x24 || q[2] != 0x85)
                             : (q[0] != 0x8B || q[1] != 0x14 || q[2] != 0x85 || q[7] != 0xFF || q[8] != 0xE2)) {
                rh_log("scrub-before @%08x: not a table jump — skipped\n", t->va); return 0;
            }
            p = emit_gate_scrub(p);
            memcpy(p, q, (size_t)len); p += len;                          /* the jump (absolute operands: no way back) */
            uint8_t *c = scrub_code(code, (size_t)(p - code));
            q[0] = 0xE9; *(int32_t *)(q + 1) = (int32_t)((uint32_t)(uintptr_t)c - (t->va + 5));
            for (int i = 5; i < len; i++) q[i] = 0x90;
        } else if (t->kind == 4) {
            static const uint8_t tail[8] = { 0x8B, 0x09, 0x8B, 0x11, 0x8B, 0x02, 0xFF, 0xE0 };
            if (memcmp(q, tail, 8)) { rh_log("scrub-before @%08x: not a virtual tail call — skipped\n", t->va); return 0; }
            p = emit_gate_scrub(p);
            memcpy(p, tail, 8); p += 8;                                    /* ...; jmp eax (no way back) */
            uint8_t *c = scrub_code(code, (size_t)(p - code));
            q[0] = 0xE9; *(int32_t *)(q + 1) = (int32_t)((uint32_t)(uintptr_t)c - (t->va + 5)); q[5] = 0x90; q[6] = 0x90; q[7] = 0x90;
        } else {
            if (memcmp(q, cb_orig, 7)) { rh_log("scrub-before @%08x: bytes differ — skipped\n", t->va); return 0; }
            p = emit_gate_scrub(p);
            memcpy(p, cb_orig, 7); p += 7;                                 /* push ecx; push ebp; call edx; add esp,8 */
            *p++ = 0xE9; p += 4;                                           /* jmp va+7 */
            uint8_t *c = scrub_code(code, (size_t)(p - code));
            *(int32_t *)(c + (p - code) - 4) = (int32_t)(t->va + 7 - ((uint32_t)(uintptr_t)c + (uint32_t)(p - code)));
            q[0] = 0xE9; *(int32_t *)(q + 1) = (int32_t)((uint32_t)(uintptr_t)c - (t->va + 5)); q[5] = 0x90; q[6] = 0x90;
        }
    }
    return 1;
}
/* GoActor's template states (src/gactor.c g_actor_sites): every call site of each state's update but the environment's
 * (genv_update, a port function) and the hand-over to state 1 (its port, called directly) */
/* state 1 0x44e870: its calls (not the environment's) and the draw's tail jmp */
static const uint32_t AS1_SITES[] = { 0x44e894u, 0x44e8a0u, 0x44e8afu, 0x44e8b6u, 0x44e8bdu, 0x44e8c4u, 0x44e8cbu, 0x44e8d2u, 0x44e8f0u, 0 };
void rh_scrub_before_install(void)
{
    if (!O.scrub_kb || strcmp(g_ed->tag, "dx9")) return;
    int n = 0;
    for (const scrub_site *t = SCRUB_BEFORE_DX9; t->va; t++) n += scrub_before_site(t);
    for (int k = 0; k < AS_N; k++)
        for (int i = 0; i < 16 && g_actor_sites[g_actor_shells[k].kind][i]; i++) {
            const uint32_t va = g_actor_shells[k].va + g_actor_sites[g_actor_shells[k].kind][i];
            const uint32_t tgt = va + 5 + *(const uint32_t *)(uintptr_t)(va + 1);
            if (tgt == 0x435a30u || tgt == 0x44e870u) continue;
            const scrub_site t = { va, *(const uint8_t *)(uintptr_t)va == 0xE9 ? 6 : 0 };
            n += scrub_before_site(&t);
        }
    for (const uint32_t *v = AS1_SITES; *v; v++) { const scrub_site t = { *v, *(const uint8_t *)(uintptr_t)*v == 0xE9 ? 6 : 0 }; n += scrub_before_site(&t); }
    rh_log("scrub: %d retail call sites zero the dead stack before the call (retail call gates)\n", n);
}
#endif
/* our own host code on the retail stack (pre_flip: logging, dumps, shots — msvcrt heap
 * pointers, system calls) leaves garbage too: zero below the caller's frame */
void __attribute__((noinline)) rh_scrub_here(void)
{
    if (!O.scrub_kb) return;
    uint32_t sp; __asm__ volatile("mov %%esp, %0" : "=r"(sp));
    if (rh_d3dpx_retail_esp() || sp < RETAIL_LO || sp >= RETAIL_HI) {   /* Present's caller (any stack: the coroutine's host stack) */   /* inside a D3D call moved to the system stack (Present): retail's stack ends at its ESP */
        uint32_t r = rh_d3dpx_retail_esp();
        if (r) scrub_pages(r, RETAIL_LO);
        return;
    }
    scrub_pages(sp - 512, 0x58800000u);   /* below this frame and scrub_pages' own, retail stack only */
}
uint64_t rh_scrub_pages(void) { return g_scrubbed_pages; }
