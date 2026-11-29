/* gboss8a.c — GoBoss8 (the Ark): its parts' AI 0x48b190, the signed random 0x429240, its fsin / fcos thunks. See
 * gboss8a.h. x87 (in-game CW 0x7f, 24-bit): each retail `fstp dword` forced (xf32); values kept on the x87 stack long
 * double; the seven constants retail keeps on the x87 stack across the parts' loop (0.5, 100, 10, 0.0005, 2, 1 and a 0) are
 * literals here; the qword constants are exact floats (.rdata VA beside). Compares as retail orders them (`fcom a; test ah,
 * 44h; jp` = enter only when equal, `test ah, 5; jp` = enter only when a < b, `test ah, 41h; jp` = a ≤ b, `test ah, 41h;
 * jnz` = a > b, `test ah, 1; jnz` = a ≥ b, `test ah, 5; jnp` = enter unless a < b (NaN enters)). The four fsin / fcos
 * calls retail makes per ring light and drops (0x48c897..) have no effect and are not made. The /GS cookie and the SEH
 * frame (the GoXx constructor's catch, 0x403a60) are not ported. */
#include "gboss8a.h"
#include <string.h>
#include "crandom.h"
#include "gboss1.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "genemy_d.h"
#include "gload.h"
#include "gmath.h"
#include "gobj.h"
#include "gscript.h"
#include "gsound.h"
#include "gxx.h"
#include "gxxnew.h"
#include "pacer.h"
#include "pstats.h"
#include "rgoxx.h"
#include "retail_data.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define F32(p, off) (*(float *)(void *)((uint8_t *)(p) + (off)))
#define I32(p, off) (*(int32_t *)(void *)((uint8_t *)(p) + (off)))
#define U32(p, off) (*(uint32_t *)(void *)((uint8_t *)(p) + (off)))
#define U8(p, off) (*(uint8_t *)((uint8_t *)(p) + (off)))
#define PTR(p, off) (*(uint8_t **)(void *)((uint8_t *)(p) + (off)))

#define PI_F 0x1.921fb6p+1                /* qword 0x5311f8: (double)(float)π */
#define HALF_PI_F 0x1.921fb6p+0           /* qword 0x52c0a8: (double)(float)(π / 2) */
#define DEG_F 0x1.1df46ap-6               /* qword 0x52c010: (double)(float)(π / 180) */

static struct gplayer *s_players[3];
static int32_t s_difficulty, s_flag256, s_ta_on, s_ta_run;
static float s_frame[16], s_light_frames[64 * 16], s_at181[3];
static void *s_fx102, *s_fx181, *s_light_fx[64], *s_ring_fx[64];
static uint32_t s_guard;
RETAIL_STATIC(0x568060, uint8_t, s_light_rec, [0x4c]) = { [0x0c] = 0x00, 0x00, 0x80, 0x3f, 0x00, 0x00, 0x80, 0x3f,
                                                          0x00, 0x00, 0x40, 0x3f };   /* (0, 0, 0, 1, 1, 0.75, 0 …) */
bs8a_refs g_bs8a = { s_players, &s_difficulty, &s_flag256, &s_ta_on, &s_ta_run, s_frame, &s_fx102, &s_fx181, s_light_fx,
                     s_ring_fx, s_light_frames, &s_guard, s_at181, s_light_rec };
bs8a_calls g_bs8a_calls = { fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn, xx_projectile, xx_projectile,
                            bgm_play, script_start };

RETAIL_STATIC(0x5680b0, const float, s_home11, [22][3]) = {
    { 45.0f, 22.5f, -7.0f }, { 47.0f, 13.5f, 9.0f }, { -31.0f, 4.5f, -37.0f }, { -31.0f, -4.5f, -27.0f }, { 9.0f, -9.0f, 45.0f },
    { 31.0f, -13.5f, -27.0f }, { 45.0f, -13.5f, -9.0f }, { 33.0f, -18.0f, 37.0f }, { 41.0f, -18.0f, 3.0f }, { -9.0f, -18.0f, 45.0f },
    { -45.0f, -22.5f, 9.0f }, { -33.0f, -27.0f, 27.0f }, { 33.0f, -27.0f, 29.0f }, { -45.0f, -31.5f, -9.0f },
    { 43.0f, -31.5f, -3.0f }, { 13.0f, -45.0f, 45.0f }, { -3.0f, -49.5f, 41.0f }, { -45.0f, -58.5f, 9.0f },
    { 3.0f, -63.0f, 41.0f }, { -41.0f, -63.0f, -3.0f }, { -27.0f, -63.0f, -33.0f }, { 37.0f, -72.0f, -33.0f } };
