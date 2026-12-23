/* gmlist.h — the pause menu's panel updates that GoWndMain2's step 0x49bd50 runs, their resets and
 * cursor-rect getters, and the menu's action dispatcher 0x40b1f0 (the top highlight frame RM_TOP glides to the rect of
 * the current mode; every panel's getter result is one of its 31 rects).
 *
 * Call shapes (0x49bd50): every update is thiscall with the input record BY VALUE (13 dwords) then `int32_t *mode`
 * (GoWndMain2 +0x170: the menu's mode, read and written by every panel; −1 closes the menu); the getters are thiscall
 * (self, float out[4]) returning out (x, y, w, h). Retail objects: g_rm_menu + RM_* (rmenu.h). */
#pragma once
#include <stdint.h>
#include "rsprite.h"
#include "gframe.h"
#include "rmenu.h"

/* rs_channel_step (0x424ee0), rs_channel_hit (0x424940), rs_channel_flash (0x424830): rsprite.h (the reviewer's) */

/* ---- the small confirm panels (0x10a70 / 0x10de0: three rows; 0x11150: two rows) ---- */
typedef struct ml_panel {                 /* 0x36C (3 rows) / 0x2C4 (2 rows + ret) */
    int32_t state;                        /* +0x00 0 hidden, 1 open (input), 2 picked (fading to grey), 3 closing */
    int32_t sel;                          /* +0x04 the selected row */
    int32_t x, y;                         /* +0x08 / +0x0C the panel's integer origin (the anchor rect − (8, 32)) */
    rchannel frame;                       /* +0x10 480×104 */
    rchannel cursor;                      /* +0xBC 70×22 on the selected row */
    rchannel row[3];                      /* +0x168 56×16 each (the two-row panel: row[0..1], then +0x2C0 ret) */
} ml_panel;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(ml_panel, frame) == 0x10 && __builtin_offsetof(ml_panel, cursor) == 0xbc &&
               __builtin_offsetof(ml_panel, row) == 0x168 && sizeof(ml_panel) == 0x36c, "ml_panel");
#endif
#define ML_PANEL2_RET(p) (*(int32_t *)((uint8_t *)(p) + 0x2c0))   /* the two-row panel's mode to go back to (0 → 19) */

typedef struct ml_refs {                  /* retail globals and .rdata tables (retail addresses in the comments) */
    void *cursor;                         /* 0x578c18 the mouse cursor (rcursor.h; 0x434c00's ECX) */
    const int32_t *mouse;                 /* 0x578c24 cursor +0x0C: the mouse steers */
    const int32_t *moved;                 /* 0x578c28 cursor +0x10: the mouse moved this update */
    uint8_t *save_slot;                   /* 0x577d03 the save slot picked (page × 8 + row) */
    const int32_t *p3a_rows;              /* .rdata 0x52db7c [3][2] row offsets (x, y) — 0x40f8d0 */
    const int32_t *p3a_rows_get;          /* .rdata 0x52db94 [3][2] the same values — 0x40fe50 */
    const int32_t *p3b_rows;              /* .rdata 0x52dbac [3][2] — 0x4101b0 */
    const int32_t *p3b_rows_get;          /* .rdata 0x52dbc4 [3][2] — 0x4106d0 */
    const int32_t *p2_rows;               /* .rdata 0x52db58 [2][2] — 0x40f090 */
    const int32_t *p2_rows_get;           /* .rdata 0x52db6c [2][2] — 0x40f570 */
    /* the flags panel 0x411910 (RM_FLAGS; the Wing's map: 7 regions, 15 destinations) */
    const struct ml_navrec *regions;      /* .data 0x558354 [7] */
    const struct ml_navrec *dests;        /* .data 0x55846c [15] (rmenu.h g_rm_flag_group = &dests[0].id, 0x558474) */
    const float *marks;                   /* .data 0x5586c0 [15][2] each destination's mark position (its first dword is
                                           * dests[14].unk_24: the tables overlap) */
    const int32_t *fl_rows;               /* .rdata 0x52dd68 [2][2] the panel's rows — 0x411910 */
    const int32_t *fl_rows_get;           /* .rdata 0x52dd88 [2][2] the same values — 0x412b30 */
    const uint32_t *dest_order;           /* .rdata 0x52dc6c [15] 0..14: the order 0x410cd0 places the destinations in */
    const uint8_t *scene_on;              /* 0x578c0c (gscript_vm.h) non-zero: no Wing map */
    const int32_t *map;                   /* 0x579930 gvisit.map (gload.h) */
    int32_t *dest_picked;                 /* 0x57a018 the Wing's destination picked */
    const uint32_t *bb_height;            /* 0x5da4e4 D3DPRESENT_PARAMETERS.BackBufferHeight (rdevice.h pp +4) */
    /* the counted grids 0x418300 (RM_CGRID32, slots g_rm_cgrid32) / 0x419b20 (RM_CGRID24, Catastrophe, g_rm_cgrid24) */
    const int32_t *counts;                /* 0x579ac8 the item counts (pstate.count; read up to [201]: 0x579ddc..0x579dec lie
                                           * past pstate, items 52..56's companions 197..201) */
    IDirect3DBaseTexture9 *const *item_tex;   /* 0x578940 the item icons, by id */
    const int32_t *party;                 /* 0x579c10 the companions are along */
    void *const *ally1, *const *ally2;    /* 0x578a84 / 0x578a88 the kind-82 / 83 actors (gactnew.h): +0xD4 max HP, +0xD8 HP
                                           * (floats) */
    const int32_t *status_t;              /* 0x57a0fc [4] the status effects' frames left (gplitem.h) */
    uint8_t *const *maps;                 /* 0x578bfc the map records (232 bytes; +0xE2 / +0xE4 int16 the map's position on
                                           * the world map, 999 / 999: none) */
    const int32_t *last_town;             /* 0x579efc 1-based index into the position tables when the map has none (0: no
                                           * marker) */
    const int32_t *map_pos32, *map_pos24; /* .rdata 0x52e9e4 / 0x52ea60 [][2] those positions */
    const char *const *pics32, *const *pics24;   /* .rdata 0x52e8f8 / 0x52e964 [id] items 52..56's pictures */
    const void *ti_runtime_error;         /* .rdata 0x54dbc0 _TI1?AVruntime_error@std@@ (the throw's ThrowInfo) */
} ml_refs;
extern ml_refs g_ml;

