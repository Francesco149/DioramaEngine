/* gwnddemo.c — GoWndDemo: the title's and the demos' window, and GoMesh's set-up. See gwnddemo.h. x87: the title's side
 * channels' rects (0x499520) are each stored as a float from st0 (`fstp dword`: wf32), the right channel's x / w built in
 * st0 from 0x4d74d0's results (one kept as a `fstp qword` double) at the thread's precision (long double here); every
 * compare is retail's (an unordered aspect takes the "not 1.0" and "below 1.21" branches; the fade's alpha / target
 * `fucompp; jp`: ordered equal only; the materials' alpha `fcom; test ah, 41h`: 1.0 > alpha only). */
#include "gwnddemo.h"
#include "gmovie.h"
#include <stdio.h>
#include <string.h>
#include <d3dx9math.h>
#include "crt.h"
#include "geffect.h"
#include "gload.h"
#include "gplitem.h"
#include "gscr_scene.h"
#include "gshopu.h"
#include "gupdate.h"
#include "gwnddialognew.h"
#include "gwndzzz.h"
#include "mbcs.h"
#include "rflush.h"
#include "rinput.h"
#include "rlocus.h"
#include "rterror.h"
#include "sysapi.h"
#include "system.h"
#include "unpack.h"

/* ---- the port's own build's state (tools/rhost binds every pointer to retail's) ---- */
static uint32_t s_seq;
static const gobj_vt s_vt;                /* PORT-DEBT(demo-vt): retail .rdata 0x533830 (0x426bf0, 0x498920, 0x49a050) */
static int32_t s_demo_on, s_map;
static rtitle_fx s_fx;
static rflash s_flash;
static uint8_t s_paused, s_whole, s_follow, s_cleared, s_clear_rank, s_story, s_title_mode, s_main_row, s_lift, s_diff;
static uint8_t s_here, s_steam_on, s_steam_off, s_wave_on;
static uint8_t *s_maps;
static uint32_t s_bb_height;
static int32_t s_load_code;
static void *s_pics[8];
static const char *const s_movies[6] = {  /* .data 0x53387c */
    "release\\opening.avi", "release\\im01.dt", "release\\im02.dt", "release\\im03a.dt", "release\\im03b.dt",
    "release\\logo.avi" };
static const int32_t s_movie_bgm[6] = { 31, 26, 27, 28, 29, 0 };   /* .data 0x533864 */
static const char *const s_diff_names[3] = { "Normal", "Hard", "Nightmare" };   /* .rdata 0x530b30 */
static const char *s_ach_boss, *s_ach_nm, *s_ach_cata;
static const uint8_t s_steam_key;
static const uint8_t s_vt_file;
static void title_cb(drawrec *r, uint32_t arg) { title_draw(r, (const void *)(uintptr_t)arg); }   /* rtitle.c 0x498a20 */
static void movie_cb(drawrec *r, uint32_t arg) { title_preview_draw(r, (const rtitle_load *)(uintptr_t)arg); }   /* 0x499010 */
static void no_pick(void) {}
#define NP ((uint32_t)(uintptr_t)no_pick)
dw_refs g_dw = { &s_seq, &s_vt, &s_demo_on, &s_fx, &s_flash, &s_paused, &s_whole, &s_follow, &rinput_idx, rinput_slots, &s_map,
                 &s_maps, &s_cleared, &s_clear_rank, s_movies, s_movie_bgm, &s_vt_file, &s_story, &s_title_mode, &s_main_row,
                 &s_lift, &s_diff, &s_bb_height, &s_here, &s_steam_on, &s_steam_off, &s_steam_key, s_diff_names, s_pics,
                 &s_ach_boss, &s_ach_nm, &s_ach_cata, title_cb, movie_cb, { NP, NP, NP }, NP, NP, NP, NP, NP, NP, NP,
                 &s_load_code, &s_wave_on };

/* PORT-DEBT(demo-calls, stub, 0x4c18f0): operator new 0x4f87fa (the movie object's block: the movie, gmovie.c, never comes to
 * life in the port's own build), the File class (0x4c18f0 0x4c1aa0 0x4c19b0 0x4c1da0), the sounds' fade 0x4d54f0, 0x4d6fe0,
 * the texture / model / collision caches (0x4de640 0x4dc450 0x4e7f80 0x4e6870 0x4eb2c0 0x4e8b10), the profile directory
 * 0x4c72b0, 0x4cfc60 and Steam are not ported — the port's own build has no movie (its start fails: the demo ends at once)
 * and no title picture */
