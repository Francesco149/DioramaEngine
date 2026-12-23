/* gmitem.c — the status panel's pickers and set-up, its sliders' set-up, the item description bar's item.
 * See gmitem.h. x87: every float argument is retail's dword store of the expression (wf32); sums and products are long
 * double (retail's st at the thread's precision; the same control word under rhost); the .rdata constants are noted where
 * retail reads a qword (double) rather than a dword (float). */
#include "gmitem.h"
#include <stdio.h>
#include <string.h>
#include "crt.h"
#include "gscr_sys.h"
#include "gsound.h"
#include "pstats.h"
#include "rdevice.h"
#include "rterror.h"
#include "strutil.h"

static inline float wf32(long double x) { volatile float v = (float)x; return v; }
static inline int32_t add32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }
static inline rchannel *CH(void *o, uint32_t off) { return (rchannel *)((uint8_t *)o + off); }

#ifdef DE_GAME_YSF
#include "ysf/scene.h"
#define bgm_stop ybgm_stop
enum { ID_BACK = 11, ID_TITLE = 15, ID_QUIT = 16, PICK_TEX = 0x14, SLIDER_TEX = 0x13 };
mi_refs g_mi;
mi_calls g_mi_calls;
#else
enum { ID_BACK = 24, ID_TITLE = 28, ID_QUIT = 29, PICK_TEX = 0x17, SLIDER_TEX = 0x16 };
/* the port's own build: placeholders (rhost binds retail's) */
static int32_t s_moved, s_vol_music = 1024, s_vol_se = 1024, s_title_map;
static const int32_t s_row_uv[8][2];
static rflash s_flash;
static HWND s_hwnd;
static const char *const s_item_pic[1] = { "" };
mi_refs g_mi = { &s_moved, s_row_uv, &s_vol_music, &s_vol_se, &s_flash, &s_title_map, &s_hwnd, s_item_pic };
/* PORT-DEBT(mi-calls, stub, 0x4de640): the item picture's load 0x4de640 / release 0x4dc450 are not ported — the port's own
 * build loads nothing (and so throws on the first item shown: reviewer, wire a loader or keep the gate) */
static void no_pic_free(void *tex, int32_t list) { (void)tex; (void)list; }
static IDirect3DBaseTexture9 *no_pic_load(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c)
{
    (void)path; (void)fmt; (void)a; (void)b; (void)info; (void)c;
    return NULL;
}
mi_calls g_mi_calls = { PostMessageA, no_pic_free, no_pic_load };
#endif

/* ============================== the pickers ============================== */

/* the cursor centred on the choice: x − 0.5 × (70 − w), y − (22 − h) × 0.5 (.rdata 0x52eab0 70.0 / 0x52eab8 22.0 /
 * 0x52dab8 0.5, qwords), each stored as a float (y first); 70 × 22 (0x52d688 / 0x52d69c, dwords). Both 0x41abc0 and 0x41aea0
 * inline this */
static void pick_cursor(mi_picker *p)
{
    const rchannel *o = &p->opt[p->choice];
    const float y = wf32((long double)o->y - (22.0 - (long double)o->h) * 0.5);
    const float x = wf32((long double)o->x - 0.5 * (70.0 - (long double)o->w));
    rs_channel_rect(&p->cursor, x, y, 70.0f, 22.0f, 2, 0);
}

/* YSF_004d0510 / FUN_0041abc0 (thiscall, ret 0xC): a picker set up at (x, y) for the menu state id: the choice 1 (no); the frame 256 × 96
 * (texture 23; v 0..0.375 for 28, 0.375..0.75 for 29, else the uv kept), the options at (x + 56, y + 68) / (x + 136, y + 68)
 * 64 × 16, the cursor on the choice (blinking, rate 8); all four transparent (colours 0, 0). EAX: the last 0x4247c0's */
