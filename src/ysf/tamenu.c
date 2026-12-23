/* ysf/tamenu.c — see tamenu.h. x87: a row's y is an integer through fild, stored as a float. */
#include "tamenu.h"
#include <stdio.h>
#include <string.h>
#include "../crt.h"
#include "../d3dbuf.h"
#include "../gobj.h"
#include "../gscr_scene.h"
#include "../gsound.h"
#include "../gtarec.h"
#include "../pacer.h"
#include "../rdevice.h"
#include "../rfont.h"
#include "../rmenu.h"
#include "../rsprite.h"
#include "../rstate.h"
#include "../rtitle.h"
#include "gstats.h"
#include "hud.h"
#include "scene.h"
#include "skybox.h"
#include "ysave.h"

#define DEV (g_rd->dev)
#define G g_ytam
#define K g_ytam_calls
ytam_refs g_ytam;
ytam_calls g_ytam_calls;

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

/* .rdata 0x559068 the leaderboards' names, 0x559028 the table's (one of them shorter), 0x5590a8, 0x55a2d4 the difficulties */
static const char *const lb_names[16] = { "Boss Rush", "Dularn 1", "Ellefale", "Chester 1", "Guilen", "Gyalva", "Istersiva", "Ligaty",
    "Gildias", "Death Faleon", "Zellfel Zam Schultiger", "Zirduros", "Chester 2", "Dularn 2", "Garland", "Galbalan" };
static const char *stage_name(int i) { return i == 10 ? "Z.Z.Schultiger" : lb_names[i]; }
static const char *const diff6[6] = { "Very Easy", "Easy", "Normal", "Hard", "Nightmare", "Inferno" };
static const int32_t diff_x[3] = { 126, 232, 314 };                    /* .rdata 0x55f7c0 */

static const char *diff_of(int32_t d) { return d == 0 ? "Normal" : d == 1 ? "Hard" : d == 2 ? "Nightmare" : "Unknown"; }
/* the state's difficulty, else `d` */
static const char *diff_state(int32_t d)
{
    if (*G.very_easy) return diff6[0];
    if (*G.easy) return diff6[1];
    if (*G.inferno) return diff6[5];
    return diff_of(d);
}

int yzzz_extra(void)
{
    const uint8_t *d = g_gobj.pool[GP_WNDDEMO].live[0];
    return d && d[0x2bb];
}

static int32_t story_last(void) { return yzzz_extra() && ta_unlocked() ? 12 : 10; }

/* the story's leaderboards by difficulty: rows 0, 2 .. 10; 0: back */
int yzzz_story_pick(gwndzzz *w)
{
    const int32_t last = story_last(), r = w->row;
    if (r == -1 || r == last) return 0;
    gs_play(0, 0x400);
    const int32_t k = w->row;
    *G.very_easy = k == 0;
    *G.easy = k != 4 && k != 6 && k != 8 && k != 10;
    *G.difficulty = k == 6 ? 1 : k == 8 || k == 10 ? 2 : 0;
    *G.inferno = k == 10;
    *g_gwndzzz.stage = (int8_t)(uint8_t)w->row;
    w->level = 2;
    w->page = 0;
    w->fetched = 0;
    char buf[32];
    sprintf(buf, "%s - %s", "Story Mode", diff_state(*G.difficulty));
    w->row = 0;
    K.lb_story(buf);
    return 1;
}

void yzzz_story_row(gwndzzz *w, const ginput *in)
{
    const int extra = yzzz_extra();
    const int32_t last = extra && ta_unlocked() ? 12 : 10;
    if (*g_gwndzzz.mouse == 1) {
        const float x = xf32((long double)(in->cur_x - 124)), y = xf32((long double)(in->cur_y - 64));
        if (x >= 0.0f && (long double)x < 400.0L && y >= 0.0f && (long double)(4 * (5 * last + 5)) > (long double)y) {
            const int32_t r = crt_ftol((long double)y / 20.0);
            w->row = r;
            if (r % 2 || (!r && !extra)) w->row = -1;
        } else w->row = -1;
        return;
    }
    for (int n = 0;;) {                                                /* past the odd rows, two steps at most */
        const int32_t r = w->row = (int32_t)((uint32_t)w->row + (uint32_t)in->rep_y);
        if (r < 0 || (!extra && r < 2)) { w->row = last; return; }
        if (r > last) { w->row = extra ? 0 : 2; return; }
        if (!(r & 1) || ++n >= 2) return;
    }
}

void yzzz_story_back(void)
{
    *G.title_row = 1;
    *G.extra_on = 0;
    *G.rank_on = 1;
}

