/* rhud.c — the field HUD. See rhud.h. x87: retail's operand order. */
#include <stdio.h>
#include <string.h>
#include "gmath.h"
#include "fild.h"
#include "rhud.h"
#include "rsprite.h"
#include "rstate.h"
#include "rmesh.h"
#include "rmenu.h"
#include "pstats.h"
#include "rdevice.h"
#include "rxform.h"
#include "gobj.h"
#include "gregion.h"
#include "retail_data.h"
#include "pacer.h"
#include "gplitem.h"
#include "gupdate.h"

#define DEV (g_rd->dev)

#ifdef DE_GAME_YSF   /* Felghana: the numbers, the bar, the colours, the update; the rest is src/ysf/hud.c's */
rhud_refs g_hud;
#else
static int32_t s_hidden_a, s_hidden_b, s_ta_on, s_ta_hold, s_ta_stage;
static uint32_t s_color, s_ta_now, s_ta_split, s_ta_records[3 * 54];
static uint8_t s_ta_unset;
static IDirect3DBaseTexture9 *s_tex, *s_icons[90], *s_tex_quads, *s_tex_bar;
static rbmfont s_timer_font;
static rhud s_objs[3];
/* .data initial values (0x567628..0x5676a8) */
RETAIL_STATIC(0x567628, rhud_dyn, s_dyn, ) = {
    { 0.0009765625f, 0.2890625f, 0.03125f, 0.03515625f }, { 0.0009765625f, 0.2421875f, 0.03125f, 0.03515625f },
    { 0.0f, 0.0f, 20.0f, 20.0f },
    { { 0.0f, 0.0f, 0.078125f, 0.078125f }, { 0.078125f, 0.0f, 0.078125f, 0.078125f }, { 0.15625f, 0.0f, 0.078125f, 0.078125f } },
    { 14.599998474121094f, 0.0f, 60.0f, 0.0f }, { 0.765625f, 0.0f, 0.234375f, 0.0f } };
static int32_t s_charged[4], s_pulse, s_ring[3];
static float s_ring_rot, s_exp_base;
static uint8_t s_lift;
static gplayer *s_player;
rhud_refs g_hud = { &s_hidden_a, &s_hidden_b, &s_color, &s_tex, s_icons, &s_ta_on, &s_ta_hold, &s_ta_unset,
                    &s_ta_now, &s_ta_split, &s_ta_stage, s_ta_records, &s_timer_font, &s_tex_quads, &s_tex_bar, s_objs, &s_dyn,
                    s_charged + 1, &s_pulse, s_ring, &s_ring_rot, &s_exp_base, &s_lift, &s_player };

RETAIL_GLOBAL(0x5309d8, const float, hud_quad_tab, [36]) = {
    94.5f, 453.5f, 40.0f, 8.0f, 0.5625f, 0.203125f, 0.15625f, 0.03125f,
    93.5f, 463.5f, 200.0f, 12.0f, 0.0f, 0.0f, 0.78125f, 0.046875f,
    115.5f, 448.5f, 72.0f, 32.0f, 0.453125f, 0.875f, 0.28125f, 0.125f,
    -0.5f, 384.5f, 116.0f, 96.0f, 0.0f, 0.62890625f, 0.453125f, 0.37109375f,
    0.296875f, 0.53125f, 0.765625f, 0.0f };
RETAIL_GLOBAL(0x530920, const float, hud_sword_tab, [20]) = {
    26.599998474121094f, 424.25f, 36.0f, 36.0f, 0.0f, 0.328125f, 0.140625f, 0.140625f,
    0.140625f, 0.328125f, 0.140625f, 0.140625f, 0.28125f, 0.328125f, 0.140625f, 0.140625f,
    0.421875f, 0.328125f, 0.140625f, 0.140625f };
RETAIL_GLOBAL(0x530908, const float, hud_gold_uv, [4]) = { 0.93359375f, 0.0f, 0.06640625f, 0.0625f };
RETAIL_GLOBAL(0x5308d0, const float, hud_emel_uv, [4]) = { 0.8828125f, 0.0f, 0.046875f, 0.0625f };
#endif
RETAIL_GLOBAL(0x530aa0, const float, hud_bar_uv, [4]) = { 0.0f, 0.25f, 1.0f, 1.0f };

