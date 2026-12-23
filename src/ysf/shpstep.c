/* ysf/shpstep.c — see shpstep.h. The window's state (+0x170, `mode` below): 0 the command box, 1 the goods, 2 how many, 3 the purchase's question,
 * 4 the smith's pieces, 5 his question; −1 closes the shop. */
#include "shpstep.h"
#include "menkit.h"
#include "../drawlist.h"
#include "../gdtor.h"
#include "../geffect.h"
#include "../gplitem.h"
#include "../gwnddialognew.h"
#include "../rflush.h"
#include "../rinput.h"
#include "../rtext.h"
#include "../rxform.h"
#include "../strutil.h"
#include "gstate.h"
#include "scene.h"
#include "sprite.h"

#define W g_ysh
#define MODE 0x24041u
#define SRC ".\\yoshi\\go_wndshop2.cpp"
enum { ROW = 0x614, ICON = 0x160, ENT = 0xe28, FIRST = 0xf40, HAVE = 0xf44, ROWS = 0xf48 };   /* the goods */
ysh_refs g_ysh;
ysh_calls g_ysh_calls;

static void skin(void *p, uint32_t off, uint32_t tex, float u0, float v0, float u1, float v1)
{
    rs_channel_mode(ym_ch(p, off), MODE);
    rs_channel_tex_id(ym_ch(p, off), tex);
    uv(p, off, u0, v0, u1, v1);
}
/* the smith's voice in his two states, else the merchant's */
static void say(const int32_t *mode, const char *smith, const char *merchant) { yvoice_say((uint32_t)(*mode - 4) > 1 ? merchant : smith, 0x400); }
static sh_entry *entry(int32_t row) { return (sh_entry *)(void *)(G.sh_list + ENT) + I32(G.sh_list, FIRST) + row; }
static int32_t *slot(int32_t i) { return (int32_t *)(uintptr_t)G.up_slot + 12 * i; }
static int32_t slot_x(int32_t i) { return ((const uint8_t *)slot(i))[-4]; }
static int32_t slot_y(int32_t i) { return ((const uint8_t *)slot(i))[-3]; }

/* ---------------------------------------------------------------- the window */
/* YSF_004d8030 (Ys VI: sh_wnd_new) */
void *ysh_new(void *o)
{
    const uint32_t n = ++*W.seq;
    gobase_init(o, 0x18, (n & 0xffffffu) | 0x18000000u);
    sh_wnd *w = o;
    ((gobj *)o)->vt = W.vt;
    rt_init(&w->text);
    rs_channel_reset(&w->side[0]);
    rs_channel_reset(&w->side[1]);
    w->close = 0;
    w->mode = 0;
    w->cur_x = 0;
    w->cur_y = 0;
    w->state = 0;
    return o;
}

static void tex_free(IDirect3DBaseTexture9 **t)
{
    rc_release(*t, 0);
    *t = NULL;
}
/* YSF_004d8160: the map's music, the cursor back where it was, the sprites, the text object, the textures */
void ysh_dtor(gobj *o)
{
    sh_wnd *w = (sh_wnd *)(void *)o;
    o->vt = W.vt;
    ybgm_play(-1, 1);
    ym_warp(w->cur_x, w->cur_y);
    for (int i = 0; i < 58; i++) {
        rc_release(g_rs_sprite_tex[i], 0);
        g_rs_sprite_tex[i] = 0;
    }
    rt_release(g_rtext_channel);
    memset(g_rtext_channel, 0, 0xbc);
    tex_free(W.back);
    tex_free(W.panel);
    tex_free(W.bar_tex);
    tex_free(W.item_tex);
    rt_release(&w->text);
    o->vt = g_fxnew.vt_base;
}
/* YSF_004d8140 */
gobj *ysh_delete(gobj *o, int32_t f)
{
    ysh_dtor(o);
    if (f & 1) pool_free(&g_gobj.pool[GP_WNDSHOP2], o);
    return o;
}

