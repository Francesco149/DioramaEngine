/* app.c — the application shell: WinMain, startup, the "Falcom" window, subsystem startup,
 * the message pump and the per-iteration frame driver. docs/findings/in-process-retail-host.md.
 *
 * Retail order (dx9 VAs): WinMain FUN_0040abe0 → FUN_0040aa50: system startup FUN_004cfcf0,
 * app init FUN_0040a320 (common.ini, ys6_win.ini, single instance, window FUN_00408f40, engine
 * config + subsystem startup FUN_00406960 → FUN_004cff00), 0x40ad10, SleepEx(500), the pump
 * FUN_0040b0a0 (frame FUN_0040ae90), shutdown 0x40a820 (unported VAs are cited bare). */
#include "app.h"
#include "crandom.h"
#include "gframe.h"
#include "ini.h"
#include "mbcs.h"
#include "nnk.h"
#include "pacer.h"
#include "rdevice.h"
#include "rterror.h"
#include "system.h"
#include "sysapi.h"
#include <d3d9.h>
#include <locale.h>
#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

HINSTANCE g_hinst;                     /* DAT_0056eea0 */
HWND g_hwnd;                           /* DAT_0056eea4 */
uint8_t g_windowed;                    /* DAT_0056ed8e ([renderer] Windowed) */
uint8_t g_user_profile_here;           /* DAT_0056ed8c (common.ini UserProfileHere) */
uint8_t g_app_active;                  /* DAT_00557817 (WM_ACTIVATEAPP) */
uint32_t g_pump_flags;                 /* DAT_0056eea8 (bit 1: device reset wanted) */
uint32_t g_pump_iter;                  /* DAT_0056ee98 */
float g_tick_acc;                      /* flt_578C04: logic-tick accumulator */
uint8_t g_tick_now;                    /* byte_578C01 */
uint8_t g_render_on = 1;               /* byte_578C00 */
static ini g_cfg;                      /* the ys6_win.ini object */
static nnk_vfs g_vfs;                  /* DAT_005dac28 */
static char g_basedir[260];            /* DAT_0056ed90 (common.ini BaseDir) */

/* dev: DIORAMA_LOG=1 prints the boot milestones to stderr (diorama-debug.exe); not retail behavior */
static void dev_log(const char *fmt, ...)
{
    static int on = -1;
    if (on < 0) on = getenv("DIORAMA_LOG") != NULL;
    if (!on) return;
    va_list ap; va_start(ap, fmt); vfprintf(stderr, fmt, ap); va_end(ap); fflush(stderr);
}