RETAIL_STATIC(0x5681b8, const float, s_home7, [4][3]) = { { 10.0f, 40.0f, 0.0f }, { -10.0f, 40.0f, 0.0f }, { 0.0f, 40.0f, 10.0f },
                                                          { 0.0f, 40.0f, -10.0f } };
RETAIL_STATIC(0x532bf0, const float, s_ring_deg, [24]) = { 0.0f, 15.0f, 75.0f, 120.0f, 135.0f, 165.0f, 225.0f, 240.0f, 285.0f, 345.0f,
                                                           -1.0f, 0.0f, 30.0f, 120.0f, 195.0f, 240.0f, 255.0f, 300.0f, -1.0f, 0.0f,
                                                           90.0f, 180.0f, 270.0f, -1.0f };   /* three rings, −1 ends each */
RETAIL_STATIC(0x533270, const int32_t, s_ring_fx_id, [3]) = { 108, 106, 107 };
RETAIL_STATIC(0x53327c, const float, s_wait11, [3]) = { 200.0f, 125.0f, 50.0f };   /* by difficulty */
RETAIL_STATIC(0x533294, const float, s_wait7, [3]) = { 400.0f, 280.0f, 160.0f };
static const float s_zero3[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537390 */
static const float s_ones3[3] = { 1.0f, 1.0f, 1.0f };   /* .rdata 0x537380 */

static float dt(void) { return g_pacer_cfg->step; }    /* 0x56a030 */
static uint8_t *player(void) { return (uint8_t *)g_bs8a.players[0]; }

/* FUN_00487aa0 / FUN_00487ab0: fld the float; fsin / fcos (stdcall, retn 4; st0) */
long double boss8a_fsin(float x) { return x87_fsin(x); }
long double boss8a_fcos(float x) { return x87_fcos(x); }

/* FUN_00429240: a × ((r >> 17) − ((r >> 2) & 0x7FFF)) / 32767 (0x429050's draw; qword 0x52f8e0; the result a float in st0) */
float boss8a_rand_sym_v(float a, int32_t *eax)
{
    const uint32_t r = random_u32();
    const int32_t v = (int32_t)((r >> 17) - ((r >> 2) & 0x7fffu));
    *eax = v;
    return xf32((long double)v * 0x1.0002p-15 * a);
}
float boss8a_rand_sym(float a) { int32_t v; return boss8a_rand_sym_v(a, &v); }

/* the Ark's stats again (kind 12) and its HP copies: the core (part 33) HP = max, +0xE0 = the Ark's − less, +0xEC..F4 0 */
static void stats12(uint8_t *o, long double less)
{
    stats_by_kind(12, (pstats *)(void *)(o + 0xd4));                     /* 0x446af0 */
    const float hp = F32(o, 0xd4);
    uint8_t *core = PTR(o, 0x21fc);
    F32(o, 0xd8) = hp;
    F32(o, 0x28b4) = hp;
    F32(o, 0x28b8) = hp;
    F32(core, 0xd4) = hp;
    F32(core, 0xd8) = F32(core, 0xd4);
    F32(core, 0xe0) = xf32((long double)F32(o, 0xe0) - less);
    F32(core, 0xec) = 0.0f;
    F32(core, 0xf0) = 0.0f;
    F32(core, 0xf4) = 0.0f;
}

/* the player − part i's position (each a float) */
static void to_player(const uint8_t *o, int i, float *d)
{
    const uint8_t *p = player(), *at = o + 0x190 + 64 * i;
    d[0] = xf32((long double)F32(p, 0x50) - F32(at, 0));
    d[1] = xf32((long double)F32(p, 0x54) - F32(at, 4));
    d[2] = xf32((long double)F32(p, 0x58) - F32(at, 8));
}
/* within 10 of part i (the squared distance a float, < 100) and the player alive (1 ≤ hp) */
static int near_alive(const uint8_t *o, int i)
{
    float d[3];
    to_player(o, i, d);
    const float d2 = xf32(((long double)d[0] * d[0] + (long double)d[1] * d[1]) + (long double)d[2] * d[2]);
    if (!(d2 < 100.0f)) return -1;                                      /* test ah, 5; jp */
    return 1.0f <= F32(player(), 0xd8);                                 /* test ah, 41h; jp */
}

/* part 0, phase 2: the core's dance (+0x2C74) */
static void core_dance(uint8_t *o)
{
    switch (I32(o, 0x2c74)) {
    case 0:
        I32(o, 0x2c74) = 1;
        U32(PTR(o, 0x21fc), 0xa0) |= 0x80u;
        stats12(o, 50.0L);                                              /* qword 0x52fbe0 */
        return;
    case 1:
        if (F32(o, 0x2c80) == F32(o, 0x2c7c)) I32(o, 0x2c74) = 2;      /* fucompp */
        return;
    case 2:
        if ((3.0f == F32(o, 0x2c7c) || 5.0f == F32(o, 0x2c7c)) && 1.0f <= F32(player(), 0xd8)) {
            const float pos[3] = { 0.0f, xf32((long double)F32(o, 0x2c7c) - 0x1.e8f5c2p+1), 0.0f };   /* qword 0x533248 3.82 */
            g_bs8a_calls.fx94(94, pos, s_zero3, s_ones3, 0, 1, o + 0xd4, 0.0f, 1.0f, -1, 0, -1);
            F32(o, 0x2c90) = 100.0f;
            U8(o, 0x2c8c) = 1;
            gs_play(140, 0x400);
        }
        F32(o, 0x2c84) = 0.0f;
        I32(o, 0x2c74) = 3;
        return;
    case 3: {
        I32(o, 0x2c74) = 5;
        if (!(4.0f == F32(o, 0x2c7c) || 2.0f == F32(o, 0x2c7c))) return;
        if (!(1.0f <= F32(player(), 0xd8))) return;
        I32(o, 0x2c74) = 4;
        const uint32_t r = random_u32() & 3u;
        F32(o, 0x2a18) = 0.0f;
        if (r == 0) F32(o, 0x2a18) = 0.005f;                            /* 0x5310bc */
        else if (r == 1) F32(o, 0x2a18) = -0.005f;                      /* 0x531504 */
        F32(o, 0x2c84) = 0.0f;
        F32(o, 0x2c88) = 310.0f;
        float snd[3];
        snd[0] = xf32(boss8a_fsin(xf32((long double)F32(o, 0x2908) - PI_F)) * 7.0L);   /* qword 0x52d6b0 */
        snd[1] = xf32((long double)F32(o, 0x2c7c) - 0x1.266666p+1);     /* qword 0x533218 2.3 */
        snd[2] = xf32(boss8a_fcos(xf32((long double)F32(o, 0x2908) - PI_F)) * 7.0L);
        void *fx = g_bs8a_calls.fx102(102, s_zero3, s_zero3, s_ones3, 0, 1, o + 0xd4, 0.0f, 1.0f, -1, 0, -1);
        *g_bs8a.fx102 = fx;
        fx_attach(fx, g_bs8a.frame, s_zero3, s_zero3, s_ones3, 1);      /* 0x4283c0 (no NULL test) */
        if (!(*g_bs8a.guard & 1u)) {
            *g_bs8a.guard |= 1u;
            g_bs8a.at181[0] = 0.0f;
            g_bs8a.at181[1] = 0.0f;
            g_bs8a.at181[2] = -0.75f;                                   /* 0x52fd60 */
        }
        fx = g_bs8a_calls.fx181(181, s_zero3, s_zero3, s_ones3, 0, 1, o + 0xd4, 0.0f, 1.0f, -1, 0, -1);
        *g_bs8a.fx181 = fx;
        fx_attach(fx, g_bs8a.frame, g_bs8a.at181, s_zero3, s_ones3, 1);
        gs_play_at(141, snd);
        F32(o, 0x2c94) = 300.0f;
        U8(o, 0x2c8c) = 1;
        float at[3];
        at[0] = xf32(boss8a_fsin(xf32((long double)F32(o, 0x2908) - PI_F)) * 8.5L);   /* qword 0x5332a8 */
        at[1] = xf32((long double)F32(o, 0x2c7c) - 0x1.266666p+1);
        at[2] = xf32(boss8a_fcos(xf32((long double)F32(o, 0x2908) - PI_F)) * 8.5L);
        void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);             /* 0x403680 */
        gxx *x = slot ? xx_new(slot) : 0;                                /* 0x4a12e0 */
        if (x) {
            if (!(*g_bs8a.guard & 2u)) {
                uint8_t *L = g_bs8a.light_rec;
                *g_bs8a.guard |= 2u;
                F32(L, 0x24) = 8.0f;
                I32(L, 0x3c) = 25;
                I32(L, 0x40) = 80;
                F32(L, 0x28) = 9.0f;
                I32(L, 0x44) = 1;
                F32(L, 0x34) = 9.0f;
                I32(L, 0x48) = 0;
                F32(L, 0x2c) = 8.0f;
                F32(L, 0x30) = 8.0f;
                F32(L, 0x38) = 8.0f;
            }
            memcpy(x->pos, at, 12);
            xx_light_init(x, g_bs8a.light_rec);                          /* 0x4a1ec0 */
        }
        return;
    }
    case 4: {
        const float t = xf32((long double)dt() + F32(o, 0x2c84));
        F32(o, 0x2c84) = t;
        if (F32(o, 0x2c88) < t) I32(o, 0x2c74) = 5;
        return;
    }
    case 5: {
        const float t = xf32((long double)dt() + F32(o, 0x2c84));
        F32(o, 0x2c84) = t;
        if (!(F32(o, 0x2c88) < t)) return;
        F32(o, 0x2a18) = xf32((long double)(int32_t)((random_u32() & 15u) - 8u) * 0x1.47ae14p-7);   /* qword 0x531588 */
        gs_play(146, 0x400);
        const float lv = F32(o, 0x2c7c);
        if (0.0f == lv || -4.0f == lv) {
            U8(o, 0x2bc8) = 0;
            F32(o, 0x2c80) = 3.0f;
            I32(o, 0x2c74) = 1;
            F32(o, 0x2c88) = 120.0f;
        } else if (3.0f == lv) {
            U8(o, 0x2bc8) = 1;
            F32(o, 0x2c80) = 4.0f;
            F32(o, 0x2c88) = 200.0f;
            I32(o, 0x2c74) = 1;
            F32(o, 0x2a18) = 0.0f;
        } else if (4.0f == lv) {
            U8(o, 0x2bc8) = 1;
            F32(o, 0x2c80) = 5.0f;
            F32(o, 0x2c88) = 120.0f;
            I32(o, 0x2c74) = 1;
            F32(o, 0x2a18) = 0.0f;
        } else if (5.0f == lv) {
            U8(o, 0x2bc8) = 0;
            F32(o, 0x2c80) = 2.0f;
            F32(o, 0x2c88) = 120.0f;
            I32(o, 0x2c74) = 1;
            F32(o, 0x2a18) = 0.0f;
        } else if (2.0f == lv) {
            U8(o, 0x2bc8) = 1;
            F32(o, 0x2c80) = -4.0f;
            F32(o, 0x2c88) = 300.0f;
            I32(o, 0x2c74) = 1;
        }
        return;
    }
    default: return;
    }
}

