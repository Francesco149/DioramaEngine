/* genemy_b.h — per-enemy AI routines of GoActor (each one kind's AI state, thiscall on the actor; the template state's
 * update calls it, gactor.c g_actor_shells: named here by that actor state, the enemy record = the state − 3). Each:
 * nothing while +0x590; AI state 0 inits (0x4540b0 + the record's parameters), 1 idles (0x455c10), 2 acts on the
 * target's distance (gai.unk_6bc) and direction (gai.vec), others by kind. Retail globals behind pointers; tools/rhost
 * binds them (g_view: rview.h). */
#pragma once
#include <stdint.h>
#include "gregion.h"

typedef struct genemy_b_refs {            /* their inputs (retail addresses in the comments) */
    const uint32_t *equip_flags;          /* 0x579a0c (gupdate.h): bit 11 calms state 39's enemy */
} genemy_b_refs;
extern genemy_b_refs g_genemy_b;

void enemy_ai14(gplayer *a);              /* FUN_00461520 (thiscall) */
void enemy_ai15(gplayer *a);              /* FUN_00461850 (thiscall) */
void enemy_ai16(gplayer *a);              /* FUN_00461b30 (thiscall) */
void enemy_ai17(gplayer *a);              /* FUN_00461d80 (thiscall) */
void enemy_ai31(gplayer *a);              /* FUN_00466890 (thiscall) */
void enemy_ai32(gplayer *a);              /* FUN_00466d70 (thiscall) */
void enemy_ai36(gplayer *a);              /* FUN_004675c0 (thiscall) */
void enemy_ai39(gplayer *a);              /* FUN_004680e0 (thiscall) */
void enemy_ai44(gplayer *a);              /* FUN_00469480 (thiscall) */
