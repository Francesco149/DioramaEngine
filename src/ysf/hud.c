/* ysf/hud.c — see hud.h. x87: 24-bit in game; `volatile float` where retail stores a float and reads it back. */
#include "ysf/hud.h"
#include <stdio.h>
#include <string.h>
#include "gmath.h"
#include "gregion.h"
#include "rmenu.h"
#include "rmesh.h"
#include "rsprite.h"
#include "rstate.h"
#include "../retail_data.h"

yhud_refs g_yhud;
yhud_calls g_yhud_calls;

#define K256 0.00390625
static inline float f32(long double x) { volatile float v = (float)x; return v; }
/* fild, + 2^32 (a float) when negative */
static inline long double u32fp(int32_t v) { long double x = v; return v < 0 ? x + 4294967296.0f : x; }
static uint32_t alpha_mul(uint32_t c, uint32_t a)
{
    return ((((c >> 8 & 0xffff0000u) * a) ^ c) & 0xffffffu) ^ ((c >> 8 & 0xff0000u) * a);
}
static void quad(rtlvert1 *out, int32_t *n, const float *rect, const float *uv)
{
    rs_quad(out + *n, rect, *g_hud.color, uv, 1, 0);
    *n += 4;
}
static void quad_c(rtlvert1 *out, int32_t *n, const float *rect, const float *uv, uint32_t col)
{
    rs_quad(out + *n, rect, col, uv, 1, 0);
    *n += 4;
}
/* the worn bracelet's row in the HUD's texture (none: the first) */
static float magic_row(void) { return *g_yhud.magic == 73 ? 1.0f : *g_yhud.magic == 74 ? 2.0f : 0.0f; }
static uint8_t pulse_alpha(int32_t pulse, uint8_t base, long double amp)
{
    const int32_t t = (int32_t)((long double)pulse * -0.7111111283302307);
    return (uint8_t)(base - (uint8_t)(int32_t)(g_cos256[(uint32_t)(-64 - t) & 0xff] * amp));
}

/* YSF_004287d0: a text in the menus' font */
void yhud_text(const char *s, float x, float y, int32_t anchor, uint32_t color)
{
    rf_draw(s, anchor, 0, x, y, color, g_rm_font, NULL, 1, 1.0f);
}

/* a counter's digits right to left, at most `max`: u rewritten in uv, x in rect */
static void digits(rtlvert1 *out, int32_t *n, float *q, int32_t v, double u, int32_t max)
{
    for (int32_t k = 0;;) {
        const int32_t d = v % 10 * 8;
        v /= 10;
        q[4] = (float)((d + (long double)u) * K256);
        quad(out, n, q, q + 4);
        q[0] = (float)(q[0] - 8.0);
        if (!v || ++k >= max) break;
    }
}

/* YSF_00428dc0: unless hidden — the two plates; HP (160 wide, the trailing value beyond it), the Exp (154), the four counters' bars
 * (three boosts of 1800 frames, the hits' 720; 104 wide), the bracelet's icon, the two labels, the four item frames, gold (6 digits) and
 * the second counter (4) */
