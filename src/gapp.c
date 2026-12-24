/* gapp.c — see gapp.h. */
#include "gplatform.h"
#include "retail_data.h"
#include "gapp.h"
#include "gsstp.h"
#include <string.h>
#include "gdevice.h"
#include "gframe.h"
#include "gwndproc.h"

#include "rstate.h"
#ifdef DE_GAME_YSF   /* Felghana: the pump, the window; the rest with the engcfg area */
#include "ysf/bootwin.h"
gapp_refs g_gapp;
gapp_calls g_gapp_calls;
#define APP_TITLE "Ys: The Oath in Felghana"
#else
#define APP_TITLE "Ys VI: The Ark of Napishtim"
static uint8_t s_active, s_hires, s_windowed;
static uint32_t s_pump_flags;
static HINSTANCE s_hinst;
static HWND s_hwnd;
gapp_refs g_gapp = { &s_active, &s_pump_flags, &s_hires, &s_windowed, &s_hinst, &s_hwnd, wndproc };

/* SSTP's detection 0x4ba200 / its address 0x406150: gsstp.c */
static void sstp_init(void) { sstp_addr(); }
gapp_calls g_gapp_calls = { PeekMessageA, TranslateMessage, DispatchMessageA, gd_reset, pump_frame, WaitMessage,
                            gini_select, gini_get_byte, sstp_running, sstp_init, gini_get_byte, gini_select, gini_get_byte,
                            LoadImageA, GetStockObject, RegisterClassExA, GetActiveWindow, GetDC, GetDeviceCaps, ReleaseDC,
                            CreateWindowExA, ShowCursor, gini_select, gini_get_int, gini_get_int, gini_select, gini_get_int,
                            gini_get_int, GetDesktopWindow, GetWindowRect, AdjustWindowRectEx, GetClientRect, CreateSolidBrush,
                            SelectObject, FillRect, DeleteObject };

#endif
/* FUN_0040b0a0 / YSF_0040a840: the messages drained (Translate + Dispatch; WM_QUIT: inactive, out); between them — active: a device reset
 * when bit 1 of the flags asks (cleared), else one frame (0x40ae90: < 0 out); inactive: WaitMessage */
void app_pump(void)
{
    const gapp_calls *C = &g_gapp_calls;
    MSG m;
    for (;;) {
        while (!C->peek(&m, NULL, 0, 0, PM_REMOVE)) {
            if (*g_gapp.active) {
                if (*g_gapp.pump_flags && (*g_gapp.pump_flags & 2)) {
                    *g_gapp.pump_flags ^= 2;
                    C->dev_reset();
                } else if (C->frame() < 0) {
                    return;
                }
            } else {
                C->wait();
            }
        }
        if (m.message == WM_QUIT) break;
        C->translate(&m);
        C->dispatch(&m);
    }
    *g_gapp.active = 0;
}

/* FUN_004068e0 / YSF_00406090: [kernel] SSTPEnable (with an SSTP window: its address, 0x406150), HighResoText; [renderer] Windowed */
int32_t engine_ini(cini *f)
{
    const gapp_calls *C = &g_gapp_calls;
    C->sel_kernel(f, "kernel");
    uint8_t sstp = 0;
    C->get_sstp(f, "SSTPEnable", &sstp);
#ifdef DE_GAME_YSF
    if (sstp) yboot_sstp();
#else
    if (sstp && (uint8_t)C->sstp_ok()) C->sstp_init();
#endif
    C->get_hires(f, "HighResoText", g_gapp.hires_text);
    C->sel_renderer(f, "renderer");
    return C->get_windowed(f, "Windowed", g_gapp.windowed);
}

/* FUN_00408f40 / YSF_00405df0: the class (CS 0, the procedure, icon / cursor / small icon, stock object 5 = NULL_BRUSH, "Falcom"; failed: E_FAIL); windowed:
 * the ini's position (default CW_USEDEFAULT) and backbuffer size (default 640 × 480) — WS_CAPTION | WS_SYSMENU |
 * WS_MINIMIZEBOX, or WS_POPUP at 0, 0 when the desktop fits in it (signed) — adjusted, visible; fullscreen: a visible popup the
 * active window's screen size, the cursor hidden. No window: E_FAIL. The client filled black (a solid brush) */
