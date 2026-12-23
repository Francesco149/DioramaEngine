/* ysf/xx5.c — see ysf/xx5.h. What only Felghana's projectile does; every number in `case`s is a behaviour (gxx_proj.b). */
#include "ysf/xx5.h"
#include "ysf/proj17.h"
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gactmove.h"
#include "gactnew.h"
#include "gai.h"
#include "gaim.h"
#include "gboss1.h"
#include "gcache.h"
#include "gdamage.h"
#include "geffect.h"
#include "glocus.h"
#include "ghit.h"
#include "gmath.h"
#include "gobj.h"
#include "gplitem.h"
#include "gregion.h"
#include "gshadow.h"
#include "gsound.h"
#include "gxxnew.h"
#include "rfx.h"
#include "rgoxx.h"
#include "rhud.h"
#include "rinput.h"
#include "sysapi.h"
#include "ysf/boss.h"
#include "ysf/effect.h"
#include "ysf/xx1.h"

yxx5_refs g_yxx5;
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline long double u2ld(uint32_t u)
{
    long double v = (long double)(int32_t)u;
    if ((int32_t)u < 0) v += 0x1p32L;
    return v;
}
static const float s_zero3[3] = { 0.0f, 0.0f, 0.0f }, s_ones3[3] = { 1.0f, 1.0f, 1.0f };
static float getf(const void *o, uint32_t off) { float v; memcpy(&v, (const uint8_t *)o + off, 4); return v; }
static void setf(void *o, uint32_t off, float v) { memcpy((uint8_t *)o + off, &v, 4); }
static uint32_t getu(const void *o, uint32_t off) { uint32_t v; memcpy(&v, (const uint8_t *)o + off, 4); return v; }
static void setu(void *o, uint32_t off, uint32_t v) { memcpy((uint8_t *)o + off, &v, 4); }
static void dies(gxx *o) { o->state |= 2; o->flags &= ~0x80u; }
static const void *stats_of(const gxx_proj *p) { return (const uint8_t *)p->owner + 0xd4; }
static const gplayer *player(void) { return *g_yxx.player; }
static yboss7 *seventh(void) { return (yboss7 *)(void *)g_gobj.pool[GP_BOSS7].live[0]; }
static gxx *make(void)
{
    void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    return slot ? xx_new(slot) : 0;
}
static float *mat(gxx *o) { return (float *)(void *)((uint8_t *)o + 0x20); }
static float dist2(const float *a, const float *b)
{
    const float x = xf32((long double)a[0] - b[0]), y = xf32((long double)a[1] - b[1]), z = xf32((long double)a[2] - b[2]);
    return xf32(((long double)y * y + (long double)x * x) + (long double)z * z);
}
static void aim_at(gxx_proj *p, const float *to) { aim_turn(p->d, p->at, p->d, to, 0x1.921fb6p+2f); }
/* the fire's effect at the place: turned, the owner's stats, f13 / f14 */
static void burst(gxx_proj *p, int32_t id, float f13, float f14)
{
    fx_spawn(id, p->at, s_zero3, s_ones3, 0, G17_SIDE(p), stats_of(p), f13, f14, 0, 0, -1);
}
static float yaw_back(float z, float x) { return xf32(-0x1.921fb6p+0 - (long double)yatan2(z, x)); }

/* 0x4a73d0 (boss5.c's yboss_shake): the view shaken for n calls by (x, y, z) */
static void shake(int32_t n, float x, float y, float z)
{
    *g_yxx5.shake_t = n;
    g_yxx5.shake[0] = x;
    g_yxx5.shake[1] = y;
    g_yxx5.shake[2] = z;
}

/* gxx17.c's behaviour 1 calls these two */
void lands73(gxx_proj *p)
{
    static const float half[3] = { 0.5f, 0.5f, 0.5f };
    p->fx->check = 1;
    p->at[1] = 0.5f;
    fx_spawn(75, p->at, s_zero3, half, 0, G17_SIDE(p), stats_of(p), p->f13, p->f14, 0, 0, -1);
}
void fire_spreads(gxx_proj *p, const float *v)
{
    yxx_proj *q = (yxx_proj *)(void *)p;
    if (p->kind == 21) memcpy(q->light->pos, p->at, 12);
    if (p->fx->check != 1 || q->spread) return;
    q->spread = 1;
    const float a = xf32(crt_atan2(v[2], v[0]));
    const float rot[3] = { 0.0f, xf32(-0x1.921fb6p+0 - (long double)a), 0.0f };
    fx_spawn(p->kind == 21 ? 4 : 2, p->at, rot, s_ones3, 0, q->side, stats_of(p), p->f13, p->f14, 0, 0, 1);
}

