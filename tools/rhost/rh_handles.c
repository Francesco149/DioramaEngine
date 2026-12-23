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
{ HANDLE r = p_CreateMutexA(sa, own, name); const DWORD e = GetLastError(); HANDLE h = fake_of(r); SetLastError(e); return h; }
static BOOL WINAPI h_ReleaseMutex(HANDLE h) { return ReleaseMutex(real_of(h)); }
/* a NAMED mapping is session-global: parallel runs (-j N) would share retail's "ys6_win_share" (the screenshot's hand-off
 * to config.exe, 0x430410) — each run gets its own (the name + the process id); the last share is kept for rh_config_shot */
static HANDLE g_share;
static HANDLE WINAPI h_CreateFileMappingA(HANDLE f, LPSECURITY_ATTRIBUTES sa, DWORD prot, DWORD hi, DWORD lo, LPCSTR name)
{
    char nm[96];
    if (name) snprintf(nm, sizeof nm, "%s-rhost%lu", name, (unsigned long)GetCurrentProcessId());
    HANDLE r = CreateFileMappingA(real_of(f), sa, prot, hi, lo, name ? nm : NULL);
    if (name && !strcmp(name, ED_SHARE)) g_share = r;
    return fake_of(r);
}

/* `config.exe -s` (Falcom's configuration tool, not part of ys6_win_dx9.exe) emulated for 0x430410: the share holds
 * +0 the done flag (retail sleeps 100 ms at a time while it is 0), +4 the pitch, +8 width, +12 height, +16 the file name
 * ("screenshot\\imgNN.png", relative to the game dir), +96 the pixels (32-bit BGRA rows, top-down). Writes a PNG of
 * them (RGB, stored deflate — config.exe's own encoder is not ours to copy; the file is the hand-off's evidence: rhost.py
 * hashes the run's screenshot\\ = "screenshots" in expected.json) through the overlay and sets the flag. */
static uint32_t crc_tab[256];
static uint32_t crc32_of(uint32_t c, const uint8_t *p, size_t n)
{
    if (!crc_tab[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t v = i; for (int k = 0; k < 8; k++) v = v & 1 ? 0xEDB88320u ^ (v >> 1) : v >> 1; crc_tab[i] = v; }
    c = ~c; while (n--) c = crc_tab[(c ^ *p++) & 0xff] ^ (c >> 8); return ~c;
}
static void be32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
static void png_chunk(FILE *f, const char *type, const uint8_t *d, uint32_t n)
{
    uint8_t h[8]; be32(h, n); memcpy(h + 4, type, 4); fwrite(h, 1, 8, f); if (n) fwrite(d, 1, n, f);
    uint32_t c = crc32_of(crc32_of(0, (const uint8_t *)type, 4), d, n); be32(h, c); fwrite(h, 1, 4, f);
}
int rh_config_shot(void)
{
    if (!g_share) return 0;
    uint8_t *v = MapViewOfFile(g_share, FILE_MAP_ALL_ACCESS, 0, 0, 0);
    if (!v) return 0;
    uint32_t pitch = *(uint32_t *)(v + 4), w = *(uint32_t *)(v + 8), h = *(uint32_t *)(v + 12);
    char name[80]; snprintf(name, sizeof name, "%s", (const char *)(v + 16));
    char hp[MAX_PATH]; const char *q = rh_files_write_path(name, hp, sizeof hp);
    size_t row = 1 + (size_t)w * 3, raw = row * h;
    uint8_t *z = malloc(2 + raw + (raw / 65535 + 1) * 5 + 4), *o = z, *r = malloc(raw);
    for (uint32_t y = 0; y < h; y++) {
        uint8_t *d = r + y * row; const uint8_t *src = v + 96 + (size_t)y * pitch; *d++ = 0;
        for (uint32_t x = 0; x < w; x++, src += 4) { *d++ = src[2]; *d++ = src[1]; *d++ = src[0]; }
    }
    *o++ = 0x78; *o++ = 0x01;
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < raw; i++) { a = (a + r[i]) % 65521u; b = (b + a) % 65521u; }
    for (size_t i = 0; i < raw || !raw; ) {
        size_t n = raw - i > 65535 ? 65535 : raw - i;
        *o++ = (uint8_t)(i + n == raw); *o++ = (uint8_t)n; *o++ = (uint8_t)(n >> 8); *o++ = (uint8_t)~n; *o++ = (uint8_t)(~n >> 8);
        memcpy(o, r + i, n); o += n; i += n;
        if (!raw) break;
    }
    be32(o, (b << 16) | a); o += 4;
    FILE *f = fopen(q, "wb");
    if (f) {
        static const uint8_t sig[8] = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10 };
        uint8_t ih[13]; be32(ih, w); be32(ih + 4, h); ih[8] = 8; ih[9] = 2; ih[10] = ih[11] = ih[12] = 0;
        fwrite(sig, 1, 8, f); png_chunk(f, "IHDR", ih, 13); png_chunk(f, "IDAT", z, (uint32_t)(o - z)); png_chunk(f, "IEND", NULL, 0);
        fclose(f);
    }
    rh_log("config.exe -s (emulated): %s %ux%u pitch %u → %s%s\n", name, w, h, pitch, q, f ? "" : " (open FAILED)");
    free(z); free(r);
    *(volatile uint32_t *)v = 1;
    UnmapViewOfFile(v);
    return 1;
}
#ifdef DE_GAME_YSF
/* Felghana maps its archives (data.na, 910 MB, then data_us.na, 24 MB) and keeps both addresses in its state (0x601eb4, 0x601ec4).
 * Left alone, a view lands where the host's earlier allocations leave room (a shadow's savestates, the box's modules, a real
 * device's): both places are held from the start and given out in mapping order — where headless runs had the first (0x7fff0000),
 * and above it, below DEV (0xD0000000), the second. Seen 2026-12-22 on the Windows box: the second pin at 0x025f0000 is taken there
 * (two runs' views 0x04970000 / 0x048e0000); with only one pin at 0xC0000000, a real-device run (no DEV) put data.na on it and
 * data_us.na floated. A mapping handle mapped again (a shadow's re-run: the first view still stands, and there is no room for
 * another) gives the view it has. */
