/* rh_gquit_rows.h — the hook rows of the game's shutdown 0x40a820 (src/gquit.c): { name, VA, the bytes the
 * function pops (stdcall / thiscall), 0 }. Included by rh_hooks.c before its row enum (GQUIT_N rows from H_GQUIT_FIRST),
 * dispatched by rep_gquit (rh_gquit.inc, by VA) and parsed by rhost.py (rowset_hooks(): the names join REPLACE_HOOKS).
 * Replace mode, entry hooks: every caller (retail call sites, gates, pointers) lands on the port. */
#pragma once
#include "rh_msvccrt_rows.h"   /* mc_row */

static const mc_row GQUIT_ROWS[] = {
    { "gq_shutdown", 0x40a820u, 0, 0 },      { "gq_cfg_kernel", 0x4086c0u, 0, 0 },    { "gq_cfg_game", 0x4084c0u, 0, 0 },
    { "gq_ini_has", 0x4c9040u, 4, 0 },       { "gq_ini_set_float", 0x4cb410u, 8, 0 }, { "gq_ms_assign", 0x4099b0u, 8, 0 },
    { "gq_ini_set_byte", 0x4cb8a0u, 12, 0 }, { "gq_dev_lose", 0x40ad20u, 0, 0 },      { "gq_eng_free", 0x4cc4d0u, 0, 0 },
    { "gq_tables_free", 0x446080u, 0, 0 },   { "gq_items20_free", 0x426d20u, 0, 0 },  { "gq_swords_free", 0x42fed0u, 0, 0 },
    { "gq_sword_free", 0x4ba630u, 0, 0 },    { "gq_cams_free", 0x43a220u, 0, 0 },     { "gq_zones_free", 0x43a9e0u, 0, 0 },
    { "gq_cut_free", 0x43b1f0u, 0, 0 },      { "gq_res_tex_free", 0x443fd0u, 0, 0 },  { "gq_res_mdl_free", 0x444000u, 0, 0 },
    { "gq_subst_free", 0x446fd0u, 0, 0 },    { "gq_pools_free", 0x433810u, 0, 0 },    { "gq_title_exit", 0x4984d0u, 0, 0 },
    /* app_main's failure outlets and SSTP's detection (src/gsstp.c) */
    { "sstp_running", 0x4ba200u, 0, 0 },     { "sstp_addr", 0x406150u, 0, 0 },        { "crash_report", 0x407310u, 0, 0 },
    { "window_force_front", 0x4c7370u, 0, 0 }, { "sstp_send", 0x4ba4f0u, 0, 0 },      { "sstp_post", 0x4ba240u, 0, 0 },
};
#define GQUIT_N ((int)(sizeof GQUIT_ROWS / sizeof *GQUIT_ROWS))
