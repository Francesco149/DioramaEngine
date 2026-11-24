/* gshopu.c — the shop window's remaining panels and the sword-upgrade window. See
 * gshopu.h. x87: every float argument is retail's dword store of the expression (wf32); sums and products are long double
 * (retail's st at the thread's precision). Constants: .rdata dword floats unless noted `qword` (then the literal is a
 * double: 0.5, 40.0, 64.0, 248.0, 240.0, 56.0, 7.0, 28.0, 8.0, 16.0, 0.125, 0.00390625). */
#include "gshopu.h"
#include <math.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gactmove.h"
#include "gobj.h"
#include "gsound.h"
#include "gwnddialognew.h"
#include "pstats.h"
#include "rdevice.h"
#include "rshop.h"
#include "rterror.h"

static inline float wf32(long double x) { volatile float v = (float)x; return v; }
static inline rchannel *CH(void *o, uint32_t off) { return (rchannel *)((uint8_t *)o + off); }
static inline const rchannel *CCH(const void *o, uint32_t off) { return (const rchannel *)((const uint8_t *)o + off); }
static inline int32_t *I32(void *o, uint32_t off) { return (int32_t *)((uint8_t *)o + off); }
static inline rchannel *ROW(void *o, uint32_t base, int32_t i) { return CH(o, base + 0xac * (uint32_t)i); }
/* pequip.sword[k]'s float at +4 (pstats.h keeps it in unk_4) */
static inline float *sword_f4(int32_t k) { return (float *)(void *)g_ps->equip.sword[k].unk_4; }
/* GoWndShop2's first live object (0x55a010 → the pool's live array) */
static inline void *shop_wnd(void) { return g_gobj.pool[GP_WNDSHOP2].live[0]; }

#define GREY 0xff707070u
#define DARK 0xff303030u

/* ------------------------------------------------------------------------------------------------------------------------
 * the port's own build: placeholders (rhost binds retail's) */
static int32_t s_moved, s_mouse;
static uint8_t s_cursor[0x60];
static IDirect3DBaseTexture9 *s_icons[0x60];
static su_slot s_slots4[4];
static su_sword s_swords[3];
static const int32_t s_cost[12], s_cost_top[3];
static const int32_t s_up_rows[2][2] = { { 262, 40 }, { 262, 68 } };
static const char *const s_sheets[3][4] = { { "", "", "", "" }, { "", "", "", "" }, { "", "", "", "" } };
static const su_sprite_def s_sprites[RS_NSPRITE_TEX], s_sprites3[14];
static const uint8_t s_vt[3][4];
su_refs g_su = { &s_moved, &s_mouse, s_cursor, s_icons, s_slots4, s_swords, s_cost, s_cost_top, s_up_rows, s_up_rows,
                 s_sheets, s_sprites, s_sprites3, s_vt[0], s_vt[1], s_vt[2] };
/* PORT-DEBT(shop3-calls, stub, 0x4de640): the texture cache's load 0x4de640 / release 0x4dc450, the texture creation 0x401230,
 * the Image blits 0x4c2520 / 0x4c4660 and destructor 0x4c2270, the text object's buffers 0x4df590 and the cursor warp 0x434c00
 * are not ported — the port's own build loads nothing (and so the loaders' callers throw: reviewer, wire them or keep the
 * gates) */
static void no_warp(void *c, int32_t x, int32_t y, int32_t a, int32_t b) { (void)c; (void)x; (void)y; (void)a; (void)b; }
static int32_t no_blit32(rimage *d, const rimage *s, int32_t x, int32_t y, const int32_t *c, const int32_t *r)
{ (void)d; (void)s; (void)x; (void)y; (void)c; (void)r; return 0; }
static void *no_blit16(rimage *d, const rimage *s, int32_t x, int32_t y, const int32_t *c, const int32_t *r)
{ (void)s; (void)x; (void)y; (void)c; (void)r; return d; }
static void no_free_img(rimage *m) { (void)m; }
static void no_free(void *h, int32_t list) { (void)h; (void)list; }
static HRESULT no_create(int32_t w, int32_t h, int32_t l, int32_t u, int32_t f, int32_t p, IDirect3DTexture9 **out)
{ (void)w; (void)h; (void)l; (void)u; (void)f; (void)p; *out = NULL; return E_FAIL; }
static IDirect3DTexture9 *no_load_t(const char *path, int32_t f, int32_t a, int32_t b, void *i, int32_t c)
{ (void)path; (void)f; (void)a; (void)b; (void)i; (void)c; return NULL; }
static IDirect3DBaseTexture9 *no_load(const char *path, int32_t f, int32_t a, int32_t b, void *i, int32_t c)
{ (void)path; (void)f; (void)a; (void)b; (void)i; (void)c; return NULL; }
static int32_t no_text_init(rtext *t, HFONT font, uint32_t w, uint32_t h, uint8_t hires)
{ (void)t; (void)font; (void)w; (void)h; (void)hires; return 0; }
su_calls g_su_calls = { no_warp, no_blit32, no_free_img, no_blit16, no_free_img, no_free_img, no_free, no_free, no_create,
                        no_load_t, no_text_init, no_load, no_load, no_load, no_load, no_load };

/* ============================== the Catastrophe 4-slot grid (0x5b7058) ============================== */

/* the cells' colours: each held one GREY (faded at `speed` when fade), an empty one DARK at once; `c` the colour of the held */
static void g4_cells(void *p, uint32_t c, int fade)
{
    const su_slot *s = g_su.slots4;
    for (int32_t k = 0; k < 4; k++) {
        if (s[k].count > 0) {
            if (fade) rs_channel_fade(ROW(p, SU_G4_CELL, k), c, 0, 16.0f);
            else rs_channel_colors(ROW(p, SU_G4_CELL, k), c, 0);
        } else rs_channel_colors(ROW(p, SU_G4_CELL, k), DARK, 0);
    }
}
/* the cursor (+0xB4) centred 40 × 40 on cell `sel`: y = c.y − (40 − c.h) · 0.5, x = c.x − 0.5 · (40 − c.w) (qword 40.0, 0.5;
 * y computed and stored first) */
static void g4_cursor_on(void *p, int32_t sel)
{
    const rchannel *c = ROW(p, SU_G4_CELL, sel);
    const float y = wf32((long double)c->y - (40.0L - c->h) * 0.5L);
    const float x = wf32((long double)c->x - 0.5L * (40.0L - c->w));
    rs_channel_rect(CH(p, SU_G4_CURSOR), x, y, 40.0f, 40.0f, 2, 0);
}

/* FUN_004232e0 (thiscall, ret 4): the cursor channel's (+0xB4) rectangle x, y, w, h into out; EAX out */
float *sh_cgrid4_rect(const void *p, float *out)
{
    memcpy(out, CCH(p, SU_G4_CURSOR), 16);
    return out;
}

/* FUN_00423360 (thiscall): the grid set up — every slot's count from pstate.count[item]; state 0; the frame GREY, each cell
 * GREY when held else DARK; the frame (32, 96) 160 × 192, render mode 0x24041, texture 10, u 0..0.625 v 0..0.75; the cursor
 * mode 0x24041, texture 10, (0, 0.84375)..(0.15625, 1), blinking at rate 8; each cell at (40 col + 56, 40 row + 124) 32 × 32,
 * mode 0x24041, its item's icon, the whole texture */
