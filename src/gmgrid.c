/* gmgrid.c — the pause menu's slot-grid panels' updates. See gmgrid.h. The 9- and 8-slot overviews are one retail
 * routine compiled twice (instruction for instruction the same modulo the table / channel offsets, the frame's texture 9
 * vs 0x1D, and the 9-grid's ninth slot: equip.active, gated by pstate +0x288): one static body each here, with the
 * public fns as thin wrappers. The 15 / 20 / 12 grids differ in their logic and stay separate. */
#include "gmgrid.h"
#include <string.h>
#include "gsound.h"

static int32_t s_moved;                   /* the port's own build: placeholders (rhost binds retail's) */
static IDirect3DBaseTexture9 *s_icons[90];
mg_refs g_mg = { &s_moved, s_icons };

#define WHITE 0xffffffffu
#define GREY 0xff808080u
#define DARK 0xff303030u                  /* an empty slot's icon */
#define DIM 0xff707070u                   /* 0x415da0: an empty slot of the open section */

static inline rchannel *ch(void *p, uint32_t off) { return (rchannel *)((uint8_t *)p + off); }
static inline rchannel *slot(void *p, uint32_t grp, int32_t i) { return ch(p, grp + (uint32_t)i * MG_CHAN); }
static inline int32_t *f32i(void *p, uint32_t off) { return (int32_t *)((uint8_t *)p + off); }
#define STATE(p) (*f32i(p, MG_STATE))
#define ROW(p) (*f32i(p, MG_ROW))
#define PX(p) (*f32i(p, MG_X))
#define PY(p) (*f32i(p, MG_Y))
static inline int32_t sub16(int32_t v) { return (int32_t)((uint32_t)v - 16u); }
/* pstate's equipment-id array at +0x2C (0x5799fc), indexed by the selection word (5..9 = equip.acc, 10 = equip.active) */
static inline int32_t *eq(void) { return (int32_t *)((uint8_t *)g_ps + 0x2c); }
static inline int32_t ps_288(void) { return *(const int32_t *)g_ps->unk_288; }   /* 0x579c58 */
/* a slot's column / row bytes (pos +0 / +1) */
static inline int32_t col_of(const void *s) { return ((const uint8_t *)s)[0]; }
static inline int32_t row_of(const void *s) { return ((const uint8_t *)s)[1]; }
/* colour or fade (16.0f, .rdata 0x52ce58) one channel */
static inline void tint1(rchannel *c, uint32_t color, uint8_t fade)
{
    if (fade) rs_channel_fade(c, color, 0, 16.0f);
    else rs_channel_colors(c, color, 0);
}

/* ---------------------------------------------------------------------------------------------------------------- */
/* the 9 / 8 overview (n 9: 0x414a90 family, grid 0x558c08; n 8: 0x4156d0 family, grid 0x558d50). Slot 0 the sword, 1 the
 * shield, 2 the armour, 3..7 the accessories, (9-grid) 8 equip.active; mark +2: the slot is shown; nav (flat dwords from
 * the slot): +0x8 / +0xC / +0x10 by rep_x −1 / 0 / 1, +0x14 / +0x18 / +0x1C by rep_y, +0x20 the selection word a pick
 * sets. */

static inline uint32_t g36_g2(int32_t n) { return MG_G1 + (uint32_t)n * MG_CHAN; }
static inline uint32_t g36_g3(int32_t n) { return MG_G1 + 2u * (uint32_t)n * MG_CHAN; }
static inline rm_slot36 *g36_grid(int32_t n) { return n == 9 ? g_rm_grid9 : g_rm_grid8; }
static inline int32_t *g36_t(int32_t n) { return (int32_t *)g36_grid(n); }   /* the table as flat dwords (9 a slot) */

static void g36_tint(void *p, int32_t n, uint8_t on, uint8_t fade)
{
    const uint32_t color = on ? WHITE : GREY;
    tint1(ch(p, MG_FRAME), color, fade);
    for (int32_t i = 0; i < n; i++) {
        tint1(slot(p, MG_G1, i), color, fade);
        tint1(slot(p, g36_g2(n), i), color, fade);
        tint1(slot(p, g36_g3(n), i), color, fade);
    }
}

/* the cursor rectangle's x / y: x + 40·col + 24, y + 58·row + 92 */
static inline int32_t g36_cx(void *p, const rm_slot36 *s) { return PX(p) + 40 * col_of(s) + 24; }
static inline int32_t g36_cy(void *p, const rm_slot36 *s) { return PY(p) + 58 * row_of(s) + 92; }

