/* rh_gb8m_rows.h — the hook rows of GoBoss8 (the Ark): the pose / transforms 0x488b30 (src/gboss8m.c): { name, VA, the bytes the function pops
 * (stdcall / thiscall), 0 }. Included by rh_hooks.c before its row enum (GB8M_N rows from H_GB8M_FIRST), dispatched by
 * rep_gb8m (rh_gb8m.inc, by VA) and parsed by rhost.py (rowset_hooks(): the names join REPLACE_HOOKS). Replace mode, entry
 * hooks. A row with VA 0 is skipped. */
#pragma once
#include "rh_msvccrt_rows.h"   /* mc_row */

static const mc_row GB8M_ROWS[] = {
    { "gb8m_none", 0x0u, 0, 0 },   /* placeholder (VA 0: never installed) */
};
#define GB8M_N ((int)(sizeof GB8M_ROWS / sizeof *GB8M_ROWS))