static void no_fade(int32_t ms, int32_t all) {}
static uint8_t no_video(void) { return 1; }
static void *no_alloc(uint32_t n) { return 0; }
static void *movie_new(void *o) { return mv_init(o); }                 /* 0x425940 (gmovie.c) */
static int32_t no_open(dw_file *f, const char *n, uint32_t fl) { return -1; }
static int32_t no_read(dw_file *f, void *b, uint32_t n, uint32_t *got) { return -1; }
static void no_file(dw_file *f) {}
static int32_t movie_open(void *mv, const char *n, int32_t a) { return mv_open(mv, n, a); }
static void movie_play(void *mv) { mv_play(mv); }
static uint8_t movie_done(void *mv) { return (uint8_t)mv_done(mv); }
static void movie_step(void *mv) { mv_step(mv); }
static void movie_tex(void *mv) { mv_upload(mv); }
static uint8_t no_ach(void *s) { return 0; }
static void *no_pic(const char *n, int32_t a, int32_t b, int32_t c, void *d, int32_t e) { return 0; }
static void no_dir(char *out, uint32_t here) { out[0] = 0; }
static void no_call(void) {}
static void *no_ctx(const void *k) { return 0; }
static void no_free(void *t, int32_t l) {}
static uint8_t no_get(const char *n, uint8_t *got) { return 0; }
static rmesh_ctx *no_model(const char *p, int32_t a, int32_t b) { return 0; }
static void no_flags(rmesh_ctx *c) {}
static int32_t no_col(void *c, const char *p, int32_t b) { return -1; }
static void no_anim(ranim_ctl *c, rmesh_ctx *m, uint32_t f) {}
dw_calls g_dw_calls = { no_fade, no_video, no_alloc, movie_new, no_open, no_read, no_file, no_open, no_read, no_file, movie_open,
                        movie_play, no_file, movie_done, movie_step, movie_tex, dialog_layout, no_ach, dialog_layout, no_pic, no_dir, no_call,
                        no_call, no_ctx, no_free, no_get, no_get, no_get, no_model, no_flags, no_col, no_col, no_col, no_anim, bgm_play, title_mode_pick, title_mode_pick, sh_sprite_load, scratch_take, scratch_give, file_exists };

static inline float wf32(long double x) { volatile float v = (float)x; return v; }

static void die(void *o)
{
    gobj *g = o;
    g->state |= 2;
    g->flags &= ~0x80u;
}

/* FUN_00498350: GoWndDemo's constructor — GoBase class 20 (id: the sequence 0x5a1d4c, 0x14 in the top byte), its vtable,
 * both side channels reset, +0x2B8..+0x3C3 zero; a demo window lives (0x579940 = 1), the sounds fade (0x4d54f0(1500, 1)),
 * the title's overlays off (their fades 0, flags 0). The map load's push of k is not an argument (retn) */
gwnddemo *demo_new(void *o)
{
    const uint32_t n = ++*g_dw.seq;
    gobase_init(o, 0x14, (n & 0xffffffu) | 0x14000000u);
    gwnddemo *w = o;
    ((gobj *)o)->vt = g_dw.vt;
    rs_channel_reset(&w->side_l);
    rs_channel_reset(&w->side_r);
    memset(&w->end_req, 0, 0x10c);
    *g_dw.demo_on = 1;
    g_dw_calls.snd_fade(1500, 1);
    g_dw.fx->extra = 0.0f;                /* fldz; fst 0x577d0c; fstp 0x577d08 */
    g_dw.fx->rank = 0.0f;
    g_dw.fx->extra_on = 0;
    g_dw.fx->rank_on = 0;
    return w;
}

/* FUN_00498940: the window's end (once: +0x2B9) — the transition's fade out (0x4426e0) to the map +0x2BC; from white
 * (rgb 0xFFFFFF, rgb2 0) when that map is "s_05\s_0563\"'s; its entrance record a local with only +0xC (0.0f), +0x10 (0)
 * and +0x14 (0: an empty mode) set */
