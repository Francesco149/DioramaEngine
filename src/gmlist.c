/* gmlist.c — the pause menu's panel updates, resets, getters and the action dispatcher. See gmlist.h.
 * x87: positions are integers converted by `fild; fstp dword` (exact here); the dispatcher's glide speeds are retail's
 * table square root of a float-stored sum of squares (sqrt_tab, rgoxx.h) × 0.125 (.rdata 0x52ce60, a double; exact). */
#include "gmlist.h"
#include "fild.h"
#include "gmovie.h"
#include <string.h>
#include <math.h>
#include "crt.h"
#include "gsound.h"
#include "rgoxx.h"
#include <stdio.h>
#include "gscr_scene.h"
#include "gscript.h"
#include "gplitem.h"
#include "pstats.h"

#ifdef DE_GAME_YSF
#include "ysf/menu.h"
#include "ysf/ysave.h"
ml_refs g_ml;
#define rm_panel3a_reset(p) ym_ask_a_reset()
#define rm_panel3b_reset(p) ym_ask_b_reset()
#define rm_panel2_reset(p, ret) ym_ask_c_reset(ret)
#define LOAD_FILE ysv_load
#define SAVE_FILE ysv_save
#define DELETE_FILE ysv_delete
#define CURSOR_WARP(x, y) ym_warp(x, y)
enum { M_SAVE = 4, M_SAVE_ASK = 5, M_LOAD = 6, M_LOAD_ASK = 7, M_TLOAD = 8, M_TLOAD_ASK = 9, M_DELETE = 10, N_RECTS = 23 };
#else
#define LOAD_FILE g_ml_calls.p3a_pick
#define SAVE_FILE g_ml_calls.p3b_pick
#define DELETE_FILE g_ml_calls.p2_pick
#define CURSOR_WARP(x, y) g_ml_calls.cursor_warp(g_ml.cursor, x, y, 2, 0)
enum { M_SAVE = 17, M_SAVE_ASK = 18, M_LOAD = 19, M_LOAD_ASK = 20, M_TLOAD = 21, M_TLOAD_ASK = 22, M_DELETE = 23, N_RECTS = 31 };
#endif

static inline float wf32(long double x) { volatile float v = (float)x; return v; }
static inline int32_t add32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }

/* ======================================================================================================================
 * the small confirm panels: 0x40f8d0 (load: three rows), 0x4101b0 (save: three rows), 0x40f090 (two rows)
 * ==================================================================================================================== */

/* every channel stepped (no short circuit): any moved */
static int panel_step(ml_panel *p, int n)
{
    int moved = rs_channel_step(&p->frame) != 0;
    if (rs_channel_step(&p->cursor)) moved = 1;
    for (int i = 0; i < n; i++)
        if (rs_channel_step(&p->row[i])) moved = 1;
    return moved;
}

/* the cursor on the selected row: (rows[sel].x + x − 7, rows[sel].y + y − 3), 70×22 */
static void panel_cursor(ml_panel *p, const int32_t *rows)
{
    const int32_t cy = rows[2 * p->sel + 1] + p->y - 3;
    const int32_t cx = rows[2 * p->sel] + p->x - 7;
    rs_channel_rect(&p->cursor, (float)cx, (float)cy, 70.0f, 22.0f, 2, 0);
}

/* state 0 → 1: the origin = ftol(anchor − (8.0, 32.0)) (doubles 0x52dad0 / 0x52d030), the frame 480×104 there, the cursor,
 * the rows 56×16 at their offsets; all fade in (white, 64) */
static void panel_open(ml_panel *p, const float *anchor, const int32_t *rows, int n)
{
    p->x = crt_ftol((long double)anchor[0] - 8.0);
    p->y = crt_ftol((long double)anchor[1] - 32.0);
    rs_channel_rect(&p->frame, (float)p->x, (float)p->y, 480.0f, 104.0f, 2, 0);
    panel_cursor(p, rows);
    for (int i = 0; i < n; i++) {
        const int32_t ry = p->y + rows[2 * i + 1];
        const int32_t rx = rows[2 * i] + p->x;
        rs_channel_rect(&p->row[i], (float)rx, (float)ry, 56.0f, 16.0f, 2, 0);
    }
    p->state = 1;
    rs_channel_fade(&p->frame, 0xffffffffu, 0, 64.0f);
    rs_channel_fade(&p->cursor, 0xffffffffu, 0, 64.0f);
    for (int i = 0; i < n; i++) rs_channel_fade(&p->row[i], 0xffffffffu, 0, 64.0f);
}

/* the mouse (cursor +0x10 moved): the first row under (cur − 16) becomes the selection */
static void panel_mouse(ml_panel *p, const ginput *in, int n)
{
    if (!*g_ml.moved) return;
    for (int i = 0; i < n; i++)
        if (rs_channel_hit(&p->row[i], add32(in->cur_x, -16), add32(in->cur_y, -16))) {
            p->sel = i;
            return;
        }
}

/* a pick: 0x2000 pressed, or 0x10000 pressed over the selected row */
static int panel_picked(ml_panel *p, const ginput *in)
{
    if (in->pressed & 0x2000) return 1;
    return (in->pressed & 0x10000) && rs_channel_hit(&p->row[p->sel], add32(in->cur_x, -16), add32(in->cur_y, -16));
}

/* the pick's look: state 2, sound 0, the cursor's blink off, it and the row fade to grey specular */
static void panel_pick_fx(ml_panel *p)
{
    p->state = 2;
    gs_play(0, 0x400);
    rs_channel_blink(&p->cursor, 0, 8);
    rs_channel_fade(&p->cursor, 0xffffffffu, 0x808080u, 64.0f);
    rs_channel_fade(&p->row[p->sel], 0xffffffffu, 0x808080u, 64.0f);
}

/* states 2 / 3: once nothing moves, 2 → 3 (the grey fades back) and 3 → 0 (the blink on, everything fades out) */
static void panel_settle(ml_panel *p, int moved, int n)
{
    if (p->state == 2) {
        if (moved) return;
        p->state = 3;
        rs_channel_fade(&p->cursor, 0xffffffffu, 0, 64.0f);
        rs_channel_fade(&p->row[p->sel], 0xffffffffu, 0, 64.0f);
    } else {
        if (moved) return;
        p->state = 0;
        rs_channel_blink(&p->cursor, 1, 8);
        rs_channel_fade(&p->frame, 0, 0, 64.0f);
        rs_channel_fade(&p->cursor, 0, 0, 64.0f);
        for (int i = 0; i < n; i++) rs_channel_fade(&p->row[i], 0, 0, 64.0f);
    }
}

/* the three-row panels' keys: rep_x moves between rows 0 / 1 (signed (sel + rep_x + 2) % 2; from row 2 it stays), rep_y
 * toggles row 2 (to 1 from it, else to 2) */
static void panel_keys3(ml_panel *p, const ginput *in, int32_t old)
{
    if (in->rep_x) {
        if (old == 2) p->sel = 2;
        else p->sel = add32(add32(old, in->rep_x), 2) % 2;
    }
    if (in->rep_y) p->sel = (p->sel != 2) + 1;
}

/* YSF_004cf530 / FUN_0040f8d0: the load confirm panel (mode 20: row 1 first; 22: row 0 first; any other mode zeroes the input) —
 * 0x4000 backs out (20 → 19, 22 → 21; sound 1; reset); a pick: row 0 the slot into 0x577d03, 0x43ca80(name), mode −1 (the
 * menu closes); row 1 back (20 → 19, 22 → 21); row 2 mode 23 */
void rm_panel3a_update(ml_panel *p, ginput in, int32_t *mode, const float *anchor, const char *name, int32_t slot)
{
    if (*mode != M_LOAD_ASK && *mode != M_TLOAD_ASK) memset(&in, 0, sizeof in);
    const int moved = panel_step(p, 3);
    switch (p->state) {
    case 0:
        if (*mode == M_LOAD_ASK) p->sel = 1;
        else if (*mode == M_TLOAD_ASK) p->sel = 0;
        else return;
        panel_open(p, anchor, g_ml.p3a_rows, 3);
        break;
    case 1: {
        if (in.pressed & 0x4000) {
            if (*mode == M_LOAD_ASK) *mode = M_LOAD;
            else if (*mode == M_TLOAD_ASK) *mode = M_TLOAD;
            gs_play(1, 0x400);
            rm_panel3a_reset(p);
            return;
        }
        const int32_t old = p->sel;
        panel_keys3(p, &in, old);
        panel_mouse(p, &in, 3);
        if (old != p->sel) {
            gs_play(3, 0x400);
            panel_cursor(p, g_ml.p3a_rows);
        }
        if (!panel_picked(p, &in)) break;
        panel_pick_fx(p);
        if (p->sel == 0) {
            *g_ml.save_slot = (uint8_t)slot;
            LOAD_FILE(name);
            *mode = -1;
        } else if (p->sel == 1) {
            if (*mode == M_LOAD_ASK) *mode = M_LOAD;
            else if (*mode == M_TLOAD_ASK) *mode = M_TLOAD;
        } else {
            *mode = M_DELETE;
        }
        break;
    }
    case 2: case 3:
        panel_settle(p, moved, 3);
        break;
    default:
        return;
    }
}

/* YSF_004cfe10 / FUN_004101b0: the save confirm panel (mode 18; row 1 first; else the input zeroed) — 0x4000: mode 17, sound 1, reset; a
 * pick: mode 17, then row 0 the slot into 0x577d03 and 0x43c3d0(name); row 2 mode 23 */
