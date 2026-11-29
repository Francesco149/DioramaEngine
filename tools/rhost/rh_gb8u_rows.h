/* rh_gb8u_rows.h — the hook rows of GoBoss8 (the Ark): the update 0x48ce10 and its combat helpers (src/gboss8.c): { name, VA, the bytes the function pops
 * (stdcall / thiscall), 0 }. Included by rh_hooks.c before its row enum (GB8U_N rows from H_GB8U_FIRST), dispatched by
 * rep_gb8u (rh_gb8u.inc, by VA) and parsed by rhost.py (rowset_hooks(): the names join REPLACE_HOOKS). Replace mode, entry
 * hooks. A row with VA 0 is skipped. */
#pragma once
#include "rh_msvccrt_rows.h"   /* mc_row */

static const mc_row GB8U_ROWS[] = {
    { "gb8u_none", 0x0u, 0, 0 },   /* placeholder (VA 0: never installed) */
};
#define GB8U_N ((int)(sizeof GB8U_ROWS / sizeof *GB8U_ROWS))
