/* gshop.h — GoWndShop2's logic — the shop toggle 0x446490 (cdecl; the item shop's / the sword upgrade's
 * window built, or asked to close), its constructor 0x49c8d0, its open 0x49ca70 (the music, the cursor, the sprite sheets,
 * the two textures by mode, the pillar-box side channels, every panel's reset by layout), its step 0x49d0a0 (GoWndShop2's
 * virtual update 0x49d620 calls it on a whole sub-step through g_gwnd_calls.shop2_step: every panel's update with the
 * frame's input record by value, the info bar's shop entry 0x4177e0, the frame 0x40b910; state −1 closes the window), and the
 * two resets it reaches: the description bar's 0x416b90 and the stats panel's 0x41c0f0 (shared with the main menu's open
 * 0x49bb60). The draw: rshop.h (sh_draw 0x49d520). Retail globals behind g_sw (tools/rhost binds them). */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "gframe.h"
#include "rmenu.h"
#include "rshop.h"
#include "rsprite.h"
#include "rtext.h"

typedef struct sh_wnd {                   /* GoWndShop2 (pool 0x55a008 GP_WNDSHOP2, operator new 0x390) */
    uint8_t base[0x160];                  /* GoBase (gobj: +0x11 state, +0xA0 flags) */
    int32_t close;                        /* +0x160 asked to close (0x49d620 reads the byte; the constructor zeroes the dword) */
    int32_t mode;                         /* +0x164 0 the sword upgrade; 1..4 the item shop (its stock table, its textures);
                                           * 3: with item 64 held, sales pay 3/4 (else 1/2) */
    int32_t cur_x, cur_y;                 /* +0x168 the cursor at the open (the input slot's [0] [1]) */
    int32_t state;                        /* +0x170 the panels' shared state (the item shop opens on 3, the upgrade on 0;
                                           * −1 closes; sh_draw's preview category) */
    rtext text;                           /* +0x174 (0x4df220) */
    rchannel side[2];                     /* +0x230 / +0x2DC the pillar-box panels (0x49d620 draws them on a wide screen) */
    uint8_t unk_388[8];
} sh_wnd;

typedef struct sh_swordrec {              /* 72 bytes: a sword's upgrade record from its true start, retail 0x558278 (3 of them).
                                           * REVIEW: rshop.h's sh_sword is this record + 8 (its unk_40 / unk_44 are the next
                                           * record's id / colour); .data: ids 0, 1, 2; colours 0xFF0000FF, 0xFFFF0000,
                                           * 0xFFFFFF00 */
    int32_t id;                           /* +0x00 the sword's item id (0x4177e0's a3; 0x40cff0's argument) */
    uint32_t color;                       /* +0x04 */
    int32_t avail;                        /* +0x08 (sh_sword +0x00) */
    int32_t level;                        /* +0x0C */
    float str;                            /* +0x10 */
    float unk_14;
    float next;                           /* +0x18 the next level's cost (the step floors it) */
    const char *desc[11];                 /* +0x1C */
} sh_swordrec;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(sh_wnd) == 0x390 && __builtin_offsetof(sh_wnd, text) == 0x174 &&
               __builtin_offsetof(sh_wnd, side) == 0x230, "sh_wnd");
_Static_assert(sizeof(sh_swordrec) == 72 && __builtin_offsetof(sh_swordrec, next) == 0x18, "sh_swordrec");
#endif

enum {
    SW_MENU_SHADE_ON = 0x134a4,           /* g_rm_menu + : retail 0x5b5254, the shade's byte (0: the step's input cleared) */
    SW_QTY_CURSOR = 0xb4,                 /* g_sh + SH_QTY + : retail 0x5b8b14, the quantity box's channel 0x40b910 takes */
    SW_LIST_ROWS = 0x6c0,                 /* g_sh + SH_LIST + : retail 0x5b7de8, the list's row channels (0xAC each) */
    SW_LIST_ENTRIES = 0xe28,              /* … retail 0x5b8550 the entries (sh_entry) */
    SW_LIST_FIRST = 0x1328                /* … retail 0x5b8a50 the first row shown (+4: the selected row, 0x5b772c) */
};

