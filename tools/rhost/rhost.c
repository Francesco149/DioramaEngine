/* rhost — run retail Ys VI (ys6_win_dx9.exe) inside this process, deterministically.
 * Ported from OpenSummoners' / openrecet's tools/rhost (2026-10-13/14) to an MSVC 2008, Direct3D 9,
 * DirectInput8, DirectSound8, two-thread (main + sound) engine paced by QueryPerformanceCounter.
 *
 *   rhost.exe --exe ys6_win_dx9.exe --game <gamedir> --run <rundir> [options]
 *
 * Determinism (always on unless noted):
 *   clock   ONE virtual clock, advanced only at IDirect3DDevice9::Present: exactly 1/60 s per
 *           Present (QPC in units of --qpf/60, timeGetTime/GetTickCount = floor(ms)). The engine's
 *           pacer (FUN_004dd060) measures QPC*60/freq ⇒ exactly 1.0 frame per Present ⇒ one logic
 *           tick per rendered frame, no float residue. After 2000 clock reads without a Present
 *           the clock creeps 1 ms per read (busy-wait breaker; a pure function of the call
 *           sequence). Wall-clock dates come from the same clock.
 *   threads the sound thread (FUN_004d59b0, created via _beginthreadex → CreateThread) runs as a
 *           fiber on the main thread: one loop iteration per frame boundary (its SleepEx yields);
 *           timeSetEvent callbacks fire on the main thread when virtual time passes their period
 *           (rh_thread.c)                                                       [--no-fiber: real]
 *   window  the WndProc sees no OS activation/timer/paint/input messages; one synthetic
 *           WM_ACTIVATEAPP(1) when the game window is shown; FindWindowA (single-instance probe)
 *           finds nothing; off-screen, never activated (--quiet, default)
 *   arena   retail heap = fixed-address deterministic allocator (rh_heap.c)       [--no-arena]
 *   overlay game dir read-only; writes copy-on-write to the run dir; the user's AppData/saves,
 *           steam_api.dll and Galaxy.dll whited out (retail fopen-probes them: no Steam/Galaxy)
 *   cookie  the /GS security cookie (0x511b89 mixes pid/tid/time) stays at its default
 *   input   fake DirectInput8 keyboard fed by the trace (rh_dinput.c); a virtual pad only when the trace declares one
 *   sound   fake DirectSound8, play cursors on the virtual clock, silent (rh_sound.c)
 * Output: <rundir>\rhost.log; last line "RESULT ..." (key=value, parsed by rhost.py). */
#include <winsock2.h>
#include "rhost.h"

#ifdef RHOST_PERTURB_LAYOUT
/* test knob (build.sh RHOST_CFLAGS=-DRHOST_PERTURB_LAYOUT): shift every host function by 4 KB —
 * the state hash must not change (nothing retail stores may point into host code or data) */
__attribute__((used, noinline)) void rh_layout_pad(void) { __asm__ volatile(".fill 4096, 1, 0x90"); }
#endif
rh_opts_t O;
volatile uint32_t g_frame;
FILE *g_log;
static FILE *g_logf;
static char g_gamedir_abs[MAX_PATH];
static int g_finished;
uint32_t RT_TEXT_LO, RT_TEXT_SZ, RT_DATA_LO, RT_DATA_HI, RT_IMG_HI;

/* ---- editions ---- */
static const rh_edition_t EDITIONS[] = {
    ED_EDITION,   /* one per build: ed.h */
};
const rh_edition_t *g_ed;

void rh_log(const char *fmt, ...)
{
    va_list ap;
    if (rh_pt_run) return;               /* an attempt (rh_perturb.c): its calls say nothing */
    va_start(ap, fmt); vfprintf(stdout, fmt, ap); va_end(ap); fflush(stdout);
    if (g_logf) { va_start(ap, fmt); vfprintf(g_logf, fmt, ap); va_end(ap); fflush(g_logf); }
}
void rh_fatal(const char *fmt, ...)
{
    static volatile LONG once;
    char b[512]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    rh_pt_abort(b);
    if (InterlockedExchange(&once, 1)) {   /* a second fatal while the first one's box is up (its modal loop dispatches the
                                            * game window's messages back into port code): logged, out at once — one box */
        rh_log("FATAL (again, while reporting the first) %s\n", b);
        ExitProcess(3);
    }
    rh_sa_report();   /* --standalone / --standalone-survey: what was counted so far */
    rh_log("FATAL %s\nRESULT status=fatal frame=%u\n", b, g_frame);
#ifdef RH_PRODUCT
    if (g_ed && G32(g_ed->hwnd_slot[0]))   /* the box's modal loop dispatches the game window's messages: DefWindowProc's now */
        SetWindowLongPtrA((HWND)(uintptr_t)G32(g_ed->hwnd_slot[0]), GWLP_WNDPROC, (LONG_PTR)DefWindowProcA);
    rh_product_error(b);
#endif
    ExitProcess(3);
}

/* ---- IAT + call-site patching (retail image only) ---- */
static IMAGE_IMPORT_DESCRIPTOR *imports(void)
{
    IMAGE_NT_HEADERS32 *nt = (void *)(0x400000 + ((IMAGE_DOS_HEADER *)0x400000)->e_lfanew);
    return (void *)(0x400000 + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
}
static uint32_t *iat_slot(const char *name)
{
    for (IMAGE_IMPORT_DESCRIPTOR *d = imports(); d->Name; d++) {
        IMAGE_THUNK_DATA32 *ilt = (void *)(0x400000 + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk));
        IMAGE_THUNK_DATA32 *iat = (void *)(0x400000 + d->FirstThunk);
        for (; ilt->u1.AddressOfData; ilt++, iat++)
            if (!(ilt->u1.Ordinal & IMAGE_ORDINAL_FLAG32) &&
                !strcmp((char *)((IMAGE_IMPORT_BY_NAME *)(0x400000 + ilt->u1.AddressOfData))->Name, name))
                return (uint32_t *)&iat->u1.Function;
    }
    return NULL;
}
void iat_override(const char *name, void *fn)
{
    uint32_t *s = iat_slot(name);
    if (!s) rh_fatal("iat_override: retail does not import %s", name);
    *s = (uint32_t)(uintptr_t)fn;
}
int iat_try(const char *name, void *fn) { uint32_t *s = iat_slot(name); if (s) *s = (uint32_t)(uintptr_t)fn; return s != NULL; }
void *iat_lookup(const char *name) { uint32_t *s = iat_slot(name); return s ? (void *)(uintptr_t)*s : NULL; }
void *iat_override_ord(const char *dll, int ord, void *fn)
{
    for (IMAGE_IMPORT_DESCRIPTOR *d = imports(); d->Name; d++) {
        if (_stricmp((const char *)(0x400000 + d->Name), dll)) continue;
        IMAGE_THUNK_DATA32 *ilt = (void *)(0x400000 + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk));
        IMAGE_THUNK_DATA32 *iat = (void *)(0x400000 + d->FirstThunk);
        for (; ilt->u1.AddressOfData; ilt++, iat++)
            if ((ilt->u1.Ordinal & IMAGE_ORDINAL_FLAG32) && (int)(ilt->u1.Ordinal & 0xffff) == ord) {
                void *old = (void *)(uintptr_t)iat->u1.Function;
                iat->u1.Function = (uint32_t)(uintptr_t)fn;
                return old;
            }
    }
    return NULL;
}
static uint8_t *g_stub_top;
#define STUB_LO 0x5f000000u
/* host CODE retail may keep a pointer to (the CRT caches EncodePointer's address per thread) lives
 * on this fixed RWX page: its address must not move when rhost is rebuilt */
