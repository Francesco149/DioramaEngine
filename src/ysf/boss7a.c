/* ysf/boss7a.c — GoBoss7's AI (0x4a8b90) and what follows a motion (0x4b0b60), see ysf/boss.h, boss7.c.
 * act 0: the body with its hands, step 0 the hands' blows, 1 it lies open; act 1 (two thirds of its HP): the hands far off, the orbs (step 2), then the
 * body comes close (3 .. 5); act 2 (under 1000 HP): the storm, the hole in the floor, the fall through it (step 2). */
#include "ysf/boss.h"
#include <string.h>
#include "crandom.h"
#include "gacttick.h"
#include "gai.h"
#include "gdamage.h"
#include "geffect.h"
#include "ghit.h"
#include "gmath.h"
#include "gmodel.h"
#include "gsound.h"
#include "gxxnew.h"
#include "ranim.h"
#include "rgoxx.h"
#include "rhud.h"
#include "ysf/damage.h"
#include "ysf/effect.h"
#include "ysf/gplayer.h"
#include "ysf/gstats.h"
#include "ysf/plstate.h"
#include "ysf/scene.h"
#include "ysf/sound.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define F(T, p, off) (*(T *)(void *)((uint8_t *)(p) + (off)))
#define G g_yboss
#define PL (*G.player)
static const float s_o[3] = { 0.0f, 0.0f, 0.0f }, s_i[3] = { 1.0f, 1.0f, 1.0f };
static int32_t rnd(int32_t n) { return (int32_t)random_u15() % n; }

static const float *node(yboss7 *o, const char *name) { return (const float *)(const void *)model_node_world(o->mdl[0], name); }
static float *pos(yboss7 *o) { return &o->h.xform._41; }
static void end_of(void *fx)
{
    if (fx) F(uint8_t, fx, 0x194) = 1;
}
static void drop(void **fx)
{
    end_of(*fx);
    *fx = 0;
}
static void cam(int32_t blend, float rate)
{
    *G.cam_blend = blend;
    *G.cam_rate = rate;
}
static void fade(float alpha, float target, uint32_t rgb, float speed)
{
    G.fade->alpha = alpha;
    G.fade->rgb = rgb;
    G.fade->target = target;
    G.fade->rgb2 = 0;
    G.fade->speed = speed;
}
static void shake(int32_t t, float x, float y, float z)
{
    *G.shake_t = t;
    G.shake[0] = x;
    G.shake[1] = y;
    G.shake[2] = z;
}
static void say(const yboss7 *o, const char *name)
{
    if (0.0f < g_ps->stats.hp && !o->mute) yvoice_say(name, 1024);
}
static void hands(yboss7 *o, int32_t motion)
{
    yboss7_play(o, motion, 1, 1);
    yboss7_play(o, motion, 1, 2);
}
/* what a weak spot takes of the four kinds of blows */
static void takes(yboss7 *o, int32_t i, int32_t n, float v)
{
    for (; n > 0; n--, i++)
        for (int k = 0; k < 4; k++) F(float, o->parts[i], 0xf4 + 4 * k) = v;
}
static void go(yboss7_way *w, const float *p, float dy, float dz, float r, float top, float v0, float acc)
{
    w->to[0] = p[0];
    w->to[1] = xf32((long double)p[1] + dy);
    w->to[2] = xf32((long double)p[2] + dz);
    w->r = r;
    w->top = top;
    w->v0 = v0;
    w->acc = acc;
    w->more = 0.0f;
}
static uint8_t going(const yboss7 *o) { return !(0.0f == o->way.r) || !(0.0f == o->hand_way.r); }
/* act 1 on: the player's magic runs out */
static void drain(void)
{
    G.charge[0] = 0;
    G.charge[1] = 0;
    float *mp = &g_ps->stats.mp;
    *mp = xf32((long double)*mp - ((long double)G.mp_cost[ypl_magic_lv()] + 5.0f) * 2.0f);
    if (!(0.0f < *mp)) *mp = 0.0f;
}

