/* gshopp.c — the item shop's panel updates / resets / getters. See gshopp.h. x87: every float argument is retail's
 * dword store of the expression (wf32); sums and products are long double (retail's st at the thread's precision; the
 * same control word under rhost). Integer sums that may wrap go through add32. */
#include "gshopp.h"
#include <stdio.h>
#include <string.h>
#include "crt.h"
#include "genemy_c.h"
#include "gsound.h"
#include "strutil.h"

static inline float wf32(long double x) { volatile float v = (float)x; return v; }
static inline int32_t add32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }
static inline rchannel *CH(void *o, uint32_t off) { return (rchannel *)((uint8_t *)o + off); }
static inline int32_t *I32(void *o, uint32_t off) { return (int32_t *)((uint8_t *)o + off); }
static inline rchannel *CHN(void *o, uint32_t off, int32_t i) { return (rchannel *)((uint8_t *)o + off + 0xac * (uint32_t)i); }
/* pstate.count[id] (0x579ac8 + 4·id), indexed unchecked as retail */
static inline int32_t *cnt(int32_t id) { return (int32_t *)((uint8_t *)g_ps + 0xf8 + 4 * id); }
/* the signed remainder retail's `and 80000001h; jns; dec; or −2; inc` computes */
static inline int32_t next2(int32_t v) { return add32(v, 1) % 2; }

/* the port's own build: placeholders (rhost binds retail's) */
static int32_t s_moved, s_mouse;
static uint8_t s_cursor[0x60];
static IDirect3DBaseTexture9 *s_icons[0x100];
static rm_cslot s_cells12[12];
static void *s_shop_live[1];
static void *const *s_shop_wnd = s_shop_live;
sp_refs g_sp = { &s_moved, &s_mouse, s_cursor, s_icons, s_cells12, &s_shop_wnd };
/* PORT-DEBT(shop2-calls, stub, 0x434c00): the cursor warp is not ported — the port's own build does nothing there */
static int32_t no_warp(void *c, int32_t x, int32_t y, int32_t a, int32_t b) { (void)c; (void)x; (void)y; (void)a; (void)b; return 0; }
sp_calls g_sp_calls = { no_warp };

#define WHITE 0xffffffffu
#define GREY 0xff707070u
#define DARK 0xff303030u

/* ============================== the quantity box ============================== */

/* FUN_004201c0 (thiscall, ret 0xc): the box's colours — white (on) or 0 on the box, the cursor and the two buttons, with
 * st 5 the arrows too; set (rs_channel_colors) or faded at 64 (fade) */
void sh_qty_tint(void *self, int32_t st, uint8_t on, uint8_t fade)
{
    uint8_t *o = self;
    const uint32_t c = on ? WHITE : 0;   /* movzx; neg; sbb */
    if (fade) {
        rs_channel_fade(CH(o, SPQ_BOX), c, 0, 64.0f);
        rs_channel_fade(CH(o, SPQ_CURSOR), c, 0, 64.0f);
        rs_channel_fade(CHN(o, SPQ_BTN, 0), c, 0, 64.0f);
        rs_channel_fade(CHN(o, SPQ_BTN, 1), c, 0, 64.0f);
    } else {
        rs_channel_colors(CH(o, SPQ_BOX), c, 0);
        rs_channel_colors(CH(o, SPQ_CURSOR), c, 0);
        rs_channel_colors(CHN(o, SPQ_BTN, 0), c, 0);
        rs_channel_colors(CHN(o, SPQ_BTN, 1), c, 0);
    }
    if (st != 5) return;
    if (fade) {
        rs_channel_fade(CH(o, SPQ_INC), c, 0, 64.0f);
        rs_channel_fade(CH(o, SPQ_DEC), c, 0, 64.0f);
    } else {
        rs_channel_colors(CH(o, SPQ_INC), c, 0);
        rs_channel_colors(CH(o, SPQ_DEC), c, 0);
    }
}

/* FUN_00420330 (thiscall): the box set up — state 0; the six channels' colours 0, 0; each render mode 0x24041 and sprite
 * texture 13 with its rectangle of the sheet: the box (none: its uv comes with the opening), the cursor (0, 0.9140625,
 * 0.2734375, 1; blinking at rate 8), the buttons (0.2734375, 0.9375, 0.5234375, 1) / (0.5234375, 0.9375, 0.7734375, 1),
 * the arrows (0.7734375, 0.9375, 0.8984375, 0.96875) / (0.7734375, 0.96875, 0.8984375, 1) */
void sh_qty_reset(void *self)
{
    uint8_t *o = self;
    rchannel *box = CH(o, SPQ_BOX), *cur = CH(o, SPQ_CURSOR), *b0 = CHN(o, SPQ_BTN, 0), *b1 = CHN(o, SPQ_BTN, 1);
    rchannel *inc = CH(o, SPQ_INC), *dec = CH(o, SPQ_DEC);
    *I32(o, SPQ_STATE) = 0;
    rs_channel_colors(box, 0, 0);
    rs_channel_colors(cur, 0, 0);
    rs_channel_colors(b0, 0, 0);
    rs_channel_colors(b1, 0, 0);
    rs_channel_colors(inc, 0, 0);
    rs_channel_colors(dec, 0, 0);
    rs_channel_mode(box, 0x24041u);
    rs_channel_tex_id(box, 13);
    rs_channel_mode(cur, 0x24041u);
    rs_channel_tex_id(cur, 13);
    rs_channel_uv(cur, 0.0f, 0.9140625f, 0.2734375f, 1.0f);
    rs_channel_blink(cur, 1, 8);
    rs_channel_mode(b0, 0x24041u);
    rs_channel_tex_id(b0, 13);
    rs_channel_uv(b0, 0.2734375f, 0.9375f, 0.5234375f, 1.0f);
    rs_channel_mode(b1, 0x24041u);
    rs_channel_tex_id(b1, 13);
    rs_channel_uv(b1, 0.5234375f, 0.9375f, 0.7734375f, 1.0f);
    rs_channel_mode(inc, 0x24041u);
    rs_channel_tex_id(inc, 13);
    rs_channel_uv(inc, 0.7734375f, 0.9375f, 0.8984375f, 0.96875f);
    rs_channel_mode(dec, 0x24041u);
    rs_channel_tex_id(dec, 13);
    rs_channel_uv(dec, 0.7734375f, 0.96875f, 0.8984375f, 1.0f);
}

