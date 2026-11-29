/* genemy_h.h — per-enemy AI routines of GoActor, group H: 61, a boss body (actor kind 72, record 0x3a; Ernst, the Ark of
 * Napishtim after the lift, by the evidence: dashes, shots, homing bolts, three sword-keyed fairies, one healing him —
 * docs/game/bosses.md #15) — its three fairies are the heads 65 / 66 / 67 (kinds 76..78, genemy_e.c), whose
 * formation 0x57a13c it cycles every 300 frames of its region clock (gai.clock, +0x7C8); its dashes leave kind-72 ghosts
 * (AI state 4 of the same routine: a purple fade), its attacks are shots (0x4b1fd0), a ring of effects, homing bolts at
 * the players (gxxnew.c xx_homing_shots) and coloured lights (GoXx sub 20 from six function-static key records). Retail
 * globals behind pointers (also gai.h g_gai, gobj.h g_gobj); the callees that need a context under rhost one pointer per
 * call site; tools/rhost binds both (rh_enemy_h.inc). */
#pragma once
#include <stdint.h>
#include "genemy_e.h"
#include "gregion.h"
#include "gxxnew.h"

typedef struct genemy_h_refs {            /* retail addresses in the comments; the formation 0x57a13c is genemy_e.h's (the
                                           * heads read it) */
    int32_t *volley;                      /* 0x57a140 motion 301's ring count (0 as it starts, + 1 a ring) */
    int32_t *boss_on;                     /* 0x579c5c a boss fight */
    int32_t *boss_on2;                    /* 0x579c64 (set with it at state 0) */
    float *shake_amp;                     /* 0x579960 [3] gvisit.shake_amp */
    int32_t *shake_n;                     /* 0x579978 gvisit.unk_978: frames of shake */
    uint32_t *once;                       /* 0x5a0a0c the function statics' guard bits (1 the shot's origin, 2 / 4 / 8 / 0x10 /
                                           * 0x20 / 0x40 the light keys below) */
    float *shot_from;                     /* 0x5a0a00 [3] formation 6's shot origin (0, 1, −5) */
    gxx_lightrec *lt304a;                 /* .data 0x567de0 motion 304's light (the far roll) */
    gxx_lightrec *lt304b;                 /* .data 0x567d90 motion 304's light (the common roll) */
    gxx_lightrec *lt302;                  /* .data 0x567d40 */
    gxx_lightrec *lt303;                  /* .data 0x567cf0 */
    gxx_lightrec *lt300;                  /* .data 0x567ca0 */
    gxx_lightrec *lt301;                  /* .data 0x567c50 (its keys from the first ring's radius) */
} genemy_h_refs;
extern genemy_h_refs g_genemy_h;

typedef struct genemy_h_calls {           /* one per retail call site (rhost: the ported callees' entry contexts; the frame:
                                           * 0x458ab0 aligns ESP to 8 — every site pushes from its body ((entry − 4) & ~7) −
                                           * 0x84) */
    gee_fx_fn *fx_f6;                     /* 0x458c17 → 0x429a20 (fx_spawn, ported) */
    gee_xx_fn *xx_f6;                     /* 0x458e09 → 0x4b1fd0 (xx_projectile, ported; its 22 arguments over 0x4039a0's
                                           * two) */
    gee_spawn_fn *spawn_g;                /* 0x458fc8 → 0x453e80 (actor_spawn_child, ported; thiscall, retn 14h) */
    gee_stats_fn *stats;                  /* 0x45905a → 0x42f5e0 (enemy_stats, ported) */
    gee_spawn_fn *spawn_c;                /* 0x4592bd → 0x453e80 */
    gee_spawn_fn *spawn_r;                /* 0x45942d → 0x453e80 */
    gee_xx_fn *xx302;                     /* 0x45a22f → 0x4b1fd0 */
    gee_xx_fn *xx303;                     /* 0x45a3ec → 0x4b1fd0 */
    gee_fx_fn *fx301;                     /* 0x45a7bc → 0x429a20 */
} genemy_h_calls;
extern genemy_h_calls g_genemy_h_calls;

void enemy_ai61(gplayer *a);              /* FUN_00458ab0 (thiscall) */
