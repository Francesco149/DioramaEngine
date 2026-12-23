/* gmisc2.c — the title's menu picks, GoWndDialog's pick / message set-up, GoSkyBox's set-up, the sword trails' .sl2
 * archives, the device reset's texture re-hook, the cache's purge, a particle's hit start, GoBoss2's draw and two GoWndMain2
 * flag thunks. See gmisc2.h. x87: every float store retail makes (fstp dword) is xf32(); sums and products at the thread's
 * precision (long double here); .rdata constants as read from the exe (peek.py). */
#include "gmisc2.h"
#include <stdio.h>
#include <string.h>
#include "gactnew.h"
#include "gboss4.h"
#include "gboss5.h"
#include "gdevice.h"
#include "gobj.h"
#include "gsave.h"
#include "gscr_scene.h"
#include "gscr_sys.h"
#include "gscr_wnd.h"
#include "gscript.h"
#include "gsound.h"
#include "gwnddialognew.h"
#include "gwndzzz.h"
#include "nnk.h"
#include "pstats.h"
#include "rflush.h"
#include "rmenu.h"
#include "rfx.h"
#include "rmesh.h"
#include "rsprite.h"
#include "rstate.h"
#include "rterror.h"
#include "rtext.h"
#include "rxform.h"
#include "strutil.h"
#include "sysapi.h"
#include "retail_data.h"

#ifdef DE_GAME_YSF   /* Felghana: GoWndDialog's two so far */
#include "gres.h"
#include "ysf/scene.h"
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#else

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline float rdf(const void *p) { float f; memcpy(&f, p, 4); return f; }

/* ---------------------------------------------------------------- the port's own bindings (rhost binds retail's) */
static uint8_t s_diff_pick;
RETAIL_STATIC(0x5682d8, const float, s_sky_box, [72]) = {      /* .data 0x5682d8 (peek.py) */
    -1, 1, 1, -1, -1, 1, 1, 1, 1, 1, -1, 1,   1, 1, -1, 1, -1, -1, -1, 1, -1, -1, -1, -1,
    1, 1, 1, 1, -1, 1, 1, 1, -1, 1, -1, -1,   -1, 1, -1, -1, -1, -1, -1, 1, 1, -1, -1, 1,
    -1, 1, -1, -1, 1, 1, 1, 1, -1, 1, 1, 1,   -1, -1, 1, -1, -1, -1, 1, -1, 1, 1, -1, -1,
};
static const char *const s_fx_names[8] = { "sword0", "sword1", "sword2", "sword3", "sword4", "sword5", "sword7", "sword8" };
#define CB(f) ((uint32_t)(uintptr_t)(f))
gmisc2_refs g_gmisc2 = { &s_diff_pick, CB(title_pick_standard), CB(title_pick_cata), CB(title_diff_again),
                         { CB(title_diff0), CB(title_diff1), CB(title_diff2) }, CB(title_back), s_sky_box, s_fx_names };
#undef CB

static void *m2_new(void *o) { return main2_new(o); }
static uint8_t s_no_steam[0x10];          /* the port has no Steam (its presence calls never run with steam_on 0) */
static void *no_ctx(const void *key) { (void)key; return s_no_steam; }
static void no_stats(void *st) { (void)st; }
static void port_pick_fn(uint32_t fn, rdialog *w) { (void)w; ((void (*)(void))(uintptr_t)fn)(); }
/* PORT-DEBT(gmisc2-calls, stub, 0x4df590): the message's text object (0x4df590: its texture and DC) is not created — the
 * port's own build reports success and measures without it; the purge's model release (0x4e7fc0) as gcache.c's (the port's
 * own build loads no models into the cache) */
