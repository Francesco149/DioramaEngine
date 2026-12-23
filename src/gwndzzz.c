/* gwndzzz.c — GoWndZzz's update, the title's time attack menu. See gwndzzz.h. x87: the cursor's x / y each stored as a
 * float (`fild; fstp dword`, wf32); every compare is ordered (unordered: no row); the rows' divide and the page count's are
 * retail's `fdiv qword` at the thread's precision (long double here, the same control word under rhost). */
#include "gwndzzz.h"
#include "gmisc2.h"
#include <math.h>
#include "crt.h"
#include <string.h>
#include "gobj.h"
#include "gplitem.h"
#include "gscr_sys.h"
#include "gsound.h"
#include "rcursor.h"
#include "rflush.h"
#include "rinput.h"
#include "rtitle.h"
#include "gwnddialognew.h"
#include "geffect.h"

#ifdef DE_GAME_YSF
#include "ysf/skybox.h"
#include "ysf/tamenu.h"
gwndzzz_refs g_gwndzzz;
gwndzzz_calls g_gwndzzz_calls;
gwndzzz_class_refs g_gwndzzz_class;
enum { STAGES = 16, TA_RECS = 48, MODE_BACK = 1, MODE_RUN = 3, MX = 124, MY = 64 };
#else
enum { STAGES = 18, TA_RECS = 54, MODE_BACK = 5, MODE_RUN = 6, MX = 0xe0, MY = 0x54 };
static uint8_t s_whole, s_follow, s_title_mode, s_story_flag;
static int8_t s_stage;
static gleaderboard *s_lb;                /* the port's own build: no Steam */
static ta_record s_rec[54], s_rec_cat[54];
static const char *const s_stage_map[18] = {   /* .rdata 0x533d48 */
    "s_06\\s_0699\\", "s_06\\s_0699\\", "s_25\\s_2504\\", "s_50\\s_5399\\", "s_20\\s_2099\\", "s_05\\s_0507\\",
    "s_30\\s_3016\\", "s_55\\s_5521\\", "s_55\\s_5599\\", "s_46\\s_4699\\", "s_05\\s_0507\\", "s_10\\s_1008\\",
    "s_55\\s_5521\\", "s_30\\s_3016\\", "s_70\\s_7199\\", "s_70\\s_7499\\", "s_75\\s_7500\\", "s_20\\s_2009\\" };
static void bar_cb(drawrec *r, uint32_t arg) { wndzzz_draw(r, (const void *)(uintptr_t)arg); }   /* rtitle.c FUN_0049f0b0 */
gwndzzz_refs g_gwndzzz = { &s_whole, &s_follow, &rinput_idx, rinput_slots, &rcursor_obj.mouse, &s_lb, &s_stage, &s_title_mode,
                           s_stage_map, "steamid", s_rec, s_rec_cat, bar_cb };
/* PORT-DEBT(wndzzz-calls, stub, 0x498440): the demo window's map (0x498440) and the time attack's start (0x4989e0) are not
 * ported — the port's own build calls nothing there. Steam's overlay (0x498650) and leaderboard find (0x49ebe0): the port
 * has no Steam (its leaderboard object stays 0, so they never run) */
static void *no_friends(void) { return 0; }
static void no_overlay(void *f, const char *dialog, uint32_t lo, uint32_t hi) {}
static void no_find(int32_t stage) {}
static void no_demo_map(void *demo, const char *map) {}
static void no_call(void) {}
gwndzzz_calls g_gwndzzz_calls = { gs_play, no_friends, no_overlay, gs_play, gs_play, gs_play, gs_play, no_find, gs_play, no_find,
                                  gs_play, no_demo_map, no_call, gs_play, gs_play, gs_play };

static uint8_t s_no_exit, s_ta_sword;
static int32_t s_sword, s_stage_n, s_level, s_gold, s_title_map, s_cata;
static float s_gauge[4], s_exp, s_579abc, s_exp_base;
static uint32_t s_ta_time[2];
static int32_t s_difficulty;
static rflash s_flash;
gta_refs g_gta = { &s_no_exit, &s_sword, &s_ta_sword, &s_stage_n, s_gauge, &s_exp, &s_579abc, &s_exp_base, &s_level, &s_gold,
                   s_stage_map + 1, &s_flash, &s_title_map, &s_cata, s_ta_time, &s_difficulty };