/* the homing (its period i17 kept in `phase`) only from f20 to f21 */
static void homes_while(gxx_proj *p)
{
    if (p->i17) p->phase = (uint32_t)p->i17;
    p->i17 = (long double)p->f20 > u2ld(p->n) ? 0 : (int32_t)p->phase;
    if (u2ld(p->n) > (long double)p->f21) {
        p->i17 = 0;
        p->phase = 0;
    }
}
static void straight(gxx *o, float *v)
{
    gxx_proj *p = &o->u.proj;
    step_v(p, v);
    at_add(p, v);
    frame_at(o);
}

static void b_rest(gxx *o)                              /* 3: bounces, comes to rest on level ground */
{
    gxx_proj *p = &o->u.proj;
    if (p->phase == 2) {
        p->d[0] = 0.0f;
        p->d[1] = 0.0f;
        p->d[2] = -1.0f;
        p->f10 = 0.0f;
        p->f22 = 0.0f;
        frame_at(o);
        return;
    }
    if (p->phase > 2) return;
    float v[3];
    gray r;
    fall(p, v);
    ray_init(&r, p->at, v);
    if (ray_cast_c(&r)) {
        const float dot = hit_dot(&r, v);
        if (dot < 0.0f) {
            reflect(p, &r, v, dot);
            slow(p, v, p->phase ? (long double)0.4f : (long double)0.6f);
            if (0x1.111112p-4f > p->f10) {
                const float *up = g_gxx17.up;
                const float c = xf32(((long double)up[1] * r.n[1] + (long double)up[0] * r.n[0]) + (long double)up[2] * r.n[2]);
                if ((long double)c > 0x1.bb67ap-1) p->phase = 2;
            }
        }
    }
    at_add(p, v);
    frame_at(o);
}
static void b_hug(gxx *o)                               /* 6: over the ground at f19, ripples on water; a wall ends it */
{
    gxx_proj *p = &o->u.proj;
    if (p->fx->check == 0) {
        float v[3];
        step_v(p, v);
        v[1] = xf32((long double)v[1] - (long double)p->f12 * 0x1.47ae14p-7);
        at_add(p, v);
    }
    D3DXMatrixTranslation((D3DXMATRIX *)(void *)mat(o), p->at[0], p->at[1], p->at[2]);
    p->d[1] = 0.0f;
    if (p->fx->check != 0) return;
    if (!(*g_gxx17.guard & 1)) {
        *g_gxx17.guard |= 1;
        g_gxx17.down3[0] = 0.0f;
        g_gxx17.down3[1] = -3.0f;
        g_gxx17.down3[2] = 0.0f;
    }
    const float *up = g_gxx17.up;
    gray r;
    const float from[3] = { xf32((long double)p->at[0] + up[0]), xf32((long double)p->at[1] + up[1]), xf32((long double)p->at[2] + up[2]) };
    ray_init(&r, from, g_gxx17.down3);
    if (ray_cast_c(&r)) {
        const float c = xf32(((long double)up[1] * r.n[1] + (long double)up[0] * r.n[0]) + (long double)up[2] * r.n[2]);
        if ((long double)c > 0.5) {
            const float lift = xf32((long double)r.n[1] * p->f19);
            p->at[1] = xf32((long double)r.hit[1] + lift);
        } else {
            p->fx->check = 1;
            p->at[1] = xf32((long double)p->at[1] - 10.0);
        }
    }
    if (!(p->tick & 3)) {
        const float from2[3] = { p->at[0], xf32((long double)p->at[1] + 0.5), p->at[2] }, down[3] = { 0.0f, -1.0f, 0.0f };
        gray w;
        ray_init(&w, from2, down);
        if (ray_cast_b(&w)) {
            const float at[3] = { w.hit[0], xf32((long double)w.hit[1] + 0x1.333334p-2), w.hit[2] };
            ripple_spawn_turned(at, 1.55f, xf32(crt_atan2(p->d[2], p->d[0])), 0x100);
        }
    }
    p->tick++;
}
static void b_float(gxx *o)                             /* 7: never under 2.2 over the ground; bursts at its end */
{
    gxx_proj *p = &o->u.proj;
    if (p->fx->check == 0) {
        float v[3];
        step_v(p, v);
        v[1] = xf32((long double)v[1] - p->f12);
        at_add(p, v);
    }
    D3DXMatrixTranslation((D3DXMATRIX *)(void *)mat(o), p->at[0], p->at[1], p->at[2]);
    p->d[1] = 0.0f;
    if (p->fx->check != 0) {
        if (p->phase) return;
        gs_play_at(426, p->at);
        p->fx->check = 1;
        burst(p, 110, p->f13, p->f14);
        p->at[1] = xf32((long double)p->at[1] - 10.0);
        p->phase = 1;
        return;
    }
    if (!(*g_gxx17.guard & 2)) {
        *g_gxx17.guard |= 2;
        g_yxx5.down100[0] = 0.0f;
        g_yxx5.down100[1] = -100.0f;
        g_yxx5.down100[2] = 0.0f;
    }
    const float *up = g_gxx17.up;
    gray r;
    const float from[3] = { xf32((long double)p->at[0] + up[0]), xf32((long double)p->at[1] + up[1]), xf32((long double)p->at[2] + up[2]) };
    ray_init(&r, from, g_yxx5.down100);
    if (!ray_cast_c(&r)) return;
    const float c = xf32(((long double)up[1] * r.n[1] + (long double)up[0] * r.n[0]) + (long double)up[2] * r.n[2]);
    if ((long double)c > 0.5) {
        const float lift = xf32((long double)r.n[1] * 0x1.19999ap+1), y = xf32((long double)r.hit[1] + lift);
        if (y > p->at[1]) p->at[1] = y;
    } else {
        p->fx->check = 1;
        p->at[1] = xf32((long double)p->at[1] - 10.0);
    }
}
static void b_return(gxx *o)                            /* 8: out, a wait, back into its owner's hand */
{
    gxx_proj *p = &o->u.proj;
    float v[3];
    straight(o, v);
    if (p->phase == 0) {
        p->phase = 1;
        p->f11 = xf32(-(long double)p->f10 * p->f10 / ((long double)p->f19 + p->f19));
    } else if (p->phase == 1) {
        if ((long double)p->f11 * p->f11 > (long double)p->f10 * p->f10) {
            p->phase = 2;
            p->f11 = 0.0f;
            p->f10 = 0.0f;
            p->f19 = xf32(u2ld(p->n));
        }
        p->kind = 168;
        gray r;
        ray_init(&r, p->at, v);
        if (ray_cast_c(&r)) {
            p->phase = 3;
            p->f11 = 0.0f;
            p->f10 = 0.0f;
            p->f19 = xf32(u2ld(p->n));
        }
    } else if (p->phase == 2) {
        if (u2ld(p->n) - p->f19 > (long double)p->f20) p->phase = 3;
    } else if (p->phase == 3) {
        gplayer *w = p->owner;
        p->f11 = p->f21;
        const float x = xf32((long double)w->pos[0] - p->at[0]), z = xf32((long double)w->pos[2] - p->at[2]);
        if (!(1.0f > xf32((long double)x * x + (long double)z * z))) return;
        p->fx->check = 1;
        p->kind = 168;
        if (getu(w, 0x950) < 3) chan_motion((gchan *)(void *)((uint8_t *)w + 0x8b0), 314, 0);
    }
}
static void b_dash(gxx *o)                              /* 25: slows, stands for ten, darts */
{
    gxx_proj *p = &o->u.proj;
    float v[3];
    homes_while(p);
    straight(o, v);
    if (p->n == 50) {
        p->f10 = xf32((long double)p->f10 - (long double)p->f11 * 38.0);
        p->f11 = 0.0075f;
    } else if (p->n >= 51 && p->n <= 60) {
        p->f11 = 1e-06f;
        p->f10 = 1e-06f;
    } else if (p->n == 61) {
        p->f10 = 0.15f;
        p->f11 = 0.0125f;
    } else if (p->n >= 90) p->f11 = xf32((long double)p->f11 * 0x1.ccccccp-1);
}
/* a point about the player: its height 1 on Very Easy */
static void about_player(float *to)
{
    const gplayer *pl = player();
    memcpy(to, pl->pos, 12);
    to[1] = *g_yxx.difficulty ? xf32((long double)random_range(-2.0f, 2.0f) + 5.0) : 1.0f;
    to[0] = xf32((long double)random_range(-2.0f, 2.0f) + to[0]);
    to[2] = xf32((long double)random_range(-2.0f, 2.0f) + to[2]);
}
static void at_player(float *to)
{
    memcpy(to, player()->pos, 12);
    if (!*g_yxx.difficulty) to[1] = 1.0f;
}
static void b_eye(gxx *o)                               /* 29: flits about, stops (tick: 70 calls) to shoot at him; ends with its owner */
{
    gxx_proj *p = &o->u.proj;
    float v[3], to[3];
    gray r;
    step_v(p, v);
    const float len = vec3_length(v);
    p->f10 = len;
    if (0.0f == len) p->d[0] = p->d[1] = p->d[2] = 0.0f;
    else {
        const float inv = xf32(1.0L / len);
        for (int i = 0; i < 3; i++) p->d[i] = xf32((long double)inv * v[i]);
    }
    ray_init(&r, p->at, v);
    if (ray_cast_c(&r)) {
        const float dot = hit_dot(&r, v);
        if (dot < 0.0f) {
            reflect(p, &r, v, dot);
            step_v(p, v);
        }
    }
    if (p->tick == 0) at_add(p, v);
    else {
        if (--p->tick == 0) about_player(to);
        else at_player(to);
        aim_at(p, to);
    }
    frame_at(o);
    if (p->tick == 0 && p->n % 30 == 0) {
        if (p->n > 60 && (int32_t)random_u15() % 100 < 20 && ((const uint8_t *)p->owner)[0x4a5]) {
            at_player(to);
            aim_at(p, to);
            xx_projectile(p->owner, 30, 184, p->at[0], p->at[1], p->at[2], p->d[0], p->d[1], p->d[2], 0.0f, 0.0f, 0.0f, 10.0f, 1.0f, 0, 0, 0, 0.0f,
                          0.0f, 0.0f, 0.0f, 0.0f);
            p->tick = 70;
            gs_play_at(234, p->at);
        } else if ((int32_t)random_u15() % 2) {
            about_player(to);
            aim_at(p, to);
        }
    }
    if (!(p->n & 1)) {
        const float rot[3] = { 0.0f, yaw_back(p->d[2], p->d[0]), 0.0f };
        fx_spawn(39, o->pos, rot, s_ones3, 0, G17_SIDE(p), stats_of(p), 0.0f, 0.0f, 0, 0, -1);
    }
    if (getu(p->owner, 0x4f8) > 0) p->fx->check = 1;
}
static void b_beam(gxx *o)                              /* 30: stands, aims, fires */
{
    gxx_proj *p = &o->u.proj;
    if (p->n < 46u - g_yxx5.aim_late[*g_yxx.difficulty]) {
        float to[3];
        at_player(to);
        aim_at(p, to);
    }
    if (p->n == 52) gs_play_at(235, p->at);
    frame_at(o);
}
static void b_mine(gxx *o)                              /* 31: slows after 150, bursts at 300 */
{
    gxx_proj *p = &o->u.proj;
    float v[3];
    homes_while(p);
    straight(o, v);
    if (p->n >= 150) p->f11 = xf32((long double)p->f11 * 0x1.ccccccp-1);
    if (p->n == 300) {
        p->fx->check = 1;
        burst(p, 314, p->f13, p->f14);
    }
    if (0.0f == p->f22 && p->fx->check) {
        gs_play_at(281, p->at);
        p->f22 = 1.0f;
        shake(20, 0.1f, 0.1f, 0.0f);
    }
}
static void b_drop(gxx *o)                              /* 32: from above, somewhere before the player, its shadow on the ground */
{
    gxx_proj *p = &o->u.proj;
    float v[3];
    homes_while(p);
    straight(o, v);
    if (p->n == 0) {
        const gplayer *pl = player();
        float d[3] = { 1.0f, 0.0f, 0.0f };
        if (pl) {
            d[0] = xf32(input_fcos(pl->yaw));
            d[1] = 0.0f;
            d[2] = xf32(input_fsin(pl->yaw));
            vec3_normalize(d, d);
        }
        p->at[1] = 20.0f;
        if (0.0f < getf(p->owner, 0x788)) p->at[1] = getf(p->owner, 0x788);
        p->at[0] = xf32((long double)random_range(-7.0f, 7.0f) + pl->pos[0]);
        p->at[2] = xf32((long double)random_range(-7.0f, 7.0f) + pl->pos[2]);
        for (int i = 0; i < 3; i++) p->at[i] = xf32((long double)d[i] + p->at[i]);
        p->f10 = xf32((long double)p->f10 * 0.5);
        const uint8_t *pt = particle_find(p->fx);
        gxx *x = pt ? make() : NULL;
        if (x) {
            gxx_floor_spec s;
            const uint8_t *def;
            memset(&s, 0, sizeof s);
            memcpy(&def, pt + 0x160, 4);
            s.list = 3;
            s.mode = 0x24641;
            s.rgba = 0xff000000u;
            s.at[0] = p->at[0];
            s.at[1] = 0.25f;
            s.at[2] = p->at[2];
            const float w = xf32((long double)getf(def, 0x16c) * getf(pt, 0x184));
            s.radius = xf32((long double)w * 0.75);
            s.end = 120.0f;
            xx_floor_setup(x, &s);
        }
    }
    if (!(0.0f == p->f22)) return;
    gray r;
    ray_init(&r, p->at, v);
    if (!ray_cast_c(&r)) return;
    if (getu(p->owner, 0x778) == 0) {
        gs_play_at(283, p->at);
        setu(p->owner, 0x778, 1);
    }
    p->f22 = 1.0f;
    shake(26, 0.075f, 0.075f, 0.0f);
}
/* a level shot of the boulders' kind (behaviour 2) towards `a` */
static void splinter(gplayer *from, int32_t kind, const float *at, float a, float f13)
{
    float d[3] = { xf32(input_fcos(a)), 0.0f, 0.0f };
    d[2] = xf32(input_fsin(a));
    vec3_normalize(d, d);
    xx_projectile(from, 2, kind, at[0], at[1], at[2], d[0], d[1], d[2], 0.25f, -0.00185f, 0.0f, f13, 1.0f, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
}
static void b_crash(gxx *o)                             /* 34: falls; what it leaves by its kind: 336 a floor of ice and six splinters */
{
    gxx_proj *p = &o->u.proj;
    float v[3];
    gray r;
    homes_while(p);
    fall(p, v);
    ray_init(&r, p->at, v);
    if (ray_cast_c(&r)) {
        yboss7 *b = seventh();
        int32_t fx = 243;
        p->fx->check = 1;
        if (p->kind == 336) {
            fx = 342;
            gxx *x = make();
            if (x) {
                struct { float at[3]; uint32_t kind, unk[2]; } s = { { p->at[0], p->at[1], p->at[2] }, 2, { 0, 0 } };
                yxx_s36_setup(x, &s);
            }
            if (b) {
                float a = xf32(u2ld(getu(b, 0x49c)) * 0x1.1df46ap-6);
                for (int i = 0; i < 6; i++) {
                    a = xf32((long double)a + 0x1.0c1524p+0);
                    splinter((gplayer *)(void *)b, 340, p->at, a, 0.0f);
                }
                setu(b, 0x49c, (uint32_t)(int64_t)(u2ld(getu(b, 0x49c)) + 45.0f));
                shake(6, 0.15f, 0.15f, 0.15f);
            }
            gs_play_at(204, p->at);
        } else if (p->kind == 325) {
            if (b) shake(80, 0.175f, 0.175f, 0.175f);
            gs_play_at(202, p->at);
        }
        burst(p, fx, p->f13, p->f14);
    }
    at_add(p, v);
    frame_at(o);
}
static void light(gxx *o, gxx_light *rec)
{
    gxx *l = make();
    if (!l) return;
    ((yxx_proj *)(void *)&o->u.proj)->light = l;
    const uint32_t bit = rec == g_yxx5.spark ? 0x10u : 0x20u;
    if (!(*g_gxx17.guard & bit)) {
        *g_gxx17.guard |= bit;
        const float n = bit == 0x10u ? 10.0f : 16.0f, m = bit == 0x10u ? 10.0f : 32.0f;
        rec->a[0] = rec->a[2] = rec->b[0] = rec->b[2] = n;
        rec->a[1] = rec->b[1] = m;
        rec->dur[0] = bit == 0x10u ? 1 : 6;
        rec->dur[1] = bit == 0x10u ? 0 : 8;
        rec->light = 1;
        rec->loop = 0;
    }
    memcpy(l->pos, o->pos, 12);
    yxx_light_init(l, rec);
}
static void toward(gxx_proj *p, const float *to)
{
    float d[3] = { xf32((long double)to[0] - p->at[0]), xf32((long double)to[1] - p->at[1]), xf32((long double)to[2] - p->at[2]) };
    vec3_normalize(d, d);
    memcpy(p->d, d, 12);
}
static int32_t b_orb(gxx *o)                            /* 36: the seventh boss's ball, struck to and fro; 0: the call is over */
{
    gxx_proj *p = &o->u.proj;
    yboss7 *b = seventh();
    homes_while(p);
    if (!b) {                                           /* retail clears the boss's two fields all the same, at address 0 */
        p->fx->check = 1;
        return 0;
    }
    if (30.0f < p->at[2] || -30.0f > p->at[2] || p->at[0] > 30.0f || p->at[0] < -30.0f || p->at[1] > 30.0f || p->at[1] < -30.0f ||
        getu(b, 0x9d0) > 240) {
        p->fx->check = 1;
        setu(b, 0x9b8, 0);
        setu(b, 0x9d0, 0);
        return 0;
    }
    light(o, g_yxx5.spark);
    setu(b, 0x9b8, (uint32_t)(uintptr_t)p->fx);
    setu(b, 0x9d0, getu(b, 0x9d0) + 1);
    gxx *h = p->owner;
    memcpy(h->pos, p->at, 12);
    memcpy(h->coll.at, p->at, 12);
    h->coll.r = xf32((long double)g_yxx5.orb_r[*g_yxx.difficulty] + 2.25);
    const long double faster = (long double)g_yxx5.orb_speed[*g_yxx.difficulty] * 0x1.266666p+0;
    uint8_t *strokes = &p->unk_1ba[0];
    float v[3];
    if (0.0f == p->f22) {                               /* towards the player: he strikes it back */
        gplayer *pl = *g_yxx.player;
        if (p->owner && pl->hit_left && hit_object((ghit_src *)(void *)pl, p->owner, 0)) {
            p->f22 = 1.0f;
            p->f10 = xf32(faster * p->f10);
            ++*strokes;
            toward(p, &model_node_world(b->mdl[0], g_yxx5.nodes[0])->_41);
            setu(b, 0x9d0, 0);
            burst(p, 335, 0.0f, 0.0f);
            gs_play_at(219, pl->pos);
        }
    } else {
        float at[3];
        memcpy(at, &model_node_world(b->mdl[0], g_yxx5.nodes[0])->_41, 12);
        if (0x1.88p+1f > dist2(at, p->at)) {
            if (*strokes >= 10) {
                if (b->parts[28]) {
                    ((uint8_t *)p->owner)[0x149] = 3;
                    setf(p->owner, 0x13c, xf32((long double)getf(p->owner, 0x13c) + 75.0));
                    if (hit_object(p->owner, (void *)b->parts[28], 1)) {
                        yboss7_play(b, 13, 1, 0);
                        setu(b, 0x464, getu(b, 0x464) | 2u);
                        setf(b, 0x368, 1.65f);
                        shake(20, 0.35f, 0.35f, 0.25f);
                        geffect *held = (geffect *)(uintptr_t)getu(b, 0x9b0);
                        if (held) {
                            held->check = 1;
                            setu(b, 0x9b0, 0);
                        }
                        setu(b, 0x9d0, 0);
                        setu(b, 0x9d8, getu(b, 0x9d8) ^ 1u);
                        setu(b, 0x9d4, 1);
                        fx_spawn(329, at, s_zero3, s_ones3, 0, G17_SIDE(p), stats_of(p), 0.0f, 0.0f, 0, 0, -1);
                        gs_play_at(220, at);
                        gs_play_at(227, at);
                        light(o, g_yxx5.blast);
                        *strokes = 0;
                        p->fx->check = 1;
                        setu(b, 0x9b8, 0);
                        setu(b, 0x9d0, 0);
                        dies(o);
                        return 0;
                    }
                }
            } else {                                    /* the boss strikes it back */
                p->f22 = 0.0f;
                p->f10 = xf32(faster * p->f10);
                ++*strokes;
                setu(b, 0x9d0, 0);
                toward(p, player()->pos);
                burst(p, 335, 0.0f, 0.0f);
                gs_play_at(219, at);
            }
        }
    }
    fall(p, v);
    at_add(p, v);
    frame_at(o);
    return 1;
}
/* 37 (the seventh boss's), 38, 39 (an enemy's: `ang` its AI's +0xDC, turning by `turn`): eight splinters every 8 calls */
static uint8_t spouts(gxx_proj *p) { return p->n > 30 && p->n < 130 && !(p->n & 7); }
static void spout(gxx_proj *p, gplayer *from, float a)
{
    for (int i = 0; i < 8; i++) {
        const float at[3] = { p->at[0], xf32((long double)p->at[1] + 0.5), p->at[2] };
        a = xf32((long double)a + 0x1.921fb6p-1);
        splinter(from, 398, at, a, -5.0f);
    }
}
static void b_spout7(gxx *o)
{
    gxx_proj *p = &o->u.proj;
    yboss7 *b = seventh();
    frame_at(o);
    if (!b) return;
    if (p->n == 20) setu(b, 0x9e0, (uint32_t)((int32_t)random_u15() % 360));
    if (!spouts(p)) return;
    gs_play_at(141, p->at);
    spout(p, (gplayer *)(void *)b, xf32(u2ld(getu(b, 0x9e0)) * 0x1.1df46ap-6));
    setu(b, 0x9e0, getu(b, 0x9e0) + 3);
}
static void b_spout(gxx *o, long double turn)
{
    gxx_proj *p = &o->u.proj;
    frame_at(o);
    if (!p->owner) return;
    if (p->n == 20) setf(p->owner, 0x788, (float)((int32_t)random_u15() % 360));
    if (!spouts(p)) return;
    gs_play_at(141, p->at);
    spout(p, p->owner, xf32((long double)getf(p->owner, 0x788) * 0x1.1df46ap-6));
    setf(p->owner, 0x788, xf32((long double)getf(p->owner, 0x788) + turn));
}

/* where it homes to; retail leaves the place unwritten when the seventh boss is gone (35, 36) */
static void homes_to(gxx_proj *p, float *to)
{
    yxx_proj *q = (yxx_proj *)(void *)p;
    const float *pl = player()->pos;
    to[0] = to[1] = to[2] = 0.0f;
    if (p->i15 == 73) {                                 /* the point packed in f22's bytes, falling */
        uint8_t c[4];
        memcpy(c, &p->f22, 4);
        to[0] = xf32((long double)c[2] - 128.0);
        to[1] = xf32(((long double)c[1] - 128.0) - u2ld(p->n * p->n) / 300.0);
        to[2] = xf32((long double)c[0] - 128.0);
        return;
    }
    if (p->kind == 107) {
        memcpy(to, pl, 12);
        if (!*g_yxx.difficulty) to[1] = p->at[1];
        return;
    }
    switch (p->b) {
    case 17: case 24: memcpy(to, ((const gxx *)p->owner)->pos, 12); return;
    case 20: case 21: case 26:
        memcpy(to, pl, 12);
        to[1] = p->at[1];
        return;
    case 23:
        memcpy(to, pl, 12);
        to[1] = 0.0f;
        return;
    case 35: {
        yboss7 *b = seventh();
        if (b) memcpy(to, &model_node_world(b->mdl[(uint32_t)(int64_t)p->f19], g_yxx5.nodes[1])->_41, 12);
        return;
    }
    case 36:
        if (0.0f == p->f22) memcpy(to, pl, 12);
        else {
            yboss7 *b = seventh();
            if (b) memcpy(to, &model_node_world(b->mdl[0], g_yxx5.nodes[0])->_41, 12);
        }
        return;
    }
    gxx_aim_rec *a = q->aim;
    if (!a || !a->obj) {
        memcpy(to, pl, 12);
        return;
    }
    if (getu(a->obj, 0x14) != a->id || 1.0f > ((const gplayer *)a->obj)->stats.hp) {
        a->obj = NULL;
        p->f21 = 0.0f;
        p->f18 = 0.0f;
        p->i17 = 0;
        return;
    }
    to[0] = a->pos[0];
    to[1] = q->y0;
    to[2] = a->pos[2];
    p->f18 = xf32((long double)p->f18 * 0x1.ff7ceep-1);
}

/* YSF_004f7fd0 (Ys VI 0x4b2150, xx_proj_update): its effect gone: it dies with what is its own (the target, the volume of 9, 10, 36, the light);
 * a whole sub-step: the behaviour, the homing, the speed, the trail, the dust, the frame turned to its way; the shadow of 9, 10, 36 */
void yxx_proj_update(gxx *o)
{
    gxx_proj *p = &o->u.proj;
    yxx_proj *q = (yxx_proj *)(void *)p;
    float v[3];
    if (*g_yxx5.paused) goto draw;
    if (p->fx->alive == 0) {
        if (q->aim) {
            g_sys.delete_arr(q->aim);
            q->aim = NULL;
        }
        dies(o);
        if ((p->b == 10 || p->b == 9 || p->b == 36) && p->owner) {
            dies(p->owner);
            p->owner = 0;
        }
        if (q->light) dies(q->light);
        return;
    }
    if (!*g_yxx5.whole) goto draw;
    switch ((uint32_t)p->b) {
    case 0: frame_at(o); break;
    case 2: homes_while(p);   /* fall through */
    case 1: b_fall_bounce(o, 0); break;
    case 3: b_rest(o); break;
    case 4: b_corkscrew(o); break;
    case 5: b_weave(o); break;
    case 6: b_hug(o); break;
    case 7: b_float(o); break;
    case 8: b_return(o); break;
    case 9: b_bomb(o); break;
    case 10: b_bomb8(o); break;
    case 11: b_skip(o); break;
    case 12: b_weave_pull(o); break;
    case 13: b_spiral(o); break;
    case 14: b_chain(o); break;
    case 15: b_crack(o); break;
    case 16: b_face(o); break;
    case 17: case 24: b_heal(o); break;
    case 18: b_burst(o); break;
    case 19: b_splash(o); break;
    case 20: b_pop(o); break;
    case 21: b_seek(o); break;
    case 22: b_skim(o); break;
    case 23: b_grab(o); break;
    case 25: b_dash(o); break;
    case 26:
        homes_while(p);
        straight(o, v);
        if (p->n >= 50) p->f11 = xf32((long double)p->f11 * 0x1.ccccccp-1);
        break;
    case 27:
        homes_while(p);
        straight(o, v);
        if (p->n >= 24) p->f11 = xf32((long double)p->f11 * 0x1.e66666p-1);
        break;
    case 29: b_eye(o); break;
    case 30: b_beam(o); break;
    case 31: b_mine(o); break;
    case 32: b_drop(o); break;
    case 34: b_crash(o); break;
    case 35:
        homes_while(p);
        fall(p, v);
        at_add(p, v);
        frame_at(o);
        break;
    case 36:
        if (!b_orb(o)) return;
        break;
    case 37: b_spout7(o); break;
    case 38: b_spout(o, 6.0); break;
    case 39: b_spout(o, -6.0); break;
    default: break;
    }
    if (p->i17) {
        float to[3];
        homes_to(p, to);
        const uint32_t per = (uint32_t)p->i17;
        if (per && p->n % per == 0) aim_turn(p->d, p->at, p->d, to, p->f18);
    }
    p->f10 = xf32((long double)p->f11 + p->f10);
    p->n++;
    if (p->fx->check == 1) p->f10 = 0.0f;
    else {
        const uint32_t per = (uint32_t)p->i16;
        const uint8_t now = per && p->n % per == 0;
        if (p->i15 == 73) {
            if (now) {
                const float flat[3] = { p->d[0], 0.0f, p->d[2] };
                const float rot[3] = { xf32(0x1.921fb6p+0 - (long double)yatan2(vec3_length(flat), p->d[1])), yaw_back(p->d[2], p->d[0]), 0.0f };
                fx_spawn(73, o->pos, rot, s_ones3, 0, q->side, stats_of(p), 0.0f, 0.0f, 0, 0, -1);
            }
        } else {
            if (now) {
                const float rot[3] = { 0.0f, yaw_back(p->d[2], p->d[0]), 0.0f };
                fx_spawn(p->i15, o->pos, rot, s_ones3, 0, q->side, stats_of(p), 0.0f, 0.0f, 0, 0, -1);
            }
            if (!(0.0f == p->f22) && !(p->n & 1)) yxx_dust(7, 0xc0ffffffu, 0, o->pos, 0.35f, 0.32f, 0.012f, 0.0f, 0);
        }
    }
    if (p->b != 10 && p->b != 9 && p->b != 19 && p->b != 23) {
        D3DXMATRIX m, t;
        mat_aim((float *)&m, s_zero3, g_yxx.zneg, p->d);
        D3DXMatrixMultiply(&t, &m, (const D3DXMATRIX *)(const void *)mat(o));
        memcpy(mat(o), &t, 64);
    }
draw:
    if (*g_yxx5.draws && (p->b == 10 || p->b == 9 || p->b == 36)) shadow_put(3, 0xa0000000u, p->at, 0.4f, 0.1f, 1, g_gxx17.up, 0);
}

/* YSF_00500c80 (Ys VI 0x4b7180, banner_setup): 150 calls, no second render mode */
void yxx_image_setup(void *xx, const void *spec)
{
    gxx *x = xx;
    const gxx_banner_spec *s = spec;
    rbanner *b = xx;
    x->sub = 14;
    g_fxnew.xx_live[14] += 1;
    b->count = 150;
    x->u.banner.hold = s->hold;
    b->alt = s->alt;
    b->tex = (IDirect3DBaseTexture9 *)rc_tex_load(s->path, 26, 1, 2, NULL, 1);
}
