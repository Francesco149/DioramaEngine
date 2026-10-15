/* rmenu.c — the pause menu's draw. See rmenu.h. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "rmenu.h"
#include "strutil.h"
#include "rxform.h"

static rm_slot40 s_grid20[20], s_grid15[15];
static rm_slot36 s_grid9[9], s_grid8[8];
static rm_cslot s_cgrid12[12], s_cgrid32[32], s_cgrid24[24];
static int32_t s_active_id;
static uint8_t s_flags[15];
static rm_saveinfo s_saves[8];
static uint8_t s_menu[RM_MENU_SIZE] __attribute__((aligned(16)));
uint8_t *g_rm_menu = s_menu;
static int32_t s_flag_group[15 * 10];
/* PORT-DEBT(menu-grids, stub, 0x558738): the slot grids' initial .data contents (0x558738..0x5598a8:
 * positions, icons, links) are not transcribed — the menu logic that reads them is not ported either */
rm_slot40 *g_rm_grid20 = s_grid20;
rm_slot36 *g_rm_grid9 = s_grid9;
rm_slot36 *g_rm_grid8 = s_grid8;
rm_slot40 *g_rm_grid15 = s_grid15;
rm_cslot *g_rm_cgrid12 = s_cgrid12;
rm_cslot *g_rm_cgrid32 = s_cgrid32;
rm_cslot *g_rm_cgrid24 = s_cgrid24;
int32_t *g_rm_active_id = &s_active_id;
uint8_t *g_rm_flags = s_flags;
rm_saveinfo *g_rm_saves = s_saves;
/* DAT_00530b30 */
const char *const rm_difficulty[3] = { "Normal", "Hard", "Nightmare" };
const int32_t *g_rm_flag_group = s_flag_group;
static rtext s_rm_text;
static rbmfont s_rm_font;
rtext *g_rm_text = &s_rm_text;
rbmfont *g_rm_font = &s_rm_font;

static void draw(void *o, uint32_t off) { rs_channel_draw((rchannel *)((uint8_t *)o + off)); }
static int shown(void *o, uint32_t off) { return (((rchannel *)((uint8_t *)o + off))->diffuse & 0xff000000u) != 0; }
static int32_t i32(void *o, uint32_t off) { return *(int32_t *)((uint8_t *)o + off); }

/* a panel: the frame +0x10 (its alpha gates the panel), n rows from +0x168, the title +0xBC */
static void panel(void *p, int n)
{
    if (!shown(p, 0x10)) return;
    draw(p, 0x10);
    for (int i = 0; i < n; i++) draw(p, 0x168 + 0xac * (uint32_t)i);
    draw(p, 0xbc);
}
/* FUN_0040ee70 */
void rm_panel_2rows(void *p) { panel(p, 2); }
/* FUN_0040f680 */
void rm_panel_3rows_a(void *p) { panel(p, 3); }
/* FUN_0040ff60 */
void rm_panel_3rows_b(void *p) { panel(p, 3); }

/* an item panel: the frame +0x10; per slot the cell, its "new" mark, its item; the cursor +0xBC when
 * the panel has the focus (+0) */
static void grid40(void *p, const rm_slot40 *g, int n, uint32_t cells, uint32_t marks, uint32_t items)
{
    draw(p, 0x10);
    for (int i = 0; i < n; i++) {
        uint32_t k = 0xac * (uint32_t)i;
        draw(p, cells + k);
        if (g[i].mark) draw(p, marks + k);
        if (g[i].item >= 0) draw(p, items + k);
    }
    if (i32(p, 0)) draw(p, 0xbc);
}
static void grid36(void *p, const rm_slot36 *g, int n, uint32_t marks, uint32_t items)
{
    draw(p, 0x10);
    for (int i = 0; i < n; i++) {
        uint32_t k = 0xac * (uint32_t)i;
        if (g[i].mark) draw(p, marks + k);
        if (g[i].item >= 0) draw(p, items + k);
    }
    if (i32(p, 0)) draw(p, 0xbc);
}
/* FUN_00412c90 */
void rm_grid20(void *p) { grid40(p, g_rm_grid20, 20, 0x168, 0xed8, 0x1c48); }
/* FUN_00414590 */
void rm_grid9(void *p) { grid36(p, g_rm_grid9, 9, 0x774, 0xd80); }
/* FUN_00415200 */
void rm_grid8(void *p) { grid36(p, g_rm_grid8, 8, 0x6c8, 0xc28); }
/* FUN_00416040 */
void rm_grid15(void *p) { grid40(p, g_rm_grid15, 15, 0x168, 0xb7c, 0x1590); }

