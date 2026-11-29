/* genemy_e.h — per-enemy AI routines of GoActor, group E (each one kind's AI state, thiscall on the actor; the template
 * state's update calls it, gactor.c g_actor_shells: named here by that actor state, the enemy record = the state − 3).
 * Each: nothing while +0x590. Among them a bomb (33), a spinner (48), two thieves (8: gold, 64: Emel), a hopper (4), a
 * spawner of kind 35 (22), a spawner of four kinds (23), and the three heads (65, 66, 67) a boss body (0x458ab0) moves
 * between seven formations. Retail globals behind pointers (also gai.h g_gai, genemy_c.h g_genemy_c, gobj.h g_gobj,
 * rview.h g_view); the unported callees one pointer per call site; tools/rhost binds both (rh_enemy_e.inc). */
#pragma once
#include <stdint.h>
#include "gregion.h"
#include "rfx.h"

typedef struct genemy_e_refs {            /* their inputs (retail addresses in the comments) */
    uint32_t *fx33_once;                  /* 0x5a09ec 0x455d20's guard: bit 0 once fx33_scale is set */
    float *fx33_scale;                    /* 0x5a09e0 [3] its blast's scale (2.3 each) */
    uint32_t *fx48_once;                  /* 0x5a09fc 0x455f70's guard */
    float *fx48_at;                       /* 0x5a09f0 [3] its effect's offset on the actor's matrix (0, 0.65, 0) */
    uint32_t *fx65_once;                  /* 0x5a0a1c 0x45beb0's guard */
    float *fx65_scale;                    /* 0x5a0a10 [3] its rise's effect scale (0.8 each) */
    uint32_t *fx66_once;                  /* 0x5a0a2c 0x45c560's */
    float *fx66_scale;                    /* 0x5a0a20 [3] */
    uint32_t *fx67_once;                  /* 0x5a0a3c 0x45cc60's */
    float *fx67_scale;                    /* 0x5a0a30 [3] */
    uint32_t *fx4_once;                   /* 0x5a0a6c 0x45ee60's */
    float *fx4_scale;                     /* 0x5a0a60 [3] its landing effect's scale (1.5 each) */
    const int32_t *formation;             /* 0x57a13c the heads' formation 0..6 (0x458ab0 cycles it, genemy_h.c through this
                                           * pointer; 6: no turn attack) */
    const int32_t *sword;                 /* 0x579c48 pstate.sword: the heads' DEF 999 unless it is 2 / 1 / 0 */
    const int32_t *item81;                /* 0x579c0c pstate.count[81]: 0x463c50's spawn table */
} genemy_e_refs;
extern genemy_e_refs g_genemy_e;

typedef struct gee_xspec {                /* 0x4ae9d0's spec (13 dwords: copied to GoXx +0x160, sub 10) */
    float pos[3];                         /* +0x00 */
    float f3;                             /* +0x0C */
    float ang;                            /* +0x10 */
    float f5, f6, f7;                     /* +0x14 */
    gplayer *owner;                       /* +0x20 */
    uint32_t atk_id;                      /* +0x24 */
    int32_t i10, i11, i12;                /* +0x28 */
} gee_xspec;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gee_xspec) == 0x34 && __builtin_offsetof(gee_xspec, owner) == 0x20, "gee_xspec");
#endif

typedef void *gee_fx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f,
                        const void *g, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (cdecl, 12
                                           * arguments: an effect; EAX the GoEffect or NULL) */
typedef void gee_se_fn(int32_t id, const float *at);   /* 0x4432f0 (cdecl: a sound at a point) */
typedef void gee_se2_fn(int32_t id, int32_t b);        /* 0x4432a0 (cdecl: a sound effect) */
typedef uint8_t gee_blood_fn(uint32_t kind, uint32_t rgb, int32_t a3, int32_t a4, float a5, float a6, const float *at,
                             float a8, int32_t a9, int32_t a10);   /* 0x4aaa60 (cdecl; a9, a10 char; AL unread) */
typedef gplayer *gee_spawn_fn(gplayer *a, int32_t kind, float dx, float dy, float dz, uint32_t level);   /* 0x453e80
                                           * (thiscall on the parent, retn 14h: an actor of kind at its point + d, its
                                           * stats at level (0x42f5e0), AI state 4 riding it; EAX unread) */
typedef void *gee_xxnew_fn(void *o);      /* 0x4a12e0 (thiscall: GoXx's constructor; EAX o) */
typedef void *gee_xxset_fn(void *xx, const gee_xspec *s);   /* 0x4ae9d0 (thiscall, retn 4: sub 10 from the spec) */
typedef void *gee_xx_fn(gplayer *owner, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz,
                        float f10, float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17,
                        float f18, float f19, float f20, float f21, float f22);   /* 0x4b1fd0 (cdecl, 22 arguments; EAX
                                           * unread) */
typedef void gee_stats_fn(gplayer *a, uint32_t rec, uint32_t level);   /* 0x42f5e0 (cdecl) */