static void g36_reset(void *p, int32_t n, uint32_t frame_tex)
{
    rm_slot36 *g = g36_grid(n);
    const uint32_t g2 = g36_g2(n), g3 = g36_g3(n);
    g[0].item = g_ps->sword;                                       /* 0x579c48 */
    g[1].item = g_ps->shield;                                      /* 0x579c50 */
    g[2].item = g_ps->armor;                                       /* 0x579c4c */
    for (int32_t j = 0; j < 5; j++) {                              /* slots 3..7: the accessories; a column at or past
                                                                    * nacc hidden (the cursor there back to slot 0) */
        rm_slot36 *s = &g[3 + j];
        if (col_of(s) >= g_ps->nacc) {
            s->mark = 0;
            s->item = -1;
            if (ROW(p) == 3 + j) ROW(p) = 0;
        } else {
            s->mark = 1;
            s->item = g_ps->equip.acc[j];
        }
    }
    if (n == 9) {                                                  /* the 9-grid's slot 8: equip.active, by pstate +0x288 */
        if (col_of(&g[8]) >= ps_288()) {
            g[8].mark = 0;
            g[8].item = -1;
        } else {
            g[8].mark = 1;
            g[8].item = g_ps->equip.active;
        }
    }
    STATE(p) = 0;
    rs_channel_colors(ch(p, MG_FRAME), GREY, 0);
    for (int32_t i = 0; i < n; i++) {
        rs_channel_colors(slot(p, MG_G1, i), GREY, 0);
        rs_channel_colors(slot(p, g2, i), GREY, 0);
        rs_channel_colors(slot(p, g3, i), GREY, 0);
    }
    PX(p) = 96;
    PY(p) = 24;
    rchannel *f = ch(p, MG_FRAME);
    rs_channel_rect(f, 96.0f, 24.0f, 512.0f, 256.0f, 2, 0);
    rs_channel_mode(f, 0x24041);
    rs_channel_tex_id(f, frame_tex);
    rs_channel_uv(f, 0.0f, 0.0f, 1.0f, 1.0f);
    rchannel *c = ch(p, MG_CURSOR);
    const rm_slot36 *cs = &g[ROW(p)];
    rs_channel_rect(c, (float)g36_cx(p, cs), (float)g36_cy(p, cs), 40.0f, 40.0f, 2, 0);
    rs_channel_mode(c, 0x24041);
    rs_channel_tex_id(c, 10);
    rs_channel_uv(c, 0.0f, 0.5f, 0.15625f, 0.8125f);
    rs_channel_blink(c, 1, 8);
    for (int32_t i = 0; i < n; i++) {
        const rm_slot36 *s = &g[i];
        rchannel *a = slot(p, MG_G1, i), *b = slot(p, g2, i), *ic = slot(p, g3, i);
        rs_channel_rect(a, (float)(PX(p) + 40 * col_of(s) + 27), (float)(PY(p) + 58 * row_of(s) + 95), 34.0f, 34.0f, 2, 0);
        rs_channel_rect(b, (float)(PX(p) + 40 * col_of(s) + 27), (float)(PY(p) + 58 * row_of(s) + 95), 34.0f, 34.0f, 2, 0);
        rs_channel_rect(ic, (float)(PX(p) + 40 * col_of(s) + 28), (float)(PY(p) + 58 * row_of(s) + 96), 32.0f, 32.0f, 2, 0);
        rs_channel_mode(a, 0x24041);
        rs_channel_mode(b, 0x24041);
        rs_channel_mode(ic, 0x24041);
        rs_channel_tex_id(a, 10);
        rs_channel_tex_id(b, 10);
        if (s->item >= 0) rs_channel_tex(ic, g_mg.icons[s->item]);
        rs_channel_uv(a, 0.0f, 0.0f, 0.1328125f, 0.265625f);
        rs_channel_uv(b, 0.1328125f, 0.0f, 0.265625f, 0.265625f);
        rs_channel_uv(ic, 0.0f, 0.0f, 1.0f, 1.0f);
    }
}

static float *g36_cursor(const void *p, int32_t n, float *out)
{
    const rm_slot36 *s = &g36_grid(n)[ROW((void *)p)];
    out[0] = (float)g36_cx((void *)p, s);
    out[1] = (float)g36_cy((void *)p, s);
    out[2] = 40.0f;
    out[3] = 40.0f;
    return out;
}

static void g36_call_tint(void *p, int32_t n, uint8_t on, uint8_t fade)
{
    if (n == 9) rm_grid9_tint(p, on, fade);
    else rm_grid8_tint(p, on, fade);
}
static void g36_call_reset(void *p, int32_t n)
{
    if (n == 9) rm_grid9_reset(p);
    else rm_grid8_reset(p);
}

static void g36_update(void *p, ginput in, int32_t *sel, int32_t n)
{
    rm_slot36 *g = g36_grid(n);
    const int32_t *t = g36_t(n);
    const uint32_t g2 = g36_g2(n), g3 = g36_g3(n);
    if (*sel != 1) memset(&in, 0, sizeof in);
    uint8_t moving = rs_channel_step(ch(p, MG_FRAME)) != 0;
    if (rs_channel_step(ch(p, MG_CURSOR))) moving = 1;
    for (int32_t i = 0; i < n; i++) {
        if (rs_channel_step(slot(p, MG_G1, i))) moving = 1;
        if (rs_channel_step(slot(p, g2, i))) moving = 1;
        if (rs_channel_step(slot(p, g3, i))) moving = 1;
    }
    rchannel *c = ch(p, MG_CURSOR);
    switch (STATE(p)) {
    case 0:
        if (*sel != 1) return;
        break;                                                     /* → open (0x414b4f) */
    case 1: {
        if (in.pressed & 0x4000) {                                 /* back */
            *sel = 0;
            gs_play(1, 0x400);
            g36_call_reset(p, n);
            return;
        }
        const int32_t old = ROW(p);
        do ROW(p) = t[ROW(p) * 9 + in.rep_x + 3];                  /* +0xC + 4·rep_x, until a shown slot */
        while (!g[ROW(p)].mark);
        if (old == ROW(p)) {
            ROW(p) = t[ROW(p) * 9 + in.rep_y + 6];                 /* +0x18 + 4·rep_y */
            if (!g[ROW(p)].mark) {
                do ROW(p) = t[ROW(p) * 9 + 2];                     /* +0x8 until shown */
                while (!g[ROW(p)].mark);
            }
        }
        if (*g_mg.moved) {
            for (int32_t i = 0; i < n; i++)
                if (g[i].mark && rs_channel_hit(slot(p, MG_G1, i), sub16(in.cur_x), sub16(in.cur_y))) {
                    ROW(p) = i;
                    break;
                }
        }
        if (old != ROW(p)) {
            gs_play(3, 0x400);
            const rm_slot36 *s = &g[ROW(p)];
            rs_channel_rect(c, (float)g36_cx(p, s), (float)g36_cy(p, s), 40.0f, 40.0f, 2, 0);
        }
        if ((in.pressed & 0x2000) ||
            ((in.pressed & 0x10000) && rs_channel_hit(slot(p, MG_G1, ROW(p)), sub16(in.cur_x), sub16(in.cur_y)))) {
            STATE(p) = 2;
            gs_play(0, 0x400);
            g36_call_tint(p, n, 0, 1);
            rs_channel_uv(c, 0.15625f, 0.5f, 0.3125f, 0.8125f);
            rs_channel_blink(c, 0, 8);
            rs_channel_fade(c, WHITE, 0x808080, 32.0f);
            rs_channel_fade(slot(p, MG_G1, ROW(p)), WHITE, 0x808080, 32.0f);
            rs_channel_fade(slot(p, g2, ROW(p)), WHITE, 0x808080, 32.0f);
            rs_channel_fade(slot(p, g3, ROW(p)), WHITE, 0x808080, 32.0f);
            *sel = t[ROW(p) * 9 + 8];                              /* +0x20 */
        }
        return;
    }
    case 2:
        if (!moving) {
            STATE(p) = 3;
            rs_channel_fade(c, WHITE, 0, 24.0f);
            rs_channel_fade(slot(p, MG_G1, ROW(p)), WHITE, 0, 24.0f);
            rs_channel_fade(slot(p, g2, ROW(p)), WHITE, 0, 24.0f);
            rs_channel_fade(slot(p, g3, ROW(p)), WHITE, 0, 24.0f);
        }
        return;
    case 3: {                                                      /* an icon whose item changed fades out (→ 4) */
        if (g[0].item != g_ps->sword) {
            rs_channel_fade(slot(p, g3, 0), 0, 0, 128.0f);
            STATE(p) = 4;
        }
        if (g[1].item != g_ps->shield) {
            rs_channel_fade(slot(p, g3, 1), 0, 0, 128.0f);
            STATE(p) = 4;
        }
        if (g[2].item != g_ps->armor) {
            rs_channel_fade(slot(p, g3, 2), 0, 0, 128.0f);
            STATE(p) = 4;
        }
        for (int32_t j = 0; j < 5; j++)
            if (g[3 + j].item != g_ps->equip.acc[j]) {
                rs_channel_fade(slot(p, g3, 3 + j), 0, 0, 128.0f);
                STATE(p) = 4;
            }
        if (n == 9 && g[8].item != g_ps->equip.active) {           /* (the 9-grid only) */
            rs_channel_fade(slot(p, g3, 8), 0, 0, 128.0f);
            STATE(p) = 4;                                          /* (retail: straight to the clamp) */
        }
        if (STATE(p) != 4) {
            if (*sel == 1 && !moving) {
                g36_call_reset(p, n);
                break;                                             /* → open */
            }
            return;
        }
        if (g_ps->stats.hp > g_ps->stats.max_hp) g_ps->stats.hp = g_ps->stats.max_hp;   /* 0x579a6c / 0x579a68 */
        return;
    }
    case 4:
        if (!moving) {                                             /* the icons faded: the items taken over */
            STATE(p) = 3;
            g[0].item = g_ps->sword;
            g[1].item = g_ps->shield;
            g[2].item = g_ps->armor;
            for (int32_t j = 0; j < 5; j++) g[3 + j].item = g_ps->equip.acc[j];
            if (n == 9) g[8].item = g_ps->equip.active;
            STATE(p) = 3;
        }
        return;
    default:
        return;
    }
    /* open (0x414b4f): active, the channels lit */
    STATE(p) = 1;
    g36_call_tint(p, n, 1, 1);
}

