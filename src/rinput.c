/* rinput.c — the input poll. See rinput.h. x87: retail's float stores forced (f32), long double between them (the in-game
 * 24-bit precision rounds each operation alike); its constants the doubles of float values (hex literals). */
#define DIRECTINPUT_VERSION 0x0800
#include "rinput.h"
#include <dinput.h>
#include <math.h>
#include <string.h>
#include "crt.h"
#include "gmath.h"
#include "pacer.h"
#include "rgoxx.h"
#include "sysapi.h"

#define RIN_INPUTLOST ((HRESULT)0x8007001EL)      /* DIERR_INPUTLOST */
#define RIN_NOTACQUIRED ((HRESULT)0x8007000CL)    /* DIERR_NOTACQUIRED */

int32_t rinput_idx;
ginput rinput_slots[2];
static rin_dev s_dev[2];
static struct IDirectInputDevice8A *s_kbd, *s_mouse, *s_pad;
static uint8_t s_pad_on = 1, s_swap_btn, s_digital, s_mouse_fixed;
static int32_t s_org[2], s_half_w, s_client[2] = { 640, 480 }, s_wheel, s_bind[34], s_dz2;
static uint32_t s_dir_mem, s_ang_guard, s_dtap_n, s_dtap_max, s_press_t[17], s_rep_n;
static float s_dz, s_dz_scale, s_ang_tab[13];
/* PORT-DEBT(input-setup, stub, 0x4d0670): the devices' creation and the key config (0x4d3e60) are not ported — the port's
 * own build polls no device, binds nothing (retail's .data values otherwise) */
rinput_refs g_rinput = { &rinput_idx, rinput_slots, s_dev, &s_kbd, &s_mouse, &s_pad, &s_pad_on, s_org, &s_half_w, s_client, &s_wheel,
                         &s_swap_btn, s_bind, &s_dir_mem, &s_dz2, &s_dz, &s_dz_scale, &s_digital, s_ang_tab, &s_ang_guard,
                         &s_mouse_fixed, &s_dtap_n, &s_dtap_max, s_press_t, &s_rep_n };
#ifndef DE_GAME_YSF   /* Felghana: the poll itself (0x50dae0, 0x50da00) not yet */
rinput_calls g_rinput_calls = { input_devices, stick_angle };
#endif

const int8_t input_bind_base[3] = { 0, 20, 28 }, input_bind_n[3] = { 11, 8, 6 };
const uint8_t stick_oct[8] = { 2, 3, 1, 5, 4, 0xc, 8, 0xa };

static inline float f32(long double x) { volatile float v = (float)x; return v; }

#ifndef DE_GAME_YSF
/* FUN_004d3e40: fld the float, fsin (st0 at full precision) */
long double input_fsin(float x) { return x87_fsin(x); }
/* FUN_004d3e50: fld the float, fcos */
long double input_fcos(float x) { return x87_fcos(x); }

#endif
/* FUN_004d0890 / YSF_0050edf0: the mouse's DIMOUSESTATE; lost or not acquired: zeroed, Acquire, once more if that succeeds */
void input_mouse(void *buf)
{
    IDirectInputDevice8A *m = (IDirectInputDevice8A *)*g_rinput.mouse;
    const HRESULT hr = IDirectInputDevice8_GetDeviceState(m, 16, buf);
    if (hr >= 0 || (hr != RIN_INPUTLOST && hr != RIN_NOTACQUIRED)) return;
    memset(buf, 0, 16);                                   /* (four dword stores) */
    if (IDirectInputDevice8_Acquire(m) < 0) return;
    IDirectInputDevice8_GetDeviceState(m, 16, buf);
}

/* FUN_004d08e0 / YSF_0050ee40: the keyboard's 256 bytes alike */
void input_kbd(void *buf)
{
    IDirectInputDevice8A *k = (IDirectInputDevice8A *)*g_rinput.kbd;
    const HRESULT hr = IDirectInputDevice8_GetDeviceState(k, 0x100, buf);
    if (hr >= 0 || (hr != RIN_INPUTLOST && hr != RIN_NOTACQUIRED)) return;
    memset(buf, 0, 0x100);                                /* _memset 0x4f6a50 */
    if (IDirectInputDevice8_Acquire(k) < 0) return;
    IDirectInputDevice8_GetDeviceState(k, 0x100, buf);
}