void demo_end(gwnddemo *w)
{
    if (w->ended) return;
    uint8_t rec[0x64];
    /* REVIEW: retail copies its uninitialized stack bytes 0..0xB (the entrance's position) and 0x15..0x63 (the mode's tail)
     * into the fade's record (0x5796a0); the port zeroes them */
    memset(rec, 0, sizeof rec);
    const float zero = 0.0f;
    memcpy(rec + 0xc, &zero, 4);
    w->ended = 1;
    const uint16_t *m = map_find("s_05\\s_0563\\", 1);
    if (m && w->map == (int32_t)*m) {
        g_dw.flash->rgb = 0xffffffu;
        g_dw.flash->rgb2 = 0;
    }
    flash_out(g_dw.flash);
    g_dw.flash->pending_map = w->map;
    memcpy(g_dw.flash->spawn, rec, sizeof rec);
}

/* FUN_00498da0: a demo's movie — state 1, +0x2BC the map's id (0x440b30(map, 1), when found); with video off (0x4d6fe0)
 * or no movie object (operator new(0x40), 0x425940) the window ends (0x498940) and dies. Else +0x2D4 k; the movie's file
 * and its music's "release\music\<bgm name>.ogg" (0x43d1d0 of 0x533864[k]) each read whole into the scratch block (1 MB;
 * a cache warm-up: the bytes are dropped); the movie opened (0x426770(movies[k], 0)): failed, it ends and dies; else
 * played (0x425a10), its +0x20 / +0x24 (size) into +0x2C8 / +0x2CC, +0x18 / +0x1C into +0x2E4 / +0x2E8, the music
 * started (0x43df10(bgm, 0)) and +0x2D8 the start time */
void demo_start(gwnddemo *w, const char *map, int32_t k)
{
    const dw_calls *C = &g_dw_calls;
    w->state = 1;
    const uint16_t *rec = map_find(map, 1);
    if (rec) w->map = *rec;
    int ok = 0;
    if (!C->no_video()) {
        void *mv = C->movie_alloc(0x40);
        mv = mv ? C->movie_new(mv) : NULL;
        w->pic = mv;
        ok = mv != NULL;
    }
    if (!ok) {                                                         /* 0x498e11 */
        demo_end(w);
        die(w);
        return;
    }
    w->k = k;
    dw_file f = { g_dw.vt_file, -1, { 0, 0, 0 } };
    void *buf = g_dw_calls.scratch_take(0x100000);
    if (buf) {
        if (C->f_open_mv(&f, g_dw.movies[w->k], 0x8000000u) >= 0) {
            C->f_read_mv(&f, buf, 0x100000, NULL);
            C->f_close_mv(&f);
        }
        const gbgm *b = bgm_find(g_dw.movie_bgm[w->k]);
        if (b) {
            char path[260];
            sprintf(path, "release\\music\\%s.ogg", (const char *)b);   /* the record's name at +0 */
            if (C->f_open_ogg(&f, path, 0x8000000u) >= 0) {
                C->f_read_ogg(&f, buf, 0x100000, NULL);
                C->f_close_ogg(&f);
            }
        }
        g_dw_calls.scratch_give(buf);
    }
    if (C->movie_open(w->pic, g_dw.movies[w->k], 0) < 0) {
        demo_end(w);
        die(w);
    } else {
        C->movie_play(w->pic);
        const uint8_t *m = w->pic;
        memcpy(&w->w, m + 0x20, 4);
        memcpy(&w->h, m + 0x24, 4);
        memcpy(&w->mv_18, m + 0x18, 4);
        memcpy(&w->mv_1c, m + 0x1c, 4);
        g_dw_calls.bgm(g_dw.movie_bgm[w->k], 0);
        w->t0 = g_sys.timeGetTime();
    }
    C->f_dtor(&f);
}

/* FUN_00499a80 (no IDA function: 0x49a060's jmp target): a movie's step — not yet ended: a request (+0x2B8) ends it; unpaused
 * on a whole sub-step: the buttons 0x1001 up arm the skip (+0x2BA), then pressed they end the logo (demo6\) and, once the
 * game is cleared (0x578c0d), the opening (demo1\); its graph stopped (0x425a60) ends it; drawing: its step (0x425ab0) and
 * frame upload (0x425e00). Then (ended or not) a whole sub-step clears the input (0x4d3bc0) and drawing queues the frame
 * (layer 10, key 0x05000000: 0x499010 on the window) */