/* a counted slot's number, system font, right / bottom-aligned in the cell's 34×34 corner (red 0) */
static void count_label(const rchannel *c, int32_t n)
{
    char buf[256];
    float sz[2];
    snprintf(buf, sizeof buf, "%d", n);
    rf_sys_measure(buf, sz);
    if (n < 0) return;
    rf_sys_draw(buf, 2, 0, ((34.0 + c->x) - sz[0]) - 1.0, ((c->y + 34.0) - sz[1]) + 3.0, n ? 0xffffffffu : 0xffff0000u, NULL);
}
/* a counted grid's slots: the cell, the icon (cells + `icons`) unless the slot is empty, the count for
 * the slots from `first` */
static void cgrid(void *p, const rm_cslot *g, int n, uint32_t icons, int first)
{
    draw(p, 0x10);
    for (int i = 0; i < n; i++) {
        rchannel *c = (rchannel *)((uint8_t *)p + 0x168 + 0xac * (uint32_t)i);
        rs_channel_draw(c);
        if (g[i].n >= 0) draw(c, icons);
        if (i >= first) count_label(c, g[i].n);
    }
}
/* FUN_0041d700: the save slot list — the frame +4, eight rows from +0x15C, then per slot (page +0xC1C,
 * eight to a page) its channel +0x6BC: "No.NN" tinted by the channel's blue byte b (b/256 · (240, 210,
 * 180)), and for a loaded slot its level, difficulty, date, time, a system-font "Catastrophe" and the
 * place (the menus' text object, at whole pixels) in the channel's colour (pale yellow for mode 3, pink
 * for Catastrophe), else "No Data" / "Broken Data"; the cursor +0xB0 when the list has the focus */
void rm_save_list(void *p)
{
    char buf[268];
    draw(p, 0x4);
    for (int i = 0; i < 8; i++) draw(p, 0x15c + 0xac * (uint32_t)i);
    for (int k = 0; k < 8; k++) {
        const rm_saveinfo *sv = &g_rm_saves[k];
        rchannel *c = (rchannel *)((uint8_t *)p + 0x6bc + 0xac * (uint32_t)k);
        rs_channel_draw(c);
        uint32_t col = c->diffuse;
        float f = (float)(col & 0xff) * 0.00390625;
        uint32_t tint = (((uint32_t)(int32_t)(f * 240.0) | 0xffffff00u) << 8 | (uint32_t)(int32_t)(f * 210.0)) << 8 | (uint32_t)(int32_t)(f * 180.0);
        snprintf(buf, sizeof buf, "No.%02d", k + 8 * i32(p, 0xc1c) + 1);
        rf_draw(buf, 2, 0, c->x + 8.0, c->y + 14.0, tint, g_rm_font, NULL, 1, 1.0f);
        if (sv->status == 0) {
            rf_draw("-------------- No Data ----------------", 2, 0, c->x + 80.0, c->y + 12.0, col, g_rm_font, NULL, 1, 1.0f);
            continue;
        }
        if (sv->status != 1) {
            rf_draw("----------- Broken Data --------------", 2, 0, c->x + 80.0, c->y + 12.0, col, g_rm_font, NULL, 1, 1.0f);
            continue;
        }
        if (sv->mode == 3) col = sv->catastrophe > 0 ? 0xffffcfcfu : 0xffffffcfu;
        snprintf(buf, sizeof buf, "Lv.%2d", sv->level);
        rf_draw(buf, 2, 0, c->x + 60.0, c->y + 5.0, col, g_rm_font, NULL, 1, 1.0f);
        /* PORT-DEBT(save-difficulty-range, simplified, 0x41d9b1): a difficulty past 2 makes retail read the
         * name pointer from unrelated .rdata after the table; the port draws nothing */
        if ((uint32_t)sv->difficulty < 3)
            rf_draw(rm_difficulty[sv->difficulty], 2, 0, c->x + 60.0, c->y + 21.0, col, g_rm_font, NULL, 1, 1.0f);
        snprintf(buf, sizeof buf, "%s", sv->date);
        rf_draw(buf, 2, 0, c->x + 141.0, c->y + 5.0, col, g_rm_font, NULL, 1, 1.0f);
        snprintf(buf, sizeof buf, "%s", sv->time);
        rf_draw(buf, 2, 0, c->x + 153.0, c->y + 21.0, col, g_rm_font, NULL, 1, 1.0f);
        if (sv->catastrophe > 0) rf_sys_draw("Catastrophe", 2, 0, c->x + 250.0, c->y + 4.0, 0xffff8080u, NULL);
        rtextline l;
        memset(&l, 0, sizeof l);
        l.clear = 1;
        l.cache = 1;
        l.str = sv->place;
        l.reveal = 0x7fff0000u;
        l.color = 0xffffffffu;
        rt_layout(g_rm_text, &l);
        float t = c->x + 250.0, pos[2], scale[2] = { 1.0f, 1.0f };
        t = floor(t);
        pos[0] = t - 0.5;
        t = c->y + 12.0;
        t = floor(t);
        pos[1] = t - 0.5;
        rt_draw(g_rm_text, pos, &l, scale, col, 0xff000000u, 2, 0);
    }
    if (i32(p, 0)) draw(p, 0xb0);
}