void yzzz_find(int32_t stage)
{
    if (!*g_gwndzzz.lb || stage < 0) return;
    char buf[260];
    const char *d = diff_of(*G.title_diff), *what = "Time Attack";
    sprintf(buf, "Boss Rush - %s", d);
    K.lb_total(buf);
    if (stage) {
        if (!*g_gwndzzz_class.story) {
            sprintf(buf, "%s - %s - %s", what, d, stage > 15 ? "Unknown" : lb_names[stage]);
            K.lb_name(buf);
            return;
        }
    } else what = "Boss Rush";
    sprintf(buf, "%s - %s", what, d);
    K.lb_name(buf);
}

/* ---- the two panels */
static void text(const char *s, float x, float y, uint32_t c) { rf_draw(s, 2, 0, x, y, c, g_rm_font, NULL, 1, 1.0f); }
static float row_y(int32_t y) { return xf32((long double)y); }

/* the dark quad to the right, alpha by the fade; its colour */
static uint32_t panel(rtlvert1 *tmpl, uint32_t *init, float fade)
{
    if (!(*init & 1)) {
        *init |= 1;
        for (int i = 0; i < 4; i++)
            tmpl[i] = (rtlvert1){ i < 2 ? 0.5f : 639.5f, (i & 1) ? 479.5f : -0.5f, 0.0f, 1.0f, i < 2 ? 0xffffffu : 0xffffffffu,
                                  i < 2 ? 0.07f : 1.0f, (i & 1) ? 1.0f : 0.0f };
    }
    rtlvert1 q[4];
    memcpy(q, tmpl, sizeof q);
    const float f = xf32((long double)fade + 1.0L);
    uint32_t b;
    memcpy(&b, &f, 4);
    const uint32_t col = b << 9 | (uint32_t)-(int32_t)(b >> 30) | 0xffffffu;
    q[2].diffuse = col;
    q[3].diffuse = col;
    rs_screen_scale(4, &q[0].x, sizeof *q);
    if (g_rs->mode != 0x20041u) rs_select(0x20041u);
    IDirect3DBaseTexture9 *tx = *g_title.rank_tex;
    if (g_rs->tex[0] != (uint32_t)(uintptr_t)tx) {
        g_rs->tex[0] = (uint32_t)(uintptr_t)tx;
        IDirect3DDevice9_SetTexture(DEV, 0, tx);
    }
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    uint32_t start = 0;
    if (d3dvbuf_put(vb, q, 4, &start)) IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
    return col;
}

/* Very Easy only with the demo window's +0x2BB, Inferno with the unlocked state too */
static int diff_shown(const uint8_t *wnd, int i)
{
    if (i == 0) return wnd[0x2bb] != 0;
    if (i == 5) return wnd[0x2bb] && ta_unlocked();
    return 1;
}

/* FUN_004a0590 / YSF_004e1f20: the ranking: the story's best time by difficulty */
void title_rank(const void *wnd)
{
    char buf[512];
    const uint32_t col = panel(g_title.rank_quad, g_title.rank_quad_init, g_title.fx->rank);
    text("* RANKING *", 260.0f, 2.0f, col);
    for (int i = 0; i < 6; i++) {
        if (!diff_shown(wnd, i)) continue;
        const float y = row_y(40 * i + 42);
        text(diff6[i], 160.0f, y, col);
        fmt_time(buf, g_title.records[2 * i]);
        text(buf, 400.0f, y, col);
    }
}

static void header(const char *s, uint32_t col)
{
    float sz[2];
    rf_measure(s, g_rm_font, sz);
    text(s, xf32(320.0L - (long double)sz[0] * 0.5L), 2.0f, col);
}

/* a leaderboard's page (level 2, downloaded, not empty) */
static void lb_page(const gwndzzz *w, const gleaderboard *lb, int32_t row, uint32_t white, uint32_t yellow)
{
    char s[128];
    float sz[2];
    const int32_t n = w->board ? lb->got : lb->total;
    int32_t rows = n - 15 * w->page;
    if (rows >= 15) rows = 15;
    const int32_t first = w->board ? 15 * w->page : 0;
    const int more = n > 15;
    text("Rank", 112.0f, 22.0f, white);
    text("Name", 212.0f, 22.0f, white);
    text("Time", 532.0f, 22.0f, white);
    for (int32_t i = 0; i < rows; i++) {
        const uint32_t c = row != i ? white : yellow;
        const float y = row_y(42 + 20 * i);
        sprintf(s, "%d", (*g_gwndzzz.lb)->entry[first + i].rank);
        text(s, 112.0f, y, c);
        void **ctx = (void **)(*G.steam_ctx)(G.persona_key);
        const gleader_entry *e = &(*g_gwndzzz.lb)->entry[first + i];
        text(K.persona(*ctx, e->id[0], e->id[1]), 212.0f, y, c);
        ta_fmt_time(s, (*g_gwndzzz.lb)->entry[first + i].score);
        rf_measure(s, g_rm_font, sz);
        text(s, xf32(604.0L - (long double)sz[0]), y, c);
    }
    int32_t r = rows;
    if (more) {
        text(w->page ? "Previous Page" : "Last Page", 112.0f, row_y(20 * r + 42), row != r ? white : yellow);
        r++;
        text(15 * (w->page + 1) < n - 1 ? "Next Page" : "First Page", 112.0f, row_y(20 * r + 42), row != r ? white : yellow);
        r++;
    }
    const int32_t b = w->board;
    sprintf(s, "%s: %s", "Display Mode", b == 0 ? "Global" : b == 1 ? "Self" : b == 2 ? "Friends" : "Unknown");
    text(s, 112.0f, row_y(20 * r + 42), row != r ? white : yellow);
    r++;
    text("Cancel", 112.0f, row_y(20 * r + 42), row != r ? white : yellow);
}