typedef struct sw_refs {                  /* retail globals and .data tables (retail addresses in the comments); also g_sh
                                           * (0x5b5310), g_rm_menu (0x5a1db0), g_ps (0x5799d0: count[] 0x579ac8, count[64]
                                           * 0x579bc8, stats.hp 0x579a6c), g_ps_catastrophe (0x57a014), g_rd (BackBufferHeight
                                           * 0x5da4e4), g_gobj.pool (0x559fe4 GoWndMain2's, 0x55a008 GoWndShop2's),
                                           * g_gframe.unk_578c08 (0x578c08: bit 0 the main menu, bit 1 the shop is open) */
    const int32_t *in_idx;                /* 0x5db224 the input slot this frame … */
    const ginput *in_slots;               /* 0x5db228 [2] … and the slots */
    int32_t *wheel_hold;                  /* 0x5b8e80 steps the wheel stays ignored after a turn (3) */
    uint32_t *seq;                        /* 0x5b8e7c GoWndShop2's id sequence */
    const struct gobj_vt *vt;             /* .rdata 0x533b24 GoWndShop2's vtable (0x426bf0, 0x49d600 its deleting destructor,
                                           * 0x49d620 shop2_update; the port's own build: NULL — reviewer) */
    IDirect3DBaseTexture9 **tex_back;     /* 0x5b530c the back channel's texture (format 23; g_sh − 4) */
    IDirect3DBaseTexture9 **tex_panel;    /* 0x5b5308 the panels' texture (format 25; g_sh − 8) */
    const char *const (*tex_path)[2];     /* .data 0x568550 [mode] {the panels' (format 25), the back's (format 23)} */
    const int32_t *stock_n;               /* .data 0x5685e4 [mode] the item list's entries … */
    const int32_t *const *stock;          /* .data 0x5685f8 [mode] … and their item ids */
    const int32_t *stock_n_cata;          /* .data 0x568624 [mode] Catastrophe mode's … */
    const int32_t *const *stock_cata;     /* .data 0x568638 [mode] */
    const sh_swordrec *swords;            /* .data 0x558278 [3] */
    const rm_cslot *held12;               /* .data 0x559958 [12] the shop's counted grid (id at 0x55995c, rshop.h's
                                           * g_sh_held12 = its n, 0x559960) */
    const rm_cslot *held4;                /* .data 0x559b08 [4] Catastrophe mode's (id 0x559b0c) */
} sw_refs;
extern sw_refs g_sw;

typedef struct sw_calls {                 /* the unported callees, one per retail call site (rhost: retail call gates) */
    void (*stat_items)(void);             /* 0x49ca8f → 0x4c03c0 (no args: Steam / Galaxy — the items-held stat, its
                                           * achievement; depth 0x580 below the aligned base) */
    int32_t (*font_buf)(void);            /* 0x49cac4 → 0x424500 (cSprite: the channel text object's font buffer 384 × 90; ECX
                                           * junk (the input's cur_x); throws on failure; depth 0x588) */
    uint32_t (*sprite_load0)(uint32_t set);   /* 0x49cacb → 0x424af0 (cdecl: the cSprite textures of set 0 loaded; depth 0x58c) */
    uint32_t (*sprite_load3)(uint32_t set);   /* 0x49cad2 → 0x424af0 (cdecl: set 3; depth 0x590) */
    IDirect3DBaseTexture9 *(*tex_load_back)(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c);
                                          /* 0x49caef → 0x4de640 (cdecl: (path, 23, 1, 2, NULL, 1); 0 failed; depth 0x5a8) */
    IDirect3DBaseTexture9 *(*tex_load_panel)(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c);
                                          /* 0x49cb80 → 0x4de640 (cdecl: (path, 25, 1, 2, NULL, 1); depth 0x598) */
    void (*stats_input)(void *p, ginput in);  /* 0x49d4dc → 0x41c320 (thiscall, ECX g_rm_menu + RM_STATS, ret 0x34: an empty
                                           * callback — `ret 34h` only; depth 0xcc) */
    /* ported callees with gates of their own (rhost: their contexts pushed at the entry a retail call would have) */
    void (*bgm)(int32_t id, int32_t loop);   /* 0x49caa1 → 0x43df10 (bgm_play; depth 0x588 below the aligned base) */
} sw_calls;
extern sw_calls g_sw_calls;

#include "gshopp.h"
#include "gshopu.h"

/* ported here */
void shop_toggle(int32_t mode);           /* FUN_00446490 (cdecl) */
sh_wnd *sh_wnd_new(void *o);              /* FUN_0049c8d0 (thiscall: the constructor; EAX o) */
int32_t sh_open(sh_wnd *w, int32_t mode); /* FUN_0049ca70 (thiscall, ret 4; EAX 0x40b1a0's, unread) */
int32_t sh_step(void *w);                 /* FUN_0049d0a0 (thiscall: EAX 1 while open, 0 closed) */
int32_t sh_infobar(rm_infobar *b, int32_t st, int32_t sword, int32_t held, int32_t entry, uint8_t sell34, int32_t ures);
                                          /* FUN_004177e0 (thiscall, ret 0x18; EAX 0x416f50's, unread) */
uint32_t sh_infobar_reset(rm_infobar *b); /* FUN_00416b90 (thiscall; EAX 0x4247c0's, unread) */
void sh_stats_reset(void *p, int32_t x, int32_t y, uint32_t tex);   /* FUN_0041c0f0 (thiscall, ret 0xC; EAX junk, unread) */