void rm_panel3b_update(ml_panel *p, ginput in, int32_t *mode, const float *anchor, const char *name, int32_t slot)
{
    if (*mode != M_SAVE_ASK) memset(&in, 0, sizeof in);
    const int moved = panel_step(p, 3);
    switch (p->state) {
    case 0:
        if (*mode != M_SAVE_ASK) break;
        p->sel = 1;
        panel_open(p, anchor, g_ml.p3b_rows, 3);
        break;
    case 1: {
        if (in.pressed & 0x4000) {
            *mode = M_SAVE;
            gs_play(1, 0x400);
            rm_panel3b_reset(p);
            return;
        }
        const int32_t old = p->sel;
        panel_keys3(p, &in, old);
        panel_mouse(p, &in, 3);
        if (old != p->sel) {
            gs_play(3, 0x400);
            panel_cursor(p, g_ml.p3b_rows);
        }
        if (!panel_picked(p, &in)) break;
        panel_pick_fx(p);
        *mode = M_SAVE;
        if (p->sel == 0) {
            *g_ml.save_slot = (uint8_t)slot;
            SAVE_FILE(name);
        } else if (p->sel == 2) {
            *mode = M_DELETE;
        }
        break;
    }
    case 2: case 3:
        panel_settle(p, moved, 3);
        break;
    default:
        return;
    }
}

/* YSF_004cecf0 / FUN_0040f090: the two-row panel (mode 23; row 1 first; else the input zeroed) — 0x4000: mode = ret (+0x2C0), sound 1,
 * reset(ret); rep_x: signed (sel + rep_x + 2) % 2; a pick: mode = ret, then row 0 0x43c2c0(name) after the fades */
void rm_panel2_update(ml_panel *p, ginput in, int32_t *mode, const float *anchor, const char *name)
{
    if (*mode != M_DELETE) memset(&in, 0, sizeof in);
    const int moved = panel_step(p, 2);
    switch (p->state) {
    case 0:
        if (*mode != M_DELETE) break;
        p->sel = 1;
        panel_open(p, anchor, g_ml.p2_rows, 2);
        break;
    case 1: {
        if (in.pressed & 0x4000) {
            *mode = ML_PANEL2_RET(p);
            gs_play(1, 0x400);
            rm_panel2_reset(p, ML_PANEL2_RET(p));
            return;
        }
        const int32_t old = p->sel;
        p->sel = add32(add32(old, in.rep_x), 2) % 2;
        panel_mouse(p, &in, 2);
        if (old != p->sel) {
            gs_play(3, 0x400);
            panel_cursor(p, g_ml.p2_rows);
        }
        if (!panel_picked(p, &in)) break;
        *mode = ML_PANEL2_RET(p);
        panel_pick_fx(p);
        if (p->sel == 0) DELETE_FILE(name);
        break;
    }
    case 2: case 3:
        panel_settle(p, moved, 2);
        break;
    default:
        return;
    }
}

#ifndef DE_GAME_YSF
/* the resets: state 0, every channel's colours cleared, then mode 0x24041, sprite texture `tex` and the uv rects: the frame
 * (0, 0)–(0.9375, 0.8125), the cursor (0.328125, 0.828125)–(0.46484375, 1) with its blink on (8), the rows 0.109375 wide
 * from (0, 0.875) */
static void panel_reset(ml_panel *p, int n, uint32_t tex, int32_t *ret, int32_t ret_v)
{
    p->state = 0;
    rs_channel_colors(&p->frame, 0, 0);
    rs_channel_colors(&p->cursor, 0, 0);
    for (int i = 0; i < n; i++) rs_channel_colors(&p->row[i], 0, 0);
    if (ret) {
        *ret = ret_v;
        if (ret_v == 0) *ret = 19;
    }
    rs_channel_mode(&p->frame, 0x24041);
    rs_channel_tex_id(&p->frame, tex);
    rs_channel_uv(&p->frame, 0.0f, 0.0f, 0.9375f, 0.8125f);
    rs_channel_mode(&p->cursor, 0x24041);
    rs_channel_tex_id(&p->cursor, tex);
    rs_channel_uv(&p->cursor, 0.328125f, 0.828125f, 0.46484375f, 1.0f);
    rs_channel_blink(&p->cursor, 1, 8);
    static const float u[4] = { 0.0f, 0.109375f, 0.21875f, 0.328125f };
    for (int i = 0; i < n; i++) {
        rs_channel_mode(&p->row[i], 0x24041);
        rs_channel_tex_id(&p->row[i], tex);
        rs_channel_uv(&p->row[i], u[i], 0.875f, u[i + 1], 1.0f);
    }
}
/* FUN_0040f710: the load panel reset (texture 18) */
void rm_panel3a_reset(ml_panel *p) { panel_reset(p, 3, 0x12, 0, 0); }
/* FUN_0040fff0: the save panel reset (texture 19) */
void rm_panel3b_reset(ml_panel *p) { panel_reset(p, 3, 0x13, 0, 0); }
/* FUN_0040ef00: the two-row panel reset (texture 20); ret (0: 19) into +0x2C0 after the colours */
void rm_panel2_reset(ml_panel *p, int32_t ret) { panel_reset(p, 2, 0x14, &ML_PANEL2_RET(p), ret); }

/* the getters: the cursor's rect from the getter's own copy of the row table */
static float *panel_rect(const ml_panel *p, const int32_t *rows, float *out)
{
    const int32_t cy = rows[2 * p->sel + 1] + p->y - 3;
    out[0] = (float)(rows[2 * p->sel] + p->x - 7);
    out[1] = (float)cy;
    out[2] = 70.0f;
    out[3] = 22.0f;
    return out;
}
/* FUN_0040fe50: the load panel's cursor rect (.rdata 0x52db94) */
float *rm_panel3a_rect(const ml_panel *p, float *out) { return panel_rect(p, g_ml.p3a_rows_get, out); }
/* FUN_004106d0: the save panel's (.rdata 0x52dbc4) */
float *rm_panel3b_rect(const ml_panel *p, float *out) { return panel_rect(p, g_ml.p3b_rows_get, out); }
/* FUN_0040f570: the two-row panel's (.rdata 0x52db6c) */
float *rm_panel2_rect(const ml_panel *p, float *out) { return panel_rect(p, g_ml.p2_rows_get, out); }

#endif
/* ======================================================================================================================
 * the action dispatcher 0x40b1f0
 * ==================================================================================================================== */

/* YSF_004d2450 (its rectangles by mode, 23) / FUN_0040b1f0: the highlight frame (RM_TOP +8) — stepped (stopped: +0xB4 = 1); a new mode (not −1): the 31 rects (by
 * mode: 0 the tabs, 1 the list, 2–4 the 15-grid, 5–9 the 20-grid, 10–14 the 12-grid, 15 the 32/24-grid, 16 the flags,
 * 17 / 19 / 21 the saves, 18 the save panel, 20 / 22 the load panel, 23 the two-row panel, 24–29 the status rects
 * (0x41bf20 24..29), 30 = 24's) snapshotted; the frame placed on the old mode's rect, then gliding to the new one with
 * speeds |Δxy| / 8 and |Δwh| / 8 (table roots), colours 0x80FFFFFF fading to 0x00FFFFFF (16); the mode kept, +0xB4 = 0.
 * Last, unless settled: with the mouse steering, the OS cursor warped to the frame's bottom-right corner */
#ifdef DE_GAME_YSF
void rm_menu_frame(void *self, int32_t *cur, int32_t mode, const float *const *src)
#else
void rm_menu_frame(void *self, int32_t mode, const float *tabs, const float *list, const float *grid15, const float *grid20,
                   const float *cgrid12, const float *cgrid, const float *flags, const float *saves, const float *p3a,
                   const float *p3b, const float *p2, const float *st24, const float *st25, const float *st26,
                   const float *st27, const float *st28, const float *st29)
#endif
{
    uint8_t *o = self;
#ifndef DE_GAME_YSF
    int32_t *cur = (int32_t *)o;
#endif
    rchannel *c = (rchannel *)(o + 8);
    uint8_t *settled = o + 0xb4;
    if (!rs_channel_step(c)) *settled = 1;
    if (*cur != mode && mode != -1) {
#ifndef DE_GAME_YSF
        const float *src[31] = { tabs, list, grid15, grid15, grid15, grid20, grid20, grid20, grid20, grid20,
                                 cgrid12, cgrid12, cgrid12, cgrid12, cgrid12, cgrid, flags, saves, p3b, saves,
                                 p3a, saves, p3a, p2, st24, st25, st26, st27, st28, st29, st24 };
#endif
        float t[N_RECTS][4];                   /* retail's stack copy (all 31 copied before any is read) */
        for (int i = 0; i < N_RECTS; i++) memcpy(t[i], src[i], 16);
        /* REVIEW: retail indexes the copy unchecked by the old and the new mode (0..30); past 30 it reads its own stack */
        const float *a = t[*cur], *b = t[mode];
        rs_channel_rect(c, a[0], a[1], a[2], a[3], 2, 0);
        a = t[*cur];
        const float dx = wf32((long double)b[0] - a[0]);
        const float dy = wf32((long double)b[1] - a[1]);
        const float s_xy = wf32((long double)dy * dy + (long double)dx * dx);
        const float r_xy = sqrt_tab(s_xy);
        const float dw = wf32((long double)b[2] - a[2]);
        const float dh = wf32((long double)b[3] - a[3]);
        const float s_wh = wf32((long double)dh * dh + (long double)dw * dw);
        const float r_wh = sqrt_tab(s_wh);
        const float v_wh = wf32((long double)r_wh * 0.125);
        const float v_xy = wf32((long double)r_xy * 0.125);
        rs_channel_target(c, b[0], b[1], v_xy, b[2], b[3], v_wh, 2, 0);
        rs_channel_colors(c, 0x80ffffffu, 0);
        rs_channel_fade(c, 0x00ffffffu, 0, 16.0f);
        *cur = mode;
        *settled = 0;
    }
    if (!*settled && *g_ml.mouse) {
        const int32_t y = crt_ftol((long double)c->h + c->y);
        const int32_t x = crt_ftol((long double)c->w + c->x);
        CURSOR_WARP(x, y);
    }
}

