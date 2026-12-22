/* gxx21.h — GoXx sub 21's update (0x4abff0: the ribbon behind an actor's sprite, set up by 0x4a7610, gactnew.c
 * xx_ribbon_setup), its one helper 0x4040d0 (a point of the sprite's texture on screen) and its record callback 0x4a7860
 * (the draw). The ribbon: n blocks (gactnew.h gxx_ribbon: 1, 2 when arg is 0; each a gxx21_strip) of 72 segments × 4 pre-transformed vertices
 * (rtlvert1, a quad each), 12 groups of 6 segments. With arg 0 the two blocks follow two points the sword's frame names (the
 * byte-packed tables .rdata 0x534100.. by the channel's motion id, facing and frame: a point of the 128 × 128 sprite texture,
 * its half-width 1.5 or 2.5); each whole sub-step the groups shift one back (group g ← g − 1, 11..1), segment 0 = the point
 * now (on screen, 0.25 toward the eye; spread ± the half-width in x and y when the frame names it), segments 1..5 the
 * straight line to segment 6 (the point a step ago); the drawn vertex count grows 24 a step to 288. Drawing: one type-0
 * record on layer 11 (its texture image slot 28, the depth key 10000 × the squared distance to the eye pulled back 0.75
 * along the view). Retail globals behind pointers (gxx.h g_gxx paused / whole / follow, rview.h g_view, rfx.h g_imgtex,
 * rstate.h g_rs, rdevice.h g_rd); tools/rhost binds them (and runs the ports behind entry hooks at their retail VAs). */
#pragma once
#include <stdint.h>
#include "ani.h"
#include "drawlist.h"
#include "gactnew.h"
#include "gregion.h"
#include "gxx.h"
#include "rtext.h"

typedef struct gxx21_strip {              /* 0x1F94 bytes: one block of gxx_ribbon.block */
    int32_t bare;                         /* +0x00 1: no point named this whole step (segment 0 not spread; the set-up's 0) */
    int32_t nvert;                        /* +0x04 the vertices drawn: + 24 a whole sub-step while below 288 */
    float half;                           /* +0x08 the spread: 1.5 / 2.5 (the packed point's bit 7), 0 with no table */
    int32_t px, py;                       /* +0x0C the sprite texture's point: (word >> 7) & 0x7F, word & 0x7F */
    rtlvert1 v[288];                      /* +0x14 72 segments × 4 (the set-up: rhw 1, the colour, alpha down the length) */
} gxx21_strip;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rtlvert1) == 28 && sizeof(gxx21_strip) == 0x1f94 && __builtin_offsetof(gxx21_strip, v) == 0x14,
               "gxx21_strip");
#ifndef DE_GAME_YSF
_Static_assert(__builtin_offsetof(gplayer, stats) + 4 == 0xd8 && __builtin_offsetof(gplayer, world) == 0x180 &&
               __builtin_offsetof(gplayer, quad) == 0x1c0 && __builtin_offsetof(gplayer, culled) == 0x3ac &&
               __builtin_offsetof(gplayer, spr) + __builtin_offsetof(gchan, ani) == 0x8d0 &&
               __builtin_offsetof(gplayer, spr) + __builtin_offsetof(gchan, id) == 0x8e8 &&
               __builtin_offsetof(gplayer, spr) + __builtin_offsetof(gchan, dir) == 0x908 &&
               __builtin_offsetof(gplayer, spr) + __builtin_offsetof(gchan, frame) == 0x90c, "gplayer (sub 21)");
#endif
#endif

#define XX21_PTS_N 0x120                  /* .rdata 0x534100..0x534580: [64] motion 0, [64] 1, [64] 2 / 3, [32] 4, [64] 7 */
extern const uint32_t g_xx21_pts[XX21_PTS_N];   /* rhost checks it against retail's */

typedef struct gxx21_refs {               /* retail addresses in the comments */
    const uint32_t *pts;                  /* .rdata 0x534100 the packed points by motion (g_xx21_pts) */
    void (*cb_draw)(drawrec *r, uint32_t arg);   /* the record's callback: retail 0x4a7860 (ported: xx_ribbon_draw) */
} gxx21_refs;
extern gxx21_refs g_gxx21;

typedef struct gxx21_calls {              /* one per retail call site that needs a context under rhost */
    ani_file *(*ani)(int32_t id);         /* 0x4040ed (in 0x4040d0, depth 0x70) → 0x401cd0 (ani.c ani_get; cdecl): the
                                           * archive's load runs retail's file layer (b_ani_load: GC_ANI at ani_get's entry —
                                           * 0x4040d0's entry − 0x74; called from sub 21's 0x4ac1ca, depth 0x64: sub 21's entry
                                           * − 0x68 − 0x74 = − 0xDC) */
} gxx21_calls;
extern gxx21_calls g_gxx21_calls;

void xx_ribbon_update(gxx *o);            /* FUN_004abff0 (thiscall: GoXx sub 21) */
uint8_t spr_point(float *out, const gplayer *a, float px, float py, float push);   /* FUN_004040d0 (cdecl; AL: 0 no actor) */
void xx_ribbon_draw(drawrec *r, gxx *o);  /* FUN_004a7860 (cdecl: sub 21's record callback; EAX the last block's index + 1,
                                           * unread) */
