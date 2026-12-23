/* ysf/mendraw.c — the camp menu's draw (GoWndMain2), page by page. See menu.h. x87: retail's operand order. */
#include "menu.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../rfont.h"
#include "../rmenu.h"
#include "../rtitle.h"
#include "../rxform.h"
#include "../strutil.h"
#include "gdraw.h"
#include "main2.h"

#define G g_ym
ymenu_refs g_ym;

/* a text of the menus' font at (x, y) */
static void text(const char *s, double x, double y, uint32_t col) { rf_draw(s, 2, 0, (float)x, (float)y, col, g_rm_font, NULL, 1, 1.0f); }
/* … ending at x */
static void rtext_at(const char *s, double x, double y, uint32_t col)
{
    float sz[2];
    rf_measure(s, g_rm_font, sz);
    text(s, x - sz[0], y, col);
}
/* "Lv1", "Lv2", "Max" at the lower right of a worn piece's cell */
void ym_level_mark(const rchannel *c, int32_t lv)
{
    char buf[256];
    float sz[2];
    if (lv == 2) snprintf(buf, sizeof buf, "Max");
    else snprintf(buf, sizeof buf, "Lv%d", lv + 1);
    rf_sys_measure(buf, sz);
    rf_sys_draw(buf, 2, 0, ((c->x + 32.0) - sz[0]) - 1.0, (c->y + 34.0) - sz[1], 0xffffffffu, NULL);
}

/* YSF_004c72d0: the equipment: the frame; a cell an item held; the marks on the worn sword, shield, armor, accessory, magic; the levels of
 * the first 18; the three powers' lamps; the cursor with the focus */
void ym_equip_draw(void)
{
    void *p = G.equip;
    ym_draw(p, 0x10);
    for (uint32_t i = 0; i < 27; i++)
        if (G.equip_slot[10 * i] >= 0) ym_draw(p, 0x138c + 0xac * i);
    if (g_ps->sword != -1) ym_draw(p, 0x25b0);
    if (g_ps->shield != -1) ym_draw(p, 0x265c);
    if (g_ps->armor != -1) ym_draw(p, 0x2708);
    if (g_ps->equip.acc[0] != 0xff) ym_draw(p, 0x27b4);
    if (g_ps->equip.acc[2] != 0xff) ym_draw(p, 0x2860);
    for (uint32_t i = 0; i < 18; i++) {
        const int32_t *s = G.equip_slot + 10 * i;
        if (s[1] > 0) ym_level_mark(ym_ch(p, 0x138c + 0xac * i), g_ps->equip.lv[s[0]]);
    }
    for (int k = 0; k < 3; k++)
        for (int i = 0; i < 3; i++)
            if (G.orbs[k] >= i + 1) ym_draw(p, 0x290c + 0xac * (uint32_t)(3 * k + i));
    if (ym_i32(p, 0)) ym_draw(p, 0xbc);
}

/* YSF_004c85f0: the items: the frame; a cell an item held, items 52 .. 55 under their cover until 0x5c583c says the piece is done; two
 * channels; the counts of the five kinds that have one (red 0) */
void ym_items_draw(void)
{
    char buf[256];
    float sz[2];
    void *p = G.items;
    ym_draw(p, 0x10);
    for (uint32_t i = 0; i < 24; i++) {
        const int32_t *s = G.item_slot + 9 * i;
        const rchannel *c = ym_ch(p, 0x1188 + 0xac * i);
        if (s[1] < 0) continue;
        rs_channel_draw((rchannel *)c);
        for (int32_t k = 0; k < 4; k++) {
            if (*G.key_n >= k + 1 || s[0] != 52 + k || s[1] < 1) continue;
            rchannel *o = ym_ch(p, 0x2254 + 0xac * (uint32_t)k);
            memcpy(o, c, sizeof *o);
            o->tex = G.key_tex[k];
            o->mode = 193;
            rs_channel_draw(o);
        }
    }
    ym_draw(p, 0x21a8);
    ym_draw(p, 0xbc);
    for (uint32_t i = 0; i < 24; i++) {
        const int32_t *s = G.item_slot + 9 * i;
        const rchannel *c = ym_ch(p, 0x168 + 0xac * i);
        if (s[1] < 0 || !(s[0] == 60 || s[0] == 61 || s[0] == 63 || s[0] == 46 || s[0] == 62)) continue;
        snprintf(buf, sizeof buf, "%d", s[1]);
        rf_sys_measure(buf, sz);
        rf_sys_draw(buf, 2, 0, ((c->x + 34.0) - sz[0]) - 1.0, ((c->y + 34.0) - sz[1]) + 3.0, s[1] ? 0xffffffffu : 0xffff0000u, NULL);
    }
}