#ifndef DE_GAME_YSF
/* FUN_00444040: a timer-font text (the bitmap font 0x57cba8 on screen) */
void hud_text(const char *s, int32_t anchor_x, int32_t anchor_y, float x, float y, uint32_t color, float *size, float scale)
{
    rf_draw(s, anchor_x, anchor_y, x, y, color, g_hud.timer_font, size, 1, scale);
}

#endif
/* FUN_00444090 / YSF_00428800: a time — frames (×1000 / 60) or milliseconds — as hh:mm:ss:mmm, or mm:ss:mmm moved right
 * by 34 × scale when under an hour; returns the x it drew at */
float hud_time(uint32_t t, float x, float y, float scale, int32_t frames)
{
    char buf[32];
    uint64_t v = frames ? (uint64_t)t * 1000u / 60u : t;
    uint32_t ms = (uint32_t)(v % 1000u);
    v /= 1000u;
    uint32_t sec = (uint32_t)(v % 60u);
    v /= 60u;
    uint32_t min = (uint32_t)(v % 60u), hours = (uint32_t)(v / 60u);
    if (hours) snprintf(buf, sizeof buf, "%02d:%02d:%02d:%03d", (int)hours, (int)min, (int)sec, (int)ms);
    else {
        snprintf(buf, sizeof buf, "%02d:%02d:%03d", (int)min, (int)sec, (int)ms);
        x = scale * 34.0 + x;
    }
    rf_draw(buf, 3, 0, x, y, 0xffffffffu, g_hud.timer_font, NULL, 1, scale);
    return x;
}

#ifndef DE_GAME_YSF
/* FUN_004450b0 (thiscall): unless hidden — the sword frame (a quad from `vb`, render mode 0x20041) and,
 * for a held active item, its icon (a reset channel at 604, 442) with the count in the system font
 * (greyed and red at 0); the HP numbers when the HUD's flag asks; the time-attack timers (now / split at
 * the top, the difficulty's record row below at 0.7 scale). Not in Catastrophe mode: the frame and icon. */
RETAIL_STATIC(0x530b10, const float, frame_rect, [4]) = { 599.5f, 439.5f, 40.0f, 40.0f };   /* hud_draw's */
void hud_draw(rhud *h, d3dvbuf *vb)
{
    static const float frame_uv[4] = { 0.0f, 0.0f, 0.625f, 0.625f };
    char buf[256];
    if (*g_hud.hidden_a || *g_hud.hidden_b) return;
    if (g_rs->mode != 0x20041u) rs_select(0x20041u);
    uint32_t col = *g_hud.color;
    rs_set_texture(0, *g_hud.tex);
    if (*g_ps_catastrophe <= 0) {
        rtlvert1 q[4];
        uint32_t start = 0;
        rs_quad(q, frame_rect, col, frame_uv, 3, 0);
        if (d3dvbuf_put(vb, q, 4, &start)) {
            rs_set_indices_2();
            rs_draw_indexed(D3DPT_TRIANGLELIST, (int32_t)start, 0, 4, 0, 2);
        }
        int32_t id = g_ps->equip.active;
        if (id != -1 && g_ps->count[id] >= 0) {
            int32_t n = g_ps->count[id];
            rchannel c;
            float sz[2];
            rs_channel_reset(&c);
            rs_channel_rect(&c, 604.0f, 442.0f, 32.0f, 32.0f, 3, 0);
            rs_channel_mode(&c, 0x24041u);
            rs_channel_tex(&c, g_hud.icons[id]);
            rs_channel_uv(&c, 0.0f, 0.0f, 1.0f, 1.0f);
            rs_channel_colors(&c, col, 0);
            snprintf(buf, sizeof buf, "%d", n);
            rf_sys_measure(buf, sz);
            uint32_t tc = col;
            if (!n) {
                rs_channel_colors(&c, col & 0xff303030u, 0);
                tc = col & 0xffff0000u;
            }
            rs_channel_draw(&c);
            rf_sys_draw(buf, 3, 0, ((32.0 + c.x) - sz[0]) - 1.0, ((c.y + 32.0) - sz[1]) + 3.0, tc, NULL);
        }
    }
    if (h->flags & 4) {
        int32_t mx = (int32_t)h->max_hp, hp = (int32_t)h->hp;
        snprintf(buf, sizeof buf, "%d/%d", hp, mx);
        rf_draw(buf, 1, 0, 244.0f, 449.0f, (col & 0xffa1e4c9u) | 0xa1e4c9u, g_rm_font, NULL, 1, 1.0f);
    }
    if (!*g_hud.ta_on || *g_hud.ta_hold > 0) return;
    float x;
    if (*g_hud.ta_unset) {
        hud_text("--:--:---", 3, 0, 530.0f, 0.0f, 0xffffffffu, NULL, 1.0f);
        x = 530.0f;
    } else x = hud_time(*g_hud.ta_now, 490.0f, 0.0f, 1.0f, 1);
    hud_text("/", 3, 0, x - 14.0, 0.0f, 0xffffffffu, NULL, 1.0f);
    hud_time(*g_hud.ta_split, x - 160.0, 0.0f, 1.0f, 1);
    int32_t d = g_ps->difficulty, k = *g_hud.ta_stage;
    if (*g_hud.ta_unset) {
        hud_text("--:--:---", 3, 0, 563.0f, 20.0f, 0xffffffffu, NULL, 0.7f);
        x = 563.0f;
    } else x = hud_time(g_hud.ta_records[54 * d], 535.0f, 20.0f, 0.7f, 0);
    hud_text("/", 3, 0, x87_rt(x) - 9.800000190734863, 20.0f, 0xffffffffu, NULL, 0.7f);
    hud_time(g_hud.ta_records[54 * d + 3 * k], x - 112.0, 20.0f, 0.7f, 0);
}