/* ---- act 0 ---- */
/* 0x4aacc7 .. 0x4ab013 */
static void a0_blows(yboss7 *o)
{
    const pstats *s = &o->h.stats;
    if (o->spot != 4) yboss7_go(o, 4, 0.1f);
    yboss7_turn(o, 0, 15.0f);
    yboss7_turn_hand(o, 0, 15.0f);
    if ((long double)s->max_hp * 0.6666f > s->hp) {
        G.blur[0] = 0.8f;
        G.blur[1] = -0.02f;
        yboss7_hands_down(o);
        yboss7_hands_idle(o);
        yboss7_play(o, 10, 1, 0);
        hands(o, 0);
        o->act = 1;
        o->step = 0;
        o->t = 0;
        drop(&o->ball);
        go(&o->hand_way, pos(o), 0.0f, 0.0f, 0.125f, 0.25f, 0.099999994f, 0.020000001f);
        o->floored = 1;
        return;
    }
    if (o->state[0] == 2) yboss7_play(o, 8, 1, 0);
    if (o->state[0] != 9) return;
    if (o->hurt & 2) {
        yboss7_play(o, 14, 1, 0);
        hands(o, 24);
        o->step = 1;
        if (o->spot != 5) {
            yboss7_go(o, 5, 0.1f);
            yboss7_go_hand(o, 0);
            return;
        }
        o->hurt = 0;
        o->blows = 0;
        shake(16, 0.25f, 0.25f, 0.15f);
        drop(&o->ball);
        gs_play_at(211, pos(o));
    }
    if (o->state[1] || o->state[2] || rnd(1000) >= 30) return;
    int32_t d = rnd(6);
    if (!g_ps->difficulty && !o->blows && (d == 0 || d == 1)) d = 2;
    if (o->blows > 3 || d == 5) {
        o->unk_49c = 0;
        hands(o, 16);
        o->blows = 0;
        return;
    }
    hands(o, d >= 2 && d <= 4 ? 15 : 1);
    o->blows++;
}
/* 0x4aaa3c .. 0x4aacc7: it lies there */
static void a0_open(yboss7 *o)
{
    const pstats *s = &o->h.stats;
    yboss7_turn(o, 1, 8.0f);
    yboss7_turn_hand(o, 1, 8.0f);
    if ((long double)s->max_hp * 0.6666f > s->hp) {
        o->step = 0;
        return;
    }
    if ((o->hurt & 2) && o->state[0] != 10 && o->state[0] != 16) {
        yboss7_play(o, 16, 0, 0);
        say(o, "vo_11010");
        gs_play_at(225, pos(o));
    }
    if (o->state[0] != 2 && o->state[0] != 16) return;
    if (1.0f == F(float, o->parts[28], 0xf8)) takes(o, 28, 1, 0.0f);
    if (!o->state[1] && !o->state[2]) {
        say(o, "vo_11011");
        hands(o, 3);
        return;
    }
    if (o->state[1] != 4 || o->state[2] != 4) return;
    if (o->rounds[0] > 1 || o->rounds[1] > 1) {
        yboss7_hands_down(o);
        o->step = 0;
        return;
    }
    if (rnd(1000) >= 30) return;
    if (rnd(3) == 2) {
        hands(o, 12);
        o->rounds[0]++;
        o->rounds[1]++;
        return;
    }
    o->rounds[0]++;
    o->rounds[1]++;
    o->hand_blows[0] = o->hand_blows[1] = 3;
    o->hand_n[0] = o->hand_n[1] = 0;
    hands(o, 5);
}