typedef struct ml_calls {                 /* the unported callees, one per retail call site */
    int32_t (*cursor_warp)(void *cursor, int32_t x, int32_t y, int32_t ax, int32_t ay);   /* 0x40b8f3 → 0x434c00 (thiscall,
                                           * retn 0x10: 0x4d3c40(x, y, 2, 0) — SetCursorPos —, then cursor +0x54 / +0x58 =
                                           * (float) x, y) */
    int32_t (*p3a_pick)(const char *name);    /* 0x40fd08 → 0x43ca80 (cdecl) — the load panel's "yes" */
    int32_t (*p3b_pick)(const char *name);    /* 0x4105c1 → 0x43c3d0 (cdecl) — the save panel's "yes" */
    int32_t (*p2_pick)(const char *name);     /* 0x40f47e → 0x43c2c0 (cdecl, DeleteResource lead) */
    void (*tex_release)(void *h, int32_t b);  /* 0x4118f0 → 0x4dc450 (cdecl: the texture cache's release; (+0x43C, 0)) */
    struct ml_cgrid_calls {               /* the counted grids' sites (32-grid site / 24-grid site) */
        void (*rel_map)(void *h, int32_t b);      /* 0x4186cf / 0x419f1f → 0x4dc450 (cdecl): the old picture released */
        void *(*load_map)(const char *name, int32_t a, int32_t b, int32_t c, void *d, int32_t e);
                                          /* 0x4186e6 / 0x419f36 → 0x4de640 (cdecl: ("data\menu\Map.dds" (.rdata 0x52dc40),
                                           * 23, 1, 2, 0, 1); the texture-cache handle, 0 failed) */
        void (*fmt_map)(char *buf, int32_t n, uint32_t hr, const char *name, int32_t z);
                                          /* 0x418710 / 0x419f60 → 0x4c3f70 (cdecl: (buf, 300, 0x80004005 E_FAIL, name, 0)) */
        void *(*make_map)(void *exc, int32_t line, const char *file, const char *msg);
                                          /* 0x418731 / 0x419f81 → 0x4c4420 (thiscall, retn 0xC: the runtime_error; file
                                           * ".\yoshi\cMenuInventCtrl.cpp" .rdata 0x52ea14 line 440 / "…Cata.cpp" 0x52ea90
                                           * line 406) */
        void (*throw_map)(void *exc, const void *ti);   /* 0x418752 / 0x419fa2 → 0x4f69fe (_CxxThrowException: no return) */
        void (*rel_pic)(void *h, int32_t b);      /* 0x4188bb / 0x41a208 → 0x4dc450 */
        void *(*load_pic)(const char *name, int32_t a, int32_t b, int32_t c, void *d, int32_t e);   /* 0x4188e2 / 0x41a22f
                                           * → 0x4de640 (pics[id], 23, 1, 2, 0, 1) */
        void (*fmt_pic)(char *buf, int32_t n, uint32_t hr, const char *name, int32_t z);   /* 0x418920 / 0x41a26d → 0x4c3f70 */
        void *(*make_pic)(void *exc, int32_t line, const char *file, const char *msg);     /* 0x418941 / 0x41a28e → 0x4c4420
                                           * (line 511 / 508) */
        void (*throw_pic)(void *exc, const void *ti);   /* 0x418968 / 0x41a2b5 → 0x4f69fe */
        void (*rel_close)(void *h, int32_t b);    /* 0x418de0 / 0x41a642 → 0x4dc450: the picture released on close */
    } cg32, cg24;
    /* ported callees with gates of their own (rhost: their contexts pushed at the entry a retail call would have) */
    void *(*ss_warp)(const char *name, int32_t quiet, int32_t a, int32_t b, int32_t raw);    /* 0x4107b8 → 0x43e070 */
    void *(*ss_flags)(const char *name, int32_t quiet, int32_t a, int32_t b, int32_t raw);   /* 0x411e70 → 0x43e070 */
    void (*use_flags)(int32_t id, int32_t quiet);                                           /* 0x411e27 → 0x446590 */
} ml_calls;
extern ml_calls g_ml_calls;

