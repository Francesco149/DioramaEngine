/* ysf/menreset.c — the camp menu's pages set up (GoWndMain2; Ys VI: gmlist.c, gmitem.c rm_*_reset), and its opening. See menu.h. */
#include "menu.h"
#include <stdio.h>
#include <string.h>
#include "../fild.h"
#include "../gmisc.h"
#include "../strutil.h"
#include "../gcache.h"
#include "../rterror.h"
#include "sprite.h"
#include "ysave.h"
#include "../crt.h"
#include "menstep.h"

#define G g_ym
#define MODE 0x24041u

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static void rect(void *p, uint32_t off, float x, float y, float w, float h) { rs_channel_rect(ym_ch(p, off), x, y, w, h, 2, 0); }
static void skin(void *p, uint32_t off, uint32_t tex, float u0, float v0, float u1, float v1)
{
    rchannel *c = ym_ch(p, off);
    rs_channel_mode(c, MODE);
    rs_channel_tex_id(c, tex);
    rs_channel_uv(c, u0, v0, u1, v1);
}
static void colors(void *p, uint32_t off, uint32_t col) { rs_channel_colors(ym_ch(p, off), col, 0); }
static void blink(void *p, uint32_t off) { rs_channel_blink(ym_ch(p, off), 1, 8); }
/* a colour now, or faded to */
static void tint(void *p, uint32_t off, uint32_t col, int fade)
{
    if (fade) rs_channel_fade(ym_ch(p, off), col, 0, 16.0f);
    else colors(p, off, col);
}
#define DIM(on) ((on) ? 0xffffffffu : 0xff808080u)

/* the pieces beside the 4:3 area (Ys VI: gmlist.c wide_pieces); two sheets, the wider one from 1.21 */
static void sides(void *p, uint32_t l, uint32_t r, uint32_t tex)
{
    const int wide = rs_aspect_x(0) >= 1.21;
    rchannel *a = ym_ch(p, l), *b = ym_ch(p, r);
    const float w = xf32(rs_fit_x(0.0, 2, 0));
    rs_channel_rect(a, 0.0f, 0.0f, w, xf32(fild_u32(*G.bb_h)), RCH_UNSCALED, 0);
    rs_channel_uv(a, 0.0f, 0.0f, wide ? 0.16796875f : 0.1015625f, 0.75f);
    rs_channel_mode(a, 0x20001);
    rs_channel_tex_id(a, wide ? tex : tex + 1);
    const double f3 = rs_fit_x(640.0, 3, 0);
    const float w2 = xf32((long double)f3 - rs_fit_x(640.0, 2, 0));
    rs_channel_rect(b, xf32(rs_fit_x(640.0, 2, 0)), 0.0f, w2, xf32(fild_u32(*G.bb_h)), RCH_UNSCALED, 0);
    rs_channel_uv(b, wide ? 0.83203125f : 0.8984375f, 0.0f, 1.0f, 0.75f);
    rs_channel_mode(b, 0x20001);
    rs_channel_tex_id(b, wide ? tex : tex + 1);
}

void ym_sides(void *p, uint32_t l, uint32_t r, uint32_t tex) { sides(p, l, r, tex); }

/* YSF_004c4a00: the tab bar: the open tab the one asked for */
void ym_tabs_reset(void)
{
    uint8_t *p = G.tabs;
    *(int32_t *)(void *)(p + 0xc) = ym_i32(p, 8);
    *(int32_t *)(void *)p = 0;
    *(int32_t *)(void *)(p + 4) = -1;
    sides(p, 0xbc, 0x168, 0x30);
    rect(p, 0x10, 0.0f, 0.0f, 640.0f, 480.0f);
    rs_channel_mode(ym_ch(p, 0x10), 0x20001);
    rs_channel_tex_id(ym_ch(p, 0x10), 0);
    rs_channel_uv(ym_ch(p, 0x10), 0.0f, 0.0f, 0.625f, 0.9375f);
    skin(p, 0x774, 0x3a, 0.0f, 0.5f, 0.75f, 1.0f);   /* no texture */
    colors(p, 0x774, 0);
    for (uint32_t i = 0; i < 8; i++) {
        const uint32_t c = 0x214 + 0xac * i;
        rect(p, c, (float)G.tab_def[4 * i + 2], -32.0f, 96.0f, 32.0f);
        skin(p, c, (uint32_t)G.tab_def[4 * i + 4], 0.0f, 0.0f, 0.75f, 0.5f);
        colors(p, c, 0xffffffffu);
    }
    rect(p, 0x820, (float)G.tab_def[4 * ym_i32(p, 0xc) + 2], -32.0f, 96.0f, 32.0f);
    skin(p, 0x820, 8, 0.0f, 0.0f, 0.75f, 0.5f);
    colors(p, 0x820, 0xffffffffu);
    rs_channel_blink(ym_ch(p, 0x820), 0, 8);
}