static void stub_page(void)
{
    if (!g_stub_top) {
        g_stub_top = VirtualAlloc((void *)(uintptr_t)STUB_LO, 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        if (g_stub_top != (uint8_t *)(uintptr_t)STUB_LO) rh_fatal("cannot map the stub page at %08x", STUB_LO);
    }
}
void *rh_fixed_code(const void *code, size_t n)
{
    stub_page();
    uint8_t *p = g_stub_top;
    if ((uintptr_t)p + n > STUB_LO + 0x10000u) rh_fatal("the stub page at %08x is full", STUB_LO);
    memcpy(p, code, n);
    g_stub_top = (uint8_t *)(((uintptr_t)p + n + 15) & ~(uintptr_t)15);
    return p;
}
int redirect_calls(uint32_t va, void *hook)
{
    int n = 0;
    for (uint8_t *p = (uint8_t *)(uintptr_t)RT_TEXT_LO, *e = p + RT_TEXT_SZ - 5; p < e; p++) {
        if (*p != 0xE8) continue;
        uint32_t tgt = (uint32_t)(uintptr_t)p + 5 + *(int32_t *)(p + 1);
        if (tgt != va) continue;
        *(int32_t *)(p + 1) = (int32_t)((uint32_t)(uintptr_t)hook - ((uint32_t)(uintptr_t)p + 5));
        n++;
    }
    return n;
}
/* tail calls `jmp va` (E9 rel32) in retail's code: the stack there is the jumping function's caller's call site */
int redirect_jumps(uint32_t va, void *hook)
{
    int n = 0;
    for (uint8_t *p = (uint8_t *)(uintptr_t)RT_TEXT_LO, *e = p + RT_TEXT_SZ - 5; p < e; p++) {
        if (*p != 0xE9) continue;
        uint32_t tgt = (uint32_t)(uintptr_t)p + 5 + *(int32_t *)(p + 1);
        if (tgt != va) continue;
        *(int32_t *)(p + 1) = (int32_t)((uint32_t)(uintptr_t)hook - ((uint32_t)(uintptr_t)p + 5));
        n++;
    }
    return n;
}
int redirect_calls_chain(uint32_t va, void *hook)
{
    int n = redirect_calls(va, hook);
    if (g_stub_top)
        for (uint8_t *p = (uint8_t *)(uintptr_t)STUB_LO; p + 5 <= g_stub_top; p++) {
            if (*p != 0xE9) continue;
            uint32_t tgt = (uint32_t)(uintptr_t)p + 5 + *(int32_t *)(p + 1);
            if (tgt != va) continue;
            *(int32_t *)(p + 1) = (int32_t)((uint32_t)(uintptr_t)hook - ((uint32_t)(uintptr_t)p + 5));
            n++;
        }
    return n;
}
void rh_patch_vtbl(void *obj, int slot, void *fn, void **orig)
{
    void **vt = *(void ***)obj;
    if (vt[slot] == fn) return;
    DWORD old; VirtualProtect(&vt[slot], 4, PAGE_READWRITE, &old);
    if (orig) *orig = vt[slot];
    vt[slot] = fn;
    VirtualProtect(&vt[slot], 4, old, &old);
}

/* ---- fixed-address host objects (fake COM objects, command line, environment) ---- */
#define FIXED_LO 0x5f080000u
#define FIXED_SZ 0x10000u
static uint8_t *g_fixed_top;
int rh_fixed_range(uint32_t *lo, uint32_t *hi);
void *rh_fixed_alloc(size_t n)
{
    if (!g_fixed_top) {
        g_fixed_top = VirtualAlloc((void *)(uintptr_t)FIXED_LO, FIXED_SZ, MEM_RESERVE | MEM_COMMIT | rh_ww(), PAGE_READWRITE);
        if (g_fixed_top != (uint8_t *)(uintptr_t)FIXED_LO) rh_fatal("cannot map the fixed object page at %08x", FIXED_LO);
    }
    uint8_t *p = g_fixed_top;
    g_fixed_top += (n + 15) & ~(size_t)15;
    if (g_fixed_top > (uint8_t *)(uintptr_t)(FIXED_LO + FIXED_SZ)) rh_fatal("fixed object page exhausted");
    return memset(p, 0, n);
}
int rh_fixed_range(uint32_t *lo, uint32_t *hi)
{
    if (!g_fixed_top) return 0;
    *lo = FIXED_LO; *hi = ((uint32_t)(uintptr_t)g_fixed_top + 0xfffu) & ~0xfffu;
    return 1;
}

/* ---- fixed-address main stack (TEB bounds set: SEH rejects records outside them) ---- */
#define MAIN_STACK_LO 0x58000000u
#define MAIN_STACK_HI 0x59000000u
#define STACK_GUARD   0x10000u
static void stacks_init(void)
{
    if (VirtualAlloc((void *)(uintptr_t)MAIN_STACK_LO, MAIN_STACK_HI - MAIN_STACK_LO, MEM_RESERVE, PAGE_READWRITE) != (void *)(uintptr_t)MAIN_STACK_LO)
        rh_fatal("cannot reserve the fixed stack at %08x (err %lu)", MAIN_STACK_LO, GetLastError());
    if (!VirtualAlloc((void *)(uintptr_t)(MAIN_STACK_LO + STACK_GUARD), MAIN_STACK_HI - MAIN_STACK_LO - STACK_GUARD, MEM_COMMIT, PAGE_READWRITE))
        rh_fatal("cannot commit the fixed stack (err %lu)", GetLastError());
}
static uint32_t __attribute__((noinline)) call_on_stack(void *fn, void *arg, uint32_t lo, uint32_t top)
{
    NT_TIB *tib = (NT_TIB *)NtCurrentTeb();
    void *ob = tib->StackBase, *ol = tib->StackLimit; struct _EXCEPTION_REGISTRATION_RECORD *oe = tib->ExceptionList;
    tib->StackBase = (void *)(uintptr_t)MAIN_STACK_HI; tib->StackLimit = (void *)(uintptr_t)(lo + STACK_GUARD);
    tib->ExceptionList = (void *)(uintptr_t)0xffffffffu;
    uint32_t r;
    __asm__ volatile(
        "movl %%esp, %%esi\n\t"
        "movl %3, %%esp\n\t"
        "pushl %2\n\t"
        "call *%1\n\t"
        "movl %%esi, %%esp\n\t"
        : "=a"(r) : "r"(fn), "r"(arg), "r"(top - 64) : "esi", "ecx", "edx", "memory", "cc");
    tib->StackBase = ob; tib->StackLimit = ol; tib->ExceptionList = oe;
    return r;
}

/* ---- the virtual clock ----
 * tick = Presents completed. QPC = base + tick·(qpf/60) + creep·(qpf/1000); ms = base +
 * tick·1000/60 + creep. Integer formulas: the pacer's Δqpc·60/qpf is exactly 1.0 per Present.
 * A trace's {"fps"} lines make a Present last 1/fps s from their frame on (rh_trace_time). */
#define VMS_BASE 1000000u
static uint32_t g_calls_since_present, g_creep_ms;
#define CREEP_AFTER 2000u
static void clock_read(void)
{
    if (++g_calls_since_present > CREEP_AFTER) g_creep_ms++;
}
uint64_t rh_vqpc(void)
{
    if (O.live) { LARGE_INTEGER q; QueryPerformanceCounter(&q); return (uint64_t)q.QuadPart; }   /* the product: real time */
    return (uint64_t)VMS_BASE * (O.qpf / 1000u) + rh_trace_time(g_frame, O.qpf) + (uint64_t)g_creep_ms * (O.qpf / 1000u);
}
uint32_t rh_vms(void) { if (O.live) return timeGetTime(); return VMS_BASE + (uint32_t)rh_trace_time(g_frame, 1000u) + g_creep_ms; }
void rh_clock_save(uint32_t s[4]) { s[0] = g_frame; s[1] = g_calls_since_present; s[2] = g_creep_ms; s[3] = 0; }
void rh_clock_restore(const uint32_t s[4]) { g_calls_since_present = s[1]; g_creep_ms = s[2]; }

static BOOL WINAPI my_QueryPerformanceCounter(LARGE_INTEGER *c) { clock_read(); c->QuadPart = (LONGLONG)rh_vqpc(); return TRUE; }
static BOOL WINAPI my_QueryPerformanceFrequency(LARGE_INTEGER *f) { f->QuadPart = O.qpf; return TRUE; }
static DWORD WINAPI my_timeGetTime(void) { clock_read(); return rh_vms(); }
static DWORD WINAPI my_GetTickCount(void) { clock_read(); return rh_vms(); }
static void vtime(SYSTEMTIME *t)
{
    uint32_t ms = rh_vms() - VMS_BASE, s = ms / 1000u;
    memset(t, 0, sizeof *t); t->wYear = 2018; t->wMonth = 4; t->wDay = 12; t->wDayOfWeek = 4;
    t->wHour = (WORD)(12 + (s / 3600) % 12); t->wMinute = (WORD)((s / 60) % 60); t->wSecond = (WORD)(s % 60);
    t->wMilliseconds = (WORD)(ms % 1000u);
}
static void WINAPI my_GetLocalTime(SYSTEMTIME *t) { vtime(t); }
static void WINAPI my_GetSystemTime(SYSTEMTIME *t) { vtime(t); }
static void WINAPI my_GetSystemTimeAsFileTime(FILETIME *f) { SYSTEMTIME t; vtime(&t); SystemTimeToFileTime(&t, f); }
static DWORD WINAPI my_GetTimeZoneInformation(TIME_ZONE_INFORMATION *z) { memset(z, 0, sizeof *z); return TIME_ZONE_ID_UNKNOWN; }
static MMRESULT WINAPI my_timeGetDevCaps(LPTIMECAPS c, UINT n) { if (c && n >= sizeof *c) { c->wPeriodMin = 1; c->wPeriodMax = 1000000; } return TIMERR_NOERROR; }
static MMRESULT WINAPI my_timePeriod(UINT p) { (void)p; return TIMERR_NOERROR; }

/* ---- process identity the CRT copies into retail memory at startup ---- */
static char *g_cmdline, *g_envA;
static WCHAR *g_envW;
static LPSTR WINAPI my_GetCommandLineA(void) { return g_cmdline; }
static LPCH WINAPI my_GetEnvironmentStrings(void) { return g_envA; }
static LPWCH WINAPI my_GetEnvironmentStringsW(void) { return g_envW; }
static BOOL WINAPI my_FreeEnvironmentStringsA(LPCH p) { (void)p; return TRUE; }
static BOOL WINAPI my_FreeEnvironmentStringsW(LPWCH p) { (void)p; return TRUE; }
static VOID WINAPI my_GetStartupInfoA(LPSTARTUPINFOA si) { memset(si, 0, sizeof *si); si->cb = sizeof *si; si->wShowWindow = SW_SHOWNORMAL; }
static HANDLE WINAPI my_GetStdHandle(DWORD n) { (void)n; return INVALID_HANDLE_VALUE; }
static HMODULE WINAPI my_GetModuleHandleA(LPCSTR n) { return n ? GetModuleHandleA(n) : (HMODULE)0x400000; }
static DWORD WINAPI my_GetModuleFileNameA(HMODULE h, LPSTR buf, DWORD n)
{
    if (!h || h == (HMODULE)0x400000) { snprintf(buf, n, "%s\\" ED_EXE, g_gamedir_abs); return (DWORD)strlen(buf); }
    return GetModuleFileNameA(h, buf, n);
}
/* last in the vectored chain: log every exception nothing before it handled (retail's own SEH may still catch it) —
 * the first a run did not expect is usually the root of a later crash (savestate restores, hooks) */
static volatile LONG g_faults;   /* logged below: the watchdog waits a minute at most after one */
static LONG CALLBACK fault_veh(EXCEPTION_POINTERS *e)
{
    static int n;
    DWORD c = e->ExceptionRecord->ExceptionCode;
    if (c == 0x406D1388u || c == 0xE06D7363u || c == DBG_PRINTEXCEPTION_C || c == 0x4001000Au) return EXCEPTION_CONTINUE_SEARCH;   /* names, C++, debug prints */
    InterlockedIncrement(&g_faults);
    if (n++ < 8) {
        CONTEXT *x = e->ContextRecord;
        rh_log("exception %08lx at eip %08lx (%s %08lx) esp %08lx eax %08lx ecx %08lx edx %08lx ebx %08lx esi %08lx edi %08lx ebp %08lx frame %u\n",
               (unsigned long)c, x->Eip, e->ExceptionRecord->ExceptionInformation[0] ? "write" : "read",
               (unsigned long)e->ExceptionRecord->ExceptionInformation[1], x->Esp, x->Eax, x->Ecx, x->Edx, x->Ebx, x->Esi, x->Edi, x->Ebp, g_frame);
        const uint32_t *sp = (const uint32_t *)x->Esp;
        char b[32 * 9 + 1]; int o = 0;
        for (int i = 0; i < 32 && !IsBadReadPtr(sp + i, 4); i++) o += snprintf(b + o, sizeof b - o, " %08x", sp[i]);
        const uint8_t *ip = (const uint8_t *)(uintptr_t)x->Eip;
        if (!IsBadReadPtr(ip, 16)) { char h[64]; int q = 0; for (int i = 0; i < 16; i++) q += snprintf(h + q, sizeof h - (size_t)q, " %02x", ip[i]); rh_log("exception code%s\n", h); }
        if (o) rh_log("exception stack%s\n", b);   /* return addresses: retail 0x401000.., ours in the .map */
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
static LPTOP_LEVEL_EXCEPTION_FILTER WINAPI my_SetUnhandledExceptionFilter(LPTOP_LEVEL_EXCEPTION_FILTER f)
{ SetUnhandledExceptionFilter(f); return NULL; }
static BOOL WINAPI my_IsDebuggerPresent(void) { return FALSE; }   /* WinMain branches on it */
static void WINAPI my_GlobalMemoryStatus(LPMEMORYSTATUS m)
{
    memset(m, 0, sizeof *m); m->dwLength = sizeof *m; m->dwMemoryLoad = 25;
    m->dwTotalPhys = m->dwAvailPhys = 0x7ff00000u; m->dwTotalPageFile = m->dwAvailPageFile = 0x7ff00000u;
    m->dwTotalVirtual = 0xfffe0000u; m->dwAvailVirtual = 0xc0000000u;
}
static BOOL WINAPI my_GetDiskFreeSpaceA(LPCSTR root, LPDWORD spc, LPDWORD bps, LPDWORD freec, LPDWORD totc)
{
    (void)root;
    if (spc) *spc = 8;
    if (bps) *bps = 512;
    if (freec) *freec = 0x01000000u;
    if (totc) *totc = 0x04000000u;
    return TRUE;
}
/* the user name: "rhost", or a scenario's {"user"} (--user-hex) in the ANSI code page retail sees (unmappable → '?', as
 * the A function converts) */
static UINT vacp(void) { return O.acp ? O.acp : GetACP(); }
static BOOL WINAPI my_GetUserNameA(LPSTR buf, LPDWORD n)
{
    char u[256] = "rhost";
    if (rh_user_w()) WideCharToMultiByte(vacp(), 0, rh_user_w(), -1, u, sizeof u, NULL, NULL);
    DWORD need = (DWORD)strlen(u) + 1;
    if (!n || *n < need) { if (n) *n = need; SetLastError(ERROR_INSUFFICIENT_BUFFER); return FALSE; }
    memcpy(buf, u, need); *n = need; return TRUE;
}
/* --acp: a box whose ANSI code page is N (932: a Japanese Windows): the code page queries and every CP_ACP / CP_THREAD_ACP
 * conversion retail (and the ports, through retail's IAT slots) makes; the OEM code page the one such a system has */
static UINT WINAPI my_GetACP(void) { return O.acp; }
static UINT WINAPI my_GetOEMCP(void) { return O.acp == 932 || O.acp == 936 || O.acp == 949 || O.acp == 950 ? O.acp : 437; }
static UINT acp_of(UINT cp) { return cp == CP_ACP || cp == CP_THREAD_ACP ? O.acp : cp == CP_OEMCP ? my_GetOEMCP() : cp; }
static int WINAPI my_WideCharToMultiByte(UINT cp, DWORD fl, LPCWCH w, int nw, LPSTR m, int nm, LPCCH d, LPBOOL u)
{ return WideCharToMultiByte(acp_of(cp), fl, w, nw, m, nm, d, u); }
static int WINAPI my_MultiByteToWideChar(UINT cp, DWORD fl, LPCCH m, int nm, LPWSTR w, int nw)
{ return MultiByteToWideChar(acp_of(cp), fl, m, nm, w, nw); }
/* single-instance: an unnamed mutex, and FindWindowA never finds another instance (parallel
 * runs and a human playing the real game must not collide) */
static HANDLE WINAPI my_CreateMutexA(LPSECURITY_ATTRIBUTES sa, BOOL own, LPCSTR name)
{
    HANDLE h = CreateMutexA(sa, own, NULL);
    const int dup = name && !strcmp(name, "MutexYs6Game") && !strcmp(rh_trace_running(), "mutex");
    if (dup) rh_log("CreateMutexA(%s): owned already\n", name);
    SetLastError(dup ? ERROR_ALREADY_EXISTS : 0);
    return h;
}
/* --sstp-host: the SSTP host's mutex "sakura" exists (SSTP's detection 0x4ba200 and its send 0x4ba240 find it; the handle: a
 * fresh unnamed event, only ever closed); else every named mutex is absent */
static HANDLE WINAPI my_OpenMutexA(DWORD a, BOOL i, LPCSTR n)
{
    (void)a; (void)i;
    if (O.sstp_host && n && !strcmp(n, "sakura")) { rh_log("OpenMutexA(sakura): the virtual SSTP host (frame %u)\n", g_frame); return CreateEventA(NULL, TRUE, FALSE, NULL); }
    SetLastError(ERROR_FILE_NOT_FOUND); return NULL;
}
#define OTHER_GAME ((HWND)(uintptr_t)0x7ffe)   /* the running game's window ({"running"}): no real window has this handle */
static HWND WINAPI my_FindWindowA(LPCSTR c, LPCSTR t)
{
    (void)t;
    const char *how = rh_trace_running();
    if (HIWORD((uintptr_t)c) && !strcmp(c, "Falcom") && (!strcmp(how, "window") || !strcmp(how, "iconic"))) { rh_log("FindWindowA(Falcom): a running game\n"); return OTHER_GAME; }
    return NULL;
}
static BOOL WINAPI my_IsIconic(HWND w) { return w == OTHER_GAME ? !strcmp(rh_trace_running(), "iconic") : IsIconic(w); }
/* what retail sends out of the process (the error report's MessageBoxA, a refused process start, the SSTP request): appended
 * to <rundir>\outbox\<name> — rhost.py fetches the dir, its hashes are a scenario's "outbox" (expected.json) */
void rh_outbox(const char *name, const void *data, size_t n)
{
    char p[MAX_PATH];
    snprintf(p, sizeof p, "%s\\outbox", O.rundir);
    CreateDirectoryA(p, NULL);
    snprintf(p, sizeof p, "%s\\outbox\\%s", O.rundir, name);
    FILE *f = fopen(p, "ab");
    if (!f) rh_fatal("outbox: cannot write %s", p);
    fwrite(data, 1, n, f);
    fclose(f);
}
static void outbox_line(const char *name, const char *a, const char *b)
{
    rh_outbox(name, a, strlen(a));
    rh_outbox(name, "\n", 1);
    if (b) { rh_outbox(name, b, strlen(b)); rh_outbox(name, "\n", 1); }
}
static int WINAPI my_MessageBoxA(HWND h, LPCSTR text, LPCSTR cap, UINT t)
{
    (void)h;
    rh_log("MessageBoxA [%s] %s (frame %u)\n", cap ? cap : "", text ? text : "", g_frame);
    char k[64]; snprintf(k, sizeof k, "type %08x", (unsigned)t);
    outbox_line("messagebox.txt", cap ? cap : "(null)", text ? text : "(null)");
    outbox_line("messagebox.txt", k, NULL);
    return rh_trace_msgbox();
}
/* --sstp-host: WSOCK32 (retail imports it by ordinal) — one virtual socket; a connect to 127.0.0.1:9801 succeeds, what is
 * sent is kept (outbox\sstp.txt), the reply is "SSTP/1.4 200 OK" then the end; nothing reaches the network */
#define RH_SOCK 0x5354u
static int g_sock_rx;
static int WINAPI ws_startup(WORD v, LPWSADATA d) { if (d) { memset(d, 0, sizeof *d); d->wVersion = v; d->wHighVersion = 0x0202; } rh_log("WSAStartup(%04x) (frame %u)\n", v, g_frame); return 0; }
static int WINAPI ws_cleanup(void) { return 0; }
static SOCKET WINAPI ws_socket(int af, int type, int proto) { rh_log("socket(%d, %d, %d)\n", af, type, proto); g_sock_rx = 0; return RH_SOCK; }
static unsigned long WINAPI ws_inet_addr(const char *cp) { return cp && !strcmp(cp, "127.0.0.1") ? 0x0100007fu : INADDR_NONE; }
static struct hostent *WINAPI ws_gethost(const char *n) { rh_log("gethostbyname(%s): none\n", n ? n : ""); return NULL; }
static u_short WINAPI ws_htons(u_short v) { return (u_short)(v << 8 | v >> 8); }
static int WINAPI ws_connect(SOCKET s, const struct sockaddr *a, int n)
{
    const struct sockaddr_in *i = (const struct sockaddr_in *)a;
    const int ok = s == RH_SOCK && n == 16 && i->sin_family == 2 && i->sin_addr.s_addr == 0x0100007fu && i->sin_port == ws_htons(9801);
    rh_log("connect(%08lx:%u) = %s\n", (unsigned long)i->sin_addr.s_addr, ws_htons(i->sin_port), ok ? "the SSTP host" : "refused");
    return ok ? 0 : SOCKET_ERROR;
}
static int WINAPI ws_send(SOCKET s, const char *b, int n, int fl) { (void)s; (void)fl; rh_outbox("sstp.txt", b, (size_t)n); rh_log("send: %d bytes to the SSTP host\n", n); return n; }
static int WINAPI ws_recv(SOCKET s, char *b, int n, int fl)
{
    (void)s; (void)fl;
    static const char r[] = "SSTP/1.4 200 OK\r\nCharset: SJIS\r\n\r\n";
    if (g_sock_rx) return 0;
    g_sock_rx = 1;
    const int k = (int)sizeof r - 1 < n ? (int)sizeof r - 1 : n;
    memcpy(b, r, (size_t)k);
    return k;
}
static int WINAPI ws_shutdown(SOCKET s, int how) { (void)s; (void)how; return 0; }
static int WINAPI ws_close(SOCKET s) { (void)s; return 0; }
static void sstp_host_install(void)
{
    static const struct { int ord; void *fn; } t[] = {
        { 115, ws_startup }, { 116, ws_cleanup }, { 23, ws_socket }, { 10, ws_inet_addr }, { 52, ws_gethost }, { 9, ws_htons },
        { 4, ws_connect }, { 19, ws_send }, { 16, ws_recv }, { 22, ws_shutdown }, { 3, ws_close } };
    for (size_t k = 0; k < sizeof t / sizeof *t; k++)
        if (!iat_override_ord("WSOCK32.dll", t[k].ord, t[k].fn)) rh_fatal("--sstp-host: no WSOCK32 ordinal %d import", t[k].ord);
    rh_log("sstp: the virtual SSTP host (mutex \"sakura\", 127.0.0.1:9801)\n");
}
/* registry: a fresh machine — every key absent (D3D LoadDebugRuntime probe, …) */
static LONG WINAPI my_RegOpenKeyExA(HKEY k, LPCSTR sub, DWORD o, REGSAM s, PHKEY out)
{ (void)k; (void)o; (void)s; if (out) *out = NULL; rh_log("registry: RegOpenKeyExA(%s) -> not found\n", sub ? sub : ""); return ERROR_FILE_NOT_FOUND; }
static LONG WINAPI my_RegCreateKeyExA(HKEY k, LPCSTR sub, DWORD r, LPSTR c, DWORD o, REGSAM s, LPSECURITY_ATTRIBUTES sa, PHKEY out, LPDWORD disp)
{ (void)k; (void)r; (void)c; (void)o; (void)s; (void)sa; (void)disp; if (out) *out = NULL; rh_log("registry: RegCreateKeyExA(%s) -> refused\n", sub ? sub : ""); return ERROR_ACCESS_DENIED; }
/* ShellExecute-likes / crash reporter: never spawn processes */
static BOOL WINAPI my_CreateProcessA(LPCSTR a, LPSTR c, LPSECURITY_ATTRIBUTES p, LPSECURITY_ATTRIBUTES t, BOOL i, DWORD f, LPVOID e, LPCSTR d, LPSTARTUPINFOA si, LPPROCESS_INFORMATION pi)
{
    /* the screenshot 0x430410 hands its pixels to `config.exe -s` (a separate Falcom program, through the mapping
     * "ys6_win_share") and waits for its done flag: emulated in-process (rh_handles.c rh_config_shot) */
    if (!a && c && !strcmp(c, ED_CONFIG_SHOT) && rh_config_shot()) {
        if (pi) { pi->hProcess = pi->hThread = NULL; pi->dwProcessId = pi->dwThreadId = 0; }
        rh_log("CreateProcessA(%s): emulated (frame %u)\n", c, g_frame);
        return TRUE;
    }
    (void)p; (void)t; (void)i; (void)f; (void)e; (void)d; (void)si; (void)pi; rh_log("CreateProcessA(%s) refused (frame %u)\n", c ? c : "", g_frame);
    outbox_line("createprocess.txt", a ? a : "(null)", c ? c : "(null)");   /* the crash reporter's config.exe -o -v"…" */
    SetLastError(ERROR_ACCESS_DENIED); return FALSE; }

/* COM (DirectShow movie playback, FUN_00425d80 / Object_425A10): logged, passed through */
static HRESULT WINAPI my_CoCreateInstance(REFCLSID c, LPUNKNOWN o, DWORD ctx, REFIID i, LPVOID *out)
{
    HRESULT r = CoCreateInstance(c, o, ctx, i, out);
    rh_log("CoCreateInstance({%08lx-%04x-%04x-…}, iid {%08lx-…}) = %08lx (frame %u)\n", (unsigned long)c->Data1, c->Data2, c->Data3,
           (unsigned long)i->Data1, (unsigned long)r, g_frame);
    return r;
}

/* the /GS cookie: keep the default (0xBB40E64E) — the CRT mixes pid/tid/time into it */
/* ---- CPUID: retail's helper 0x4ece20 (leaves 0, 1, 2, 0x80000000..6 from 0x4ed790 / 0x4ecea0 / 0x4ed520) answers the
 * REFERENCE machine's values (the Windows box, measured 2026-11-18 by --d3d-probe), not the host's: its max leaf, brand
 * string and cache words land in retail globals (0x5e6be6..0x5e6c1c), and leaf 1's EBX carries the APIC id of whichever
 * core runs the thread. Its `mov eax,[ebp+0Ch]; cpuid` (5 bytes at 0x4ece24) becomes a call to a register-only lookup
 * on the fixed stub page (stack footprint: one return address below retail's ESP, a fixed value). An unlisted leaf
 * runs the real cpuid and is counted (RESULT cpuid_miss). The CRT's own SSE2 test (0x5019ec) reads one bit every
 * x86 with SSE2 sets: left alone. */
static const uint32_t CPUID_REF[][5] = {   /* leaf, eax, ebx, ecx, edx */
#include "rh_cpuid_ref.h"
    { 0xffffffffu, 0, 0, 0, 0 } };
static uint32_t g_cpuid_miss, g_cpuid_last_miss;
/* the same answers for the port's 0x4ece20 (src/gcpu.c g_gcpu_hw; rh_gcpu.inc): no retail code, no stub */
void rh_cpuid_ref(uint32_t leaf, uint32_t out[4])
{
    if (O.live) {   /* the product: this machine's own answers, as retail's helper gets them */
        uint32_t a, b, c, d;
        __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(leaf), "c"(0));
        out[0] = a; out[1] = b; out[2] = c; out[3] = d;
        return;
    }
    for (size_t i = 0; CPUID_REF[i][0] != 0xffffffffu; i++)
        if (CPUID_REF[i][0] == leaf) { memcpy(out, &CPUID_REF[i][1], 16); return; }
    g_cpuid_miss++; g_cpuid_last_miss = leaf;
    uint32_t a, b, c, d;
    __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(leaf), "c"(0));
    out[0] = a; out[1] = b; out[2] = c; out[3] = d;
}
/* reserve: the standalone (no retail code to patch) takes the same room on the stub page, zero-filled, so every later
 * fixed thunk (GetProcAddress's: the CRT keeps their encoded addresses in .data) lands where the hybrid's does */
static void cpuid_install(int reserve)
{
    if (O.d3d_probe) {
        static const uint32_t leaves[] = { 0, 1, 2, 0x80000000u, 0x80000001u, 0x80000002u, 0x80000003u, 0x80000004u, 0x80000005u, 0x80000006u };
        for (size_t i = 0; i < sizeof leaves / sizeof *leaves; i++) {
            uint32_t a, b, c, d;
            __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(leaves[i]), "c"(0));
            rh_log("probe: cpuid { 0x%08xu, 0x%08xu, 0x%08xu, 0x%08xu, 0x%08xu },\n", leaves[i], a, b, c, d);
        }
    }
    if (!reserve && (G8(ED_CPUID_FN + 4) != 0x8B || G8(ED_CPUID_FN + 7) != 0x0F || G8(ED_CPUID_FN + 8) != 0xA2)) rh_fatal("cpuid helper " ED_CPUID_S ": unexpected bytes");
    uint8_t code[96], *p = code, *loop, *miss, *jmiss, *jhit;
    uint32_t tab = 0;   /* patched below: the table's copy on the stub page */
    *p++ = 0x8B; *p++ = 0x45; *p++ = 0x0C;                         /* mov eax,[ebp+0Ch] */
    *p++ = 0xB9; uint8_t *tabp = p; p += 4;                        /* mov ecx,TABLE */
    loop = p;
    *p++ = 0x83; *p++ = 0x39; *p++ = 0xFF;                         /* cmp dword [ecx],-1 */
    *p++ = 0x74; jmiss = p++;                                      /* je miss */
    *p++ = 0x39; *p++ = 0x01;                                      /* cmp [ecx],eax */
    *p++ = 0x74; jhit = p++;                                       /* je hit */
    *p++ = 0x83; *p++ = 0xC1; *p++ = 20;                           /* add ecx,20 */
    *p++ = 0xEB; *p = (uint8_t)(loop - (p + 1)); p++;              /* jmp loop */
    *jhit = (uint8_t)(p - (jhit + 1));                             /* hit: */
    *p++ = 0x8B; *p++ = 0x59; *p++ = 0x08;                         /* mov ebx,[ecx+8] */
    *p++ = 0x8B; *p++ = 0x51; *p++ = 0x10;                         /* mov edx,[ecx+16] */
    *p++ = 0x8B; *p++ = 0x41; *p++ = 0x04;                         /* mov eax,[ecx+4] */
    *p++ = 0x8B; *p++ = 0x49; *p++ = 0x0C;                         /* mov ecx,[ecx+12] */
    *p++ = 0xC3;                                                   /* ret */
    miss = p; *jmiss = (uint8_t)(miss - (jmiss + 1));              /* miss: */
    *p++ = 0xA3; uint8_t *lastp = p; p += 4;                       /* mov [last_miss],eax */
    *p++ = 0xFF; *p++ = 0x05; uint8_t *cntp = p; p += 4;           /* inc dword [miss] */
    *p++ = 0x31; *p++ = 0xC9;                                      /* xor ecx,ecx */
    *p++ = 0x0F; *p++ = 0xA2;                                      /* cpuid */
    *p++ = 0xC3;                                                   /* ret */
    uint32_t v = (uint32_t)(uintptr_t)&g_cpuid_last_miss; memcpy(lastp, &v, 4);
    v = (uint32_t)(uintptr_t)&g_cpuid_miss; memcpy(cntp, &v, 4);
    if (reserve) {
        static const uint8_t zero[sizeof CPUID_REF];
        rh_fixed_code(zero, sizeof zero);
        rh_fixed_code(zero, (size_t)(p - code));
        return;
    }
    uint8_t *t = rh_fixed_code(CPUID_REF, sizeof CPUID_REF);
    tab = (uint32_t)(uintptr_t)t; memcpy(tabp, &tab, 4);
    uint8_t *stub = rh_fixed_code(code, (size_t)(p - code));
    G8(ED_CPUID_FN + 4) = 0xE8; *(int32_t *)(uintptr_t)(ED_CPUID_FN + 5) = (int32_t)((uint32_t)(uintptr_t)stub - (ED_CPUID_FN + 9));
    rh_log("cpuid: helper " ED_CPUID_S " answers %u reference leaves\n", (unsigned)(sizeof CPUID_REF / sizeof *CPUID_REF - 1));
}