uint32_t rm_pick_reset(mi_picker *p, int32_t x, int32_t y, int32_t id)
{
    p->x = x;
    p->y = y;
    p->id = id;
    p->choice = 1;
    rs_channel_rect(&p->frame, (float)x, (float)y, 256.0f, 96.0f, 2, 0);   /* 0x52d5fc / 0x52ddd4 */
    rs_channel_mode(&p->frame, 0x24041);
    rs_channel_tex_id(&p->frame, PICK_TEX);
    if (id == ID_TITLE) rs_channel_uv(&p->frame, 0.0f, 0.0f, 1.0f, 0.375f);        /* 0x52eacc */
    else if (id == ID_QUIT) rs_channel_uv(&p->frame, 0.0f, 0.375f, 1.0f, 0.75f);  /* 0x52dd54 */
    const float oy = (float)add32(y, 68);
    rs_channel_rect(&p->opt[0], (float)add32(x, 56), oy, 64.0f, 16.0f, 2, 0);   /* 0x52d668 / 0x52ce58 */
    rs_channel_mode(&p->opt[0], 0x24041);
    rs_channel_tex_id(&p->opt[0], PICK_TEX);
    rs_channel_uv(&p->opt[0], 0.2734375f, 0.9375f, 0.5234375f, 1.0f);       /* 0x52eac4 / 0x52d67c / 0x52eac8 */
    rs_channel_rect(&p->opt[1], (float)add32(x, 136), oy, 64.0f, 16.0f, 2, 0);
    rs_channel_mode(&p->opt[1], 0x24041);
    rs_channel_tex_id(&p->opt[1], PICK_TEX);
    rs_channel_uv(&p->opt[1], 0.5234375f, 0.9375f, 0.7734375f, 1.0f);       /* 0x52eac0 */
    pick_cursor(p);
    rs_channel_mode(&p->cursor, 0x24041);
    rs_channel_tex_id(&p->cursor, PICK_TEX);
    rs_channel_uv(&p->cursor, 0.0f, 0.9140625f, 0.2734375f, 1.0f);          /* 0x52dcdc */
    rs_channel_blink(&p->cursor, 1, 8);
    rs_channel_colors(&p->frame, 0, 0);
    rs_channel_colors(&p->cursor, 0, 0);
    rs_channel_colors(&p->opt[0], 0, 0);
    return rs_channel_colors(&p->opt[1], 0, 0);
}

/* YSF_004d0850 / FUN_0041aea0 (thiscall, ret 0x38): a picker's step. The input cleared unless *st is its id. moved: any of its 4 channels
 * moving (0x424ee0 on each, in order). 0: on *st == id → 1, all four fade in (white, 64). 1: 0x4000: back to the panel (*st
 * 24, sound 1), all four fade out (0, 64), → 0. Else the choice flips on the repeat's x (any non-zero), a moved mouse over
 * an option takes it (0x424940 at the cursor − 16); a new choice: sound 3, the cursor on it; 0x2000 (or 0x10000 over the
 * choice): *st 24, sound 0, → 2, the choice fades to grey-specular — and "yes" (0): *st −1 (the menu closes); 28: the music
 * stopped (3000 ms) and Return to Title's fade (the flash's target 1, black, to the title's map with a zero entrance record);
 * 29: WM_CLOSE posted. 2: settled → 3, the choice fades white. 3: settled → 0, all four fade out */