int32_t app_window(cini *f)
{
    const gapp_calls *C = &g_gapp_calls;
    const HINSTANCE hi = *g_gapp.hinst;
    WNDCLASSEXA wc;
    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = g_gapp.proc;
    wc.hInstance = hi;
    wc.hIcon = (HICON)C->w_image(hi, MAKEINTRESOURCEA(0x65), IMAGE_ICON, 0, 0, 0);
    wc.hCursor = (HCURSOR)C->w_image(hi, MAKEINTRESOURCEA(0x7f00), IMAGE_CURSOR, 0, 0, 0);
    wc.hbrBackground = (HBRUSH)C->w_stock(NULL_BRUSH);   /* 5: an erase paints nothing (BLACK_BRUSH here until 2026-12-24: a window capture came out black) */
    wc.lpszClassName = "Falcom";
    wc.hIconSm = (HICON)C->w_image(hi, MAKEINTRESOURCEA(0x65), IMAGE_ICON, 16, 16, 0);
    if (!C->w_register(&wc)) return (int32_t)0x80004005;
    HWND w;
    if (*g_gapp.windowed) {
        RECT r = { 0, 0, 640, 480 }, desk;
        int32_t x = (int32_t)0x80000000, y = (int32_t)0x80000000;
        C->w_sel_kernel(f, "kernel");
        C->w_pos_x(f, "WindowPosX", &x);
        C->w_pos_y(f, "WindowPosY", &y);
        C->w_sel_renderer(f, "renderer");
        C->w_bb_w(f, "BackBufferWidth", (int32_t *)&r.right);
        C->w_bb_h(f, "BackBufferHeight", (int32_t *)&r.bottom);
        DWORD style = 0xCB0000;
        C->w_rect(C->w_desktop(), &desk);
        if (desk.right <= r.right && desk.bottom <= r.bottom) { style = WS_POPUP; x = 0; y = 0; }
        C->w_adjust(&r, style, FALSE, 0);
        w = *g_gapp.hwnd = C->w_create(0, "Falcom", APP_TITLE, style | WS_VISIBLE, x, y, r.right - r.left,
                                       r.bottom - r.top, NULL, NULL, hi, NULL);
    } else {
        HWND aw = C->w_active();
        HDC dc = C->w_dc(aw);
        const int cx = C->w_caps(dc, HORZRES), cy = C->w_caps(dc, VERTRES);
        C->w_release(aw, dc);
        *g_gapp.hwnd = C->w_create(0, "Falcom", APP_TITLE, WS_POPUP | WS_VISIBLE, 0, 0, cx, cy, NULL, NULL, hi, NULL);
        while (C->w_cursor(FALSE) >= 0) {}
        w = *g_gapp.hwnd;
    }
    if (!w) return (int32_t)0x80004005;
    RECT rc;
    C->w_client(w, &rc);
    HDC dc = C->w_dc(*g_gapp.hwnd);
    HBRUSH b = C->w_brush(0);
    HGDIOBJ old = C->w_select(dc, b);
    C->w_fill(dc, &rc, b);
    C->w_select(dc, old);
    C->w_delete(b);
    C->w_release(*g_gapp.hwnd, dc);
    return 0;
}

#ifndef DE_GAME_YSF
/* ================================================================ the app init, app_main, the device wrappers */
#include "gboot.h"
#include "gpath.h"
#include "gobj.h"
#include "gengine.h"
#include "gtables.h"
#include "gfade.h"
#include "rcursor.h"
#include "rscene.h"
#include "rdevice.h"
#include "system.h"
#include "gquit.h"
#include "rterror.h"
#include <mbstring.h>
#include <locale.h>
#include <stdio.h>

static char s_basedir[260];
static uint8_t s_here, s_in_pump, s_quitting, s_sstp;
static int32_t s_lang;
static HANDLE s_mutex;
static void *s_no_cloud;
gapp_init_refs g_gapp_init = { s_basedir, &s_here, &s_lang, &s_mutex, &s_no_cloud, &s_no_cloud, &rcursor_obj, NULL, &s_hinst, &s_in_pump,
                               &s_quitting, &s_sstp };

