/* gshop.c — GoWndShop2's toggle, constructor, open and step; the info bar's shop entry; the bar's and the
 * stats panel's resets. See gshop.h. x87: every float argument is retail's dword store of the expression (wf32); sums are
 * long double (retail's st at the thread's precision); .rdata qwords (doubles) noted where retail reads one. */
#include "gshop.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "crt.h"
#include "geffect.h"
#include "gload.h"
#include "gmitem.h"
#include "gobj.h"
#include "gwnddialognew.h"
#include "pstats.h"
#include "rdevice.h"
#include "rinput.h"
#include "rterror.h"

static inline float wf32(long double x) { volatile float v = (float)x; return v; }
static inline void *S(uint32_t off) { return g_sh + off; }
static inline void *M(uint32_t off) { return g_rm_menu + off; }
static inline int32_t I32(const void *o, uint32_t off) { int32_t v; memcpy(&v, (const uint8_t *)o + off, 4); return v; }

/* the port's own build: placeholders (rhost binds retail's) */
static int32_t s_wheel_hold;
static uint32_t s_seq;
static IDirect3DBaseTexture9 *s_tex_back, *s_tex_panel;
static const char *const s_tex_path[5][2] = { { "", "" }, { "", "" }, { "", "" }, { "", "" }, { "", "" } };
static const int32_t s_stock_n[5] = { -1 }, s_stock_n_cata[5] = { -1 };
static const int32_t *const s_stock[5], *const s_stock_cata[5];
static const sh_swordrec s_swords[3];
static const rm_cslot s_held12[12], s_held4[4];
sw_refs g_sw = { &rinput_idx, rinput_slots, &s_wheel_hold, &s_seq, NULL, &s_tex_back, &s_tex_panel, s_tex_path, s_stock_n,
                 s_stock, s_stock_n_cata, s_stock_cata, s_swords, s_held12, s_held4 };
static void no_stat(void) {}
static int32_t no_font(void) { return 0; }
static uint32_t no_sprites(uint32_t set) { return set; }
static IDirect3DBaseTexture9 *no_tex(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c)
{
    (void)path; (void)fmt; (void)a; (void)b; (void)info; (void)c;
    return NULL;
}
static void no_input(void *p, ginput in) { (void)p; (void)in; }
sw_calls g_sw_calls = { no_stat, no_font, no_sprites, no_sprites, no_tex, no_tex, no_input, bgm_play };

/* ============================== the toggle, the constructor ============================== */

/* FUN_00446490 (cdecl): the shop open (0x578c08 bit 1) → its window (GoWndShop2 live[0]) asked to close, bit 1 cleared; else
 * with no shop window and the player alive (HP ≥ 1: `fld1; fcomp; test ah, 41h; jp` — NaN skips) the main menu asked to
 * close (its live[0] +0x160), bit 0 cleared, a GoWndShop2 built (pool 0x55a008, 0x390) and opened with `mode`, bit 1 set.
 * Callers: 0x496fc0 (the script's shop command) and the step's close (−1) */
void shop_toggle(int32_t mode)
{
    uint32_t *m = g_gframe.unk_578c08;
    const gpool *main2 = &g_gobj.pool[GP_WNDMAIN2];
    gpool *shop2 = &g_gobj.pool[GP_WNDSHOP2];
    if (*m & 2) {
        if (shop2->n) ((uint8_t *)shop2->live[0])[0x160] = 1;
        *m &= ~2u;
        return;
    }
    if (shop2->n || !(g_ps->stats.hp >= 1.0f)) return;
    if (main2->n) ((uint8_t *)main2->live[0])[0x160] = 1;
    *m &= ~1u;
    void *o = pool_alloc(shop2, 0x390);   /* 0x446506 → 0x445ba0 */
    /* (retail's EH frame frees the slot if the constructor throws, 0x445d90: as pause_toggle's, PORT-DEBT ctor-unwind) */
    sh_wnd *w = o ? sh_wnd_new(o) : NULL;
    if (w) sh_open(w, mode);
    *m |= 2u;
}

/* FUN_0049c8d0 (thiscall): GoWndShop2's constructor — GoBase class 24, id (++0x5b8e7c & 0xFFFFFF) | 0x18000000; its vtable
 * (0x533b24); the text object +0x174 (0x4df220); the side channels reset (0x4245d0); +0x160..+0x170 zero */