/* the 70 × 22 cursor centred on a button: y − (22 − h)·0.5, x − 0.5·(70 − w) (qword 22 / 0.5 / 70, dword temporaries;
 * y computed first) */
static void qty_cursor(uint8_t *o, uint32_t btn_off, uint32_t cur_off)
{
    const rchannel *b = CHN(o, btn_off, *I32(o, SPQ_SEL));
    const float y = wf32((long double)b->y - (22.0L - b->h) * 0.5L);
    const float x = wf32((long double)b->x - 0.5L * (70.0L - b->w));
    rs_channel_rect(CH(o, cur_off), x, y, 70.0f, 22.0f, 2, 0);
}

/* FUN_00420520 (thiscall, ret 0x44): the quantity box's step. Unless st is 5 / 6 the input is cleared. moved: any of its
 * six channels moving (0x424ee0 on each, in order). pos: the list cursor row's rectangle (the list's row +0x6C0 + 0xAC ×
 * sel); item / stock: the list entry's id and &stock (sh_entry). 0: (x, y) = ftol(pos.x − 17), ftol(pos.y − 21) (qword
 * constants); st 5 (buy how many): state 1, the colours faded in (0x4201c0 with the re-read st), button 0, quantity 1,
 * the item kept, the most gold / price (idiv: a price 0 faults) or the stock if lower; the box 256 × 120 (uv 0..0.46875),
 * the buttons at (x + 40 / x + 152, y + 97), the arrows at (x + 104, y + 66 / y + 74), the cursor; st 6 (confirm): the
 * same without item / most / arrows, the box 256 × 96 (uv 0.46875..0.84375), the buttons at y + 70. 1: 0x4000: st 4,
 * sound 1, the reset; else rep_x flips the button, a moved mouse over a button takes it, a change: sound 3 and the cursor;
 * in st 5: the quantity −= rep_y, the mouse's 0x10000 on an arrow ± 1, the wheel ± 1 (its sign) and — quirk — flips the
 * button too (no sound, no cursor move), clamped 1..most; 0x2000, or 0x10000 on the button, picks: st 4, state 2, the
 * button fades to grey-specular; button 1: sound 0; button 0: sound 4, gold −= price × n, the count (−1 → 0) += n, the
 * stock −= n. 2: settled → 3, the button fades white. 3: settled → 0, the six fade out. */