static int32_t no_text_init(rtext *t, HFONT font, uint32_t w, uint32_t h, uint8_t hires) { return 0; }
static void ext_replace(char *path, const char *ext) { path_set_ext(path, ext); }   /* 0x4c3de0 (strutil.c) */
static void no_model_free(rc_rec *r) { (void)r; }
/* the mirror targets' re-hooks (gdevice.c, gboss4.c, gboss5.c; EAX unread by 0x430270) */
static void rh_b1(void *o) { boss1_tex_reset(o); }
static void rh_b2(void *o) { boss2_tex_reset(o); }
static void rh_b3(void *o) { boss3_tex_reset(o); }
static void rh_b4(void *o) { boss4_tex_reset(o); }
static void rh_b5(void *o) { boss5_tex_reset(o); }
static void rh_b7(void *o) { boss7_tex_reset(o); }
static void rh_xx(void *o) { xx_tex_reset(o); }
gmisc2_calls g_gmisc2_calls = {
    m2_new, main2_open, no_ctx, no_stats, ta_unlocked, m2_new, main2_open,
    title_mode_pick, title_mode_pick, title_mode_pick,
    dialog_layout,
    game_reset, demo_end, music_fade, game_reset, demo_end, music_fade,
    port_pick_fn, script_start,
    no_text_init,
    ext_replace, unpack_load, scene_file_free, scene_file_free,
    rh_b1, rh_b2, rh_b3, rh_b4, rh_b5, rh_b7, rh_xx,
    no_model_free,
    gs_play_at, fx_spawn,
    game_reset, demo_end, music_fade,
    dialog_layout,
};

/* ================================================================ the title's picks */

/* the window GoWndMain2 opens on `tab` from the title — only with no GoWndMain2 / GoWndShop2 alive (pools 0x559fe4 / 0x55a008:
 * their counts 0x559ff0 / 0x55a014) */
static void main2_from_title(int32_t tab, void *(*mk)(void *o), void (*open)(wg_main2 *w, int32_t tab))
{
    if (g_gobj.pool[GP_WNDMAIN2].n != 0 || g_gobj.pool[GP_WNDSHOP2].n != 0) return;
    void *o = pool_alloc(&g_gobj.pool[GP_WNDMAIN2], 0x180);            /* 0x445a40 */
    wg_main2 *w = o ? mk(o) : NULL;
    if (w) open(w, tab);
}

/* FUN_00498490: New Game — the main menu's row 0, 0x578c10 0, the title's mode 1 (the difficulty menu), the ranking faded in */
void title_pick_new(void)
{
    *g_dw.main_row = 0;
    *g_dw.lift = 0;
    *g_dw.title_mode = 1;
    g_dw.fx->rank_on = 1;
}

/* FUN_004984b0: Time Attack — not from the story (0x577cf6 0), the other overlay on, the main menu's row 2, 0x578c10 1 (a time
 * attack), the title's mode 1 (the difficulty menu) */
void title_pick_ta(void)
{
    *g_dw.story = 0;
    g_dw.fx->extra_on = 1;
    *g_dw.main_row = 2;
    *g_dw.lift = 1;
    *g_dw.title_mode = 1;
}

/* FUN_004987d0: Load Game — the main menu's row 1; GoWndMain2 (0x49ba10) opened on tab 2 (0x49bb60) */
void title_pick_load(void)
{
    const gmisc2_calls *c = &g_gmisc2_calls;
    *g_dw.main_row = 1;
    main2_from_title(2, c->m2_new_load, c->m2_open_load);             /* 0x49882b / 0x498844 */
}

/* FUN_00498860: Options — Steam up and not off: the stats interface's slot 17 (SteamInternal_ContextInit(0x557710) + 0xC,
 * [vt + 0x44]); the main menu's row 2 + (the time attack unlocked, 0x42e760); GoWndMain2 opened on tab 4 */
void title_pick_opt(void)
{
    const gmisc2_calls *c = &g_gmisc2_calls;
    if (*g_dw.steam_on && !*g_dw.steam_off) {
        const uint8_t *ctx = c->steam_ctx(g_dw.steam_key);             /* 0x498898 */
        void *st;
        memcpy(&st, ctx + 0xc, sizeof st);
        c->stats_req(st);                                              /* 0x4988a9 */
    }
    const uint8_t un = c->ta_unlocked();                               /* 0x4988ab */
    *g_dw.main_row = (uint8_t)((un != 0) + 2);
    main2_from_title(4, c->m2_new_opt, c->m2_open_opt);               /* 0x4988ef / 0x498908 */
}