/* a menu-font label ending at x (its measured width back from it) */
static void rlabel(const char *str, int32_t x, int32_t y, uint32_t color, float *sz)
{
    rf_measure(str, g_rm_font, sz);
    rf_draw(str, 2, 0, (float)x - sz[0], (float)y, color, g_rm_font, NULL, 1, 1.0f);
}

/* the change arrow +0xB4 (placed), up (red) or down (blue), and the new value at (vx, y) */
static void change(void *p, int32_t y, int32_t vx, const char *val, int up)
{
    rchannel *a = (rchannel *)((uint8_t *)p + 0xb4);
    if (up) rs_channel_uv(a, 0.0f, 0.875f, 0.015625f, 1.0f);
    else rs_channel_uv(a, 0.015625f, 0.875f, 0.03125f, 1.0f);
    rs_channel_draw(a);
    rf_draw(val, 2, 0, (float)vx, (float)y, up ? 0xffff0000u : 0xff0000ffu, g_rm_font, NULL, 1, 1.0f);
}

/* FUN_0041c330: the status panel at the integer position (+0, +4) — the frame +8; level, HP / max HP,
 * STR, DEF, Exp and Next (or "Next Enough" from level 60), the difficulty bottom-right (" (Catastrophe)"
 * in that mode), the panels +0x160 / +0x20C, gold and Emel. `s` is a preview: where its max HP, STR or
 * DEF differ from the current ones, the arrow +0xB4 (up red, down blue) and the new value follow —
 * max HP compares the floats, STR the floored ints, DEF the new float with the floored current one. */
