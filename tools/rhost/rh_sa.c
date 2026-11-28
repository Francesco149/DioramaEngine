/* rh_sa.c — the standalone (docs/plans/standalone.md step 1; OpenSummoners' --standalone, tools/rhost/rhost.c sa_veh / sa_seal,
 * rh_hooks.c sa_thunk).
 *
 * --standalone: retail_map copies the PE headers + the non-code sections only; the code range is INT3 (0xCC) but for a
 *   5-byte `jmp rel32` at the entry of every hook of the spec (replace mode only: the hybrid set, rhost.py
 *   standalone_hooks()), written here, never copied from the file. Calls by address (vtables, the script tables, callbacks)
 *   and the port's retail call gates land on a port through those thunks; anything else in the code range = INT3 →
 *   sa_veh: "STANDALONE-HIT va=… ret=… caller=…" (rhost.py resolves the names), stop. Before the first instruction:
 *   the seal (image RW, never executable; the code range RX; DEP) and <rundir>\standalone_audit.txt.
 *
 * --standalone-survey (+ --funcs FILE): the worklist in one pass. Retail's whole image is mapped and runs (a hybrid run:
 *   the same hook spec, replace mode), the hooks' entries carry the standalone's thunks too, and EVERY other function entry
 *   of FILE (IDA's) traps: on a hit the entry is counted (frame, the caller's kind and return address), its byte put back
 *   for one single-stepped instruction, then re-armed — until --survey-cap entries (default 1000), then left off. So a run
 *   ranks every retail function the standalone would still have to run, instead of stopping at the first. Caller kinds:
 *   gate (a port function's retail call gate), port (port / host code calling a retail VA directly: b_new_arr, the entry),
 *   retail (retail code: reached only while its caller is unported), stub (rhost's thunk pages), sys (a system DLL calling
 *   back), dll (the game's own DLLs — wuvorbis / vorbisfile / ogg — calling back: their code is allowed in the standalone,
 *   owner 2026-11-28; only ys6_win_dx9.exe's code is trapped, the DLLs never are). Written at the end (and on a fatal): survey.txt. The traps' exception frames land below ESP on retail's stack
 *   (as `coverage`'s): a diagnostic run, not a parity one.
 *
 * Both: every retail call gate counted by (target, host call site) → gates.txt. */
#include "rhost.h"
#include "retail_map.h"

int rh_sa_counting;
static volatile uint32_t g_gate_last;            /* the last gate's target: an INT3 there with a host return = "gate" */

/* ---- IDA's function entries (--funcs: "va size" lines) ---- */
typedef struct { uint32_t va, size; } sa_fn_t;
static sa_fn_t *g_fn; static int g_nfn;
static int fn_cmp(const void *a, const void *b) { uint32_t x = ((const sa_fn_t *)a)->va, y = ((const sa_fn_t *)b)->va; return x < y ? -1 : x > y; }
static void funcs_load(void)
{
    static int done;
    if (done || !O.funcs) return;
    done = 1;
    FILE *f = fopen(O.funcs, "r");
    if (!f) rh_fatal("--funcs %s: cannot open", O.funcs);
    int cap = 8192; g_fn = malloc(cap * sizeof *g_fn);
    unsigned va, sz;
    char line[128];
    while (fgets(line, sizeof line, f)) {
        int k = sscanf(line, "%x %u", &va, &sz);
        if (k < 1) continue;
        if (k < 2) sz = 0;
        if (g_nfn == cap) { cap *= 2; g_fn = realloc(g_fn, cap * sizeof *g_fn); }
        g_fn[g_nfn].va = va; g_fn[g_nfn++].size = sz;
    }
    fclose(f);
    qsort(g_fn, (size_t)g_nfn, sizeof *g_fn, fn_cmp);
}
static int fn_find(uint32_t va)
{
    int lo = 0, hi = g_nfn - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (g_fn[m].va == va) return m; if (g_fn[m].va < va) lo = m + 1; else hi = m - 1; }
    return -1;
}