/* FUN_004993b0 / FUN_004993d0 / FUN_004993f0: a difficulty (0x578c0f 0 / 1 / 2) — then in a time attack (0x578c10 == 1) the
 * mode picker 0x499bb0, else 0x4992a0 (tail jumps) */
void title_diff0(void)
{
    *g_gmisc2.diff_pick = 0;
    if (*g_dw.lift == 1) g_gmisc2_calls.pick_ta0();
    else title_mode_pick2();
}
void title_diff1(void)
{
    *g_gmisc2.diff_pick = 1;
    if (*g_dw.lift == 1) g_gmisc2_calls.pick_ta1();
    else title_mode_pick2();
}
void title_diff2(void)
{
    *g_gmisc2.diff_pick = 2;
    if (*g_dw.lift == 1) g_gmisc2_calls.pick_ta2();
    else title_mode_pick2();
}

/* FUN_004992a0: the mode picker — a GoWndDialog (pool 0x559fc0, 0x2560 bytes) at (104, 184), its header line "<nocount>" + 17
 * spaces, frameless (+0x18AB), the lines Standard Mode (0x499200) / Catastrophe Mode (0x499250) / Cancel (0x499410), laid out,
 * input on, the cancel line 3 (unlike 0x499bb0: the cursor left on line 1) */
void title_mode_pick2(void)
{
    const gmisc2_refs *g = &g_gmisc2;
    void *o = pool_alloc(&g_gobj.pool[GP_WNDDIALOG], 0x2560);         /* 0x4992ce → 0x435d20 */
    rdialog *w = o ? dialog_new(o) : NULL;                             /* 0x4992e5 → 0x49a7e0 */
    if (!w) return;
    const float at[2] = { 104.0f, 184.0f };                            /* .rdata 0x52db68, 0x532354 */
    dialog_setup(w, at, "<nocount>                 ", 0);              /* 0x49931e → 0x49a2f0; .rdata 0x533930 */
    w->frameless = 1;
    dialog_add(w, "Standard Mode", g->cb_standard);                    /* 0x499336 → 0x49a4a0 */
    dialog_add(w, "Catastrophe Mode", g->cb_cata);                     /* 0x499347 */
    dialog_add(w, "Cancel", g->cb_cancel);                             /* 0x499358 */
    g_gmisc2_calls.layout(w);                                          /* 0x49935f */
    dialog_input(w, 1);                                                /* 0x499368 → 0x49a7b0 */
    w->cancel = 3;
}

/* the run's start from the title: the new game's block (0x42f400(0, 0)), then GoWndDemo's live[0] (pool 0x559f9c: 0x559fa4's
 * list) ended (0x498940) and the music faded over 1500 ms (0x4d4e30) */
static void title_run(void (*reset)(int32_t, int32_t), void (*end)(gwnddemo *), void (*fade)(int32_t), int keep)
{
    const int32_t cata = *g_ps_catastrophe;
    reset(0, 0);
    *g_ps_catastrophe = keep ? cata : 0;
    gwnddemo *d = (gwnddemo *)g_gobj.pool[GP_WNDDEMO].live[0];
    if (!d) return;
    end(d);
    fade(1500);
}

/* FUN_00499200: Standard Mode — 0x57a014 0; in a time attack (0x578c10 == 1) the title's mode 2 (the time attack menu); else
 * the run starts (0x57a014 0 again after the reset) */
void title_pick_standard(void)
{
    const gmisc2_calls *c = &g_gmisc2_calls;
    *g_ps_catastrophe = 0;
    if (*g_dw.lift == 1) {
        *g_dw.title_mode = 2;
        return;
    }
    title_run(c->reset_std, c->end_std, c->fade_std, 0);               /* 0x499217 / 0x499234 / 0x49923e */
}

/* FUN_00499250: Catastrophe Mode — 0x499200's twin with 0x57a014 = 1 (written again after the reset: kept) */
void title_pick_cata(void)
{
    const gmisc2_calls *c = &g_gmisc2_calls;
    *g_ps_catastrophe = 1;
    if (*g_dw.lift == 1) {
        *g_dw.title_mode = 2;
        return;
    }
    title_run(c->reset_cata, c->end_cata, c->fade_cata, 1);            /* 0x499267 / 0x499284 / 0x49928e */
}