void rm_stats_panel(void *p, const pstats *s)
{
    char buf[256], name[128];
    float sz[2];
    const pstats *cur = &g_ps->stats;
    int32_t x = i32(p, 0), y = i32(p, 4);
    draw(p, 8);
    snprintf(buf, sizeof buf, "Lv.%2d", cur->level);
    rlabel(buf, x + 64, y + 8, 0xffffffffu, sz);
    snprintf(buf, sizeof buf, "HP %3d", (int32_t)cur->hp);
    rlabel(buf, x + 168, y + 8, 0xffffffffu, sz);
    snprintf(buf, sizeof buf, "/%3d", (int32_t)cur->max_hp);
    rf_measure(buf, g_rm_font, sz);
    rf_draw(buf, 2, 0, (float)(x + 168), (float)(y + 8), 0xffffffffu, g_rm_font, NULL, 1, 1.0f);
    if (s->max_hp != cur->max_hp) {
        int32_t dx = (int32_t)(sz[0] + 168.0f);
        rs_channel_rect((rchannel *)((uint8_t *)p + 0xb4), (float)(x + dx), (float)(y + 8), 8.0f, 16.0f, 2, 0);
        snprintf(buf, sizeof buf, "%d", (int32_t)s->max_hp);
        rf_measure(buf, g_rm_font, sz);
        change(p, y + 8, x + dx + 8, buf, s->max_hp > cur->max_hp);
    }
    float t = floor(cur->str);
    int32_t old = (int32_t)t;
    t = floor(s->str);
    int32_t nw = (int32_t)t;
    snprintf(buf, sizeof buf, "STR %3d", old);
    rlabel(buf, x + 80, y + 40, 0xffffffffu, sz);
    if (old != nw) {
        rs_channel_rect((rchannel *)((uint8_t *)p + 0xb4), (float)(x + 80), (float)(y + 40), 8.0f, 16.0f, 2, 0);
        snprintf(buf, sizeof buf, "%d", nw);
        rf_measure(buf, g_rm_font, sz);
        change(p, y + 40, x + 88, buf, old < nw);
    }
    t = floor(cur->def);
    old = (int32_t)t;
    t = floor(s->def);
    nw = (int32_t)t;
    snprintf(buf, sizeof buf, "DEF %3d", old);
    rlabel(buf, x + 188, y + 40, 0xffffffffu, sz);
    if (old != nw) {
        rs_channel_rect((rchannel *)((uint8_t *)p + 0xb4), (float)(x + 188), (float)(y + 40), 8.0f, 16.0f, 2, 0);
        snprintf(buf, sizeof buf, "%d", nw);
        rf_measure(buf, g_rm_font, sz);
        change(p, y + 40, x + 196, buf, s->def > old);
    }
    t = floor(cur->exp);
    int32_t exp = (int32_t)t;
    snprintf(buf, sizeof buf, "Exp %7d", exp);
    rlabel(buf, x + 352, y + 8, 0xffffffffu, sz);
    if (cur->level >= 60) snprintf(buf, sizeof buf, "Next Enough");
    else {
        t = floor(g_ps->next_exp);
        snprintf(buf, sizeof buf, "Next %7d", (int32_t)t - exp);
    }
    rlabel(buf, x + 352, y + 40, 0xffffffffu, sz);
    /* PORT-DEBT(save-difficulty-range, simplified, 0x41cc78): as the save list's */
    const char *diff = (uint32_t)g_ps->difficulty < 3 ? rm_difficulty[g_ps->difficulty] : "";
    if (*g_ps_catastrophe > 0) {
        snprintf(name, sizeof name, "%s (Catastrophe)", diff);
        diff = name;
    }
    rf_measure(diff, g_rm_font, sz);
    rf_draw(diff, 2, 0, (640.0 - sz[0]) - 4.0, 447.0f, 0xffffffffu, g_rm_font, NULL, 1, 1.0f);
    draw(p, 0x160);
    draw(p, 0x20c);
    snprintf(buf, sizeof buf, "%7d", cur->gold);
    rlabel(buf, x + 456, y + 8, 0xffd0d000u, sz);
    snprintf(buf, sizeof buf, "%7d", g_ps->emel);
    rlabel(buf, x + 456, y + 40, 0xff00d0d0u, sz);
}

/* the previewed stats with one worn id swapped in for the calculation (retail swaps the global) */
static void with_worn(int32_t *worn, int32_t id, pstats *s, const pequip *e)
{
    pequip_fx fx;
    int32_t keep = *worn;
    *worn = id;
    ps_stats_with(s, e, &fx);
    *worn = keep;
}

/* FUN_0041cea0: the status panel previewing the selection — category 2 / 3 / 4 a held sword / shield /
 * armor `id` worn, 5–9 accessory `acc` in slot cat − 5 (taken off when it is already there, moved from
 * another slot, or the slot emptied for a negative count); otherwise the current stats */