/* FUN_0049f300 / YSF_004e0b80 (s0 the demo window): the time attack's overlay. From the story: the difficulties and their best times, a leaderboard
 * each (without Very Easy its Cancel is a line short: drawn over Nightmare's, never lit). Else as Ys VI's: the stages' table,
 * or a leaderboard. */
void title_extra(const void *wnd)
{
    char s[512], stage[32], diff[16];
    float sz[2];
    gleaderboard *lb = *g_gwndzzz.lb;
    const int steam = lb != NULL;
    const uint32_t col = panel(g_title_extra.quad, g_title_extra.quad_init, g_title.fx->extra);
    const uint32_t a = col & 0xff000000u, white = a | 0xffffffu, yellow = a | 0xffff00u, grey = a | 0x586868u;
    const uint32_t p = 255u - ((uint32_t)(g_pacer->last_ms + g_pacer->last_ms) / 3u & 0xffu);
    const uint32_t fresh = ((p << 16 | p) + 0xff00u) | a;
    gwndzzz *w = g_gobj.pool[GP_WNDZZZ].live[0];
    const int32_t row = w ? w->row : -1;
    const int story = *g_gwndzzz_class.story != 0;
    if (story && (!w || w->level < 2)) {
        if (w && w->level < 1) w->level = 1;
        header("* Select Leaderboard *", col);
        int32_t n = 0;
        for (int i = 0; i < 6; i++) {
            if (!diff_shown(wnd, i)) continue;
            const uint32_t c = row != 2 * i ? white : yellow;
            const float y = row_y(40 * i + 42);
            n++;
            text(diff6[i], 160.0f, y, c);
            fmt_time(s, g_title.records[2 * i]);
            rf_draw(s, 3, 0, 400.0f, y, c, g_rm_font, NULL, 1, 1.0f);
        }
        text("Cancel", 160.0f, row_y(40 * n + 42), row != 2 * n ? white : yellow);
        return;
    }
    if (steam && w && w->level == 2) {
        if (w->fetched <= 0 && (lb->handle[0] | lb->handle[1])) {
            const int32_t first = 15 * w->page, board = w->board;
            w->fetched = 1;
            K.lb_page(first, board);
        }
        strcpy(diff, story ? diff_state(*G.difficulty) : diff_of(*G.title_diff));
        const int8_t k = *g_gwndzzz.stage;
        strcpy(stage, story ? "Story Mode" : k >= 0 && k <= 15 ? lb_names[k] : "Unknown");
        sprintf(s, "* %s - %s - %s *", "Leaderboards", stage, diff);
        header(s, col);
    } else if (w && w->level == 1) {
        strcpy(diff, diff_state(*G.title_diff));
        sprintf(s, "* %s - %s *", "Select Leaderboard", diff);
        header(s, col);
    } else {
        text("* RANKING *", 260.0f, 2.0f, col);
    }
    for (int i = 0; i < 3; i++) {
        if (i && !ta_unlocked()) break;
        if (w && w->level) continue;
        text(diff6[2 + i], row_y(diff_x[i] + 112), 22.0f, *g_gwndzzz.title_mode >= 2 && *G.title_diff != i ? grey : col);
    }
    lb = *g_gwndzzz.lb;
    if (lb && w && w->level == 2) {
        const uint32_t c0 = row ? white : yellow, c1 = row != 1 ? white : yellow;
        if (lb->ready && lb->total > 0) lb_page(w, lb, row, white, yellow);
        else {
            if (lb->ready) text("No leaderboard entries found.", 112.0f, 42.0f, c0);
            else if (!lb->err) yhud_text("Loading leaderboard...", 112.0f, 42.0f, 2, white);
            else if (lb->err == 1) {
                text("Failed to find leaderboard.", 112.0f, 42.0f, c0);
                text("Cancel", 112.0f, 62.0f, c1);
            } else {
                yhud_text(lb->err == 3 ? "Failed to download scores." : "Unknown error.", 112.0f, 42.0f, 2, c0);
                yhud_text("Cancel", 112.0f, 62.0f, 2, c1);
            }
            text("Cancel", 112.0f, 62.0f, c1);
        }
    } else if (!w || w->level < 2) {
        for (int32_t i = 0; i < 16; i++) {
            const uint32_t c = *g_gwndzzz.title_mode < 2 ? col : row != i ? white : yellow;
            const float y = row_y(42 + 20 * i);
            text(stage_name(i), 112.0f, y, c);
            for (int j = 0; j < 3; j++) {
                if (j && !ta_unlocked()) break;
                if (w && w->level) continue;
                uint32_t cj = c;
                if (*g_gwndzzz.title_mode >= 2 && *G.title_diff != j) cj = grey;
                const ta_record *r = &g_gwndzzz.rec[i + 16 * j];
                if (r->fresh) cj = fresh;
                ta_fmt_time(s, r->ms);
                rf_measure(s, g_rm_font, sz);
                text(s, xf32((long double)(100 * j + 304) - (long double)sz[0]), y, cj);
            }
        }
    }
    if (*g_gwndzzz.title_mode >= 2 && (!w || !w->level)) {
        if (steam) {
            text("View Steam Leaderboards", 112.0f, 362.0f, row != 16 ? white : yellow);
            text("Cancel", 112.0f, 382.0f, row != 17 ? white : yellow);
        } else text("Cancel", 112.0f, 362.0f, row != 16 ? white : yellow);
    } else if (w && w->level == 1) text("Cancel", 112.0f, 362.0f, row != 16 ? white : yellow);
}

