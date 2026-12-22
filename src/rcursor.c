/* rcursor.c — the mouse cursor. See rcursor.h. x87: retail's float stores forced (f32), long double between them (the
 * in-game 24-bit precision rounds each operation alike); its constants the doubles of float values (hex literals). */
#include "rcursor.h"
#include <math.h>
#include <string.h>
#include <d3d9.h>
#include <d3dx9math.h>
#include "crt.h"
#include "gmath.h"
#include "gobj.h"
#include "gregion.h"
#include "pacer.h"
#include "rdevice.h"
#include "rfx.h"
#include "rflush.h"
#include "rinput.h"
#include "rsprite.h"
#include "rstate.h"
#include "rview.h"
#ifdef DE_GAME_YSF
#include "ysf/cursor.h"
#endif

#define DEV (g_rd->dev)
#define IMGTEX_MOUSE 8                    /* 0x578080 data\image\cursor.dds */

static void cb_draw(drawrec *r, uint32_t arg) { cursor_draw(r, (rcursor *)(uintptr_t)arg); }
static uint8_t s_whole, s_follow;
static int32_t s_busy_a, s_busy_b;
static gplayer *s_player;
/* the window's scale 0x434e80: gboot.c cursor_scale (app_init 0x40a320 / app.c call it). 0x434f10 (the clip rectangle +0x74
 * and its scaled bounds; a null rect → .rdata 0x52fd90) has no caller, code or data, in retail: dead */
rcursor rcursor_obj;
rcursor_refs g_rcursor = { &rinput_idx, rinput_slots, &s_whole, &s_follow, &s_busy_a, &s_busy_b, &s_player, cb_draw };

static const float cursor_uv[4] = { 0.0f, 0.0f, 0.5625f, 0.5625f };      /* .rdata 0x52fdb0 */

static inline float f32(long double x) { volatile float v = (float)x; return v; }

/* retail's unsigned dword → x87: fild as signed, + 2^32 (flt_52DD58) when the sign bit is set */
static inline long double fild_u32(uint32_t x)
{
    long double v = (int32_t)x;
    if ((int32_t)x < 0) v += 4294967296.0f;
    return v;
}

/* cdq; xor; sub — INT_MIN stays negative */
static inline int32_t iabs32(uint32_t d)
{
    const uint32_t m = (uint32_t)((int32_t)d >> 31);
    return (int32_t)((d ^ m) - m);
}

typedef struct rcursor_demo {             /* GoWndDemo's field the update reads */
    uint8_t unk_000[0x2c0];
    int32_t state;                        /* +0x2C0 1: the cursor hidden */
} rcursor_demo;

/* FUN_00434be0: fld the float, fcos (st0 at full precision) */
long double cursor_fcos(float x) { return x87_fcos(x); }
/* FUN_00434bd0: fld the float, fsin */
long double cursor_fsin(float x) { return x87_fsin(x); }

/* FUN_004c63e0: *v + d stored, then clamped: below 0 → 0, above 1 → 1 (1 when clamped; exactly 0 or 1, or NaN: 0) */
uint8_t add_clamp01(float *v, float d)
{
    const float n = f32((long double)*v + d);
    *v = n;
    if (0.0f > n) { *v = 0.0f; return 1; }
    if (1.0f < n) { *v = 1.0f; return 1; }
    return 0;
}

/* FUN_00434e50: the current input slot's stick — angle, magnitude, direction */
void cursor_stick(float angle, float mag, int32_t dir)
{
    ginput *in = &g_rcursor.in_slots[*g_rcursor.in_idx];
    in->angle = angle;
    in->mag = mag;
    in->dir = (uint32_t)dir;
}

/* FUN_00434d00 / YSF_00419de0 (the object folded in, as in its neighbours): the mouse clamped into [lo, hi] per axis (NaN anywhere: left), scaled (b), and floor(b) − 0.5 (rect) */
void cursor_place(rcursor *o)
{
    for (int k = 0; k < 2; k++) {
        if (o->lo[k] > o->m[k]) o->m[k] = o->lo[k];
        else if (o->hi[k] < o->m[k]) o->m[k] = o->hi[k];
        const float b = f32((long double)o->scale[k] * o->m[k]);
        o->b[k] = b;
        const float f = f32(floor(b));                                   /* _floor 0x4fa5a0 */
        o->rect[k] = f32((long double)f - 0.5);                          /* .rdata 0x52dab8 */
    }
}

