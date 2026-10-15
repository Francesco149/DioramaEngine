/* rmenu.c — the pause menu's draw. See rmenu.h. */
#include "rmenu.h"
#include "rsprite.h"

static rm_slot40 s_grid20[20], s_grid15[15];
static rm_slot36 s_grid9[9], s_grid8[8];
/* PORT-DEBT(menu-grids, stub, 0x558738): the slot grids' initial .data contents (positions, icons,
 * links) are not transcribed — the menu logic that reads them is not ported either */
rm_slot40 *g_rm_grid20 = s_grid20;
rm_slot36 *g_rm_grid9 = s_grid9;
rm_slot36 *g_rm_grid8 = s_grid8;
rm_slot40 *g_rm_grid15 = s_grid15;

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
