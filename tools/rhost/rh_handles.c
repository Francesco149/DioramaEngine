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
static uint8_t g_write[FAKE_MAX];        /* opened with write access */
/* disk files (savestates): how each was opened, and whether its real handle has been closed — a restore REOPENS the
 * files the savestate holds open (a never-closed read handle blocked retail's own later write of the same save: boss-1
 * headless kept the load screen's FILE_SHARE_READ handle of ys6_06.nacci, and the slot-7 save failed) */
static struct { char *path; DWORD acc, share, flags; } g_open[FAKE_MAX];
static uint8_t g_closed[FAKE_MAX];
/* files retail WROTE (savestates roll them back): the host path of each and its content as of its last write handle's
 * close (-1 = absent); a savestate copies the table, a restore rewrites / deletes what differs */
#define WF_MAX 64
typedef struct { char path[MAX_PATH]; int32_t n; uint8_t *data; } wfile_t;
static wfile_t g_wf[WF_MAX]; static int g_nwf;
const char *rh_files_write_path(const char *p, char *out, size_t n);
static void wf_read(wfile_t *w)
{
    free(w->data); w->data = NULL; w->n = -1;
    FILE *f = fopen(w->path, "rb"); if (!f) return;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    w->data = malloc(n > 0 ? (size_t)n : 1); w->n = (int32_t)fread(w->data, 1, (size_t)(n > 0 ? n : 0), f); fclose(f);
}
static wfile_t *wf_of(const char *retail_path)
{
    char hp[MAX_PATH]; const char *q = rh_files_write_path(retail_path, hp, sizeof hp);
    for (int i = 0; i < g_nwf; i++) if (!_stricmp(g_wf[i].path, q)) return &g_wf[i];
    if (g_nwf == WF_MAX) return NULL;
    wfile_t *w = &g_wf[g_nwf++]; snprintf(w->path, sizeof w->path, "%s", q); w->n = -1; w->data = NULL;
    return w;
}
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
{
    HANDLE h = fake_of(p_CreateFileA(p, a, s, sa, d, f, real_of(t)));
    uint32_t v = (uint32_t)(uintptr_t)h;
    if (v >= FAKE_BASE && v < FAKE_BASE + 4u * FAKE_MAX) {
        uint32_t k = (v - FAKE_BASE) >> 2;
        g_write[k] = (a & (GENERIC_WRITE | GENERIC_ALL)) != 0;
        free(g_open[k].path); g_open[k].path = _strdup(p); g_open[k].acc = a; g_open[k].share = s; g_open[k].flags = f; g_closed[k] = 0;
        if (O.headless && g_write[k] && h != INVALID_HANDLE_VALUE) wf_of(p);   /* known before the first savestate that sees it */
    }
    return h;
}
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
/* --headless (savestates): a disk file is closed for real (a restore reopens it: rh_snap module below); any other
 * kernel object (mappings, events, thread handles) stays open — a restore to before its close must find it (they leak
 * until exit; the fake numbering stays retail's) */
static int is_file(HANDLE h) { uint32_t v = (uint32_t)(uintptr_t)h; return v >= FAKE_BASE && v < FAKE_BASE + 4u * FAKE_MAX && !(v & 3) && g_open[(v - FAKE_BASE) >> 2].path; }
static BOOL WINAPI h_CloseHandle(HANDLE h)
{
    int file = is_file(h);
    BOOL r = O.headless && real_of(h) != h && !file ? TRUE : CloseHandle(real_of(h));
    if (file) {
        uint32_t k = ((uint32_t)(uintptr_t)h - FAKE_BASE) >> 2;
        g_closed[k] = 1;
        if (O.headless && g_write[k]) { wfile_t *w = wf_of(g_open[k].path); if (w) wf_read(w); }   /* the file as retail left it */
    }
    forget(h);
    return r;
}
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

/* rh_snap.c: the numbering, the fake → real table, and every open disk file's position (ReadFile moves it). A restore
 * closes the real WRITE handles opened after the savestate (retail's lifetime exclusive open of its own exe at the
 * title: still open, the replay's open would fail) and puts the table back. */
