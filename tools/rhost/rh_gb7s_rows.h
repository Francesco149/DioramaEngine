/* rh_gb7s_rows.h — the hook rows of GoBoss7 (Galba-Roa): set-up, constructor / destructors, draw, script command
 * (src/gboss7s.c), and the ribbon element's constructor / destructor (src/gboss1.c): { name, VA, the bytes the function
 * pops (stdcall / thiscall), 0 }. Included by rh_hooks.c before its row enum (GB7S_N rows from H_GB7S_FIRST), dispatched by
 * rep_gb7s (rh_gb7s.inc, by VA) and parsed by rhost.py (rowset_hooks(): the names join REPLACE_HOOKS). Replace mode, entry
 * hooks. */
#pragma once
#include "rh_msvccrt_rows.h"   /* mc_row */

static const mc_row GB7S_ROWS[] = {
    { "boss7s_setup", 0x482310u, 0, 0 },        /* the script layer's 0x4967a0 (SB_SETUP's gate) */
    { "boss7s_dtor", 0x482130u, 0, 0 },
    { "boss7s_parts_dtor", 0x4820e0u, 0, 0 },   /* the unwinding only */
    { "boss7s_new", 0x482bd0u, 0, 0 },          /* SB_NEW's gate */
    { "boss7s_parts_new", 0x482b80u, 0, 0 },
    { "boss7s_delete", 0x482b60u, 4, 0 },       /* vtable 0x532950 slot 1 */
    { "boss7s_draw", 0x482930u, 0, 0 },         /* the type-0 record's callback (cdecl) */
    { "boss7s_cmd", 0x495af0u, 8, 0 },          /* SB_CMD2's gate */
    { "ribbon_new", 0x4baf60u, 0, 0 },          /* the eh vector iterators' element constructor / destructor (crt_vec_ctor /
                                                 * crt_vec_dtor by VA) */
    { "ribbon_free", 0x4baf80u, 0, 0 },
};
#define GB7S_N ((int)(sizeof GB7S_ROWS / sizeof *GB7S_ROWS))
