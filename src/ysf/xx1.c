/* ysf/xx1.c — see ysf/xx1.h. */
#include "ysf/xx1.h"
#include "gxx17.h"
#include "gxxnew.h"
#include "gxx.h"
#include "crandom.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gobj.h"
#include "gmath.h"
#include "rfx.h"
#include <string.h>
static inline float xf32(long double x) { volatile float v = (float)x; return v; }

/* the drops two sub-steps apart */
void yxx_blood(const float *at, int32_t n, uint32_t rgb, int32_t life, float lo, float hi, float r, int32_t keep, int32_t white)
{
    xx_blood((uint32_t)n, rgb, 2, life, lo, hi, at, r, keep, white);
}
void yxx_drip(const float *at, uint32_t rgb, float lo, float hi) { xx_drip(rgb, 36, lo, hi, at); }
void yxx_scorch(const float *at, int32_t frames, float r) { xx_scorch(0xffff7f3fu, (uint32_t)frames, r, at, 0); }

/* sub 37: the four values its update reads (+0x164, +0x168 its own) */
void yxx_s37_setup(void *xx, int32_t id, float x, float y, float z)
{
    gxx *o = xx;
    o->sub = 37;
    g_fxnew.xx_live[37]++;
    memcpy(&o->u.raw[0x00], &id, 4);
    memcpy(&o->u.raw[0x0c], &x, 4);
    memcpy(&o->u.raw[0x10], &y, 4);
    memcpy(&o->u.raw[0x14], &z, 4);
}
/* sub 36: the script's record of six, its fourth kept once more */
void yxx_s36_setup(void *xx, const void *spec)
{
    gxx *o = xx;
    o->sub = 36;
    g_fxnew.xx_live[36]++;
    memcpy(o->u.raw, spec, 0x18);
    memcpy(&o->u.raw[0x20], (const uint8_t *)spec + 0x0c, 4);
}
/* 18 puffs in a fan of ±60 degrees about `yaw`, each 2 sub-steps after the one before */
void yxx_fan(const float *at, float yaw, float size, float speed, float drag)
{
    gxx_puff_spec s;
    memset(&s, 0, sizeof s);
    s.key = (uint32_t)(uintptr_t)g_imgtex[29];
    s.mode = 0x46c1u;
    s.rgba = 0xffffffffu;
    s.depth = xf32(-1.0L * size);
    s.k1 = 5.0f;
    s.k2 = 18.0f;
    s.size[0] = xf32(0.5L * size);
    s.size[1] = size;
    s.size[2] = xf32((long double)size * 0.75);
    s.size[3] = s.size[0];
    s.alpha[0] = 0.5f;
    s.alpha[1] = 1.0f;
    s.alpha[2] = 0.5f;
    s.drag = drag;
    for (uint32_t i = 0; i < 18; i++) {
        void *m = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
        gxx *x = m ? xx_new(m) : NULL;
        if (!x) return;
        const float a = xf32((long double)ang_from_deg(60 - (int32_t)random_u15() % 120) + yaw);
        s.vel[0] = xf32((long double)x87_fcos(a) * speed);
        s.vel[2] = xf32((long double)x87_fsin(a) * speed);
        s.vel[1] = 0.0f;
        s.pos[0] = xf32((long double)at[0] + s.vel[0]);
        s.pos[1] = xf32((long double)at[1] + 0.0);
        s.pos[2] = xf32((long double)at[2] + s.vel[2]);
        (void)random_u15();                                             /* % 1: a life of 30 .. 30 */
        s.end = 30.0f;
        xx_puff_setup(x, &s);
        s.delay += 2;
    }
}
/* three bouncing trails, one sub-step apart, level speed, rise and angle each drawn from its range */
void yxx_burst(float width, const float *at, float lo, float hi, float vy0, float vy1, float a0, float a1)
{
    gxx_trail_spec s;
    memset(&s, 0, sizeof s);
    s.width = width;
    s.mode = 0x146c1u;
    s.rgb = 0xffffffffu;
    for (uint32_t i = 0; i < 3; i++) {
        void *m = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
        gxx *x = m ? xx_new(m) : NULL;
        if (!x) return;
        s.tex = (uint32_t)(uintptr_t)g_imgtex[26];
        s.end = xf32((long double)random_mod(21) + 35.0);
        memcpy(s.pos, at, 12);
        s.angle = random_range(a0, a1);
        s.speed = random_range(lo, hi);
        s.vy = random_range(vy0, vy1);
        xx_trail_setup(x, &s);
        s.delay++;
    }
}