/* a counter's digits right to left from `rect` (8 × 9 each, 8 apart), at most six: each digit's u into uv[0] */
static void hud_digits(rtlvert1 *out, int32_t *n, float *rect, float *uv, int32_t v, uint32_t col)
{
    for (int32_t k = 0;;) {
        int32_t d = v % 10;
        v /= 10;
        uv[0] = ((double)(8 * d) + 0.25) * 0.00390625;
        rs_quad(out + *n, rect, col, uv, 3, 0);
        *n += 4;
        rect[0] = rect[0] - 8.0;
        if (!v || ++k >= 6) break;
    }
}

/* FUN_004444e0 (thiscall, the player's object): unless hidden — four fixed quads; the HP bar (97.5, 466.5,
 * 185 × HP / max wide; while the trailing value differs, its own quad beyond); the Exp bar (95.5, 462.5, 196
 * × the level's progress); per shown ring angle a 20 × 20 quad on a radius-30 circle (cos table) around
 * (55.1, 452.75), the worn sword's highlighted; the worn sword's icon while held; gold and Emel, each an icon
 * and up to six digits (32 right in Catastrophe mode, 48 down when lifted or the third object is on) — into
 * `out` from vertex *n, *n advanced by 4 a quad */
void hud_quads(rhud *h, rtlvert1 *out, int32_t *n)
{
    if (*g_hud.hidden_a || *g_hud.hidden_b) return;
    const int32_t sel = g_ps->sword;
    const uint32_t col = *g_hud.color;
    rhud_dyn *dy = g_hud.dyn;
    float rect[4], uv[4];
    for (int k = 3; k >= 0; k--) {
        rs_quad(out + *n, &hud_quad_tab[8 * k], col, &hud_quad_tab[8 * k + 4], 1, 0);
        *n += 4;
    }
    const float r = h->hp / h->max_hp;
    const float hw = r * 185.0;
    if (h->hp_trail != h->hp) {
        const float t = h->hp_trail / h->max_hp;
        rect[0] = (98.0 + hw) - 0.5;
        rect[1] = 466.5f;
        const float tw = 185.0 * t;
        rect[2] = tw - hw;
        rect[3] = 7.0f;
        uv[0] = hw * 0.00390625;
        uv[1] = 0.078125f;
        uv[2] = (t - r) * 0.72265625;
        uv[3] = 0.02734375f;
        rs_quad(out + *n, rect, col, uv, 1, 0);
        *n += 4;
    }
    rect[0] = 97.5f;
    rect[1] = 466.5f;
    rect[2] = hw;
    rect[3] = 7.0f;
    uv[0] = 0.0f;
    uv[1] = 0.05078125f;
    uv[2] = r * 0.72265625;
    uv[3] = 0.02734375f;
    rs_quad(out + *n, rect, col, uv, 1, 0);
    *n += 4;
    const float span = g_ps->next_exp - *g_hud.exp_base;
    float f = 0.0f;
    if (span != 0.0f) {
        const float left = g_ps->next_exp - g_ps->stats.exp;
        f = 1.0 - left / span;
    }
    const float ew = f * 196.0;
    rect[0] = 95.5f;
    rect[1] = 462.5f;
    rect[2] = ew;
    rect[3] = 1.0f;
    uv[0] = 0.0f;
    uv[1] = 0.15625f;
    uv[2] = ew * 0.00390625;
    uv[3] = 0.00390625f;
    rs_quad(out + *n, rect, col, uv, 1, 0);
    *n += 4;
    for (int32_t i = 0; i < 3; i++) {
        const int32_t a = g_hud.ring[i];
        if (!a) continue;
        const int32_t t = (int32_t)((((double)a + *g_hud.ring_rot) * 256.0) / 360.0);
        const uint32_t ci = (uint32_t)(t - 64) & 0xff, cj = (uint32_t)t & 0xff;
        const float x = (g_cos256[ci] + g_cos256[cj]) * 30.0 + 45.09999847412109;
        const float y = 30.0 * (g_cos256[cj] - g_cos256[ci]) + 442.75;
        float v = 0.546875f;
        if (sel == i) v = 0.46875f;
        dy->ring_rect[0] = (x - 10.0) - 0.5;
        dy->ring_rect[1] = (y - 10.0) - 0.5;
        dy->ring_uv[i][1] = v;
        rs_quad(out + *n, dy->ring_rect, col, dy->ring_uv[i], 1, 0);
        *n += 4;
    }
    if (g_ps->count[sel] > -1) {   /* no sword (−1): retail reads the word before the counts, and the rect as uv; sword ids −1..3 */
        rs_quad(out + *n, hud_sword_tab, col, &hud_sword_tab[4 + 4 * sel], 1, 0);
        *n += 4;
    }
    float xo = 0.0f, yo = 0.0f;
    if (*g_ps_catastrophe > 0) xo = 32.0f;
    if (*g_hud.lift == 1 || g_hud.objs[2].on) yo = 48.0f;
    rect[0] = ((xo + 528.0) - 1.0) - 0.5;
    rect[1] = (yo + 444.0) - 0.5;
    rect[2] = 17.0f;
    rect[3] = 16.0f;
    rs_quad(out + *n, rect, col, hud_gold_uv, 3, 0);
    *n += 4;
    rect[1] = (yo + 448.0) - 0.5;
    rect[2] = 8.0f;
    rect[3] = 9.0f;
    const float dx = (((xo + 528.25) + 18.0) - 0.5) + 40.0;
    rect[0] = dx;
    hud_digits(out, n, rect, dy->gold_uv, g_ps->stats.gold, col);
    rect[0] = (xo + 530.0) - 0.5;
    const float ey = yo + 462.0;
    rect[1] = ey - 0.5;
    rect[2] = 12.0f;
    rect[3] = 16.0f;
    rs_quad(out + *n, rect, col, hud_emel_uv, 3, 0);
    *n += 4;
    rect[1] = (ey + 4.0) - 0.5;
    rect[2] = 8.0f;
    rect[3] = 9.0f;
    rect[0] = dx;
    hud_digits(out, n, rect, dy->emel_uv, g_ps->emel, col);
}