void sh_cgrid4_reset(void *p)
{
    su_slot *s = g_su.slots4;
    for (int32_t k = 0; k < 4; k++) s[k].count = g_ps->count[s[k].item];
    rchannel *f = CH(p, SU_G4_FRAME), *cur = CH(p, SU_G4_CURSOR);
    *I32(p, SU_G4_STATE) = 0;
    rs_channel_colors(f, GREY, 0);
    for (int32_t k = 0; k < 4; k++) rs_channel_colors(ROW(p, SU_G4_CELL, k), s[k].count > 0 ? GREY : DARK, 0);
    rs_channel_rect(f, 32.0f, 96.0f, 160.0f, 192.0f, 2, 0);
    rs_channel_mode(f, 0x24041u);
    rs_channel_tex_id(f, 10);
    rs_channel_uv(f, 0.0f, 0.0f, 0.625f, 0.75f);
    rs_channel_mode(cur, 0x24041u);
    rs_channel_tex_id(cur, 10);
    rs_channel_uv(cur, 0.0f, 0.84375f, 0.15625f, 1.0f);
    rs_channel_blink(cur, 1, 8);
    for (int32_t k = 0; k < 4; k++) {
        rchannel *c = ROW(p, SU_G4_CELL, k);
        rs_channel_rect(c, (float)(40 * (int32_t)s[k].col + 56), (float)(40 * (int32_t)s[k].row + 124), 32.0f, 32.0f, 2, 0);
        rs_channel_mode(c, 0x24041u);
        rs_channel_tex(c, g_su.icons[s[k].item]);
        rs_channel_uv(c, 0.0f, 0.0f, 1.0f, 1.0f);
    }
}

/* FUN_00423560 (thiscall, ret 0x3c): the grid's step (the sell side in Catastrophe mode; *st 7 its turn, `item` the item list's
 * selected entry). The input cleared unless *st is 7; moved: the frame, the cursor or a cell moving (0x424ee0, all stepped).
 * 0 idle: a count changed → colours reset (as 0x423360); the frame and held cells fade GREY (16); *st 4..6: the cell holding
 * `item` blinks (1, 4), the rest (0, 8), and while the window (GoWndShop2 +0x164) is 1..3 the frame and held cells fade white;
 * else no blinking; settled with *st 7: frame and held cells fade white, state 1, the cursor on the selected cell. 1: 0x4000
 * backs out (*st 3, sound 1, state 0, GREY again); the selection moves by the slot's neighbour tables (rep_x, then rep_y); a
 * moved mouse over a cell takes it; a new cell: sound 3, the cursor there; 0x2000 (or 0x10000 on the cell): an empty slot or
 * items 22..24 buzz (sound 2), else state 2, sound 0, cursor and cell fade to grey specular, *st 8. 2: settled → both fade
 * white, state 0 */
void sh_cgrid4_update(void *p, ginput in, int32_t *st, int32_t item)
{
    su_slot *s = g_su.slots4;
    int32_t *state = I32(p, SU_G4_STATE), *sel = I32(p, SU_G4_SEL);
    rchannel *frame = CH(p, SU_G4_FRAME), *cur = CH(p, SU_G4_CURSOR);
    if (*st != 7) memset(&in, 0, sizeof in);
    uint8_t moved = rs_channel_step(frame) != 0;
    if (rs_channel_step(cur)) moved = 1;
    for (int32_t k = 0; k < 4; k++)
        if (rs_channel_step(ROW(p, SU_G4_CELL, k))) moved = 1;
    if (*state == 0) {
        for (int32_t i = 0; i < 4; i++) {
            const int32_t v = g_ps->count[s[i].item];
            if (s[i].count != v) {
                s[i].count = v;
                rs_channel_colors(frame, GREY, 0);
                for (int32_t k = 0; k < 4; k++) rs_channel_colors(ROW(p, SU_G4_CELL, k), s[k].count > 0 ? GREY : DARK, 0);
            }
        }
        rs_channel_fade(frame, GREY, 0, 16.0f);
        g4_cells(p, GREY, 1);
        const int32_t w = *st;
        if (w == 4 || w == 5 || w == 6) {
            for (int32_t k = 0; k < 4; k++) {
                if (s[k].item == item) rs_channel_blink(ROW(p, SU_G4_CELL, k), 1, 4);
                else rs_channel_blink(ROW(p, SU_G4_CELL, k), 0, 8);
            }
            const void *wnd = shop_wnd();
            if (wnd) {
                const int32_t m = *(const int32_t *)((const uint8_t *)wnd + 0x164);
                if (m >= 1 && m <= 3) {
                    rs_channel_fade(frame, 0xffffffffu, 0, 16.0f);
                    g4_cells(p, 0xffffffffu, 1);
                }
            }
        } else
            for (int32_t k = 0; k < 4; k++) rs_channel_blink(ROW(p, SU_G4_CELL, k), 0, 8);
        if (!moved && *st == 7) {
            rs_channel_fade(frame, 0xffffffffu, 0, 16.0f);
            g4_cells(p, 0xffffffffu, 1);
            *state = 1;
            g4_cursor_on(p, *sel);
        }
        return;
    }
    if (*state == 1) {
        if (in.pressed & 0x4000) {
            *st = 3;
            gs_play(1, 0x400);
            *state = 0;
            rs_channel_fade(frame, GREY, 0, 16.0f);
            g4_cells(p, GREY, 1);
            return;
        }
        const int32_t old = *sel;
        int32_t v = (&s[old].nx[1])[in.rep_x];   /* unchecked, as retail */
        *sel = v;
        *sel = (&s[v].ny[1])[in.rep_y];
        if (*g_su.moved) {
            for (int32_t k = 0; k < 4; k++)
                if (rs_channel_hit(ROW(p, SU_G4_CELL, k), in.cur_x - 16, in.cur_y - 16)) {
                    *sel = k;
                    break;
                }
        }
        if (old != *sel) {
            gs_play(3, 0x400);
            g4_cursor_on(p, *sel);
        }
        if (!(in.pressed & 0x2000)) {
            if (!(in.pressed & 0x10000)) return;
            if (!rs_channel_hit(ROW(p, SU_G4_CELL, *sel), in.cur_x - 16, in.cur_y - 16)) return;
        }
        const su_slot *t = &s[*sel];
        if (t->count <= 0 || t->item == 22 || t->item == 23 || t->item == 24) {
            gs_play(2, 0x400);
            return;
        }
        *state = 2;
        gs_play(0, 0x400);
        rs_channel_fade(cur, 0xffffffffu, 0x404040u, 32.0f);
        rs_channel_fade(ROW(p, SU_G4_CELL, *sel), 0xffffffffu, 0x404040u, 32.0f);
        *st = 8;
        return;
    }
    if (*state == 2 && !moved) {
        rs_channel_fade(cur, 0xffffffffu, 0, 32.0f);
        rs_channel_fade(ROW(p, SU_G4_CELL, *sel), 0xffffffffu, 0, 32.0f);
        *state = 0;
    }
}

/* ============================== the shop's menu panel (0x5b6228) ============================== */

/* FUN_00423cc0 (thiscall, ret 4): the panel set up — choice and state 0; the backdrop +8 at (256, 8) 512 × 512 (fit 3, 0),
 * the whole texture, mode 0x24041, `back` when given; the frame +0xB4 (128, 176) 256 × 160, (0.5, 0)..(1, 0.625), mode, texture
 * 9, transparent white; the cursor +0x160 (0, 0.5)..(0.15625, 0.625), mode, texture 9 (no rectangle: the update places it);
 * the header +0x410 mode, texture 9, transparent white; the rows (216, 224 / 256 / 288) 80 × 32, v (y − 64) / 256 ..
 * (y − 32) / 256 (fild, qword 0.00390625: exact), u 0..0.15625, mode, texture 9, transparent white. EAX the last 0x4247c0's */