/* ---- the entry thunks ---- */
#define SA_MAX 8192
typedef struct { uint32_t va; void *to; const char *name; } sa_thunk_t;
static sa_thunk_t g_sa[SA_MAX]; static int g_nsa;
void rh_sa_thunk(uint32_t va, void *to, const char *name)
{
    funcs_load();
    for (int i = 0; i < g_nsa; i++)
        if (g_sa[i].va == va) {
            if (g_sa[i].to != to) rh_fatal("standalone: hooks %s and %s share the entry %08x", g_sa[i].name, name, va);
            return;
        }
    if (va < RT_TEXT_LO || va + 5 > RT_TEXT_LO + RT_TEXT_SZ) rh_fatal("standalone: %s at %08x is outside the code range", name, va);
    if (g_nsa == SA_MAX) rh_fatal("standalone: more than %d thunks", SA_MAX);
    int k = fn_find(va);
    if (k >= 0 && g_fn[k].size && g_fn[k].size < 5) rh_log("standalone: WARNING the thunk of %s overruns its %u-byte function %08x\n", name, g_fn[k].size, va);
    uint8_t *e = (uint8_t *)(uintptr_t)va;
    e[0] = 0xE9; *(int32_t *)(e + 1) = (int32_t)((uint32_t)(uintptr_t)to - (va + 5));
    g_sa[g_nsa].va = va; g_sa[g_nsa].to = to; g_sa[g_nsa++].name = name;
}
static int sa_cmp(const void *a, const void *b) { uint32_t x = ((const sa_thunk_t *)a)->va, y = ((const sa_thunk_t *)b)->va; return x < y ? -1 : x > y; }
void rh_sa_thunks_done(void)
{
    qsort(g_sa, (size_t)g_nsa, sizeof *g_sa, sa_cmp);
    for (int i = 1; i < g_nsa; i++)
        if (g_sa[i].va - g_sa[i - 1].va < 5)
            rh_fatal("standalone: thunks %s %08x / %s %08x overlap", g_sa[i - 1].name, g_sa[i - 1].va, g_sa[i].name, g_sa[i].va);
    rh_log("standalone: %d entry thunks into port code\n", g_nsa);
}
static int in_thunk(uint32_t va)
{
    int lo = 0, hi = g_nsa - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (va >= g_sa[m].va && va < g_sa[m].va + 5) return 1;
        if (g_sa[m].va < va) lo = m + 1; else hi = m - 1;
    }
    return 0;
}

/* ---- the caller of a trapped entry ---- */
static uint32_t g_host_lo, g_host_hi;            /* rhost.exe's own .text (port + host code) */
static void host_range(void)
{
    if (g_host_hi) return;
    uint8_t *b = (uint8_t *)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS32 *nt = (void *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++)
        if (!memcmp(s[i].Name, ".text", 6)) { g_host_lo = (uint32_t)(uintptr_t)b + s[i].VirtualAddress; g_host_hi = g_host_lo + s[i].Misc.VirtualSize; }
}
enum { K_GATE = 1, K_PORT = 2, K_RETAIL = 4, K_STUB = 8, K_SYS = 16, K_DLL = 32 };
static const char *const KNAME[] = { "gate", "port", "retail", "stub", "sys", "dll" };
#define NKIND 6
HMODULE rh_dll_find(HMODULE m);
/* a callback from a DLL: the game's own (wuvorbis / vorbisfile / ogg: their code is allowed in the standalone, owner
 * 2026-11-28 — loaded as the game loads them; rh_dll.c maps wuvorbis) = "dll", a system one = "sys" */
static int dll_kind(uint32_t ret)
{
    MEMORY_BASIC_INFORMATION mi;
    if (!VirtualQuery((void *)(uintptr_t)ret, &mi, sizeof mi) || !mi.AllocationBase) return K_SYS;
    if (rh_dll_find((HMODULE)mi.AllocationBase)) return K_DLL;
    char p[MAX_PATH];
    if (mi.Type == MEM_IMAGE && GetModuleFileNameA((HMODULE)mi.AllocationBase, p, sizeof p)) {
        for (char *q = p; *q; q++) if (*q >= 'A' && *q <= 'Z') *q += 32;
        if (!strstr(p, "\\windows\\")) return K_DLL;
    }
    return K_SYS;
}
static int caller_kind(uint32_t at, uint32_t ret)
{
    if (ret >= RT_TEXT_LO && ret < RT_TEXT_LO + RT_TEXT_SZ) return K_RETAIL;
    if (ret >= g_host_lo && ret < g_host_hi) return at == g_gate_last ? K_GATE : K_PORT;
    if (ret >= 0x5f000000u && ret < 0x5f100000u) return K_STUB;
    return dll_kind(ret);
}
static const char *kind_name(int k) { for (int i = 0; i < NKIND; i++) if (k == 1 << i) return KNAME[i]; return "?"; }

