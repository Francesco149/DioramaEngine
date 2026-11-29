/* rh_gb7u_rows.h — the hook rows of GoBoss7 (Galba-Roa): the update 0x4831c0 and its helpers (src/gboss7.c): { name, VA, the
 * bytes the function pops (stdcall / thiscall), 0 }. Included by rh_hooks.c before its row enum (GB7U_N rows from
 * H_GB7U_FIRST), dispatched by rep_gb7u (rh_gb7u.inc, by VA) and parsed by rhost.py (rowset_hooks(): the names join
 * REPLACE_HOOKS). Replace mode, entry hooks. The fsin / fcos thunks return st0 (the 4th field 1 = fret). */
#pragma once
#include "rh_msvccrt_rows.h"   /* mc_row */

static const mc_row GB7U_ROWS[] = {
    { "boss7_update", 0x4831c0u, 0, 0 },    /* vtable 0x532950 slot 2 (the object loop's gate) */
    { "boss7_think", 0x482e50u, 0, 0 },
    { "boss7_leap", 0x482c80u, 0, 0 },
    { "boss7_shot", 0x481f50u, 0, 0 },
    { "boss7_near", 0x482ab0u, 0, 0 },
    { "boss7_melt", 0x481e50u, 0, 0 },      /* cdecl */
    { "boss7_hier", 0x481de0u, 0, 0 },      /* cdecl */
    { "boss7_fsin", 0x481db0u, 4, 1 },      /* stdcall, st0 */
    { "boss7_fcos", 0x481dc0u, 4, 1 },
    { "mat_rot_axis", 0x4200d0u, 0, 0 },    /* cdecl */
};
#define GB7U_N ((int)(sizeof GB7U_ROWS / sizeof *GB7U_ROWS))
