/* rh_perturb.c — --perturb FILE + `--hook perturb:NAME`: the port against retail on states no play reaches (tools/rhost/HOOKS.md §Perturbed calls).
 *
 * At a chosen hook entry of a running play (pure retail otherwise): savestate S (rh_snap.c + the retail stack, the x87 state, the
 * port's and the glue's own statics, the SEH head); then up to K attempts: S with a few dwords changed → retail's body → its outcome
 * kept; S with the same change → the port, as `replace:` calls it → every dword compared (.data, heap, devices, the D3D stream hash,
 * the caller's stack, eax / st0); then S again and the real call goes on: the play ends as a pure run ends.
 * What is changed: a single-stepped run of the body records which addresses its own instructions read (sites from FILE: tools/rhost/
 * perturb.py reads them, and the constants each is compared with, off the disassembly). An attempt that enters a block no play ever
 * ran (INT3s, FILE's O lines) becomes a parent: traced anew, changed further.
 * An attempt ends early (S goes back) on a fault, a C++ throw, a call that would reach the host (a file written, a window, a thread,
 * Present, …: ABORT_IMPORTS, rh_pt_abort), 32 MB of new heap, or the watchdog. Retail ending early: nothing to compare. */
#include "rhost.h"
#include <math.h>

volatile int rh_pt_active;                       /* between S and its return */
volatile int rh_pt_run __asm__("_rh_pt_run");    /* 1: retail's body, 2: the port's */
int rh_pt_on;
#ifndef RH_PRODUCT
extern uint8_t rh_mk0_d[], rh_mk1_d[], rh_mk0_b[], rh_mk1_b[], rh_mk0_ds[], rh_mk1_ds[];   /* (…s: -fdata-sections' own, Felghana's port) */   void rh_mk0_t(void), rh_mk1_t(void), rh_mk0_ts(void), rh_mk1_ts(void);   /* rh_mark.c: around the glue's and the port's .data / .bss */
#define ST_LO 0x58800000u
#define ST_HI 0x59000000u
#define A32(p) ((uint32_t)(uintptr_t)(p))

/* ---- the call: every register, retail's ESP, the x87 state; any end comes back to pt_go's caller ---- */
struct { uint32_t r[7], esp, to; uint32_t o[7], oesp, host; } rh_pt_c __asm__("_rh_pt_c");
uint8_t rh_pt_fi[512] __asm__("_rh_pt_fi") __attribute__((aligned(16))), rh_pt_fo[512] __asm__("_rh_pt_fo") __attribute__((aligned(16)));
static uint8_t g_fh[512] __attribute__((aligned(16)));
__asm__(".text\n.globl _rh_pt_go\n_rh_pt_go:\n pushal\n movl %esp,_rh_pt_c+68\n fxrstor _rh_pt_fi\n"
    " movl _rh_pt_c,%eax\n movl _rh_pt_c+4,%ecx\n movl _rh_pt_c+8,%edx\n movl _rh_pt_c+12,%ebx\n movl _rh_pt_c+16,%esi\n movl _rh_pt_c+20,%edi\n"
    " movl _rh_pt_c+24,%ebp\n movl _rh_pt_c+28,%esp\n jmp *_rh_pt_c+32\n"
    ".globl _rh_pt_land\n_rh_pt_land:\n movl $0,_rh_pt_run\n"
    " movl %eax,_rh_pt_c+36\n movl %ecx,_rh_pt_c+40\n movl %edx,_rh_pt_c+44\n movl %ebx,_rh_pt_c+48\n movl %esi,_rh_pt_c+52\n movl %edi,_rh_pt_c+56\n"
    " movl %ebp,_rh_pt_c+60\n movl %esp,_rh_pt_c+64\n fxsave _rh_pt_fo\n"
    ".globl _rh_pt_out\n_rh_pt_out:\n movl $0,_rh_pt_run\n cld\n fninit\n movl _rh_pt_c+68,%esp\n popal\n ret\n");
extern char rh_pt_land[] __asm__("_rh_pt_land"), rh_pt_out[] __asm__("_rh_pt_out");
void rh_pt_go(void) __asm__("_rh_pt_go");
_Static_assert(__builtin_offsetof(__typeof__(rh_pt_c), oesp) == 64 && __builtin_offsetof(__typeof__(rh_pt_c), host) == 68, "the asm knows these");

enum { E_OK, E_FAULT, E_THROW, E_TIME, E_HOST };
static volatile int g_end; static char g_why[128]; static volatile LONG g_seq; static DWORD g_t0, g_lim; static HANDLE g_main; static DWORD g_main_id;
static uint32_t g_commit;

/* called from anywhere below the running body (an import, a host layer): does not return when an attempt runs */
void rh_pt_abort(const char *why)
{
    if (!rh_pt_run || GetCurrentThreadId() != g_main_id) return;
    g_end = E_HOST; snprintf(g_why, sizeof g_why, "%s", why);
    __asm__ volatile("jmp _rh_pt_out");
}
void rh_pt_commit(uint32_t n) { if (rh_pt_run && (g_commit += n) > (32u << 20)) rh_pt_abort("heap: more than 32 MB"); }

/* imports an attempt must not reach: `cmp [rh_pt_run],0; je → jmp the old slot; push name; call rh_pt_abort` */
static const char *const ABORT_IMPORTS[] = { "WriteFileEx", "SetEndOfFile", "SetFilePointerEx", "CreateFileMappingA", "GlobalAddAtomA", "GlobalDeleteAtom", "keybd_event", "SetFocus", "AttachThreadInput", "UnregisterClassA", "CreateScalableFontResourceA", "AddFontResourceA", "RegDeleteKeyA", "RegDeleteValueA", "MiniDumpWriteDump", "FatalAppExitA", "FormatMessageA", "SetCurrentDirectoryA", "EndDialog", "DefWindowProcA", "RegCreateKeyExA", "RegSetValueExA", "DeleteFileA", "MoveFileA", "MoveFileExA", "CopyFileA", "CreateDirectoryA", "RemoveDirectoryA", "WriteFile",
    "SetFileAttributesA", "MessageBoxA", "CreateWindowExA", "DestroyWindow", "RegisterClassExA", "PeekMessageA", "GetMessageA", "DispatchMessageA",
    "SendMessageA", "PostMessageA", "PostQuitMessage", "SetWindowPos", "MoveWindow", "ShowWindow", "SetWindowTextA", "SetWindowLongA", "WaitMessage",
    "SetForegroundWindow", "CreateThread", "_beginthreadex", "ExitThread", "ResumeThread", "SuspendThread", "TerminateThread", "WaitForSingleObject",
    "WaitForMultipleObjects", "timeSetEvent", "timeKillEvent", "ExitProcess", "TerminateProcess", "CreateProcessA", "ShellExecuteA",
    "ShellExecuteExA", "LoadLibraryA", "FreeLibrary", "CoCreateInstance", "CoInitialize", "CoInitializeEx", "CoUninitialize", "CreateMutexA", "ReleaseMutex",
    "HeapCreate", "HeapDestroy", "SetUnhandledExceptionFilter", "UnhandledExceptionFilter", "ChangeDisplaySettingsA", "RaiseException", "DebugBreak",
    "InitializeCriticalSection", "DeleteCriticalSection", "TlsAlloc", "TlsFree", "FlsAlloc", "FlsFree", "Direct3DCreate9", "DirectSoundCreate8", "DirectInput8Create" };
/* reads in flight (ReadFileEx: the completion runs in a later alertable wait): an attempt would run the play's own completion and undo it, so
 * none starts while one is out */
