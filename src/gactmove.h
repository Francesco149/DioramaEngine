/* gactmove.h — GoActor's motion step (0x44a810, thiscall on the actor; ~73 GoActor state updates call it every
 * sub-step): the ramps (+0x3C8 by +0x3CC, the timer +0x388), the velocity (vy through the fall's curve, clamped; the
 * edge guard's bounce reverses or zeroes x / z), the move (step × velocity; vertical: the mean of this and the last
 * sub-step's vy × step / 2), then either the plain move (flags16c 0x1000: kept above the ground height) or the collision
 * pass — a ray down (0, −50, 0) for the ground and the mesh under it (its velocity carried), a ray up for the head
 * (rising), the sphere swept along the move (its end kept within the move's length), the edge guard (flags16c 0x20000:
 * airborne with no ground below, x / z held at the last ground position; an actor that would not move bounces back),
 * the ground's height / vector / kind and the floor colour under it —; then gravity, the landing (and the fall / landing
 * motions through the motion object), the height eases. Retail globals behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "gregion.h"

typedef struct gray {                     /* 0xC0 bytes: a ray query (0x429160 builds it; 0x437aa0 / 0x437bd0 cast it at the
                                           * meshes, keeping the nearest hit) */
    float from[3];                        /* +0x00 */
    float dir[3];                         /* +0x0C */
    union {
        float unk_18[5];                  /* +0x18 0 */
        struct {
            float unit[3];                /* +0x18 dir normalised (0x4cd0e0 / 0x4cc9e0, once unit_ok is 0) */
            float unk_24;
            float len;                    /* +0x28 |dir| (0x4cd0e0, once len_ok is 0) */
        };
    };
    union {
        uint8_t unk_2c[3];                /* +0x2C 0 */
        struct {
            uint8_t unit_ok;              /* +0x2C unit is dir's (0x435f00 / 0x435f90 clear the three) */
            uint8_t len_ok;               /* +0x2D len is */
            uint8_t unk_2e;
        };
    };
    uint8_t unk_2f;
    float a[3];                           /* +0x30 from */
    float b[3];                           /* +0x3C from + dir */
    float hit[3];                         /* +0x48 the hit point (from, until a hit) */
    float t;                              /* +0x54 FLT_MAX until a hit */
    const void *rec;                      /* +0x58 the hit's record (0: none; the queries' AL) */
    float v[3][3];                        /* +0x5C the hit triangle (its 0x60-byte record copied here): its corners */
    float n[3];                           /* +0x80 (→ the actor's ground_n) */
    float d;                              /* +0x8C the plane's −n·v2 (gcast.h gtri: +0x5C..+0xBC is one) */
    float area2;                          /* +0x90 |the unnormalised normal| */
    float center[3];                      /* +0x94 the corners' mean */
    uint8_t unk_a0[0x10];
    uint8_t mark;                         /* +0xB0 */
    uint8_t kind;                         /* +0xB1 (→ ground_kind) */
    uint16_t rgb565[3];                   /* +0xB2 its corners' colours */
    uint8_t unk_b8[4];
    int32_t idx;                          /* +0xBC the hit mesh's index in the GoMesh pool's live list (−1: none) */
} gray;

typedef struct gsweep {                   /* 0x6C bytes: a sphere swept along a move (0x4497c0 builds it; 0x437020 runs it
                                           * against the meshes) */
    float from[3];                        /* +0x00 (per mesh: a in its local space; gcast.h gseg: +0x00..+0x30 is one) */
    float move[3];                        /* +0x0C (per mesh: b − a, local) */
    union {
        float unk_18[5];                  /* +0x18 0 */
        struct {
            float unit[3];                /* +0x18 move normalised (once unit_ok is 0) */
            float ud;                     /* +0x24 −unit·from (once ud_ok is 0) */
            float len;                    /* +0x28 |move| (once len_ok is 0) */
        };
    };
    union {
        uint8_t unk_2c[3];                /* +0x2C 0 */
        struct {
            uint8_t unit_ok;              /* +0x2C (0x436040 / 0x436130 clear the three) */
            uint8_t len_ok;               /* +0x2D */
            uint8_t ud_ok;                /* +0x2E */
        };
    };
    uint8_t unk_2f;
    float r[3];                           /* +0x30 the radius, three times (0x4ce4d0: the ellipsoid's radii) */
    float a[3];                           /* +0x3C from (0x437020: put back to the world one before each mesh) */
    float b[3];                           /* +0x48 from + move */
    float res[3];                         /* +0x54 where it ends (from, until moved; 0x4ce4d0 writes it per mesh) */
    float push[3];                        /* +0x60 0; 0x4ce4d0: its last slide move (× r); 0x437020's AL: all 0 */
} gsweep;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gray) == 0xc0 && __builtin_offsetof(gray, a) == 0x30 && __builtin_offsetof(gray, hit) == 0x48 &&
               __builtin_offsetof(gray, v) == 0x5c && __builtin_offsetof(gray, n) == 0x80 && __builtin_offsetof(gray, kind) == 0xb1 &&
               __builtin_offsetof(gray, idx) == 0xbc, "gray");