/* re-armed: HP 10 (the part's +0xD4 / +0xD8 / +0xE0 and the Ark's +0x2200 / +0x2204 + 0x34i), hittable (+0xA0 |= 0x80) */
static void rearm(uint8_t *o, int i)
{
    uint8_t *p = PTR(o, 0x2178 + 4 * i);
    I32(o, 0x2aa0 + 4 * i) = 0;
    F32(p, 0xe0) = 10.0f;
    F32(o, 0x2200 + 0x34 * i) = 10.0f;
    F32(o, 0x2204 + 0x34 * i) = 10.0f;
    F32(PTR(o, 0x2178 + 4 * i), 0xd4) = 10.0f;
    F32(PTR(o, 0x2178 + 4 * i), 0xd8) = 10.0f;
    U32(PTR(o, 0x2178 + 4 * i), 0xa0) |= 0x80u;
}

/* parts 7..10: the beam turrets */
static void turret(uint8_t *o, int i)
{
    float *S = &F32(o, 0x3004 + 4 * i), *U = &F32(o, 0x2ff4 + 4 * i);
    const float t = xf32((long double)dt() + F32(o, 0x3084 + 4 * i));
    F32(o, 0x3084 + 4 * i) = t;
    if (I32(o, 0x2aa0 + 4 * i) == 1) {
        if (0.0f == F32(o, 0x2b28 + 4 * i) && I32(o, 0x28f8) != 5) {
            *S = 0.0f;
            F32(o, 0x3074 + 4 * i) = xf32((long double)boss8a_rand_sym(0.0005f) + 0x1.0624dep-10);   /* qword 0x532a38 */
            I32(o, 0x2aa0 + 4 * i) = 2;
        }
        return;
    }
    if (0.0f == *S) {
        *S = 1.0f;
        memcpy(o + 0x2fdc + 12 * i, s_home7[i - 7], 12);
        F32(o, 0x2b28 + 4 * i) = 1.0f;
        F32(o, 0x2bec + 4 * i) = 0.0f;
        rearm(o, i);
        *U = 0.0f;
        float d[3];
        vec_xz_unit(d, &F32(o, 0x2cc8 + 12 * i));                       /* 0x41f810: retail's source is +0x2CC8 + 12i */
        F32(o, 0x300c + 12 * i) = xf32((long double)d[0] * 10.0L);     /* qword 0x52eb30 */
        F32(o, 0x3010 + 12 * i) = 4.0f;
        F32(o, 0x3014 + 12 * i) = xf32(10.0L * d[2]);
    } else if (1.0f == *S) {
        const float u = xf32((long double)dt() + *U);
        *U = u;
        if (u >= 100.0f) {                                              /* test ah, 1; jnz */
            *S = 2.0f;
            *U = 0.0f;
            U8(o, 0x2bc8 + i) = 1;
        }
    } else if (2.0f == *S) {
        if ((long double)*U == HALF_PI_F) *S = 3.0f;
    } else if (3.0f == *S) {
        if (!(s_wait7[*g_bs8a.difficulty] < t)) return;
        const int nr = near_alive(o, i);
        if (nr <= 0) {
            *S = 5.0f;
            *U = 0.0f;
            return;
        }
        float d[3];
        to_player(o, i, d);
        vec_xz_unit(d, d);
        g_bs8a_calls.fx202(202, (const float *)(o + 0x190 + 64 * i), d, s_ones3, 0, 1, o + 0xd4, 0.0f, 1.0f, -1, 0, -1);
        gs_play_at(144, (const float *)(PTR(o, 0x2178 + 4 * i) + 0xac));
        F32(o, 0x3084 + 4 * i) = 0.0f;
        *S = 4.0f;
        *U = 0.0f;
    } else if (4.0f == *S) {
        if (!(t > 40.0f)) return;
        F32(o, 0xdc) = F32(PTR(o, 0x2178 + 4 * i), 0xdc);
        float d[3];
        to_player(o, i, d);
        vec_xz_unit(d, d);
        const float *at = (const float *)(o + 0x190 + 64 * i);
        g_bs8a_calls.shot7((struct gplayer *)o, 0x12, 0x5b, at[0], at[1], at[2], d[0], d[1], d[2], 0.2f, 0.0f, 0.016333334f, 0.0f,
                           1.0f, 204, 2, 4, 0.19634955f, 4.0f, 0.09817477f, 92.0f, 0.0f);
        F32(o, 0x3084 + 4 * i) = 0.0f;
        *S = 5.0f;
        *U = 0.0f;
    } else if (5.0f == *S) {
        const float u = xf32((long double)dt() + *U);
        *U = u;
        if (u < 100.0f) return;                                         /* test ah, 5; jnp (NaN enters) */
        float *home = &F32(o, 0x2fdc + 12 * i);
        memcpy(home, o + 0x190 + 64 * i, 12);
        const uint8_t *p = player();
        float v[3];
        v[0] = xf32((long double)F32(p, 0xac) - home[0]);
        v[1] = xf32(4.0L - home[1]);                                    /* fsubr qword 0x52e8e8 */
        v[2] = xf32((long double)F32(p, 0xb4) - home[2]);
        vec3_normalize(v, v);                                           /* 0x4039a0 (its length dropped) */
        memcpy(o + 0x300c + 12 * i, v, 12);
        *U = 0.0f;
        F32(o, 0x3074 + 4 * i) = 0.4f;                                  /* 0x530f90 */
        *S = 6.0f;
    } else if (6.0f == *S) {
        float *R = &F32(o, 0x3074 + 4 * i);
        if (0.0f < *R) *R = xf32((long double)*R - 0x1.89374cp-8);      /* qword 0x531478 0.006 */
        else *S = 3.0f;
    }
}