#ifndef DE_GAME_YSF
/* ======================================================================================================================
 * the flags panel 0x411910 (RM_FLAGS): a two-row confirm for the selected counted-grid item (row 0 use, row 1 back);
 * item 57 (the Wing) opens a map — 7 regions (state 3), then a region's destinations (state 4)
 * ==================================================================================================================== */

#define FCH(p, off) ((rchannel *)((uint8_t *)(p) + (off)))
#define FI32(p, off) (*(int32_t *)((uint8_t *)(p) + (off)))
#define FU8(p, off) (*(uint8_t *)((uint8_t *)(p) + (off)))
static rchannel *fl_row(void *p, int32_t i) { return FCH(p, FL_ROWS + 0xac * (uint32_t)i); }
static rchannel *fl_region(void *p, int32_t i) { return FCH(p, FL_REGIONS + 0xac * (uint32_t)i); }
static rchannel *fl_dest(void *p, int32_t i) { return FCH(p, FL_DESTS + 0xac * (uint32_t)i); }
static rchannel *fl_mark(void *p, int32_t i) { return FCH(p, FL_MARKS + 0xac * (uint32_t)i); }

/* a destination's uv on the 512-pixel sheet: v (i·16)/512 + 0 .. (16 + i·16)/512 (16.0, 1/512: doubles 0x52da80 /
 * 0x52dd10; each stored as a float) */
static void dest_uv(rchannel *c, int32_t i, float u0, float u1)
{
    const long double a = (long double)i * 16.0;
    const float v1 = wf32((16.0 + (a + 0.0)) * 0.001953125);
    const float v0 = wf32(a * 0.001953125 + 0.0);
    rs_channel_uv(c, u0, v0, u1, v1);
}

/* the animated channel's frame (col, row) of a 4×4 sheet of 64-pixel cells in 256: each step stored as a float (64.0,
 * 1/256: doubles 0x52dac0 / 0x52d060) — u0 col·64/256, v0 row·64/256, u1 (col·64 + 64)/256, v1 (row·64 + 64)/256 */
static void anim_uv(rchannel *c, float colf, float rowf)
{
    const float t = wf32((long double)rowf + 64.0);
    const float v1 = wf32((long double)t * 0.00390625);
    const float t2 = wf32(64.0 + (long double)colf);
    const float u1 = wf32((long double)t2 * 0.00390625);
    const float v0 = wf32((long double)rowf * 0.00390625);
    const float u0 = wf32((long double)colf * 0.00390625);
    rs_channel_uv(c, u0, v0, u1, v1);
}

/* the marks: all plain (0, 0.96875)–(0.015625, 1), then those of set-flag regions equal to the current one highlighted
 * (0.015625 .. 0.03125). Retail compares EDX after rm_flag_group (it keeps EDX: the destination's region) */
static void marks_uv(void *p)
{
    for (int i = 0; i < 15; i++) rs_channel_uv(fl_mark(p, i), 0.0f, 0.96875f, 0.015625f, 1.0f);
    for (int i = 0; i < 15; i++) {
        const int32_t g = g_ml.dests[i].id;
        if (rm_flag_group(g) && g == FI32(p, FL_REGION)) rs_channel_uv(fl_mark(p, i), 0.015625f, 0.96875f, 0.03125f, 1.0f);
    }
}

/* the destination cursor and the mark cursor on destination d */
static void dest_cursors(void *p, int32_t d)
{
    const rchannel *c = fl_dest(p, d);
    rs_channel_rect(FCH(p, FL_DCURSOR), c->x, c->y, 88.0f, 16.0f, 2, 0);
    rs_channel_rect(FCH(p, FL_MCURSOR), g_ml.marks[2 * d], g_ml.marks[2 * d + 1], 16.0f, 16.0f, 2, 0);
}

/* the Wing's map closed: state 1, sound 1, the backdrop and the animated channel fade out to grey specular (32) */
static void map_close_fx(void *p)
{
    FI32(p, FL_STATE) = 1;
    gs_play(1, 0x400);
    rs_channel_fade(FCH(p, FL_BODY), 0, 0x808080u, 32.0f);
    rs_channel_fade(FCH(p, FL_ANIM), 0, 0x808080u, 32.0f);
}

/* FUN_004118e0: the texture-cache handle +0x43C released (0x4dc450(h, 0)) and cleared */
void rm_flags_release(void *p)
{
    void *h = *(void **)((uint8_t *)p + FL_TEX);
    if (!h) return;
    g_ml_calls.tex_release(h, 0);
    *(void **)((uint8_t *)p + FL_TEX) = 0;
}

/* FUN_00410760: sound 0; the map record "s_05\s_0502\" (0x440b30, slash 1) — found: script
 * "data\map\<its directory>s_hane.xso" started (0x43e070(path, 0, 0, 0, 1)) and the flags panel's close request set */
void rm_flags_warp(void)
{
    char buf[256];
    gs_play(0, 0x400);
    const char *r = map_find("s_05\\s_0502\\", 1);
    if (!r) return;
    sprintf(buf, "data\\map\\%s%s", r + 4, "s_hane.xso");
    g_ml_calls.ss_warp(buf, 0, 0, 0, 1);
    FU8(g_rm_menu + RM_FLAGS, FL_CLOSE) = 1;
}

/* the pillar-box pieces: the left one (0, 0, fit_x(0, 2) [+ 0.5], height) and the right one (fit_x(640, 2) [− 0.5], 0,
 * fit_x(640, 3) − fit_x(640, 2) [+ 0.5], height), anchor 573, render mode `mode`, texture `tex`; uv (0, 0)–(u_l, 0.75) and
 * (u_r, 0)–(1, 0.75). The height: the backbuffer's, unsigned (fild + 2^32 when negative); 0.5 a double (0x52dab8). The
 * flags panel pads neither, the 32-grid the right one, the 24-grid both */
static void wide_pieces(rchannel *l, rchannel *r, uint32_t mode, uint32_t tex, float u_l, float u_r, int pad_l, int pad_r)
{
    const float h = wf32((long double)*g_ml.bb_height);
    const long double f0 = rs_fit_x(0.0, 2, 0);
    const float w = wf32(pad_l ? f0 + 0.5 : f0);
    rs_channel_rect(l, 0.0f, 0.0f, w, h, RCH_UNSCALED, 0);
    rs_channel_uv(l, 0.0f, 0.0f, u_l, 0.75f);
    rs_channel_mode(l, mode);
    rs_channel_tex_id(l, tex);
    const float h2 = wf32((long double)*g_ml.bb_height);
    const double f3 = rs_fit_x(640.0, 3, 0);
    const long double d = (long double)f3 - rs_fit_x(640.0, 2, 0);
    const float w2 = wf32(pad_r ? d + 0.5 : d);
    const long double f2 = rs_fit_x(640.0, 2, 0);
    const float x2 = wf32(pad_r ? f2 - 0.5 : f2);
    rs_channel_rect(r, x2, 0.0f, w2, h2, RCH_UNSCALED, 0);
    rs_channel_uv(r, u_r, 0.0f, 1.0f, 0.75f);
    rs_channel_mode(r, mode);
    rs_channel_tex_id(r, tex);
}

/* FUN_00410cd0: the flags panel reset — state 0, the frame / cursor / rows' colours cleared; the pillar-box pieces
 * (aspect ≥ 1.21 (double 0x52dd60; NaN counts as below): texture 0x20, u 0.16796875 / 0.83203125; else 0x21,
 * 0.1015625 / 0.8984375); the frame, cursor (blink on) and rows (texture 0x10); the backdrop 640×480 (texture 0x36,
 * specular grey); the 7 regions at their positions (165×24, lit (v from 25·i) when any of their flags is set, else from
 * 175 + 25·i), fading in (24); the region cursor (placed on region 0 with the region index zeroed, then on the kept
 * region); 15 counts zeroed (REVIEW: the last 8 overwrite FL_ANIM's rect x..h0 — retail does this); the destinations in
 * the table's order (88×16 at their records' positions, counting the set ones per region, uv 0.625..0.7109375, fade in),
 * the set ones re-uv'd 0.7109375..0.796875; the destination cursor on the kept one (blink on); the marks and the mark
 * cursor; the animated channel at frame 0 (frame index zeroed; texture 0x1B, specular grey) */