void demo_movie_step(gwnddemo *w)
{
    const dw_refs *g = &g_dw;
    if (!w->ended) {
        if (w->end_req) demo_end(w);
        if (!*g->paused) {
            if (*g->whole) {
                const uint32_t b = g->in_slots[*g->in_idx].held & 0x1001u;
                if (!b) w->released = 1;
                if (w->released && b) {
                    const char *dir = (const char *)(*g->maps + *g->map * 0xe8 + 4);
                    if ((!crt_stricmp(dir, "demo1\\") && *g->cleared > 0) || !crt_stricmp(dir, "demo6\\"))   /* .rdata
                                                                               * 0x530580 / 0x530558 */
                        demo_end(w);
                }
                if (g_dw_calls.movie_done(w->pic)) demo_end(w);
            }
            if (*g->follow) {
                g_dw_calls.movie_step(w->pic);
                g_dw_calls.movie_tex(w->pic);
            }
        }
    }
    if (*g->whole) input_clear();
    if (!*g->follow) return;
    drawrec_cb *r = draw_alloc(10, 0, 0x24);
    if (!r) return;
    r->h.key0 = 0x05000000;
    r->h.key1 = 0;
    r->fn = g->movie_cb;
    r->arg = (uint32_t)(uintptr_t)w;
}

/* the title's dialogs: a GoWndDialog (pool 0x559fc0, 0x2560 bytes) at (104, 184) (.rdata 0x52db68 / 0x532354), its header
 * "<nocount>" + 17 spaces (.rdata 0x533930), frameless */
static rdialog *title_dialog(void)
{
    void *o = pool_alloc(&g_gobj.pool[GP_WNDDIALOG], 0x2560);         /* 0x435d20 */
    rdialog *d = o ? dialog_new(o) : NULL;
    if (!d) return NULL;
    const float at[2] = { 104.0f, 184.0f };
    dialog_setup(d, at, "<nocount>                 ", 0);
    d->frameless = 1;
    return d;
}

/* FUN_00499cb0: the title's step — not ended: a request ends it (0x498940); unpaused on a whole sub-step with +0x2CC 0, the
 * fade at rest (alpha == target) and no GoWndDialog / GoWndMain2 alive, by the mode 0x577cf7: 2 the time attack menu (with
 * no GoWndZzz: 0x49ead0, opened 0x49ebb0); 1 the difficulty menu (Normal / Hard / Nightmare / Cancel; the cursor on
 * 0x578c0f + 1, cancel line 4); 5 the mode picker (0x499bb0); else the main menu — the overlays' flags off, New Game, Load
 * Game, Time Attack (0x42e760), Achievements (Steam up, not off, and the stats' slot 0x44), Options, Exit; the cursor on
 * 0x578c11 + 1. Drawing: the draws counted (+0x2D4): past 2 the backdrop mesh (+0x2D8) dies; the title queued (layer 13,
 * key 0x0E000000: 0x498a20 on the window) */