/* FUN_00414a90 — the 9-slot overview's update (normal mode): selection 1 opens it; keys / mouse move the cursor, a pick
 * sets the selection word from the slot; afterwards the icons follow the equipment */
void rm_grid9_update(void *p, ginput in, int32_t *sel) { g36_update(p, in, sel, 9); }
/* FUN_004144b0 — the 9-grid's channels white (on) or grey, set or faded (16) */
void rm_grid9_tint(void *p, uint8_t on, uint8_t fade) { g36_tint(p, 9, on, fade); }
/* FUN_00414670 — the 9-grid's slots from the equipment and its channels laid out (frame texture 9) */
void rm_grid9_reset(void *p) { g36_reset(p, 9, 9); }
/* FUN_004150c0 — the 9-grid's cursor rectangle */
float *rm_grid9_cursor(const void *p, float *out) { return g36_cursor(p, 9, out); }
/* FUN_004156d0 — the 8-slot overview's update (Catastrophe: no equip.active slot) */
void rm_grid8_update(void *p, ginput in, int32_t *sel) { g36_update(p, in, sel, 8); }
/* FUN_00415120 — the 8-grid's channels white or grey */
void rm_grid8_tint(void *p, uint8_t on, uint8_t fade) { g36_tint(p, 8, on, fade); }
/* FUN_004152e0 — the 8-grid's slots from the equipment and its channels laid out (frame texture 0x1D) */
void rm_grid8_reset(void *p) { g36_reset(p, 8, 0x1d); }
/* FUN_00415cc0 — the 8-grid's cursor rectangle */
float *rm_grid8_cursor(const void *p, float *out) { return g36_cursor(p, 8, out); }

/* ---------------------------------------------------------------------------------------------------------------- */
/* the 15-slot picker (grid 0x558e70, rm_slot40: icon +4 the item id, item +8 the count held, mark +0xC worn; nav flat
 * dwords from the slot: +0x10 / +0x14 / +0x18 by rep_x, +0x1C / +0x20 / +0x24 by rep_y). Groups 0x168 / 0xB7C / 0x1590. */

static inline int32_t g15_cx(void *p, const rm_slot40 *s) { return PX(p) + 40 * col_of(s) + 10; }
static inline int32_t g15_cy(void *p, const rm_slot40 *s) { return PY(p) + 50 * row_of(s) + 18; }

/* FUN_00415d20 — the 15-grid's channels set white (on) or grey; an empty slot's icon dark */
void rm_grid15_tint(void *p, uint8_t on)
{
    const uint32_t color = on ? WHITE : GREY;
    rs_channel_colors(ch(p, MG_FRAME), color, 0);
    for (int32_t i = 0; i < 15; i++) {
        rs_channel_colors(slot(p, MG_G1, i), color, 0);
        rs_channel_colors(slot(p, MG_G15_2, i), color, 0);
        rs_channel_colors(slot(p, MG_G15_3, i), g_rm_grid15[i].item > 0 ? color : DARK, 0);
    }
}

/* FUN_00415da0 — the 15-grid grey (an empty icon dark), then the section of selection sel (2 slots 0..2, 3 3..8, 4 9..14;
 * else none) and the frame white (an empty icon 0xFF707070); set or faded (16) */