uint32_t sh_panel_reset(void *p, IDirect3DBaseTexture9 *back)
{
    rchannel *b = CH(p, SU_PN_BACK), *f = CH(p, SU_PN_FRAME), *c = CH(p, SU_PN_CURSOR), *h = CH(p, SU_PN_HEAD);
    *I32(p, SU_PN_STATE) = 0;
    *I32(p, SU_PN_SEL) = 0;
    rs_channel_rect(b, 256.0f, 8.0f, 512.0f, 512.0f, 3, 0);
    rs_channel_uv(b, 0.0f, 0.0f, 1.0f, 1.0f);
    rs_channel_mode(b, 0x24041u);
    if (back) rs_channel_tex(b, back);
    rs_channel_rect(f, 128.0f, 176.0f, 256.0f, 160.0f, 2, 0);
    rs_channel_uv(f, 0.5f, 0.0f, 1.0f, 0.625f);
    rs_channel_mode(f, 0x24041u);
    rs_channel_tex_id(f, 9);
    rs_channel_colors(f, 0xffffffu, 0);
    rs_channel_uv(c, 0.0f, 0.5f, 0.15625f, 0.625f);
    rs_channel_mode(c, 0x24041u);
    rs_channel_tex_id(c, 9);
    rs_channel_mode(h, 0x24041u);
    rs_channel_tex_id(h, 9);
    uint32_t r = rs_channel_colors(h, 0xffffffu, 0);
    int32_t i = 0;
    for (int32_t v = 192; v < 288; v += 32, i++) {
        rchannel *row = ROW(p, SU_PN_ROW, i);
        rs_channel_rect(row, 216.0f, (float)(v + 32), 80.0f, 32.0f, 2, 0);
        const float v1 = wf32((long double)v * 0.00390625);
        const float v0 = wf32(0.00390625 * (long double)(v - 32));
        rs_channel_uv(row, 0.0f, v0, 0.15625f, v1);
        rs_channel_mode(row, 0x24041u);
        rs_channel_tex_id(row, 9);
        r = rs_channel_colors(row, 0xffffffu, 0);
    }
    return r;
}

/* FUN_00423f10 (thiscall, ret 0x38): the panel's step (*st 3 its turn; −1 leaves, 4 buy, 7 sell). The input cleared unless
 * *st is 3; the header +0x410 stepped first, its motion not counted (retail drops 0x424ee0's AL); moved: +8, +0xB4, the cursor
 * or a row. 0: *st 3 and settled → the cursor on the chosen row (80 × 32), blinking; state 1; frame, cursor, rows fade white
 * (32), the backdrop (24). 1: 0x4000 → *st −1, sound 1; the choice steps by rep_y mod 3; a moved mouse over a row takes it; a
 * new one: sound 3, the cursor there; 0x2000 (or 0x10000 on the row) → state 2, sound 0, the blink off. 2: settled → choice 2
 * leaves (*st −1); else (buy: *st 4, the backdrop fades out (16); sell: *st 7) state 3, frame / cursor / rows fade out (128),
 * the chosen row (16); the header at (524, 32) 80 × 32 with the choice's strip (0.15625, 32 (k + 5) / 256)..(0.3125,
 * 32 (k + 6) / 256) fades in (8); *st again. 3: *st back at 3 → state 0, the header fades out (16) */
void sh_panel_update(void *p, ginput in, int32_t *st)
{
    int32_t *sel = I32(p, SU_PN_SEL), *state = I32(p, SU_PN_STATE);
    rchannel *head = CH(p, SU_PN_HEAD), *back = CH(p, SU_PN_BACK), *frame = CH(p, SU_PN_FRAME), *cur = CH(p, SU_PN_CURSOR);
    if (*st != 3) memset(&in, 0, sizeof in);
    rs_channel_step(head);
    uint8_t moved = rs_channel_step(back) != 0;
    if (rs_channel_step(frame)) moved = 1;
    if (rs_channel_step(cur)) moved = 1;
    for (int32_t i = 0; i < 3; i++)
        if (rs_channel_step(ROW(p, SU_PN_ROW, i))) moved = 1;
    switch ((uint32_t)*state) {
    case 0:
        if (*st == 3 && !moved) {
            const rchannel *r = ROW(p, SU_PN_ROW, *sel);
            rs_channel_rect(cur, r->x, r->y, 80.0f, 32.0f, 2, 0);
            rs_channel_blink(cur, 1, 8);
            *state = 1;
            rs_channel_fade(frame, 0xffffffffu, 0, 32.0f);
            rs_channel_fade(cur, 0xffffffffu, 0, 32.0f);
            for (int32_t i = 0; i < 3; i++) rs_channel_fade(ROW(p, SU_PN_ROW, i), 0xffffffffu, 0, 32.0f);
            rs_channel_fade(back, 0xffffffffu, 0, 24.0f);
        }
        return;
    case 1: {
        if (in.pressed & 0x4000) {
            *st = -1;
            gs_play(1, 0x400);
            return;
        }
        const int32_t old = *sel;
        *sel = (int32_t)((uint32_t)old + (uint32_t)in.rep_y + 3u) % 3;
        if (*g_su.moved) {
            for (int32_t i = 0; i < 3; i++)
                if (rs_channel_hit(ROW(p, SU_PN_ROW, i), in.cur_x - 16, in.cur_y - 16)) {
                    *sel = i;
                    break;
                }
        }
        if (old != *sel) {
            gs_play(3, 0x400);
            const rchannel *r = ROW(p, SU_PN_ROW, *sel);
            rs_channel_rect(cur, r->x, r->y, 80.0f, 32.0f, 2, 0);
        }
        if (!(in.pressed & 0x2000)) {
            if (!(in.pressed & 0x10000)) return;
            if (!rs_channel_hit(ROW(p, SU_PN_ROW, *sel), in.cur_x - 16, in.cur_y - 16)) return;
        }
        *state = 2;
        gs_play(0, 0x400);
        rs_channel_blink(cur, 0, 8);
        return;
    }
    case 2: {
        if (moved) return;
        const int32_t k = *sel;
        if (k == 2) {
            *st = -1;
            return;
        }
        if (k == 0) {
            *st = 4;
            rs_channel_fade(back, 0xffffffu, 0, 16.0f);
        } else if (k == 1) *st = 7;
        *state = 3;
        rs_channel_fade(frame, 0xffffffu, 0, 128.0f);
        rs_channel_fade(cur, 0xffffffu, 0, 128.0f);
        for (int32_t i = 0; i < 3; i++) rs_channel_fade(ROW(p, SU_PN_ROW, i), 0xffffffu, 0, 128.0f);
        rs_channel_fade(ROW(p, SU_PN_ROW, *sel), 0xffffffu, 0, 16.0f);
        rs_channel_rect(head, 524.0f, 32.0f, 80.0f, 32.0f, 2, 0);
        const int32_t s = *sel;
        const float v1 = wf32((long double)(32 * (s + 6)) * 0.00390625);
        const float v0 = wf32(0.00390625 * (long double)(32 * (s + 5)));
        rs_channel_uv(head, 0.15625f, v0, 0.3125f, v1);
        rs_channel_fade(head, 0xffffffffu, 0, 8.0f);
        if (*sel == 0) *st = 4;
        else if (*sel == 1) *st = 7;
        return;
    }
    case 3:
        if (*st == 3) {
            *state = 0;
            rs_channel_fade(head, 0xffffffu, 0, 16.0f);
        }
        return;
    default:
        return;
    }
}

/* FUN_00424460 (thiscall, ret 4): the cursor channel's (+0x160) rectangle into out; EAX out */
float *sh_panel_rect(const void *p, float *out)
{
    memcpy(out, CCH(p, SU_PN_CURSOR), 16);
    return out;
}

/* ============================== cSprite ============================== */

/* FUN_00424500: the channels' text object (0x573468) gets its buffers, 384 × 90 in the channels' first font (0x577790), sized
 * for the backbuffer by HighResoText (0x4df590); a failure: RuntimeError (cSprite.cpp line 106, "Font buffer generation
 * failed." after the code's text). EAX the HRESULT */
int32_t sh_chantext_init(void)
{
    const int32_t hr = g_su_calls.text_init(g_rtext_channel, g_rs_channel_fonts[0], 0x180, 0x5a, *g_gwnddialognew.hires);
    if (hr < 0) {
        char msg[300];
        rt_format(msg, 0x12c, hr, "Font buffer generation failed.", 0);   /* 0x424555 → 0x4c3f70 (.rdata 0x52f754) */
        rt_throw(106, ".\\yoshi\\cSprite.cpp", msg);   /* 0x424573 → 0x4c4420, 0x424594 → _CxxThrowException (.rdata 0x52f740;
                                                        * throw info 0x54dbc0) */
    }
    return hr;
}