void yhud_main(const rhud *h, rtlvert1 *out, int32_t *n)
{
    YSF_TABLE(0x55b824, const float, plate, [4][4]) = { { -0.5f, 423.5f, 60.0f, 57.0f }, { 0.0f, 0.46875f, 0.234375f, 0.22265625f },
                                       { 51.5f, 453.5f, 144.0f, 17.0f }, { 0.0f, 0.6875f, 0.5625f, 0.06640625f } };
    YSF_TABLE(0x55b864, const float, label, [4][4]) = { { 114.5f, 471.5f, 12.0f, 8.0f }, { 0.8125f, 0.0f, 0.046875f, 0.03125f },
                                       { 52.5f, 471.5f, 12.0f, 8.0f }, { 0.859375f, 0.0f, 0.046875f, 0.03125f } };
    static const float bar_y[4] = { 393.5f, 401.5f, 409.5f, 417.5f }, bar_v[4] = { 0.765625f, 0.796875f, 0.828125f, 0.859375f };
    float rect[4], uv[4];
    if (*g_hud.hidden_a || *g_hud.hidden_b) return;
    quad(out, n, plate[0], plate[1]);
    quad(out, n, plate[2], plate[3]);
    const float r = f32((long double)h->hp / h->max_hp);
    const float w = f32((long double)r * 160.0);
    if (h->hp_trail != h->hp) {
        const float t = f32((long double)h->hp_trail / h->max_hp);
        const float tw = f32((long double)t * 160.0);
        rect[0] = (float)((long double)w + 32.0 - 0.5);
        rect[1] = 457.5f;
        rect[2] = (float)((long double)tw - w);
        rect[3] = 4.0f;
        uv[0] = (float)((long double)w * K256);
        uv[1] = 0.015625f;
        uv[2] = (float)(((long double)t - r) * 0.625);
        uv[3] = 0.015625f;
        quad(out, n, rect, uv);
    }
    rect[0] = 31.5f;
    rect[1] = 457.5f;
    rect[2] = w;
    rect[3] = 4.0f;
    uv[0] = uv[1] = 0.0f;
    uv[2] = (float)((long double)r * 0.625);
    uv[3] = 0.015625f;
    quad(out, n, rect, uv);

    const float next = *g_yhud.next_exp;
    const float span = f32((long double)next - *g_hud.exp_base);
    float f = 0.0f;
    if (span != 0.0f) {
        const float left = f32((long double)next - *g_yhud.exp);
        f = f32(1.0L - (long double)left / span);
    }
    rect[0] = 33.5f;
    rect[1] = 453.5f;
    rect[2] = (float)((long double)f * 154.0);
    rect[3] = 1.0f;
    uv[0] = 0.0f;
    uv[1] = 0.046875f;
    uv[2] = (float)((long double)f32((long double)f * 196.0) * K256);
    uv[3] = 0.00390625f;
    quad(out, n, rect, uv);

    for (int32_t i = 0; i < 4; i++) {
        const float q = f32(u32fp(*g_yhud.timer[i]) / (i == 3 ? 720.0 : 1800.0));
        const float bw = f32((long double)q * 104.0);
        rect[0] = -0.5f;
        rect[1] = bar_y[i];
        rect[2] = bw;
        rect[3] = 8.0f;
        uv[0] = 0.0f;
        uv[1] = bar_v[i];
        uv[2] = (float)((long double)bw * K256);
        uv[3] = 0.03125f;
        quad(out, n, rect, uv);
    }

    if ((uint32_t)(*g_yhud.magic - 72) <= 2) {
        rect[0] = 2.5f;
        rect[1] = 450.5f;
        rect[2] = rect[3] = 24.0f;
        uv[0] = 0.0f;
        uv[1] = (float)((long double)magic_row() * 24.0 * K256 + 0.1875);
        uv[2] = uv[3] = 0.09375f;
        quad(out, n, rect, uv);
    }
    quad(out, n, label[0], label[1]);
    quad(out, n, label[2], label[3]);
    rect[1] = 429.5f;
    rect[2] = rect[3] = 24.0f;
    uv[0] = 0.90625f;
    uv[1] = 0.0f;
    uv[2] = uv[3] = 0.09375f;
    for (int32_t x = 0; x < 96; x += 24) {
        rect[0] = (float)((long double)x + 60.0 - 0.5);
        quad(out, n, rect, uv);
    }
    g_yhud.gold_quad[0] = 173.75f;
    digits(out, n, g_yhud.gold_quad, *g_yhud.gold, 0.25, 6);
    g_yhud.raval_quad[0] = 95.75f;
    digits(out, n, g_yhud.raval_quad, *g_yhud.ravals, 96.25, 4);
}