void rm_flags_reset(void *p)
{
    FI32(p, FL_STATE) = 0;
    rs_channel_colors(FCH(p, FL_FRAME), 0, 0);
    rs_channel_colors(FCH(p, FL_CURSOR), 0, 0);
    for (int i = 0; i < 2; i++) rs_channel_colors(fl_row(p, i), 0, 0);
    if (!(rs_aspect_x(0) >= 1.21))        /* fcomp; test ah, 1: below or NaN */
        wide_pieces(FCH(p, FL_WIDE_L), FCH(p, FL_WIDE_R), 0x20001, 0x21, 0.1015625f, 0.8984375f, 0, 0);
    else wide_pieces(FCH(p, FL_WIDE_L), FCH(p, FL_WIDE_R), 0x20001, 0x20, 0.16796875f, 0.83203125f, 0, 0);
    rs_channel_mode(FCH(p, FL_FRAME), 0x24041);
    rs_channel_tex_id(FCH(p, FL_FRAME), 0x10);
    rs_channel_uv(FCH(p, FL_FRAME), 0.0f, 0.0f, 1.0f, 0.5f);
    rs_channel_mode(FCH(p, FL_CURSOR), 0x24041);
    rs_channel_tex_id(FCH(p, FL_CURSOR), 0x10);
    rs_channel_uv(FCH(p, FL_CURSOR), 0.0f, 0.578125f, 0.546875f, 0.75f);
    rs_channel_blink(FCH(p, FL_CURSOR), 1, 8);
    rs_channel_mode(fl_row(p, 0), 0x24041);
    rs_channel_tex_id(fl_row(p, 0), 0x10);
    rs_channel_uv(fl_row(p, 0), 0.0f, 0.75f, 0.5f, 0.875f);
    rs_channel_mode(fl_row(p, 1), 0x24041);
    rs_channel_tex_id(fl_row(p, 1), 0x10);
    rs_channel_uv(fl_row(p, 1), 0.0f, 0.875f, 0.5f, 1.0f);
    rchannel *body = FCH(p, FL_BODY);
    rs_channel_rect(body, 0.0f, 0.0f, 640.0f, 480.0f, 2, 0);
    rs_channel_mode(body, 0x24041);
    rs_channel_tex_id(body, 0x36);
    rs_channel_uv(body, 0.0f, 0.0f, 0.625f, 0.9375f);
    rs_channel_colors(body, 0, 0x808080u);
    for (int32_t i = 0; i < 7; i++) {
        rchannel *c = fl_region(p, i);
        rs_channel_rect(c, g_ml.regions[i].x, g_ml.regions[i].y, 165.0f, 24.0f, 2, 0);
        rs_channel_mode(c, 0x24041);
        rs_channel_tex_id(c, 0x36);
        const int lit = rm_flag_group(i);
        const long double a = fild_u32((uint32_t)i) * 25.0 + 0.0;
        const long double b = (25.0 + a) - 1.0;
        float v0, v1;
        if (lit) {
            v1 = wf32(b * 0.001953125);
            v0 = wf32(a * 0.001953125);
        } else {
            v1 = wf32((b + 175.0) * 0.001953125);
            v0 = wf32((a + 175.0) * 0.001953125);
        }
        rs_channel_uv(c, 0.837890625f, v0, 0.9990234375f, v1);
        rs_channel_fade(c, 0xffffffffu, 0, 24.0f);
    }
    rchannel *rc = FCH(p, FL_RCURSOR);
    const int32_t keep = FI32(p, FL_REGION);
    FI32(p, FL_REGION) = 0;
    rs_channel_rect(rc, g_ml.regions[0].x, g_ml.regions[0].y, 165.0f, 24.0f, 2, 0);
    rs_channel_mode(rc, 0x24041);
    rs_channel_tex_id(rc, 0x36);
    rs_channel_uv(rc, 0.837890625f, 0.951171875f, 0.9990234375f, 0.998046875f);
    rs_channel_fade(rc, 0xffffffffu, 0, 24.0f);
    rs_channel_blink(rc, 1, 8);
    FI32(p, FL_REGION) = keep;
    rs_channel_rect(rc, g_ml.regions[keep].x, g_ml.regions[keep].y, 165.0f, 24.0f, 2, 0);
    for (int i = 0; i < 15; i++) FI32(p, FL_COUNTS + 4 * i) = 0;   /* REVIEW: 15, not 7 (see above) */
    for (int j = 0; j < 15; j++) {
        const uint32_t k = g_ml.dest_order[j];
        rchannel *c = FCH(p, FL_DESTS + 0xac * k);
        rs_channel_rect(c, g_ml.dests[k].x, g_ml.dests[k].y, 88.0f, 16.0f, 2, 0);
        if (g_rm_flags[k]) FI32(p, FL_COUNTS + 4 * g_ml.dests[k].id) += 1;
        rs_channel_mode(c, 0x24041);
        rs_channel_tex_id(c, 0x36);
        const long double a = (long double)k * 16.0;   /* retail: k unsigned (fild + 2^32 when negative) */
        const float v1 = wf32((16.0 + (a + 0.0)) * 0.001953125);
        const float v0 = wf32(a * 0.001953125 + 0.0);
        rs_channel_uv(c, 0.625f, v0, 0.7109375f, v1);
        rs_channel_fade(c, 0xffffffffu, 0, 24.0f);
    }
    for (int32_t i = 0; i < 15; i++)
        if (g_rm_flags[i]) dest_uv(fl_dest(p, i), i, 0.7109375f, 0.796875f);
    rchannel *dc = FCH(p, FL_DCURSOR);
    const rchannel *d = fl_dest(p, FI32(p, FL_DEST));
    rs_channel_rect(dc, d->x, d->y, 88.0f, 16.0f, 2, 0);
    rs_channel_mode(dc, 0x24041);
    rs_channel_tex_id(dc, 0x36);
    rs_channel_uv(dc, 0.9140625f, 0.919921875f, 1.0f, 0.951171875f);
    rs_channel_fade(dc, 0xffffffffu, 0, 24.0f);
    rs_channel_blink(dc, 1, 8);
    for (int i = 0; i < 15; i++) {
        rchannel *c = fl_mark(p, i);
        rs_channel_rect(c, g_ml.marks[2 * i], g_ml.marks[2 * i + 1], 16.0f, 16.0f, 2, 0);
        rs_channel_mode(c, 0x24041);
        rs_channel_tex_id(c, 0x36);
        rs_channel_uv(c, 0.0f, 0.96875f, 0.015625f, 1.0f);
        rs_channel_fade(c, 0xffffffffu, 0, 24.0f);
    }
    for (int i = 0; i < 15; i++) {
        const int32_t g = g_ml.dests[i].id;
        if (rm_flag_group(g) && g == FI32(p, FL_REGION)) rs_channel_uv(fl_mark(p, i), 0.015625f, 0.96875f, 0.03125f, 1.0f);
    }
    rchannel *mc = FCH(p, FL_MCURSOR);
    const int32_t dd = FI32(p, FL_DEST);
    rs_channel_rect(mc, g_ml.marks[2 * dd], g_ml.marks[2 * dd + 1], 16.0f, 16.0f, 2, 0);
    rs_channel_mode(mc, 0x24041);
    rs_channel_tex_id(mc, 0x36);
    rs_channel_uv(mc, 0.03125f, 0.96875f, 0.046875f, 1.0f);
    rs_channel_fade(mc, 0xffffffffu, 0, 24.0f);
    FI32(p, FL_FRAMEI) = 0;
    const float z = wf32(0.0L * 64.0);    /* retail: one 0·64 for both the column and the row */
    rchannel *an = FCH(p, FL_ANIM);
    anim_uv(an, z, z);
    rs_channel_mode(an, 0x24041);
    rs_channel_tex_id(an, 0x1b);
    rs_channel_colors(an, 0, 0x808080u);
}

/* the confirm cursor on row sel: (rows[sel] + origin − 3), 70×22 */
static void fl_cursor(void *p)
{
    const int32_t s = FI32(p, FL_SEL);
    const int32_t cy = g_ml.fl_rows[2 * s + 1] + FI32(p, FL_Y) - 3;
    const int32_t cx = g_ml.fl_rows[2 * s] + FI32(p, FL_X) - 3;
    rs_channel_rect(FCH(p, FL_CURSOR), (float)cx, (float)cy, 70.0f, 22.0f, 2, 0);
}

/* the input's cursor less 16 over channel c */
static int fl_hit(rchannel *c, const ginput *in) { return rs_channel_hit(c, add32(in->cur_x, -16), add32(in->cur_y, -16)); }

/* FUN_00411910: the flags panel's update. Input only in mode 16. Requests first: +0x440 (the Wing's script started) →
 * mode −1; +0x441 → mode 15 and a reset. Every channel steps (frame, cursor, backdrop, animated, rows, region cursor,
 * destination cursor). States: 0 (mode 16) open at the anchor − (6, 18) (row 0; frame 128×64, rows 64×16; fade in 64);
 * 1 the confirm: 0x4000 back (mode 15, sound 1, reset), rep_y toggles the row, the mouse picks one; a pick: state 5,
 * the cursor's blink off, the row greyed, sound 0, then row 0 uses the item (see below), row 1 mode 15; 2 the animated
 * view (a frame every 6 ticks; 0x16000 with nothing moving closes it); 3 the regions (0x4000 with nothing moving closes
 * — and the step goes on —, nav by the records, the mouse over a lit region, a pick enters a lit region's first
 * destination: state 4; an unlit one: sound 2); 4 the destinations (0x4000 with nothing moving: back to state 3, sound
 * 1; nav by the records skipping unset ones, the mouse over a set destination of the region, a pick on a set one: the
 * destination into 0x57a018, the Wing's script, the texture released; unset: sound 2); 5 / 6 the confirm's settle.
 * Row 0's item: 57 (the Wing) outside a scene, off maps 0x85..0x89 and below 0xC1: state 3 (backdrop texture 0x36,
 * sound 92, it fades in (24), the cursor fades back (64)); 16..27: used (0x446590(id, 1)) and one taken from the count;
 * anything else (the Wing included where it can't fly): the s_hane script (as 0x410760 without its sound and flag).
 * Then mode 15 for 16..27, else −1 */