/* an item's picture by what is held: none −1, dark 0 */
static void item_tint(void *p, uint32_t off, int32_t n, uint32_t col, int fade)
{
    if (n > 0 || (n && n != -1)) tint(p, off, col, fade);
    else colors(p, off, n ? 0 : 0xff303030u);
}
/* YSF_004c6fa0: the equipment lit or dimmed */
void ym_equip_tint(int32_t on, int32_t fade)
{
    void *p = G.equip;
    const uint32_t col = DIM((uint8_t)on);
    fade = (uint8_t)fade;
    tint(p, 0x10, col, fade);
    for (uint32_t i = 0; i < 27; i++) {
        tint(p, 0x168 + 0xac * i, col, fade);
        item_tint(p, 0x138c + 0xac * i, G.equip_slot[10 * i + 1], col, fade);
    }
    for (uint32_t i = 0; i < 14; i++) tint(p, 0x25b0 + 0xac * i, col, fade);
}
/* YSF_004c5c90: the equipment: 27 cells by the slots' column and row, the worn ones' marks on theirs, the nine lamps */
void ym_equip_reset(void)
{
    uint8_t *p = G.equip;
    for (uint32_t i = 0; i < 27; i++) G.equip_slot[10 * i + 1] = g_ps->count[G.equip_slot[10 * i]];
    ym_equip_tint(0, 0);
    *(int32_t *)(void *)p = 0;
    *(int32_t *)(void *)(p + 8) = 272;
    *(int32_t *)(void *)(p + 0xc) = 40;
    const uint8_t *at = (const uint8_t *)(G.equip_slot - 1);   /* the slot's column, row */
    rect(p, 0x10, 272.0f, 40.0f, 256.0f, 256.0f);
    skin(p, 0x10, 9, 0.0f, 0.0f, 1.0f, 1.0f);
    const int32_t sel = 40 * ym_i32(p, 4);
    rect(p, 0xbc, (float)(40 * at[sel] + 282), (float)(48 * at[sel + 1] + 54), 40.0f, 40.0f);
    skin(p, 0xbc, 10, 0.0f, 0.5f, 0.15625f, 0.8125f);
    blink(p, 0xbc);
    for (uint32_t i = 0; i < 5; i++) rect(p, 0x25b0 + 0xac * i, 0.0f, 0.0f, 0.0f, 0.0f);
    for (uint32_t i = 0; i < 27; i++, at += 40) {
        const uint32_t k = 0xac * i;
        const int32_t x = 40 * at[0] + 272, y = 48 * at[1] + 40, id = G.equip_slot[10 * i];
        rect(p, 0x168 + k, (float)(x + 13), (float)(y + 17), 34.0f, 34.0f);
        rect(p, 0x138c + k, (float)(x + 14), (float)(y + 18), 32.0f, 32.0f);
        skin(p, 0x168 + k, 10, 0.0f, 0.0f, 0.1328125f, 0.265625f);
        skin(p, 0x138c + k, 0, 0.0f, 0.0f, 1.0f, 1.0f);
        ym_ch(p, 0x138c + k)->tex = G.icon[id];
        uint32_t m;
        if (id == g_ps->sword) m = 0x25b0;
        else if (id == g_ps->shield) m = 0x265c;
        else if (id == g_ps->armor) m = 0x2708;
        else if (id == g_ps->equip.acc[0]) m = 0x27b4;
        else if (id == g_ps->equip.acc[2]) m = 0x2860;
        else continue;
        rect(p, m, (float)(x + 13), (float)(y + 17), 34.0f, 34.0f);
    }
    for (uint32_t i = 0; i < 5; i++) skin(p, 0x25b0 + 0xac * i, 10, 0.1328125f, 0.0f, 0.265625f, 0.265625f);
    static const float lamp[3][2] = { { 340.0f, 249.0f }, { 329.0f, 270.0f }, { 349.0f, 270.0f } };
    for (uint32_t k = 0; k < 3; k++)
        for (uint32_t i = 0; i < 3; i++) {
            const uint32_t c = 0x290c + 0xac * (3 * k + i);
            rect(p, c, lamp[i][0] + 80.0f * (float)k, lamp[i][1], 6.0f, 11.0f);
            skin(p, c, 0x1f + k, 0.0f, 0.0f, 0.375f, 0.6875f);
        }
}

/* YSF_004c80d0: the items lit or dimmed */
void ym_items_tint(int32_t on, int32_t fade)
{
    void *p = G.items;
    const uint32_t col = DIM((uint8_t)on);
    fade = (uint8_t)fade;
    tint(p, 0x10, col, fade);
    for (uint32_t i = 0; i < 24; i++) {
        tint(p, 0x168 + 0xac * i, col, fade);
        const int32_t n = G.item_slot[9 * i + 1];
        item_tint(p, 0x1188 + 0xac * i, n > 0 ? n : 0, col, fade);
    }
    tint(p, 0x21a8, col, fade);
}
/* YSF_004c7730: the items */
void ym_items_reset(void)
{
    uint8_t *p = G.items;
    for (uint32_t i = 0; i < 24; i++) G.item_slot[9 * i + 1] = g_ps->count[G.item_slot[9 * i]];
    ym_items_tint(0, 0);
    *(int32_t *)(void *)p = 0;
    *(int32_t *)(void *)(p + 8) = 272;
    *(int32_t *)(void *)(p + 0xc) = 40;
    const uint8_t *at = (const uint8_t *)(G.item_slot - 1);
    rect(p, 0x10, 272.0f, 40.0f, 256.0f, 256.0f);
    skin(p, 0x10, 12, 0.0f, 0.0f, 1.0f, 1.0f);
    const int32_t sel = 36 * ym_i32(p, 4);
    rect(p, 0xbc, (float)(48 * at[sel] + 309), (float)(40 * at[sel + 1] + 50), 40.0f, 40.0f);
    skin(p, 0xbc, 10, 0.0f, 0.5f, 0.15625f, 0.8125f);
    blink(p, 0xbc);
    rect(p, 0x21a8, 0.0f, 0.0f, 0.0f, 0.0f);
    for (uint32_t i = 0; i < 24; i++, at += 36) {
        const uint32_t k = 0xac * i;
        const int32_t x = 48 * at[0] + 272, y = 40 * at[1] + 40, id = G.item_slot[9 * i];
        rect(p, 0x168 + k, (float)(x + 40), (float)(y + 13), 34.0f, 34.0f);
        rect(p, 0x1188 + k, (float)(x + 41), (float)(y + 14), 32.0f, 32.0f);
        skin(p, 0x168 + k, 10, 0.0f, 0.0f, 0.1328125f, 0.265625f);
        skin(p, 0x1188 + k, 0, 0.0f, 0.0f, 1.0f, 1.0f);
        ym_ch(p, 0x1188 + k)->tex = G.icon[id];
        if (id == g_ps->equip.acc[1]) rect(p, 0x21a8, (float)(x + 40), (float)(y + 13), 34.0f, 34.0f);
    }
    skin(p, 0x21a8, 10, 0.1328125f, 0.0f, 0.265625f, 0.265625f);
}

