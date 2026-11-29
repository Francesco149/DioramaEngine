/* gbolt.h — Ericcil's Lightning (the third sword's magic; the bolts' widths double from its level 4, the Thunder element):
 * GoXx sub 11's update 0x4b1350 (the chain set up by 0x4b0680, glocus.c xx_aim_setup: it walks its target records at 0.85
 * a whole sub-step, each one reached hit (0x46efb0 an actor / 0x46d370 a boss's part) and held 5, a gone one's point
 * scattered once; two held sub-13 bolts trail it, branching; with no target a fixed aim for 19: a ray along it hurts the
 * actors within 5 (0x4aec40, its ray-sphere test 0x4c6fd0, 0x46ca80, 0x46db80); a point light at it) with the trail's push
 * 0x4b0510, and GoXx sub 13 — a bolt: its set-up 0x4afb30 (a jagged, smoothed polyline from a to b, each segment drifting
 * by a turning angle 0x4af9b0), its update 0x4b00e0 (the drift, branches thrown off its middle third, the life) and its
 * record callback 0x4aed90 (a camera-facing strip on two layers: 6 the segments whose pass byte is set — sub 11's ground
 * probe hit at its point —, dimmed; 11 the rest).
 * Retail globals behind pointers (gxx.h g_gxx paused / whole / follow, rview.h g_view, rscene.h g_rspecial, pacer.h
 * g_pacer_cfg, rfx.h g_imgtex, rstate.h g_rs, rdevice.h g_rd, geffect.h g_fxnew.xx_live, gobj.h's pools); the ported
 * callees with retail call gates one pointer per call site; tools/rhost binds both (rh_gbolt.inc). */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "gactpush.h"
#include "ghit.h"
#include "glocus.h"
#include "gxx.h"

typedef struct gxx_bolt_seg {             /* 32 bytes: a segment (the set-up's new[] block, zeroed) */
    float pos[3];                         /* +0x00 */
    float vel[3];                         /* +0x0C its drift per frame: (fcos, 0, fsin) of the bolt's angle × 0.01 */
    float w;                              /* +0x18 the strip's half-width (w0 → w1 along it) */
    uint8_t off;                          /* +0x1C 1: not drawn, no branch (a kept bolt's all; the trail's push clears its
                                           * segment 0's) */
    uint8_t dim;                          /* +0x1D its draw pass: 1 the dimmed record (layer 6), 0 layer 11's */
    uint8_t unk_1e[2];
} gxx_bolt_seg;

typedef struct gxx_bolt {                 /* GoXx sub 13 (+0x160) */
    gxx_bolt_seg *segs;                   /* +0x160 new[] n segments */
    uint32_t n;                           /* +0x164 the spec's segs, 2 at least */
    int32_t life;                         /* +0x168 whole sub-steps left unless kept (dead below 0); its alpha below 12 */
    float scroll;                         /* +0x16C the strip's u: − 0.015 × the step each sub-step */
    uint32_t kids;                        /* +0x170 branches left to throw (one each 4th whole sub-step) */
    uint32_t cool;                        /* +0x174 whole sub-steps to the next branch (3) */
    int32_t kid_segs;                     /* +0x178 the branches' segments */
    float kid_scale;                      /* +0x17C the branches' reach × */
    uint8_t unk_180[4];
    uint32_t tex;                         /* +0x184 its texture (the batch key) */
    uint32_t keep;                        /* +0x188 non-zero: the life does not count (sub 11's held bolts until released) */
    float ang;                            /* +0x18C the drift's angle (random 0..2π) … */
    float turn;                           /* +0x190 … turned ± (0.45 .. 1.35) per segment drifted (±1) */
} gxx_bolt;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gxx_bolt_seg) == 32 && __builtin_offsetof(gxx_bolt_seg, w) == 0x18 &&
               __builtin_offsetof(gxx_bolt_seg, off) == 0x1c, "gxx_bolt_seg");
_Static_assert(__builtin_offsetof(gxx_bolt, life) == 0x8 && __builtin_offsetof(gxx_bolt, kids) == 0x10 &&
               __builtin_offsetof(gxx_bolt, kid_scale) == 0x1c && __builtin_offsetof(gxx_bolt, tex) == 0x24 &&
               __builtin_offsetof(gxx_bolt, keep) == 0x28 && __builtin_offsetof(gxx_bolt, turn) == 0x30, "gxx_bolt");
#endif

typedef struct gbolt_refs {               /* retail addresses in the comments */
    void (*cb_draw)(drawrec *r, uint32_t arg);   /* the records' callback: retail 0x4aed90 (ported: xx_bolt_draw) */
    uint32_t *light_guard;                /* 0x5b9090 bit 0: sub 11's light colour set (a function static's guard) */
    float *light_rgba;                    /* 0x5b9080 [4] (0.75, 0.75, 0, 0) */
} gbolt_refs;
extern gbolt_refs g_gbolt;

typedef struct gbolt_calls {              /* the ported callees with gates, one per retail call site (rhost: their entry ESP
                                           * pushed as a context) */
    int32_t (*hit_actor)(ghit_src *a, gplayer *t, int32_t exact);    /* 0x4b17f8 → 0x46efb0 (cdecl; sub 11's entry − 0x48) */
    int32_t (*hit_object)(ghit_src *a, ghit_tgt *t, int32_t exact);  /* 0x4b1806 → 0x46d370 (the same) */
    int32_t (*hurt)(ghit_src *a, gplayer *t, gcoll_hit *h);           /* 0x4aed70 → 0x46db80 (0x4aec40's entry − 0x50) */
} gbolt_calls;
extern gbolt_calls g_gbolt_calls;

void xx_aim_update(gxx *x);               /* FUN_004b1350 (thiscall: GoXx sub 11) */
void aim_sweep(gxx *x);                   /* FUN_004aec40 (thiscall: sub 11's fixed aim) */
uint8_t ray_sphere(float *out, const float *from, const float *dir, const float *c, float r);   /* FUN_004c6fd0 (cdecl; AL) */
void bolt_push(gxx *x, const float *p, uint8_t dim);   /* FUN_004b0510 (thiscall, retn 8; EAX unread) */
void bolt_drift(gxx *x, gxx_bolt_seg *g); /* FUN_004af9b0 (thiscall, retn 4) */
void xx_bolt_setup(gxx *x, const gxx_bolt_spec *s);   /* FUN_004afb30 (thiscall, retn 4: sub 13; EAX unread) */
void xx_bolt_update(gxx *x);              /* FUN_004b00e0 (thiscall: GoXx sub 13) */
void xx_bolt_draw(drawrec *r, gxx *x);    /* FUN_004aed90 (cdecl: sub 13's record callback; AL unread) */
