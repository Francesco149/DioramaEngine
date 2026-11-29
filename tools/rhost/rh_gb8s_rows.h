/* rh_gb8s_rows.h — the hook rows of GoBoss8 (the Ark): set-up, constructor / destructors, draw, script command (src/gboss8s.c): { name, VA, the bytes the function pops
 * (stdcall / thiscall), 0 }. Included by rh_hooks.c before its row enum (GB8S_N rows from H_GB8S_FIRST), dispatched by
 * rep_gb8s (rh_gb8s.inc, by VA) and parsed by rhost.py (rowset_hooks(): the names join REPLACE_HOOKS). Replace mode, entry
 * hooks. A row with VA 0 is skipped. */
#pragma once
#include "rh_msvccrt_rows.h"   /* mc_row */

static const mc_row GB8S_ROWS[] = {
    { "gb8s_none", 0x0u, 0, 0 },   /* placeholder (VA 0: never installed) */
};
#define GB8S_N ((int)(sizeof GB8S_ROWS / sizeof *GB8S_ROWS))
