/* rh_gteardown_rows.h — the hook rows of the CRT's atexit teardowns of the game's statics (src/gteardown.c): { name, VA, the bytes the
 * function pops (stdcall / thiscall), 0 }. Included by rh_hooks.c before its row enum (GTEARDOWN_N rows from H_GTEARDOWN_FIRST),
 * dispatched by rep_gteardown (rh_gteardown.inc, by VA) and parsed by rhost.py (rowset_hooks(): the names join REPLACE_HOOKS).
 * Replace mode, entry hooks: every caller (retail call sites, gates, pointers) lands on the port. */
#pragma once
#include "rh_msvccrt_rows.h"   /* mc_row */

static const mc_row GTEARDOWN_ROWS[] = {   /* every one pops 0 (cdecl / thiscall without arguments) */
    { "gt_listeners_exit", 0x529ec0u, 0, 0 }, { "gt_timer_exit", 0x529ed0u, 0, 0 }, { "gt_text_a_exit", 0x529f10u, 0, 0 },
    { "gt_pool_exit_00", 0x529f20u, 0, 0 }, { "gt_pool_exit_01", 0x529f70u, 0, 0 }, { "gt_pool_exit_02", 0x529fc0u, 0, 0 },
    { "gt_pool_exit_03", 0x52a010u, 0, 0 }, { "gt_pool_exit_04", 0x52a060u, 0, 0 }, { "gt_pool_exit_05", 0x52a0b0u, 0, 0 },
    { "gt_pool_exit_06", 0x52a100u, 0, 0 }, { "gt_pool_exit_07", 0x52a150u, 0, 0 }, { "gt_pool_exit_08", 0x52a1a0u, 0, 0 },
    { "gt_pool_exit_09", 0x52a1f0u, 0, 0 }, { "gt_pool_exit_10", 0x52a240u, 0, 0 }, { "gt_pool_exit_11", 0x52a290u, 0, 0 },
    { "gt_pool_exit_12", 0x52a2e0u, 0, 0 }, { "gt_pool_exit_13", 0x52a330u, 0, 0 }, { "gt_pool_exit_14", 0x52a380u, 0, 0 },
    { "gt_pool_exit_15", 0x52a3d0u, 0, 0 }, { "gt_pool_exit_16", 0x52a420u, 0, 0 }, { "gt_pool_exit_17", 0x52a470u, 0, 0 },
    { "gt_pool_exit_18", 0x52a4c0u, 0, 0 }, { "gt_pool_exit_19", 0x52a510u, 0, 0 }, { "gt_pool_exit_20", 0x52a560u, 0, 0 },
    { "gt_pool_exit_21", 0x52a5b0u, 0, 0 }, { "gt_pool_exit_22", 0x52a600u, 0, 0 }, { "gt_pool_exit_23", 0x52a650u, 0, 0 },
    { "gt_hits_exit", 0x52a6a0u, 0, 0 }, { "gt_cams_exit", 0x52a6c0u, 0, 0 }, { "gt_fogs_exit", 0x52a6d0u, 0, 0 },
    { "gt_entries_exit", 0x52a6e0u, 0, 0 }, { "gt_anis_exit", 0x52a6f0u, 0, 0 }, { "gt_items52_exit", 0x52a710u, 0, 0 },
    { "gt_timer_font_exit", 0x52a730u, 0, 0 }, { "gt_menu_font_exit", 0x52a740u, 0, 0 }, { "gt_aso_exit", 0x52a750u, 0, 0 },
    { "gt_text_b_exit", 0x52a770u, 0, 0 }, { "gt_arr_exit", 0x52a780u, 0, 0 }, { "gt_vfs_exit", 0x52a7a0u, 0, 0 },
    { "gt_vec_a_exit", 0x52a7b0u, 0, 0 }, { "gt_vec_b_exit", 0x52a7f0u, 0, 0 }, { "gt_thread_exit", 0x52a830u, 0, 0 },
    { "gt_sound_lock_exit", 0x52a840u, 0, 0 }, { "gt_eaxl_exit", 0x52a870u, 0, 0 }, { "gt_ib_exit_0", 0x52a880u, 0, 0 },
    { "gt_ib_exit_1", 0x52a890u, 0, 0 }, { "gt_bufs_exit", 0x52a8a0u, 0, 0 }, { "gt_vb_exit_0", 0x52a8c0u, 0, 0 },
    { "gt_vb_exit_1", 0x52a8d0u, 0, 0 }, { "gt_vb_exit_2", 0x52a8e0u, 0, 0 }, { "gt_vb_exit_3", 0x52a8f0u, 0, 0 },
    { "gt_vb_exit_4", 0x52a900u, 0, 0 }, { "gt_vb_exit_5", 0x52a910u, 0, 0 }, { "gt_vb_exit_6", 0x52a920u, 0, 0 },
    { "gt_vb_exit_7", 0x52a930u, 0, 0 }, { "gt_ib_exit_2", 0x52a940u, 0, 0 }, { "gt_ib_exit_3", 0x52a950u, 0, 0 },
    { "gt_pool_free", 0x434550u, 0, 0 }, { "gt_arr_free", 0x445d40u, 0, 0 }, { "gt_ani_fwd", 0x445630u, 0, 0 },
    { "gt_item52_fwd", 0x445670u, 0, 0 }, { "gt_empty", 0x42d000u, 0, 0 }, { "gt_listeners_dtor", 0x4bff70u, 0, 0 },
    { "gt_vec_free", 0x409860u, 0, 0 }, { "gt_listeners_clear", 0x4bef20u, 0, 0 },
};
#define GTEARDOWN_N ((int)(sizeof GTEARDOWN_ROWS / sizeof *GTEARDOWN_ROWS))
