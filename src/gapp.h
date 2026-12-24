/* gapp.h — the application shell's retail functions: the message pump 0x40b0a0, the ini's [kernel] / [renderer] engine
 * reads 0x4068e0 and the "Falcom" window 0x408f40 (its class: the procedure 0x408820, icon 0x65, the arrow; windowed:
 * [kernel] WindowPosX / Y, [renderer] BackBufferWidth / Height, a popup when the desktop fits; fullscreen: the active
 * window's screen size, the cursor hidden; the client filled black). Retail globals behind g_gapp (tools/rhost binds them); every Win32 call and every callee with gates of its
 * own one gapp_calls field per retail call site. */
#pragma once
#include <stdint.h>
#include <windows.h>
#include "ginifile.h"

typedef struct gapp_refs {                /* retail addresses in the comments */
    uint8_t *active;                      /* 0x557817 (gwndproc.h) */
    uint32_t *pump_flags;                 /* 0x56eea8 bit 1: the device reset wanted */
    uint8_t *hires_text;                  /* 0x5676b1 [kernel] HighResoText */
    uint8_t *windowed;                    /* 0x56ed8e [renderer] Windowed */
    const HINSTANCE *hinst;               /* 0x56eea0 */
    HWND *hwnd;                           /* 0x56eea4 */
    WNDPROC proc;                         /* .text 0x408820 the class's procedure (gwndproc.c wndproc) */
} gapp_refs;
extern gapp_refs g_gapp;

