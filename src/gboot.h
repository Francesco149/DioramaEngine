/* gboot.h — the boot path's remaining pieces: app_init 0x40a320's callees (the command line, the IME, the save directory
 * tree, the current directory, the backbuffer's aspect ratios, the [game] / [input] / [audio] / [renderer] game config, the
 * cursor's scale, the new-scene flag) and the engine start-up 0x4cff00's (the window origin, the DirectInput devices, the
 * key config and stick dead zone, the resource cache, the frame quantum, the renderer's layers / quads / triangle lists, the
 * camera defaults, the glyph cache), plus the working-set trim 0x4cfc60.
 * Retail globals behind g_gboot (and the existing g_rd / g_view / g_scene / g_rquads / g_drawlayers / g_rglyphs / g_rc /
 * g_rinput / g_pacer / g_gframe blocks); every OS / COM / CRT / unported call through g_gboot_calls, one field per retail
 * call site (rhost: retail call gates). Depths: the call instruction's ESP below the function's entry ESP (spdelta.py). */
#pragma once
#include <stdint.h>
#include <windows.h>
#include <d3d9.h>
#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif
#include <dinput.h>
#include "rcursor.h"
#include "gcache.h"
#include "rflush.h"

typedef struct gb_incfg {                 /* 0x4cff00's a1[6]: the input config (0x406960 fills it from ys6_win.ini [input]) */
    uint32_t devices;                     /* +0x00 0x4d0670's flags (low byte): 1 keyboard, 2 mouse, 4 pad, 0x10 / 0x20 the
                                           * keyboard / mouse exclusive */
    int32_t bind[34];                     /* +0x04 the key config (rinput.h bind) */
    uint32_t dtap_max;                    /* +0x8C the double tap's polls (rinput.h dtap_max) */
    float dead_zone;                      /* +0x90 the stick's dead zone (0x4d3b30: clamped to 0.2..1) */
    float unk_94;                         /* +0x94 → 0x5db21c */
    float unk_98;                         /* +0x98 → 0x5db124 = ftol(2v · 65536) */
    uint8_t mouse_fixed;                  /* +0x9C (rinput.h mouse_fixed) */
    uint8_t digital;                      /* +0x9D (rinput.h digital) */
    uint8_t unk_9e[2];
} gb_incfg;

typedef struct gb_names {                 /* retail .data 0x5676b4 (gscr_wnd.h name_full / name_first / name_last / name_x4) */
    char full[0x20];                      /* 0x5676b4 "Adol Christin" (0x407c70 copies up to 38 bytes in: over first) */
    char first[0x0c];                     /* 0x5676d4 "Adol" */
    char last[0x14];                      /* 0x5676e0 "Christin" */
    char sep[4];                          /* 0x5676f4 " " AlternateNameSeparator */
} gb_names;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(gb_incfg, dtap_max) == 0x8c && __builtin_offsetof(gb_incfg, mouse_fixed) == 0x9c, "gb_incfg");
_Static_assert(__builtin_offsetof(gb_names, first) == 0x20 && __builtin_offsetof(gb_names, last) == 0x2c &&
               __builtin_offsetof(gb_names, sep) == 0x40, "gb_names");
#endif

