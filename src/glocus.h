/* glocus.h — the sword attacks' objects the AniScript makes (gmotobj.h): GoLocusSword's virtual update 0x48dfd0 (the trail's
 * key frames advanced by its effect's rates and held by a hit stop, its fade-out, its matrix on the owner's sprite, the tip
 * of its hit volume swept along the key frames' point and tested on whole sub-steps — in its frame window a ray from the
 * owner to the tip that hits a wall sparks (0x4aa130) and once pushes the owner off it —, the drifting sparks along the tip
 * in the operands' frame window, two draw records for its draw 0x48de70) with its key point 0x4ba760, the spark burst
 * 0x4aa130 and its random chord 0x4def10; GoXx sub 11's set-up 0x4b0680 (an aimed blow that chains through up to 20
 * targets — actors and the bosses' parts near a point 2 ahead (both offsets by the cosine: quirk) —, each next one the
 * nearest unvisited, with two sub-13 bolts; no target: two bolts thrown ahead, a fixed aim) with its ground probe 0x4afa30
 * and its records' order 0x4ae7f0. Retail globals behind pointers (also gmotobj.h glocus / gmo_aim_spec, rlocus.h
 * g_items52 / g_map_z, pacer.h g_pacer_cfg, rview.h g_view, rscene.h g_rspecial, rfx.h g_imgtex, rtext.h g_cos256,
 * crandom.h g_crandom, geffect.h g_fxnew.xx_live, pstats.h g_ps_update.sword_lv, gobj.h's pools); the callees with gates
 * one pointer per call site; tools/rhost binds both (rh_glocus.inc). */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "gmotobj.h"
#include "gxx.h"
#include "rlocus.h"

typedef struct gxx_aim_rec {              /* 28 bytes: a sub-11 target (0x4b0680 on its stack, then its new[] block) */
    void *obj;                            /* +0x00 the actor / the boss's part */
    float pos[3];                         /* +0x04 its position (dwords) */
    uint32_t id;                          /* +0x10 its id (+0x14; the update drops a record whose object's id changed) */
    uint32_t visits;                      /* +0x14 the chain's picks so far (the order's first key; 0 in the block; the
                                           * update: 5 at a hit, counted down — the chain ends at its last record's 0) */
    int32_t dist;                         /* +0x18 (int)(100 × the squared distance to the chain's last point), INT_MAX at
                                           * that point (the second key; 0 in the block; the update: 1 once it has
                                           * scattered a gone target's record) */
} gxx_aim_rec;

typedef struct gxx_aim {                  /* GoXx sub 11 (+0x160; the update 0x4b1350: gbolt.c xx_aim_update) */
    uint32_t n;                           /* +0x160 the chain's targets (the spec's d3, 1..20; 0: none found) */
    uint32_t cur;                         /* +0x164 the record it is at (gdamage.c xx_aim) */
    gxx_aim_rec *recs;                    /* +0x168 new[] n records in the chain's order */
    struct gxx *bolt[2];                  /* +0x16C two sub-13 GoXx (held) — with no target none kept */
    uint32_t cool;                        /* +0x174 the update: whole sub-steps before a bolt may branch again (3) */
    uint32_t delay;                       /* +0x178 the spec's d5 */
    uint8_t ground;                       /* +0x17C the update: the ground probe's hit at its point (0x4afa30) */
    uint8_t fixed;                        /* +0x17D the spec's d4 bit 0; no target: 1 — its aim the angle (xx_aim) */
    uint8_t unk_17e[2];
    uint32_t frames;                      /* +0x180 no target: 19 */
    float ang;                            /* +0x184 no target: the heading */
    float dir[3];                         /* +0x188 no target: (fcos, 0, fsin) of it */
} gxx_aim;

