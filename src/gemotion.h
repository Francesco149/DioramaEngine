/* gemotion.h — GoEmotion (vtable 0x5332d8, 0x1f0 bytes, pool GP_EMOTION): the emotion balloon a script puts over an
 * object (0x494cd0 → 0x449a00; a new one for the same owner sends the old one into its fade-out, 0x48d730). Its virtual
 * update FUN_0048d800 follows the owner, steps a cell animation of data\image\emotion.dds (8 columns of 1/8, rows of
 * 1/2), fades in over 15 whole sub-steps and out over 25 after the kind's life, and queues a type-2 quad (layer 13, the
 * flush's draw_quads) billboarded by the view's yaw. Retail layouts; tools/rhost binds the globals to retail's. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "gobj.h"
#include "rstate.h"

#define IMGTEX_EMOTION 14                 /* .data 0x578098 data\image\emotion.dds */
#define EMOTION_KINDS 4

typedef struct gemotion {                 /* GoEmotion (the constructor 0x48db50 zeroes +0x160..+0x1e4) */
    uint8_t unk_000[0x20];                /* GoBase (gobj: +0x11 state, +0xa0 flags) */
    D3DMATRIX world;                      /* +0x020 the yaw rotation at its position (row 3: gobj pos, +0x50) */
    uint8_t unk_060[0x100];
    const gobj *owner;                    /* +0x160 followed: its position, raised by height + 0.75 (0: stays put) */
    uint32_t kind;                        /* +0x164 the animation, life and x offset (0..3; unchecked) */
    float height;                         /* +0x168 */
    uint32_t age;                         /* +0x16c whole sub-steps lived (0x48d730 raises it to the life) */
    float alpha;                          /* +0x170 into the vertices' colour (float-bits factor) */
    rvert28 v[4];                         /* +0x174 the quad: x, top y, colour, u, v written per update; z, the bottom
                                           * y and d1 stay 0 */
    uint8_t unk_1e4[0xc];
} gemotion;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(gemotion, world) == 0x20 && __builtin_offsetof(gemotion, owner) == 0x160 &&
               __builtin_offsetof(gemotion, kind) == 0x164 && __builtin_offsetof(gemotion, height) == 0x168 &&
               __builtin_offsetof(gemotion, age) == 0x16c && __builtin_offsetof(gemotion, alpha) == 0x170 &&
               __builtin_offsetof(gemotion, v) == 0x174 && sizeof(gemotion) == 0x1f0, "gemotion");
#endif

typedef struct emotion_cell { int32_t cell, dur; } emotion_cell;   /* dur −1: the last cell, held */
/* .rdata, transcribed (tools/rhost can check them = retail) */
extern const emotion_cell emotion_anim[EMOTION_KINDS][12];   /* .rdata 0x533308 (by kind, 96 bytes apart) */
extern const int32_t emotion_life[EMOTION_KINDS];            /* .rdata 0x5332c4 the fade-out starts at this age */
extern const float emotion_x[EMOTION_KINDS];                 /* .rdata 0x5332f0 the quad's x centre */

typedef struct gemotion_refs {            /* GoEmotion's update's inputs (retail addresses in the comments) */
    const uint8_t *paused;                /* 0x577d07 the update is frozen */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws */
} gemotion_refs;
extern gemotion_refs g_gemotion;

void emotion_update(gemotion *e);         /* FUN_0048d800 (thiscall: GoEmotion's virtual update) */
