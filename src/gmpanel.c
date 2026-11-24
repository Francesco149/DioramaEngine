/* gmpanel.c — the pause menu's panel updates (tab bar, save list, status panel, item description bar). See
 * gmpanel.h. x87: every float argument is retail's dword store of the expression (wf32); sums and products are long double
 * (retail's st at the thread's precision; the same control word under rhost). Integer sums that may wrap go through add32. */
#include "gmpanel.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "crt.h"
#include "gsound.h"
#include "pstats.h"
#include "rdevice.h"
#include "strutil.h"

static inline float wf32(long double x) { volatile float v = (float)x; return v; }
static inline int32_t add32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }
static inline rchannel *CH(void *o, uint32_t off) { return (rchannel *)((uint8_t *)o + off); }
static inline int32_t *I32(void *o, uint32_t off) { return (int32_t *)((uint8_t *)o + off); }
static inline int32_t RI32(const void *o, uint32_t off) { int32_t v; memcpy(&v, (const uint8_t *)o + off, 4); return v; }

/* the port's own build: placeholders (rhost binds retail's) */
static rm_tab s_tabs[7];
static int32_t s_moved, s_mouse;
static uint8_t s_cursor[0x60], s_save_slot;
static const int32_t s_row_uv[8][2];
static const char *const s_tab_desc[7] = { "", "", "", "", "", "", "" };
static const char *const s_equip_desc[9] = { "", "", "", "", "", "", "", "", "" };
d1_refs g_d1 = { s_tabs, &s_moved, &s_mouse, s_cursor, &s_save_slot, s_row_uv, s_tab_desc, s_equip_desc };
/* PORT-DEBT(gmpanel-calls, stub, 0x41aea0): the status panel's pickers 0x41aea0 / reset 0x41b4e0, the info bar's item
 * 0x416f50, the volumes 0x4d56f0 / 0x4d5720, the cursor warp 0x434c00 and the save files 0x43c740 / 0x43c3d0 are not
 * ported — the port's own build does nothing there */
static void no_pick(void *self, ginput in, int32_t *st) {}
static void no_reset(void *self) {}
static void no_vol(int32_t v) {}
static void no_warp(void *c, int32_t x, int32_t y, int32_t a, int32_t b) {}
static int32_t no_info(const char *name, rm_saveinfo *s) { return 0; }
static int32_t no_save(const char *name) { return 0; }
static int32_t no_bar(rm_infobar *b, int32_t item) { return 0; }
d1_calls g_d1_calls = { no_pick, no_pick, no_reset, no_reset, no_vol, no_vol, no_vol, no_vol, no_warp, no_info, no_save, no_info,
                        no_bar, no_bar, no_bar };

/* ============================== the tab bar ============================== */

/* FUN_0041eb70 (thiscall, ret 0x38): the tab bar's step. With a panel open (*st non-zero) the input is cleared. moved: the
 * highlight, the cursor or a tab still moving (0x424ee0 on +0xBC, +0x168, the 7 tabs). 0: on *st 0 the cursor and tabs 0..3
 * start toward their records' (x, y) (0x424670: corner only, w = h = 0), state 1; on 17 / 21 / 30 tab 4 / 5 / 6 likewise
 * and the cursor's tab with it, state 1. 1: 0x4000 closes (*st −1, sound 1); settled: a panel open → 4, else 2 and the
 * cursor blinks. 2: 0x4000 closes; the cursor's tab steps by the repeat's y mod 7 until below 4; a moved mouse over a tab
 * 0..3 takes it; a new tab: sound 3, the cursor there; 0x2000, or 0x10000 on the cursor's tab, picks it: state 3, sound 0,
 * the highlight on it (its texture), the cursor's blink off, the highlight fades to grey-specular, the cursor out, the
 * highlight, cursor and tabs 0..3 start toward (0, 8) (+0x20 = 16 i + 16; the tabs fade out), *st = the tab's state. 3:
 * settled → 4, the highlight fades out. 4: the panel closed (*st 0) → 5. 5: the highlight fades white; 6. 6: settled →
 * the reset 0x41e650. Quirk: in state 2 with the cursor's tab at 4..6 and no repeat the mod-7 loop never ends (unreached:
 * the reset puts it back first) */