void sh_qty_update(void *self, ginput in, int32_t *st, const float *pos, int32_t item, int32_t *stock)
{
    uint8_t *o = self;
    int32_t *state = I32(o, SPQ_STATE), *sel = I32(o, SPQ_SEL), *n = I32(o, SPQ_N);
    if (*st != 5 && *st != 6) memset(&in, 0, sizeof in);
    uint8_t moved = 0;
    if (rs_channel_step(CH(o, SPQ_BOX))) moved = 1;
    if (rs_channel_step(CH(o, SPQ_CURSOR))) moved = 1;
    if (rs_channel_step(CHN(o, SPQ_BTN, 0))) moved = 1;
    if (rs_channel_step(CHN(o, SPQ_BTN, 1))) moved = 1;
    if (rs_channel_step(CH(o, SPQ_INC))) moved = 1;
    if (rs_channel_step(CH(o, SPQ_DEC))) moved = 1;
    switch ((uint32_t)*state) {
    case 0: {
        const int32_t x = crt_ftol((long double)pos[0] - 17.0L);
        const int32_t y = crt_ftol((long double)pos[1] - 21.0L);
        rchannel *box = CH(o, SPQ_BOX);
        if (*st == 5) {
            *state = 1;
            sh_qty_tint(o, *st, 1, 1);
            *sel = 0;
            *n = 1;
            *I32(o, SPQ_ITEM) = item;
            const int32_t most = g_ps->stats.gold / ps_item_price(item);
            *I32(o, SPQ_MAX) = most;
            if (*stock < most) *I32(o, SPQ_MAX) = *stock;
            rs_channel_rect(box, (float)x, (float)y, 256.0f, 120.0f, 2, 0);
            rs_channel_uv(box, 0.0f, 0.0f, 1.0f, 0.46875f);
            const float by = (float)add32(y, 97);
            rs_channel_rect(CHN(o, SPQ_BTN, 0), (float)add32(x, 40), by, 64.0f, 16.0f, 2, 0);
            rs_channel_rect(CHN(o, SPQ_BTN, 1), (float)add32(x, 152), by, 64.0f, 16.0f, 2, 0);
            const float ax = (float)add32(x, 104);
            rs_channel_rect(CH(o, SPQ_INC), ax, (float)add32(y, 66), 32.0f, 8.0f, 2, 0);
            rs_channel_rect(CH(o, SPQ_DEC), ax, (float)add32(y, 74), 32.0f, 8.0f, 2, 0);
            qty_cursor(o, SPQ_BTN, SPQ_CURSOR);
        } else if (*st == 6) {
            *state = 1;
            sh_qty_tint(o, *st, 1, 1);
            *sel = 0;
            *n = 1;
            rs_channel_rect(box, (float)x, (float)y, 256.0f, 96.0f, 2, 0);
            rs_channel_uv(box, 0.0f, 0.46875f, 1.0f, 0.84375f);
            const float by = (float)add32(y, 70);
            rs_channel_rect(CHN(o, SPQ_BTN, 0), (float)add32(x, 40), by, 64.0f, 16.0f, 2, 0);
            rs_channel_rect(CHN(o, SPQ_BTN, 1), (float)add32(x, 152), by, 64.0f, 16.0f, 2, 0);
            qty_cursor(o, SPQ_BTN, SPQ_CURSOR);
        }
        return;
    }
    case 1: {
        if (in.pressed & 0x4000) {
            *st = 4;
            gs_play(1, 0x400);
            sh_qty_reset(o);
            return;
        }
        const int32_t old = *sel;
        if (in.rep_x) *sel = next2(old);
        if (*g_sp.moved) {
            for (int32_t i = 0; i < 2; i++)
                if (rs_channel_hit(CHN(o, SPQ_BTN, i), in.cur_x - 16, in.cur_y - 16)) {
                    *sel = i;
                    break;
                }
        }
        if (old != *sel) {
            gs_play(3, 0x400);
            qty_cursor(o, SPQ_BTN, SPQ_CURSOR);
        }
        if (*st == 5) {
            *n = add32(*n, -in.rep_y);
            if (*g_sp.mouse && (in.pressed & 0x10000)) {
                if (rs_channel_hit(CH(o, SPQ_INC), in.cur_x - 16, in.cur_y - 16)) *n = add32(*n, 1);
                if (rs_channel_hit(CH(o, SPQ_DEC), in.cur_x - 16, in.cur_y - 16)) *n = add32(*n, -1);
            }
            if (in.wheel) {
                int32_t a = (int32_t)(0u - (uint32_t)in.wheel);
                if (a < in.wheel) a = in.wheel;
                *n = add32(*n, in.wheel / a);
                *sel = next2(*sel);
            }
            if (*n < 1) *n = 1;
            const int32_t most = *I32(o, SPQ_MAX);
            if (most < *n) *n = most;
        }
        if (!(in.pressed & 0x2000)) {
            if (!(in.pressed & 0x10000)) return;
            if (!rs_channel_hit(CHN(o, SPQ_BTN, *sel), in.cur_x - 16, in.cur_y - 16)) return;
        }
        *st = 4;
        *state = 2;
        rs_channel_fade(CHN(o, SPQ_BTN, *sel), WHITE, 0x808080u, 64.0f);
        if (*sel != 0) {
            gs_play(0, 0x400);
            return;
        }
        gs_play(4, 0x400);
        g_ps->stats.gold = add32(g_ps->stats.gold, -(int32_t)((uint32_t)ps_item_price(item) * (uint32_t)*n));
        if (*cnt(item) == -1) *cnt(item) = 0;
        *cnt(item) = add32(*cnt(item), *n);
        *stock = add32(*stock, -*n);
        return;
    }
    case 2:
        if (!moved) {
            *state = 3;
            rs_channel_fade(CHN(o, SPQ_BTN, *sel), WHITE, 0, 64.0f);
        }
        return;
    case 3:
        if (!moved) {
            *state = 0;
            rs_channel_fade(CH(o, SPQ_BOX), 0, 0, 64.0f);
            rs_channel_fade(CH(o, SPQ_CURSOR), 0, 0, 64.0f);
            rs_channel_fade(CHN(o, SPQ_BTN, 0), 0, 0, 64.0f);
            rs_channel_fade(CHN(o, SPQ_BTN, 1), 0, 0, 64.0f);
            rs_channel_fade(CH(o, SPQ_INC), 0, 0, 64.0f);
            rs_channel_fade(CH(o, SPQ_DEC), 0, 0, 64.0f);
        }
        return;
    default:
        return;
    }
}

/* ============================== the sell panel ============================== */

/* FUN_00421100 (thiscall, ret 4): the cursor's rectangle (+0xBC x, y, w, h; dword copies); EAX out */
float *sh_panel2_cursor(const void *self, float *out)
{
    memcpy(out, (const uint8_t *)self + SPP_CURSOR, 16);
    return out;
}

/* FUN_00421170 (thiscall): the panel set up — state 0; the four channels' colours 0, 0; each render mode 0x24041 and
 * sprite texture 11: the frame (no uv), the cursor (0, 0.578125, 0.2734375, 0.75; blinking at rate 8), the buttons (0,
 * 0.75, 0.25, 0.875) / (0, 0.875, 0.25, 1) */
void sh_panel2_reset(void *self)
{
    uint8_t *o = self;
    rchannel *f = CH(o, SPP_FRAME), *c = CH(o, SPP_CURSOR), *b0 = CHN(o, SPP_BTN, 0), *b1 = CHN(o, SPP_BTN, 1);
    *I32(o, SPP_STATE) = 0;
    rs_channel_colors(f, 0, 0);
    rs_channel_colors(c, 0, 0);
    for (int32_t i = 0; i < 2; i++) rs_channel_colors(CHN(o, SPP_BTN, i), 0, 0);
    rs_channel_mode(f, 0x24041u);
    rs_channel_tex_id(f, 11);
    rs_channel_mode(c, 0x24041u);
    rs_channel_tex_id(c, 11);
    rs_channel_uv(c, 0.0f, 0.578125f, 0.2734375f, 0.75f);
    rs_channel_blink(c, 1, 8);
    rs_channel_mode(b0, 0x24041u);
    rs_channel_tex_id(b0, 11);
    rs_channel_uv(b0, 0.0f, 0.75f, 0.25f, 0.875f);
    rs_channel_mode(b1, 0x24041u);
    rs_channel_tex_id(b1, 11);
    rs_channel_uv(b1, 0.0f, 0.875f, 0.25f, 1.0f);
}