typedef struct gapp_calls {
    /* 0x40b0a0 (cdecl; sub esp 1Ch, 4 pushes) */
    BOOL (WINAPI *peek)(LPMSG m, HWND h, UINT a, UINT b, UINT r);   /* 0x40b0cd / 0x40b0f4 → [0x52b2f8] PeekMessageA (PM_REMOVE) */
    BOOL (WINAPI *translate)(const MSG *m);               /* 0x40b0de → [0x52b2f4] TranslateMessage */
    LRESULT (WINAPI *dispatch)(const MSG *m);             /* 0x40b0e5 → [0x52b2fc] DispatchMessageA */
    void (*dev_reset)(void);                              /* 0x40b118 → 0x40ae30 (gdevice.c gd_reset; depth 0x2c) */
    int32_t (*frame)(void);                               /* 0x40b11f → 0x40ae90 (gframe.c pump_frame; depth 0x2c) */
    BOOL (WINAPI *wait)(void);                            /* 0x40b132 → [0x52b2f0] WaitMessage */
    /* 0x4068e0 (cdecl; push ecx, 1 push) */
    gi_section *(*sel_kernel)(cini *f, const char *s);   /* 0x4068ed → 0x4cc2f0 ("kernel"; depth 0xc) */
    int32_t (*get_sstp)(cini *f, const char *k, uint8_t *o);   /* 0x406903 → 0x4c91d0 ("SSTPEnable"; depth 0x14) */
    int32_t (*sstp_ok)(void);                             /* 0x40690f → 0x4ba200 (unported: SSTP's window; AL; depth 0xc) */
    void (*sstp_init)(void);                              /* 0x40691d → 0x406150 (unported: its address; depth 0x10) */
    int32_t (*get_hires)(cini *f, const char *k, uint8_t *o);  /* 0x406931 → 0x4c91d0 ("HighResoText"; depth 0x14) */
    gi_section *(*sel_renderer)(cini *f, const char *s); /* 0x40693d → 0x4cc2f0 ("renderer"; depth 0x10) */
    int32_t (*get_windowed)(cini *f, const char *k, uint8_t *o);   /* 0x40694e → 0x4c91d0 ("Windowed"; depth 0x18) */
    /* 0x408f40 (cdecl; sub esp 68h, 4 pushes; the imports by register) */
    HANDLE (WINAPI *w_image)(HINSTANCE i, LPCSTR n, UINT t, int cx, int cy, UINT f);   /* 0x408f82 0x408f99 0x408fc6 →
                                           * [0x52b364] LoadImageA (icon 0x65, cursor 0x7F00, small icon 16 × 16) */
    HGDIOBJ (WINAPI *w_stock)(int i);                     /* 0x408fa1 → [0x52b060] GetStockObject (5, NULL_BRUSH) */
    ATOM (WINAPI *w_register)(const WNDCLASSEXA *c);      /* 0x408fd1 → [0x52b38c] RegisterClassExA */
    HWND (WINAPI *w_active)(void);                        /* 0x408ff2 → [0x52b388] GetActiveWindow */
    HDC (WINAPI *w_dc)(HWND h);                           /* 0x408ffb / 0x409197 → [0x52b384] GetDC */
    int (WINAPI *w_caps)(HDC d, int i);                   /* 0x40900c / 0x409013 → [0x52b064] GetDeviceCaps (HORZRES, VERTRES) */
    int (WINAPI *w_release)(HWND h, HDC d);               /* 0x409019 / 0x4091d4 → [0x52b380] ReleaseDC */
    HWND (WINAPI *w_create)(DWORD x, LPCSTR c, LPCSTR t, DWORD s, int x0, int y0, int w, int h, HWND p, HMENU m, HINSTANCE i,
                            LPVOID a);            /* 0x409043 (fullscreen) / 0x409168 (windowed) → [0x52b37c] CreateWindowExA */
    int (WINAPI *w_cursor)(BOOL on);                      /* 0x409056 → [0x52b34c] ShowCursor (FALSE until < 0) */
    gi_section *(*w_sel_kernel)(cini *f, const char *s); /* 0x409098 → 0x4cc2f0 ("kernel"; depth 0x7c) */
    int32_t (*w_pos_x)(cini *f, const char *k, int32_t *o);   /* 0x4090a9 → 0x4c8f10 ("WindowPosX"; depth 0x84) */
    int32_t (*w_pos_y)(cini *f, const char *k, int32_t *o);   /* 0x4090ba → 0x4c8f10 ("WindowPosY"; depth 0x84) */
    gi_section *(*w_sel_renderer)(cini *f, const char *s);   /* 0x4090c6 → 0x4cc2f0 ("renderer"; depth 0x80) */
    int32_t (*w_bb_w)(cini *f, const char *k, int32_t *o);    /* 0x4090d7 → 0x4c8f10 ("BackBufferWidth"; depth 0x88) */
    int32_t (*w_bb_h)(cini *f, const char *k, int32_t *o);    /* 0x4090e8 → 0x4c8f10 ("BackBufferHeight"; depth 0x88) */
    HWND (WINAPI *w_desktop)(void);                       /* 0x4090f2 → [0x52b328] GetDesktopWindow */
    BOOL (WINAPI *w_rect)(HWND h, LPRECT r);              /* 0x4090fe → [0x52b324] GetWindowRect */
    BOOL (WINAPI *w_adjust)(LPRECT r, DWORD s, BOOL m, DWORD x);   /* 0x40912a → [0x52b378] AdjustWindowRectEx */
    BOOL (WINAPI *w_client)(HWND h, LPRECT r);            /* 0x40918a → [0x52b354] GetClientRect */
    HBRUSH (WINAPI *w_brush)(COLORREF c);                 /* 0x4091a0 → [0x52b068] CreateSolidBrush (0) */
    HGDIOBJ (WINAPI *w_select)(HDC d, HGDIOBJ o);         /* 0x4091b0 / 0x4091c3 → [0x52b040] SelectObject */
    int (WINAPI *w_fill)(HDC d, const RECT *r, HBRUSH b); /* 0x4091bb → [0x52b350] FillRect */
    BOOL (WINAPI *w_delete)(HGDIOBJ o);                   /* 0x4091c6 → [0x52b054] DeleteObject */
} gapp_calls;
extern gapp_calls g_gapp_calls;

void app_pump(void);                      /* FUN_0040b0a0 (EAX 0) */
int32_t engine_ini(cini *f);              /* FUN_004068e0 (cdecl; EAX: the last read's) */
int32_t app_window(cini *f);              /* FUN_00408f40 (cdecl): 0, or E_FAIL */

