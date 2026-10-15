/* ractor.h — draw callbacks of actors (type-0 draw records; the updates that queue them are retail's): the
 * first boss's models (0x46f900, queued by its update 0x4700a0 with the boss as the argument). Retail layouts;
 * tools/rhost binds the globals to retail's. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "drawlist.h"
#include "rmesh.h"

typedef struct rboss1 {                   /* GoBoss1 (0x46fab0): what its draws read */
    uint8_t unk_000[0x160];
    rmesh_ctx *ctx[2];                    /* +0x160 its two models */
    uint8_t unk_168[0x158];
    float alpha;                          /* +0x2c0 both models' */
    uint8_t unk_2c4[4];
    float glow;                           /* +0x2c8 c23 by 0x4d8fc0 while non-zero */
    uint8_t unk_2cc[0x1c8];
    float glow_flat;                      /* +0x494 c23 = all four while non-zero */
} rboss1;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rboss1, alpha) == 0x2c0 && __builtin_offsetof(rboss1, glow_flat) == 0x494, "rboss1");
#endif

void boss1_draw(drawrec *r, rboss1 *b);   /* FUN_0046f900 */