void rm_tabs_update(void *self, ginput in, int32_t *st)
{
    uint8_t *o = self;
    const rm_tab *t = g_d1.tabs;
    int32_t *state = I32(o, D1_TAB_STATE), *cur = I32(o, D1_TAB_CUR);
    if (*st != 0) memset(&in, 0, sizeof in);
    uint8_t moved = rs_channel_step(CH(o, D1_TAB_HI)) != 0;
    if (rs_channel_step(CH(o, D1_TAB_CURSOR))) moved = 1;
    for (int i = 0; i < 7; i++)
        if (rs_channel_step(CH(o, D1_TAB_CELL + 0xac * (uint32_t)i))) moved = 1;
    switch ((uint32_t)*state) {
    case 0:
        if (*st == 0) {
            const rm_tab *c = &t[*cur];
            rs_channel_target(CH(o, D1_TAB_CURSOR), (float)c->x, (float)c->y, 16.0f, 0.0f, 0.0f, 0.0f, 2, 0);
            for (int i = 0; i < 7; i++)
                if (i < 4)
                    rs_channel_target(CH(o, D1_TAB_CELL + 0xac * (uint32_t)i), (float)t[i].x, (float)t[i].y, 16.0f, 0.0f,
                                      0.0f, 0.0f, 2, 0);
            *state = 1;
        }
        if (*st == 17) {
            rs_channel_target(CH(o, D1_TAB_CELL + 0xac * 4), (float)t[4].x, (float)t[4].y, 16.0f, 0.0f, 0.0f, 0.0f, 2, 0);
            *state = 1;
            *cur = 4;
        }
        if (*st == 21) {
            rs_channel_target(CH(o, D1_TAB_CELL + 0xac * 5), (float)t[5].x, (float)t[5].y, 16.0f, 0.0f, 0.0f, 0.0f, 2, 0);
            *state = 1;
            *cur = 5;
        }
        if (*st == 30) {
            rs_channel_target(CH(o, D1_TAB_CELL + 0xac * 6), (float)t[6].x, (float)t[6].y, 16.0f, 0.0f, 0.0f, 0.0f, 2, 0);
            *state = 1;
            *cur = 6;
        }
        return;
    case 1:
        if (in.pressed & 0x4000) break;   /* → close */
        if (!moved) {
            if (*st != 0) *state = 4;
            else {
                *state = 2;
                rs_channel_blink(CH(o, D1_TAB_CURSOR), 1, 8);
            }
        }
        return;
    case 2: {
        if (in.pressed & 0x4000) break;   /* → close */
        const int32_t old = *cur;
        int32_t v = old;
        do v = add32(add32(v, in.rep_y), 7) % 7;
        while (v >= 4);
        *cur = v;
        if (*g_d1.moved) {
            for (int i = 0; i < 7; i++)   /* every tab hit-tested in order; only 0..3 taken */
                if (rs_channel_hit(CH(o, D1_TAB_CELL + 0xac * (uint32_t)i), in.cur_x - 16, in.cur_y - 16) && i < 4) {
                    *cur = i;
                    break;
                }
        }
        if (old != *cur) {
            gs_play(3, 0x400);
            const rm_tab *c = &t[*cur];
            rs_channel_rect(CH(o, D1_TAB_CURSOR), (float)c->x, (float)c->y, 96.0f, 32.0f, 2, 0);
        }
        if (!(in.pressed & 0x2000)) {
            if (!(in.pressed & 0x10000)) return;
            if (!rs_channel_hit(CH(o, D1_TAB_CELL + 0xac * (uint32_t)*cur), in.cur_x - 16, in.cur_y - 16)) return;
        }
        *state = 3;
        gs_play(0, 0x400);
        int32_t *picked = I32(o, D1_TAB_PICKED);
        *picked = *cur;
        rs_channel_rect(CH(o, D1_TAB_HI), (float)t[*picked].x, (float)t[*picked].y, 96.0f, 32.0f, 2, 0);
        rs_channel_tex_id(CH(o, D1_TAB_HI), t[*picked].tex);
        rs_channel_blink(CH(o, D1_TAB_CURSOR), 0, 8);
        rs_channel_fade(CH(o, D1_TAB_HI), 0xffffffffu, 0x808080u, 24.0f);
        rs_channel_fade(CH(o, D1_TAB_CURSOR), 0xffffffu, 0, 24.0f);
        /* fild; fmul qword 16.0 (.rdata 0x52da80); fadd 16.0; stored as a float */
        rs_channel_target(CH(o, D1_TAB_HI), 0.0f, 8.0f, wf32((long double)*picked * 16.0 + 16.0), 0.0f, 0.0f, 0.0f, 2, 0);
        rs_channel_target(CH(o, D1_TAB_CURSOR), 0.0f, 8.0f, wf32((long double)*cur * 16.0 + 16.0), 0.0f, 0.0f, 0.0f, 2, 0);
        for (int i = 0; i < 7; i++)
            if (i < 4) {
                rchannel *c = CH(o, D1_TAB_CELL + 0xac * (uint32_t)i);
                rs_channel_fade(c, 0xffffffu, 0, 16.0f);
                rs_channel_target(c, 0.0f, 8.0f, wf32((long double)i * 16.0 + 16.0), 0.0f, 0.0f, 0.0f, 2, 0);
            }
        *I32(o, D1_TAB_BACK) = *picked;
        *st = t[*cur].state;
        return;
    }
    case 3:
        if (!moved) {
            *state = 4;
            rs_channel_fade(CH(o, D1_TAB_HI), 0xffffffffu, 0, 24.0f);
        }
        return;
    case 4:
        if (*st == 0) *state = 5;
        return;
    case 5:
        rs_channel_fade(CH(o, D1_TAB_HI), 0xffffffu, 0, 32.0f);
        *state = 6;
        return;
    case 6:
        if (!moved) rm_tabs_reset(o);
        return;
    default:
        return;
    }
    /* states 1 / 2, 0x4000: the menu closes (the store precedes the sound) */
    *st = -1;
    gs_play(1, 0x400);
}

/* FUN_0041e650 (thiscall): the tab bar set up — state 0, the cursor back on +0xC, none picked; the pillar-box panels
 * (anchor 573: backbuffer pixels) left 0..fit_x(0, 2) and right fit_x(640, 2) − 0.5 .. + (fit_x(640, 3) − fit_x(640, 2) +
 * 0.5), the backbuffer's height: with rs_aspect_x(0) at least 1.21 (.rdata 0x52dd60; fcomp: NaN takes the narrow
 * panels) texture 30 (u 0..0.16796875 / 0.83203125..1), else 31 (0..0.1015625 / 0.8984375..1); the backdrop 640 × 480
 * (texture 0); the highlight cleared (no texture, black); the cursor and the 7 tabs at (x − 96, y) 96 × 32 (texture 8 /
 * the tab's), white, the cursor's blink off */