/* ---- the app init 0x40a320, app_main 0x40aa50, WinMain 0x40abe0 and the device wrappers 0x4078d0 / 0x4078f0 / 0x407910 ---- */
typedef struct rflash rflash;
typedef struct rcursor rcursor;
typedef struct gapp_init_refs {           /* retail addresses in the comments */
    char *basedir;                        /* 0x56ed90 [260] common.ini BaseDir */
    uint8_t *profile_here;                /* 0x56ed8c common.ini UserProfileHere */
    const int32_t *lang;                  /* 0x55783c 1: English (the comments written into a new common.ini) */
    HANDLE *mutex;                        /* 0x56ee9c */
    void *const *steam_cfg, *const *galaxy_cfg;   /* 0x5b9558 / 0x5b9554 the clouds' config sync objects (NULL: none) */
    rcursor *cursor;                      /* 0x578c18 */
    rflash *flash;                        /* 0x579628 */
    HINSTANCE *hinst;                     /* 0x56eea0 */
    uint8_t *in_pump;                     /* 0x5db114 the pump runs (app_main) */
    uint8_t *quitting;                    /* 0x56ed8d set after the pump */
    const uint8_t *sstp;                  /* 0x56ec8c (low byte) an SSTP connection for the error text */
} gapp_init_refs;
extern gapp_init_refs g_gapp_init;