static struct { LPOVERLAPPED ov; LPOVERLAPPED_COMPLETION_ROUTINE cr; } g_fly[16]; static int g_nfly;
static __typeof__(ReadFileEx) *g_rfx;
static VOID CALLBACK fly_done(DWORD err, DWORD n, LPOVERLAPPED ov)
{
    for (int i = g_nfly - 1; i >= 0; i--)
        if (g_fly[i].ov == ov) { LPOVERLAPPED_COMPLETION_ROUTINE cr = g_fly[i].cr; g_fly[i] = g_fly[--g_nfly]; cr(err, n, ov); return; }
}
static BOOL WINAPI fly_read(HANDLE h, LPVOID b, DWORD n, LPOVERLAPPED ov, LPOVERLAPPED_COMPLETION_ROUTINE cr)
{
    if (g_nfly == 16) rh_fatal("perturb: more than 16 reads in flight");
    g_fly[g_nfly].ov = ov; g_fly[g_nfly++].cr = cr;
    BOOL ok = g_rfx(h, b, n, ov, fly_done);
    if (!ok) { DWORD e = GetLastError(); for (int i = g_nfly - 1; i >= 0; i--) if (g_fly[i].ov == ov) { g_fly[i] = g_fly[--g_nfly]; break; } SetLastError(e); }
    return ok;
}
/* GDI objects are real (a savestate does not take them back): a few per attempt, so many per run */
static const char *const SOFT_IMPORTS[] = { "CreateFontA", "CreateCompatibleDC", "GetDC", "CreateSolidBrush", "LoadImageA" };
static uint32_t g_soft, g_soft_all;
static void __cdecl soft(const char *name) { if (++g_soft > 12 || ++g_soft_all > 5000) rh_pt_abort(name); }
static void imports_install(void)
{
    if ((g_rfx = iat_lookup("ReadFileEx"))) iat_override("ReadFileEx", fly_read);
    uint8_t *c = VirtualAlloc(NULL, 0x2000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE), *p = c;
    int n = 0;
    const size_t na = sizeof ABORT_IMPORTS / sizeof *ABORT_IMPORTS;
    for (size_t i = 0; i < na + sizeof SOFT_IMPORTS / sizeof *SOFT_IMPORTS; i++) {
        const char *nm = i < na ? ABORT_IMPORTS[i] : SOFT_IMPORTS[i - na];
        void *old = iat_lookup(nm);
        if (!old) continue;
        uint8_t *s = p;
#define B(x) (*p++ = (uint8_t)(x))
#define D(x) (*(uint32_t *)p = (uint32_t)(x), p += 4)
        B(0x83); B(0x3D); D(A32(&rh_pt_run)); B(0); B(0x74); B(i < na ? 10 : 13);   /* cmp dword [run],0; je +10 / +13 */
        B(0x68); D(A32(nm)); B(0xE8); D(A32(i < na ? (void *)rh_pt_abort : (void *)soft) - (A32(p) + 4));   /* push name; call abort / soft */
        if (i >= na) { B(0x83); B(0xC4); B(4); }                                    /* add esp,4 */
        B(0xE9); D(A32(old) - (A32(p) + 4));                                        /* jmp old */
        p = (uint8_t *)((A32(p) + 15) & ~15u);
        iat_override(nm, s); n++;
    }
    rh_log("perturb: %d imports end an attempt\n", n);
}

/* ---- FILE ---- */
typedef struct { uint32_t va, c0; int32_t disp; uint8_t sz, base, idx, scale, kind, w; uint16_t nc; } site_t;   /* base / idx: 0..7 = eax ecx edx ebx esp ebp esi edi, 8 none */
typedef struct { uint32_t va, end, c0, steal; uint16_t nc; int s0, ns, call0, ncall; int states, k; int tried; uint32_t mask; uint8_t mask_set, off;
                 long calls, att, walked, cmp, fault, thrown, timeout, host, nan, div; double ms; char why[96], fwhy[64]; } fn_t;
typedef struct { uint32_t va; uint8_t len; } call_t;
typedef struct { char k; uint32_t v, m, at; } cst_t;   /* at: the comparison, 0 = the site itself */                                                 /* 'i' integer (an order), 'e' integer (equal or not), 'x' bits, 'b' the bits m := v, 'f' float */
static site_t *S; static int NS; static fn_t *F; static int NF; static call_t *CL; static int NCL; static cst_t *K; static uint8_t *K_done, *K_bad;   /* walked: a bit per value; attempts retail did not return from */ static uint32_t NK;
static uint32_t *O_va, *O_n, *O_bad; static uint8_t *O_org, *O_seen; static int NO;
static uint32_t (*g_ro)[2]; static int g_nro;                                      /* .data nothing writes: tables, not state */
static FILE *g_out; static uint32_t g_errno; static int g_check, g_local;   /* g_local (L line): the O blocks only while their own function is tried */
static void *grow(void *p, int n, size_t s) { return n && (n & (n - 1)) ? p : realloc(p, (n ? 2 * (size_t)n : 1) * s); }
static fn_t *fn_find(uint32_t va) { int lo = 0, hi = NF - 1; while (lo <= hi) { int m = (lo + hi) / 2; if (F[m].va == va) return &F[m]; if (F[m].va < va) lo = m + 1; else hi = m - 1; } return NULL; }
static int o_find(uint32_t va) { int lo = 0, hi = NO - 1; while (lo <= hi) { int m = (lo + hi) / 2; if (O_va[m] == va) return m; if (O_va[m] < va) lo = m + 1; else hi = m - 1; } return -1; }
static void consts(char *t, uint32_t *c0, unsigned *n)
{
    *c0 = NK; *n = 0;
    for (t = strtok(t, " \r\n"); t; t = strtok(NULL, " \r\n")) { K = grow(K, (int)NK, sizeof *K); char *e; K[NK].k = t[0]; K[NK].m = 0; K[NK].v = strtoul(t + 1, &e, 16); if (*e == ':') { K[NK].m = K[NK].v; K[NK].v = strtoul(e + 1, &e, 16); } K[NK].at = *e == '@' ? strtoul(e + 1, NULL, 16) : 0; NK++; ++*n; }
}
static void load(const char *path)
{
    static char l[65536];
    FILE *f = fopen(path, "r"); if (!f) rh_fatal("--perturb: cannot read %s", path);
    while (fgets(l, sizeof l, f)) {
        unsigned a, b, c, d, e, g, h, w, st; int at = 0, x; char k;
        if (l[0] == 'F' && sscanf(l, "F %x %x %u %u %u%n", &a, &b, &c, &d, &st, &at) == 5) {   /* va end states attempts steal + the function's constants */
            F = grow(F, NF, sizeof *F); fn_t *q = &F[NF++]; memset(q, 0, sizeof *q);
            q->va = a; q->end = b; q->states = (int)c; q->k = (int)d; q->steal = st; q->s0 = NS; q->call0 = NCL; q->mask = 0xffffffffu;
            unsigned n; consts(l + at, &q->c0, &n); q->nc = (uint16_t)n;
        } else if (l[0] == 'S' && sscanf(l, "S %x %u %c %u %u %u %x %u%n", &a, &b, &k, &c, &d, &e, (unsigned *)&x, &w, &at) == 8) {
            S = grow(S, NS, sizeof *S); site_t *q = &S[NS++]; q->va = a; q->sz = (uint8_t)b; q->kind = (uint8_t)k; q->base = (uint8_t)c; q->idx = (uint8_t)d;
            q->scale = (uint8_t)e; q->disp = x; q->w = (uint8_t)w; unsigned n; consts(l + at, &q->c0, &n); q->nc = (uint16_t)n; F[NF - 1].ns++;
        } else if (l[0] == 'C' && sscanf(l, "C %x %u", &a, &b) == 2) { CL = grow(CL, NCL, sizeof *CL); CL[NCL].va = a; CL[NCL++].len = (uint8_t)b; F[NF - 1].ncall++; }
        else if (l[0] == 'X') g_check = 1;
        else if (l[0] == 'L') g_local = 1;
        else if (l[0] == 'N' && sscanf(l, "N %x", &a) == 1) g_errno = a;
        else if (l[0] == 'R' && sscanf(l, "R %x %x", &a, &b) == 2) { g_ro = grow(g_ro, g_nro, sizeof *g_ro); g_ro[g_nro][0] = a; g_ro[g_nro++][1] = b; }
        else if (l[0] == 'O' && sscanf(l, "O %x", &a) == 1) { O_va = grow(O_va, NO, 4); O_va[NO++] = a; }
        (void)g; (void)h;
    }
    fclose(f);
    K_done = calloc(NK + 1, 1); K_bad = calloc(NK + 1, 1);
    O_n = calloc(NO + 1, 4); O_bad = calloc(NO + 1, 4); O_org = calloc(NO + 1, 1); O_seen = calloc(NO + 1, 1);
    rh_log("perturb: %d functions, %d sites, %d calls, %u constants, %d never-run blocks\n", NF, NS, NCL, NK, NO);
}

