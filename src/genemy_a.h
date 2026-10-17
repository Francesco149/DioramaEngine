/* genemy_a.h — per-enemy AI routines of GoActor, group A: each is one enemy kind's AI state (thiscall on the actor), called
 * by its template state (gactor.c's shells, named here by the shell's state index) through a gate. All run the AI's state
 * (gai.state): 0 init (0x4540b0 + the kind's record), 1 idle (0x455c10) or alerted, 2 the kind's engagement — sub actions
 * in unk_690 (2 / 0x10 / 0x20 / 0x400 / 0x800: 0x454e90's event mask) timed by unk_694, unk_680 a cooldown (0x454f10 counts
 * both down). Nothing runs while gplayer.unk_590 is set. Retail globals behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "gregion.h"

typedef struct genemy_a_refs {            /* their other inputs (retail addresses in the comments) */
    const uint32_t *equip_flags;          /* 0x579a0c (gupdate.h's): bit 11 (0x800) calms kind 55 (its attack sub 0x20, not
                                           * 0x800; no alert by distance) */
    int32_t *boss_on;                     /* 0x579c5c a boss fight (gcams_refs.boss_on; 0x45f270's init sets it) */
} genemy_a_refs;
extern genemy_a_refs g_genemy_a;

void enemy5_ai(gplayer *a);               /* FUN_0045f270 (thiscall) */
void enemy11_ai(gplayer *a);              /* FUN_00460a30 (thiscall) */
void enemy50_ai(gplayer *a);              /* FUN_00457400 (thiscall) */
void enemy51_ai(gplayer *a);              /* FUN_004578f0 (thiscall) */
void enemy52_ai(gplayer *a);              /* FUN_00457b00 (thiscall) */
void enemy55_ai(gplayer *a);              /* FUN_00457e70 (thiscall) */
void enemy60_ai(gplayer *a);              /* FUN_004587d0 (thiscall) */