/* the port's own build: no clouds (their config syncs never run) */
static void platform(void) { platform_startup(); }   /* 0x408180 (gplatform.c) */
static uint8_t no_cloud_has(void *o, uint32_t slot, const char *n) { (void)o; (void)slot; (void)n; return 0; }
static void no_cloud_get(void *o, uint32_t slot, const char *n) { (void)o; (void)slot; (void)n; }
static void tables(void) { game_tables_init(); }
static int32_t save_path(char *o, uint8_t h) { return user_save_path(o, h); }
static int32_t engine(void *f, char *err) { return engine_config(f, err); }
static int32_t game_cfg(void *f) { return game_config(f); }
static char *p_locale(int cat, const char *l) { return setlocale(cat, l); }
/* PORT-DEBT(se-translator-port, stub, 0x4074a0): the port's own build installs no structured-exception translator / crash report */
static void *no_se_translator(void *fn) { (void)fn; return NULL; }
gapp_init_calls g_gapp_init_calls = {
    CoInitialize, platform, exe_dir_cwd, save_path, make_dirs, GetModuleFileNameA, _mbsrchr,
    gini_init, gini_load, gini_get_str, gini_get_int,
    { gini_set_str, gini_set_str, gini_set_str, gini_set_str, gini_set_str, gini_set_str, gini_set_str, gini_set_str },
    gini_set_int, gini_save, SetCurrentDirectoryA, gini_free, save_path,
    gini_init, gini_load, gini_get_int, engine_ini, FindWindowA, IsIconic, ShowWindow, gini_free,
    gini_select, gini_get_byte, CreateMutexA, GetLastError, cmdline_parse, pools_build, ime_disable,
    no_cloud_has, no_cloud_get, app_window, engine, rd_aspect, rs_clear, scene_flag_set, game_cfg, ime_attach, tables,
    cursor_scale, flash_layout, gini_free,
    system_startup, GetCurrentProcess, SetProcessWorkingSetSize, app_init, gd_post_init, SleepEx, app_pump, gq_shutdown,
    sstp_send, crash_report, MessageBoxA,
    p_locale, IsDebuggerPresent, app_main, no_se_translator, NULL, app_main,
};

/* FUN_004078d0 */
void d3d_begin(void) { IDirect3DDevice9_BeginScene(g_rd->dev); }
/* FUN_004078f0 */
void d3d_end(void) { IDirect3DDevice9_EndScene(g_rd->dev); }
#endif
/* FUN_00407910 / YSF_0040a200 */
void d3d_present(void) { IDirect3DDevice9_Present(g_rd->dev, NULL, NULL, g_rd->cfg.hwnd, NULL); }

#ifndef DE_GAME_YSF
/* the comments a new common.ini gets (.rdata: 0x52c549 "", 0x52cd94 / 0x52cd48, 0x52cdf0 / 0x52cd00) */
RETAIL_STATIC(0x52cd48, const char, s_here_jp0, [82]) =
    " \x8a\xc2\x8b\xab\x90\xdd\x92\xe8\x82\xe2\x83Z\x81[\x83u\x83" "f\x81[\x83^\x82\xcc\x88\xca\x92u: 0=\x22%userprofile%\x5c"
    "Application Data\x22 1=exe\x82\xc6\x93\xaf\x82\xb6\x8f\xea\x8f\x8a";
RETAIL_STATIC(0x52cd00, const char, s_here_jp1, [69]) =
    "\x8e\xe8\x93\xae\x82\xc5\x90\xdd\x92\xe8\x82\xf0\x8f\x89\x8a\xfa\x89\xbb\x82\xb7\x82\xe9\x82\xc9\x82\xcd user\x5c\x83\x86\x81[\x83U"
    "\x96\xbc\x5c \x88\xc8\x89\xba\x82\xcc\x83t\x83@\x83" "C\x83\x8b\x82\xf0\x8f\xc1\x8b\x8e\x82\xb7\x82\xe9\x81" "B";
static const char *const s_here_doc[2][2] = {
    { s_here_jp0, s_here_jp1 },
    { " Location of save data: 0=\"%userprofile%\\Application Data\" 1=EXE folder",
      "To delete data, find the folder under the user\\(username)\\ folder." } };