/* FUN_00499410: the mode picker's Cancel — the difficulty picker again: a GoWndDialog as 0x4992a0's (pool 0x559fc0, 0x2560
 * bytes, at (104, 184), the "<nocount>" header, frameless), the lines Normal / Hard / Nightmare (the names' pointers
 * .rdata 0x530b30..: rmenu.c rm_difficulty) with the picks 0x4993b0 / 0x4993d0 / 0x4993f0 and Cancel (0x498470), laid out,
 * input on; the cursor on the difficulty last picked (0x578c0f + 1: the header is row 0), the cancel line 4 */
void title_diff_again(void)
{
    const gmisc2_refs *g = &g_gmisc2;
    void *o = pool_alloc(&g_gobj.pool[GP_WNDDIALOG], 0x2560);         /* 0x49943e → 0x435d20 */
    rdialog *w = o ? dialog_new(o) : NULL;                             /* 0x499455 → 0x49a7e0 */
    if (!w) return;
    const float at[2] = { 104.0f, 184.0f };                            /* .rdata 0x52db68, 0x532354 */
    dialog_setup(w, at, "<nocount>                 ", 0);              /* 0x499492 → 0x49a2f0; .rdata 0x533930 */
    w->frameless = 1;
    for (int i = 0; i < 3; i++) dialog_add(w, rm_difficulty[i], g->cb_diff[i]);   /* 0x4994ac / 0x4994bf / 0x4994d1 */
    dialog_add(w, "Cancel", g->cb_back);                               /* 0x4994e2; .rdata 0x533904 */
    g_gmisc2_calls.layout_cancel(w);                                   /* 0x4994e9 */
    dialog_input(w, 1);                                                /* 0x4994f2 → 0x49a7b0 */
    w->sel = (int32_t)*g_dw.difficulty + 1;                            /* movzx; inc: +0x18CC */
    w->cancel = 4;                                                     /* +0x18D4 */
}

/* FUN_00498470: the picker's Cancel — the title's mode 0 (the main menu), both overlays faded out; AL 0 */
uint8_t title_back(void)
{
    *g_dw.title_mode = 0;
    g_dw.fx->rank_on = 0;
    g_dw.fx->extra_on = 0;
    return 0;
}

/* FUN_004989e0: a time attack stage's start (GoWndZzz's) — the run starts with 0x57a014 kept across the reset */
void ta_stage_begin(void)
{
    const gmisc2_calls *c = &g_gmisc2_calls;
    title_run(c->reset_ta, c->end_ta, c->fade_ta, 1);                  /* 0x4989eb / 0x498a05 / 0x498a0f */
}

/* FUN_00498440: the map record by directory (0x440b30(map, 1)): found, its id (the record's first word) into +0x2BC */
void demo_map_set(gwnddemo *w, const char *map)
{
    const uint16_t *r = map_find(map, 1);                              /* 0x49844a → 0x440b30 (ported, pure; depth 0xc) */
    if (r) w->map = *r;
}

/* ================================================================ GoWndDialog */

#endif
/* FUN_0049a750 / YSF_004c2200: a line picked — its callback (+0x100, a retail address; call eax with ECX the dialog), then its label
 * (non-empty) started as a script (0x43e070(label, 0, 0, 0, 0)). The line index unchecked */
void dialog_pick(rdialog *w, int32_t line)
{
    rdialog_line *l = &w->line[line];
#ifdef DE_GAME_YSF
    if (l->fn) ((void (*)(void))(uintptr_t)l->fn)();                   /* 0x4c2214 */
    if (l->label[0]) yscript_start(l->label, 0, 0, 0, 0);
#else
    if (l->fn) g_gmisc2_calls.pick_fn(l->fn, w);                       /* 0x49a768 */
    if (l->label[0]) g_gmisc2_calls.pick_script(l->label, 0, 0, 0, 0); /* 0x49a783 */
#endif
}