/* ---- the trace: the body single-stepped, calls run through ---- */
typedef struct { uint32_t ea; int site; uint16_t used, bad; } cand_t;
#define MAXC 384
typedef struct { uint32_t ea, v; uint8_t sz; int site; } mut_t;
#define MAXM 8
typedef struct { mut_t m[MAXM]; int nm, nc; cand_t c[MAXC]; } parent_t;
#define MAXP 200
/* the walk: every site a trace passed × every constant its value is compared with, each once per play (K_done), under the parent that reached it */
typedef struct { uint32_t ea; int site, parent; } walk_t;
#define MAXW 6000
static walk_t *W; static int NW;
static parent_t *P; static int NP;
#define PCB 8192                                                                  /* a parent's instructions passed, a bit per byte of the function */
static uint8_t *g_pc; static uint8_t g_long[MAXP];                                 /* (g_long: the trace gave up: any may have been) */
static int passed(int p, uint32_t off) { return g_long[p] || off >= PCB * 8 || (g_pc[(size_t)p * PCB + off / 8] >> (off & 7) & 1); }
static struct { int on, steps; fn_t *f; parent_t *p; uint32_t tmp; uint8_t torg; uint32_t esp; } T;
static int g_hit[256], g_nhit;
static int site_find(const fn_t *f, uint32_t va, int *n)
{
    int lo = f->s0, hi = f->s0 + f->ns - 1, r = -1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (S[m].va >= va) { if (S[m].va == va) r = m; hi = m - 1; } else lo = m + 1; }
    *n = 0; if (r >= 0) while (r + *n < f->s0 + f->ns && S[r + *n].va == va) ++*n;
    return r;
}
static int call_len(const fn_t *f, uint32_t va)
{ int lo = f->call0, hi = f->call0 + f->ncall - 1; while (lo <= hi) { int m = (lo + hi) / 2; if (CL[m].va == va) return CL[m].len; if (CL[m].va < va) lo = m + 1; else hi = m - 1; } return 0; }
static uint32_t reg_of(const CONTEXT *x, int r)
{ switch (r) { case 0: return x->Eax; case 1: return x->Ecx; case 2: return x->Edx; case 3: return x->Ebx; case 4: return x->Esp; case 5: return x->Ebp; case 6: return x->Esi; case 7: return x->Edi; } return 0; }
static uint32_t g_ar[4096][2]; static int g_nar;                                    /* the arena's committed ranges at S */
static uint32_t g_keep[4096]; static int g_nkeep;                                   /* fields a kind 'k' site read in this trace: never changed */
static int kept(uint32_t ea) { for (int i = 0; i < g_nkeep; i++) if (g_keep[i] == ea) return 1; return 0; }
static int in_state(uint32_t a, int sz)
{
    if (a >= RT_DATA_LO && a + (uint32_t)sz <= RT_DATA_HI) return 1;
    if (a >= T.esp + 4 && a + (uint32_t)sz <= ST_HI && a < ST_HI) return 1;
    int lo = 0, hi = g_nar - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (a < g_ar[m][0]) hi = m - 1; else if (a >= g_ar[m][1]) lo = m + 1; else return a + (uint32_t)sz <= g_ar[m][1]; }
    return 0;
}
static int is_ptr(uint32_t v) { return (v >= RT_IMG_LO && v < RT_IMG_HI) || (v >= 0x58000000u && v < 0x5f300000u) || (v >= RH_DEV_LO && v < RH_DEV_HI) || (v >= 0x10000u && in_state(v, 1)); }
/* retail's code and .rdata are read-only while attempts run, as in a real process (a wild write there would outlive the attempt: it faults) */
static int g_sealed; extern char g_retail_hole[];
static void code8(uint32_t a, uint8_t v)
{
    DWORD o; if (g_sealed) VirtualProtect((void *)(uintptr_t)a, 1, PAGE_EXECUTE_READWRITE, &o);
    *(volatile uint8_t *)(uintptr_t)a = v;
    if (g_sealed) VirtualProtect((void *)(uintptr_t)a, 1, o, &o);
}
int rh_scrub_code(uint32_t r[2][2]);
static void seal(void)
{
    DWORD o; uint32_t r[2][2]; const uint32_t lim = A32(g_retail_hole) + 0x600000u;
    if (!VirtualProtect((void *)(uintptr_t)RT_IMG_LO, RT_DATA_LO - RT_IMG_LO, PAGE_EXECUTE_READ, &o)) rh_log("perturb: retail's code stays writable (err %lu)\n", GetLastError());
    const uint32_t g = (RT_IMG_HI + 4095u) & ~4095u;           /* the rest of the hole retail is mapped in: a guard before the host's .bss */
    if (lim > g + 4096u && !VirtualProtect((void *)(uintptr_t)g, (lim & ~4095u) - g, PAGE_NOACCESS, &o)) rh_log("perturb: no guard above retail's image (err %lu)\n", GetLastError());
    for (int i = 0, n = rh_scrub_code(r); i < n; i++) VirtualProtect((void *)(uintptr_t)r[i][0], r[i][1] - r[i][0], PAGE_EXECUTE_READ, &o);
    g_sealed = 1;
}
static int constant(uint32_t a) { int lo = 0, hi = g_nro - 1; while (lo <= hi) { int m = (lo + hi) / 2; if (a < g_ro[m][0]) hi = m - 1; else if (a >= g_ro[m][1]) lo = m + 1; else return 1; } return 0; }
static void tmp_off(void) { if (T.tmp) { code8(T.tmp, T.torg); T.tmp = 0; } }
static void step(CONTEXT *x)                                                        /* at an instruction: what it reads; a call: run through */
{
    const uint32_t ip = x->Eip;
    x->EFlags &= ~0x100u;
    if (ip < T.f->va || ip >= T.f->end || ++T.steps > 6000) {                       /* (the stolen entry bytes run in their copy) */
        if (T.steps > 6000) g_long[T.p - P] = 1;
        if (T.steps > 6000 || (ip >= RT_TEXT_LO && ip < RT_TEXT_LO + RT_TEXT_SZ) || ip == A32(rh_pt_land)) return;
        x->EFlags |= 0x100; return;
    }
    const uint32_t off = ip - T.f->va; if (off < PCB * 8) g_pc[(size_t)(T.p - P) * PCB + off / 8] |= (uint8_t)(1u << (off & 7));
    int n, s = site_find(T.f, ip, &n);
    for (int i = s; i < s + n; i++) {
        const site_t *q = &S[i];
        if (q->kind == 'r') continue;
        uint32_t ea = (uint32_t)q->disp + (q->base < 8 ? reg_of(x, q->base) : 0) + (q->idx < 8 ? reg_of(x, q->idx) * q->scale : 0);
        if (!in_state(ea, q->sz) || constant(ea)) continue;
        if (q->kind == 'k') { if (g_nkeep < 4096 && !kept(ea)) g_keep[g_nkeep++] = ea; continue; }
        if (q->nc && NW < MAXW) {
            int w = NW - 1; while (w >= 0 && W[w].parent == (int)(T.p - P) && W[w].site != i) w--;
            if (w < 0 || W[w].parent != (int)(T.p - P)) {
                uint32_t u = 0; while (u < q->nc && K_done[q->c0 + u] == 7) u++;
                if (u < q->nc) W[NW++] = (walk_t){ ea, i, (int)(T.p - P) };
            }
        }
        int k = 0; while (k < T.p->nc && T.p->c[k].ea != ea) k++;
        if (k == T.p->nc) { if (k < MAXC) T.p->c[T.p->nc++] = (cand_t){ ea, i, 0, 0 }; }
        else if (S[T.p->c[k].site].nc < q->nc || S[T.p->c[k].site].w < q->w) T.p->c[k].site = i;
    }
    int l = call_len(T.f, ip);
    if (l) { tmp_off(); T.tmp = ip + (uint32_t)l; T.torg = *(volatile uint8_t *)(uintptr_t)T.tmp; code8(T.tmp, 0xCC); return; }
    x->EFlags |= 0x100;
}
static LONG leave(EXCEPTION_POINTERS *e, int how) { g_end = how; e->ContextRecord->Eip = A32(rh_pt_out); e->ContextRecord->EFlags &= ~0x500u; return EXCEPTION_CONTINUE_EXECUTION; }
static LONG CALLBACK pt_veh(EXCEPTION_POINTERS *e)
{
    const DWORD c = e->ExceptionRecord->ExceptionCode; CONTEXT *x = e->ContextRecord;
    if (c == EXCEPTION_BREAKPOINT) {
        const uint32_t a = A32(e->ExceptionRecord->ExceptionAddress);
        if (T.tmp && a == T.tmp) { tmp_off(); x->Eip = a; x->EFlags &= ~0x100u; if (T.on) step(x); return EXCEPTION_CONTINUE_EXECUTION; }
        int i = o_find(a);
        if (i >= 0 && O_org[i]) {
            code8(a, O_org[i]); x->Eip = a; O_org[i] = 0;
            if (rh_pt_run) { if (g_nhit < 256) g_hit[g_nhit++] = i; } else { fprintf(g_out, "P %08x %u\n", a, g_frame); fflush(g_out); }
            if (T.on) step(x);
            return EXCEPTION_CONTINUE_EXECUTION;
        }
    }
    if (GetCurrentThreadId() != g_main_id || !rh_pt_active) return EXCEPTION_CONTINUE_SEARCH;
    if (c == EXCEPTION_SINGLE_STEP && !rh_pt_run) { x->EFlags &= ~0x100u; return EXCEPTION_CONTINUE_EXECUTION; }   /* (an abort under the trace) */
    if (!rh_pt_run) return EXCEPTION_CONTINUE_SEARCH;
    if (c == EXCEPTION_SINGLE_STEP) { x->EFlags &= ~0x100u; if (T.on) step(x); return EXCEPTION_CONTINUE_EXECUTION; }
    if (c == 0xE06D7363u) { snprintf(g_why, sizeof g_why, "throw"); return leave(e, E_THROW); }
    if (c == 0x406D1388u || c == DBG_PRINTEXCEPTION_C || c == 0x4001000Au || !(c & 0x80000000u)) return EXCEPTION_CONTINUE_SEARCH;
    snprintf(g_why, sizeof g_why, "%08lx at %08lx (%s %08lx)", (unsigned long)c, (unsigned long)x->Eip, e->ExceptionRecord->ExceptionInformation[0] ? "write" : "read",
             c == EXCEPTION_ACCESS_VIOLATION ? (unsigned long)e->ExceptionRecord->ExceptionInformation[1] : 0ul);
    return leave(e, E_FAULT);
}
static volatile uint32_t g_tip, g_tms;
static DWORD WINAPI dog(LPVOID u)
{
    (void)u;
    for (LONG seen = 0, t = 0;;) {
        Sleep(8);
        const LONG q = g_seq;
        if (!rh_pt_run || GetTickCount() - g_t0 < g_lim) continue;
        if (q == seen && ++t < 60) continue;                            /* (told already; again after half a second) */
        t = 0;
        SuspendThread(g_main);
        CONTEXT x; x.ContextFlags = CONTEXT_CONTROL;
        if (rh_pt_run && q == g_seq && GetThreadContext(g_main, &x)) {
            const uint32_t ip = x.Eip;
            /* in retail's code, the glue's or the port's: anywhere else (the heap, the savestates' books, a DLL) it may hold a lock or
             * have a list half written: a little later */
            const int ours = (ip >= RT_TEXT_LO && ip < RT_TEXT_LO + RT_TEXT_SZ) || (ip >= A32(rh_mk0_t) && ip < A32(rh_mk1_t)) || (ip >= A32(rh_mk0_ts) && ip < A32(rh_mk1_ts)) || GetTickCount() - g_t0 > g_lim + 8000;
            if (ours && !(ip >= A32(rh_pt_go) && ip < A32(rh_pt_out) + 40)) {
                g_tip = ip; g_tms = GetTickCount() - g_t0;          /* (no CRT call here: the suspended thread may hold its locks) */
                g_end = E_TIME; x.Eip = A32(rh_pt_out); x.EFlags &= ~0x500u; SetThreadContext(g_main, &x); seen = q;
            }
        }
        ResumeThread(g_main);
    }
    return 0;
}