/* YSF_004d82e0: the shop opened: 4 the smith's, else a merchant's (mode picks the goods) */
void ysh_open(void *o, int32_t mode)
{
    sh_wnd *w = o;
    w->mode = mode;
    ybgm_play(5, 1);
    const int32_t *in = (const int32_t *)(const void *)((const uint8_t *)G.in_slots + 52 * *G.in_idx);
    w->cur_x = in[0];
    w->cur_y = in[1];
    w->state = mode == 4 ? 4 : 1;
    yspr_text_init();
    yspr_load(0);
    yspr_load(3);
    *W.back = tex_load_in(W.path[2 * w->mode + 1], 23, 2, 199, SRC);
    *W.panel = tex_load_in(W.path[2 * w->mode], 25, 2, 207, SRC);
    ym_sides(w, 0x230, 0x2dc, mode == 4 ? 0x36 : 0x34);
    rect(G.sh_back, 0, 0.0f, 0.0f, 640.0f, 480.0f);
    rs_channel_mode(ym_ch(G.sh_back, 0), 0x20001);
    rs_channel_tex(ym_ch(G.sh_back, 0), *W.back);
    uv(G.sh_back, 0, 0.0f, 0.0f, 0.625f, 0.9375f);
    ysh_cmd_reset();
    ysh_list_reset(W.n[w->mode], W.goods[w->mode]);
    ysh_qty_reset();
    ysh_up_reset();
    ysh_ask_reset();
    ym_stats_reset(0, 10, 36);
    ysh_info_reset();
    I32(G.top, -4) = w->state;
    G.top[0xac] = 1;
    ym_ch(G.top, 0)->mode = MODE;
    yvoice_say(mode == 4 ? "vo_20068" : "vo_21013", 0x400);
}

static void die(sh_wnd *w)
{
    gobj *o = (gobj *)(void *)w;
    o->state |= 2;
    o->flags &= ~0x80u;
}
/* YSF_004d8d30 (Ys VI: gshop.c shop2_update) */
void ysh_update(sh_wnd *w)
{
    if ((uint8_t)w->close) { die(w); return; }
    if (rs_aspect_x(0) != 1.0) {
        rs_channel_draw(&w->side[0]);
        rs_channel_draw(&w->side[1]);
    }
    if (*W.whole) {
        if (!ysh_step(w)) return;
        g_ps->dirty |= 0x75u;
        ps_update();
        input_clear();
    }
    if (!*W.follow) return;
    drawrec_cb *r = draw_alloc(13, 0, 36);
    if (!r) return;
    r->h.key0 = 0x05000000;
    r->h.key1 = 0;
    r->fn = (void (*)(drawrec *, uint32_t))(uintptr_t)W.cb_draw;
    r->arg = (uint32_t)(uintptr_t)w;
}

/* YSF_004d8e10 (Ys VI: sh_step): every page with this poll's input, the light to the open one's cursor */
int32_t ysh_step(sh_wnd *w)
{
    ginput in;
    memcpy(&in, (const uint8_t *)G.in_slots + 52 * *G.in_idx, sizeof in);
    if (*W.wheel_wait > 0) {
        --*W.wheel_wait;
        in.wheel = 0;
    } else if (in.wheel) *W.wheel_wait = 3;
    if (!G.top[0xac]) memset(&in, 0, sizeof in);
    int32_t *mode = &w->state;
    uint8_t *l = G.sh_list;
    ysh_cmd_step(in, mode);
    ysh_list_step(in, mode);
    sh_entry *e = entry(I32(l, 4));
    ysh_qty_step(in, mode, &ym_ch(l, ROW + CH * I32(l, 4))->x, e->id, &e->stock);
    ysh_up_step(in, mode);
    float up[4];
    ysh_ask_step(in, mode, ysh_up_rect(up));
    ysh_info_step(I32(G.sh_up, 4), *mode, entry(I32(l, 4))->id);
    const int32_t *at = S.flag_rows + 2 * I32(G.sh_ask, 4);
    const float ask[4] = { (float)(at[0] + I32(G.sh_ask, 8) - 3), (float)(at[1] + I32(G.sh_ask, 0xc) - 3), 70.0f, 22.0f };
    ysh_shade(&ym_ch(G.sh_qty, 0xb4)->x, *mode, &ym_ch(l, ROW + CH * I32(l, 4))->x, ysh_up_rect(up), ask);
    if (*mode != -1) return 1;
    yshop_toggle(-1);
    die(w);
    return 0;
}
/* YSF_004d2ac0 (Ys VI: rm_menu_frame; its state is not the camp menu's, 4 bytes on): the light over all glides to the new state's cursor (state 0, the command box: what lay on retail's
 * stack; no shop opens on it) */
void ysh_shade(const float *qty, int32_t mode, const float *list, const float *up, const float *ask)
{
    const float *src[23] = { list, list, qty, qty, up, ask };
    for (int i = 6; i < 23; i++) src[i] = list;
    rm_menu_frame(G.top - 8, &I32(G.top, -4), mode, src);
}