void rm_pick_update(mi_picker *p, ginput in, int32_t *st)
{
    if (*st != p->id) memset(&in, 0, sizeof in);
    uint8_t moved = rs_channel_step(&p->frame) != 0;
    if (rs_channel_step(&p->cursor)) moved = 1;
    if (rs_channel_step(&p->opt[0])) moved = 1;
    if (rs_channel_step(&p->opt[1])) moved = 1;
    switch ((uint32_t)p->state) {
    case 0:
        if (*st == p->id) {
            p->state = 1;
            rs_channel_fade(&p->frame, 0xffffffffu, 0, 64.0f);   /* .rdata 0x52d668 */
            rs_channel_fade(&p->cursor, 0xffffffffu, 0, 64.0f);
            rs_channel_fade(&p->opt[0], 0xffffffffu, 0, 64.0f);
            rs_channel_fade(&p->opt[1], 0xffffffffu, 0, 64.0f);
        }
        return;
    case 1: {
        if (in.pressed & 0x4000) {
            *st = ID_BACK;
            gs_play(1, 0x400);
            rs_channel_fade(&p->frame, 0, 0, 64.0f);
            rs_channel_fade(&p->cursor, 0, 0, 64.0f);
            rs_channel_fade(&p->opt[0], 0, 0, 64.0f);
            rs_channel_fade(&p->opt[1], 0, 0, 64.0f);
            p->state = 0;
            return;
        }
        const int32_t old = p->choice;
        if (in.rep_x != 0) p->choice = add32(p->choice, 1) % 2;   /* signed: (−1 + 1) % 2 … as C */
        if (*g_mi.moved) {
            for (int32_t i = 0; i < 2; i++)
                if (rs_channel_hit(&p->opt[i], in.cur_x - 16, in.cur_y - 16)) {
                    p->choice = i;
                    break;
                }
        }
        if (old != p->choice) {
            gs_play(3, 0x400);
            pick_cursor(p);
        }
        if (!(in.pressed & 0x2000)) {
            if (!(in.pressed & 0x10000)) return;
            if (!rs_channel_hit(&p->opt[p->choice], in.cur_x - 16, in.cur_y - 16)) return;
        }
        *st = ID_BACK;
        gs_play(0, 0x400);
        p->state = 2;
        rs_channel_fade(&p->opt[p->choice], 0xffffffffu, 0x808080u, 64.0f);
        if (p->choice != 0) return;
        *st = -1;
        if (p->id == ID_TITLE) {
            const mi_refs *R = &g_mi;
            uint8_t rec[0x64];                    /* zeroed on the stack, then copied (rep movs 0x19 dwords) */
            bgm_stop(3000);                       /* 0x41b1e6 → 0x43d430 */
            R->flash->target = 1.0f;              /* 0x57962c */
            R->flash->rgb = 0;                    /* 0x579634 */
            R->flash->rgb2 = 0;                   /* 0x579638 */
            memset(rec, 0, sizeof rec);
            R->flash->pending_map = *R->title_map;   /* 0x57969c ← 0x577cdc */
            memcpy(R->flash->spawn, rec, sizeof rec);   /* 0x5796a0 */
        }
        if (p->id == ID_QUIT) g_mi_calls.post_close(*g_mi.hwnd, WM_CLOSE, 0, 0);
        return;
    }
    case 2:
        if (!moved) {
            p->state = 3;
            rs_channel_fade(&p->opt[p->choice], 0xffffffffu, 0, 64.0f);
        }
        return;
    case 3:
        if (!moved) {
            p->state = 0;
            rs_channel_fade(&p->frame, 0, 0, 64.0f);
            rs_channel_fade(&p->cursor, 0, 0, 64.0f);
            rs_channel_fade(&p->opt[0], 0, 0, 64.0f);
            rs_channel_fade(&p->opt[1], 0, 0, 64.0f);
        }
        return;
    default:
        return;
    }
}

/* ============================== the status panel's set-up ============================== */

/* YSF_004d0c40 / FUN_0041f220 (thiscall, ret 0x14): a slider set up: (x, y), value / max, its menu state id, not held; the knob 10 × 32 at
 * x + ftol(118 × value / max) (`fild; fidiv dword`, the product an int), the bar 128 × 32 at x (both texture 22, mode
 * 0x24041). EAX: the last 0x424880's */