/* ---- S ---- */
static int g_sid; static uint32_t g_slo; static uint8_t *g_sstk; static uint32_t g_seh, g_dep[4];
void rh_scrub_depths(uint32_t d[2], int put);
static const uint8_t Z[4096];
static void stack_put(void)
{
    uint32_t pg = g_slo; int clean = 0;
    while (pg > ST_LO && clean < 8) { pg -= 4096; if (memcmp((void *)(uintptr_t)pg, Z, 4096)) { memset((void *)(uintptr_t)pg, 0, 4096); clean = 0; } else clean++; }
    memcpy((void *)(uintptr_t)g_slo, g_sstk, ST_HI - g_slo);
}
static struct { uint8_t *lo, *hi, *copy; } g_st[3] = { { rh_mk0_d, rh_mk1_d }, { rh_mk0_b, rh_mk1_b }, { rh_mk0_ds, rh_mk1_ds } };
static void statics_put(void) { for (int i = 0; i < 3; i++) memcpy(g_st[i].lo, g_st[i].copy, (size_t)(g_st[i].hi - g_st[i].lo)); }
static const rh_pt_call *g_cl;
static uint32_t g_reg[7];                       /* the entry's registers, changed ones too: "addresses" REG_EA + i (eax ecx edx ebx esi edi ebp) */
#define REG_EA 0xffffff00u
static void put_back(void)
{
    memcpy(g_reg, g_cl->reg, sizeof g_reg);
    if (rh_snap_restore_mem(g_sid)) rh_fatal("perturb: restore");
    stack_put(); statics_put(); rh_scrub_depths(g_dep, 1); __writefsdword(0, g_seh);
}