void rm_flags_update(void *p, ginput in, int32_t *mode, const float *anchor, int32_t id)
{
    if (*mode != 16) memset(&in, 0, sizeof in);
    if (FU8(p, FL_CLOSE)) {
        FU8(p, FL_CLOSE) = 0;
        *mode = -1;
    }
    if (FU8(p, FL_BACK)) {
        FU8(p, FL_BACK) = 0;
        *mode = 15;
        rm_flags_reset(p);
    }
    rchannel *cursor = FCH(p, FL_CURSOR), *body = FCH(p, FL_BODY);
    int moved = rs_channel_step(FCH(p, FL_FRAME)) != 0;
    if (rs_channel_step(cursor)) moved = 1;
    if (rs_channel_step(body)) moved = 1;
    if (rs_channel_step(FCH(p, FL_ANIM))) moved = 1;
    for (int i = 0; i < 2; i++)
        if (rs_channel_step(fl_row(p, i))) moved = 1;
    if (rs_channel_step(FCH(p, FL_RCURSOR))) moved = 1;
    if (rs_channel_step(FCH(p, FL_DCURSOR))) moved = 1;
    switch (FI32(p, FL_STATE)) {
    case 0: {
        if (*mode != 16) return;
        FI32(p, FL_SEL) = 0;
        FI32(p, FL_X) = crt_ftol((long double)anchor[0] - 6.0);
        FI32(p, FL_Y) = crt_ftol((long double)anchor[1] - 18.0);
        rs_channel_rect(FCH(p, FL_FRAME), (float)FI32(p, FL_X), (float)FI32(p, FL_Y), 128.0f, 64.0f, 2, 0);
        fl_cursor(p);
        for (int i = 0; i < 2; i++) {
            const int32_t ry = FI32(p, FL_Y) + g_ml.fl_rows[2 * i + 1];
            const int32_t rx = FI32(p, FL_X) + g_ml.fl_rows[2 * i];
            rs_channel_rect(fl_row(p, i), (float)rx, (float)ry, 64.0f, 16.0f, 2, 0);
        }
        FI32(p, FL_STATE) = 1;
        rs_channel_fade(FCH(p, FL_FRAME), 0xffffffffu, 0, 64.0f);
        rs_channel_fade(cursor, 0xffffffffu, 0, 64.0f);
        for (int i = 0; i < 2; i++) rs_channel_fade(fl_row(p, i), 0xffffffffu, 0, 64.0f);
        return;
    }
    case 1: {
        if (in.pressed & 0x4000) {
            *mode = 15;
            gs_play(1, 0x400);
            rm_flags_reset(p);
            return;
        }
        const int32_t old = FI32(p, FL_SEL);
        if (in.rep_y) FI32(p, FL_SEL) = add32(old, 1) % 2;
        if (*g_ml.moved) {
            for (int32_t i = 0; i < 2; i++)
                if (fl_hit(fl_row(p, i), &in)) {
                    FI32(p, FL_SEL) = i;
                    break;
                }
        }
        if (old != FI32(p, FL_SEL)) {
            gs_play(3, 0x400);
            fl_cursor(p);
        }
        if (!(in.pressed & 0x2000) && (!(in.pressed & 0x10000) || !fl_hit(fl_row(p, FI32(p, FL_SEL)), &in))) return;
        FI32(p, FL_STATE) = 5;
        rs_channel_blink(cursor, 0, 8);
        rs_channel_fade(fl_row(p, FI32(p, FL_SEL)), 0xffffffffu, 0x808080u, 64.0f);
        if (FI32(p, FL_SEL) != 0) {
            gs_play(0, 0x400);
            *mode = 15;
            return;
        }
        gs_play(0, 0x400);
        if (id == 57) {
            const uint32_t m = (uint32_t)*g_ml.map;
            if (!*g_ml.scene_on && (m < 0x85 || m > 0x89) && m < 0xc1) {
                FI32(p, FL_STATE) = 3;
                rs_channel_tex_id(body, 0x36);
                gs_play(92, 0x400);
                rs_channel_fade(body, 0xffffffffu, 0, 24.0f);
                rs_channel_fade(cursor, 0xffffffffu, 0, 64.0f);
                return;
            }
        } else if (id >= 16 && id <= 27) {
            g_ml_calls.use_flags(id, 1);
            g_ps->count[id]--;
            *mode = (uint32_t)(id - 16) > 11 ? -1 : 15;
            return;
        }
        {
            char buf[256];
            const char *r = map_find("s_05\\s_0502\\", 1);
            if (r) {
                sprintf(buf, "data\\map\\%s%s", r + 4, "s_hane.xso");
                g_ml_calls.ss_flags(buf, 0, 0, 0, 1);
            }
        }
        *mode = (uint32_t)(id - 16) > 11 ? -1 : 15;
        return;
    }
    case 2: {
        if ((FI32(p, FL_TICK) += 1) % 6 == 0) {   /* signed idiv */
            if ((FI32(p, FL_FRAMEI) += 1) >= 16) FI32(p, FL_FRAMEI) = 0;
            const int32_t f = FI32(p, FL_FRAMEI);
            const float colf = wf32((long double)(f % 4) * 64.0);
            const float rowf = wf32((long double)(f / 4) * 64.0);
            anim_uv(FCH(p, FL_ANIM), colf, rowf);
        }
        if ((in.pressed & 0x16000) && !moved) {
            map_close_fx(p);
            *mode = 15;
            rm_flags_release(p);
            rm_flags_reset(p);
        }
        return;
    }
    case 3: {
        if ((in.pressed & 0x4000) && !moved) {
            map_close_fx(p);
            rm_flags_release(p);
            *mode = 15;
            rm_flags_reset(p);
        }
        const int32_t old = FI32(p, FL_REGION);
        int32_t g = g_ml.regions[old].nav_x[1 + in.rep_x];
        FI32(p, FL_REGION) = g;
        FI32(p, FL_REGION) = g_ml.regions[g].nav_y[1 + in.rep_y];
        if (*g_ml.moved) {
            for (int32_t i = 0; i < 7; i++)
                if (fl_hit(fl_region(p, i), &in)) {
                    if (rm_flag_group(i)) FI32(p, FL_REGION) = i;
                    break;
                }
        }
        if (old != FI32(p, FL_REGION)) {
            gs_play(3, 0x400);
            g = FI32(p, FL_REGION);
            rs_channel_rect(FCH(p, FL_RCURSOR), g_ml.regions[g].x, g_ml.regions[g].y, 165.0f, 24.0f, 2, 0);
            for (int32_t i = 0; i < 15; i++)
                if (g_rm_flags[i]) dest_uv(fl_dest(p, i), i, 0.7109375f, 0.796875f);
            marks_uv(p);
        }
        if (!(in.pressed & 0x2000) && (!(in.pressed & 0x10000) || !fl_hit(fl_region(p, FI32(p, FL_REGION)), &in))) return;
        static const int32_t first[7] = { 0, 1, 2, 5, 7, 9, 12 };   /* each region's first destination (the switch's cases) */
        g = FI32(p, FL_REGION);
        if ((uint32_t)g > 6) return;
        if (!rm_flag_group(g)) {
            gs_play(2, 0x400);
            return;
        }
        gs_play(0, 0x400);
        FI32(p, FL_STATE) = 4;
        FI32(p, FL_DEST) = first[g];
        dest_cursors(p, first[g]);
        return;
    }
    case 4: {
        if ((in.pressed & 0x4000) && !moved) {
            FI32(p, FL_STATE) = 3;
            gs_play(1, 0x400);
            return;
        }
        const int32_t old = FI32(p, FL_DEST);
        int32_t d = g_ml.dests[old].nav_x[1 + in.rep_x];
        FI32(p, FL_DEST) = d;
        FI32(p, FL_DEST) = g_ml.dests[d].nav_y[1 + in.rep_y];
        if (*g_ml.moved) {
            for (int32_t k = 0; k < 15; k++)
                if (g_rm_flags[k] && fl_hit(fl_dest(p, k), &in)) {
                    if (g_ml.dests[k].id == FI32(p, FL_REGION)) FI32(p, FL_DEST) = k;
                    break;
                }
        }
        if (old != FI32(p, FL_DEST)) {
            /* REVIEW: with no direction held (the mouse moved the cursor) and the landing entry unset this never ends —
             * the mouse only lands on set ones, so retail can't get here that way either */
            while (!g_rm_flags[FI32(p, FL_DEST)]) {
                d = g_ml.dests[FI32(p, FL_DEST)].nav_x[1 + in.rep_x];
                FI32(p, FL_DEST) = d;
                FI32(p, FL_DEST) = g_ml.dests[d].nav_y[1 + in.rep_y];
            }
            gs_play(3, 0x400);
            dest_cursors(p, FI32(p, FL_DEST));
        }
        if (!(in.pressed & 0x2000) && (!(in.pressed & 0x10000) || !fl_hit(fl_dest(p, FI32(p, FL_DEST)), &in))) return;
        if (g_rm_flags[FI32(p, FL_DEST)]) {
            *g_ml.dest_picked = FI32(p, FL_DEST);
            rm_flags_warp();
            rm_flags_release(p);
        } else {
            gs_play(2, 0x400);
        }
        return;
    }
    case 5:
        if (moved) return;
        FI32(p, FL_STATE) = 6;
        rs_channel_fade(cursor, 0xffffffffu, 0, 64.0f);
        rs_channel_fade(fl_row(p, FI32(p, FL_SEL)), 0xffffffffu, 0, 64.0f);
        return;
    case 6:
        if (moved) return;
        FI32(p, FL_STATE) = 0;
        rs_channel_blink(cursor, 1, 8);
        rs_channel_fade(FCH(p, FL_FRAME), 0, 0, 64.0f);
        rs_channel_fade(cursor, 0, 0, 64.0f);
        for (int i = 0; i < 2; i++) rs_channel_fade(fl_row(p, i), 0, 0, 64.0f);
        return;
    default:
        return;
    }
}

