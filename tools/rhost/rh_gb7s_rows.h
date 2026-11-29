/* rh_gb7s_rows.h — the hook rows of GoBoss7 (Galba-Roa): set-up, constructor / destructors, draw, script command (src/gboss7s.c): { name, VA, the bytes the function pops
 * (stdcall / thiscall), 0 }. Included by rh_hooks.c before its row enum (GB7S_N rows from H_GB7S_FIRST), dispatched by
 * rep_gb7s (rh_gb7s.inc, by VA) and parsed by rhost.py (rowset_hooks(): the names join REPLACE_HOOKS). Replace mode, entry
 * hooks. A row with VA 0 is skipped. */
#pragma once
#include "rh_msvccrt_rows.h"   /* mc_row */

static const mc_row GB7S_ROWS[] = {
    { "gb7s_none", 0x0u, 0, 0 },   /* placeholder (VA 0: never installed) */
};
#define GB7S_N ((int)(sizeof GB7S_ROWS / sizeof *GB7S_ROWS))