uint32_t rm_slider_set(rm_slider *s, int32_t x, int32_t y, int32_t value, int32_t max, int32_t id)
{
    const float yf = (float)y;
    s->y = y;
    s->value = value;
    s->x = x;
    s->max = max;
    s->id = id;
    s->drag = 0;
    const int32_t kx = add32(crt_ftol((long double)(int32_t)(118u * (uint32_t)value) / (long double)max), x);
    rs_channel_rect(&s->knob, (float)kx, yf, 10.0f, 32.0f, 2, 0);   /* .rdata 0x52ec60 / 0x52d608 */
    rs_channel_mode(&s->knob, 0x24041);
    rs_channel_tex_id(&s->knob, SLIDER_TEX);
    rs_channel_rect(&s->bar, (float)x, yf, 128.0f, 32.0f, 2, 0);    /* 0x52da70 */
    rs_channel_mode(&s->bar, 0x24041);
    return rs_channel_tex_id(&s->bar, SLIDER_TEX);
}

#ifndef DE_GAME_YSF
/* FUN_0041b4e0 (thiscall): the status panel set up: state 0; the frame (96, 24) 512 × 416 (texture 21, v 0..0.8125); the 8
 * rows 256 × 32 (texture 22) at x 144 (row 3: 288; rows 4..7: 224), y 48 + 48 i (+8 from row 4), uv from .rdata 0x52ead0
 * (u x .. x + 256 of 512, v y .. y + 32 of 256); the cursor on the row (texture 22, uv (0, 0.875)..(0.5, 1), blinking 8;
 * row 3: 112 wide); the dialog 640 × 480 (uv 0.625 × 0.9375, colours 0 / grey specular); the sliders at (row x + 296, row y):
 * the music volume, the effects' volume, the brightness (gamma clamped to 0.5..2 → 0..1024, 512 at 1.0); the pickers at
 * (row 6 / 7 x, 188); the rows dimmed (0xff808080). EAX: the last 0x4247c0's (unread) */