/* FUN_0049a0f0 / YSF_004c1bb0: a script's message — no choices (no_select 1); the first line's text (empty for NULL) with its escapes
 * (0x49d960) and the text substitutions (0x447270, cap 0x100); one line, the text area at `at`, the icon; the first line's
 * text object (0x4df590: font 0x577790 [0], 256 × 60, HighResoText; failed: RuntimeError, go_wnddialog.cpp:93, the status's
 * text) measured (0x4df680: gap 8): glyphs (0x7FFF0000 for an empty text), grew 1, clear 1; the cursor's width = the width
 * (int → float); icon 255: line 0's x 0, w = width + 24; else line 0's x 56, w = width + 32 + 24 + 24 (qwords 0x52d030 /
 * 0x52fbb0); h = the height + 16 (int → float), line 0's y = (h − the height) × 0.5 (qword 0x52dab8) */
void dialog_msg(rdialog *w, const float *at, int32_t icon, const char *s)
{
    char *str = w->line[0].str;
    w->no_select = 1;
    str[0] = 0;
    if (s) {
        char *d = str;
        while ((*d++ = *s++)) {}
#ifdef DE_GAME_YSF
        ystr_escapes(str, 0);
#else
        str_escapes(str);                                              /* 0x49a13e → 0x49d960 (ported; (str, 0): the 0 unread;
                                                                        * depth 0x578) */
#endif
        str_subst_apply(str, 0x100);                                   /* 0x49a149 → 0x447270 (ported; depth 0x580) */
    }
    w->x = xf32(at[0]);                                                /* fld / fstp dword */
    w->lines = 1;
    w->y = xf32(at[1]);
    w->icon = icon;
    rtext *t = &w->text[0];
#ifdef DE_GAME_YSF
    const int32_t hr = rt_setup(t, g_rs_channel_fonts[0], 0x100, 0x3c, *g_gwnddialognew.hires);
#else
    const int32_t hr = g_gmisc2_calls.text_init(t, g_rs_channel_fonts[0], 0x100, 0x3c, *g_gwnddialognew.hires);   /* 0x49a192 */
#endif
    if (hr < 0) {
        char msg[300];
        rt_format(msg, sizeof msg, hr, 0, 0);                          /* 0x4c3f70: the code alone */
        rt_throw(93, ".\\object\\go_wnddialog.cpp", msg);
    }
    rtextline l;
    memset(&l, 0, sizeof l);                                           /* retail zeroes +0x00..+0x23 (the rest unread) */
    l.str = str;
    l.gap = 8;
    rt_measure(t, &l);                                                 /* 0x49a22a → 0x4df680 (ported; depth 0x574) */
    w->glyphs = (int32_t)l.done;
    w->grew = 1;
    w->clear = 1;
    if (!str[0]) w->glyphs = 0x7fff0000;
    const float cw = xf32((long double)l.vw);                          /* fild; fstp dword; fld */
    w->cursor_w = cw;                                                  /* fst */
    long double ww;
    if (w->icon == 0xff) {
        w->line[0].x = 0.0f;
        ww = (long double)cw + 24.0L;
    } else {
        w->line[0].x = 56.0f;                                          /* .rdata 0x52da94 */
        ww = (long double)cw + 32.0L;
        ww = (ww + 24.0L) + 24.0L;                                     /* fadd st(1), st; faddp */
    }
    w->w = xf32(ww);
    const float h = xf32((long double)(int32_t)((uint32_t)l.vh + 16u));   /* fild; fstp dword; fld */
    w->h = h;                                                          /* fst */
    w->line[0].y = xf32(((long double)h - (long double)l.vh) * 0.5L);  /* fisub; fmul qword */
}

#ifndef DE_GAME_YSF
/* ================================================================ GoSkyBox */

/* FUN_00497bd0: GoSkyBox's set-up (its arguments unread) — +0x290 "data\map\b_010\b_010.ymo" with its extension ".sbx"
 * (0x4c3de0), "%s.z" (0x4c36d0) unpacked (0x4c1f00; absent: RuntimeError 0x80FF0009, go_skybox.cpp:65, the name); the entry's
 * +0x10..+0x1F into +0x160 (+0x160 the scale); released (0x4c1de0); the 24 corners (.data 0x5682d8) × the scale into the
 * faces +0x170; the handle released again (its unwind slot) */