typedef struct gboot_refs {               /* retail addresses in the comments */
    /* the CRT's startup globals */
    const int32_t *argc;                  /* 0x5e6d04 __argc */
    char **const *argv;                   /* 0x5e6d08 __argv */
    char *const *pgmptr;                  /* 0x5e6d20 _pgmptr (the exe's path) */
    const uint32_t *os_index;             /* 0x5dac1c (system.h g_os_index) */
    HIMC *himc;                           /* 0x56eec8 the window's input context (0x4067b0) */
    /* 0x407c70's config bytes */
    uint8_t *blood;                       /* 0x5676b3 [game] BloodyEffectLevel (.data 2; gdamage.h blood) */
    uint8_t *save_slot;                   /* 0x577d03 SaveFileNo (gmlist.h save_slot) */
    uint8_t *title_row;                   /* 0x578c11 TitleCursorIndex (gwnddemo.h main_row) */
    uint8_t *title_diff;                  /* 0x578c0f TitleGameDifficulty (gwnddemo.h difficulty, gsave.h diff_pick) */
    uint8_t *title_ta;                    /* 0x578c12 TitleTimeAttackIndex (gsave.h ta_stage, gscr_sys.h ta_unset) */
    uint8_t *first_play;                  /* 0x578c0d GameFirstPlay (gscr_sys.h cleared) */
    uint8_t *clear_flag;                  /* 0x578c0e GameClearFlag (gscr_sys.h clear_rank; > 3 → 0; the achievements raise it) */
    uint8_t *old_wing;                    /* 0x578c0c OldAlmaWing (gscript_vm.h scene_on) */
    gb_names *names;                      /* 0x5676b4 PlayerName split into the full / first / last names, the separator */
    char *dict;                           /* 0x5a08a0 [260] TextFilter_Dictionary (gtables.h dict) */
    char *delim;                          /* 0x5677e4 [8] TextFilter_Delimiter (gtables.h delim; .data " \t") */
    uint8_t *ff;                          /* 0x5676a8 [input] ForceFeedback (.data 1) */
    uint8_t *gamepad;                     /* 0x5676a9 GamePad (.data 1) */
    uint8_t *pad_analog;                  /* 0x5676b2 PadAnalog (cleared before the read) */
    uint8_t *pad_on;                      /* 0x569dc0 ← GamePad (rinput.h pad_on, gdamage.h) */
    uint8_t *ff_on;                       /* 0x569dc1 ← ForceFeedback (gdamage.h fx_on) */
    uint8_t *play_bgm;                    /* 0x5676aa [audio] PlayBgm (gload.h music_on) */
    uint8_t *play_effect;                 /* 0x5676ab PlayEffect (gtables.h / gsound.h play_effect) */
    uint8_t *reverb;                      /* 0x5676ac Reverb (gsound.h reverb) */
    uint8_t *dp3bump;                     /* 0x5676ad [renderer] DP3Bump (rstate.h; cleared without g_rd cfg.dp3 0x5da39d) */
    uint8_t *show_fps;                    /* 0x5676ae ShowFPS (gupdate.h hud_extra) */
    uint8_t *lowreso_shadow;              /* 0x5676af LowResoShadow (gres.h) */
    uint8_t *render_shadow;               /* 0x5676b0 RenderShadow (gres.h; .data 1) */
    const char *const *ach_nightmare;     /* .data 0x55779c → "CLEAR_NIGHTMARE" (0x52c1d4) */
    const char *const *ach_napishtim;     /* .data 0x557788 → "BOSS_NAPISHTIM" (0x52c218) */
    const char *const *ach_catastrophe;   /* .data 0x5577a0 → "CLEAR_CATASTROPHE" (0x52c1c0) */
    /* 0x4cff00 / 0x4cf230: the engine's window */
    HWND *eng_hwnd;                       /* 0x5daba4 (0x4cff00: a1[1]) */
    uint8_t *eng_windowed;                /* 0x5daba0 (0x4cff00: a1[2] != 0) */
    int32_t *win_pos;                     /* 0x569b90 [2] the window's position (0x4cff00: a1[3], a1[4] when not windowed) */
    int32_t *half_h;                      /* 0x5dabb4 half the backbuffer's height (rinput.h half_w's neighbour) */
    /* 0x4d3e60 */
    HWND *in_hwnd;                        /* 0x5db134 */
    int32_t *unk_5db124;                  /* 0x5db124 ftol(2 · cfg +0x98 · 65536) */
    float *unk_5db21c;                    /* 0x5db21c cfg +0x94 */
    /* DirectInput (0x4d0670..0x4d0500) */
    IDirectInput8A **di;                  /* 0x5dae1c */
    const GUID *iid_di8;                  /* .rdata 0x547fb8 IID_IDirectInput8A */
    const GUID *guid_mouse;               /* .rdata 0x548118 GUID_SysMouse */
    const GUID *guid_kbd;                 /* .rdata 0x548128 GUID_SysKeyboard */
    const DIDATAFORMAT *df_mouse;         /* .rdata 0x548824 c_dfDIMouse */
    const DIDATAFORMAT *df_kbd;           /* .rdata 0x548a2c c_dfDIKeyboard */
    const DIDATAFORMAT *df_joy;           /* .rdata 0x548c34 c_dfDIJoystick */
    const uint32_t *pad_enum_flags;       /* .rdata 0x537f90 [1] EnumDevices' flags by pass (1: DIEDFL_ATTACHEDONLY) */
    int32_t *pad_found;                   /* 0x5dadd8 the pads created by the enumeration (0x4d0420) */
    int32_t *pad_want;                    /* 0x5daddc the pad to stop at (at least 1; then at most pad_found) */
    HWND *pad_hwnd;                       /* 0x5dade4 */
    DIDEVCAPS *pad_caps;                  /* 0x5dade8 (dwSize 44, GetCapabilities) */
    uint32_t *pad_ff_axes;                /* 0x5dade0 the force-feedback actuator axes (0x4d0490 counts; at most 2) */
    uint8_t *pad_first;                   /* 0x5dae20 the first enumeration pass found it (then 0x4edbe0 + Acquire) */
    BOOL (CALLBACK *pad_enum_cb)(LPCDIDEVICEINSTANCEA d, LPVOID ref);         /* .text 0x4d0420 (port: pad_enum_dev) */
    BOOL (CALLBACK *pad_axis_cb)(LPCDIDEVICEOBJECTINSTANCEA o, LPVOID ref);   /* .text 0x4d0490 (port: pad_enum_axis) */
    /* 0x4da100 */
    D3DVIEWPORT9 *overlay_vp;             /* 0x569e68 (rscene.h g_rs_overlay_vp, const there): Width / Height = the backbuffer */
    D3DVIEWPORT9 *half_vp;                /* 0x569e80 (.data 0, 0, 256, 256, 0, 1): Width / Height = half the backbuffer */
} gboot_refs;
extern gboot_refs g_gboot;

