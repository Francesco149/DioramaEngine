/* rh_gb8s_rows.h — the hook rows of GoBoss8 (the Ark): set-up, constructor / destructors, draw, script command
 * (src/gboss8s.c): { name, VA, the bytes the function pops (stdcall / thiscall), 0 }. Included by rh_hooks.c before its row
 * enum (GB8S_N rows from H_GB8S_FIRST), dispatched by rep_gb8s (rh_gb8s.inc, by VA) and parsed by rhost.py (rowset_hooks():
 * the names join REPLACE_HOOKS). Replace mode, entry hooks. A row with VA 0 is skipped. */
#pragma once
#include "rh_msvccrt_rows.h"   /* mc_row */

static const mc_row GB8S_ROWS[] = {
    { "boss8_setup", 0x487e70u, 0, 0 },        /* the script layer's 0x4967a0 (its SB_SETUP gate) */
    { "boss8_parts_new", 0x48b090u, 0, 0 },    /* the members' constructor (the new's) */
    { "boss8_parts_dtor", 0x487c90u, 0, 0 },   /* the members' destructor (unwinding only) */
    { "boss8_new", 0x48b0f0u, 0, 0 },          /* the script layer's SB_NEW gate */
    { "boss8_dtor", 0x487cf0u, 0, 0 },
    { "boss8_delete", 0x48b070u, 4, 0 },       /* vtable 0x53308c slot 1 */
    { "boss8_draw", 0x48af40u, 0, 0 },         /* cdecl: the update's draw record's callback */
    { "boss8_cmd", 0x495b30u, 8, 0 },          /* the script's command (SB_CMD2[4]) */
};
#define GB8S_N ((int)(sizeof GB8S_ROWS / sizeof *GB8S_ROWS))
