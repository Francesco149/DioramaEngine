/* rshop.c — the shop window's draw. See rshop.h. x87: retail's operand order. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "rshop.h"
#include "rmenu.h"
#include "rfont.h"
#include "rxform.h"
#include "pstats.h"

#ifndef DE_GAME_YSF
static uint8_t s_sh[SH_SIZE] __attribute__((aligned(16)));
uint8_t *g_sh = s_sh;
/* PORT-DEBT(shop-grids, stub, 0x559960): the shop's counted grids' .data (0x559960..0x559ba0, beside the
 * menu grids) are not transcribed — the window logic that fills them is not ported either */
static int32_t s_held[16 * 9];
const int32_t *g_sh_held12 = s_held;
const int32_t *g_sh_held4 = s_held + 12 * 9;
/* PORT-DEBT(sword-table, stub, 0x558280): the swords' upgrade records (.data: availability, level, STR, cost,
 * the per-level description texts — game text, never committed) */
static sh_sword s_swords[3];
sh_sword *g_sh_swords = s_swords;
/* PORT-DEBT(upgrade-texts, stub, 0x52d568): the upgrade result texts (.rdata game text, never committed; the
 * port shows none) */
static const char *const s_results[40] = { [0 ... 39] = "" };
const char *const *g_sh_results = s_results;
/* the list's rows, scroll marks, first row, entries, rows shown */
enum { L_ROW = 0x6c0, L_UP = 0xc20, L_DOWN = 0xccc, L_NAME = 0xd78, L_TOP = 0x1328, L_N = 0x132c, L_SHOWN = 0x1330 };
#define PRICE ps_item_price
#else                                     /* Felghana: seven rows (Ys VI eight); the rest of the shop: ysf/shpdraw.c */
#include "ysf/gstate.h"
enum { L_ROW = 0x614, L_UP = 0xac8, L_DOWN = 0xb74, L_NAME = 0xc20, L_TOP = 0xf40, L_N = 0xf44, L_SHOWN = 0xf48 };
#define PRICE yitem_price
#endif

static void draw(void *o, uint32_t off) { rs_channel_draw((rchannel *)((uint8_t *)o + off)); }
static int shown(void *o, uint32_t off) { return (((rchannel *)((uint8_t *)o + off))->diffuse & 0xff000000u) != 0; }
static int32_t i32(const void *o, uint32_t off) { return *(const int32_t *)((const uint8_t *)o + off); }
static rchannel *ch(void *o, uint32_t off) { return (rchannel *)((uint8_t *)o + off); }

#ifndef DE_GAME_YSF
/* a counted grid of what the player holds: the frame +8; per slot (cells from +0x160) the cell unless
 * the slot is empty, its count in the system font at the cell's 32×32 bottom-right (red 0, none below
 * 0); the cursor +0xB4 in state 1 */
static void held_grid(void *p, const int32_t *held, int n)
{
    char buf[256];
    float sz[2];
    draw(p, 8);
    for (int i = 0; i < n; i++) {
        rchannel *c = ch(p, 0x160 + 0xac * (uint32_t)i);
        int32_t k = held[9 * i];
        if (k >= 0) rs_channel_draw(c);
        snprintf(buf, sizeof buf, "%d", k);
        rf_sys_measure(buf, sz);
        if (held[9 * i] != 0) {
            if (held[9 * i] > 0)
                rf_sys_draw(buf, 2, 0, ((c->x - sz[0]) - 1.0) + 32.0, ((c->y - sz[1]) + 3.0) + 32.0, 0xffffffffu, NULL);
        } else rf_sys_draw(buf, 2, 0, ((c->x - sz[0]) - 1.0) + 32.0, ((c->y - sz[1]) + 3.0) + 32.0, 0xffff0000u, NULL);
    }
    if (i32(p, 0) == 1) draw(p, 0xb4);
}
/* FUN_004230e0 (thiscall): the 12-slot grid */
void sh_cgrid12(void *p) { held_grid(p, g_sh_held12, 12); }
/* FUN_00423b70 (thiscall): the Catastrophe-mode 4-slot grid */
void sh_cgrid4(void *p) { held_grid(p, g_sh_held4, 4); }

