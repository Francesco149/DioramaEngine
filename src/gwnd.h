/* gwnd.h — the main menu's and the shop's window updates (GoWndMain2 0x49c730 / GoWndShop2 0x49d620: their objects'
 * virtual updates): asked to close, they die; a whole sub-step steps the window — 0: done for this sub-step, else the
 * stats recomputed (0x75) and the input cleared —; drawing, their render task on layer 13. Retail globals behind pointers; tools/rhost
 * binds them. */
#pragma once
#include <stdint.h>
#include "drawlist.h"

typedef struct gwnd_refs {                /* their inputs (retail addresses in the comments) */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws */
    void (*cb_main2)(drawrec *r, uint32_t arg);   /* the records' callbacks: retail 0x49c450 (rm_menu_draw) … */
    void (*cb_shop2)(drawrec *r, uint32_t arg);   /* … 0x49d520 (sh_draw) */
} gwnd_refs;
extern gwnd_refs g_gwnd;
typedef struct gwnd_calls {               /* the unported callees, one per retail call site (rhost: retail call gates) */
    int32_t (*main2_step)(void *w);       /* 0x49c755 → 0x49bd50 (gmenu.c rm_menu_step, ported; 0: no task this sub-step) */
    int32_t (*shop2_step)(void *w);       /* 0x49d674 → 0x49d0a0 (thiscall) */
} gwnd_calls;
extern gwnd_calls g_gwnd_calls;

void main2_update(void *w);               /* FUN_0049c730 (thiscall: GoWndMain2's virtual update) */
void shop2_update(void *w);               /* FUN_0049d620 (thiscall: GoWndShop2's virtual update) */