sh_wnd *sh_wnd_new(void *o)
{
    const uint32_t n = ++*g_sw.seq;
    gobase_init(o, 0x18, (n & 0xffffffu) | 0x18000000u);
    sh_wnd *w = o;
    ((gobj *)o)->vt = g_sw.vt;
    rt_init(&w->text);
    rs_channel_reset(&w->side[0]);
    rs_channel_reset(&w->side[1]);
    w->close = 0;
    w->mode = 0;
    w->cur_x = 0;
    w->cur_y = 0;
    w->state = 0;
    return w;
}

/* ============================== the open ============================== */

/* the backbuffer's height as retail converts the UINT: fild, + 2^32 (.rdata 0x52dd58, a dword) when negative, stored */
static float bb_height(void)
{
    const int32_t h = (int32_t)g_rd->pp.BackBufferHeight;
    long double v = h;
    if (h < 0) v += 4294967296.0f;
    return wf32(v);
}

/* the pillar-box side channels (0x49ca70 inlines both layouts): render mode 0x20001, fit modes 573 (unscaled) / 0. Left:
 * (0, 0) w = fit_x(0, 2) (stored, reloaded), h the backbuffer's; u 0..ul, v 0..0.75. Right: x = fit_x(640, 2) − 0.5, w =
 * (fit_x(640, 3) − fit_x(640, 2)) + 0.5 (the first kept as a qword temporary; 640 and 0.5 .rdata qwords 0x52dd48 /
 * 0x52dab8), the three fits in that order; u ur..1 */
static void sides(sh_wnd *w, float ul, float ur, uint32_t tex)
{
    rchannel *l = &w->side[0], *r = &w->side[1];
    float h = bb_height();
    const float lw = wf32(rs_fit_x(0.0, 2, 0));                       /* 0x49cc46 → 0x4d74d0 */
    rs_channel_rect(l, 0.0f, 0.0f, lw, h, RCH_UNSCALED, 0);
    rs_channel_uv(l, 0.0f, 0.0f, ul, 0.75f);                         /* 0x52dd54 */
    rs_channel_mode(l, 0x20001u);
    rs_channel_tex_id(l, tex);
    h = bb_height();
    const double a = rs_fit_x(640.0, 3, 0);                           /* 0x49cce4 */
    const double b = rs_fit_x(640.0, 2, 0);                           /* 0x49cd00 */
    const float rw = wf32(((long double)a - b) + 0.5);
    const double c = rs_fit_x(640.0, 2, 0);                           /* 0x49cd33 */
    const float rx = wf32((long double)c - 0.5);
    rs_channel_rect(r, rx, 0.0f, rw, h, RCH_UNSCALED, 0);
    rs_channel_uv(r, ur, 0.0f, 1.0f, 0.75f);
    rs_channel_mode(r, 0x20001u);
    rs_channel_tex_id(r, tex);
}

/* a texture load that throws RuntimeError(line, ".\\yoshi\\go_wndshop2.cpp", E_FAIL's text → the path) on failure */
static void tex_fail(const char *path, int line)
{
    char msg[300];
    rt_format(msg, 0x12c, (int32_t)0x80004005u, path, 0);            /* 0x49cb21 / 0x49cbb3 → 0x4c3f70 */
    rt_throw(line, ".\\yoshi\\go_wndshop2.cpp", msg);                /* 0x4c4420 + _CxxThrowException (throw info 0x54dbc0) */
}

/* FUN_0049ca70 (thiscall, ret 4): the window opened in `mode` — Steam's items stat (0x4c03c0), the shop's music (25, 1), the
 * cursor at the open from the input slot, the channels' font buffer (0x424500), the sprite sheets 0 and 3 (0x424af0); the
 * back's texture (0x568550[mode][1], format 23 → 0x5b530c; line 249) and the panels' ([mode][0], format 25 → 0x5b5308; line
 * 257). The side channels by the screen: aspect_x ≥ 1.21 (.rdata qword 0x52dd60; NaN the other way) u 0.16796875 /
 * 0.83203125, textures 0x22 (shop) / 0x24 (upgrade); else u 0.1015625 / 0.8984375, 0x23 / 0x25. The back channel 640 × 480
 * (u 0..0.625, v 0..0.9375, mode 0x20001) with its texture. Item shop: state 3, every item panel reset (the list with the
 * mode's stock table, Catastrophe's in Catastrophe mode), the stats panel at (32, 16), the description bar 0x416b90; the
 * upgrade: state 0, its three panels, the stats panel at (80, 24), the bar's icon block 0x416c70. Last the frame's state
 * (0x40b1a0) */
