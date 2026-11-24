/* gmgrid.h — the pause menu's slot-grid panels' updates (GoWndMain2's step 0x49bd50 calls each once per step with the
 * input record by value and its selection word +0x170): the 9- / 8-slot equipment overview (0x414a90 normal, 0x4156d0
 * Catastrophe), the 15-slot weapon / shield / armour picker (0x416480), the 20-slot accessory picker (0x413110) and the
 * 12-slot counted item picker (0x413c90); with each its colour pass, its re-layout and its cursor-rectangle getter.
 *
 * A panel (thiscall `p`, retail .bss at g_rm_menu + RM_GRID*) is: +0x0 state, +0x4 the cursor's slot, +0x8 / +0xC the
 * panel's x / y (virtual pixels, int), +0x10 the frame channel, +0xBC the cursor channel, then per slot 2 or 3 channel
 * groups of 0xAC-byte channels (offsets below), and the 12-grid a tag channel. The slot tables are rmenu.h's (retail .data,
 * bound by rhost). Retail's state machine: 0 idle (waits for the selection word to name this panel), 1 active (keys /
 * mouse / pick), 2 picked (waits for the channels to settle), 3 settle / leave, 4 (the 9 / 8 grid) its icons fading.
 *
 * x87: every coordinate is int arithmetic stored as `fild; fstp dword` (an exact (float) of a small int); the constants are
 * .rdata floats (peeked: 16, 24, 32, 34, 40, 128, 96, 256, 340, 101, 172, 512, 0.5, 0.15625, 0.3125, 0.8125, 0.1328125,
 * 0.265625, 0.671875). The only float compare: the HP clamp in the 9 / 8 grid's state 3 (ordered `>` on two floats). */
#pragma once
#include <stdint.h>
#include "gframe.h"
#include "pstats.h"
#include "rmenu.h"
#include "rsprite.h"

/* panel layout (offsets from the panel object; retail addresses = 0x5a1db0 + RM_GRID* + off) */
enum {
    MG_STATE = 0x0, MG_ROW = 0x4, MG_X = 0x8, MG_Y = 0xc,
    MG_FRAME = 0x10, MG_CURSOR = 0xbc, MG_G1 = 0x168,          /* group 1 at +0x168 in every grid */
    MG_CHAN = 0xac,
    /* group 2 / 3: +0x168 + n·0xAC, + 2n·0xAC */
    MG_G9_2 = 0x774, MG_G9_3 = 0xd80,                          /* grid9 (n 9) */
    MG_G8_2 = 0x6c8, MG_G8_3 = 0xc28,                          /* grid8 (n 8) */
    MG_G15_2 = 0xb7c, MG_G15_3 = 0x1590,                       /* grid15 (n 15) */
    MG_G20_2 = 0xed8, MG_G20_3 = 0x1c48,                       /* grid20 (n 20) */
    MG_C12_2 = 0x978, MG_C12_TAG = 0x1188,                     /* cgrid12 (n 12): two groups and a tag channel */
};

typedef struct mg_refs {                  /* retail globals the updates read (retail addresses in the comments) */
    const int32_t *moved;                 /* 0x578c28 the cursor's `moved` (rcursor.h +0x10): the mouse picks the slot */
    IDirect3DBaseTexture9 *const *icons;  /* 0x578940 the item icons by id (rhud.h); the 15 / 20 / 12 re-layouts index it
                                           * unchecked (an id −1 reads 0x57893c) */
    /* pstate fields go through pstats.h g_ps (0x5799d0): sword +0x278 (0x579c48), armor +0x27C (0x579c4c), shield +0x280
     * (0x579c50), nacc +0x284 (0x579c54), +0x288 (0x579c58: the 9-grid's last slot shown when its column is below it),
     * the equipment-id array at +0x2C (0x5799fc: [5..9] = equip.acc (0x579a10), [10] = equip.active (0x579a24); indexed by
     * the selection word 5..14), count[] +0xF8 (0x579ac8), stats.max_hp / hp +0x98 / +0x9C (0x579a68 / 0x579a6c) */
} mg_refs;
extern mg_refs g_mg;

/* channel fns (rsprite.h, ported): rs_channel_step 0x424ee0, rs_channel_hit 0x424940, rs_channel_flash 0x424830 */

/* the 9-slot overview (normal mode; grid g_rm_grid9 = 0x558c08) */
void rm_grid9_update(void *p, ginput in, int32_t *sel);   /* FUN_00414a90 (thiscall, in by value, retn 0x38) */
void rm_grid9_tint(void *p, uint8_t on, uint8_t fade);    /* FUN_004144b0 (thiscall, retn 8) */
void rm_grid9_reset(void *p);                             /* FUN_00414670 (thiscall) */
float *rm_grid9_cursor(const void *p, float *out);        /* FUN_004150c0 (thiscall, retn 4; EAX out) */
/* the 8-slot overview (Catastrophe; grid g_rm_grid8 = 0x558d50) */
void rm_grid8_update(void *p, ginput in, int32_t *sel);   /* FUN_004156d0 */
void rm_grid8_tint(void *p, uint8_t on, uint8_t fade);    /* FUN_00415120 */
void rm_grid8_reset(void *p);                             /* FUN_004152e0 */
float *rm_grid8_cursor(const void *p, float *out);        /* FUN_00415cc0 */
/* the 15-slot picker (selection 2 swords 0..2, 3 shields 3..8, 4 armours 9..14; grid g_rm_grid15 = 0x558e70) */
void rm_grid15_update(void *p, ginput in, int32_t *sel);  /* FUN_00416480 */
void rm_grid15_tint(void *p, uint8_t on);                 /* FUN_00415d20 (thiscall, retn 4) */
void rm_grid15_tint_sel(void *p, int32_t sel, uint8_t fade);   /* FUN_00415da0 (thiscall, retn 8) */
void rm_grid15_reset(void *p);                            /* FUN_00416130 */
float *rm_grid15_cursor(const void *p, float *out);       /* FUN_004169f0 */
/* the 20-slot accessory picker (selection 5..9: the accessory slot; grid g_rm_grid20 = 0x558738) */
void rm_grid20_update(void *p, ginput in, int32_t *sel);  /* FUN_00413110 */
void rm_grid20_tint(void *p, uint8_t on, uint8_t fade);   /* FUN_00412b90 */
void rm_grid20_reset(void *p);                            /* FUN_00412d80 (AL junk, read by no caller) */
float *rm_grid20_cursor(const void *p, float *out);       /* FUN_00413760 */
/* the 12-slot counted picker (selection 10..14; grid g_rm_cgrid12 = 0x558a58) */
void rm_cgrid12_update(void *p, ginput in, int32_t *sel); /* FUN_00413c90 (AL junk, read by no caller) */
void rm_cgrid12_tint(void *p, uint8_t on, uint8_t fade);  /* FUN_004137c0 */
void rm_cgrid12_reset(void *p);                           /* FUN_00413930 */
float *rm_cgrid12_cursor(const void *p, float *out);      /* FUN_00414450 */