/* ---- act 1 ---- */
/* 0x4a9c25 .. 0x4a9ea3: away, the hands appear */
static void a1_away(yboss7 *o)
{
    yboss7_turn(o, 1, 10.0f);
    yboss7_turn_hand(o, 1, 10.0f);
    if (o->spot != 3) {
        yboss7_go(o, 3, 1.0f);
        yboss7_go_hand(o, 3);
    }
    if (going(o)) return;
    if (1.0f == o->hand_alpha) {
        o->taken = 0.0f;
        go(&o->hand_way, o->home, 0.0f, 0.0f, 0.72f, 0.6f, 0.225f, 0.025f);
        o->floored = 0;
        o->step = 1;
        takes(o, 29, 6, 0.9f);
        o->t = 0;
        return;
    }
    o->hand_alpha = xf32((long double)o->hand_alpha + 0.01f);
    o->t++;
    if (o->hand_alpha >= 1.0f) o->hand_alpha = 1.0f;
}
/* 0x4a9ea3 .. 0x4aa13d */
static void a1_hands(yboss7 *o)
{
    yboss7_turn(o, 1, 10.0f);
    yboss7_turn_hand(o, 1, 10.0f);
    if (0.0f == o->hand_way.r && !o->t3) {
        hands(o, 23);
        o->t3 = 1;
        o->t = 0;
        gs_play_at(216, pos(o));
        shake(400, 0.1f, 0.1f, 0.1f);
        return;
    }
    if (o->t3 < 1) return;
    if (o->t > 250) {
        say(o, "vo_11013");
        hands(o, 2);
        yboss7_go(o, 0, 1.0f);
        o->step = 2;
        o->t = 0;
        takes(o, 29, 6, 0.0f);
    }
    o->t++;
    o->t3++;
}
/* 0x4aa13d .. 0x4aa660: the hands' blows until they took so much */
static void a1_blows(yboss7 *o)
{
    static const float k_max[3] = { 300.0f, 450.0f, 600.0f };             /* .rdata 0x559aec */
    yboss7_turn(o, 1, 10.0f);
    yboss7_turn_hand(o, 1, 10.0f);
    if (k_max[g_ps->difficulty] <= o->taken || o->h.stats.hp <= 1000.0f) {
        o->step = 3;
        o->t3 = 0;
        yboss7_hands_down(o);
        hands(o, 18);
        yboss7_go_hand(o, 3);
        if (o->orbs) {
            o->orb_again = 0;
            for (int i = 0; i < 6; i++) end_of(o->orb_fx[i]);
            o->orbs = 3;
            o->orb_t = 551;
            o->orb_free = 0;
            memcpy(o->orb_to, o->orb_home, sizeof o->orb_to);
            for (int i = 0; i < 6; i++) o->orb_r[i] = 0.6f;
            o->orb_speed = o->orb_speed2 = 0.6f;
        } else yboss7_play(o, 4, 1, 0);
        cam(1, 0.02f);
        o->t = 0;
        o->floored = 1;
        return;
    }
    o->t3++;
    o->orb_again = 1;
    if (o->state[0] == 2 && 0.0f == o->way.r && rnd(1000) < 999) yboss7_play(o, 3, 1, 0);
    if (o->state[1] || o->state[2] || rnd(1000) >= 30) return;
    int32_t d = rnd(6);
    if (!g_ps->difficulty && d == 5) d = rnd(5);
    if (o->blows1 > 5) {
        d = 0;
        o->blows1 = 0;
    }
    if ((uint32_t)d > 5) return;
    if (d < 2) {
        o->blows1 = 0;
        cam(7, 0.025f);
        hands(o, 25);
        return;
    }
    o->blows1++;
    cam(d == 2 ? 7 : 1, 0.025f);
    if (d == 2) hands(o, 17);
    else if (d == 3) hands(o, 16);
    else if (d == 4) hands(o, 15);
    else {
        const int32_t odd = rnd(2);
        yboss7_play(o, odd ? 1 : 15, 1, 1);
        yboss7_play(o, odd ? 15 : 1, 1, 2);
    }
}
/* 0x4aa660 .. 0x4aa838: the hands fade, it swings back, then comes */
static void a1_comes(yboss7 *o)
{
    if (0.0f < o->hand_alpha) {
        o->hand_alpha = xf32((long double)o->hand_alpha - 0.01f);
        return;
    }
    if (!o->t) {
        o->hand_alpha = 0.0f;
        if (o->state[0] != 2) return;
        if (o->h.stats.hp <= 1000.0f) {
            yboss7_rise(o);
            return;
        }
        cam(8, 0.03f);
        o->t = 1;
        go(&o->way, pos(o), 0.0f, 10.0f, 0.25f, 0.5f, 0.02f, 0.004f);
        return;
    }
    o->t2++;
    if (!(0.0f == o->way.r) && o->t2 <= 60) return;
    yboss7_play(o, 5, 1, 0);
    o->step = 4;
    o->t = 0;
    o->t2 = 0;
    go(&o->way, pos(o), 0.5f, -21.65f, 0.625f, 1.25f, 0.049999997f, 0.010000001f);
}
/* 0x4aa838 .. 0x4aa9f0: close: it can be hit */
static void a1_close(yboss7 *o)
{
    static const int32_t k_more[3] = { 40, 20, 0 };                        /* .rdata 0x559e08 */
    const uint32_t more = (uint32_t)k_more[g_ps->difficulty];
    if (o->h.stats.hp <= 1000.0f) {
        yboss7_rise(o);
        return;
    }
    o->t++;
    if (o->t >= 130 && o->t < more + 300 && (o->hurt & 2) && o->state[0] != 15) {
        yboss7_play(o, 15, 0, 0);
        say(o, "vo_11010");
        gs_play_at(226, pos(o));
    }
    if (o->t == more + 300) go(&o->way, pos(o), 0.0f, 5.0f, 0.125f, 0.25f, 0.01f, 0.002f);
    if (o->t <= more + 360) return;
    if (o->h.stats.hp <= 1000.0f) {
        yboss7_rise(o);
        o->t = 0;
        return;
    }
    yboss7_play(o, 7, 1, 0);
    o->t = 0;
    o->step = 5;
}

