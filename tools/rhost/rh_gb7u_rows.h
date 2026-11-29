/* rh_gb7u_rows.h — the hook rows of GoBoss7 (Galba-Roa): the update 0x4831c0 and its helpers (src/gboss7.c): { name, VA, the bytes the function pops
 * (stdcall / thiscall), 0 }. Included by rh_hooks.c before its row enum (GB7U_N rows from H_GB7U_FIRST), dispatched by
 * rep_gb7u (rh_gb7u.inc, by VA) and parsed by rhost.py (rowset_hooks(): the names join REPLACE_HOOKS). Replace mode, entry
 * hooks. A row with VA 0 is skipped. */
#pragma once
#include "rh_msvccrt_rows.h"   /* mc_row */

static const mc_row GB7U_ROWS[] = {
    { "gb7u_none", 0x0u, 0, 0 },   /* placeholder (VA 0: never installed) */
};
#define GB7U_N ((int)(sizeof GB7U_ROWS / sizeof *GB7U_ROWS))
