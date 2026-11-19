/* genemy.h — the per-enemy AI routines (genemy_a.c … genemy_f.c) by their retail VA: the template states (gactor.c
 * g_actor_shells) name each one's routine by VA; the port's own build calls it through this table. */
#pragma once
#include <stdint.h>
#include "gregion.h"

typedef void genemy_fn(gplayer *a);       /* thiscall on the actor */
typedef struct genemy_ent {
    uint32_t va;                          /* the routine's retail VA (sorted) */
    genemy_fn *fn;
} genemy_ent;
#define GENEMY_N 56
extern const genemy_ent g_enemy_ais[GENEMY_N];
const genemy_ent *enemy_ai_find(uint32_t va);   /* its entry, or NULL */
void enemy_ai_at(gplayer *a, uint32_t va);      /* the routine at va (gactor_calls.ai); none: nothing */