typedef struct gxx_bolt_spec {            /* 17 dwords: 0x4afb30's (sub 13: gbolt.c xx_bolt_setup) as 0x4b0680 / sub 13 fill it */
    float a[3];                           /* +0x00 its start: the sub-11 GoXx's point */
    float b[3];                           /* +0x0C its end */
    float w0, w1;                         /* +0x18 the widths at the ends (0.25 / 0.05; the third sword from level 4: 0.5 / 0.1) */
    int32_t segs;                         /* +0x20 segments (25; no target 12; a branch the parent's i34) */
    float f24;                            /* +0x24 0.15 (a branch 0.1; unread by 0x4afb30) */
    int32_t i28;                          /* +0x28 the life: whole sub-steps (30; a branch 20) */
    int32_t i2c;                          /* +0x2C branches to throw (0; no target 1 or 2, a draw; a branch 0) */
    float f30;                            /* +0x30 the branches' reach × (1; no target 0.75) */
    int32_t i34;                          /* +0x34 the branches' segments (7; no target 5) */
    uint8_t unk_38[4];
    uint8_t b3c;                          /* +0x3C kept: no life count, every segment hidden until the trail pushes it (1;
                                           * no target 0) */
    uint8_t ground;                       /* +0x3D every segment's draw pass (gbolt.h gxx_bolt_seg.dim): no target the
                                           * ground probe's hit (0x4afa30); a branch its segment's */
    uint8_t unk_3e[2];
    uint32_t tex;                         /* +0x40 image texture 26 */
} gxx_bolt_spec;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gxx_aim_rec) == 0x1c && __builtin_offsetof(gxx_aim_rec, visits) == 0x14, "gxx_aim_rec");
_Static_assert(__builtin_offsetof(gxx_aim, recs) == 0x8 && __builtin_offsetof(gxx_aim, delay) == 0x18 &&
               __builtin_offsetof(gxx_aim, fixed) == 0x1d && __builtin_offsetof(gxx_aim, ang) == 0x24 &&
               __builtin_offsetof(gxx_aim, dir) == 0x28 && sizeof(gxx_aim) == 0x34 &&
               __builtin_offsetof(gxx_aim, cool) == 0x14 && __builtin_offsetof(gxx_aim, ground) == 0x1c, "gxx_aim");
_Static_assert(sizeof(gxx_bolt_spec) == 0x44 && __builtin_offsetof(gxx_bolt_spec, segs) == 0x20 &&
               __builtin_offsetof(gxx_bolt_spec, b3c) == 0x3c && __builtin_offsetof(gxx_bolt_spec, tex) == 0x40, "gxx_bolt_spec");
#endif

typedef struct glocus_refs {              /* retail addresses in the comments */
    const uint8_t *paused;                /* 0x577d07 the update is frozen */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws */
    void (*cb)(drawrec *r, uint32_t arg); /* the records' callback: retail 0x48de70 (rlocus.c locus_draw) */
    const int32_t *boss4_slots;           /* .rdata 0x534d3c [3] (0, 1, 13): the fourth boss's parts 0x4b0680 tests */
    uint32_t *ground_guard;               /* 0x5b907c bit 0: 0x4afa30's static ray set (a function static's guard) */
    float *ground_down;                   /* 0x5b9070 [3] (0, −10.25, 0) */
#ifdef DE_GAME_YSF
    struct gplayer *const *player;        /* 0x5945dc */
    const uint32_t *boosts;               /* 0x5c5cfc bit 0 (STR): the player's sword leaves sparks */
#endif
} glocus_refs;
extern glocus_refs g_glocus;

typedef int32_t glocus_hit_fn(int32_t players, void *src, const float *at, float r);   /* 0x46f0a0 (ghit.c hit_test) */
typedef void glocus_bolt_fn(gxx *x, const gxx_bolt_spec *s);   /* 0x4afb30 (thiscall, retn 4: sub 13) */
typedef struct glocus_calls {             /* one per retail call site (rhost: retail call gates; frame: the function's entry ESP
                                           * − it = the ESP before the site's argument pushes) */
#ifdef DE_GAME_YSF
    void (*sparks)(const float *at, float width, const float *axis, float ang, float lo, float hi);   /* 0x4b3476 -> 0x4e8f20 (spark_burst:
                                           * two of texture 26, step 1, 20) */
#endif
    glocus_hit_fn *hit;                   /* 0x48e462 → 0x46f0a0 (ported: hit_test; rhost: its entry = 0x48dfd0's body
                                           * ((entry − 4) & ~0xF) − 0x234, − 0x14) */
    glocus_bolt_fn *bolt_ahead;           /* 0x4b0fd7 → 0x4afb30 (no target; ported: gbolt.c xx_bolt_setup, no gate) */
    glocus_bolt_fn *bolt_chain;           /* 0x4b1312 → 0x4afb30 (the targets' path; the same) */
} glocus_calls;
extern glocus_calls g_glocus_calls;

void locus_update(glocus *l);             /* FUN_0048dfd0 (thiscall: GoLocusSword's virtual update) */
float *locus_key(const ritem52 *it, float *out, float frame, float scale);   /* FUN_004ba760 (thiscall, retn 0Ch; EAX out) */
void spark_burst(uint32_t n, int32_t step, int32_t m, int32_t tex, float width, const float *at, const float *axis, float ang,
                 float lo, float hi);     /* FUN_004aa130 (cdecl, 10; EAX unread) */
void rand_chord(float *out, const float *axis, float ang);   /* FUN_004def10 (cdecl; EAX unread) */
void xx_aim_setup(gxx *x, const gmo_aim_spec *s);   /* FUN_004b0680 (thiscall, retn 4: sub 11; EAX unread) */
uint8_t aim_ground(const float *p);       /* FUN_004afa30 (cdecl; AL) */
int aim_rank(const void *a, const void *b);   /* FUN_004ae7f0 (cdecl: crt_qsort's order of gxx_aim_rec) */