/* ---------------------------------------------------------------- the command box: buy, leave (state 0; the sheet's rows) */
/* YSF_004d9170 */
void ysh_cmd_reset(void)
{
    uint8_t *p = G.sh_cmd;
    I32(p, 0) = 0;
    I32(p, -4) = 0;
    rect(p, 4, 256.0f, 8.0f, 512.0f, 512.0f);
    rs_channel_mode(ym_ch(p, 4), MODE);
    uv(p, 4, 0.0f, 0.0f, 1.0f, 1.0f);
    if (*W.panel) rs_channel_tex(ym_ch(p, 4), *W.panel);
    rs_channel_rect(ym_ch(p, 0xb0), 84.0f, 260.0f, 256.0f, 160.0f, 0, 0);
    skin(p, 0xb0, 4, 0.5f, 0.0f, 1.0f, 0.625f);
    colors(p, 0xb0, 1, 0xffffff);
    skin(p, 0x15c, 4, 0.0f, 0.5f, 0.15625f, 0.625f);
    rs_channel_mode(ym_ch(p, 0x360), MODE);
    rs_channel_tex_id(ym_ch(p, 0x360), 4);
    colors(p, 0x360, 1, 0xffffff);
    for (uint32_t i = 0; i < 2; i++) {                     /* retail's arguments are out of order: the size went to the anchors */
        const uint32_t c = 0x208 + CH * i;
        rs_channel_rect(ym_ch(p, c), 172.0f, 3.0f, 0.0f, (float)(318 + 32 * (int)i), 80, 32);
        skin(p, c, 4, 0.0f, (float)(160 + 32 * (int)i) * 0.00390625f, 0.15625f, (float)(192 + 32 * (int)i) * 0.00390625f);
        colors(p, c, 1, 0xffffff);
    }
}
static void cmd_cursor(uint8_t *p)
{
    const rchannel *r = ym_ch(p, 0x208 + CH * I32(p, -4));
    rect(p, 0x15c, r->x, r->y, 80.0f, 32.0f);
}
/* YSF_004d93f0 */
void ysh_cmd_step(ginput in, int32_t *mode)
{
    uint8_t *p = G.sh_cmd;
    int32_t *sel = &I32(p, -4);
    if (*mode != 0) memset(&in, 0, sizeof in);
    step(p, 0x360, 1);
    const int moved = step(p, 4, 1) | step(p, 0xb0, 1) | step(p, 0x15c, 1) | step(p, 0x208, 2);
    switch (I32(p, 0)) {
    case 0:
        if (*mode != 0 || moved) return;
        cmd_cursor(p);
        blink(p, 0x15c, 1);
        I32(p, 0) = 1;
        fade(p, 0xb0, WHITE, 0, 32.0f);
        fade(p, 0x15c, WHITE, 0, 32.0f);
        fades(p, 0x208, 2, WHITE, 0, 32.0f);
        fade(p, 4, WHITE, 0, 24.0f);
        return;
    case 1: {
        if (in.pressed & 0x4000) {
            *mode = -1;
            play(1);
            return;
        }
        const int32_t old = *sel;
        *sel = under(p, 0x208, 2, &in, (old + in.rep_y + 2) % 2);
        if (old != *sel) {
            play(3);
            cmd_cursor(p);
        }
        if (!picked(p, 0x208, *sel, &in)) return;
        I32(p, 0) = 2;
        play(0);
        blink(p, 0x15c, 0);
        return;
    }
    case 2: {
        if (moved) return;
        const int32_t n = *sel;
        if (n == 1) {
            *mode = -1;
            return;
        }
        if (n == 0) *mode = 1;
        I32(p, 0) = 3;
        fade(p, 0xb0, 0xffffff, 0, 128.0f);
        fade(p, 0x15c, 0xffffff, 0, 128.0f);
        fades(p, 0x208, 2, 0xffffff, 0, 128.0f);
        fade(p, 0x208 + CH * (uint32_t)n, 0xffffff, 0, 16.0f);
        rect(p, 0x360, 524.0f, 32.0f, 80.0f, 32.0f);
        uv(p, 0x360, 0.15625f, xf32((long double)(32 * (n + 5)) * 0.00390625), 0.3125f, xf32((long double)(32 * (n + 6)) * 0.00390625));
        fade(p, 0x360, WHITE, 0, 8.0f);
        return;
    }
    case 3:
        if (*mode != 0) return;
        I32(p, 0) = 0;
        fade(p, 0x360, 0xffffff, 0, 16.0f);
        return;
    default:
        return;
    }
}

