/* rh_thread.c — retail's threads as fibers on the main thread, timer callbacks on the virtual
 * clock, sleeps and waits made deterministic.
 *
 * Retail Ys VI has ONE worker thread: the sound thread (FUN_004d59b0, started by
 * InitSoundSystem FUN_004d5b90 → ThreadObj::Start FUN_004edc70 → _beginthreadex → CreateThread).
 * Its loop drains the sound command queue under a critical section, updates the streams, then
 * `SleepEx(16 - elapsed)`. Pause = state flag 2 → the thread SuspendThread()s itself
 * (FUN_004edcc0); stop = flag 1 + ResumeThread + WaitForSingleObject(500) → _endthreadex.
 *
 * Here CreateThread makes a FIBER (real Win32 fibers: per-fiber FLS keeps the VC9 CRT's
 * per-thread data — errno, rand seed — apart). The schedule is a pure function of the main
 * thread's progress:
 *   - at each frame boundary (Present): due timer callbacks, then every runnable fiber once
 *     (until it yields);
 *   - a fiber yields on SleepEx/Sleep with a finite time, on SuspendThread(itself) (not run
 *     again until ResumeThread), and on ExitThread (dead);
 *   - main's WaitForSingleObject(thread) runs the fiber until it is dead (or stops yielding
 *     progress).
 * Alertable INFINITE SleepEx stays real: it is how retail collects ReadFileEx completions
 * (FUN_004d3240, File::Read) — the APC runs on this thread whichever fiber waits.
 * The main thread's own short sleeps (FUN_0040ae90's SleepEx(0|1) every 16 pump iterations,
 * the archive read throttle) only flush APCs (SleepEx(0, TRUE)).
 * timeSetEvent (the credits-roll timer, FUN_0040c0c0: 20 ms periodic) fires its callback on the
 * main thread at frame boundaries, once per elapsed period of virtual time.
 * --no-fiber: real threads and timers (nondeterministic; for comparison).
 * The product (O.live, diorama-standalone.exe) keeps the fiber (the hook frames are one set per process: a second real
 * thread entering port code through a thunk would share them); its timers and the main thread's sleeps are real. */
#include "rhost.h"

HANDLE rh_handle_real(HANDLE h);

typedef struct {
    HANDLE ev;                     /* the real handle retail gets (an event, set on exit) */
    LPVOID fiber;
    LPTHREAD_START_ROUTINE fn; LPVOID arg;
    int suspend, dead;
    DWORD code, tid;
    uint32_t runs, yields;
    uint32_t stack_hint;
} rthread_t;
#define MAXT 8
static rthread_t g_th[MAXT]; static int g_nth;
static LPVOID g_main_fiber;
static rthread_t *g_cur;           /* the retail fiber running now, NULL = main */
static long g_sleeps_main, g_sleeps_fiber, g_alert_inf;

typedef struct { UINT id; UINT period; uint32_t next; LPTIMECALLBACK cb; DWORD_PTR user; UINT flags; int live; uint32_t fired; } vtimer_t;
static vtimer_t g_tm[16]; static int g_ntm; static UINT g_tm_seq;

int rh_in_retail_fiber(void) { return g_cur != NULL; }

static rthread_t *find(HANDLE h)
{
    for (int i = 0; i < g_nth; i++) if (g_th[i].ev == h) return &g_th[i];
    return NULL;
}
static void yield(void)
{
    rthread_t *t = g_cur;
    t->yields++;
    g_cur = NULL;
    SwitchToFiber(g_main_fiber);
}
static void run(rthread_t *t)
{
    if (t->dead || t->suspend > 0 || g_cur) return;
    g_cur = t;
    t->runs++;
    SwitchToFiber(t->fiber);
    g_cur = NULL;
}

static VOID WINAPI my_ExitThread(DWORD code);
static VOID CALLBACK fiber_entry(LPVOID p)
{
    rthread_t *t = p;
    MEMORY_BASIC_INFORMATION mi; memset(&mi, 0, sizeof mi); VirtualQuery(&mi, &mi, sizeof mi);
    t->stack_hint = (uint32_t)(uintptr_t)mi.AllocationBase;
    if (O.log_thread) rh_log("thread: fiber %u starts fn %p (stack %08x, frame %u)\n", t->tid, (void *)t->fn, t->stack_hint, g_frame);
    my_ExitThread(t->fn(t->arg));
}

