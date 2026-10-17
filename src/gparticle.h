/* gparticle.h — GoParticle's step (retail 0x42a760, thiscall on its system +0x160, the particle; GoParticle's update 0x48ff70
 * calls it first): the hold and the life (left) counted down on a whole sub-step, the fade-out (its effect's or parent's
 * stop, the hit record freed), the definition's curves at the age (0x427b90; flags bit 0 all of them, bit 1 their first two
 * keys inline but the alpha's and the scales', bit 2 the speed, colours and scales only): the speed and scales as factors
 * about 1 (0x426c50), the two colours (vertex 0's d0 / d1; the alpha less the fade, or the parent's), the turn and spin
 * rates; unpaused: the spin, the turn (vec_turn 0x427b10, also a random jitter), the move along dir × speed and the gravity;
 * its transform (scale × yaw-pitch-roll + pos, then its effect's, or its parent's — whole, translation, or its rotation at
 * the effect's position; bit 2: the translation × the effect's) into the particle's +0x60; homing at the parent (definition
 * +0x8C1: dir turned to it, moved toward it, or blended); a model's animation time and uv scroll; the texture frame; the
 * children by the definition's 8 templates (0x42a370); the respawn (flag 0x800); dead at 0; drawing: the frustum (or the
 * parent's culling), a type-0 record (the actor draw 0x429a00) keyed by the texture and the eye distance, its shadow — the
 * decal (0x431990) or, after a ray down (0x429160, 0x437bd0) finding ground that faces up, the shadow (0x426b50).
 * Retail globals behind pointers (also pacer.h g_pacer_cfg, rview.h g_view, geffect.h g_fxnew, ractor.h g_models, rfx.h
 * g_imgtex); the ported callees whose gates need their entry context one pointer per retail call site; tools/rhost binds
 * both (rh_gparticle.inc). */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "geffect.h"
#include "gregion.h"
#include "gshadow.h"

typedef struct ptcurve {                  /* a particle definition's curve (0x68 bytes; 17 from definition +0x194: 0x427b90) */
    uint32_t unk_00;
    uint32_t n;                           /* +0x04 keys: 1 constant, 2 linear (k[0].v → k[1].v over 0..1), more searched by t */
    struct { float t, v, inv; } k[8];     /* +0x08 t ascending, the value, 1 / (the next t − t) */
} ptcurve;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(ptcurve) == 0x68 && __builtin_offsetof(ptcurve, k[1].v) == 0x18, "ptcurve");
#endif
enum {                                    /* the curves by index (definition +0x194 + 0x68·i) */
    PTC_SPEED, PTC_ALPHA, PTC_R, PTC_G, PTC_B, PTC_R2, PTC_G2, PTC_B2, PTC_TURN, PTC_SPIN = PTC_TURN + 3, PTC_SCALE = PTC_SPIN + 3,
    PTC_N = PTC_SCALE + 3
};

typedef struct gpstep_refs {              /* its inputs (retail addresses in the comments) */
    const uint8_t *paused;                /* 0x577d07 */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step: the counters and the random parts run */
    const uint8_t *follow;                /* 0x578c00 a drawing sub-step */
    gplayer *const *subject;              /* 0x578a7c the camera's subject (the shadow's blob range is about it) */
    uint32_t *guard;                      /* 0x573540 the function's two statics' init bits (MSVC local statics) … */
    float *down10;                        /* 0x573534 [3] bit 0: (0, −10, 0), the ground ray */
    float *down1;                         /* 0x573528 [3] bit 1: (0, −1, 0), the ground's facing test */
    void (*cb)(drawrec *r, uint32_t arg); /* the record's callback: retail 0x429a00 (ractor.c actor_draw_cb) */
} gpstep_refs;
extern gpstep_refs g_gpstep;

typedef void gpstep_child_fn(geffect *fx, const gpsys *t, int32_t hold, const uint8_t *parent);   /* 0x42a370 (fx_child) */
typedef int32_t gpstep_shadow_fn(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind,
                                 const float *n, int32_t blob);                                     /* 0x426b50 (shadow_put) */
typedef struct gpstep_calls {             /* the ported callees whose gates need their entry context (rhost), one per retail call
                                           * site (0x42a760's body ESP: ((entry − 4) & ~15) − 0x244) */
    gpstep_child_fn *child_a;             /* 0x42bd00 → 0x42a370 (child kind 3 on the first step; its entry: body − 0x14) */
    gpstep_child_fn *child_b;             /* 0x42bd27 → 0x42a370 (kinds 0..2, kind 3's period) */
    gpstep_shadow_fn *shadow_a;           /* 0x42c711 → 0x426b50 (list 3: an opaque black shadow; its entry: body − 0x24) */
    gpstep_shadow_fn *shadow_b;           /* 0x42c748 → 0x426b50 (list 9) */
    gshadow_decal_fn *decal_a;            /* 0x42c787 → 0x431990 (list 3; its entry: body − 0x1C) */
    gshadow_decal_fn *decal_b;            /* 0x42c7af → 0x431990 (list 9) */
} gpstep_calls;
extern gpstep_calls g_gpstep_calls;

void particle_step(gpsys *s, void *p);    /* FUN_0042a760 (thiscall on p + 0x160, retn 4) */
float ptcurve_at(const ptcurve *c, float t);  /* FUN_00427b90 (cdecl; st0) */
float curve_scale(float x, float lo, float hi);   /* FUN_00426c50 (cdecl; st0): 0.5 → 1, up to 1 + (hi − lo) / 4, down to
                                           * its reciprocal */
uint32_t rgba_alpha_mul(uint32_t a, uint32_t b);   /* FUN_00427540 (cdecl; EAX): a's colour, its alpha × b's */