/* ---------------------------------------------------------------- the goods */
/* YSF_004d9aa0: the list: a good's stock is 3 less what is held (60, 61), the difficulty's number less it (62, 63), else one when none is held */
void ysh_list_reset(int32_t n, const int32_t *ids)
{
    uint8_t *p = G.sh_list;
    I32(p, 0) = 0;
    I32(p, 4) = 0;
    I32(p, FIRST) = 0;
    if (n > 7) n = 7;
    I32(p, HAVE) = n;
    I32(p, ROWS) = n;
    const int32_t cap = W.cap[g_ps->difficulty];
    sh_entry *e = (sh_entry *)(void *)(p + ENT);
    for (int32_t i = 0; i < n; i++, e++) {
        const int32_t id = ids[i], held = g_ps->count[id];
        e->id = id;
        if (id >= 60 && id <= 61) e->stock = held != -1 ? 3 - held : 3;
        else if (id >= 62 && id <= 63) e->stock = held != -1 ? cap - held : cap;
        else e->stock = held <= 0;
        strcpy(e->name, S.item + 184 * id);
        str_subst_apply(e->name, 0x20);
    }
    for (int32_t i = 0; i < n; i++) {
        const uint32_t c = CH * (uint32_t)i;
        rect(p, ICON + c, 172.0f, (float)(22 + 38 * i), 32.0f, 32.0f);
        rs_channel_mode(ym_ch(p, ICON + c), MODE);
        rs_channel_tex(ym_ch(p, ICON + c), G.icon[entry(i)->id]);
        uv(p, ICON + c, 0.0f, 0.0f, 1.0f, 1.0f);
        rect(p, ROW + c, 168.0f, (float)(18 + 38 * i), 224.0f, 40.0f);
        skin(p, ROW + c, 7, 0.0f, 0.0f, 0.875f, 0.15625f);
    }
    skin(p, 8, 7, 0.0f, 0.15625f, 0.875f, 0.3125f);
    blink(p, 8, 1);
    skin(p, 0xb4, 7, 0.0f, 0.3125f, 0.875f, 0.46875f);
    colors(p, 0xb4, 1, 0);
    rect(p, 0xac8, 168.0f, -6.0f, 224.0f, 20.0f);
    skin(p, 0xac8, 7, 0.0f, 0.46875f, 0.875f, 0.546875f);
    rect(p, 0xb74, 168.0f, 290.0f, 224.0f, 20.0f);
    skin(p, 0xb74, 7, 0.0f, 0.546875f, 0.875f, 0.625f);
    ysh_list_tint(0, 0);
}
/* YSF_004da8a0: the list lit or dimmed, at once or fading; what is sold out darker */
void ysh_list_tint(uint8_t on, uint8_t fading)
{
    uint8_t *p = G.sh_list;
    const uint32_t c = on ? WHITE : 0xff505050u;
    if (fading) fades(p, 0xac8, 2, c, 0, 24.0f);
    else colors(p, 0xac8, 2, c);
    for (int32_t i = 0; i < I32(p, ROWS); i++) {
        const uint32_t k = CH * (uint32_t)i, ic = entry(i)->stock == 0 ? c & 0xff606060u : c;
        if (fading) {
            fade(p, ROW + k, c, 0, 24.0f);
            fade(p, ICON + k, ic, 0, 24.0f);
        } else {
            colors(p, ROW + k, 1, c);
            colors(p, ICON + k, 1, ic);
        }
    }
}
/* the choice kept on the rows, the list scrolled by one past an end */
static int32_t list_clamp(uint8_t *p, int32_t n)
{
    const int32_t rows = I32(p, ROWS);
    if (rows <= n) {
        n = rows - 1;
        if (I32(p, FIRST) + rows < I32(p, HAVE)) ++I32(p, FIRST);
    }
    if (n < 0) {
        n = 0;
        if (I32(p, FIRST)) --I32(p, FIRST);
    }
    return n;
}
/* YSF_004da1a0 */
void ysh_list_step(ginput in, int32_t *mode)
{
    uint8_t *p = G.sh_list;
    if (*mode != 1) memset(&in, 0, sizeof in);
    int moved = step(p, 8, 2);
    const int32_t rows = I32(p, ROWS);
    if (rows > 0) moved |= step(p, ROW, rows) | step(p, ICON, rows);
    step(p, 0xac8, 2);
    int32_t *sel = &I32(p, 4), *first = &I32(p, FIRST);
    switch (I32(p, 0)) {
    case 0:
        if (moved || *mode != 1) return;
        ysh_list_tint(1, 1);
        I32(p, 0) = 1;
        rect_as(p, 8, ym_ch(p, ROW + CH * (uint32_t)*sel));
        return;
    case 1: {
        if (in.pressed & 0x4000) {
            say(mode, "vo_20073", "vo_21018");
            *mode = -1;
            play(1);
            return;
        }
        const int32_t old = *sel, old_first = *first;
        int32_t n = old;
        if (!(in.held & 0x1000) && !*g_ml.mouse) {
            if (in.rep_x < 0) n = 0;
            if (in.rep_x > 0) n = rows - 1;
        }
        n = under(p, ROW, rows, &in, list_clamp(p, n + in.rep_y));
        if (*g_ml.mouse) {
            const int click = (in.pressed & 0x10000) != 0;
            if (click && hit(p, 0xac8, &in) && *first) --*first;
            if (click && hit(p, 0xb74, &in) && rows + *first < I32(p, HAVE)) ++*first;
        }
        const int32_t turn = -in.wheel < in.wheel ? in.wheel : -in.wheel;
        if (turn) {
            n = list_clamp(p, n - in.wheel / turn);
            const rchannel *r = ym_ch(p, ROW + CH * (uint32_t)n);
            const int32_t y = crt_ftol((long double)r->h + r->y), x = crt_ftol((long double)r->w + r->x);
            ym_warp(x, y);
        }
        *sel = n;
        if (old != n) {
            play(3);
            rect_as(p, 8, ym_ch(p, ROW + CH * (uint32_t)n));
        }
        if (old_first != *first) {
            play(3);
            for (int32_t i = 0; i < rows; i++) ym_ch(p, ICON + CH * (uint32_t)i)->tex = G.icon[entry(i)->id];
            ysh_list_tint(1, 0);
        }
        if (!picked(p, ROW, n, &in)) return;
        const sh_entry *e = entry(n);
        if (e->stock <= 0) {
            say(mode, "vo_20071", "vo_21017");
            play(2);
        } else if (g_ps->stats.gold >= (int32_t)yitem_price(e->id)) {
            say(mode, "vo_20069", "vo_21014");
            I32(p, 0) = 2;
            play(0);
            ysh_list_tint(0, 1);
            colors(p, ROW + CH * (uint32_t)n, 1, WHITE);
            colors(p, ICON + CH * (uint32_t)n, 1, WHITE);
            *mode = 3;
        } else {
            I32(p, 0) = 3;
            say(mode, "vo_20070", "vo_21015");
            play(2);
            I32(p, 0xe24) = 80;
            rect_as(p, 0xb4, ym_ch(p, ROW + CH * (uint32_t)n));
            fade(p, 0xb4, WHITE, 0, 64.0f);
        }
        return;
    }
    case 2:
        if (!moved) I32(p, 0) = 0;
        return;
    case 3:
        if (moved) return;
        if (--I32(p, 0xe24) <= 0 || (in.pressed & 0x16000) || in.wheel || in.rep_y || *g_ml.moved) {
            fade(p, 0xb4, 0, 0, 32.0f);
            I32(p, 0) = 0;
        }
        return;
    default:
        return;
    }
}