void rm_stats_preview(void *p, int32_t cat, int32_t id, int32_t acc)
{
    pequip e = g_ps->equip;
    pstats s = g_ps->stats;
    pequip_fx fx;
    const int32_t *count = g_ps->count;   /* indexed unchecked, as retail */
    switch (cat) {
    case 2: if (id != -1 && count[id] > 0) with_worn(&g_ps->sword, id, &s, &e); break;
    case 3: if (id != -1 && count[id] > 0) with_worn(&g_ps->shield, id, &s, &e); break;
    case 4: if (id != -1 && count[id] > 0) with_worn(&g_ps->armor, id, &s, &e); break;
    case 5: case 6: case 7: case 8: case 9: {
        if (acc == -1 || !count[acc]) break;
        int32_t *slots = (int32_t *)((uint8_t *)&e + __builtin_offsetof(pequip, acc)), *slot = &slots[cat - 5];
        if (count[acc] < 0) *slot = -1;
        else if (*slot == acc) *slot = -1;
        else {
            int32_t was = *slot;
            for (int32_t i = 0; i < g_ps->nacc; i++)
                if (slots[i] == acc) { slots[i] = was; break; }
            *slot = acc;
        }
        ps_stats_with(&s, &e, &fx);
        break;
    }
    default: break;
    }
    rm_stats_panel(p, &s);
}

/* FUN_0041d080: the status panel previewing category 4's `id` — 4–9 as the shield, 10–15 as the armor */
void rm_stats_preview_equip(void *p, int32_t cat, int32_t id)
{
    pequip e = g_ps->equip;
    pstats s = g_ps->stats;
    if (cat == 4) {
        if (id >= 4 && id <= 9) with_worn(&g_ps->shield, id, &s, &e);
        else if (id >= 10 && id <= 15) with_worn(&g_ps->armor, id, &s, &e);
    }
    rm_stats_panel(p, &s);
}

/* FUN_004142b0: the 12-slot counted grid — the slot whose id is the active one gets the frame +0x1188
 * placed on its cell; every slot's count; the cursor +0xBC when the panel has the focus */
void rm_cgrid12(void *p)
{
    draw(p, 0x10);
    for (int i = 0; i < 12; i++) {
        rchannel *c = (rchannel *)((uint8_t *)p + 0x168 + 0xac * (uint32_t)i);
        rs_channel_draw(c);
        if (*g_rm_active_id == g_rm_cgrid12[i].id) {
            rchannel *f = (rchannel *)((uint8_t *)p + 0x1188);
            rs_channel_rect(f, c->x, c->y, c->w, c->h, 2, 0);
            rs_channel_draw(f);
        }
        if (g_rm_cgrid12[i].n >= 0) draw(c, 0x80c + 4);
        count_label(c, g_rm_cgrid12[i].n);
    }
    if (i32(p, 0)) draw(p, 0xbc);
}
/* FUN_00418f60: the 32-slot counted grid (counts on slots 20..31); the cursor +0xBC unless the state
 * (+0) is 0 or 3; the panel +0x2C68 (with its wide-screen pieces +0x2E78 / +0x2F24), +0x2DC4, +0x2D14
 * when shown */
void rm_cgrid32(void *p)
{
    cgrid(p, g_rm_cgrid32, 32, 0x1580, 20);
    int32_t st = i32(p, 0);
    if (st && st != 3) draw(p, 0xbc);
    if (shown(p, 0x2c68)) {
        draw(p, 0x2c68);
        if (rs_aspect_x(0) != 1.0) {
            draw(p, 0x2e78);
            draw(p, 0x2f24);
        }
    }
    if (shown(p, 0x2dc4)) draw(p, 0x2dc4);
    if (shown(p, 0x2d14)) draw(p, 0x2d14);
}
/* FUN_0041a7d0: the 24-slot counted grid (counts on slots 20..23); as rm_cgrid32 with the panel
 * +0x21A8 (wide-screen pieces +0x23B8 / +0x2464, each when shown), +0x2304, +0x2254 */
