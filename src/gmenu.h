/* gmenu.h — the pause menu's step: GoWndMain2's 0x49bd50 (its virtual update 0x49c730 calls it on a whole sub-step). Each
 * step every panel's update runs with the frame's input record (cleared for the first two steps, while the menu's shade is
 * off, and the wheel held off for 3 steps after a turn), the info bar takes the selections, the action dispatcher glides
 * the top highlight to the current state's rect; state −1 closes the menu. The panels: gmgrid.h, gmpanel.h, gmlist.h,
 * gmitem.h; the draw: rmenu.h. */
#pragma once
#include <stdint.h>
#include "gframe.h"

typedef struct gmenu_refs {               /* its inputs (retail addresses in the comments) */
    const int32_t *in_idx;                /* 0x5db224 the input slot this frame … */
    const ginput *slots;                  /* 0x5db228 [2] … and the slots (rinput.h) */
    int32_t *wheel_hold;                  /* 0x5a1da8 steps the wheel stays ignored after a turn */
    uint32_t *f_577cf8, *f_577cfc;        /* 0x577cf8 / 0x577cfc cleared when the menu closes */
} gmenu_refs;
extern gmenu_refs g_gmenu;

int32_t rm_menu_step(void *w);            /* FUN_0049bd50 (thiscall: GoWndMain2; EAX 1 while open, 0 closed) */