/* YSF_004295d0: with a bracelet worn — the MP bar (160 wide, a row by bracelet), the trailing value beyond it */
void yhud_mp(rtlvert1 *out, int32_t *n)
{
    float rect[4], uv[4];
    if (*g_hud.hidden_b || g_yhud_calls.magic_kind() == 3) return;
    const float row = magic_row();
    const float mp = *g_yhud.mp, max = *g_yhud.max_mp, trail = *g_yhud.mp_trail;
    const float q = f32((long double)mp / max);
    const float w = f32((long double)q * 160.0);
    if (trail != mp) {
        const float t = f32((long double)trail / max);
        const float tw = f32((long double)t * 160.0);
        rect[0] = (float)((long double)w + 32.0 - 0.5);
        rect[1] = 463.5f;
        rect[2] = (float)((long double)tw - w);
        rect[3] = 4.0f;
        uv[0] = (float)((long double)w * K256);
        uv[1] = (float)((long double)row * 4.0 * K256 + 0.140625);
        uv[2] = (float)(((long double)t - q) * 0.625);
        uv[3] = 0.015625f;
        quad(out, n, rect, uv);
    }
    rect[0] = 31.5f;
    rect[1] = 463.5f;
    rect[2] = w;
    rect[3] = 4.0f;
    uv[0] = 0.0f;
    uv[1] = (float)((long double)row * 4.0 * K256 + 0.09375);
    uv[2] = (float)((long double)q * 0.625);
    uv[3] = 0.015625f;
    quad(out, n, rect, uv);
}

/* YSF_004297c0: the MP suffice for the bracelet — its bar and its icon once more, pulsing (another phase and another column when charged) */
void yhud_mp_ready(rtlvert1 *out, int32_t *n)
{
    float rect[4], uv[4];
    if (*g_hud.hidden_b) return;
    const int32_t m = g_yhud_calls.magic_kind_a();
    if (m == 3) return;
    const uint8_t a = pulse_alpha(g_hud.pulse[*g_yhud.charge == 2 ? 1 : 0], 0xcc, -51.0);
    const uint32_t col = alpha_mul(*g_hud.color, a);
    if (!(*g_yhud.mp < (float)g_yhud.cost[m]) && *g_yhud.mp == *g_yhud.mp) {
        const float q = f32((long double)*g_yhud.mp / *g_yhud.max_mp);
        rect[0] = 31.5f;
        rect[1] = 463.5f;
        rect[2] = (float)((long double)q * 160.0);
        rect[3] = 4.0f;
        uv[0] = 0.0f;
        uv[1] = (float)((long double)magic_row() * 4.0 * K256 + 0.09375);
        uv[2] = (float)((long double)q * 0.625);
        uv[3] = 0.015625f;
        quad_c(out, n, rect, uv, col);
    }
    const float mp = *g_yhud.mp;
    if (!((float)g_yhud.cost[g_yhud_calls.magic_kind_b()] <= mp)) return;
    const float on = *g_yhud.charge == 2 ? 1.0f : 0.0f;
    if ((uint32_t)(*g_yhud.magic - 72) > 2) return;
    rect[0] = 2.5f;
    rect[1] = 450.5f;
    rect[2] = rect[3] = 24.0f;
    uv[0] = (float)((long double)on * 24.0 * K256 + 0.09375);
    uv[1] = (float)((long double)magic_row() * 24.0 * K256 + 0.1875);
    uv[2] = uv[3] = 0.09375f;
    quad_c(out, n, rect, uv, col);
}

/* YSF_00429ae0: the boost gauge, 52 high, emptied from the top; full (30000): pulsing, and drawn twice */
void yhud_boost(rtlvert1 *out, int32_t *n)
{
    if (*g_hud.hidden_b) return;
    const float v = *g_yhud.boost;
    uint8_t a = 0xdd;
    if (v >= 30000.0f) a = pulse_alpha(g_hud.pulse[2], 0x99, -102.0);
    const uint32_t col = alpha_mul(*g_hud.color, a);
    const float e = f32(1.0L - (long double)f32((long double)v / 30000.0));
    const long double y = (long double)e * 52.0, t = (long double)e * 0.203125;
    const float rect[4] = { -0.5f, (float)(y + 428.0 - 0.5), 48.0f, (float)(52.0L - y) };
    const float uv[4] = { 0.234375f, (float)(t + 0.484375), 0.1875f, (float)(0.203125L - t) };
    if (v >= 30000.0f) quad_c(out, n, rect, uv, col);
    quad_c(out, n, rect, uv, col);
}