static HANDLE WINAPI my_CreateThread(LPSECURITY_ATTRIBUTES sa, SIZE_T stack, LPTHREAD_START_ROUTINE fn, LPVOID arg, DWORD fl, LPDWORD tid)
{
    if (g_nth >= MAXT) rh_fatal("rh_thread: more than %d retail threads", MAXT);
    (void)sa;
    if (!g_main_fiber) {
        g_main_fiber = ConvertThreadToFiber(NULL);
        if (!g_main_fiber) g_main_fiber = GetCurrentFiber();
    }
    rthread_t *t = &g_th[g_nth++];
    memset(t, 0, sizeof *t);
    t->fn = fn; t->arg = arg;
    t->tid = 0x1000u + (DWORD)g_nth;
    t->suspend = (fl & CREATE_SUSPENDED) ? 1 : 0;
    t->ev = CreateEventA(NULL, TRUE, FALSE, NULL);
    t->fiber = CreateFiber(stack ? stack : 0x100000, fiber_entry, t);
    if (!t->fiber) rh_fatal("rh_thread: CreateFiber failed (%lu)", GetLastError());
    if (tid) *tid = t->tid;
    rh_log("thread: CreateThread(fn %p, arg %p, flags %lx) -> fiber tid %lx (frame %u)\n", (void *)fn, arg, (unsigned long)fl, (unsigned long)t->tid, g_frame);
    return t->ev;
}
static VOID WINAPI my_ExitThread(DWORD code)
{
    rthread_t *t = g_cur;
    if (!t) { rh_log("thread: main ExitThread(%lu) at frame %u\n", (unsigned long)code, g_frame); rh_finish("game-exit"); }
    t->dead = 1; t->code = code;
    SetEvent(t->ev);
    if (O.log_thread) rh_log("thread: fiber %lx exits (%lu) at frame %u\n", (unsigned long)t->tid, (unsigned long)code, g_frame);
    g_cur = NULL;
    SwitchToFiber(g_main_fiber);
    rh_fatal("rh_thread: a dead fiber was resumed");
}
static DWORD WINAPI my_SuspendThread(HANDLE h)
{
    rthread_t *t = find(h);
    if (!t) return SuspendThread(h);
    DWORD prev = (DWORD)t->suspend++;
    if (O.log_thread) rh_log("thread: SuspendThread(%lx) -> %d (frame %u)\n", (unsigned long)t->tid, t->suspend, g_frame);
    if (g_cur == t) yield();
    return prev;
}
static DWORD WINAPI my_ResumeThread(HANDLE h)
{
    rthread_t *t = find(h);
    if (!t) return ResumeThread(h);
    DWORD prev = (DWORD)t->suspend;
    if (t->suspend > 0) t->suspend--;
    if (O.log_thread) rh_log("thread: ResumeThread(%lx) -> %d (frame %u)\n", (unsigned long)t->tid, t->suspend, g_frame);
    return prev;
}
static BOOL WINAPI my_TerminateThread(HANDLE h, DWORD code)
{
    rthread_t *t = find(h);
    if (!t) return TerminateThread(h, code);
    t->dead = 1; t->code = code; SetEvent(t->ev);
    return TRUE;
}
static DWORD WINAPI my_WaitForSingleObject(HANDLE h, DWORD ms)
{
    rthread_t *t = find(h);
    if (!t || g_cur) return WaitForSingleObject(h, ms);
    for (int i = 0; i < 1000 && !t->dead; i++) {
        if (t->suspend > 0) break;
        run(t);
    }
    if (O.log_thread) rh_log("thread: WaitForSingleObject(%lx, %lu) -> %s (frame %u)\n", (unsigned long)t->tid, (unsigned long)ms, t->dead ? "exited" : "timeout", g_frame);
    return t->dead ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
}
static BOOL WINAPI my_SetThreadPriority(HANDLE h, int p) { return find(h) ? TRUE : SetThreadPriority(h, p); }
static DWORD_PTR WINAPI my_SetThreadAffinityMask(HANDLE h, DWORD_PTR m) { (void)m; return find(h) ? 1 : 1; }   /* never pin rhost */
static BOOL WINAPI my_SetProcessAffinityMask(HANDLE h, DWORD_PTR m) { (void)h; (void)m; return TRUE; }
static BOOL WINAPI my_SetPriorityClass(HANDLE h, DWORD c) { (void)h; (void)c; return TRUE; }
static BOOL WINAPI my_SetProcessWorkingSetSize(HANDLE h, SIZE_T a, SIZE_T b) { (void)h; (void)a; (void)b; return TRUE; }
static BOOL WINAPI my_GetProcessAffinityMask(HANDLE h, PDWORD_PTR p, PDWORD_PTR s) { (void)h; *p = 0xff; *s = 0xff; return TRUE; }

