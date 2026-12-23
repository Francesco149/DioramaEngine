/* gwnddialog.c — GoWndDialog's update. See gwnddialog.h. x87: each retail `fstp dword` forced (wf32); the fade's step is
 * the double of a float (fadd / fsub qword .rdata 0x530f78 (double)0.075f), not scaled by the pacer's step; the fade's
 * compares are ordered (NaN: no step, kept open — no input taken — or, closing, alive); the mouse's offsets are
 * `fild; fsub dword` through __ftol2_sse (crt_ftol). */
#include "gwnddialog.h"
#include "crt.h"
#include "gobj.h"
#include "gsound.h"
#include "rcursor.h"
#include "rflush.h"
#include "rinput.h"
#include "rsprite.h"

#ifdef DE_GAME_YSF
#include "gmisc2.h"
gwnddialog_refs g_gwnddialog;
#define SE(member, id) gs_play(id, 0x400)
#define PICK(member, line) dialog_pick(w, line)
/* the selection moved: a sound (Ys VI: none) */
static void sel_set(rdialog *w, int32_t row)
{
    if (w->sel != row) gs_play(3, 0x400);
    w->sel = row;
}
#else
#define SE(member, id) g_gwnddialog_calls.member(id, 0x400)
#define PICK(member, line) g_gwnddialog_calls.member(w, line)
#define sel_set(w, row) ((w)->sel = (row))
static void dialog_cb(drawrec *r, uint32_t arg) { dialog_draw(r, (rdialog *)(uintptr_t)arg); }
static uint8_t s_paused, s_whole, s_follow;
static char s_label[0x50];                /* (not gload.c's: its reader, the pick 0x49a750, is unported) */
gwnddialog_refs g_gwnddialog = { &s_paused, &s_whole, &s_follow, &rinput_idx, rinput_slots, &rcursor_obj.mouse,
                                 &rcursor_obj.moved, s_label, dialog_cb };
/* PORT-DEBT(dialog-calls, stub, 0x49a750): the pick (0x49a750: the line's callback; its label's script started by 0x43e070,
 * gscript.c script_start, ported) is not ported — the port's own build picks nothing */
static void no_pick(rdialog *w, int32_t line) {}
gwnddialog_calls g_gwnddialog_calls = { gs_play, no_pick, gs_play, no_pick, gs_play };
#endif

static inline float wf32(long double x) { volatile float v = (float)x; return v; }

#define K075 0x1.333334p-4                /* .rdata 0x530f78: (double)0.075f */

/* the line under the mouse (1 .. lines − 1), else 0: rows 24 apart from 16 below the text area's top (y), within its
 * height; within twice the fitted width (mode frameless ? 1 : 2) of its centre 16 right of x; right of the fitted left
 * edge. The first sub-step taking input (`late` 0, 0x49b411) compares cur_x with that edge's ftol; the moved mouse's
 * (`late` 1, 0x49b6d0) the edge itself with (double)(cur_x + 16) (fcomp qword; NaN: none). */
static int32_t hover_row(const rdialog *w, const ginput *in, int late)
{
    const int32_t dy = (int32_t)((uint32_t)crt_ftol((long double)in->cur_y - w->y) - 16u);
    const int32_t dx = (int32_t)((uint32_t)crt_ftol((long double)in->cur_x - w->x) - 16u);
#ifdef DE_GAME_YSF
    const int32_t mode = 2;
#else
    const int32_t mode = w->frameless ? 1 : 2;
#endif
    if (dy < 0) return 0;
    if (dy >= crt_ftol(w->h)) return 0;
    if (!late) {
#ifdef DE_GAME_YSF
        if (in->cur_x < 0) return 0;                                   /* 0x4c231b */
#else
        if (in->cur_x < crt_ftol(rs_fit_x(0.0, mode, 0))) return 0;    /* 0x4d74d0 */
#endif
    } else {
        const double edge = (double)(int32_t)((uint32_t)in->cur_x + 16u);
        if (!(rs_fit_x(0.0, mode, 0) <= edge)) return 0;
    }
    const int32_t span = crt_ftol(rs_fit_x((double)w->w, mode, 0));
    const uint32_t s = dx < 0 ? 0xffffffffu : 0;                        /* cdq; xor; sub; add eax, eax (wraps) */
    if ((int32_t)((((uint32_t)dx ^ s) - s) * 2u) >= span) return 0;
    const int32_t row = (int32_t)((uint32_t)dy + 4u) / 24 + 1;
    if (row < 1 || (uint32_t)row >= w->lines) return 0;
    return row;
}

