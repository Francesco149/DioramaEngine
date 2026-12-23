/* gacttick.h — GoActor's whole-sub-step upkeep (0x44b810: ~73 of its states, 0x448f20's table, call it after the motion
 * step 0x44a810, the push-apart 0x44c4b0 and the hit test 0x46f0a0): the contacts' ages; the water (0x579944 == 1: a probe
 * up from the feet at the map's .z meshes — wading / under, a splash and its sound on a change, bubbles under, ripples and a
 * wake wading); the footsteps (0x44b710); the footprints (0x4aae70: on ground kind 8, or coloured a while after a GoXx
 * floor, the water or 0x579984); the alpha's fade; a push along the heading; a landing's dust; the tint's countdown. Retail
 * globals behind pointers; tools/rhost binds them (and runs the port behind an entry hook at the retail VA). */
#pragma once
#include <stdint.h>
#include "gregion.h"

typedef struct gstep_se {                 /* 8 bytes: a ground kind's footsteps (retail .data 0x55a260 [15]) */
    uint16_t se;                          /* +0 the first sound (0: silent) */
    uint16_t wait;                        /* +2 calls to the next step … */
    uint16_t wait1;                       /* +4 … while the sprite's motion is 1 */
    uint8_t rnd;                          /* +6 plus (random_u15() >> 9) mod this (0: none) */
    uint8_t mask;                         /* +7 the variants: step_n & this added to se */
} gstep_se;

typedef struct gact_tick_refs {           /* its inputs (retail addresses in the comments; also rlocus.h g_map_z 0x579944 and
                                           * rview.h g_view->yaw 0x5da660) */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    gplayer *const *player;               /* 0x578a80 (the heading's push is in view space for it) */
    const float *probe;                   /* 0x5677d8 (.data: 0, 50, 0) the water probe's ray */
    const float *fade;                    /* 0x579628 (rfx.h rflash.alpha) the transition's fade: a splash is heard below 0.8 … */
    const int32_t *ta_hold;               /* 0x579d1c (rhud.h) … if this, */
    const int32_t *hud_on;                /* 0x579cd0 (gupdate.h) … this, or another map than "s_05\s_0550\" (0x440b30) … */
    const int32_t *map;                   /* 0x579930 (gload.h gvisit.map) */
    const uint8_t *flash;                 /* 0x579984 (gvisit.unk_984, gxx.h's flash) set: ground kind 10, footprints for 2× it … */
    uint32_t *flash_rgb;                  /* 0x579988 … in this colour (0x40ff00; 0x101820 out of the water; a GoXx floor's) */
    const gstep_se *steps;                /* 0x55a260 [15] the footsteps by ground kind (0x44b710) */
    const int32_t *alt_steps;             /* 0x579c08 (script flag 80; the map load clears it): sounds from 0x2C up + 8 */
} gact_tick_refs;
extern gact_tick_refs g_gact_tick;
#ifdef DE_GAME_YSF
typedef struct gact_tick_yrefs {
    const int32_t *yaw_off;               /* 0x5c5900 the footprints without the view's yaw */
    uint8_t *flash_w;                     /* 0x5c4298 gact_tick_refs.flash, cleared */
} gact_tick_yrefs;
extern gact_tick_yrefs g_gact_tick_y;
#endif

typedef void *gact_fx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f,
                         const void *g, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (cdecl): an effect */
typedef struct gact_tick_calls {          /* the unported callees, one per retail call site (rhost: retail call gates) */
    gact_fx_fn *splash;                   /* 0x44babc → 0x429a20 (fx_spawn, ported; 166; the player's 156) */
    const void *(*map_find)(const char *name, int32_t slash);   /* 0x44baf0 → 0x440b30 (gscr_scene.c map_find, ported; cdecl:
                                           * a map record (232 bytes, its first word the index) or NULL) */
    void (*splash_se)(int32_t id, const float *pos);   /* 0x44bb13 → 0x4432f0 (gs_play_at, ported; cdecl: a sound at a
                                           * point; 48) */
    gact_fx_fn *bubble;                   /* 0x44bcad → 0x429a20 (fx_spawn, ported; 67) */
    gact_fx_fn *wade;                     /* 0x44be3a → 0x429a20 (fx_spawn, ported; 161, the player) */
    void (*wade_xform)(void *fx, const void *m, const float *a, const float *b, const float *c, int32_t d);   /* 0x44bf1c →
                                           * 0x4283c0 (fx_attach, ported; thiscall, retn 14h) */
    void (*ripple_ofs)(float *x, float *z, float lo, float hi);   /* 0x44bf41 → 0x449c30 (rand_ring_xz, ported; cdecl:
                                           * a random point, its radius from lo..hi) */
    void (*ripple)(const float *pos, float scale, int32_t flags);   /* 0x44bf82 → 0x43bcf0 (ripple_spawn, ported; cdecl) */
    void (*wake)(const float *pos, float scale, float angle, int32_t flags);   /* 0x44bfca →
                                           * 0x43bbc0 (ripple_spawn_turned, ported; cdecl) */
    void (*step)(gplayer *a, uint32_t kind);   /* 0x44c040 → 0x44b710 (act_step_se, ported; thiscall, retn 4) */
    void (*print)(int32_t foot, uint32_t rgba, float scale, const float *pos, float angle, int32_t g);   /* 0x44c185 →
                                           * 0x4aae70 (xx_footprint, ported; cdecl: a footprint) */
#ifdef DE_GAME_YSF
    void (*dust)(int32_t n, uint32_t rgba, int32_t add, const float *at, float size, float spread, float speed, float drag, int32_t under);   /* 0x430709 → 0x4e2fb0 (yxx_dust) */
#else
    void (*dust)(uint32_t a, int32_t b, int32_t c, int32_t d, int32_t e, int32_t f, const float *pos, float g, float h,
                 float i, float j, int32_t k);   /* 0x44c303 → 0x4a7dd0 (xx_dust, ported; cdecl) */
#endif
} gact_tick_calls;
extern gact_tick_calls g_gact_tick_calls;

void act_step_se(gplayer *a, uint32_t k); /* FUN_0044b710 (thiscall, retn 4): a footstep's sound (k: the ground kind, 0 its own) */
void act_tick(gplayer *a);                /* FUN_0044b810 (thiscall; retail's EAX — tint_n or 0 — read by none of its callers) */