void rm_grid15_tint_sel(void *p, int32_t sel, uint8_t fade)
{
    rchannel *f = ch(p, MG_FRAME);
    tint1(f, GREY, fade);
    for (int32_t i = 0; i < 15; i++) {
        tint1(slot(p, MG_G1, i), GREY, fade);
        tint1(slot(p, MG_G15_2, i), GREY, fade);
        if (g_rm_grid15[i].item > 0) tint1(slot(p, MG_G15_3, i), GREY, fade);
        else rs_channel_colors(slot(p, MG_G15_3, i), DARK, 0);     /* (set even when fading) */
    }
    int32_t lo, hi;
    if (sel == 2) lo = 0, hi = 2;
    else if (sel == 3) lo = 3, hi = 8;
    else if (sel == 4) lo = 9, hi = 14;
    else return;
    tint1(f, WHITE, fade);
    for (int32_t i = lo; i <= hi; i++) {
        tint1(slot(p, MG_G1, i), WHITE, fade);
        tint1(slot(p, MG_G15_2, i), WHITE, fade);
        if (g_rm_grid15[i].item > 0) tint1(slot(p, MG_G15_3, i), WHITE, fade);
        else rs_channel_colors(slot(p, MG_G15_3, i), DIM, 0);
    }
}

/* FUN_00416130 — the 15-grid's slots from pstate (slot 0's item: 0 if any held, else 3 if held, else −1; each slot's
 * count and worn mark) and its channels laid out */
void rm_grid15_reset(void *p)
{
    rm_slot40 *g = g_rm_grid15;
    const int32_t *count = g_ps->count;
    g[0].icon = (uint32_t)-1;
    if (count[3] > 0) g[0].icon = 3;                               /* 0x579ad4 */
    if (count[0] > 0) g[0].icon = 0;                               /* 0x579ac8 */
    const int32_t sh = g_ps->shield, ar = g_ps->armor, sw = g_ps->sword;
    for (int32_t i = 0; i < 15; i++) {
        const int32_t id = (int32_t)g[i].icon;
        g[i].item = id == -1 ? -1 : count[id];
        g[i].mark = id != -1 && (id == sw || id == sh || id == ar);
    }
    STATE(p) = 0;
    rm_grid15_tint(p, 0);
    PX(p) = 340;
    PY(p) = 101;
    rchannel *f = ch(p, MG_FRAME);
    rs_channel_rect(f, 340.0f, 101.0f, 256.0f, 172.0f, 2, 0);
    rs_channel_mode(f, 0x24041);
    rs_channel_tex_id(f, 12);
    rs_channel_uv(f, 0.0f, 0.0f, 1.0f, 0.671875f);
    rchannel *c = ch(p, MG_CURSOR);
    rs_channel_mode(c, 0x24041);
    rs_channel_tex_id(c, 10);
    rs_channel_uv(c, 0.0f, 0.5f, 0.15625f, 0.8125f);
    rs_channel_blink(c, 1, 8);
    for (int32_t i = 0; i < 15; i++) {
        const rm_slot40 *s = &g[i];
        rchannel *a = slot(p, MG_G1, i), *b = slot(p, MG_G15_2, i), *ic = slot(p, MG_G15_3, i);
        rs_channel_rect(a, (float)(PX(p) + 40 * col_of(s) + 13), (float)(PY(p) + 50 * row_of(s) + 21), 34.0f, 34.0f, 2, 0);
        rs_channel_rect(b, (float)(PX(p) + 40 * col_of(s) + 13), (float)(PY(p) + 50 * row_of(s) + 21), 34.0f, 34.0f, 2, 0);
        rs_channel_rect(ic, (float)(PX(p) + 40 * col_of(s) + 14), (float)(PY(p) + 50 * row_of(s) + 22), 32.0f, 32.0f, 2, 0);
        rs_channel_mode(a, 0x24041);
        rs_channel_mode(b, 0x24041);
        rs_channel_mode(ic, 0x24041);
        rs_channel_tex_id(a, 10);
        rs_channel_tex_id(b, 10);
        rs_channel_tex(ic, *(g_mg.icons + (int32_t)s->icon));      /* unchecked: slot 0's −1 reads 0x57893c */
        rs_channel_uv(a, 0.0f, 0.0f, 0.1328125f, 0.265625f);
        rs_channel_uv(b, 0.1328125f, 0.0f, 0.265625f, 0.265625f);
        rs_channel_uv(ic, 0.0f, 0.0f, 1.0f, 1.0f);
    }
}

/* FUN_004169f0 — the 15-grid's cursor rectangle */
float *rm_grid15_cursor(const void *p, float *out)
{
    const rm_slot40 *s = &g_rm_grid15[ROW((void *)p)];
    out[0] = (float)g15_cx((void *)p, s);
    out[1] = (float)g15_cy((void *)p, s);
    out[2] = 40.0f;
    out[3] = 40.0f;
    return out;
}

/* FUN_00416480 — the 15-slot picker's update: selection 2 / 3 / 4 opens it on the worn sword / shield / armour; a pick of
 * a held item wears it (sword 0x579c48, shield 0x579c50, armour 0x579c4c), an empty slot buzzes (sound 2); back or the
 * settle returns the selection to 1 */