/* FUN_00444c10 (thiscall, the second object): unless hidden or the worn sword is 3 — a vertical gauge
 * (14.6, 60 high, emptied from the top by the object's HP / max) in the HUD colour with alpha × 0x90 / 256,
 * or pulsing (0xCC − cos × −51, on the counter) when the sword is charged; u by sword */
void hud_gauge(rhud *h, rtlvert1 *out, int32_t *n)
{
    if (*g_hud.hidden_a || *g_hud.hidden_b) return;
    const int32_t s = g_ps->sword;
    if (s == 3) return;
    const uint32_t col = *g_hud.color;
    uint8_t a = 0x90;
    if (g_hud.charged[s] == 1) {
        const int32_t t = (int32_t)((double)*g_hud.pulse * -0.7111111283302307);
        const uint32_t ci = (uint32_t)(-64 - t) & 0xff;
        a = (uint8_t)(0xcc - (uint8_t)(int32_t)(g_cos256[ci] * -51.0));
    }
    rhud_dyn *dy = g_hud.dyn;
    const float e = 1.0 - h->hp / h->max_hp;
    const double g = e * 60.0;
    dy->gauge_rect[1] = (g + 412.75) - 0.5;
    dy->gauge_rect[3] = 60.0 - g;
    const double q = e * 0.234375;
    dy->gauge_uv[1] = hud_quad_tab[32 + s] + q;   /* no sword (−1): the uv before the table */
    dy->gauge_uv[3] = 0.234375 - q;
    const uint32_t hi = ((col >> 8) & 0xffff0000u) * a, al = ((col >> 8) & 0xff0000u) * a;
    rs_quad(out + *n, dy->gauge_rect, ((hi ^ col) & 0xffffffu) ^ al, dy->gauge_uv, 1, 0);
    *n += 4;
}

