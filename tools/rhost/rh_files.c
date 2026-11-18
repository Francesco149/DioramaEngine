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
 * (openrecet / OpenSummoners origin.) */
#include "rhost.h"
#include <shlobj.h>

static char G[MAX_PATH], R[MAX_PATH];
static size_t GL;
static char g_white[64][96]; static int g_nwhite;         /* exact game-relative paths deleted */
static const char *g_white_prefix[] = { "appdata\\", "appdata", "user\\", "user", "steam_api.dll", "galaxy.dll" };
static long g_nopen;
static char g_appdata[MAX_PATH];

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
const char *rh_files_resolve(const char *path, int want_write, char *out, size_t n)
{ return resolve(path, want_write, 0, out, n); }
const char *rh_files_appdata(void) { return g_appdata; }

/* rh_handles.c (savestates): where a write of retail path P lands (the run dir's copy) */
const char *rh_files_write_path(const char *p, char *out, size_t n) { return G[0] ? resolve(p, 1, 1, out, n) : p; }
static HANDLE WINAPI my_CreateFileA(LPCSTR p, DWORD acc, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD fl, HANDLE tmpl)
{
    int w = (acc & (GENERIC_WRITE | FILE_WRITE_DATA | FILE_APPEND_DATA)) || disp == CREATE_ALWAYS ||
            disp == CREATE_NEW || disp == TRUNCATE_EXISTING;
    int keep = disp == OPEN_EXISTING || disp == OPEN_ALWAYS;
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
    char buf[MAX_PATH];
    const char *q = resolve(p, 0, 0, buf, sizeof buf);
    DWORD a = GetFileAttributesA(q);
    if (O.log_files) rh_log("attr %s -> %s = %lx (f%u)\n", p, q, (unsigned long)a, g_frame);
    return a;
}
static BOOL WINAPI my_DeleteFileA(LPCSTR p)
{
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
    char buf[MAX_PATH];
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
    iat_override("CreateFileA", my_CreateFileA);
    iat_override("GetFileAttributesA", my_GetFileAttributesA);
    iat_override("DeleteFileA", my_DeleteFileA);
    iat_override("CreateDirectoryA", my_CreateDirectoryA);
    iat_override("FindFirstFileA", my_FindFirstFileA);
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