/* FUN_004212c0 (thiscall, ret 0x44): the sell panel's step. Unless st is 8 the input is cleared. moved: the frame, the
 * cursor or a button moving. pos: the held grid's cursor rectangle (0x422840 / 0x4232e0); item: the cell's id; three_q:
 * the caller's byte (pstate count[64] > 0 and the window's mode 3): the sale pays 3/4 of the price, else 1/2. 0: on st 8
 * button 0; pos.x + 128 < 224 (qword; NaN and ≥ take the other side): the panel at (ftol(pos.x − 6), ftol(pos.y − 18))
 * (kept at +8 / +0xC), uv (0, 0, 0.5, 0.5), the buttons at (x + 56, y + 20 / y + 42); else at (ftol(pos.x − 82), …),
 * uv (0.5, 0, 1, 0.5), the buttons at x + 6; the frame 128 × 64, the buttons 64 × 16, the cursor on button 0; state 1;
 * the four fade in (white, 64). 1: 0x4000: st 7, sound 1, the reset; else rep_y flips the button, a moved mouse over a
 * button takes it, a change: sound 3 and the cursor; 0x2000, or 0x10000 on the button, picks: st 7, state 2, the
 * cursor's blink off, the button fades to grey-specular; button 1: sound 0; button 0: sound 4, gold += the share
 * (signed division), gold_add(0) (the clamp), the count − 1. 2: settled → 3, the button fades white. 3: settled → 0,
 * the cursor blinks again, the four fade out. */
void sh_panel2_update(void *self, ginput in, int32_t *st, const float *pos, int32_t item, uint8_t three_q)
{
    uint8_t *o = self;
    int32_t *state = I32(o, SPP_STATE), *sel = I32(o, SPP_SEL);
    rchannel *f = CH(o, SPP_FRAME), *cur = CH(o, SPP_CURSOR);
    if (*st != 8) memset(&in, 0, sizeof in);
    uint8_t moved = 0;
    if (rs_channel_step(f)) moved = 1;
    if (rs_channel_step(cur)) moved = 1;
    for (int32_t i = 0; i < 2; i++)
        if (rs_channel_step(CHN(o, SPP_BTN, i))) moved = 1;
    switch ((uint32_t)*state) {
    case 0: {
        if (*st != 8) return;
        *sel = 0;
        int32_t *px = I32(o, SPP_X), *py = I32(o, SPP_Y), bx;
        if ((long double)pos[0] + 128.0L < 224.0L) {
            *px = crt_ftol((long double)pos[0] - 6.0L);
            *py = crt_ftol((long double)pos[1] - 18.0L);
            rs_channel_rect(f, (float)*px, (float)*py, 128.0f, 64.0f, 2, 0);
            rs_channel_uv(f, 0.0f, 0.0f, 0.5f, 0.5f);
            bx = 56;
        } else {
            *px = crt_ftol((long double)pos[0] - 82.0L);
            *py = crt_ftol((long double)pos[1] - 18.0L);
            rs_channel_rect(f, (float)*px, (float)*py, 128.0f, 64.0f, 2, 0);
            rs_channel_uv(f, 0.5f, 0.0f, 1.0f, 0.5f);
            bx = 6;
        }
        rs_channel_rect(CHN(o, SPP_BTN, 0), (float)add32(*px, bx), (float)add32(*py, 20), 64.0f, 16.0f, 2, 0);
        rs_channel_rect(CHN(o, SPP_BTN, 1), (float)add32(*px, bx), (float)add32(*py, 42), 64.0f, 16.0f, 2, 0);
        qty_cursor(o, SPP_BTN, SPP_CURSOR);   /* same 70 × 22 centring; +4 the button */
        *state = 1;
        rs_channel_fade(f, WHITE, 0, 64.0f);
        rs_channel_fade(cur, WHITE, 0, 64.0f);
        for (int32_t i = 0; i < 2; i++) rs_channel_fade(CHN(o, SPP_BTN, i), WHITE, 0, 64.0f);
        return;
    }
    case 1: {
        if (in.pressed & 0x4000) {
            *st = 7;
            gs_play(1, 0x400);
            sh_panel2_reset(o);
            return;
        }
        const int32_t old = *sel;
        if (in.rep_y) *sel = next2(old);
        if (*g_sp.moved) {
            for (int32_t i = 0; i < 2; i++)
                if (rs_channel_hit(CHN(o, SPP_BTN, i), in.cur_x - 16, in.cur_y - 16)) {
                    *sel = i;
                    break;
                }
        }
        if (old != *sel) {
            gs_play(3, 0x400);
            qty_cursor(o, SPP_BTN, SPP_CURSOR);
        }
        if (!(in.pressed & 0x2000)) {
            if (!(in.pressed & 0x10000)) return;
            if (!rs_channel_hit(CHN(o, SPP_BTN, *sel), in.cur_x - 16, in.cur_y - 16)) return;
        }
        *st = 7;
        *state = 2;
        rs_channel_blink(cur, 0, 8);
        rs_channel_fade(CHN(o, SPP_BTN, *sel), WHITE, 0x808080u, 64.0f);
        if (*sel != 0) {
            gs_play(0, 0x400);
            return;
        }
        gs_play(4, 0x400);
        const int32_t price = ps_item_price(item);
        const int32_t share = three_q ? (int32_t)((uint32_t)price * 3u) / 4 : price / 2;
        g_ps->stats.gold = add32(g_ps->stats.gold, share);
        gold_add(0);
        *cnt(item) = add32(*cnt(item), -1);
        return;
    }
    case 2:
        if (!moved) {
            *state = 3;
            rs_channel_fade(CHN(o, SPP_BTN, *sel), WHITE, 0, 64.0f);
        }
        return;
    case 3:
        if (!moved) {
            *state = 0;
            rs_channel_blink(cur, 1, 8);
            rs_channel_fade(f, 0, 0, 64.0f);
            rs_channel_fade(cur, 0, 0, 64.0f);
            for (int32_t i = 0; i < 2; i++) rs_channel_fade(CHN(o, SPP_BTN, i), 0, 0, 64.0f);
        }
        return;
    default:
        return;
    }
}