/* ---------------------------------------------------------------- the quantity box: how many (2), or the question alone (3) */
/* YSF_004daa90 */
void ysh_qty_reset(void)
{
    uint8_t *p = G.sh_qty;
    I32(p, 0) = 0;
    colors(p, 8, 6, 0);
    rs_channel_mode(ym_ch(p, 8), MODE);
    rs_channel_tex_id(ym_ch(p, 8), 8);
    skin(p, 0xb4, 8, 0.0f, 0.9140625f, 0.2734375f, 1.0f);
    blink(p, 0xb4, 1);
    skin(p, 0x160, 8, 0.7734375f, 0.9375f, 0.8984375f, 0.96875f);
    skin(p, 0x20c, 8, 0.7734375f, 0.96875f, 0.8984375f, 1.0f);
    skin(p, 0x2b8, 8, 0.2734375f, 0.9375f, 0.5234375f, 1.0f);
    skin(p, 0x364, 8, 0.5234375f, 0.9375f, 0.7734375f, 1.0f);
}
static void qty_cursor(uint8_t *p)
{
    const rchannel *b = ym_ch(p, 0x2b8 + CH * I32(p, 4));
    const float y = xf32((long double)b->y - (22.0L - b->h) * 0.5L), x = xf32((long double)b->x - 0.5L * (70.0L - b->w));
    rect(p, 0xb4, x, y, 70.0f, 22.0f);
}
/* YSF_004dac40: row = the chosen good's place on the list, stock = what is left of it */
void ysh_qty_step(ginput in, int32_t *mode, const float *row, int32_t item, int32_t *stock)
{
    uint8_t *p = G.sh_qty;
    int32_t *sel = &I32(p, 4), *n = &I32(p, 0x414), *most = &I32(p, 0x418);
    if (*mode != 2 && *mode != 3) memset(&in, 0, sizeof in);
    const int moved = step(p, 8, 6);
    switch (I32(p, 0)) {
    case 0: {
        const int32_t y = crt_ftol((long double)row[1] - 21.0), x = crt_ftol((long double)row[0] - 17.0);
        const int many = *mode == 2;
        if (!many && *mode != 3) return;
        I32(p, 0) = 1;
        fades(p, 8, 2, WHITE, 0, 64.0f);
        fades(p, 0x2b8, 2, WHITE, 0, 64.0f);
        if (many) fades(p, 0x160, 2, WHITE, 0, 64.0f);
        *n = 1;
        *sel = 0;
        if (many) {
            I32(p, 0x410) = item;
            *most = g_ps->stats.gold / (int32_t)yitem_price(item);
            if (*stock < *most) *most = *stock;
        }
        rect(p, 8, (float)x, (float)y, 256.0f, many ? 120.0f : 96.0f);
        if (many) uv(p, 8, 0.0f, 0.0f, 1.0f, 0.46875f);
        else uv(p, 8, 0.0f, 0.46875f, 1.0f, 0.84375f);
        const float by = (float)(y + (many ? 97 : 70));
        rect(p, 0x2b8, (float)(x + 40), by, 64.0f, 16.0f);
        rect(p, 0x364, (float)(x + 152), by, 64.0f, 16.0f);
        if (many) {
            rect(p, 0x160, (float)(x + 104), (float)(y + 66), 32.0f, 8.0f);
            rect(p, 0x20c, (float)(x + 104), (float)(y + 74), 32.0f, 8.0f);
        }
        qty_cursor(p);
        return;
    }
    case 1: {
        if (in.pressed & 0x4000) {
            say(mode, "vo_20074", "vo_21019");
            *mode = 1;
            play(1);
            ysh_qty_reset();
            return;
        }
        const int32_t old = *sel;
        *sel = under(p, 0x2b8, 2, &in, in.rep_x ? (old + 1) % 2 : old);
        if (old != *sel) {
            play(3);
            qty_cursor(p);
        }
        if (*mode == 2) {
            int32_t k = *n - in.rep_y;
            if (*g_ml.mouse && (in.pressed & 0x10000)) {
                if (hit(p, 0x160, &in)) k++;
                if (hit(p, 0x20c, &in)) k--;
            }
            if (in.wheel) {
                k += in.wheel / (-in.wheel < in.wheel ? in.wheel : -in.wheel);
                *sel = (*sel + 1) % 2;
            }
            if (k < 1) k = 1;
            *n = *most < k ? *most : k;
        }
        if (!picked(p, 0x2b8, *sel, &in)) return;
        *mode = 1;
        I32(p, 0) = 2;
        fade(p, 0x2b8 + CH * (uint32_t)*sel, WHITE, GREY, 64.0f);
        if (*sel) {
            say(mode, "vo_20074", "vo_21019");
            play(0);
            return;
        }
        say(mode, "vo_20072", "vo_21016");
        play(4);
        const int32_t price = (int32_t)yitem_price(item), k = *n;
        g_ps->stats.gold -= k * price;
        if (g_ps->count[item] == -1) g_ps->count[item] = 0;
        g_ps->count[item] += k;
        *stock -= k;
        if (item == 23) ++*W.bought23;
        else if (item == 60) ++*W.bought60;
        else if (item == 61) ++*W.bought61;
        else if (item == 63) ++*W.bought63;
        return;
    }
    case 2:
        if (moved) return;
        I32(p, 0) = 3;
        fade(p, 0x2b8 + CH * (uint32_t)*sel, WHITE, 0, 64.0f);
        return;
    case 3:
        if (moved) return;
        I32(p, 0) = 0;
        fades(p, 8, 6, 0, 0, 64.0f);
        return;
    default:
        return;
    }
}

