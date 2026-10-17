/* gwndtext.h — GoWndText's update (0x49e700: its virtual update, vtable 0x533b64 slot 2; the game update's GU_WNDTEXT
 * site). Unfrozen: the window fades in (0.075 a frame); open, each whole sub-step reveals the text (7/16 or, fast, 3
 * glyphs a sub-step, a tick sound every 5th), the hide toggle (button 0x4000 while 0x579d04), and the text's end (shown,
 * then a button if the script waits, or at once when the script let it go); ended, the text fades (0.05 a frame) or a
 * let-go window fades out and dies. The fade feeds the HUD overlay (0x57a10c); drawing and not hidden, its record on
 * layer 13 (the draw 0x49e040, rwndtext.c). Retail globals behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "gframe.h"
#include "rwndtext.h"

typedef struct gwndtext_refs {            /* its inputs (retail addresses in the comments) */
    const uint8_t *paused;                /* 0x577d07 the update is frozen */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws */
    const int32_t *hide_on;               /* 0x579d04 button 0x4000 hides the window (the map load 0x43fac0 clears it) */
    const int32_t *in_idx;                /* 0x5db224 the current input slot */
    const ginput *in_slots;               /* 0x5db228 [2] */
    float *hud_dim;                       /* 0x57a10c the window's fade, for the HUD overlay (gupdate.h hud_dim) */
    void (*cb)(drawrec *r, uint32_t arg); /* the record's callback: retail 0x49e040 (wndtext_draw) */
} gwndtext_refs;
extern gwndtext_refs g_gwndtext;
typedef struct gwndtext_calls {           /* the unported callees, one per retail call site (rhost: retail call gates) */
    void (*se_hide)(int32_t id, int32_t b);   /* 0x49e7dd → 0x4432a0 (gs_play, ported; cdecl: the sound effect;
                                               * (0, 0x400)) */
    void (*se_show)(int32_t id, int32_t b);   /* 0x49e817 → 0x4432a0 (gs_play, ported; (0, 0x400)) */
    void (*se_tick)(int32_t id, int32_t b);   /* 0x49e8c1 → 0x4432a0 (gs_play, ported; (12, 0x400)) */
} gwndtext_calls;
extern gwndtext_calls g_gwndtext_calls;

void wndtext_update(rwndtext *w);         /* FUN_0049e700 (thiscall: GoWndText's virtual update) */