/* ============================== the item list ============================== */

static inline sh_entry *ent(void *o, int32_t i) { return (sh_entry *)((uint8_t *)o + SPL_ENT) + i; }

/* FUN_00421930 (thiscall, ret 8): the list's colours — white (on) or 0xFF505050: the scroll marks; per shown row the
 * row, and its icon (0xFF606060-masked for an entry without stock); set, or faded at 24 (fade) */
void sh_list_tint(void *self, uint8_t on, uint8_t fade)
{
    uint8_t *o = self;
    const uint32_t c = on ? WHITE : 0xff505050u;   /* neg; sbb; and 0xAFAFAF; add 0xFF505050 */
    if (fade) {
        rs_channel_fade(CH(o, SPL_UP), c, 0, 24.0f);
        rs_channel_fade(CH(o, SPL_DOWN), c, 0, 24.0f);
        for (int32_t i = 0; i < *I32(o, SPL_ROWS); i++) {
            const int32_t stock = ent(o, add32(*I32(o, SPL_FIRST), i))->stock;
            rs_channel_fade(CHN(o, SPL_ROW, i), c, 0, 24.0f);
            rs_channel_fade(CHN(o, SPL_ICON, i), stock ? c : c & 0xff606060u, 0, 24.0f);
        }
    } else {
        rs_channel_colors(CH(o, SPL_UP), c, 0);
        rs_channel_colors(CH(o, SPL_DOWN), c, 0);
        for (int32_t i = 0; i < *I32(o, SPL_ROWS); i++) {
            const int32_t stock = ent(o, add32(*I32(o, SPL_FIRST), i))->stock;
            rs_channel_colors(CHN(o, SPL_ROW, i), c, 0);
            rs_channel_colors(CHN(o, SPL_ICON, i), stock ? c : c & 0xff606060u, 0);
        }
    }
}

/* FUN_00421b20 (thiscall, ret 8): the list set up from the shop's n item ids (the window's table .data 0x5685e4 /
 * 0x5685f8 by kind; Catastrophe 0x568624 / 0x568638) — state, row and first 0; n (at most 32) entries, 8 rows at most;
 * per entry the id, its stock (ids 16..27, the consumables: the cap 0x445990 less the count unless −1; else 1 when not
 * held, count ≤ 0) and its name sprintf'd "%s" from the item record, then str_subst_apply (0x20); per row the icon (388,
 * 128 + 38 i + 4) 32 × 32 (the item's texture, uv 0..1) and the row (384, 128 + 38 i) 224 × 40 (texture 12, 0, 0, 0.875,
 * 0.15625); the cursor (texture 12, 0, 0.15625, 0.875, 0.3125, blinking at 8), the warning (colours 0; 0, 0.3125, 0.875,
 * 0.46875), the scroll marks (colours 0) at (384, 104) / (384, 438) 224 × 20 (0, 0.46875 / 0.546875, 0.875, 0.546875 /
 * 0.625); all render mode 0x24041; then the colours 0x421930 (off, set). EAX 0x421930's (unread). */
void sh_list_reset(void *self, int32_t n, const int32_t *ids)
{
    uint8_t *o = self;
    *I32(o, SPL_STATE) = 0;
    *I32(o, SPL_SEL) = 0;
    *I32(o, SPL_FIRST) = 0;
    int32_t *pn = I32(o, SPL_N), *rows = I32(o, SPL_ROWS);
    *pn = n;
    if (n > 32) *pn = 32;
    *rows = *pn > 8 ? 8 : *pn;
    const int32_t cap = ps_item_cap();
    for (int32_t i = 0; i < *pn; i++) {
        sh_entry *e = ent(o, i);
        const int32_t id = ids[i];
        e->id = id;
        if (id < 16 || id > 27) e->stock = *cnt(id) <= 0;
        else {
            e->stock = cap;
            const int32_t v = *cnt(id);
            if (v != -1) e->stock = add32(cap, -v);
        }
        char *name = (char *)e + 8;   /* sprintf of the record's 0x20-byte name, unbounded as retail */
        sprintf(name, "%s", (const char *)&g_ps_items[e->id]);
        str_subst_apply(name, 0x20);
    }
    int32_t y = 128;
    for (int32_t i = 0; i < *rows; i++) {
        rchannel *ic = CHN(o, SPL_ICON, i), *r = CHN(o, SPL_ROW, i);
        rs_channel_rect(ic, 388.0f, (float)(y + 4), 32.0f, 32.0f, 2, 0);
        rs_channel_mode(ic, 0x24041u);
        rs_channel_tex(ic, g_sp.icons[ent(o, add32(*I32(o, SPL_FIRST), i))->id]);
        rs_channel_uv(ic, 0.0f, 0.0f, 1.0f, 1.0f);
        rs_channel_rect(r, 384.0f, (float)y, 224.0f, 40.0f, 2, 0);
        rs_channel_mode(r, 0x24041u);
        rs_channel_tex_id(r, 12);
        rs_channel_uv(r, 0.0f, 0.0f, 0.875f, 0.15625f);
        y += 38;
    }
    rchannel *c = CH(o, SPL_CURSOR), *w = CH(o, SPL_WARN), *up = CH(o, SPL_UP), *dn = CH(o, SPL_DOWN);
    rs_channel_mode(c, 0x24041u);
    rs_channel_tex_id(c, 12);
    rs_channel_uv(c, 0.0f, 0.15625f, 0.875f, 0.3125f);
    rs_channel_blink(c, 1, 8);
    rs_channel_colors(w, 0, 0);
    rs_channel_mode(w, 0x24041u);
    rs_channel_tex_id(w, 12);
    rs_channel_uv(w, 0.0f, 0.3125f, 0.875f, 0.46875f);
    rs_channel_colors(up, 0, 0);
    rs_channel_rect(up, 384.0f, 104.0f, 224.0f, 20.0f, 2, 0);
    rs_channel_mode(up, 0x24041u);
    rs_channel_tex_id(up, 12);
    rs_channel_uv(up, 0.0f, 0.46875f, 0.875f, 0.546875f);
    rs_channel_colors(dn, 0, 0);
    rs_channel_rect(dn, 384.0f, 438.0f, 224.0f, 20.0f, 2, 0);
    rs_channel_mode(dn, 0x24041u);
    rs_channel_tex_id(dn, 12);
    rs_channel_uv(dn, 0.0f, 0.546875f, 0.875f, 0.625f);
    sh_list_tint(o, 0, 0);
}