uint32_t rm_tabs_reset(void *self)
{
    uint8_t *o = self;
    const rm_tab *t = g_d1.tabs;
    *I32(o, D1_TAB_STATE) = 0;
    *I32(o, D1_TAB_CUR) = RI32(o, D1_TAB_BACK);
    *I32(o, D1_TAB_PICKED) = -1;
    const int wide = rs_aspect_x(0) >= 1.21;   /* fcomp qword: C0 (below or unordered) → narrow */
    const uint32_t bh = g_rd->pp.BackBufferHeight;   /* 0x5da4e4: fild, + 2^32 (.rdata 0x52dd58) if negative */
    rchannel *l = CH(o, D1_TAB_LEFT), *r = CH(o, D1_TAB_RIGHT);
    /* left: h first (fild before the fit), then w = fit_x(0.0, 2, 0) stored as a float */
    {
        const float h = wf32((long double)bh);
        const float w = wf32(rs_fit_x(0.0, 2, 0));
        rs_channel_rect(l, 0.0f, 0.0f, w, h, RCH_UNSCALED, 0);
    }
    rs_channel_uv(l, 0.0f, 0.0f, wide ? 0.16796875f : 0.1015625f, 0.75f);
    rs_channel_mode(l, 0x20001);
    rs_channel_tex_id(l, wide ? 0x1e : 0x1f);
    /* right: h; a = fit_x(640, 3) (stored as a double); w = a − fit_x(640, 2) + 0.5; x = fit_x(640, 2) − 0.5 */
    {
        const float h = wf32((long double)bh);
        volatile double a = rs_fit_x(640.0, 3, 0);
        const float w = wf32((long double)a - (long double)rs_fit_x(640.0, 2, 0) + 0.5);
        const float x = wf32((long double)rs_fit_x(640.0, 2, 0) - 0.5);
        rs_channel_rect(r, x, 0.0f, w, h, RCH_UNSCALED, 0);
    }
    rs_channel_uv(r, wide ? 0.83203125f : 0.8984375f, 0.0f, 1.0f, 0.75f);
    rs_channel_mode(r, 0x20001);
    rs_channel_tex_id(r, wide ? 0x1e : 0x1f);

    rchannel *bg = CH(o, D1_TAB_BG);
    rs_channel_rect(bg, 0.0f, 0.0f, 640.0f, 480.0f, 2, 0);
    rs_channel_uv(bg, 0.0f, 0.0f, 0.625f, 0.9375f);
    rs_channel_mode(bg, 0x20001);
    rs_channel_tex_id(bg, 0);
    rchannel *hi = CH(o, D1_TAB_HI);
    rs_channel_uv(hi, 0.0f, 0.5f, 0.75f, 1.0f);
    rs_channel_mode(hi, 0x24041);
    rs_channel_tex_id(hi, 0xffffffffu);
    rs_channel_colors(hi, 0, 0);
    rchannel *cu = CH(o, D1_TAB_CURSOR);
    const rm_tab *c = &t[RI32(o, D1_TAB_CUR)];
    rs_channel_rect(cu, (float)add32(c->x, -96), (float)c->y, 96.0f, 32.0f, 2, 0);
    rs_channel_uv(cu, 0.0f, 0.0f, 0.75f, 0.5f);
    rs_channel_mode(cu, 0x24041);
    rs_channel_tex_id(cu, 8);
    rs_channel_colors(cu, 0xffffffffu, 0);
    rs_channel_blink(cu, 0, 8);
    uint32_t ret = 0;
    for (int i = 0; i < 7; i++) {
        rchannel *e = CH(o, D1_TAB_CELL + 0xac * (uint32_t)i);
        rs_channel_rect(e, (float)add32(t[i].x, -96), (float)t[i].y, 96.0f, 32.0f, 2, 0);
        rs_channel_uv(e, 0.0f, 0.0f, 0.75f, 0.5f);
        rs_channel_mode(e, 0x24041);
        rs_channel_tex_id(e, t[i].tex);
        ret = rs_channel_colors(e, 0xffffffffu, 0);
    }
    return ret;
}

/* FUN_0041f1d0 (thiscall, ret 4): the cursor's tab cell — (x, y) of its record, 96 × 32 */
float *rm_tabs_rect(const void *self, float *out)
{
    const rm_tab *c = &g_d1.tabs[RI32(self, D1_TAB_CUR)];
    out[0] = (float)c->x;
    out[1] = (float)c->y;
    out[2] = 96.0f;
    out[3] = 32.0f;
    return out;
}

/* ============================== the save list ============================== */

static const char s_save_fmt[] = "ys6_%02d.nacci";   /* .rdata 0x52eb98 */

/* a slot's summary refreshed: the file page × 8 + i read (the gate: 0x43c740 → +0x74 the status), the text at +0x44 copied
 * to +0x78 (retail's byte loop, NUL included) and its substitutions applied (0x447270, 0x30 bytes).
 * REVIEW: rmenu.h's rm_saveinfo names +0x3B..+0x74 `time`; +0x44 is the place / message text 0x43c740 writes */
static void save_info(int32_t (*info)(const char *, rm_saveinfo *), int32_t i, int32_t page)
{
    char buf[260];
    rm_saveinfo *s = &g_rm_saves[i];
    sprintf(buf, s_save_fmt, add32(i, (int32_t)((uint32_t)page * 8u)));
    s->status = info(buf, s);
    char *src = (char *)s + 0x44;   /* dst = src + 0x34 */
    char ch;
    do {
        ch = *src;
        src[0x34] = ch;
        src++;
    } while (ch);
    str_subst_apply((char *)s + 0x78, 0x30);
}

/* the page tab's texture: u 48 i .. 48 i + 48 pixels of 512 (.rdata 0x52dd10, 1/512); v 0.875..0.9375 the open page,
 * 0.9375..1 the others (each product stored as a float; exact) */