/* ---- the window: FUN_00408f40 ---- */
static LRESULT CALLBACK wndproc(HWND h, UINT m, WPARAM w, LPARAM l);
static int32_t window_create(void)
{
    WNDCLASSEXA wc;
    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = wndproc;
    wc.hInstance = g_hinst;
    wc.hIcon = LoadImageA(g_hinst, MAKEINTRESOURCEA(0x65), IMAGE_ICON, 0, 0, 0);
    wc.hCursor = LoadImageA(g_hinst, MAKEINTRESOURCEA(0x7F00), IMAGE_CURSOR, 0, 0, 0);
    wc.hbrBackground = GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = "Falcom";
    wc.hIconSm = LoadImageA(g_hinst, MAKEINTRESOURCEA(0x65), IMAGE_ICON, 16, 16, 0);
    if (!RegisterClassExA(&wc)) return (int32_t)0x80004005;
    if (g_windowed) {
        RECT r = { 0, 0, 640, 480 }, desk;
        int32_t x = (int32_t)0x80000000, y = (int32_t)0x80000000;
        ini_select(&g_cfg, "kernel");
        ini_get_int(&g_cfg, "WindowPosX", &x);
        ini_get_int(&g_cfg, "WindowPosY", &y);
        ini_select(&g_cfg, "renderer");
        ini_get_int(&g_cfg, "BackBufferWidth", (int32_t *)&r.right);
        ini_get_int(&g_cfg, "BackBufferHeight", (int32_t *)&r.bottom);
        DWORD style = 0xCB0000;   /* WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX */
        GetWindowRect(GetDesktopWindow(), &desk);
        if (desk.right <= r.right && desk.bottom <= r.bottom) { style = WS_POPUP; x = 0; y = 0; }
        AdjustWindowRectEx(&r, style, FALSE, 0);
        g_hwnd = CreateWindowExA(0, "Falcom", "Ys VI: The Ark of Napishtim", style | WS_VISIBLE, x, y,
                                 r.right - r.left, r.bottom - r.top, NULL, NULL, g_hinst, NULL);
    } else {
        HWND aw = GetActiveWindow();
        HDC dc = GetDC(aw);
        int cx = GetDeviceCaps(dc, HORZRES), cy = GetDeviceCaps(dc, VERTRES);
        ReleaseDC(aw, dc);
        g_hwnd = CreateWindowExA(0, "Falcom", "Ys VI: The Ark of Napishtim", WS_POPUP | WS_VISIBLE, 0, 0, cx, cy,
                                 NULL, NULL, g_hinst, NULL);
        while (ShowCursor(FALSE) >= 0) {}
    }
    if (!g_hwnd) return (int32_t)0x80004005;
    RECT rc;
    GetClientRect(g_hwnd, &rc);
    HDC dc = GetDC(g_hwnd);
    HBRUSH b = CreateSolidBrush(0);
    HGDIOBJ old = SelectObject(dc, b);
    FillRect(dc, &rc, b);
    SelectObject(dc, old);
    DeleteObject(b);
    ReleaseDC(g_hwnd, dc);
    return 0;
}

/* ---- FUN_00408720: app activation ---- */
static void set_active(uint8_t on)
{
    if (g_app_active != on) {
        g_app_active = on;
        /* PORT-DEBT(activate-side-effects, stub, 0x408720): working-set sizes, sound pause/resume
         * (0x4cfb70), device re-acquire (0x4cfc60 / 0x40ae30 / 0x40ae20) */
    }
    g_pump_iter = 0;
}

/* ---- the window procedure: FUN_00408820 ---- */
static LRESULT CALLBACK wndproc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
    case WM_DESTROY:
        ShowWindow(h, SW_HIDE);
        PostQuitMessage(0);
        return 0;
    case WM_PAINT: { PAINTSTRUCT ps; BeginPaint(h, &ps); EndPaint(h, &ps); return 0; }
    case WM_ACTIVATEAPP:
        set_active((uint8_t)(w & 1));
        return 0;
    case WM_SYSKEYDOWN:
        if (g_app_active && !(l & 0x40000000) && w == VK_RETURN) {   /* Alt+Enter */
            g_windowed ^= 1;
            g_pump_flags |= 2;
            SetFocus(h);
        }
        return DefWindowProcA(h, m, w, l);
    /* PORT-DEBT(wndproc, simplified, 0x408820): WM_MOVE (0x4cf230), WM_SETCURSOR, WM_NCMOUSEMOVE,
     * WM_KEYDOWN numpad translation (0x407690), Print Screen (0x430410), WM_SYSCOMMAND
     * (maximize → fullscreen, close → confirmation), WM_MOUSEWHEEL, power broadcasts */
    default:
        return DefWindowProcA(h, m, w, l);
    }
}

/* ---- FUN_00406960's [renderer] block: the device configuration (rdevice.h rcfg) from ys6_win.ini, over the defaults
 * (0x4d2c90), with the window and its Windowed choice (0x4068e0) ---- */