/* a channel's rectangle copied (fld dword; fstp dword) */
static void rect_from(rchannel *dst, const rchannel *src) { rs_channel_rect(dst, src->x, src->y, src->w, src->h, 2, 0); }

/* sel past the rows: the last row, the list scrolled down one if more follow; below 0: row 0, scrolled up one */
static void list_clamp(uint8_t *o)
{
    int32_t *sel = I32(o, SPL_SEL), *first = I32(o, SPL_FIRST);
    const int32_t rows = *I32(o, SPL_ROWS);
    if (rows <= *sel) {
        *sel = rows - 1;
        if (add32(*first, rows) < *I32(o, SPL_N)) *first = add32(*first, 1);
    }
    if (*sel < 0) {
        *sel = 0;
        if (*first != 0) *first = add32(*first, -1);
    }
}

/* FUN_00422190 (thiscall, ret 0x38): the list's step. Unless st is 4 the input is cleared. moved: the cursor, the
 * warning, a shown row or icon moving (the scroll marks step too, unread). 0: settled and st 4: the colours faded in,
 * state 1, the cursor on the row. 1: 0x4000: st 3, sound 1, state 0, the colours fade out. Else, without held 0x1000
 * or the mouse: rep_x < 0 the top row, > 0 the bottom; += rep_y, clamped (scrolling one); a moved mouse over a row
 * takes it; the mouse's 0x10000 on a scroll mark scrolls one; the wheel −= its sign, clamped, and the OS cursor warped
 * to the row's bottom-right (ftol(w + x), ftol(h + y); 0x434c00); a new row: sound 3, the cursor on it; a new first:
 * sound 3, the icons re-textured, the colours set; 0x2000, or 0x10000 on the row, picks: no stock: sound 2; gold ≥ the
 * price: state 2, sound 0, the colours fade out, the row and icon white, st 6; else sound 2, state 3, 80 frames of the
 * warning on the row (fading in). 2: settled → 0. 3: settled: the timer − 1; at 0, or on 0x16000 / wheel / rep_y / a
 * moved mouse, the warning fades out (32), state 0. */
void sh_list_update(void *self, ginput in, int32_t *st)
{
    uint8_t *o = self;
    int32_t *state = I32(o, SPL_STATE), *sel = I32(o, SPL_SEL), *first = I32(o, SPL_FIRST);
    rchannel *cur = CH(o, SPL_CURSOR), *warn = CH(o, SPL_WARN);
    if (*st != 4) memset(&in, 0, sizeof in);
    uint8_t moved = 0;
    if (rs_channel_step(cur)) moved = 1;
    if (rs_channel_step(warn)) moved = 1;
    for (int32_t i = 0; i < *I32(o, SPL_ROWS); i++) {
        if (rs_channel_step(CHN(o, SPL_ROW, i))) moved = 1;
        if (rs_channel_step(CHN(o, SPL_ICON, i))) moved = 1;
    }
    rs_channel_step(CH(o, SPL_UP));
    rs_channel_step(CH(o, SPL_DOWN));
    switch ((uint32_t)*state) {
    case 0:
        if (!moved && *st == 4) {
            sh_list_tint(o, 1, 1);
            *state = 1;
            rect_from(cur, CHN(o, SPL_ROW, *sel));
        }
        return;
    case 1: {
        if (in.pressed & 0x4000) {
            *st = 3;
            gs_play(1, 0x400);
            *state = 0;
            sh_list_tint(o, 0, 1);
            return;
        }
        const int32_t first0 = *first, old = *sel;
        if (!(in.held & 0x1000) && !*g_sp.mouse) {
            if (in.rep_x < 0) *sel = 0;
            if (in.rep_x > 0) *sel = *I32(o, SPL_ROWS) - 1;
        }
        *sel = add32(*sel, in.rep_y);
        const int32_t rows = *I32(o, SPL_ROWS);
        list_clamp(o);
        if (*g_sp.moved && rows > 0) {
            for (int32_t i = 0; i < *I32(o, SPL_ROWS); i++)
                if (rs_channel_hit(CHN(o, SPL_ROW, i), in.cur_x - 16, in.cur_y - 16)) {
                    *sel = i;
                    break;
                }
        }
        if (*g_sp.mouse && (in.pressed & 0x10000)) {
            if (rs_channel_hit(CH(o, SPL_UP), in.cur_x - 16, in.cur_y - 16) && *first != 0) *first = add32(*first, -1);
            if ((in.pressed & 0x10000) && rs_channel_hit(CH(o, SPL_DOWN), in.cur_x - 16, in.cur_y - 16)
                && add32(*first, *I32(o, SPL_ROWS)) < *I32(o, SPL_N))
                *first = add32(*first, 1);
        }
        int32_t a = (int32_t)(0u - (uint32_t)in.wheel);
        if (a < in.wheel) a = in.wheel;
        if (a != 0) {
            *sel = add32(*sel, -(in.wheel / a));
            list_clamp(o);
            const rchannel *r = CHN(o, SPL_ROW, *sel);
            const int32_t wy = crt_ftol((long double)r->h + r->y);   /* computed (and pushed) first */
            const int32_t wx = crt_ftol((long double)r->w + r->x);
            g_sp_calls.cursor_to(g_sp.cursor, wx, wy, 0, 0);
        }
        if (old != *sel) {
            gs_play(3, 0x400);
            rect_from(cur, CHN(o, SPL_ROW, *sel));
        }
        if (first0 != *first) {
            gs_play(3, 0x400);
            for (int32_t i = 0; i < *I32(o, SPL_ROWS); i++)
                rs_channel_tex(CHN(o, SPL_ICON, i), g_sp.icons[ent(o, add32(*first, i))->id]);
            sh_list_tint(o, 1, 0);
        }
        if (!(in.pressed & 0x2000)) {
            if (!(in.pressed & 0x10000)) return;
            if (!rs_channel_hit(CHN(o, SPL_ROW, *sel), in.cur_x - 16, in.cur_y - 16)) return;
        }
        const sh_entry *e = ent(o, add32(*first, *sel));
        if (e->stock <= 0) {
            gs_play(2, 0x400);
            return;
        }
        if (g_ps->stats.gold >= ps_item_price(e->id)) {
            *state = 2;
            gs_play(0, 0x400);
            sh_list_tint(o, 0, 1);
            rs_channel_colors(CHN(o, SPL_ROW, *sel), WHITE, 0);
            rs_channel_colors(CHN(o, SPL_ICON, *sel), WHITE, 0);
            *st = 6;
        } else {
            *state = 3;
            gs_play(2, 0x400);
            *I32(o, SPL_TIMER) = 80;
            rect_from(warn, CHN(o, SPL_ROW, *sel));
            rs_channel_fade(warn, WHITE, 0, 64.0f);
        }
        return;
    }
    case 2:
        if (!moved) *state = 0;
        return;
    case 3: {
        if (moved) return;
        int32_t *t = I32(o, SPL_TIMER);
        *t = add32(*t, -1);
        if (*t <= 0 || (in.pressed & 0x16000) || in.wheel || in.rep_y || *g_sp.moved) {
            rs_channel_fade(warn, 0, 0, 32.0f);
            *state = 0;
        }
        return;
    }
    default:
        return;
    }
}

