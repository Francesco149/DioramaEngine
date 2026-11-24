/* gshopp.h — the item shop's panel updates / resets / getters (GoWndShop2: the step 0x49d0a0 calls each update once
 * per step, thiscall, with the frame's input record BY VALUE (13 dwords; cleared unless `st` names the panel) and
 * &wnd+0x170, the shop's state word `st`: the list acts on 4 (a pick → 6, Esc → 3), the quantity box opens on 5 / 6
 * (closing → 4), the held grid on 7 (a pick → 8, Esc → 3), the sell panel on 8 (→ 7); −1 closes the shop. The set-up
 * 0x49ca70 calls the resets. Objects (rshop.h, from g_sh = 0x5b5310):
 *   the quantity box  SH_QTY  (0x5b8a60): update 0x420520, reset 0x420330, colours 0x4201c0    (draw sh_qty  0x420da0)
 *   the sell panel    SH_PANEL2 (0x5b7468): update 0x4212c0, reset 0x421170, cursor rect 0x421100 (draw sh_panel2 0x4210b0)
 *   the item list     SH_LIST (0x5b7728): update 0x422190, reset 0x421b20, colours 0x421930    (draw sh_list 0x421ef0)
 *   the held grid     SH_CGRID12 (0x5b66e8): update 0x422ad0, reset 0x4228d0, cursor rect 0x422840 (draw sh_cgrid12 0x4230e0)
 * x87: integer coordinates go `fild; fstp dword` (exact); the cursor boxes' centring (22 / 70 / 40, 0.5 .rdata doubles)
 * is computed on the stack and stored as dword temporaries (show.py --raw: every temp DWORD PTR); the sell panel's side
 * test is `fadd qword 128; fcomp qword 224; test ah, 5; jp` (NaN, ≥: the left placement). */
#pragma once
#include <stdint.h>
#include "gframe.h"
#include "pstats.h"
#include "rmenu.h"
#include "rshop.h"
#include "rsprite.h"

/* called directly (ported): rs_channel_step 0x424ee0, rs_channel_hit 0x424940, gs_play 0x4432a0, ps_item_price 0x445960,
 * ps_item_cap 0x445990, gold_add 0x46c880, str_subst_apply 0x447270 */

/* the quantity box (g_sh + SH_QTY) */
enum {
    SPQ_STATE = 0x0,                      /* 0 closed, 1 open, 2 picked (fading), 3 closing */
    SPQ_SEL = 0x4,                        /* the button: 0 yes (buy), 1 no */
    SPQ_BOX = 0x8,                        /* channel: the box (256 × 120 buying, 256 × 96 confirming) */
    SPQ_CURSOR = 0xb4,                    /* channel: the 70 × 22 cursor round the button */
    SPQ_INC = 0x160, SPQ_DEC = 0x20c,     /* channels: the quantity's up / down arrows (32 × 8; state 5 only) */
    SPQ_BTN = 0x2b8,                      /* channels [2]: the buttons (64 × 16) */
    SPQ_ITEM = 0x410, SPQ_N = 0x414, SPQ_MAX = 0x418   /* the item, the quantity, the most (gold / price, ≤ the stock) */
};
/* the sell panel (g_sh + SH_PANEL2) */
enum {
    SPP_STATE = 0x0, SPP_SEL = 0x4,       /* state 0 closed, 1 open, 2 picked, 3 closing; sel 0 yes (sell), 1 no */
    SPP_X = 0x8, SPP_Y = 0xc,             /* int: the panel's corner */
    SPP_FRAME = 0x10, SPP_CURSOR = 0xbc,  /* channels */
    SPP_BTN = 0x168                       /* channels [2] */
};
/* the item list (g_sh + SH_LIST) */
enum {
    SPL_STATE = 0x0,                      /* 0 idle, 1 picking, 2 picked, 3 "not enough gold" shown */
    SPL_SEL = 0x4,                        /* the row (0 .. rows − 1) */
    SPL_CURSOR = 0x8, SPL_WARN = 0xb4,    /* channels: the cursor, the warning box */
    SPL_ICON = 0x160, SPL_ROW = 0x6c0,    /* channels [8] */
    SPL_UP = 0xc20, SPL_DOWN = 0xccc,     /* channels: the scroll marks */
    SPL_TIMER = 0xe24,                    /* the warning's frames left (80) */
    SPL_ENT = 0xe28,                      /* sh_entry [32] */
    SPL_FIRST = 0x1328, SPL_N = 0x132c, SPL_ROWS = 0x1330
};
/* the held grid (g_sh + SH_CGRID12) */
enum {
    SPG_STATE = 0x0,                      /* 0 idle, 1 picking, 2 picked */
    SPG_SEL = 0x4, SPG_FRAME = 0x8, SPG_CURSOR = 0xb4,
    SPG_CELL = 0x160                      /* channels [12] */
};