void rm_grid15_update(void *p, ginput in, int32_t *sel)
{
    rm_slot40 *g = g_rm_grid15;
    const int32_t *t = (const int32_t *)g;                         /* flat dwords, 10 a slot */
    if (*sel != 2 && *sel != 3 && *sel != 4) memset(&in, 0, sizeof in);
    uint8_t moving = rs_channel_step(ch(p, MG_FRAME)) != 0;
    rchannel *c = ch(p, MG_CURSOR);
    if (rs_channel_step(c)) moving = 1;
    int32_t i;
    for (i = 15; i != 0; i--) {                                    /* (retail's counter: read below, 0 here) */
        const int32_t k = 15 - i;
        if (rs_channel_step(slot(p, MG_G1, k))) moving = 1;
        if (rs_channel_step(slot(p, MG_G15_2, k))) moving = 1;
        if (rs_channel_step(slot(p, MG_G15_3, k))) moving = 1;
    }
    switch (STATE(p)) {
    case 0: {
        const int32_t s = *sel;
        if (s != 2 && s != 3 && s != 4) return;
        if (s == 2) ROW(p) = g_ps->sword == -1 ? 0 : g_ps->sword % 3;   /* idiv */
        else if (s == 3) ROW(p) = g_ps->shield == -1 ? 3 : g_ps->shield - 1;
        else ROW(p) = g_ps->armor == -1 ? 9 : g_ps->armor - 1;
        STATE(p) = 1;
        rm_grid15_tint_sel(p, *sel, 1);
        const rm_slot40 *cs = &g[ROW(p)];
        rs_channel_rect(c, (float)g15_cx(p, cs), (float)g15_cy(p, cs), 40.0f, 40.0f, 2, 0);
        return;
    }
    case 1: {
        if (in.pressed & 0x4000) {                                 /* back */
            gs_play(1, 0x400);
            rm_grid15_reset(p);
            break;                                                 /* → leave (0x4169b0, after the reset) */
        }
        const int32_t old = ROW(p);
        ROW(p) = t[old * 10 + in.rep_x + 5];                       /* +0x14 + 4·rep_x */
        ROW(p) = t[ROW(p) * 10 + in.rep_y + 8];                    /* +0x20 + 4·rep_y */
        if (*g_mg.moved) {
            int32_t lo = 3, hi = i;                                /* hi: the channel loop's spent counter (0) */
            switch (*sel) {
            case 2: lo = 0; hi = 2; break;
            case 3: hi = 8; break;
            case 4: lo = 9; hi = 14; break;
            default:                                               /* retail: the selection pointer itself as the start
                                                                    * (uninitialised), the counter 0 the end: no loop for a
                                                                    * stack address below 2 GB */
                lo = (int32_t)(uint32_t)(uintptr_t)sel;
                break;
            }
            for (int32_t k = lo; k <= hi; k++)
                if (g[k].item >= 0 && rs_channel_hit(slot(p, MG_G1, k), sub16(in.cur_x), sub16(in.cur_y))) {
                    ROW(p) = k;
                    break;
                }
        }
        if (old != ROW(p)) {
            gs_play(3, 0x400);
            const rm_slot40 *cs = &g[ROW(p)];
            rs_channel_rect(c, (float)g15_cx(p, cs), (float)g15_cy(p, cs), 40.0f, 40.0f, 2, 0);
        }
        if ((in.pressed & 0x2000) ||
            ((in.pressed & 0x10000) && rs_channel_hit(slot(p, MG_G1, ROW(p)), sub16(in.cur_x), sub16(in.cur_y)))) {
            const int32_t r = ROW(p);
            if (g[r].item > 0) {
                STATE(p) = 2;
                gs_play(g[r].mark ? 0 : 15, 0x400);
                rs_channel_uv(c, 0.15625f, 0.5f, 0.3125f, 0.8125f);
                rs_channel_blink(c, 0, 8);
                rs_channel_fade(c, WHITE, 0x808080, 32.0f);
                rs_channel_fade(slot(p, MG_G1, ROW(p)), WHITE, 0x808080, 32.0f);
                rs_channel_fade(slot(p, MG_G15_3, ROW(p)), WHITE, 0x808080, 32.0f);
                switch (*sel) {
                case 2: g_ps->sword = (int32_t)g[ROW(p)].icon; break;
                case 3: g_ps->shield = (int32_t)g[ROW(p)].icon; break;
                case 4: g_ps->armor = (int32_t)g[ROW(p)].icon; break;
                default: break;
                }
            } else gs_play(2, 0x400);
        }
        return;
    }
    case 2:
        if (!moving) {
            STATE(p) = 3;
            rs_channel_fade(c, WHITE, 0, 24.0f);
            rs_channel_fade(slot(p, MG_G1, ROW(p)), WHITE, 0, 24.0f);
            rs_channel_fade(slot(p, MG_G15_3, ROW(p)), WHITE, 0, 24.0f);
        }
        return;
    case 3:
        rm_grid15_reset(p);
        break;
    default:
        return;
    }
    /* leave (0x41699b / 0x4169b0): the open section's tint dropped, the selection back to 1, the overview lit */
    rm_grid15_tint_sel(p, *sel, 0);
    *sel = 1;
    rm_grid15_tint_sel(p, 1, 1);
}

/* ---------------------------------------------------------------------------------------------------------------- */
/* the 20-slot accessory picker (grid 0x558738, rm_slot40: icon +4 the item id, item +8 the count held, mark +0xC worn in
 * some accessory slot; nav as the 15-grid). Groups 0x168 / 0xED8 / 0x1C48. */

static inline int32_t g20_cx(void *p, const rm_slot40 *s) { return 42 * col_of(s) + PX(p) + 24; }
static inline int32_t g20_cy(void *p, const rm_slot40 *s) { return 38 * row_of(s) + PY(p) + 12; }

/* FUN_00412b90 — the 20-grid's channels white (on) or grey, set or faded (16); an empty slot's icon dark (set) */
void rm_grid20_tint(void *p, uint8_t on, uint8_t fade)
{
    const uint32_t color = on ? WHITE : GREY;
    tint1(ch(p, MG_FRAME), color, fade);
    for (int32_t i = 0; i < 20; i++) {
        tint1(slot(p, MG_G1, i), color, fade);
        tint1(slot(p, MG_G20_2, i), color, fade);
        if (g_rm_grid20[i].item > 0) tint1(slot(p, MG_G20_3, i), color, fade);
        else rs_channel_colors(slot(p, MG_G20_3, i), DARK, 0);
    }
}