/* YSF_004cb060: the items' other panel (Ys VI: rm_flags_panel): its head; the body, in states 3 and 4 the groups, in 4 the current group's
 * flags that are set; the last picture */
void ym_flags_draw(void)
{
    void *p = G.flags;
    if (ym_shown(p, 0x10)) {
        ym_draw(p, 0x10);
        ym_row(p, 0x168, 2);
        ym_draw(p, 0xbc);
    }
    if (ym_shown(p, 0x2c0)) {
        if (rs_aspect_x(0) != 1.0) {
            ym_draw(p, 0x268c);
            ym_draw(p, 0x2738);
        }
        ym_draw(p, 0x2c0);
        int32_t st = ym_i32(p, 0);
        if (st >= 3 && st <= 4) {
            ym_row(p, 0x440, 6);
            ym_draw(p, 0x848);
            if (ym_i32(p, 0) == 4) {
                for (uint32_t i = 0; i < 21; i++)
                    if (G.flag_group[10 * i] == ym_i32(p, 0x2684) && G.flag[i]) ym_draw(p, 0x17bc + 0xac * i);
                for (uint32_t i = 0; i < 21; i++)
                    if (G.flag_group[10 * i] == ym_i32(p, 0x2684) && G.flag[i]) ym_draw(p, 0x8f4 + 0xac * i);
                ym_draw(p, 0x1710);
                ym_draw(p, 0x25d8);
            }
        }
    }
    if (ym_shown(p, 0x384)) ym_draw(p, 0x384);
}

/* YSF_004cc0a0: the description bar (Ys VI: rm_infobar_draw), with a third back channel, one more off 4:3 and one more over the box */
void ym_info_draw(void)
{
    uint8_t *b = G.info;
    char *desc = (char *)b + 0x2b0, *laid = (char *)b + 0x5f0, *shown = (char *)b + 0x8b0;
    const char *price = (const char *)b + 0x570, *top = (const char *)b + 0x5b0, *bottom = (const char *)b + 0x5d0;
    if (strcmp(laid, desc)) {
        strcpy(laid, desc);
        strcpy(shown, desc);
        str_subst_apply(shown, 128);
    }
    rtextline l;
    memset(&l, 0, sizeof l);
    l.str = shown;
    l.reveal = 0x7fff0000u;
    l.color = 0xffffffffu;
    l.clear = 1;
    l.cache = 1;
    rt_layout(g_rm_text, &l);
    const float pos[2] = { 15.5f, 441.5f }, scale[2] = { 1.0f, 1.0f };
    rt_draw(g_rm_text, pos, &l, scale, 0xffffffffu, 0xff000000u, 2, 0);
    const rchannel *r = ym_ch(b, 0xb70);
    if (!(r->diffuse & 0xff000000u)) return;
    if (ym_ch(b, 0x204)->x != 156.0) ym_draw(b, 0x204);
    ym_row(b, 0, 3);
    ym_draw(b, 0xb70);
    if (ym_shown(b, 0xc24)) ym_draw(b, 0xc24);
    float sz[2];
    if (price[0]) {
        rf_measure(price, g_rm_font, sz);
        text("Sell Price", r->x + 8.0, r->y - 38.0, r->diffuse);
        uint32_t tint = rs_color_mul(r->diffuse, 0xffd0d000u);
        text(price, ((r->w + r->x) - sz[0]) - 14.0, (r->y - sz[1]) - 2.0, tint);
        if (strcmp(price, "Priceless")) rf_sys_draw("G", 2, 0, (r->w + r->x) - 14.0, r->y - 15.0, r->diffuse, NULL);
    }
    if (!top[0]) return;
    text(top, r->x + 8.0, r->y + 8.0, r->diffuse);
    rf_measure(bottom, g_rm_font, sz);
    text(bottom, ((r->w + r->x) - sz[0]) - 4.0, (r->h + r->y) - sz[1], r->diffuse);
}