static void renderer_config(rcfg *c)
{
    rd_cfg_defaults(c);
    c->windowed = g_windowed;
    c->hwnd = g_hwnd;
    ini_select(&g_cfg, "renderer");
    ini_get_int(&g_cfg, "Device", &c->device);
    ini_get_int(&g_cfg, "Adapter", &c->adapter);
    ini_get_int(&g_cfg, "BackBufferWidth", &c->bb_width);
    ini_get_int(&g_cfg, "BackBufferHeight", &c->bb_height);
    ini_get_byte(&g_cfg, "BackBufferFormat32", &c->bb_format32);
    ini_get_byte(&g_cfg, "StretchAspect", &c->stretch_aspect);
    ini_get_int(&g_cfg, "RefreshRate", &c->refresh_rate);
    ini_get_int(&g_cfg, "MultiSampleType(dx9)", (int32_t *)&c->msaa_type);
    ini_get_int(&g_cfg, "MultiSampleQuality(dx9)", (int32_t *)&c->msaa_quality);
    ini_get_int(&g_cfg, "TextureFilter", (int32_t *)&c->tex_filter);
    ini_get_int(&g_cfg, "Anisotropy", (int32_t *)&c->anisotropy);
    ini_get_byte(&g_cfg, "ForceMultiThreaded", &c->force_mt);
    ini_get_byte(&g_cfg, "WaitVSync", &c->wait_vsync);
    ini_get_byte(&g_cfg, "TripleBuffer", &c->triple_buffer);
    ini_get_byte(&g_cfg, "CompressedTexture", &c->compressed_tex);
    ini_get_byte(&g_cfg, "LowResoTexture", &c->lowreso_tex);
    ini_get_byte(&g_cfg, "SortAlphaTexture", &c->sort_alpha_tex);
    ini_get_byte(&g_cfg, "ForceSoftwareVP", &c->force_swvp);
    ini_get_guid(&g_cfg, "DeviceIdentifier", (uint8_t *)&c->device_id);
    ini_get_byte(&g_cfg, "GammaEnable", &c->gamma_enable);
    ini_get_float(&g_cfg, "GammaValue", &c->gamma);
    ini_get_byte(&g_cfg, "WindVS", &c->wind_vs);
    ini_get_byte(&g_cfg, "WaterVS", &c->water_vs);
    ini_get_byte(&g_cfg, "CloudVS", &c->cloud_vs);
    ini_get_byte(&g_cfg, "PointLightVS", &c->pointlight_vs);
    ini_get_byte(&g_cfg, "Mipmap", &c->mipmap);
    ini_get_byte(&g_cfg, "DisableMovies", &c->disable_movies);
}

/* ---- FUN_004cff00 (subsystem startup), the parts ported so far ---- */
static int32_t subsys_startup(const char *base, uint32_t map_archives, uint32_t clamp_min, uint32_t clamp_max, const rcfg *rc, char *err)
{
    memset(&g_vfs, 0, sizeof g_vfs);
    for (int i = 0; i < NNK_MAX_SLOTS; i++) g_vfs.slot[i].file = INVALID_HANDLE_VALUE;
    if (nnk_mount_base(&g_vfs, base, map_archives) < 0) { strcpy(err, "failed: release\\data.? not found(1)."); return NNK_E_FAIL; }
    if (nnk_mount_overlay(&g_vfs, "data_1201", map_archives) < 0) { strcpy(err, "failed: release\\data_1201.? not found(3)."); return NNK_E_FAIL; }
    if (nnk_mount_overlay(&g_vfs, "data_a00", map_archives) < 0) { strcpy(err, "failed: release\\data_a00.? not found(3)."); return NNK_E_FAIL; }
    if (nnk_mount_overlay(&g_vfs, "data_us", map_archives) < 0) { strcpy(err, "failed: release\\data_us.? not found(2)."); return NNK_E_FAIL; }
    uint16_t cw0, cw1;
    __asm__ volatile("fnstcw %0" : "=m"(cw0));
    const HRESULT dr = rd_init(rc);                                     /* FUN_004d8800 */
    __asm__ volatile("fnstcw %0" : "=m"(cw1));
    dev_log("d3d: device %ux%u windowed %d format %u depth %u behavior %02x interval %08x -> %08lx; x87 cw %04x -> %04x\n",
            g_rd->pp.BackBufferWidth, g_rd->pp.BackBufferHeight, g_rd->pp.Windowed, (unsigned)g_rd->pp.BackBufferFormat,
            (unsigned)g_rd->pp.AutoDepthStencilFormat, g_rd->cfg.behavior, g_rd->pp.PresentationInterval, (unsigned long)dr, cw0, cw1);
    if (dr < 0) { strcpy(err, "failed: Subsys D3D::Initialize"); return dr; }
    /* PORT-DEBT(subsys, stub, 0x4cff00): DInput (0x4d0670), OS version (0x4d3e60), DSound (0x4d6570),
     * audio manager (0x4d5b90), resource manager (0x4dcc20), renderer (0x4da100), tables (0x4cd460) */
    pacer_init(clamp_min, clamp_max);   /* FUN_004dd2a0 */
    dev_log("vfs: %u slots, %u entries; pacer clamp [%g, %g] qpc %u\n", g_vfs.nslots, g_vfs.count,
            (double)g_pacer_cfg->min, (double)g_pacer_cfg->max, g_pacer->has_qpc);
    return 0;
}

