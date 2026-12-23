/* rh_product.c — diorama-standalone.exe / diorama-standalone-felghana.exe only (build.sh: every host file -DRH_PRODUCT; docs/plans/standalone.md step 5,
 * tools/standalone/README.md). The standalone on the real platform: rhost.c main maps the user's exe DATA-ONLY (retail_map.h
 * has no other path in this build), installs the hook set's entry thunks, seals + audits, and enters the port's CRT start.
 * This file: where the game is, whether it is the supported build, and the few overrides the live platform needs.
 *
 * Names below are Ys VI's; Felghana's product (DE_GAME_YSF): ysf_win_dx9.exe, diorama-standalone-felghana.ini, everything from ed_ysf.h.
 *
 * Finding the exe (first that applies):
 *   1. the command line: a path to ys6_win_dx9.exe, or to the folder holding it (`--exe F` / `--game D` also work);
 *   2. diorama-standalone.ini beside this exe: `exe=PATH` (and optionally `game=DIR`, default the exe's folder);
 *   3. ys6_win_dx9.exe beside this exe (the documented install: drop it into the game folder).
 * Identity: the file's sha256 must be the Steam build docs/reference/vendor-exe.md records (RH_EXE_SHA256); anything else —
 * another edition, a patched or packed exe, a different game — gets a message box naming what was found, and no run.
 * Log + audit: <game>\diorama-standalone\ (rhost.log, standalone_audit.txt), or %LOCALAPPDATA%\DioramaEngine\standalone
 * when the game folder is not writable (`--run DIR` overrides).
 *
 * The live platform (rh_product_install; everything else is the real OS as retail sees it):
 *   - DirectInput8Create gets this process's module handle: the game's HINSTANCE is the hand-mapped image 0x400000
 *     (GetModuleHandleA(NULL), its resources), which the loader does not know as a module (OpenSummoners' DirectInput
 *     refused it: 0x80070126);
 *   - MessageBoxA: shown, and mirrored into the log;
 *   - steam_api.dll / Galaxy.dll: hidden from the game's probe (fopen "r", 0x408180) — with them present retail takes the
 *     Steam / GOG paths, whose glue (the delay-load thunks, the stats / achievement wrappers) is not ported yet
 *     (PORT-DEBT platform-glue): the product runs retail's own no-platform path (no achievements, Steam's language not
 *     asked: "english"), logged once. */
#include "rhost.h"
#include <shlobj.h>

#define PRODUCT_TITLE "DioramaEngine (" ED_GAME_TITLE " standalone)"

/* ---- sha256 (FIPS 180-4) ---- */
typedef struct { uint32_t h[8]; uint64_t n; uint8_t b[64]; uint32_t k; } sha256_t;
static const uint32_t K256[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01,
    0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
    0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
    0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08,
    0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };
#define ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))
static void sha_block(sha256_t *s, const uint8_t *p)
{
    uint32_t w[64], a[8];
    for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[4 * i] << 24 | (uint32_t)p[4 * i + 1] << 16 | (uint32_t)p[4 * i + 2] << 8 | p[4 * i + 3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = ROR(w[i - 15], 7) ^ ROR(w[i - 15], 18) ^ (w[i - 15] >> 3), s1 = ROR(w[i - 2], 17) ^ ROR(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    memcpy(a, s->h, sizeof a);
    for (int i = 0; i < 64; i++) {
        uint32_t t1 = a[7] + (ROR(a[4], 6) ^ ROR(a[4], 11) ^ ROR(a[4], 25)) + ((a[4] & a[5]) ^ (~a[4] & a[6])) + K256[i] + w[i];
        uint32_t t2 = (ROR(a[0], 2) ^ ROR(a[0], 13) ^ ROR(a[0], 22)) + ((a[0] & a[1]) ^ (a[0] & a[2]) ^ (a[1] & a[2]));
        memmove(a + 1, a, 7 * sizeof *a);
        a[4] += t1; a[0] = t1 + t2;
    }
    for (int i = 0; i < 8; i++) s->h[i] += a[i];
}
static void sha_init(sha256_t *s)
{
    static const uint32_t h0[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    memcpy(s->h, h0, sizeof h0); s->n = 0; s->k = 0;
}
static void sha_add(sha256_t *s, const uint8_t *p, size_t n)
{
    s->n += n;
    while (n--) { s->b[s->k++] = *p++; if (s->k == 64) { sha_block(s, s->b); s->k = 0; } }
}
static void sha_hex(sha256_t *s, char out[65])
{
    uint64_t bits = s->n * 8;
    uint8_t pad = 0x80, z = 0;
    sha_add(s, &pad, 1);
    while (s->k != 56) sha_add(s, &z, 1);
    for (int i = 7; i >= 0; i--) { uint8_t c = (uint8_t)(bits >> (8 * i)); sha_add(s, &c, 1); }
    for (int i = 0; i < 8; i++) snprintf(out + 8 * i, 9, "%08x", s->h[i]);
}

/* ---- the user-facing errors ---- */
static char g_logpath[MAX_PATH];
void rh_product_error(const char *text)
{
    char b[2048];
    snprintf(b, sizeof b, "%s%s%s", text, g_log ? "\n\nLog: " : "", g_log ? g_logpath : "");   /* before the log is open: no file to name */
    MessageBoxA(NULL, b, PRODUCT_TITLE, MB_OK | MB_ICONERROR | MB_SETFOREGROUND);
}
static void die(const char *fmt, ...)
{
    char b[1536]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    if (g_log) rh_log("product: %s\nRESULT status=refused frame=0\n", b);
    rh_product_error(b);
    ExitProcess(2);
}

/* ---- where the game is ---- */
static char g_self_dir[MAX_PATH], g_exe[MAX_PATH], g_game[MAX_PATH], g_run[MAX_PATH];
static int is_dir(const char *p) { DWORD a = GetFileAttributesA(p); return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY); }
static int is_file(const char *p) { DWORD a = GetFileAttributesA(p); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
static void dir_of(const char *path, char *out, size_t n)
{
    snprintf(out, n, "%s", path);
    char *s = strrchr(out, '\\'), *f = strrchr(out, '/');
    if (f > s) s = f;
    if (s) *s = 0; else snprintf(out, n, ".");
}
static void full(const char *in, char *out, size_t n) { if (!GetFullPathNameA(in, (DWORD)n, out, NULL)) snprintf(out, n, "%s", in); }
static void trim(char *s)
{
    size_t l = strlen(s);
    while (l && (s[l - 1] == '\r' || s[l - 1] == '\n' || s[l - 1] == ' ' || s[l - 1] == '\t' || s[l - 1] == '"')) s[--l] = 0;
    char *p = s; while (*p == ' ' || *p == '\t' || *p == '"') p++;
    memmove(s, p, strlen(p) + 1);
}
/* diorama-standalone.ini: `exe=` / `game=` (relative paths: from this exe's folder); `;` / `#` comments, [sections] ignored */
static void read_ini(char *exe, char *game)
{
    char p[MAX_PATH], line[MAX_PATH + 16];
    snprintf(p, sizeof p, "%s\\" ED_PRODUCT ".ini", g_self_dir);
    FILE *f = fopen(p, "r");
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        char *eq = strchr(line, '=');
        if (!eq || line[0] == ';' || line[0] == '#' || line[0] == '[') continue;
        *eq = 0; char *k = line, *v = eq + 1; trim(k); trim(v);
        char *dst = !_stricmp(k, "exe") ? exe : !_stricmp(k, "game") ? game : NULL;
        if (!dst || !*v) continue;
        char abs[MAX_PATH];
        if (v[0] == '\\' || (v[0] && v[1] == ':')) snprintf(abs, sizeof abs, "%s", v);
        else snprintf(abs, sizeof abs, "%s\\%s", g_self_dir, v);
        full(abs, dst, MAX_PATH);
    }
    fclose(f);
}
static int writable_dir(const char *d)
{
    CreateDirectoryA(d, NULL);
    if (!is_dir(d)) return 0;
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\.write-test", d);
    HANDLE h = CreateFileA(p, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    CloseHandle(h);
    return 1;
}
static const char USAGE[] =
    ED_PRODUCT ".exe [PATH] [--exe FILE] [--game DIR] [--run DIR] [--frames N] [--shot-at F,..] [--shot-every N]\n"
    "  PATH: your " ED_EXE ", or the folder that holds it (default: the folder this exe is in, or exe= in\n"
    "  " ED_PRODUCT ".ini beside it). --frames / --shot-*: test runs (stop after N frames; back-buffer PNGs).";
static void parse_frames_list(const char *s, uint32_t *out, int *n, int max)
{
    char b[512]; snprintf(b, sizeof b, "%s", s);
    for (char *t = strtok(b, ","); t && *n < max; t = strtok(NULL, ",")) out[(*n)++] = !strcmp(t, "end") ? 0xffffffffu : strtoul(t, 0, 0);
}
/* the wrong product for the folder (or for the exe it was given): which one is right */
static const char *base_of(const char *p) { const char *b = strrchr(p, '\\'), *f = strrchr(p, '/'); if (f > b) b = f; return b ? b + 1 : p; }
static void other_game(const char *exe)
{
    die("This is the wrong program for this game.\n\n%s\nis " ED_OTHER_TITLE ". " ED_PRODUCT ".exe plays " ED_GAME_TITLE " only; for " ED_OTHER_TITLE
        " use " ED_OTHER_PRODUCT ".exe.", exe);
}
void rh_product_paths(int argc, char **argv)
{
    O.standalone = O.live = 1;
    O.quiet = 0; O.no_arena = O.no_overlay = O.no_d3dpx = 1; O.scrub_kb = 0; O.no_coro = 1;
    O.frames = 0xfffffff0u; O.log_every = 3600; O.qpf = 6000000u; O.trap_max = 50; O.survey_cap = 1000;
    char self[MAX_PATH];
    GetModuleFileNameA(NULL, self, sizeof self);
    dir_of(self, g_self_dir, sizeof g_self_dir);
    const char *a_exe = NULL, *a_game = NULL, *a_run = NULL, *pos = NULL;
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        #define ARG() (i + 1 < argc ? argv[++i] : (die("%s needs a value\n\n%s", a, USAGE), (char *)0))
        if (!strcmp(a, "--exe")) a_exe = ARG();
        else if (!strcmp(a, "--game")) a_game = ARG();
        else if (!strcmp(a, "--run")) a_run = ARG();
        else if (!strcmp(a, "--frames")) O.frames = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--shot-at")) parse_frames_list(ARG(), O.shot_at, &O.n_shot, 64);
        else if (!strcmp(a, "--shot-every")) O.shot_every = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--shot-from")) O.shot_from = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--log-every")) O.log_every = strtoul(ARG(), 0, 0);
        else if (!strcmp(a, "--help") || !strcmp(a, "-h") || !strcmp(a, "/?")) { MessageBoxA(NULL, USAGE, PRODUCT_TITLE, MB_OK); ExitProcess(0); }
        else if (a[0] == '-' && a[1] == '-') die("unknown option %s\n\n%s", a, USAGE);
        else if (!pos) pos = a;
        else die("more than one path given (%s, %s)\n\n%s", pos, a, USAGE);
        #undef ARG
    }
    char ini_exe[MAX_PATH] = "", ini_game[MAX_PATH] = "";
    read_ini(ini_exe, ini_game);
    if (pos) {
        char p[MAX_PATH]; full(pos, p, sizeof p);
        if (is_dir(p)) snprintf(g_exe, sizeof g_exe, "%s\\" ED_EXE, p); else snprintf(g_exe, sizeof g_exe, "%s", p);
    }
    else if (a_exe) full(a_exe, g_exe, sizeof g_exe);
    else if (*ini_exe) snprintf(g_exe, sizeof g_exe, "%s", ini_exe);
    else if (a_game || *ini_game) snprintf(g_exe, sizeof g_exe, "%s\\" ED_EXE, a_game ? a_game : ini_game);
    else snprintf(g_exe, sizeof g_exe, "%s\\" ED_EXE, g_self_dir);
    if (a_game) full(a_game, g_game, sizeof g_game);
    else if (*ini_game) snprintf(g_game, sizeof g_game, "%s", ini_game);
    else dir_of(g_exe, g_game, sizeof g_game);
    for (size_t l = strlen(g_game); l > 3 && g_game[l - 1] == '\\'; ) g_game[--l] = 0;
    if (a_run) full(a_run, g_run, sizeof g_run);
    else {
        snprintf(g_run, sizeof g_run, "%s\\diorama-standalone", g_game);
        if (!is_dir(g_game) || !writable_dir(g_run)) {
            char la[MAX_PATH];
            if (SHGetFolderPathA(NULL, CSIDL_LOCAL_APPDATA | CSIDL_FLAG_CREATE, NULL, 0, la) != S_OK) GetTempPathA(sizeof la, la);
            char d[MAX_PATH]; snprintf(d, sizeof d, "%s\\DioramaEngine", la); CreateDirectoryA(d, NULL);
            snprintf(g_run, sizeof g_run, "%s\\" ED_PRODUCT_LAD, d);
        }
    }
    CreateDirectoryA(g_run, NULL);
    snprintf(g_logpath, sizeof g_logpath, "%s\\rhost.log", g_run);
    O.exe = g_exe; O.gamedir = g_game; O.rundir = g_run;
    if (!_stricmp(base_of(g_exe), ED_OTHER_EXE) && is_file(g_exe)) other_game(g_exe);
    if (!is_file(g_exe)) {
        char d[MAX_PATH], other[MAX_PATH + 32];
        if (strchr(g_exe, '?'))   /* the ANSI calls' stand-in: the original has the same limit and ends without a word */
            die("The path of the game has characters this Windows cannot give to older programs (shown as ?):\n%s\n\nMove or copy the "
                "game into a folder with plain letters only, for example C:\\Games. The original game does not start from this folder either.", g_exe);
        dir_of(g_exe, d, sizeof d);
        snprintf(other, sizeof other, "%s\\" ED_OTHER_EXE, d);
        if (is_file(other)) other_game(other);
        die("Cannot find the game's " ED_EXE ":\n%s\n\nCopy " ED_PRODUCT ".exe into your " ED_GAME_TITLE " folder (Steam: "
            "steamapps\\common\\" ED_GAME_DIR ", beside " ED_EXE "), or pass the exe's path, or put exe=PATH into "
            ED_PRODUCT ".ini beside " ED_PRODUCT ".exe.", g_exe);
    }
    if (!is_dir(g_game)) die("The game folder does not exist:\n%s", g_game);
}