/* the arrow +0xB4 at (x, y), up (red) or down (blue), and the new value 8 to its right */
static void change(void *p, int32_t x, int32_t y, const char *val, int up)
{
    rchannel *a = ym_ch(p, 0xb4);
    rs_channel_rect(a, (float)x, (float)y, 8.0f, 16.0f, 2, 0);
    if (up) rs_channel_uv(a, 0.6875f, 0.1875f, 0.71875f, 0.25f);
    else rs_channel_uv(a, 0.71875f, 0.1875f, 0.75f, 0.25f);
    rs_channel_draw(a);
    text(val, x + 8, y, up ? 0xffff0000u : 0xff0000ffu);
}

/* YSF_004cc6a0 (the block by value): the status panel at (+0, +4), lines 24 apart (Ys VI: rm_stats_panel, in columns); `s` a preview: where
 * its max HP, STR or DEF differ from the current ones, the arrow and the new value */
void ym_stats_draw(const pstats *s)
{
    char buf[256];
    float sz[2];
    void *p = G.stats;
    const pstats *cur = &g_ps->stats;
    const int32_t x = ym_i32(p, 0), y = ym_i32(p, 4);
    if (ym_ch(p, 8)->x != 10.0) ym_draw(p, 8);
    snprintf(buf, sizeof buf, "Lv.%2d", cur->level);
    rtext_at(buf, x + 122, y + 8, 0xffffffffu);
    snprintf(buf, sizeof buf, "HP %3d", (int32_t)cur->hp);
    rtext_at(buf, x + 86, y + 32, 0xffffffffu);
    snprintf(buf, sizeof buf, "/%3d", (int32_t)cur->max_hp);
    rf_measure(buf, g_rm_font, sz);
    text(buf, x + 86, y + 32, 0xffffffffu);
    if (s->max_hp != cur->max_hp) {
        int32_t dx = (int32_t)(sz[0] + 86.0f);
        snprintf(buf, sizeof buf, "%d", (int32_t)s->max_hp);
        change(p, x + dx, y + 32, buf, s->max_hp > cur->max_hp);
    }
    int32_t old = (int32_t)yfloor(cur->str), nw = (int32_t)yfloor(s->str);
    snprintf(buf, sizeof buf, "STR %7d", old);
    rtext_at(buf, x + 122, y + 56, 0xffffffffu);
    if (old != nw) {
        snprintf(buf, sizeof buf, "%d", nw);
        change(p, x - 64 + 122, y + 56, buf, old < nw);
    }
    old = (int32_t)yfloor(cur->def);
    nw = (int32_t)yfloor(s->def);
    snprintf(buf, sizeof buf, "DEF %7d", old);
    rtext_at(buf, x + 122, y + 80, 0xffffffffu);
    if (old != nw) {
        snprintf(buf, sizeof buf, "%d", nw);
        change(p, x - 64 + 122, y + 80, buf, s->def > old);
    }
    const int32_t exp = (int32_t)yfloor(cur->exp);
    snprintf(buf, sizeof buf, "Exp %7d", exp);
    rtext_at(buf, x + 122, y + 104, 0xffffffffu);
    if (cur->level < 60) snprintf(buf, sizeof buf, "Next %7d", (int32_t)yfloor(g_ps->next_exp) - exp);
    else snprintf(buf, sizeof buf, "Next -----");
    rtext_at(buf, x + 122, y + 128, 0xffffffffu);
    const char *diff = g_ps->unk_144c ? "Inferno" : g_ps->half ? "Very Easy" : g_ps->rush ? "Easy" : G.diff[g_ps->difficulty];
    rf_measure(diff, g_rm_font, sz);
    text(diff, (640.0 - sz[0]) - 4.0, 444.0, 0xffffffffu);
    ym_draw(p, 0x160);
    ym_draw(p, 0x20c);
    snprintf(buf, sizeof buf, "%7d", cur->gold);
    rtext_at(buf, x + 122, y + 150, 0xffd0d000u);
    snprintf(buf, sizeof buf, "%7d", *G.raval);
    rtext_at(buf, x + 122, y + 170, 0xffd0d000u);
}

/* the stats with one worn piece swapped in for the calculation (retail swaps the global) */
static void with_worn(int32_t *worn, int32_t id, pstats *s, const pequip *e)
{
    pequip_fx fx;
    int32_t keep = *worn;
    *worn = id;
    ps_stats_with(s, e, &fx);
    *worn = keep;
}