/* ---------------------------------------------------------------- the smith's pieces */
/* YSF_004dcad0: the cursor's rectangle */
float *ysh_up_rect(float *out)
{
    const uint8_t *p = G.sh_up;
    const int32_t n = ym_i32(p, 4), y = 50 * slot_y(n) + ym_i32(p, 0xc) + 17;
    out[0] = (float)(ym_i32(p, 8) + 40 * slot_x(n) + 27);
    out[1] = (float)y;
    out[2] = 40.0f;
    out[3] = 40.0f;
    return out;
}
static void up_cursor(uint8_t *p)
{
    float r[4];
    ysh_up_rect(r);
    rect(p, 0xbc, r[0], r[1], r[2], r[3]);
}
/* YSF_004dba80 */
void ysh_up_reset(void)
{
    uint8_t *p = G.sh_up;
    for (int32_t i = 0; i < 18; i++) slot(i)[1] = g_ps->count[slot(i)[0]];
    I32(p, 0) = 0;
    ysh_up_tint(0, 0);
    rect(p, 0x10, 126.0f, 26.0f, 256.0f, 256.0f);
    skin(p, 0x10, 10, 0.0f, 0.0f, 1.0f, 1.0f);
    I32(p, 8) = 126;
    I32(p, 0xc) = 26;
    up_cursor(p);
    skin(p, 0xbc, 11, 0.0f, 0.5f, 0.15625f, 0.8125f);
    blink(p, 0xbc, 1);
    for (int32_t i = 0; i < 18; i++) {
        const uint32_t c = CH * (uint32_t)i;
        const int32_t x = 40 * slot_x(i) + 126, y = 50 * slot_y(i) + 26;
        rect(p, 0x168 + c, (float)(x + 30), (float)(y + 20), 34.0f, 34.0f);
        skin(p, 0x168 + c, 11, 0.0f, 0.0f, 0.1328125f, 0.265625f);
        rect(p, 0xd80 + c, (float)(x + 31), (float)(y + 21), 32.0f, 32.0f);
        rs_channel_mode(ym_ch(p, 0xd80 + c), MODE);
        rs_channel_tex(ym_ch(p, 0xd80 + c), G.icon[slot(i)[0]]);
        uv(p, 0xd80 + c, 0.0f, 0.0f, 1.0f, 1.0f);
    }
    for (uint32_t i = 0; i < 5; i++) skin(p, 0x1998 + CH * i, 11, 0.1328125f, 0.0f, 0.265625f, 0.265625f);
}
/* YSF_004dc380: the page lit or dimmed; a piece never held black, one used up dark */
void ysh_up_tint(uint8_t on, uint8_t fading)
{
    uint8_t *p = G.sh_up;
    const uint32_t c = on ? WHITE : 0xff808080u;
    if (fading) {
        fade(p, 0x10, c, 0, 16.0f);
        fades(p, 0x168, 18, c, 0, 16.0f);
        fades(p, 0x1998, 5, c, 0, 16.0f);
    } else {
        colors(p, 0x10, 1, c);
        colors(p, 0x168, 18, c);
        colors(p, 0x1998, 5, c);
    }
    for (int32_t i = 0; i < 18; i++) {
        const int32_t n = slot(i)[1];
        const uint32_t k = 0xd80 + CH * (uint32_t)i;
        if (n == -1) colors(p, k, 1, 0xff000000u);
        else if (n == 0) colors(p, k, 1, 0xff303030u);
        else if (fading) fade(p, k, c, 0, 16.0f);
        else colors(p, k, 1, c);
    }
}
/* YSF_004dbe20 */
void ysh_up_step(ginput in, int32_t *mode)
{
    uint8_t *p = G.sh_up;
    int32_t *sel = &I32(p, 4);
    if (*mode != 4) memset(&in, 0, sizeof in);
    const int moved = step(p, 0x10, 2) | step(p, 0x168, 18) | step(p, 0xd80, 18) | step(p, 0x1998, 5);
    switch (I32(p, 0)) {
    case 0:
        if (*mode != 4) return;
        I32(p, 0) = 1;
        ysh_up_tint(1, 1);
        return;
    case 1: {
        if (in.pressed & 0x4000) {
            say(mode, "vo_20073", "vo_21018");
            *mode = -1;
            play(1);
            return;
        }
        const int32_t old = *sel;
        const int32_t n = under(p, 0x168, 18, &in, slot(slot(old)[5 + in.rep_x])[8 + in.rep_y]);
        *sel = n;
        if (old != n) {
            play(3);
            up_cursor(p);
        }
        if (!picked(p, 0x168, n, &in)) return;
        const int32_t *s = slot(n);
        const int done = g_ps->equip.lv[s[0]] == 2;
        if (s[1] <= 0 || done || *G.raval < s[3] || g_ps->stats.gold < s[2]) {
            if (done) say(mode, "vo_20071", "vo_21017");
            else say(mode, "vo_20070", "vo_21015");
            play(2);
            return;
        }
        I32(p, 0) = 2;
        say(mode, "vo_20069", "vo_21014");
        play(0);
        uv(p, 0xbc, 0.15625f, 0.5f, 0.3125f, 0.8125f);
        blink(p, 0xbc, 0);
        fade(p, 0xbc, WHITE, 0x404040, 64.0f);
        fade(p, 0x168 + CH * (uint32_t)n, WHITE, 0x404040, 64.0f);
        fade(p, 0xd80 + CH * (uint32_t)n, WHITE, 0x404040, 64.0f);
        *mode = 5;
        return;
    }
    case 2:
        if (moved) return;
        I32(p, 0) = 3;
        fade(p, 0xbc, WHITE, 0, 24.0f);
        fade(p, 0x168 + CH * (uint32_t)*sel, WHITE, 0, 24.0f);
        fade(p, 0xd80 + CH * (uint32_t)*sel, WHITE, 0, 24.0f);
        return;
    case 3:
        if (*mode == 4 && !moved) I32(p, 0) = 1;
        return;
    default:
        return;
    }
}