static uint32_t clamp255(uint32_t v) { return v > 0xff ? 0xff : v; }

/* YSF_00429c80: unless hidden — the worn sword's, shield's, armour's and item's icons (grey, their text red, with none left) and the first
 * three's levels; "hp/max" (flag 4); a line per running boost, fading out over its last 255 frames; the hits' count and Exp rate; with
 * ShowFPS 1 the play time (not in the time attack); the play time to the statistics; the time attack's times; the boss rush's key lines */
void yhud_draw(const rhud *h)
{
    char buf[32], tbuf[256], line[60];
    if (*g_hud.hidden_b) return;
    if (g_rs->mode != 0x20041u) rs_select(0x20041u);
    const uint32_t col = *g_hud.color;
    for (int32_t i = 0; i < 4; i++) {
        const int32_t id = *g_yhud.worn[i];
        if (id == -1 || id == 255) continue;
        const int32_t left = g_yhud.count[id];
        if (left < 0) continue;
        rchannel c;
        uint32_t tint = 0xffffffffu;
        rs_channel_reset(&c);
        rs_channel_rect(&c, (float)(24 * i + 61), 431.0f, 22.4f, 22.4f, 1, 0);
        rs_channel_mode(&c, 0x24041u);
        rs_channel_tex(&c, g_hud.icons[id]);
        rs_channel_uv(&c, 0.0f, 0.0f, 1.0f, 1.0f);
        rs_channel_colors(&c, col, 0);
        if (!left) {
            rs_channel_colors(&c, col & 0xff303030u, 0);
            tint = 0xffff0000u;
        }
        rs_channel_draw(&c);
        if (i > 2) continue;
        const int32_t lv = g_yhud.level[id];
        float sz[2];
        if (lv == 2) strcpy(tbuf, "Max");
        else sprintf(tbuf, "Lv%d", (int)(lv + 1));
        rf_sys_measure(tbuf, sz);
        const float y = f32((long double)c.y + 24.0 - sz[1]);
        const float x = f32((long double)c.x + 22.0 - sz[0] - 1.0);
        rf_sys_draw(tbuf, 1, 0, x, y, tint & col, NULL);
    }
    if (h->flags & 4) {
        const int32_t mx = (int32_t)h->max_hp, hp = (int32_t)h->hp;
        snprintf(buf, sizeof buf, "%d/%d", (int)hp, (int)mx);
        yhud_text(buf, 160.0f, 440.0f, 1, (col & 0xffa1e4c9u) | 0xa1e4c9u);
    }
    if (*g_yhud.boosts & 0x10) {
        const uint32_t a = clamp255((uint32_t)*g_yhud.timer[2]);
        sprintf(buf, "mp speed x %1.1f", *g_yhud.boost_mp);
        rf_sys_draw(buf, 1, 0, 0.0f, 408.0f, alpha_mul((col & 0xffffff60u) | 0xffff60u, a), NULL);
    }
    if (*g_yhud.boosts & 8) {
        const uint32_t a = clamp255((uint32_t)*g_yhud.timer[1]);
        sprintf(buf, "def add + %2.1f", *g_yhud.boost_def);
        rf_sys_draw(buf, 1, 0, 0.0f, 400.0f, alpha_mul((col & 0xff6060ffu) | 0x6060ffu, a), NULL);
    }
    if (*g_yhud.boosts & 1) {
        const uint32_t a = clamp255((uint32_t)*g_yhud.timer[0]);
        sprintf(buf, "str add + %2.1f", *g_yhud.boost_str);
        rf_sys_draw(buf, 1, 0, 0.0f, 392.0f, alpha_mul((col & 0xffff6060u) | 0xff6060u, a), NULL);
    }
    if ((h->flags & 4) && *g_hud.player && *g_yhud.hits) {
        const long double t = u32fp(*g_yhud.timer[3]);
        const uint32_t a = clamp255((uint32_t)(int64_t)(t + t));
        const uint32_t c = alpha_mul((col & 0xfff19040u) | 0xf19040u, a);
        sprintf(buf, "HIT %d", (int)*g_yhud.hits);
        yhud_text(buf, 0.0f, 434.0f, 1, c);
        const float rate = f32(u32fp(*g_yhud.hits) * 0.009999999776482582 + 1.0);
        sprintf(tbuf, "exp rate x %1.2f", rate);
        rf_sys_draw(tbuf, 1, 0, 0.0f, 416.0f, c, NULL);
    }
    if (*g_yhud.show_fps == 1 && !*g_hud.ta_on) {
        g_yhud_calls.time_text(tbuf, (uint32_t)((uint64_t)*g_yhud.frames * 1000u / 60u));
        snprintf(line, sizeof line, "Play Time %s", tbuf);
        rf_sys_draw(line, 1, 0, 50.0f, 0.0f, 0xC000FFA0u, NULL);
    }
    g_yhud_calls.play_stat((uint32_t)((uint64_t)*g_yhud.frames * 1000u / 60u));
    if (*g_hud.ta_on) {
        rbmfont *const tf = g_hud.timer_font;
        float x;
        if (*g_hud.ta_unset) {
            rf_draw("--:--:---", 3, 0, 530.0f, 0.0f, 0xffffffffu, tf, NULL, 1, 1.0f);
            x = 530.0f;
        } else x = hud_time(*g_hud.ta_now, 490.0f, 0.0f, 1.0f, 1);
        rf_draw("/", 3, 0, f32((long double)x - 14.0), 0.0f, 0xffffffffu, tf, NULL, 1, 1.0f);
        hud_time(*g_hud.ta_split, f32((long double)x - 160.0), 0.0f, 1.0f, 1);
        const int32_t d = *g_yhud.difficulty, k = *g_hud.ta_stage;
        if (*g_hud.ta_unset) {
            rf_draw("--:--:---", 3, 0, 563.0f, 20.0f, 0xffffffffu, tf, NULL, 1, 0.7f);
            x = 563.0f;
        } else x = hud_time(g_hud.ta_records[48 * d], 535.0f, 20.0f, 0.7f, 0);
        rf_draw("/", 3, 0, f32(x87_rt(x) - 9.800000190734863), 20.0f, 0xffffffffu, tf, NULL, 1, 0.7f);
        hud_time(g_hud.ta_records[3 * (16 * d + k)], f32((long double)x - 112.0), 20.0f, 0.7f, 0);
    }
    if (!*g_yhud.rush) return;
    const uint8_t *pl = (const uint8_t *)*g_hud.player;
    if (*g_yhud.quick && pl && *g_yhud.quick_on) {
        const uint32_t c = (col & 0xffaaaaffu) | 0xaaaaffu;
        rf_sys_draw("Quick Save (F12)", 3, 0, 500.0f, 8.0f, c, NULL);
        if (((const gplayer *)pl)->unk_748) {
            rf_sys_draw("-LOAD-", 3, 0, 593.0f, 8.0f, c, NULL);
            rf_sys_draw("(F11) -DELETE-", 3, 0, 566.0f, 16.0f, (col & 0xff8888ffu) | 0x8888ffu, NULL);
        } else rf_sys_draw("-SAVE-", 3, 0, 593.0f, 8.0f, c, NULL);
    }
    if (*g_yhud.rush && !*g_yhud.fell)
        rf_sys_draw(*g_yhud.no_fall ? "No-Fall (F1): ON" : "No-Fall (F1): OFF", 3, 0, 534.0f, 0.0f, (col & 0xffff8888u) | 0xff8888u, NULL);
}