/* YSF_004c9c90: whether any place of a region is open (Ys VI: rm_flag_group) */
int ym_region_open(int32_t r)
{
    static const uint8_t in[6][6] = { { 1, 0 }, { 5, 2, 7, 19, 8, 9 }, { 4, 1, 5, 6, 10 }, { 4, 3, 11, 20, 12 }, { 5, 4, 13, 14, 15, 16 }, { 2, 17, 18 } };
    if ((uint32_t)r > 5) return 0;
    for (int i = 1; i <= in[r][0]; i++)
        if (G.flag[in[r][i]]) return 1;
    return 0;
}
static void fade_in(void *p, uint32_t off) { rs_channel_fade(ym_ch(p, off), 0xffffffffu, 0, 24.0f); }
/* YSF_004c8b60: the items' other panel: the two-row question, the map of the regions and their places (Ys VI: rm_flags_reset) */
void ym_flags_reset(void)
{
    uint8_t *p = G.flags;
    *(int32_t *)(void *)p = 0;
    for (uint32_t c = 0x10; c < 0x2c0; c += 0xac) colors(p, c, 0);
    sides(p, 0x268c, 0x2738, 0x32);
    skin(p, 0x10, 13, 0.0f, 0.0f, 1.0f, 0.5f);
    skin(p, 0xbc, 13, 0.0f, 0.578125f, 0.546875f, 0.75f);
    blink(p, 0xbc);
    skin(p, 0x168, 13, 0.0f, 0.75f, 0.5f, 0.875f);
    skin(p, 0x214, 13, 0.0f, 0.875f, 0.5f, 1.0f);
    rect(p, 0x2c0, 0.0f, 0.0f, 640.0f, 480.0f);
    skin(p, 0x2c0, 36, 0.0f, 0.0f, 0.625f, 0.9375f);
    rs_channel_colors(ym_ch(p, 0x2c0), 0, 0x808080u);
    for (int32_t i = 0; i < 6; i++) {
        const uint32_t c = 0x440 + 0xac * (uint32_t)i;
        const float *at = (const float *)(const void *)(G.region + 10 * i);
        const double v = (double)i * 32.0 + (ym_region_open(i) ? 1.0 : 193.0);
        rect(p, c, at[0], at[1], 191.0f, 31.0f);
        skin(p, c, 36, 0.8134765625f, xf32(v * 0.001953125), 1.0f, xf32((v + 31.0) * 0.001953125));
        fade_in(p, c);
    }
    const int32_t reg = ym_i32(p, 0x2684);
    const float *at = (const float *)(const void *)(G.region + 10 * reg);
    rect(p, 0x848, at[0], at[1], 191.0f, 31.0f);
    skin(p, 0x848, 36, 0.8134765625f, 0.75f, 1.0f, 0.810546875f);
    fade_in(p, 0x848);
    blink(p, 0x848);
    int32_t *cnt = (int32_t *)(void *)(p + 0x36c);
    for (int i = 0; i < 21; i++) cnt[i] = 0;   /* six counts; the rest falls on the next channel */
    for (int j = 0; j < 21; j++) {
        const uint32_t k = G.place_order[j], c = 0x8f4 + 0xac * k;
        const int32_t g = G.flag_group[10 * k];
        rect(p, c, ((const float *)(const void *)G.flag_group)[10 * k - 2], xf32(fild_u32((uint32_t)(24 * cnt[g])) + G.region_y[g]), 64.0f, 24.0f);
        if (G.flag[k]) cnt[g]++;
        const double v = (double)k * 24.0;
        skin(p, c, 36, 0.625f, xf32(v * 0.001953125), 0.6875f, xf32((v + 24.0) * 0.001953125));
        fade_in(p, c);
    }
    for (uint32_t i = 0; i < 21; i++) {
        if (!G.flag[i]) continue;
        const double v = (double)i * 24.0;
        rs_channel_uv(ym_ch(p, 0x8f4 + 0xac * i), 0.6875f, xf32(v * 0.001953125), 0.75f, xf32((v + 24.0) * 0.001953125));
    }
    const int32_t pl = ym_i32(p, 0x2688);
    const rchannel *d = ym_ch(p, 0x8f4 + 0xac * (uint32_t)pl);
    rect(p, 0x1710, d->x, d->y, 64.0f, 24.0f);
    skin(p, 0x1710, 36, 0.75f, 0.0f, 0.8125f, 0.046875f);
    fade_in(p, 0x1710);
    blink(p, 0x1710);
    for (uint32_t i = 0; i < 21; i++) {
        const uint32_t c = 0x17bc + 0xac * i;
        rect(p, c, G.place_mark[2 * i], G.place_mark[2 * i + 1], 16.0f, 16.0f);
        skin(p, c, 36, 0.0f, 0.96875f, 0.015625f, 1.0f);
        fade_in(p, c);
    }
    for (uint32_t i = 0; i < 21; i++) {
        const int32_t g = G.flag_group[10 * i];
        if (ym_region_open(g) && g == reg) rs_channel_uv(ym_ch(p, 0x17bc + 0xac * i), 0.015625f, 0.96875f, 0.03125f, 1.0f);
    }
    rect(p, 0x25d8, G.place_mark[2 * pl], G.place_mark[2 * pl + 1], 16.0f, 16.0f);
    skin(p, 0x25d8, 36, 0.03125f, 0.96875f, 0.046875f, 1.0f);
    fade_in(p, 0x25d8);
    *(int32_t *)(void *)(p + 0x430) = 0;
    skin(p, 0x384, 23, 0.0f, 0.0f, 0.25f, 0.25f);
    rs_channel_colors(ym_ch(p, 0x384), 0, 0x808080u);
}