/* FUN_00412d80 — the 20-grid's slots from pstate (count, worn in an accessory slot) and its channels laid out */
void rm_grid20_reset(void *p)
{
    rm_slot40 *g = g_rm_grid20;
    const int32_t nacc = g_ps->nacc;
    for (int32_t i = 0; i < 20; i++) {
        const int32_t id = (int32_t)g[i].icon;
        g[i].item = g_ps->count[id];                               /* unchecked id */
        if (nacc > 0) {                                            /* (nacc ≤ 0: the mark kept as it was) */
            for (int32_t j = 0; ; ) {
                if (id == g_ps->equip.acc[j]) {
                    g[i].mark = 1;
                    break;
                }
                j++;
                g[i].mark = 0;
                if (j >= nacc) break;
            }
        }
    }
    STATE(p) = 0;
    rs_channel_colors(ch(p, MG_FRAME), GREY, 0);
    for (int32_t i = 0; i < 20; i++) {
        rs_channel_colors(slot(p, MG_G1, i), GREY, 0);
        rs_channel_colors(slot(p, MG_G20_2, i), GREY, 0);
        rs_channel_colors(slot(p, MG_G20_3, i), g[i].item > 0 ? GREY : DARK, 0);
    }
    PX(p) = 340;
    PY(p) = 101;
    rchannel *f = ch(p, MG_FRAME);
    rs_channel_rect(f, 340.0f, 101.0f, 256.0f, 172.0f, 2, 0);
    rs_channel_mode(f, 0x24041);
    rs_channel_tex_id(f, 13);
    rs_channel_uv(f, 0.0f, 0.0f, 1.0f, 0.671875f);
    rchannel *c = ch(p, MG_CURSOR);
    rs_channel_mode(c, 0x24041);
    rs_channel_tex_id(c, 10);
    rs_channel_uv(c, 0.0f, 0.5f, 0.15625f, 0.8125f);
    rs_channel_blink(c, 1, 8);
    for (int32_t i = 0; i < 20; i++) {
        const rm_slot40 *s = &g[i];
        rchannel *a = slot(p, MG_G1, i), *b = slot(p, MG_G20_2, i), *ic = slot(p, MG_G20_3, i);
        rs_channel_rect(a, (float)(42 * col_of(s) + PX(p) + 27), (float)(38 * row_of(s) + PY(p) + 15), 34.0f, 34.0f, 2, 0);
        rs_channel_rect(b, (float)(42 * col_of(s) + PX(p) + 27), (float)(38 * row_of(s) + PY(p) + 15), 34.0f, 34.0f, 2, 0);
        rs_channel_rect(ic, (float)(42 * col_of(s) + PX(p) + 28), (float)(38 * row_of(s) + PY(p) + 16), 32.0f, 32.0f, 2, 0);
        rs_channel_mode(a, 0x24041);
        rs_channel_mode(b, 0x24041);
        rs_channel_mode(ic, 0x24041);
        rs_channel_tex_id(a, 10);
        rs_channel_tex_id(b, 10);
        rs_channel_tex(ic, *(g_mg.icons + (int32_t)s->icon));      /* unchecked */
        rs_channel_uv(a, 0.0f, 0.0f, 0.1328125f, 0.265625f);
        rs_channel_uv(b, 0.1328125f, 0.0f, 0.265625f, 0.265625f);
        rs_channel_uv(ic, 0.0f, 0.0f, 1.0f, 1.0f);
        rs_channel_flash(b, 0, 8);
    }
}

/* FUN_00413760 — the 20-grid's cursor rectangle */
float *rm_grid20_cursor(const void *p, float *out)
{
    const rm_slot40 *s = &g_rm_grid20[ROW((void *)p)];
    out[0] = (float)g20_cx((void *)p, s);
    out[1] = (float)g20_cy((void *)p, s);
    out[2] = 40.0f;
    out[3] = 40.0f;
    return out;
}

/* the 20-grid's leave (0x4132e9.. / 0x4136bd..): re-laid out, the selection back to 1, everything set white (an empty
 * icon dark), then grey faded */
static void g20_leave(void *p, int32_t *sel)
{
    rm_grid20_reset(p);
    *sel = 1;
    rs_channel_colors(ch(p, MG_FRAME), WHITE, 0);
    for (int32_t i = 0; i < 20; i++) {
        rs_channel_colors(slot(p, MG_G1, i), WHITE, 0);
        rs_channel_colors(slot(p, MG_G20_2, i), WHITE, 0);
        rs_channel_colors(slot(p, MG_G20_3, i), g_rm_grid20[i].item > 0 ? WHITE : DARK, 0);
    }
    rm_grid20_tint(p, 0, 1);
}

/* FUN_00413110 — the 20-slot accessory picker's update: selection 5..9 (an accessory slot) opens it on that slot's item
 * (else the first held, unworn one); a pick of an empty slot (count < 0) or of the slot's own item clears the slot, of
 * another held item wears it there (swapping it out of another accessory slot that wore it; sound 15 if none did); a
 * zero count buzzes (sound 2) */
void rm_grid20_update(void *p, ginput in, int32_t *sel)
{
    rm_slot40 *g = g_rm_grid20;
    const int32_t *t = (const int32_t *)g;
    int32_t *e = eq();
    if (*sel < 5 || *sel > 9) memset(&in, 0, sizeof in);
    uint8_t moving = rs_channel_step(ch(p, MG_FRAME)) != 0;
    rchannel *c = ch(p, MG_CURSOR);
    if (rs_channel_step(c)) moving = 1;
    for (int32_t i = 0; i < 20; i++) {
        if (rs_channel_step(slot(p, MG_G1, i))) moving = 1;
        if (rs_channel_step(slot(p, MG_G20_2, i))) moving = 1;
        if (rs_channel_step(slot(p, MG_G20_3, i))) moving = 1;
    }
    switch (STATE(p)) {
    case 0: {
        const int32_t s = *sel;
        if (s < 5 || s > 9) return;
        const int32_t id = e[s];
        int32_t i = 0;
        if (id == -1) {                                            /* the first held (count > 0), unworn slot, else 0 */
            for (; i < 20; i++)
                if (g[i].item > 0 && !g[i].mark) break;
            ROW(p) = i < 20 ? i : 0;
        } else {                                                   /* the slot of the worn item (else the row kept) */
            for (; i < 20; i++)
                if ((int32_t)g[i].icon == id) {
                    ROW(p) = i;
                    break;
                }
            rs_channel_flash(slot(p, MG_G20_2, ROW(p)), 1, 8);
        }
        STATE(p) = 1;
        rm_grid20_tint(p, 1, 1);
        const rm_slot40 *cs = &g[ROW(p)];
        rs_channel_rect(c, (float)g20_cx(p, cs), (float)g20_cy(p, cs), 40.0f, 40.0f, 2, 0);
        return;
    }
    case 1: {
        if (in.pressed & 0x4000) {
            gs_play(1, 0x400);
            g20_leave(p, sel);
            return;
        }
        const int32_t old = ROW(p);
        ROW(p) = t[old * 10 + in.rep_x + 5];                       /* +0x14 + 4·rep_x */
        ROW(p) = t[ROW(p) * 10 + in.rep_y + 8];                    /* +0x20 + 4·rep_y */
        if (*g_mg.moved) {
            for (int32_t i = 0; i < 20; i++)
                if (rs_channel_hit(slot(p, MG_G1, i), sub16(in.cur_x), sub16(in.cur_y))) {
                    ROW(p) = i;
                    break;
                }
        }
        if (old != ROW(p)) {
            gs_play(3, 0x400);
            const rm_slot40 *cs = &g[ROW(p)];
            rs_channel_rect(c, (float)g20_cx(p, cs), (float)g20_cy(p, cs), 40.0f, 40.0f, 2, 0);
        }
        if (!((in.pressed & 0x2000) ||
              ((in.pressed & 0x10000) && rs_channel_hit(slot(p, MG_G1, ROW(p)), sub16(in.cur_x), sub16(in.cur_y)))))
            return;
        const int32_t n = g[ROW(p)].item;
        if (n == 0) {
            gs_play(2, 0x400);
            return;
        }
        if (n < 0) {
            STATE(p) = 2;
            gs_play(0, 0x400);
            e[*sel] = -1;
        } else {
            const int32_t id = (int32_t)g[ROW(p)].icon;
            const int same = id == e[*sel];
            STATE(p) = 2;
            if (same) {
                gs_play(0, 0x400);
                e[*sel] = -1;
            } else {
                const int32_t nacc = g_ps->nacc;
                int32_t j = 0;
                if (nacc > 0)
                    for (; j < nacc; j++)
                        if ((int32_t)g[ROW(p)].icon == e[5 + j]) break;   /* 0x579a10[j] */
                if (nacc > 0 && j < nacc) {
                    gs_play(0, 0x400);
                    e[5 + j] = e[*sel];                            /* the other slot gets this slot's item */
                } else gs_play(15, 0x400);
                e[*sel] = (int32_t)g[ROW(p)].icon;
            }
        }
        rs_channel_uv(c, 0.15625f, 0.5f, 0.3125f, 0.8125f);
        rs_channel_blink(c, 0, 8);
        rs_channel_fade(c, WHITE, 0x808080, 32.0f);
        rs_channel_fade(slot(p, MG_G1, ROW(p)), WHITE, 0x808080, 32.0f);
        rs_channel_fade(slot(p, MG_G20_3, ROW(p)), WHITE, 0x808080, 32.0f);
        return;
    }
    case 2:
        if (!moving) {
            STATE(p) = 3;
            rs_channel_fade(c, WHITE, 0, 24.0f);
            rs_channel_fade(slot(p, MG_G1, ROW(p)), WHITE, 0, 24.0f);
            rs_channel_fade(slot(p, MG_G20_3, ROW(p)), WHITE, 0, 24.0f);
        }
        return;
    case 3:
        g20_leave(p, sel);
        return;
    default:
        return;
    }
}