static void __cdecl my_security_init_cookie(void) { G32(ED_COOKIE + 4) = ~G32(ED_COOKIE); }

/* ---- window + message hermeticity ---- */
static WNDPROC g_wndproc_orig[4]; static int g_nclass;
static int g_activated;
static int g_game_close;   /* WM_CLOSEs retail posted itself (the title's Exit 0x4984d0, the camp menu's Quit 0x41b23f) */
static int g_synth_keyup;  /* WM_KEYUP VK_SNAPSHOTs rhost posted (the trace's Print Screen) */
static int g_in_shot;      /* inside the window procedure's Print Screen: my_ClientToScreen */
static int g_synth_act;    /* WM_ACTIVATEAPPs rhost posted (the trace's blur): passed to retail */
static int g_synth_wheel;  /* WM_MOUSEWHEELs rhost posted (the trace's mouse wheel): passed to retail */
void rh_post_wheel(int32_t notches)
{
    HWND gw = g_ed ? (HWND)(uintptr_t)G32(g_ed->hwnd_slot[0]) : NULL;
    if (O.live || !gw) return;
    g_synth_wheel++;
    PostMessageA(gw, WM_MOUSEWHEEL, (WPARAM)(uint32_t)((uint32_t)(int16_t)(notches * 120) << 16), 0);
    rh_log("mouse: WM_MOUSEWHEEL %d posted at frame %u\n", notches, g_frame);
}
static uint32_t g_blur_left, g_blurred;   /* WaitMessage calls left before the focus comes back; the focus is out */
static void post_activate(int on)
{
    HWND gw = g_ed ? (HWND)(uintptr_t)G32(g_ed->hwnd_slot[0]) : NULL;
    if (!gw) return;
    g_synth_act++;
    PostMessageA(gw, WM_ACTIVATEAPP, (WPARAM)on, 0);
    rh_log("focus: WM_ACTIVATEAPP(%d) posted at frame %u\n", on, g_frame);
}
/* retail's pump while inactive (0x40a8f0): WaitMessage — nothing would ever arrive here; the trace's K-th brings the focus
 * back. Any other call (no blur pending) returns at once */