/* ---- one run of one side ---- */
typedef struct { int end; char why[128]; uint32_t eax, edx, pop; double st0; } res_t;
/* (g_cl: above) */ static DWORD g_rlim;             /* ms retail's body may take: a second on the play's own state, then 20 times what it took there */
static uint32_t g_pr[2]; static double g_pst;
/* a read an ended attempt left behind: its completion routine (retail's) runs now, before the state goes back, never inside the play */
static void __cdecl drain(void) { while (SleepEx(0, TRUE) == WAIT_IO_COMPLETION); for (int i = 0; g_nfly && i < 50; i++) SleepEx(1, TRUE); }
static void __cdecl port_tramp(void) { g_cl->port(g_cl->ctx, g_pr, &g_pst); }
void rh_snap_seal(void);
static void go(int who, res_t *r)
{
    uint32_t here; __asm__ volatile("movl %%esp,%0" : "=r"(here));
    memset(r, 0, sizeof *r);
    memcpy(rh_pt_c.r, g_reg, sizeof rh_pt_c.r);
    if (g_cl->in[0]) for (int i = 0; i < 7; i++) *g_cl->in[i] = g_reg[i];
    const uint32_t top = *g_cl->hook_top;
    if (who == 1) { rh_pt_c.esp = g_cl->esp; rh_pt_c.to = g_cl->retail; *g_cl->hook_top = (here - 2048) & ~15u; }
    else { rh_pt_c.esp = ((here - 2048) & ~15u) - 4; rh_pt_c.to = A32(port_tramp); g_pr[0] = 0xBAD0BAD0u; g_pr[1] = 0; g_pst = 0; }
    G32(rh_pt_c.esp) = A32(rh_pt_land);
    __asm__ volatile("fxsave %0" : "=m"(g_fh));
    g_end = E_OK; g_why[0] = 0; g_commit = 0; g_soft = 0; g_lim = who == 1 ? g_rlim : 25 * g_rlim; if (T.on) g_lim = 4000;
    g_t0 = GetTickCount(); InterlockedIncrement(&g_seq);
    rh_snap_seal();
    rh_pt_run = who;
    rh_pt_go();
    __asm__ volatile("fxrstor %0" : : "m"(g_fh));
    __writefsdword(0, g_seh);
    *g_cl->hook_top = top;
    if (g_end == E_TIME) snprintf(g_why, sizeof g_why, "no return after %u ms, at %08x", g_tms, g_tip);
    r->end = g_end; memcpy(r->why, g_why, sizeof r->why);
    if (r->end != E_OK) {
        rh_pt_c.esp = ((here - 2048) & ~15u) - 4; rh_pt_c.to = A32(drain); G32(rh_pt_c.esp) = A32(rh_pt_land);
        g_t0 = GetTickCount(); InterlockedIncrement(&g_seq); rh_pt_run = 3; rh_pt_go();
        __asm__ volatile("fxrstor %0" : : "m"(g_fh)); __writefsdword(0, g_seh);
    }
    if (r->end == E_OK) {
        if (who == 1) { r->eax = rh_pt_c.o[g_cl->out]; r->edx = rh_pt_c.o[2]; r->pop = rh_pt_c.oesp - g_cl->esp - 4; }
        else { r->eax = g_pr[0]; r->edx = g_pr[1]; r->st0 = g_pst; }
        if (g_cl->fret && who == 1) { long double v; memcpy(&v, rh_pt_fo + 32, 10); r->st0 = (double)v; }
    }
}
static void poke(const mut_t *m, int n) { for (int i = 0; i < n; i++) if (m[i].ea >= REG_EA) g_reg[m[i].ea - REG_EA] = m[i].v; else memcpy((void *)(uintptr_t)m[i].ea, &m[i].v, m[i].sz); }
static void arm(int i) { if (!O_org[i]) { volatile uint8_t *q = (volatile uint8_t *)(uintptr_t)O_va[i]; O_org[i] = *q; code8(O_va[i], 0xCC); } }

typedef struct { int n, nan; int w; char s[700]; } dif_t;
static int is_nan32(uint32_t v) { return (v & 0x7f800000u) == 0x7f800000u && (v & 0x7fffffu); }
/* FILE's N line: the CRT's errno, which nothing in the game reads */
static void on_dif(uint32_t va, uint32_t was, uint32_t now, void *u)
{
    dif_t *d = u;
    if (va == g_errno) return;
    if (is_nan32(was) && is_nan32(now)) { d->nan++; return; }
    if (d->n++ < 6) d->w += snprintf(d->s + d->w, sizeof d->s - (size_t)d->w, " [%08x] r%08x p%08x", va, was, now);
}
static void on_host(const char *name, void *u) { dif_t *d = u; if (!strcmp(name, "gdi_real")) return;   /* (the real handles behind the numbers: new ones each time) */
    if (d->n++ < 8 && d->w < 600) d->w += snprintf(d->s + d->w, sizeof d->s - (size_t)d->w, " host:%s", name); }

/* S + m: both sides → 0 equal, 1 differ (d), −1 not comparable (r1 says why); hits (g_hit) = never-run blocks retail entered */
static int attempt(fn_t *f, const mut_t *m, int nm, dif_t *d, res_t *r1, int quiet)
{
    static uint8_t *rs; static uint32_t rsn;
    res_t r2;
    memset(d, 0, sizeof *d);
    int hits;
    g_nhit = 0;
    do {                                                                        /* an INT3 leaves its frame on retail's stack: once more without */
        hits = g_nhit;
        put_back(); poke(m, nm);
        go(1, r1);
    } while (g_nhit > hits && g_nhit < 256);
    if (!quiet) f->att++;
    if (r1->end) { if (!quiet) { if (r1->end == E_FAULT) { f->fault++; if (!f->fwhy[0] || !(f->fault & 63)) snprintf(f->fwhy, sizeof f->fwhy, "%s", r1->why); } else if (r1->end == E_THROW) f->thrown++; else if (r1->end == E_TIME) f->timeout++;
                       else { f->host++; if (!f->why[0]) snprintf(f->why, sizeof f->why, "%s", r1->why); } } return -1; }
    const uint32_t top = g_cl->esp + 4, n = ST_HI - top;
    if (n > rsn) { rs = realloc(rs, n); rsn = n; }
    memcpy(rs, (void *)(uintptr_t)top, n);
    const int post = rh_snap_take_mem();
    if (!post) { snprintf(r1->why, sizeof r1->why, "no savestate room"); f->host++; return -1; }
    put_back(); poke(m, nm);
    go(2, &r2);
    if (!quiet) f->cmp++;
    if (r2.end) { d->n++; d->w += snprintf(d->s + d->w, sizeof d->s - (size_t)d->w, " PORT: %s", r2.why); }
    else {
        rh_snap_diff(post, 0, 0xfffff000u, on_dif, d);
        rh_snap_host_diff(post, on_host, d);
        uint32_t lo = top + 64;                                                 /* the arguments are the callee's; a local a pointer names is not */
        for (int i = 0; i < 24; i++) { uint32_t v = i < 16 ? ((uint32_t *)(g_sstk + (top - g_slo)))[i] : i - 16 < 3 ? g_cl->reg[i - 16] : 0; if (v > top && v < lo) lo = v & ~3u; }
        if (g_cl->decl) lo = top + 4u * (uint32_t)g_cl->nstk;
        if (lo < top + g_cl->pops) lo = top + g_cl->pops;                       /* (a struct by value is the callee's too) */
        for (uint32_t a = lo; a < ST_HI; a += 4) { uint32_t v; memcpy(&v, rs + (a - top), 4); if (v != G32(a)) on_dif(a, v, G32(a), d); }
        if (g_cl->decl) {
            if ((r1->eax ^ r2.eax) & g_cl->mask) { d->n++; d->w += snprintf(d->s + d->w, sizeof d->s - (size_t)d->w, " result r%08x p%08x (mask %x)", r1->eax, r2.eax, g_cl->mask); }
            if ((r1->edx ^ r2.edx) & g_cl->edx_mask) { d->n++; d->w += snprintf(d->s + d->w, sizeof d->s - (size_t)d->w, " edx r%08x p%08x", r1->edx, r2.edx); }
            r2.eax = 0xBAD0BAD0u;
        } else if ((r2.eax & ~0xffu) == 0xBAD0BA00u) f->mask &= 0xff;                   /* the port wrote al only */
        else if (r2.eax < 0x100u && !((r1->eax ^ r2.eax) & 0xff)) r2.eax = r1->eax;   /* a bool: retail's upper bytes are junk */
        if (r2.eax != 0xBAD0BAD0u) {
            if (!f->mask_set || !nm) {                                          /* what of eax retail defines: learnt on states of the play */
                uint32_t x = r1->eax ^ r2.eax; if (x & f->mask) f->mask = !(x & 0xffff) ? f->mask & 0xffff : !(x & 0xff) ? f->mask & 0xff : 0;
                f->mask_set = 1;
            }
            if ((r1->eax ^ r2.eax) & f->mask) { d->n++; d->w += snprintf(d->s + d->w, sizeof d->s - (size_t)d->w, " eax r%08x p%08x", r1->eax, r2.eax); }
        }
        if (g_cl->fret && memcmp(&r1->st0, &r2.st0, 8) && !(isnan(r1->st0) && isnan(r2.st0))) { d->n++; d->w += snprintf(d->s + d->w, sizeof d->s - (size_t)d->w, " st0 r%.17g p%.17g", r1->st0, r2.st0); }
        if (r1->pop != g_cl->pops) { d->n++; d->w += snprintf(d->s + d->w, sizeof d->s - (size_t)d->w, " popped %u, the row says %u", r1->pop, g_cl->pops); }
    }
    rh_snap_free(post);
    f->nan += d->nan != 0;
    return d->n ? 1 : 0;
}