#ifndef DE_GAME_YSF
/* the static constructor (the body at 0x434f80, entered by the CRT initializer FUN_00529930's tail jump; no IDA function): the
 * fades, angles and timers zero, the rect 40 × 40 (.rdata 0x52ddbc), the clip −48, −48, 736, 576 (.rdata 0x52fd90, copied
 * as dwords), its limits clip / scale (x87: fld; fdiv / fld; fadd; fdiv — the scale is still 0 at start-up: ±inf), the
 * mouse from the current input slot's cursor (fild), placed (0x434d00), menu 0. EAX o */
rcursor *cursor_ctor(rcursor *o)
{
    o->alpha2 = 0.0f;
    o->alpha = 0.0f;
    o->angle = 0.0f;
    o->angle_scr = 0.0f;
    o->idle = 0;
    o->spin = 0.0f;
    o->aim_t = 0;
    o->moved = 0;
    o->rect[2] = 40.0f;
    o->shown = 0;
    o->rect[3] = 40.0f;
    o->aim = 0;
    o->clip[0] = -48.0f;
    o->clip[1] = -48.0f;
    o->clip[2] = 736.0f;
    o->clip[3] = 576.0f;
    o->lo[0] = f32((long double)o->clip[0] / o->scale[0]);
    o->hi[0] = f32(((long double)o->clip[2] + o->clip[0]) / o->scale[0]);
    o->lo[1] = f32((long double)o->clip[1] / o->scale[1]);
    o->hi[1] = f32(((long double)o->clip[3] + o->clip[1]) / o->scale[1]);
    const ginput *in = &g_rcursor.in_slots[*g_rcursor.in_idx];
    o->m[0] = f32((long double)in->cur_x);
    o->m[1] = f32((long double)in->cur_y);
    cursor_place(o);
    o->menu = 0;
    return o;
}
#endif

/* the fade toward 1 (shown: colour opaque unless below 1) or 0 (colour 0 unless above 0), the colour then its alpha */
static void fade(float *a, uint32_t *color, int32_t up)
{
    if (up) {
        *color = 0xffffffffu;
        if (!(1.0f > *a)) return;
        add_clamp01(a, f32(0x1.99999ap-4 * (long double)g_pacer_cfg->step));   /* .rdata 0x52fde0 (0.1) */
    } else {
        *color = 0;
        if (!(0.0f < *a)) return;
        add_clamp01(a, f32((long double)g_pacer_cfg->step * -0x1.47ae14p-4));  /* .rdata 0x52fdd8 (−0.08) */
    }
    *color = rs_alpha_factor(*a);
}

/* the cursor's angles and the stick from it (the cursor not faded out) */
static void aim(rcursor *o, const ginput *in)
{
    const rcursor_refs *g = &g_rcursor;
    if (*g->whole) {
        const float dx = f32((long double)o->b[0] - 320.0), dy = f32((long double)o->b[1] - 216.0);   /* .rdata 0x52fd78,
                                                                                                       * 0x52fd80 */
        if ((long double)dx * dx + (long double)dy * dy > 0.0) o->angle = f32(crt_atan2(-(long double)dy, dx));
        if (*g->player) {
            const float ex = f32((long double)f32((long double)o->b[0] - o->scr[0]) * 0x1.99999ap+1);   /* .rdata 0x52fdd0
                                                                                                         * (3.2) */
            const float ey = f32((long double)f32((long double)o->b[1] - o->scr[1]) * 0x1.16a3b2p+2);   /* 0x52fdc8 (4.3537) */
            if ((long double)ex * ex + (long double)ey * ey > 0.0) o->angle_scr = f32(crt_atan2(-(long double)ey, ex));
        }
    }
    const float cx = f32((long double)o->b[0] - 320.0), cy = f32((long double)o->b[1] - 216.0);
    if (!(in->held & 0x1000)) {
        if (o->hold) o->hold--;
    } else o->hold = 3;
    const gplayer *pl = *g->player;
    if (!pl) return;
    float pt[3];
#ifdef DE_GAME_YSF
    g_ycursor_calls.subject(pl, pt);
#else
    gcam_subject(pl, pt);
#endif
    pt[1] = f32((long double)pt[1] - 2.0);                               /* .rdata 0x52e900 */
    D3DXVECTOR4 h;
    D3DXVec3Transform(&h, (const D3DXVECTOR3 *)pt, (const D3DXMATRIX *)&g_view->m880);
    const float rw = f32(1.0L / (long double)h.w);
    h.w = rw;
    h.x = f32((long double)rw * h.x);
    h.y = f32((long double)rw * h.y);
    h.z = f32((long double)rw * h.z);
    if (__builtin_isnan((double)h.x) || __builtin_isnan((double)h.y) || __builtin_isnan((double)h.z)) return;   /* _isnan
                                                                                                         * 0x4fb760 */
    const float qx = f32(fild_u32((uint32_t)g_rd->cfg.bb_width) * o->b[0] / 640.0);    /* 0x5da338; .rdata 0x52dd48 */
    const float qy = f32(fild_u32((uint32_t)g_rd->cfg.bb_height) * o->b[1] / 480.0);   /* 0x5da33c; .rdata 0x52d038 */
    const float ddx = f32((long double)h.x - qx), ddy = f32((long double)h.y - qy);
    const float s = f32((long double)ddx * ddx + (long double)ddy * ddy);
    if (0.0f != s) {                      /* 0x43581b jnp: unordered turns too */
        const float a = f32(crt_atan2(ddy, -(long double)ddx));
        o->spin = a;
        if (o->color) o->angle = a;
    }
    if (0x1p-2f > s) o->hold = 0;                                        /* .rdata 0x52d66c */
    if (!o->hold) return;
    float ang, mag;
    int32_t dir;
    stick_angle(&ang, &mag, &dir, f32((long double)cx * 0x1.99999ap+1), f32((long double)cy * 0x1.16a3b2p+2),
                0x1.ae147ap+0f, 0x1.0cccccp+1f);                         /* .rdata 0x52fdc0 (1.68), 0x52fdc4 (2.1) */
    cursor_stick(o->angle, 1.0f, dir);
}