typedef struct gboot_calls {              /* one per retail call site (rhost: retail call gates) */
    /* 0x406270 (depths below the and-aligned base: spdelta's note) */
    int32_t (*net_state)(const char *arg);   /* 0x4062dc → 0x406210 (cdecl: Steam's connection state from "-R<arg>"; EAX 0;
                                           * depth 0x544) */
    /* 0x406840 */
    BOOL (WINAPI *ver_ime_off)(OSVERSIONINFOA *vi);   /* 0x406860 → [0x52b2a0] GetVersionExA (depth 0x9c) */
    BOOL (WINAPI *ime_disable)(DWORD tid);   /* 0x406876 → 0x4f5dfa → [0x52b074] ImmDisableIME (0; depth 0x9c) */
    /* 0x4067b0 */
    BOOL (WINAPI *ver_ime_ctx)(OSVERSIONINFOA *vi);   /* 0x4067d9 → [0x52b2a0] GetVersionExA (depth 0xa0) */
    HIMC (WINAPI *ime_restore)(HWND w, HIMC c);   /* 0x406802 → 0x4f5df4 → [0x52b070] ImmAssociateContext (hwnd, himc;
                                           * depth 0xa4) */
    HIMC (WINAPI *ime_detach)(HWND w, HIMC c);    /* 0x406820 → 0x4f5df4 → [0x52b070] ImmAssociateContext (hwnd, NULL;
                                           * depth 0xa4) */
    /* 0x407c70: the ini object is retail's CIniFile (ginifile.h) under rhost, the port's ini (ini.h) in its own build — so
     * the getters go through here, one field per callee (thiscall ECX the ini; rhost: rh_ginifile.inc's call-order table). Sites: select 0x407c8c (depth 0x58), 0x40807d
     * (0x5c), 0x4080d2 (0x60), 0x408111 (0x64); get_byte 0x407c9d..0x407d08 (0x60), 0x407db3 (0x60), 0x40808e..0x4080b0
     * (0x64), 0x4080e3..0x408105 (0x68), 0x408122..0x408155 (0x6c); get_str 0x407ddf, 0x407e5f, 0x408055, 0x40806a (0x68) */
    void (*ini_select)(void *ini, const char *section);                     /* → 0x4cc2f0 (retn 4) */
    int32_t (*ini_get_byte)(void *ini, const char *key, uint8_t *out);     /* → 0x4c91d0 (retn 8) */
    int32_t (*ini_get_str)(void *ini, const char *key, char *out, int32_t n, int32_t escapes);   /* → 0x4c8ca0 (retn 0x10) */
    void (*ach_nightmare)(const char *name, uint8_t *got);   /* 0x407d29 → 0x4bfc80 (cdecl: Steam / Galaxy achievement
                                           * unlocked; AL unread; depth 0x60) */
    void (*ach_napishtim)(const char *name, uint8_t *got);   /* 0x407d58 → 0x4bfc80 (depth 0x60) */
    void (*ach_catastrophe)(const char *name, uint8_t *got); /* 0x407d88 → 0x4bfc80 (depth 0x60) */
    unsigned char *(*name_space)(const unsigned char *s, unsigned c);   /* 0x407f1b → 0x4f7123 _mbschr (Str, ' '; depth 0x6c) */
    unsigned char *(*name_sep)(const unsigned char *s, unsigned c);     /* 0x407f2f → 0x4f7123 _mbschr (Str, sep; depth 0x60) */
    unsigned char *(*name_sep_last)(const unsigned char *s, unsigned c);   /* 0x407f49 → 0x4f71f6 _mbsrchr (from the cut, sep;
                                           * depth 0x64) */
    unsigned char *(*name_sep_next)(const unsigned char *s, unsigned c);   /* 0x407f6d → 0x4f7123 _mbschr (depth 0x64) */
    /* 0x434e80 */
    BOOL (WINAPI *cursor_client)(HWND w, RECT *r);   /* 0x434e90 → [0x52b354] GetClientRect (depth 0x1c) */
    /* 0x4c76e0 */
    unsigned char *(*exe_dir_cut)(const unsigned char *s, unsigned c);   /* 0x4c7710 → 0x4f71f6 _mbsrchr (path, '\\';
                                           * depth 0x110) */
    BOOL (WINAPI *exe_dir_set)(const char *path);   /* 0x4c7723 → [0x52b214] SetCurrentDirectoryA (depth 0x10c) */
    /* 0x4d8c40 */
    unsigned char *(*dirs_first)(const unsigned char *s, unsigned c);   /* 0x4d8c91 → 0x4f7123 _mbschr ('\\'; depth 0x11c) */
    unsigned char *(*dirs_next)(const unsigned char *s, unsigned c);    /* 0x4d8cb2 → 0x4f7123 _mbschr ('\\'; depth 0x120) */
    BOOL (WINAPI *dirs_create)(const char *path, SECURITY_ATTRIBUTES *sa);   /* 0x4d8cca → [0x52b0b0] CreateDirectoryA (via
                                           * ebx; depth 0x120) */
    /* 0x4c5850 */
    int32_t (*view_vp)(void);             /* 0x4c5dc0 → 0x4c5140 (tail jmp: the viewport matrix m840 from vp; EAX vp.Y;
                                           * depth 0 — the caller's return address on top) */
    /* 0x4da100 */
    void (*scr_scale)(void);              /* 0x4da146 → 0x4d9210 (the screen scales g_rscreen 0x569fd8, 0x5e2898, the
                                           * power-of-two sizes rscene unk_3c0 / unk_3c4; depth 0x48) */
    int32_t (*scr_vp)(void);              /* 0x4da191 → 0x4c5140 (depth 0x48) */
    void (*tri_alloc)(rtrilist *l, uint32_t n);   /* 0x4da46d → 0x4f12e0 (thiscall ECX the list, retn 4: its vertex block for
                                           * n triangles; depth 0x4c) */
    /* 0x4dcc20 → 0x4dcb10 (inlined `eh vector constructor iterator` 0x4fb1ed, site 0x4dcc75 depth 0x30) */
    void *(*rc_aux_new)(uint32_t n);      /* 0x4dcb36 → 0x4f87fa operator new (4; depth 0x1c in 0x4dcb10) */
    /* 0x4dc8d0 */
    void (*rc_too_long)(void);            /* 0x4dc908 → 0x4dc530 (no return: std::length_error; depth 0x2c) */
    void (*rc_delete)(void *p);           /* 0x4dc99d → 0x4f5f4d operator delete (the old block; depth 0x30) */
    /* 0x4d3e60 */
    int (WINAPI *swap_buttons)(int idx);  /* 0x4d3e99 → [0x52b2e0] GetSystemMetrics (SM_SWAPBUTTON; depth 0x10) */
    /* 0x4d0670 */
    HRESULT (WINAPI *di_create)(HINSTANCE h, DWORD ver, REFIID iid, void **out, IUnknown *outer);   /* 0x4d0686 → 0x522282 →
                                           * [0x52b028] DirectInput8Create (hinst, 0x800, iid, 0x5dae1c, NULL; depth 0x14) */
    /* 0x4d0500 (the pad) */
    HRESULT (*pad_enum)(IDirectInput8A *di, DWORD cls, LPDIENUMDEVICESCALLBACKA cb, void *ref, DWORD flags);   /* 0x4d054b →
                                           * IDirectInput8A::EnumDevices +0x10 (4 DI8DEVCLASS_GAMECTRL, 0x4d0420, 0, flags;
                                           * depth 0x34) */
    HRESULT (*pad_format)(IDirectInputDevice8A *d, const DIDATAFORMAT *f);   /* 0x4d0592 → SetDataFormat +0x2c (depth 0x28) */
    HRESULT (*pad_coop)(IDirectInputDevice8A *d, HWND w, DWORD fl);   /* 0x4d05a6 → SetCooperativeLevel +0x34 (5; depth 0x2c) */
    HRESULT (*pad_caps)(IDirectInputDevice8A *d, DIDEVCAPS *c);       /* 0x4d05c6 → GetCapabilities +0xc (0x5dade8; depth 0x28) */
    HRESULT (*pad_prop)(IDirectInputDevice8A *d, REFGUID p, const DIPROPHEADER *h);   /* 0x4d060c → SetProperty +0x18
                                           * (9 DIPROP_AUTOCENTER, off; depth 0x2c) */
    HRESULT (*pad_objs)(IDirectInputDevice8A *d, LPDIENUMDEVICEOBJECTSCALLBACKA cb, void *ref, DWORD fl);   /* 0x4d062b →
                                           * EnumObjects +0x10 (0x4d0490, 0x5dade0, 3 DIDFT_AXIS; depth 0x30) */
    int32_t (*pad_ff)(void);              /* 0x4d0647 → 0x4edbe0 (the force-feedback effects; HRESULT; depth 0x20) */
    HRESULT (*pad_acquire)(IDirectInputDevice8A *d);   /* 0x4d065b → Acquire +0x1c (depth 0x24) */
    /* 0x4d0420 / 0x4d0490 (the enumeration callbacks, stdcall retn 8) */
    HRESULT (*pad_create)(IDirectInput8A *di, REFGUID g, IDirectInputDevice8A **out, IUnknown *outer);   /* 0x4d043a →
                                           * IDirectInput8A::CreateDevice +0xc (guidInstance, 0x5dae24, NULL; depth 0x10) */
    HRESULT (*pad_range)(IDirectInputDevice8A *d, REFGUID p, const DIPROPHEADER *h);   /* 0x4d04e7 → SetProperty +0x18
                                           * (4 DIPROP_RANGE, −1024..1024 by id; depth 0x24) */
    /* 0x4d02f0 (the mouse) */
    HRESULT (*mouse_create)(IDirectInput8A *di, REFGUID g, IDirectInputDevice8A **out, IUnknown *outer);   /* 0x4d030a →
                                           * CreateDevice +0xc (GUID_SysMouse, 0x5dae18, NULL; depth 0x24) */
    HRESULT (*mouse_coop)(IDirectInputDevice8A *d, HWND w, DWORD fl);   /* 0x4d0331 → SetCooperativeLevel +0x34 (depth 0x20) */
    HRESULT (*mouse_format)(IDirectInputDevice8A *d, const DIDATAFORMAT *f);   /* 0x4d0347 → SetDataFormat +0x2c (depth 0x1c) */
    HRESULT (*mouse_prop)(IDirectInputDevice8A *d, REFGUID p, const DIPROPHEADER *h);   /* 0x4d0388 → SetProperty +0x18
                                           * (2 DIPROP_AXISMODE, 1 DIPROPAXISMODE_ABS; depth 0x24) */
    HRESULT (*mouse_acquire)(IDirectInputDevice8A *d);   /* 0x4d03a2 → Acquire +0x1c (depth 0x1c) */
    /* 0x4d03b0 (the keyboard) */
    HRESULT (*kbd_create)(IDirectInput8A *di, REFGUID g, IDirectInputDevice8A **out, IUnknown *outer);   /* 0x4d03c7 →
                                           * CreateDevice +0xc (GUID_SysKeyboard, 0x5dae14, NULL; depth 0x10) */
    HRESULT (*kbd_format)(IDirectInputDevice8A *d, const DIDATAFORMAT *f);   /* 0x4d03e3 → SetDataFormat +0x2c (depth 0x8) */
    HRESULT (*kbd_coop)(IDirectInputDevice8A *d, HWND w, DWORD fl);   /* 0x4d0406 → SetCooperativeLevel +0x34 (depth 0xc) */
    HRESULT (*kbd_acquire)(IDirectInputDevice8A *d);   /* 0x4d0417 → Acquire +0x1c (depth 0x4) */
    /* 0x4cf230 */
    BOOL (WINAPI *origin)(HWND w, POINT *p);   /* 0x4cf27b → [0x52b35c] ClientToScreen (hwnd, 0x5daba8; depth 0xc) */
    /* 0x4cfc60 */
    void (WINAPI *mem_status)(MEMORYSTATUS *ms);   /* 0x4cfc8d → [0x52b0d0] GlobalMemoryStatus (depth 0x24) */
    HANDLE (WINAPI *mem_heap)(void);      /* 0x4cfcad → [0x52b0cc] GetProcessHeap (depth 0x24: HeapCompact's 0 pushed) */
    SIZE_T (WINAPI *mem_compact)(HANDLE h, DWORD fl);   /* 0x4cfcb4 → [0x52b0c8] HeapCompact (heap, 0; depth 0x24) */
    void (*mem_touch)(uint32_t pages);    /* 0x4cfcd6 → 0x4cfc20 (cdecl: a heap of pages · 4 KiB created, filled, destroyed;
                                           * depth 0x24) */
} gboot_calls;
extern gboot_calls g_gboot_calls;