typedef struct sp_refs {                  /* retail globals (addresses in the comments); also g_ps (pstats.h: stats.gold
                                           * 0x579a90, count[] 0x579ac8) */
    const int32_t *moved;                 /* 0x578c28 the cursor moved this update (rcursor +0x10) */
    const int32_t *mouse;                 /* 0x578c24 the mouse steers (rcursor +0x0C) */
    void *cursor;                         /* 0x578c18 the cursor object (0x434c00's ECX) */
    IDirect3DBaseTexture9 *const *icons;  /* 0x578940 the item icons by id */
    rm_cslot *cells12;                    /* .data 0x559958 [12] the held grid's cells (+4 id, +8 the count shown;
                                           * pos byte 0 column, byte 1 row; nav +0xC.. left/self/right, +0x18.. up/self/down) */
    void *const *const *shop_wnd;         /* 0x55a010 GoWndShop2's pool's live array: live[0] the shop window, its +0x164 the
                                           * mode (0 upgrade, 1..3) */
} sp_refs;
extern sp_refs g_sp;

typedef struct sp_calls {                 /* the unported callees, one per retail call site (rhost: retail call gates) */
    int32_t (*cursor_to)(void *cursor, int32_t x, int32_t y, int32_t a, int32_t b);   /* 0x4224d2 → 0x434c00 (depth 0x2c;
                                           * thiscall, ECX 0x578c18, ret 0x10: the OS cursor warped to (x, y); EAX unread) */
} sp_calls;
extern sp_calls g_sp_calls;

/* the quantity box */
void sh_qty_tint(void *self, int32_t st, uint8_t on, uint8_t fade);   /* FUN_004201c0 (thiscall, ret 0xc) */
void sh_qty_reset(void *self);                                        /* FUN_00420330 (thiscall) */
void sh_qty_update(void *self, ginput in, int32_t *st, const float *pos, int32_t item, int32_t *stock);
                                                                      /* FUN_00420520 (thiscall, ret 0x44) */
/* the sell panel */
float *sh_panel2_cursor(const void *self, float *out);                /* FUN_00421100 (thiscall, ret 4; EAX out) */
void sh_panel2_reset(void *self);                                     /* FUN_00421170 (thiscall) */
void sh_panel2_update(void *self, ginput in, int32_t *st, const float *pos, int32_t item, uint8_t three_q);
                                                                      /* FUN_004212c0 (thiscall, ret 0x44) */
/* the item list */
void sh_list_tint(void *self, uint8_t on, uint8_t fade);              /* FUN_00421930 (thiscall, ret 8) */
void sh_list_reset(void *self, int32_t n, const int32_t *ids);        /* FUN_00421b20 (thiscall, ret 8) */
void sh_list_update(void *self, ginput in, int32_t *st);              /* FUN_00422190 (thiscall, ret 0x38) */
/* the held grid */
float *sh_cgrid12_cursor(const void *self, float *out);               /* FUN_00422840 (thiscall, ret 4; EAX out) */
void sh_cgrid12_reset(void *self);                                    /* FUN_004228d0 (thiscall) */
void sh_cgrid12_update(void *self, ginput in, int32_t *st, int32_t item);   /* FUN_00422ad0 (thiscall, ret 0x3c) */