static void page_uv(void *o, int32_t i, int open)
{
    const int32_t u = (int32_t)((uint32_t)i * 48u);
    const float u1 = wf32((long double)add32(u, 48) * 0.001953125);
    const float u0 = wf32(0.001953125 * (long double)u);
    if (open) rs_channel_uv(CH(o, D1_SAV_PAGE_CH + 0xac * (uint32_t)i), u0, 0.875f, u1, 0.9375f);
    else rs_channel_uv(CH(o, D1_SAV_PAGE_CH + 0xac * (uint32_t)i), u0, 0.9375f, u1, 1.0f);
}

static void saves_fade(void *o, uint32_t color)
{
    rs_channel_fade(CH(o, D1_SAV_FRAME), color, 0, 16.0f);
    for (int i = 0; i < 8; i++) rs_channel_fade(CH(o, D1_SAV_PAGE_CH + 0xac * (uint32_t)i), color, 0, 16.0f);
    for (int i = 0; i < 8; i++) rs_channel_fade(CH(o, D1_SAV_ROW_CH + 0xac * (uint32_t)i), color, 0, 16.0f);
}

/* a slot picked: state 2, sound 0, all faded grey, the cursor's blink off, the slot white */
static void saves_pick(void *o)
{
    *I32(o, D1_SAV_STATE) = 2;
    gs_play(0, 0x400);
    saves_fade(o, 0xff808080u);
    rs_channel_blink(CH(o, D1_SAV_CURSOR), 0, 8);
    rs_channel_colors(CH(o, D1_SAV_ROW_CH + 0xac * (uint32_t)RI32(o, D1_SAV_SEL)), 0xffffffffu, 0);
}

/* FUN_0041dc20 (thiscall, ret 0x38): the save list's step (*st 17 save, 19 load, 21 delete; else the input cleared).
 * moved: any of its 18 channels moving. 0: on 17 / 19 / 21 state 1, everything fades in. 1: 0x4000 backs out (sound 1;
 * from save / delete the menu closes (*st −1), from load back to the tab bar (*st 0) with the list set up again); the
 * slot by the repeat's y (mod 8), unchanged: the page by its x; a moved mouse over a slot takes it; 0x10000 over a page
 * tab takes it; the wheel steps the slot (−sign) and warps the cursor to (584, 44 slot + 122) (0x434c00); a new page:
 * sound 3, its 8 summaries read, the page tabs' textures swapped; a new slot: sound 3, the cursor there; 0x2000 (or
 * 0x10000 on the slot): load / delete need a good file (status 1: picked, *st 20 / 22; else sound 2); save: picked, a
 * good file asks first (*st 18), else 0x577d03 = page × 8 + slot and the game is saved (0x43c3d0). 2: settled → 3.
 * 3: on 17 / 19 / 21 and settled: set up again (0x41d300(0)), state 1, faded in */
void rm_saves_update(void *self, ginput in, int32_t *st)
{
    uint8_t *o = self;
    const d1_calls *c = &g_d1_calls;
    int32_t *state = I32(o, D1_SAV_STATE), *page = I32(o, D1_SAV_PAGE), *sel = I32(o, D1_SAV_SEL);
    {
        const int32_t s = *st;
        if (s != 17 && s != 19 && s != 21) memset(&in, 0, sizeof in);
    }
    uint8_t moved = rs_channel_step(CH(o, D1_SAV_FRAME)) != 0;
    if (rs_channel_step(CH(o, D1_SAV_CURSOR))) moved = 1;
    for (int i = 0; i < 8; i++)
        if (rs_channel_step(CH(o, D1_SAV_PAGE_CH + 0xac * (uint32_t)i))) moved = 1;
    for (int i = 0; i < 8; i++)
        if (rs_channel_step(CH(o, D1_SAV_ROW_CH + 0xac * (uint32_t)i))) moved = 1;
    switch ((uint32_t)*state) {
    case 0: {
        const int32_t s = *st;
        if (s == 17 || s == 19 || s == 21) {
            *state = 1;
            saves_fade(o, 0xffffffffu);
        }
        return;
    }
    case 1: {
        if (in.pressed & 0x4000) {
            gs_play(1, 0x400);
            if (*st == 17 || *st == 21) *st = -1;
            else {
                *st = 0;
                rm_saves_reset(o, 0);
            }
            return;
        }
        const int32_t old_sel = *sel, old_page = *page;
        *sel = add32(add32(in.rep_y, old_sel), 8) % 8;
        if (old_sel == *sel) *page = add32(add32(old_page, in.rep_x), 8) % 8;
        if (*g_d1.moved) {
            for (int i = 0; i < 8; i++)
                if (rs_channel_hit(CH(o, D1_SAV_ROW_CH + 0xac * (uint32_t)i), in.cur_x - 16, in.cur_y - 16)) {
                    *sel = i;
                    break;
                }
        }
        if (in.pressed & 0x10000) {
            for (int i = 0; i < 8; i++)
                if (rs_channel_hit(CH(o, D1_SAV_PAGE_CH + 0xac * (uint32_t)i), in.cur_x - 16, in.cur_y - 16)) {
                    *page = i;
                    break;
                }
        }
        {   /* the wheel: |w| (neg; cmp: INT_MIN stays), the slot − w / |w| */
            const int32_t w = in.wheel;
            int32_t a = (int32_t)(0u - (uint32_t)w);
            if (a < w) a = w;
            if (a != 0) {
                *sel = add32(add32(*sel, -(w / a)), 8) % 8;
                c->cursor_to(g_d1.cursor, 584, add32((int32_t)((uint32_t)*sel * 44u), 122), 0, 0);
            }
        }
        if (old_page != *page) {
            gs_play(3, 0x400);
            for (int i = 0; i < 8; i++) save_info(c->info_page, i, *page);   /* the page re-read per slot */
            page_uv(o, *page, 1);
            page_uv(o, old_page, 0);
        }
        if (old_sel != *sel) {
            gs_play(3, 0x400);
            rs_channel_rect(CH(o, D1_SAV_CURSOR), 120.0f, (float)add32((int32_t)((uint32_t)*sel * 44u), 82), 464.0f, 40.0f,
                            2, 0);
        }
        if (!(in.pressed & 0x2000)) {
            if (!(in.pressed & 0x10000)) return;
            if (!rs_channel_hit(CH(o, D1_SAV_ROW_CH + 0xac * (uint32_t)*sel), in.cur_x - 16, in.cur_y - 16)) return;
        }
        const int32_t s = *st;
        if (s == 19) {
            if (g_rm_saves[*sel].status == 1) {
                saves_pick(o);
                *st = 20;
                return;
            }
        } else if (s == 17) {
            saves_pick(o);
            if (g_rm_saves[*sel].status == 1) *st = 18;
            else {
                char buf[260];
                sprintf(buf, s_save_fmt, add32(*sel, (int32_t)((uint32_t)*page * 8u)));
                *g_d1.save_slot = (uint8_t)((uint8_t)*page * 8u + (uint8_t)*sel);   /* byte adds */
                c->save(buf);
            }
            return;
        } else {
            if (s != 21) return;
            if (g_rm_saves[*sel].status == 1) {
                saves_pick(o);
                *st = 22;
                return;
            }
        }
        gs_play(2, 0x400);   /* load / delete on an empty or broken file */
        return;
    }
    case 2:
        if (!moved) *state = 3;
        return;
    case 3: {
        const int32_t s = *st;
        if ((s == 17 || s == 19 || s == 21) && !moved) {
            rm_saves_reset(o, 0);
            *state = 1;
            saves_fade(o, 0xffffffffu);
        }
        return;
    }
    default:
        return;
    }
}