static BOOL WINAPI my_WaitMessage(void)
{
    if (g_blurred && g_blur_left && !--g_blur_left) { g_blurred = 0; post_activate(1); }
    return TRUE;
}
void rh_post_snapshot_keyup(void)
{
    HWND gw = g_ed ? (HWND)(uintptr_t)G32(g_ed->hwnd_slot[0]) : NULL;
    if (O.live || !gw) return;
    g_synth_keyup++;
    PostMessageA(gw, WM_KEYUP, VK_SNAPSHOT, (LPARAM)0xC1370001u);
    rh_log("Print Screen: WM_KEYUP VK_SNAPSHOT posted at frame %u\n", g_frame);
}
static int g_synth_keydown;   /* WM_KEYDOWNs rhost posted (the trace's numpad digits / F1): passed to retail */
void rh_post_keydown(int vk, int scan)
{
    HWND gw = g_ed ? (HWND)(uintptr_t)G32(g_ed->hwnd_slot[0]) : NULL;
    if (O.live || !gw) return;
    g_synth_keydown++;
    PostMessageA(gw, WM_KEYDOWN, (WPARAM)vk, (LPARAM)(1u | (uint32_t)scan << 16));
    rh_log("key: WM_KEYDOWN vk %02x posted at frame %u\n", vk, g_frame);
}
/* the trace's {"frame": N, "post": NAME}: what a player's window handling sends — Alt+Enter, the maximize / restore / close
 * commands, a move, a sleep … — posted, passed to retail */
static const struct { const char *name; UINT m; WPARAM w; LPARAM l; } kPost[] = {
    { "alt-enter", WM_SYSKEYDOWN, VK_RETURN, 0x201C0001 },
    { "alt-enter-held", WM_SYSKEYDOWN, VK_RETURN, 0x601C0001 },
    { "alt-other", WM_SYSKEYDOWN, VK_F10, 0x20440001 },
    { "maximize", WM_SYSCOMMAND, SC_MAXIMIZE, 0 },
    { "restore", WM_SYSCOMMAND, SC_RESTORE, 0 },
    { "close", WM_SYSCOMMAND, SC_CLOSE, 0 },
    { "screensave", WM_SYSCOMMAND, SC_SCREENSAVE, 0 },
    { "monitorpower", WM_SYSCOMMAND, SC_MONITORPOWER, 2 },
    { "keymenu", WM_SYSCOMMAND, SC_KEYMENU, 0 },
    { "setcursor-client", WM_SETCURSOR, 0, HTCLIENT | WM_MOUSEMOVE << 16 },
    { "setcursor-caption", WM_SETCURSOR, 0, HTCAPTION | WM_MOUSEMOVE << 16 },
    { "ncmousemove", WM_NCMOUSEMOVE, HTCAPTION, 0 },
    { "sizemove", WM_ENTERSIZEMOVE, 0, 0 },
    { "suspend", WM_POWERBROADCAST, PBT_APMQUERYSUSPEND, 0 },
    { "resume", WM_POWERBROADCAST, PBT_APMRESUMESUSPEND, 0 },
    { "devicechange", WM_DEVICECHANGE, 7, 0 },
};
static int g_synth_post;     /* those posted and not yet handled */
int rh_post_known(const char *name)
{
    for (size_t i = 0; i < sizeof kPost / sizeof *kPost; i++) if (!strcmp(kPost[i].name, name)) return (int)i;
    return -1;
}
static void post_named(int i)
{
    HWND gw = g_ed ? (HWND)(uintptr_t)G32(g_ed->hwnd_slot[0]) : NULL;
    if (!gw) return;
    g_synth_post++;
    PostMessageA(gw, WM_APP + 0x52, (WPARAM)i, 0);   /* carried under a private number: the OS's own never match it */
    rh_log("post: %s at frame %u\n", kPost[i].name, g_frame);
}
static LRESULT CALLBACK filter_proc(HWND h, UINT m, WPARAM w, LPARAM l, WNDPROC orig)
{
    if (m == WM_APP + 0x52 && g_synth_post && w < sizeof kPost / sizeof *kPost) {
        const WPARAM pw = kPost[w].m == WM_SETCURSOR ? (WPARAM)h : kPost[w].w;
        g_synth_post--;
        if (kPost[w].m == WM_SYSCOMMAND && kPost[w].w == SC_CLOSE) g_game_close++;   /* DefWindowProc sends WM_CLOSE: the player's */
        LRESULT r = CallWindowProcA(orig, h, kPost[w].m, pw, kPost[w].l);
        rh_log("post: %s -> %ld\n", kPost[w].name, (long)r);
        return r;
    }
    switch (m) {
    case WM_ACTIVATEAPP:
        if (g_synth_act) { g_synth_act--; return CallWindowProcA(orig, h, m, w, l); }
        return DefWindowProcA(h, m, w, l);
    case WM_ACTIVATE: case WM_NCACTIVATE: case WM_TIMER: case WM_SETFOCUS: case WM_KILLFOCUS:
    case WM_KEYUP:
        if (g_synth_keyup && w == VK_SNAPSHOT) {
            g_synth_keyup--; g_in_shot = 1;
            LRESULT r = CallWindowProcA(orig, h, m, w, l);
            g_in_shot = 0;
            return r;
        }
        return DefWindowProcA(h, m, w, l);
    case WM_KEYDOWN:
        if (g_synth_keydown) { g_synth_keydown--; return CallWindowProcA(orig, h, m, w, l); }
        return DefWindowProcA(h, m, w, l);
    case WM_SYSKEYDOWN: case WM_SYSKEYUP: case WM_CHAR: case WM_SYSCHAR:
    case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_RBUTTONDOWN: case WM_RBUTTONUP:
    case WM_MOUSEWHEEL:
        if (g_synth_wheel) { g_synth_wheel--; return CallWindowProcA(orig, h, m, w, l); }
        return DefWindowProcA(h, m, w, l);
    case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_SETCURSOR: case WM_NCHITTEST:
    case WM_DISPLAYCHANGE: case WM_DEVICECHANGE: case WM_POWERBROADCAST: case WM_SYSCOMMAND:
        return DefWindowProcA(h, m, w, l);
    case WM_PAINT: { PAINTSTRUCT ps; BeginPaint(h, &ps); EndPaint(h, &ps); return 0; }
    case WM_CLOSE:   /* the OS's (a click on the close box) is dropped; the game's own goes on: DefWindowProc → DestroyWindow →
                      * WM_DESTROY → PostQuitMessage → the pump returns → the shutdown 0x40a820 → exit → ExitProcess (the end) */
        if (g_game_close) { g_game_close--; rh_log("WM_CLOSE (posted by the game) at frame %u: passed on\n", g_frame); return CallWindowProcA(orig, h, m, w, l); }
        if (O.record) rh_finish("window-closed");
        return 0;
    default:
        return CallWindowProcA(orig, h, m, w, l);
    }
}
static LRESULT CALLBACK filt0(HWND h, UINT m, WPARAM w, LPARAM l) { return filter_proc(h, m, w, l, g_wndproc_orig[0]); }
static LRESULT CALLBACK filt1(HWND h, UINT m, WPARAM w, LPARAM l) { return filter_proc(h, m, w, l, g_wndproc_orig[1]); }
static LRESULT CALLBACK filt2(HWND h, UINT m, WPARAM w, LPARAM l) { return filter_proc(h, m, w, l, g_wndproc_orig[2]); }
static LRESULT CALLBACK filt3(HWND h, UINT m, WPARAM w, LPARAM l) { return filter_proc(h, m, w, l, g_wndproc_orig[3]); }
static WNDPROC g_filt[4] = { filt0, filt1, filt2, filt3 };
static ATOM WINAPI my_RegisterClassExA(const WNDCLASSEXA *wc)
{
    if (g_nclass >= 4) rh_fatal("more than 4 window classes");
    WNDCLASSEXA c = *wc;
    g_wndproc_orig[g_nclass] = c.lpfnWndProc;
    c.lpfnWndProc = g_filt[g_nclass];
    c.hbrBackground = rh_gdi_real(c.hbrBackground);
    ATOM a = RegisterClassExA(&c);
    rh_log("window class '%s' wndproc %p (filtered)\n", HIWORD((uintptr_t)c.lpszClassName) ? c.lpszClassName : "#", (void *)g_wndproc_orig[g_nclass]);
    g_nclass++;
    return a;
}
/* --record: the recorder reads the keyboard only while the game window is in the foreground, and
 * Windows keeps a process started from the background queue runner from taking focus by itself:
 * borrow the current foreground thread's input state for the switch; otherwise flash the taskbar
 * button so the player clicks it. Host-only: retail never sees these calls. */
static void take_focus(HWND h)
{
    HWND fg = GetForegroundWindow();
    DWORD me = GetCurrentThreadId(), other = fg ? GetWindowThreadProcessId(fg, NULL) : 0;
    if (other && other != me) AttachThreadInput(other, me, TRUE);
    BringWindowToTop(h);
    SetForegroundWindow(h);
    SetFocus(h);
    if (other && other != me) AttachThreadInput(other, me, FALSE);
    DWORD fpid = 0; HWND now = GetForegroundWindow();
    if (now) GetWindowThreadProcessId(now, &fpid);
    if (fpid != GetCurrentProcessId()) {
        FLASHWINFO fw = { sizeof fw, h, FLASHW_ALL | FLASHW_TIMERNOFG, 0, 0 };
        FlashWindowEx(&fw);
        rh_log("window: could not take focus — CLICK THE GAME WINDOW to start recording keys\n");
    } else rh_log("window: focused (recording keys)\n");
}
static HWND WINAPI my_CreateWindowExA(DWORD ex, LPCSTR cls, LPCSTR name, DWORD st, int x, int y, int w, int h, HWND p, HMENU m, HINSTANCE i, LPVOID lp)
{
    if (O.quiet) { ex |= WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW; x = -8000; y = -8000; }
    HWND r = CreateWindowExA(ex, cls, name, st, x, y, w, h, p, m, i, lp);
    rh_log("CreateWindowExA('%s', %dx%d style %08lx) = %p\n", name ? name : "", w, h, (unsigned long)st, (void *)r);
    if (r && !O.quiet && (st & WS_VISIBLE) && !IsWindowVisible(r)) {
        /* the first show of a process follows its STARTUPINFO (a hidden launch hides it); any
         * later ShowWindow is honoured */
        ShowWindow(r, SW_SHOWNORMAL);
        rh_log("window: was hidden by the launch's startup info — shown again\n");
    }
    if (r && O.record) take_focus(r);
    return r;
}
static void maybe_activate(HWND hw)
{
    if (g_activated) return;
    WNDPROC orig = (WNDPROC)(uintptr_t)GetClassLongPtrA(hw, GCLP_WNDPROC);
    for (int i = 0; i < g_nclass; i++) if (orig == g_filt[i]) {
        g_activated = 1;
        rh_log("synthetic WM_ACTIVATEAPP(1) to the game window (frame %u)\n", g_frame);
        CallWindowProcA(g_wndproc_orig[i], hw, WM_ACTIVATEAPP, 1, 0);
        CallWindowProcA(g_wndproc_orig[i], hw, WM_ACTIVATE, WA_ACTIVE, 0);
        return;
    }
}
static BOOL WINAPI my_SetWindowPos(HWND hw, HWND after, int x, int y, int cx, int cy, UINT fl)
{
    UINT f0 = fl;
    if (O.quiet) { x = -8000; y = -8000; fl |= SWP_NOACTIVATE | SWP_NOZORDER; fl &= ~SWP_NOMOVE; after = NULL; }
    BOOL r = SetWindowPos(hw, after, x, y, cx, cy, fl);
    if (f0 & SWP_SHOWWINDOW) maybe_activate(hw);
    return r;
}
/* quiet runs park the window at -8000: inside the screenshot 0x430410 its client area reads as the screen's top-left
 * (ClientToScreen = the identity), so the copy of the front buffer stays inside it (at -8000 it read before the surface);
 * everywhere else the real answer (the window origin 0x4cf230 clamps it — before the device's size is set, to −1) */
static BOOL WINAPI my_ClientToScreen(HWND hw, LPPOINT pt) { return O.quiet && g_in_shot ? (hw != NULL && pt != NULL) : ClientToScreen(hw, pt); }
static BOOL WINAPI my_MoveWindow(HWND hw, int x, int y, int w, int h, BOOL rp)
{ if (O.quiet) { x = -8000; y = -8000; } return MoveWindow(hw, x, y, w, h, rp); }
static BOOL WINAPI my_ShowWindow(HWND hw, int cmd)
{
    if (hw == OTHER_GAME) { rh_log("ShowWindow(the running game, %d)\n", cmd); return TRUE; }
    BOOL r = ShowWindow(hw, O.quiet && cmd != SW_HIDE ? SW_SHOWNOACTIVATE : cmd);
    if (cmd != SW_HIDE) maybe_activate(hw);
    return r;
}
static BOOL WINAPI my_SetForegroundWindow(HWND hw) { return O.quiet ? TRUE : SetForegroundWindow(hw); }
static HWND WINAPI my_SetFocus(HWND hw) { return O.quiet ? hw : SetFocus(hw); }
static BOOL WINAPI my_PostMessageA(HWND hw, UINT m, WPARAM w, LPARAM l) { if (m == WM_CLOSE) g_game_close++; return PostMessageA(hw, m, w, l); }
static HWND WINAPI my_GetForegroundWindow(void) { return O.quiet ? NULL : GetForegroundWindow(); }
static HWND WINAPI my_GetActiveWindow(void) { return O.quiet ? NULL : GetActiveWindow(); }
static BOOL WINAPI my_SetCursorPos(int x, int y) { (void)x; (void)y; return TRUE; }
/* the cursor: fixed at 0, 0 — or the trace's virtual mouse, in client pixels from retail's own client origin (0x5daba8,
 * WM_MOVE's 0x4cf230: the same on any window position, headless or not) */