#endif
/* FUN_00421ef0 / YSF_004d9ef0 (thiscall): the item list — the scroll marks +0xC20 / +0xCCC when entries lie above /
 * below; per shown row (+0x6C0, its back +0x160) the entry's name as the text of the channel +0xD78
 * (placed at the row's (38, 10), in the back's colour), the price right-aligned in the row tinted
 * 0xFFD0D000 and a system-font "G", "---Sold Out---" in the row's red for an entry without stock; the
 * cursor +8 in state 1, the channel +0xB4 when shown */
void sh_list(void *p)
{
    char buf[32];
    float sz[2];
    if (i32(p, L_TOP) > 0) draw(p, L_UP);
    if (i32(p, L_SHOWN) + i32(p, L_TOP) < i32(p, L_N)) draw(p, L_DOWN);
    rchannel *name = ch(p, L_NAME);
    const sh_entry *ent = (const sh_entry *)((const uint8_t *)p + 0xe28);
    for (int32_t i = 0; i < i32(p, L_SHOWN); i++) {
        rchannel *row = ch(p, L_ROW + 0xac * (uint32_t)i), *back = ch(p, 0x160 + 0xac * (uint32_t)i);
        rs_channel_draw(row);
        rs_channel_draw(back);
        rs_channel_rect(name, row->x + 38.0, row->y + 10.0, 32.0f, 32.0f, 2, 0);
        rs_channel_text(name, ent[i32(p, L_TOP) + i].name, back->diffuse);
        rs_channel_draw(name);
        snprintf(buf, sizeof buf, "%d", PRICE(ent[i32(p, L_TOP) + i].id));
        rf_measure(buf, g_rm_font, sz);
        uint32_t tint = rs_color_mul(back->diffuse, 0xffd0d000u);
        rf_draw(buf, 2, 0, ((row->w + row->x) - sz[0]) - 14.0, ((row->y + row->h) - sz[1]) - 2.0, tint, g_rm_font, NULL, 1, 1.0f);
        rf_sys_draw("G", 2, 0, (row->w + row->x) - 14.0, (row->y + row->h) - 15.0, back->diffuse, NULL);
        if (ent[i32(p, L_TOP) + i].stock == 0)
            rf_draw("---Sold Out---", 2, 0, row->x + 64.0, row->y + 18.0, row->diffuse & 0xffff0000u, g_rm_font, NULL, 1, 1.0f);
    }
    if (i32(p, 0) == 1) draw(p, 8);
    if (shown(p, 0xb4)) draw(p, 0xb4);
}

#ifndef DE_GAME_YSF
/* FUN_004243f0 (thiscall): +0xB4, +8, three channels from +0x20C, +0x410 when shown, +0x160 when +4 is set */
void sh_panel(void *p)
{
    draw(p, 0xb4);
    draw(p, 8);
    for (uint32_t i = 0; i < 3; i++) draw(p, 0x20c + 0xac * i);
    if (shown(p, 0x410)) draw(p, 0x410);
    if (i32(p, 4)) draw(p, 0x160);
}

/* FUN_004210b0 (thiscall): byte-identical to the menus' two-row panel 0x40ee70 */
void sh_panel2(void *p) { rm_panel_2rows(p); }
/* FUN_0040d570 (thiscall): byte-identical to the menus' two-row panel 0x40ee70 */
void sh_upanel(void *p) { rm_panel_2rows(p); }

#endif
/* FUN_00420da0 / YSF_004db6b0 (thiscall): the quantity box, when +8 is shown — +8, +0x2B8, +0x364; when the box +0x160
 * is shown: it, +0x20C, the quantity left of it, the total (the item's price × the quantity) and a
 * system-font "G" 123 to its right, "(1-N)" centred 66 to its left; then +0xB4 */
