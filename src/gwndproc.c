/* gwndproc.c — see gwndproc.h. */
#include "gwndproc.h"
#include "gshot.h"
#include "gaudpause.h"
#include "gboot.h"
#include "gdevice.h"
#include "rdevice.h"
#include <string.h>
#include "retail_data.h"

static uint8_t s_active, s_windowed, s_f1;
static uint32_t s_pump_flags, s_iter, s_reset, s_os, s_bb[2];
static int32_t s_wheel, s_lang, s_in_idx;
static uint8_t s_in_slots[2 * 52];
static HWND s_hwnd;
static IDirect3DDevice9 *s_dev;
RETAIL_STATIC(0x52cc74, const uint32_t, s_ws, [4]) = { 0xffffffffu, 0xffffffffu, 0x2000000u, 0x8000000u };   /* .rdata 0x52cc74 */
gwndproc_refs g_gwndproc = { &s_active, &s_windowed, &s_pump_flags, &s_wheel, &s_lang, "Exit game?",
                             "\x8f\x49\x97\xb9\x82\xb5\x82\xdc\x82\xb7\x82\xa9\x3f", "Ys VI: The Ark of Napishtim", &s_dev, &s_os, s_ws,
                             &s_iter, &s_hwnd, s_bb, &s_f1, &s_reset, &s_in_idx, s_in_slots };

#ifdef DE_GAME_YSF
#include "ysf/frame.h"
#define KEY_DOWN ykey_down                /* 0x408c70: the numpad and F1 as Ys VI's, F2 .. F5, F11, F12 */
gwndproc_calls g_gwndproc_calls;
#else
#define KEY_DOWN numpad_key
gwndproc_calls g_gwndproc_calls = { ShowWindow, PostQuitMessage, window_origin, BeginPaint, EndPaint, SetCursor, ShowCursor,
                                    DefWindowProcA, MessageBoxA, SetFocus, gshot_capture,
                                    app_pause, GetCurrentProcess, SetProcessWorkingSetSize, GetWindowLongA, GetDesktopWindow,
                                    GetWindowRect, SetWindowLongA, mem_trim, gd_reset, app_pause,
                                    ga_snd_pause,
                                    GetAsyncKeyState, GetKeyboardState, MapVirtualKeyA, keybd_event };

#endif
/* FUN_0040ae20 */
void reset_request(void) { *g_gwndproc.reset_req = 1; }

/* FUN_00407930 / YSF_0040a1e0: the current input slot's +0x24 / +0x2C / +0x30 dwords (0x5db24c / 0x5db254 / 0x5db258 − 0x5db228) cleared */
uint32_t input_cursor_clear(void)
{
    const uint32_t r = 13u * (uint32_t)*g_gwndproc.in_idx;
    uint8_t *s = g_gwndproc.in_slots + 4u * r;
    memset(s + 0x24, 0, 4);
    memset(s + 0x2c, 0, 4);
    memset(s + 0x30, 0, 4);
    return r * 4u;
}

/* FUN_004cfb70: the sound (0x4d4a60), the mouse buttons' swap (0x4d3c20), the gamma ramp (0x4d7c40) — paused (0) / resumed */
void app_pause(uint8_t on)
{
    g_gwndproc_calls.snd_pause(on);
    swap_btn_poll();
    rd_gamma(on);
}

/* FUN_00407690: a numpad digit (0x60..0x69) with NumLock on — Alt and NumLock tapped (down, down, up, up: keybd_event with
 * MapVirtualKeyA's scan codes); F1 with Shift held — the counter 0x5676ae stepped (wraps past 2); 0 */
int32_t numpad_key(int32_t vk)
{
    const gwndproc_calls *C = &g_gwndproc_calls;
    if ((uint32_t)(vk - 0x60) > 9u) {
        if (vk == VK_F1 && C->key_async(VK_SHIFT) < 0 && ++*g_gwndproc.numpad_f1 > 2u) *g_gwndproc.numpad_f1 = 0;
        return 0;
    }
    BYTE ks[256];
    C->key_state(ks);
    if (ks[VK_NUMLOCK] & 1) {
        C->key_event(VK_MENU, (BYTE)C->key_map(VK_MENU, 0), 0, 0);
        C->key_event(VK_NUMLOCK, (BYTE)C->key_map(VK_NUMLOCK, 0), 0, 0);
        C->key_event(VK_NUMLOCK, (BYTE)C->key_map(VK_NUMLOCK, 0), KEYEVENTF_KEYUP, 0);
        C->key_event(VK_MENU, (BYTE)C->key_map(VK_MENU, 0), KEYEVENTF_KEYUP, 0);
    }
    return 0;
}

/* FUN_00408720 / YSF_00408ab0: the state changed — deactivated: paused (0x4cfb70(0)); NT 6+ (index ≥ 0xB): the working set for it
 * (.rdata 0x52cc74). Always: the pump's count 0, the window's style (GetWindowLongA's read unused) — windowed: caption /
 * sysmenu / minimize (0x10CB0000), a popup (0x10000000) when the desktop fits in the backbuffer (unsigned); fullscreen:
 * 0x90080000. Re-activated: the memory trim, the device reset, the reset request, resumed. AL: the state */
