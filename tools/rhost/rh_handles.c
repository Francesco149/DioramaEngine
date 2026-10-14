/* rh_handles.c — deterministic kernel handle values for retail.
 *
 * Kernel handle numbers depend on everything else the process opened first (driver/DLL
 * threads, our own host), so the values retail stores (CRT __pioinfo osfhnd, the archive
 * slots' file + mapping handles, the sound thread handle, ...) would differ run-to-run.
 * Every handle-RETURNING retail import that yields a kernel object gets a fake,
 * sequence-numbered handle; every handle-CONSUMING retail import translates it back.
 * Handles retail never received from us (pseudo handles, NULL, INVALID_HANDLE_VALUE) pass
 * through unchanged. Installed AFTER rh_files/rh_thread so it wraps their overrides.
 * (openrecet / OpenSummoners origin.) */
#include "rhost.h"

#define FAKE_BASE 0x7E000000u
#define FAKE_MAX  8192
static HANDLE g_real[FAKE_MAX];
static uint32_t g_next;                  /* next fake index (monotonic: never reused) */
static CRITICAL_SECTION g_lk;
static long g_live;

HANDLE rh_handle_fake(HANDLE real);
static HANDLE fake_of(HANDLE real)
{
    if (real == NULL || real == INVALID_HANDLE_VALUE) return real;
    EnterCriticalSection(&g_lk);
    if (g_next >= FAKE_MAX) { LeaveCriticalSection(&g_lk); rh_fatal("rh_handles: more than %d handles", FAKE_MAX); }
    uint32_t k = g_next++;
    g_real[k] = real; g_live++;
    LeaveCriticalSection(&g_lk);
    return (HANDLE)(uintptr_t)(FAKE_BASE + 4u * k);
}
HANDLE rh_handle_fake(HANDLE real) { return fake_of(real); }
HANDLE rh_handle_real(HANDLE h);
static HANDLE real_of(HANDLE h)
{
    uint32_t v = (uint32_t)(uintptr_t)h;
    if (v < FAKE_BASE || v >= FAKE_BASE + 4u * FAKE_MAX || (v & 3)) return h;
    HANDLE r = g_real[(v - FAKE_BASE) >> 2];
    return r ? r : INVALID_HANDLE_VALUE;
}
HANDLE rh_handle_real(HANDLE h) { return real_of(h); }
static void forget(HANDLE h)
{
    uint32_t v = (uint32_t)(uintptr_t)h;
    if (v < FAKE_BASE || v >= FAKE_BASE + 4u * FAKE_MAX || (v & 3)) return;
    EnterCriticalSection(&g_lk); g_real[(v - FAKE_BASE) >> 2] = NULL; g_live--; LeaveCriticalSection(&g_lk);
}

/* the previous IAT targets (possibly rhost's own overlay / deferral wrappers) */
typedef HANDLE (WINAPI *cfa_t)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
typedef HANDLE (WINAPI *cfw_t)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
typedef HANDLE (WINAPI *ct_t)(LPSECURITY_ATTRIBUTES, SIZE_T, LPTHREAD_START_ROUTINE, LPVOID, DWORD, LPDWORD);
typedef HANDLE (WINAPI *cm_t)(LPSECURITY_ATTRIBUTES, BOOL, LPCSTR);
static cfa_t p_CreateFileA; static cfw_t p_CreateFileW; static ct_t p_CreateThread; static cm_t p_CreateMutexA;