/* ---- the choice of changes ---- */
static uint64_t g_rng;
static uint32_t rnd(uint32_t n) { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 7; g_rng ^= g_rng << 17; return (uint32_t)((g_rng >> 16) % (n ? n : 1)); }
static uint32_t rd(uint32_t a, int sz) { uint32_t v = 0; if (a >= REG_EA) return g_reg[a - REG_EA]; memcpy(&v, (void *)(uintptr_t)a, (size_t)(sz > 4 ? 4 : sz)); return v; }
static uint32_t f2u(float x) { uint32_t v; memcpy(&v, &x, 4); return v; }
static float u2f(uint32_t v) { float x; memcpy(&x, &v, 4); return x; }
static int floaty(uint32_t v) { uint32_t e = v >> 23 & 255; return e > 90 && e < 160 && (v & 0x7fffff) != 0x7fffff; }
static int choose(const fn_t *f, parent_t *p, mut_t *o)                         /* one change of parent p (memory = S + p's) */
{
    uint32_t tot = 0;
#define WT(c) (1 + 64u * S[(c)->site].w / (1 + (c)->used / 4u + 4u * (c)->bad))
    for (int i = 0; i < p->nc; i++) tot += WT(&p->c[i]);
    if (!tot) return -1;
    uint32_t x = rnd(tot); int i = 0;
    while (i < p->nc - 1 && x >= WT(&p->c[i])) { x -= WT(&p->c[i]); i++; }
    cand_t *c = &p->c[i]; const site_t *s = &S[c->site];
    const int sz = s->sz > 4 ? 4 : s->sz; const uint32_t cur = rd(c->ea, sz);
    c->used++;
    o->ea = c->ea; o->sz = (uint8_t)sz; o->site = c->site;
    if (sz == 4 && !(s->kind == 'f' && floaty(cur)) && is_ptr(cur)) { if (rnd(4)) return 0; o->v = 0; return 1; }
    int fl = s->kind == 'f' || (s->kind == 'i' && sz == 4 && !s->nc && floaty(cur));
    uint32_t v = 0; const uint32_t r = rnd(100); const cst_t *k = NULL;
    if (s->nc && r < 60) k = &K[s->c0 + rnd(s->nc)];
    else if (f->nc && r < 72) { k = &K[f->c0 + rnd(f->nc)]; if ((k->k == 'f') != fl) k = NULL; }
    if (k) {
        v = k->v;
        if (k->k == 'b') v = (cur & ~k->m) | v;
        else if (k->k == 'x') { v = rnd(2) ? cur ^ v : v; }
        else if (k->k == 'f') { float q = u2f(v); switch (rnd(5)) { case 0: q = nextafterf(q, 1e30f); break; case 1: q = nextafterf(q, -1e30f); break; case 2: q += 1.0f; break; case 3: q -= 1.0f; break; } v = f2u(q); fl = 1; }
        else { switch (rnd(4)) { case 0: v++; break; case 1: v--; break; } if (fl && s->kind == 'f') v = f2u((float)(int32_t)v); }
    } else if (r < 82 && p->nc > 1) {                                           /* another field's value, or beside it */
        const cand_t *q = &p->c[rnd((uint32_t)p->nc)]; v = rd(q->ea, sz); if (sz == 4 && is_ptr(v) && !fl) return 0;
        if (fl) { if (!floaty(v)) return 0; v = f2u(u2f(v) + (float)((int)rnd(3) - 1)); } else v += rnd(3) - 1;
    } else if (fl) { static const float G[] = { 0, 1, -1, 0.5f, 2, 10, 100, 1000, -100, 0.01f }; float q = u2f(cur); uint32_t t = rnd(14); v = f2u(t < 10 ? G[t] : t == 10 ? -q : t == 11 ? q * 2 : t == 12 ? q * 0.5f : q + 1); }
    else { static const uint32_t G[] = { 0, 1, 2, 3, 4, 5, 0xffffffffu, 8, 16, 10 }; uint32_t t = rnd(14); v = t < 10 ? G[t] : t < 12 ? cur + 1 : cur - 1; }
    if (sz < 4) v &= (1u << (8 * sz)) - 1;
    if (v == cur) return 0;
    o->v = v;
    return 1;
}
/* value n (0..2) of constant k for a field that holds cur: 1, or 0 = none such */
static int walk_value(const site_t *s, const cst_t *k, int n, uint32_t cur, uint32_t *o)
{
    const int sz = s->sz > 4 ? 4 : s->sz; uint32_t v = k->v;
    const int fl = s->kind == 'f';
    if (sz == 4 && !fl && is_ptr(cur) && (n || v)) return 0;
    if (k->k == 'e') { if (n > 1 || (n && v)) return 0; v += (uint32_t)n; }                /* (zero or not: 0, 1) */
    else if (k->k == 'i') v += n == 1 ? 1u : n == 2 ? 0xffffffffu : 0;
    else if (k->k == 'b') { if (n) return 0; v = (cur & ~k->m) | v; }
    else if (k->k == 'x') { if (n > 1) return 0; v = n ? cur & ~v : cur | v; }
    else { float q = u2f(v); if (n) q = nextafterf(q, n == 1 ? 1e30f : -1e30f); v = f2u(q); }
    if (fl && k->k != 'f') v = f2u((float)(int32_t)v);
    if (sz < 4) v &= (1u << (8 * sz)) - 1;
    *o = v;
    return v != cur;
}
static void say(const fn_t *f, char kind, const mut_t *m, int nm, const char *txt)
{
    put_back();
    fprintf(g_out, "%c %08x %s f%u #%ld from %08x |", kind, f->va, g_cl->name, g_frame, f->att, G32(g_cl->esp));
    for (int i = 0; i < nm; i++) fprintf(g_out, " %08x:%u@%08x %x>%x", m[i].ea, m[i].sz, S[m[i].site].va, rd(m[i].ea, m[i].sz), m[i].v);
    fprintf(g_out, " |%s\n", txt); fflush(g_out);
}
static void trace(fn_t *f, parent_t *p)
{
    res_t r;
    p->nc = 0; g_nkeep = 0; const int w0 = NW; memset(g_pc + (size_t)(p - P) * PCB, 0, PCB); g_long[p - P] = 0;
    put_back(); poke(p->m, p->nm);
    memset(&T, 0, sizeof T); T.on = 1; T.f = f; T.p = p; T.esp = g_cl->esp;
    /* the first step's trap: the flag goes in through popf */
    extern volatile uint32_t rh_pt_tf __asm__("_rh_pt_tf");
    uint32_t to = g_cl->retail; rh_pt_call c = *g_cl; const rh_pt_call *old = g_cl; extern char rh_pt_tfgo[] __asm__("_rh_pt_tfgo");
    rh_pt_tf = to; c.retail = A32(rh_pt_tfgo); g_cl = &c;
    go(1, &r);
    g_cl = old; T.on = 0; tmp_off();
    if (g_nkeep) {
        int n = 0; for (int i = 0; i < p->nc; i++) if (!kept(p->c[i].ea)) p->c[n++] = p->c[i];
        p->nc = n; n = w0; for (int i = w0; i < NW; i++) if (!kept(W[i].ea)) W[n++] = W[i];
        NW = n;
    }
    if (g_cl->in[0])                                                              /* the registers the call comes with */
        for (int i = f->s0; i < f->s0 + f->ns && S[i].va == f->va; i++)
            if (S[i].kind == 'r') {
                if (NW < MAXW) W[NW++] = (walk_t){ REG_EA + S[i].base, i, (int)(p - P) };
                if (p->nc < MAXC) p->c[p->nc++] = (cand_t){ REG_EA + S[i].base, i, 0, 0 };
            }
}
volatile uint32_t rh_pt_tf __asm__("_rh_pt_tf");
__asm__(".text\n.globl _rh_pt_tfgo\n_rh_pt_tfgo:\n pushfl\n orl $0x100,(%esp)\n popfl\n jmp *_rh_pt_tf\n");

