/* genemy_f.h — per-enemy AI routines of GoActor, group F (each one kind's AI state, thiscall on the actor; the template
 * state's update calls it, gactor.c g_actor_shells: named here by that actor state, the enemy record = the state − 3).
 * Bosses with a HUD bar (59 / 70 the spinners, 68 / 41 the summoners, 69 / 28 the wardens of kind 36), the thrown
 * ones (18 the homing bomb, 29 the thrower), 47 Kishcarin (its falling rocks), 46 Majunun (its beams, quakes and
 * rings) and 37 the spinning fire-thrower, the stand-ins that swap themselves for their successor (38, 45: by the
 * equipment flag bit 8), 49 the healer. They spawn actors (0x453e80: a child of the actor at an offset, AI state 4),
 * projectiles (0x4b1fd0), effects (0x429a20), particles (0x4a7dd0) and sounds (0x4432f0: gsound.h gs_play_at), aim
 * throws (0x41fdc0) and turn vectors (0x41f8a0): all but the sounds unported, one pointer per retail call site. Retail
 * globals behind pointers (also gai.h g_gai.player 0x578a80, rhud.h g_hud.objs 0x567700, gobj.h g_gobj's actor pool
 * and kinds 0x578bf0); tools/rhost binds both (rh_enemy_f.inc). */
#pragma once
#include <stdint.h>
#include "gregion.h"
#include "genemy_d.h"
#include "gxxnew.h"

typedef struct genemy_f_refs {            /* their other inputs (retail addresses in the comments) */
    const uint32_t *equip_flags;          /* 0x579a0c (gupdate.h's): bit 8 (0x100) — set: 38 swaps itself for kind 0x38,
                                           * clear: 45 for kind 0x31 (each unless in motion 7) */
    int32_t *boss_on;                     /* 0x579c5c a boss fight (the bosses' state 0 sets it) */
    const int32_t *difficulty;            /* 0x579c2c pstate.difficulty (49's odds and its heal's terms, by it) */
    const float *up;                      /* 0x569a88 [3] (.data: 0, 1, 0) */
    uint32_t *fx68_once;                  /* 0x5a0a4c 0x45d3d0's guard: bit 0 once fx68_scale is set */
    float *fx68_scale;                    /* 0x5a0a40 [3] its landing effects' scale (7.5 each) */
    uint32_t *off29_once;                 /* 0x5a0a8c 0x465eb0's guard: bit 0 once off29 is set */
    float *off29;                         /* 0x5a0a80 [3] its child's offset (0, 0.5, 0) */
    float *shake_amp;                     /* 0x579960 [3] gvisit.shake_amp (0x462250's blast: 0.2, 0.2, 0) */
    int32_t *shake_n;                     /* 0x579978 gvisit.unk_978: frames of shake (… 8) */
    uint32_t *fx41_once;                  /* 0x5a0a9c 0x468910's guard: bit 0 once fx41_scale is set */
    float *fx41_scale;                    /* 0x5a0a90 [3] its landing effects' scale (7.5 each) */
    uint32_t *fx46_once;                  /* 0x5a0ac0 0x469bb0's guard: bit 0 once fx46_scale is set, bit 1 light46 */
    float *fx46_scale;                    /* 0x5a0ab4 [3] its sub-4 effect's scale (0.4 each) */
    gxx_lightrec *light46;                /* .data 0x567e30 its spin's light keys (a, b 1.25 / 2.25 / 1.25, 3 + 3 frames,
                                           * light 1, no loop: set once) */
    float *blur, *blur_rate;              /* 0x579950 / 0x579954 the radial blur (gupdate.h) */
} genemy_f_refs;
extern genemy_f_refs g_genemy_f;

typedef void gef_turn_fn(float *out, const float *from, const float *v, const float *to, float max);   /* 0x41f8a0
                                           * (cdecl: v turned toward to − from by at most max — __CIacos) */
typedef uint8_t gef_aim_fn(float *out, float speed, float g, const float *from, const float *to, uint8_t high);
                                          /* 0x41fdc0 (cdecl; AL: reachable): the launch direction from → to at
                                           * speed under gravity g (the high arc or not; __CIasin, 0x41f8a0) */
typedef gplayer *gef_spawn_fn(gplayer *a, int32_t kind, float x, float y, float z, uint32_t level);   /* 0x453e80
                                           * (thiscall, retn 14h; EAX the child or NULL): an actor of kind at a's point
                                           * + (x, y, z), the level's stats (0x42f5e0), parent a, AI state 4 */