/* the description bar: three arrows from (x, y), the box's plate, the item's picture (twice) */
static void info_reset(float x, float y, float px, float py, float ph, uint32_t tex, float bx, float by)
{
    uint8_t *p = G.info;
    rect(p, 0x0, x, y, 32.0f, 32.0f);
    rect(p, 0xac, x + 188.0f, y, 32.0f, 32.0f);
    rect(p, 0x158, x + 12.0f, y + 32.0f, 32.0f, 32.0f);
    rect(p, 0x204, px, py, 512.0f, ph);
    skin(p, 0x204, tex, 0.0f, 0.0f, 1.0f, 1.0f);
    colors(p, 0x204, 0xffffffffu);
    rect(p, 0xb70, bx, by, 128.0f, 128.0f);
    rs_channel_uv(ym_ch(p, 0xb70), 0.0f, 0.0f, 1.0f, 1.0f);
    rs_channel_mode(ym_ch(p, 0xb70), MODE);
    colors(p, 0xb70, 0xffffffu);
    rect(p, 0xc24, bx, by, 128.0f, 128.0f);
    rs_channel_uv(ym_ch(p, 0xc24), 0.0f, 0.0f, 1.0f, 1.0f);
    rs_channel_mode(ym_ch(p, 0xc24), 0xc1);
    colors(p, 0xc24, 0xffffffu);
    *(int32_t *)(void *)(p + 0xc20) = 0;
    *(int32_t *)(void *)(p + 0xcd4) = 0;
}
/* YSF_004cb250: the menu's */
void ym_info_reset(void) { info_reset(236.0f, 314.0f, 85.0f, 302.0f, 134.0f, 30, 88.0f, 304.0f); }
/* YSF_004cb4e0: the shop's */
void ysh_info_reset(void) { info_reset(176.0f, 343.0f, 156.0f, 328.0f, 128.0f, 9, 30.0f, 328.0f); }

/* YSF_004cc420: the status panel at (x, y) */
void ym_stats_reset(int32_t tex, int32_t x, int32_t y)
{
    uint8_t *p = G.stats;
    *(int32_t *)(void *)p = x;
    *(int32_t *)(void *)(p + 4) = y;
    rect(p, 0x8, (float)x, (float)y, 128.0f, 208.0f);
    skin(p, 0x8, (uint32_t)tex, 0.0f, 0.0f, 0.5f, 0.8125f);
    skin(p, 0xb4, (uint32_t)tex, 0.6875f, 0.1875f, 0.71875f, 0.25f);
    rect(p, 0x20c, (float)(x + 34), (float)(y + 144), 24.0f, 24.0f);
    skin(p, 0x20c, (uint32_t)tex, 0.6875f, 0.0f, 0.8125f, 0.125f);
    rect(p, 0x160, (float)(x + 34), (float)(y + 164), 24.0f, 24.0f);
    skin(p, 0x160, (uint32_t)tex, 0.8125f, 0.0f, 0.9375f, 0.125f);
}

/* YSF_004ce000: the save slots lit or dimmed */
void ym_saves_tint(int32_t on, int32_t fade)
{
    void *p = G.saves;
    const uint32_t col = DIM((uint8_t)on);
    tint(p, 0x4, col, (uint8_t)fade);
    for (uint32_t i = 0; i < 16; i++) tint(p, 0x15c + 0xac * i, col, (uint8_t)fade);
}
/* YSF_004cd690: the save slots' list: at the slot used last when `last` is 1; the page's eight files read */
void ym_saves_reset(int32_t last)
{
    char name[256];
    uint8_t *p = G.saves;
    int32_t *page = (int32_t *)(void *)(p + 0xc1c), *sel = (int32_t *)(void *)(p + 0xc20);
    *(int32_t *)(void *)p = 0;
    if ((uint8_t)last == 1) {
        *sel = *G.save_slot & 7;
        *page = *G.save_slot >> 3;
    }
    rect(p, 0x4, 64.0f, 72.0f, 512.0f, 368.0f);
    skin(p, 0x4, 14, 0.0f, 0.0f, 1.0f, 0.71875f);
    rect(p, 0xb0, 88.0f, (float)(44 * *sel + 82), 464.0f, 40.0f);
    skin(p, 0xb0, 14, 0.0f, 0.796875f, 0.90625f, 0.875f);
    blink(p, 0xb0);
    for (int32_t i = 0; i < 8; i++) {
        const uint32_t c = 0x15c + 0xac * (uint32_t)i;
        const float v = i == *page ? 0.875f : 0.9375f;
        rect(p, c, (float)(128 + 50 * i), 44.0f, 48.0f, 32.0f);
        skin(p, c, 14, xf32((double)(48 * i) * 0.001953125), v, xf32((double)(48 * i + 48) * 0.001953125), v + 0.0625f);
    }
    for (int32_t i = 0; i < 8; i++) {
        const uint32_t c = 0x6bc + 0xac * (uint32_t)i;
        ysaveinfo *s = &G.save[i];
        rect(p, c, 88.0f, (float)(82 + 44 * i), 464.0f, 40.0f);
        skin(p, c, 14, 0.0f, 0.71875f, 0.90625f, 0.796875f);
        sprintf(name, "ysf_%02d.nacci", i + 8 * *page);
        s->status = ysv_info(name, (uint8_t *)s);
        strcpy(s->place, s->raw);
        str_subst_apply(s->place, 0x30);
    }
    ym_saves_tint(0, 0);
}

