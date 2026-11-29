/* rh_gb8u_rows.h — the hook rows of GoBoss8 (the Ark): the update 0x48ce10 and its helpers (src/gboss8.c): { name, VA, the
 * bytes the function pops (stdcall / thiscall), 0 }. Included by rh_hooks.c before its row enum (GB8U_N rows from
 * H_GB8U_FIRST), dispatched by rep_gb8u (rh_gb8u.inc, by VA) and parsed by rhost.py (rowset_hooks(): the names join
 * REPLACE_HOOKS). Replace mode, entry hooks. */
#pragma once
#include "rh_msvccrt_rows.h"   /* mc_row */

static const mc_row GB8U_ROWS[] = {
    { "boss8_update", 0x48ce10u, 0, 0 },      /* vtable 0x53308c slot 2 (the objects' update gate) */
    { "boss8_orb_dead", 0x48a960u, 4, 0 },    /* thiscall, retn 4 */
    { "boss8_core_dead", 0x48acc0u, 4, 0 },   /* thiscall, retn 4 */
    { "boss8_beams", 0x48a1d0u, 0, 0 },
    { "boss8_floor", 0x48a570u, 0, 0 },
    { "boss8_beam", 0x48a720u, 0, 0 },
    { "boss8_spark", 0x487b00u, 0, 0 },       /* usercall EAX, cdecl */
    { "boss8_part_off", 0x487bb0u, 4, 0 },    /* thiscall, retn 4 */
};
#define GB8U_N ((int)(sizeof GB8U_ROWS / sizeof *GB8U_ROWS))