void sh_qty(void *p)
{
    char buf[256];
    float sz[2];
    if (!shown(p, 8)) return;
    draw(p, 8);
    draw(p, 0x2b8);
    draw(p, 0x364);
    if (shown(p, 0x160)) {
        rchannel *c = ch(p, 0x160);
        rs_channel_draw(c);
        draw(p, 0x20c);
        snprintf(buf, sizeof buf, "%d", i32(p, 0x414));
        rf_measure(buf, g_rm_font, sz);
        rf_draw(buf, 2, 0, (c->x - sz[0]) - 12.0, c->y + 2.0, c->diffuse, g_rm_font, NULL, 1, 1.0f);
        int32_t price = PRICE(i32(p, 0x410));
        snprintf(buf, sizeof buf, "%d", (int32_t)((uint32_t)price * (uint32_t)i32(p, 0x414)));
        rf_measure(buf, g_rm_font, sz);
        rf_draw(buf, 2, 0, (c->x - sz[0]) + 123.0, c->y + 2.0, c->diffuse, g_rm_font, NULL, 1, 1.0f);
        rf_sys_draw("G", 2, 0, c->x + 123.0, (c->y + 2.0) + 4.0, c->diffuse, NULL);
        snprintf(buf, sizeof buf, "(1-%d)", i32(p, 0x418));
        rf_sys_measure(buf, sz);
        rf_sys_draw(buf, 2, 0, (c->x - 66.0) - sz[0] * 0.5, c->y + 13.0, c->diffuse, NULL);
    }
    draw(p, 0xb4);
}

#ifndef DE_GAME_YSF
/* FUN_0040e9b0 (thiscall): the upgrade list — the highlight +0x6C0 in the selected sword's (+0) row
 * colour; per listed sword (rows from +8, a second channel 0x204 on) "Lv.NN" / "Lv.Max", "STR+NNN" and,
 * below the top level, the next level's cost with "Next" tinted 0xFF00D0D0; +0x410 in state 2, +0x568,
 * +0x4BC when shown; the selected sword's name (the item record) and its level's description as the
 * texts of +0x76C / +0x818; +0x614 when shown */
void sh_upgrade(void *p)
{
    char buf[68];
    float sz[2];
    uint32_t sel = ch(p, 8 + 0xac * (uint32_t)i32(p, 0))->diffuse;
    if (sel & 0xff000000u) {
        rs_channel_colors(ch(p, 0x6c0), sel, 0);
        draw(p, 0x6c0);
    }
    for (int i = 0; i < 3; i++) {
        const sh_sword *sw = &g_sh_swords[i];
        rchannel *c = ch(p, 8 + 0xac * (uint32_t)i);
        if (sw->avail <= 0) continue;
        rs_channel_draw(c);
        draw(c, 0x204);
        uint32_t col = c->diffuse;
        if (sw->level == 11) snprintf(buf, sizeof buf, "Lv.Max");
        else snprintf(buf, sizeof buf, "Lv.%2d", sw->level);
        rf_draw(buf, 2, 0, c->x + 56.0, c->y + 21.0, col, g_rm_font, NULL, 1, 1.0f);
        snprintf(buf, sizeof buf, "STR+%3d", (int32_t)(float)floor(sw->str));
        rf_draw(buf, 2, 0, c->x + 56.0, c->y + 38.0, col, g_rm_font, NULL, 1, 1.0f);
        if (sw->level == 11) continue;
        snprintf(buf, sizeof buf, "%7d", (int32_t)(float)floor(sw->next));
        rf_measure(buf, g_rm_font, sz);
        uint32_t tint = col & 0xff00d0d0u;
        rf_draw(buf, 2, 0, (c->x + 220.0) - sz[0], c->y + 36.0, tint, g_rm_font, NULL, 1, 1.0f);
        rf_draw("Next", 2, 0, ((c->x + 220.0) - sz[0]) - 12.0, (c->y + 36.0) - 14.0, tint, g_rm_font, NULL, 1, 1.0f);
    }
    if (i32(p, 4) == 2) draw(p, 0x410);
    if (shown(p, 0x568)) draw(p, 0x568);
    if (shown(p, 0x4bc)) draw(p, 0x4bc);
    rchannel *n = ch(p, 0x76c);
    rs_channel_rect(n, 72.0f, 106.0f, 32.0f, 32.0f, 2, 0);
    int32_t k = i32(p, 0);
    rs_channel_text(n, g_ps_items[k].name, ch(p, 8 + 0xac * (uint32_t)k)->diffuse | 0xffffffu);
    rs_channel_draw(n);
    rchannel *d = ch(p, 0x818);
    rs_channel_rect(d, 170.0f, 114.0f, 32.0f, 32.0f, 2, 0);
    k = i32(p, 0);
    const sh_sword *sw = &g_sh_swords[k];
    const char *desc = *(const char *const *)((const uint8_t *)sw + 0x10 + 4 * sw->level);   /* desc[level − 1] */
    rs_channel_text(d, desc, ch(p, 8 + 0xac * (uint32_t)k)->diffuse | 0xffffffu);
    rs_channel_draw(d);
    if (shown(p, 0x614)) draw(p, 0x614);
}

