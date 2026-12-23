/* gmitem.h — the status panel's two yes / no pickers (their step 0x41aea0, their set-up 0x41abc0), the
 * status panel's set-up 0x41b4e0 with its sliders' set-up 0x41f220, and the item description bar's item / price set-up
 * 0x416f50. The status panel's layout: gmpanel.h (MP_ST_*, rm_slider); the bar: rmenu.h rm_infobar (plus the offsets below).
 *
 * A picker (g_rm_menu + RM_STATUS + MP_ST_PICK_A / MP_ST_PICK_B; menu state 28 "Return to Title" / 29 "End Game"): a frame,
 * a cursor and two options side by side (0 yes, 1 no; the set-up puts the cursor on 1). Its step runs every status-panel step
 * (0x41b940 at 0x41b9ca / 0x41b9e6, the input by value): live while *st == its id. */
#pragma once
#include <stdint.h>
#include <windows.h>
#include "gframe.h"
#include "gmpanel.h"
#include "rfx.h"
#include "rmenu.h"
#include "rsprite.h"

typedef struct mi_picker {                /* 0x2C4 bytes (MP_ST_PICK_B − MP_ST_PICK_A) */
    int32_t choice;                       /* +0x000 0 yes, 1 no (rm_status_rect 0x41bf20 reads it) */
    int32_t state;                        /* +0x004 0 idle, 1 live, 2 picked (fading), 3 leaving */
    int32_t x, y;                         /* +0x008 the frame's corner (virtual pixels) */
    int32_t id;                           /* +0x010 the menu state it is live in: 28 / 29 */
    rchannel frame;                       /* +0x014 256 × 96, texture 23 */
    rchannel cursor;                      /* +0x0C0 70 × 22 centred on the choice, blinking */
    rchannel opt[2];                      /* +0x16C (MP_PICK_CH) 64 × 16 each */
} mi_picker;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(mi_picker) == MP_ST_PICK_B - MP_ST_PICK_A && __builtin_offsetof(mi_picker, opt) == MP_PICK_CH &&
               __builtin_offsetof(mi_picker, cursor) == 0xc0 && __builtin_offsetof(mi_picker, frame) == 0x14, "mi_picker");
#endif

/* the item description bar (retail 0x5b4730, g_rm_menu + RM_INFOBAR): strings inside rm_infobar's buffers, and two fields past
 * its price box (rm_infobar ends at +0xA64), by offset */
enum {
    MI_BAR_NAME = 0x1d8,                  /* the item's name (rm_infobar desc + 0x80; 0x417570 clears it) */
    MI_BAR_TEXT = 0x1f8,                  /* the item's description (desc + 0xA0) */
    MI_BAR_NAME_LAID = 0x4f8,             /* the name last laid out (laid + 0x80) … */
    MI_BAR_TEXT_LAID = 0x518,             /* … the description (laid + 0xA0) */
    MI_BAR_NAME_SHOWN = 0x798,            /* … after the text substitutions 0x447270 (shown + 0x80, cap 0x20): the frame's text */
    MI_BAR_TEXT_SHOWN = 0x7b8,            /* (shown + 0xA0, cap 0x200): the back channel's text */
    MI_BAR_PIC_TEX = 0xa64,               /* the item's picture: its texture (0x4de640; 0x4dc450 releases it) … */
    MI_BAR_PIC = 0xa68                    /* … and its file name (a .rdata 0x52e668 entry; the pointer compared) */
};

typedef int32_t mi_uv[2];
typedef struct mi_refs {                  /* retail globals and .rdata tables (retail addresses in the comments); also g_rd
                                           * (rdevice.h: the gamma 0x5da358 = cfg.gamma), g_ps_items 0x57dc08 and
                                           * g_ps_catastrophe 0x57a014 (pstats.h) */
    const int32_t *moved;                 /* 0x578c28 the cursor moved this update (rcursor +0x10) */
    const mi_uv *row_uv;           /* .rdata 0x52ead0 [8] the status rows' texture corner (u, v pixels) */
    const int32_t *vol_music;             /* 0x569dcc the music volume (0..1024) */
    const int32_t *vol_se;                /* 0x569e10 the sound effects' volume */
    rflash *flash;                        /* 0x579628 the transition's fade (rfx.h; gfade.h) */
    const int32_t *title_map;             /* 0x577cdc the title's map (0x445db0 sets it) */
    const HWND *hwnd;                     /* 0x56eea4 the game window */
    const char *const *item_pic;          /* .rdata 0x52e668 [items] the items' pictures ("data\menu\icon2\sw_00V.dds" …) */
} mi_refs;
extern mi_refs g_mi;

typedef struct mi_calls {                 /* the unported callees, one per retail call site (rhost: retail call gates) */
    BOOL (WINAPI *post_close)(HWND w, UINT msg, WPARAM wp, LPARAM lp);   /* 0x41b23f → [0x52b358] PostMessageA (stdcall:
                                           * (0x56eea4, WM_CLOSE, 0, 0) — "End Game") */
    void (*pic_free)(void *tex, int32_t list);   /* 0x41711b → 0x4dc450 (cdecl: the resource released from list 0 — 0x5e64c8
                                           * + 24 × list; nothing for 0) */
    IDirect3DBaseTexture9 *(*pic_load)(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c);
                                          /* 0x41713c → 0x4de640 (cdecl: (path, 23, 1, 0, NULL, 1): an image's texture;
                                           * EAX it, 0 failed) */
} mi_calls;
extern mi_calls g_mi_calls;

/* called (ported): rs_channel_* (rsprite.h, incl. rs_channel_step 0x424ee0 / rs_channel_hit 0x424940), gs_play 0x4432a0
 * (gsound.h), bgm_stop 0x43d430 (gscr_sys.h), str_subst_apply 0x447270 (strutil.h), rt_format 0x4c3f70 / rt_throw
 * (0x4c4420 + _CxxThrowException; rterror.h), crt_ftol (_ftol2 0x4f6ad0; crt.h) */

void rm_pick_update(mi_picker *p, ginput in, int32_t *st);             /* FUN_0041aea0 (thiscall, ret 0x38; AL junk, unread) */
uint32_t rm_pick_reset(mi_picker *p, int32_t x, int32_t y, int32_t id); /* FUN_0041abc0 (thiscall, ret 0xC; EAX unread) */
void rm_status_reset(void *self);                                       /* FUN_0041b4e0 (thiscall; EAX unread) */
uint32_t rm_slider_set(rm_slider *s, int32_t x, int32_t y, int32_t value, int32_t max, int32_t id);
                                                                        /* FUN_0041f220 (thiscall, ret 0x14; EAX unread) */
int32_t rm_infobar_item(rm_infobar *b, int32_t item);                   /* FUN_00416f50 (thiscall, ret 4; EAX 0x4247e0's,
                                                                         * returned by 0x417570) */
