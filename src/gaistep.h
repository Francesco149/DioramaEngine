/* gaistep.h — GoActor's enemy AI frame around the per-kind routines (genemy_a.c / genemy_b.c): the pre-step the template
 * runs after each kind's AI (0x454f10: the vector and distance to the target, the distance from the spawn point, the AI's
 * states 1 idle / 2 engaged / 3 stunned with the sight and chase checks, the sub-action's event (0x454e90), the timers),
 * the hit reaction (0x454a00: the flash, the hit effects, at the death the burst, the drops, gold and Emel) and the death
 * (0x4556d0: the fade, then a boss kind's ending). Retail globals behind pointers; tools/rhost binds them
 * (rh_gaistep.inc: the call gates). */
#pragma once
#include <stdint.h>
#include "gregion.h"

typedef struct gaistep_refs {             /* their other inputs (retail addresses in the comments; also gai.h g_gai's player and
                                           * records, rview.h g_view->dir, rhud.h g_hud.objs[2], gobj.h g_gobj's actor pool and
                                           * counted) */
    const uint8_t *blood;                 /* 0x5676b3 the ini's BloodyEffectLevel (ghit.h): 0 no blood; above 1 the bosses bleed
                                           * too and an idle enemy sees a dead target */
    int32_t *flags;                       /* 0x579ac8 [0x180] the scripts' global flags (gmotion.h): the bosses' ends (GF_*) */
} gaistep_refs;
extern gaistep_refs g_gaistep;

enum {                                    /* the flags the deaths write (g_gaistep.flags index: retail address) */
    GF_BF4 = 75,                          /* 0x579bf4 (gactor.h bf4: 0 → the AS_BF4 states run state 1) */
    GF_BOSS_ON = 101,                     /* 0x579c5c a boss fight (genemy_a.h, gregion.h boss_on) */
    GF_END73A = 179, GF_END73B = 180,     /* 0x579d94 / 0x579d98 kind 73's end */
    GF_END72 = 255,                       /* 0x579ec4 kind 72's */
    GF_END16 = 257,                       /* 0x579ecc kinds 16, 70, 81 */
    GF_END39 = 260,                       /* 0x579ed8 kinds 39, 80 */
    GF_END52 = 263,                       /* 0x579ee4 kinds 52, 79 */
    GF_END58 = 266,                       /* 0x579ef0 kind 58 */
    GF_END57 = 338,                       /* 0x57a010 kind 57 */
};

typedef void *gaistep_fx_fn(int32_t id, const float *at, const float *rot, const float *scale, int32_t b, int32_t c,
                            const void *stats, float d, float e, int32_t f, int32_t g, int32_t h);   /* 0x429a20 (cdecl): an
                                           * effect */
typedef void gaistep_drop_fn(const int32_t *ids, uint32_t n, uint32_t count, const float *at, int32_t b, int32_t c,
                             int32_t d);  /* 0x4a87a0 (cdecl): `count` pickups of ids[0..n) at `at` (EAX unread) */
typedef uint8_t gaistep_blood_fn(uint32_t kind, uint32_t rgb, int32_t a3, int32_t a4, float a5, float a6, const float *at,
                                 float a8, int32_t a9, int32_t a10);   /* 0x4aaa60 (cdecl; a9, a10 char; AL unread) */
typedef void gaistep_se_fn(int32_t id, const float *at);   /* 0x4432f0 (cdecl): a sound effect at a point */
typedef void gaistep_hit_fn(gplayer *a, float lo, float hi);   /* 0x454a00 (thiscall, retn 8) */

typedef struct gaistep_calls {            /* the unported callees, one per retail call site (rhost: retail call gates). Frames:
                                           * ESP before the argument pushes, below the function's entry ESP */
    /* 0x454f10 (sub esp, 0ECh; esi pushed) */
    gaistep_se_fn *hit_se;                /* 0x454f51 → 0x4432f0 (gs_play_at, ported; 0x40, pos; frame 0xF0) */
    /* 0x454a00 (sub esp, 34h; ebx, esi, edi pushed) */
    gaistep_fx_fn *fx_dead;               /* 0x454b5f → 0x429a20 (fx_spawn, ported; 154; frame 0x40) */
    gaistep_fx_fn *fx_dead2;              /* 0x454b9b → 0x429a20 (fx_spawn, ported; 151; 0x40) */
    void (*burst)(int32_t a, uint32_t b, int32_t c, int32_t d, int32_t e, int32_t f, const float *at, float yaw, float g,
                  float h, float i);      /* 0x454bfa → 0x4ab970 (xx_puffs, ported; cdecl, 11; 0x40: its last three written
                                           * in place by `add esp, 24h` over the previous call's) */
    gaistep_drop_fn *drop;                /* 0x454ced → 0x4a87a0 (xx_pickups, ported; the loop's: 0x44, ebp
                                           * pushed) */
    gaistep_drop_fn *drop_extra;          /* 0x454d6d → 0x4a87a0 (xx_pickups, ported; 0x40) */
    gaistep_blood_fn *blood_dead;         /* 0x454dc7 → 0x4aaa60 (xx_blood, ported; 0x40) */
    uint8_t (*gold)(int32_t v);           /* 0x454dd6 → 0x46c880 (gold_add, ported; cdecl; 0x40) */
    uint8_t (*emel)(int32_t v);           /* 0x454de2 → 0x46c840 (emel_add, ported; cdecl; 0x44: 0x46c880's
                                           * argument not yet popped) */
    gaistep_fx_fn *fx;                    /* 0x454df8 → 0x429a20 (fx_spawn, ported; 151, alive; 0x40) */
    gaistep_blood_fn *blood;              /* 0x454e71 → 0x4aaa60 (xx_blood, ported; 0x40) */
    /* 0x4556d0 (push ecx; ebx, esi, edi pushed) */
    gaistep_se_fn *die_se;                /* 0x455758 → 0x4432f0 (gs_play_at, ported; 0x40, pos; 0x10) */
    void (*fx_free)(void *owner);         /* 0x455776 → 0x4286d0 (fx_end_owned, ported; cdecl: the effects riding
                                           * owner, a + 0x20; 0x10) */
    gaistep_se_fn *end_se;                /* 0x45597c → 0x4432f0 (gs_play_at, ported; kind 72: 0x50 at the player; 0x10) */
    void (*fx_free_n)(void *owner);       /* 0x455a62 → 0x4286d0 (fx_end_owned, ported; kind 72's loop: kinds
                                           * 76..78; 0x14, ebp pushed) */
    void (*end)(void);                    /* 0x455c0b → 0x437790 (gplitem.c game_over; a tail jmp: its entry ESP = 0x4556d0's) */
    /* the port's own, reaching gates (default: the port; rhost gives the callee its entry context) */
    gaistep_hit_fn *hit_p;                /* 0x454f46 (0x454f10) → 0x454a00 (two dwords: callee entry = entry − 0xFC) */
    gaistep_hit_fn *hit_d;                /* 0x45574d (0x4556d0) → 0x454a00 (two dwords: callee entry = entry − 0x1C) */
} gaistep_calls;
extern gaistep_calls g_gaistep_calls;

void ai_prestep(gplayer *a);              /* FUN_00454f10 (thiscall) */
void ai_event(gplayer *a, int32_t ev);    /* FUN_00454e90 (thiscall, retn 4) */
void ai_hit(gplayer *a, float lo, float hi);   /* FUN_00454a00 (thiscall, retn 8) */
void ai_die(gplayer *a);                  /* FUN_004556d0 (thiscall) */
void actors_fell(void);                   /* FUN_0042e590 (cdecl) */