/* ---- FUN_00406960: engine config → subsystem startup (the ported subset) ---- */
static int32_t engine_init(char *err)
{
    int32_t cmin = 5, cmax = 10000;
    uint8_t mapped = 1;
    ini_select(&g_cfg, "kernel");
    ini_get_int(&g_cfg, "ClampInternalFrameRateMin", &cmin);
    ini_get_int(&g_cfg, "ClampInternalFrameRateMax", &cmax);
    if (cmax < 60) cmax = 60;
    else if (cmax > 10000) cmax = 10000;
    if (cmin > cmax) cmin = cmax;
    ini_get_byte(&g_cfg, "AccessArchiveViaMemoryMappedFile", &mapped);
    /* PORT-DEBT(engine-config, simplified, 0x406960): audio / input config blocks, key assignments, priority + affinity
     * knobs, window position (the renderer block is renderer_config) */
    static rcfg rc;
    renderer_config(&rc);
    return subsys_startup("release\\", mapped, (uint32_t)cmin, (uint32_t)cmax, &rc, err);
}

/* ---- the profile dir: FUN_004c72b0 / FUN_004d8b40 / FUN_004f1050 ---- */
static int profile_dir(char *out, size_t n)
{
    if (g_user_profile_here) {
        char u[256] = { 0 }; DWORD un = sizeof u;
        if (!GetUserNameA(u, &un)) u[0] = 0;
        snprintf(out, n, "user\\%s\\", u);
        return 0;
    }
    /* PORT-DEBT(profile-dir, simplified, 0x4d8b40): Win9x / pre-Vista branches (fsetup.dll,
     * SHGetSpecialFolderLocation) */
    HMODULE sh = LoadLibraryA("shell32.dll");
    if (!sh) return -1;
    typedef HRESULT (WINAPI *kfp_t)(const GUID *, DWORD, HANDLE, PWSTR *);
    static const GUID roaming = { 0x3EB685DB, 0x65F9, 0x4CF6, { 0xA0, 0x3A, 0xE3, 0xEF, 0x65, 0x72, 0x9F, 0x3D } };
    kfp_t kfp = (kfp_t)(void *)GetProcAddress(sh, "SHGetKnownFolderPath");
    PWSTR w = NULL;
    if (!kfp || kfp(&roaming, 0x8000, NULL, &w) < 0) { FreeLibrary(sh); return -1; }
    WideCharToMultiByte(CP_ACP, 0, w, -1, out, (int)n, NULL, NULL);
    strncat(out, "\\FALCOM\\", n - strlen(out) - 1);
    CoTaskMemFree(w);
    FreeLibrary(sh);
    strncat(out, "ys6_win\\", n - strlen(out) - 1);
    return 0;
}

