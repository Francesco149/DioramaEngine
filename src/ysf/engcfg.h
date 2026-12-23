/* ysf/engcfg.h — the engine's configuration (app/engine_cfg.cpp, app_main.cpp): the game's own ini keys read and written back, the start-up
 * failure's outlets, the platform's start, the app's init and shut-down. */
#pragma once
#include "win32.h"
#include "ginifile.h"
#include "gengine.h"
#include <imm.h>

typedef struct yecfg_refs {               /* what [game] .. [renderer] set (retail addresses) */
    uint8_t *blood, *save_slot, *title_row, *title_diff, *title_ta;   /* 0x57c7de, 0x593737, 0x5c1f7c, 0x5bdc97, 0x5c1f7d */
    uint8_t *first_play, *clear, *clear_nm, *clear_easy;              /* 0x5bdc93, 0x5bdc94, 0x5bdc95, 0x5bdc96 */
    int32_t *pika;                        /* 0x5c1f74 PikaLove: 0x1175f or nothing */
    char *name, *sep, *last, *first;      /* 0x57ef64, 0x57e634, 0x57e59c, 0x57d8bc */
    char *dict, *delim;                   /* 0x594778 [260], 0x57ef5c [8] */
    const int32_t *lang;                  /* 0x57e7ec 1: English */
    uint8_t *ff, *gamepad, *ff_on, *pad_on;   /* 0x57d4bc, 0x57d4bd, 0x57c7dd, 0x57c7dc */
    uint8_t *pad_analog, *dash, *atk_magic, *dash_ok;   /* 0x57d4cd .. 0x57d4d0 */
    uint8_t *bgm, *effect, *voice, *reverb, *bgm_pack;  /* 0x57d4be, 0x57d4bf, 0x57d4c0, 0x57d4c1, 0x57d4c4 */
    uint8_t *dp3bump, *show_fps, *lowreso, *shadow, *fire_blur;   /* 0x57d4c8 .. 0x57d4cb, 0x57d4d1 */
    const uint8_t *has_dp3;               /* 0x59617d (g_rd's) */
    const float *gamma;                   /* 0x596138 (g_rd's) */
    const int32_t *vol_bgm, *vol_effect, *vol_voice;    /* 0x57c7cc, 0x57c784, 0x57c7d0 */
    const int32_t *win_pos;               /* 0x57c7d4 [2] */
    const char *const *ach_1, *const *ach_2, *const *ach_3;   /* 0x58e320, 0x58e324, 0x58e328 the achievements that raise the clear flag */
    const char *const *ach_nm, *const *ach_easy1, *const *ach_easy2, *const *ach_pika;   /* 0x58e37c, 0x58e31c, 0x58e318, 0x58e380 */
    const uint8_t *sstp;                  /* 0x593274 an SSTP server's address (bootwin.h's block + 4) */
} yecfg_refs;
extern yecfg_refs g_yecfg;
typedef struct yecfg_calls {
    uint8_t (*ach_get)(const char *name, uint8_t *got);                            /* 0x502560 the platform's achievements */
    int32_t (*sstp_send)(const char *text);                                        /* 0x408685 -> 0x507190 */
    int (WINAPI *msgbox)(HWND h, LPCSTR t, LPCSTR c, UINT f);                      /* MessageBoxA */
} yecfg_calls;
extern yecfg_calls g_yecfg_calls;

typedef void yecfg_void_fn(void);
typedef void *yecfg_get_fn(void);
typedef struct yapp_refs {
    char *basedir;                        /* 0x593378 [260] common.ini's BaseDir */
    uint8_t *here;                        /* 0x593374 UserProfileHere */
    uint8_t *quitting;                    /* 0x593375 set after the pump */
    HANDLE *mutex;                        /* 0x593480 */
    HWND *hwnd;                           /* 0x593488 */
    void *const *steam_cloud, *const *galaxy_cloud;     /* 0x59533c, 0x595338 (NULL: none) */
    uint32_t *flags;                      /* 0x594754 the frame's */
    struct rcursor *cursor;               /* 0x5c2260 */
    struct rflash *flash;                 /* 0x5c3f28 */
    HIMC *himc;                           /* 0x6065c0 */
    const uint8_t *steam_on, *steam_off, *galaxy_on, *galaxy_in;   /* 0x5bdc90, 0x5bdc92, 0x5bdc91, 0x57cb11 */
    yecfg_void_fn *const *steam_quit, *const *galaxy_quit;         /* 0x592760, 0x592744 */
    yecfg_get_fn *const *galaxy;          /* 0x592740 */
} yapp_refs;
extern yapp_refs g_yapp;
typedef struct yapp_calls {
    uint8_t (*platform)(void);                                                       /* 0x407b00 -> 0x407770 the platform's start */
    void (*galaxy_clear)(void);                                                    /* 0x4084d8 -> 0x504870 its listeners */
    HRESULT (WINAPI *co_init)(LPVOID r);
    void (WINAPI *co_uninit)(void);
    DWORD (WINAPI *module)(HMODULE m, LPSTR p, DWORD n);
    BOOL (WINAPI *cwd)(LPCSTR p);
    HWND (WINAPI *find)(LPCSTR c, LPCSTR w);
    BOOL (WINAPI *iconic)(HWND h);
    BOOL (WINAPI *show)(HWND h, int c);
    HANDLE (WINAPI *mutex_new)(LPSECURITY_ATTRIBUTES a, BOOL o, LPCSTR n);
    DWORD (WINAPI *last_error)(void);
    BOOL (WINAPI *version)(LPOSVERSIONINFOA v);
    HIMC (WINAPI *ime_assoc)(HWND h, HIMC c);
    BOOL (WINAPI *is_window)(HWND h);
    int (WINAPI *cursor)(BOOL on);
    HMODULE (WINAPI *exe)(LPCSTR n);
    BOOL (WINAPI *unregister)(LPCSTR c, HINSTANCE h);
    BOOL (WINAPI *mutex_release)(HANDLE h);
    BOOL (WINAPI *close)(HANDLE h);
} yapp_calls;
extern yapp_calls g_yapp_calls;

typedef struct yengc_refs {
    const uint8_t *windowed;              /* 0x593376 */
    const ge_key *keys;                   /* .rdata 0x556998 [131] */
    const ge_assign *assign;              /* .rdata 0x556db0 [34] */
    const ge_binddef *bind_def;           /* .data 0x57c7e0 [34] */
    const uint32_t *rc_caps;              /* .rdata 0x55588c [2] */
    const char *base;                     /* .rdata 0x555894 "release\\" */
    int32_t *pad_want;                    /* 0x5b6760 */
} yengc_refs;
extern yengc_refs g_yengc;
typedef struct yengc_calls { DWORD (WINAPI *cwd)(DWORD n, LPSTR p); } yengc_calls;   /* GetCurrentDirectoryA */
extern yengc_calls g_yengc_calls;
int32_t yengine_config(cini *f, char *err, uint32_t esp);   /* YSF_00406ae0 (esp: at its entry) */
int32_t yapp_init(char *err, uint32_t esp);   /* YSF_00407ab0 (esp: at its entry) */
void yapp_shutdown(void);                 /* YSF_00408300 */
void ygame_config(cini *f);               /* YSF_00406180 */
void ycfg_save_game(cini *f);             /* YSF_00407fd0 */
void ycfg_save_kernel(cini *f);           /* YSF_00408290 */
void yreport_error(const char *text);     /* YSF_00408670 */