/* FUN_00412b30: the flags panel's cursor rect (.rdata 0x52dd88): (rows[sel] + origin − 3), 70×22 */
float *rm_flags_rect(const void *p, float *out)
{
    const int32_t s = FI32(p, FL_SEL);
    const int32_t cy = g_ml.fl_rows_get[2 * s + 1] + FI32(p, FL_Y) - 3;
    out[0] = (float)(g_ml.fl_rows_get[2 * s] + FI32(p, FL_X) - 3);
    out[1] = (float)cy;
    out[2] = 70.0f;
    out[3] = 22.0f;
    return out;
}

/* ======================================================================================================================
 * the counted grids: 0x418300 (32 slots, RM_CGRID32) and 0x419b20 (24 slots, Catastrophe, RM_CGRID24) with their resets
 * 0x417b30 / 0x419320 and getters 0x419140 / 0x41a9c0
 * ==================================================================================================================== */

typedef struct cg_desc {                  /* what differs between the two grids (offsets into the object) */
    int cata, n;
    uint32_t icons, pic, msg, anim, timer, framei, tick, wide_l, wide_r, tex;
} cg_desc;
static const cg_desc CG32 = { 0, 32, 0x16e8, 0x2c68, 0x2d14, 0x2dc4, 0x2dc0, 0x2e70, 0x2e74, 0x2e78, 0x2f24, 0x2fd0 };
static const cg_desc CG24 = { 1, 24, 0x1188, 0x21a8, 0x2254, 0x2304, 0x2300, 0x23b0, 0x23b4, 0x23b8, 0x2464, 0x2510 };

static rm_cslot *cg_slots(const cg_desc *d) { return d->cata ? g_rm_cgrid24 : g_rm_cgrid32; }
static const struct ml_cgrid_calls *cg_calls(const cg_desc *d) { return d->cata ? &g_ml_calls.cg24 : &g_ml_calls.cg32; }
static rchannel *cg_cell(void *p, int32_t i) { return FCH(p, 0x168 + 0xac * (uint32_t)i); }
static rchannel *cg_icon(void *p, const cg_desc *d, int32_t i) { return FCH(p, d->icons + 0xac * (uint32_t)i); }
static void **cg_tex(void *p, const cg_desc *d) { return (void **)((uint8_t *)p + d->tex); }

/* a slot's column / row (pos bytes 0 / 1) to the grid: 42 a column (+52 past column 4), 38 a row, from the origin */
static int32_t cg_x(const rm_cslot *s, int32_t px, int32_t dx)
{
    const uint8_t col = (uint8_t)s->pos;
    return 42 * col + (col > 4 ? 0x34 : 0) + px + dx;
}
static int32_t cg_y(const rm_cslot *s, int32_t py, int32_t dy) { return 38 * (uint8_t)(s->pos >> 8) + py + dy; }

/* the cursor 40×40 on the selected slot (origin + (48, 89)) */
static void cg_cursor(void *p, const rm_cslot *g)
{
    const rm_cslot *s = &g[FI32(p, 4)];
    const int32_t y = cg_y(s, FI32(p, 0xc), 89);
    const int32_t x = cg_x(s, FI32(p, 8), 48);
    rs_channel_rect(FCH(p, 0xbc), (float)x, (float)y, 40.0f, 40.0f, 2, 0);
}

/* the frame, every cell and every icon coloured `c` (an empty slot's icon 0xFF303030) */
static void cg_recolor(void *p, const cg_desc *d, const rm_cslot *g, uint32_t c)
{
    rs_channel_colors(FCH(p, 0x10), c, 0);
    for (int32_t i = 0; i < d->n; i++) {
        rs_channel_colors(cg_cell(p, i), c, 0);
        rs_channel_colors(cg_icon(p, d, i), g[i].n > 0 ? c : 0xff303030u, 0);
    }
}

/* a failed picture load: the message formatted (E_FAIL), the runtime_error made, copied and thrown */
static void cg_throw(void (*fmt)(char *, int32_t, uint32_t, const char *, int32_t),
                     void *(*make)(void *, int32_t, const char *, const char *), void (*thr)(void *, const void *),
                     const char *name, int32_t line, const char *file)
{
    char msg[300];
    uint8_t exc[0x200], copy[0x200];
    fmt(msg, 0x12c, 0x80004005u, name, 0);
    make(exc, line, file, msg);
    memcpy(copy, exc, sizeof copy);
    thr(copy, g_ml.ti_runtime_error);     /* no return */
}

/* ftol((float) floor(f)) — retail's floor (CRT 0x4fa5a0) stored as a float before the ftol */
static int32_t floor_i(float f) { return crt_ftol(wf32(floor(f))); }

/* item 16..27 / 57 usable here (the 32-grid): 16..20 (heals) need the HP below max (the player's, or with the party along
 * either companion's: floor(+0xD8) < floor(+0xD4)); 21 needs HP below max or a status; 25 status 0; 26 one of 1..3; 27 any */
static int cg32_usable(int32_t id)
{
    const int32_t *st = g_ml.status_t;
    if (id != 57 && (id < 16 || id > 27)) return 0;
    if (id >= 16 && id <= 20) {
        int low = 0;
        if (*g_ml.party) {
            const uint8_t *a = *g_ml.ally1;
            const int32_t h1 = floor_i(*(const float *)(a + 0xd8));
            low = h1 < floor_i(*(const float *)(a + 0xd4));
            const uint8_t *b = *g_ml.ally2;
            const int32_t h2 = floor_i(*(const float *)(b + 0xd8));
            if (h2 < floor_i(*(const float *)(b + 0xd4))) low = 1;
        }
        const int32_t mx = floor_i(g_ps->stats.max_hp);
        if (floor_i(g_ps->stats.hp) >= mx && !low) return 0;
    }
    const int32_t s0 = st[0];
    if (id == 21) {
        const int32_t mx = floor_i(g_ps->stats.max_hp);
        if (mx <= floor_i(g_ps->stats.hp) && !s0 && !st[1] && !st[2] && !st[3]) return 0;
    }
    if (id == 25 && !s0) return 0;
    if (id == 26 && !st[1] && !st[2] && !st[3]) return 0;
    if (id == 27 && !s0 && !st[1] && !st[2] && !st[3]) return 0;
    return 1;
}

/* … the 24-grid (Catastrophe): no heals (16..20); 21 needs a status */
static int cg24_usable(int32_t id)
{
    const int32_t *st = g_ml.status_t;
    if (id != 57 && (id < 16 || id > 27)) return 0;
    if (id <= 20) return 0;
    if (id == 21 && !st[0] && !st[1] && !st[2] && !st[3]) return 0;
    return 1;
}

/* the update (both grids): input only in mode 15. Channels step (frame, cursor, picture, [the pillar-box pieces], message,
 * marker, every cell and icon). States: 0 the counted slots' counts refreshed from the item counts (a change recolours
 * everything grey), and in mode 15 open (fade in 16; empty icons dark); 1 browse: 0x4000 back (mode 0, sound 1, reset);
 * nav through the slots' links (rep_x then rep_y), the mouse over a cell; a pick on an empty slot: sound 2; item 67: the
 * world map (state 2, sound 92, Map.dds, the marker at the map's position − (32, 50)); 52..56: the companion's picture
 * when held (state 2), else the message for 80 ticks (state 3, sound 2); a usable item (16..27, 57): state 4, sound 0, the
 * cursor greyed — mode 16 (the flags panel confirms); 2 the picture (the map's marker animates every 6 ticks; 0x16000
 * with nothing moving closes it, releasing the texture); 3 the message (0x16000 or its timer out); 4 → 5 once nothing
 * moves; 5 back in mode 15: reset, browse, colours restored */