#endif
/* FUN_00444d60 / YSF_00428ae0 (thiscall, the third object; Felghana: the fourth, its numbers at y 445, the frame 42 and the bar 41.5 lower): unless hidden — its HP numbers "hp/max" (flag bit 2) at (501,
 * 403) right-aligned; a frame (383.5, 407.5, 256 × 48) and a 204-wide bar at (409.5, 420.5) emptied from the
 * left (the trailing value its own quad), all 48 lower in Catastrophe mode; drawn at once through the quad
 * index buffer */
void hud_bar(rhud *h)
{
    char buf[32];
    if (*g_hud.hidden_a || *g_hud.hidden_b) return;
#ifndef DE_GAME_YSF
    float yo = 0.0f;
    if (*g_ps_catastrophe > 0) yo = 48.0f;
#endif
    const uint32_t col = *g_hud.color;
    if (h->flags & 4) {
        snprintf(buf, sizeof buf, "%d/%d", (int32_t)h->hp, (int32_t)h->max_hp);
#ifdef DE_GAME_YSF
        rf_draw(buf, 3, 0, 501.0f, 445.0f, (col & 0xffa1e4c9u) | 0xa1e4c9u, g_rm_font, NULL, 1, 1.0f);
#else
        rf_draw(buf, 3, 0, 501.0f, (yo + 408.0) - 5.0, (col & 0xffa1e4c9u) | 0xa1e4c9u, g_rm_font, NULL, 1, 1.0f);
#endif
    }
    if (g_rs->mode != 0x20041u) rs_select(0x20041u);
    IDirect3DBaseTexture9 *tx = *g_hud.tex_bar;
    if (g_rs->tex[0] != (uint32_t)(uintptr_t)tx) {
        g_rs->tex[0] = (uint32_t)(uintptr_t)tx;
        IDirect3DDevice9_SetTexture(DEV, 0, tx);
    }
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    rtlvert1 v[12];
#ifdef DE_GAME_YSF
    float rect[4] = { 383.5f, 449.5f, 256.0f, 48.0f }, uv[4];
#else
    float rect[4] = { 383.5f, (yo + 408.0) - 0.5, 256.0f, 48.0f }, uv[4];
#endif
    rs_quad(v, rect, col, hud_bar_uv, 3, 0);
    uint32_t k = 4;
    const float r = h->hp / h->max_hp;
    if (h->hp_trail != h->hp) {
        const float t = h->hp_trail / h->max_hp;
        const float tw = (t - r) * 204.0;
        const float tx0 = 204.0 * (1.0 - t);
        rect[0] = 409.5 + tx0;
#ifdef DE_GAME_YSF
        rect[1] = 462.5f;
#else
        rect[1] = (yo + 421.0) - 0.5;
#endif
        rect[2] = tw;
        rect[3] = 4.0f;
        uv[0] = tx0 * 0.00390625;
        uv[1] = 0.125f;
        uv[2] = 0.00390625 * tw;
        uv[3] = 0.0625f;
        rs_quad(v + 4, rect, col, uv, 3, 0);
        k = 8;
    }
    const float w = r * 204.0;
    const double x0 = 204.0 - w;
    rect[0] = x0 + 409.5;
#ifdef DE_GAME_YSF
    rect[1] = 462.5f;
#else
    rect[1] = (yo + 421.0) - 0.5;
#endif
    rect[2] = w;
    rect[3] = 4.0f;
    uv[0] = x0 * 0.00390625;
    uv[1] = 0.0625f;
    uv[2] = 0.00390625 * w;
    uv[3] = 0.0625f;
    rs_quad(v + k, rect, col, uv, 3, 0);
    k += 4;
    uint32_t start = 0;
    if (d3dvbuf_put(vb, v, k, &start)) {
        rs_set_indices_2();
        IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLELIST, (INT)start, 0, k, 0, k >> 1);
    }
}

#ifndef DE_GAME_YSF
static void hud_flush(d3dvbuf *vb, const rtlvert1 *v, int32_t n)
{
    if (!n) return;
    uint32_t prims = (uint32_t)n >> 1, start = 0;
    if (d3dvbuf_put(vb, v, (uint32_t)n, &start)) {
        rs_set_indices_2();
        IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLELIST, (INT)start, 0, (UINT)n, 0, prims);
    }
}