/* PORT-DEBT(ta-calls, stub, 0x440b30): the map lookup (0x440b30), the map change's start (0x43dcb0) and the records' file
 * (0x441b40 / 0x441e10) are not ported — the port's own build calls nothing there. The port has no Steam: the uploads never run */
static void no_upload(void *lb, uint32_t ms, int32_t *zero) {}
static const uint16_t *no_map(const char *dir, int32_t b) { return 0; }
static void no_go(int32_t map, int32_t b) {}
gta_calls g_gta_calls = { ta_rec_stage, ta_rec_run, no_map, no_go, no_call, no_call, no_upload, no_upload };
#endif

static inline float wf32(long double x) { volatile float v = (float)x; return v; }
static inline int32_t add32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }

enum { Z_END, Z_BACK, Z_GONE };           /* the step's exits: 0x4a1224 (the record), 0x4a119a (back), dead */

static void die(gwndzzz *w)
{
    gobj *o = (gobj *)w;
    o->state |= 2;
    o->flags &= ~0x80u;
}

/* the leaderboard's entries (0 not downloaded): the board's count (global) or those downloaded */
static int32_t lb_count(const gwndzzz *w, const gleaderboard *lb)
{
    if (!lb->ready) return 0;
    return w->board ? lb->got : lb->total;
}

/* this page's entry rows: the count less 15 × the page, at most 15 (signed) */
static int32_t lb_rows(const gwndzzz *w, int32_t n)
{
    const int32_t r = (int32_t)((uint32_t)n - (uint32_t)w->page * 15u);
    return r >= 15 ? 15 : r;
}

/* the keys: the row by the repeat's y (+0x30), wrapping in [0, n): below 0 the last, n or past the first */
static void key_row(gwndzzz *w, const ginput *in, int32_t n)
{
    const int32_t r = add32(w->row, in->rep_y);
    w->row = r;
    if (r < 0) w->row = n - 1;
    else if (r >= n) w->row = 0;
}

/* the mouse: x = cur_x − 224, y = cur_y − 84 (each a float); inside [0, 400) × [0, lim) the row ftol(y / 20) (.rdata
 * 0x52fbd8), else −1. 400: .rdata 0x534030 (double) */
static void mouse_row(gwndzzz *w, const ginput *in, long double lim)
{
    const float x = wf32((long double)(int32_t)((uint32_t)in->cur_x - (uint32_t)MX));
    const float y = wf32((long double)(int32_t)((uint32_t)in->cur_y - (uint32_t)MY));
    if (!(x >= 0.0f) || !((long double)x < 400.0) || !(y >= 0.0f) || !((long double)y < lim)) w->row = -1;
    else w->row = crt_ftol((long double)y / 20.0);
}

/* level 2, 0x12000 pressed (0x4a0b2b): the rows — this page's entries, with over 15 entries prev and next (else −5: none),
 * the board's kind, back (at or past it: −1) —; no row or back: back; not downloaded and no error: nothing; no entries or
 * an error: sound 0, page 0, refetch, the find again on error 1 (else the error cleared), row 0; an entry: sound 0, Steam's
 * overlay on its user; prev: sound 0, the page back (below 0: ftol(ceil(n / 15) − 1), the last); next: sound 0, the page
 * on (past the entries: 0); the kind: sound 0, the next of 3, page 0. Each a refetch and row 0 */