/* ---- act 2 ---- */
static void projectile(yboss7 *o, int32_t b, int32_t kind, const float *at, const float *d, float speed, float acc, float f13, float f14, int32_t i17, float f18, float f20,
                       float f21)
{
    xx_projectile((gplayer *)(void *)o, b, kind, at[0], at[1], at[2], d[0], d[1], d[2], speed, acc, 0.0f, f13, f14, 0, 0, i17, f18, 0.0f, f20, f21, 0.0f);
}
/* 0x4a90ca .. 0x4a95ad: its aura, dust drawn to it, then the orbiting shot */
static void a2_storm(yboss7 *o)
{
    if (o->state[0] != 13 && !o->aura) {
        static const float k_back[3] = { 0.0f, 0.0f, -1.0f };
        const float *m = node(o, "f_0113");
        o->aura = fx_spawn(240, s_o, s_o, s_i, 0, 1, &o->h.stats, 0.0f, 1.0f, 2, 0, -1);
        if (o->aura) yfx_attach(o->aura, m, k_back, s_o, s_i, 2);
    }
    o->t2++;
    if (o->t2 > 30 && o->t2 < 180) {
        if (o->t3 < 110) {
            o->t3 = 110;
            gs_play_at(216, pos(o));
        }
        if (!(o->clock & 0xf)) {
            const float *m = node(o, "f_0113"), at[3] = { m[12], m[13], m[14] };
            const float to[3] = { PL->pos[0], PL->pos[1], PL->pos[2] };
            const float x = xf32((long double)random_range(-2.5f, 2.5f) + at[0]);
            const float z = xf32((long double)random_range(-2.5f, 2.5f) + at[2]);
            const float y = xf32((long double)random_range(-2.5f, 2.5f) + at[1]);
            float d[3] = { xf32((long double)x - to[0]), xf32((long double)y - to[1]), xf32((long double)z - to[2]) };
            vec3_normalize(d, d);
            projectile(o, 35, 347, to, d, 0.05f, 0.01f, 0.0f, 0.0f, 1, 0x1.921fb6p+2f, 30.0f, 9999.0f);
        }
    }
    if (o->t2 > 180 && o->state[0] != 13 && !o->orbit) {
        const float *m = node(o, "f_0113"), at[3] = { m[12], m[13], m[14] };
        o->orbit_n = 0;
        float d[3];
        for (int k = 0; k < 3; k++) d[k] = xf32((long double)PL->pos[k] - at[k]);
        vec3_normalize(d, d);
        projectile(o, 36, 349, at, d, 0.2f, 0.0f, 10.0f, 1.0f, 1, 0.017453292f, 1.0f, 9999.0f);
        gs_play_at(215, at);
    }
}
/* 0x4a95ad .. 0x4a98ed: the holes: under the player, or (nobody sets it) anywhere */
static void a2_holes(yboss7 *o)
{
    static const int32_t k_t[3] = { 90, 60, 0 }, k_n[3] = { -2, -1, 0 };   /* .rdata 0x559e14, 0x559e20 */
    const int32_t diff = g_ps->difficulty;
    if (diff <= 0 && !o->unk_9d4) return;
    if (1.0f > o->h.stats.hp || 1.0f > PL->stats.hp) return;
    o->t++;
    o->hole_t++;
    if (!o->unk_9d8) {
        if (*G.cam_blend != 1) cam(1, 0.01f);
        if (o->t <= (uint32_t)(k_t[diff] + 300) || (uint32_t)rnd(100) >= (uint32_t)(k_n[diff] + 6)) return;
        const float at[3] = { PL->pos[0], 0.25f, PL->pos[2] };
        void *x = fx_spawn(344, at, s_o, s_i, 0, 1, &o->h.stats, 0.0f, 1.0f, 0, 0, -1);
        o->hole_t = 0;
        o->t = 0;
        o->hole = x;
        gs_play_at(221, at);
        return;
    }
    if (*G.cam_blend != 10) cam(10, 0.01f);
    if (o->hole_t <= (uint32_t)(k_t[diff] + 200) || (uint32_t)rnd(100) >= (uint32_t)(k_n[diff] + 8)) return;
    static const float k_d[3] = { 0.0f, 0.0f, -1.0f };
    float at[3];
    at[1] = 0.25f;
    at[0] = xf32((long double)random_range(-6.0f, 6.0f) + x87_rt(0.0L));
    at[2] = xf32((long double)random_range(-6.0f, 6.0f) + 5.0f);
    projectile(o, 37, 246, at, k_d, 0.0f, 0.0f, 0.0f, 1.0f, 0, 0.0f, 0.0f, 0.0f);
    o->hole_t = 0;
    o->t = 0;
    gs_play_at(221, at);
}
/* 0x4a98ed .. 0x4a9b3c: the hole draws the player, who falls in */
static void a2_hole(yboss7 *o)
{
    static const int32_t k_from[3] = { 12, 6, 0 }, k_to[3] = { -6, -3, 0 };   /* .rdata 0x559e2c, 0x559e38 */
    static const float k_pull[3] = { 0.35f, 0.7f, 1.0f };                 /* 0x559b64 */
    const int32_t diff = g_ps->difficulty;
    if (!o->hole) return;
    if (o->t <= (uint32_t)(k_from[diff] + 60) || o->t >= (uint32_t)(k_to[diff] + 140)) {
        if (o->t == 140) o->hole = 0;
        return;
    }
    const float *h = &F(float, o->hole, 0x50), *p = PL->pos;
    float d[3], v[3];
    for (int k = 0; k < 3; k++) d[k] = xf32((long double)p[k] - h[k]);
    vec3_normalize(d, d);
    const float pull = xf32((long double)k_pull[diff] * 0.0025f * diff + 0.025f);
    for (int k = 0; k < 3; k++) v[k] = xf32((long double)pull * d[k]);
    for (int k = 0; k < 3; k++) F(float, PL, 0x450 + 4 * k) = xf32((long double)F(float, PL, 0x450 + 4 * k) - v[k]);
    d[0] = xf32((long double)p[0] - h[0]);
    d[2] = xf32((long double)p[2] - h[2]);
    const float d2 = xf32((long double)d[0] * d[0] + (long double)d[2] * d[2]);
    if (!(d2 < 0.2f) || !F(uint8_t, PL, 0x4a0)) return;
    o->safe = 1;
    fade(1.0f, 0.0f, 0xffffffu, 0.033333335f);
    o->hole = 0;
    memcpy(o->fall_at, p, 12);
    cam(4, 0.05f);
    o->step = 2;
    o->t3 = 0;
    o->t2 = 0;
    if (!o->orbit) return;
    drop(&o->orbit);
    o->orbit_n = 0;
}
/* 0x4a8c94 .. 0x4a90ca: the fall: far up, its blow every call, down again */
static void a2_fall(yboss7 *o)
{
    gplayer *pl = PL;
    if (o->t == 150) {
        fade(1.0f, 0.0f, 0, 0.016666668f);
        o->t2 = 1;
    }
    o->t++;
    if (o->t2 > 0) o->t2++;
    if (o->t2 == 10) {
        cam(9, 100.0f);
        F(uint8_t, pl, 0x4a4) = 1;
        o->fall_at[1] = 100.0f;
        F(float, pl, 0x4d4) = 500.0f;
        chan_set(&F(gchan, pl, 0x8b0), 3);
        fx_spawn(348, o->fall_at, s_o, s_i, 0, 1, &o->h.stats, 0.0f, 1.0f, 0, 0, -1);
        gs_play(222, 1024);
    }
    if (o->t2 == 180) cam(5, 0.006f);
    if (o->t2 >= 480 && o->t2 <= 650) {
        static const gxx_atk_spec k_s = { 8, 0, 0.5f, 1, 1 };
        void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
        gxx *x = slot ? xx_new(slot) : 0;
        if (x) {
            xx_attack_setup(x, &k_s);
            F(int32_t, x, 0x158) = 1;
            F(float, x, 0xe4) = xf32((long double)o->h.stats.str - 3.0f);
            F(int32_t, x, 0xc4) = 1;
            F(float, x, 0xe8) = 999.0f;
            F(float, x, 0x144) = 0.0f;
            hit_player((ghit_src *)(void *)x, PL, 1);
            F(uint8_t, x, 0x11) |= 2;
            F(uint32_t, x, 0xa0) &= ~0x80u;
        }
    }
    if (o->t2 == 650) {
        fade(0.0f, 1.0f, 0xffffffu, 1.0f);
        cam(1, 0.1f);
        *G.cam_on = 1;
        F(uint8_t, PL, 0x4a4) = 0;
        o->fall_at[1] = 0.0f;
        return;
    }
    if (o->t2 == 670) {
        fade(1.0f, 0.0f, 0xffffffu, 0.008333334f);
        o->step = 1;
        o->t2 = 0;
        o->t = 0;
        chan_motion(&F(gchan, PL, 0x8b0), 1.0f > PL->stats.hp ? 5 : 9, 0);
        F(int32_t, PL, 0x990) = 0;
        if (o->orbit) {
            drop(&o->orbit);
            o->orbit_n = 0;
        }
        o->safe = 0;
    }
    if (o->t2 >= 480) {
        if (o->t2 == 480) {
            gs_play(223, 1024);
            o->fall_v = 0.0075f;
        }
        o->fall_at[1] = xf32((long double)o->fall_v + o->fall_at[1]);
        o->fall_v = xf32((long double)o->fall_v * 1.03f);
    }
    memcpy(PL->pos, o->fall_at, 12);
}
static void act2(yboss7 *o)
{
    if (o->t3 >= 110) drain();
    if (o->step == 0) {
        yboss7_turn(o, 1, 10.0f);
        yboss7_turn_hand(o, 1, 10.0f);
        if (o->t > 60) {
            yboss7_go(o, 0, 1.0f);
            yboss7_go_hand(o, 3);
            o->step = 1;
            o->t = 0;
            o->t3 = 0;
        }
        o->t++;
    } else if (o->step == 1) {
        yboss7_turn(o, 0, 10.0f);
        if (going(o)) return;
        o->floored = 0;
        a2_storm(o);
        a2_holes(o);
        a2_hole(o);
    } else if (o->step == 2) a2_fall(o);
}