typedef struct genemy_e_calls {           /* the unported callees, one per retail call site (rhost: retail call gates; the
                                           * frame: the routine's entry ESP − it = the ESP before the site's argument
                                           * pushes) */
    gee_se_fn *se33;                      /* 0x455de9 → 0x4432f0 (gs_play_at, ported; frame 0x28) */
    gee_fx_fn *fx33;                      /* 0x455e79 → 0x429a20 (fx_spawn, ported; 0x28) */
    gee_blood_fn *blood33;                /* 0x455eab → 0x4aaa60 (xx_blood, ported; 0x28) */
    gee_se_fn *se48;                      /* 0x456095 → 0x4432f0 (gs_play_at, ported; 0x50) */
    gee_fx_fn *fx48;                      /* 0x456119 → 0x429a20 (fx_spawn, ported; 0x50) */
    gee_se2_fn *se64;                     /* 0x45b6ac → 0x4432a0 (gs_play, ported; 0x34) */
    gee_fx_fn *fx64;                      /* 0x45b795 → 0x429a20 (fx_spawn, ported; 0x34) */
    gee_fx_fn *fx65a;                     /* 0x45c1b9 → 0x429a20 (fx_spawn, ported; 0x48) */
    gee_fx_fn *fx65b;                     /* 0x45c2a5 → 0x429a20 (fx_spawn, ported; 0x48) */
    gee_se_fn *se65;                      /* 0x45c2ba → 0x4432f0 (gs_play_at, ported; 0x78: 0x45c2a5's 12 arguments
                                           * still pushed) */
    gee_fx_fn *fx65c;                     /* 0x45c372 → 0x429a20 (fx_spawn, ported; 0x48) */
    gee_fx_fn *fx66a;                     /* 0x45c85e → 0x429a20 (fx_spawn, ported; 0x70) */
    gee_xxnew_fn *xxnew66;                /* 0x45c8fd → 0x4a12e0 (xx_new, ported; 0x70) */
    gee_xxset_fn *xxset66;                /* 0x45c9a3 → 0x4ae9d0 (xx_blow_setup, ported; 0x70) */
    gee_se_fn *se66;                      /* 0x45c9b7 → 0x4432f0 (gs_play_at, ported; 0x70) */
    gee_fx_fn *fx66c;                     /* 0x45ca70 → 0x429a20 (fx_spawn, ported; 0x70) */
    gee_fx_fn *fx67a;                     /* 0x45cf4b → 0x429a20 (fx_spawn, ported; 0x38) */
    gee_se_fn *se67;                      /* 0x45d04c → 0x4432f0 (gs_play_at, ported; 0x38) */
    gee_xx_fn *xx67;                      /* 0x45d113 → 0x4b1fd0 (xx_projectile, ported; 0x38: the sound's slot and
                                           * 0x4039a0's two arguments overlaid by its 22) */
    gee_fx_fn *fx67c;                     /* 0x45d1dd → 0x429a20 (fx_spawn, ported; 0x38) */
    gee_fx_fn *fx4;                       /* 0x45ef91 → 0x429a20 (fx_spawn, ported; 0x30) */
    gee_se2_fn *se8;                      /* 0x45fa5c → 0x4432a0 (gs_play, ported; 0x34) */
    gee_fx_fn *fx8;                       /* 0x45fb45 → 0x429a20 (fx_spawn, ported; 0x34) */
    gee_spawn_fn *spawn22;                /* 0x463a82 → 0x453e80 (0xe8) */
    gee_spawn_fn *spawn23a;               /* 0x46410c → 0x453e80 (0x24; kind 0x2b) */
    gee_spawn_fn *spawn23b;               /* 0x46413b → 0x453e80 (0x24; 0x2a) */
    gee_spawn_fn *spawn23c;               /* 0x46416a → 0x453e80 (0x24; 0x1c) */
    gee_spawn_fn *spawn23d;               /* 0x464199 → 0x453e80 (0x24; 0x2a) */
    gee_spawn_fn *spawn23e;               /* 0x4641cc → 0x453e80 (0x24; 0x3d) */
    /* the enemy stats' port, reaching its own gates (rhost: its entry context — the routine's entry ESP − the depth) */
    gee_stats_fn *stats65;                /* 0x45bf24 → 0x42f5e0 (depth 0x58) */
    gee_stats_fn *stats66;                /* 0x45c5c2 → 0x42f5e0 (0x80) */
    gee_stats_fn *stats67;                /* 0x45ccc1 → 0x42f5e0 (0x48) */
} genemy_e_calls;
extern genemy_e_calls g_genemy_e_calls;

void enemy_ai4(gplayer *a);               /* FUN_0045ee60 (thiscall) */
void enemy_ai8(gplayer *a);               /* FUN_0045fa20 (thiscall) */
void enemy_ai22(gplayer *a);              /* FUN_00463770 (thiscall) */
void enemy_ai23(gplayer *a);              /* FUN_00463c50 (thiscall) */
void enemy_ai33(gplayer *a);              /* FUN_00455d20 (thiscall) */
void enemy_ai48(gplayer *a);              /* FUN_00455f70 (thiscall) */
void enemy_ai64(gplayer *a);              /* FUN_0045b670 (thiscall) */
void enemy_ai65(gplayer *a);              /* FUN_0045beb0 (thiscall) */
void enemy_ai66(gplayer *a);              /* FUN_0045c560 (thiscall) */
void enemy_ai67(gplayer *a);              /* FUN_0045cc60 (thiscall) */
