/* gactor.h — GoActor's per-state updates (the dispatcher 0x448f20, gdispatch.c, tail-jumps by +0x160 through the table
 * .data 0x567848, 74 states). Most states are one template (an enemy's update) that differs only in the enemy's AI routine:
 * on a whole unfrozen sub-step, a dying actor (hp < 1) runs its death (0x4556d0) and 0x404790; a live one its AI, 0x454f10
 * and 0x453b60 — or 0x44e4c0 while 0x579bf8 or (+0x3AC set, +0x16C bit 24 clear) out of the view cone (0x456380) —; then
 * both the motion 0x44a810, the push-apart 0x44c4b0, the players' hit test 0x46f0a0 and 0x44b810 (a non-whole sub-step:
 * the motion only); the camera's subject runs the environment (genv_update); drawing, it tail-calls the draw step 0x452c10.
 * Variants: no AI (AS_NOAI), and a prefix that hands the actor to state 1 while 0x579bf4 (AS_BF4) or 0x579c10 (AS_C10) is
 * 0. State 1 (0x44e870) is the template's NPC / player form. Retail globals behind pointers; tools/rhost binds them (and
 * runs each state's port behind an entry hook at its retail VA). */
#pragma once
#include <stdint.h>
#include "gregion.h"

enum { AS_STD, AS_NOAI, AS_BF4, AS_C10, AS_DIE1, AS_TURN0, AS_LIGHT, AS_HUD, AS_CLAMPZ, AS_SNAP8, AS_ZMIN, AS_FORMS };   /* AS_DIE1: AS_STD whose dying first sets
                                           * flags16c bit 0; AS_TURN0: AS_STD, then (unfrozen) yaw ↔ ai.turn0 by motion 7;
                                           * AS_LIGHT: AS_STD (an SEH frame, a cookie), then (unfrozen, drawing) point
                                           * light 1 at the actor (0x436240), the draw a call; AS_HUD: AS_BF4 whose
                                           * whole sub-step also feeds the boss bar (no parent +0x784, the HP changed:
                                           * hud_set, flags 6) and, while 0x579bf4, keeps y in −13.5 .. 5.75;
                                           * AS_CLAMPZ: AS_STD, then (unfrozen) during a boss fight (0x579c5c) z kept
                                           * in −4 .. 7.325; AS_SNAP8: AS_STD (the draw a call), then (unfrozen) the
                                           * yaw kept in ai.turn0, the yaw snapped to one of 8 steps for the
                                           * environment and the draw, and put back after them;
                                           * AS_ZMIN: AS_STD, then (unfrozen) during a boss fight z kept ≥ −2.75 */
typedef struct gactor_shell {             /* a template state: its retail VA, form, the AI routine it calls */
    uint8_t state;                        /* its index in .data 0x567848 */
    uint8_t kind;                         /* AS_* */
    uint32_t va;                          /* the state's update */
    uint32_t ai;                          /* the AI routine (thiscall; 0: none) */
} gactor_shell;
#define AS_N 70
extern const gactor_shell g_actor_shells[AS_N];
/* the template's rel32 call / tail-jmp sites by form (offsets from the state's VA, in order; 0-terminated): every callee
 * above, the environment's call and the draw's tail jmp (AS_BF4 / AS_C10: first the hand-over's jmp); the AI's call at
 * g_actor_ai_site[form] (0: none). tools/rhost checks each state's bytes against its form's reference with these. */
extern const uint16_t g_actor_sites[AS_FORMS][16];   /* uint16: AS_TURN0's draw jmp is at +0x10f, AS_SNAP8's call +0x2ac */
extern const uint8_t g_actor_ai_site[AS_FORMS];