/* ============================== the held grid ============================== */

/* a cell's neighbour: the dword at +off + 4·d of the cell (d −1..1; unchecked as retail) */
static inline int32_t nav(const rm_cslot *cells, int32_t i, uint32_t off, int32_t d)
{
    return *(const int32_t *)((const uint8_t *)cells + 36 * i + (int32_t)off + 4 * d);
}

/* every cell's colours: shown (count > 0) faded at 16 to `c`, else set dark */
static void grid_fade(uint8_t *o, uint32_t c)
{
    const rm_cslot *g = g_sp.cells12;
    rs_channel_fade(CH(o, SPG_FRAME), c, 0, 16.0f);
    for (int32_t k = 0; k < 12; k++) {
        if (g[k].n > 0) rs_channel_fade(CHN(o, SPG_CELL, k), c, 0, 16.0f);
        else rs_channel_colors(CHN(o, SPG_CELL, k), DARK, 0);
    }
}

/* the 40 × 40 cursor centred on the cell: y − (40 − h)·0.5, x − 0.5·(40 − w) (dword temporaries; y first) */
static void grid_cursor(uint8_t *o)
{
    const rchannel *c = CHN(o, SPG_CELL, *I32(o, SPG_SEL));
    const float y = wf32((long double)c->y - (40.0L - c->h) * 0.5L);
    const float x = wf32((long double)c->x - 0.5L * (40.0L - c->w));
    rs_channel_rect(CH(o, SPG_CURSOR), x, y, 40.0f, 40.0f, 2, 0);
}

/* FUN_00422840 (thiscall, ret 4): the cursor's rectangle (+0xB4 x, y, w, h; dword copies); EAX out */
float *sh_cgrid12_cursor(const void *self, float *out)
{
    memcpy(out, (const uint8_t *)self + SPG_CURSOR, 16);
    return out;
}

/* FUN_004228d0 (thiscall): the held grid set up — every cell's count from pstate.count; state 0; the frame 0xFF707070,
 * each cell 0xFF707070 (held) or 0xFF303030; the frame (32, 96) 160 × 192 (texture 10, 0, 0, 0.625, 0.75), the cursor
 * (texture 10, 0, 0.84375, 0.15625, 1; blinking at 8), each cell at (40 col + 56, 40 row + 124) 32 × 32 with its item's
 * icon (uv 0..1); render mode 0x24041. No retail caller reads EAX. */
void sh_cgrid12_reset(void *self)
{
    uint8_t *o = self;
    rm_cslot *g = g_sp.cells12;
    for (int32_t k = 0; k < 12; k++) g[k].n = *cnt(g[k].id);
    *I32(o, SPG_STATE) = 0;
    rchannel *f = CH(o, SPG_FRAME), *c = CH(o, SPG_CURSOR);
    rs_channel_colors(f, GREY, 0);
    for (int32_t k = 0; k < 12; k++) rs_channel_colors(CHN(o, SPG_CELL, k), g[k].n > 0 ? GREY : DARK, 0);
    rs_channel_rect(f, 32.0f, 96.0f, 160.0f, 192.0f, 2, 0);
    rs_channel_mode(f, 0x24041u);
    rs_channel_tex_id(f, 10);
    rs_channel_uv(f, 0.0f, 0.0f, 0.625f, 0.75f);
    rs_channel_mode(c, 0x24041u);
    rs_channel_tex_id(c, 10);
    rs_channel_uv(c, 0.0f, 0.84375f, 0.15625f, 1.0f);
    rs_channel_blink(c, 1, 8);
    for (int32_t k = 0; k < 12; k++) {
        rchannel *cell = CHN(o, SPG_CELL, k);
        const uint8_t col = (uint8_t)(g[k].pos & 0xff), row = (uint8_t)(g[k].pos >> 8 & 0xff);
        const float y = (float)(40 * row + 124);   /* computed first */
        rs_channel_rect(cell, (float)(40 * col + 56), y, 32.0f, 32.0f, 2, 0);
        rs_channel_mode(cell, 0x24041u);
        rs_channel_tex(cell, g_sp.icons[g[k].id]);
        rs_channel_uv(cell, 0.0f, 0.0f, 1.0f, 1.0f);
    }
}