uint8_t app_set_active(uint8_t on)
{
    const gwndproc_calls *C = &g_gwndproc_calls;
    const gwndproc_refs *R = &g_gwndproc;
    uint8_t back = 0;
    if (*R->active != on) {
        *R->active = on;
        if (on) back = 1;
        else C->pause_off(0);
        if (*R->os_index >= 0xB) C->ws_set(C->process(), R->ws[2 * (on & 1)], R->ws[2 * (on & 1) + 1]);
    }
    *R->iter = 0;
    C->style_get(*R->hwnd, GWL_STYLE);
    LONG style;
    if (*R->windowed) {
        style = 0x10CB0000;
        RECT r;
        C->rect(C->desktop(), &r);
        if ((uint32_t)r.right <= R->bb[0] && (uint32_t)r.bottom <= R->bb[1]) style = 0x10000000;
    } else {
        style = (LONG)0x90080000u;
    }
    C->style_set(*R->hwnd, GWL_STYLE, style);
    if (back) {
        C->mem_trim();
        C->dev_reset();
        reset_request();
        C->pause_on(1);
    }
    return *R->active;
}

/* FUN_00408820 / YSF_00409230: WM_DESTROY hide + quit; WM_MOVE the origin (0x4cf230); WM_PAINT validate; WM_ACTIVATEAPP 0x408720(w & 1);
 * WM_SETCURSOR active (windowed: in the client only) — no cursor, the device's hidden too, else default; WM_NCMOUSEMOVE the
 * cursor shown; WM_KEYDOWN (first press) 0x407690 / 0x408c70; WM_KEYUP Print Screen while active — the screenshot (0x430410) and the
 * reset request, else 0; WM_SYSKEYDOWN active (first press): Alt+Enter toggles windowed + the device reset + focus, then
 * default; WM_SYSCOMMAND: maximize → fullscreen + reset (0), close (inactive: asks; Cancel 0) / restore → the input slot's
 * cursor cleared + reset + default, screensave / monitor power / keymenu 1; WM_MOUSEWHEEL the delta; WM_POWERBROADCAST
 * TRUE for w 0 / 7, else FALSE; WM_DEVICECHANGE 0; WM_ENTERSIZEMOVE the reset request */
LRESULT CALLBACK wndproc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    const gwndproc_calls *C = &g_gwndproc_calls;
    const gwndproc_refs *R = &g_gwndproc;
    if (m <= WM_KEYUP) {
        switch (m) {
        case WM_KEYUP:
            if (w == VK_SNAPSHOT && *R->active) {
                C->shot(h);
                reset_request();
            }
            return 0;
        case WM_DESTROY: C->show(h, SW_HIDE); C->quit(0); return 0;
        case WM_MOVE: C->origin(h); return 0;
        case WM_PAINT: { PAINTSTRUCT ps; C->paint_begin(h, &ps); C->paint_end(h, &ps); return 0; }
        case WM_ACTIVATEAPP: app_set_active((uint8_t)(w & 1)); return 0;
        case WM_SETCURSOR:
            if (!*R->active || (*R->windowed && (uint16_t)l != HTCLIENT)) return C->def(h, m, w, l);
            C->cursor_set(NULL);
            IDirect3DDevice9_ShowCursor(*R->dev, FALSE);
            return 0;
        case WM_NCMOUSEMOVE: while (C->cursor_show(TRUE) < 0) {} return 0;
        case WM_KEYDOWN: if (l & 0x40000000) return 0; return KEY_DOWN((int32_t)w);
        default: return C->def(h, m, w, l);
        }
    }
    if (m > WM_POWERBROADCAST) {
        if (m == WM_DEVICECHANGE) return 0;
        if (m == WM_ENTERSIZEMOVE) { reset_request(); return 0; }
        return C->def(h, m, w, l);
    }
    if (m == WM_POWERBROADCAST) return w == 0 || w == 7;
    if (m == WM_SYSKEYDOWN) {
        if (*R->active) {
            if (l & 0x40000000) return 0;
            if (w == VK_RETURN) {
                *R->windowed ^= 1;
                *R->pump_flags |= 2;
                C->focus(h);
            }
        }
        return C->def(h, WM_SYSKEYDOWN, w, l);
    }
    if (m == WM_MOUSEWHEEL) { *R->wheel = (int16_t)HIWORD(w); return 0; }
    if (m != WM_SYSCOMMAND) return C->def(h, m, w, l);
    const uint32_t sc = (uint32_t)w & 0xfff0u;
    switch (sc) {
    case SC_MAXIMIZE: *R->pump_flags |= 2; *R->windowed = 0; return 0;
    case SC_CLOSE:
        if (!*R->active && C->msgbox(NULL, *R->lang == 1 ? R->exit_en : R->exit_jp, R->caption, MB_OKCANCEL) == IDCANCEL) return 0;
        /* fall through */
    case SC_RESTORE:
        input_cursor_clear();
        *R->pump_flags |= 2;
        return C->def(h, WM_SYSCOMMAND, w, l);
    case SC_KEYMENU: case SC_SCREENSAVE: case SC_MONITORPOWER: return 1;
    default: return C->def(h, WM_SYSCOMMAND, w, l);
    }
}