static BOOL WINAPI my_GetCursorPos(LPPOINT p)
{
    const rh_mouse *m = rh_dinput_mouse();
    if (!m) { p->x = p->y = 0; return TRUE; }
    p->x = (LONG)G32(ED_CLIENT_ORG) + m->x; p->y = (LONG)G32(ED_CLIENT_ORG + 4) + m->y;
    return TRUE;
}
static BOOL WINAPI my_ClipCursor(const RECT *r) { (void)r; return TRUE; }
static BOOL WINAPI my_AttachThreadInput(DWORD a, DWORD b, BOOL f) { (void)a; (void)b; (void)f; return TRUE; }
static BOOL WINAPI my_SystemParametersInfoA(UINT a, UINT u, PVOID p, UINT f)
{
    if (a == SPI_GETWORKAREA && p) { RECT *r = p; r->left = 0; r->top = 0; r->right = 1920; r->bottom = 1040; return TRUE; }
    if (f & (SPIF_UPDATEINIFILE | SPIF_SENDCHANGE)) { rh_log("SystemParametersInfoA(%u) set refused\n", a); return TRUE; }
    return SystemParametersInfoA(a, u, p, f);
}
#define REF_DESKTOP_W 1920
#define REF_DESKTOP_H 1080
static int WINAPI my_GetSystemMetrics(int i)
{
    switch (i) {
    case SM_CXSCREEN: return REF_DESKTOP_W;
    case SM_CYSCREEN: return REF_DESKTOP_H;
    default: return GetSystemMetrics(i);
    }
}

/* The window manager's numbers retail reads: the Windows box's, on every host (wine frames a window otherwise: the
 * client area of the 640×480 window read 640×488, the cursor's scale 480/488). The desktop: the screen
 * GetSystemMetrics answers; a captioned window: 3 px of border and a 23 px caption (646×509 around 640×480); a popup:
 * none. Recording (a human plays) keeps the box's own. */
#define NC_SIDE 3
#define NC_TOP 26
static SIZE nc_of(DWORD style, int *left, int *top)
{
    int framed = (style & WS_CAPTION) == WS_CAPTION;
    if (left) *left = framed ? NC_SIDE : 0;
    if (top) *top = framed ? NC_TOP : 0;
    return (SIZE){ framed ? 2 * NC_SIDE : 0, framed ? NC_TOP + NC_SIDE : 0 };
}
static BOOL WINAPI my_AdjustWindowRectEx(LPRECT r, DWORD style, BOOL menu, DWORD ex)
{
    if (!r || menu || ex) return AdjustWindowRectEx(r, style, menu, ex);
    int l, t;
    SIZE nc = nc_of(style, &l, &t);
    r->left -= l; r->top -= t; r->right += nc.cx - l; r->bottom += nc.cy - t;
    return TRUE;
}
/* whether the window is framed is its client rectangle's say, not its style's: a style change alone recalculates nothing
 * (window-modes: WS_POPUP set, the client still 640×480 inside the 646×509 window until the size changes) */
static BOOL WINAPI my_GetClientRect(HWND hw, LPRECT r)
{
    RECT w;
    if (!hw || !r || IsIconic(hw) || !GetWindowRect(hw, &w) || !GetClientRect(hw, r)) return GetClientRect(hw, r);
    if (r->right == w.right - w.left && r->bottom == w.bottom - w.top) return TRUE;
    SetRect(r, 0, 0, w.right - w.left - 2 * NC_SIDE, w.bottom - w.top - NC_TOP - NC_SIDE);
    return TRUE;
}
static BOOL WINAPI my_GetWindowRect(HWND hw, LPRECT r)
{
    if (r && hw == GetDesktopWindow()) { SetRect(r, 0, 0, REF_DESKTOP_W, REF_DESKTOP_H); return TRUE; }
    return GetWindowRect(hw, r);
}

/* GetSystemInfo: the processor count reaches retail's CPU record (0x4ed790: 0x5e6bfe = count / logical per package) */
#define REF_CPUS 24u
static void WINAPI my_GetSystemInfo(LPSYSTEM_INFO s)
{
    GetSystemInfo(s);
    s->dwNumberOfProcessors = REF_CPUS;
    s->dwActiveProcessorMask = (1u << REF_CPUS) - 1;
}
/* a plain critical section's SpinCount is in retail's .data / heap: what the box's ntdll writes there (dynamic spin
 * count flag | 2000); wine writes 0 */
#define REF_SPIN 0x020007d0u
static void WINAPI my_InitializeCriticalSection(LPCRITICAL_SECTION cs)
{
    InitializeCriticalSection(cs);
    cs->SpinCount = REF_SPIN;
}

static void WINAPI my_DeleteCriticalSection(LPCRITICAL_SECTION cs)   /* ntdll zeroes it; wine leaves LockCount −1 + spin */
{
    DeleteCriticalSection(cs);
    memset(cs, 0, sizeof *cs);
}

/* ---- coverage: one-shot INT3 at listed entries ---- */
static uint32_t *g_cov_va; static uint8_t *g_cov_orig; static uint32_t *g_cov_hit; static int g_cov_n;
static int cov_find(uint32_t va)
{ int lo = 0, hi = g_cov_n - 1; while (lo <= hi) { int m = (lo + hi) / 2; if (g_cov_va[m] == va) return m; if (g_cov_va[m] < va) lo = m + 1; else hi = m - 1; } return -1; }
static LONG CALLBACK cov_veh(EXCEPTION_POINTERS *e)
{
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_BREAKPOINT) return EXCEPTION_CONTINUE_SEARCH;
    uint32_t a = (uint32_t)(uintptr_t)e->ExceptionRecord->ExceptionAddress;
    int i = cov_find(a);
    if (i < 0) return EXCEPTION_CONTINUE_SEARCH;
    *(volatile uint8_t *)(uintptr_t)a = g_cov_orig[i];
    if (!g_cov_hit[i]) g_cov_hit[i] = g_frame + 1;
    e->ContextRecord->Eip = a;
    return EXCEPTION_CONTINUE_EXECUTION;
}
static int cmpu(const void *a, const void *b) { uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b; return x < y ? -1 : x > y; }
static void cov_install(void)
{
    FILE *f = fopen(O.coverage, "r"); if (!f) rh_fatal("cannot read %s", O.coverage);
    unsigned v; int cap = 4096; g_cov_va = malloc(cap * 4);
    while (fscanf(f, "%x", &v) == 1) {
        if (v < RT_TEXT_LO || v >= RT_TEXT_LO + RT_TEXT_SZ) continue;
        if (g_cov_n == cap) { cap *= 2; g_cov_va = realloc(g_cov_va, cap * 4); }
        g_cov_va[g_cov_n++] = v;
    }
    fclose(f);
    qsort(g_cov_va, g_cov_n, 4, cmpu);
    g_cov_orig = malloc(g_cov_n); g_cov_hit = calloc(g_cov_n, 4);
    AddVectoredExceptionHandler(1, cov_veh);
    for (int i = 0; i < g_cov_n; i++) { g_cov_orig[i] = *(uint8_t *)(uintptr_t)g_cov_va[i]; *(uint8_t *)(uintptr_t)g_cov_va[i] = 0xCC; }
    rh_log("coverage: %d entries armed\n", g_cov_n);
}
static void cov_dump(void)
{
    if (!g_cov_n) return;
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\coverage.txt", O.rundir);
    FILE *f = fopen(p, "w"); if (!f) return;
    int hits = 0;
    for (int i = 0; i < g_cov_n; i++) if (g_cov_hit[i]) { fprintf(f, "%08x %u\n", g_cov_va[i], g_cov_hit[i] - 1); hits++; }
    fclose(f);
    rh_log("coverage: %d/%d hit\n", hits, g_cov_n);
}

