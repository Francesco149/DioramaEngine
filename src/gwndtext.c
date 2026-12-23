/* gwndtext.c — GoWndText's update. See gwndtext.h. x87: each retail `fstp dword` forced (wf32); the rates are the
 * doubles of floats (fmul qword: .rdata 0x530f78 (double)0.075f, 0x52fea0 (double)0.05f); every compare is ordered
 * (NaN: no fade step, the window kept open / alive, the text's alpha kept). */
#include "gwndtext.h"
#include "gobj.h"
#include "gsound.h"
#include "pacer.h"
#include "rflush.h"
#include "rinput.h"
#ifdef DE_GAME_YSF
#include "ysf/audio.h"
#endif

#ifdef DE_GAME_YSF
gwndtext_refs g_gwndtext;
gwndtext_calls g_gwndtext_calls;
#else
static void wndtext_cb(drawrec *r, uint32_t arg) { wndtext_draw(r, (rwndtext *)(uintptr_t)arg); }
static uint8_t s_paused, s_whole, s_follow;
static int32_t s_hide_on;
static float s_hud_dim;                   /* (not gupdate.c's: the port's own build dispatches no virtual update yet) */
gwndtext_refs g_gwndtext = { &s_paused, &s_whole, &s_follow, &s_hide_on, &rinput_idx, rinput_slots, &s_hud_dim,
                              wndtext_cb };
gwndtext_calls g_gwndtext_calls = { gs_play, gs_play, gs_play };
#endif

static inline float wf32(long double x) { volatile float v = (float)x; return v; }

#define K075 0x1.333334p-4                /* .rdata 0x530f78: (double)0.075f */
#define K05 0x1.99999ap-5                 /* .rdata 0x52fea0: (double)0.05f */

/* an open window's whole sub-step; 1: the hide toggle took the input (retail tail-jumps to the input clear: no HUD
 * dim stored, no record) */
static int open_step(rwndtext *w)
{
    const gwndtext_refs *g = &g_gwndtext;
    const ginput *in = &g->in_slots[*g->in_idx];
    if (w->dismiss || (in->repeat & 0x4000)) w->fast = 1;
    if (!(in->held & 0x12000)) w->released = 1;
    const uint8_t rel = w->released != 0;                              /* var_5 */
    if (*g->hide_on) {
        const uint32_t p = in->pressed;
        if (p & 0x4000) {
            g_gwndtext_calls.se_hide(0, 0x400);
            w->hidden ^= 1;
            if (w->hidden) {
                input_clear();                                         /* 0x4d3bc0 (a tail jump) */
                return 1;
            }
        } else if (w->hidden) {
            if (p & 0x12000) {
                g_gwndtext_calls.se_show(0, 0x400);
                w->hidden = 0;
            }
            input_clear();                                             /* (a tail jump) */
            return 1;
        }
    }
    const int32_t at = (int32_t)(w->reveal & 0xffff0000u);
    if (at < w->glyphs) {                                              /* (signed) */
        if (++w->tick > 4) {
            w->tick = 0;
#ifdef DE_GAME_YSF
            if (!w->voiced)
#endif
            g_gwndtext_calls.se_tick(12, 0x400);
        }
        w->reveal += w->fast ? 0x30000u : 0x7000u;
        if ((uint32_t)at != (w->reveal & 0xffff0000u)) w->grew = 1;
        if (w->dismiss || (rel && (in->held & 0x12000))) w->fast = 1;
        return 0;
    }
    const uint8_t wait = w->wait;
    w->shown = 1;
    if (wait) w->cue_t++;
    if (w->dismiss || (wait && ((in->repeat & 0x4000) || (rel && (in->pressed & 0x12000))))) {
        w->done = 1;
#ifdef DE_GAME_YSF
        yvoice_stop(200);
        w->voiced = 0;
#endif
    }
    return 0;
}

/* FUN_0049e700 / YSF_004dd750 (Felghana: a voiced line has no tick sound, its end fades the voice out over 200 ms): unfrozen — not ended (+0x2B1): the fade toward 1 (+= 0.075 × the step while below; at 1 or past: 1, and
 * a whole sub-step steps the open window: fast (let go, or button 0x4000 repeating), released (0x12000 up), the hide
 * toggle (0x579d04 on: 0x4000 pressed flips it with sound 0; hidden, 0x12000 pressed shows it with sound 0; either way
 * hidden or the toggle: the input cleared and nothing more), then the reveal (+7/16 or +3 glyphs, sound 12 every 5th
 * sub-step) or, all shown, the end: let go, or waited on and 0x4000 repeating or 0x12000 pressed after a release; the
 * cue's frames count while waited on) —; ended: the cue off; let go, the fade down by 0.075 × the step, dead at 0 (the
 * HUD dim 0, no record); else the text's alpha down by 0.05 × the step to 0; a whole sub-step clears the input. The HUD
 * dim = the fade. Drawing and not hidden: its record on layer 13 (key 0x08000000, the draw 0x49e040). */
void wndtext_update(rwndtext *w)
{
    const gwndtext_refs *g = &g_gwndtext;
    if (!*g->paused) {
        if (!w->done) {
            if (w->fade < 1.0f) w->fade = wf32((long double)wf32((long double)g_pacer_cfg->step * K075) + w->fade);
            if (w->fade >= 1.0f) {
                w->fade = 1.0f;
                if (*g->whole && open_step(w)) return;
            }
        } else {
            w->cue_t = 0;
            if (w->dismiss) {
                if (w->fade > 0.0f) w->fade = wf32((long double)w->fade - wf32((long double)g_pacer_cfg->step * K075));
                if (w->fade <= 0.0f) {
                    *g->hud_dim = 0.0f;
                    gobj *o = (gobj *)w;
                    o->state |= 2;
                    o->flags &= ~0x80u;
                    return;
                }
            } else if (w->text_alpha > 0.0f) {
                const float a = wf32((long double)w->text_alpha - wf32((long double)g_pacer_cfg->step * K05));
                w->text_alpha = a;
                if (a <= 0.0f) w->text_alpha = 0.0f;
            }
            if (*g->whole) input_clear();                              /* 0x4d3bc0 */
        }
        *g->hud_dim = wf32(w->fade);                                   /* (fld; fstp) */
    }
    if (!*g->follow || w->hidden) return;
    drawrec_cb *r = draw_alloc(13, 0, 36);
    if (!r) return;
    r->h.key0 = 0x08000000;
    r->h.key1 = 0;
    r->fn = g->cb;
    r->arg = (uint32_t)(uintptr_t)w;
}