/* FUN_0041d300 (thiscall, ret 4): the save list set up — from_slot 1: the page and slot from 0x577d03 (>> 3, & 7);
 * state 0; the frame (96, 72) 512 × 368, the cursor on the slot (120, 44 slot + 82) 464 × 40 blinking, the 8 page tabs
 * (160 + 50 i, 44) 48 × 32, the 8 slots (120, 82 + 44 i) 464 × 40 (all texture 17, mode 0x24041), each slot's summary
 * read; all grey (0xff808080). EAX: the last 0x4247c0's */
uint32_t rm_saves_reset(void *self, uint8_t from_slot)
{
    uint8_t *o = self;
    const d1_calls *c = &g_d1_calls;
    int32_t *page = I32(o, D1_SAV_PAGE), *sel = I32(o, D1_SAV_SEL);
    if (from_slot == 1) {
        *page = *g_d1.save_slot >> 3;
        *sel = *g_d1.save_slot % 8;
    }
    *I32(o, D1_SAV_STATE) = 0;
    rchannel *fr = CH(o, D1_SAV_FRAME);
    rs_channel_rect(fr, 96.0f, 72.0f, 512.0f, 368.0f, 2, 0);
    rs_channel_mode(fr, 0x24041);
    rs_channel_tex_id(fr, 0x11);
    rs_channel_uv(fr, 0.0f, 0.0f, 1.0f, 0.71875f);
    rchannel *cu = CH(o, D1_SAV_CURSOR);
    rs_channel_rect(cu, 120.0f, (float)add32((int32_t)((uint32_t)*sel * 44u), 82), 464.0f, 40.0f, 2, 0);
    rs_channel_mode(cu, 0x24041);
    rs_channel_tex_id(cu, 0x11);
    rs_channel_uv(cu, 0.0f, 0.796875f, 0.90625f, 0.875f);
    rs_channel_blink(cu, 1, 8);
    for (int32_t i = 0, x = 160; x < 560; i++, x += 50) {
        rchannel *e = CH(o, D1_SAV_PAGE_CH + 0xac * (uint32_t)i);
        rs_channel_rect(e, (float)x, 44.0f, 48.0f, 32.0f, 2, 0);
        rs_channel_mode(e, 0x24041);
        rs_channel_tex_id(e, 0x11);
        page_uv(o, i, i == *page);
    }
    for (int32_t i = 0, y = 82; y < 434; i++, y += 44) {
        rchannel *e = CH(o, D1_SAV_ROW_CH + 0xac * (uint32_t)i);
        rs_channel_rect(e, 120.0f, (float)y, 464.0f, 40.0f, 2, 0);
        rs_channel_mode(e, 0x24041);
        rs_channel_tex_id(e, 0x11);
        rs_channel_uv(e, 0.0f, 0.71875f, 0.90625f, 0.796875f);
        save_info(c->info_reset, i, *page);
    }
    uint32_t ret = rs_channel_colors(fr, 0xff808080u, 0);
    for (int i = 0; i < 8; i++) ret = rs_channel_colors(CH(o, D1_SAV_PAGE_CH + 0xac * (uint32_t)i), 0xff808080u, 0);
    for (int i = 0; i < 8; i++) ret = rs_channel_colors(CH(o, D1_SAV_ROW_CH + 0xac * (uint32_t)i), 0xff808080u, 0);
    return ret;
}

/* FUN_0041d1a0 (thiscall, ret 4): the picked file's name, ys6_%02d.nacci of page × 8 + slot */
int rm_save_name(const void *self, char *buf)
{
    return sprintf(buf, s_save_fmt, add32(RI32(self, D1_SAV_SEL), (int32_t)((uint32_t)RI32(self, D1_SAV_PAGE) * 8u)));
}

/* FUN_0041e510 (thiscall, ret 4): the slot's rectangle (120, 44 slot + 82) 464 × 40 */
float *rm_save_rect(const void *self, float *out)
{
    out[0] = 120.0f;
    out[1] = (float)add32((int32_t)((uint32_t)RI32(self, D1_SAV_SEL) * 44u), 82);
    out[2] = 464.0f;
    out[3] = 40.0f;
    return out;
}

