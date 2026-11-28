/* genemy_g.h — per-enemy AI routines of GoActor, group G (each one kind's AI state, thiscall on the actor; the template
 * state's update calls it, gactor.c g_actor_shells: named here by that actor state, the enemy record = the state − 3).
 * 20: a chaser of record 0x11 that pounces (motion 7) when facing its target up close. Every callee is ported (gai.c,
 * crandom.c, crt.c, gmath.c), called directly: no calls struct. */
#pragma once
#include <stdint.h>
#include "gregion.h"

void enemy_ai20(gplayer *a);              /* FUN_00462f90 (thiscall) */