typedef void *gef_pt_fn(uint32_t n, int32_t tex, uint32_t rgba, int32_t add, int32_t e, int32_t f, const float *pos,
                        float size, float g, float h, float i, int32_t j);   /* 0x4a7dd0 (cdecl, 12 arguments: n
                                           * particles; EAX unread) */
typedef void gef_beams_fn(uint32_t n, gplayer *a, float f);   /* 0x4a96e0 (cdecl; n homing beams — GoXx sub 2, 0x4a89f0 —
                                           * at the n nearest live kind-13 actors from a; both callers push a third
                                           * argument, a float 0, that it never reads) */
typedef int32_t gef_start_fn(gchan *c, gplayer *a, int32_t k);   /* gmotion.h mot_start (the port; rhost: its entry
                                           * context GC_MSTART) */

typedef struct genemy_f_calls {           /* the unported callees, one per retail call site (rhost: retail call gates; the
                                           * frame: the routine's entry ESP − it = the ESP before the site's argument
                                           * pushes) */
    gef_turn_fn *turn59;                  /* 0x458560 → 0x41f8a0 (frame 0x38) */
    ged_xx_fn *xx59;                      /* 0x458638 → 0x4b1fd0 (xx_projectile, ported; 0x38: its arguments
                                           * over 0x458560's) */
    ged_fx_fn *fx68a;                     /* 0x45d50a → 0x429a20 (fx_spawn, ported; 0x3c) */
    ged_fx_fn *fx68b;                     /* 0x45d55c → 0x429a20 (fx_spawn, ported; 0x3c) */
    gef_spawn_fn *sp68a;                  /* 0x45d659 → 0x453e80 (0x3c) */
    gef_spawn_fn *sp68b;                  /* 0x45d822 → 0x453e80 (0x3c) */
    gef_spawn_fn *sp68c;                  /* 0x45d86f → 0x453e80 (0x3c) */
    ged_xx_fn *xx68a;                     /* 0x45d975 → 0x4b1fd0 (xx_projectile, ported; 0x3c) */
    ged_xx_fn *xx68b;                     /* 0x45da9e → 0x4b1fd0 (xx_projectile, ported; 0x3c) */
    gef_spawn_fn *sp69;                   /* 0x45dd77 → 0x453e80 (0x28) */
    ged_se_fn *se69;                      /* 0x45e0ae → 0x4432f0 (gs_play_at, ported; 0x28) */
    ged_xx_fn *xx69;                      /* 0x45e136 → 0x4b1fd0 (xx_projectile, ported; 0x28: its arguments
                                           * over 0x45e0ae's) */
    gef_turn_fn *turn70;                  /* 0x45e700 → 0x41f8a0 (0x38) */
    ged_xx_fn *xx70;                      /* 0x45e7d8 → 0x4b1fd0 (xx_projectile, ported; 0x38) */
    gef_aim_fn *aim18;                    /* 0x462476 → 0x41fdc0 (0x130) */
    gef_pt_fn *pt18a;                     /* 0x462662 → 0x4a7dd0 (xx_dust, ported; 0x130) */
    gef_pt_fn *pt18b;                     /* 0x462a15 → 0x4a7dd0 (xx_dust, ported; 0x130) */
    ged_fx_fn *fx18;                      /* 0x462add → 0x429a20 (fx_spawn, ported; 0x130; phase 2's and 3's blast) */
    gef_spawn_fn *sp28;                   /* 0x465917 → 0x453e80 (0x28) */
    ged_se_fn *se28;                      /* 0x465c4e → 0x4432f0 (gs_play_at, ported; 0x28) */
    ged_xx_fn *xx28;                      /* 0x465cd6 → 0x4b1fd0 (xx_projectile, ported; 0x28) */
    gef_spawn_fn *sp29;                   /* 0x465f8d → 0x453e80 (0x24) */
    gef_aim_fn *aim29;                    /* 0x466113 → 0x41fdc0 (0x24) */
    gef_spawn_fn *sp38;                   /* 0x467d75 → 0x453e80 (0x14) */
    gef_spawn_fn *sp45;                   /* 0x469757 → 0x453e80 (0xf0) */
    ged_xx_fn *xx49;                      /* 0x46c16c → 0x4b1fd0 (xx_projectile, ported; 0x2c) */
    ged_fx_fn *fx41a;                     /* 0x468a4a → 0x429a20 (fx_spawn, ported; 0x3c) */
    ged_fx_fn *fx41b;                     /* 0x468a9c → 0x429a20 (fx_spawn, ported; 0x3c) */
    gef_spawn_fn *sp41a;                  /* 0x468b99 → 0x453e80 (0x3c) */
    gef_spawn_fn *sp41b;                  /* 0x468d62 → 0x453e80 (0x3c) */
    gef_spawn_fn *sp41c;                  /* 0x468daf → 0x453e80 (0x3c) */
    ged_xx_fn *xx41a;                     /* 0x468eb5 → 0x4b1fd0 (xx_projectile, ported; 0x3c) */
    ged_xx_fn *xx41b;                     /* 0x468fde → 0x4b1fd0 (xx_projectile, ported; 0x3c) */
    ged_se_fn *se37;                      /* 0x467b52 → 0x4432f0 (gs_play_at, ported; 0x18) */
    ged_xx_fn *xx37;                      /* 0x467bc9 → 0x4b1fd0 (xx_projectile, ported; 0x18: its arguments over
                                           * 0x467b52's) */
    ged_fx_fn *fx47;                      /* 0x46b27a → 0x429a20 (fx_spawn, ported; 0x118) */
    ged_xx_fn *xx47;                      /* 0x46b5ce → 0x4b1fd0 (xx_projectile, ported; 0x118: its arguments over
                                           * 0x4039a0's) */
    /* the ported motion start's calls (not gates: its entry context — 0x4696d0's entry ESP − 0xfc) */
    gef_start_fn *start45a;               /* 0x469890 → 0x405d30 (thiscall on the channel, retn 8) */
    gef_start_fn *start45b;               /* 0x4698b3 → 0x405d30 */
    /* 0x469bb0's (Majunun; frame 0x130: push −1 / SEH / fs:0, sub 110h, ebx, ebp, esi, edi, cookie) */
    ged_fx_fn *fx46a;                     /* 0x469df0 → 0x429a20 (fx_spawn, ported) */
    ged_fx_fn *fx46b[8];                  /* 0x46a04a 0x46a115 0x46a1da 0x46a2ab 0x46a367 0x46a43e 0x46a50f 0x46a5e0 → 0x429a20 */
    ged_fx_fn *fx46c;                     /* 0x46a825 → 0x429a20 */
    gef_beams_fn *beams46;                /* 0x46a97a → 0x4a96e0 (gxxnew.c xx_homing_shots) */
    ged_xx_fn *xx46a;                     /* 0x46ab37 → 0x4b1fd0 (xx_projectile, ported; its arguments over 0x46aabe's) */
    ged_xx_fn *xx46b;                     /* 0x46ad30 → 0x4b1fd0 (xx_projectile, ported; its arguments over 0x4039a0's) */
} genemy_f_calls;
extern genemy_f_calls g_genemy_f_calls;