/* the questions (Ys VI: gmlist.c panel_reset) */
static void ask_reset(uint8_t *p, int n, uint32_t tex)
{
    static const float u[4] = { 0.0f, 0.109375f, 0.21875f, 0.328125f };
    *(int32_t *)(void *)p = 0;
    for (int i = 0; i < n + 2; i++) colors(p, 0x10 + 0xac * (uint32_t)i, 0);
    skin(p, 0x10, tex, 0.0f, 0.0f, 0.9375f, 0.8125f);
    skin(p, 0xbc, tex, 0.328125f, 0.828125f, 0.46484375f, 1.0f);
    blink(p, 0xbc);
    for (int i = 0; i < n; i++) skin(p, 0x168 + 0xac * (uint32_t)i, tex, u[i], 0.875f, u[i + 1], 1.0f);
}
/* YSF_004ceb80: the two-row one: the page it goes back to (0: 6) */
void ym_ask_c_reset(int32_t ret)
{
    *(int32_t *)(void *)(G.ask_c + 0x2c0) = ret ? ret : 6;
    ask_reset(G.ask_c, 2, 17);
}
/* YSF_004cf3b0 */
void ym_ask_a_reset(void) { ask_reset(G.ask_a, 3, 15); }
/* YSF_004cfc90 */
void ym_ask_b_reset(void) { ask_reset(G.ask_b, 3, 16); }

/* YSF_004d2f10: the extras: three pictures, the light on the chosen one */
void ym_extra_reset(void)
{
    uint8_t *p = G.extra;
    *(int32_t *)(void *)p = 0;
    for (uint32_t i = 0; i < 3; i++) {
        const uint32_t c = 0xc + 0xac * i;
        rect(p, c, 192.0f, 44.0f + 128.0f * (float)i, 256.0f, 128.0f);
        skin(p, c, 0x1a + i, 0.0f, 0.0f, 1.0f, 1.0f);
        colors(p, c, 0xff808080u);
    }
    const rchannel *s = ym_ch(p, 0xc + 0xac * (uint32_t)ym_i32(p, 4));
    rect(p, 0x210, s->x, s->y, s->w, s->h);
    skin(p, 0x210, 0x1d, 0.0f, 0.0f, 1.0f, 1.0f);
    colors(p, 0x210, 0x66ffffffu);
    blink(p, 0x210);
}
/* YSF_004d35b0: the pictures' chapters */
void ym_extra2_reset(void)
{
    static const float u[4] = { 0.0f, 0.3333f, 0.6666f, 1.0f };
    uint8_t *p = G.extra2;
    const int32_t sel = ym_i32(p, 4);
    *(int32_t *)(void *)p = 0;
    for (int32_t i = 0; i < 3; i++) {
        const uint32_t c = 0x8 + 0xac * (uint32_t)i;
        rect(p, c, 192.0f + 85.0f * (float)i, 420.0f, 85.0f, 32.0f);
        skin(p, c, 0x2d, u[i], sel == i ? 0.5f : 0.0f, u[i + 1], sel == i ? 1.0f : 0.5f);
    }
    const rchannel *s = ym_ch(p, 0x8 + 0xac * (uint32_t)sel);
    rect(p, 0x20c, s->x, s->y, s->w, s->h);
    skin(p, 0x20c, 0x1d, 0.0f, 0.0f, 1.0f, 1.0f);
    colors(p, 0x20c, 0x66ffffffu);
    blink(p, 0x20c);
}

/* YSF_004d7dc0: the help's picture (the last one kept: the pointer to its path), faded in */
void ym_help_load(void)
{
    uint8_t *p = G.help;
    const char *path = G.help_pic[ym_i32(p, 0)];
    const char **last = (const char **)(void *)(p + 0x1228);
    if (*last != path || !*G.help_tex) {
        *last = path;
        rc_release(*G.help_tex, 0);
        *G.help_tex = NULL;
        *G.help_tex = rc_tex_load(path, 25, 1, 0, NULL, 1);
        if (!*G.help_tex) {
            char msg[300];
            rt_format(msg, sizeof msg, (int32_t)0x80004005u, path, 0);
            rt_throw(10937, ".\\yoshi\\go_wndmain2.cpp", msg);
        }
        ym_ch(p, 0x117c)->tex = (IDirect3DBaseTexture9 *)*G.help_tex;
    }
    rs_channel_fade(ym_ch(p, 0x117c), 0xffffffffu, 0, 16.0f);
}
/* YSF_004d7520: the help: twelve numbers with their marks (a page seen; the first three from the start), the picture. The light
 * goes to the number chosen (0x5fc69c), the picture is the page shown (0x5fc6a0) */