static int pick_entry(gwndzzz *w, gleaderboard *lb)
{
    const gwndzzz_refs *g = &g_gwndzzz;
    const gwndzzz_calls *c = &g_gwndzzz_calls;
    const int32_t n = lb_count(w, lb), rows = lb_rows(w, n);
    const int32_t off = w->board ? (int32_t)((uint32_t)w->page * 15u) : 0;
    int32_t prev, next, kind, back;
    if (n > 15) {
        prev = rows;
        next = rows + 1;
        kind = rows + 2;
        back = rows + 3;
    } else {
        prev = next = -5;
        kind = rows;
        back = rows + 1;
    }
    if (w->row >= back) w->row = -1;
    const int32_t r = w->row;
    if (r == -1 || r == back) return Z_BACK;
    if (!lb->ready && !lb->err) return Z_END;
    if (lb->total <= 0 || lb->err) {
        c->se_empty(0, 0x400);
        w->page = 0;
        w->fetched = 0;
        gleaderboard *l = *g->lb;                                          /* (re-read) */
        if (l->err == 1) c->lb_retry(*g->stage);
        else l->err = 0;
        w->row = 0;
        return Z_END;
    }
    if (r < rows) {
        c->se_entry(0, 0x400);
        void *f = c->friends();
        const gleader_entry *e = &(*g->lb)->entry[add32(w->row, off)];    /* (both re-read) */
        c->overlay(f, g->steamid, e->id[0], e->id[1]);
        return Z_END;
    }
    if (r == prev) {
        c->se_prev(0, 0x400);
        w->page = add32(w->page, -1);
        if (w->page < 0) {
            const volatile double q = (double)((long double)n / 15.0);   /* fdiv qword .rdata 0x52bf50; fstp qword */
            w->page = crt_ftol((long double)ceil(q) - 1.0);               /* _ceil 0x4fc3a0 (exact); .rdata 0x52c080 */
        }
    } else if (r == next) {
        c->se_next(0, 0x400);
        w->page = add32(w->page, 1);
        if ((int32_t)((uint32_t)n - (uint32_t)w->page * 15u) < 0) w->page = 0;   /* (retail: < 15, then < 0) */
    } else if (r == kind) {
        c->se_board(0, 0x400);
        if (++w->board > 2) w->board = 0;
        w->page = 0;
    } else return Z_END;
    w->fetched = 0;
    w->row = 0;
    return Z_END;
}

/* a whole sub-step's buttons and row */
static int step(gwndzzz *w, gleaderboard *lb, uint8_t steam)
{
    const gwndzzz_refs *g = &g_gwndzzz;
    const gwndzzz_calls *c = &g_gwndzzz_calls;
    const ginput *in = &g->in_slots[*g->in_idx];
#ifdef DE_GAME_YSF
    if (lb && *g_gwndzzz_class.story && w->level == 1 && (in->pressed & 0x12000)) return yzzz_story_pick(w) ? Z_END : Z_BACK;
#endif
    if (lb && w->level == 2 && (in->pressed & 0x12000)) return pick_entry(w, lb);
    const int32_t lv = w->level;
    if (lv == 1 && (in->pressed & 0x12000)) {                          /* a leaderboard's stage */
        if (w->row >= STAGES) w->row = -1;
        if (w->row == -1) return Z_BACK;
        c->se_lbstage(0, 0x400);
        *g->stage = (int8_t)(uint8_t)w->row;
        const int32_t r = w->row;
        w->level = 2;
        w->page = 0;
        w->fetched = 0;
        c->lb_find(r);
        w->row = 0;
        return Z_END;
    }
    if (lv == 0 && (in->pressed & 0x12000)) {                          /* a stage */
        c->se_stage(0, 0x400);
        if (steam) {
            if (w->row == STAGES) w->row = -2;                             /* the leaderboards */
            else if (w->row >= STAGES + 1) w->row = -1;
        } else if (w->row >= STAGES) w->row = -1;
        const int32_t r = w->row;
        if (r == STAGES || r == -1) return Z_BACK;
        if (r == -2) {
            w->level = 1;
            w->row = 0;
            return Z_END;
        }
        *g->title_mode = MODE_RUN;
        const int8_t s = (int8_t)(uint8_t)w->row;
        *g->stage = s;
        void *demo = g_gobj.pool[GP_WNDDEMO].live[0];                  /* 0x559fa4 */
#ifdef DE_GAME_YSF
        if (demo) ydemo_map_set(demo, g->stage_map[s]);
#else
        if (demo) c->demo_map(demo, g->stage_map[s]);
#endif
        ta_clear_new();                                                /* 0x49eeb0 */
        c->ta_begin();
        die(w);
        return Z_GONE;
    }
    if (in->pressed & 0x4000) return Z_BACK;
    if (lb && lv == 2) {                                               /* the leaderboard's rows */
        const int32_t got = lb_count(w, lb), rows = lb_rows(w, got);
        const int32_t n = got > 15 ? rows + 4 : rows + 2;
        if (*g->mouse == 1) mouse_row(w, in, (long double)(int32_t)((uint32_t)n * 20u));   /* (fild) */
        else key_row(w, in, n);
#ifdef DE_GAME_YSF
    } else if (lb && *g_gwndzzz_class.story && lv == 1) {
        yzzz_story_row(w, in);
#endif
    } else if (lv == 1 || !steam) {                                    /* the leaderboards' stages, or no Steam: 19 rows */
        if (*g->mouse == 1) mouse_row(w, in, (STAGES + 1) * 20.0f);                  /* .rdata 0x534028 */
        else key_row(w, in, STAGES + 1);
    } else {                                                           /* the stages with Steam (any level but 1, 2): 20 */
        if (*g->mouse == 1) mouse_row(w, in, (STAGES + 2) * 20.0);                   /* .rdata 0x534030 */
        else key_row(w, in, STAGES + 2);
    }
    return Z_END;
}