/* 0x4ab033 .. 0x4ab29e */
static void dying(yboss7 *o)
{
    yboss7_turn(o, 1, 10.0f);
    if (g_ps->ta_on) g_ps->unk_1394 = 0;
    else if (1.0f <= g_ps->stats.hp && !o->ended) {
        o->ended = 1;
        if (!G.won[47]) {
            yvoice_say("vo_11016", 1024);
            gs_play(224, 1024);
            G.won[47] = 1;
            G.won_b[0x78] = 1;
            g_yboss_calls.ach_boss7();
            ypl_boosts_end();
        }
    }
    *G.ta_run = 0;
    if (o->state[0] != 11) {
        yboss7_play(o, 11, 1, 0);
        hands(o, 18);
        if (*G.cam_blend != 1) cam(1, 0.05f);
        for (int i = 0; i < 6; i++) end_of(o->orb_fx[i]);
    }
    if (o->ctl[0].flags & 1) o->dead = 1;
    if (o->state[0] == 11 && (o->ctl[0].flags & 1))
        for (int i = 0; i < 35; i++) F(int32_t, o->parts[i], 0x1cc) = 0;
    if (!o->dead_n) fx_spawn(390, pos(o), s_o, s_i, 0, 1, &o->h.stats, 0.0f, 1.0f, 0, 0, -1);
    if (o->dead_n > 180) F(int32_t, G.bar, 4) = 0;
    o->dead_n++;
}