void demo_title_step(gwnddemo *w)
{
    const dw_refs *g = &g_dw;
    if (!w->ended) {
        if (w->end_req) demo_end(w);
        if (!*g->paused && *g->whole && w->h == 0 && g->flash->target == g->flash->alpha &&
            g_gobj.pool[GP_WNDDIALOG].n == 0 && g_gobj.pool[GP_WNDMAIN2].n == 0) {
            const uint8_t mode = *g->title_mode;
            if (mode == 2) {
                if (g_gobj.pool[GP_WNDZZZ].n == 0) {
                    void *o = pool_alloc(&g_gobj.pool[GP_WNDZZZ], 0x180);   /* 0x4984f0 */
                    gwndzzz *z = o ? wndzzz_new(o) : NULL;
                    if (z) wndzzz_open(z);
                }
            } else if (mode == 1) {
                rdialog *d = title_dialog();
                if (d) {
                    dialog_add(d, g->diff_names[0], g->cb_diff[0]);
                    dialog_add(d, g->diff_names[1], g->cb_diff[1]);
                    dialog_add(d, g->diff_names[2], g->cb_diff[2]);
                    dialog_add(d, "Cancel", g->cb_cancel);
                    g_dw_calls.layout_diff(d);
                    dialog_input(d, 1);
                    d->sel = (int32_t)*g->difficulty + 1;
                    d->cancel = 4;
                }
            } else if (mode == 5) {
                g_dw_calls.pick_step();
            } else {
                uint8_t ach = 0;
                g->fx->extra_on = 0;
                g->fx->rank_on = 0;
                if (*g->steam_on && !*g->steam_off) {
                    void *st = steam_stats();
                    if (g_dw_calls.ach_avail(st)) ach = 1;
                }
                rdialog *d = title_dialog();
                if (d) {
                    dialog_add(d, "New Game", g->cb_new);
                    dialog_add(d, "Load Game", g->cb_load);
                    if (ta_unlocked()) dialog_add(d, "Time Attack", g->cb_ta);   /* .rdata 0x5339b0 */
                    if (ach) dialog_add(d, "Achievements", g->cb_ach);
                    dialog_add(d, "Options", g->cb_opt);
                    dialog_add(d, "Exit", g->cb_exit);
                    g_dw_calls.layout_main(d);
                    dialog_input(d, 1);
                    d->sel = (int32_t)*g->main_row + 1;
                }
            }
        }
    }
    if (!*g->follow) return;
    if (++w->k > 2) {
        gobj *mesh = (gobj *)(uintptr_t)w->t0;
        if (mesh) {
            die(mesh);
            w->t0 = 0;
        }
    }
    drawrec_cb *r = draw_alloc(13, 0, 36);
    if (!r) return;
    r->h.key0 = 0x0E000000;
    r->h.key1 = 0;
    r->fn = g->title_cb;
    r->arg = (uint32_t)(uintptr_t)w;
}

/* one wide-screen side channel's look: uv (u0, 0)..(u1, 0.75), mode 0x20001, the sprite set's texture id */
static void side_look(rchannel *c, float u0, float u1, uint32_t tex)
{
    rs_channel_uv(c, u0, 0.0f, u1, 0.75f);                             /* .rdata 0x52dd54 */
    rs_channel_mode(c, 0x20001);
    rs_channel_tex_id(c, tex);
}

/* FUN_00499520: the title's set-up — state 0, +0x2BC the map's id (0x440b30(map, 1)), +0x2C8 0, +0x2C4 the picture
 * "data\image\title_000.dds" (0x4de640(…, 23, 1, 2, NULL, 1)); the mode: 3 (a time attack's end, story) → the mode picker
 * (0x499bb0) with mode 1, 6 → mode 2 (each: 0x577cf6 0, the extra overlay on, 0x578c11 2, 0x578c10 1), else 0. Off 4:3
 * (0x4d7110(0) != 1.0): the sprites (0x424af0(0)) and two side channels (anchor 573, 0), the left from x 0 to the 4:3 area's
 * 0 (0x4d74d0(0, 2)), the right from its 640 − 0.5 to the fit's 640 (mode 3) + 0.5, full height; below 1.21 the narrow
 * strips (tex 0x27, u 0.1015625 / 0.8984375), else 0x26 (0.16796875 / 0.83203125). With 0x578c11 ≤ 1: 1 when any of the 64
 * saves "<profile>ys6_NN.nacci" exists (0x4c1cf0(…, 3)), else 0. The script's pictures released (0x4a3bc0), memory trimmed
 * (0x4cfc60), the backdrop GoMesh (pool 0x559ee8, 0x450 bytes) "data\map\s_00\s_0000\s_0000.ymo" at 0, scale 1, rotation 0
 * into +0x2D8 */