static _Noreturn void sprite_fail(int32_t line, const char *path)
{
    char msg[300];
    rt_format(msg, 0x12c, (int32_t)0x80004005u, path, 0);
    rt_throw(line, ".\\yoshi\\cSprite.cpp", msg);
}

/* FUN_00424af0 (cdecl): a sprite texture set into the cSprite table (0x573388), with the load yield flag 0x5db114 cleared
 * around it — sets 0 / 1 / 2 / 4: every record of the 55 (.rdata 0x52f400) flagged for the set (its byte +4 / +5 / +6 / +7)
 * loaded at its index ((path, fmt, 1, 0 or (sets 2 / 4) 2, NULL, 1)); set 3: the 14 records of 0x52f698 over indices 0..13,
 * unconditionally; others nothing. A failed load: RuntimeError (cSprite.cpp line 135 / 149 / 163 / 189 / 177, E_FAIL and the
 * path; the flag stays cleared). EAX the last load's handle, else `set` (unread by the callers) */
uintptr_t sh_sprite_load(uint32_t set)
{
    uintptr_t r = set;
    *g_gframe.yield = 0;
    const su_sprite_def *d = g_su.sprites;
    switch (set) {
    case 0:
        for (int32_t i = 0; i < RS_NSPRITE_TEX; i++)
            if (d[i].in_set[0]) {
                IDirect3DBaseTexture9 *t = g_su_calls.load0(d[i].path, d[i].fmt, 1, 0, NULL, 1);
                g_rs_sprite_tex[i] = t;
                r = (uintptr_t)t;
                if (!t) sprite_fail(135, d[i].path);   /* 0x424b9e → 0x4c3f70, 0x424bbf → 0x4c4420, 0x424be6 → throw */
            }
        break;
    case 1:
        for (int32_t i = 0; i < RS_NSPRITE_TEX; i++)
            if (d[i].in_set[1]) {
                IDirect3DBaseTexture9 *t = g_su_calls.load1(d[i].path, d[i].fmt, 1, 0, NULL, 1);
                g_rs_sprite_tex[i] = t;
                r = (uintptr_t)t;
                if (!t) sprite_fail(149, d[i].path);   /* 0x424c4a / 0x424c6b / 0x424c8c */
            }
        break;
    case 2:
        for (int32_t i = 0; i < RS_NSPRITE_TEX; i++)
            if (d[i].in_set[2]) {
                IDirect3DBaseTexture9 *t = g_su_calls.load2(d[i].path, d[i].fmt, 1, 2, NULL, 1);
                g_rs_sprite_tex[i] = t;
                r = (uintptr_t)t;
                if (!t) sprite_fail(163, d[i].path);   /* 0x424cf0 / 0x424d11 / 0x424d38 */
            }
        break;
    case 3: {
        const su_sprite_def *e = g_su.sprites3;
        for (int32_t i = 0; i < 14; i++) {
            IDirect3DBaseTexture9 *t = g_su_calls.load3(e[i].path, e[i].fmt, 1, 0, NULL, 1);
            g_rs_sprite_tex[i] = t;
            r = (uintptr_t)t;
            if (!t) sprite_fail(189, e[i].path);   /* 0x424e42 / 0x424e63 / 0x424e8a */
        }
        break;
    }
    case 4:
        for (int32_t i = 0; i < RS_NSPRITE_TEX; i++)
            if (d[i].in_set[3]) {
                IDirect3DBaseTexture9 *t = g_su_calls.load4(d[i].path, d[i].fmt, 1, 2, NULL, 1);
                g_rs_sprite_tex[i] = t;
                r = (uintptr_t)t;
                if (!t) sprite_fail(177, d[i].path);   /* 0x424d9c / 0x424dbd / 0x424de4 */
            }
        break;
    default:
        break;
    }
    *g_gframe.yield = 1;
    return r;
}

/* ============================== the menus' top channel (g_rm_menu + RM_TOP) ============================== */

/* FUN_0040b1a0 (thiscall, ret 4): +4 = st, the hide byte +0xB4 set, the channel +8's render mode 0x24041 (a tail jump: EAX
 * 0x4248b0's) */
uint32_t sh_top_set(void *p, int32_t st)
{
    *I32(p, SU_TOP_STATE) = st;
    *((uint8_t *)p + SU_TOP_HIDE) = 1;
    return rs_channel_mode(CH(p, SU_TOP_CH), 0x24041u);
}

/* FUN_0040b910 (thiscall, ret 0x20): the top channel glides to the rect of the panel the window's state word names. Settled
 * (0x424ee0 false): the hide byte set. When `st` differs from +4 and is neither −1 nor 2: the 9 rects by state (0 the upgrade
 * list, 1 the yes / no panel, 3 the menu panel, 4 the item list's row, 5 / 6 the quantity box, 7 the grid, 8 the two-row
 * panel; 2's slot is retail's uninitialised stack — never read: +4 is never 2) copied; the channel set on the old rect,
 * then toward the new: its corner at speed sqrt(dx² + dy²) · 0.125, its size at sqrt(dw² + dh²) · 0.125 (each difference and
 * each sum of squares stored as a float; 0x402460; qword 0.125); half-transparent white fading to clear (16); +4 = st, shown.
 * Then shown and the mouse steering: the OS cursor to the channel's bottom-right (ftol (w + x), ftol (h + y); 0x434c00) */
void sh_top_update(void *p, int32_t st, const float *r_list, const float *r_upanel, const float *r_panel,
                   const float *r_grid, const float *r_panel2, const float *r_row, const float *r_qty)
{
    rchannel *c = CH(p, SU_TOP_CH);
    uint8_t *hide = (uint8_t *)p + SU_TOP_HIDE;
    if (!rs_channel_step(c)) *hide = 1;
    const int32_t old = *I32(p, SU_TOP_STATE);
    if (old != st && st != -1 && st != 2) {
        float r[9][4];
        memset(r[2], 0, sizeof r[2]);   /* REVIEW: retail leaves [2] uninitialised (unread: old is never 2) */
        memcpy(r[0], r_list, 16);
        memcpy(r[1], r_upanel, 16);
        memcpy(r[3], r_panel, 16);
        memcpy(r[7], r_grid, 16);
        memcpy(r[8], r_panel2, 16);
        memcpy(r[4], r_row, 16);
        memcpy(r[5], r_qty, 16);
        memcpy(r[6], r_qty, 16);
        rs_channel_rect(c, r[old][0], r[old][1], r[old][2], r[old][3], 2, 0);
        const float *n = r[st], *o = r[*I32(p, SU_TOP_STATE)];
        const float dx = wf32((long double)n[0] - o[0]);
        const float dy = wf32((long double)n[1] - o[1]);
        float dpos = wf32((long double)dy * dy + (long double)dx * dx);
        const float dw = wf32((long double)n[2] - o[2]);
        const float dh = wf32((long double)n[3] - o[3]);
        float dsize = wf32((long double)dh * dh + (long double)dw * dw);
        const float vs = wf32((long double)actor_sqrt(&dsize) * 0.125);
        const float vp = wf32((long double)actor_sqrt(&dpos) * 0.125);
        rs_channel_target(c, n[0], n[1], vp, n[2], n[3], vs, 2, 0);
        rs_channel_colors(c, 0x80ffffffu, 0);
        rs_channel_fade(c, 0xffffffu, 0, 16.0f);
        *I32(p, SU_TOP_STATE) = st;
        *hide = 0;
    }
    if (*hide == 0 && *g_su.mouse != 0) {
        const int32_t y = crt_ftol((long double)c->h + c->y);
        const int32_t x = crt_ftol((long double)c->w + c->x);
        g_su_calls.top_warp(g_su.cursor, x, y, 2, 0);
    }
}

/* ============================== the upgrade result (0x5b5f48) ============================== */