/* ============================== the status panel ============================== */

/* the slider's knob placed: x + ftol(118 × value / max) (fild; fidiv dword), y; 10 × 32 */
static int32_t slider_knob(rm_slider *s)
{
    const float y = (float)s->y;
    const int32_t dx = crt_ftol((long double)(int32_t)((uint32_t)s->value * 118u) / (long double)s->max);
    return rs_channel_rect(&s->knob, (float)add32(s->x, dx), y, 10.0f, 32.0f, 2, 0);
}

/* the brightness from a slider value: ≤ 512: v / 512 × 0.5 + 0.5, else (v − 512) / 512 + 1 (.rdata 0x52dd10 1/512,
 * 0x52dab8 0.5, 0x52c080 1.0; qword operands), stored as a float, into the gamma (0x5da358); 0x4d7c40(1) */
static void slider_gamma(int32_t v)
{
    float f;
    if (v > 512) f = wf32((long double)(v - 512) * 0.001953125 + 1.0);
    else f = wf32((long double)v * 0.001953125 * 0.5 + 0.5);
    g_rd->cfg.gamma = f;
    rd_gamma(1);
}

/* FUN_0041f340 (thiscall, ret 0x38): a slider's step. Live (*st == id): the knob's / bar's lit textures; else the input
 * cleared and the dim ones. 0x4000: back to the panel (*st 24, sound 1). Else: 0x10000 held over the knob (0x424940 at
 * the cursor − 16) grabs it (grab = knob x − cursor x), released lets go; held and the mouse moved: value =
 * ftol((grab + cursor x − x) × max / 118) (.rdata 0x52ec68 118.0); without 0x1000 held or the mouse steering, the
 * direction's left (2) / right (4) step it by max / 128 (truncated); clamped to 0..max; changed: the knob placed, then
 * 25 the music volume (0x4d56f0), 26 the sound effects' (0x4d5720), 27 the brightness */
void rm_slider_update(rm_slider *s, ginput in, int32_t *st)
{
    const d1_calls *c = &g_d1_calls;
    if (*st == s->id) {
        rs_channel_uv(&s->knob, 0.01953125f, 0.75f, 0.0390625f, 0.875f);
        rs_channel_uv(&s->bar, 0.75f, 0.875f, 1.0f, 1.0f);
    } else {
        memset(&in, 0, sizeof in);
        rs_channel_uv(&s->knob, 0.0f, 0.75f, 0.01953125f, 0.875f);
        rs_channel_uv(&s->bar, 0.5f, 0.875f, 0.75f, 1.0f);
    }
    if (in.pressed & 0x4000) {
        *st = 24;
        gs_play(1, 0x400);
        return;
    }
    const int32_t old = s->value;
    if (in.held & 0x10000) {
        if (rs_channel_hit(&s->knob, in.cur_x - 16, in.cur_y - 16)) {
            s->drag = 1;
            s->grab = wf32((long double)s->knob.x - (long double)in.cur_x);   /* fld; fisub; fstp dword */
        }
    } else s->drag = 0;
    if (s->drag && *g_d1.moved)   /* fld grab; fiadd cur_x; fisub x; fimul max; fdiv qword 118; ftol */
        s->value = crt_ftol(((long double)s->grab + (long double)in.cur_x - (long double)s->x) * (long double)s->max / 118.0);
    if (!(in.held & 0x1000) && !*g_d1.mouse) {
        const uint8_t dir = (uint8_t)in.dir;   /* the byte */
        if (dir & 2) s->value = add32(s->value, -(s->max / 128));
        if (dir & 4) s->value = add32(s->value, s->max / 128);
    }
    if (s->value < 0) s->value = 0;
    if (s->max < s->value) s->value = s->max;
    if (old == s->value) return;
    slider_knob(s);
    if (s->id == 25) c->vol_music(s->value);
    if (s->id == 26) c->vol_se(s->value);
    if (s->id == 27) slider_gamma(s->value);
}

/* FUN_0041f5e0 (thiscall): a slider back to its default — 25 / 26 the maximum (and the volume set), 27 half of it (the
 * brightness set); the knob placed (EAX 0x424630's) */
int32_t rm_slider_default(rm_slider *s)
{
    const d1_calls *c = &g_d1_calls;
    if (s->id == 25) {
        const int32_t v = s->max;
        s->value = v;
        c->dflt_music(v);
    }
    if (s->id == 26) {
        const int32_t v = s->max;
        s->value = v;
        c->dflt_se(v);
    }
    if (s->id == 27) {
        const int32_t v = s->max / 2;
        s->value = v;
        slider_gamma(v);
    }
    return slider_knob(s);
}

/* FUN_0041b940 (thiscall, ret 0x38): the status panel's step. First the 3 sliders and the 2 pickers (0x41aea0) with the
 * input as given; then the input cleared unless *st is 24 / 30. moved: the frame, the cursor, the dialog or a row moving.
 * 0: on 24 / 30 state 1, the rows fade in, +0x8C4 = *st. 1: 0x4000: sound 1, from 30 the menu closes (*st −1), else back
 * to the tab bar (*st 0, the panel set up again 0x41b4e0); the row by the repeat's y (mod 8), a moved mouse over a row
 * takes it; a new row: sound 3, the cursor on it (row 3: 112 wide); 0x2000 (or 0x10000 on the row): rows 0 / 1 / 2 / 6 /
 * 7 set *st 25..29, sound 0; row 4 / 5: the dialog (texture 25 / 26) fades in, state 4; row 3: the sliders' defaults;
 * else state 2, the rows grey, the row white-specular. 2: settled → 3, the row fades in and takes its picked texture
 * (.rdata 0x52ead0: u 256 + x .. 512 + x of 512, v y .. y + 32 of 256). 3: on 24 / 30 the panel set up again, the rows
 * white, *st = +0x8C4. 4: 0x16000 pressed and settled: state 3, sound 1, the dialog fades out */