static uint32_t g_seen_d[4096]; static int g_nseen;                              /* (function, site) of the divergences told */
static int told(uint32_t key) { for (int i = 0; i < g_nseen; i++) if (g_seen_d[i] == key) return 1; if (g_nseen < 4096) g_seen_d[g_nseen++] = key; return 0; }

/* one attempt and what follows from it: new blocks, the divergence reduced and told, a parent for the attempts to come → attempt()'s verdict */
static int judge(fn_t *f, parent_t *p, mut_t *m, int nm, dif_t *d, int *kmax, int walk)
{
    res_t r; int x = attempt(f, m, nm, d, &r, 0), nh = g_nhit, fresh = 0; int hit[256]; memcpy(hit, g_hit, sizeof hit);
    if (x < 0 && !walk) { for (int k = p->nm; k < nm; k++) for (int j = 0; j < p->nc; j++) if (p->c[j].ea == m[k].ea) p->c[j].bad += r.end == E_TIME ? 8 : 1; }
    for (int k = 0; k < nh; k++) {
        const int i = hit[k];
        if (x < 0) { arm(i); if (!O_seen[i]) O_seen[i] = 1; continue; }    /* retail did not come back: seen, not compared */
        if (x) O_bad[i]++; else O_n[i]++;
        if (O_n[i] + O_bad[i] == 1) fresh = 1;
        if (O_n[i] < 3 && O_bad[i] < 8) arm(i);
    }
    if (x > 0) {
        f->div++;
        for (int k = 0; k < nm && nm > 1; ) {                            /* fewer changes that still differ */
            mut_t t[MAXM]; int nt = 0; for (int j = 0; j < nm; j++) if (j != k) t[nt++] = m[j];
            dif_t *e = malloc(sizeof *e); res_t r3;
            if (attempt(f, t, nt, e, &r3, 1) > 0) { memcpy(m, t, sizeof t); nm = nt; *d = *e; } else k++;
            for (int j = 0; j < g_nhit; j++) arm(g_hit[j]);
            free(e);
        }
        uint32_t key = f->va; for (int k = 0; k < nm; k++) { key = key * 16777619u ^ S[m[k].site].va; if (walk) key = key * 16777619u ^ m[k].v; }
        if (f->div < 400 && !told(key)) { char t[760]; snprintf(t, sizeof t, " %d:%s", d->n, d->s); say(f, 'D', m, nm, t); }
    }
    if (fresh && x == 0 && nm > p->nm && NP < MAXP && nm < MAXM) {
        parent_t *c = &P[NP++]; memset(c, 0, sizeof *c); memcpy(c->m, m, (size_t)nm * sizeof *m); c->nm = nm; trace(f, c);
        if (kmax && *kmax < 4 * f->k) *kmax += f->k / 4;
    }
    return x;
}
static void walk(fn_t *f, dif_t *d, DWORD b0)
{
    for (int w = 0; w < NW && GetTickCount() - b0 < 9000; w++) {
        const site_t *s = &S[W[w].site]; const int sz = s->sz > 4 ? 4 : s->sz; parent_t *p = &P[W[w].parent];
        for (uint32_t c = s->c0; c < s->c0 + s->nc; c++) {
            if (K[c].at && !passed(W[w].parent, K[c].at - f->va)) continue;       /* its comparison lies elsewhere: under the parent that gets there */
            for (int n = 0; n < 3; n++) {
                if (K_done[c] & 1 << n) continue;
                mut_t m[MAXM], o; int nm = p->nm, j = 0; memcpy(m, p->m, sizeof m);
                put_back(); poke(m, nm);
                o.ea = W[w].ea; o.sz = (uint8_t)sz; o.site = W[w].site;
                if (!walk_value(s, &K[c], n, rd(o.ea, sz), &o.v)) { K_done[c] |= (uint8_t)(1 << n); continue; }
                while (j < nm && m[j].ea != o.ea) j++;
                if (j == MAXM) continue;
                m[j] = o; if (j == nm) nm++;
                f->walked++;
                if (judge(f, p, m, nm, d, NULL, 1) >= 0 || ++K_bad[c] >= 6) K_done[c] |= (uint8_t)(1 << n);
                if (GetTickCount() - b0 > 9000) return;
            }
        }
    }
}