void rm_cgrid24(void *p)
{
    cgrid(p, g_rm_cgrid24, 24, 0x1020, 20);
    int32_t st = i32(p, 0);
    if (st && st != 3) draw(p, 0xbc);
    if (shown(p, 0x21a8)) {
        draw(p, 0x21a8);
        if (rs_aspect_x(0) != 1.0) {
            if (shown(p, 0x23b8)) draw(p, 0x23b8);
            if (shown(p, 0x2464)) draw(p, 0x2464);
        }
    }
    if (shown(p, 0x2304)) draw(p, 0x2304);
    if (shown(p, 0x2254)) draw(p, 0x2254);
}

/* FUN_004107e0: whether any flag of group g is set — the groups: {0}, {1}, {2–4}, {5–6}, {7–8},
 * {9–11}, {12–14}; 0 for any other g */
int rm_flag_group(int32_t g)
{
    static const uint8_t first[8] = { 0, 1, 2, 5, 7, 9, 12, 15 };
    if ((uint32_t)g > 6) return 0;
    for (int i = first[g]; i < first[g + 1]; i++)
        if (g_rm_flags[i]) return 1;
    return 0;
}

/* a flag's record matches the panel's current group (+0x1F24) and the flag is set */
static int flag_shown(void *p, int i) { return g_rm_flag_group[10 * i] == i32(p, 0x1f24) && g_rm_flags[i]; }

/* FUN_00410980: the tab-1 panel — its head (+0x10, gated by its alpha: two rows, +0xBC), then the
 * body (+0x2C0's alpha: the wide-screen pieces +0x1F2C / +0x1FD8, the body) and in states 3–4 the
 * seven group channels (+0x444, those with a flag set) and +0x8F8; state 4 adds the current group's
 * flags (+0x9A4 and +0x1464), +0x1E78, both rows again dimmed (0xA0FFFFFF) — each channel then gets its
 * row's FIRST channel's colour back — and +0x13B8; last +0x388 when shown */
void rm_flags_panel(void *p)
{
    if (shown(p, 0x10)) {
        draw(p, 0x10);
        for (int i = 0; i < 2; i++) draw(p, 0x168 + 0xac * (uint32_t)i);
        draw(p, 0xbc);
    }
    if (shown(p, 0x2c0)) {
        if (rs_aspect_x(0) != 1.0) {
            draw(p, 0x1f2c);
            draw(p, 0x1fd8);
        }
        draw(p, 0x2c0);
        int32_t st = i32(p, 0);
        if (st >= 3 && st <= 4) {
            for (int j = 0; j < 7; j++)
                if (rm_flag_group(j)) draw(p, 0x444 + 0xac * (uint32_t)j);
            if (st == 4) {
                for (int i = 0; i < 15; i++)
                    if (flag_shown(p, i)) draw(p, 0x9a4 + 0xac * (uint32_t)i);
                uint32_t c0 = (uint32_t)i32(p, 0x444 + 0x28), c1 = (uint32_t)i32(p, 0x9a4 + 0x28);
                for (int i = 0; i < 15; i++)
                    if (flag_shown(p, i)) draw(p, 0x1464 + 0xac * (uint32_t)i);
                draw(p, 0x1e78);
                for (int j = 0; j < 7; j++) {
                    rchannel *c = (rchannel *)((uint8_t *)p + 0x444 + 0xac * (uint32_t)j);
                    rs_channel_colors(c, 0xa0ffffffu, 0);
                    rs_channel_draw(c);
                    rs_channel_colors(c, c0, 0);
                }
                for (int i = 0; i < 15; i++) {
                    if (!flag_shown(p, i)) continue;
                    rchannel *c = (rchannel *)((uint8_t *)p + 0x9a4 + 0xac * (uint32_t)i);
                    rs_channel_colors(c, 0xa0ffffffu, 0);
                    rs_channel_draw(c);
                    rs_channel_colors(c, c1, 0);
                }
                draw(p, 0x13b8);
            }
            draw(p, 0x8f8);
        }
    }
    if (shown(p, 0x388)) draw(p, 0x388);
}

/* FUN_0041ab30: the frame +0x14 (gating), two rows from +0x16C, the marker +0xC0 when +4 is 1 */
void rm_gauge(void *p)
{
    if (!shown(p, 0x14)) return;
    draw(p, 0x14);
    for (int i = 0; i < 2; i++) draw(p, 0x16c + 0xac * (uint32_t)i);
    if (i32(p, 4) == 1) draw(p, 0xc0);
}