void skybox_setup(void *sky, int32_t a, const uint8_t *rec, const float *scale)
{
    (void)a;
    (void)rec;
    (void)scale;
    const gmisc2_calls *c = &g_gmisc2_calls;
    uint8_t *o = sky;
    char *path = (char *)o + 0x290;
    memcpy(path, "data\\map\\b_010\\b_010.ymo", 25);                  /* rep movsd ×6 + movsb (.rdata 0x533810) */
    c->sky_ext(path, ".sbx");                                          /* 0x497c2d */
    char buf[264];
    path_z(buf, path);                                                 /* 0x497c41 → 0x4c36d0 (ported; depth 0x694) */
    unpack_buf u = { 0, 0 };
    const uint8_t *e = c->sky_unpack(&u, buf);                         /* 0x497c66 */
    if (!e) {
        char msg[300];
        rt_format(msg, sizeof msg, (int32_t)0x80ff0009u, buf, 0);      /* 0x497c8a → 0x4c3f70 */
        rt_throw(65, ".\\object\\go_skybox.cpp", msg);
    }
    memcpy(o + 0x160, e + 0x10, 16);                                   /* dwords */
    c->sky_free(&u);                                                   /* 0x497cf9 */
    float *dst = &((rsky *)sky)->face[0][0][0];
    const float *src = g_gmisc2.sky_box;
    for (int i = 0; i < 72; i++) {
        const float k = rdf(o + 0x160);                                /* re-read per corner (fld; fstp dword) */
        dst[i] = xf32((long double)src[i] * k);
    }
    c->sky_free2(&u);                                                  /* 0x497f46 */
}

/* ================================================================ the sword trails' archives */

#endif   /* !DE_GAME_YSF: the effect file below is both games' */
/* FUN_004ba650 / YSF_005072b0: an .sl2 archive into `it` — nnk_open (failed: the handle reset (0x4d31e0), its result); the 0x1C-byte header
 * read over +0x00 (got NULL); stride 12n + 8; new[] 28n + 6 ntri + 16 nseq + nframes × stride (32-bit) → +0x30, read whole;
 * verts = the block, last −1 (.rdata 0x52f828), seq = verts + 28n, frames = seq + 16 nseq; the handle reset; 0 */
int32_t sl2_load(ritem52 *it, const char *path)
{
    nnk_file f = { 0, 0 };
    const int32_t o = nnk_open(&f, path);                              /* 0x4ba690 → 0x4d3820 (ported; depth 0x2c) */
    if (o < 0) {
        f.e = NULL;                                                    /* 0x4ba6a7 → 0x4d31e0 */
        return o;
    }
    nnk_read(&f, it, 0x1c, NULL);                                      /* 0x4ba6bb → 0x4d3240 (depth 0x34) */
    const uint32_t n = it->n, nf = it->nframes, nseq = it->nseq;
    const uint32_t vsz = 28u * n, ssz = 16u * nseq;
    const uint32_t stride = 12u * n + 8u;
    const uint32_t sz = nf * stride + ssz + 6u * it->ntri + vsz;
    it->stride = stride;
    uint8_t *buf = g_sys.new_arr(sz);                                  /* 0x4ba6f8 → 0x4f5c68 operator new[] (depth 0x2c) */
    it->buf = buf;
    nnk_read(&f, buf, sz, NULL);                                       /* 0x4ba70b (its result unread) */
    it->verts = (rvert28 *)(void *)it->buf;
    it->last = -1.0f;
    it->seq = (uint8_t *)it->buf + vsz;
    it->frames = (uint8_t *)it->seq + ssz;
    f.e = NULL;                                                        /* 0x4ba735 → 0x4d31e0 */
    return 0;
}
#ifndef DE_GAME_YSF

/* FUN_0042fe00: the 8 trails "data\effect\%s.sl2" (sword0..5, 7, 8) into 0x57ca08 [8] (0x4ba650); a failure: RuntimeError
 * (g_gfx.cpp:35, the status and the name) */
int32_t effects_sl2_load(void)
{
    int32_t r = 0;
    for (int i = 0; i < ITEMS52_N; i++) {
        char buf[264];
        snprintf(buf, sizeof buf, "data\\effect\\%s.sl2", g_gmisc2.fx_names[i]);   /* 0x42fe36 sprintf */
        r = sl2_load(&g_items52[i], buf);                              /* 0x42fe48 (depth 0x64c below the aligned base) */
        if (r < 0) {
            char msg[300];
            rt_format(msg, sizeof msg, r, buf, 0);                     /* 0x42fe8b → 0x4c3f70 */
            rt_throw(35, ".\\gfx\\g_gfx.cpp", msg);
        }
    }
    return r;
}

