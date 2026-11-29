/* rh_gquitdev_rows.h — the hook rows of the platform teardown 0x4cfa60 + the sound objects' teardown (src/gquitdev.c): { name, VA, the bytes the
 * function pops (stdcall / thiscall), 0 }. Included by rh_hooks.c before its row enum (GQUITDEV_N rows from H_GQUITDEV_FIRST),
 * dispatched by rep_gquitdev (rh_gquitdev.inc, by VA) and parsed by rhost.py (rowset_hooks(): the names join REPLACE_HOOKS).
 * Replace mode, entry hooks: every caller (retail call sites, gates, pointers) lands on the port. */
#pragma once
#include "rh_msvccrt_rows.h"   /* mc_row */

static const mc_row GQUITDEV_ROWS[] = {
    { "gq_platform_teardown", 0x4cfa60u, 0, 0 },
    { "gqd_stub_4c50f0", 0x4c50f0u, 0, 0 },
    { "gqd_stub_4d3b20", 0x4d3b20u, 0, 0 },
    { "gqd_sound_stop", 0x4d57b0u, 0, 0 },
    { "gqd_sound_cleanup", 0x4d4c80u, 0, 0 },
    { "gqd_thread_stop", 0x4edd70u, 4, 0 },
    { "gqd_thread_stop_inf", 0x4eddd0u, 0, 0 },
    { "gqd_vorbis_unload", 0x4ee040u, 0, 0 },
    { "gqd_ds_release", 0x4d5d40u, 0, 0 },
    { "gqd_eaxl_clean", 0x4eefe0u, 0, 0 },
    { "gqd_eaxl_dtor", 0x4d6480u, 0, 0 },
    { "gqd_eax_release", 0x4d5c40u, 0, 0 },
    { "gqd_bufs_free", 0x4eca30u, 0, 0 },
    { "gqd_tl_free", 0x4f12b0u, 0, 0 },
    { "gqd_tl_free_thunk", 0x4d8ee0u, 0, 0 },
    { "gqd_streams_free", 0x4d9060u, 0, 0 },
    { "gqd_rc_cleanup", 0x4dc880u, 0, 0 },
    { "gqd_rc_empty", 0x4dc160u, 0, 0 },
    { "gqd_rc_list_dtor", 0x4dbba0u, 0, 0 },
    { "gqd_input_release", 0x4d0770u, 0, 0 },
    { "gqd_d3d_release", 0x4d80b0u, 0, 0 },
    { "gqd_stream_dtor", 0x4ee640u, 0, 0 },
    { "gqd_ogg_dtor", 0x4ee720u, 0, 0 },
    { "gqd_ogg_vdtor", 0x4eeaf0u, 4, 0 },
    { "gqd_bank_dtor", 0x4d6dd0u, 0, 0 },
    { "gqd_bank_dtor_thunk", 0x4d49e0u, 0, 0 },
    { "gqd_voice_dtor", 0x4d6900u, 0, 0 },
    { "gqd_vfs_release", 0x4d3440u, 0, 0 },
    /* the EAX listener (src/geax.c): its init 0x4eee40 (DirectSound's init with audio.Reverb; gated from gengine.c's port)
     * and environment 0x4eee90 (gated from gplstate.c / gengine.c / gquitdev.c's ports); the probe / census are its leaves */
    { "eaxl_init", 0x4eee40u, 0xc, 0 },
    { "eaxl_env", 0x4eee90u, 4, 0 },
};
#define GQUITDEV_N ((int)(sizeof GQUITDEV_ROWS / sizeof *GQUITDEV_ROWS))