/* FUN_0040c7f0 (thiscall): the animation's frame (+0x2C8 & 63) blitted into the frame texture when it isn't the one shown
 * (+0x2DC): the frame texture locked (level 0, flags 0), the frame's sheet (+8 + 4 · (f / 16)) locked read-only (0x10); the
 * 256 × 256 cell ((f & 3) · 256, ((f >> 2) & 3) · 256) of the 1024 × 1024 sheet copied to (0, 0) through two stack Image views
 * — Image32 (0x4c2520) with 32-bit textures (0x5da31c), else Image16 (0x4c4660) — both destroyed (vtable ImageHandler,
 * 0x4c2270: the destination's first); the sheet unlocked; the frame texture unlocked (also when the sheet's lock failed) */
void sh_ures_frame(void *p)
{
    uint8_t *o = p;
    const int32_t f = *I32(o, SU_UR_FRAME) & 0x3f;
    int32_t *shown = I32(o, SU_UR_SHOWN);
    if (*shown == f) return;
    *shown = f;
    IDirect3DTexture9 *dt = *(IDirect3DTexture9 **)(o + SU_UR_TEX);
    D3DLOCKED_RECT dl, sl;
    if (IDirect3DTexture9_LockRect(dt, 0, &dl, NULL, 0) < 0) return;   /* 0x40c846 (vtable +0x4C) */
    const int32_t fr = *I32(o, SU_UR_FRAME);
    int32_t rect[4];
    rect[1] = ((fr >> 2) & 3) << 8;
    rect[3] = rect[1] + 256;
    rect[0] = (fr & 3) << 8;
    rect[2] = rect[0] + 256;
    IDirect3DTexture9 *st = ((IDirect3DTexture9 **)(o + SU_UR_SHEET))[*shown / 16];
    if (IDirect3DTexture9_LockRect(st, 0, &sl, NULL, D3DLOCK_READONLY) >= 0) {   /* 0x40c8a4 */
        rimage src, dst;
        if (g_rd->tex32x) {
            src = (rimage){ g_su.vt_img32, (uint8_t *)sl.pBits, sl.Pitch, 0x400, 0x400, NULL };
            dst = (rimage){ g_su.vt_img32, (uint8_t *)dl.pBits, dl.Pitch, 0x100, 0x100, NULL };
            g_su_calls.blit32(&dst, &src, 0, 0, NULL, rect);
            dst.vtbl = g_su.vt_handler;
            g_su_calls.free_dst32(&dst);
        } else {
            src = (rimage){ g_su.vt_img16, (uint8_t *)sl.pBits, sl.Pitch, 0x400, 0x400, NULL };
            dst = (rimage){ g_su.vt_img16, (uint8_t *)dl.pBits, dl.Pitch, 0x100, 0x100, NULL };
            g_su_calls.blit16(&dst, &src, 0, 0, NULL, rect);
            dst.vtbl = g_su.vt_handler;
            g_su_calls.free_dst16(&dst);
        }
        src.vtbl = g_su.vt_handler;
        g_su_calls.free_src(&src);
        IDirect3DTexture9 *s2 = ((IDirect3DTexture9 **)(o + SU_UR_SHEET))[*shown / 16];
        IDirect3DTexture9_UnlockRect(s2, 0);   /* 0x40ca71 (vtable +0x50) */
    }
    IDirect3DTexture9_UnlockRect(*(IDirect3DTexture9 **)(o + SU_UR_TEX), 0);   /* 0x40ca7d */
}

/* FUN_0040caa0 (thiscall): the frame texture and the four sheets released to the cache (0x4dc450 (h, 0)), each slot zeroed */
void sh_ures_free(void *p)
{
    void **t = (void **)((uint8_t *)p + SU_UR_TEX);
    if (*t) {
        g_su_calls.free_tex(*t, 0);
        *t = NULL;
    }
    void **s = (void **)((uint8_t *)p + SU_UR_SHEET);
    for (int32_t i = 0; i < 4; i++)
        if (s[i]) {
            g_su_calls.free_sheet(s[i], 0);
            s[i] = NULL;
        }
}

/* FUN_0040caf0 (thiscall): the result set up — state, frame, tick, hold 0 (the frame shown +0x2DC kept); its textures freed;
 * the animation +0x18 mode 0x24041, clear, (192, 144) 256 × 256; the panel +0xC4 (344, 144) 256 × 256, mode, texture 8, the
 * whole texture, clear; the arrow +0x170 mode, texture 0, (0, 0.875)..(0.015625, 1) */
void sh_uresult_reset(void *p)
{
    *I32(p, SU_UR_STATE) = 0;
    *I32(p, SU_UR_FRAME) = 0;
    *I32(p, SU_UR_TICK) = 0;
    *I32(p, SU_UR_HOLD) = 0;
    sh_ures_free(p);
    rchannel *a = CH(p, SU_UR_ANIM), *b = CH(p, SU_UR_PANEL), *r = CH(p, SU_UR_ARROW);
    rs_channel_mode(a, 0x24041u);
    rs_channel_colors(a, 0, 0);
    rs_channel_rect(a, 192.0f, 144.0f, 256.0f, 256.0f, 2, 0);
    rs_channel_rect(b, 344.0f, 144.0f, 256.0f, 256.0f, 2, 0);
    rs_channel_mode(b, 0x24041u);
    rs_channel_tex_id(b, 8);
    rs_channel_uv(b, 0.0f, 0.0f, 1.0f, 1.0f);
    rs_channel_colors(b, 0, 0);
    rs_channel_mode(r, 0x24041u);
    rs_channel_tex_id(r, 0);
    rs_channel_uv(r, 0.0f, 0.875f, 0.015625f, 1.0f);
}

/* FUN_0040cff0 (thiscall, ret 0x40): the result's step (*st 2 its turn; `sword` the selected record's item 0..2, `cost` its
 * floored next-level cost). The input cleared unless *st is 2; moved: the animation or the panel moving. 0: *st 2 → textures
 * freed; the frame texture created 256 × 256 (X8R8G8B8 22 with 32-bit textures, else R5G6B5 23; a failure: nothing) and the
 * sword's four sheets loaded (fmt, 1, 2, NULL, 2; a failure: RuntimeError cEmprAnimeCtrl.cpp line 293); Emel −= cost; +0x2D4
 * the sword, +0x2D8 ftol(its attack); the animation shows the frame texture, fades in (64); state 1. 1: settled → state 2,
 * sound 7 / 13 / 14 by sword. 2: every 2nd tick the next frame (the channel's texture set again); at frame 56: sound 6, state
 * 3, the animation glides 128 left (speed 8), the panel fades in (32), the sword's float +4 += cost, its level + 1; else the
 * frame blitted. 3: the hold counts down, else the tick up; every (sword 1: 6, else 2) ticks the next frame, 64 wraps to 56
 * (sword 0: a hold of random % 60), frames 60 / 61 of sword 1 hold 4; blitted; 0x16000 and settled → both fade out (32), sound
 * 0, state 4. 4: settled → textures freed, *st 0, the reset */