void title_start(gwnddemo *w, const char *map)
{
    const dw_refs *g = &g_dw;
    const dw_calls *C = &g_dw_calls;
    w->state = 0;
    const uint16_t *rec = map_find(map, 1);
    if (rec) w->map = *rec;
    w->w = 0;
    w->pic = C->pic_load("data\\image\\title_000.dds", 0x17, 1, 2, NULL, 1);   /* the pointer .rdata 0x533980 */
    const uint8_t mode = *g->title_mode;
    if (mode == 3) {
        *g->story = 0;
        g->fx->extra_on = 1;
        *g->main_row = 2;
        *g->lift = 1;
        *g->title_mode = 1;
        g_dw_calls.pick_title();
    } else if (mode == 6) {
        *g->story = 0;
        g->fx->extra_on = 1;
        *g->main_row = 2;
        *g->lift = 1;
        *g->title_mode = 2;
    } else
        *g->title_mode = 0;

    if (rs_aspect_x(0) != 1.0) {                                       /* fcomp qword 1.0; jnp: equal skips */
        g_dw_calls.sprites(0);
        const double asp = rs_aspect_x(0);
        const float h = wf32((long double)*g->bb_height);              /* fild + 2^32 when negative: the unsigned value */
        const uint32_t tex = !(asp >= 1.21) ? 0x27 : 0x26;             /* fcomp 1.21; test ah, 1 (C0: below or unordered) */
        rs_channel_rect(&w->side_l, 0.0f, 0.0f, wf32(rs_fit_x(0.0, 2, 0)), h, 573, 0);
        side_look(&w->side_l, 0.0f, tex == 0x27 ? 0.1015625f : 0.16796875f, tex);   /* .rdata 0x52dd3c / 0x52dd50 */
        const float h2 = wf32((long double)*g->bb_height);
        const double a3 = rs_fit_x(640.0, 3, 0);                       /* fstp qword: a double temporary */
        const float rw = wf32((long double)a3 - rs_fit_x(640.0, 2, 0) + 0.5);   /* fsubr; fadd qword 0.5 */
        const float rx = wf32((long double)rs_fit_x(640.0, 2, 0) - 0.5);       /* fsub qword 0.5 */
        rs_channel_rect(&w->side_r, rx, 0.0f, rw, h2, 573, 0);
        side_look(&w->side_r, tex == 0x27 ? 0.8984375f : 0.83203125f, 1.0f, tex);   /* .rdata 0x52dd38 / 0x52dd40 */
    }
    if (*g->main_row <= 1) {
        uint8_t found = 0;
        char dir[264], path[268];
        C->save_dir(dir, *g->profile_here);
        for (int32_t i = 0; i < 64; i++) {
            sprintf(path, "%sys6_%02d.nacci", dir, (int)i);             /* .rdata 0x53396c */
            if ((uint8_t)C->exists(path, 3)) {                         /* test al, al */
                found = 1;
                break;
            }
        }
        *g->main_row = found != 0;
    }
    title_pics_free();
    C->mem_trim();
    /* PORT-DEBT(ctor-unwind, simplified, 0x499520): retail's EH frame frees the slot if GoMesh's constructor throws */
    void *o = pool_alloc(&g_gobj.pool[GP_MESH], 0x450);                /* 0x43d750 */
    void *mesh = o ? mesh_new(o) : NULL;
    w->t0 = (uint32_t)(uintptr_t)mesh;
    if (mesh) {
        const float rot[3] = { 0.0f, 0.0f, 0.0f };                     /* .rdata 0x537390.. */
        const float scale[3] = { 1.0f, 1.0f, 1.0f };                   /* .rdata 0x537380.. */
        const float pos[3] = { 0.0f, 0.0f, 0.0f };
        mesh_setup(mesh, "data\\map\\s_00\\s_0000\\s_0000.ymo", pos, scale, rot, 0, 0, 0, (const uint8_t *)"", NULL, NULL);
    }
    C->store_stub();
}

/* FUN_00498670: Steam's interface at SteamInternal_ContextInit(0x557710) + 0xC (0x498650: + 8, ISteamFriends) */
void *steam_stats(void)
{
    const uint8_t *ctx = g_dw_calls.steam_ctx(g_dw.steam_key);
    void *p;
    memcpy(&p, ctx + 0xc, sizeof p);
    return p;
}

/* FUN_0042e760: the time attack unlocked — a difficulty cleared (0x578c0e ≥ 1), else any of three achievements got
 * (0x4bfc80: Napishtim's boss, Nightmare cleared, Catastrophe cleared), each from a zeroed byte */
uint8_t ta_unlocked(void)
{
    if (*g_dw.clear_rank >= 1) return 1;
    uint8_t got = 0;
    g_dw_calls.ach_get_boss(*g_dw.ach_boss, &got);
    if (got) return 1;
    got = 0;
    g_dw_calls.ach_get_nm(*g_dw.ach_nightmare, &got);
    if (got) return 1;
    got = 0;
    g_dw_calls.ach_get_cata(*g_dw.ach_cata, &got);
    return got != 0;
}