/* d3dx9_43.dll (Microsoft's DirectX runtime, not part of Windows): the original's import, so without it Windows itself says so and nothing
 * starts. Here the image is mapped by hand (retail_map stubs what is missing) and ours is delay-loaded: asked for first, the game's
 * folder before the system, as the original finds it (this exe may lie elsewhere) */
static void need_d3dx(void)
{
    char p[MAX_PATH + 16];
    snprintf(p, sizeof p, "%s\\d3dx9_43.dll", g_game);
    if ((is_file(p) && LoadLibraryA(p)) || LoadLibraryA("d3dx9_43.dll")) return;
    die("d3dx9_43.dll is missing (error %lu). The game needs it, and so does the original: it is part of Microsoft's DirectX runtime.\n\n"
        "Start the original game once from Steam (Steam installs the runtime then), or install Microsoft's \"DirectX End-User Runtimes "
        "(June 2010)\". Then start " ED_PRODUCT ".exe again.", GetLastError());
}

/* the supported build only: the port binds to this build's addresses (every hook row, every global) */
void rh_product_verify(const char *exe_abs)
{
    HANDLE f = CreateFileA(exe_abs, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (f == INVALID_HANDLE_VALUE) die("Cannot open %s (error %lu).", exe_abs, GetLastError());
    sha256_t s; sha_init(&s);
    static uint8_t buf[1 << 16];
    DWORD n; uint64_t total = 0;
    while (ReadFile(f, buf, sizeof buf, &n, NULL) && n) { sha_add(&s, buf, n); total += n; }
    CloseHandle(f);
    char hex[65]; sha_hex(&s, hex);
    rh_log("product: %s — %llu bytes, sha256 %s\n", exe_abs, (unsigned long long)total, hex);
    if (strcmp(hex, ED_EXE_SHA256))
        die("%s is not the build this port supports.\n\nFound: %llu bytes, sha256\n%s\n\nSupported: " ED_EXE " of "
            ED_EXE_RELEASE ", %u bytes, sha256\n" ED_EXE_SHA256 "\n\nThe port reads the "
            "data of exactly that file; use an unmodified copy from the Steam install.", exe_abs, (unsigned long long)total,
            hex, ED_EXE_SIZE);
    rh_log("product: the supported build (" ED_EXE_BUILD ") — its data sections only (no code is mapped)\n");
    need_d3dx();
}

/* ---- the live platform's overrides ---- */
typedef HRESULT (WINAPI *di8_t)(HINSTANCE, DWORD, REFIID, LPVOID *, LPUNKNOWN);
static di8_t r_DirectInput8Create;
static HRESULT WINAPI my_DirectInput8Create(HINSTANCE h, DWORD v, REFIID r, LPVOID *o, LPUNKNOWN u)
{
    HINSTANCE me = GetModuleHandleA(NULL);   /* this process's own module (the host import, not retail's slot) */
    HRESULT hr = r_DirectInput8Create(me, v, r, o, u);
    rh_log("product: DirectInput8Create(hinst %p → %p, %08lx) = %08lx (frame %u)\n", (void *)h, (void *)me, (unsigned long)v, (unsigned long)hr, g_frame);
    return hr;
}
typedef int (WINAPI *mb_t)(HWND, LPCSTR, LPCSTR, UINT);
static mb_t r_MessageBoxA;
static int WINAPI my_MessageBoxA(HWND w, LPCSTR text, LPCSTR cap, UINT t)
{
    rh_log("MessageBoxA [%s] %s (frame %u)\n", cap ? cap : "", text ? text : "", g_frame);
    return r_MessageBoxA(w, text, cap, t);
}
static int platform_dll(const char *path)
{
    if (!path) return 0;
    const char *b = strrchr(path, '\\'), *f = strrchr(path, '/');
    if (f > b) b = f;
    b = b ? b + 1 : path;
    if (_stricmp(b, "steam_api.dll") && _stricmp(b, "galaxy.dll")) return 0;
    char d[MAX_PATH], fp[MAX_PATH];
    full(path, fp, sizeof fp); dir_of(fp, d, sizeof d);
    return !_stricmp(d, g_game);   /* the game folder's copies only (the probe opens them relative to it) */
}
typedef HANDLE (WINAPI *cfa_t)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
static cfa_t r_CreateFileA;
static HANDLE WINAPI my_CreateFileA(LPCSTR p, DWORD acc, DWORD sh, LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD fl, HANDLE t)
{
    if (platform_dll(p)) {
        static int told;
        if (told++ < 2) rh_log("product: %s hidden from the game (its Steam / GOG glue is not ported: PORT-DEBT platform-glue)\n", p);
        SetLastError(ERROR_FILE_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    return r_CreateFileA(p, acc, sh, sa, disp, fl, t);
}
void rh_product_install(void)
{
    r_DirectInput8Create = (di8_t)iat_lookup("DirectInput8Create");
    if (r_DirectInput8Create) iat_override("DirectInput8Create", my_DirectInput8Create);
    r_MessageBoxA = (mb_t)iat_lookup("MessageBoxA");
    iat_override("MessageBoxA", my_MessageBoxA);
    r_CreateFileA = (cfa_t)iat_lookup("CreateFileA");
    iat_override("CreateFileA", my_CreateFileA);
    char cl[512] = "";
    GetEnvironmentVariableA("__COMPAT_LAYER", cl, sizeof cl);
    rh_log("product: game %s, log %s; live platform (real clock, DirectInput 8, DirectSound 8, files, window)%s%s\n",
           g_game, g_run, *cl ? ", __COMPAT_LAYER=" : "", cl);
}