/* ---- --watch-write VA@FRAME: hardware write watchpoints; --trap VA: register dumps ---- */
static uint32_t g_wva[4], g_wfr[4], g_wlast[4]; static int g_nw, g_warmed; static long g_whits[4];
#define WATCH_ARM_CODE 0xE0551001u
static void stack_chain(char *b, size_t n, uint32_t esp)
{
    int k = 0; size_t o = 0; b[0] = 0;
    for (int i = 0; i < 512 && k < 6; i++) {
        uint32_t v = ((uint32_t *)(uintptr_t)esp)[i];
        if (v >= RT_TEXT_LO && v < RT_TEXT_LO + RT_TEXT_SZ) { o += snprintf(b + o, n - o, "%s%x", k ? "<" : "", v); k++; }
    }
}
static LONG CALLBACK watch_veh(EXCEPTION_POINTERS *e)
{
    CONTEXT *c = e->ContextRecord;
    if (e->ExceptionRecord->ExceptionCode == WATCH_ARM_CODE) {
        uint32_t dr7 = 0;
        for (int i = 0; i < g_nw; i++) if (g_warmed & (1 << i)) {
            (&c->Dr0)[i] = g_wva[i];
            dr7 |= (1u << (2 * i)) | (1u << (16 + 4 * i)) | (3u << (18 + 4 * i));
        }
        c->Dr7 = dr7;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP) return EXCEPTION_CONTINUE_SEARCH;
    uint32_t dr6 = c->Dr6;
    int hit = 0;
    for (int i = 0; i < g_nw; i++) if (dr6 & (1u << i)) {
        hit = 1;
        if (c->Eip >= 0x5f010000u && c->Eip < 0x5f080000u) continue;   /* scrub thunks / stubs */
        uint32_t nv = G32(g_wva[i]);
        int changed = nv != g_wlast[i]; g_wlast[i] = nv;
        if (g_whits[i]++ < 40 || (changed && g_whits[i] < 1000000)) {
            char st[128]; stack_chain(st, sizeof st, c->Esp);
            rh_log("watch %08x f%u eip=%08x val=%08x [%s]\n", g_wva[i], g_frame, c->Eip, G32(g_wva[i]), st);
        }
    }
    if (!hit) return EXCEPTION_CONTINUE_SEARCH;
    c->Dr6 = 0;
    return EXCEPTION_CONTINUE_EXECUTION;
}
static uint32_t g_tva[8]; static int g_ntrap; static uint8_t g_torig[8]; static long g_thits[8]; static int g_trearm = -1;
static LONG CALLBACK trap_veh(EXCEPTION_POINTERS *e)
{
    CONTEXT *c = e->ContextRecord;
    uint32_t a = (uint32_t)(uintptr_t)e->ExceptionRecord->ExceptionAddress;
    if (e->ExceptionRecord->ExceptionCode == EXCEPTION_BREAKPOINT) {
        for (int i = 0; i < g_ntrap; i++) if (g_tva[i] == a) {
            if (g_thits[i]++ < (long)O.trap_max)
                rh_log("trap %08x f%u ret=%08x eax=%08lx ebx=%08lx ecx=%08lx edx=%08lx esi=%08lx edi=%08lx ebp=%08lx esp=%08lx\n", a, g_frame,
                       *(uint32_t *)(uintptr_t)c->Esp, c->Eax, c->Ebx, c->Ecx, c->Edx, c->Esi, c->Edi, c->Ebp, c->Esp);
            *(volatile uint8_t *)(uintptr_t)a = g_torig[i];
            c->Eip = a; c->EFlags |= 0x100; g_trearm = i;
            return EXCEPTION_CONTINUE_EXECUTION;
        }
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (e->ExceptionRecord->ExceptionCode == EXCEPTION_SINGLE_STEP && g_trearm >= 0 && !(c->Dr6 & 0xf)) {
        *(volatile uint8_t *)(uintptr_t)g_tva[g_trearm] = 0xCC; g_trearm = -1;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
static void watch_arm_due(void)
{
    int arm = 0;
    for (int i = 0; i < g_nw; i++) if (!(g_warmed & (1 << i)) && g_wfr[i] == g_frame) { g_warmed |= 1 << i; arm = 1; }
    if (arm) { RaiseException(WATCH_ARM_CODE, 0, 0, NULL); rh_log("watch: armed at frame %u\n", g_frame); }
}

/* ---- the frame boundary ---- */
static void finish(const char *why);
static UINT g_exit_code;   /* the product: retail's own exit code (ExitProcess) */
void rh_finish(const char *why) { finish(why); }
static LARGE_INTEGER g_t0, g_qf;
static int is_dump_frame(uint32_t f) { for (int i = 0; i < O.n_dump; i++) if (O.dump_at[i] == f) return 1; return 0; }
static void dump_now(const char *tag)
{
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\state_%s.rhs", O.rundir, tag);
    rh_state_dump(p);
}
static void watch_str(char *wb, size_t n)
{
    size_t wo = 0; wb[0] = 0;
    for (int i = 0; i < O.n_watch; i++) wo += snprintf(wb + wo, n - wo, " %x=%d", O.watch[i], (int)G32(O.watch[i]));
}
/* runs at the ENTRY of every Present (the frame's back buffer is complete): frame g_frame ends */
static void on_present(void)
{
    if (g_finished) return;
    if (O.crtcheck) {   /* opt-in: retail's CRT is up (_errno 0x501280: retail's per-thread errno) */
#ifdef DE_GAME_YSF
        rh_fatal("--crtcheck: Ys VI only so far (rh_crt.c and src/crtm.c are not in Felghana's build)");
#else
        crt_check_run(rh_log, O.crtcheck, (int *(*)(void))(uintptr_t)ED_ERRNO);
        finish("crtcheck");
#endif
    }
    if (g_nw) watch_arm_due();
    char t[32]; snprintf(t, sizeof t, "f%06u", g_frame);
    if (is_dump_frame(g_frame)) dump_now(t);
    for (int i = 0; i < O.n_shot; i++) if (O.shot_at[i] == g_frame) rh_shot(t);
    if (O.shot_every && g_frame >= O.shot_from && g_frame % O.shot_every == 0) rh_shot(t);
    if (!O.quiet && (g_frame == 60 || (O.log_every && g_frame % O.log_every == 0))) {
        HWND gw = (HWND)(uintptr_t)G32(g_ed->hwnd_slot[0]);
        HWND fg = GetForegroundWindow(); DWORD fpid = 0;
        if (fg) GetWindowThreadProcessId(fg, &fpid);
        RECT wr = { 0, 0, 0, 0 }; if (gw) GetWindowRect(gw, &wr);
        rh_log("window: visible=%d foreground=%s rect=%ld,%ld,%ld,%ld (frame %u)\n", gw ? IsWindowVisible(gw) : -1,
               fpid == GetCurrentProcessId() ? "game" : "other", wr.left, wr.top, wr.right, wr.bottom, g_frame);
    }
    if (O.log_every && g_frame % O.log_every == 0) {
        uint16_t cw; __asm__ volatile("fnstcw %0" : "=m"(cw));
        char wb[256]; watch_str(wb, sizeof wb);
        rh_log("frame %u vms=%u creep=%u mt=%u cw=%04x%s\n", g_frame, rh_vms(), g_creep_ms, G32(g_ed->mt_index), cw, wb);
    }
    if (O.hash_every && g_frame % O.hash_every == 0) {
        rh_hash_t h; rh_state_hash(&h);
        rh_log("hash f%u full=%016llx sem=%016llx masked=%u\n", g_frame, (unsigned long long)h.full, (unsigned long long)h.semantic, h.masked);
    }
    rh_snap_selftest();
    if (g_frame >= O.frames) finish("frames");
    g_frame++;
    g_calls_since_present = 0;
    if (!O.live && !rh_serve_owns_input()) rh_dinput_frame(g_frame);
    if (!O.live) {
        uint32_t k = rh_trace_blur(g_frame - 1);   /* "after frame N's Present": g_frame is N + 1 here */
        if (k) { g_blur_left = k; g_blurred = 1; post_activate(0); }
        for (int i; (i = rh_trace_post(g_frame - 1)) >= 0; ) post_named(i);
        rh_trace_pokes(g_frame - 1);
    }   /* --serve: the command loop latches each frame's keys */
    rh_thread_frame();
    if (O.slow_ms) Sleep(O.slow_ms);   /* experiment: does wall-clock speed leak into retail? */
    if (O.realtime) {
        LARGE_INTEGER q; QueryPerformanceCounter(&q);
        double due = g_frame * (1000.0 / 60.0), now = (q.QuadPart - g_t0.QuadPart) * 1000.0 / g_qf.QuadPart;
        if (due > now + 1) Sleep((DWORD)(due - now));
    }
    rh_scrub_here();
}

static void finish(const char *why)
{
    if (g_finished) return;
    g_finished = 1;
    if (O.live) {   /* the product: no state hash (nothing to compare against), the log's last line */
        rh_sa_report();
        LARGE_INTEGER q; QueryPerformanceCounter(&q);
        double ms = (q.QuadPart - g_t0.QuadPart) * 1000.0 / g_qf.QuadPart;
        rh_log("RESULT status=%s reason=%s frame=%u wall_ms=%.0f fps=%.0f live=1\n", !strcmp(why, "game-exit") ? "exit" : "ok", why,
               g_frame, ms, ms > 0 ? g_frame * 1000.0 / ms : 0.0);
        if (g_logf) fclose(g_logf);
        g_logf = NULL;
        ExitProcess(g_exit_code);
    }
    rh_trace_finish();
    rh_files_finish();
    cov_dump();
#ifndef RH_PRODUCT
    rh_api_dump();
#endif
    rh_sa_report();
    rh_hooks_report();
#ifndef RH_PRODUCT
    rh_pt_report();
#endif
    rh_dinput_report();
    rh_sound_report();
    rh_thread_report();
    rh_d3dpx_report();
    rh_dev_report();
    rh_glyph_close();
    if (g_cpuid_miss) rh_log("cpuid: %u calls of unlisted leaves (last %08x): the host's own answers\n", g_cpuid_miss, g_cpuid_last_miss);
    if (O.dev_census) rh_scrub_census();
    rh_movie_report();
    rh_log("scrub: %ld thunks, %llu dirty pages zeroed, %ld scrub-after returns, %ld gated calls; d3d create flags %08x\n",
           rh_scrub_thunks(), (unsigned long long)rh_scrub_pages(), rh_scrub_after_calls(), rh_scrub_gate_calls(), rh_d3d_create_flags());
    if (is_dump_frame(0xffffffffu)) dump_now("end");
    for (int i = 0; i < O.n_shot; i++) if (O.shot_at[i] == 0xffffffffu) rh_shot("end");
    char hs[256]; rh_heap_stats(hs, sizeof hs);
    rh_log("%s\n", hs);
    if (O.log_ext) rh_state_ext_report();
    rh_hash_t h; rh_state_hash(&h);
    rh_state_blocks_log();
    if (O.has_expect_sem && h.semantic != O.expect_sem) {   /* a run that can't be re-run on demand (a flake): keep its state */
        rh_log("STATE-MISMATCH expected sem=%016llx got %016llx: dump state_mismatch.rhs\n",
               (unsigned long long)O.expect_sem, (unsigned long long)h.semantic);
        dump_now("mismatch");
    }
    LARGE_INTEGER q; QueryPerformanceCounter(&q);
    double ms = (q.QuadPart - g_t0.QuadPart) * 1000.0 / g_qf.QuadPart;
    uint16_t cw; __asm__ volatile("fnstcw %0" : "=m"(cw));
    char d3ds[40] = "";
    if (rh_d3dpx_stream_hash()) snprintf(d3ds, sizeof d3ds, " d3d=%016llx", (unsigned long long)rh_d3dpx_stream_hash());
    char glyphs[48] = "";
    if (O.glyphs) snprintf(glyphs, sizeof glyphs, " glyph_miss=%u glyph_hit=%u", g_glyph_miss, g_glyph_hit);
    rh_log("RESULT status=%s reason=%s frame=%u mt=%u vms=%u state_full=%016llx state_sem=%016llx masked=%u state_bytes=%u wall_ms=%.0f fps=%.0f creep=%u cw=%04x rng=%08x%s %s%s%s\n",
           !strcmp(why, "fatal") ? "fatal" : !strcmp(why, "game-exit") ? "exit" : "ok", why, g_frame, G32(g_ed->mt_index), rh_vms(),
           (unsigned long long)h.full, (unsigned long long)h.semantic, h.masked, h.bytes, ms, ms > 0 ? g_frame * 1000.0 / ms : 0.0,
           g_creep_ms, cw, (G32(g_ed->mt_state + 4u * (G32(g_ed->mt_index) % 351u)) * 0x9E3779B1u) ^ G32(g_ed->mt_index),   /* = rh_serve.c rng32 */
           d3ds, rh_trace_status(), rh_snap_test_status(), glyphs);
    if (O.stall_ms) Sleep(O.stall_ms);
    if (g_logf) fclose(g_logf);
    ExitProcess(0);
}
/* ---- the Present coroutine (OpenSummoners' flip coroutine on Ys VI's one frame boundary) ----
 * IDirect3DDevice9::Present reaches rh_d3d.c my_Present (on the system stack: the proxy thunk moved the call there),
 * which calls rh_boundary(): present_swap leaves the whole call chain — retail's (or the port pump's) frames, the
 * proxy thunk's, my_Present's — where it is (esp → g_gesp) and switches to the host stack; the host runs the boundary
 * work (on_present) and, with --serve, the command loop; rh_step() switches back (rh_resume) and returns at the NEXT
 * Present. Host code never runs on a game stack; a savestate = tracked memory + the game stacks' live spans + host
 * blocks; resuming continues where the restored stacks say. */
#define HOST_STACK_SZ 0x200000u
uint32_t g_gesp, g_hesp;
static uint32_t g_hstack_lo, g_hstack_hi, g_hseh = 0xffffffffu, g_gseh, g_gtib_lo, g_gtib_hi;
static void tib_host(void)
{
    NT_TIB *t = (NT_TIB *)NtCurrentTeb();
    g_gtib_lo = (uint32_t)(uintptr_t)t->StackLimit; g_gtib_hi = (uint32_t)(uintptr_t)t->StackBase; g_gseh = (uint32_t)(uintptr_t)t->ExceptionList;
    t->StackBase = (void *)(uintptr_t)g_hstack_hi; t->StackLimit = (void *)(uintptr_t)g_hstack_lo; t->ExceptionList = (void *)(uintptr_t)g_hseh;
}
static void tib_game(void)
{
    NT_TIB *t = (NT_TIB *)NtCurrentTeb();
    g_hseh = (uint32_t)(uintptr_t)t->ExceptionList;
    t->StackBase = (void *)(uintptr_t)g_gtib_hi; t->StackLimit = (void *)(uintptr_t)g_gtib_lo; t->ExceptionList = (void *)(uintptr_t)g_gseh;
}
__attribute__((naked)) static void present_swap(void)   /* game (my_Present) → host */
{
    __asm__("pushfl\n\t pushl %ebx\n\t pushl %esi\n\t pushl %edi\n\t pushl %ebp\n\t"
            "movl %esp, _g_gesp\n\t"
            "movl _g_hesp, %esp\n\t"
            "popl %ebp\n\t popl %edi\n\t popl %esi\n\t popl %ebx\n\t popfl\n\t"
            "ret");                                      /* into host_main (first Present) / out of rh_resume */
}
__attribute__((naked)) static void rh_resume(void)       /* host → game: back into my_Present, on to the device's Present */
{
    __asm__("pushfl\n\t pushl %ebx\n\t pushl %esi\n\t pushl %edi\n\t pushl %ebp\n\t"
            "movl %esp, _g_hesp\n\t"
            "movl _g_gesp, %esp\n\t"
            "popl %ebp\n\t popl %edi\n\t popl %esi\n\t popl %ebx\n\t popfl\n\t"
            "ret");
}
void rh_step(void)
{
    tib_game(); rh_resume(); tib_host();
    on_present();
}
void rh_serve_main(void);
static void host_main(void)
{
    tib_host();
    on_present();
    if (O.serve) rh_serve_main();   /* the command loop: calls rh_step() itself; never returns */
    for (;;) rh_step();
}
static void host_stack_init(void)
{
    uint8_t *st = VirtualAlloc(NULL, HOST_STACK_SZ, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!st) rh_fatal("cannot allocate the host stack");
    g_hstack_lo = (uint32_t)(uintptr_t)st; g_hstack_hi = g_hstack_lo + HOST_STACK_SZ;
    uint32_t *sp = (uint32_t *)(uintptr_t)(g_hstack_hi - 64);
    *--sp = 0;                                        /* host_main's (never used) return address */
    *--sp = (uint32_t)(uintptr_t)host_main;           /* present_swap's first `ret` */
    *--sp = 0x202;                                    /* eflags (IF, reserved bit) */
    sp -= 4;                                          /* ebp edi esi ebx */
    g_hesp = (uint32_t)(uintptr_t)sp;
}
/* rh_d3d.c my_Present: the frame boundary */
void rh_boundary(void)
{
    rh_pt_abort("Present");
    if (O.no_coro) { on_present(); return; }
    present_swap();
}

static VOID WINAPI my_ExitProcess(UINT code) { g_exit_code = code; if (!g_finished) { rh_log("retail ExitProcess(%u) at frame %u\n", code, g_frame); finish("game-exit"); } ExitProcess(code); }

/* ---- CLI ---- */
#ifndef RH_PRODUCT   /* the product's command line: rh_product.c rh_product_paths */
static void usage(void)
{
    fprintf(stderr, "usage: rhost --exe RETAIL --game DIR --run DIR [--frames N] [--trace F] [--record F]\n"
                    "  [--realtime] [--dump-at F[,F|end]] [--shot-at F[,F|end]] [--shot-every N [--shot-from F]] [--draw-near N] [--hash-every N] [--expect-sem HEX]\n"
                    "  [--log-every N] [--hook SPEC] [--coverage F] [--standalone | --standalone-survey --funcs F [--survey-cap N]] [--stall-ms N] [--tail N] [--watch VA,..]\n"
                    "  [--watch-write VA@F,..] [--trap VA,..] [--qpf N] [--show] [--no-arena] [--no-overlay] [--no-fiber] [--no-d3dpx] [--no-uninit-fix]\n"
                    "  [--d3d-stream] [--d3d-log F[-F]] [--crtcheck N]\n"
                    "  [--log-files] [--log-heap] [--log-ext] [--log-sound] [--log-input] [--log-thread]\n");
    ExitProcess(2);
}
static void parse_list(const char *s, uint32_t *out, int *n, int max)
{
    char b[512]; snprintf(b, sizeof b, "%s", s);
    for (char *t = strtok(b, ","); t && *n < max; t = strtok(NULL, ","))
        out[(*n)++] = !strcmp(t, "end") ? 0xffffffffu : strtoul(t, 0, 0);
}
static void parse(int argc, char **argv)
{
    O.tail = 120; O.log_every = 600; O.quiet = 1; O.qpf = 6000000u;
    O.stall_wall_ms = 60000; O.scrub_kb = 32; O.trap_max = 50; O.survey_cap = 1000;
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        #define ARG() (i + 1 < argc ? argv[++i] : (usage(), (char *)0))
        if (!strcmp(a, "--exe")) O.exe = ARG();
        else if (!strcmp(a, "--game")) O.gamedir = ARG();
        else if (!strcmp(a, "--run")) O.rundir = ARG();
        else if (!strcmp(a, "--edition")) O.edition = ARG();
        else if (!strcmp(a, "--frames")) O.frames = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--trace")) O.trace = ARG();
        else if (!strcmp(a, "--record")) { O.record = ARG(); O.realtime = 1; O.quiet = 0; }
        else if (!strcmp(a, "--realtime")) O.realtime = 1;
        else if (!strcmp(a, "--dump-at")) parse_list(ARG(), O.dump_at, &O.n_dump, 16);
        else if (!strcmp(a, "--shot-at")) parse_list(ARG(), O.shot_at, &O.n_shot, 64);
        else if (!strcmp(a, "--shot-every")) O.shot_every = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--draw-near")) O.draw_near = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--shot-from")) O.shot_from = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--hash-every")) O.hash_every = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--expect-sem")) { O.expect_sem = strtoull(ARG(), 0, 16); O.has_expect_sem = 1; }
        else if (!strcmp(a, "--log-every")) O.log_every = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--tail")) O.tail = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--hook")) {   /* @FILE: the spec read from a file (the command line caps at 32 K) */
            O.hooks = ARG();
            if (O.hooks[0] == '@') {
                FILE *hf = fopen(O.hooks + 1, "rb");
                if (!hf) rh_fatal("--hook %s: cannot open", O.hooks);
                fseek(hf, 0, SEEK_END); long n = ftell(hf); fseek(hf, 0, SEEK_SET);
                char *b = malloc((size_t)n + 1);
                if (!b || fread(b, 1, (size_t)n, hf) != (size_t)n) rh_fatal("--hook %s: cannot read", O.hooks);
                fclose(hf);
                while (n > 0 && (b[n - 1] == '\n' || b[n - 1] == '\r')) n--;
                b[n] = 0;
                O.hooks = b;
            }
        }
        else if (!strcmp(a, "--coverage")) O.coverage = ARG();
        else if (!strcmp(a, "--api-log")) O.api_log = 1;
        else if (!strcmp(a, "--standalone")) O.standalone = 1;
        else if (!strcmp(a, "--standalone-survey")) O.survey = 1;
        else if (!strcmp(a, "--funcs")) O.funcs = ARG();
        else if (!strcmp(a, "--survey-cap")) O.survey_cap = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--stall-ms")) O.stall_ms = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--stall-wall")) O.stall_wall_ms = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--qpf")) O.qpf = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--scrub-kb")) O.scrub_kb = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--stack-fill")) O.stack_fill = strtoul(ARG(), 0, 16);
        else if (!strcmp(a, "--slow-ms")) O.slow_ms = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--crtcheck")) O.crtcheck = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--cmdline-hex")) O.cmdline_hex = ARG();
        else if (!strcmp(a, "--acp")) O.acp = (uint32_t)strtoul(ARG(), NULL, 0);
        else if (!strcmp(a, "--profile-here")) O.profile_here = 1;
        else if (!strcmp(a, "--missing")) { if (O.n_missing == 16) rh_fatal("--missing: at most 16"); O.missing[O.n_missing++] = ARG(); }
        else if (!strcmp(a, "--sstp-host")) O.sstp_host = 1;
        else if (!strcmp(a, "--user-hex")) O.user_hex = ARG();
        else if (!strcmp(a, "--audible")) O.audible = 1;
        else if (!strcmp(a, "--silent")) O.silent = 1;
        else if (!strcmp(a, "--show")) O.quiet = 0;
        else if (!strcmp(a, "--quiet")) O.quiet = 1;
        else if (!strcmp(a, "--no-arena")) O.no_arena = 1;
        else if (!strcmp(a, "--no-overlay")) O.no_overlay = 1;
        else if (!strcmp(a, "--no-fiber")) O.no_fiber = 1;
        else if (!strcmp(a, "--no-d3dpx")) O.no_d3dpx = 1;
        else if (!strcmp(a, "--no-uninit-fix")) O.no_uninit = 1;
        else if (!strcmp(a, "--d3d-stream")) O.d3d_stream = 1;
        else if (!strcmp(a, "--d3d-log")) {
            char *e; O.d3d_log = 1;
            O.d3d_log_lo = strtoul(ARG(), &e, 10); O.d3d_log_hi = *e == '-' ? strtoul(e + 1, NULL, 10) : O.d3d_log_lo;
        }
        else if (!strcmp(a, "--log-files")) O.log_files = 1;
        else if (!strcmp(a, "--log-heap")) O.log_heap = 1;
        else if (!strcmp(a, "--log-ext")) O.log_ext = 1;
        else if (!strcmp(a, "--dev-census")) O.dev_census = 1;
        else if (!strcmp(a, "--d3d-probe")) O.d3d_probe = 1;
        else if (!strcmp(a, "--headless")) O.headless = 1;
        else if (!strcmp(a, "--fake-movie")) O.fake_movie = 1;
        else if (!strcmp(a, "--cpu-probe")) O.cpu_probe = 1;
        else if (!strcmp(a, "--cpu-emulate")) O.cpu_emulate = 1;
        else if (!strcmp(a, "--glyphs")) O.glyphs = ARG();
        else if (!strcmp(a, "--log-locale")) O.log_locale = 1;
        else if (!strcmp(a, "--glyph-record")) O.glyph_record = ARG();
        else if (!strcmp(a, "--glyph-scales")) O.glyph_scales = ARG();
        else if (!strcmp(a, "--glyph-fonts")) O.glyph_fonts = ARG();
        else if (!strcmp(a, "--no-coro")) O.no_coro = 1;
        else if (!strcmp(a, "--snap-test")) O.snap_test = ARG();
        else if (!strcmp(a, "--perturb")) O.perturb = ARG();
        else if (!strcmp(a, "--serve")) { O.serve = 1; O.serve_port = (int)strtoul(ARG(), 0, 0); }
        else if (!strcmp(a, "--serve-idle")) O.serve_idle = (int)strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--serve-until")) O.serve_until = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--log-sound")) O.log_sound = 1;
        else if (!strcmp(a, "--log-input")) O.log_input = 1;
        else if (!strcmp(a, "--log-thread")) O.log_thread = 1;
        else if (!strcmp(a, "--watch-write")) {
            char b[256]; snprintf(b, sizeof b, "%s", ARG());
            for (char *t = strtok(b, ","); t && g_nw < 4; t = strtok(NULL, ",")) {
                char *at = strchr(t, '@'); g_wfr[g_nw] = at ? strtoul(at + 1, 0, 0) : 0; if (at) *at = 0;
                g_wva[g_nw++] = strtoul(t, 0, 16) & ~3u;
            }
        }
        else if (!strcmp(a, "--trap-max")) O.trap_max = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--trap")) {
            char b[256]; snprintf(b, sizeof b, "%s", ARG());
            for (char *t = strtok(b, ","); t && g_ntrap < 8; t = strtok(NULL, ",")) g_tva[g_ntrap++] = strtoul(t, 0, 16);
        }
        else if (!strcmp(a, "--watch")) {
            char b[256]; snprintf(b, sizeof b, "%s", ARG());
            for (char *t = strtok(b, ","); t && O.n_watch < 16; t = strtok(NULL, ",")) O.watch[O.n_watch++] = strtoul(t, 0, 16);
        }
        else { fprintf(stderr, "unknown option %s\n", a); usage(); }
        #undef ARG
    }
    if (!O.exe || !O.gamedir || !O.rundir) usage();
    if (O.qpf % 60000u) { fprintf(stderr, "--qpf must be a multiple of 60000\n"); usage(); }
    static char rec_abs[MAX_PATH];
    if (O.record && !strchr(O.record, ':') && O.record[0] != '\\') { snprintf(rec_abs, sizeof rec_abs, "%s\\%s", O.rundir, O.record); O.record = rec_abs; }
    if (!O.frames) O.frames = O.record ? 0xfffffff0u : O.trace ? 0 : 3000u;
}
#endif