int32_t sh_open(sh_wnd *w, int32_t mode)
{
    g_sw_calls.stat_items();
    w->mode = mode;
    g_sw_calls.bgm(25, 1);                                            /* 0x49caa1 → 0x43df10 */
    const ginput *in = &g_sw.in_slots[*g_sw.in_idx];
    w->cur_x = in->cur_x;
    w->cur_y = in->cur_y;
    g_sw_calls.font_buf();
    g_sw_calls.sprite_load0(0);
    g_sw_calls.sprite_load3(3);
    IDirect3DBaseTexture9 *t = g_sw_calls.tex_load_back(g_sw.tex_path[w->mode][1], 0x17, 1, 2, NULL, 1);
    *g_sw.tex_back = t;
    if (!t) tex_fail(g_sw.tex_path[w->mode][1], 249);
    t = g_sw_calls.tex_load_panel(g_sw.tex_path[w->mode][0], 0x19, 1, 2, NULL, 1);
    *g_sw.tex_panel = t;
    if (!t) tex_fail(g_sw.tex_path[w->mode][0], 257);
    if (rs_aspect_x(0) >= 1.21)                                       /* 0x49cbfa → 0x4d7110 */
        sides(w, 0.16796875f, 0.83203125f, mode ? 0x22u : 0x24u);    /* .rdata 0x52dd50 / 0x52dd40 */
    else
        sides(w, 0.1015625f, 0.8984375f, mode ? 0x23u : 0x25u);      /* 0x52dd3c / 0x52dd38 */
    rchannel *back = S(SH_BACK);
    rs_channel_rect(back, 0.0f, 0.0f, 640.0f, 480.0f, 2, 0);         /* 0x52dd2c / 0x52d068 */
    rs_channel_uv(back, 0.0f, 0.0f, 0.625f, 0.9375f);                /* 0x52dd28 / 0x52d67c */
    rs_channel_mode(back, 0x20001u);
    rs_channel_tex(back, *g_sw.tex_back);
    if (w->mode) {
        w->state = 3;
        sh_panel_reset(S(SH_PANEL), *g_sw.tex_panel);         /* 0x49cfaa */
        sh_cgrid12_reset(S(SH_CGRID12));                       /* 0x49cfb4 */
        sh_cgrid4_reset(S(SH_CGRID4));                         /* 0x49cfbe */
        sh_panel2_reset(S(SH_PANEL2));                         /* 0x49cfc8 */
        const int32_t k = w->mode;
        if (*g_ps_catastrophe > 0) sh_list_reset(S(SH_LIST), g_sw.stock_n_cata[k], g_sw.stock_cata[k]);
        else sh_list_reset(S(SH_LIST), g_sw.stock_n[k], g_sw.stock[k]);   /* 0x49d003 */
        sh_qty_reset(S(SH_QTY));                               /* 0x49d00d */
        sh_stats_reset(M(RM_STATS), 32, 16, 0);
        sh_infobar_reset(M(RM_INFOBAR));
    } else {
        w->state = 0;
        sh_upgrade_reset(S(SH_UPGRADE), *g_sw.tex_panel);     /* 0x49d043 */
        sh_ures_reset(S(SH_UPANEL));                                  /* 0x49d04d → 0x40d600 (rshop.c; REVIEW: rshop.h names it
                                                                       * the upgrade result's panel, retail calls it on
                                                                       * 0x5b5c88 = SH_UPANEL) */
        sh_uresult_reset(S(SH_URESULT));                       /* 0x49d057 */
        sh_stats_reset(M(RM_STATS), 80, 24, 0);
        sh_icon_reset(M(RM_INFOBAR));                                 /* 0x49d071 → 0x416c70 (rshop.c) */
    }
    return sh_top_set(M(RM_TOP), w->state);                 /* 0x49d082 */
}

/* ============================== the step ============================== */

