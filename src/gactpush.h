/* gactpush.h — GoActor's push-apart (0x44c4b0, thiscall; ~73 GoActor state updates call it every whole sub-step): a live
 * actor's collision volume (+0xA0) against the other live actors (the two pushed apart along the line between their
 * centres, the player's side yielding), the meshes' and the bosses' volumes (the actor pushed back, its velocity's x, z
 * stopped). The volumes' overlap test (0x46c450: chains of spheres and vertical cylinders) and the contact list (0x46ca80:
 * an id seen once) with it. Retail globals behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "gobj.h"
#include "gregion.h"

typedef struct gcoll_hit {                /* 0x46c450's result (16 bytes) */
    float depth;                          /* +0x0 FLT_MAX unless a hit; a hit's 0, two spheres' their squared distance */
    float ang;                            /* +0x4 a hit's atan2(dz, dx) from a's node to b's (the pair that hit) */
    const gcoll *a, *b;                   /* +0x8 the chains as passed */
} gcoll_hit;

typedef struct gpush_boss4 {              /* the fourth boss's two part volumes */
    uint8_t unk_000[0x364];
    int32_t off[2];                       /* +0x364 1: the part's volume is skipped */
    uint8_t unk_36c[0x4c];
    gcoll part[2];                        /* +0x3B8 */
} gpush_boss4;

typedef struct gpush_boss5 {              /* the fifth boss: its own volume, tested once per set slot */
    uint8_t unk_000[0xa0];
    gcoll coll;                           /* +0x0A0 */
    uint8_t unk_0cc[0x248];
    int32_t on[9];                        /* +0x314 */
} gpush_boss5;

typedef struct gpush_boss8 {              /* the eighth boss's 34 part objects (their volumes at +0xA0) */
    uint8_t unk_0000[0x2178];
    void *part[34];                       /* +0x2178 */
    uint8_t unk_2200[0x9c8];
    uint8_t part_on[34];                  /* +0x2BC8 */
} gpush_boss8;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gcoll_hit) == 16, "gcoll_hit");
_Static_assert(__builtin_offsetof(gpush_boss4, part) == 0x3b8 && __builtin_offsetof(gpush_boss5, on) == 0x314, "gpush_boss");
_Static_assert(__builtin_offsetof(gpush_boss8, part_on) == 0x2bc8, "gpush_boss8");
#endif

typedef struct gactpush_refs {            /* its inputs (retail addresses in the comments; the pools: g_gobj) */
    const int32_t *party;                 /* 0x579c10 non-zero: a player's-side actor pushes the companions (players 1, 2) */
    gplayer *const *players;              /* 0x578a80 [3] */
    const float *cos256;                  /* 0x5377d0 [256] cos(2πi/256) (rtext.h g_cos256) */
} gactpush_refs;
extern gactpush_refs g_gactpush;

int32_t coll_test(gcoll_hit *out, const gcoll *a, const gcoll *b);   /* FUN_0046c450 (cdecl) */
uint8_t contact_seen(gplayer *a, const void *other, const gcoll *c);   /* FUN_0046ca80 (thiscall, retn 8; AL) */
void act_push(gplayer *a);                                           /* FUN_0044c4b0 (thiscall) */