static void cg_update(void *p, ginput in, int32_t *mode, const cg_desc *d)
{
    rm_cslot *g = cg_slots(d);
    const struct ml_cgrid_calls *c = cg_calls(d);
    rchannel *frame = FCH(p, 0x10), *cursor = FCH(p, 0xbc), *pic = FCH(p, d->pic), *msg = FCH(p, d->msg);
    rchannel *anim = FCH(p, d->anim), *wl = FCH(p, d->wide_l), *wr = FCH(p, d->wide_r);
    if (*mode != 15) memset(&in, 0, sizeof in);
    int moved = rs_channel_step(frame) != 0;
    if (rs_channel_step(cursor)) moved = 1;
    if (rs_channel_step(pic)) moved = 1;
    if (d->cata) {
        if (rs_channel_step(wl)) moved = 1;
        if (rs_channel_step(wr)) moved = 1;
    }
    if (rs_channel_step(msg)) moved = 1;
    if (rs_channel_step(anim)) moved = 1;
    for (int32_t i = 0; i < d->n; i++) {
        if (rs_channel_step(cg_cell(p, i))) moved = 1;
        if (rs_channel_step(cg_icon(p, d, i))) moved = 1;
    }
    int32_t *state = &FI32(p, 0), *sel = &FI32(p, 4);
    switch (*state) {
    case 0:
        for (int32_t k = 20; k < d->n; k++) {
            const int32_t v = g_ml.counts[g[k].id];
            if (g[k].n == v) continue;
            g[k].n = v;
            cg_recolor(p, d, g, 0xff808080u);
        }
        if (*mode != 15) return;
        *state = 1;
        rs_channel_fade(frame, 0xffffffffu, 0, 16.0f);
        for (int32_t i = 0; i < d->n; i++) {
            rs_channel_fade(cg_cell(p, i), 0xffffffffu, 0, 16.0f);
            if (g[i].n > 0) rs_channel_fade(cg_icon(p, d, i), 0xffffffffu, 0, 16.0f);
            else rs_channel_colors(cg_icon(p, d, i), 0xff303030u, 0);
        }
        return;
    case 1: {
        if (in.pressed & 0x4000) {
            *mode = 0;
            gs_play(1, 0x400);
            if (d->cata) rm_cgrid24_reset(p);
            else rm_cgrid32_reset(p);
            return;
        }
        const int32_t old = *sel;
        const int32_t s = (int32_t)g[old].nav[1 + in.rep_x];
        *sel = s;
        *sel = (int32_t)g[s].nav[4 + in.rep_y];
        if (*g_ml.moved) {
            for (int32_t i = 0; i < d->n; i++)
                if (fl_hit(cg_cell(p, i), &in)) {
                    *sel = i;
                    break;
                }
        }
        if (old != *sel) {
            gs_play(3, 0x400);
            cg_cursor(p, g);
        }
        if (!(in.pressed & 0x2000) && (!(in.pressed & 0x10000) || !fl_hit(cg_cell(p, *sel), &in))) return;
        if (g[*sel].n <= 0) {
            gs_play(2, 0x400);
            return;
        }
        const int32_t id = g[*sel].id;
        void **tex = cg_tex(p, d);
        if (id == 67) {
            *state = 2;
            gs_play(92, 0x400);
            if (*tex) c->rel_map(*tex, 0);
            *tex = c->load_map("data\\menu\\Map.dds", 23, 1, 2, 0, 1);
            if (!*tex)
                cg_throw(c->fmt_map, c->make_map, c->throw_map, "data\\menu\\Map.dds", d->cata ? 406 : 440,
                         d->cata ? ".\\yoshi\\cMenuInventCtrlCata.cpp" : ".\\yoshi\\cMenuInventCtrl.cpp");
            rs_channel_tex(pic, (IDirect3DBaseTexture9 *)*tex);
            if (d->cata) {
                uint32_t t = 0x21;
                if (rs_aspect_x(0) >= 1.21) t = 0x20;   /* C0 clear (≥, ordered); NaN keeps 0x21 */
                rs_channel_tex_id(wl, t);
                rs_channel_tex_id(wr, t);
                rs_channel_fade(pic, 0xffffffffu, 0, 24.0f);
                rs_channel_fade(wl, 0xffffffffu, 0, 24.0f);
                rs_channel_fade(wr, 0xffffffffu, 0, 24.0f);
            } else {
                rs_channel_fade(pic, 0xffffffffu, 0, 24.0f);
            }
            const uint8_t *rec = *g_ml.maps + 232 * *g_ml.map;
            int32_t x = *(const int16_t *)(rec + 0xe2), y = *(const int16_t *)(rec + 0xe4);
            if (x == 999 && y == 999) {
                const int32_t i = *g_ml.last_town - 1;
                if (i < 0) return;
                const int32_t *pos = d->cata ? g_ml.map_pos24 : g_ml.map_pos32;
                y = pos[2 * i + 1];
                x = pos[2 * i];
            }
            rs_channel_rect(anim, (float)(x - 32), (float)(y - 50), 64.0f, 64.0f, 2, 0);
            rs_channel_fade(anim, 0xffffffffu, 0, 24.0f);
            return;
        }
        if (id >= 52 && id <= 56) {
            if (!g_ml.counts[197 + (id - 52)]) {
                *state = 3;
                gs_play(2, 0x400);
                rs_channel_fade(msg, 0xffffffffu, 0, 32.0f);
                FI32(p, d->timer) = 80;
                return;
            }
            uint32_t t = 0;
            if (d->cata) {
                static const uint32_t narrow[5] = { 41, 43, 45, 47, 49 }, wide[5] = { 40, 42, 44, 46, 48 };
                t = !(rs_aspect_x(0) >= 1.21) ? narrow[id - 52] : wide[id - 52];   /* C0: below or NaN */
            }
            *state = 2;
            gs_play(0, 0x400);
            if (*tex) c->rel_pic(*tex, 0);
            const char *name = (d->cata ? g_ml.pics24 : g_ml.pics32)[id];
            *tex = c->load_pic(name, 23, 1, 2, 0, 1);
            if (!*tex)
                cg_throw(c->fmt_pic, c->make_pic, c->throw_pic, name, d->cata ? 508 : 511,
                         d->cata ? ".\\yoshi\\cMenuInventCtrlCata.cpp" : ".\\yoshi\\cMenuInventCtrl.cpp");
            if (d->cata) {
                rs_channel_uv(pic, 0.0f, 0.0f, 0.625f, 0.9375f);
                rs_channel_tex(pic, (IDirect3DBaseTexture9 *)*tex);
                rs_channel_tex_id(wl, t);
                rs_channel_tex_id(wr, t);
                rs_channel_fade(pic, 0xffffffffu, 0, 24.0f);
                rs_channel_fade(wl, 0xffffffffu, 0, 24.0f);
                rs_channel_fade(wr, 0xffffffffu, 0, 24.0f);
            } else {
                rs_channel_tex(pic, (IDirect3DBaseTexture9 *)*tex);
                rs_channel_fade(pic, 0xffffffffu, 0, 24.0f);
            }
            return;
        }
        if (!(d->cata ? cg24_usable(id) : cg32_usable(id))) {
            gs_play(2, 0x400);
            return;
        }
        *state = 4;
        gs_play(0, 0x400);
        rs_channel_uv(cursor, 0.15625f, 0.5f, 0.3125f, 0.8125f);
        rs_channel_blink(cursor, 0, 8);
        rs_channel_fade(cursor, 0xffffffffu, 0x404040u, 64.0f);
        rs_channel_fade(cg_cell(p, *sel), 0xffffffffu, 0x404040u, 64.0f);
        rs_channel_fade(cg_icon(p, d, *sel), 0xffffffffu, 0x404040u, 64.0f);
        *mode = 16;
        return;
    }
    case 2: {
        if (g[*sel].id == 67 && (FI32(p, d->tick) += 1) % 6 == 0) {
            if ((FI32(p, d->framei) += 1) >= 16) FI32(p, d->framei) = 0;
            const int32_t f = FI32(p, d->framei);
            const float colf = wf32((long double)(f % 4) * 64.0);
            const float rowf = wf32((long double)(f / 4) * 64.0);
            anim_uv(anim, colf, rowf);
        }
        if (!(in.pressed & 0x16000) || moved) return;
        *state = 1;
        gs_play(1, 0x400);
        rs_channel_fade(pic, 0, 0x808080u, 32.0f);
        if (d->cata) {
            rs_channel_fade(wl, 0, 0x808080u, 32.0f);
            rs_channel_fade(wr, 0, 0x808080u, 32.0f);
        }
        rs_channel_fade(msg, 0, 0, 32.0f);
        rs_channel_fade(anim, 0, 0x808080u, 32.0f);
        void **tex = cg_tex(p, d);
        if (*tex) {
            c->rel_close(*tex, 0);
            *tex = 0;
        }
        return;
    }
    case 3:
        FI32(p, d->timer) -= 1;
        if (((in.pressed & 0x16000) || FI32(p, d->timer) <= 0) && !moved) {
            *state = 1;
            rs_channel_fade(msg, 0, 0, 32.0f);
        }
        return;
    case 4:
        if (moved) return;
        *state = 5;
        rs_channel_fade(cursor, 0xffffffffu, 0, 64.0f);
        rs_channel_fade(cg_cell(p, *sel), 0xffffffffu, 0, 64.0f);
        rs_channel_fade(cg_icon(p, d, *sel), 0xffffffffu, 0, 64.0f);
        return;
    case 5:
        if (*mode != 15 || moved) return;
        if (d->cata) rm_cgrid24_reset(p);
        else rm_cgrid32_reset(p);
        *state = 1;
        cg_recolor(p, d, g, 0xffffffffu);
        return;
    default:
        return;
    }
}
/* FUN_00418300: the 32-slot counted grid's update (see cg_update) */
void rm_cgrid32_update(void *p, ginput in, int32_t *mode) { cg_update(p, in, mode, &CG32); }
/* FUN_00419b20: the 24-slot (Catastrophe) counted grid's update */
void rm_cgrid24_update(void *p, ginput in, int32_t *mode) { cg_update(p, in, mode, &CG24); }

