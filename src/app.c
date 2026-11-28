/* app.c — the application shell: WinMain, startup, the "Falcom" window, subsystem startup,
 * the message pump and the per-iteration frame driver. docs/findings/in-process-retail-host.md.
 *
 * Retail order (dx9 VAs): WinMain 0x40abe0 → 0x40aa50: system startup 0x4cfcf0,
 * app init 0x40a320 (common.ini, ys6_win.ini, single instance, window 0x408f40, engine
 * config + subsystem startup 0x406960 → 0x4cff00), 0x40ad10, SleepEx(500), the pump
 * 0x40b0a0 (frame 0x40ae90), shutdown 0x40a820 (the ports live elsewhere — gapp.c, gwndproc.c, system.c, gboot.c …: cited bare here). */
#include "app.h"
#include "crandom.h"
#include "gboot.h"
#include "gdevice.h"
#include "gengine.h"
#include "gaudmgr.h"
#include "gtables.h"
#include "gpath.h"
#include "gwndproc.h"
#include "gapp.h"
#include "rcursor.h"
#include "rscene.h"
#include "gframe.h"
#include "gobj.h"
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
static ini g_cfg;                      /* the ys6_win.ini object */
static char g_basedir[260];            /* DAT_0056ed90 (common.ini BaseDir) */

/* dev: DIORAMA_LOG=1 prints the boot milestones to stderr (diorama-debug.exe); not retail behavior */
static void dev_log(const char *fmt, ...)
{
    static int on = -1;
    if (on < 0) on = getenv("DIORAMA_LOG") != NULL;
    if (!on) return;
    va_list ap; va_start(ap, fmt); vfprintf(stderr, fmt, ap); va_end(ap); fflush(stderr);
}

/* ---- the window: 0x408f40 ---- */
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

/* ---- the port's own build's app init: 0x40a320's subset on the port's ini.c (gapp.c app_init: retail's, on CIniFile) ---- */
static int32_t port_app_init(char *err)
{
    CoInitialize(NULL);
    exe_dir_cwd();                         /* 0x4c76e0 */
    {
        char dir[MAX_PATH] = { 0 };
        user_save_path(dir, 0);            /* 0x4c72b0 (gpath.c; the flag 0: UserProfileHere unread yet) */
        make_dirs(dir);                    /* 0x4d8c40 */
    }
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
    user_save_path(path, g_user_profile_here);   /* 0x4c72b0 (gpath.c) */
    strncat(path, "ys6_win.ini", sizeof path - strlen(path) - 1);
    ini_init(&g_cfg, path);
    int32_t lr = ini_load(&g_cfg);
    dev_log("os: %s (index %u)\nini: %s -> %08x\n", g_os_name, g_os_index, path, lr);
    int32_t ver = 0;
    ini_get_int(&g_cfg, "IniVersion", &ver);
    if (ver == 259) {   /* 0x4068e0 (gapp.c engine_ini, on retail's CIniFile; here the port's own ini.c) */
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
    /* PORT-DEBT(app-init, stub, 0x408180): Steam / Galaxy start-up (0x408180) */
    int32_t r = cmdline_parse();          /* 0x406270 */
    if (r < 0) return r;
    r = pools_build();            /* 0x40a674 → 0x4347d0 (gobj.c) */
    if (r < 0) return r;
    ime_disable();                         /* 0x406840 */
    /* PORT-DEBT(app-steam, stub, 0x40a320): the Steam / Galaxy objects' config.ini cloud sync (0x5b9558 / 0x5b9554) */
    r = window_create();
    if (r < 0) return r;
    r = engine_config(&g_cfg, err);        /* 0x406960 (gengine.c) → 0x4cff00, 0x4cd460 */
    if (r < 0) return r;
    dev_log("vfs: %u slots, %u entries; pacer clamp [%g, %g] qpc %u\n", g_gengine.vfs->nslots, g_gengine.vfs->count,
            (double)g_pacer_cfg->min, (double)g_pacer_cfg->max, g_pacer->has_qpc);
    rd_aspect();                           /* 0x4d6ff0 */
    if (rs_clear(3, 0xff000000u, 0) >= 0) {
        IDirect3DDevice9_BeginScene(g_rd->dev);   /* 0x4078d0 */
        IDirect3DDevice9_EndScene(g_rd->dev);     /* 0x4078f0 */
        IDirect3DDevice9_Present(g_rd->dev, NULL, NULL, NULL, NULL);   /* 0x407910 */
    }
    dev_log("init: cleared + presented\n");
    scene_flag_set();                      /* 0x4456f0 */
    if (ver == 259) game_config(&g_cfg);   /* 0x407c70 */
    dev_log("init: game config\n");
    ime_attach(g_hwnd, 0);                 /* 0x4067b0 */
    dev_log("init: ime attached\n");
    game_tables_init();                    /* 0x445db0 */
    dev_log("init: game tables\n");
    cursor_scale(&rcursor_obj, g_hwnd);    /* 0x434e80 */
    /* PORT-DEBT(app-flash, stub, 0x442810): flash_layout(0x579628) — the port's own build has no shared 0x579628 yet */
    return 0;
}


/* the message pump: gapp.c app_pump (0x40b0a0); dev: DIORAMA_FRAMES=N stops after N Presents (not retail behavior) */
static uint32_t s_max_frames;
static int32_t dev_frame(void)
{
    const int32_t r = pump_frame();                  /* 0x40ae90 */
    if (s_max_frames && g_gpump_presents >= s_max_frames) return -1;
    return r;
}
static void pump(void)
{
    const char *lim = getenv("DIORAMA_FRAMES");
    s_max_frames = lim ? (uint32_t)strtoul(lim, NULL, 0) : 0;
    if (s_max_frames) app_set_active(1);             /* dev runs: no focus needed */
    g_gapp_calls.frame = dev_frame;
    app_pump();
}

/* ---- the port's own build's 0x40aa50 (gapp.c app_main: retail's) ---- */
static int port_app_main(HINSTANCE hinst)
{
    char err[512] = { 0 };
    g_hinst = hinst;
    g_gdevice.windowed = &g_windowed;
    g_gdevice.hwnd = &g_hwnd;
    g_gwndproc.active = &g_app_active; g_gwndproc.windowed = &g_windowed; g_gwndproc.pump_flags = &g_pump_flags;
    g_gwndproc.hwnd = &g_hwnd; g_gwndproc.iter = g_gpump.iter; g_gwndproc.os_index = &g_os_index;
    g_gwndproc.dev = &g_rd->dev; g_gwndproc.bb = &g_rd->pp.BackBufferWidth;
    g_gapp.active = &g_app_active; g_gapp.pump_flags = &g_pump_flags; g_gapp.windowed = &g_windowed;
    gboot_port_defaults();
    gengine_port_defaults();
    gaudmgr_port_defaults();
    system_startup(0xA00000);
    if (g_os_index >= 0xB) SetProcessWorkingSetSize(GetCurrentProcess(), 0x2000000, 0x8000000);
    if (port_app_init(err) >= 0) {
        gd_post_init();                   /* 0x40ad10 (gdevice.c) */
        SleepEx(500, TRUE);
        pump();
    }
    dev_log("pump: %u presents, fps(last second) %d\n", g_gpump_presents, g_pacer->fps);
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

/* 0x40abe0 (the port's own build; gapp.c app_winmain: retail's) */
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
    return port_app_main(hinst);
}