/* ---- a run's end */
static void leave(int32_t map)
{
    int32_t *f = (int32_t *)(void *)G.flash;
    f[0x70 / 4] = map;
    memset(&f[0x74 / 4], 0, 0x64);
    ta_records_save();
}
static void fade_out(void)
{
    ybgm_stop(3000);
    G.flash[0] = 1.0f;
    ((int32_t *)(void *)G.flash)[2] = 0;
    ((int32_t *)(void *)G.flash)[3] = 0;
}

void yta_end(void)
{
    fade_out();
    leave(*G.title_map);
}

static void rec_put(ta_record *r, uint32_t frames, void (*upload)(uint32_t, int32_t *))
{
    const uint32_t ms = (uint32_t)((uint64_t)frames * 1000u / 60u);
    if (*g_gwndzzz.lb && !*G.no_upload) {
        int32_t zero = 0;
        upload(ms, &zero);
    }
    if (!r->ms || ms < r->ms) {
        r->ms = ms;
        r->fresh = 1;
    }
}

void yta_rec_stage(void)
{
    if (G.time[0]) rec_put(&g_gwndzzz.rec[*G.stage_n + 16 * *G.difficulty], G.time[0], K.lb_stage);
}

void yta_rec_run(void)
{
    if (!G.time[1]) return;
    K.ach_rush();
    rec_put(&g_gwndzzz.rec[16 * *G.difficulty], G.time[1], K.lb_run);
}

#define GI(off) ((int32_t *)(void *)(G.gi + (off)))
/* after a boss: the next one of the rush, or the end; Nightmare's rush ends on the map s_test0 */
void yta_next(void)
{
    *G.ta_sword = (uint8_t)*G.sword;
    if (*G.no_exit) { yta_end(); return; }
    yta_rec_stage();
    if (*g_gwndzzz.stage) { yta_end(); return; }
    const int32_t n = *G.stage_n;
    if (n == 15) {
        yta_rec_run();
        if (*G.difficulty != 2) { yta_end(); return; }
        fade_out();
        leave(*(const uint16_t *)map_find("s_test0", 1));
        *G.run_on = 0;
        return;
    }
    static const uint16_t zero[] = { 0x1c00, 0x1b90, 0x1bac, 0x280, 0x1bb0, 0x136c, 0x1bb4, 0x1bcc, 0x1bb8, 0x1be8, 0x1bec, 0x1bf0,
                                     0x1c0c, 0x294 };              /* the statuses, the gauges, the Exp, the gold */
    for (unsigned i = 0; i < sizeof zero / sizeof *zero; i++) *GI(zero[i]) = 0;
    *GI(0x298) = 1;                                                    /* the level */
    *G.stage_n = n + 1;
    const uint16_t *m = map_find(g_gwndzzz.stage_map[n + 1], 1);
    if (m) ymap_change(*m, 0);
}