void rm_panel3a_update(ml_panel *p, ginput in, int32_t *mode, const float *anchor, const char *name, int32_t slot);
                                          /* FUN_0040f8d0 (thiscall, retn 0x44) */
void rm_panel3b_update(ml_panel *p, ginput in, int32_t *mode, const float *anchor, const char *name, int32_t slot);
                                          /* FUN_004101b0 (thiscall, retn 0x44) */
void rm_panel2_update(ml_panel *p, ginput in, int32_t *mode, const float *anchor, const char *name);
                                          /* FUN_0040f090 (thiscall, retn 0x40) */
void rm_panel3a_reset(ml_panel *p);       /* FUN_0040f710 (thiscall) */
void rm_panel3b_reset(ml_panel *p);       /* FUN_0040fff0 (thiscall) */
void rm_panel2_reset(ml_panel *p, int32_t ret);   /* FUN_0040ef00 (thiscall, retn 4) */
float *rm_panel3a_rect(const ml_panel *p, float *out);   /* FUN_0040fe50 (thiscall, retn 4; EAX out) */
float *rm_panel3b_rect(const ml_panel *p, float *out);   /* FUN_004106d0 */
float *rm_panel2_rect(const ml_panel *p, float *out);    /* FUN_0040f570 */

/* ---- the flags panel (RM_FLAGS 0xddc0, retail 0x5afb70): a two-row confirm (use the item / back) and the Wing's map ---- */
typedef struct ml_navrec {                /* 40 bytes: a map entry (regions 0x558354, destinations 0x55846c) */
    float x, y;                           /* +0x00 its channel's position */
    int32_t id;                           /* +0x08 regions: 0; destinations: the region */
    int32_t nav_x[3];                     /* +0x0C the entry rep_x −1 / 0 / +1 leads to */
    int32_t nav_y[3];                     /* +0x18 … then rep_y −1 / 0 / +1 from there */
    int32_t unk_24;
} ml_navrec;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(ml_navrec) == 40 && __builtin_offsetof(ml_navrec, nav_y) == 0x18, "ml_navrec");
#endif
enum {                                    /* the flags panel's members (offsets; channels 0xAC each) */
    FL_STATE = 0x0, FL_SEL = 0x4, FL_X = 0x8, FL_Y = 0xc,
    FL_FRAME = 0x10, FL_CURSOR = 0xbc, FL_ROWS = 0x168,   /* rows [2] */
    FL_BODY = 0x2c0,                      /* the map backdrop (tex 0x36) */
    FL_COUNTS = 0x36c,                    /* int32 [7] the set destinations per region (0x410cd0 zeroes 15: the last 8 land on
                                           * FL_ANIM's x..h0) */
    FL_ANIM = 0x388,                      /* the animated channel (tex 0x1B, a 4×4 sheet of 64-pixel frames) */
    FL_FRAMEI = 0x434, FL_TICK = 0x438,   /* its frame (0..15), its tick (a frame every 6) */
    FL_TEX = 0x43c,                       /* a texture-cache handle (0x4118e0 releases it) */
    FL_CLOSE = 0x440, FL_BACK = 0x441,    /* bytes: requests read at the next update (0x410760 sets FL_CLOSE) */
    FL_REGIONS = 0x444,                   /* channels [7] */
    FL_RCURSOR = 0x8f8,                   /* the region cursor 165×24 */
    FL_DESTS = 0x9a4,                     /* channels [15] 88×16 */
    FL_DCURSOR = 0x13b8,                  /* the destination cursor 88×16 */
    FL_MARKS = 0x1464,                    /* channels [15] 16×16 */
    FL_MCURSOR = 0x1e78,                  /* the mark cursor 16×16 */
    FL_REGION = 0x1f24, FL_DEST = 0x1f28, /* the region / destination selected */
    FL_WIDE_L = 0x1f2c, FL_WIDE_R = 0x1fd8   /* the pillar-box pieces (anchor 573) */
};
void rm_flags_update(void *p, ginput in, int32_t *mode, const float *anchor, int32_t id);
                                          /* FUN_00411910 (thiscall, retn 0x40): mode 16 is the panel's; anchor the counted
                                           * grid's rect (0x419140 / 0x41a9c0); id the selected slot's item (rm_cslot.id) */
