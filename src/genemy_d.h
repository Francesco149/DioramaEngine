/* genemy_d.h — per-enemy AI routines of GoActor, group D (each one kind's AI state, thiscall on the actor; the template
 * state's update calls it, gactor.c g_actor_shells: named here by that actor state, the enemy record = the state − 3).
 * Each: nothing while +0x590; most run the AI state (0 inits: 0x4540b0 + the record, 1 idles: 0x455c10, 2 acts on the
 * target's distance gai.unk_6bc and direction gai.vec) and, in their attack motion (7) at fixed frames (gai.frames),
 * spawn a projectile GoXx (0x4b1fd0) or an effect (0x429a20, placed by 0x4283c0 — ported here). Retail globals behind
 * pointers (also gai.h g_gai.player 0x578a80, gupdate.h g_identity 0x569ae0); the unported callees one pointer per call
 * site; tools/rhost binds both (rh_enemy_d.inc). */
#pragma once
#include <stdint.h>
#include "gregion.h"
#include "rfx.h"

typedef struct genemy_d_refs {            /* the function statics (retail addresses in the comments) */
    uint32_t *fx3_once;                   /* 0x5a0a5c 0x45e990's guard: bit 0 once fx3_scale is set */
    float *fx3_scale;                     /* 0x5a0a50 [3] its effect's scale (0.8 each) */
    uint32_t *fx26_once;                  /* 0x5a0a7c 0x464c50's guard: bit 0 once fx26_scale is set */
    float *fx26_scale;                    /* 0x5a0a70 [3] its effect's scale (0.4 each) */
} genemy_d_refs;
extern genemy_d_refs g_genemy_d;

typedef void *ged_fx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f,
                        const void *g, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (cdecl, 12
                                           * arguments: an effect; EAX the GoEffect or NULL) */
typedef void *ged_xx_fn(gplayer *owner, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz,
                        float f10, float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17,
                        float f18, float f19, float f20, float f21, float f22);   /* 0x4b1fd0 (cdecl, 22 arguments: a
                                           * GoXx from them as its 26-dword spec, 0x4b1a10; EAX unread here) */
typedef void ged_se_fn(int32_t id, const float *at);   /* 0x4432f0 (cdecl: a sound at a point) */

typedef struct genemy_d_calls {           /* the unported callees, one per retail call site (rhost: retail call gates; the
                                           * frame: the routine's entry ESP − it = the ESP before the site's argument
                                           * pushes) */
    ged_fx_fn *fx3;                       /* 0x45ea63 → 0x429a20 (fx_spawn, ported; frame 0x2c) */
    ged_xx_fn *xx7;                       /* 0x45f887 → 0x4b1fd0 (xx_projectile, ported; 0x14) */
    ged_se_fn *se9a;                      /* 0x4602af → 0x4432f0 (gs_play_at, ported; 0x54) */
    ged_se_fn *se9b;                      /* 0x4602ba → 0x4432f0 (gs_play_at, ported; 0x5c: 0x4602af's two arguments
                                           * still pushed) */
    ged_fx_fn *fx9;                       /* 0x460444 → 0x429a20 (fx_spawn, ported; 0x54) */
    ged_se_fn *se10;                      /* 0x46089c → 0x4432f0 (gs_play_at, ported; 0x18) */
    ged_xx_fn *xx10;                      /* 0x460913 → 0x4b1fd0 (xx_projectile, ported; 0x18: its arguments
                                           * over 0x46089c's) */
    ged_xx_fn *xx21;                      /* 0x46364a → 0x4b1fd0 (xx_projectile, ported; 0x1c) */
    ged_fx_fn *fx26;                      /* 0x464f45 → 0x429a20 (fx_spawn, ported; 0x54) */
    ged_xx_fn *xx30;                      /* 0x46675d → 0x4b1fd0 (xx_projectile, ported; 0x2c) */
    ged_xx_fn *xx35;                      /* 0x467491 → 0x4b1fd0 (xx_projectile, ported; 0x24) */
    ged_xx_fn *xx42;                      /* 0x469365 → 0x4b1fd0 (xx_projectile, ported; 0x20) */
} genemy_d_calls;
extern genemy_d_calls g_genemy_d_calls;

void enemy_ai3(gplayer *a);               /* FUN_0045e990 (thiscall) */
void enemy_ai7(gplayer *a);               /* FUN_0045f660 (thiscall) */
void enemy_ai9(gplayer *a);               /* FUN_00460260 (thiscall) */
void enemy_ai10(gplayer *a);              /* FUN_004605f0 (thiscall) */
void enemy_ai21(gplayer *a);              /* FUN_004632e0 (thiscall) */
void enemy_ai26(gplayer *a);              /* FUN_00464c50 (thiscall) */
void enemy_ai30(gplayer *a);              /* FUN_004663c0 (thiscall) */
void enemy_ai35(gplayer *a);              /* FUN_00467250 (thiscall) */
void enemy_ai42(gplayer *a);              /* FUN_00469210 (thiscall) */
uint8_t fx_attach(geffect *fx, const void *parent, const float *at, const float *rot, const float *scale,
                  uint8_t attach);        /* FUN_004283c0 (thiscall on the effect, retn 14h; AL attach) */