/* FUN_00422ad0 (thiscall, ret 0x3c): the held grid's step. Unless st is 7 the input is cleared. moved: the frame, the
 * cursor or a cell moving. item: the list's selected entry's id. 0: a count changed (pstate.count against the cell's):
 * stored, every colour set again (grey / dark); the frame and the held cells fade to grey (16); on st 4..6 the cells
 * holding `item` blink at 4, the others stop (rate 8), and with the shop window up in mode 1..3 the frame and cells fade
 * white instead; else every cell's blink off; then settled and st 7: they fade white, state 1, the cursor on the cell.
 * 1: 0x4000: st 3, sound 1, state 0, the grid greys (16). Else the cell moves by the cell's nav (left / right by rep_x,
 * then up / down by rep_y), a moved mouse over a cell takes it; a change: sound 3 and the cursor; 0x2000, or 0x10000 on
 * the cell, picks: count ≤ 0 or items 22..24: sound 2; else state 2, sound 0, the cursor and cell fade to dark-grey
 * specular 0x404040 (32), st 8. 2: settled → 0, the cursor and cell fade white (32). */
void sh_cgrid12_update(void *self, ginput in, int32_t *st, int32_t item)
{
    uint8_t *o = self;
    rm_cslot *g = g_sp.cells12;
    int32_t *state = I32(o, SPG_STATE), *sel = I32(o, SPG_SEL);
    rchannel *f = CH(o, SPG_FRAME), *cur = CH(o, SPG_CURSOR);
    if (*st != 7) memset(&in, 0, sizeof in);
    uint8_t moved = 0;
    if (rs_channel_step(f)) moved = 1;
    if (rs_channel_step(cur)) moved = 1;
    for (int32_t k = 0; k < 12; k++)
        if (rs_channel_step(CHN(o, SPG_CELL, k))) moved = 1;
    switch ((uint32_t)*state) {
    case 0: {
        for (int32_t i = 0; i < 12; i++) {
            const int32_t v = *cnt(g[i].id);
            if (g[i].n != v) {
                g[i].n = v;
                rs_channel_colors(f, GREY, 0);
                for (int32_t k = 0; k < 12; k++) rs_channel_colors(CHN(o, SPG_CELL, k), g[k].n > 0 ? GREY : DARK, 0);
            }
        }
        grid_fade(o, GREY);
        const int32_t s = *st;
        if (s == 4 || s == 5 || s == 6) {
            for (int32_t k = 0; k < 12; k++) {
                if (g[k].id == item) rs_channel_blink(CHN(o, SPG_CELL, k), 1, 4);
                else rs_channel_blink(CHN(o, SPG_CELL, k), 0, 8);
            }
            const uint8_t *w = (*g_sp.shop_wnd)[0];   /* mov ecx, [0x55a010]; mov eax, [ecx] */
            if (w) {
                const int32_t m = *(const int32_t *)(w + 0x164);
                if (m >= 1 && m <= 3) grid_fade(o, WHITE);
            }
        } else {
            for (int32_t k = 0; k < 12; k++) rs_channel_blink(CHN(o, SPG_CELL, k), 0, 8);
        }
        if (!moved && *st == 7) {
            grid_fade(o, WHITE);
            *state = 1;
            grid_cursor(o);
        }
        return;
    }
    case 1: {
        if (in.pressed & 0x4000) {
            *st = 3;
            gs_play(1, 0x400);
            *state = 0;
            grid_fade(o, GREY);
            return;
        }
        const int32_t old = *sel;
        const int32_t v = nav(g, old, 0x10, in.rep_x);   /* +0x10 + 4·rep_x: left / self / right */
        *sel = v;
        *sel = nav(g, v, 0x1c, in.rep_y);               /* +0x1C + 4·rep_y: up / self / down */
        if (*g_sp.moved) {
            for (int32_t k = 0; k < 12; k++)
                if (rs_channel_hit(CHN(o, SPG_CELL, k), in.cur_x - 16, in.cur_y - 16)) {
                    *sel = k;
                    break;
                }
        }
        if (old != *sel) {
            gs_play(3, 0x400);
            grid_cursor(o);
        }
        if (!(in.pressed & 0x2000)) {
            if (!(in.pressed & 0x10000)) return;
            if (!rs_channel_hit(CHN(o, SPG_CELL, *sel), in.cur_x - 16, in.cur_y - 16)) return;
        }
        const rm_cslot *c = &g[*sel];
        if (c->n <= 0 || c->id == 22 || c->id == 23 || c->id == 24) {
            gs_play(2, 0x400);
            return;
        }
        *state = 2;
        gs_play(0, 0x400);
        rs_channel_fade(cur, WHITE, 0x404040u, 32.0f);
        rs_channel_fade(CHN(o, SPG_CELL, *sel), WHITE, 0x404040u, 32.0f);
        *st = 8;
        return;
    }
    case 2:
        if (!moved) {
            rs_channel_fade(cur, WHITE, 0, 32.0f);
            rs_channel_fade(CHN(o, SPG_CELL, *sel), WHITE, 0, 32.0f);
            *state = 0;
        }
        return;
    default:
        return;
    }
}