/* FUN_004352c0 / YSF_004194c0: the flags (menu: a GoWndZzz / GoWndDialog / GoWndShop2 / GoWndMain2; busy: 0x5a1d38 + 0x5a1d3c or a
 * GoWndText); a whole sub-step: the mouse placed (0x434d00) — moved over 1 pixel: shown with a menu, steering with a menu or
 * button 0x1000; still: a direction stops the steering —; the idle count (to 62: hidden) from the first stick / button
 * input; the steering shows it; the demo window's state 1 hides it; button 0x1000 (no menu, not busy) the second fade (37
 * updates); the spin; the fades; not faded out: the angles and the stick (aim); the record on layer 13 (key 0x02000000)
 * while a colour is set and the sub-step draws */
void cursor_update(rcursor *o)
{
    const rcursor_refs *g = &g_rcursor;
    const gpool *pool = g_gobj.pool;
    const ginput *in = &g->in_slots[*g->in_idx];
    o->menu = 0;
    if (pool[GP_WNDZZZ].n | pool[GP_WNDDIALOG].n | pool[GP_WNDSHOP2].n | pool[GP_WNDMAIN2].n) o->menu = 1;
    o->busy = 0;
    if (((uint32_t)*g->busy_a + (uint32_t)*g->busy_b) != 0 || pool[GP_WNDTEXT].n) o->busy = 1;
    if (*g->whole) {
        o->m[0] = f32(in->cur_x);
        o->m[1] = f32(in->cur_y);
        cursor_place(o);
        if (iabs32((uint32_t)in->cur_x - (uint32_t)o->last[0]) > 1 || iabs32((uint32_t)in->cur_y - (uint32_t)o->last[1]) > 1) {
            if (o->menu) {
                o->shown = 1;
                o->mouse = 1;
            } else if (in->held & 0x1000) o->mouse = 1;
            o->moved = 1;
        } else {
            if (in->dir) o->mouse = 0;
            o->moved = 0;
        }
        o->last[0] = in->cur_x;
        o->last[1] = in->cur_y;
    }
    if (!o->idle) {
        if (in->dir || in->mag != 0.0f || (in->held & 0xfffeffffu)) o->idle = 1;   /* 0x4353a9 jp: an unordered mag too */
    } else if (o->idle > 0x3d) o->shown = 0;
    else o->idle++;
    if (o->mouse && !o->shown) {
        o->shown = 1;
        o->idle = 0;
    }
    const rcursor_demo *demo = (const rcursor_demo *)pool[GP_WNDDEMO].live[0];       /* 0x559fa4 */
    if (demo && demo->state == 1) o->shown = 0;
    if (!o->menu && !o->busy && (in->held & 0x1000)) {
        o->aim = 1;
        o->aim_t = 0;
    } else if (o->aim_t > 0x24) o->aim = 0;
    else o->aim_t++;
    const float d = f32((long double)g_pacer_cfg->step * 0x1.99999ap-4);
    o->spin = f32((long double)d + o->spin);
    fade(&o->alpha, &o->color, o->shown && (o->menu || !o->busy));
    fade(&o->alpha2, &o->color2, o->aim);
    if (o->alpha != 0.0f) aim(o, in);     /* 0x4355cb jnp: unordered aims */
    if (!(o->color | o->color2) || !*g->follow) return;
    drawrec_cb *r = draw_alloc(13, 0, 0x24);
    if (!r) return;
    r->h.key0 = 0x02000000;
    r->h.key1 = 0;
    r->fn = g->cb_draw;
    r->arg = (uint32_t)(uintptr_t)o;
}