void ym_help_reset(void)
{
    uint8_t *p = G.help;
    const int32_t sel = ym_i32(p, 0);
    for (int32_t i = 0; i < 12; i++) {
        const uint32_t c = 0x4 + 0xac * (uint32_t)i;
        const double u = (double)i * 40.0;
        rect(p, c, (float)(76 + 40 * i), 428.0f, 40.0f, 40.0f);
        skin(p, c, 0x2f, xf32(u * 0.001953125), 0.0f, xf32((u + 40.0) * 0.001953125), 0.625f);
        tint(p, c, 0xff808080u, 1);
    }
    tint(p, 0x4 + 0xac * (uint32_t)sel, 0xffffffffu, 1);
    if (!G.help_seen[0]) G.help_seen[0] = G.help_seen[1] = G.help_seen[2] = 1;
    for (int32_t i = 0; i < 12; i++) {
        const uint32_t c = 0x814 + 0xac * (uint32_t)i;
        const double u = (double)i * 40.0;
        rect(p, c, (float)(76 + 40 * i), 428.0f, 40.0f, 16.0f);
        skin(p, c, 0x2f, xf32(u * 0.001953125), 0.625f, xf32((u + 40.0) * 0.001953125), 0.875f);
        tint(p, c, G.help_seen[i] ? 0xff808080u : 0, 1);
    }
    if (G.help_seen[sel]) tint(p, 0x814 + 0xac * (uint32_t)sel, 0xffffffffu, 1);
    rect(p, 0x10d0, 64.0f, 40.0f, 512.0f, 390.0f);
    skin(p, 0x10d0, 0x2e, 0.0f, 0.0f, 1.0f, 0.76171875f);
    rect(p, 0x117c, 64.0f, 40.0f, 512.0f, 512.0f);
    skin(p, 0x117c, 0, 0.0f, 0.0f, 1.0f, 1.0f);
    ym_ch(p, 0x117c)->tex = (IDirect3DBaseTexture9 *)*G.help_tex;
    rs_channel_fade(ym_ch(p, 0x117c), 0xffffffffu, 0, 16.0f);
    *(int32_t *)(void *)(p + 0x1228) = 0;
    const rchannel *s = ym_ch(p, 0x4 + 0xac * (uint32_t)ym_i32(p - 4, 0));
    rect(p, 0x1024, s->x, s->y, s->w, s->h);
    skin(p, 0x1024, 0x1d, 0.0f, 0.0f, 1.0f, 1.0f);
    colors(p, 0x1024, 0x66ffffffu);
    blink(p, 0x1024);
    ym_help_load();
}

/* YSF_004d1340: the settings: eleven rows (the ninth's text by the music's set), the switches' marks, the three sliders, the two questions */
void ym_config_reset(void)
{
    uint8_t *p = G.config;
    const int32_t pack = *g_yms.bgm_pack, sel = ym_i32(p, 4);
    *(int32_t *)(void *)p = 0;
    rect(p, 0x8, 64.0f, 36.0f, 512.0f, 404.0f);
    skin(p, 0x8, 0x12, 0.0f, 0.0f, 1.0f, 0.7890625f);
    int32_t y = 60;
    for (int32_t i = 0; i < 11; i++) {
        const uint32_t c = 0xb4 + 0xac * (uint32_t)i;
        const int32_t k = i == 8 && pack > 0 ? (pack >= 3 ? 13 : 10 + pack) : i;
        const int32_t u = g_yms.row_uv[2 * k + 0], v = g_yms.row_uv[2 * k + 1];
        rect(p, c, i < 7 ? 112.0f : i == 7 ? 256.0f : 192.0f, (float)y, 256.0f, 32.0f);
        skin(p, c, 0x13, xf32(u * 0.001953125), xf32(v * 0.001953125), xf32((u + 256) * 0.001953125), xf32((v + 32) * 0.001953125));
        y += i == 6 ? 36 : i == 7 || i == 8 ? 30 : 34;
    }
    const rchannel *r = ym_ch(p, 0xb4 + 0xac * (uint32_t)sel);
    rect(p, 0x818, r->x, r->y, r->w, r->h);
    skin(p, 0x818, 0x13, 0.0f, 0.4375f, 0.5f, 0.5f);
    blink(p, 0x818);
    if (sel == 7) rect(p, 0x818, r->x, r->y, 112.0f, r->h);
    else if (sel == 8) rect(p, 0x818, xf32((long double)r->x + 32.0), r->y, xf32((long double)r->w - 64.0), r->h);
    rect(p, 0x8c4, 576.0f, 144.0f, 64.0f, 256.0f);
    skin(p, 0x8c4, 0x22, 0.0f, 0.0f, 1.0f, 1.0f);
    rect(p, 0x970, 0.0f, 144.0f, 64.0f, 256.0f);
    skin(p, 0x970, 0x23, 0.0f, 0.0f, 1.0f, 1.0f);
    rm_slider *sl = (rm_slider *)(void *)(p + 0xcd0);
    const int32_t vol[3] = { *g_yms.vol_music, *g_yms.vol_se, *g_yms.vol_voice };
    for (int32_t i = 0; i < 3; i++) {
        r = ym_ch(p, 0xb4 + 0xac * (uint32_t)i);
        rm_slider_set(&sl[i], crt_ftol((long double)r->x + 296.0), crt_ftol(r->y), vol[i], 1024, 12 + i);
    }
    rm_pick_reset((mi_picker *)(void *)(p + 0x112c), crt_ftol(ym_ch(p, 0x6c0)->x), 188, 15);
    rm_pick_reset((mi_picker *)(void *)(p + 0x13f0), crt_ftol(ym_ch(p, 0x76c)->x), 188, 16);
    for (uint32_t i = 0; i < 4; i++) {
        const uint32_t c = 0xa1c + 0xac * i;
        rect(p, c, 458.0f, (float)(162 + 34 * (int32_t)i), 32.0f, 32.0f);
        rs_channel_mode(ym_ch(p, c), MODE);
        rs_channel_tex_id(ym_ch(p, c), 0x13);
    }
    ym_marks_uv();
    for (uint32_t i = 0; i < 11; i++) colors(p, 0xb4 + 0xac * i, 0xff808080u);
    for (uint32_t i = 0; i < 4; i++) colors(p, 0xa1c + 0xac * i, 0xff808080u);
}

