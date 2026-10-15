/* rparticles.h — the ground ripples' draw callback (0x43bd80, queued by the pool's update 0x43c1e0 at 0x43c274
 * with arg 0 while the pool is non-empty and the 0x578c00 flag is set). The ripples live in retail's 32-byte-slot
 * pool at .data 0x55a074 (created by 0x43bbc0 turned / 0x43bcf0 axis-aligned, aged and freed at 50 by 0x43c1e0);
 * every one is a flat quad at its height (y), four vertices, all drawn as one indexed triangle list with
 * image texture 29 (data\image\ripple.dds). Retail layouts; tools/rhost binds the pool to retail's. */
#pragma once
#include <stdint.h>
#include "drawlist.h"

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

typedef struct rparticle_pool {       /* retail 0x55a074, the yeti mempool (alloc 0x43b9e0, free 0x435c70) */
    uint8_t *base;                    /* +0x00 the slots */
    rparticle **slots;                /* +0x04 cap slot pointers: [n, cap) free, handed out at n by 0x43b9e0 */
    rparticle **active;               /* +0x08 (0x55a07c) the live records, in creation order */
    uint32_t n;                       /* +0x0c (0x55a080) */
    uint32_t unk_10;                  /* +0x10 lowered to n by 0x435c70 */
    uint32_t cap;                     /* +0x14 (0x55a088) 256 from the static init 0x4347d0, never rewritten;
                                         0x43b9e0 refuses an alloc at n >= cap */
    uint32_t flags;                   /* +0x18 bit 0: a full pool throws (0 here) */
    uint32_t align;                   /* +0x1c 8 */
    void *block;                      /* +0x20 the aligned allocation (_aligned_free'd by 0x433810) */
} rparticle_pool;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rparticle) == 0x20, "rparticle");
_Static_assert(__builtin_offsetof(rparticle, age) == 0x0c && __builtin_offsetof(rparticle, size) == 0x10 &&
               __builtin_offsetof(rparticle, dir) == 0x14 && __builtin_offsetof(rparticle, alpha) == 0x1c &&
               __builtin_offsetof(rparticle, oriented) == 0x1e, "rparticle fields");
_Static_assert(__builtin_offsetof(rparticle_pool, active) == 0x55a07c - 0x55a074 &&
               __builtin_offsetof(rparticle_pool, n) == 0x55a080 - 0x55a074 &&
               __builtin_offsetof(rparticle_pool, cap) == 0x55a088 - 0x55a074 &&
               sizeof(rparticle_pool) == 0x24, "rparticle_pool");
#endif

#define RPARTICLE_POOL_CAP 256u

extern rparticle_pool *g_particle_pool;   /* retail 0x55a074 (the draw reads +8 0x55a07c, +0xc 0x55a080) */

void particles_draw(drawrec *r, void *arg);   /* FUN_0043bd80 */