/* FUN_004d0940 / YSF_0050eea0: the pad: Poll — lost: Acquire and Poll again, either failing returns (the state unread; other failures
 * read it anyway) —, then its DIJOYSTATE as the keyboard's (the device pointer re-read for each call) */
void input_pad(void *buf)
{
    IDirectInputDevice8A *p = (IDirectInputDevice8A *)*g_rinput.pad;
    HRESULT hr = IDirectInputDevice8_Poll(p);
    if (hr == RIN_INPUTLOST) {
        p = (IDirectInputDevice8A *)*g_rinput.pad;
        if (IDirectInputDevice8_Acquire(p) < 0) return;
        p = (IDirectInputDevice8A *)*g_rinput.pad;
        if (IDirectInputDevice8_Poll(p) < 0) return;
    }
    p = (IDirectInputDevice8A *)*g_rinput.pad;
    hr = IDirectInputDevice8_GetDeviceState(p, 0x50, buf);
    if (hr >= 0 || (hr != RIN_INPUTLOST && hr != RIN_NOTACQUIRED)) return;
    memset(buf, 0, 0x50);                                 /* _memset 0x4f6a50 */
    if (IDirectInputDevice8_Acquire(p) < 0) return;
    IDirectInputDevice8_GetDeviceState(p, 0x50, buf);
}

/* FUN_004d09d0 / YSF_0050ef30: the block zeroed, then the pad, the keyboard, the mouse (each present one) */
void input_devices(rin_dev *d)
{
    memset(d, 0, sizeof *d);                              /* _memset 0x4f6a50 */
    if (*g_rinput.pad) input_pad(&d->j_x);
    if (*g_rinput.kbd) input_kbd(d->key);
    if (*g_rinput.mouse) input_mouse(&d->m_x);
}

#ifndef DE_GAME_YSF
/* FUN_004d3f00 (cdecl; also from 0x4352c0): the magnitude — the table root (rgoxx.h) of (x·wx)² + (y·wy)², / 1024 —, the
 * angle atan2(−y, x) and its octant's dir; stored mag, angle, dir in that order */
void stick_angle(float *angle, float *mag, int32_t *dir, float x, float y, float wx, float wy)
{
    const float a = f32((long double)x * wx);
    const float b = f32((long double)y * wy);
    const float s = f32((long double)a * a + (long double)b * b);
    *mag = f32((long double)sqrt_tab(s) * 0x1p-10);                 /* .rdata 0x538c38 */
    const float t = f32(crt_atan2(-(long double)y, x));              /* _CIatan2 0x4fb33a */
    *angle = t;
    const float u = f32(((long double)t + 0x1.921fb6p+1 + 0x1.921fb6p-2) * 0x1.45f306p+0);   /* 0x5311f8 π, 0x52c098 π/8,
                                                                      * 0x538c30 4/π (doubles of floats) */
    const float f = f32(floor(u));                                   /* _floor 0x4fa5a0 */
    *dir = stick_oct[crt_ftol(f) & 7];
}

/* a byte of the device block at a retail offset: a 32-bit add, so a binding outside the block reads the memory around it
 * as retail's does */
static inline uint8_t at(const rin_dev *d, uint32_t off) { return *(const uint8_t *)((uintptr_t)d + off); }

/* the slot's buttons through the three binding sets (bit j of a set: its j-th binding): each held bit, its press edge
 * (not held at the previous poll); bit 0 from a key or a pad button also 0x2000, from the mouse (unless mouse_fixed)
 * 0x10000 — its edge 0x8000 —; bit 1 from the mouse 0x4000 */