/* ---- the gates ---- */
#define GH 16384
typedef struct { uint32_t fn, site; long n; uint32_t first; } sa_gate_t;
static sa_gate_t g_gh[GH]; static int g_ngh;
void rh_sa_gate(uint32_t fn, uint32_t site)
{
    g_gate_last = fn;
    uint32_t h = ((fn * 0x9E3779B1u) ^ (site * 0x85EBCA6Bu)) & (GH - 1);
    while (g_gh[h].n && (g_gh[h].fn != fn || g_gh[h].site != site)) h = (h + 1) & (GH - 1);
    if (!g_gh[h].n) {
        if (g_ngh >= GH * 3 / 4) return;   /* (table full: later new pairs uncounted — reported) */
        g_gh[h].fn = fn; g_gh[h].site = site; g_gh[h].first = g_frame; g_ngh++;
    }
    g_gh[h].n++;
}

/* ---- --standalone: the trap, the seal, the audit ---- */
static LONG CALLBACK sa_veh(EXCEPTION_POINTERS *e)
{
    uint32_t code = e->ExceptionRecord->ExceptionCode, at = (uint32_t)(uintptr_t)e->ExceptionRecord->ExceptionAddress;
    if (code == EXCEPTION_BREAKPOINT && at >= RT_TEXT_LO && at < RT_TEXT_LO + RT_TEXT_SZ) {
        uint32_t ret = *(uint32_t *)(uintptr_t)e->ContextRecord->Esp;
        rh_log("STANDALONE-HIT va=%08x ret=%08x caller=%s frame=%u\n", at, ret, kind_name(caller_kind(at, ret)), g_frame);
        rh_fatal("standalone: the game reached retail code at %08x (no port for it yet; return address %08x, %s) frame %u",
                 at, ret, kind_name(caller_kind(at, ret)), g_frame);
    }
    if (code == EXCEPTION_ACCESS_VIOLATION && e->ExceptionRecord->ExceptionInformation[0] == 8 && at >= 0x400000u && at < RT_IMG_HI)
        rh_fatal("standalone: execution of mapped game DATA at %08x (DEP) frame %u", at, g_frame);
    return EXCEPTION_CONTINUE_SEARCH;
}
static char g_audit[MAX_PATH];
static void sa_audit(const char *fmt, ...)
{
    FILE *f = fopen(g_audit, "a");
    if (!f) return;
    va_list ap; va_start(ap, fmt); vfprintf(f, fmt, ap); va_end(ap);
    fclose(f);
}
static void sa_seal(const char *exe_abs, const retail_image_t *img)
{
    DWORD old;
    if (!VirtualProtect((void *)(uintptr_t)0x400000u, img->size, PAGE_READWRITE, &old) ||
        !VirtualProtect((void *)(uintptr_t)RT_TEXT_LO, RT_TEXT_SZ, PAGE_EXECUTE_READ, &old))
        rh_fatal("standalone: cannot seal the image (%lu)", GetLastError());
    typedef BOOL (WINAPI *sdep_t)(DWORD);
    typedef BOOL (WINAPI *gdep_t)(HANDLE, LPDWORD, PBOOL);
    HMODULE k32 = GetModuleHandleA("kernel32.dll");
    sdep_t sdep = (sdep_t)(void *)GetProcAddress(k32, "SetProcessDEPPolicy");
    gdep_t gdep = (gdep_t)(void *)GetProcAddress(k32, "GetProcessDEPPolicy");
    BOOL set = sdep ? sdep(1 /* PROCESS_DEP_ENABLE */) : FALSE;
    DWORD depf = 0; BOOL perm = FALSE;
    if (gdep) gdep(GetCurrentProcess(), &depf, &perm);

    snprintf(g_audit, sizeof g_audit, "%s\\standalone_audit.txt", O.rundir);
    DeleteFileA(g_audit);
    sa_audit("# DioramaEngine standalone audit: every byte taken from the game's files, and the code range\n");
    sa_audit("exe %s image %08x..%08x edition %s\n", exe_abs, 0x400000u, RT_IMG_HI, g_ed->tag);
    int bad = 0;
    for (int i = 0; i < img->nr; i++) {
        const retail_range_t *r = &img->r[i];
        sa_audit("range %-8s %08x..%08x chars %08x %s\n", r->name, r->va, r->va + r->len, r->ch, r->copied ? "copied" : "CODE-not-copied");
        if (r->copied && RETAIL_SEC_CODE(r->ch)) { sa_audit("FAIL copied a code section %s\n", r->name); bad++; }
    }
    uint8_t *mark = VirtualAlloc(NULL, RT_TEXT_SZ, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    for (int i = 0; i < g_nsa; i++) {
        const uint8_t *p = (const uint8_t *)(uintptr_t)g_sa[i].va;
        int32_t rel = (int32_t)((uint32_t)(uintptr_t)g_sa[i].to - (g_sa[i].va + 5));
        if (p[0] != 0xE9 || *(const int32_t *)(p + 1) != rel) { sa_audit("FAIL thunk %08x %s altered\n", g_sa[i].va, g_sa[i].name); bad++; }
        for (int k = 0; k < 5; k++) mark[g_sa[i].va - RT_TEXT_LO + k] = 1;
        sa_audit("thunk %08x -> %08x %s\n", g_sa[i].va, (uint32_t)(uintptr_t)g_sa[i].to, g_sa[i].name);
    }
    uint32_t int3 = 0, other = 0, notcopied = 0;
    for (int r = 0; r < img->nr; r++) {
        if (img->r[r].copied) continue;
        const uint8_t *c = (const uint8_t *)(uintptr_t)img->r[r].va;
        notcopied += img->r[r].len;
        for (uint32_t i = 0; i < img->r[r].len; i++) {
            uint32_t va = img->r[r].va + i;
            if (va >= RT_TEXT_LO && va < RT_TEXT_LO + RT_TEXT_SZ && mark[va - RT_TEXT_LO]) continue;
            if (c[i] == 0xCC) int3++;
            else if (other++ < 16) sa_audit("FAIL code byte %08x = %02x\n", va, c[i]);
        }
    }
    VirtualFree(mark, 0, MEM_RELEASE);
    bad += other != 0;
    /* against the file: no 16-byte window of retail's code (all-INT3 windows aside) is present */
    uint32_t windows = 0, same = 0;
    HANDLE f = CreateFileA(exe_abs, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    HANDLE m = f != INVALID_HANDLE_VALUE ? CreateFileMappingA(f, NULL, PAGE_READONLY, 0, 0, NULL) : NULL;
    const uint8_t *v = m ? MapViewOfFile(m, FILE_MAP_READ, 0, 0, 0) : NULL;
    if (v) {
        IMAGE_NT_HEADERS32 *fn = (void *)(v + ((IMAGE_DOS_HEADER *)v)->e_lfanew);
        IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(fn);
        for (int i = 0; i < fn->FileHeader.NumberOfSections; i++) {
            if (!RETAIL_SEC_CODE(sec[i].Characteristics)) continue;
            const uint8_t *ft = v + sec[i].PointerToRawData, *mt = (const uint8_t *)(uintptr_t)(0x400000u + sec[i].VirtualAddress);
            uint32_t n = sec[i].SizeOfRawData < sec[i].Misc.VirtualSize ? sec[i].SizeOfRawData : sec[i].Misc.VirtualSize;
            for (uint32_t o = 0; o + 16 <= n; o += 16) {
                int all_cc = 1;
                for (int k = 0; k < 16; k++) if (mt[o + k] != 0xCC) { all_cc = 0; break; }
                if (all_cc) continue;
                windows++;
                if (!memcmp(mt + o, ft + o, 16)) same++;
            }
        }
        UnmapViewOfFile(v);
    } else { sa_audit("FAIL cannot re-read %s\n", exe_abs); bad++; }
    if (m) CloseHandle(m);
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    bad += same != 0;
    sa_audit("code_range %08x..%08x bytes %u (all sections not copied: %u) thunks %d (%d bytes) int3 %u other %u\n",
             RT_TEXT_LO, RT_TEXT_LO + RT_TEXT_SZ, RT_TEXT_SZ, notcopied, g_nsa, 5 * g_nsa, int3, other);
    sa_audit("retail_text_windows_compared %u identical %u\n", windows, same);
    uint32_t a = 0x400000u, xout = 0, hi = 0x400000u + img->size;
    while (a < hi) {
        MEMORY_BASIC_INFORMATION mi;
        if (!VirtualQuery((void *)(uintptr_t)a, &mi, sizeof mi)) break;
        uint32_t lo = (uint32_t)(uintptr_t)mi.BaseAddress, rhi = lo + (uint32_t)mi.RegionSize;
        if (rhi > hi) rhi = hi;
        int x = (mi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
        sa_audit("protect %08x..%08x %04lx%s\n", lo, rhi, (unsigned long)mi.Protect, x ? " exec" : "");
        if (x && (lo < RT_TEXT_LO || rhi > ((RT_TEXT_LO + RT_TEXT_SZ + 0xfffu) & ~0xfffu))) xout++;
        a = rhi;
    }
    bad += xout != 0;
    sa_audit("exec_outside_code_range %u\n", xout);
    sa_audit("dep set=%d flags=%lx permanent=%d\n", set, (unsigned long)depf, perm);
    sa_audit("verdict %s\n", bad ? "FAIL" : "OK");
    rh_log("standalone: %d thunks, code range %u bytes (%u INT3, %u other), retail code windows identical %u/%u, "
           "exec outside the code range %u, DEP %s — audit %s (%s)\n", g_nsa, RT_TEXT_SZ, int3, other, same, windows, xout,
           depf & 1 ? "on" : "off", bad ? "FAIL" : "OK", g_audit);
    if (bad) rh_fatal("standalone: the audit failed (%s)", g_audit);
}

/* ---- --standalone-survey: every unhooked entry traps (counted up to the cap) ---- */
typedef struct { uint32_t va; uint8_t orig, kinds; uint32_t n, first, ret, ret_retail, ret_port; } sv_t;
static sv_t *g_sv; static int g_nsv;
static struct { DWORD tid; int idx; } g_rearm[8];   /* per thread: the entry to re-arm after its single step */
static int sv_find(uint32_t va)
{
    int lo = 0, hi = g_nsv - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (g_sv[m].va == va) return m; if (g_sv[m].va < va) lo = m + 1; else hi = m - 1; }
    return -1;
}
static LONG CALLBACK sv_veh(EXCEPTION_POINTERS *e)
{
    CONTEXT *c = e->ContextRecord;
    uint32_t code = e->ExceptionRecord->ExceptionCode, at = (uint32_t)(uintptr_t)e->ExceptionRecord->ExceptionAddress;
    DWORD tid = GetCurrentThreadId();
    if (code == EXCEPTION_BREAKPOINT) {
        int i = sv_find(at);
        if (i < 0) return EXCEPTION_CONTINUE_SEARCH;
        sv_t *s = &g_sv[i];
        uint32_t ret = *(uint32_t *)(uintptr_t)c->Esp;
        int k = caller_kind(at, ret);
        if (!s->n) { s->first = g_frame; s->ret = ret; }
        if (k == K_RETAIL && !s->ret_retail) s->ret_retail = ret;
        if ((k == K_PORT || k == K_GATE) && !s->ret_port) s->ret_port = ret;
        s->kinds |= (uint8_t)k;
        s->n++;
        *(volatile uint8_t *)(uintptr_t)at = s->orig;
        c->Eip = at;
        if (s->n < O.survey_cap) {
            int t = 0;
            while (t < 8 && g_rearm[t].tid && g_rearm[t].tid != tid) t++;
            if (t < 8) { g_rearm[t].tid = tid; g_rearm[t].idx = i; c->EFlags |= 0x100; }
        }
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (code == EXCEPTION_SINGLE_STEP && !(c->Dr6 & 0xf))
        for (int t = 0; t < 8 && g_rearm[t].tid; t++)
            if (g_rearm[t].tid == tid && g_rearm[t].idx >= 0) {
                *(volatile uint8_t *)(uintptr_t)g_sv[g_rearm[t].idx].va = 0xCC;
                g_rearm[t].idx = -1;
                c->EFlags &= ~0x100u;
                return EXCEPTION_CONTINUE_EXECUTION;
            }
    return EXCEPTION_CONTINUE_SEARCH;
}
static void sv_arm(void)
{
    funcs_load();
    if (!g_nfn) rh_fatal("--standalone-survey needs --funcs FILE (IDA's function entries)");
    g_sv = calloc((size_t)g_nfn, sizeof *g_sv);
    int skipped = 0;
    for (int i = 0; i < g_nfn; i++) {
        uint32_t va = g_fn[i].va;
        if (va < RT_TEXT_LO || va >= RT_TEXT_LO + RT_TEXT_SZ) continue;
        if (in_thunk(va)) { skipped++; continue; }   /* a hooked entry (its thunk: the port) */
        g_sv[g_nsv++].va = va;
    }
    AddVectoredExceptionHandler(1, sv_veh);
    for (int i = 0; i < g_nsv; i++) { g_sv[i].orig = G8(g_sv[i].va); G8(g_sv[i].va) = 0xCC; }
    rh_log("standalone-survey: %d unhooked entries armed (%d hooked entries carry thunks), cap %u entries each\n", g_nsv, skipped, O.survey_cap);
}

void rh_sa_install(const char *exe_abs, const void *img)
{
    host_range();
    rh_sa_counting = 1;
    if (O.standalone) {
        AddVectoredExceptionHandler(1, sa_veh);
        sa_seal(exe_abs, (const retail_image_t *)img);
    } else if (O.survey) sv_arm();
}

void rh_sa_report(void)
{
    static int done;
    if (done || !rh_sa_counting) return;
    done = 1;
    char p[MAX_PATH];
    if (O.survey) {
        snprintf(p, sizeof p, "%s\\survey.txt", O.rundir);
        FILE *f = fopen(p, "w");
        int hit = 0;
        if (f) {
            fprintf(f, "# va entries first_frame kinds ret ret_retail ret_port (cap %u)\n", O.survey_cap);
            for (int i = 0; i < g_nsv; i++) {
                const sv_t *s = &g_sv[i];
                if (!s->n) continue;
                char kb[40] = ""; size_t o = 0;
                for (int k = 0; k < NKIND; k++) if (s->kinds & (1 << k)) o += (size_t)snprintf(kb + o, sizeof kb - o, "%s%s", o ? "," : "", KNAME[k]);
                fprintf(f, "%08x %u %u %s %08x %08x %08x\n", s->va, s->n, s->first, kb, s->ret, s->ret_retail, s->ret_port);
                hit++;
            }
            fclose(f);
        }
        rh_log("standalone-survey: %d/%d unhooked entries reached → %s\n", hit, g_nsv, p);
    }
    snprintf(p, sizeof p, "%s\\gates.txt", O.rundir);
    FILE *f = fopen(p, "w");
    long calls = 0;
    if (f) {
        fprintf(f, "# target host_site calls first_frame\n");
        for (int i = 0; i < GH; i++)
            if (g_gh[i].n) { fprintf(f, "%08x %08x %ld %u\n", g_gh[i].fn, g_gh[i].site, g_gh[i].n, g_gh[i].first); calls += g_gh[i].n; }
        fclose(f);
    }
    rh_log("standalone: %d retail call gate (target, site) pairs fired, %ld calls%s → %s\n", g_ngh, calls,
           g_ngh >= GH * 3 / 4 ? " (table full: later pairs uncounted)" : "", p);
}