void sh_uresult_update(void *p, ginput in, int32_t *st, int32_t sword, int32_t cost)
{
    uint8_t *o = p;
    int32_t *state = I32(o, SU_UR_STATE);
    rchannel *anim = CH(o, SU_UR_ANIM), *panel = CH(o, SU_UR_PANEL);
    if (*st != 2) memset(&in, 0, sizeof in);
    uint8_t moved = rs_channel_step(anim) != 0;
    if (rs_channel_step(panel)) moved = 1;
    switch ((uint32_t)*state) {
    case 0: {
        if (*st != 2) return;
        sh_ures_free(o);
        const int32_t fmt = (g_rd->tex32x == 0) + 22;
        if (g_su_calls.ur_create(256, 256, 1, 0, fmt, 1, (IDirect3DTexture9 **)(o + SU_UR_TEX)) < 0) return;
        IDirect3DTexture9 **sh = (IDirect3DTexture9 **)(o + SU_UR_SHEET);
        for (int32_t i = 0; i < 4; i++) {
            IDirect3DTexture9 *t = g_su_calls.ur_load(g_su.sheets[sword][i], fmt, 1, 2, NULL, 2);
            sh[i] = t;
            if (!t) {
                char msg[300];
                rt_format(msg, 0x12c, (int32_t)0x80004005u, g_su.sheets[sword][i], 0);   /* 0x40d1ab → 0x4c3f70 */
                rt_throw(293, ".\\yoshi\\cEmprAnimeCtrl.cpp", msg);   /* 0x40d1cc → 0x4c4420, 0x40d1ed → _CxxThrowException */
            }
        }
        g_ps->emel = (int32_t)((uint32_t)g_ps->emel - (uint32_t)cost);
        *I32(o, SU_UR_SWORD) = sword;
        *I32(o, SU_UR_STR) = crt_ftol(g_ps->equip.sword[sword].atk);
        rs_channel_tex(anim, *(IDirect3DBaseTexture9 **)(o + SU_UR_TEX));
        rs_channel_uv(anim, 0.0f, 0.0f, 1.0f, 1.0f);
        rs_channel_fade(anim, 0xffffffffu, 0, 64.0f);
        *state = 1;
        return;
    }
    case 1:
        if (moved) return;
        *state = 2;
        if (sword == 0) gs_play(7, 0x400);
        else if (sword == 1) gs_play(13, 0x400);
        else if (sword == 2) gs_play(14, 0x400);
        return;
    case 2: {
        int32_t *tick = I32(o, SU_UR_TICK), *frame = I32(o, SU_UR_FRAME);
        if (++*tick != 2) return;
        ++*frame;
        *tick = 0;
        rs_channel_tex(anim, *(IDirect3DBaseTexture9 **)(o + SU_UR_TEX));
        if (*frame == 56) {
            gs_play(6, 0x400);
            *state = 3;
            rs_channel_retarget(anim, -128.0f, 0.0f, 8.0f, 0.0f, 0.0f, 0.0f);
            rs_channel_fade(panel, 0xffffffffu, 0, 32.0f);
            float *f4 = sword_f4(sword);
            *f4 = wf32((long double)cost + *f4);   /* fild cost; fadd dword; fstp dword */
            g_ps->equip.sword[sword].level++;
        } else sh_ures_frame(o);
        return;
    }
    case 3: {
        int32_t *hold = I32(o, SU_UR_HOLD), *tick = I32(o, SU_UR_TICK), *frame = I32(o, SU_UR_FRAME);
        if (*hold != 0) --*hold;
        else ++*tick;
        if (4 * (sword == 1) + 2 == *tick) {
            ++*frame;
            *tick = 0;
            if (*frame == 64) {
                *frame = 56;
                if (sword == 0) *hold = (int32_t)random_u15() % 60;
            }
            if ((*frame == 60 || *frame == 61) && sword == 1) *hold = 4;
        }
        sh_ures_frame(o);
        if ((in.pressed & 0x16000) && !moved) {
            rs_channel_fade(anim, 0, 0, 32.0f);
            rs_channel_fade(panel, 0, 0, 32.0f);
            gs_play(0, 0x400);
            *state = 4;
        }
        return;
    }
    case 4:
        if (moved) return;
        sh_ures_free(o);
        *st = 0;
        sh_uresult_reset(o);
        return;
    default:
        return;
    }
}

/* ============================== the yes / no panel (0x5b5c88) ============================== */

static void up_cursor_on(void *p)
{
    const int32_t s = *I32(p, SU_UP_SEL);
    const int32_t x = g_su.up_rows[s][0] + *I32(p, SU_UP_X) - 3;
    const int32_t y = g_su.up_rows[s][1] + *I32(p, SU_UP_Y) - 3;
    rs_channel_rect(CH(p, SU_UP_CURSOR), (float)x, (float)y, 70.0f, 22.0f, 2, 0);
}

/* FUN_0040d780 (thiscall, ret 0x3c): the yes / no panel's step (*st 1 its turn; `anchor` the upgrade list's cursor rect,
 * 0x40ed70). The input cleared unless *st is 1; moved: frame, cursor or a row moving. 0: *st 1 → choice 0; the panel's corner
 * (ftol (anchor.x − 7), ftol (anchor.y − 28); qword 7.0, 28.0) at +8 / +0xC; the frame there 338 × 98, the cursor on the
 * choice (row offset − 3) 70 × 22, the rows at their offsets 64 × 16; state 1; all fade in (64). 1: 0x4000 → *st 0, sound 1,
 * the reset 0x40d600; rep_y non-zero toggles the choice; a moved mouse over a row takes it; a new one: sound 3, the cursor
 * there; 0x2000 (or 0x10000 on the row) → state 2, sound 0, the cursor's blink off, cursor and row fade to grey specular (64),
 * *st = choice 0 (yes) → 2, 1 → 0. 2: settled → state 3, both fade white (64). 3: settled → state 0, the cursor blinks, all
 * fade out (64) */
void sh_upanel_update(void *p, ginput in, int32_t *st, const float *anchor)
{
    int32_t *state = I32(p, SU_UP_STATE), *sel = I32(p, SU_UP_SEL);
    rchannel *frame = CH(p, SU_UP_FRAME), *cur = CH(p, SU_UP_CURSOR);
    if (*st != 1) memset(&in, 0, sizeof in);
    uint8_t moved = rs_channel_step(frame) != 0;
    if (rs_channel_step(cur)) moved = 1;
    for (int32_t i = 0; i < 2; i++)
        if (rs_channel_step(ROW(p, SU_UP_ROW, i))) moved = 1;
    switch ((uint32_t)*state) {
    case 0:
        if (*st != 1) return;
        *sel = 0;
        *I32(p, SU_UP_X) = crt_ftol((long double)anchor[0] - 7.0);
        *I32(p, SU_UP_Y) = crt_ftol((long double)anchor[1] - 28.0);
        rs_channel_rect(frame, (float)*I32(p, SU_UP_X), (float)*I32(p, SU_UP_Y), 338.0f, 98.0f, 2, 0);
        up_cursor_on(p);
        for (int32_t i = 0; i < 2; i++)
            rs_channel_rect(ROW(p, SU_UP_ROW, i), (float)(*I32(p, SU_UP_X) + g_su.up_rows[i][0]),
                            (float)(*I32(p, SU_UP_Y) + g_su.up_rows[i][1]), 64.0f, 16.0f, 2, 0);
        *state = 1;
        rs_channel_fade(frame, 0xffffffffu, 0, 64.0f);
        rs_channel_fade(cur, 0xffffffffu, 0, 64.0f);
        for (int32_t i = 0; i < 2; i++) rs_channel_fade(ROW(p, SU_UP_ROW, i), 0xffffffffu, 0, 64.0f);
        return;
    case 1: {
        if (in.pressed & 0x4000) {
            *st = 0;
            gs_play(1, 0x400);
            sh_ures_reset(p);   /* 0x40d600 (rshop.h's name; this panel's reset) */
            return;
        }
        const int32_t old = *sel;
        if (in.rep_y != 0) *sel = (old + 1) % 2;
        if (*g_su.moved) {
            for (int32_t i = 0; i < 2; i++)
                if (rs_channel_hit(ROW(p, SU_UP_ROW, i), in.cur_x - 16, in.cur_y - 16)) {
                    *sel = i;
                    break;
                }
        }
        if (old != *sel) {
            gs_play(3, 0x400);
            up_cursor_on(p);
        }
        if (!(in.pressed & 0x2000)) {
            if (!(in.pressed & 0x10000)) return;
            if (!rs_channel_hit(ROW(p, SU_UP_ROW, *sel), in.cur_x - 16, in.cur_y - 16)) return;
        }
        *state = 2;
        gs_play(0, 0x400);
        rs_channel_blink(cur, 0, 8);
        rs_channel_fade(cur, 0xffffffffu, 0x808080u, 64.0f);
        rs_channel_fade(ROW(p, SU_UP_ROW, *sel), 0xffffffffu, 0x808080u, 64.0f);
        *st = *sel != 0 ? 0 : 2;
        return;
    }
    case 2:
        if (moved) return;
        *state = 3;
        rs_channel_fade(cur, 0xffffffffu, 0, 64.0f);
        rs_channel_fade(ROW(p, SU_UP_ROW, *sel), 0xffffffffu, 0, 64.0f);
        return;
    case 3:
        if (moved) return;
        *state = 0;
        rs_channel_blink(cur, 1, 8);
        rs_channel_fade(frame, 0, 0, 64.0f);
        rs_channel_fade(cur, 0, 0, 64.0f);
        for (int32_t i = 0; i < 2; i++) rs_channel_fade(ROW(p, SU_UP_ROW, i), 0, 0, 64.0f);
        return;
    default:
        return;
    }
}