/* ================================================================ the device reset's re-hook */

/* FUN_00430270: the scene's ten triangle lists' textures (0x5e6130 + 20k + 0x10) from the image slots 30, 31, 32, 15, 15, 33,
 * 34, 35, 36, 16 (0x5780d8 ..: 0x578060 + 4 × slot; retail's store order); each boss alive (pools 2..7: live[0] of 0x559d88,
 * 0x559dac, 0x559dd0, 0x559df4, 0x559e18, 0x559e3c — the last GoBoss7's 0x482090 — the lead's "GoBoss8" —, pool GP_BOSS7) re-hooks its
 * mirror target; each GoXx of sub 26 (pool 16: its count and list read once, last to first) its own */
void tex_rehook(void)
{
    const gmisc2_calls *c = &g_gmisc2_calls;
    rtrilist *L = g_rquads->lists;
    IDirect3DBaseTexture9 **t = g_imgtex;
    L[0].tex = (uint32_t)(uintptr_t)t[30];
    L[1].tex = (uint32_t)(uintptr_t)t[31];
    L[3].tex = (uint32_t)(uintptr_t)t[15];
    L[4].tex = (uint32_t)(uintptr_t)t[15];
    L[2].tex = (uint32_t)(uintptr_t)t[32];
    L[5].tex = (uint32_t)(uintptr_t)t[33];
    L[6].tex = (uint32_t)(uintptr_t)t[34];
    L[7].tex = (uint32_t)(uintptr_t)t[35];
    L[8].tex = (uint32_t)(uintptr_t)t[36];
    L[9].tex = (uint32_t)(uintptr_t)t[16];
    void *b;
    if ((b = g_gobj.pool[GP_BOSS1].live[0])) c->tex_boss1(b);          /* 0x4302e5 */
    if ((b = g_gobj.pool[GP_BOSS2].live[0])) c->tex_boss2(b);          /* 0x4302f5 */
    if ((b = g_gobj.pool[GP_BOSS3].live[0])) c->tex_boss3(b);          /* 0x430306 */
    if ((b = g_gobj.pool[GP_BOSS4].live[0])) c->tex_boss4(b);          /* 0x430317 */
    if ((b = g_gobj.pool[GP_BOSS5].live[0])) c->tex_boss5(b);          /* 0x430327 */
    if ((b = g_gobj.pool[GP_BOSS7].live[0])) c->tex_boss7(b);          /* 0x430338 */
    const int32_t n = (int32_t)g_gobj.pool[GP_XX].n;                   /* 0x559f84 */
    void **live = g_gobj.pool[GP_XX].live;                             /* 0x559f80 */
    for (int32_t i = n - 1; i >= 0; i--) {                             /* add esi, −1; js */
        gobj *x = live[i];
        if (x->sub == 26) c->tex_xx(x);                                /* 0x43035a */
    }
}

/* ================================================================ the resource cache */

/* FUN_004dc250: the cache made (0x5e64c8), list 1 then 0: each resident record (keep 2) with refs ≤ 1 freed by its type (0 the
 * texture 0x4de620, 1 the model 0x4e7fc0, others none) and erased (0x4dc0f0: the walk goes on at the iterator it returns);
 * the others stepped over. (The _SECURE_SCL checks 0x4fbf0e not ported: gcache.h) */
void rc_purge(void)
{
    if (!*g_rc.lists) return;
    for (int32_t off = 24; off >= 0; off -= 24) {
        rc_list *l = (rc_list *)(void *)((uint8_t *)*g_rc.lists + off);   /* 0x5e64c8 re-read */
        rc_rec *r = l->first;
        rc_aux *aux = l->aux;
        while (r != l->last) {                                         /* +0x10 re-read each step */
            if (r->keep == 2 && r->refs <= 1) {
                if (r->type == 0) rc_tex_free(r);                      /* 0x4dc324 → 0x4de620 (ported; depth 0x20) */
                else if (r->type == 1) g_gmisc2_calls.purge_model(r);  /* 0x4dc30f */
                rc_iter it;
                rc_erase(l, &it, aux, r);                              /* 0x4dc332 → 0x4dc0f0 (ported; depth 0x2c) */
                aux = it.aux;
                r = it.ptr;
            } else {
                r++;
            }
        }
    }
}

