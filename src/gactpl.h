/* gactpl.h — GoActor's callees of states 0 / 1 (gactor.c): the player's death 0x44ecf0 (state 0 below 1 HP: the game
 * over 100 frames in, or script flag 78's revival), its life 0x452550 and state 1's 0x452680 (the input slot into the AI's
 * request fields, then the player state 0x450ad0, gplstate.c); state 1's death 0x44d0e0 (effects, blood, pickups,
 * the fade, the kill). Retail globals behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "gregion.h"
#include "gframe.h"
#include "rcursor.h"

typedef struct gactpl_refs {              /* their inputs (retail addresses in the comments) */
    int32_t *flags;                       /* 0x579ac8 [0x180] the scripts' global flags (gaistep.h): 78 (0x579c00) set revives
                                           * the player, clearing 101 (a boss fight) and 75 */
    const int32_t *in_idx;                /* 0x5db224 the current input slot … */
    const ginput *in_slots;               /* 0x5db228 [2] */
    gplayer *const *player;               /* 0x578a80 */
    const int32_t *busy_a, *busy_b;       /* 0x5a1d38 / 0x5a1d3c (0x452550: their sum non-zero, no input; 0x452680: busy_a) */
    const rcursor *cursor;                /* 0x578c18 (mouse 1: the cursor's angle steers) */
    const int32_t *drops, *drops_b;       /* .rdata 0x531048 / 0x53100c [15] state 1's death's pickup ids (_b: kinds 0xA1, 0x8C) */
} gactpl_refs;
extern gactpl_refs g_gactpl;

typedef void gactpl_state_fn(gplayer *a, float ang, int32_t wheel, int32_t mouse, int32_t k);   /* 0x450ad0 (thiscall, retn
                                           * 10h: the angle, the wheel, two bytes as dwords) */
typedef struct gactpl_calls {             /* the unported callees, and the ported ones whose gates need their context (rhost),
                                           * one per retail call site */
    void (*game_over)(void);              /* 0x44edbe → 0x437790 (gplitem.c game_over; its entry: 0x44ecf0's − 8) */
    void (*stats)(void);                  /* 0x44ed26 → 0x42ecf0 (pstats.c ps_update; its entry: 0x44ecf0's − 8) */
    int32_t (*mot_first)(gchan *c, gplayer *a);   /* 0x44eda4 → 0x404790 (gmotion.c mot_step; its entry: − 0xC) */
    int32_t (*mot)(gchan *c, gplayer *a);         /* 0x44edca → 0x404790 (− 0xC) */
    void (*state)(gplayer *a, float ang, int32_t wheel, int32_t mouse, int32_t k);               /* 0x452669 → 0x450ad0 (gplstate.c pl_state; rhost: its entry, 0x452550's − 0x18 − 0x14) */
    void (*state1)(gplayer *a, float ang, int32_t wheel, int32_t mouse, int32_t k);              /* 0x45271b → 0x450ad0 (pl_state; 0x452680's − 8 − 0x14) */
    /* 0x44d0e0 (sub esp, 28h; esi, edi: its calls at entry − 0x30) */
    void *(*fx_a)(int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, const void *stats,
                  float d, float e, int32_t f, int32_t g, int32_t h);   /* 0x44d224 → 0x429a20 (geffect.c fx_spawn) */
    void *(*fx_b)(int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, const void *stats,
                  float d, float e, int32_t f, int32_t g, int32_t h);   /* 0x44d29c → 0x429a20 */
    uint8_t (*blood)(uint32_t n, uint32_t rgb, int32_t step, int32_t life, float lo, float hi, const float *at, float r,
                     int32_t keep, int32_t white);   /* 0x44d2e8 → 0x4aaa60 (gxxnew.c xx_blood) */
} gactpl_calls;
extern gactpl_calls g_gactpl_calls;

void player_die(gplayer *a);              /* FUN_0044ecf0 (thiscall) */
void player_live(gplayer *a);             /* FUN_00452550 (thiscall; retail's EAX — 0x450ad0's — unread) */
void player_live1(gplayer *a);            /* FUN_00452680 (thiscall; EAX likewise) */
void actor_die1(gplayer *a);              /* FUN_0044d0e0 (thiscall; EAX unread) */