/* parts 11..32: the shooters */
static void shooter(uint8_t *o, int i)
{
    float *S = &F32(o, 0x2cc8 + 4 * i), *U = &F32(o, 0x2c70 + 4 * i);
    const float t = xf32((long double)dt() + F32(o, 0x2f88 + 4 * i));
    F32(o, 0x2f88 + 4 * i) = t;
    if (I32(o, 0x2aa0 + 4 * i) == 1) {
        if (0.0f == F32(o, 0x2b28 + 4 * i) && I32(o, 0x28f8) != 5) {
            *S = 0.0f;
            F32(o, 0x2f30 + 4 * i) = xf32((long double)boss8a_rand_sym(0.0005f) + 0x1.0624dep-10);
            I32(o, 0x2aa0 + 4 * i) = 2;
            *U = 500.0f;
        }
        return;
    }
    if (0.0f == *S) {
        *S = 1.0f;
        float *home = &F32(o, 0x2cc8 + 12 * i);
        memcpy(home, s_home11[i - 11], 12);
        F32(o, 0x2b28 + 4 * i) = 1.0f;
        F32(o, 0x2bec + 4 * i) = 0.0f;
        rearm(o, i);
        float d[3];
        vec_xz_unit(d, home);                                           /* 0x41f810 */
        F32(o, 0x2dd0 + 12 * i) = xf32((long double)d[0] * 20.0L);     /* qword 0x52fbd8 */
        F32(o, 0x2dd4 + 12 * i) = 1.0f;
        F32(o, 0x2dd8 + 12 * i) = xf32(20.0L * d[2]);
    } else if (1.0f == *S) {
        const float u = xf32((long double)*U - dt());
        *U = u;
        if (u <= 0.0f) {                                                /* test ah, 41h; jp */
            *S = 2.0f;
            *U = 0.0f;
            U8(o, 0x2bc8 + i) = 1;
        }
    } else if (2.0f == *S) {
        if (!((long double)*U == HALF_PI_F)) return;
        memcpy(o + 0x2cc8 + 12 * i, o + 0x190 + 64 * i, 12);
        F32(o, 0x2dd0 + 12 * i) = 0.5f;
        F32(o, 0x2dd4 + 12 * i) = 0.0f;
        F32(o, 0x2dd8 + 12 * i) = 0.5f;
        *U = 0.0f;
        F32(o, 0x2f30 + 4 * i) = 0.2f;                                  /* 0x531350 */
        *S = 5.0f;
    } else if (3.0f == *S) {
        F32(o, 0xdc) = F32(PTR(o, 0x2178 + 4 * i), 0xdc);
        float d[3];
        to_player(o, i, d);
        vec_xz_unit(d, d);
        g_bs8a_calls.fx203(203, (const float *)(o + 0x190 + 64 * i), d, s_ones3, 0, 1, o + 0xd4, 0.0f, 1.0f, -1, 0, -1);
        gs_play_at(143, (const float *)(PTR(o, 0x2178 + 4 * i) + 0xac));
        F32(o, 0x2f88 + 4 * i) = 0.0f;
        *S = 4.0f;
    } else if (4.0f == *S) {
        if (!(t > 30.0f)) return;                                       /* qword 0x530988 */
        F32(o, 0xdc) = F32(PTR(o, 0x2178 + 4 * i), 0xdc);
        float d[3];
        to_player(o, i, d);
        vec_xz_unit(d, d);
        const float *at = (const float *)(o + 0x190 + 64 * i);
        g_bs8a_calls.shot11((struct gplayer *)o, 0x13, 0x67, at[0], at[1], at[2], d[0], d[1], d[2], 0.13333334f, 0.001f, 0.0f, 0.0f,
                            1.0f, 104, 1, 0, 0.19634955f, 16.0f, 30.0f, 0.0f, 0.0f);
        F32(o, 0x2f88 + 4 * i) = 0.0f;
        *S = 5.0f;
    } else if (5.0f == *S) {
        if (!(s_wait11[*g_bs8a.difficulty] < t)) return;
        if (near_alive(o, i) > 0) *S = 3.0f;
    }
}