/* ---- FUN_0040a320: app init (the ported subset) ---- */
static int32_t app_init(char *err)
{
    ini common;
    ini_init(&common, "common.ini");
    if (ini_load(&common) >= 0) {
        int32_t v = 0;
        ini_get_str(&common, "BaseDir", g_basedir, sizeof g_basedir, 0);
        if (ini_get_int(&common, "UserProfileHere", &v) >= 0) g_user_profile_here = v != 0;
    }
    ini_free(&common);
    if (g_basedir[0]) SetCurrentDirectoryA(g_basedir);
    char path[MAX_PATH] = { 0 };
    profile_dir(path, sizeof path);
    strncat(path, "ys6_win.ini", sizeof path - strlen(path) - 1);
    ini_init(&g_cfg, path);
    int32_t lr = ini_load(&g_cfg);
    dev_log("os: %s (index %u)\nini: %s -> %08x\n", g_os_name, g_os_index, path, lr);
    int32_t ver = 0;
    ini_get_int(&g_cfg, "IniVersion", &ver);
    if (ver == 259) {   /* FUN_004068e0 */
        ini_select(&g_cfg, "renderer");
        ini_get_byte(&g_cfg, "Windowed", &g_windowed);
        /* PORT-DEBT(engine-ini, simplified, 0x4068e0): SSTPEnable, HighResoText */
    }
    HWND other = FindWindowA("Falcom", NULL);
    if (other) {
        if (IsIconic(other)) ShowWindow(other, SW_RESTORE);
        return (int32_t)0x80004005;
    }
    uint8_t nomutex = 0;
    ini_select(&g_cfg, "kernel");
    ini_get_byte(&g_cfg, "Don'tUseMutex", &nomutex);
    if (!nomutex) {
        HANDLE mx = CreateMutexA(NULL, TRUE, "MutexYs6Game");
        if (!mx || GetLastError() == ERROR_ALREADY_EXISTS) return (int32_t)0x80004005;
    }
    /* PORT-DEBT(app-init, stub, 0x40a320): command line (0x406270), the object pools (0x4347d0, gobj.h),
     * 0x406840, Steam / Galaxy (0x408180) */
    int32_t r = window_create();
    if (r < 0) return r;
    r = engine_init(err);
    if (r < 0) return r;
    IDirect3DDevice9_Clear(g_rd->dev, 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0xff000000, 1.0f, 0);
    IDirect3DDevice9_BeginScene(g_rd->dev);
    IDirect3DDevice9_EndScene(g_rd->dev);
    IDirect3DDevice9_Present(g_rd->dev, NULL, NULL, NULL, NULL);
    return 0;
}

/* ---- FUN_0040ae90: one pump iteration ---- */
static uint32_t g_presents;
static int32_t frame(void)
{
    HRESULT r = IDirect3DDevice9_TestCooperativeLevel(g_rd->dev);
    if (r < 0) {
        /* PORT-DEBT(device-lost, stub, 0x40ae30): D3DERR_DEVICENOTRESET → full device reset */
        return r == D3DERR_DEVICELOST || r == D3DERR_DEVICENOTRESET ? 0 : r;
    }
    frame_pre();                                                        /* FUN_004461d0 */
    if (pacer_measure()) { /* PORT-DEBT(lag, stub, 0x4d3bf0) */ }
    if ((g_pump_iter & 0xF) == 0) SleepEx(g_rd->cfg.wait_vsync != 0, TRUE);
    g_pump_iter++;
    int input_done = 0;
    while (pacer_substep()) {
        g_tick_now = 0;
        g_tick_acc = g_pacer_cfg->step + g_tick_acc;
        if (g_tick_acc >= 1.0f) {
            g_tick_now = 1;
            g_tick_acc = (float)(g_tick_acc - 1.0);
            if (!input_done) {
                input_done = 1;
                /* PORT-DEBT(input-poll, stub, 0x4d3fe0) */
            }
        }
        gstep_update();                   /* 0x4390c0 (the objects' updates inside it: PORT-DEBT update-calls) */
        if (g_render_on) {
            /* PORT-DEBT(render, stub, 0x4dd9b0 / 0x436500 / 0x40bfc0 / 0x40bd20): the game's render (rs_flush, objs_sweep
             * and credits_draw are ported; no scene or pools yet for them to run on) */
            IDirect3DDevice9_Clear(g_rd->dev, 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0xff000000, 1.0f, 0);
            IDirect3DDevice9_BeginScene(g_rd->dev);
            IDirect3DDevice9_EndScene(g_rd->dev);
            IDirect3DDevice9_Present(g_rd->dev, NULL, NULL, g_hwnd, NULL);
            g_pacer->frames++;
            g_presents++;
        }
    }
    return 0;
}