void rm_status_reset(void *self)
{
    uint8_t *o = self;
    rchannel *frame = CH(o, MP_ST_FRAME), *cur = CH(o, MP_ST_CURSOR), *dlg = CH(o, MP_ST_DIALOG);
    rm_slider *sl = (rm_slider *)(o + MP_ST_SLIDER);
    *(int32_t *)(o + MP_ST_STATE) = 0;
    rs_channel_rect(frame, 96.0f, 24.0f, 512.0f, 416.0f, 2, 0);   /* .rdata 0x52ddd4 / 0x52dd24 / 0x52da98 / 0x52eb2c */
    rs_channel_mode(frame, 0x24041);
    rs_channel_tex_id(frame, 0x15);
    rs_channel_uv(frame, 0.0f, 0.0f, 1.0f, 0.8125f);              /* 0x52db54 */
    int32_t x = 144, y = 48;
    for (int32_t i = 0; i < 8; i++) {
        if (i == 3) x = 288;
        else if (i >= 4) {
            x = 224;
            if (i == 4) y = add32(y, 8);
        }
        rchannel *r = CH(o, MP_ST_ROW + 0xac * (uint32_t)i);
        rs_channel_mode(r, 0x24041);
        rs_channel_tex_id(r, 0x16);
        rs_channel_rect(r, (float)x, (float)y, 256.0f, 32.0f, 2, 0);   /* 0x52d5fc / 0x52d608 */
        const int32_t u = g_mi.row_uv[i][0], v = g_mi.row_uv[i][1];
        /* .rdata 0x52d060 (1/256), 0x52dd10 (1/512), qwords; stored as floats in retail's order: v1, u1, v0, u0 */
        const float v1 = wf32((long double)add32(v, 32) * 0.00390625);
        const float u1 = wf32((long double)add32(u, 256) * 0.001953125);
        const float v0 = wf32(0.00390625 * (long double)v);
        const float u0 = wf32(0.001953125 * (long double)u);
        rs_channel_uv(r, u0, v0, u1, v1);
        y = add32(y, 48);
    }
    const int32_t sel = *(const int32_t *)(o + MP_ST_SEL);
    const rchannel *r = CH(o, MP_ST_ROW + 0xac * (uint32_t)sel);
    rs_channel_rect(cur, r->x, r->y, r->w, r->h, 2, 0);
    rs_channel_mode(cur, 0x24041);
    rs_channel_tex_id(cur, 0x16);
    rs_channel_uv(cur, 0.0f, 0.875f, 0.5f, 1.0f);                 /* 0x52d5e8 / 0x52c64c */
    rs_channel_blink(cur, 1, 8);
    rs_channel_rect(cur, r->x, r->y, *(const int32_t *)(o + MP_ST_SEL) == 3 ? 112.0f : r->w, r->h, 2, 0);   /* 0x52eb28; the
                                           * height read before the row test; sel re-read */
    rs_channel_rect(dlg, 0.0f, 0.0f, 640.0f, 480.0f, 2, 0);       /* 0x52dd2c / 0x52d068 */
    rs_channel_mode(dlg, 0x24041);
    rs_channel_uv(dlg, 0.0f, 0.0f, 0.625f, 0.9375f);              /* 0x52dd28 / 0x52d67c */
    rs_channel_colors(dlg, 0, 0x808080u);
    const rchannel *r0 = CH(o, MP_ST_ROW), *r1 = CH(o, MP_ST_ROW + 0xac), *r2 = CH(o, MP_ST_ROW + 0x158);
    /* each: ftol(row y) first, then ftol(row x + 296.0) (.rdata 0x52eb20, qword) */
    {
        const int32_t sy = crt_ftol(r0->y);
        rm_slider_set(&sl[0], crt_ftol((long double)r0->x + 296.0), sy, *g_mi.vol_music, 1024, 25);
    }
    {
        const int32_t sy = crt_ftol(r1->y);
        rm_slider_set(&sl[1], crt_ftol((long double)r1->x + 296.0), sy, *g_mi.vol_se, 1024, 26);
    }
    /* the brightness: g < 0.5f (ordered) → 0.5f, else g (NaN kept); 2.0 < v (ordered, .rdata 0x52e900 qword) → 2.0f
     * (0x52eb18) and (v − 1) × 512 + 512; else 1.0 < v or unordered → the same; else 2 × ((v − 0.5) × 512) (0x52c080 1.0,
     * 0x52eb10 512.0, 0x52dab8 0.5: qwords) */
    {
        const float g = g_rd->cfg.gamma;
        long double v, b;
        if (!(g < 0.5f)) v = g;
        else v = 0.5f;
        if (2.0 < v) {
            v = 2.0f;
            b = (v - 1.0) * 512.0 + 512.0;
        } else if (!(1.0 >= v)) b = (v - 1.0) * 512.0 + 512.0;
        else b = 2.0 * ((v - 0.5) * 512.0);
        const int32_t gv = crt_ftol(b);
        const int32_t sy = crt_ftol(r2->y);
        rm_slider_set(&sl[2], crt_ftol((long double)r2->x + 296.0), sy, gv, 1024, 27);
    }
    rm_pick_reset((mi_picker *)(o + MP_ST_PICK_A), crt_ftol(CH(o, MP_ST_ROW + 0xac * 6)->x), 188, 28);
    rm_pick_reset((mi_picker *)(o + MP_ST_PICK_B), crt_ftol(CH(o, MP_ST_ROW + 0xac * 7)->x), 188, 29);
    for (int32_t i = 0; i < 8; i++) rs_channel_colors(CH(o, MP_ST_ROW + 0xac * (uint32_t)i), 0xff808080u, 0);
}

/* ============================== the item description bar ============================== */