_Static_assert(__builtin_offsetof(gray, unit) == 0x18 && __builtin_offsetof(gray, len) == 0x28 && __builtin_offsetof(gray, unit_ok) == 0x2c &&
               __builtin_offsetof(gray, len_ok) == 0x2d && __builtin_offsetof(gray, d) == 0x8c && __builtin_offsetof(gray, center) == 0x94 &&
               __builtin_offsetof(gray, mark) == 0xb0, "gray (casts)");
_Static_assert(sizeof(gsweep) == 0x6c && __builtin_offsetof(gsweep, r) == 0x30 && __builtin_offsetof(gsweep, res) == 0x54, "gsweep");
_Static_assert(__builtin_offsetof(gsweep, unit) == 0x18 && __builtin_offsetof(gsweep, ud) == 0x24 && __builtin_offsetof(gsweep, len) == 0x28 &&
               __builtin_offsetof(gsweep, unit_ok) == 0x2c && __builtin_offsetof(gsweep, ud_ok) == 0x2e &&
               __builtin_offsetof(gsweep, push) == 0x60, "gsweep (casts)");
#endif

typedef struct gactmove_refs {            /* its inputs (retail addresses in the comments; the meshes: g_gobj's GP_MESH
                                           * pool, its live list .data 0x559ef0) */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const float *down;                    /* 0x5677cc (.data) the ground probe: 0, −50, 0 (passed by address) */
    const int32_t *busy_a, *busy_b;       /* 0x5a1d38 / 0x5a1d3c (their sum non-zero: no edge guard) */
} gactmove_refs;
extern gactmove_refs g_gactmove;
typedef struct gactmove_calls {           /* the unported callees, one per retail call site (rhost: retail call gates; every
                                           * site at the entry ESP − 0x24C: sub esp 0x23C, push ebp, edi, ebx, esi) */
    uint8_t (*tri)(const float *from, const float *dir, const float *v0, const float *v1, const float *v2, float *t,
                   float *u, float *v);                               /* 0x44b0cb → 0x4e8140 (ray_tri, ported; cdecl; AL) */
    /* the AniScript's start / step (gmotion.c; default: the port; rhost gives each its entry context) */
    void (*mot_fall_start)(void *mot, gplayer *a, int32_t k);         /* 0x44b49f → 0x405d30 (thiscall, retn 8) */
    void (*mot_land2_run)(void *mot, gplayer *a);                     /* 0x44b539 → 0x404790 (thiscall, retn 4) */
    void (*mot_land_start)(void *mot, gplayer *a, int32_t k);         /* 0x44b54e → 0x405d30 */
} gactmove_calls;
extern gactmove_calls g_gactmove_calls;
#ifdef DE_GAME_YSF
typedef struct yactmove_refs {
    const uint8_t *whole;                 /* 0x594761 */
    const int32_t *busy;                  /* 0x5948a0 [2] */
    gplayer *const *player;               /* 0x5945dc */
    const uint32_t *equip;                /* 0x5c4324 the equipment's flags */
    const int32_t *boss_on;               /* 0x5c5678 */
    void *ci_cos, *ci_sin;                /* .text 0x5453c0 __CIcos, 0x545290 __CIsin (st0 in, st0 out) */
} yactmove_refs;
extern yactmove_refs g_yactmove;
#endif

float actor_fall_curve(float vy);                     /* FUN_00434b60 (cdecl; st0) */
float actor_sqrt(const float *x);                     /* FUN_00402460 (cdecl; st0) */
uint8_t actor_vec3_eq(const float *a, const float *b);   /* FUN_00449780 (cdecl; AL) */
int32_t mot_value(const gchan *m);                    /* FUN_00448ca0 (thiscall) */
gray *ray_init(gray *r, const float *from, const float *dir);   /* FUN_00429160 (thiscall, retn 8) */
gsweep *sweep_init(gsweep *s, const float *from, const float *move, float r);   /* FUN_004497c0 (thiscall, retn 0Ch) */
void actor_move(gplayer *a);                          /* FUN_0044a810 (thiscall) */