/* YSF_004a8b90 */
void yboss7_think(yboss7 *o)
{
    if (*G.whole) {
        if (!(1.0f <= o->h.stats.hp)) dying(o);
        else if (g_ps->unk_1394) {
            if (o->act == 0) {
                if (o->step == 0) a0_blows(o);
                else if (o->step == 1) a0_open(o);
            } else if (o->act == 1) {
                if (o->t3 >= 110) {
                    o->t++;
                    drain();
                }
                switch (o->step) {
                case 0: a1_away(o); break;
                case 1: a1_hands(o); break;
                case 2: a1_blows(o); break;
                case 3: a1_comes(o); break;
                case 4: a1_close(o); break;
                case 5:
                    o->unk_4a4[0] = 1;
                    o->t = 0;
                    o->step = 0;
                    hands(o, 0);
                    break;
                }
            } else if (o->act == 2) act2(o);
            yboss7_next(o);
        }
        if (!(o->h.stats.hp == o->hud_hp)) {
            o->hud_hp = o->h.stats.hp;
            hud_set(G.bar, o->h.id, 6, o->h.stats.hp, o->h.stats.max_hp);
        }
        if (o->aura) memcpy((uint8_t *)o->aura + 0x60, &o->h.local, 64);
    }
    if (!g_ps->unk_1394) return;
    float *p = PL->pos;
    if (8.325f < p[0]) p[0] = 8.325f;
    else if (-8.325f > p[0]) p[0] = -8.325f;
    if (-1.325f > p[2]) p[2] = -1.325f;
    if (11.325f < p[2]) p[2] = 11.325f;
    memcpy(&F(float, PL, 0x5fc), p, 12);
}

