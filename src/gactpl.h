/* gactpl.h — GoActor's player-side callees of states 0 / 1 (gactor.c): the player's death 0x44ecf0 (state 0 below 1 HP:
 * the game over 100 frames in, or script flag 78's revival), its life 0x452550 and state 1's 0x452680 (the input slot into
 * the AI's request fields, then the player state 0x450ad0 — unported, a gate). Retail globals behind pointers; tools/rhost
 * binds them. */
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
} gactpl_refs;
extern gactpl_refs g_gactpl;

typedef void gactpl_state_fn(gplayer *a, float ang, int32_t wheel, int32_t mouse, int32_t k);   /* 0x450ad0 (thiscall, retn
                                           * 10h: the angle, the wheel, two bytes as dwords) */
typedef struct gactpl_calls {             /* the unported callees, and the ported ones whose gates need their context (rhost),
                                           * one per retail call site */
    void (*game_over)(void);              /* 0x44edbe → 0x437790 (the game-over window; 0x44ecf0's entry − 4) */
    void (*stats)(void);                  /* 0x44ed26 → 0x42ecf0 (pstats.c ps_update; its entry: 0x44ecf0's − 8) */
    int32_t (*mot_first)(gchan *c, gplayer *a);   /* 0x44eda4 → 0x404790 (gmotion.c mot_step; its entry: − 0xC) */
    int32_t (*mot)(gchan *c, gplayer *a);         /* 0x44edca → 0x404790 (− 0xC) */
    gactpl_state_fn *state;               /* 0x452669 → 0x450ad0 (0x452550's entry − 0x18) */
    gactpl_state_fn *state1;              /* 0x45271b → 0x450ad0 (0x452680's entry − 8) */
} gactpl_calls;
extern gactpl_calls g_gactpl_calls;

void player_die(gplayer *a);              /* FUN_0044ecf0 (thiscall) */
void player_live(gplayer *a);             /* FUN_00452550 (thiscall; retail's EAX — 0x450ad0's — unread) */
void player_live1(gplayer *a);            /* FUN_00452680 (thiscall; EAX likewise) */