/* FUN_0049d0a0 (thiscall): the frame's input record (the wheel: a turn holds it off for 3 steps, 0x5b8e80; the menu shade's
 * byte off: all of it cleared); the state +0x170. The item shop (+0x164 set): the panel; the counted grid (Catastrophe: the
 * 4-slot one) with the selected list entry's item; the two-row panel with that grid's rect, its selected slot's id and
 * "sells at 3/4" (item 64 held and mode 3); the list; the quantity box with the selected row's channel, the entry's item and
 * its stock. The upgrade: its list, its panel with the list's rect, the result with the selected sword's id and its next
 * cost floored (floor of the float as a double, stored as a float, _ftol2). Then the bar (the state, the selected sword's id,
 * the grid's selected id, the entry's item, the flag, the result's state) and the frame 0x40b910 with every panel's rect
 * (retail fetches them panel2, grid, panel, upanel, upgrade — into distinct locals), the row channel and the quantity box's
 * channel; the stats panel's empty input callback 0x41c320. State −1: the shop toggled off (0x446490(−1)), the window's +0x11
 * |= 2 (closing) and +0xA0 &= ~0x80; EAX 0. Else EAX 1. Retail re-reads every selection global at each use (the same values:
 * nothing between writes them) */
int32_t sh_step(void *wp)
{
    sh_wnd *w = wp;
    ginput in = g_sw.in_slots[*g_sw.in_idx];
    if (*g_sw.wheel_hold > 0) {
        --*g_sw.wheel_hold;
        in.wheel = 0;
    } else if (in.wheel != 0)
        *g_sw.wheel_hold = 3;
    if (!*(g_rm_menu + SW_MENU_SHADE_ON)) memset(&in, 0, sizeof in);
    int32_t *st = &w->state;
    uint8_t *list = S(SH_LIST);
    const sh_entry *ent = (const sh_entry *)(list + SW_LIST_ENTRIES);
    rchannel *rows = (rchannel *)(list + SW_LIST_ROWS);
    float r_upg[4], r_upanel[4], r_panel[4], r_grid[4], r_panel2[4], r_tmp[4];

    if (w->mode) {
        sh_panel_update(S(SH_PANEL), in, st);                  /* 0x49d133 */
        const int32_t eid = ent[I32(list, SW_LIST_FIRST) + I32(list, 4)].id;
        const float *gr;
        uint8_t sell34;
        int32_t held;
        if (*g_ps_catastrophe > 0) {
            sh_cgrid4_update(S(SH_CGRID4), in, st, eid);       /* 0x49d171 */
            sell34 = g_ps->count[64] > 0 && w->mode == 3;
            held = g_sw.held4[I32(S(SH_CGRID4), 4)].id;
            gr = sh_cgrid4_rect(S(SH_CGRID4), r_tmp);          /* 0x49d1a9 (retail's local −0x30) */
        } else {
            sh_cgrid12_update(S(SH_CGRID12), in, st, eid);     /* 0x49d1b5 */
            sell34 = g_ps->count[64] > 0 && w->mode == 3;
            held = g_sw.held12[I32(S(SH_CGRID12), 4)].id;
            gr = sh_cgrid12_cursor(S(SH_CGRID12), r_tmp);        /* 0x49d1ed (−0x40) */
        }
        sh_panel2_update(S(SH_PANEL2), in, st, gr, held, sell34);   /* 0x49d209 */
        sh_list_update(list, in, st);                          /* 0x49d224 */
        const int32_t sel = I32(list, 4);
        const int32_t e = I32(list, SW_LIST_FIRST) + sel;
        sh_entry *me = (sh_entry *)(list + SW_LIST_ENTRIES) + e;
        sh_qty_update(S(SH_QTY), in, st, (const float *)&rows[sel], me->id, &me->stock);   /* a channel: its rect */   /* 0x49d26f */
    } else {
        sh_upgrade_update(S(SH_UPGRADE), in, st);              /* 0x49d27e */
        const float *ur = sh_upgrade_rect(S(SH_UPGRADE), r_tmp);   /* 0x49d28d (−0x50) */
        sh_upanel_update(S(SH_UPANEL), in, st, ur);            /* 0x49d2a9 */
        const sh_swordrec *sw = &g_sw.swords[I32(S(SH_UPGRADE), 0)];
        const float fl = wf32(floor((double)sw->next));               /* 0x49d2c8 → _floor 0x4fa5a0; fstp dword */
        sh_uresult_update(S(SH_URESULT), in, st, sw->id, crt_ftol(fl));   /* 0x49d2d8 → _ftol2; 0x49d2fb */
    }

    const uint8_t sell34 = g_ps->count[64] > 0 && w->mode == 3;
    const int cata = *g_ps_catastrophe > 0;
    const int32_t held = cata ? g_sw.held4[I32(S(SH_CGRID4), 4)].id : g_sw.held12[I32(S(SH_CGRID12), 4)].id;
    const int32_t eid = ent[I32(list, SW_LIST_FIRST) + I32(list, 4)].id;
    sh_infobar((rm_infobar *)M(RM_INFOBAR), *st, g_sw.swords[I32(S(SH_UPGRADE), 0)].id, held, eid, sell34,
               I32(S(SH_URESULT), 0));                                /* 0x49d36d / 0x49d446 */
    const rchannel *row = &rows[I32(list, 4)];
    const float *p2 = sh_panel2_cursor(S(SH_PANEL2), r_panel2);  /* 0x49d392 / 0x49d46e */
    const float *gr = cata ? sh_cgrid4_rect(S(SH_CGRID4), r_grid)    /* 0x49d3a2 */
                           : sh_cgrid12_cursor(S(SH_CGRID12), r_grid); /* 0x49d481 */
    const float *pn = sh_panel_rect(S(SH_PANEL), r_panel);     /* 0x49d3b2 / 0x49d491 */
    const float *up = sh_upanel_rect(S(SH_UPANEL), r_upanel);  /* 0x49d3c5 / 0x49d4a1 */
    const float *ug = sh_upgrade_rect(S(SH_UPGRADE), r_upg);   /* 0x49d3d8 / 0x49d4b4 */
    sh_top_update(M(RM_TOP), *st, ug, up, pn, gr, p2, (const float *)row, (const float *)((uint8_t *)S(SH_QTY) + SW_QTY_CURSOR));
                                                                      /* 0x49d4c2 */
    g_sw_calls.stats_input(M(RM_STATS), in);
    if (*st != -1) return 1;
    shop_toggle(-1);                                                  /* 0x49d4e8 */
    gobj *o = wp;
    o->state |= 2;
    o->flags &= ~0x80u;
    return 0;
}