/* ---------------------------------------------------------------------------------------------------------------- */
/* the 12-slot counted picker (grid 0x558a58, rm_cslot: id +4, n +8 the count (−1 an empty slot); nav flat dwords from the
 * slot: +0xC / +0x10 / +0x14 by rep_x, +0x18 / +0x1C / +0x20 by rep_y). Groups 0x168 / 0x978, the tag channel 0x1188. */

static inline int32_t c12_cx(void *p, const rm_cslot *s) { return 42 * col_of(s) + PX(p) + 66; }
static inline int32_t c12_cy(void *p, const rm_cslot *s) { return 38 * row_of(s) + PY(p) + 12; }

/* FUN_004137c0 — the 12-grid's channels (and its tag) white (on) or grey, set or faded (16); an empty icon dark (set) */
void rm_cgrid12_tint(void *p, uint8_t on, uint8_t fade)
{
    const uint32_t color = on ? WHITE : GREY;
    tint1(ch(p, MG_FRAME), color, fade);
    tint1(ch(p, MG_C12_TAG), color, fade);
    for (int32_t i = 0; i < 12; i++) {
        tint1(slot(p, MG_G1, i), color, fade);
        if (g_rm_cgrid12[i].n > 0) tint1(slot(p, MG_C12_2, i), color, fade);
        else rs_channel_colors(slot(p, MG_C12_2, i), DARK, 0);
    }
}

/* the 12-grid's channels set to color (an empty icon dark) */
static void c12_colors(void *p, uint32_t color)
{
    rs_channel_colors(ch(p, MG_FRAME), color, 0);
    rs_channel_colors(ch(p, MG_C12_TAG), color, 0);
    for (int32_t i = 0; i < 12; i++) {
        rs_channel_colors(slot(p, MG_G1, i), color, 0);
        rs_channel_colors(slot(p, MG_C12_2, i), g_rm_cgrid12[i].n > 0 ? color : DARK, 0);
    }
}

/* FUN_00413930 — the 12-grid's counts from pstate and its channels laid out */
void rm_cgrid12_reset(void *p)
{
    rm_cslot *g = g_rm_cgrid12;
    for (int32_t i = 0; i < 12; i++) g[i].n = g_ps->count[g[i].id];
    STATE(p) = 0;
    c12_colors(p, GREY);
    PX(p) = 340;
    PY(p) = 101;
    rchannel *f = ch(p, MG_FRAME);
    rs_channel_rect(f, 340.0f, 101.0f, 256.0f, 172.0f, 2, 0);
    rs_channel_mode(f, 0x24041);
    rs_channel_tex_id(f, 14);
    rs_channel_uv(f, 0.0f, 0.0f, 1.0f, 0.671875f);
    rchannel *c = ch(p, MG_CURSOR);
    const rm_cslot *cs = &g[ROW(p)];
    rs_channel_rect(c, (float)c12_cx(p, cs), (float)c12_cy(p, cs), 40.0f, 40.0f, 2, 0);
    rs_channel_mode(c, 0x24041);
    rs_channel_tex_id(c, 10);
    rs_channel_uv(c, 0.0f, 0.5f, 0.15625f, 0.8125f);
    rs_channel_blink(c, 1, 8);
    for (int32_t i = 0; i < 12; i++) {
        const rm_cslot *s = &g[i];
        rchannel *a = slot(p, MG_G1, i), *ic = slot(p, MG_C12_2, i);
        rs_channel_rect(a, (float)(42 * col_of(s) + PX(p) + 69), (float)(38 * row_of(s) + PY(p) + 15), 34.0f, 34.0f, 2, 0);
        rs_channel_rect(ic, (float)(42 * col_of(s) + PX(p) + 70), (float)(38 * row_of(s) + PY(p) + 16), 32.0f, 32.0f, 2, 0);
        rs_channel_mode(a, 0x24041);
        rs_channel_mode(ic, 0x24041);
        rs_channel_tex_id(a, 10);
        rs_channel_tex(ic, *(g_mg.icons + s->id));                 /* unchecked */
        rs_channel_uv(a, 0.0f, 0.0f, 0.1328125f, 0.265625f);
        rs_channel_uv(ic, 0.0f, 0.0f, 1.0f, 1.0f);
    }
    rchannel *tag = ch(p, MG_C12_TAG);
    rs_channel_mode(tag, 0x24041);
    rs_channel_tex_id(tag, 10);
    rs_channel_uv(tag, 0.1328125f, 0.0f, 0.265625f, 0.265625f);
}

