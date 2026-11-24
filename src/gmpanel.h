/* gmpanel.h — the pause menu's panel updates that GoWndMain2's step 0x49bd50 calls, each thiscall with the
 * frame's input record BY VALUE (13 dwords) and GoWndMain2 +0x170 (the menu's state: 0 the tab bar, 17 save, 19 load,
 * 21 delete, 24 / 30 the status panel, 25..29 its rows, −1 close; ret 0x38), plus the getters 0x49bd50 reads after them:
 *   the tab bar (g_rm_menu + RM_TABS):      update 0x41eb70, its reset 0x41e650, the cursor rect 0x41f1d0
 *   the save list (g_rm_menu + RM_SAVES):   update 0x41dc20, its reset 0x41d300, the file name 0x41d1a0, the row rect 0x41e510
 *   the status panel (g_rm_menu + RM_STATUS): update 0x41b940, its sliders 0x41f340 / 0x41f5e0, the rect getter 0x41bf20
 *   the item description bar (g_rm_menu + RM_INFOBAR): update 0x417570
 * Not drafted: 0x41f220 (a slider's set-up) is reached only from the status panel's reset 0x41b4e0, which stays retail.
 * Retail globals behind pointers (g_d1); unported callees through g_d1_calls, one pointer per retail call site. */
#pragma once
#include <stdint.h>
#include "gframe.h"
#include "rmenu.h"
#include "rsprite.h"

/* called from rsprite.h: rs_channel_step 0x424ee0, rs_channel_hit 0x424940 */

typedef struct rm_tab {                   /* 16 bytes: a tab's record (.data 0x5598e8 [7]) */
    int32_t x, y;                         /* +0x0 the reset sets the cell at (x − 96, y), 96 × 32; the opening moves it
                                           * toward (x, y) (.data: x 0, y 80 + 40 × i; tabs 4..6 at (0, 8)) */
    uint32_t tex;                         /* +0x8 its cSprite texture (0x424880) */
    int32_t state;                        /* +0xC the menu state picking it sets (.data: 1, 15, 19, 24 the four pickable;
                                           * tabs 4..6 (0): the save / load / delete panels' headers, never picked) */
} rm_tab;

/* the tab bar (retail 0x5a1db0, RM_TABS), by offset */
enum {
    D1_TAB_STATE = 0x0,                   /* 0 set up, 1 opening, 2 picking, 3 picked, 4 a panel open, 5 / 6 closing */
    D1_TAB_PICKED = 0x4,                  /* the tab picked (−1 none) */
    D1_TAB_CUR = 0x8,                     /* the cursor's tab (0..3; 4..6 while a save / load / delete panel shows) */
    D1_TAB_BACK = 0xc,                    /* the tab the reset puts the cursor back on */
    D1_TAB_BG = 0x10,                     /* channel: the backdrop */
    D1_TAB_HI = 0xbc,                     /* channel: the picked tab's highlight */
    D1_TAB_CURSOR = 0x168,                /* channel: the cursor */
    D1_TAB_LEFT = 0x214, D1_TAB_RIGHT = 0x2c0,   /* channels: the pillar-box panels */
    D1_TAB_CELL = 0x36c                   /* channels [7]: the tabs */
};
/* the save list (retail 0x5b1bf8, RM_SAVES) */
enum {
    D1_SAV_STATE = 0x0,                   /* 0 closed, 1 picking, 2 picked (fading), 3 picked */
    D1_SAV_FRAME = 0x4, D1_SAV_CURSOR = 0xb0,
    D1_SAV_PAGE_CH = 0x15c,               /* channels [8]: the page tabs */
    D1_SAV_ROW_CH = 0x6bc,                /* channels [8]: the slots */
    D1_SAV_PAGE = 0xc1c, D1_SAV_SEL = 0xc20   /* the file: ys6_%02d.nacci, page × 8 + slot */
};
/* the status panel (retail 0x5b31c8, RM_STATUS) */
enum {
    D1_ST_STATE = 0x0,                    /* 0 closed, 1 picking, 2 picked (fading), 3 back, 4 a dialog up */
    D1_ST_SEL = 0x4,                      /* the row (0..7: 0..2 the sliders, 3 their defaults, 4 / 5 the dialogs, 6 / 7 the
                                           * two pickers 0x41aea0) */
    D1_ST_FRAME = 0x8, D1_ST_ROW = 0xb4,  /* channels; [8] the rows */
    D1_ST_CURSOR = 0x614, D1_ST_DIALOG = 0x818,
    D1_ST_PREV = 0x8c4,                   /* the menu state the panel opened from (24 or 30) */
    D1_ST_SLIDER = 0x8c8,                 /* rm_slider [3] (0x174 apiece) */
    D1_ST_PICK_A = 0xd24, D1_ST_PICK_B = 0xfe8,  /* the pickers 0x41aea0 updates (+0 the choice, +0x16C its channels) */
    D1_PICK_CH = 0x16c
};