void rm_flags_reset(void *p);             /* FUN_00410cd0 (thiscall) */
void rm_flags_warp(void);                 /* FUN_00410760 (no arguments): the Wing's script started */
void rm_flags_release(void *p);           /* FUN_004118e0 (thiscall) */
float *rm_flags_rect(const void *p, float *out);   /* FUN_00412b30 (thiscall, retn 4; EAX out) */

/* ---- the counted grids (the flags tab's item grid: 32 slots, Catastrophe 24; slots 20.. are the counted ones) ----
 * Members (32-grid / 24-grid offsets): +0 state (0 hidden, 1 browse, 2 a picture (the world map, item 67, or items 52..56's
 * companions' pictures), 3 the "not held" message, 4 / 5 a pick's settle (mode 16: the flags panel's turn)), +4 the slot,
 * +8 / +0xC the origin (96, 24), +0x10 the frame, +0xBC the cursor 40×40, +0x168 the cells [n] 34×34, the icons [n] 32×32
 * (+0x16E8 / +0x1188), the picture (+0x2C68 / +0x21A8), the message (+0x2D14 / +0x2254), the animated marker (+0x2DC4 /
 * +0x2304), the message timer (+0x2DC0 / +0x2300), the marker's frame and tick (+0x2E70 / +0x23B0, +4), the pillar-box
 * pieces (+0x2E78 / +0x23B8, +0x2F24 / +0x2464; the 24-grid's also follow the picture), the texture-cache handle (+0x2FD0 /
 * +0x2510) */
void rm_cgrid32_update(void *p, ginput in, int32_t *mode);   /* FUN_00418300 (thiscall, retn 0x38) */
void rm_cgrid24_update(void *p, ginput in, int32_t *mode);   /* FUN_00419b20 (thiscall, retn 0x38) */
void rm_cgrid32_reset(void *p);           /* FUN_00417b30 (thiscall) */
void rm_cgrid24_reset(void *p);           /* FUN_00419320 (thiscall) */
float *rm_cgrid32_rect(const void *p, float *out);   /* FUN_00419140 (thiscall, retn 4; EAX out) */
float *rm_cgrid24_rect(const void *p, float *out);   /* FUN_0041a9c0 */

/* the dispatcher's object (RM_TOP): +0 the mode shown, +8 the highlight channel, +0xB4 settled (the channel stopped) */
#ifdef DE_GAME_YSF
void rm_menu_frame(void *self, int32_t *cur, int32_t mode, const float *const *src);   /* YSF_004d2450 */
#else
void rm_menu_frame(void *self, int32_t mode, const float *tabs, const float *list, const float *grid15, const float *grid20,
                   const float *cgrid12, const float *cgrid, const float *flags, const float *saves, const float *p3a,
                   const float *p3b, const float *p2, const float *st24, const float *st25, const float *st26,
                   const float *st27, const float *st28, const float *st29);   /* FUN_0040b1f0 (thiscall, retn 0x48) */
#endif
