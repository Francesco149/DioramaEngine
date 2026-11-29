/* rh_gb8a_rows.h — the hook rows of GoBoss8 (the Ark): the parts' AI 0x48b190, the signed random 0x429240, the fsin / fcos
 * thunks 0x487aa0 / 0x487ab0 (src/gboss8a.c): { name, VA, the bytes the function pops (stdcall / thiscall), 1 = returns
 * st0 (fret) }. Included by rh_hooks.c before its row enum (GB8A_N rows from H_GB8A_FIRST), dispatched by rep_gb8a
 * (rh_gb8a.inc, by VA) and parsed by rhost.py (rowset_hooks(): the names join REPLACE_HOOKS). Replace mode, entry hooks. */
#pragma once
#include "rh_msvccrt_rows.h"   /* mc_row */

static const mc_row GB8A_ROWS[] = {
    { "boss8_ai", 0x48b190u, 0, 0 },        /* thiscall (the update 0x48ce10's +0x1ac) */
    { "rand_sym", 0x429240u, 0, 1 },        /* cdecl (float); st0 */
    { "boss8_fsin", 0x487aa0u, 4, 1 },      /* stdcall, retn 4; st0 */
    { "boss8_fcos", 0x487ab0u, 4, 1 },
};
#define GB8A_N ((int)(sizeof GB8A_ROWS / sizeof *GB8A_ROWS))