/* FUN_004a3bc0: the script's eight pictures (0x5b8f80) released from the texture list 0 (0x4dc450) and cleared */
void title_pics_free(void)
{
    for (uint32_t i = 0; i < 8; i++) {
        void *t = g_dw.pics[i];
        if (t) {
            g_dw_calls.pic_free(t, 0);
            g_dw.pics[i] = 0;
        }
    }
}

#define MF(T, m, off) (*(T *)(void *)((uint8_t *)(m) + (off)))

/* a collision ".z" file: "<the model's directory><name>.z" */
static void z_path(char *out, const char *dir, const char *name)
{
    sprintf(out, "%s%s.z", dir, name);         /* .rdata 0x5334d4 */
}

/* FUN_0048f1c0: GoMesh's set-up — +0x2BC (collides) 1; without a model yet (+0x1E0): the name into +0x20C, the model
 * (0x4e7f80(+0x20C, 15, 2); none: RuntimeError at go_mesh.cpp 36), type < 2 its flags (0x4e6870), +0x2BF (opaque) 1
 * unless a material is below alpha 1, additive (mode bit 7), alpha-keyed (mode 0x1000) with a non-opaque factor, or the
 * model's kind (+0x7C) is 11; any material's wind bit (flags 0x40) sets 0x579982. Then +0x1E4 type; +0x60 scale ×
 * yaw-pitch-roll (rot y, x, z), +0x20 the translation; +0x1E8 pos, +0x1F4 rot, +0x200 scale; +0xCC 10, +0xD0 → +0x3A0,
 * +0x404 the model's kind (11 for 0); +0x100 1; type 1: +0xDC / +0xE0 999 (else they and +0xD4 / +0xD8 0); +0x2D4 a (1
 * when 0 and c is not empty), b / c / d into +0x25C / +0x27C / +0x29C (each when given); the model's three collision files
 * (+0xBC: +0x438, a RuntimeError at line 137 when it fails, +0x2C0; +0x10C: +0x424, 0x579944 and +0x2C1; +0x15C: +0x410,
 * +0x2C2), each "<dir of model>%s.z"; +0x384 / +0x388 1, +0x380 0, +0x2C4 1; the motion controller +0x2E0 (0x4e8b10(model,
 * (nseqs != 0) | 4)) on motion +0x380 (0x4e8650(k, 0, 0, −1)), posed (0x4e8a00(+0x20, +0x60)), the transform 0x48efd0.
 * The sixth argument (flags) is unread */