void enemy_ai59(gplayer *a);              /* FUN_00458170 (thiscall) */
void enemy_ai68(gplayer *a);              /* FUN_0045d3d0 (thiscall) */
void enemy_ai41(gplayer *a);              /* FUN_00468910 (thiscall) */
void enemy_ai69(gplayer *a);              /* FUN_0045dc50 (thiscall) */
void enemy_ai70(gplayer *a);              /* FUN_0045e310 (thiscall) */
void enemy_ai18(gplayer *a);              /* FUN_00462250 (thiscall) */
void enemy_ai27(gplayer *a);              /* FUN_00465160 (thiscall) */
void enemy_ai28(gplayer *a);              /* FUN_004657f0 (thiscall) */
void enemy_ai29(gplayer *a);              /* FUN_00465eb0 (thiscall) */
void enemy_ai37(gplayer *a);              /* FUN_004678b0 (thiscall) */
void enemy_ai38(gplayer *a);              /* FUN_00467d10 (thiscall) */
void enemy_ai45(gplayer *a);              /* FUN_004696d0 (thiscall) */
void enemy_ai46(gplayer *a);              /* FUN_00469bb0 (thiscall) */
void enemy_ai47(gplayer *a);              /* FUN_0046af10 (thiscall) */
void enemy_ai49(gplayer *a);              /* FUN_0046b910 (thiscall) */