/* FUN_0048b190 (SEH, /GS; the update 0x48ce10's +0x1ac): the parts' machines, then the rings' lights and the phase change */
void boss8a_ai(void *obj)
{
    uint8_t *o = obj;
    for (int i = 0; i < 34; i++) {
        if (i == 0) {
            if (I32(o, 0x28f8) != 4) continue;
            U8(o, 0x2bc8) = 0.0f < F32(o, 0x2c7c);
            core_dance(o);
        } else if (i >= 7 && i <= 10) {
            if (I32(o, 0x28f8) == 4 || I32(o, 0x28f8) == 5) turret(o, i);
        } else if (i >= 11 && i <= 32) {
            if (I32(o, 0x28f8) == 4 || I32(o, 0x28f8) == 5) shooter(o, i);
        } else if (i == 33) {
            if (I32(o, 0x28f8) == 4) U8(o, 0x2be9) = 0.0f < F32(o, 0x2c7c);
        }
    }
    if (I32(o, 0x20d4) != 0) return;
    const int32_t st = I32(o, 0x28f8);
    F32(o, 0x28fc) = xf32((long double)dt() + F32(o, 0x28fc));
    if (st < 4) {
        int k = 0;
        for (int g = 0; g < 3; g++, k++) {
            if (-1.0f == s_ring_deg[k]) continue;
            do {
                /* (retail: fsin / fcos / fsin / fcos of (deg × π/180 − π/2 − the ring's yaw +0x2918 + 4g), dropped) */
                float *frame = g_bs8a.light_frames + 16 * k;
                if (!g_bs8a.light_fx[k]) {
                    void *fx = g_bs8a_calls.fx93(93, s_zero3, s_zero3, s_ones3, 0, 1, o + 0xd4, 0.0f, 1.0f, -1, 0, -1);
                    g_bs8a.light_fx[k] = fx;
                    if (fx) fx_attach(fx, frame, s_zero3, s_zero3, s_ones3, 1);
                }
                if (F32(o, 0x28fc) > 100.0f) {
                    if (I32(o, 0x28f8) == 0) {
                        const uint8_t once = U8(o, 0x2c98);
                        I32(o, 0x28f8) = 1;
                        if (!once) {
                            U8(o, 0x2c98) = 1;
                            gs_play(137, 0x400);
                        }
                    }
                    if (!g_bs8a.ring_fx[k]) {
                        void *fx = g_bs8a_calls.fx_ring(s_ring_fx_id[g], s_zero3, s_zero3, s_ones3, 0, 1, o + 0xd4, 0.0f, 1.0f, -1, 0, -1);
                        g_bs8a.ring_fx[k] = fx;
                        if (fx) fx_attach(fx, frame, s_zero3, s_zero3, s_ones3, 1);
                    }
                }
                if (I32(o, 0x28f8) == 2) {
                    uint8_t *e = g_bs8a.light_fx[k];
                    if (e) {
                        I32(e, 0x190) = 3;
                        U8(g_bs8a.light_fx[k], 0x194) = 1;
                    }
                    e = g_bs8a.ring_fx[k];
                    if (e) {
                        I32(e, 0x190) = 3;
                        U8(g_bs8a.ring_fx[k], 0x194) = 1;
                    }
                }
                k++;
            } while (-1.0f != s_ring_deg[k]);
        }
    }
    const int32_t s = I32(o, 0x28f8);
    if (s == 2) {
        F32(o, 0x2c88) = 0.0f;
        I32(o, 0x28f8) = 3;
        *g_bs8a.flag256 = 1;
    } else if (s == 3 && *g_bs8a.flag256 == 0) {
        I32(o, 0x28f8) = 4;
        gs_play(139, 0x400);
        g_bs8a_calls.bgm(2, 1);
        g_bs8a_calls.script("DelayedZoomBlur", 0, 0, 0, 0);
        stats12(o, 100.0L);                                             /* qword 0x52ff48 */
        pad_cue(4);
        if (*g_bs8a.ta_on) *g_bs8a.ta_run = 1;
    }
}