/* ---- a motion over: the next ---- */
static void starts(yboss7 *o, int32_t i, int32_t blend)
{
    anim_set(&o->ctl[i], o->state[i], blend, 0, 0xffffffffu);
    o->atk_id = (++*G.seq7 & 0xffffffu) | 0x7000000u;
    o->prev[i] = o->state[i];
}
/* 0x4b0bac .. 0x4b0d19 */
static void next_hand(yboss7 *o, int32_t i)
{
    int32_t *s = &o->state[i], blend = 0;
    uint32_t *n = &o->hand_n[i - 1], *left = &o->hand_blows[i - 1];
    o->cue[i] = 0;
    switch (o->prev[i]) {
    case 3: case 4: case 11: case 12: *s = 4; break;
    case 5: case 6: case 7: case 8: case 9: case 10: case 14:
        ++*n;
        if (*n < o->hand_wait + 40) *s = 14;
        else {
            if (*left) {
                *s = yboss7_side(o);
                --*left;
            } else *s = 11;
            *n = 0;
        }
        break;
    case 18: *s = 18; return;
    case 20:
        *s = 21;
        end_of(o->ray_fx);
        break;
    case 21: *s = 22; break;
    case 22: case 23: case 24:
        blend = 1;
        *s = 0;
        break;
    default: *s = 0; break;
    }
    starts(o, i, blend);
}
/* 0x4b0d19 .. 0x4b1219 */
static void next_body(yboss7 *o)
{
    int32_t *s = &o->state[0], blend = 0;
    o->cue[0] = 0;
    switch (o->prev[0]) {
    case 0:
        *s = 1;
        cam(1, 0.005f);
        gs_play_at(210, pos(o));
        break;
    case 1: {
        const float *m = node(o, "f_0031");
        drop(&o->ball);
        o->ball = fx_spawn(345, s_o, s_o, s_i, 0, 1, &o->h.stats, 0.0f, 1.0f, 0, 0, -1);
        if (o->ball) yfx_attach(o->ball, m, s_o, s_o, s_i, 1);
        *s = 9;
        break;
    }
    case 3:
        o->orbs = 1;
        *s = 12;
        break;
    case 4: *s = 2; break;
    case 5:
    case 15:
        o->nloop = 0;
        *s = 6;
        break;
    case 6:
        if (o->nloop < 5) {
            o->nloop++;
            *s = 6;
            break;
        }
        o->nloop = 0;
        blend = 1;
        *s = 2;
        break;
    case 7:
    case 13:
    case 16:
        blend = 1;
        *s = 2;
        break;
    case 8:
        say(o, "vo_11012");
        *s = 9;
        takes(o, 28, 1, 1.0f);
        F(float, o->parts[28], 0x100) = 0.5f;
        break;
    case 10:
        *s = 2;
        takes(o, 28, 1, 0.0f);
        takes(o, 4, 1, 1.0f);
        takes(o, 29, 6, 0.0f);
        break;
    case 12: *s = o->orbs ? 12 : 4; break;
    case 14:
        *s = 2;
        takes(o, 28, 1, 0.0f);
        blend = 1;
        break;
    }
    starts(o, 0, blend);
}
/* YSF_004b0b60 (ESI) */
void yboss7_next(yboss7 *o)
{
    for (int32_t i = 0; i < 3; i++) {
        if (!(o->ctl[i].flags & 1)) continue;
        if (i) next_hand(o, i);
        else next_body(o);
    }
}