/* ---------------------------------------------------------------- the smith's question */
/* YSF_004dcbe0 */
void ysh_ask_reset(void)
{
    uint8_t *p = G.sh_ask;
    I32(p, 0) = 0;
    colors(p, 0x10, 4, 0);
    skin(p, 0x10, 12, 0.0f, 0.0f, 1.0f, 0.5f);
    skin(p, 0xbc, 12, 0.0f, 0.578125f, 0.546875f, 0.75f);
    blink(p, 0xbc, 1);
    skin(p, 0x168, 12, 0.0f, 0.75f, 0.5f, 0.875f);
    skin(p, 0x214, 12, 0.0f, 0.875f, 0.5f, 1.0f);
}
/* YSF_004dcd30: at = the piece's place. The piece's level is counted by its slot's number, which is its item's */
void ysh_ask_step(ginput in, int32_t *mode, const float *at)
{
    uint8_t *p = G.sh_ask;
    int32_t *sel = &I32(p, 4);
    if (*mode != 5) memset(&in, 0, sizeof in);
    const int moved = step(p, 0x10, 4);
    switch (I32(p, 0)) {
    case 0: {
        if (*mode != 5) return;
        *sel = 0;
        const int32_t x = I32(p, 8) = crt_ftol((long double)at[0] - 6.0), y = I32(p, 0xc) = crt_ftol((long double)at[1] - 18.0);
        rs_channel_rect(ym_ch(p, 0x10), (float)x, (float)y, 128.0f, 64.0f, 3, 0);
        rect(p, 0xbc, (float)(x + 53), (float)(y + 17), 70.0f, 22.0f);
        for (uint32_t i = 0; i < 2; i++)
            rect(p, 0x168 + CH * i, (float)(x + S.flag_rows[2 * i]), (float)(y + S.flag_rows[2 * i + 1]), 64.0f, 16.0f);
        I32(p, 0) = 1;
        fades(p, 0x10, 4, WHITE, 0, 64.0f);
        return;
    }
    case 1: {
        if (in.pressed & 0x4000) {
            say(mode, "vo_20074", "vo_21019");
            *mode = 4;
            play(1);
            ysh_ask_reset();
            return;
        }
        const int32_t old = *sel, n = under(p, 0x168, 2, &in, in.rep_y ? (old + 1) % 2 : old);
        *sel = n;
        if (old != n) {
            play(3);
            const int32_t *r = S.flag_rows + 2 * n;
            rect(p, 0xbc, (float)(r[0] + I32(p, 8) - 3), (float)(r[1] + I32(p, 0xc) - 3), 70.0f, 22.0f);
        }
        if (!picked(p, 0x168, n, &in)) return;
        I32(p, 0) = 2;
        blink(p, 0xbc, 0);
        fade(p, 0x168 + CH * (uint32_t)n, WHITE, GREY, 64.0f);
        if (n) {
            say(mode, "vo_20074", "vo_21019");
            play(0);
            *mode = 4;
            return;
        }
        const int32_t k = I32(G.sh_up, 4);
        int32_t *lv = &g_ps->equip.lv[k];
        if (*lv < 2) {
            ++*lv;
            g_ps->dirty |= 0x10u;
            ps_update();
        }
        if (*lv == 2) g_ysh_calls.forged();
        const int32_t *s = slot(I32(G.sh_up, 4));
        g_ps->stats.gold -= s[2];
        *(int32_t *)(uintptr_t)G.raval -= s[3];
        say(mode, "vo_20072", "vo_21016");
        play(6);
        *mode = 4;
        return;
    }
    case 2:
        if (moved) return;
        I32(p, 0) = 3;
        fade(p, 0xbc, WHITE, 0, 64.0f);
        fade(p, 0x168 + CH * (uint32_t)*sel, WHITE, 0, 64.0f);
        return;
    case 3:
        if (moved) return;
        I32(p, 0) = 0;
        blink(p, 0xbc, 1);
        fades(p, 0x10, 4, 0, 0, 64.0f);
        return;
    default:
        return;
    }
}