void mesh_setup(void *mesh, const char *model, const float *pos, const float *scale, const float *rot, uint32_t flags,
                int32_t type, int32_t a, const uint8_t *b, const uint8_t *c, const uint8_t *d)
{
    (void)flags;
    const dw_calls *C = &g_dw_calls;
    uint8_t *m = mesh;
    gmeshobj *gm = mesh;
    char msg[300];
    gm->collides = 1;
    if (!MF(rmesh_ctx *, m, 0x1e0)) {
        char *name = (char *)m + 0x20c;
        strcpy(name, model);
        rmesh_ctx *ctx = C->model_load(name, 15, 2);
        MF(rmesh_ctx *, m, 0x1e0) = ctx;
        if (!ctx) {
            rt_format(msg, 0x12c, *g_dw.load_code, name, 0);         /* 0x4c3f70 */
            rt_throw(36, ".\\object\\go_mesh.cpp", msg);             /* 0x4c4420 + _CxxThrowException (.rdata 0x5334dc) */
        }
        if ((uint32_t)type < 2) C->model_flags(ctx);
        const rmesh_ctx *md = MF(rmesh_ctx *, m, 0x1e0);
        m[0x2bf] = 1;
        const rmaterial *mat = md->materials;
        if (mat) {
            const uint32_t n = md->nmat;
            if (n) {
                for (uint32_t i = 0; i < n; i++) {
                    const rmaterial *t = &mat[i];
                    if (1.0f > t->alpha || (t->mode & 0x80) ||
                        ((t->mode & 0x1000) && (t->tf & 0xff000000u) != 0xff000000u) ||
                        *(const int32_t *)((const uint8_t *)md + 0x7c) == 11) {
                        m[0x2bf] = 0;
                        break;
                    }
                }
                for (uint32_t i = 0; i < n; i++)                         /* each step reloads +0x1E0 */
                    if (MF(rmesh_ctx *, m, 0x1e0)->materials[i].flags & 0x40) *g_dw.wave_on = 1;
            }
        }
    }
    MF(int32_t, m, 0x1e4) = type;
    D3DXMATRIX s, r, sr;
    D3DXMatrixScaling(&s, scale[0], scale[1], scale[2]);
    D3DXMatrixRotationYawPitchRoll(&r, rot[1], rot[0], rot[2]);
    D3DXMatrixMultiply(&sr, &s, &r);
    memcpy(&gm->pre, &sr, 64);
    D3DXMatrixTranslation((D3DXMATRIX *)&gm->xform, pos[0], pos[1], pos[2]);
    memcpy(m + 0x1e8, pos, 12);
    memcpy(m + 0x1f4, rot, 12);
    memcpy(m + 0x200, scale, 12);
    MF(int32_t, m, 0xcc) = 10;
    MF(uint8_t *, m, 0xd0) = m + 0x3a0;
    MF(int32_t, m, 0x404) = 11;
    const int32_t kind = *(const int32_t *)((const uint8_t *)MF(rmesh_ctx *, m, 0x1e0) + 0x7c);
    if (kind) MF(int32_t, m, 0x404) = kind;
    MF(int32_t, m, 0x100) = 1;
    if (type == 1) {
        MF(float, m, 0xdc) = 999.0f;                                   /* .rdata 0x52fbec */
        MF(float, m, 0xe0) = 999.0f;
    } else {
        MF(float, m, 0xdc) = 0.0f;
        MF(float, m, 0xe0) = 0.0f;
        MF(float, m, 0xd8) = 0.0f;
        MF(float, m, 0xd4) = 0.0f;
    }
    char dir[264];
    strcpy(dir, model);
    unsigned char *sl = mbcs_rchr((const unsigned char *)dir, '\\');  /* _mbsrchr 0x4f71f6 */
    if (sl) sl[1] = 0;
    MF(int32_t, m, 0x2d4) = a;
    if (b) strcpy((char *)m + 0x25c, (const char *)b);
    if (c) {
        strcpy((char *)m + 0x27c, (const char *)c);
        if (m[0x27c] && MF(int32_t, m, 0x2d4) == 0) MF(int32_t, m, 0x2d4) = 1;
    }
    if (d) strcpy((char *)m + 0x29c, (const char *)d);
    char path[264 + 0x54];                     /* retail's is 264 bytes (the model's names: 80 each) */
    const uint8_t *md = (const uint8_t *)MF(rmesh_ctx *, m, 0x1e0);
    if (md[0xbc]) {
        z_path(path, dir, (const char *)md + 0xbc);
        if (C->col_load_c(m + 0x438, path, 2) < 0) {
            rt_format(msg, 0x12c, *g_dw.load_code, path, 0);
            rt_throw(137, ".\\object\\go_mesh.cpp", msg);
        }
        gm->cast_c = 1;
    }
    md = (const uint8_t *)MF(rmesh_ctx *, m, 0x1e0);
    if (md[0x10c]) {
        z_path(path, dir, (const char *)md + 0x10c);
        if (C->col_load_b(m + 0x424, path, 2) >= 0) {
            *g_map_z = 1;
            gm->cast_b = 1;
        }
    }
    md = (const uint8_t *)MF(rmesh_ctx *, m, 0x1e0);
    if (md[0x15c]) {
        z_path(path, dir, (const char *)md + 0x15c);
        if (C->col_load_a(m + 0x410, path, 2) >= 0) gm->cast_a = 1;
    }
    rmesh_ctx *ctx = MF(rmesh_ctx *, m, 0x1e0);
    MF(float, m, 0x384) = 1.0f;
    MF(float, m, 0x388) = 1.0f;
    MF(int32_t, m, 0x380) = 0;
    m[0x2c4] = 1;
    ranim_ctl *ctl = (ranim_ctl *)(void *)(m + 0x2e0);
    C->anim_init(ctl, ctx, (uint32_t)(ctx->nseqs != 0) | 4u);
    anim_set(ctl, MF(int32_t, m, 0x380), 0, 0, 0xffffffffu);
    anim_ctl_pose(ctl, &gm->xform, &gm->pre);
    mesh_xform(gm);
}
