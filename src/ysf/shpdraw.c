/* ysf/shpdraw.c — the shop's draw (GoWndShop2; Ys VI: rshop.c, whose list and quantity box it shares). See menu.h. */
#include "menu.h"
#include <stdio.h>
#include "../rfont.h"
#include "../rmenu.h"
#include "../rshop.h"
#include "../rxform.h"

#define G g_ym
void ym_level_mark(const rchannel *c, int32_t lv);

static void text(const char *s, float x, float y, uint32_t col) { rf_draw(s, 2, 0, x, y, col, g_rm_font, NULL, 1, 1.0f); }

/* YSF_004d9920: the command box */
void ysh_cmd_draw(void)
{
    ym_draw(G.sh_cmd, 0xb0);
    ym_row(G.sh_cmd, 0x208, 2);
    if (ym_i32(G.sh_cmd, 0)) ym_draw(G.sh_cmd, 0x15c);
}
/* YSF_004dd430: the smith's question */
void ysh_ask_draw(void)
{
    if (!ym_shown(G.sh_ask, 0x10)) return;
    ym_draw(G.sh_ask, 0x10);
    ym_row(G.sh_ask, 0x168, 2);
    ym_draw(G.sh_ask, 0xbc);
}

/* YSF_004dc550: the smith's page: the pieces held, the worn ones' marks, the levels; at (+8, +0xC) what the chosen one's next level gives and
 * costs, red when it is more than there is */
void ysh_up_draw(void)
{
    char buf[256];
    float sz[2];
    void *p = G.sh_up;
    for (uint32_t i = 0; i < 18; i++)
        if (G.up_slot[12 * i] >= 0) ym_draw(p, 0xd80 + 0xac * i);
    if (g_ps->sword != -1) ym_draw(p, 0x1998);
    if (g_ps->shield != -1) ym_draw(p, 0x1a44);
    if (g_ps->armor != -1) ym_draw(p, 0x1af0);
    if (g_ps->equip.acc[0] != 0xff) ym_draw(p, 0x1b9c);
    if (g_ps->equip.acc[2] != 0xff) ym_draw(p, 0x1c48);
    for (uint32_t i = 0; i < 18; i++) {
        const int32_t *s = G.up_slot + 12 * i;
        if (s[1] > 0) ym_level_mark(ym_ch(p, 0xd80 + 0xac * i), g_ps->equip.lv[s[0]]);
    }
    const int32_t sel = ym_i32(p, 4), x = ym_i32(p, 8), y = ym_i32(p, 0xc), *s = G.up_slot + 12 * sel;
    if (s[1] > 0) {
        if (g_ps->equip.lv[s[0]] == 2) {
            text("-MAX LEVEL-", (float)(x + 32), (float)(y + 184), 0xffffffffu);
            text("-MAX LEVEL-", (float)(x + 32), (float)(y + 204), 0xffffffffu);
        } else {
            text(sel >= 6 ? "DEF +1" : "STR +2", (float)(x - 68), (float)(y + 204), 0xffffffffu);
            for (int k = 0; k < 2; k++) {
                const int32_t cost = s[2 + k], yy = y + 184 + 20 * k;
                const uint32_t col = (k ? *G.raval : g_ps->stats.gold) >= cost ? 0xff00ffffu : 0xffff0000u;
                text(k ? "Cost Raval" : "Cost Gold", (float)(x + 32), (float)yy, col);
                snprintf(buf, sizeof buf, "-%6d", cost);
                rf_measure(buf, g_rm_font, sz);
                text(buf, (float)(x + 212) - sz[0], (float)yy, col);
            }
        }
    }
    if (ym_i32(p, 0)) ym_draw(p, 0xbc);
}

/* YSF_004d9010: the shop: the back, the status panel previewing the list's choice, the command box with the list or the smith's page by the
 * window's +0x170, the bar, the quantity box; the shade */
void ysh_draw(void *unused, const void *wnd)
{
    (void)unused;
    rs_upload_camera();
    ym_draw(G.sh_back, 0);
    const sh_entry *ent = (const sh_entry *)(const void *)(G.sh_list + 0xe28);
    ym_stats_shop(ent[ym_i32(G.sh_list, 0xf40) + ym_i32(G.sh_list, 4)].id, ym_i32(wnd, 0x170));
    const int32_t st = ym_i32(wnd, 0x170);
    if (st == 4 || st == 5) {
        ysh_cmd_draw();
        ysh_up_draw();
        ysh_ask_draw();
    } else if (st) {
        ysh_cmd_draw();
        sh_list(G.sh_list);
    } else {
        sh_list(G.sh_list);
        ysh_cmd_draw();
    }
    ym_info_draw();
    sh_qty(G.sh_qty);
    if (!G.top[0xac]) ym_draw(G.top, 0);
}