/* FUN_0040dc50 (thiscall, ret 4): the cursor's rect from the panel's corner and the choice's offset (.rdata 0x52d6b8: the
 * same values as 0x52d68c), less 3: (x, y, 70, 22) (fild); EAX out */
float *sh_upanel_rect(const void *p, float *out)
{
    const int32_t s = ((const int32_t *)p)[1];
    const int32_t y = g_su.up_rows_b[s][1] + ((const int32_t *)p)[3] - 3;
    out[0] = (float)(g_su.up_rows_b[s][0] + ((const int32_t *)p)[2] - 3);
    out[1] = (float)y;
    out[2] = 70.0f;
    out[3] = 22.0f;
    return out;
}

/* ============================== the upgrade list (0x5b53c0) ============================== */

/* FUN_0040dcd0 (thiscall, ret 4): the list set up — state 0; the backdrop +0x614 (256, 8) 512 × 512 (fit 3, 0), the whole
 * texture, mode 0x24041, white, `back` when given; each record's count from pstate.count[item], the selection to 0 when its
 * sword isn't held; the n held swords' rows centred: the first at y ((3 − n) · 64) / 2 + 246, 64 apart — per held sword its
 * level, attack and float +4 copied from the equipment, the next cost (float) cost[level] (difficulty > 0 at level 10:
 * cost_top[difficulty]); the row (64, y) 240 × 56, mode, texture k + 1 (k the record), (0, 0)..(0.9375, 0.875), white; the icon
 * (72, y + 12) 32 × 32, mode, the item's icon, the whole texture, white; both moved 304 left and gliding back (speed
 * (float)(k + 1) + 16.0 qword), transparent white. The cursor +0x410 (0, 0)..(0.96875, 1), mode, texture 4, blinking (8);
 * the two notices +0x4BC / +0x568 clear, mode, texture 6, the strip's halves (v 0..0.4375 / 0.4375..0.875, u 0..0.9375); the
 * title +0x6C0 (65, 99) 512 × 128, mode, texture 7, the whole texture */
void sh_upgrade_reset(void *p, IDirect3DBaseTexture9 *back)
{
    su_sword *w = g_su.swords;
    rchannel *b = CH(p, SU_UG_BACK);
    *I32(p, SU_UG_STATE) = 0;
    rs_channel_rect(b, 256.0f, 8.0f, 512.0f, 512.0f, 3, 0);
    rs_channel_uv(b, 0.0f, 0.0f, 1.0f, 1.0f);
    rs_channel_mode(b, 0x24041u);
    rs_channel_colors(b, 0xffffffffu, 0);
    if (back) rs_channel_tex(b, back);
    int32_t n = 0;
    w[0].avail = g_ps->count[w[0].item];
    if (w[0].avail > 0) n = 1;
    w[1].avail = g_ps->count[w[1].item];
    if (w[1].avail > 0) n++;
    w[2].avail = g_ps->count[w[2].item];
    if (w[2].avail > 0) n++;
    int32_t *sel = I32(p, SU_UG_SEL);
    w[*sel].avail = g_ps->count[w[*sel].item];
    if (w[*sel].avail <= 0) *sel = 0;
    int32_t y = ((3 - n) << 6) / 2 + 246;
    int32_t yi = ((3 - n) << 6) / 2 + 258;
    for (int32_t k = 0; k < 3; k++) {
        su_sword *r = &w[k];
        if (r->avail <= 0) continue;
        const int32_t lv = g_ps->equip.sword[k].level;
        r->str = g_ps->equip.sword[k].atk;
        r->level = lv;
        r->unk_14 = *sword_f4(k);
        r->next = (float)g_su.cost[lv];
        if (g_ps->difficulty > 0 && lv == 10) r->next = (float)g_su.cost_top[g_ps->difficulty];
        rchannel *row = ROW(p, SU_UG_ROW, k), *ic = ROW(p, SU_UG_ICON, k);
        rs_channel_rect(row, 64.0f, (float)y, 240.0f, 56.0f, 2, 0);
        rs_channel_mode(row, 0x24041u);
        rs_channel_tex_id(row, (uint32_t)(k + 1));
        rs_channel_uv(row, 0.0f, 0.0f, 0.9375f, 0.875f);
        rs_channel_colors(row, 0xffffffffu, 0);
        rs_channel_rect(ic, 72.0f, (float)yi, 32.0f, 32.0f, 2, 0);
        rs_channel_mode(ic, 0x24041u);
        rs_channel_tex(ic, g_su.icons[r->item]);
        rs_channel_uv(ic, 0.0f, 0.0f, 1.0f, 1.0f);
        rs_channel_colors(ic, 0xffffffffu, 0);
        rs_channel_offset(row, -304.0f, 0.0f, 0.0f, 0.0f);
        rs_channel_offset(ic, -304.0f, 0.0f, 0.0f, 0.0f);
        const float sp = wf32((long double)(k + 1) + 16.0);
        rs_channel_retarget(row, 304.0f, 0.0f, sp, 0.0f, 0.0f, 0.0f);
        rs_channel_retarget(ic, 304.0f, 0.0f, sp, 0.0f, 0.0f, 0.0f);
        rs_channel_colors(row, 0xffffffu, 0);
        rs_channel_colors(ic, 0xffffffu, 0);
        y += 64;
        yi += 64;
    }
    rchannel *c = CH(p, SU_UG_CURSOR), *poor = CH(p, SU_UG_POOR), *max = CH(p, SU_UG_MAX), *t = CH(p, SU_UG_TITLE);
    rs_channel_uv(c, 0.0f, 0.0f, 0.96875f, 1.0f);
    rs_channel_mode(c, 0x24041u);
    rs_channel_tex_id(c, 4);
    rs_channel_blink(c, 1, 8);
    rs_channel_colors(poor, 0, 0);
    rs_channel_mode(poor, 0x24041u);
    rs_channel_tex_id(poor, 6);
    rs_channel_uv(poor, 0.0f, 0.0f, 0.9375f, 0.4375f);
    rs_channel_colors(max, 0, 0);
    rs_channel_mode(max, 0x24041u);
    rs_channel_tex_id(max, 6);
    rs_channel_uv(max, 0.0f, 0.4375f, 0.9375f, 0.875f);
    rs_channel_rect(t, 65.0f, 99.0f, 512.0f, 128.0f, 2, 0);
    rs_channel_mode(t, 0x24041u);
    rs_channel_tex_id(t, 7);
    rs_channel_uv(t, 0.0f, 0.0f, 1.0f, 1.0f);
}

/* a rect `w` × `h` centred on channel c: y = c.y − (h − c.h) · 0.5 stored first, x = c.x − 0.5 · (w − c.w) (qword) */
static void centre_on(rchannel *dst, const rchannel *c, double w, double h, float fw, float fh)
{
    const float y = wf32((long double)c->y - ((long double)h - c->h) * 0.5L);
    const float x = wf32((long double)c->x - 0.5L * ((long double)w - c->w));
    rs_channel_rect(dst, x, y, fw, fh, 2, 0);
}