/* YSF_004cd2d0: the status panel previewing item `id` when `cat` is 1: a held sword (0 .. 5), shield (6 .. 11), armor (12 .. 17); an
 * accessory (18 .. 23): the first slot emptied */
void ym_stats_equip(uint32_t id, int32_t cat)
{
    pequip e = g_ps->equip;
    pstats s = g_ps->stats;
    pequip_fx fx;
    if (cat == 1) {
        if (id <= 5) {
            if (g_ps->count[id] > 0) with_worn(&g_ps->sword, (int32_t)id, &s, &e);
        } else if (id - 6 <= 5) {
            if (g_ps->count[id] > 0) with_worn(&g_ps->shield, (int32_t)id, &s, &e);
        } else if (id - 12 <= 5) {
            if (g_ps->count[id] > 0) with_worn(&g_ps->armor, (int32_t)id, &s, &e);
        } else if (id - 18 <= 5 && g_ps->count[id]) {
            if (g_ps->count[id] >= 0 && e.acc[0] != -1)
                for (int32_t i = 0; i < g_ps->nacc; i++)
                    if (e.acc[i] == -1) { e.acc[i] = e.acc[0]; break; }
            e.acc[0] = -1;
            ps_stats_with(&s, &e, &fx);
        }
    }
    ym_stats_draw(&s);
}

/* YSF_004cd470: the shop's: the piece worn, held or not */
void ym_stats_shop(int32_t id, int32_t cat)
{
    pequip e = g_ps->equip;
    pstats s = g_ps->stats;
    if (cat == 1 && id >= 0 && id <= 17) with_worn(id <= 5 ? &g_ps->sword : id <= 11 ? &g_ps->shield : &g_ps->armor, id, &s, &e);
    ym_stats_draw(&s);
}

/* YSF_004cda40: the save slots' list (Ys VI: rm_save_list), with the play time; the mode's colours are gone */
void ym_saves_draw(void)
{
    char buf[268];
    void *p = G.saves;
    ym_draw(p, 4);
    ym_row(p, 0x15c, 8);
    for (int k = 0; k < 8; k++) {
        const ysaveinfo *sv = &G.save[k];
        rchannel *c = ym_ch(p, 0x6bc + 0xac * (uint32_t)k);
        rs_channel_draw(c);
        const uint32_t col = c->diffuse;
        float f = (float)(col & 0xff) * 0.00390625;
        uint32_t tint = (((uint32_t)(int32_t)(f * 240.0) | 0xffffff00u) << 8 | (uint32_t)(int32_t)(f * 210.0)) << 8 | (uint32_t)(int32_t)(f * 180.0);
        snprintf(buf, sizeof buf, "No.%02d", k + 8 * ym_i32(p, 0xc1c) + 1);
        text(buf, c->x + 16.0, c->y + 14.0, tint);
        if (sv->status != 1) {
            text(sv->status == 0 ? "-------------- No Data ----------------" : "----------- Broken Data --------------", c->x + 88.0, c->y + 12.0, col);
            continue;
        }
        snprintf(buf, sizeof buf, "Lv.%2d", sv->level);
        text(buf, c->x + 68.0, c->y + 5.0, col);
        text(sv->inferno ? "Inferno" : sv->very_easy ? "Very Easy" : sv->easy ? "Easy" : G.diff[sv->difficulty], c->x + 68.0, c->y + 21.0, col);
        snprintf(buf, sizeof buf, "%s", sv->date);
        text(buf, c->x + 149.0, c->y + 5.0, col);
        snprintf(buf, sizeof buf, "%s", sv->time);
        text(buf, c->x + 161.0, c->y + 21.0, col);
        if (sv->frames) {
            rf_sys_draw("Play Time ", 2, 0, c->x + 258.0, c->y + 3.0, col, NULL);
            fmt_time(buf, (uint32_t)((uint64_t)sv->frames * 1000 / 60));
            rf_sys_draw(buf, 2, 0, (c->x + 258.0) + 60.0, c->y + 3.0, col, NULL);
        }
        rtextline l;
        memset(&l, 0, sizeof l);
        l.clear = 1;
        l.cache = 1;
        l.str = sv->place;
        l.reveal = 0x7fff0000u;
        l.color = 0xffffffffu;
        rt_layout(g_rm_text, &l);
        float t = c->x + 258.0, pos[2], scale[2] = { 1.0f, 1.0f };
        t = floor(t);
        pos[0] = t - 0.5;
        t = c->y + 12.0;
        t = floor(t);
        pos[1] = t - 0.5;
        rt_draw(g_rm_text, pos, &l, scale, col, 0xff000000u, 2, 0);
    }
    if (ym_i32(p, 0)) ym_draw(p, 0xb0);
}