/* FUN_0041f310 */
void rm_pair(void *p)
{
    draw(p, 0xc8);
    draw(p, 0x1c);
}

/* FUN_0041b340: the status tab — the frame +8, eight rows from +0xB4, a marker +0x614 when +0 is 1,
 * three pairs, two gauges, the overlay +0x818 when it is not transparent */
void rm_status(void *p)
{
    draw(p, 0x8);
    for (int i = 0; i < 8; i++) draw(p, 0xb4 + 0xac * (uint32_t)i);
    if (i32(p, 0) == 1) draw(p, 0x614);
    rm_pair((uint8_t *)p + 0x8c8);
    rm_pair((uint8_t *)p + 0xa3c);
    rm_pair((uint8_t *)p + 0xbb0);
    rm_gauge((uint8_t *)p + 0xd24);
    rm_gauge((uint8_t *)p + 0xfe8);
    if (shown(p, 0x818)) draw(p, 0x818);
}

/* FUN_0041e550: the tab bar — the bar +0x10, the seven tabs from +0x36C with the open one (+8) drawn
 * last, +0x168, +0xBC; the side pieces +0x214 / +0x2C0 only on a wider-than-4:3 backbuffer */
void rm_tabs(void *p)
{
    int32_t open = i32(p, 8);
    draw(p, 0x10);
    for (int32_t i = 0; i < 7; i++)
        if (i != open) draw(p, 0x36c + 0xac * (uint32_t)i);
    draw(p, 0x36c + 0xac * (uint32_t)open);
    draw(p, 0x168);
    draw(p, 0xbc);
    if (rs_aspect_x(0) != 1.0) {
        draw(p, 0x214);
        draw(p, 0x2c0);
    }
}

/* FUN_0049b950: the selected 15-grid slot's icon when the selection is in that grid (sel[0] == 1) */
int32_t rm_icon15(const int32_t *sel) { return sel[0] == 1 ? (int32_t)g_rm_grid15[sel[1]].icon : -1; }
/* FUN_0049b970: … in the 20-grid */
int32_t rm_icon20(const int32_t *sel) { return sel[0] == 1 ? (int32_t)g_rm_grid20[sel[1]].icon : -1; }

/* FUN_00417200 (thiscall): the description (laid out again when it changed; the text substitutions
 * applied) at (15.5, 441.5); when the price box shows: the two back channels, the box, its "Sell Price"
 * caption, the price right-aligned in the box tinted by 0xFFD0D000 and a system-font "G" (not for
 * "Priceless"), then the box's top-left and bottom-right texts */
void rm_infobar_draw(rm_infobar *b)
{
    if (strcmp(b->laid, b->desc)) {
        strcpy(b->laid, b->desc);
        strcpy(b->shown, b->desc);
        str_subst_apply(b->shown, 128);
    }
    rtextline l;
    memset(&l, 0, sizeof l);
    l.str = b->shown;
    l.reveal = 0x7fff0000u;
    l.color = 0xffffffffu;
    l.clear = 1;
    l.cache = 1;
    rt_layout(g_rm_text, &l);
    const float pos[2] = { 15.5f, 441.5f }, scale[2] = { 1.0f, 1.0f };
    rt_draw(g_rm_text, pos, &l, scale, 0xffffffffu, 0xff000000u, 2, 0);
    if (!(b->box.diffuse & 0xff000000u)) return;
    rs_channel_draw(&b->frame);
    rs_channel_draw(&b->back);
    rs_channel_draw(&b->box);
    const rchannel *r = &b->box;
    float sz[2];
    if (b->price[0]) {
        rf_measure(b->price, g_rm_font, sz);
        rf_draw("Sell Price", 2, 0, r->x + 8.0, r->y - 38.0, r->diffuse, g_rm_font, NULL, 1, 1.0f);
        uint32_t tint = rs_color_mul(r->diffuse, 0xffd0d000u);
        rf_draw(b->price, 2, 0, ((r->x + r->w) - sz[0]) - 14.0, (r->y - sz[1]) - 2.0, tint, g_rm_font, NULL, 1, 1.0f);
        if (strcmp(b->price, "Priceless")) rf_sys_draw("G", 2, 0, (r->x + r->w) - 14.0, r->y - 15.0, r->diffuse, NULL);
    }
    if (!b->top[0]) return;
    rf_draw(b->top, 2, 0, 8.0 + r->x, r->y + 8.0, r->diffuse, g_rm_font, NULL, 1, 1.0f);
    rf_measure(b->bottom, g_rm_font, sz);
    rf_draw(b->bottom, 2, 0, ((r->w + r->x) - sz[0]) - 4.0, (r->h + r->y) - sz[1], r->diffuse, g_rm_font, NULL, 1, 1.0f);
}