/* FUN_00435040 / YSF_00419ee0: with a colour, the quad (rs_quad over rect: its colour and uv) re-cornered — no menu and a player: a 23-pixel
 * square turned by angle_scr − π/4 (−15 .. 8 along its axes about rect's x, y); else upright, x − 15 .. x + 8 with corners 1
 * / 2 swapped against the uv's order (the texture transposed) —, mapped to the back buffer (0x4d9460), squared on a wide
 * screen (x moved by half the width − height, the width the height); render mode 0x41, image texture 8, a strip in VB 5 */
void cursor_draw(drawrec *r, rcursor *o)
{
    (void)r;
    const uint32_t col = o->color;
    if (!col) return;
    rtlvert1 v[4];
    rs_quad(v, o->rect, col, cursor_uv, 0, 0);
    const long double px = o->rect[0], py = o->rect[1];
    if (!o->menu && *g_rcursor.player) {
        const float t = f32((long double)o->angle_scr - 0x1.921fb6p-1);  /* .rdata 0x52fda8 (π/4) */
        const float c = f32(cursor_fcos(t));
        const float s = f32(cursor_fsin(t));
        const long double ms = (long double)s * -15.0, mc = (long double)c * -15.0;   /* .rdata 0x52fda0 */
        const long double c8 = (long double)c * 8.0, s8 = 8.0 * (long double)s;      /* .rdata 0x52dad0 */
        const long double a0 = px + ms, b0 = py + mc, a1 = px + s8, b1 = py + c8;
        v[0].x = f32(a0 - mc);
        v[0].y = f32(b0 + ms);
        v[1].x = f32(a0 - c8);
        v[1].y = f32(b0 + s8);
        v[2].x = f32(a1 - mc);
        v[2].y = f32(ms + b1);
        v[3].x = f32(a1 - c8);
        v[3].y = f32(s8 + b1);
    } else {
        const float x0 = f32(px - 15.0), y0 = f32(py - 15.0);           /* .rdata 0x52bf50 */
        const float y1 = f32(py + 8.0), x1 = f32(8.0 + px);
        v[0].x = x0;
        v[0].y = y0;
        v[1].x = x0;
        v[1].y = y1;
        v[2].x = x1;
        v[3].x = x1;
        v[2].y = y0;
        v[3].y = y1;
    }
    rs_screen_scale(4, &v[0].x, sizeof *v);
    if (rs_aspect_x(0) != 1.0) {          /* 0x4351be jnp: unordered too */
        const float w = f32((long double)v[2].x - v[0].x);
        const float h = f32((long double)v[1].y - v[0].y);
        const long double d = ((long double)w - h) * 0.5;               /* .rdata 0x52dab8 */
        v[0].x = f32((long double)v[0].x + d);
        v[1].x = f32(d + v[1].x);
        v[2].x = f32((long double)h + v[0].x);
        v[3].x = f32((long double)h + v[1].x);
    }
    if (g_rs->mode != 0x41u) rs_select(0x41u);
    IDirect3DBaseTexture9 *tex = g_imgtex[IMGTEX_MOUSE];
    if (g_rs->tex[0] != (uint32_t)(uintptr_t)tex) {
        g_rs->tex[0] = (uint32_t)(uintptr_t)tex;
        IDirect3DDevice9_SetTexture(DEV, 0, tex);
    }
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    uint32_t start = 0;                   /* var_74: retail's is never written before the lock (stale stack) */
    void *dst = d3dvbuf_lock_ring(vb, 4, &start, 28 * vb->pos, 0x70);
    if (!dst) return;
    memcpy(dst, v, 0x70);
    d3dvbuf_unlock(vb);
    IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
}