void rm_status_update(void *self, ginput in, int32_t *st)
{
    uint8_t *o = self;
    const d1_calls *c = &g_d1_calls;
    rm_slider *sl = (rm_slider *)(o + D1_ST_SLIDER);
    int32_t *state = I32(o, D1_ST_STATE), *sel = I32(o, D1_ST_SEL);
    rchannel *dlg = CH(o, D1_ST_DIALOG);
    rm_slider_update(&sl[0], in, st);
    rm_slider_update(&sl[1], in, st);
    rm_slider_update(&sl[2], in, st);
    c->pick_a(o + D1_ST_PICK_A, in, st);
    c->pick_b(o + D1_ST_PICK_B, in, st);
    if (*st != 24 && *st != 30) memset(&in, 0, sizeof in);
    uint8_t moved = rs_channel_step(CH(o, D1_ST_FRAME)) != 0;
    if (rs_channel_step(CH(o, D1_ST_CURSOR))) moved = 1;
    if (rs_channel_step(dlg)) moved = 1;
    for (int i = 0; i < 8; i++)
        if (rs_channel_step(CH(o, D1_ST_ROW + 0xac * (uint32_t)i))) moved = 1;
    switch ((uint32_t)*state) {
    case 0:
        if (*st == 24 || *st == 30) {
            *state = 1;
            for (int i = 0; i < 8; i++) rs_channel_fade(CH(o, D1_ST_ROW + 0xac * (uint32_t)i), 0xffffffffu, 0, 16.0f);
            *I32(o, D1_ST_PREV) = *st;
        }
        return;
    case 1: {
        if (in.pressed & 0x4000) {
            gs_play(1, 0x400);
            if (*st == 30) *st = -1;
            else {
                *st = 0;
                c->st_reset_esc(o);
            }
            return;
        }
        const int32_t old = *sel;
        *sel = add32(add32(old, in.rep_y), 8) % 8;
        if (*g_d1.moved) {
            for (int i = 0; i < 8; i++)
                if (rs_channel_hit(CH(o, D1_ST_ROW + 0xac * (uint32_t)i), in.cur_x - 16, in.cur_y - 16)) {
                    *sel = i;
                    break;
                }
        }
        if (old != *sel) {
            gs_play(3, 0x400);
            const rchannel *r = CH(o, D1_ST_ROW + 0xac * (uint32_t)*sel);
            rs_channel_rect(CH(o, D1_ST_CURSOR), r->x, r->y, *sel == 3 ? 112.0f : r->w, r->h, 2, 0);   /* .rdata 0x52eb28 */
        }
        if (!(in.pressed & 0x2000)) {
            if (!(in.pressed & 0x10000)) return;
            if (!rs_channel_hit(CH(o, D1_ST_ROW + 0xac * (uint32_t)*sel), in.cur_x - 16, in.cur_y - 16)) return;
        }
        switch (*sel) {
        case 0: *st = 25; break;
        case 1: *st = 26; break;
        case 2: *st = 27; break;
        case 6: *st = 28; break;
        case 7: *st = 29; break;
        default: break;
        }
        gs_play(0, 0x400);
        switch (*sel) {
        case 4:
            rs_channel_tex_id(dlg, 0x19);
            rs_channel_fade(dlg, 0xffffffffu, 0, 24.0f);
            *state = 4;
            return;
        case 5:
            rs_channel_tex_id(dlg, 0x1a);
            rs_channel_fade(dlg, 0xffffffffu, 0, 24.0f);
            *state = 4;
            return;
        case 3:
            rm_slider_default(&sl[0]);
            rm_slider_default(&sl[1]);
            rm_slider_default(&sl[2]);
            return;
        default:
            *state = 2;
            for (int i = 0; i < 8; i++) rs_channel_fade(CH(o, D1_ST_ROW + 0xac * (uint32_t)i), 0xff808080u, 0, 32.0f);
            rs_channel_fade(CH(o, D1_ST_ROW + 0xac * (uint32_t)*sel), 0xffffffffu, 0x808080u, 32.0f);
            return;
        }
    }
    case 2: {
        if (moved) return;
        *state = 3;
        rs_channel_fade(CH(o, D1_ST_ROW + 0xac * (uint32_t)*sel), 0xffffffffu, 0, 16.0f);
        const int32_t i = *sel;
        const int32_t u = g_d1.row_uv[i][0], v = g_d1.row_uv[i][1];
        /* .rdata 0x52d060 (1/256), 0x52dd10 (1/512), qword; each stored as a float (in retail's order: v1, u1, v0, u0) */
        const float v1 = wf32((long double)add32(v, 32) * 0.00390625);
        const float u1 = wf32((long double)add32(u, 512) * 0.001953125);
        const float v0 = wf32(0.00390625 * (long double)v);
        const float u0 = wf32(0.001953125 * (long double)add32(u, 256));
        rs_channel_uv(CH(o, D1_ST_ROW + 0xac * (uint32_t)i), u0, v0, u1, v1);
        return;
    }
    case 3:
        if (*st == 24 || *st == 30) {
            c->st_reset_back(o);
            for (int i = 0; i < 8; i++) rs_channel_colors(CH(o, D1_ST_ROW + 0xac * (uint32_t)i), 0xffffffffu, 0);
            *st = RI32(o, D1_ST_PREV);
        }
        return;
    case 4:
        if ((in.pressed & 0x16000) && !moved) {
            *state = 3;
            gs_play(1, 0x400);
            rs_channel_fade(dlg, 0, 0x808080u, 32.0f);
        }
        return;
    default:
        return;
    }
}