/* ================================================================ a particle's hit */

/* FUN_0042a260 (thiscall on GoParticle +0x160, retn 10h): a hit start — with `a`, or the definition's +0x88C 2 (0: nothing,
 * 0): the system dying (+0x14), its effect's +0x194 1 and +0x190 the fade rate (+0x68); 1. Then with the definition's effect
 * id (+0x11, unless its +0x10 ≥ 2 and the system is culled): id 0xAA on an effect whose +0x198 is 's' plays sound 176 at
 * the particle (+0x90); the effect spawned there (0x429a20: the system's rotation, scale 1 (.rdata 0x537380), under water
 * by the effect's mode 9, its side, its stats +0xD4, 0, 1, 0, 0, −1). b and c unread */
int32_t particle_hit_start(gpsys *s, void *o, int32_t a, const void *b, const void *c)
{
    (void)b;
    (void)c;
    const gmisc2_calls *k = &g_gmisc2_calls;
    uint8_t *p = o;
    int32_t started = 0;
    if (a == 0) {
        const uint8_t m = s->def[0x88c];
        if (m == 0) return 0;
        if (m == 2) a = 1;
    }
    if (a != 0) {
        uint8_t *fx = (uint8_t *)s->owner;
        s->dying = 1;
        fx[0x194] = 1;
        memcpy((uint8_t *)s->owner + 0x190, &s->fade_rate, 4);
        started = 1;
    }
    const uint8_t id = s->def[0x11];
    if (id == 0) return started;
    if (s->def[0x10] >= 2 && s->stop) return started;
    float *at = (float *)(void *)(p + 0x90);
    if (id == 0xaa) {
        const uint8_t *owner;
        memcpy(&owner, p + 0x160, sizeof owner);
        if (owner[0x198] == 0x73) k->hit_se(176, at);                   /* 0x42a2e4 */
    }
    const uint8_t *fx = (const uint8_t *)s->owner;
    const float one[3] = { 1.0f, 1.0f, 1.0f };                        /* .rdata 0x537380..0x537388 */
    k->hit_fx(s->def[0x11], at, s->rot, one, fx[0x199] == 9, fx[0x197], fx + 0xd4, 0.0f, 1.0f, 0, 0, -1);   /* 0x42a354 */
    return started;
}

/* ================================================================ GoBoss2's draw */

/* FUN_00473090: its model (tree flags 0x100, 0x300 with DP3Bump 0x5676ad) at its alpha (+0x210 → the context's +0x1D0), morphed
 * by the face's cross-fade (+0x270), with c23 = the flash (+0x218, 0x4d8fc0) while that is non-zero (NaN counts), reset to 0
 * afterwards */
void boss2_draw(drawrec *r, bs2_boss *o)
{
    (void)r;
    uint8_t glow = 0;
    if (!(0.0f == o->flash)) {                                         /* fcomp; test ah, 44h; jnp */
        glow = 1;
        rs_upload_glow(o->flash);                                      /* 0x4730b1 (ported; depth 0xc) */
    }
    const uint32_t flags = *g_dp3bump ? 0x300 : 0x100;
    o->ctx[0]->alpha = o->alpha;
    rs_draw_tree_morphed(o->ctx[0], flags, (const rmorph *)(const void *)&o->face_prev);   /* 0x4730ec (ported; depth 0x10) */
    if (glow) rs_upload_glow(0.0f);                                    /* 0x4730fd (depth 4) */
}

/* ================================================================ GoWndMain2's thunks */

/* FUN_0049bb30 / FUN_0049c890: the state's bit 0 cleared (+0x11) */
void main2_clear0_a(gobj *o) { o->state &= (uint8_t)~1u; }
void main2_clear0_b(gobj *o) { o->state &= (uint8_t)~1u; }
#endif