/* the reset (both): the counts refreshed from the item counts; the pillar-box pieces (32: mode 0x20001, the right one
 * padded; 24: mode 0x24041, both padded, its own u's); state 0; everything grey; the origin (96, 24), the frame 512×256
 * (texture 15), the cursor (texture 10, blink on), the cells 34×34 at origin + (51, 92) (texture 10) and the icons 32×32
 * at + (52, 93) (the item's icon texture); the picture 640×480 (24: at x 1, its uv a texel short; the pieces get specular
 * grey), the marker at frame 0 (texture 0x1B), the message 256×42 at (132, 384) (texture 0x17) */
static void cg_reset(void *p, const cg_desc *d)
{
    rm_cslot *g = cg_slots(d);
    for (int32_t i = 0; i < d->n; i++) g[i].n = g_ml.counts[g[i].id];
    rchannel *wl = FCH(p, d->wide_l), *wr = FCH(p, d->wide_r);
    const int narrow = !(rs_aspect_x(0) >= 1.21);   /* fcomp; test ah, 1: below or NaN */
    if (d->cata) {
        if (narrow) wide_pieces(wl, wr, 0x24041, 0x21, 0.099609375f, 0.900390625f, 1, 1);
        else wide_pieces(wl, wr, 0x24041, 0x20, 0.166015625f, 0.833984375f, 1, 1);
    } else {
        if (narrow) wide_pieces(wl, wr, 0x20001, 0x21, 0.1015625f, 0.8984375f, 0, 1);
        else wide_pieces(wl, wr, 0x20001, 0x20, 0.16796875f, 0.83203125f, 0, 1);
    }
    FI32(p, 0) = 0;
    cg_recolor(p, d, g, 0xff808080u);
    FI32(p, 8) = 96;
    FI32(p, 0xc) = 24;
    rchannel *frame = FCH(p, 0x10), *cursor = FCH(p, 0xbc);
    rs_channel_rect(frame, 96.0f, 24.0f, 512.0f, 256.0f, 2, 0);
    rs_channel_mode(frame, 0x24041);
    rs_channel_tex_id(frame, 0xf);
    rs_channel_uv(frame, 0.0f, 0.0f, 1.0f, 1.0f);
    cg_cursor(p, g);
    rs_channel_mode(cursor, 0x24041);
    rs_channel_tex_id(cursor, 0xa);
    rs_channel_uv(cursor, 0.0f, 0.5f, 0.15625f, 0.8125f);
    rs_channel_blink(cursor, 1, 8);
    for (int32_t i = 0; i < d->n; i++) {
        rchannel *ce = cg_cell(p, i), *ic = cg_icon(p, d, i);
        const int32_t px = FI32(p, 8), py = FI32(p, 0xc);
        int32_t y = cg_y(&g[i], py, 92);
        int32_t x = cg_x(&g[i], px, 51);
        rs_channel_rect(ce, (float)x, (float)y, 34.0f, 34.0f, 2, 0);
        y = cg_y(&g[i], py, 93);
        x = cg_x(&g[i], px, 52);
        rs_channel_rect(ic, (float)x, (float)y, 32.0f, 32.0f, 2, 0);
        rs_channel_mode(ce, 0x24041);
        rs_channel_mode(ic, 0x24041);
        rs_channel_tex_id(ce, 0xa);
        rs_channel_tex(ic, g_ml.item_tex[g[i].id]);
        rs_channel_uv(ce, 0.0f, 0.0f, 0.1328125f, 0.265625f);
        rs_channel_uv(ic, 0.0f, 0.0f, 1.0f, 1.0f);
    }
    rchannel *pic = FCH(p, d->pic);
    if (d->cata) {
        rs_channel_rect(pic, 1.0f, 0.0f, 640.0f, 480.0f, 2, 0);
        rs_channel_mode(pic, 0x24041);
        rs_channel_uv(pic, 0.0f, 0.0f, 0.6240234375f, 0.935546875f);
        rs_channel_colors(pic, 0, 0x808080u);
        rs_channel_colors(wl, 0xffffffffu, 0x808080u);
        rs_channel_colors(wr, 0xffffffffu, 0x808080u);
    } else {
        rs_channel_rect(pic, 0.0f, 0.0f, 640.0f, 480.0f, 2, 0);
        rs_channel_mode(pic, 0x24041);
        rs_channel_uv(pic, 0.0f, 0.0f, 0.625f, 0.9375f);
        rs_channel_colors(pic, 0, 0x808080u);
    }
    FI32(p, d->framei) = 0;
    rchannel *anim = FCH(p, d->anim);
    const float z = wf32(0.0L * 64.0);
    anim_uv(anim, z, z);
    rs_channel_mode(anim, 0x24041);
    rs_channel_tex_id(anim, 0x1b);
    rs_channel_colors(anim, 0, 0x808080u);
    rchannel *msg = FCH(p, d->msg);
    rs_channel_rect(msg, 132.0f, 384.0f, 256.0f, 42.0f, 2, 0);
    rs_channel_mode(msg, 0x24041);
    rs_channel_tex_id(msg, 0x17);
    rs_channel_uv(msg, 0.0f, 0.75f, 1.0f, 0.9140625f);
    rs_channel_colors(msg, 0, 0);
}
/* FUN_00417b30: the 32-slot grid's reset */
void rm_cgrid32_reset(void *p) { cg_reset(p, &CG32); }
/* FUN_00419320: the 24-slot grid's reset */
void rm_cgrid24_reset(void *p) { cg_reset(p, &CG24); }

/* the getters: the cursor's rect on the selected slot (origin + (48, 89)), 40×40 */
static float *cg_rect(const void *p, const rm_cslot *g, float *out)
{
    const rm_cslot *s = &g[FI32(p, 4)];
    const int32_t x = cg_x(s, FI32(p, 8), 48);
    out[0] = (float)x;
    out[1] = (float)cg_y(s, FI32(p, 0xc), 89);
    out[2] = 40.0f;
    out[3] = 40.0f;
    return out;
}
/* FUN_00419140: the 32-slot grid's cursor rect */
float *rm_cgrid32_rect(const void *p, float *out) { return cg_rect(p, g_rm_cgrid32, out); }
/* FUN_0041a9c0: the 24-slot grid's cursor rect */
float *rm_cgrid24_rect(const void *p, float *out) { return cg_rect(p, g_rm_cgrid24, out); }

/* the port's own build: placeholders (rhost binds retail's).
 * PORT-DEBT(ml-tables, stub, 0x52db58): the panels' row tables (.rdata 0x52db58..0x52dd88), the Wing map's records
 * (.data 0x558354 / 0x55846c / 0x5586c0), the world-map positions and pictures (0x52e8f8..0x52ea60) are not transcribed. */
static uint8_t s_cursor[0x60], s_save_slot, s_scene_on;
static int32_t s_mouse, s_moved, s_map, s_dest, s_counts[202], s_party, s_status_t[4], s_last_town;
static uint32_t s_bb_height = 480;
static const int32_t s_rows[8];
static const uint32_t s_order[15] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 };
static ml_navrec s_regions[7], s_dests[15];
static float s_marks[30];
static IDirect3DBaseTexture9 *s_item_tex[256];
static void *s_ally;
static uint8_t *s_maps;
static const int32_t s_pos[2 * 64];
static const char *const s_pics[64];
ml_refs g_ml = { s_cursor, &s_mouse, &s_moved, &s_save_slot, s_rows, s_rows, s_rows, s_rows, s_rows, s_rows, s_regions, s_dests, s_marks,
                 s_rows, s_rows, s_order, &s_scene_on, &s_map, &s_dest, &s_bb_height, s_counts, s_item_tex, &s_party, &s_ally, &s_ally,
                 s_status_t, &s_maps, &s_last_town, s_pos, s_pos, s_pics, s_pics, NULL };
/* PORT-DEBT(ml-calls, stub, 0x43c3d0): the save files (0x43ca80 load, 0x43c3d0 save, 0x43c2c0 delete) and the texture cache (0x4de640 / 0x4dc450) are not ported — the port's own build does nothing there */
static int32_t warp(void *c, int32_t x, int32_t y, int32_t ax, int32_t ay) { return cursor_warp(c, x, y, ax, ay); }   /* 0x434c00 */
static int32_t no_file(const char *name) { return 0; }
static void no_rel(void *h, int32_t b) {}
static void *no_load(const char *name, int32_t a, int32_t b, int32_t c, void *d, int32_t e) { return NULL; }
static void no_fmt(char *buf, int32_t n, uint32_t hr, const char *name, int32_t z) {}
static void *no_make(void *exc, int32_t line, const char *file, const char *msg) { return exc; }
static void no_throw(void *exc, const void *ti) {}
#define NO_CG { no_rel, no_load, no_fmt, no_make, no_throw, no_rel, no_load, no_fmt, no_make, no_throw, no_rel }
ml_calls g_ml_calls = { warp, no_file, no_file, no_file, no_rel, NO_CG, NO_CG, script_start, script_start, item_use };
#endif