static struct { uint32_t at, size; int held; } g_pin[2] = { { 0x7fff0000u, 0x37000000u, 0 }, { 0xC0000000u, 0x01800000u, 0 } };
static struct { HANDLE m; void *v; } g_view[8];
static int view_hold(int k)
{
    g_pin[k].held = VirtualAlloc((void *)(uintptr_t)g_pin[k].at, g_pin[k].size, MEM_RESERVE, PAGE_NOACCESS) != NULL;
    return g_pin[k].held;
}
static void view_hold_all(void)
{
    for (int k = 0; k < 2; k++)
        if (!view_hold(k)) rh_log("rh_handles: the archive view's place %08x is taken\n", g_pin[k].at);
}
static LPVOID WINAPI h_MapViewOfFile(HANDLE m, DWORD acc, DWORD hi, DWORD lo, SIZE_T n)
{
    void *v = NULL;
    for (int i = 0; i < 8; i++) if (g_view[i].v && g_view[i].m == m) return g_view[i].v;
    for (int k = 0; !v && k < 2; k++) {
        if (!g_pin[k].held) continue;
        VirtualFree((void *)(uintptr_t)g_pin[k].at, 0, MEM_RELEASE); g_pin[k].held = 0;
        v = MapViewOfFileEx(real_of(m), acc, hi, lo, n, (void *)(uintptr_t)g_pin[k].at);
        if (!v) view_hold(k);
    }
    if (!v) {
        v = MapViewOfFile(real_of(m), acc, hi, lo, n);
        rh_log("rh_handles: an archive view at %p: no pinned place for it (the state is host-dependent)\n", v);
    }
    for (int i = 0; v && i < 8; i++) if (!g_view[i].v) { g_view[i].m = m; g_view[i].v = v; break; }
    return v;
}
static BOOL WINAPI h_UnmapViewOfFile(LPCVOID p)
{
    for (int i = 0; i < 8; i++) if (g_view[i].v == p) g_view[i].v = NULL;
    return UnmapViewOfFile(p);
}
#else
static LPVOID WINAPI h_MapViewOfFile(HANDLE m, DWORD acc, DWORD hi, DWORD lo, SIZE_T n)
{ return MapViewOfFile(real_of(m), acc, hi, lo, n); }
#endif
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
#ifdef DE_GAME_YSF
    iat_try("UnmapViewOfFile", h_UnmapViewOfFile);
    view_hold_all();
#endif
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
    hsave_t *s = rh_xcalloc(1, sizeof *s);
    s->next = g_next; s->live = g_live;
    s->real = rh_xmalloc((g_next ? g_next : 1) * sizeof(HANDLE)); memcpy(s->real, g_real, g_next * sizeof(HANDLE));
    s->wr = rh_xmalloc(g_next ? g_next : 1); memcpy(s->wr, g_write, g_next);
    s->f = rh_xmalloc((g_next ? g_next : 1) * sizeof *s->f);
    s->nwf = g_nwf;
    for (int i = 0; i < g_nwf; i++) { s->wn[i] = g_wf[i].n; s->wd[i] = g_wf[i].n > 0 ? memcpy(rh_xmalloc((size_t)g_wf[i].n), g_wf[i].data, (size_t)g_wf[i].n) : NULL; }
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
        free(w->data); w->n = n; w->data = n > 0 ? memcpy(rh_xmalloc((size_t)n), d, (size_t)n) : NULL;
        rh_log("rh_handles: restore rolled %s back to %d bytes (f%u)\n", w->path, n, g_frame);
    }
    for (uint32_t i = 0; i < s->nf; i++) { LONG hi = s->f[i].hi; HANDLE r = g_real[s->f[i].k]; if (r) SetFilePointer(r, s->f[i].lo, &hi, FILE_BEGIN); }
}
static void h_free(void *p) { hsave_t *s = p; for (int i = 0; i < s->nwf; i++) free(s->wd[i]); free(s->real); free(s->wr); free(s->f); free(s); }
void rh_handles_snapreg(void) { rh_snap_module("handles", h_save, h_restore, h_free); }