/* app_init 0x40a320's */
int32_t cmdline_parse(void);              /* FUN_00406270 (EAX 0; a bad switch throws "Wha? -> <argv[1]>") */

typedef struct gb_net {                   /* 0x406210's refs / callees */
    const uint8_t *steam_on, *steam_off;  /* 0x56eeac / 0x56eeae (gmisc.h) */
    const void *steam_key;                /* .data 0x557710 SteamInternal_ContextInit's context */
    long (*atol_)(const char *s);         /* 0x406227 → 0x4f6bda (atol) */
    void *(*steam_ctx)(const void *key);  /* 0x406239 / 0x406251 → [0x56ec48] SteamInternal_ContextInit (cdecl) */
    void (*conn_set)(void *iface, int32_t on);   /* 0x40624c / 0x406264 → [[ctx + 0x14] + 0x54] (thiscall: the interface,
                                           * 1 / 0) */
} gb_net;
extern gb_net g_gb_net;
int32_t net_state(const char *arg);       /* FUN_00406210 (cdecl; EAX 0 always) */
void ime_disable(void);                   /* FUN_00406840 (EAX GetVersionExA's / ImmDisableIME's, unread) */
void ime_attach(HWND hwnd, uint8_t restore);   /* FUN_004067b0 (cdecl; EAX unread by 0x40a320) */
int32_t game_config(void *ini);           /* FUN_00407c70 (cdecl; EAX the last ini_get_byte's, unread) */
void cursor_scale(rcursor *o, HWND hwnd); /* FUN_00434e80 (thiscall, retn 4; EAX junk, unread) */
void exe_dir_cwd(void);                   /* FUN_004c76e0 (EAX junk, unread) */
void rd_aspect(void);                     /* FUN_004d6ff0: g_rd cfg.aspect[4] from the backbuffer */
int32_t make_dirs(const char *path);      /* FUN_004d8c40 (cdecl): each directory along path (up to its last '\\') created */
void scene_flag_set(void);                /* FUN_004456f0: *g_gframe.flags = 1 */
/* the engine start-up 0x4cff00's */
void window_origin(HWND hwnd);            /* FUN_004cf230 (cdecl) */
void trilist_alloc(rtrilist *l, uint32_t n);   /* FUN_004f12e0 (thiscall, retn 4; EAX 0) */
HRESULT dinput_init(HINSTANCE hinst, HWND hwnd, uint32_t devices);   /* FUN_004d0670 (cdecl) */
int32_t pad_open(HWND hwnd);              /* FUN_004d0500 (cdecl; its second argument, 0, unread) */
struct gpad_fx;
void pad_fx_desc(struct gpad_fx *f, uint32_t kind);   /* FUN_004eda50 (thiscall, retn 4: a rumble record's DIEFFECT) */
int32_t pad_fx_create(void);              /* FUN_004edbe0 (cdecl: the six rumble effects on the pad; HRESULT) */
int32_t mouse_open(HWND hwnd, uint8_t exclusive);   /* FUN_004d02f0 (cdecl) */
int32_t kbd_open(HWND hwnd, uint8_t exclusive);     /* FUN_004d03b0 (cdecl) */
BOOL CALLBACK pad_enum_dev(LPCDIDEVICEINSTANCEA d, LPVOID ref);         /* FUN_004d0420 */
BOOL CALLBACK pad_enum_axis(LPCDIDEVICEOBJECTINSTANCEA o, LPVOID ref);  /* FUN_004d0490 */
int32_t input_config(const gb_incfg *cfg, uint8_t windowed, HWND hwnd);   /* FUN_004d3e60 (cdecl; windowed unread) */
void stick_deadzone(float zone);          /* FUN_004d3b30 (cdecl) */
int32_t rc_init(const uint32_t caps[2]);  /* FUN_004dcc20 (cdecl): the cache's two lists, reserved */
void rc_list_init(rc_list *l);            /* FUN_004dcb10 (thiscall: the vector's constructor) */
void rc_list_reserve(rc_list *l, uint32_t n);   /* FUN_004dc8d0 (thiscall, retn 4: reserve; EAX unread) */
void frame_quantum(uint8_t windowed);     /* FUN_004cfae0 (cdecl) */
void pacer_quantum(uint32_t hz, uint8_t on);    /* FUN_004dcec0 (cdecl): g_pacer quantum / unk_34 */
int32_t renderer_init(const uint32_t *layers);  /* FUN_004da100 (cdecl): 14 × {by_depth, cap}; E_OUTOFMEMORY */
int32_t view_defaults(void);              /* FUN_004c5850 (EAX 0x4c5140's) */
uint8_t rd_stretch_off(void);             /* FUN_004d6fd0 (AL): g_rd cfg.stretch_aspect == 0 */
int32_t glyph_init(int32_t w, int32_t h, int32_t n);   /* FUN_004ec970 (cdecl): the glyph cache (g_rglyphs) */
void mem_trim(void);                      /* FUN_004cfc60 (EAX junk, unread) */
void gboot_port_defaults(void);           /* the port's own build: argc / argv / _pgmptr as the CRT startup sets them */
