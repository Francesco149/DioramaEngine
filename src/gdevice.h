/* gdevice.h — the device's post-init 0x40ad10 and reset 0x40ae30 (windowed ↔ fullscreen, a lost device) and their callees:
 * the renderer's fixed vertex / index buffers and special targets (made 0x4da4b0, released 0x4daa60), the cache's
 * default-pool textures (lost 0x4dbe30 / 0x4de5f0, restored 0x4dbd60 / 0x4ded60), the bosses' / GoXx sub 26's mirror targets
 * lost (0x430370 and the six 11-byte thunks) and re-made on a reset (0x46f650 / 0x472a40 / 0x475650 / 0x482090 / 0x4a4550;
 * GoBoss4's / GoBoss5's in gboss4.c / gboss5.c), the mode switch (0x4cfb10 → the device Reset 0x4d8560: the window's style,
 * position; the state shadow, the default mode, the shaders again), the screen scales 0x4d9210, the mouse's swapped
 * buttons 0x4d3c20, and the viewport matrix 0x4c5140 (gboot's view_vp / scr_vp gates).
 * Retail globals behind the existing blocks (g_rd, g_rs, g_vbufs / g_ibufs, g_scene, g_rspecial, g_rscreen /
 * g_rscreen_on, g_view, g_rc, g_gobj / g_gpools, g_gframe.yield, g_gboot win_pos / eng_hwnd / eng_windowed,
 * g_rinput.swap_btn) and g_gdevice; the OS calls and the mirror thunks' tail jumps through g_gdevice_calls, one per retail
 * call site (rhost: retail call gates). Depths: spdelta.py. */
#pragma once
#include <stdint.h>
#include <windows.h>
#include <d3d9.h>
#include "gcache.h"
#include "rcursor.h"

struct gxx_mirror;

typedef struct gdevice_refs {             /* retail addresses in the comments */
    const uint8_t *windowed;              /* 0x56ed8e (app.h g_windowed): 0x40ae30's argument to 0x4cfb10 */
    const HWND *hwnd;                     /* 0x56eea4 (app.h g_hwnd): the cursor's scale */
    rcursor *cursor;                      /* 0x578c18 the mouse cursor (0x434e80's ECX) */
    uint32_t *mirror_tex;                 /* 0x5e6190 the mirror's texture (the reset hooks: a made target's) */
} gdevice_refs;
extern gdevice_refs g_gdevice;

typedef struct gdevice_calls {            /* one per retail call site (rhost: retail call gates) */
    /* the mirror thunks' tail jumps (`add ecx, off; jmp 0x4b9cc0`: depth 0) — mirror_release (gres.h, ported) */
    void (*lost_boss1)(struct gxx_mirror *m);   /* 0x46f506 → 0x4b9cc0 (GoBoss1 +0x4A0) */
    void (*lost_boss2)(struct gxx_mirror *m);   /* 0x472a16 → 0x4b9cc0 (GoBoss2 +0x3A0) */
    void (*lost_boss3)(struct gxx_mirror *m);   /* 0x4754c6 → 0x4b9cc0 (GoBoss3 +0x3B0) */
    void (*lost_boss5)(struct gxx_mirror *m);   /* 0x47d946 → 0x4b9cc0 (GoBoss5 +0x3A0) */
    void (*lost_boss7)(struct gxx_mirror *m);   /* 0x481dd6 → 0x4b9cc0 (GoBoss7 = Galba-Roa +0x800: gboss7s.h mirror; pool GP_BOSS7, as tex_rehook) */
    void (*lost_xx)(struct gxx_mirror *m);      /* 0x4a20c6 → 0x4b9cc0 (GoXx sub 26 +0x160) */
    /* 0x4d8560 */
    HWND (WINAPI *desktop)(void);                         /* 0x4d8613 → [0x52b328] GetDesktopWindow (depth 0x10) */
    BOOL (WINAPI *desktop_rect)(HWND w, RECT *r);         /* 0x4d861a → [0x52b324] GetWindowRect (depth 0x10) */
    BOOL (WINAPI *adjust)(RECT *r, DWORD style, BOOL menu, DWORD ex);   /* 0x4d8647 → [0x52b378] AdjustWindowRectEx
                                           * (&rc, style, 0, 0; depth 0x1c) */
    LONG (WINAPI *style)(HWND w, int idx, LONG v);       /* 0x4d8675 → [0x52b320] SetWindowLongA (cfg.hwnd, GWL_STYLE;
                                           * depth 0x18) */
    BOOL (WINAPI *move)(HWND w, int x, int y, int cx, int cy, BOOL paint);   /* 0x4d86d2 → [0x52b398] MoveWindow (…, 1;
                                           * depth 0x24) */
    /* 0x4d3c20 */
    int (WINAPI *swap_buttons)(int idx);  /* 0x4d3c22 → [0x52b2e0] GetSystemMetrics (SM_SWAPBUTTON; depth 0x4) */
    /* the mirror re-hooks (0x430270's; thiscall on the boss / GoXx; push esi, sub esp 10h, 2 pushes: depth 0x1c) — mirror_target
     * (gres.h, ported; thiscall, retn 18h) */
    int32_t (*reset_boss1)(struct gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d);   /* 0x46f687 →
                                           * 0x4b9e00 (GoBoss1 +0x4A0: 512, 512, 16, 16, 0.01, 128) */
    int32_t (*reset_boss2)(struct gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d);   /* 0x472a77 (+0x3A0) */
    int32_t (*reset_boss3)(struct gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d);   /* 0x475687 (+0x3B0) */
    int32_t (*reset_boss7)(struct gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d);   /* 0x4820c7 (+0x800) */
    int32_t (*reset_xx)(struct gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d);      /* 0x4a4581 (GoXx
                                           * +0x160: 64, 64, 2.5, 2.5, 0.01, 128) */
} gdevice_calls;
extern gdevice_calls g_gdevice_calls;