/* the CRT copies the thread id into its per-thread data (_tiddata._tid) and the /GS cookie mix;
 * retail itself only hands it to AttachThreadInput (faked in rhost.c): fixed ids, the fiber's own */
static DWORD WINAPI my_GetCurrentThreadId(void) { return g_cur ? g_cur->tid : 0x1000u; }
static DWORD WINAPI my_GetCurrentProcessId(void) { return 0x2000u; }

static DWORD WINAPI my_SleepEx(DWORD ms, BOOL alertable)
{
    if (alertable && ms == INFINITE && rh_pt_run) {   /* an attempt (rh_perturb.c) may wait for a read that never was */
        for (int i = 0; i < 40; i++) { DWORD r = SleepEx(1, TRUE); if (r) { g_alert_inf++; return r; } }
        rh_pt_abort("waits for a read");
    }
    if (alertable && ms == INFINITE) { g_alert_inf++; return SleepEx(INFINITE, TRUE); }
    if (g_cur) { g_sleeps_fiber++; yield(); return 0; }
    g_sleeps_main++;
    if (O.live) return SleepEx(ms, alertable);   /* the product: the main thread sleeps for real */
    if (alertable) return SleepEx(0, TRUE);
    if (O.realtime && ms) Sleep(ms > 20 ? 20 : ms);
    return 0;
}
static VOID WINAPI my_Sleep(DWORD ms) { my_SleepEx(ms, FALSE); }

/* ---- multimedia timers on the virtual clock ---- */
static MMRESULT WINAPI my_timeSetEvent(UINT delay, UINT res, LPTIMECALLBACK cb, DWORD_PTR user, UINT flags)
{
    (void)res;
    int i = 0;
    while (i < g_ntm && g_tm[i].live) i++;
    if (i == 16) return 0;
    if (i == g_ntm) g_ntm++;
    vtimer_t *v = &g_tm[i];
    memset(v, 0, sizeof *v);
    v->id = ++g_tm_seq; v->period = delay ? delay : 1; v->next = rh_vms() + v->period;
    v->cb = cb; v->user = user; v->flags = flags; v->live = 1;
    rh_log("thread: timeSetEvent(%u ms, cb %p, flags %x) -> %u (frame %u)\n", delay, (void *)cb, flags, v->id, g_frame);
    return v->id;
}
static MMRESULT WINAPI my_timeKillEvent(UINT id)
{
    for (int i = 0; i < g_ntm; i++) if (g_tm[i].live && g_tm[i].id == id) {
        g_tm[i].live = 0;
        rh_log("thread: timeKillEvent(%u) after %u callbacks (frame %u)\n", id, g_tm[i].fired, g_frame);
        return TIMERR_NOERROR;
    }
    return MMSYSERR_INVALPARAM;
}

void rh_thread_frame(void)
{
    if (O.no_fiber) return;
    uint32_t now = rh_vms();
    for (int i = 0; i < g_ntm; i++) {
        vtimer_t *v = &g_tm[i];
        while (v->live && (int32_t)(now - v->next) >= 0) {
            v->fired++;
            v->cb(v->id, 0, v->user, 0, 0);
            if (v->flags & TIME_PERIODIC) v->next += v->period;
            else v->live = 0;
        }
    }
    for (int i = 0; i < g_nth; i++) run(&g_th[i]);
}

void rh_thread_report(void)
{
    for (int i = 0; i < g_nth; i++)
        rh_log("thread: fiber %lx fn %p runs=%u yields=%u suspend=%d dead=%d stack=%08x\n", (unsigned long)g_th[i].tid,
               (void *)g_th[i].fn, g_th[i].runs, g_th[i].yields, g_th[i].suspend, g_th[i].dead, g_th[i].stack_hint);
    rh_log("thread: sleeps main=%ld fiber=%ld alertable-infinite=%ld; timers %d\n", g_sleeps_main, g_sleeps_fiber, g_alert_inf, g_ntm);
}

/* overrides that switch fibers must run on the caller's own stack (rh_scrub skip list) */
void *rh_thread_noscrub[] = { (void *)my_ExitThread, (void *)my_SuspendThread, (void *)my_ResumeThread,
                              (void *)my_WaitForSingleObject, (void *)my_SleepEx, (void *)my_Sleep,
                              (void *)my_TerminateThread, NULL };