typedef struct rm_slider {                /* 0x174 bytes: a status panel slider (0x41f340) */
    int32_t x, y;                         /* +0x00 the bar's left, the knob's top */
    int32_t value;                        /* +0x08 0..max */
    int32_t max;                          /* +0x0C */
    int32_t id;                           /* +0x10 the menu state it is live in: 25 the music volume, 26 the sound effects',
                                           * 27 the brightness */
    uint8_t drag, pad[3];                 /* +0x14 the knob held by the mouse */
    float grab;                           /* +0x18 the knob's x less the cursor's at the grab */
    rchannel knob;                        /* +0x1C */
    rchannel bar;                         /* +0xC8 */
} rm_slider;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rm_slider) == 0x174 && __builtin_offsetof(rm_slider, knob) == 0x1c, "rm_slider");
_Static_assert(sizeof(rm_tab) == 16, "rm_tab");
#endif

typedef struct d1_refs {                  /* their inputs (retail addresses in the comments); also g_rm_menu, g_rm_saves
                                           * (rmenu.h), g_ps (pstats.h), g_rd (rdevice.h: the backbuffer height 0x5da4e4,
                                           * the gamma 0x5da358) */
    const rm_tab *tabs;                   /* .data 0x5598e8 [7] */
    const int32_t *moved;                 /* 0x578c28 the cursor moved this update (rcursor +0x10) */
    const int32_t *mouse;                 /* 0x578c24 the mouse steers (rcursor +0x0C) */
    void *cursor;                         /* 0x578c18 the cursor object (0x434c00's ECX) */
    uint8_t *save_slot;                   /* 0x577d03 the last file saved / loaded: page × 8 + slot */
    const int32_t (*row_uv)[2];           /* .rdata 0x52ead0 [8] the status rows' picked-texture corner (u, v pixels) */
    const char *const *tab_desc;          /* .rdata 0x52e78c [7] the tabs' descriptions */
    const char *const *equip_desc;        /* .rdata 0x52e7a8 [9] the equipment slots' descriptions */
} d1_refs;
extern d1_refs g_d1;