typedef struct { uint32_t next; long live; HANDLE *real; uint8_t *wr; uint32_t nf; struct { uint32_t k; LONG lo, hi; } *f; int nwf; int32_t wn[WF_MAX]; uint8_t *wd[WF_MAX]; } hsave_t;
static void *h_save(void)
{
    hsave_t *s = calloc(1, sizeof *s);
    s->next = g_next; s->live = g_live;
    s->real = malloc((g_next ? g_next : 1) * sizeof(HANDLE)); memcpy(s->real, g_real, g_next * sizeof(HANDLE));
    s->wr = malloc(g_next ? g_next : 1); memcpy(s->wr, g_write, g_next);
    s->f = malloc((g_next ? g_next : 1) * sizeof *s->f);
    s->nwf = g_nwf;
    for (int i = 0; i < g_nwf; i++) { s->wn[i] = g_wf[i].n; s->wd[i] = g_wf[i].n > 0 ? memcpy(malloc((size_t)g_wf[i].n), g_wf[i].data, (size_t)g_wf[i].n) : NULL; }
    for (uint32_t k = 0; k < g_next; k++) {
        HANDLE r = g_real[k];
        if (!r || r == INVALID_HANDLE_VALUE || GetFileType(r) != FILE_TYPE_DISK) continue;
        LONG hi = 0; DWORD lo = SetFilePointer(r, 0, &hi, FILE_CURRENT);
        if (lo == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR) continue;
        s->f[s->nf].k = k; s->f[s->nf].lo = (LONG)lo; s->f[s->nf].hi = hi; s->nf++;
    }
    return s;
}
static void h_restore(const void *p)
{
    const hsave_t *s = p;
    for (uint32_t k = 0; k < g_next; k++)   /* a file the savestate does not hold open: close it for real */
        if (g_real[k] && g_open[k].path && !g_closed[k] && (k >= s->next || s->real[k] != g_real[k])) { CloseHandle(g_real[k]); g_closed[k] = 1; }
    memset(g_real, 0, sizeof g_real); memset(g_write, 0, sizeof g_write);
    memcpy(g_real, s->real, s->next * sizeof(HANDLE)); memcpy(g_write, s->wr, s->next);
    for (uint32_t k = 0; k < s->next; k++)   /* a file it holds that has been closed since: reopen it (the overlay resolves the path) */
        if (g_real[k] && g_open[k].path && g_closed[k]) {
            HANDLE r = p_CreateFileA(g_open[k].path, g_open[k].acc, g_open[k].share, NULL, OPEN_EXISTING, g_open[k].flags, NULL);
            if (r == INVALID_HANDLE_VALUE) rh_log("rh_handles: restore cannot reopen %s (err %lu)\n", g_open[k].path, GetLastError());
            g_real[k] = r == INVALID_HANDLE_VALUE ? NULL : r; g_closed[k] = 0;
        }
    g_next = s->next; g_live = s->live;
    for (int i = 0; i < g_nwf; i++) {   /* written files back to the savestate's content (absent then: deleted) */
        wfile_t *w = &g_wf[i];
        int32_t n = i < s->nwf ? s->wn[i] : -1; const uint8_t *d = i < s->nwf ? s->wd[i] : NULL;
        if (n == w->n && (n <= 0 || !memcmp(d, w->data, (size_t)n))) continue;
        if (n < 0) DeleteFileA(w->path);
        else { FILE *f = fopen(w->path, "wb"); if (f) { if (n) fwrite(d, 1, (size_t)n, f); fclose(f); } }
        free(w->data); w->n = n; w->data = n > 0 ? memcpy(malloc((size_t)n), d, (size_t)n) : NULL;
        rh_log("rh_handles: restore rolled %s back to %d bytes (f%u)\n", w->path, n, g_frame);
    }
    for (uint32_t i = 0; i < s->nf; i++) { LONG hi = s->f[i].hi; HANDLE r = g_real[s->f[i].k]; if (r) SetFilePointer(r, s->f[i].lo, &hi, FILE_BEGIN); }
}
static void h_free(void *p) { hsave_t *s = p; for (int i = 0; i < s->nwf; i++) free(s->wd[i]); free(s->real); free(s->wr); free(s->f); free(s); }
void rh_handles_snapreg(void) { rh_snap_module("handles", h_save, h_restore, h_free); }