/* an open dialog's whole sub-step (0x49b3c6..0x49b89a) */
static void open_step(rdialog *w)
{
    const gwnddialog_refs *g = &g_gwnddialog;
    const ginput *in = &g->in_slots[*g->in_idx];
    uint8_t take = 0;                                                   /* var_13 */
    if (w->input && w->focus) {
        take = 1;
        if (w->took != 1 && *g->mouse == 1) {
            const int32_t row = hover_row(w, in, 0);
            if (row) {
                sel_set(w, row);
                w->hover = 1;
            }
        }
    }
    w->took = take;
    if (w->fade < 1.0f) w->fade = wf32((long double)w->fade + K075);
    if (!(w->fade >= 1.0f)) return;                                     /* 0x49b51b jp */
    const int32_t cancel = w->cancel;                                   /* ebp (0x49b521) */
    w->fade = 1.0f;
    const uint32_t keys = cancel == -1 ? 0x12000u : 0x16000u;
    in = &g->in_slots[*g->in_idx];                                      /* (re-read, 0x49b53c) */
    if (!take) w->released = 0;
    else if (!(in->held & keys)) w->released = 1;
    const int32_t at = (int32_t)(w->reveal & 0xffff0000u);
    if (at < w->glyphs) {                                               /* (signed) */
        if (++w->tick > 4) {
            w->tick = 0;
            if (w->tick_se) SE(se_tick, 12);
        }
        w->reveal += w->fast ? 0x30000u : 0x7000u;
        if ((uint32_t)at != (w->reveal & 0xffff0000u)) w->grew = 1;
        if (w->dismiss || (take && (in->held & 1u))) w->fast = 1;
        return;
    }
    w->revealed = 1;
    if (take) w->cue_t++;
    if (w->dismiss) {
        w->input = 0;
        w->closing = 1;
    }
    if (w->released && take) {                                          /* (released implies take: 0x49b5fd never jumps) */
        const uint32_t p = in->pressed;
        if ((p & 0x2000u) || ((p & 0x10000u) && w->hover)) {
            w->closing = 1;
            SE(se_ok, 0);
            const char *src = w->line[w->sel].label;
            if (*src) {                                                 /* (empty: 0x5a1d50 left as it is) */
                char *d = g->label;
                while ((*d++ = *src++)) {}
            }
            PICK(pick, w->sel);
            return;
        }
        if ((p & 0x4000u) && cancel != -1) {
            w->closing = 1;
            SE(se_cancel, 1);
            PICK(pick_cancel, w->cancel);
            return;
        }
    }
    if (w->no_select) {
        w->hover = 1;
        return;
    }
    if (!w->released || !take) return;
#ifdef DE_GAME_YSF
    if (in->rep_y) gs_play(3, 0x400);
#endif
    w->sel = (int32_t)((uint32_t)w->sel + (uint32_t)in->rep_y);
    if (w->sel < 1) w->sel = (int32_t)(w->lines - 1u);
    else if ((uint32_t)w->sel >= w->lines) w->sel = 1;
    if (!*g->moved) return;
    w->hover = 0;
    const int32_t row = hover_row(w, in, 1);
    if (!row) return;
    sel_set(w, row);
    w->hover = 1;
}

/* FUN_0049b390 / YSF_004c2240: unless pausable and frozen (then only the record) — a whole sub-step: closing, the cue off and the fade
 * down by 0.075 while above 0, dead at 0 or below (nothing more: no input clear, no record); open, its step —; then the
 * input cleared (0x4d3bc0: every sub-step, whole or not). Drawing, its record on layer 13 (key0 (1 − order) & 0xFFFFFF |
 * 0x03000000, the draw 0x49a9f0). */
void dialog_update(rdialog *w)
{
    const gwnddialog_refs *g = &g_gwnddialog;
    if (!w->pausable || !*g->paused) {
        if (*g->whole) {
            if (w->closing) {
                w->cue_t = 0;
                if (w->fade > 0.0f) w->fade = wf32((long double)w->fade - K075);
                if (w->fade <= 0.0f) {
                    gobj *o = (gobj *)w;
                    o->state |= 2;
                    o->flags &= ~0x80u;
                    return;
                }
            } else open_step(w);
        }
        input_clear();                                                  /* 0x4d3bc0 */
    }
    if (!*g->follow) return;
    drawrec_cb *r = draw_alloc(13, 0, 36);
    if (!r) return;
    r->h.key1 = 0;
    r->h.key0 = (int32_t)(((1u - (uint32_t)w->order) & 0xffffffu) + 0x03000000u);
    r->fn = g->cb;
    r->arg = (uint32_t)(uintptr_t)w;
}