/* FUN_0040cc20 (thiscall): the upgrade result, when +0xC4 is shown — it; for the sword +0x2D4 (the
 * player's): "Lv.   N" right-aligned at 440, an arrow +0x170, the new level; "STR+ N" (+0x2D8), the arrow,
 * the new STR; the level's result text as the text of +0x21C unless empty; then +0x18 when shown */
void sh_uresult(void *p)
{
    char buf[256];
    float sz[2];
    if (shown(p, 0xc4)) {
        draw(p, 0xc4);
        const int32_t k = i32(p, 0x2d4);
        rchannel *arrow = ch(p, 0x170);
        snprintf(buf, sizeof buf, "Lv.   %3d", g_ps->equip.sword[k].level - 1);
        rf_measure(buf, g_rm_font, sz);
        rf_draw(buf, 2, 0, 440.0 - sz[0], 188.0f, ch(p, 0xc4)->diffuse, g_rm_font, NULL, 1, 1.0f);
        rs_channel_rect(arrow, 448.0f, 188.0f, 8.0f, 16.0f, 2, 0);
        rs_channel_colors(arrow, ch(p, 0xc4)->diffuse, 0);
        rs_channel_draw(arrow);
        snprintf(buf, sizeof buf, "%3d", g_ps->equip.sword[k].level);
        rf_draw(buf, 2, 0, 460.0f, 188.0f, ch(p, 0xc4)->diffuse, g_rm_font, NULL, 1, 1.0f);
        snprintf(buf, sizeof buf, "STR+ %3d", i32(p, 0x2d8));
        rf_measure(buf, g_rm_font, sz);
        rf_draw(buf, 2, 0, 440.0 - sz[0], 216.0f, ch(p, 0xc4)->diffuse, g_rm_font, NULL, 1, 1.0f);
        rs_channel_rect(arrow, 448.0f, 216.0f, 8.0f, 16.0f, 2, 0);
        rs_channel_colors(arrow, ch(p, 0xc4)->diffuse, 0);
        rs_channel_draw(arrow);
        snprintf(buf, sizeof buf, "%3d", (int32_t)(float)floor(g_ps->equip.sword[k].atk));
        rf_draw(buf, 2, 0, 460.0f, 216.0f, ch(p, 0xc4)->diffuse, g_rm_font, NULL, 1, 1.0f);
        if (*g_sh_results[10 * i32(p, 0x2d4) + g_ps->equip.sword[k].level]) {
            rchannel *r = ch(p, 0x21c);
            rs_channel_rect(r, 352.0f, 288.0f, 32.0f, 32.0f, 2, 0);
            rs_channel_text(r, g_sh_results[10 * i32(p, 0x2d4) + g_ps->equip.sword[k].level], ch(p, 0xc4)->diffuse);
            rs_channel_draw(r);
        }
    }
    if (shown(p, 0x18)) draw(p, 0x18);
}

#define S(off) ((void *)(g_sh + (off)))
#define M(off) ((void *)(g_rm_menu + (off)))

/* FUN_0049d520: the shop — the camera constants, the back channel, the status panel previewing the
 * selected list entry's item; the item shop (wnd +0x164 set): the held grid (Catastrophe: the 4-slot
 * one), the list, the panel, the description bar, the two-row panel, the quantity box; else the upgrade
 * window: its list, panel, the description bar, the result. Last the menus' top channel (retail's shared
 * tail 0x40b1c0). `wnd`: GoWndShop2, its +0x170 the preview category. */
