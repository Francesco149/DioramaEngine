/* gwndproc.h — the "Falcom" window's procedure 0x408820 and what it reaches: the app activation 0x408720 (the sound / input /
 * gamma pause 0x4cfb70, the working set, the window style, on re-activation the memory trim 0x4cfc60, the device reset
 * 0x40ae30, the reset request 0x40ae20, the resume), the numpad NumLock fix 0x407690, the input slot's cursor clear 0x407930.
 * Retail globals behind g_gwndproc (tools/rhost binds them); every Win32 call one gwndproc_calls field per import (its
 * retail call sites in the comment), every unported / gated callee one field per site. */
#pragma once
#include <stdint.h>
#include <windows.h>
#include <d3d9.h>

typedef struct gwndproc_refs {            /* retail addresses in the comments */
    uint8_t *active;                      /* 0x557817 WM_ACTIVATEAPP (app.c g_app_active) */
    uint8_t *windowed;                    /* 0x56ed8e [renderer] Windowed */
    uint32_t *pump_flags;                 /* 0x56eea8 bit 1: the device reset wanted */
    int32_t *wheel;                       /* 0x5db220 the wheel's last delta (WM_MOUSEWHEEL: HIWORD, signed) */
    const int32_t *lang;                  /* 0x55783c 1: the English close prompt */
    const char *exit_en, *exit_jp, *caption;   /* .rdata 0x52cc94 "Exit game?", 0x52cc84 (SJIS), 0x52c958 the title */
    IDirect3DDevice9 *const *dev;         /* 0x5da320 */
    const uint32_t *os_index;             /* 0x5dac1c */
    const uint32_t *ws;                   /* .rdata 0x52cc74 [2][2] the working set (min, max): inactive (−1, −1),
                                           * active (0x2000000, 0x8000000) */
    uint32_t *iter;                       /* 0x56ee98 the pump's iteration count (gframe.h g_gpump.iter) */
    const HWND *hwnd;                     /* 0x56eea4 */
    const uint32_t *bb;                   /* 0x5da4e0 [2] the backbuffer's width, height (the renderer's config) */
    uint8_t *numpad_f1;                   /* 0x5676ae Shift+F1's counter (0..2) */
    uint32_t *reset_req;                  /* 0x5e651c 0x40ae20's flag */
    const int32_t *in_idx;                /* 0x5db224 the current input slot (13 dwords each, from 0x5db228) */
    uint8_t *in_slots;                    /* 0x5db228 */
} gwndproc_refs;
extern gwndproc_refs g_gwndproc;

typedef struct gwndproc_calls {
    /* 0x408820 (stdcall; sub esp 44h, cookie, 3 pushes) */
    BOOL (WINAPI *show)(HWND h, int c);                   /* 0x408994 [0x52b338] ShowWindow (WM_DESTROY) */
    void (WINAPI *quit)(int c);                           /* 0x40899c [0x52b334] PostQuitMessage */
    void (*origin)(HWND h);                               /* 0x408974 → 0x4cf230 (gboot.c window_origin) */
    HDC (WINAPI *paint_begin)(HWND h, LPPAINTSTRUCT p);   /* 0x40894c [0x52b340] BeginPaint */
    BOOL (WINAPI *paint_end)(HWND h, const PAINTSTRUCT *p);   /* 0x408958 [0x52b33c] EndPaint */
    HCURSOR (WINAPI *cursor_set)(HCURSOR c);              /* 0x4088fb [0x52b348] SetCursor (NULL) */
    int (WINAPI *cursor_show)(BOOL on);                   /* 0x4088c2 [0x52b34c] ShowCursor (TRUE, until ≥ 0) */
    LRESULT (WINAPI *def)(HWND h, UINT m, WPARAM w, LPARAM l);   /* 0x40892d 0x408afb 0x408b2c 0x408baf 0x408c16 [0x52b344]
                                           * DefWindowProcA */
    int (WINAPI *msgbox)(HWND h, LPCSTR t, LPCSTR c, UINT f);    /* 0x408a99 [0x52b308] MessageBoxA (OKCANCEL) */
    HWND (WINAPI *focus)(HWND h);                         /* 0x408ba1 [0x52b330] SetFocus */
    int32_t (*shot)(HWND h);                              /* 0x4089d0 → 0x430410 (unported: the PNG screenshot; depth 0x58) */
    /* 0x408720 (cdecl; sub esp 14h, 2 pushes) */
    void (*pause_off)(uint8_t on);                        /* 0x408742 → 0x4cfb70 (0) */
    HANDLE (WINAPI *process)(void);                       /* 0x408772 [0x52b230] GetCurrentProcess */
    BOOL (WINAPI *ws_set)(HANDLE p, SIZE_T mn, SIZE_T mx);   /* 0x408779 [0x52b21c] SetProcessWorkingSetSize */
    LONG (WINAPI *style_get)(HWND h, int i);              /* 0x408791 [0x52b32c] GetWindowLongA (GWL_STYLE; unread) */
    HWND (WINAPI *desktop)(void);                         /* 0x4087a5 [0x52b328] GetDesktopWindow */
    BOOL (WINAPI *rect)(HWND h, LPRECT r);                /* 0x4087b1 [0x52b324] GetWindowRect */
    LONG (WINAPI *style_set)(HWND h, int i, LONG v);      /* 0x4087e5 [0x52b320] SetWindowLongA (GWL_STYLE) */
    void (*mem_trim)(void);                               /* 0x4087f4 → 0x4cfc60 (gboot.c; depth 0x20) */
    void (*dev_reset)(void);                              /* 0x4087f9 → 0x40ae30 (gdevice.c gd_reset; depth 0x20) */
    void (*pause_on)(uint8_t on);                         /* 0x408805 → 0x4cfb70 (1; depth 0x24) */
    /* 0x4cfb70 (cdecl; no frame) */
    void (*snd_pause)(uint8_t on);                        /* 0x4cfb75 → 0x4d4a60 (unported: DirectSound / the streams;
                                                           * depth 8) */
    /* 0x407690 (cdecl; sub esp 104h, cookie) */
    SHORT (WINAPI *key_async)(int vk);                    /* 0x407745 [0x52b30c] GetAsyncKeyState (VK_SHIFT) */
    BOOL (WINAPI *key_state)(PBYTE k);                    /* 0x4076bb [0x52b318] GetKeyboardState */
    UINT (WINAPI *key_map)(UINT c, UINT t);               /* [0x52b314] MapVirtualKeyA ×4 */
    void (WINAPI *key_event)(BYTE vk, BYTE sc, DWORD f, ULONG_PTR x);   /* [0x52b310] keybd_event ×4 */
} gwndproc_calls;
extern gwndproc_calls g_gwndproc_calls;

LRESULT CALLBACK wndproc(HWND h, UINT m, WPARAM w, LPARAM l);   /* FUN_00408820 */
uint8_t app_set_active(uint8_t on);                             /* FUN_00408720 (cdecl; AL the state) */
void app_pause(uint8_t on);                                     /* FUN_004cfb70 (cdecl): 0 pause, 1 resume */
int32_t numpad_key(int32_t vk);                                 /* FUN_00407690 (cdecl; 0) */
void reset_request(void);                                       /* FUN_0040ae20 */
uint32_t input_cursor_clear(void);                              /* FUN_00407930 (EAX: the slot × 52) */