/* FUN_0040e250 (thiscall, ret 0x38): the upgrade list's step (*st 0 its turn; −1 leaves, 1 the yes / no panel). The input
 * cleared unless *st is 0; moved: +0x614, the cursor, the notices, the title, or a held sword's row / icon. 0: *st 0 and
 * settled → the reset 0x40dcd0 (no texture); state 1; the held swords' rows and icons glide 304 right (speed (float)(k · 8.0 +
 * 16.0), k 1..3 counting every record; qword) and fade in (16). 1: settled → state 2, the cursor 248 × 64 centred on the
 * selected row. 2: 0x4000 → *st −1, sound 1; the selection steps by rep_y mod 3 past unheld swords (REVIEW: retail loops
 * forever when rep_y is 0 and the selected sword isn't held — unreached after the reset); a moved mouse over a held row takes
 * it; a new one: sound 3, the cursor there; 0x2000 (or 0x10000 on the row): level 11 → state 3, sound 2, the timer 80, the
 * "max" notice 240 × 56 centred on the row fading in (64); Emel below ftol((float)floor(next)) → likewise the "poor" notice;
 * else *st 1, state 4, sound 0, rows and icons fade to 0xFF606060 (32), the selected pair white at once. 3: settled and (the
 * timer run down, 0x16000, the wheel, rep_y or a mouse move) → both notices fade out (32), state 2. 4: settled → 5. 5:
 * settled: *st 0 → state 0, rows and icons fade out (32); *st 2 → rows, icons and (three times) the backdrop fade out (16) */
void sh_upgrade_update(void *p, ginput in, int32_t *st)
{
    su_sword *w = g_su.swords;
    int32_t *sel = I32(p, SU_UG_SEL), *state = I32(p, SU_UG_STATE);
    rchannel *back = CH(p, SU_UG_BACK), *cur = CH(p, SU_UG_CURSOR);
    if (*st != 0) memset(&in, 0, sizeof in);
    uint8_t moved = rs_channel_step(back) != 0;
    if (rs_channel_step(cur)) moved = 1;
    if (rs_channel_step(CH(p, SU_UG_POOR))) moved = 1;
    if (rs_channel_step(CH(p, SU_UG_MAX))) moved = 1;
    if (rs_channel_step(CH(p, SU_UG_TITLE))) moved = 1;
    for (int32_t k = 0; k < 3; k++)
        if (w[k].avail > 0) {
            if (rs_channel_step(ROW(p, SU_UG_ROW, k))) moved = 1;
            if (rs_channel_step(ROW(p, SU_UG_ICON, k))) moved = 1;
        }
    switch ((uint32_t)*state) {
    case 0:
        if (*st != 0 || moved) return;
        sh_upgrade_reset(p, NULL);
        *state = 1;
        for (int32_t k = 0, n = 1; k < 3; k++, n++) {
            if (w[k].avail <= 0) continue;
            const float sp = wf32((long double)n * 8.0 + 16.0);
            rs_channel_retarget(ROW(p, SU_UG_ROW, k), 304.0f, 0.0f, sp, 0.0f, 0.0f, 0.0f);
            rs_channel_retarget(ROW(p, SU_UG_ICON, k), 304.0f, 0.0f, sp, 0.0f, 0.0f, 0.0f);
            rs_channel_fade(ROW(p, SU_UG_ROW, k), 0xffffffffu, 0, 16.0f);
            rs_channel_fade(ROW(p, SU_UG_ICON, k), 0xffffffffu, 0, 16.0f);
        }
        return;
    case 1:
        if (moved) return;
        *state = 2;
        centre_on(cur, ROW(p, SU_UG_ROW, *sel), 248.0, 64.0, 248.0f, 64.0f);
        return;
    case 2: {
        if (in.pressed & 0x4000) {
            *st = -1;
            gs_play(1, 0x400);
            return;
        }
        const int32_t old = *sel;
        do *sel = (int32_t)((uint32_t)*sel + (uint32_t)in.rep_y + 3u) % 3;
        while (w[*sel].avail <= 0);
        if (*g_su.moved) {
            for (int32_t k = 0; k < 3; k++)
                if (w[k].avail > 0 && rs_channel_hit(ROW(p, SU_UG_ROW, k), in.cur_x - 16, in.cur_y - 16)) {
                    *sel = k;
                    break;
                }
        }
        if (old != *sel) {
            gs_play(3, 0x400);
            centre_on(cur, ROW(p, SU_UG_ROW, *sel), 248.0, 64.0, 248.0f, 64.0f);
        }
        if (!(in.pressed & 0x2000)) {
            if (!(in.pressed & 0x10000)) return;
            if (!rs_channel_hit(ROW(p, SU_UG_ROW, *sel), in.cur_x - 16, in.cur_y - 16)) return;
        }
        rchannel *note = NULL;
        if (w[*sel].level == 11) note = CH(p, SU_UG_MAX);
        else {
            const float c = wf32(floor((double)w[*sel].next));   /* 0x40e6c7 → _floor (qword arg), fstp dword */
            if (g_ps->emel < crt_ftol(c)) note = CH(p, SU_UG_POOR);
        }
        if (note) {
            *state = 3;
            gs_play(2, 0x400);
            *I32(p, SU_UG_TIMER) = 80;
            centre_on(note, ROW(p, SU_UG_ROW, *sel), 240.0, 56.0, 240.0f, 56.0f);
            rs_channel_fade(note, 0xffffffffu, 0, 64.0f);
            return;
        }
        *st = 1;
        *state = 4;
        gs_play(0, 0x400);
        for (int32_t k = 0; k < 3; k++) {
            rs_channel_fade(ROW(p, SU_UG_ROW, k), 0xff606060u, 0, 32.0f);
            rs_channel_fade(ROW(p, SU_UG_ICON, k), 0xff606060u, 0, 32.0f);
        }
        rs_channel_colors(ROW(p, SU_UG_ROW, *sel), 0xffffffffu, 0);
        rs_channel_colors(ROW(p, SU_UG_ICON, *sel), 0xffffffffu, 0);
        return;
    }
    case 3:
        if (moved) return;
        if (--*I32(p, SU_UG_TIMER) <= 0 || (in.pressed & 0x16000) || in.wheel != 0 || in.rep_y != 0 || *g_su.moved) {
            rs_channel_fade(CH(p, SU_UG_POOR), 0, 0, 32.0f);
            rs_channel_fade(CH(p, SU_UG_MAX), 0, 0, 32.0f);
            *state = 2;
        }
        return;
    case 4:
        if (!moved) *state = 5;
        return;
    case 5:
        if (moved) return;
        if (*st == 0) {
            *state = 0;
            for (int32_t k = 0; k < 3; k++) {
                rs_channel_fade(ROW(p, SU_UG_ROW, k), 0, 0, 32.0f);
                rs_channel_fade(ROW(p, SU_UG_ICON, k), 0, 0, 32.0f);
            }
        } else if (*st == 2) {
            for (int32_t k = 0; k < 3; k++) {
                rs_channel_fade(ROW(p, SU_UG_ROW, k), 0, 0, 16.0f);
                rs_channel_fade(ROW(p, SU_UG_ICON, k), 0, 0, 16.0f);
                rs_channel_fade(back, 0, 0, 16.0f);
            }
        }
        return;
    default:
        return;
    }
}

/* FUN_0040ed70 (thiscall, ret 4): the cursor's rect, 248 × 64 centred on the selected row: x = r.x − (248 − r.w) · 0.5,
 * y = r.y − 0.5 · (64 − r.h) (qword); EAX out */
float *sh_upgrade_rect(const void *p, float *out)
{
    const rchannel *r = CCH(p, SU_UG_ROW + 0xac * (uint32_t)*(const int32_t *)p);
    out[0] = wf32((long double)r->x - (248.0L - r->w) * 0.5L);
    out[1] = wf32((long double)r->y - 0.5L * (64.0L - r->h));
    out[2] = 248.0f;
    out[3] = 64.0f;
    return out;
}