static void load_volatile(void)
{
    rh_state_volatile_add(g_ed->hwnd_slot[0]);
    rh_state_volatile_add(g_ed->hwnd_slot[1]);
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\volatile.txt", O.rundir);
    FILE *f = fopen(p, "r"); if (!f) return;
    char line[256]; unsigned v; int n = 0;
    while (fgets(line, sizeof line, f)) if (sscanf(line, "%x", &v) == 1) { rh_state_volatile_add(v); n++; }
    fclose(f);
    rh_log("volatile: %d masked addresses\n", n);
}

static void layout_from_pe(void)
{
    IMAGE_NT_HEADERS32 *nt = (void *)(0x400000 + ((IMAGE_DOS_HEADER *)0x400000)->e_lfanew);
    RT_IMG_HI = 0x400000u + nt->OptionalHeader.SizeOfImage;
    IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        uint32_t lo = 0x400000u + s[i].VirtualAddress;
        if (!memcmp(s[i].Name, ".text", 6)) { RT_TEXT_LO = lo; RT_TEXT_SZ = s[i].Misc.VirtualSize; }
        if (!memcmp(s[i].Name, ".data", 6)) { RT_DATA_LO = lo; RT_DATA_HI = (lo + s[i].Misc.VirtualSize + 3u) & ~3u; }
    }
    for (size_t i = 0; i < sizeof EDITIONS / sizeof *EDITIONS; i++)
        if (EDITIONS[i].image_size == nt->OptionalHeader.SizeOfImage &&
            EDITIONS[i].entry == 0x400000u + nt->OptionalHeader.AddressOfEntryPoint &&
            (!O.edition || !strcmp(O.edition, EDITIONS[i].tag))) g_ed = &EDITIONS[i];
    if (!g_ed) rh_fatal("unsupported edition (SizeOfImage %08x entry %08x) — add its VAs to EDITIONS",
                        nt->OptionalHeader.SizeOfImage, 0x400000u + nt->OptionalHeader.AddressOfEntryPoint);
}

/* wall-clock watchdog (host thread; reads g_frame only): no Present for --stall-wall ms → stalled. After a logged fault a minute is
 * enough: a crash no SEH took ends in the game's crash report (a window nobody closes), and a shadow run's limit is 15 minutes. */
static DWORD WINAPI watchdog(LPVOID p)
{
    (void)p;
    uint32_t last = 0xffffffffu; DWORD since = GetTickCount();
    for (;;) {
        Sleep(500);
        if (g_finished) return 0;
        if (g_frame != last || rh_serve_waiting) { last = g_frame; since = GetTickCount(); continue; }   /* a session waiting for a command presents nothing */
        const int fault = g_faults && !O.perturb && O.stall_wall_ms > 60000;
        const DWORD limit = fault ? 60000 : O.stall_wall_ms;
        if (GetTickCount() - since > limit) {
            rh_log("STALL: no Present for %lu ms wall at frame %u\nRESULT status=stalled reason=%s frame=%u mt=%u\n",
                   limit, g_frame, fault ? "fault" : "wall", g_frame, G32(g_ed->mt_index));
            if (g_logf) fflush(g_logf);
            ExitProcess(4);
        }
    }
}

/* host-only overrides that never enter a system DLL or that switch fibers: no scrub thunk */
extern void *rh_thread_noscrub[], *rh_handles_noscrub[];
void *rh_scrub_skip[64] = { (void *)my_QueryPerformanceCounter, (void *)my_QueryPerformanceFrequency,
                            (void *)my_timeGetTime, (void *)my_GetTickCount, (void *)my_GetLocalTime, NULL };

RETAIL_HOLE_DEFINE

#ifdef RH_PRODUCT
/* diorama-standalone.exe: the standalone on the real platform. Only the data-only map, the hooks' entry thunks, the seal +
 * audit, the port's own fixed stacks and the sound thread as a fiber (the hook frames are one set per process); none of
 * rhost's determinism layers (virtual clock, scripted input, fake DirectSound, heap arena, file overlay, handle / GDI
 * numbering, window filter, stack scrubbing, D3D proxies) is installed. */
extern const char g_sa_spec[];   /* build.sh: rhost.py standalone-spec */
#endif
/* The CRT's FLS index (__flsindex 0x56c510) is retail state: it is whatever FlsAlloc finds free, which depends on the DLLs
 * in the process (the Windows box: 6; wine: 1). The slots below it are taken just before retail runs, so it gets 6 on
 * every host (on the reference box the first FlsAlloc already returns 6: nothing is held). */
#define FLS_REF 6u
static void fls_pin(void)
{
    DWORD x;
    unsigned held = 0;
    for (; (x = FlsAlloc(NULL)) != FLS_OUT_OF_INDEXES && x < FLS_REF; held++) ;
    if (x != FLS_OUT_OF_INDEXES) FlsFree(x);
    if (x != FLS_REF) rh_log("fls: index %u is taken: retail's __flsindex will be %lu\n", FLS_REF, x);
    else if (held) rh_log("fls: %u slot(s) held: retail's __flsindex is %u\n", held, FLS_REF);
}