/* ============================== the bar, the stats panel ============================== */

/* FUN_004177e0 (thiscall, ret 0x18): the description bar for the shop's state — the price box's channel stepped (0x424ee0);
 * the description, name, text, price and the two corner texts emptied; by the state (a jump table, 0x417978: 9 cases, above
 * 8 the default): 0 / 1 "Select sword to strengthen." and the sword's item unless −1 or not held (count < 0); 2 by the
 * result's state "Strengthening..." (2) / "Sword strengthened." (3), no item; 3 "Select transaction type."; 4..6 "Select item
 * to buy." and the entry's item unless −1; 7 / 8 "Select item to sell." and the held slot's item (unless −1 or count < 0)
 * with its price: "Priceless" for 22..24, else "%d" of 0x445960's × 3 / 4 (sell34; 32-bit, C division) or / 2. Every
 * other way the bar's item −1. EAX 0x416f50's */
int32_t sh_infobar(rm_infobar *b, int32_t st, int32_t sword, int32_t held, int32_t entry, uint8_t sell34, int32_t ures)
{
    char *raw = (char *)b;
    rs_channel_step(&b->box);
    int32_t item = -1;
    b->desc[0] = 0;
    raw[MI_BAR_NAME] = 0;
    raw[MI_BAR_TEXT] = 0;
    b->price[0] = 0;
    b->top[0] = 0;
    b->bottom[0] = 0;
    switch ((uint32_t)st) {
    case 0:
    case 1:
        sprintf(b->desc, "Select sword to strengthen.");             /* .rdata 0x52e9a8 */
        if (sword == -1 || g_ps->count[sword] < 0) break;
        return rm_infobar_item(b, sword);
    case 2:
        if (ures == 2) sprintf(b->desc, "Strengthening...");          /* 0x52e980 */
        else if (ures == 3) sprintf(b->desc, "Sword strengthened."); /* 0x52e994 */
        break;
    case 3:
        sprintf(b->desc, "Select transaction type.");                /* 0x52e964 */
        break;
    case 4:
    case 5:
    case 6:
        sprintf(b->desc, "Select item to buy.");                     /* 0x52e950 */
        if (entry == -1) break;
        return rm_infobar_item(b, entry);
    case 7:
    case 8:
        sprintf(b->desc, "Select item to sell.");                    /* 0x52e938 */
        if (held == -1 || g_ps->count[held] < 0) break;
        item = held;
        if (held == 22 || held == 23 || held == 24) {
            sprintf(b->price, "Priceless");                          /* 0x52e8f4 */
        } else {
            const int32_t p = ps_item_price(held);                    /* 0x417900 → 0x445960 */
            if (sell34) sprintf(b->price, "%d", (int32_t)((uint32_t)p * 3u) / 4);   /* .rdata 0x52ddd0 */
            else sprintf(b->price, "%d", p / 2);
        }
        break;
    default:
        break;
    }
    return rm_infobar_item(b, item);
}