/* FUN_00437440 (cdecl, both arguments unread; /GS cookie): the FPS readout (the pacer's last full second, 0x5e6508) at the
 * screen's top left in the menus' font (0x57d378), colour 0xC000FFA0, anchor (1, 0), screen space, scale 1 — ShowFPS
 * (0x5676ae) 1: "FPS: n" (_itoa 0x4fb86c into a zeroed 16-byte buffer after "FPS: "); else "FPS: %d %s" with the device's
 * description (0x4d78d0 into 100 bytes; sprintf 0x4f6444) */
void fps_draw(void *rec, uint32_t arg)
{
    (void)rec; (void)arg;
    if (*g_gupdate.hud_extra == 1) {
        char b[16] = "FPS: ";                                       /* .rdata 0x52fdfc + the word 0x52fe00; 6..15 zeroed */
        crt_itoa(g_pacer->fps, b + 5, 10);
        rf_draw(b, 1, 0, 0.0f, 0.0f, 0xC000FFA0u, g_rm_font, NULL, 1, 1.0f);
    } else {
        char dev[100], b[16 + 100];                                 /* retail: 100 bytes, unbounded sprintf */
        rd_describe(dev);
        snprintf(b, sizeof b, "FPS: %d %s", g_pacer->fps, dev);     /* .rdata 0x52fdf0 */
        rf_draw(b, 1, 0, 0.0f, 0.0f, 0xC000FFA0u, g_rm_font, NULL, 1, 1.0f);
    }
}

/* FUN_00437d30: the HUD's render task — texture 0 off; a degenerate strip of four zeroed vertices through
 * shader pair 3 (retail zeroes three and uploads the stack word after them: quirk #10 — rhost zeroes all
 * four in every run); then in VB 5 with the HUD texture: the second object's gauge (render mode 0xC1 when
 * the worn sword is charged, else 0x41) when the player's and its objects are on, the player's quads
 * (mode 0x20041), the overlay (0x4450b0), the third object's bar */
void hud_task(void *rec, uint32_t arg)
{
    (void)rec;
    (void)arg;
    rtlvert1 dummy[4], v[200];
    uint32_t start = 0;
    int32_t n;
    if (g_rs->tex[0]) {
        g_rs->tex[0] = 0;
        IDirect3DDevice9_SetTexture(DEV, 0, NULL);
    }
    memset(dummy, 0, sizeof dummy);
    if (g_rs->mode) rs_select(0);
    d3dvbuf *qb = rs_bind_vb_quads_vs3();
    if (d3dvbuf_put2(qb, dummy, 4, &start)) IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 1);
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    n = 0;
    IDirect3DBaseTexture9 *tx = *g_hud.tex_quads;
    if (g_rs->tex[0] != (uint32_t)(uintptr_t)tx) {
        g_rs->tex[0] = (uint32_t)(uintptr_t)tx;
        IDirect3DDevice9_SetTexture(DEV, 0, tx);
    }
    if (g_hud.charged[g_ps->sword] == 1) {
        if (g_rs->mode != 0xc1u) rs_select(0xc1u);
    } else if (g_rs->mode != 0x41u) rs_select(0x41u);
    rhud *o = g_hud.objs;
    if (o[0].on && o[1].on) hud_gauge(&o[1], v, &n);
    hud_flush(vb, v, n);
    n = 0;
    if (g_rs->mode != 0x20041u) rs_select(0x20041u);
    if (o[0].on) hud_quads(&o[0], v, &n);
    hud_flush(vb, v, n);
    if (o[0].on) hud_draw(&o[0], vb);
    if (o[2].on) hud_bar(&o[2]);
}

#endif
/* FUN_004b7780 / YSF_00500d60 (Felghana: one render mode): the banner — 512 × 128 at (15.5, 15.5) (`alt`: (63.5, 111.5)), white with the float-bits alpha of
 * count / 45 below 46 and of (150 − count) / 45 from 105 (between: opaque), render mode 0x40C1 / 0x4042, the camera
 * constants; screen-scaled, then x re-fitted (mode 1, `alt` 2) and y re-fitted (mode 0) where the aspect factors are
 * not 1 — y as y0, y0, y1, y1: vertices 1 and 2 swapped as the channels' (quirk #16, 0x4b7a95); VB 5, one strip */