/* YSF_004d3e50: a chapter's pictures: 32 names, the light on the one picked */
void ym_pics_reset(void)
{
    uint8_t *p = G.pics;
    *(int32_t *)(void *)p = 0;
    rect(p, 0x1c, 20.0f, 40.0f, 600.0f, 400.0f);
    skin(p, 0x1c, 0x25, 0.0f, 0.0f, 0.5859375f, 0.78125f);
    ym_pics_sheet(9169);
    for (uint32_t i = 0; i < 32; i++) {
        const uint32_t c = 0xc8 + 0xac * i;
        rs_channel_mode(ym_ch(p, c), MODE);
        rect(p, c, (float)(g_yms.pic_uv[2 * i + 0] + 64), (float)(g_yms.pic_uv[2 * i + 1] + 80), 126.0f, 32.0f);
    }
    const int32_t sel = ym_i32(p, 4);
    const rchannel *r = ym_ch(p, 0xc8 + 0xac * (uint32_t)sel);
    const uint8_t *seen = ym_pic_rec(sel);
    rect(p, 0x16f4, r->x, r->y, r->w, r->h);
    skin(p, 0x16f4, 8, 0.0f, 0.0f, 0.75f, 0.5f);
    colors(p, 0x16f4, seen && *seen ? 0xffffffffu : 0x60ffffffu);
    rect(p, 0x17a0, r->x, r->y, r->w, r->h);
    skin(p, 0x17a0, 0x1d, 0.0f, 0.0f, 1.0f, 1.0f);
    colors(p, 0x17a0, 0x66ffffffu);
    blink(p, 0x17a0);
    colors(p, 0x1c, 0xff808080u);
    for (uint32_t i = 0; i < 32; i++) colors(p, 0xc8 + 0xac * i, 0xff808080u);
}

/* YSF_004d5490: a picture's page: the two buttons, the two sides' lines (24 lower on the second table's pages, 24 higher on the first's) */
void ym_book_reset(void)
{
    uint8_t *p = G.book;
    const int swap = G.extra[8] != 0, dy = swap ? 24 : -24;
    const int32_t sel = ym_i32(p - 4, 0);
    *(int32_t *)(void *)(p - 8) = 0;
    rect(p, 0, 20.0f, 40.0f, 600.0f, 400.0f);
    skin(p, 0, swap ? 0x2a : 0x2c, 0.0f, 0.0f, 0.5859375f, 0.78125f);
    rect(p, 0xac, 192.0f, 420.0f, 85.0f, 32.0f);
    skin(p, 0xac, 0x2d, 0.0f, sel == 0 ? 0.5f : 0.0f, 0.3333f, sel == 0 ? 1.0f : 0.5f);
    rect(p, 0x158, 362.0f, 420.0f, 85.0f, 32.0f);
    skin(p, 0x158, 0x2d, 0.6666f, sel == 1 ? 0.5f : 0.0f, 1.0f, sel == 1 ? 1.0f : 0.5f);
    for (int32_t i = 0; i < 2; i++) {
        const uint32_t a = 0x408 + 0x158 * (uint32_t)i, b = 0x2b0 + 0xac * (uint32_t)i;
        rect(p, a, (float)(80 + 264 * i), (float)(198 + dy), 32.0f, 32.0f);
        rect(p, a + 0xac, (float)(80 + 264 * i), (float)(293 + dy), 32.0f, 32.0f);
        rect(p, b, (float)(68 + 264 * i), 52.0f, 240.0f, 128.0f);
        rs_channel_mode(ym_ch(p, b), MODE);
        rs_channel_uv(ym_ch(p, b), 0.0f, 0.0f, 0.9375f, 1.0f);
        colors(p, b, 0xffffffffu);
    }
    rect(p, 0x810, 344.0f, 150.0f, 32.0f, 32.0f);
    rect(p, 0x8bc, 344.0f, 245.0f, 32.0f, 32.0f);
    rect(p, 0x6b8, 68.0f, 128.0f, 240.0f, 216.0f);
    rs_channel_mode(ym_ch(p, 0x6b8), MODE);
    rs_channel_uv(ym_ch(p, 0x6b8), 0.0f, 0.0f, 0.9375f, 0.84375f);
    colors(p, 0x6b8, 0xffffffffu);
    rect(p, 0x764, 90.0f, 56.0f, 184.0f, 72.0f);
    rs_channel_mode(ym_ch(p, 0x764), MODE);
    rs_channel_uv(ym_ch(p, 0x764), 0.0f, 0.0f, 0.71875f, 0.5625f);
    colors(p, 0x764, 0xffffffffu);
    const rchannel *s = ym_ch(p, 0xac + 0xac * (uint32_t)sel);
    rect(p, 0x204, s->x, s->y, s->w, s->h);
    skin(p, 0x204, 0x1d, 0.0f, 0.0f, 1.0f, 1.0f);
    colors(p, 0x204, 0x66ffffffu);
    blink(p, 0x204);
    colors(p, 0, 0xff808080u);
    colors(p, 0xac, 0xff808080u);
    colors(p, 0x158, 0xff808080u);
}

/* YSF_004c3da0 (Ys VI: main2_open): the menu opened on a tab (0, 1, 2, 4: its page 0, 4, 8, 17); any other keeps the page, and the sprites'
 * set is what lay on retail's stack (no caller does) */
void ym_open(void *o, int32_t tab)
{
    wg_main2 *w = o;
    const int32_t *in = (const int32_t *)(const void *)((const uint8_t *)G.in_slots + 52 * *G.in_idx);
    int32_t set = -1;
    w->tab = tab;
    w->cur_x = in[0];
    w->cur_y = in[1];
    switch (tab) {
    case 0: w->state = 0; set = 0; break;
    case 1: w->state = 4; set = 1; break;
    case 2: w->state = 8; set = 2; break;
    case 4: w->state = 17; set = 4; break;
    default: break;
    }
    yspr_load(set);
    yspr_text_init();
    ym_tabs_reset();
    ym_equip_reset();
    ym_items_reset();
    ym_flags_reset();
    ym_info_reset();
    ym_stats_reset(11, 114, 38);
    ym_saves_reset(1);
    ym_ask_a_reset();
    ym_ask_b_reset();
    ym_ask_c_reset(w->state);
    ym_config_reset();
    ym_extra_reset();
    ym_extra2_reset();
    ym_pics_reset();
    ym_book_reset();
    ym_help_reset();
    *(int32_t *)(void *)(G.top - 8) = w->state;
    G.top[0xac] = 1;
    ym_ch(G.top, 0)->mode = MODE;
    w->steps = 0;
}