int32_t gd_post_init(void);               /* FUN_0040ad10 (EAX 0x4da4b0's: a tail jump) */
void gd_reset(void);                      /* FUN_0040ae30 (EAX junk, unread) */
int32_t rs_buffers_create(void);          /* FUN_004da4b0: HRESULT (some failures throw: renderer.cpp line 526) */
void rs_buffers_release(void);            /* FUN_004daa60 (EAX junk) */
void rc_tex_restore_all(void);            /* FUN_004dbd60 */
void rc_tex_lose_all(void);               /* FUN_004dbe30 */
int32_t rc_tex_restore(rc_rec *r);        /* FUN_004ded60 (thiscall): HRESULT (0: not a lost default-pool texture) */
void rc_tex_lose(rc_rec *r);              /* FUN_004de5f0 (thiscall) */
void tex_lost(void);                      /* FUN_00430370 (EAX junk, unread) */
void boss1_tex_lost(void *boss);          /* FUN_0046f500 (thiscall; a tail jump) */
void boss2_tex_lost(void *boss);          /* FUN_00472a10 */
void boss3_tex_lost(void *boss);          /* FUN_004754c0 */
void boss5_tex_lost(void *boss);          /* FUN_0047d940 */
void boss7_tex_lost(void *boss);          /* FUN_00481dd0 */
void xx_tex_lost(void *xx);               /* FUN_004a20c0 */
int32_t boss1_tex_reset(void *boss);      /* FUN_0046f650 (thiscall: the device reset — 0x430270; EAX the target's HRESULT or
                                           * the texture) */
int32_t boss2_tex_reset(void *boss);      /* FUN_00472a40 */
int32_t boss3_tex_reset(void *boss);      /* FUN_00475650 */
int32_t boss7_tex_reset(void *boss);      /* FUN_00482090 */
int32_t xx_tex_reset(void *xx);           /* FUN_004a4550 */
uint8_t eng_mode_set(uint8_t windowed);   /* FUN_004cfb10 (cdecl; AL 0x4d3c20's, unread) */
uint8_t swap_btn_poll(void);              /* FUN_004d3c20 (AL; cdecl, its two arguments unread) */
HRESULT rd_reset(uint8_t windowed);       /* FUN_004d8560 (cdecl): Reset's HRESULT */
void rs_screen_scales(void);              /* FUN_004d9210 (EAX the power-of-two height, unread) */
int32_t view_vp_matrix(void);             /* FUN_004c5140 (EAX vp.Y) */