/* FUN_0041bf20 (thiscall, ret 8): a rectangle for the frame's pointer: 25..27 the slider's knob, x + 10 (.rdata 0x52eb30
 * qword; stored as a float, the rest copied as dwords); 28 / 29 the picker's choice channel, y + 2 (0x52e900); else the
 * row's */
float *rm_status_rect(const void *self, float *out, int32_t id)
{
    const uint8_t *o = self;
    const rchannel *r;
    switch (id) {
    case 25: case 26: case 27: {
        r = &((const rm_slider *)(o + D1_ST_SLIDER))[id - 25].knob;
        memcpy(out, r, 16);
        out[0] = wf32((long double)r->x + 10.0);
        return out;
    }
    case 28:
        r = (const rchannel *)(o + D1_ST_PICK_A + D1_PICK_CH + 0xac * (uint32_t)RI32(o, D1_ST_PICK_A));
        goto pick;
    case 29:
        r = (const rchannel *)(o + D1_ST_PICK_B + D1_PICK_CH + 0xac * (uint32_t)RI32(o, D1_ST_PICK_B));
    pick:
        memcpy(out, r, 16);
        out[1] = wf32((long double)r->y + 2.0);
        return out;
    default:
        r = (const rchannel *)(o + D1_ST_ROW + 0xac * (uint32_t)RI32(o, D1_ST_SEL));
        memcpy(out, r, 16);
        return out;
    }
}

/* ============================== the item description bar ============================== */

/* the sword's level and attack into the price box's corners: level 11 "Lv.Max" (.rdata 0x52db38) else "LV.%2d"
 * (0x52e91c); "STR+%3d" (0x52db20) of ftol((float) floor(atk)) (_floor 0x4fa5a0: a double, stored as a float) */
static void sword_text(rm_infobar *b, uint32_t v)
{
    if (v > 2) return;
    const int32_t lv = g_ps->equip.sword[v].level;
    if (lv == 11) sprintf(b->top, "Lv.Max");
    else sprintf(b->top, "LV.%2d", lv);
    sprintf(b->bottom, "STR+%3d", crt_ftol(wf32(floor((double)g_ps->equip.sword[v].atk))));
}

/* FUN_00417570 (thiscall, ret 0x1c): the description bar for the menu state st: the price box stepped (0x424ee0, result
 * unread); the description, price and corner texts (and +0x1D8 / +0x1F8) cleared; then by st — the tab bar and the
 * save / load / delete / status states: the open tab's description, no item (0x416f50(−1)); 23 "Delete this data?";
 * 1 (the equipment slots): the slot's description and the worn item (0 sword, 1 shield, 2 armour, 3..7 an accessory,
 * 8 +0x54; past 8: none); 2..4 / 5..9 / 10..14 the slot's description, 15 / 16 the tab's, and the grid item it_a / it_b /
 * it_c / it_d when held (count ≥ 0). A sword (id 0..2) adds its level and attack. EAX: 0x416f50's */
int32_t rm_infobar_update(rm_infobar *b, int32_t st, int32_t tab, int32_t eq, uint32_t it_a, uint32_t it_b,
                          uint32_t it_c, uint32_t it_d)
{
    const d1_calls *c = &g_d1_calls;
    char *raw = (char *)b;
    uint32_t v = 0xffffffffu, it;
    rs_channel_step(&b->box);
    b->desc[0] = 0;
    raw[0x1d8] = 0;
    raw[0x1f8] = 0;
    b->price[0] = 0;
    b->top[0] = 0;
    b->bottom[0] = 0;
    switch ((uint32_t)st) {   /* ja 30: the default */
    case 0: case 17: case 18: case 19: case 20: case 21: case 22: case 24: case 25: case 26: case 27: case 28: case 29:
    case 30:
        sprintf(b->desc, "%s", g_d1.tab_desc[tab]);
        return c->bar_tab(b, -1);
    case 23:
        sprintf(b->desc, "Delete this data?");   /* .rdata 0x52e924 (as the format) */
        return c->bar_del(b, -1);
    case 1:
        sprintf(b->desc, "%s", g_d1.equip_desc[eq]);
        switch ((uint32_t)eq) {
        case 0: v = (uint32_t)g_ps->sword; break;   /* 0x579c48 */
        case 1: v = (uint32_t)g_ps->shield; break;  /* 0x579c50 */
        case 2: v = (uint32_t)g_ps->armor; break;   /* 0x579c4c */
        case 3: case 4: case 5: case 6: case 7:
            v = (uint32_t)g_ps->equip.acc[eq - 3]; break;   /* [eq × 4 + 0x579a04] */
        case 8: v = (uint32_t)g_ps->equip.active; break;   /* 0x579a24 */
        default: return c->bar_item(b, (int32_t)v);
        }
        sword_text(b, v);
        return c->bar_item(b, (int32_t)v);
    case 2: case 3: case 4:
        sprintf(b->desc, "%s", g_d1.equip_desc[eq]);
        it = it_a;
        break;
    case 5: case 6: case 7: case 8: case 9:
        sprintf(b->desc, "%s", g_d1.equip_desc[eq]);
        it = it_b;
        break;
    case 10: case 11: case 12: case 13: case 14:
        sprintf(b->desc, "%s", g_d1.equip_desc[eq]);
        it = it_c;
        break;
    case 15: case 16:
        sprintf(b->desc, "%s", g_d1.tab_desc[tab]);
        it = it_d;
        break;
    default:
        return c->bar_item(b, (int32_t)v);
    }
    if (it != 0xffffffffu && g_ps->count[it] >= 0) {   /* [it × 4 + 0x579ac8], signed */
        v = it;
        sword_text(b, v);
    }
    return c->bar_item(b, (int32_t)v);
}
