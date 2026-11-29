/* rh_gshot_rows.h — the hook rows of the Print Screen screenshot 0x430410 (src/gshot.c): { name, VA, the bytes the
 * function pops (stdcall / thiscall), 0 }. Included by rh_hooks.c before its row enum (GSHOT_N rows from H_GSHOT_FIRST),
 * dispatched by rep_gshot (rh_gshot.inc, by VA) and parsed by rhost.py (rowset_hooks(): the names join REPLACE_HOOKS).
 * Replace mode, entry hooks: every caller (retail call sites, gates, pointers) lands on the port. */
#pragma once
#include "rh_msvccrt_rows.h"   /* mc_row */

static const mc_row GSHOT_ROWS[] = {
    { "gshot_capture", 0x430410u, 0, 0 },   /* the window procedure's Print Screen (0x4089d0's gate) */
    { "img_alloc", 0x4c2210u, 12, 0 },      /* thiscall, retn 0xc */
};
#define GSHOT_N ((int)(sizeof GSHOT_ROWS / sizeof *GSHOT_ROWS))