int main(int argc, char **argv)
{
#ifdef RH_PRODUCT
    rh_product_paths(argc, argv);
    O.hooks = g_sa_spec;
#else
    parse(argc, argv);
#endif
    QueryPerformanceFrequency(&g_qf); QueryPerformanceCounter(&g_t0);
    CreateDirectoryA(O.rundir, NULL);
    char lp[MAX_PATH]; snprintf(lp, sizeof lp, "%s\\rhost.log", O.rundir);
    g_logf = fopen(lp, "w");
    g_log = stdout;
    if (O.cpu_probe) rh_cpu_probe();   /* no return */
    if (!O.live) {
        if (!O.no_arena && rh_heap_init()) rh_fatal("heap arena reservation failed");
        if (rh_sound_reserve()) rh_fatal("sound pool reservation failed");
        if (rh_d3dpx_reserve()) rh_fatal("d3d proxy region reservation failed");
        if (rh_dev_reserve()) rh_fatal("DEV region reservation failed (%08x..%08x)", RH_DEV_LO, RH_DEV_HI);
    }
    stacks_init();
    GetFullPathNameA(O.gamedir, sizeof g_gamedir_abs, g_gamedir_abs, NULL);
    for (size_t l = strlen(g_gamedir_abs); l && g_gamedir_abs[l - 1] == '\\'; ) g_gamedir_abs[--l] = 0;
    char exe_abs[MAX_PATH]; GetFullPathNameA(O.exe, sizeof exe_abs, exe_abs, NULL);
    if (!SetCurrentDirectoryA(g_gamedir_abs)) rh_fatal("cannot cd to %s", g_gamedir_abs);
#ifdef RH_PRODUCT
    rh_product_verify(exe_abs);   /* the supported build's sha256, or a message box and out */
#endif
    retail_image_t img;
    if (O.standalone && (O.survey || O.coverage || g_ntrap || g_nw)) rh_fatal("--standalone maps no retail code: nothing to survey / cover / trap / watch");
    if (O.survey && O.coverage) rh_fatal("--standalone-survey and --coverage both trap entries: one at a time");
    if (retail_map(exe_abs, &img, 1, O.standalone)) rh_fatal("map %s failed", exe_abs);
    layout_from_pe();
    rh_log("rhost: mapped %s edition=%s (imports %d resolved, %d stubbed) entry=%08x text=%08x+%x data=%08x..%08x\n",
           exe_abs, g_ed->tag, img.n_imports_resolved, img.n_imports_stubbed, img.entry, RT_TEXT_LO, RT_TEXT_SZ, RT_DATA_LO, RT_DATA_HI);
    if (!O.live) rh_cpu_pin();   /* d3dx9_43 (loaded by the imports above) answers as on the reference CPU */
    iat_override("GetModuleHandleA", my_GetModuleHandleA);
    iat_override("GetModuleFileNameA", my_GetModuleFileNameA);
    iat_override("ExitProcess", my_ExitProcess);
    g_cmdline = rh_fixed_alloc(MAX_PATH + 8);
    if (O.cmdline_hex) {   /* a scenario's own command line (spaces in the quoted path, retail's -R<state> arguments) */
        size_t n = strlen(O.cmdline_hex) / 2;
        if (n > MAX_PATH + 7) rh_fatal("--cmdline-hex: longer than %d bytes", MAX_PATH + 7);
        for (size_t i = 0; i < n; i++) {
            unsigned v;
            if (sscanf(O.cmdline_hex + 2 * i, "%2x", &v) != 1) rh_fatal("--cmdline-hex: not hex");
            g_cmdline[i] = (char)v;
        }
        g_cmdline[n] = 0;
        rh_log("cmdline: %s\n", g_cmdline);
    } else {
        snprintf(g_cmdline, MAX_PATH + 8, "\"%s\\" ED_EXE "\"", g_gamedir_abs);
    }
    iat_override("GetCommandLineA", my_GetCommandLineA);   /* retail's own command line, as if it were launched */
    if (O.live) {
#ifdef RH_PRODUCT
        rh_product_install();
#endif
        rh_thread_install();   /* the sound thread as a fiber (rh_thread.c: real sleeps / timers / ids when live) */
        rh_d3d_install(rh_boundary);
        O.no_coro = 1;         /* the boundary work inline in Present: no host stack to switch to */
        O.scrub_kb = 0;
        goto hooks;
    }
    iat_try("SetUnhandledExceptionFilter", my_SetUnhandledExceptionFilter);
    static const char envA[] = "SystemRoot=C:\\Windows\0\0";
    static const WCHAR envW[] = L"SystemRoot=C:\\Windows\0\0";
    g_envA = rh_fixed_alloc(sizeof envA); memcpy(g_envA, envA, sizeof envA);
    g_envW = rh_fixed_alloc(sizeof envW); memcpy(g_envW, envW, sizeof envW);
    iat_try("GetEnvironmentStrings", my_GetEnvironmentStrings);
    iat_try("GetEnvironmentStringsW", my_GetEnvironmentStringsW);
    iat_try("FreeEnvironmentStringsA", my_FreeEnvironmentStringsA);
    iat_try("FreeEnvironmentStringsW", my_FreeEnvironmentStringsW);
    iat_override("GetStartupInfoA", my_GetStartupInfoA);
    iat_override("GetStdHandle", my_GetStdHandle);
    iat_override("QueryPerformanceCounter", my_QueryPerformanceCounter);
    iat_override("QueryPerformanceFrequency", my_QueryPerformanceFrequency);
    iat_override("timeGetTime", my_timeGetTime);
    iat_override("GetTickCount", my_GetTickCount);
    iat_override("GetLocalTime", my_GetLocalTime);
    iat_override("GetSystemTime", my_GetSystemTime);
    iat_override("GetSystemTimeAsFileTime", my_GetSystemTimeAsFileTime);
    iat_override_ed("GetTimeZoneInformation", my_GetTimeZoneInformation);
    iat_override("timeGetDevCaps", my_timeGetDevCaps);
    iat_override("timeBeginPeriod", my_timePeriod);
    iat_override("timeEndPeriod", my_timePeriod);
    iat_override("IsDebuggerPresent", my_IsDebuggerPresent);
    iat_override("GlobalMemoryStatus", my_GlobalMemoryStatus);
    iat_override("GetDiskFreeSpaceA", my_GetDiskFreeSpaceA);
    iat_override("GetUserNameA", my_GetUserNameA);
    if (O.acp) {
        CPINFO ci;
        if (!GetCPInfo(O.acp, &ci)) rh_fatal("--acp %u: not a code page this box has", O.acp);
        iat_override("GetACP", my_GetACP);
        iat_override("GetOEMCP", my_GetOEMCP);
        iat_override("WideCharToMultiByte", my_WideCharToMultiByte);
        iat_override("MultiByteToWideChar", my_MultiByteToWideChar);
        rh_log("acp: retail sees ANSI code page %u (OEM %u); the box's is %u\n", O.acp, my_GetOEMCP(), GetACP());
    }
    iat_override("CreateMutexA", my_CreateMutexA);
    iat_override("OpenMutexA", my_OpenMutexA);
    if (O.sstp_host) sstp_host_install();
    iat_override("FindWindowA", my_FindWindowA);
    iat_try("IsIconic", my_IsIconic);
    if (!O.live) iat_override("WaitMessage", my_WaitMessage);
    iat_override("MessageBoxA", my_MessageBoxA);
    iat_override("RegOpenKeyExA", my_RegOpenKeyExA);
    iat_override_ed("RegCreateKeyExA", my_RegCreateKeyExA);
    iat_override("CreateProcessA", my_CreateProcessA);
    iat_override("CoCreateInstance", my_CoCreateInstance);
    iat_override("RegisterClassExA", my_RegisterClassExA);
    iat_override("CreateWindowExA", my_CreateWindowExA);
    iat_override("ShowWindow", my_ShowWindow);
    iat_try("SetWindowPos", my_SetWindowPos);
    iat_override("MoveWindow", my_MoveWindow);
    iat_override("ClientToScreen", my_ClientToScreen);
    iat_override("SetForegroundWindow", my_SetForegroundWindow);
    iat_override("SetFocus", my_SetFocus);
    iat_override("PostMessageA", my_PostMessageA);
    iat_override("GetForegroundWindow", my_GetForegroundWindow);
    iat_override("GetActiveWindow", my_GetActiveWindow);
    iat_override("SetCursorPos", my_SetCursorPos);
    iat_override("GetCursorPos", my_GetCursorPos);
    iat_try("ClipCursor", my_ClipCursor);
    iat_override("AttachThreadInput", my_AttachThreadInput);
    iat_override("SystemParametersInfoA", my_SystemParametersInfoA);
    iat_override("GetSystemMetrics", my_GetSystemMetrics);
    if (!O.record && !O.live) {
        rh_locale_install();
        iat_override("GetSystemInfo", my_GetSystemInfo);
        iat_override("InitializeCriticalSection", my_InitializeCriticalSection);
        iat_override("DeleteCriticalSection", my_DeleteCriticalSection);
    }
    if (!O.record && !O.live) {
        iat_override("AdjustWindowRectEx", my_AdjustWindowRectEx);
        iat_override("GetClientRect", my_GetClientRect);
        iat_override("GetWindowRect", my_GetWindowRect);
    }
    {   /* what the box's own window manager says (the reference values above are the Windows box's) */
        RECT d = { 0 }, f = { 0, 0, 640, 480 }, p = { 0, 0, 640, 480 };
        GetWindowRect(GetDesktopWindow(), &d);
        AdjustWindowRectEx(&f, 0x10cb0000, FALSE, 0);
        AdjustWindowRectEx(&p, 0x90000000, FALSE, 0);
        rh_log("win: desktop %ld,%ld,%ld,%ld frame %ld,%ld,%ld,%ld popup %ld,%ld,%ld,%ld\n", d.left, d.top, d.right, d.bottom,
               f.left, f.top, f.right, f.bottom, p.left, p.top, p.right, p.bottom);
    }
    if (!O.no_arena) rh_heap_install();
    if (!O.no_overlay) rh_files_install();
    rh_thread_install();                              /* before handles: thread handles are fakes */
    rh_handles_install();                             /* after files/threads: wraps their overrides */
    rh_gdi_install();
    rh_dinput_install();
    rh_sound_install();
    rh_d3d_install(rh_boundary);
    rh_d3dpx_install();
    rh_movie_install();
#ifndef RH_PRODUCT
    rh_api_install();                                 /* after every override, before the port's binds and the stack switch around them */
#endif
    if (O.standalone) cpuid_install(1);   /* the stub page's room only (see cpuid_install) */
    if (!O.standalone) {   /* (these patch retail's code: the standalone maps none) */
        cpuid_install(0);
        int nc = redirect_calls(ED_COOKIE_INIT, my_security_init_cookie);
        rh_log("hooks: security cookie init %d site(s)\n", nc);
    }
    load_volatile();
    rh_trace_init();
    if (!O.no_uninit && !O.standalone) rh_log("uninit-fix: %d site(s) patched (quirks #10, #14, #15, #65, #71, #73)\n", rh_uninit_install(0));
    if (!O.no_uninit && O.standalone) rh_log("uninit-fix: the standalone reserves %d site(s)' stub room\n", rh_uninit_install(1));
    rh_log("stub page: top %p before the hooks\n", (void *)rh_fixed_code(NULL, 0));
hooks:
    rh_hooks_install();
#ifndef RH_PRODUCT
    if (O.coverage) cov_install();
#endif
    AddVectoredExceptionHandler(0, fault_veh);   /* last: after the savestate tracker's, the traps', the watchpoints' */
#ifndef RH_PRODUCT
    if (g_nw) {
        AddVectoredExceptionHandler(1, watch_veh);
        watch_arm_due();   /* @0: armed before retail's entry (boot-time writes) */
    }
    if (g_ntrap) {
        AddVectoredExceptionHandler(1, trap_veh);
        for (int i = 0; i < g_ntrap; i++) { g_torig[i] = G8(g_tva[i]); G8(g_tva[i]) = 0xCC; }
    }
#endif
    {   /* fiber-switching / host-only thread overrides must run on the caller's stack */
        int k = 0; while (rh_scrub_skip[k]) k++;
        for (int i = 0; rh_thread_noscrub[i] && k < 63; i++) rh_scrub_skip[k++] = rh_thread_noscrub[i];
        for (int i = 0; rh_handles_noscrub[i] && k < 63; i++) rh_scrub_skip[k++] = rh_handles_noscrub[i];
        rh_scrub_skip[k] = NULL;
    }
    if (O.headless && !O.live) {   /* savestates: the import wrappers that touch before a kernel write, every host module's state */
        rh_snap_install();
        rh_snap_register("frame", (void *)&g_frame, sizeof g_frame);
        rh_snap_register("calls_since_present", &g_calls_since_present, sizeof g_calls_since_present);
        rh_snap_register("focus_synth", &g_synth_act, sizeof g_synth_act); rh_snap_register("focus_left", &g_blur_left, sizeof g_blur_left);
        rh_snap_register("focus_out", &g_blurred, sizeof g_blurred);
        rh_snap_register("post_synth", &g_synth_post, sizeof g_synth_post);
        rh_snap_register("wheel_synth", &g_synth_wheel, sizeof g_synth_wheel);
        rh_snap_register("keydown_synth", &g_synth_keydown, sizeof g_synth_keydown);
        rh_snap_register("creep", &g_creep_ms, sizeof g_creep_ms);
        rh_snap_register("gesp", &g_gesp, sizeof g_gesp); rh_snap_register("gseh", &g_gseh, sizeof g_gseh);
        rh_snap_register("gtib_lo", &g_gtib_lo, sizeof g_gtib_lo); rh_snap_register("gtib_hi", &g_gtib_hi, sizeof g_gtib_hi);
        void rh_d3dpx_snapreg(void), rh_sound_snapreg(void), rh_dinput_snapreg(void), rh_trace_snapreg(void), rh_handles_snapreg(void),
             rh_gdi_snapreg(void), rh_thread_snapreg(void), rh_hooks_snapreg(void), rh_dev_snapreg(void);
        rh_d3dpx_snapreg(); rh_sound_snapreg(); rh_dinput_snapreg(); rh_trace_snapreg(); rh_d3d_snapreg(); rh_handles_snapreg(); rh_gdi_snapreg();
        rh_thread_snapreg(); rh_hooks_snapreg(); rh_dev_snapreg();
        if (!O.no_arena) rh_snap_module("heap", rh_heap_meta_save, rh_heap_snap_restore, rh_heap_meta_free);
    }
    if (!O.standalone && !O.live) {
        rh_scrub_after_install();                     /* retail entry points that run system COM code on its stack */
        rh_scrub_before_install();                    /* retail call sites the port's gates mirror */
    }
    rh_scrub_iat();                                   /* last: wraps every IAT slot incl. our overrides */
#ifdef DE_GAME_YSF
    rh_hooks_late();                                  /* the port's binds: the IAT slots as retail will read them */
#endif
    if (O.trace && !O.frames) O.frames = rh_trace_last_frame() + O.tail;
    if (O.serve) {
        if (!O.headless) rh_fatal("--serve needs --headless (savestates)");
        O.frames = 0xffffffffu;                       /* a session ends by quit / idle, never by a frame count */
    }
    rh_log("rhost: frames<=%u qpf=%u realtime=%d quiet=%d audible=%d arena=%d overlay=%d fiber=%d d3dpx=%d headless=%d\n",
           O.frames, O.qpf, O.realtime, O.quiet, O.audible, !O.no_arena, !O.no_overlay, !O.no_fiber, !O.no_d3dpx, O.headless);
    if (O.standalone || O.survey) rh_sa_install(exe_abs, &img);   /* last patch: seal + audit + the trap / the survey's traps */
    host_stack_init();
    if (!O.live) { rh_dinput_frame(0); fls_pin(); }
    if (!O.record && !O.live && O.stall_wall_ms) CloseHandle(CreateThread(NULL, 0, watchdog, NULL, 0, NULL));
    call_on_stack((void *)(uintptr_t)img.entry, NULL, MAIN_STACK_LO, MAIN_STACK_HI - 192);   /* CRT entry: never returns */
    finish("entry-returned");
    return 0;
}