typedef struct gactor_refs {              /* their inputs (retail addresses in the comments) */
    const uint8_t *paused;                /* 0x577d07 (state 1) */
    const uint8_t *paused2;               /* 0x577d06 (the template: also frozen while 0x5a1d3c) */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws */
    gplayer *const *players;              /* 0x578a80 [3] */
    gplayer *const *subject;              /* 0x578a7c the camera's subject */
    const int32_t *calm;                  /* 0x579bf8 non-zero: no AI (0x44e4c0 instead) */
    const int32_t *bf4;                   /* 0x579bf4 0: AS_BF4 states run state 1 */
    const int32_t *c10;                   /* 0x579c10 0: AS_C10 states run state 1 */
    const float *zero3;                   /* .rdata 0x537390 [3] zeros (state 0's push_v in mode 5, its effect's vector) */
    uint32_t *fx_guard;                   /* 0x5a09dc bit 0: state 0's effect scale set (a function static's guard) */
    float *fx_scale;                      /* 0x5a09d0 [3] 0.75 each */
    const int32_t *clamp_on;              /* 0x579ce4 non-zero: state 0 keeps the player inside … */
    const float *clamp;                   /* 0x5799bc [4] … min x, min z, max x, max z */
    uint32_t *light_once;                 /* 0x5a0ab0 bit 0: AS_LIGHT's colour set (a function static's guard) */
    float *light_rgba;                    /* 0x5a0aa0 [4] 0.25, 0.75, 0.25, 0 */
    struct rhud *hud;                     /* 0x567788 the boss bar's HUD object (AS_HUD; rhud.h hud_set) */
    const int32_t *boss_on;               /* 0x579c5c a boss fight (AS_CLAMPZ's / AS_ZMIN's clamp) */
    const int32_t *busy_a, *busy_b;       /* 0x5a1d38 / 0x5a1d3c (state 73: their sum non-zero, it faces the player) */
    const int32_t *face_on;               /* 0x579d14 (state 73, busy: non-zero faces the player; only read there) */
} gactor_refs;
extern gactor_refs g_gactor;
typedef struct gactor_calls {             /* the callees, one pointer per call (rhost: each port at the entry a retail call
                                           * would give it; the template's call sites are at fixed offsets from each state's VA) */
    void (*dying)(gplayer *a);            /* → 0x4556d0 (gaistep.c ai_die; thiscall) */
    void (*sub870)(void *o, gplayer *a);  /* → 0x404790 (gmotion.c mot_step; thiscall, ECX = a + 0x870) */
    int (*in_cone)(const float *pos, float r);   /* → 0x456380 (rview.c view_sees; cdecl, AL) */
    void (*ai)(gplayer *a, uint32_t va);  /* → the state's AI (thiscall; genemy.c enemy_ai_at: the routine by VA) */
    void (*u454f10)(gplayer *a);          /* → 0x454f10 (gaistep.c ai_prestep; thiscall) */
    void (*u453b60)(gplayer *a);          /* → 0x453b60 (gactidle.c act_ai_move) */
    void (*idle)(gplayer *a);             /* → 0x44e4c0 (gactidle.c act_idle); state 1 (not the first player): the same */
    void (*move)(gplayer *a);             /* the motion step (gactmove.c actor_move; rhost: its entry context) */
    void (*push)(gplayer *a);             /* the push-apart (gactpush.c act_push) */
    int32_t (*hit)(int32_t players, void *o, const float *at, float r);   /* → 0x46f0a0 (cdecl) */
    void (*u44b810)(gplayer *a);          /* the upkeep (gacttick.c act_tick; rhost: its entry context) */
    void (*draw)(gplayer *a);             /* the draw step (gactdraw.c actor_draw_step; a tail call; state 0: a call) */
    void (*state1)(gplayer *a);           /* AS_BF4's tail call → 0x44e870 (actor_state1, while unported callers) */
    void (*dying1)(gplayer *a);           /* state 1's → 0x44d0e0 (gactpl.c actor_die1) */
    void (*player1)(gplayer *a);          /* state 1, the first player: → 0x452680 (gactpl.c player_live1) */
    void (*dying0)(gplayer *a);           /* state 0 (the player): → 0x44ecf0 (gactpl.c player_die; thiscall) */
    void (*alive0)(gplayer *a);           /* → 0x452550 (gactpl.c player_live) */
    void (*land)(gplayer *a, int32_t k);  /* → 0x44b710 (gacttick.c act_step_se; thiscall, 1 argument: +0x584) */
    void *(*effect)(int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, void *stats,
                    float d, float e, int32_t f, int32_t g, int32_t h);   /* 0x45299d → 0x429a20 (fx_spawn, ported;
                                                                           * state 0's; cdecl, 12 arguments) */
    void (*env)(void);                    /* the camera's subject: the environment (gregion.c genv_update; rhost: its entry
                                           * context) */
    void (*light)(int32_t k, const float *pos, const float *rgba, float a, float b);   /* AS_LIGHT's → 0x436240 (rscene.c
                                           * rs_light_set, ported; cdecl, 5 arguments) */
} gactor_calls;
extern gactor_calls g_gactor_calls;

void actor_shell(gplayer *a, uint32_t k); /* g_actor_shells[k]'s update (thiscall at its VA; FUN_ citations in gactor.c) */
void actor_state1(gplayer *a);            /* FUN_0044e870 (thiscall: state 1) */
void actor_state0(gplayer *a);            /* FUN_00452730 (thiscall: state 0, the player) */
void actor_state73(gplayer *a);           /* FUN_0044e520 (thiscall: state 73, Olha on Moon Beach; a /GS cookie) */
