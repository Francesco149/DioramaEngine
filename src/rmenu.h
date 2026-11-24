/* rmenu.h — the pause menu's draw (GoWndMain2: 0x49c730 registers 0x49c450 as its render task; the
 * open tab in 0x5a1db8). Each tab is a few panel objects, each a set of screen channels (rsprite.h)
 * at fixed offsets, drawn in a fixed order; a panel's first channel's alpha gates the whole panel.
 * The item panels show one channel per slot of a slot grid (static .data tables the menu logic
 * fills: the item in a slot, a "new" mark). The objects and grids are retail's (tools/rhost binds
 * the grids); the menu's logic: gmenu.h (the step 0x49bd50) and its panels gmgrid.h / gmpanel.h / gmlist.h / gmitem.h. */
#pragma once
#include <stdint.h>
#include "rsprite.h"
#include "rtext.h"
#include "rfont.h"
#include "pstats.h"

typedef struct rm_slot40 {                /* 40 bytes: the 20- and 15-slot grids */
    uint32_t pos;                         /* row << 8 | column */
    uint32_t icon;                        /* +0x04 (0x49b950 / 0x49b970 return it) */
    int32_t item;                         /* +0x08 the slot's item, −1 none */
    uint8_t mark, pad[3];                 /* +0x0C */
    uint32_t nav[6];                      /* +0x10 neighbours / links */
} rm_slot40;

typedef struct rm_slot36 {                /* 36 bytes: the 9- and 8-slot grids */
    uint16_t pos;
    uint8_t mark, pad;                    /* +0x02 */
    int32_t item;                         /* +0x04 −1 none */
    uint32_t nav[7];
} rm_slot36;

typedef struct rm_cslot {                 /* 36 bytes: the counted grids (12, 32, 24 slots) */
    uint32_t pos;
    int32_t id;                           /* +0x04 */
    int32_t n;                            /* +0x08 the count shown (−1: empty slot) */
    uint32_t nav[6];
} rm_cslot;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rm_slot40) == 40 && sizeof(rm_slot36) == 36, "rm_slot");
_Static_assert(sizeof(rm_cslot) == 36, "rm_cslot");
#endif

typedef struct rm_infobar {               /* the item description bar (retail 0x5b4730) */
    rchannel frame;                       /* +0x000 */
    rchannel back;                        /* +0x0AC */
    char desc[0x2a0];                     /* +0x158 the description to show */
    char price[0x40];                     /* +0x3F8 the sell price ("" none) */
    char top[0x20];                       /* +0x438 a text at the price box's top-left… */
    char bottom[0x20];                    /* +0x458 … and one at its bottom-right */
    char laid[0x2a0];                     /* +0x478 the description last laid out… */
    char shown[0x2a0];                    /* +0x718 … after the text substitutions */
    rchannel box;                         /* +0x9B8 the price box: its alpha gates the bar */
} rm_infobar;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rm_infobar, price) == 0x3f8 && __builtin_offsetof(rm_infobar, laid) == 0x478, "rm_infobar");
_Static_assert(__builtin_offsetof(rm_infobar, box) == 0x9b8, "rm_infobar");
#endif

typedef struct rm_saveinfo {              /* 168 bytes: a save slot's summary (retail 0x572e48, 8 of them) */
    uint32_t unk_0;
    int32_t level;                        /* +0x04 */
    uint8_t unk_8[0x10];
    int32_t difficulty;                   /* +0x18 0..2: Normal, Hard, Nightmare */
    uint32_t unk_1c;
    int32_t catastrophe;                  /* +0x20 > 0: a Catastrophe-mode save */
    int32_t mode;                         /* +0x24 3: the slot's text tinted */
    uint8_t unk_28[8];
    char date[11];                        /* +0x30 */
    char time[0x39];                      /* +0x3B */
    int32_t status;                       /* +0x74 0 no file, 1 loaded, else broken */
    char place[0x30];                     /* +0x78 laid out through the menus' text object */
} rm_saveinfo;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rm_saveinfo) == 168 && __builtin_offsetof(rm_saveinfo, status) == 0x74, "rm_saveinfo");
#endif