static void buttons(const rin_dev *d, const ginput *prev, uint32_t *held_out, uint32_t *edge_out)
{
    const rinput_refs *r = &g_rinput;
    uint32_t held = 0, edge = 0;
    for (int32_t g = 0; g < 3; g++) {
        const int32_t n = input_bind_n[g];
        if (n <= 0) continue;
        const int32_t *p = &r->bind[input_bind_base[g]];
        for (int32_t j = 0; j < n; j++, p++) {
            const uint32_t k = (uint32_t)*p;
            if (k == 0xffffffffu) continue;
            uint8_t mouse = *r->mouse_fixed;
            uint32_t v = 0;
            if (k < 0x100) {
                v = d->key[k] & 0x80;
                mouse = 0;
            } else if (k >= 0x107) {
                if (*r->pad_on) {
                    v = at(d, k + 0x39) & 0x80;
                    mouse = 0;
                }
            } else if (k - 0x100 < 3) v = d->m_btn[k - 0x100] & 0x80;
            v = v >> 7 << (j & 31);
            held |= v;
            if (v && !(prev->held & v)) edge |= v;
            if (v == 1) {
                if (k - 0x100 > 6) {
                    held |= 0x2000;
                    edge |= (edge & 1) << 13;
                } else if (!mouse) {
                    held |= 0x10000;
                    edge |= (edge & 1) << 15;                  /* (0x8000: retail's) */
                }
            } else if (v == 2 && !mouse) {
                held |= 0x4000;
                edge |= (edge & 2) << 13;
            }
        }
    }
    *held_out = held;
    *edge_out = edge;
}

/* FUN_004d3fe0: the slot flipped; the devices polled into the slot's block; the cursor (GetCursorPos) from the client area
 * to 640×480 — x stretched 368/320 about half the screen's width —, the wheel's delta taken; the mouse's buttons 0 / 1
 * swapped (SM_SWAPBUTTON); the direction from the bound keys and the arrows, opposites to the newer one; the pad (when on):
 * the left stick, under the dead zone or zero the right one, under it zero, zero the hat as (cos, −sin)·1024 — keys idle,
 * a stick past the dead zone is scaled from its edge, its angle, magnitude and octant's dir (the hat's magnitude 1;
 * digital: none, magnitude 1) —; no angle: the dir's from the table; the buttons, mouse_fixed's mouse buttons, the double
 * tap (button 0x1000 released twice within dtap_max polls), button 0x1000, Escape as 0x10; the presses' time stamps; the
 * key repeat (beats on its 1st, 28th, then every 5th poll while anything is held): the held buttons, or the direction */