/* the pages' static constructors (Ys VI: gminit.c): every channel off the screen, what they hold cleared */
static void chans(void *p, uint32_t off, int n) { for (int i = 0; i < n; i++) rs_channel_reset(ym_ch(p, off + 0xacu * (uint32_t)i)); }
static void zero(void *p, uint32_t off, int n) { memset((uint8_t *)p + off, 0, 4u * (uint32_t)n); }
/* YSF_004c7590 */
void ym_items_new(void)
{
    chans(G.items, 0x10, 2);
    chans(G.items, 0x168, 48);
    chans(G.items, 0x21a8, 1);
    chans(G.items, 0x2254, 4);
    zero(G.items, 4, 1);
}
/* YSF_004c88f0 */
void ym_flags_new(void)
{
    chans(G.flags, 0x10, 2);
    chans(G.flags, 0x168, 2);
    chans(G.flags, 0x2c0, 1);
    chans(G.flags, 0x384, 1);
    chans(G.flags, 0x440, 6);
    chans(G.flags, 0x848, 1);
    chans(G.flags, 0x8f4, 21);
    chans(G.flags, 0x1710, 1);
    chans(G.flags, 0x17bc, 21);
    chans(G.flags, 0x25d8, 1);
    chans(G.flags, 0x268c, 2);
    zero(G.flags, 0x438, 1);
}
/* YSF_004d0460 (EDI): a picker's */
void ym_picker_new(void *p)
{
    chans(p, 0x14, 2);
    chans(p, 0x16c, 2);
}
/* YSF_004d11b0 */
void ym_config_new(void)
{
    chans(G.config, 8, 1);
    chans(G.config, 0xb4, 11);
    chans(G.config, 0x818, 3);
    chans(G.config, 0xa1c, 4);
    chans(G.config, 0xcec, 2);
    chans(G.config, 0xe60, 2);
    chans(G.config, 0xfd4, 2);
    ym_picker_new(G.config + 0x112c);
    ym_picker_new(G.config + 0x13f0);
    zero(G.config, 4, 1);
}
/* YSF_004d3d10 */
void ym_pics_new(void)
{
    chans(G.pics, 0x1c, 1);
    chans(G.pics, 0xc8, 32);
    chans(G.pics, 0x1648, 3);
    zero(G.pics, 4, 6);
    zero(G.pics, 0x184c, 1);
}
/* YSF_004d51c0 */
void ym_book_new(void)
{
    uint8_t *p = G.book;
    chans(p, 0, 1);
    chans(p, 0xac, 2);
    chans(p, 0x204, 1);
    chans(p, 0x2b0, 2);
    chans(p, 0x408, 4);
    chans(p, 0x6b8, 2);
    chans(p, 0x810, 2);
    zero(p - 4, 0, 1);
    zero(p, 0x968, 4);
    for (uint32_t i = 0; i < 8; i++) p[0x978 + 0x200 * i] = 0;
    for (uint32_t i = 0; i < 12; i++) p[0x1978 + 0x100 * i] = 0;
}

/* the pages Ys VI's kin leave to the CRT's initializers alone (entered by their tail jumps; no IDA function) */
/* YSF_004c59e0 */
void ym_equip_new(void) { chans(G.equip, 0x10, 70); zero(G.equip, 4, 1); }
/* YSF_004cb1d0: the texts' first bytes too */
void ym_info_new(void)
{
    chans(G.info, 0, 4);
    chans(G.info, 0xb70, 1);
    chans(G.info, 0xc24, 1);
    zero(G.info, 0xc1c, 2);
    zero(G.info, 0xcd0, 2);
    for (uint32_t t = 0x5f0; t <= 0x8b0; t += 0x2c0) G.info[t] = G.info[t + 0x80] = G.info[t + 0xa0] = G.info[t + 0xc0] = 0;
}
/* YSF_004cd580 */
void ym_saves_new(void) { chans(G.saves, 4, 18); }
/* YSF_004cf300 */
void ym_ask_a_new(void) { chans(G.ask_a, 0x10, 5); }
/* YSF_004cfbe0 */
void ym_ask_b_new(void) { chans(G.ask_b, 0x10, 5); }
/* YSF_004cead0 */
void ym_ask_c_new(void) { chans(G.ask_c, 0x10, 4); }
/* YSF_004d2e60 */
void ym_extra_new(void) { chans(G.extra, 0xc, 4); zero(G.extra, 4, 1); }
/* YSF_004d3500 */
void ym_extra2_new(void) { chans(G.extra2, 8, 4); *(uint32_t *)(void *)(G.extra2 + 4) = 1; }
/* YSF_004d73f0 */
void ym_help_new(void)
{
    chans(G.help, 4, 27);
    zero(G.help - 4, 0, 2);
    zero(G.help, 0x1228, 1);
    zero(G.help, 0x1230, 1);
}
/* YSF_004d90b0: the shop's commands (from here on the shop's pages) */
void ysh_cmd_new(void) { chans(G.sh_cmd, 4, 6); }
/* YSF_004d9960 */
void ysh_list_new(void) { chans(G.sh_list, 8, 21); }
/* YSF_004da9d0 */
void ysh_qty_new(void) { chans(G.sh_qty, 8, 6); }
/* YSF_004dcb30 */
void ysh_ask_new(void) { chans(G.sh_ask, 0x10, 4); }
/* YSF_004db900 */
void ysh_up_new(void) { chans(G.sh_up, 0x10, 43); zero(G.sh_up, 4, 1); }