/* FUN_0040a320: COM, the platform (0x408180), the exe's directory as cwd, the profile's directories (0x4c72b0 flag 0, 0x4d8c40);
 * common.ini (next to the exe): BaseDir, UserProfileHere (absent: written with its comments — English when 0x55783c is 1 —
 * and saved); BaseDir as cwd; ys6_win.ini from the save directory: IniVersion 259 → the engine ini (0x4068e0); another
 * "Falcom" window: restored, E_FAIL; [kernel] Don'tUseMutex unset: "MutexYs6Game" (owned already: E_FAIL); the command line,
 * the pools, the IME off; the clouds' config.ini / ys6_win.ini fetched (when they have them); the window, the engine config
 * (0x406960: err), the aspect, a black clear + an empty scene presented, the scene flag, the game config (259), the IME
 * context, the tables, the cursor's scale, the fade strip's layout. Both inis destroyed on the way out; EAX the last step's */
static void unw_c_free(void *f) { g_gapp_init_calls.c_free(f); }   /* app_init's unwind map: state 0 / 1 → 0x40a2a0 */
static void unw_y_free(void *f) { g_gapp_init_calls.y_free(f); }
int32_t app_init(char *err)
{
    const gapp_init_calls *C = &g_gapp_init_calls;
    const gapp_init_refs *R = &g_gapp_init;
    char path[264], prof[260];
    C->co_init(NULL);
    C->platform();
    C->exe_cwd();
    C->save_path0(path, 0);
    C->mkdirs(path);
    C->module(NULL, path, 0x104);
    strcpy((char *)C->rchr((const unsigned char *)path, '\\') + 1, "common.ini");
    cini common;
    C->c_init(&common, path);
    rt_unwind u;
    rt_unwind_push(&u, unw_c_free, &common);                          /* state 0 (0x40a3f9) */
    C->c_load(&common);
    C->c_basedir(&common, "BaseDir", R->basedir, 260, 0);
    int32_t here = 0;
    if (C->c_here(&common, "UserProfileHere", &here) < 0) {
        const int en = *R->lang == 1;
        C->c_set_str[0](&common, "BaseDir", R->basedir, 0);
        C->c_set_str[1](&common, NULL, "", 0);
        C->c_set_str[2](&common, NULL, s_here_doc[en][0], 0);
        C->c_set_here(&common, "UserProfileHere", 0, 10);
        C->c_set_str[3](&common, NULL, "", 0);
        C->c_set_str[4](&common, NULL, s_here_doc[en][1], 0);
        C->c_save(&common);
    } else {
        *R->profile_here = here != 0;
    }
    if (R->basedir[0]) C->cwd(R->basedir);
    rt_unwind_pop(&u);                                                /* state −1 (0x40a527) */
    C->c_free(&common);
    C->save_path(prof, *R->profile_here);
    strcat(prof, "ys6_win.ini");
    cini y;
    C->y_init(&y, prof);
    rt_unwind_push(&u, unw_y_free, &y);                               /* state 1 (0x40a593) */
    C->y_load(&y);
    int32_t ver = 0;
    C->y_ver(&y, "IniVersion", &ver);
    if (ver == 259) C->y_engine(&y);
    HWND other = C->find("Falcom", NULL);
    if (other) {
        if (C->iconic(other)) C->show(other, SW_RESTORE);
        rt_unwind_pop(&u);                                            /* state −1 (0x40a5fb) */
        C->y_free_other(&y);
        return (int32_t)0x80004005;
    }
    uint8_t nomutex = 0;
    C->y_kernel(&y, "kernel");
    C->y_nomutex(&y, "Don'tUseMutex", &nomutex);
    if (!nomutex) {
        *R->mutex = C->mutex_new(NULL, TRUE, "MutexYs6Game");
        if (!*R->mutex || C->last_error() == ERROR_ALREADY_EXISTS) {
            rt_unwind_pop(&u);
            C->y_free_other(&y);
            return (int32_t)0x80004005;
        }
    }
    int32_t r = C->cmdline();
    if (r >= 0 && (r = C->pools()) >= 0) {
        C->ime_off();
        if (*R->steam_cfg) {
            if (C->cloud_has(*R->steam_cfg, 0x34, "config.ini")) C->cloud_get(*R->steam_cfg, 0x18, "config.ini");
            if (*R->steam_cfg && C->cloud_has(*R->steam_cfg, 0x34, "ys6_win.ini")) C->cloud_get(*R->steam_cfg, 0x18, "ys6_win.ini");
        }
        if (*R->galaxy_cfg) {
            if (C->cloud_has(*R->galaxy_cfg, 0x10, "config.ini")) C->cloud_get(*R->galaxy_cfg, 0xc, "config.ini");
            if (*R->galaxy_cfg && C->cloud_has(*R->galaxy_cfg, 0x10, "ys6_win.ini")) C->cloud_get(*R->galaxy_cfg, 0xc, "ys6_win.ini");
        }
        if ((r = C->window(&y)) >= 0 && (r = C->engine(&y, err)) >= 0) {
            C->aspect();
            r = C->clear(3, 0xff000000u, 0);
            if (r >= 0) {
                d3d_begin();
                d3d_end();
                d3d_present();
            }
            C->scene_on();
            if (ver == 259) C->game_cfg(&y);
            C->ime_on(*g_gapp.hwnd, 0);
            C->tables();
            C->cursor(R->cursor, *g_gapp.hwnd);
            C->flash(R->flash);
        }
    }
    rt_unwind_pop(&u);                                                /* state −1 (0x40a7dd) */
    C->y_free(&y);
    return r;
}