void input_poll(void)
{
    rinput_refs *r = &g_rinput;
    const int32_t old = *r->idx, ni = old ^ 1;
    *r->idx = ni;
    const ginput *prev = &r->slots[old];
    ginput *cur = &r->slots[ni];
    rin_dev *d = &r->dev[ni];
    g_rinput_calls.devices(d);
    g_sys.GetCursorPos(&cur->w[0]);                                  /* (its failure unchecked: the slot's old values) */
    const int32_t hw = *r->half_w;
    const int32_t qx = (int32_t)(((uint32_t)cur->cur_x - (uint32_t)r->org[0] - (uint32_t)hw) * 368u) / 320;
    cur->cur_x = (int32_t)(((uint32_t)qx + (uint32_t)hw) * 640u) / r->client[0];
    const int32_t qy = (int32_t)(((uint32_t)cur->cur_y - (uint32_t)r->org[1]) * 288u) / 240;
    cur->cur_y = (int32_t)((uint32_t)qy * 480u) / r->client[1];
    cur->wheel = *r->wheel;
    if (*r->swap_btn) {
        const uint8_t t = d->m_btn[0];
        d->m_btn[0] = d->m_btn[1];
        d->m_btn[1] = t;
    }
    *r->wheel = 0;

    const int32_t *bd = r->bind;
    uint32_t dir = 0;
    if (at(d, (uint32_t)bd[11])) dir |= 8;                          /* (the bound bytes non-zero, not bit 7) */
    if (at(d, (uint32_t)bd[12])) dir |= 1;
    if (at(d, (uint32_t)bd[13])) dir |= 2;
    if (at(d, (uint32_t)bd[14])) dir |= 4;
    if (at(d, (uint32_t)bd[15])) dir |= 0xa;
    if (at(d, (uint32_t)bd[16])) dir |= 0xc;
    if (at(d, (uint32_t)bd[17])) dir |= 3;
    if (at(d, (uint32_t)bd[18])) dir |= 5;
    if (d->key[200]) dir |= 8;                                      /* DIK_UP */
    if (d->key[208]) dir |= 1;                                      /* DIK_DOWN */
    if (d->key[203]) dir |= 2;                                      /* DIK_LEFT */
    if (d->key[205]) dir |= 4;                                      /* DIK_RIGHT */
    uint32_t mem = *r->dir_mem;
    if ((dir & 9) == 9) dir &= mem & 1 ? ~8u : ~1u;
    else {
        mem &= ~1u;
        if (dir & 8) mem |= 1;
    }
    if ((dir & 6) == 6) dir &= mem & 2 ? ~2u : ~4u;
    else {
        mem &= ~2u;
        if (dir & 2) mem |= 2;
    }
    float angle = 0x1.fffffep+127f;                                 /* .rdata 0x52f8d8 (FLT_MAX: none) */
    *r->dir_mem = mem;
    float mag = dir ? 1.0f : 0.0f;
    int32_t sx = 0, sy = 0;

    if (*r->pad_on && *r->pad) {
        uint32_t pov = d->j_pov[0];
        sx = d->j_x;
        uint8_t hat = 0;
        if (pov == 0xffffffffu) {
            pov = d->j_pov[1];
            if (pov == 0xffffffffu) {
                pov = d->j_pov[2];
                if (pov == 0xffffffffu) pov = d->j_pov[3];
            }
        }
        sy = d->j_y;
        const int32_t dz2 = *r->dz2;
        if ((int32_t)((uint32_t)sy * (uint32_t)sy + (uint32_t)sx * (uint32_t)sx) < dz2 || (!sx && !sy)) {
            sx = d->j_rx;
            sy = d->j_ry;
        }
        int try_hat;
        if ((int32_t)((uint32_t)sy * (uint32_t)sy + (uint32_t)sx * (uint32_t)sx) < dz2) {
            sx = sy = 0;
            try_hat = 1;
        } else try_hat = !sx && !sy;
        if (try_hat && pov != 0xffffffffu) {
            hat = 1;
            const float a = f32(0x1.921fb6p+0 - (long double)(int32_t)pov * 0x1.6e05a8p-13);   /* 0x52c0a8 π/2, 0x538c60
                                                                      * π/18000 (doubles of floats); fild: signed */
            sx = crt_ftol(input_fcos(a) * 1024.0);                  /* 0x538c20 */
            sy = crt_ftol(input_fsin(a) * -1024.0);                 /* 0x538c58 */
        }
        if (!dir && (sx | sy)) {
            const float fx = f32((long double)sx), fy = f32((long double)sy);
            const float D = *r->dz, S = *r->dz_scale;
            float xo = 0.0f, yo = 0.0f;
            /* x: 0 while D > |x| (fcom; unordered computes); y: 0 while |y| < D (fcomp, jp); past it S · (v ∓ D), stored:
             * a negative or unordered v D + v, else v − D */
            if (!(D > __builtin_fabsf(fx)))
                xo = f32((long double)S * f32(fx >= 0.0f ? (long double)fx - D : (long double)D + fx));
            if (!(__builtin_fabsf(fy) < D))
                yo = f32((long double)S * f32(fy >= 0.0f ? (long double)fy - D : (long double)D + fy));
            g_rinput_calls.stick(&angle, &mag, (int32_t *)&dir, fx, fy, xo, yo);
            if (hat) mag = 1.0f;
            if (*r->digital) {
                angle = 0x1.fffffep+127f;                           /* 0x52f8d8 */
                mag = 1.0f;
            }
        }
    }
    if (angle == 0x1.fffffep+127f) {                                /* (fcomp with the double 0x538c50; jp: unequal) */
        float *t = r->ang_tab;
        if (!(*r->ang_guard & 1)) {
            t[0] = 0.0f;
            *r->ang_guard |= 1;
            t[1] = -0x1.921fb6p+0f;                                 /* .rdata 0x531810 down −π/2 */
            t[2] = 0x1.921fb6p+1f;                                  /* 0x5312b4 left π */
            t[3] = -0x1.2d97c8p+1f;                                 /* 0x538c4c down-left −3π/4 */
            t[4] = 0.0f;
            t[5] = -0x1.921fb6p-1f;                                 /* 0x538c48 down-right −π/4 */
            t[6] = 0.0f;
            t[7] = 0.0f;
            t[8] = 0x1.921fb6p+0f;                                  /* 0x531608 up π/2 */
            t[9] = 0.0f;
            t[10] = 0x1.2d97c8p+1f;                                 /* 0x53155c up-left 3π/4 */
            t[11] = 0.0f;
            t[12] = 0x1.921fb6p-1f;                                 /* 0x5312b0 up-right π/4 */
        }
        angle = t[dir];
    }
    cur->angle = angle;
    cur->dir = dir;
    cur->mag = mag;
    cur->stick_x = sx;
    cur->stick_y = sy;

    uint32_t held, edge;
    buttons(d, prev, &held, &edge);
    if (*r->mouse_fixed) {
        if (d->m_btn[0]) {
            held |= 0x10000;
            if (!(prev->held & 0x10000)) edge |= 0x10000;
        }
        if (d->m_btn[1]) {
            held |= 0x4000;
            if (!(prev->held & 0x4000)) edge |= 0x4000;
        }
    }
    const uint32_t ph = prev->held, p1000 = ph & 0x1000;
    if (!p1000 && (cur->held & 0x1000)) {                           /* the slot's own (two polls back): released last poll */
        if (!(*r->dtap_n > *r->dtap_max)) edge |= 0x800;
        *r->dtap_n = 0;
    } else ++*r->dtap_n;
    const uint32_t k = (uint32_t)bd[19];
    if (k != 0xffffffffu && k < 0x107) {
        const uint8_t v = k < 0x100 ? d->key[k] : at(d, k + 0xc);  /* (the mouse's codes unclamped: 0x103.. read on) */
        if (v & 0x80) {
            held |= 0x1000;
            if (!p1000) edge |= 0x1000;
        }
    }
    if (d->key[1] & 0x80) {                                         /* DIK_ESCAPE */
        held |= 0x10;
        if (!(ph & 0x10)) edge |= 0x10;
    }
    cur->pressed = edge;
    cur->held = held;
    if (edge) {
        const uint32_t now = g_pacer->last_ms;                      /* 0x5e6514 */
        uint32_t e = edge, bit = 1, *t = r->press_t;
        do {
            if (e & bit) {
                e ^= bit;
                *t = now;
            }
            t++;
            bit = bit << 1 | bit >> 31;
        } while (e);
    }
    cur->repeat = 0;
    cur->rep_x = 0;
    cur->rep_y = 0;
    if (!dir && !held) {
        *r->rep_n = 0;
        return;
    }
    const uint32_t n = *r->rep_n + 1;
    *r->rep_n = n;
    if (n >= 0x21) *r->rep_n = 0x1c;
    else if (n != 1 && n != 0x1c) return;
    if (held) {
        cur->repeat = held;
        return;
    }
    if (dir & 2) cur->rep_x = -1;
    if (dir & 4) cur->rep_x = 1;
    if (dir & 1) cur->rep_y = 1;
    if (dir & 8) cur->rep_y = -1;
}

/* FUN_004d3bc0 (a window took the input: the current slot's direction, magnitude 0, buttons, repeat cleared; the cursor,
 * the stick and the angle kept) */
void input_clear(void)
{
    ginput *in = &g_rinput.slots[*g_rinput.idx];
    in->dir = 0;
    in->mag = 0.0f;
    in->pressed = 0;
    in->held = 0;
    in->repeat = 0;
    in->rep_x = 0;
    in->rep_y = 0;
}

/* FUN_004d3bf0 (the pacer fell behind): both devices' state and both input slots zeroed, the key repeat's count 0 */
void *input_lag_reset(void)
{
    memset(g_rinput.dev, 0, 2 * sizeof(rin_dev));
    void *r = memset(g_rinput.slots, 0, 2 * sizeof(ginput));
    *g_rinput.rep_n = 0;
    return r;
}
#endif
