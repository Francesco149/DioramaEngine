/* rh_files.c — hermetic file overlay for retail Ys VI (copy-on-write into the run dir).
 *
 * The game dir stays pristine and is never written. Every retail file API that names a path
 * inside the game dir (or a relative one — cwd is the game dir) resolves through:
 *   read  : <rundir>\rel if it exists, else <gamedir>\rel (unless whited-out)
 *   write : <rundir>\rel (copied from the game dir first when the open keeps content)
 * Whited-out unless the run dir provides them:
 *   appdata\     the fake roaming AppData root: retail asks SHGetKnownFolderPath (fetched with
 *                GetProcAddress, FUN_004f1050) / SHGetSpecialFolderLocation (FUN_004f1100) and
 *                gets <gamedir>\appdata, so config (ys6_win.ini) and saves live in the run dir
 *   user\        saves when common.ini UserProfileHere=1 (FUN_004c72b0)
 *   steam_api.dll, Galaxy.dll — retail fopen-probes them (FUN_00408180): absent ⇒ no Steam /
 *                GOG Galaxy calls at all (language stays "english")
 * The fsetup.dll probe (LoadLibraryA walk up from the exe dir, FUN_004f1100) finds nothing.
 * (openrecet / OpenSummoners origin.)
 *
 * A user name / code page (2026-11-30; --user-hex, --acp: a scenario's {"user": {"name", "acp"}}): the known folder is
 * <gamedir>\appdata\<name> (UTF-16, as the shell hands it), so retail's own WideCharToMultiByte(CP_ACP) (0x4f1050) makes
 * the A path — in the code page retail sees (rhost.c: --acp) — and every overlay call takes retail's A path back to UTF-16
 * in that same code page (what the A functions of a box with that ANSI code page do) and runs the W function on the real
 * file system: the run dir holds the name's real directory. A name the code page cannot hold comes out with '?' (the
 * conversion's default char), which Windows rejects in a path (ERROR_INVALID_NAME, 123): no profile, no ini, no saves —
 * on that box retail's own outcome too. rhost.py stages / fetches the profile at appdata\FALCOM: rhost moves it under
 * appdata\<name> at start and back at the end (rh_files_finish). Without either option nothing here changes. */
#include "rhost.h"
#include <shlobj.h>

static char G[MAX_PATH], R[MAX_PATH];
static size_t GL;
static char g_white[64][96]; static int g_nwhite;         /* exact game-relative paths deleted */
static const char *g_white_prefix[] = { "appdata\\", "appdata", "user\\", "user", "steam_api.dll", "galaxy.dll" };
static long g_nopen;
static char g_appdata[MAX_PATH];
static void rh_files_finish_user(void);

/* ---- the user name / code page mode (W calls on the real file system) ---- */
static int g_wide;                         /* --acp or --user-hex given */
static WCHAR GW[MAX_PATH], RW[MAX_PATH], g_user[128], g_appdata_w[MAX_PATH];
static size_t GWL;
static UINT g_cp;
const wchar_t *rh_user_w(void)
{
    static int done;
    if (!done) {
        done = 1;
        if (O.user_hex) {
            size_t n = strlen(O.user_hex) / 4, i;
            if (n >= sizeof g_user / sizeof *g_user || strlen(O.user_hex) % 4) rh_fatal("--user-hex: UTF-16LE hex, < 128 units");
            for (i = 0; i < n; i++) {
                unsigned lo, hi;
                if (sscanf(O.user_hex + 4 * i, "%2x%2x", &lo, &hi) != 2) rh_fatal("--user-hex: not hex");
                g_user[i] = (WCHAR)(lo | hi << 8);
            }
            g_user[i] = 0;
        }
    }
    return g_user[0] ? g_user : NULL;
}
static int a2w(const char *a, WCHAR *w, int n) { return MultiByteToWideChar(g_cp, 0, a, -1, w, n); }
static void w2a(const WCHAR *w, char *a, int n) { WideCharToMultiByte(g_cp, 0, w, -1, a, n, NULL, NULL); }
static int wprefix_white(const WCHAR *rel)
{
    char r8[MAX_PATH * 3];
    WideCharToMultiByte(CP_UTF8, 0, rel, -1, r8, sizeof r8, NULL, NULL);
    for (size_t i = 0; i < 6; i++) {
        static const char *const pre[] = { "appdata\\", "appdata", "user\\", "user", "steam_api.dll", "galaxy.dll" };
        size_t n = strlen(pre[i]);
        if (!_strnicmp(r8, pre[i], n) && (r8[n] == 0 || pre[i][n - 1] == '\\')) return 1;
    }
    return 0;
}