void sh_draw(void *unused, const void *wnd)
{
    (void)unused;
    rs_upload_camera();
    draw(g_sh, SH_BACK);
    const void *list = S(SH_LIST);
    const sh_entry *e = (const sh_entry *)((const uint8_t *)list + 0xe28) + (i32(list, 0x1328) + i32(list, 4));
    rm_stats_preview_equip(M(RM_STATS), i32(wnd, 0x170), e->id);
    if (i32(wnd, 0x164)) {
        if (*g_ps_catastrophe > 0) sh_cgrid4(S(SH_CGRID4));
        else sh_cgrid12(S(SH_CGRID12));
        sh_list(S(SH_LIST));
        sh_panel(S(SH_PANEL));
        rm_infobar_draw(M(RM_INFOBAR));
        sh_panel2(S(SH_PANEL2));
        sh_qty(S(SH_QTY));
    } else {
        sh_upgrade(S(SH_UPGRADE));
        sh_upanel(S(SH_UPANEL));
        rm_infobar_draw(M(RM_INFOBAR));
        sh_uresult(S(SH_URESULT));
    }
    if (!*((uint8_t *)M(RM_TOP) + 0xb4)) draw(M(RM_TOP), 8);
}

/* FUN_0040d600 (thiscall on the upgrade result's panel: +0 its state, four channels from +0x10): the state 0; every channel's
 * colours 0, 0; then each render mode 0x24041 and sprite texture 5 with its rectangle of the sheet — the panel (0, 0, 0.66015625,
 * 0.3828125), the cue (0, 0.8515625, 0.13671875, 0.9375; blinking at rate 8), the two marks (0, 0.9375, 0.125, 1) and (0.125,
 * 0.9375, 0.25, 1) (.rdata 0x52d66c..0x52d684) */
void sh_ures_reset(void *p)
{
    uint8_t *o = p;
    rchannel *c0 = (rchannel *)(o + 0x10), *c1 = (rchannel *)(o + 0xbc), *c2 = (rchannel *)(o + 0x168), *c3 = (rchannel *)(o + 0x214);
    memset(o, 0, 4);
    rs_channel_colors(c0, 0, 0);
    rs_channel_colors(c1, 0, 0);
    rs_channel_colors(c2, 0, 0);
    rs_channel_colors(c3, 0, 0);
    rs_channel_mode(c0, 0x24041u);
    rs_channel_tex_id(c0, 5);
    rs_channel_uv(c0, 0.0f, 0.0f, 0x1.52p-1f, 0x1.88p-2f);
    rs_channel_mode(c1, 0x24041u);
    rs_channel_tex_id(c1, 5);
    rs_channel_uv(c1, 0.0f, 0x1.b4p-1f, 0x1.18p-3f, 0x1.ep-1f);
    rs_channel_blink(c1, 1, 8);
    rs_channel_mode(c2, 0x24041u);
    rs_channel_tex_id(c2, 5);
    rs_channel_uv(c2, 0.0f, 0x1.ep-1f, 0x1p-3f, 1.0f);
    rs_channel_mode(c3, 0x24041u);
    rs_channel_tex_id(c3, 5);
    rs_channel_uv(c3, 0x1p-3f, 0x1.ep-1f, 0x1p-2f, 1.0f);
}

/* FUN_00416c70 (thiscall on the item window's icon block): its two channels off-screen at (640, 480) 32 × 32, the big icon
 * (+0x9B8) at (74, 134) 80 × 80, fit mode 2 / 0, render mode 0x24041, the whole texture, white (specular 0); +0xA68 0 */
void sh_icon_reset(void *p)
{
    uint8_t *o = p;
    rs_channel_rect((rchannel *)o, 640.0f, 480.0f, 32.0f, 32.0f, 2, 0);
    rs_channel_rect((rchannel *)(o + 0xac), 640.0f, 480.0f, 32.0f, 32.0f, 2, 0);
    rchannel *b = (rchannel *)(o + 0x9b8);
    rs_channel_rect(b, 74.0f, 134.0f, 80.0f, 80.0f, 2, 0);
    rs_channel_mode(b, 0x24041u);
    rs_channel_uv(b, 0.0f, 0.0f, 1.0f, 1.0f);
    rs_channel_colors(b, 0xffffffu, 0);
    memset(o + 0xa68, 0, 4);
}
#endif