static HANDLE WINAPI h_CreateFileA(LPCSTR p, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES sa, DWORD d, DWORD f, HANDLE t)
{ return fake_of(p_CreateFileA(p, a, s, sa, d, f, real_of(t))); }
static HANDLE WINAPI h_CreateFileW(LPCWSTR p, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES sa, DWORD d, DWORD f, HANDLE t)
{ return fake_of(p_CreateFileW(p, a, s, sa, d, f, real_of(t))); }
static HANDLE WINAPI h_CreateThread(LPSECURITY_ATTRIBUTES sa, SIZE_T st, LPTHREAD_START_ROUTINE fn, LPVOID arg, DWORD fl, LPDWORD tid)
{ return fake_of(p_CreateThread(sa, st, fn, arg, fl, tid)); }
static HANDLE WINAPI h_CreateMutexA(LPSECURITY_ATTRIBUTES sa, BOOL own, LPCSTR name)
{ HANDLE h = fake_of(p_CreateMutexA(sa, own, name)); SetLastError(0); return h; }
static BOOL WINAPI h_ReleaseMutex(HANDLE h) { return ReleaseMutex(real_of(h)); }
static HANDLE WINAPI h_CreateFileMappingA(HANDLE f, LPSECURITY_ATTRIBUTES sa, DWORD prot, DWORD hi, DWORD lo, LPCSTR name)
{ return fake_of(CreateFileMappingA(real_of(f), sa, prot, hi, lo, name)); }
static LPVOID WINAPI h_MapViewOfFile(HANDLE m, DWORD acc, DWORD hi, DWORD lo, SIZE_T n)
{ return MapViewOfFile(real_of(m), acc, hi, lo, n); }
static BOOL WINAPI h_CloseHandle(HANDLE h)
{ BOOL r = CloseHandle(real_of(h)); forget(h); return r; }
static BOOL WINAPI h_ReadFile(HANDLE h, LPVOID b, DWORD n, LPDWORD got, LPOVERLAPPED o)
{ return ReadFile(real_of(h), b, n, got, o); }
static BOOL WINAPI h_WriteFile(HANDLE h, LPCVOID b, DWORD n, LPDWORD put, LPOVERLAPPED o)
{ return WriteFile(real_of(h), b, n, put, o); }
static DWORD WINAPI h_SetFilePointer(HANDLE h, LONG lo, PLONG hi, DWORD m)
{ return SetFilePointer(real_of(h), lo, hi, m); }
static DWORD WINAPI h_GetFileSize(HANDLE h, LPDWORD hi) { return GetFileSize(real_of(h), hi); }
static DWORD WINAPI h_GetFileType(HANDLE h) { return GetFileType(real_of(h)); }
static BOOL WINAPI h_FlushFileBuffers(HANDLE h) { return FlushFileBuffers(real_of(h)); }
static BOOL WINAPI h_SetEndOfFile(HANDLE h) { return SetEndOfFile(real_of(h)); }
static BOOL WINAPI h_SetStdHandle(DWORD n, HANDLE h) { (void)n; (void)h; return TRUE; }   /* never touch the host's std handles */
typedef DWORD (WINAPI *wfso_t)(HANDLE, DWORD);
typedef DWORD (WINAPI *st_t)(HANDLE);
typedef BOOL (WINAPI *stp_t)(HANDLE, int);
typedef DWORD_PTR (WINAPI *sta_t)(HANDLE, DWORD_PTR);
typedef BOOL (WINAPI *tt_t)(HANDLE, DWORD);
static wfso_t p_WaitForSingleObject; static st_t p_SuspendThread, p_ResumeThread; static stp_t p_SetThreadPriority;
static sta_t p_SetThreadAffinityMask; static tt_t p_TerminateThread;
static DWORD WINAPI h_WaitForSingleObject(HANDLE h, DWORD ms) { return p_WaitForSingleObject(real_of(h), ms); }
static DWORD WINAPI h_SuspendThread(HANDLE h) { return p_SuspendThread(real_of(h)); }
static DWORD WINAPI h_ResumeThread(HANDLE h) { return p_ResumeThread(real_of(h)); }
static BOOL WINAPI h_SetThreadPriority(HANDLE h, int p) { return p_SetThreadPriority(real_of(h), p); }
static DWORD_PTR WINAPI h_SetThreadAffinityMask(HANDLE h, DWORD_PTR m) { return p_SetThreadAffinityMask(real_of(h), m); }
static BOOL WINAPI h_TerminateThread(HANDLE h, DWORD c) { return p_TerminateThread(real_of(h), c); }
static BOOL WINAPI h_ReadFileEx(HANDLE h, LPVOID b, DWORD n, LPOVERLAPPED o, LPOVERLAPPED_COMPLETION_ROUTINE cr)
{ return ReadFileEx(real_of(h), b, n, o, cr); }
static BOOL WINAPI h_WriteFileEx(HANDLE h, LPCVOID b, DWORD n, LPOVERLAPPED o, LPOVERLAPPED_COMPLETION_ROUTINE cr)
{ return WriteFileEx(real_of(h), b, n, o, cr); }
static BOOL WINAPI h_GetFileTime(HANDLE h, LPFILETIME c, LPFILETIME a, LPFILETIME w) { return GetFileTime(real_of(h), c, a, w); }

/* these may switch fibers (rh_thread.c): they must run on the caller's own stack */
void *rh_handles_noscrub[] = { (void *)h_WaitForSingleObject, (void *)h_SuspendThread, (void *)h_ResumeThread,
                               (void *)h_TerminateThread, NULL };

void rh_handles_install(void)
{
    InitializeCriticalSection(&g_lk);
    p_CreateFileA = (cfa_t)iat_lookup("CreateFileA");
    p_CreateFileW = (cfw_t)iat_lookup("CreateFileW");
    p_CreateThread = (ct_t)iat_lookup("CreateThread");
    p_CreateMutexA = (cm_t)iat_lookup("CreateMutexA");
    /* iat_try: wrap whatever this edition imports */
    if (p_CreateFileA) iat_override("CreateFileA", h_CreateFileA);
    if (p_CreateFileW) iat_override("CreateFileW", h_CreateFileW);
    if (p_CreateThread) iat_override("CreateThread", h_CreateThread);
    if (p_CreateMutexA) iat_override("CreateMutexA", h_CreateMutexA);
    iat_try("ReleaseMutex", h_ReleaseMutex);
    iat_try("CreateFileMappingA", h_CreateFileMappingA);
    iat_try("MapViewOfFile", h_MapViewOfFile);
    iat_try("CloseHandle", h_CloseHandle);
    iat_try("ReadFile", h_ReadFile);
    iat_try("WriteFile", h_WriteFile);
    iat_try("SetFilePointer", h_SetFilePointer);
    iat_try("GetFileSize", h_GetFileSize);
    iat_try("GetFileType", h_GetFileType);
    iat_try("FlushFileBuffers", h_FlushFileBuffers);
    iat_try("SetEndOfFile", h_SetEndOfFile);
    iat_try("SetStdHandle", h_SetStdHandle);
    iat_try("ReadFileEx", h_ReadFileEx);
    iat_try("WriteFileEx", h_WriteFileEx);
    iat_try("GetFileTime", h_GetFileTime);
    /* thread APIs: whatever rh_thread installed (fibers) or the real ones */
#define WRAP(n) if ((p_##n = (__typeof__(p_##n))iat_lookup(#n))) iat_override(#n, h_##n)
    WRAP(WaitForSingleObject); WRAP(SuspendThread); WRAP(ResumeThread); WRAP(SetThreadPriority);
    WRAP(SetThreadAffinityMask); WRAP(TerminateThread);
#undef WRAP
}

long rh_handles_live(void) { return g_live; }