void rh_thread_install(void)
{
    if (O.no_fiber) { rh_thread_noscrub[0] = NULL; return; }
    iat_override("CreateThread", my_CreateThread);
    iat_override("ExitThread", my_ExitThread);
    iat_override("SuspendThread", my_SuspendThread);
    iat_override("ResumeThread", my_ResumeThread);
    iat_override_ed("TerminateThread", my_TerminateThread);
    iat_override("WaitForSingleObject", my_WaitForSingleObject);
    iat_override("SetThreadPriority", my_SetThreadPriority);
    iat_override("SetThreadAffinityMask", my_SetThreadAffinityMask);
    iat_override("SetProcessAffinityMask", my_SetProcessAffinityMask);
    iat_override("GetProcessAffinityMask", my_GetProcessAffinityMask);
    iat_override("SetPriorityClass", my_SetPriorityClass);
    iat_override("SetProcessWorkingSetSize", my_SetProcessWorkingSetSize);
    iat_override("SleepEx", my_SleepEx);
    iat_override("Sleep", my_Sleep);
    if (!O.live) {   /* the product: the real ids */
        iat_override("GetCurrentThreadId", my_GetCurrentThreadId);
        iat_override("GetCurrentProcessId", my_GetCurrentProcessId);
    }
    iat_override_ed("timeSetEvent", my_timeSetEvent);
    iat_override_ed("timeKillEvent", my_timeKillEvent);
}

/* rh_snap.c: the fibers' bookkeeping and timers are blocks; each live fiber's committed stack is a stack span, and its
 * FIBER block (the context saved when it last switched out: a heap block of the OS's) is copied whole */
static uint32_t fiber_bytes(void *f) { SIZE_T n = HeapSize(GetProcessHeap(), 0, f); return n == (SIZE_T)-1 || !n ? 0x400u : n > 0x2000 ? 0x2000u : (uint32_t)n; }
int rh_thread_stack_spans(uint32_t (*s)[2], int max)
{
    int n = 0;
    for (int i = 0; i < g_nth && n < max; i++) {
        if (g_th[i].dead || !g_th[i].stack_hint) continue;
        uint32_t lo = 0, hi = 0, a = g_th[i].stack_hint;   /* the reservation: committed, non-guard pages at its top */
        for (;;) {
            MEMORY_BASIC_INFORMATION mi;
            if (!VirtualQuery((void *)(uintptr_t)a, &mi, sizeof mi) || (uint32_t)(uintptr_t)mi.AllocationBase != g_th[i].stack_hint) break;
            uint32_t e = (uint32_t)(uintptr_t)mi.BaseAddress + (uint32_t)mi.RegionSize;
            if (mi.State == MEM_COMMIT && !(mi.Protect & PAGE_GUARD)) { if (!lo) lo = (uint32_t)(uintptr_t)mi.BaseAddress; hi = e; }
            a = e;
        }
        if (lo) { s[n][0] = lo; s[n][1] = hi; n++; }
    }
    return n;
}
typedef struct { int n; void *f[MAXT]; uint32_t sz[MAXT]; uint8_t *b[MAXT]; } fsave_t;
static void *fib_save(void)
{
    fsave_t *s = rh_xcalloc(1, sizeof *s);
    for (int i = 0; i < g_nth; i++) {
        if (!g_th[i].fiber) continue;
        s->f[s->n] = g_th[i].fiber; s->sz[s->n] = fiber_bytes(g_th[i].fiber);
        s->b[s->n] = rh_xmalloc(s->sz[s->n]); memcpy(s->b[s->n], g_th[i].fiber, s->sz[s->n]); s->n++;
    }
    return s;
}
static void fib_restore(const void *p) { const fsave_t *s = p; for (int i = 0; i < s->n; i++) memcpy(s->f[i], s->b[i], s->sz[i]); }
static void fib_free(void *p) { fsave_t *s = p; for (int i = 0; i < s->n; i++) free(s->b[i]); free(s); }
void rh_thread_snapreg(void)
{
    rh_snap_register("threads", g_th, sizeof g_th); rh_snap_register("nthreads", &g_nth, sizeof g_nth);
    rh_snap_register("timers", g_tm, sizeof g_tm); rh_snap_register("ntimers", &g_ntm, sizeof g_ntm); rh_snap_register("tm_seq", &g_tm_seq, sizeof g_tm_seq);
    rh_snap_register("sleeps_main", &g_sleeps_main, sizeof g_sleeps_main); rh_snap_register("sleeps_fiber", &g_sleeps_fiber, sizeof g_sleeps_fiber);
    rh_snap_module("fibers", fib_save, fib_restore, fib_free);
}