/* FUN_00416b90 (thiscall on the description bar): the frame at (64, 308) and the back at (76, 340), 32 × 32 (fit 2 / 0); the
 * price box at (224, 160) 128 × 128, render mode 0x24041, the whole texture, white transparent (0xFFFFFF, specular 0); the
 * picture's name pointer +0xA68 cleared. EAX 0x4247c0's */
uint32_t sh_infobar_reset(rm_infobar *b)
{
    rs_channel_rect(&b->frame, 64.0f, 308.0f, 32.0f, 32.0f, 2, 0);   /* .rdata 0x52d668 / 0x52e7ec / 0x52d608 */
    rs_channel_rect(&b->back, 76.0f, 340.0f, 32.0f, 32.0f, 2, 0);    /* 0x52e7e8 / 0x52ddac */
    rs_channel_rect(&b->box, 224.0f, 160.0f, 128.0f, 128.0f, 2, 0);  /* 0x52e7e0 / 0x52e7e4 / 0x52da70 */
    rs_channel_mode(&b->box, 0x24041u);
    rs_channel_uv(&b->box, 0.0f, 0.0f, 1.0f, 1.0f);
    const uint32_t r = rs_channel_colors(&b->box, 0xffffffu, 0);
    *(uint32_t *)((uint8_t *)b + MI_BAR_PIC) = 0;
    return r;
}

/* FUN_0041c0f0 (thiscall, ret 0xC; also the main menu's open 0x49bb60): the stats panel at (x, y) (+4 y, +0 x, stored in that
 * order), every channel render mode 0x24041 and sprite texture `tex`: the frame +8 at (x, y) 480 × 64, uv (0, 0)..(0.9375,
 * 0.5); +0xB4 (no rect) uv (0, 0.875)..(0.015625, 1); +0x20C at (x + 368, y − 2) 32 × 32, uv (0, 0.5)..(0.0625, 0.75); +0x160
 * at (x + 368, y + 30), uv (0.0625, 0.5)..(0.125, 0.75). The ints converted by fild (32-bit sums) */
void sh_stats_reset(void *p, int32_t x, int32_t y, uint32_t tex)
{
    uint8_t *o = p;
    int32_t *xy = (int32_t *)o;
    xy[1] = y;
    xy[0] = x;
    rchannel *c = (rchannel *)(o + 8);
    rs_channel_rect(c, (float)x, (float)y, 480.0f, 64.0f, 2, 0);     /* .rdata 0x52d068 / 0x52d668 */
    rs_channel_mode(c, 0x24041u);
    rs_channel_tex_id(c, tex);
    rs_channel_uv(c, 0.0f, 0.0f, 0.9375f, 0.5f);                     /* 0x52d67c / 0x52c64c */
    c = (rchannel *)(o + 0xb4);
    rs_channel_mode(c, 0x24041u);
    rs_channel_tex_id(c, tex);
    rs_channel_uv(c, 0.0f, 0.875f, 0.015625f, 1.0f);                 /* 0x52d5e8 / 0x52d5ec */
    c = (rchannel *)(o + 0x20c);
    rs_channel_rect(c, (float)(int32_t)((uint32_t)xy[0] + 0x170u), (float)(int32_t)((uint32_t)xy[1] - 2u), 32.0f, 32.0f, 2, 0);
    rs_channel_mode(c, 0x24041u);
    rs_channel_tex_id(c, tex);
    rs_channel_uv(c, 0.0f, 0.5f, 0.0625f, 0.75f);                    /* 0x52eb38 / 0x52dd54 */
    c = (rchannel *)(o + 0x160);
    rs_channel_rect(c, (float)(int32_t)((uint32_t)xy[0] + 0x170u), (float)(int32_t)((uint32_t)xy[1] + 30u), 32.0f, 32.0f, 2, 0);
    rs_channel_mode(c, 0x24041u);
    rs_channel_tex_id(c, tex);
    rs_channel_uv(c, 0.0625f, 0.5f, 0.125f, 0.75f);                  /* 0x52eb38 / 0x52d670 */
}