extern rm_saveinfo *g_rm_saves;           /* retail 0x572e48 */
extern const char *const rm_difficulty[3];   /* retail 0x530b30 */
/* the pause menu's objects (GoWndMain2's statics, retail .bss 0x5a1db0..0x5b5304), by offset from g_rm_menu */
enum {
    RM_TABS = 0x0,                        /* the tab bar (0x41e550); its +8 = the open tab */
    RM_GRID9 = 0x820, RM_GRID8 = 0x1bb0,  /* their +4: the selected row */
    RM_GRID15 = 0x2d38, RM_GRID20 = 0x4ce0, RM_CGRID12 = 0x7698, RM_CGRID32 = 0x88d0, RM_CGRID24 = 0xb8a8,
    RM_FLAGS = 0xddc0, RM_SAVES = 0xfe48, RM_PANEL3A = 0x10a70, RM_PANEL3B = 0x10de0, RM_PANEL2 = 0x11150,
    RM_STATUS = 0x11418, RM_STATS = 0x126c8, RM_INFOBAR = 0x12980,
    RM_TOP = 0x133f0,                     /* +8 a channel drawn last unless the byte +0xB4 is set */
    RM_SHADE = 0x134a8,                   /* the channel between a tab's panels */
    RM_MENU_SIZE = 0x13554
};
extern uint8_t *g_rm_menu;                /* retail 0x5a1db0 */

extern rtext *g_rm_text;                  /* retail 0x57db48: the menus' text object */
extern rbmfont *g_rm_font;                /* retail 0x57d378: the menus' bitmap font */
extern rm_slot40 *g_rm_grid20;            /* retail 0x558738 */
extern rm_slot36 *g_rm_grid9;             /* retail 0x558c08 */
extern rm_slot36 *g_rm_grid8;             /* retail 0x558d50 */
extern rm_slot40 *g_rm_grid15;            /* retail 0x558e70 */
extern rm_cslot *g_rm_cgrid12;            /* retail 0x558a58 */
extern rm_cslot *g_rm_cgrid32;            /* retail 0x5590c8 */
extern rm_cslot *g_rm_cgrid24;            /* retail 0x559548 */
extern int32_t *g_rm_active_id;           /* retail 0x579a24: the 12-grid slot with this id gets a frame */
extern uint8_t *g_rm_flags;               /* retail 0x57a16c: 15 flag bytes in 7 groups (0x4107e0) */
extern const int32_t *g_rm_flag_group;    /* retail 0x558474: each flag's group, a 40-byte record apiece */

void rm_panel_2rows(void *p);             /* FUN_0040ee70 (thiscall) */
void rm_panel_3rows_a(void *p);           /* FUN_0040f680 (thiscall) */
void rm_panel_3rows_b(void *p);           /* FUN_0040ff60 (thiscall) */
void rm_grid20(void *p);                  /* FUN_00412c90 (thiscall) */
void rm_grid9(void *p);                   /* FUN_00414590 (thiscall) */
void rm_grid8(void *p);                   /* FUN_00415200 (thiscall) */
void rm_grid15(void *p);                  /* FUN_00416040 (thiscall) */
void rm_gauge(void *p);                   /* FUN_0041ab30 (thiscall) */
void rm_pair(void *p);                    /* FUN_0041f310 (thiscall) */
void rm_status(void *p);                  /* FUN_0041b340 (thiscall) */
void rm_tabs(void *p);                    /* FUN_0041e550 (thiscall) */
void rm_infobar_draw(rm_infobar *b);     /* FUN_00417200 (thiscall) */
int rm_flag_group(int32_t g);             /* FUN_004107e0 (stdcall) */
void rm_flags_panel(void *p);             /* FUN_00410980 (thiscall) */
void rm_save_list(void *p);               /* FUN_0041d700 (thiscall) */
void rm_stats_panel(void *p, const pstats *s);                       /* FUN_0041c330 (thiscall, s by value) */
void rm_stats_preview(void *p, int32_t cat, int32_t id, int32_t acc);   /* FUN_0041cea0 (thiscall) */
void rm_stats_preview_equip(void *p, int32_t cat, int32_t id);        /* FUN_0041d080 (thiscall) */
void rm_menu_draw(void *unused, const void *wnd);   /* FUN_0049c450 (the render task GoWndMain2 0x49c730 registers) */
void rm_cgrid12(void *p);                 /* FUN_004142b0 (thiscall) */
void rm_cgrid32(void *p);                 /* FUN_00418f60 (thiscall) */
void rm_cgrid24(void *p);                 /* FUN_0041a7d0 (thiscall) */
int32_t rm_icon15(const int32_t *sel);    /* FUN_0049b950 (thiscall) */
int32_t rm_icon20(const int32_t *sel);    /* FUN_0049b970 (thiscall) */