typedef struct d1_calls {                 /* the unported callees, one per retail call site (rhost: retail call gates) */
    void (*pick_a)(void *self, ginput in, int32_t *st);   /* 0x41b9ca → 0x41aea0 (thiscall, ret 0x38: the status panel's
                                           * picker +0xD24 — menu state 28; the input as the panel got it) */
    void (*pick_b)(void *self, ginput in, int32_t *st);   /* 0x41b9e6 → 0x41aea0 (the picker +0xFE8 — state 29) */
    void (*st_reset_esc)(void *self);     /* 0x41bb0d → 0x41b4e0 (thiscall: the status panel set up again — channels,
                                           * sliders 0x41f220; back out of the panel to the tab bar) */
    void (*st_reset_back)(void *self);    /* 0x41bea7 → 0x41b4e0 (state 3: a row's own state handed back) */
    void (*vol_music)(int32_t v);         /* 0x41f560 → 0x4d56f0 (cdecl: 0x569dcc = v, then both music streams 0x5dd590
                                           * re-volumed through their vtable +0x1C; nothing without the sound manager) */
    void (*vol_se)(int32_t v);            /* 0x41f572 → 0x4d5720 (cdecl: 0x569e10 = v, every sound effect bank 0x5dd5a8
                                           * re-volumed by 0x4d6230) */
    void (*dflt_music)(int32_t v);        /* 0x41f5f1 → 0x4d56f0 */
    void (*dflt_se)(int32_t v);           /* 0x41f606 → 0x4d5720 */
    void (*cursor_to)(void *cursor, int32_t x, int32_t y, int32_t a, int32_t b);   /* 0x41df21 → 0x434c00 (thiscall, ECX
                                           * 0x578c18, ret 0x10: the OS cursor warped to (x, y) by 0x4d3c40, the object's
                                           * +0x54 / +0x58 = (float) x, y) */
    int32_t (*info_page)(const char *name, rm_saveinfo *s);   /* 0x41df72 → 0x43c740 (cdecl: the file's summary read —
                                           * Steam / GOG cloud first, else <save dir>\name through File 0x4c18f0 / 0x4c1aa0
                                           * (180 bytes), decrypted (0x4e4f60 …), CRC-checked; +0x44 its place or a
                                           * "File doesn't exist." / "File is corrupted." text; EAX the status 0 / 1 / error,
                                           * the caller stores it at +0x74) */
    int32_t (*save)(const char *name);    /* 0x41e329 → 0x43c3d0 (cdecl: the game saved to the file — the save block 0x579818
                                           * copied, stamped (GetLocalTime), encrypted, CRC'd, written (or to the cloud)) */
    int32_t (*info_reset)(const char *name, rm_saveinfo *s);  /* 0x41d62f → 0x43c740 (as info_page) */
    int32_t (*bar_del)(rm_infobar *b, int32_t item);   /* 0x4175d8 → 0x416f50 (thiscall, ret 4: the bar's item — −1: the
                                           * price box fades out; else the item's name 0x57dc08 + 184 × item laid out, its
                                           * price); the delete prompt */
    int32_t (*bar_tab)(rm_infobar *b, int32_t item);   /* 0x417601 → 0x416f50 (a tab's description) */
    int32_t (*bar_item)(rm_infobar *b, int32_t item);  /* 0x417769 → 0x416f50 (every other path) */
} d1_calls;
extern d1_calls g_d1_calls;

void rm_tabs_update(void *self, ginput in, int32_t *st);                 /* FUN_0041eb70 (thiscall, ret 0x38) */
uint32_t rm_tabs_reset(void *self);                                     /* FUN_0041e650 (thiscall; EAX the last colours') */
float *rm_tabs_rect(const void *self, float *out);                      /* FUN_0041f1d0 (thiscall, ret 4; EAX out) */

void rm_saves_update(void *self, ginput in, int32_t *st);                /* FUN_0041dc20 (thiscall, ret 0x38) */
uint32_t rm_saves_reset(void *self, uint8_t from_slot);                 /* FUN_0041d300 (thiscall, ret 4) */
int rm_save_name(const void *self, char *buf);                          /* FUN_0041d1a0 (thiscall; EAX sprintf's count) */
float *rm_save_rect(const void *self, float *out);                      /* FUN_0041e510 (thiscall; EAX out) */

void rm_status_update(void *self, ginput in, int32_t *st);               /* FUN_0041b940 (thiscall, ret 0x38) */
float *rm_status_rect(const void *self, float *out, int32_t id);        /* FUN_0041bf20 (thiscall, ret 8; EAX out) */
void rm_slider_update(rm_slider *s, ginput in, int32_t *st);             /* FUN_0041f340 (thiscall, ret 0x38) */
int32_t rm_slider_default(rm_slider *s);                                /* FUN_0041f5e0 (thiscall; EAX 0x424630's) */

int32_t rm_infobar_update(rm_infobar *b, int32_t st, int32_t tab, int32_t eq, uint32_t it_a, uint32_t it_b,
                          uint32_t it_c, uint32_t it_d);               /* FUN_00417570 (thiscall, ret 0x1c; EAX 0x416f50's) */