int rh_pt_wants(uint32_t va, uint32_t esp)
{
    if (rh_pt_active || !rh_pt_on || esp < ST_LO || esp >= ST_HI || GetCurrentThreadId() != g_main_id || rh_in_retail_fiber()) return 0;
    fn_t *f = fn_find(va);
    if (!f || f->off || f->tried >= f->states) return 0;
    ++f->calls;
    if (g_nfly) return 0;
    static const uint32_t AT[] = { 1, 10, 100, 1000, 4000, 16000, 64000, 256000, 1000000 };   /* the calls tried: far apart */
    return f->tried < 9 && f->calls >= (long)AT[f->tried];
}
/* FILE's X line (perturb.py --check): after a function's attempts every tracked byte must be what it was */
int rh_snap_tracked(uint32_t (*r)[2], int max); uint32_t rh_snap_audit(uint32_t *first);
static uint64_t sum_all(uint64_t *per, uint32_t (*r)[2], int *n)
{
    uint64_t h = 1469598103934665603ull;
    *n = rh_snap_tracked(r, 4096);
    for (int i = 0; i < *n; i++) { uint64_t q = 1469598103934665603ull; for (const uint64_t *p = (const uint64_t *)(uintptr_t)r[i][0]; p < (const uint64_t *)(uintptr_t)r[i][1]; p++) { q ^= *p; q *= 1099511628211ull; } if (i < 64) per[i] = q; h = (h ^ q) * 1099511628211ull; }
    return h;
}
void rh_pt_call_hook(const rh_pt_call *cl)
{
    static uint32_t cr[2][4096][2]; uint64_t cs[2][64]; int cn[2]; uint64_t ch = 0;
    fn_t *f = fn_find(cl->va);
    dif_t *d = malloc(sizeof *d); res_t r;
    LARGE_INTEGER q0, q1, qf; QueryPerformanceCounter(&q0); QueryPerformanceFrequency(&qf);
    if (!g_sealed) seal();
    f->tried++;
    fprintf(g_out, "B %08x %s %u\n", f->va, cl->name, g_frame); fflush(g_out);   /* a run that dies here names it */
    __asm__ volatile("fxsave %0" : "=m"(rh_pt_fi));
    if (cl->fpu) { static uint8_t was[512] __attribute__((aligned(16))); memcpy(was, rh_pt_fi, 512);
                   __asm__ volatile("frstor %1\n\tfxsave %0\n\tfxrstor %2" : "=m"(rh_pt_fi) : "m"(*(const uint8_t (*)[108])cl->fpu), "m"(was)); }
    rh_pt_active = 1; g_cl = cl; T.esp = cl->esp;
    if (!rh_snap_anchored() || rh_snap_dirty() > 700) if (rh_snap_anchor()) rh_fatal("perturb: no savestate (--headless?)");
    g_seh = __readfsdword(0); rh_scrub_depths(g_dep, 0);
    uint32_t pg = cl->esp & ~0xfffu, lo = pg; int clean = 0;
    while (pg > ST_LO && clean < 8) { pg -= 4096; if (memcmp((void *)(uintptr_t)pg, Z, 4096)) { lo = pg; clean = 0; } else clean++; }
    g_slo = lo; g_sstk = realloc(g_sstk, ST_HI - lo); memcpy(g_sstk, (void *)(uintptr_t)lo, ST_HI - lo);
    for (int i = 0; i < 3; i++) memcpy(g_st[i].copy, g_st[i].lo, (size_t)(g_st[i].hi - g_st[i].lo));
    g_nar = rh_heap_ranges(g_ar, 4096);
    if (!(g_sid = rh_snap_take_mem())) rh_fatal("perturb: no savestate");
    g_rng = 0x9e3779b97f4a7c15ull ^ ((uint64_t)f->va << 20) ^ (uint64_t)f->tried * 0x100000001b3ull;
    if (g_check) ch = sum_all(cs[0], cr[0], &cn[0]);
    g_rlim = 2000; const DWORD b0 = GetTickCount();
    if (g_local) for (int i = 0; i < NO; i++) if (O_va[i] >= f->va + 20u && O_va[i] < f->end && O_n[i] < 3) arm(i);
    int b = attempt(f, NULL, 0, d, &r, 0);
    g_rlim = (GetTickCount() - b0) * 10; if (g_rlim < 60) g_rlim = 60; if (g_rlim > 1000) g_rlim = 1000;
    if (b) {                                                                     /* the play's own state: a row this mode cannot judge */
        if (b > 0) say(f, 'U', NULL, 0, d->s); else say(f, 'U', NULL, 0, r.why);
        if (b > 0) f->off = 1;
    } else {
        if (g_local) for (int i = 0; i < g_nhit; i++) O_n[g_hit[i]]++;                 /* the play's own blocks: every block is an O line */
        NP = 1; NW = 0; memset(&P[0], 0, sizeof P[0]); trace(f, &P[0]);
        walk(f, d, b0);
        const long was = f->att; int kmax = f->k; long tries = 0;
        while (f->att - was < kmax && ++tries < 8l * kmax && P[0].nc && GetTickCount() - b0 < 12000) {
            parent_t *p = &P[NP > 1 && rnd(3) ? NP - 1 - (int)rnd(NP < 4 ? (uint32_t)NP : 4) : (int)rnd((uint32_t)NP)];
            if (!p->nc) continue;
            mut_t m[MAXM]; int nm = p->nm; memcpy(m, p->m, sizeof m);
            put_back(); poke(m, nm);
            for (int k = 1 + (rnd(3) == 0); k > 0 && nm < MAXM; k--) {
                mut_t o; if (choose(f, p, &o) <= 0) continue;
                int j = 0; while (j < nm && m[j].ea != o.ea) j++;
                m[j] = o; if (j == nm) nm++;
            }
            if (nm == p->nm && !memcmp(m, p->m, sizeof m)) continue;
            judge(f, p, m, nm, d, &kmax, 0);
        }
    }
    put_back();
    if (g_check && sum_all(cs[1], cr[1], &cn[1]) != ch) {
        fprintf(g_out, "X %08x %s f%u: the state is not back:", f->va, cl->name, g_frame);
        for (int i = 0; i < cn[1] && i < 64; i++) if (i >= cn[0] || cs[0][i] != cs[1][i] || cr[0][i][1] != cr[1][i][1]) fprintf(g_out, " %08x..%08x (was ..%08x)", cr[1][i][0], cr[1][i][1], i < cn[0] ? cr[0][i][1] : 0);
        uint32_t a = 0, k = rh_snap_audit(&a); fprintf(g_out, " %u written pages missed (%08x)\n", k, a); fflush(g_out);
    }
    rh_snap_free(g_sid);
    if (g_local) for (int i = 0; i < NO; i++) if (O_org[i] && O_va[i] >= f->va && O_va[i] < f->end) { code8(O_va[i], O_org[i]); O_org[i] = 0; }
    if (cl->fpu) __asm__ volatile("fxrstor %0" : : "m"(g_fh)); else __asm__ volatile("fxrstor %0" : : "m"(rh_pt_fi));
    rh_pt_active = 0; free(d);
    QueryPerformanceCounter(&q1); f->ms += (double)(q1.QuadPart - q0.QuadPart) * 1000.0 / (double)qf.QuadPart;
}
int rh_pt_steal(uint32_t va) { fn_t *f = rh_pt_on ? fn_find(va) : NULL; return f ? (int)f->steal : 0; }
int rh_pt_knows(uint32_t va) { return rh_pt_on && fn_find(va) != NULL; }

void rh_pt_install(const char *file)
{
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\perturb.txt", O.rundir);
    if (!O.headless) rh_fatal("--perturb needs --headless");
    /* a call through an altered table lands in the heap: it must fault there, not run data as code (the run then hung: 0x52aa40, 0x51a1b0) */
    BOOL (WINAPI *dep)(DWORD) = (BOOL (WINAPI *)(DWORD))(void *)GetProcAddress(GetModuleHandleA("kernel32"), "SetProcessDEPPolicy");
    rh_log("perturb: data never runs: %s\n", dep && dep(1) ? "yes" : "NO");
    g_out = fopen(p, "w"); if (!g_out) rh_fatal("--perturb: cannot write %s", p);
    load(file);
    /* guards behind the retail stack and the device region: a copy run wild there would reach the savestates' own memory */
    if (!VirtualAlloc((void *)(uintptr_t)ST_HI, 0x100000, MEM_RESERVE, PAGE_NOACCESS)) rh_log("perturb: no guard above the stack (err %lu)\n", GetLastError());
    VirtualAlloc((void *)(uintptr_t)RH_DEV_HI, 0x100000, MEM_RESERVE, PAGE_NOACCESS);
    P = calloc(MAXP, sizeof *P); W = calloc(MAXW, sizeof *W); g_pc = calloc(MAXP, PCB);
    size_t st = 0;
    for (int i = 0; i < 3; i++) {
        if (g_st[i].hi < g_st[i].lo) rh_fatal("perturb: the statics' marks are out of order (%d)", i);
        g_st[i].copy = malloc((size_t)(g_st[i].hi - g_st[i].lo) + 1); st += (size_t)(g_st[i].hi - g_st[i].lo);
    }
    g_main_id = GetCurrentThreadId(); DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &g_main, 0, FALSE, DUPLICATE_SAME_ACCESS);
    AddVectoredExceptionHandler(1, pt_veh);
    imports_install();
    CloseHandle(CreateThread(NULL, 0, dog, NULL, 0, NULL));
    if (!g_local) for (int i = 0; i < NO; i++) arm(i);
    rh_pt_on = 1;
    rh_log("perturb: the port's and the glue's statics %u KB\n", (unsigned)(st >> 10));
}
void rh_pt_report(void)
{
    if (!rh_pt_on) return;
    long att = 0, cmp = 0, div = 0, bl = 0; double ms = 0; int nf = 0;
    for (int i = 0; i < NF; i++) {
        fn_t *f = &F[i]; if (!f->tried) continue;
        fprintf(g_out, "F %08x states=%d att=%ld walk=%ld cmp=%ld fault=%ld throw=%ld time=%ld host=%ld nan=%ld div=%ld off=%d ms=%.0f mask=%x %s | %s\n", f->va, f->tried, f->att, f->walked, f->cmp,
                f->fault, f->thrown, f->timeout, f->host, f->nan, f->div, f->off, f->ms, f->mask, f->why, f->fwhy);
        att += f->att; cmp += f->cmp; div += f->div; ms += f->ms; nf++;
    }
    for (int i = 0; i < NO; i++) if (O_n[i] || O_bad[i] || O_seen[i]) { fprintf(g_out, "O %08x %u %u\n", O_va[i], O_n[i], O_bad[i]); bl += O_n[i] != 0; }
    fclose(g_out);
    rh_log("hook-result perturb functions=%d attempts=%ld compared=%ld divergent=%ld blocks=%ld ms=%.0f\n", nf, att, cmp, div, bl, ms);
}
#else
void rh_pt_abort(const char *why) { (void)why; }
void rh_pt_commit(uint32_t n) { (void)n; }
int rh_pt_wants(uint32_t va, uint32_t esp) { (void)va; (void)esp; return 0; }
void rh_pt_call_hook(const rh_pt_call *c) { (void)c; }
int rh_pt_steal(uint32_t va) { (void)va; return 0; }
int rh_pt_knows(uint32_t va) { (void)va; return 0; }
#endif