/* ---- FUN_0040b0a0: the message pump ---- */
static void pump(void)
{
    const char *lim = getenv("DIORAMA_FRAMES");   /* dev: stop after N Presents (not retail behavior) */
    uint32_t max = lim ? (uint32_t)strtoul(lim, NULL, 0) : 0;
    MSG msg;
    for (;;) {
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { g_app_active = 0; return; }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (!g_app_active) {
            if (max) { set_active(1); continue; }   /* dev runs: no focus needed */
            WaitMessage(); continue;
        }
        if (g_pump_flags & 2) {
            g_pump_flags ^= 2;
            /* PORT-DEBT(mode-switch, stub, 0x40ae30): windowed ↔ fullscreen device reset */
        } else if (frame() < 0) {
            return;
        }
        if (max && g_presents >= max) return;
    }
}

/* ---- FUN_0040aa50 ---- */
static int app_main(HINSTANCE hinst)
{
    char err[512] = { 0 };
    g_hinst = hinst;
    system_startup(0xA00000);
    if (g_os_index >= 0xB) SetProcessWorkingSetSize(GetCurrentProcess(), 0x2000000, 0x8000000);
    if (app_init(err) >= 0) {
        /* PORT-DEBT(post-init, stub, 0x40ad10) */
        SleepEx(500, TRUE);
        pump();
    }
    dev_log("pump: %u presents, fps(last second) %d\n", g_presents, g_pacer->fps);
    /* PORT-DEBT(shutdown, stub, 0x40a820): ini write-back, subsystem teardown */
    if (err[0]) MessageBoxA(NULL, err, "Ys VI: The Ark of Napishtim", 0);
    return 0;
}

static void on_runtime_error(int line, const char *file, const char *msg)
{
    char b[1024];
    snprintf(b, sizeof b, "%s\r\n\r\n%s(%d)", msg, file, line);
    MessageBoxA(NULL, b, "Ys VI: The Ark of Napishtim", MB_ICONERROR);
    ExitProcess(1);
}

/* FUN_0040abe0 */
int WINAPI WinMain(HINSTANCE hinst, HINSTANCE prev, LPSTR cmd, int show)
{
    (void)prev; (void)cmd; (void)show;
    /* the MSVC 2008 CRT starts every program at x87 CW 0x027F (53-bit precision, _fpinit);
     * mingw's startup leaves 0x037F — float code before CreateDevice must see retail's value */
    uint16_t cw = 0x027F;
    __asm__ volatile("fldcw %0" : : "m"(cw));
    setlocale(LC_ALL, "jpn");
    mbcs_init(0);   /* MSVC 2008 CRT startup: _setmbcp(_MB_CP_ANSI) — quirk #1 */
    static const uint32_t seed = CRANDOM_SEED;
    crandom_init(g_crandom, &seed);   /* the CRT static initializer 0x529eb0 */
    rt_set_handler(on_runtime_error);
    /* PORT-DEBT(se-translator, stub, 0x4074a0): structured-exception → C++ translation + crash report */
    return app_main(hinst);
}