#define M(off) ((void *)(g_rm_menu + (off)))

/* FUN_0049c450: the pause menu — the camera constants, the tab bar, the item description, then the open
 * tab: 0 the item lists (the category list, the shade, the status panel previewing the selected
 * item, the list the category selects), 1 the flags tab (its 32- or 24-slot grid; unless that is in
 * state 2: the shade, the status panel, the flags panel), 2 / 5 and 4 the save lists (load / save) with
 * their panels, 3 / 6 the status tab (the shade fading to white, or to clear in state 4). Catastrophe
 * mode swaps the 9-row list for the 8-row one (no 12-grid) and the 32-grid for the 24-grid. Last the
 * top channel (retail's shared tail 0x40b1c0). `wnd`: GoWndMain2, its +0x170 the preview category. */
void rm_menu_draw(void *unused, const void *wnd)
{
    (void)unused;
#define CAT (*(const int32_t *)((const uint8_t *)wnd + 0x170))
    rs_upload_camera();
    rm_tabs(M(RM_TABS));
    rm_infobar_draw(M(RM_INFOBAR));
    switch (i32(M(RM_TABS), 8)) {
    case 0: {
        int cata = *g_ps_catastrophe > 0;
        void *list = M(cata ? RM_GRID8 : RM_GRID9);
        if (cata) rm_grid8(list);
        else rm_grid9(list);
        rs_channel_draw(M(RM_SHADE));
        int32_t acc = rm_icon20(M(RM_GRID20)), id = rm_icon15(M(RM_GRID15));
        rm_stats_preview(M(RM_STATS), CAT, id, acc);
        uint32_t row = (uint32_t)i32(list, 4);
        if (row <= 2) rm_grid15(M(RM_GRID15));
        else if (row <= 7) rm_grid20(M(RM_GRID20));
        else if (row == 8 && !cata) rm_cgrid12(M(RM_CGRID12));
        break;
    }
    case 1: {
        void *g = M(*g_ps_catastrophe > 0 ? RM_CGRID24 : RM_CGRID32);
        if (*g_ps_catastrophe > 0) rm_cgrid24(g);
        else rm_cgrid32(g);
        if (i32(g, 0) == 2) break;
        rs_channel_draw(M(RM_SHADE));
        rm_stats_preview(M(RM_STATS), CAT, -1, -1);
        rm_flags_panel(M(RM_FLAGS));
        break;
    }
    case 2: case 5:
        rm_save_list(M(RM_SAVES));
        rs_channel_draw(M(RM_SHADE));
        rm_panel_3rows_a(M(RM_PANEL3A));
        rm_panel_2rows(M(RM_PANEL2));
        break;
    case 4:
        rm_save_list(M(RM_SAVES));
        rs_channel_draw(M(RM_SHADE));
        rm_panel_3rows_b(M(RM_PANEL3B));
        rm_panel_2rows(M(RM_PANEL2));
        break;
    case 3: case 6:
        rm_status(M(RM_STATUS));
        rs_channel_draw(M(RM_SHADE));
        if (i32(M(RM_STATUS), 0) == 4) rs_channel_fade(M(RM_SHADE), 0x00ffffffu, 0, 16.0f);
        else rs_channel_fade(M(RM_SHADE), 0xffffffffu, 0, 56.0f);
        break;
    default: break;
    }
    if (!*((uint8_t *)M(RM_TOP) + 0xb4)) draw(M(RM_TOP), 8);
#undef CAT
}