void banner_draw(void *rec, rbanner *b)
{
    (void)rec;
    rs_upload_camera();
#ifdef DE_GAME_YSF
    if (g_rs->mode != 0x40c1u) rs_select(0x40c1u);
#else
    if (!b->blend2) {
        if (g_rs->mode != 0x40c1u) rs_select(0x40c1u);
    } else if (g_rs->mode != 0x4042u) {
        rs_select(0x4042u);
    }
#endif
    if (g_rs->tex[0] != (uint32_t)(uintptr_t)b->tex) {
        g_rs->tex[0] = (uint32_t)(uintptr_t)b->tex;
        IDirect3DDevice9_SetTexture(DEV, 0, b->tex);
    }
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    float x0, y0;
    if (b->alt) { x0 = 63.5f; y0 = 111.5f; }
    else { x0 = 15.5f; y0 = 15.5f; }
    const float x1 = 512.0 + x0;
    const float y1 = 128.0 + y0;
    uint32_t col = 0xFFFFFFFFu;
    const uint32_t n = b->count;
    if (n <= 45) col = rs_alpha_factor((float)((double)n / 45.0));
    else if (n >= 105) col = rs_alpha_factor((float)(fild_u32((uint32_t)(150 - n)) / 45.0));
    rtlvert1 q[4] = {
        { x0, y0, 0.0f, 1.0f, col, 0.0f, 0.0f },
        { x0, y1, 0.0f, 1.0f, col, 0.0f, 1.0f },
        { x1, y0, 0.0f, 1.0f, col, 1.0f, 0.0f },
        { x1, y1, 0.0f, 1.0f, col, 1.0f, 1.0f },
    };
    rs_screen_scale(4, &q[0].x, sizeof *q);
    if (rs_aspect_x(0) != 1.0) {
        q[0].x = rs_fit_x(x0, (b->alt != 0) + 1, 0);
        q[1].x = rs_fit_x(x0, (b->alt != 0) + 1, 0);
        q[2].x = rs_fit_x(x1, (b->alt != 0) + 1, 0);
        q[3].x = rs_fit_x(x1, (b->alt != 0) + 1, 0);
    }
    if (rs_aspect_y(0) != 1.0) {
        q[0].y = rs_fit_y(y0, 0, 0);
        q[1].y = rs_fit_y(y0, 0, 0);
        q[2].y = rs_fit_y(y1, 0, 0);
        q[3].y = rs_fit_y(y1, 0, 0);
    }
    uint32_t start;
    if (d3dvbuf_put(vb, q, 4, &start)) IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
}

static inline float hf32(long double x) { volatile float v = (float)x; return v; }

/* FUN_00444190 / YSF_00428a00: the bar's colour — color_lo's low three bytes moved toward color_hi's by hp / max_hp, each difference × the
 * ratio truncated (fistp, the precision in force) and summed with carries into the byte above; the alpha color_lo's */
void hud_color(rhud *h)
{
    const float t = hf32((long double)h->hp / h->max_hp);
    const uint32_t lo = h->color_lo, hi = h->color_hi;
    const int32_t d2 = (int32_t)(hi >> 16 & 0xff) - (int32_t)(lo >> 16 & 0xff);
    const int32_t d1 = (int32_t)(hi >> 8 & 0xff) - (int32_t)(lo >> 8 & 0xff);
    const int32_t d0 = (int32_t)(hi & 0xff) - (int32_t)(lo & 0xff);
    uint32_t c = (uint32_t)(int64_t)((long double)d2 * t) << 8;
    c += (uint32_t)(int64_t)((long double)d1 * t);
    c = (c << 8) + lo;
    h->color = (uint32_t)(int64_t)((long double)t * d0) + c;
}

/* FUN_004442c0 / YSF_00428940 (Felghana: no ring, three pulse counters, the step x 0.2 x the pacer's; from the game update while the environment runs): the main object sets the sword ring's angles from the
 * swords held (the third: 135 / 15 / 255; else the second: 135 / 315; else the first: 135 / 0), turns the ring by 12 × the
 * player's switch direction (0: 1, clamped to ±1) until it reaches the worn sword's angle (0, 120 — 180 with the second's
 * ring —, 240), wraps it into [0, 360) and pulses by 3 while no text window is open; every object then moves its trailing
 * HP toward its HP by rate × max_hp (no overshoot) and, if it had to, recolours (0x444190: a tail call) */