typedef struct gapp_init_calls {          /* 0x40a320 (SEH, sub esp 294h, cookie, 4 pushes: the call sites' depths in the comments) */
    HRESULT (WINAPI *co_init)(LPVOID r);                  /* 0x40a368 → [0x52b474] CoInitialize (NULL); 0x2b4 */
    void (*platform)(void);                               /* 0x40a373 → 0x408180 (unported: Steam / Galaxy start-up); 0x2b0 */
    void (*exe_cwd)(void);                                /* 0x40a378 → 0x4c76e0 (gboot.c exe_dir_cwd); 0x2b0 */
    int32_t (*save_path0)(char *o, uint8_t here);         /* 0x40a386 → 0x4c72b0 (gpath.c; 0); 0x2b8 */
    int32_t (*mkdirs)(const char *p);                     /* 0x40a393 → 0x4d8c40 (gboot.c make_dirs); 0x2bc */
    DWORD (WINAPI *module)(HMODULE m, LPSTR p, DWORD n);  /* 0x40a3a9 → [0x52b270] GetModuleFileNameA; 0x2bc */
    unsigned char *(*rchr)(const unsigned char *s, unsigned c);   /* 0x40a3b9 → 0x4f71f6 _mbsrchr (the CRT's); 0x2b8 */
    cini *(*c_init)(cini *f, const char *p);              /* 0x40a3f4 → 0x4cbfe0 (common.ini); 0x2b4 */
    int32_t (*c_load)(cini *f);                           /* 0x40a404 → 0x4cc310; 0x2b0 */
    int32_t (*c_basedir)(cini *f, const char *k, char *o, int32_t n, int32_t e);   /* 0x40a41d → 0x4c8ca0; 0x2c0 */
    int32_t (*c_here)(cini *f, const char *k, int32_t *o);   /* 0x40a434 → 0x4c8f10; 0x2b8 */
    ms_string *(*c_set_str[8])(cini *f, const char *k, const char *v, int32_t e);   /* 0x40a467 0x40a477 0x40a487 0x40a4a8
                                           * 0x40a4b5 (EN) / 0x40a4c5 0x40a4d5 … (JP) → 0x4cb2f0; 0x2bc (one per comment line) */
    ms_string *(*c_set_here)(cini *f, const char *k, int32_t v, int32_t radix);   /* 0x40a498 / 0x40a4e6 → 0x4cb480; 0x2bc */
    int32_t (*c_save)(cini *f);                           /* 0x40a50f → 0x4c98e0; 0x2b0 */
    BOOL (WINAPI *cwd)(LPCSTR p);                         /* 0x40a521 → [0x52b214] SetCurrentDirectoryA; 0x2b4 */
    void (*c_free)(cini *f);                              /* 0x40a536 → 0x40a2a0; 0x2b0 */
    int32_t (*save_path)(char *o, uint8_t here);          /* 0x40a54b → 0x4c72b0; 0x2b8 */
    cini *(*y_init)(cini *f, const char *p);              /* 0x40a58e → 0x4cbfe0 (ys6_win.ini); 0x2b4 */
    int32_t (*y_load)(cini *f);                           /* 0x40a5a2 → 0x4cc310; 0x2b0 */
    int32_t (*y_ver)(cini *f, const char *k, int32_t *o); /* 0x40a5b9 → 0x4c8f10 (IniVersion); 0x2b8 */
    int32_t (*y_engine)(cini *f);                         /* 0x40a5cd → 0x4068e0 (engine_ini); 0x2b4 */
    HWND (WINAPI *find)(LPCSTR c, LPCSTR w);              /* 0x40a5db → [0x52b304] FindWindowA; 0x2b8 */
    BOOL (WINAPI *iconic)(HWND h);                        /* 0x40a5e8 → [0x52b2e4] IsIconic; 0x2b4 */
    BOOL (WINAPI *show)(HWND h, int c);                   /* 0x40a5f5 → [0x52b338] ShowWindow (SW_RESTORE); 0x2b8 */
    void (*y_free_other)(cini *f);                        /* 0x40a60a → 0x40a2a0 (another instance runs); 0x2b0 */
    gi_section *(*y_kernel)(cini *f, const char *s);     /* 0x40a623 → 0x4cc2f0; 0x2b4 */
    int32_t (*y_nomutex)(cini *f, const char *k, uint8_t *o);   /* 0x40a636 → 0x4c91d0 (Don'tUseMutex); 0x2b8 */
    HANDLE (WINAPI *mutex_new)(LPSECURITY_ATTRIBUTES a, BOOL o, LPCSTR n);   /* 0x40a649 → [0x52b218] CreateMutexA; 0x2bc */
    DWORD (WINAPI *last_error)(void);                     /* 0x40a658 → [0x52b234] GetLastError; 0x2b0 */
    int32_t (*cmdline)(void);                             /* 0x40a665 → 0x406270 (gboot.c cmdline_parse); 0x2b0 */
    int32_t (*pools)(void);                               /* 0x40a674 → 0x4347d0 (gobj.c pools_build); 0x2b0 */
    void (*ime_off)(void);                                /* 0x40a683 → 0x406840 (gboot.c ime_disable); 0x2b0 */
    uint8_t (*cloud_has)(void *o, uint32_t slot, const char *n);    /* 0x40a69c … 0x40a736 → the clouds' [vt+0x34 / +0x10] has,
                                           * [vt+0x18 / +0xc] fetch (thiscall; 0x2b8) */
    void (*cloud_get)(void *o, uint32_t slot, const char *n);
    int32_t (*window)(cini *f);                           /* 0x40a73d → 0x408f40 (app_window); 0x2b4 */
    int32_t (*engine)(void *f, char *err);                /* 0x40a759 → 0x406960 (gengine.c engine_config); 0x2b8 */
    void (*aspect)(void);                                 /* 0x40a767 → 0x4d6ff0 (gboot.c rd_aspect); 0x2b0 */
    int32_t (*clear)(uint32_t fl, uint32_t c, uint32_t s);   /* 0x40a774 → 0x4d7bc0 (rscene.c rs_clear); 0x2bc */
    void (*scene_on)(void);                               /* 0x40a791 → 0x4456f0 (gboot.c scene_flag_set); 0x2b0 */
    int32_t (*game_cfg)(void *f);                         /* 0x40a7a5 → 0x407c70 (gboot.c game_config); 0x2b4 */
    void (*ime_on)(HWND h, uint8_t r);                    /* 0x40a7b5 → 0x4067b0 (gboot.c ime_attach); 0x2b8 */
    void (*tables)(void);                                 /* 0x40a7bd → 0x445db0 (gtables.c game_tables_init; its two pushed
                                           * arguments unread); 0x2b0 */
    void (*cursor)(rcursor *o, HWND h);                   /* 0x40a7ce → 0x434e80 (gboot.c cursor_scale); 0x2b4 */
    void (*flash)(rflash *f);                             /* 0x40a7d8 → 0x442810 (gfade.c flash_layout); 0x2b0 */
    void (*y_free)(cini *f);                              /* 0x40a7ec → 0x40a2a0; 0x2b0 */
    /* 0x40aa50 (SEH, sub esp 218h, cookie) */
    void (*startup)(uint32_t n);                          /* 0x40aa9c → 0x4cfcf0 (system.c system_startup) */
    HANDLE (WINAPI *process)(void);                       /* [0x52b230] GetCurrentProcess */
    BOOL (WINAPI *ws_set)(HANDLE p, SIZE_T mn, SIZE_T mx);   /* [0x52b21c] SetProcessWorkingSetSize */
    int32_t (*init)(char *err);                           /* → 0x40a320 (app_init) */
    int32_t (*post_init)(void);                           /* → 0x40ad10 (gdevice.c gd_post_init; EAX unread) */
    DWORD (WINAPI *sleep)(DWORD ms, BOOL a);              /* [0x52b20c] SleepEx (500, TRUE) */
    void (*pump)(void);                                   /* → 0x40b0a0 (app_pump) */
    void (*shutdown)(void);                               /* → 0x40a820 (gquit.c gq_shutdown: the ini written back, the teardown) */
    int32_t (*sstp_send)(const char *t);                  /* → 0x4ba4f0 (gsstp.c sstp_send: SSTP's report) */
    uint8_t (*report)(const char *t);                     /* → 0x407310 (gsstp.c crash_report: the crash reporter) */
    int (WINAPI *msgbox)(HWND h, LPCSTR t, LPCSTR c, UINT f);   /* [0x52b308] MessageBoxA */
    /* 0x40abe0 WinMain (stdcall; SEH, 5 pushes) */
    char *(*locale)(int cat, const char *l);              /* 0x40ac10 → 0x4fa27d setlocale (LC_ALL, "jpn"); depth 0x2c */
    BOOL (WINAPI *debugger)(void);                        /* 0x40ac18 → [0x52b26c] IsDebuggerPresent; 0x24 */
    int32_t (*main_dbg)(HINSTANCE h);                     /* 0x40ac26 → 0x40aa50 (a debugger: no translator); 0x28 */
    void *(*se_translator)(void *fn);                     /* 0x40ac47 → 0x4f90ae _set_se_translator (C++); 0x28 */
    void *se_fn;                                          /* .text 0x4074a0 the translator (SEH → C++ + the crash report) */
    /* 0x40abd0 (stdcall, retn 10h: WinMain's __try body) */
    int32_t (*main_try)(HINSTANCE h);                     /* 0x40abd5 → 0x40aa50; depth 8 */
} gapp_init_calls;
extern gapp_init_calls g_gapp_init_calls;

int32_t app_init(char *err);              /* FUN_0040a320 (cdecl: err [512] the failure's text) */
int32_t app_main(HINSTANCE hinst);        /* FUN_0040aa50 (cdecl; 0) */
int32_t app_main_try(HINSTANCE h, HINSTANCE prev, LPSTR cmd, int show);   /* FUN_0040abd0 (stdcall: 0x40aa50(h)) */
int WINAPI app_winmain(HINSTANCE h, HINSTANCE prev, LPSTR cmd, int show);   /* FUN_0040abe0 (WinMain) */
void d3d_begin(void);                     /* FUN_004078d0: BeginScene on 0x5da320 */
void d3d_end(void);                       /* FUN_004078f0: EndScene */
void d3d_present(void);                   /* FUN_00407910: Present(NULL, NULL, 0x5da328 the renderer's window, NULL) */