/* FUN_00414450 — the 12-grid's cursor rectangle */
float *rm_cgrid12_cursor(const void *p, float *out)
{
    const rm_cslot *s = &g_rm_cgrid12[ROW((void *)p)];
    out[0] = (float)c12_cx((void *)p, s);
    out[1] = (float)c12_cy((void *)p, s);
    out[2] = 40.0f;
    out[3] = 40.0f;
    return out;
}

/* FUN_00413c90 — the 12-slot counted picker's update: idle, it follows the counts (a changed count re-tints the grid);
 * selection 10..14 opens it on that slot's item; a pick sets the slot (eq[sel]) to the item, or clears it (an empty slot,
 * or the item already there) */
void rm_cgrid12_update(void *p, ginput in, int32_t *sel)
{
    rm_cslot *g = g_rm_cgrid12;
    const int32_t *t = (const int32_t *)g;                         /* flat dwords, 9 a slot */
    int32_t *e = eq();
    if (*sel < 10 || *sel > 14) memset(&in, 0, sizeof in);
    uint8_t moving = rs_channel_step(ch(p, MG_FRAME)) != 0;
    rchannel *c = ch(p, MG_CURSOR), *tag = ch(p, MG_C12_TAG);
    if (rs_channel_step(c)) moving = 1;
    if (rs_channel_step(tag)) moving = 1;
    for (int32_t i = 0; i < 12; i++) {
        if (rs_channel_step(slot(p, MG_G1, i))) moving = 1;
        if (rs_channel_step(slot(p, MG_C12_2, i))) moving = 1;
    }
    switch (STATE(p)) {
    case 0: {
        for (int32_t i = 0; i < 12; i++) {
            const int32_t v = g_ps->count[g[i].id];
            if (g[i].n != v) {
                g[i].n = v;
                rs_channel_colors(ch(p, MG_FRAME), GREY, 0);
                rs_channel_colors(tag, GREY, 0);
                for (int32_t k = 0; k < 12; k++) {
                    rs_channel_colors(slot(p, MG_G1, k), GREY, 0);
                    rs_channel_colors(slot(p, MG_C12_2, k), g[k].n > 0 ? GREY : DARK, 0);
                }
            }
        }
        const int32_t s = *sel;
        if (s < 10 || s > 14) return;
        const int32_t id = e[s];
        if (id != -1)
            for (int32_t i = 0; i < 12; i++)
                if (g[i].id == id && g[i].n >= 0) {
                    ROW(p) = i;
                    break;
                }
        STATE(p) = 1;
        rm_cgrid12_tint(p, 1, 1);
        const rm_cslot *cs = &g[ROW(p)];
        rs_channel_rect(c, (float)c12_cx(p, cs), (float)c12_cy(p, cs), 40.0f, 40.0f, 2, 0);
        rs_channel_flash(tag, 1, 8);
        return;
    }
    case 1: {
        if (in.pressed & 0x4000) {
            gs_play(1, 0x400);
            rm_cgrid12_reset(p);
            *sel = 1;
            rs_channel_flash(tag, 0, 8);
            c12_colors(p, WHITE);
            rm_cgrid12_tint(p, 0, 1);
            return;
        }
        const int32_t old = ROW(p);
        ROW(p) = t[old * 9 + in.rep_x + 4];                        /* +0x10 + 4·rep_x */
        ROW(p) = t[ROW(p) * 9 + in.rep_y + 7];                     /* +0x1C + 4·rep_y */
        if (*g_mg.moved) {
            for (int32_t i = 0; i < 12; i++)
                if (rs_channel_hit(slot(p, MG_G1, i), sub16(in.cur_x), sub16(in.cur_y))) {
                    ROW(p) = i;
                    break;
                }
        }
        if (old != ROW(p)) {
            gs_play(3, 0x400);
            const rm_cslot *cs = &g[ROW(p)];
            rs_channel_rect(c, (float)c12_cx(p, cs), (float)c12_cy(p, cs), 40.0f, 40.0f, 2, 0);
        }
        if (!((in.pressed & 0x2000) ||
              ((in.pressed & 0x10000) && rs_channel_hit(slot(p, MG_G1, ROW(p)), sub16(in.cur_x), sub16(in.cur_y)))))
            return;
        const int empty = g[ROW(p)].n == -1;
        STATE(p) = 2;
        gs_play(0, 0x400);
        if (empty) e[*sel] = -1;
        else {
            const int32_t id = g[ROW(p)].id;
            if (e[*sel] == id) e[*sel] = -1;
            else e[*sel] = id;
        }
        rs_channel_uv(c, 0.15625f, 0.5f, 0.3125f, 0.8125f);
        rs_channel_blink(c, 0, 8);
        rs_channel_fade(c, WHITE, 0x808080, 32.0f);
        rs_channel_fade(slot(p, MG_G1, ROW(p)), WHITE, 0x808080, 32.0f);
        rs_channel_fade(slot(p, MG_C12_2, ROW(p)), WHITE, 0x808080, 32.0f);
        rs_channel_flash(tag, 0, 8);
        return;
    }
    case 2:
        if (!moving) {
            STATE(p) = 3;
            rs_channel_fade(c, WHITE, 0, 24.0f);
            rs_channel_fade(slot(p, MG_G1, ROW(p)), WHITE, 0, 24.0f);
            rs_channel_fade(slot(p, MG_C12_2, ROW(p)), WHITE, 0, 24.0f);
        }
        return;
    case 3:                                                        /* (no tag flash-off here, unlike back) */
        rm_cgrid12_reset(p);
        *sel = 1;
        c12_colors(p, WHITE);
        rm_cgrid12_tint(p, 0, 1);
        return;
    default:
        return;
    }
}