/* back (0x4a119a): sound 1; from the stages the title's mode 5 and the window dies; from the leaderboards' stages the
 * stages at row 18; from a leaderboard its stages at the stage's row */
static int back(gwndzzz *w)
{
    const gwndzzz_refs *g = &g_gwndzzz;
    const gwndzzz_calls *c = &g_gwndzzz_calls;
#ifdef DE_GAME_YSF
    const int story = *g_gwndzzz_class.story;
    switch (w->level == 1 && story ? 0 : w->level) {
#else
    switch (w->level) {
#endif
    case 0:
        c->se_back0(1, 0x400);
        *g->title_mode = MODE_BACK;
#ifdef DE_GAME_YSF
        if (story) yzzz_story_back();
#endif
        die(w);
        return Z_GONE;
    case 1:
        c->se_back1(1, 0x400);
        w->level = 0;
        w->row = STAGES;
        break;
    case 2:
        c->se_back2(1, 0x400);
        w->level = 1;
        w->row = *g->stage;
        break;
    }
    return Z_END;
}

/* FUN_004a0ad0 / YSF_004dfa10 (Felghana: 16 stages; from the story the leaderboards are by difficulty, ysf/tamenu.c): a whole sub-step — level 2 with Steam and 0x12000 pressed: the leaderboard's pick; level 1 and 0x12000: a
 * row past 17 is back, else sound 0, the stage (0x578c12), level 2, page 0, its leaderboard found (0x49ebe0), row 0; level
 * 0 and 0x12000: sound 0, then (Steam) row 18 the leaderboards (level 1, row 0), past it back; (no Steam) row 18 back; a
 * stage: the title's mode 6, the stage, GoWndDemo's map (0x498440), the records' new-best flags cleared, the time attack's
 * start (0x4989e0), dead; else 0x4000 pressed: back; else the row: the leaderboard's (its entries + prev / next + kind +
 * back), the leaderboards' stages' or no Steam (19 rows), the stages' with Steam (20) — the mouse while it steers, else the
 * keys' repeat. Back: sound 1 and up a level (from 0: the title's mode 5, dead). Drawing with a row: its record on layer 13
 * (key 0x04000000, the cursor bar 0x49f0b0) */
void wndzzz_update(gwndzzz *w)
{
    const gwndzzz_refs *g = &g_gwndzzz;
    gleaderboard *lb = *g->lb;
    const uint8_t steam = lb != 0;
    if (*g->whole) {
        int k = step(w, lb, steam);
        if (k == Z_BACK) k = back(w);
        if (k == Z_GONE) return;                                       /* (no record) */
    }
    if (!*g->follow || w->row == -1) return;
    drawrec_cb *r = draw_alloc(13, 0, 36);
    if (!r) return;
    r->h.key0 = 0x04000000;
    r->h.key1 = 0;
    r->fn = g->cb;
    r->arg = (uint32_t)(uintptr_t)w;
}

/* FUN_0049eeb0 / YSF_004e2260: the time attack's records' new-best flags (+0xA) cleared, the 54 of each table (record by record: the
 * normal one's, then Catastrophe's) */
void ta_clear_new(void)
{
    const gwndzzz_refs *g = &g_gwndzzz;
    for (int k = 0; k < TA_RECS; k++) {
        g->rec[k].fresh = 0;
#ifndef DE_GAME_YSF
        g->rec_cat[k].fresh = 0;
#endif
    }
}
#ifndef DE_GAME_YSF

/* FUN_004a0980: the run is over — the music faded out over 3000 ms (0x43d430), the fade toward 1 (its value kept), black, to
 * the title's map with a zero entrance record (as "Return to Title" 0x436480, without its time resets); the records' file
 * written (Catastrophe's in Catastrophe mode) */
void ta_end(void)
{
    const gta_refs *t = &g_gta;
    bgm_stop(3000);                                                    /* 0x43d430 */
    t->flash->target = 1.0f;
    t->flash->rgb = 0;
    t->flash->rgb2 = 0;
    uint8_t r[0x64];
    memset(r, 0, sizeof r);
    t->flash->pending_map = *t->title_map;
    memcpy(t->flash->spawn, r, sizeof r);
    if (*t->catastrophe > 0) g_gta_calls.save_cata();
    else g_gta_calls.save();
}

/* FUN_004a0a20 (the game update, the time attack's state 2): the worn sword noted; the exits off (a game over) — the end;
 * the stage's record (0x49eef0); a single boss (0x578c12 non-zero) — the end; the boss rush's last stage (17) — its total's
 * record (0x49efa0), the end; else the next stage: status 2 cured (0x44e990), the three gauges, Exp, +0xEC and the level's
 * Exp base 0, level 1, gold 0, the stage on, and its map (0x440b30) entered (0x43dcb0) */
void ta_start(void)
{
    const gta_refs *t = &g_gta;
    const gta_calls *c = &g_gta_calls;
    *t->ta_sword = (uint8_t)*t->sword;
    if (*t->no_exit) { ta_end(); return; }                             /* (tail jmp) */
    c->rec_stage();
    if (*g_gwndzzz.stage) { ta_end(); return; }
    if (*t->stage_n == 17) {
        c->rec_run();
        ta_end();
        return;
    }
    status_cure(2);                                                    /* 0x44e990 */
    const int32_t n = *t->stage_n;
    t->gauge[0] = 0.0f;
    t->gauge[1] = 0.0f;
    t->gauge[2] = 0.0f;
    *t->exp = 0.0f;
    *t->f_579abc = 0.0f;
    *t->exp_base = 0.0f;
    *t->level = 1;
    *t->gold = 0;
    *t->stage_n = n + 1;
    const uint16_t *m = c->map_find(t->stage_map1[n], 1);
    if (m) c->map_go(*m, 0);
}

/* a time into the records: ms = ftol-free 64-bit 1000 × frames / 60 (_aulldiv); with Steam the upload first (its zero slot);
 * then into the table (Catastrophe's when 0x57a014 > 0) at the record when it holds none or a longer one, flagged new */
static void ta_rec_put(uint32_t frames, uint32_t idx, void (*upload)(void *, uint32_t, int32_t *))
{
    const gta_refs *t = &g_gta;
    const uint32_t ms = (uint32_t)((uint64_t)frames * 1000u / 60u);
    gleaderboard *lb = *g_gwndzzz.lb;
    if (lb) {
        int32_t zero = 0;
        upload(lb, ms, &zero);
    }
    ta_record *r = *t->catastrophe > 0 ? &g_gwndzzz.rec_cat[idx] : &g_gwndzzz.rec[idx];
    if (r->ms == 0 || ms < r->ms) {
        r->ms = ms;
        r->fresh = 1;
    }
}

/* FUN_0049eef0: the stage's time (0x577cf8, frames; 0: nothing) into record [difficulty × 18 + stage] */
void ta_rec_stage(void)
{
    const gta_refs *t = &g_gta;
    if (t->ta_time[0]) ta_rec_put(t->ta_time[0], (uint32_t)(*t->stage_n + 18 * *t->difficulty), g_gta_calls.lb_stage);
}

/* FUN_0049efa0: the boss rush's total (0x577cfc) into its difficulty's record 0 */
void ta_rec_run(void)
{
    const gta_refs *t = &g_gta;
    if (t->ta_time[1]) ta_rec_put(t->ta_time[1], (uint32_t)(18 * *t->difficulty), g_gta_calls.lb_run);
}

/* the picks: gmisc2.c title_pick_standard 0x499200, title_pick_cata 0x499250, title_diff_again 0x499410 */
static int32_t s_tp_cata;
gtpick_refs g_gtpick = { &s_tp_cata, (uint32_t)(uintptr_t)title_pick_standard, (uint32_t)(uintptr_t)title_pick_cata,
                         (uint32_t)(uintptr_t)title_diff_again };
gtpick_calls g_gtpick_calls = { dialog_layout };

/* FUN_00499bb0: the title's mode picker — a GoWndDialog (pool 0x559fc0, 0x2560 bytes) at (104, 184), its header line
 * "<nocount>" + 17 spaces, frameless (+0x18AB), the lines Standard Mode / Catastrophe Mode / Cancel, laid out, input on, the
 * cancel line 3, the cursor on Catastrophe Mode (2) when 0x57a014 > 0 */
void title_mode_pick(void)
{
    const gtpick_refs *g = &g_gtpick;
    void *o = pool_alloc(&g_gobj.pool[GP_WNDDIALOG], 0x2560);         /* 0x435d20 */
    rdialog *w = o ? dialog_new(o) : NULL;
    if (!w) return;
    const float at[2] = { 104.0f, 184.0f };                            /* .rdata 0x52db68, 0x532354 */
    dialog_setup(w, at, "<nocount>                 ", 0);              /* .rdata 0x533930 */
    w->frameless = 1;
    dialog_add(w, "Standard Mode", g->cb_standard);
    dialog_add(w, "Catastrophe Mode", g->cb_cata);
    dialog_add(w, "Cancel", g->cb_cancel);
    g_gtpick_calls.layout(w);
    dialog_input(w, 1);
    w->cancel = 3;
    if (*g->catastrophe > 0) w->sel = 2;
}

/* the port's own GoWndZzz vtable (rhost binds retail's 0x533e30) */
static uint8_t vt_get10_zzz(gobj *o) { return ((const uint8_t *)o)[0x10]; }   /* 0x426bf0 */
static void vt_up_zzz(gobj *o) { wndzzz_update((gwndzzz *)o); }
static const gobj_vt s_vt_zzz = { vt_get10_zzz, wndzzz_delete, vt_up_zzz };
static uint32_t s_zzz_seq;
gwndzzz_class_refs g_gwndzzz_class = { &s_zzz_seq, &s_vt_zzz, &s_story_flag };

#endif

/* FUN_0049ead0 / YSF_004df720: GoWndZzz's constructor — GoBase class 25, id (++0x5b8e88 & 0xFFFFFF) | 0x19000000; its vtable; +0x160..+0x177
 * zero (the row, the level, the page's state) */
gwndzzz *wndzzz_new(void *o)
{
    const uint32_t n = ++*g_gwndzzz_class.seq;
    gobase_init(o, 0x19, (n & 0xffffffu) | 0x19000000u);
    gwndzzz *w = o;
    ((gobj *)o)->vt = g_gwndzzz_class.vt;
    w->unk_160 = 0;
    w->row = 0;
    w->level = 0;
    w->fetched = 0;
    w->board = 0;
    w->page = 0;
    return w;
}

/* FUN_0049ebb0 / YSF_004df820: the menu opened — (Felghana: after a story run 0, or 2 without the demo window's +0x2BB) the row on the stage last run (0x578c12), or 0 after a story run (0x577cf6); the stages */
void wndzzz_open(gwndzzz *w)
{
#ifdef DE_GAME_YSF
    w->row = *g_gwndzzz_class.story ? (yzzz_extra() ? 0 : 2) : *g_gwndzzz.stage;
#else
    w->row = *g_gwndzzz_class.story ? 0 : *g_gwndzzz.stage;
#endif
    w->level = 0;
}

/* FUN_0049f040 / YSF_004df7c0: the scalar deleting destructor — the vtable GoWndZzz's then GoBase's (0x52f810); bit 0: freed to its pool
 * (0x55a050, the pool's free 0x4985e0) */
gobj *wndzzz_delete(gobj *o, int32_t f)
{
    o->vt = g_gwndzzz_class.vt;
    o->vt = g_fxnew.vt_base;
    if (f & 1) pool_free(&g_gobj.pool[GP_WNDZZZ], o);
    return o;
}