/* FUN_0040aa50: the instance; then, inside the try (state 0): the system (a 10 MiB scratch block); NT 6+: the working set
 * 32 / 128 MiB; the app init (its failure text into err), the device's post-init, a 500 ms alertable sleep, the pump (0x5db114
 * set meanwhile), 0x56ed8d set. A RuntimeError thrown anywhere in it: its text into err (catch 0x40ab91), a std::bad_alloc:
 * nothing (0x40abbc) — both resume past the try (0x40ab19, 0x56ed8d not set): RT_TRY (rterror.h). Then 0x5db114 cleared, the
 * shutdown (0x40a820); a failure text: SSTP's (when connected; failed) or the crash reporter's (0x407310; declined) or a
 * MessageBoxA */
int32_t app_main(HINSTANCE hinst)
{
    const gapp_init_calls *C = &g_gapp_init_calls;
    const gapp_init_refs *R = &g_gapp_init;
    char err[512];
    *R->hinst = hinst;
    memset(err, 0, sizeof err);
    rt_catch c;
    if (RT_TRY(&c, err, 0x40abb7u, 0x40ab19u)) {   /* the two catches' continuations (retail: 0x40ab91 → 0x40abb7, 0x40abbc) */
        C->startup(0xa00000);
        if (*g_system.os_index >= 0xB) C->ws_set(C->process(), 0x2000000, 0x8000000);
        *R->in_pump = 0;
        C->init(err);
        C->post_init();
        C->sleep(500, TRUE);
        *R->in_pump = 1;
        C->pump();
        *R->quitting = 1;
    }
    rt_try_leave(&c);
    C = &g_gapp_init_calls;
    R = &g_gapp_init;
    *R->in_pump = 0;
    C->shutdown();
    if (err[0] && (!*R->sstp || C->sstp_send(err) < 0) && !C->report(err))
        C->msgbox(NULL, err, "Ys VI: The Ark of Napishtim", 0);
    return 0;
}

/* FUN_0040abd0: WinMain's __try body — 0x40aa50(h) */
int32_t app_main_try(HINSTANCE h, HINSTANCE prev, LPSTR cmd, int show)
{
    (void)prev; (void)cmd; (void)show;
    return g_gapp_init_calls.main_try(h);
}

/* FUN_0040abe0: setlocale(LC_ALL, "jpn"); under a debugger 0x40aa50 directly; else the SE translator (0x4074a0) and, inside
 * a __try (its handler: the crash report — the port: none), 0x40abd0 */
int WINAPI app_winmain(HINSTANCE h, HINSTANCE prev, LPSTR cmd, int show)
{
    const gapp_init_calls *C = &g_gapp_init_calls;
    C->locale(LC_ALL, "jpn");
    if (C->debugger()) return C->main_dbg(h);
    C->se_translator(C->se_fn);
    return app_main_try(h, prev, cmd, show);
}
#endif