/* FUN_00416f50 (thiscall, ret 4): the bar's item. −1: the price box fades to transparent white (0x00ffffff, 16). Else the
 * item's name (0x57dc08 + 184 × item) and description (+0x4C) each sprintf'd "%s" (.rdata 0x52cba0) into the bar and, when
 * it differs from the one last laid out, copied there and into the shown buffer and run through the text substitutions
 * 0x447270 (cap 0x20 / 0x200); the shown name the frame's text, the description the back channel's (both in the price box's
 * colour, +0x9E0). Overrides of the description (after the substitutions, unsubstituted): item 21 in Catastrophe mode
 * (0x57a014 > 0; .rdata 0x52e888), item 34 (0x52e818). The picture (.rdata 0x52e668[item]) reloaded when its name pointer
 * changed: the old texture released (0x4dc450), the new one loaded (0x4de640, format 23), a failure throws
 * RuntimeError(426, ".\\yoshi\\cMenuInfoCtrl.cpp", E_FAIL's text → the name); the price box's texture. Then the price box
 * fades in (white, 16). EAX: 0x4247e0's */
int32_t rm_infobar_item(rm_infobar *b, int32_t item)
{
    char *raw = (char *)b;
    if (item == -1) return (int32_t)rs_channel_fade(&b->box, 0xffffffu, 0, 16.0f);   /* .rdata 0x52ce58 */
    const char *it = (const char *)&g_ps_items[item];
    sprintf(raw + MI_BAR_NAME, "%s", it);
    if (strcmp(raw + MI_BAR_NAME_LAID, raw + MI_BAR_NAME) != 0) {
        strcpy(raw + MI_BAR_NAME_LAID, raw + MI_BAR_NAME);
        strcpy(raw + MI_BAR_NAME_SHOWN, raw + MI_BAR_NAME);
        str_subst_apply(raw + MI_BAR_NAME_SHOWN, 0x20);
    }
    rs_channel_text(&b->frame, raw + MI_BAR_NAME_SHOWN, b->box.diffuse);
    sprintf(raw + MI_BAR_TEXT, "%s", it + 0x4c);
    if (strcmp(raw + MI_BAR_TEXT_LAID, raw + MI_BAR_TEXT) != 0) {
        strcpy(raw + MI_BAR_TEXT_LAID, raw + MI_BAR_TEXT);
        strcpy(raw + MI_BAR_TEXT_SHOWN, raw + MI_BAR_TEXT);
        str_subst_apply(raw + MI_BAR_TEXT_SHOWN, 0x200);
    }
    if (*g_ps_catastrophe > 0 && item == 21)
        sprintf(raw + MI_BAR_TEXT_SHOWN,
                "Elixir imbued with Alma's breath.\nHeals all status effects.\nRaises magic gauge to maximum.");
    else if (item == 34)
        sprintf(raw + MI_BAR_TEXT_SHOWN, "Emel crystal that glows in rainbow\ncolors. Illuminates the dark and re-\nveals "
                                         "what the naked eye can't see.");
    rs_channel_text(&b->back, raw + MI_BAR_TEXT_SHOWN, b->box.diffuse);
    const char **pic = (const char **)(raw + MI_BAR_PIC);
    IDirect3DBaseTexture9 **tex = (IDirect3DBaseTexture9 **)(raw + MI_BAR_PIC_TEX);
    if (*pic != g_mi.item_pic[item]) {
        *pic = g_mi.item_pic[item];
        g_mi_calls.pic_free(*tex, 0);
        *tex = NULL;
        IDirect3DBaseTexture9 *t = g_mi_calls.pic_load(g_mi.item_pic[item], 0x17, 1, 0, NULL, 1);
        *tex = t;
        if (t == NULL) {
            char msg[300];
            rt_format(msg, 0x12c, (int32_t)0x80004005u, g_mi.item_pic[item], 0);   /* 0x417169 → 0x4c3f70 */
            rt_throw(426, ".\\yoshi\\cMenuInfoCtrl.cpp", msg);   /* 0x41718a → 0x4c4420, 0x4171ab → _CxxThrowException
                                                                  * (.rdata 0x52e7fc; throw info 0x54dbc0) */
        }
        rs_channel_tex(&b->box, t);
    }
    return (int32_t)rs_channel_fade(&b->box, 0xffffffffu, 0, 16.0f);
}
#endif