/* a question: the frame, its answers, the cursor */
static void ask(void *p, int n)
{
    if (!ym_shown(p, 0x10)) return;
    ym_draw(p, 0x10);
    ym_row(p, 0x168, n);
    ym_draw(p, 0xbc);
}
/* YSF_004cf2b0 */
void ym_ask_c_draw(void) { ask(G.ask_c, 2); }
/* YSF_004cfb90 */
void ym_ask_a_draw(void) { ask(G.ask_a, 3); }
/* YSF_004d0410 */
void ym_ask_b_draw(void) { ask(G.ask_b, 3); }

static void yesno(uint8_t *g)
{
    if (!ym_shown(g, 0x10)) return;
    ym_draw(g, 0x10);
    ym_row(g, 0x168, 2);
    if (ym_i32(g, 0) == 1) ym_draw(g, 0xbc);
}
/* YSF_004d2320: the settings */
void ym_config_draw(void)
{
    uint8_t *p = G.config;
    ym_draw(p, 0x8);
    ym_draw(p, 0x8c4);
    ym_draw(p, 0x970);
    ym_row(p, 0xb4, 11);
    ym_row(p, 0xa1c, 4);
    if (ym_i32(p, 0) == 1) ym_draw(p, 0x818);
    ym_draw(p, 0xd98);
    ym_draw(p, 0xcec);
    ym_draw(p, 0xf0c);
    ym_draw(p, 0xe60);
    ym_draw(p, 0x1080);
    ym_draw(p, 0xfd4);
    yesno(p + 0x1130);
    yesno(p + 0x13f4);
}

/* YSF_004d34c0 */
void ym_extra_draw(void)
{
    ym_row(G.extra, 0xc, 3);
    if (ym_i32(G.extra, 0) == 1) ym_draw(G.extra, 0x210);
}
/* YSF_004d38b0 */
void ym_extra2_draw(void)
{
    ym_row(G.extra2, 0x8, 3);
    if (ym_i32(G.extra2, 0) == 1) ym_draw(G.extra2, 0x20c);
}
/* YSF_004d4330 */
void ym_pics_draw(void)
{
    void *p = G.pics;
    ym_draw(p, 0x1c);
    ym_row(p, 0xc8, 32);
    if (ym_i32(p, 0) == 1) {
        ym_draw(p, 0x16f4);
        ym_draw(p, 0x17a0);
    }
}

#define SWAPPED (G.extra[8] != 0)
/* YSF_004d5130: the entries before the chapter's first */
int32_t ym_pic_first(void)
{
    const int32_t *n = SWAPPED ? G.pic_n2 : G.pic_n;
    int32_t r = 0;
    for (int32_t i = 0; i < ym_i32(G.pics, 8); i++) r += n[i];
    return r;
}
/* YSF_004d5160: the record of the chapter's entry i (0: none) */
const uint8_t *ym_pic_rec(int32_t i)
{
    if (i < 0 || i >= (SWAPPED ? G.pic_n2 : G.pic_n)[ym_i32(G.pics, 8)]) return NULL;
    if (ym_i32(G.pics, 8)) i += ym_pic_first();
    return G.rec + 24 * (SWAPPED ? G.pic2 : G.pic)[i][0];
}

