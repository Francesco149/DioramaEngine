/* rparticles.h — the ground ripples' draw callback (0x43bd80, queued by the pool's update 0x43c1e0 at 0x43c274
 * with arg 0 while the pool is non-empty and the 0x578c00 flag is set). The ripples live in retail's 32-byte-slot
 * pool at .data 0x55a074 (gobj.h GP_RIPPLES: cap 256, alloc 0x43b9e0, free 0x435c70; created by 0x43bbc0 turned /
 * 0x43bcf0 axis-aligned, aged and freed at 50 by 0x43c1e0, all freed by the reset 0x436900);
 * every one is a flat quad at its height (y), four vertices, all drawn as one indexed triangle list with
 * image texture 29 (data\image\ripple.dds). Retail layouts; tools/rhost binds the pool to retail's. */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "gobj.h"

typedef struct rparticle {            /* a 32-byte pool slot (0x431c10 builds the pool with K = 0x20) */
    float pos[3];                     /* +0x00 copied from the creator's vector */
    float age;                        /* +0x0c 0 at creation; + the frame step by 0x43c1e0, freed at >= 50 */
    float size;                       /* +0x10 the creator's size × 0.5: the half extent at age 0 */
    float dir[2];                     /* +0x14 turned only: cos256[i], cos256[i − 64] (= sin) of the creator's
                                         angle index i = (int)((a + π/2) × 256/2π) & 0xff (0x43bbc0) */
    uint16_t alpha;                   /* +0x1c 0x100: the age's alpha as is; else alpha byte × this / 256 */
    uint8_t oriented;                 /* +0x1e 1 (0x43bbc0): turned by dir; 0 (0x43bcf0): axis-aligned */
    uint8_t unk_1f;
} rparticle;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rparticle) == 0x20, "rparticle");
_Static_assert(__builtin_offsetof(rparticle, age) == 0x0c && __builtin_offsetof(rparticle, size) == 0x10 &&
               __builtin_offsetof(rparticle, dir) == 0x14 && __builtin_offsetof(rparticle, alpha) == 0x1c &&
               __builtin_offsetof(rparticle, oriented) == 0x1e, "rparticle fields");
#endif

void particles_draw(drawrec *r, void *arg);   /* FUN_0043bd80 */
void ripples_update(void);                     /* FUN_0043c1e0 */
extern void (*g_ripples_cb)(drawrec *r, uint32_t arg);   /* the draw record's callback: retail 0x43bd80 under rhost */
