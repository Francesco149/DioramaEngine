/* rh_gb8m_rows.h — the hook rows of GoBoss8 (the Ark): the pose / transforms 0x488b30 and the contexts' material step
 * 0x4e3d60 (src/gboss8m.c): { name, VA, the bytes the function pops (stdcall / thiscall), 0 }. Included by rh_hooks.c before
 * its row enum (GB8M_N rows from H_GB8M_FIRST), dispatched by rep_gb8m (rh_gb8m.inc, by VA) and parsed by rhost.py
 * (rowset_hooks(): the names join REPLACE_HOOKS). Replace mode, entry hooks. The fsin thunk 0x4e2f20 has no row: its only
 * caller is 0x4e3d60 (ported), and a row set cannot return st0. */
#pragma once
#include "rh_msvccrt_rows.h"   /* mc_row */

static const mc_row GB8M_ROWS[] = {
    { "boss8m_pose", 0x488b30u, 0, 0 },       /* thiscall: the update 0x48ce10's first call */
    { "boss8m_mat_step", 0x4e3d60u, 4, 0 },   /* thiscall, retn 4 (the float dt) */
};
#define GB8M_N ((int)(sizeof GB8M_ROWS / sizeof *GB8M_ROWS))
