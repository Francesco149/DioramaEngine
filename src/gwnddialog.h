/* gwnddialog.h — GoWndDialog's update (0x49b390: its virtual update, vtable 0x5339f8 slot 2; the game update's GU_DIALOG
 * site, in its order of the dialogs). Unless frozen with the update (a pausable dialog): a whole sub-step steps it — open,
 * it fades in (0.075 a sub-step), takes input while focused (the mouse's line on its first such sub-step), then reveals
 * the first line (7/16 or, fast, 3 glyphs a sub-step, a tick sound every 5th) and, revealed, takes the pick (0x2000, or
 * 0x10000 on the mouse's line: the line's label to 0x5a1d50, the pick 0x49a750) or the cancel (0x4000 with a cancel line),
 * else moves the selection (the key repeat's vertical, wrapped in 1..lines − 1; the moved mouse's line); closing, it fades
 * out and dies at 0 —; every sub-step it runs, the input cleared. Drawing, its record on layer 13 (the draw 0x49a9f0,
 * rdialog.c). Retail globals behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "gframe.h"
#include "rdialog.h"

typedef struct gwnddialog_refs {          /* its inputs (retail addresses in the comments) */
    const uint8_t *paused;                /* 0x577d07 the update is frozen (a pausable dialog stops) */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws */
    const int32_t *in_idx;                /* 0x5db224 the current input slot */
    const ginput *in_slots;               /* 0x5db228 [2] */
    const int32_t *mouse;                 /* 0x578c24 the cursor's `mouse` (rcursor.h, object 0x578c18 +0x0C): the mouse
                                           * steers */
    const int32_t *moved;                 /* 0x578c28 the cursor's `moved` (+0x10): it moved this update */
    char *label;                          /* 0x5a1d50 [0x50] the script label (gload.h): a picked line's */
    void (*cb)(drawrec *r, uint32_t arg); /* the record's callback: retail 0x49a9f0 (dialog_draw) */
} gwnddialog_refs;
extern gwnddialog_refs g_gwnddialog;
typedef struct gwnddialog_calls {         /* the unported callees, one per retail call site (rhost: retail call gates) */
    void (*se_ok)(int32_t id, int32_t b);     /* 0x49b627 → 0x4432a0 (gs_play, ported; cdecl: the sound effect;
                                               * (0, 0x400)) */
    void (*pick)(rdialog *w, int32_t line);   /* 0x49b663 → 0x49a750 (thiscall, ret 4: the line's callback, its label run
                                               * by 0x43e070 — gscript.c script_start, ported) */
    void (*se_cancel)(int32_t id, int32_t b); /* 0x49b68f → 0x4432a0 (gs_play, ported; (1, 0x400)) */
    void (*pick_cancel)(rdialog *w, int32_t line);   /* 0x49b6a0 → 0x49a750 (the cancel line) */
    void (*se_tick)(int32_t id, int32_t b);   /* 0x49b7f5 → 0x4432a0 (gs_play, ported; (12, 0x400)) */
} gwnddialog_calls;
extern gwnddialog_calls g_gwnddialog_calls;

void dialog_update(rdialog *w);           /* FUN_0049b390 (thiscall: GoWndDialog's virtual update) */