void hud_update(rhud *h)
{
    rhud_refs *g = &g_hud;
#ifdef DE_GAME_YSF
    if (!h->kind && !g_gobj.pool[GP_WNDTEXT].n) {
        g->pulse[0] += 3;
        g->pulse[1] += 6;
        g->pulse[2] += 16;
    }
#else
    if (!h->kind) {
        int32_t r1 = 0;
        g->ring[0] = g->ring[1] = g->ring[2] = 0;
        if (g_ps->count[2] > -1) r1 = 15, g->ring[2] = 255, g->ring[0] = 135;
        else if (g_ps->count[1] > -1) r1 = 315, g->ring[0] = 135;
        else if (g_ps->count[0] > -1) g->ring[0] = 135;
        g->ring[1] = r1;
        const float d = hf32((long double)(*g->player)->sw_dir);
        const float v = d == 0.0f ? 1.0f : d > 1.0f ? 1.0f : d < -1.0f ? -1.0f : d;
        float r = *g->ring_rot;
        int turn = 0;
        switch (g_ps->sword) {
        case 0: turn = r != 0.0f; break;
        case 1: turn = r != (r1 == 315 ? 180.0f : 120.0f); break;   /* .rdata 0x5308c4 / 0x52e7d8 */
        case 2: turn = r != 240.0; break;                            /* 0x52daa0 */
        }
        if (turn) r = *g->ring_rot = hf32((long double)r + (long double)v * 12.0);   /* 0x52daf0 */
        if (r == 360.0f) *g->ring_rot = 0.0f;                        /* 0x5308c0 */
        else if (r < 0.0f) *g->ring_rot = hf32((long double)r + 360.0);   /* 0x5308b8 */
        if (!g_gobj.pool[GP_WNDTEXT].n) *g->pulse += 3;
    }
#endif
    if (h->hp_trail == h->hp) return;
#ifdef DE_GAME_YSF
    const float slow = hf32((long double)g_pacer_cfg->step * 0.20000000298023224);
    const float step = hf32((long double)h->max_hp * h->rate * slow);
#else
    const float step = hf32((long double)h->max_hp * h->rate);
#endif
    if (h->hp_trail > h->hp) {
        h->hp_trail = hf32((long double)h->hp_trail - step);
        if (h->hp >= h->hp_trail) h->hp_trail = h->hp;
    } else {
        h->hp_trail = hf32((long double)h->hp_trail + step);
        if (h->hp <= h->hp_trail) h->hp_trail = h->hp;
    }
    hud_color(h);
}

/* FUN_00444270 / YSF_004288f0 (Felghana: the flags always 6): the owner, its HP and max (a new owner's trail starts at the HP, the same owner's at the old HP), the flags;
 * unk_c 0, unk_3c (unk_18 − 2) / max_hp; recoloured */
void hud_set(rhud *h, int32_t owner, uint32_t flags, float hp, float max_hp)
{
    h->hp_trail = h->on == owner ? h->hp : hp;
    h->hp = hp;
    h->on = owner;
    h->max_hp = max_hp;
    h->flags = flags;
    h->unk_c = 0;
    h->unk_3c = hf32(((long double)h->unk_18 - 2.0) / max_hp);              /* .rdata 0x52e900 */
    hud_color(h);
}

#ifndef DE_GAME_YSF
const int16_t hud_charge_tab[4][2] = { { 2999, 3000 }, { 2999, 3000 }, { 2999, 3000 }, { 2999, 3000 } };
const int16_t hud_charge_n[4] = { 2, 2, 2, 2 };
static const int16_t *const s_charge_tab[4] = { hud_charge_tab[0], hud_charge_tab[1], hud_charge_tab[2], hud_charge_tab[3] };
static float s_charge[4];
rhud_gauge_refs g_hud_gauge = { s_charge, s_charge_tab, hud_charge_n };

/* FUN_0044ea80: objs[1] owned by the player (0 without one), flags 0, its value the worn sword's charge of the max
 * (as 0x44ea50; no sword: 0 of 0) */
void hud_gauge_set(void)
{
    float hi = 0.0f, lo = 0.0f;
    const int32_t s = g_ps->sword;
    if (s != -1) {
        hi = (float)(g_hud_gauge.charge_tab[s][g_hud_gauge.charge_n[s] - 1] + 1);   /* fild: exact */
        lo = g_hud_gauge.charge[s];
    }
    const gplayer *pl = *g_hud.player;
    hud_set(&g_hud.objs[1], pl ? pl->id : 0, 0, lo, hi);
}
#endif