static int prefix_white(const char *rel)
{
    for (size_t i = 0; i < sizeof g_white_prefix / sizeof *g_white_prefix; i++) {
        size_t n = strlen(g_white_prefix[i]);
        if (!_strnicmp(rel, g_white_prefix[i], n) && (rel[n] == 0 || g_white_prefix[i][n - 1] == '\\')) return 1;
    }
    return 0;
}
static int is_white(const char *rel)
{
    for (int i = 0; i < g_nwhite; i++) if (!_stricmp(g_white[i], rel)) return 1;
    return prefix_white(rel);
}
static void unwhite(const char *rel)
{
    for (int i = 0; i < g_nwhite; i++) if (!_stricmp(g_white[i], rel)) { strcpy(g_white[i], g_white[--g_nwhite]); return; }
}

/* path → game-relative part. Returns 1 if inside the game dir. */
static int game_rel(const char *path, char *rel, size_t n)
{
    char full[MAX_PATH];
    if (!path || !*path) return 0;
    if (!GetFullPathNameA(path, sizeof full, full, NULL)) return 0;
    if (_strnicmp(full, G, GL) || (full[GL] != '\\' && full[GL] != 0)) return 0;
    const char *r = full + GL; while (*r == '\\') r++;
    snprintf(rel, n, "%s", r);
    return *rel != 0;
}
static int exists(const char *p) { DWORD a = GetFileAttributesA(p); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
static int exists_any(const char *p) { return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES; }
static void mkparents(const char *p)
{
    char t[MAX_PATH]; snprintf(t, sizeof t, "%s", p);
    for (char *s = t + strlen(R) + 1; *s; s++) if (*s == '\\') { *s = 0; CreateDirectoryA(t, NULL); *s = '\\'; }
}

static const char *resolve(const char *path, int want_write, int keep, char *out, size_t n)
{
    char rel[MAX_PATH];
    if (!G[0] || !game_rel(path, rel, sizeof rel)) return path;
    char rp[MAX_PATH], gp[MAX_PATH];
    snprintf(rp, sizeof rp, "%s\\%s", R, rel);
    snprintf(gp, sizeof gp, "%s\\%s", G, rel);
    if (want_write) {
        mkparents(rp);
        if (keep && !exists(rp) && !is_white(rel) && exists(gp)) CopyFileA(gp, rp, TRUE);
        unwhite(rel);
        snprintf(out, n, "%s", rp);
    } else if (exists_any(rp)) snprintf(out, n, "%s", rp);
    else if (is_white(rel)) snprintf(out, n, "%s", rp);    /* → not found */
    else snprintf(out, n, "%s", gp);
    return out;
}
/* the W twins of game_rel / resolve: retail's A path in its code page → UTF-16; the white list keeps UTF-8 names */
static void w_utf8(const WCHAR *w, char *o, int n) { WideCharToMultiByte(CP_UTF8, 0, w, -1, o, n, NULL, NULL); }
static int w_is_white(const WCHAR *rel)
{
    char r8[MAX_PATH * 3]; w_utf8(rel, r8, sizeof r8);
    for (int i = 0; i < g_nwhite; i++) if (!_stricmp(g_white[i], r8)) return 1;
    return wprefix_white(rel);
}
static void w_unwhite(const WCHAR *rel) { char r8[MAX_PATH * 3]; w_utf8(rel, r8, sizeof r8); unwhite(r8); }
static int w_game_rel(const WCHAR *pw, WCHAR *rel, size_t n)
{
    WCHAR full[MAX_PATH];
    if (!pw || !*pw) return 0;
    if (!GetFullPathNameW(pw, MAX_PATH, full, NULL)) return 0;
    if (_wcsnicmp(full, GW, GWL) || (full[GWL] != L'\\' && full[GWL] != 0)) return 0;
    const WCHAR *r = full + GWL; while (*r == L'\\') r++;
    _snwprintf(rel, n, L"%ls", r); rel[n - 1] = 0;
    return *rel != 0;
}
static int w_exists(const WCHAR *p) { DWORD a = GetFileAttributesW(p); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
static int w_exists_any(const WCHAR *p) { return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES; }
static void w_mkparents(const WCHAR *p)
{
    WCHAR t[MAX_PATH]; _snwprintf(t, MAX_PATH, L"%ls", p); t[MAX_PATH - 1] = 0;
    for (WCHAR *q = t + wcslen(RW) + 1; *q; q++) if (*q == L'\\') { *q = 0; CreateDirectoryW(t, NULL); *q = L'\\'; }
}
/* → the W path to use (out, or pw itself); pw = retail's path converted */
static const WCHAR *w_resolve(const WCHAR *pw, int want_write, int keep, WCHAR *out)
{
    WCHAR rel[MAX_PATH];
    if (!w_game_rel(pw, rel, MAX_PATH)) return pw;
    WCHAR rp[MAX_PATH], gp[MAX_PATH];
    _snwprintf(rp, MAX_PATH, L"%ls\\%ls", RW, rel); rp[MAX_PATH - 1] = 0;
    _snwprintf(gp, MAX_PATH, L"%ls\\%ls", GW, rel); gp[MAX_PATH - 1] = 0;
    if (want_write) {
        w_mkparents(rp);
        if (keep && !w_exists(rp) && !w_is_white(rel) && w_exists(gp)) CopyFileW(gp, rp, TRUE);
        w_unwhite(rel);
        wcscpy(out, rp);
    } else if (w_exists_any(rp)) wcscpy(out, rp);
    else if (w_is_white(rel)) wcscpy(out, rp);
    else wcscpy(out, gp);
    return out;
}
static void wlog(const char *what, const char *p, const WCHAR *q, const char *res)
{
    char q8[MAX_PATH * 3]; w_utf8(q, q8, sizeof q8);
    char hx[MAX_PATH * 3] = ""; size_t o = 0;
    for (const unsigned char *c = (const unsigned char *)p; *c && o + 3 < sizeof hx; c++)
        o += (size_t)snprintf(hx + o, sizeof hx - o, *c >= 0x80 || *c < 0x20 ? "\\x%02x" : "%c", *c);
    rh_log("%s %s -> %s = %s (f%u)\n", what, hx, q8, res, g_frame);
}

const char *rh_files_resolve(const char *path, int want_write, char *out, size_t n)
{ return resolve(path, want_write, 0, out, n); }
const char *rh_files_appdata(void) { return g_appdata; }

/* rh_handles.c (savestates): where a write of retail path P lands (the run dir's copy) */
const char *rh_files_write_path(const char *p, char *out, size_t n) { return G[0] ? resolve(p, 1, 1, out, n) : p; }
static HANDLE WINAPI my_CreateFileA(LPCSTR p, DWORD acc, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD fl, HANDLE tmpl)
{
    int w = (acc & (GENERIC_WRITE | FILE_WRITE_DATA | FILE_APPEND_DATA)) || disp == CREATE_ALWAYS ||
            disp == CREATE_NEW || disp == TRUNCATE_EXISTING;
    /* an altered call (rh_perturb.c) may only read what exists: flags changed to ~0 hold FILE_FLAG_DELETE_ON_CLOSE, which deleted the farm's
     * shared common.ini through a plain read open (2026-12-22) */
    if (w || disp != OPEN_EXISTING || (acc & ~(GENERIC_READ | FILE_GENERIC_READ)) || (fl & ~(FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED | FILE_FLAG_SEQUENTIAL_SCAN |
        FILE_FLAG_RANDOM_ACCESS | FILE_FLAG_NO_BUFFERING))) rh_pt_abort("a file opened for more than reading");
    int keep = disp == OPEN_EXISTING || disp == OPEN_ALWAYS;
    if (g_wide) {
        WCHAR pw[MAX_PATH], wb[MAX_PATH];
        if (!p || !a2w(p, pw, MAX_PATH)) { SetLastError(ERROR_INVALID_NAME); return INVALID_HANDLE_VALUE; }
        const WCHAR *q = w_resolve(pw, w, keep, wb);
        HANDLE h = CreateFileW(q, acc, share, sa, disp, fl, tmpl);
        DWORD err = GetLastError();
        g_nopen++;
        if (O.log_files) { char r[48]; snprintf(r, sizeof r, "%s err %lu", h == INVALID_HANDLE_VALUE ? "FAIL" : "ok", (unsigned long)err); wlog(w ? "file W" : "file R", p, q, r); }
        SetLastError(err);
        return h;
    }
    char buf[MAX_PATH];
    const char *q = resolve(p, w, keep, buf, sizeof buf);
    HANDLE h = CreateFileA(q, acc, share, sa, disp, fl, tmpl);
    DWORD err = GetLastError();
    g_nopen++;
    if (O.log_files) rh_log("file %s %s -> %s = %s (acc %lx share %lx disp %lu err %lu, f%u)\n", w ? "W" : "R", p, q, h == INVALID_HANDLE_VALUE ? "FAIL" : "ok",
                            (unsigned long)acc, (unsigned long)share, (unsigned long)disp, (unsigned long)err, g_frame);
    SetLastError(err);
    return h;
}
static DWORD WINAPI my_GetFileAttributesA(LPCSTR p)
{
    if (g_wide) {
        WCHAR pw[MAX_PATH], wb[MAX_PATH];
        if (!p || !a2w(p, pw, MAX_PATH)) { SetLastError(ERROR_INVALID_NAME); return INVALID_FILE_ATTRIBUTES; }
        const WCHAR *q = w_resolve(pw, 0, 0, wb);
        DWORD a = GetFileAttributesW(q), err = GetLastError();
        if (O.log_files) { char r[48]; snprintf(r, sizeof r, "%lx err %lu", (unsigned long)a, (unsigned long)err); wlog("attr", p, q, r); }
        SetLastError(err);
        return a;
    }
    char buf[MAX_PATH];
    const char *q = resolve(p, 0, 0, buf, sizeof buf);
    DWORD a = GetFileAttributesA(q);
    if (O.log_files) rh_log("attr %s -> %s = %lx (f%u)\n", p, q, (unsigned long)a, g_frame);
    return a;
}
static BOOL WINAPI my_DeleteFileA(LPCSTR p)
{
    if (g_wide) {
        WCHAR pw[MAX_PATH], rel[MAX_PATH], rp[MAX_PATH];
        if (!p || !a2w(p, pw, MAX_PATH) || !w_game_rel(pw, rel, MAX_PATH)) { rh_log("delete outside the game dir refused: %s\n", p ? p : ""); return FALSE; }
        _snwprintf(rp, MAX_PATH, L"%ls\\%ls", RW, rel); rp[MAX_PATH - 1] = 0;
        DeleteFileW(rp);
        char r8[MAX_PATH * 3]; w_utf8(rel, r8, sizeof r8);
        if (g_nwhite < 64 && !w_is_white(rel) && strlen(r8) < 96) snprintf(g_white[g_nwhite++], 96, "%s", r8);
        if (O.log_files) wlog("delete", p, rp, "ok");
        return TRUE;
    }
    char rel[MAX_PATH];
    if (!game_rel(p, rel, sizeof rel)) { rh_log("delete outside the game dir refused: %s\n", p); return FALSE; }
    char rp[MAX_PATH]; snprintf(rp, sizeof rp, "%s\\%s", R, rel);
    DeleteFileA(rp);
    if (g_nwhite < 64 && !is_white(rel)) snprintf(g_white[g_nwhite++], 96, "%s", rel);
    if (O.log_files) rh_log("delete %s (f%u)\n", p, g_frame);
    return TRUE;
}
static BOOL WINAPI my_CreateDirectoryA(LPCSTR p, LPSECURITY_ATTRIBUTES sa)
{
    if (g_wide) {
        WCHAR pw[MAX_PATH], rel[MAX_PATH], full[MAX_PATH];
        if (!p || !a2w(p, pw, MAX_PATH)) { SetLastError(ERROR_INVALID_NAME); return FALSE; }
        if (!w_game_rel(pw, rel, MAX_PATH)) {
            if (GetFullPathNameW(pw, MAX_PATH, full, NULL) && !_wcsnicmp(full, GW, wcslen(full)) && (GW[wcslen(full)] == L'\\' || !GW[wcslen(full)])) {
                SetLastError(ERROR_ALREADY_EXISTS); return FALSE;
            }
            rh_log("mkdir outside the game dir refused: %s\n", p); SetLastError(ERROR_ACCESS_DENIED); return FALSE;
        }
        WCHAR rp[MAX_PATH], gp[MAX_PATH];
        _snwprintf(rp, MAX_PATH, L"%ls\\%ls", RW, rel); rp[MAX_PATH - 1] = 0;
        _snwprintf(gp, MAX_PATH, L"%ls\\%ls", GW, rel); gp[MAX_PATH - 1] = 0;
        int had = w_exists_any(rp) || (!w_is_white(rel) && w_exists_any(gp));
        w_mkparents(rp);
        BOOL ok = CreateDirectoryW(rp, sa);
        DWORD err = GetLastError();
        if (ok || err == ERROR_ALREADY_EXISTS) w_unwhite(rel);
        if (O.log_files) { char r[48]; snprintf(r, sizeof r, "%s err %lu", ok ? "ok" : "FAIL", ok ? 0ul : (unsigned long)err); wlog("mkdir", p, rp, r); }
        if (!ok && err != ERROR_ALREADY_EXISTS) { SetLastError(err); return FALSE; }   /* a name Windows rejects ('?': 123) */
        if (had) { SetLastError(ERROR_ALREADY_EXISTS); return FALSE; }
        return TRUE;
    }
    char rel[MAX_PATH];
    if (!game_rel(p, rel, sizeof rel)) {
        char full[MAX_PATH];
        /* an ancestor of the game dir (retail creates every component of its profile path): exists */
        if (GetFullPathNameA(p, sizeof full, full, NULL) && !_strnicmp(full, G, strlen(full)) && (G[strlen(full)] == '\\' || !G[strlen(full)])) {
            SetLastError(ERROR_ALREADY_EXISTS); return FALSE;
        }
        rh_log("mkdir outside the game dir refused: %s\n", p); SetLastError(ERROR_ACCESS_DENIED); return FALSE;
    }
    char rp[MAX_PATH]; snprintf(rp, sizeof rp, "%s\\%s", R, rel);
    char gp[MAX_PATH]; snprintf(gp, sizeof gp, "%s\\%s", G, rel);
    int had = exists_any(rp) || (!is_white(rel) && exists_any(gp));
    mkparents(rp);
    CreateDirectoryA(rp, sa);
    unwhite(rel);
    if (O.log_files) rh_log("mkdir %s -> %s (f%u)\n", p, rp, g_frame);
    if (had) { SetLastError(ERROR_ALREADY_EXISTS); return FALSE; }
    return TRUE;
}
/* directory scans: the run dir's copy of the directory if it has one, else the game dir's
 * (whited-out directories: the run dir only) */
static HANDLE WINAPI my_FindFirstFileA(LPCSTR pat, LPWIN32_FIND_DATAA fd)
{
    if (g_wide) rh_fatal("FindFirstFileA under --acp / --user-hex: not converted (retail never calls it: no xref)");
    char rel[MAX_PATH], q[MAX_PATH];
    if (!G[0] || !game_rel(pat, rel, sizeof rel)) return FindFirstFileA(pat, fd);
    char dirrel[MAX_PATH]; snprintf(dirrel, sizeof dirrel, "%s", rel);
    char *slash = strrchr(dirrel, '\\');
    if (slash) *slash = 0; else dirrel[0] = 0;
    char rd[MAX_PATH]; snprintf(rd, sizeof rd, "%s\\%s", R, dirrel);
    if (exists_any(rd) || is_white(rel)) snprintf(q, sizeof q, "%s\\%s", R, rel);
    else snprintf(q, sizeof q, "%s\\%s", G, rel);
    HANDLE h = FindFirstFileA(q, fd);
    if (O.log_files) rh_log("find %s -> %s = %s (f%u)\n", pat, q, h == INVALID_HANDLE_VALUE ? "none" : fd->cFileName, g_frame);
    return h;
}

/* ---- the user's profile dirs → <gamedir>\appdata (whited-out: the run dir decides) ---- */
static HRESULT WINAPI my_SHGetKnownFolderPath(const GUID *id, DWORD fl, HANDLE tok, PWSTR *out)
{
    (void)id; (void)fl; (void)tok;
    if (rh_user_w()) {
        size_t n = wcslen(g_appdata_w) + 1;
        PWSTR w = CoTaskMemAlloc(n * sizeof(WCHAR));
        memcpy(w, g_appdata_w, n * sizeof(WCHAR));
        *out = w;
        char a8[MAX_PATH * 3]; w_utf8(g_appdata_w, a8, sizeof a8);
        rh_log("SHGetKnownFolderPath -> %s (UTF-8)\n", a8);
        return S_OK;
    }
    size_t n = strlen(g_appdata) + 1;
    PWSTR w = CoTaskMemAlloc(n * sizeof(WCHAR));
    MultiByteToWideChar(CP_ACP, 0, g_appdata, -1, w, (int)n);
    *out = w;
    rh_log("SHGetKnownFolderPath -> %s\n", g_appdata);
    return S_OK;
}
static HRESULT WINAPI my_SHGetSpecialFolderLocation(HWND h, int csidl, LPITEMIDLIST *out)
{
    (void)h;
    rh_log("SHGetSpecialFolderLocation(%d) -> %s\n", csidl, g_appdata);
    /* a PIDL our SHGetPathFromIDListA recognizes; freed by retail through SHGetMalloc → IMalloc */
    LPMALLOC m = NULL; SHGetMalloc(&m);
    uint8_t *p = m->lpVtbl->Alloc(m, 8);
    memcpy(p, "DEAD", 4); memset(p + 4, 0, 4);   /* cb = 'DE'..; never parsed by retail */
    m->lpVtbl->Release(m);
    *out = (LPITEMIDLIST)p;
    return S_OK;
}
static BOOL WINAPI my_SHGetPathFromIDListA(LPCITEMIDLIST pidl, LPSTR path)
{
    if (pidl && !memcmp(pidl, "DEAD", 4)) { snprintf(path, MAX_PATH, "%s", g_appdata); return TRUE; }
    return SHGetPathFromIDListA(pidl, path);
}
/* the VC9 CRT encodes its function-pointer tables with EncodePointer (fetched by name,
 * __encode_pointer 0x4fe8a4) — XOR with a per-process OS secret, different every run: a fixed key.
 * The CRT also CACHES the two function addresses in every thread's _tiddata, so they are machine
 * code on rhost's fixed stub page (a host function's address would move with every rebuild). */
static FARPROC g_encode, g_decode;
/* every other function fetched by name is handed out as a `jmp [slot]` thunk on the fixed stub page (one per name,
 * in first-fetch order): retail keeps these addresses (the CRT's encoded Fls* table 0x5e7084..0x5e7090), and a
 * system DLL's address moves with every reboot — the October corpus was blessed within one boot of the box */
#define GPA_MAX 64
static struct { char name[48]; HMODULE m; uint8_t *thunk; } g_gpa[GPA_MAX]; static int g_ngpa;
HMODULE rh_dll_load(const char *name); HMODULE rh_dll_find(HMODULE m); FARPROC rh_dll_export(HMODULE m, const char *name);
static FARPROC WINAPI my_GetProcAddress(HMODULE m, LPCSTR name)
{
    if (rh_dll_find(m)) return rh_dll_export(m, name);   /* a DLL rh_dll.c mapped: its own exports (fixed addresses) */
    if (HIWORD((uintptr_t)name)) {
        if (!strcmp(name, "SHGetKnownFolderPath")) return (FARPROC)my_SHGetKnownFolderPath;
        if (!strcmp(name, "EncodePointer")) return g_encode;
        if (!strcmp(name, "DecodePointer")) return g_decode;
        FARPROC f = GetProcAddress(m, name);
        if (!f || strlen(name) >= sizeof g_gpa[0].name) return f;
        for (int i = 0; i < g_ngpa; i++) if (g_gpa[i].m == m && !strcmp(g_gpa[i].name, name)) { *(FARPROC *)(g_gpa[i].thunk + 6) = f; return (FARPROC)g_gpa[i].thunk; }
        if (g_ngpa == GPA_MAX) return f;
        uint8_t code[10] = { 0xFF, 0x25 };   /* jmp [thunk+6]; dd target */
        uint8_t *t = rh_fixed_code(code, sizeof code);
        uint32_t slot = (uint32_t)(uintptr_t)t + 6; memcpy(t + 2, &slot, 4); *(FARPROC *)(t + 6) = f;
        snprintf(g_gpa[g_ngpa].name, sizeof g_gpa[0].name, "%s", name); g_gpa[g_ngpa].m = m; g_gpa[g_ngpa].thunk = t; g_ngpa++;
        rh_log("GetProcAddress(%s) -> fixed thunk %p (frame %u)\n", name, (void *)t, g_frame);
        return (FARPROC)t;
    }
    return GetProcAddress(m, name);
}
static HMODULE WINAPI my_LoadLibraryA(LPCSTR name)
{
    const char *b = name ? strrchr(name, '\\') : NULL;
    b = b ? b + 1 : name;
    if (b && !_stricmp(b, "fsetup.dll")) { SetLastError(ERROR_MOD_NOT_FOUND); return NULL; }
    HMODULE dh = b ? rh_dll_load(name) : NULL;   /* wuvorbis.dll: mapped on rhost's platform (rh_dll.c) */
    if (dh) return dh;
    if (g_wide && name && (strchr(name, '\\') || strchr(name, '/'))) {
        WCHAR pw[MAX_PATH], wb[MAX_PATH];
        if (!a2w(name, pw, MAX_PATH)) { SetLastError(ERROR_INVALID_NAME); return NULL; }
        HMODULE h = LoadLibraryW(w_resolve(pw, 0, 0, wb));
        rh_log("LoadLibraryA(%s) = %p (W)\n", name, (void *)h);
        return h;
    }
    char buf[MAX_PATH];
    if (b && O.n_missing) {   /* --missing: a module whose search would find it in the game dir (the cwd, or a path) */
        char full[MAX_PATH], rel[MAX_PATH];
        if (GetFullPathNameA(name, sizeof full, full, NULL) && game_rel(full, rel, sizeof rel) && is_white(rel)) {
            rh_log("LoadLibraryA(%s): %s missing\n", name, rel);
            SetLastError(ERROR_MOD_NOT_FOUND);
            return NULL;
        }
    }
    /* a bare module name is a system search, not a path: only paths go through the overlay */
    const char *q = name && (strchr(name, '\\') || strchr(name, '/')) ? resolve(name, 0, 0, buf, sizeof buf) : name;
    HMODULE h = LoadLibraryA(q);
    rh_log("LoadLibraryA(%s) -> %s = %p\n", name ? name : "", q ? q : "", (void *)h);
    return h;
}

void rh_files_install(void)
{
    GetFullPathNameA(O.gamedir, sizeof G, G, NULL);
    GetFullPathNameA(O.rundir, sizeof R, R, NULL);
    for (size_t l = strlen(G); l && G[l - 1] == '\\'; ) G[--l] = 0;
    for (size_t l = strlen(R); l && R[l - 1] == '\\'; ) R[--l] = 0;
    GL = strlen(G);
    snprintf(g_appdata, sizeof g_appdata, "%s\\appdata", G);
    CreateDirectoryA(R, NULL);
    if (O.profile_here) {   /* common.ini UserProfileHere=1: the staged profile where 0x4c72b0 looks (user\<name>\) */
        WCHAR rw[MAX_PATH], from[MAX_PATH], dir[MAX_PATH], to[MAX_PATH];
        MultiByteToWideChar(CP_ACP, 0, R, -1, rw, MAX_PATH);
        _snwprintf(from, MAX_PATH, L"%ls\\appdata\\FALCOM\\" ED_WIDE(ED_PROFILE), rw);
        _snwprintf(dir, MAX_PATH, L"%ls\\user", rw);
        _snwprintf(to, MAX_PATH, L"%ls\\%ls", dir, rh_user_w() ? rh_user_w() : L"rhost");
        if (GetFileAttributesW(from) != INVALID_FILE_ATTRIBUTES) {
            CreateDirectoryW(dir, NULL);
            if (!MoveFileW(from, to)) rh_fatal("cannot move the staged profile to user\\<name> (%lu)", GetLastError());
        }
        rh_log("overlay: UserProfileHere: the profile at user\\<name> (%s)\n",
               GetFileAttributesW(to) != INVALID_FILE_ATTRIBUTES ? "staged" : "none: a fresh profile");
    }
    g_wide = O.acp || rh_user_w();
    if (g_wide) {
        g_cp = O.acp ? O.acp : GetACP();
        MultiByteToWideChar(CP_ACP, 0, G, -1, GW, MAX_PATH);   /* rhost's own dirs: ASCII */
        MultiByteToWideChar(CP_ACP, 0, R, -1, RW, MAX_PATH);
        GWL = wcslen(GW);
        _snwprintf(g_appdata_w, MAX_PATH, L"%ls\\appdata%ls%ls", GW, rh_user_w() ? L"\\" : L"", rh_user_w() ? rh_user_w() : L"");
        g_appdata_w[MAX_PATH - 1] = 0;
        if (rh_user_w()) {   /* the staged profile (appdata\FALCOM) where the name's known folder holds it */
            WCHAR from[MAX_PATH], dir[MAX_PATH], to[MAX_PATH];
            _snwprintf(from, MAX_PATH, L"%ls\\appdata\\FALCOM", RW);
            _snwprintf(dir, MAX_PATH, L"%ls\\appdata\\%ls", RW, rh_user_w());
            _snwprintf(to, MAX_PATH, L"%ls\\FALCOM", dir);
            if (GetFileAttributesW(from) != INVALID_FILE_ATTRIBUTES) {
                CreateDirectoryW(dir, NULL);
                if (!MoveFileW(from, to)) rh_fatal("cannot move the staged profile under the user name (%lu)", GetLastError());
            }
        }
        char u8[400]; w_utf8(rh_user_w() ? rh_user_w() : L"rhost", u8, sizeof u8);
        char ua[256]; w2a(rh_user_w() ? rh_user_w() : L"rhost", ua, sizeof ua);
        char hx[800] = ""; size_t o = 0;
        for (const unsigned char *c = (const unsigned char *)ua; *c && o + 5 < sizeof hx; c++) o += (size_t)snprintf(hx + o, sizeof hx - o, "%02x", *c);
        rh_log("overlay: W calls in code page %u; user %s (UTF-8) = %s in it (%s)\n", g_cp, u8, hx, strchr(ua, '?') ? "lossy: '?'" : "lossless");
    }
    for (int i = 0; i < O.n_missing; i++) {   /* --missing: absent for this run (as on an install without them) */
        if (g_nwhite == 64) rh_fatal("--missing: the white list is full");
        snprintf(g_white[g_nwhite++], sizeof g_white[0], "%s", O.missing[i]);
        rh_log("overlay: %s missing (whited out)\n", O.missing[i]);
    }
    iat_override("CreateFileA", my_CreateFileA);
    iat_override("GetFileAttributesA", my_GetFileAttributesA);
    iat_override("DeleteFileA", my_DeleteFileA);
    iat_override("CreateDirectoryA", my_CreateDirectoryA);
    iat_override_ed("FindFirstFileA", my_FindFirstFileA);
    iat_override("SHGetSpecialFolderLocation", my_SHGetSpecialFolderLocation);
    iat_override("SHGetPathFromIDListA", my_SHGetPathFromIDListA);
    /* mov eax,[esp+4]; xor eax,0x5EED1E55; ret 4 */
    static const uint8_t xor_thunk[] = { 0x8B, 0x44, 0x24, 0x04, 0x35, 0x55, 0x1E, 0xED, 0x5E, 0xC2, 0x04, 0x00 };
    g_encode = (FARPROC)rh_fixed_code(xor_thunk, sizeof xor_thunk);
    g_decode = (FARPROC)rh_fixed_code(xor_thunk, sizeof xor_thunk);
    iat_override("GetProcAddress", my_GetProcAddress);
    iat_override("LoadLibraryA", my_LoadLibraryA);
    char ap[MAX_PATH]; snprintf(ap, sizeof ap, "%s\\appdata", R);
    rh_log("overlay: game=%s run=%s appdata=%s\n", G, R,
           GetFileAttributesA(ap) != INVALID_FILE_ATTRIBUTES ? "run-dir" : "none (whited-out: fresh install)");
}

/* the run's end: a profile moved under the user name goes back to appdata\FALCOM (rhost.py fetches appdata\) */
static void profile_here_back(void)
{
    if (!O.profile_here) return;
    WCHAR rw[MAX_PATH], from[MAX_PATH], dir[MAX_PATH], to[MAX_PATH];
    MultiByteToWideChar(CP_ACP, 0, R, -1, rw, MAX_PATH);
    _snwprintf(from, MAX_PATH, L"%ls\\user\\%ls", rw, rh_user_w() ? rh_user_w() : L"rhost");
    _snwprintf(dir, MAX_PATH, L"%ls\\appdata", rw);
    _snwprintf(to, MAX_PATH, L"%ls\\appdata\\FALCOM\\" ED_WIDE(ED_PROFILE), rw);
    if (GetFileAttributesW(from) == INVALID_FILE_ATTRIBUTES) return;
    RemoveDirectoryW(to);   /* an empty one retail made (app_init's first save path, before common.ini is read) */
    if (GetFileAttributesW(to) != INVALID_FILE_ATTRIBUTES) { rh_log("overlay: appdata\\FALCOM\\" ED_PROFILE " exists beside user\\<name>: kept both\n"); return; }
    CreateDirectoryW(dir, NULL);
    _snwprintf(dir, MAX_PATH, L"%ls\\appdata\\FALCOM", rw);
    CreateDirectoryW(dir, NULL);
    if (!MoveFileW(from, to)) rh_log("overlay: cannot move user\\<name> back (%lu)\n", GetLastError());
}

void rh_files_finish(void)
{
    rh_files_finish_user();
    profile_here_back();
}

static void rh_files_finish_user(void)
{
    if (!g_wide || !rh_user_w()) return;
    WCHAR from[MAX_PATH], to[MAX_PATH];
    _snwprintf(from, MAX_PATH, L"%ls\\appdata\\%ls\\FALCOM", RW, rh_user_w());
    _snwprintf(to, MAX_PATH, L"%ls\\appdata\\FALCOM", RW);
    if (GetFileAttributesW(from) == INVALID_FILE_ATTRIBUTES) return;
    if (GetFileAttributesW(to) != INVALID_FILE_ATTRIBUTES) { rh_log("overlay: appdata\\FALCOM exists beside the user's: kept both\n"); return; }
    if (MoveFileW(from, to)) {
        WCHAR dir[MAX_PATH]; _snwprintf(dir, MAX_PATH, L"%ls\\appdata\\%ls", RW, rh_user_w());
        RemoveDirectoryW(dir);
    } else rh_log("overlay: cannot move the profile back (%lu)\n", GetLastError());
}