/* a page's six values, two lines of three */
static void values(const char *v, double dx, double y)
{
    static const double at[3] = { 142.0, 214.0, 292.0 };
    float sz[2];
    for (int i = 0; i < 6; i++, v += 0x100) {
        rf_measure(v, g_rm_font, sz);
        text(v, (at[i % 3] - sz[0]) + dx, i < 3 ? y : y + 24.0, 0xffffffffu);
    }
}
/* YSF_004d5b40: an open entry: two half pages with the swapped tables' six values, or one page */
void ym_book_draw(void)
{
    char buf[256];
    float sz[2];
    uint8_t *p = G.book;
    const char *val = (const char *)p + 0x1978;
    const int32_t at = ym_i32(p, 0x2580), cur = ym_i32(G.pics, 4), chap = ym_i32(G.pics, 8);
    ym_draw(p, 0);
    ym_row(p, 0xac, 2);
    if (p[0x257c] == 0) {
        for (int32_t i = 0; i < 2; i++) {
            const uint8_t *r = ym_pic_rec(i + cur - cur % 2);
            const ypic *t = SWAPPED ? G.pic2 : G.pic;
            if (*(const char *)(uintptr_t)(uint32_t)t[i + at][2]) continue;
            if (chap == (SWAPPED ? 2 : 0) && i + cur > (SWAPPED ? G.pic_n2 : G.pic_n)[chap]) continue;
            if (r && !*r) {
                snprintf(buf, sizeof buf, "%2d", i + at + 1);
                rf_measure(buf, g_rm_font, sz);
                text(buf, (296.0 - sz[0]) + 264 * i, 58.0, 0xffffffffu);
                continue;
            }
            ym_draw(p, 0x408 + 0x158 * (uint32_t)i);
            ym_draw(p, 0x4b4 + 0x158 * (uint32_t)i);
            ym_draw(p, 0x2b0 + 0xac * (uint32_t)i);
            snprintf(buf, sizeof buf, "%2d", at + i + 1);
            rf_measure(buf, g_rm_font, sz);
            text(buf, (296.0 - sz[0]) + 264 * i, 58.0, 0xffffffffu);
            if (SWAPPED) values(val + 0x600 * i, 264 * i, 182.0);
        }
    } else {
        const uint8_t *r = ym_pic_rec(cur);
        if (r && !*r) {
            snprintf(buf, sizeof buf, "%2d", at + 1);
            rf_measure(buf, g_rm_font, sz);
            text(buf, (300.0 - sz[0]) + 264.0, 58.0, 0xffffffffu);
            return;
        }
        ym_draw(p, 0x6b8);
        ym_draw(p, 0x764);
        ym_row(p, 0x810, 2);
        snprintf(buf, sizeof buf, "%2d", at + 1);
        rf_measure(buf, g_rm_font, sz);
        text(buf, (300.0 - sz[0]) + 264.0, 58.0, 0xffffffffu);
        values(val, 264.0, 110.0);
    }
    ym_draw(p, 0x204);
}

/* YSF_004d79b0: the help */
void ym_help_draw(void)
{
    void *p = G.help;
    ym_draw(p, 0x10d0);
    if (G.help_seen[ym_i32(p, 0)]) ym_draw(p, 0x117c);
    for (uint32_t i = 0; i < 12; i++) {
        ym_draw(p, 0x814 - 0x810 + 0xac * i);
        ym_draw(p, 0x814 + 0xac * i);
    }
    ym_draw(p, 0x1024);
}

/* YSF_004c48d0: the camp menu (Ys VI: rm_menu_draw): the camera, the tabs, the bar, the open tab's page; the shade. The window's +0x170
 * the page within the tab */
void ym_draw_all(void *unused, const void *wnd)
{
    (void)unused;
    const int32_t cat = ym_i32(wnd, 0x170);
    rs_upload_camera();
    ym2_tabs_draw();
    ym_info_draw();
    switch (ym_i32(G.tabs, 0xc)) {
    case 0:
        ym_equip_draw();
        ym_stats_equip((uint32_t)G.equip_slot[10 * ym_i32(G.equip, 4)], cat);
        break;
    case 1:
        ym_items_draw();
        ym_stats_draw(&g_ps->stats);
        ym_flags_draw();
        break;
    case 2: case 6:
        ym_saves_draw();
        ym_ask_a_draw();
        ym_ask_c_draw();
        break;
    case 3: case 7: ym_config_draw(); break;
    case 4:
        if (cat < 19) ym_extra_draw();
        else if (cat < 21) {
            ym_pics_draw();
            ym_extra2_draw();
        } else if (cat == 21) ym_book_draw();
        else if (cat == 22) ym_help_draw();
        break;
    case 5:
        ym_saves_draw();
        ym_ask_b_draw();
        ym_ask_c_draw();
        break;
    default: break;
    }
    if (!G.top[0xac]) ym_draw(G.top, 0);
}
