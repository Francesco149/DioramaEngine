/* ysf/boss3a.c — GoBoss3's AI (YSF_00488400), see ysf/boss.h: the first body's act (13 .. 26), the second's (0 .. 12), what follows each, the end.
 * One function in retail; here a function per act, its range of addresses above it. */
#include "ysf/boss.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gai.h"
#include "gaistep.h"
#include "gdamage.h"
#include "geffect.h"
#include "ghit.h"
#include "gmath.h"
#include "gmodel.h"
#include "gscr_scene.h"
#include "gscr_xx.h"
#include "gsound.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "ranim.h"
#include "rgoxx.h"
#include "rhud.h"
#include "rinput.h"
#include "ysf/actai.h"
#include "ysf/cursor.h"
#include "ysf/damage.h"
#include "ysf/effect.h"
#include "ysf/gdraw.h"
#include "ysf/gplayer.h"
#include "ysf/gstats.h"
#include "ysf/plstate.h"
#include "ysf/xx4.h"
#include "ysf/scene.h"
#include "ysf/sound.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define F(T, p, off) (*(T *)(void *)((uint8_t *)(p) + (off)))
#define G g_yboss
#define PL (*G.player)
#define DIFF (g_ps->difficulty)
#define FOES (*g_gobj.counted)
#define M_HPI x87_rt(-0x1.921fb6p+0)
#define PI_D 0x1.921fb6p+1
static const float s_o[3] = { 0.0f, 0.0f, 0.0f }, s_i[3] = { 1.0f, 1.0f, 1.0f };
static const char s_node_a[] = "f_0063", s_node_b[] = "f_0066", s_node_low[] = "f_0023", s_node_club[] = "f_0009";

/* ---- pieces retail has inlined in every act ---- */
static float *pos1(yboss3 *o) { return &o->h.xform._41; }
static int32_t rnd(int32_t n) { return (int32_t)random_u15() % n; }
static float by_diff(float k) { return xf32((0.015f * (long double)DIFF + 0.01f) * k); }              /* a turn's speed */
static float pace_of(long double k) { return xf32((0.25f * (long double)DIFF + 0.4f) * k); }          /* a way's */
static float reach_of(float k) { return xf32((2.0f + (long double)DIFF) * k); }
static uint8_t over(const ranim_ctl *c) { return c->flags & 1; }
static float t_start(const yboss3 *o, float from, float k) { return xf32((from - (long double)yboss3_paced(o, 1.0f) * k) + 0.01f); }

static float dist2(const float *p)                                       /* the player's from p, in the plane, squared */
{
    const float dz = xf32((long double)PL->pos[2] - p[2]), dx = xf32((long double)PL->pos[0] - p[0]);
    return xf32((long double)dz * dz + (long double)dx * dx);
}
static float way_to(const float *from, const float *to)
{
    const float dx = xf32((long double)to[0] - from[0]), dz = xf32((long double)to[2] - from[2]);
    return xf32(M_HPI - yatan2(dz, dx));
}
static void norm0(float *v)
{
    if (vec3_normalize(v, v) < 0.01f) v[0] = v[1] = v[2] = 0.0f;
}
static void look(yboss3 *o, float a, float k)
{
    o->q[0].yaw = a;
    if (a == o->yaw) return;
    o->q[0].f_3c = xf32(__builtin_fabsl(ang_delta(a, o->yaw)) * k);
}
static void look_at_player(yboss3 *o) { look(o, way_to(pos1(o), PL->pos), o->turn); }
static float wrapped(float d)
{
    while (d > PI_D) d = xf32((long double)d - 0x1.921fb6p+2);
    while (d < -PI_D) d = xf32((long double)d + 0x1.921fb6p+2);
    return d;
}

static void blend_to(yboss3 *o, int32_t m)
{
    o->state[0] = m;
    anim_snap_blend(o->mdl[0]);
    anim_set(&o->ctl[0], o->state[0], 1, 0, 0xffffffffu);
}
static void cut_to(yboss3 *o, int32_t m)
{
    o->state[0] = m;
    anim_set(&o->ctl[0], m, 0, 0, 0xffffffffu);
}
static void attack(yboss3 *o)
{
    o->atk_id = yboss3_seq() | 0x4000000u;
    o->prev[0] = o->state[0];
}
static void turning(yboss3 *o, float max, float acc)
{
    o->turn_max = by_diff(max);
    o->turn_acc = acc;
}
static void begin(yboss3 *o, float k, float max, float acc)
{
    attack(o);
    o->t = t_start(o, 1.0f, k);
    o->turn = 0.0f;
    turning(o, max, acc);
}
static void halt(yboss3 *o)
{
    o->q[0].r = 0.0f;
    o->speed_max = 0.0f;
    o->speed_acc = 0.0f;
    o->brake_n = 0;
    o->lag = 0.0f;
    o->brake = 0.0f;
}
static void vel_scale(yboss3 *o)
{
    for (int k = 0; k < 3; k++) o->q[0].vel[k] = xf32((long double)o->q[0].vel[k] * o->speed);
}
static void vel_ahead(yboss3 *o)
{
    const float a = xf32(M_HPI - o->yaw);
    o->q[0].vel[0] = xf32(input_fcos(a));
    o->q[0].vel[1] = 0.0f;
    o->q[0].vel[2] = xf32(input_fsin(a));
}
static void vel_to(yboss3 *o)
{
    for (int k = 0; k < 3; k++) o->q[0].vel[k] = xf32((long double)o->q[0].to[k] - pos1(o)[k]);
}
static void fx_end(yboss3 *o, int b)
{
    if (o->fx[b]) F(uint8_t, o->fx[b], 0x194) = 1;
    o->fx[b] = 0;
}
static void fx_ride(yboss3 *o, int32_t id)
{
    static const float k_up[3] = { 0.0f, 6.5f, 0.0f };
    o->fx[0] = 0;
    void *x = o->fx[0] = fx_spawn(id, s_o, s_o, s_i, 0, 1, &o->h.stats, 0.0f, 5.0f, 0, 0, -1);
    if (x) yfx_attach(x, &o->h.xform, k_up, s_o, s_i, 1);
}
static void *fx_plain(yboss3 *o, int32_t id, const float *at) { return fx_spawn(id, at, s_o, s_i, 0, 1, &o->h.stats, 0.0f, 1.0f, 0, 0, -1); }
static uint8_t slot_free(float t) { return 0.0f >= t && -0.01f <= t; }
/* what of the first can be hurt: its head down (one), or all of it but that */
static void open_up(yboss3 *o, uint8_t one)
{
    if (!one) F(float, o->parts[4], 0xe8) = 999.0f;
    yboss3_touch(o, one);
    if (one) F(float, o->parts[4], 0xe8) = F(float, o, 0xe8);
}
static void open_by_node(yboss3 *o, float r2)
{
    const float *m = (const float *)(const void *)model_node_world(o->mdl[0], s_node_low), *p = pos1(o);
    const float dx = xf32((long double)p[0] - m[12]), dz = xf32((long double)p[2] - m[14]);
    const float d = xf32((long double)dx * dx + (long double)dz * dz);
    if (!o->n) {
        if (!(d > r2)) return;
        open_up(o, 1);
        o->n = 1;
    } else {
        if (!(d < r2)) return;
        open_up(o, 0);
        o->n = 0;
    }
}

/* ---- the first body's acts; 1: over ---- */
/* 0x4884c8 .. 0x488692, act 17: it waits, turned to the player */
static uint8_t act_wait(yboss3 *o)
{
    if (1.0f > o->t) {
        if (o->state[0] != 0) blend_to(o, 0);
        begin(o, 1.0f, 16.0f, 0.0005f);
    }
    const float *p = pos1(o), *t = PL->pos;
    const float dx = xf32((long double)t[0] - p[0]), dz = xf32((long double)t[2] - p[2]);
    look(o, xf32(M_HPI - xf32(crt_atan2(dz, dx))), o->turn);
    if (dist2(p) < 36.0f && rnd(100) < 50) return 1;
    return o->t > (float)rnd(600);
}

/* 0x488692 .. 0x488889, act 13: shots in the air, more of them the more monsters live */
static uint8_t act_rain(yboss3 *o)
{
    if (!(o->t < 30.0f)) return 0;
    const float *m = (const float *)(const void *)model_node_world(o->mdl[0], "f_0011");
    const float at[3] = { xf32((long double)m[12] + 0.0f), xf32((long double)m[13] + 1.0f), xf32((long double)m[14] - 2.3f) };
    yxx_homing_shots(FOES / (DIFF == 0 ? 6 : DIFF == 1 ? 5 : 4) + 1, (gplayer *)(void *)o, at);
    fx_plain(o, 132, at);
    gs_play_at(139, at);
    return 1;
}

/* 0x488889 .. 0x488e5b, act 16: to one of six places */
static uint8_t act_go(yboss3 *o)
{
    static const float k_at[6][3] = { { 30.7f, 0.1f, -1.5f }, { 27.6f, 0.1f, 7.0f }, { 18.4f, 0.1f, 6.1f },
                                      { 14.1f, 0.1f, -0.5f }, { 19.4f, 0.1f, -7.3f }, { 27.3f, 0.1f, -6.1f } };
    wg_bqueue *q = &o->q[0];
    const float *p = pos1(o);
    if (1.0f > o->t) {
        int32_t i = rnd(6), n = 0;
        for (; n < 10; n++) {
            const float a = xf32((long double)q->to[0] - k_at[i][0]), b = xf32((long double)q->to[2] - k_at[i][2]), r = reach_of(1.0f);
            const float d = xf32((long double)a - b);
            if ((long double)d * d > (long double)r * r) break;
            i = rnd(6);
        }
        if (n == 10) {
            o->t = -o->pace;
            return 0;
        }
        memcpy(q->to, k_at[i], 12);
        q->r = xf32(((2.0f + (long double)DIFF) - (long double)DIFF) * 0.1f);
        o->speed = 0.0f;
        o->speed_acc = 0.001f;
        o->speed_max = pace_of(1.0f);
        o->turn = 0.0f;
        turning(o, 16.0f, 0.0015f);
        if (o->state[0] != 6) blend_to(o, 6);
        attack(o);
    }
    o->t = 1.0f;
    vel_ahead(o);
    if (p[1] > (long double)q->to[1] + 0.1f) q->vel[1] = -0.8f;
    else if (p[1] < (long double)q->to[1] - 0.1f) q->vel[1] = 0.8f;
    norm0(q->vel);
    vel_scale(o);
    if (q->to[1] > (long double)q->vel[1] + p[1] && 0.0f > q->vel[1]) q->vel[1] = xf32((long double)q->to[1] - p[1]);
    if (o->step == 0) {
        const float dx = xf32((long double)q->to[0] - p[0]), dy = xf32((long double)q->to[1] - p[1]), dz = xf32((long double)q->to[2] - p[2]);
        if ((long double)o->speed * o->speed * 900.0f > (long double)dy * dy + (long double)dx * dx + (long double)dz * dz) {
            o->step = 1;
            o->brake = 0.975f;
            o->speed_acc = 0.0f;
        }
    }
    look(o, way_to(p, q->to), o->turn);
    return 0.0f == q->r;
}

/* 0x488e5b .. 0x488fd4, act 26 */
static uint8_t act_face(yboss3 *o)
{
    if (1.0f > o->t) {
        if (o->state[0] != 0) blend_to(o, 0);
        begin(o, 1.0f, 16.0f, 0.0005f);
    }
    look_at_player(o);
    return __builtin_fabsl((long double)o->yaw - o->q[0].yaw) < 0.1f;
}

static const float k_ring[4][3] = { { 30.7f, 0.1f, -1.5f }, { 27.6f, 0.1f, 8.0f }, { 18.4f, 0.1f, 6.1f }, { 14.1f, 0.1f, -0.5f } };
static uint8_t crowded(yboss3 *o) { return dist2(pos1(o)) < 16.0f || -2.0f > pos1(o)[2]; }
static float ring_d2(const float *k, const float *p)
{
    const float dz = xf32((long double)k[2] - p[2]), dx = xf32((long double)k[0] - p[0]);
    return xf32((long double)dz * dz + (long double)dx * dx);
}
static void ring_pick(yboss3 *o)
{
    int32_t i, n = 0;
    do {
        i = (int32_t)random_u15() % 4;
        o->point = i;
        n++;
        if (16.0f < ring_d2(k_ring[i], pos1(o)) && !(ring_d2(PL->pos, k_ring[i]) == 0.0f)) break;
    } while (n < 10);
    memcpy(o->q[0].to, k_ring[i], 12);
    o->q[0].r = reach_of(0.1f);
}
/* on the way to its place: slower while it does not look where it goes; there: perhaps enough */
static uint8_t ring_walk(yboss3 *o)
{
    wg_bqueue *q = &o->q[0];
    if (0.0f == q->r) {
        o->point = -1;
        turning(o, 10.0f, 0.00075f);
        return crowded(o) && rnd(100) < 50;
    }
    vel_to(o);
    norm0(q->vel);
    vel_scale(o);
    const float d = wrapped(xf32((long double)o->yaw - q->yaw));
    if ((long double)d * d > 0.1f) {
        o->speed_max = 0.0f;
        o->speed_acc = 0.0f;
    } else {
        o->speed_max = pace_of(2.5f);
        o->speed_acc = 0.005f;
    }
    if ((long double)o->speed * o->speed * 700.0f > ring_d2(k_ring[o->point], pos1(o))) {
        o->brake = 0.95f;
        o->speed_acc = 0.0f;
    }
    return 0;
}
static void ring_clock(yboss3 *o)
{
    const float t = xf32((long double)o->t - (long double)yboss3_paced(o, 1.0f) * 0.3f);
    if (1.0f < t) o->t = t;
}

/* 0x488fd4 .. 0x48989d, act 19: around the player from place to place */
static uint8_t act_ring(yboss3 *o)
{
    uint8_t done = 0;
    wg_bqueue *q = &o->q[0];
    if (1.0f > o->t) {
        if (o->state[0] != 3 && o->state[0] != 4 && o->state[0] != 14) blend_to(o, 3);
        begin(o, 0.3f, 10.0f, 0.00075f);
        o->point = -1;
    }
    if (o->state[0] == 14 || o->state[0] == 4) {
        if (o->point == -1 && crowded(o)) {
            ring_pick(o);
            o->speed_acc = 0.001f;
            o->speed_max = pace_of(2.5f);
            o->brake = 0.0f;
            o->brake_n = 0;
            o->lag = 0.0f;
            turning(o, 10.0f, 0.00075f);
        }
        if (o->point != -1) {
            done = ring_walk(o);
            ring_clock(o);
        }
    }
    if (o->step == 0) {
        o->t = xf32((long double)o->t - (long double)o->pace * 0.7f);
        look_at_player(o);
        if ((o->t > 120.0f && rnd(100) < 5) || 180.0f < o->t) {
            o->step = 1;
            o->t = 90.0f;
            halt(o);
        }
    }
    if (o->step != 0) {
        o->n = 0;
        if (o->t > 120.0f && over(&o->ctl[0])) done = 1;
    }
    if (o->state[0] == 4 && (0.0f == q->r || (1.0f > o->brake && 0.0f < o->brake)) && 0.03491f > q->f_3c) blend_to(o, 14);
    else if (o->state[0] == 14) {
        if (!(0.0f == q->r)) {
            if (!(1.0f > o->brake) || !(0.0f < o->brake)) blend_to(o, 4);
            else if (!(0.03491f > q->f_3c)) blend_to(o, 4);
        } else if (!(0.03491f > q->f_3c)) blend_to(o, 4);
    }
    return done;
}

/* a bolt from a hand: the first free of ten */
static void bolt(yboss3 *o, const float *at, float dx, float dy, float dz)
{
    for (int i = 0; i < 10; i++) {
        if (!slot_free(o->bolt_t[i])) continue;
        void *x = fx_spawn(212, at, s_o, s_i, 0, 1, &o->h.stats, 10.0f, 9.0f, 2, 0, -1);
        o->bolt_t[i] = 105.0f;
        o->bolt_fx[i] = x;
        o->bolt_v[i][0] = xf32((long double)dx * 0.05f);
        o->bolt_v[i][1] = xf32((long double)dy * 0.05f);
        o->bolt_v[i][2] = xf32((long double)dz * 0.05f);
        return;
    }
}
static void both_hands(yboss3 *o)
{
    const float *m = (const float *)(const void *)model_node_world(o->mdl[0], s_node_a);
    const float at[3] = { m[12], m[13], m[14] }, dx = m[8], dz = m[10];
    const float rot[3] = { 0.0f, xf32(M_HPI - yatan2(dz, dx)), 0.0f };
    fx_spawn(131, at, rot, s_i, 0, 1, &o->h.stats, 0.0f, 1.0f, 0, 0, -1);
    bolt(o, at, dx, 0.0f, dz);
    m = (const float *)(const void *)model_node_world(o->mdl[0], s_node_b);
    float d[3] = { m[8], 0.0f, m[10] };
    norm0(d);
    const float at2[3] = { m[12], m[13], m[14] };
    const float rot2[3] = { 0.0f, xf32(M_HPI - xf32(crt_atan2(m[10], m[8]))), 0.0f };
    fx_spawn(131, at2, rot2, s_i, 0, 1, &o->h.stats, 0.0f, 1.0f, 0, 0, -1);
    bolt(o, at2, d[0], d[1], d[2]);
    gs_play_at(142, pos1(o));
}

/* 0x48989d .. 0x48a0ae, act 20: a bolt from each hand, up to five times */
static uint8_t act_bolts(yboss3 *o)
{
    uint8_t done = 0;
    const pstats *s = &o->h.stats;
    if (1.0f > o->t) {
        if (o->state[0] == 14) blend_to(o, 4);
        else if (o->state[0] != 3 && o->state[0] != 4) blend_to(o, 3);
        begin(o, 1.0f, 12.0f, 0.0015f);
        look_at_player(o);
    }
    if ((uint32_t)o->step < 6) look_at_player(o);
    if (o->step == 7) {
        o->t = 170.0f;
        done = over(&o->ctl[0]);
    }
    uint8_t fire = 0;
    if (35.0f < o->t && o->step == 0) {
        o->step = 1;
        fire = 1;
    } else if (o->t > 55.0f && o->step == 1) {
        fire = (long double)s->max_hp / 6.0f > s->hp;
        o->step = 2;
    } else if (75.0f < o->t && o->step == 2) {
        o->step = 3;
        fire = 1;
    } else if (95.0f < o->t && o->step == 3) {
        fire = (long double)s->max_hp / 6.0f > s->hp;
        o->step = 4;
    } else if (o->t > 115.0f && o->step == 4) {
        fire = (long double)s->max_hp / 3.0f > s->hp;
        o->step = 5;
    } else if (135.0f < o->t && o->step == 5) o->step = 6;
    else if (175.0f < o->t && o->step == 6) o->step = 7;
    if (fire) both_hands(o);
    return done;
}

/* (x, z) of a matrix's way turned by a about y */
static void turned(float *d, float x, float z, float a)
{
    d[0] = xf32(input_fcos(a) * x + input_fsin(a) * z);
    d[1] = 0.0f;
    d[2] = xf32(input_fcos(a) * z - input_fsin(a) * x);
}
static void ball(yboss3 *o, const float *m, const float *d)
{
    xx_projectile((struct gplayer *)(void *)o, 2, 211, m[12], m[13], m[14], d[0], d[1], d[2], 0.1f, 0.001f, 0.0f, 2.0f, 1.0f, 0, 0, 0, 0.0f, 0.0f, 3.0f, 240.0f, 0.0f);
}
static void fan(yboss3 *o, const float *a, const float *b, float wa, float wb)
{
    float da[3], db[3];
    turned(da, a[8], a[10], wa);
    turned(db, b[8], b[10], wb);
    norm0(da);
    norm0(db);
    ball(o, a, da);
    ball(o, b, db);
}
static void fan_flash(yboss3 *o, const float *a, const float *b)
{
    const float rot[3] = { 0.0f, xf32(M_HPI - yatan2(a[10], a[8])), 0.0f };
    const float pa[3] = { a[12], a[13], a[14] }, pb[3] = { b[12], b[13], b[14] };
    fx_spawn(131, pa, rot, s_i, 0, 1, &o->h.stats, 0.0f, 1.0f, 0, 0, -1);
    fx_spawn(131, pb, rot, s_i, 0, 1, &o->h.stats, 0.0f, 1.0f, 0, 0, -1);
}
/* 0x48aa06 .. 0x48b6f3: a call of the barrage: fans that open, that close, three at once, that open wider */
static void barrage(yboss3 *o)
{
    const uint32_t n = ++o->n;
    const float *a = (const float *)(const void *)model_node_world(o->mdl[0], s_node_a);
    const float *b = (const float *)(const void *)model_node_world(o->mdl[0], s_node_b);
    float w;
    if (n < 21) {
        if (n % 5) return;
        w = xf32((long double)(n / 5) * 0.12217f - 0.24435f);
    } else if (n < 31) return;
    else if (n < 51) {
        if (n % 5) return;
        w = xf32((long double)xf32((long double)((int32_t)n / 5 - 6) * -0.12217f) + 1.22173f);
    } else if (n < 69) return;
    else if (n == 69) {
        float wa = 0.12217f, wb = -0.12217f, k = 0.12217f;
        for (int i = 0; i < 3; i++) {
            fan(o, a, b, wa, wb);
            wa = xf32(0.12217f - (long double)k);
            wb = xf32((long double)k - 0.12217f);
            k = xf32((long double)k + 0.10472f);
        }
        fan_flash(o, a, b);
        return;
    } else if (n < 92) return;
    else if (n < 112) {
        if (n & 3) return;
        w = xf32((long double)xf32((long double)((int32_t)n / 4 - 24) * 0.12217f) + 0.17453f);
    } else {
        if (n >= 140) o->step = 0;
        return;
    }
    fan(o, a, b, -w, w);
    fan_flash(o, a, b);
    gs_play_at(144, pos1(o));
}

/* 0x48a0ae .. 0x48b7eb, act 21: as 19, and the barrage */
static uint8_t act_barrage(yboss3 *o)
{
    uint8_t done = 0;
    if (1.0f > o->t) {
        if (o->state[0] == 14) blend_to(o, 4);
        else if (o->state[0] != 3 && o->state[0] != 4) blend_to(o, 3);
        begin(o, 0.3f, 10.0f, 0.00075f);
        o->point = -1;
        o->n = 1;
    }
    if (o->state[0] == 4) {
        if (o->point == -1 && o->step != 1 && crowded(o)) {
            ring_pick(o);
            o->speed_acc = 0.005f;
            o->speed_max = pace_of(2.5f);
            o->brake = 0.0f;
            o->brake_n = 0;
            o->lag = 0.0f;
            turning(o, 30.0f, 0.0023f);
            o->step = 0;
        }
        if (o->point != -1) {
            done = ring_walk(o);
            ring_clock(o);
        }
    }
    if (o->step != 1) {
        o->t = xf32((long double)o->t - (long double)yboss3_paced(o, 1.0f) * 0.7f);
        const float a = way_to(pos1(o), PL->pos);
        if (o->step != 2) {
            const float d = wrapped(xf32((long double)o->yaw - a));
            turning(o, 30.0f, 0.0015f);
            if ((long double)d * d < 0.05f && o->t > 15.0f && 0.0f == o->q[0].r && o->state[0] == 4) {
                o->n = 0;
                o->step = 2;
                turning(o, 0.1f, 0.00005f);
            }
        }
        look(o, a, o->turn);
    }
    if (o->step == 2)
        for (int32_t k = (DIFF == 1 && o->n % 3 == 0) || DIFF >= 2 ? 2 : 1; k > 0; k--) barrage(o);
    if (270.0f < o->t) o->t = 270.0f;
    if (o->step == 0 && ((o->t > 55.0f && rnd(100) < 5) || o->t > 60.0f)) {
        o->step = 1;
        o->t = 90.0f;
        halt(o);
    }
    if (o->step == 1) {
        o->n = 0;
        if (o->t > 120.0f && over(&o->ctl[0])) done = 1;
    }
    return done;
}

/* 0x48b7eb .. 0x48b88c, act 22: up again */
static uint8_t act_rise(yboss3 *o)
{
    if (!(1.0f > o->t)) return over(&o->ctl[0]);
    if (o->state[0] != 5) blend_to(o, 5);
    attack(o);
    o->t = t_start(o, 1.0f, 1.0f);
    return 0;
}

/* 0x48b88c .. 0x48b947, act 18 */
static void act_turn(yboss3 *o)
{
    const float a = way_to(pos1(o), PL->pos);
    o->q[0].yaw = a;
    if (a == o->yaw) return;
    o->q[0].f_3c = xf32(__builtin_fabsl(ang_delta(a, o->yaw)) * (0.015f * (long double)DIFF + 0.01f) * 3.0f);
}

static void crouch(yboss3 *o)
{
    o->n = 0;
    o->n2 = 0;
    o->t = t_start(o, 1.0f, 0.5f);
    if (o->state[0] != 2) cut_to(o, 2);
    attack(o);
    o->point = 0;
}
static void crouch_fx(yboss3 *o, int32_t id, int32_t se)
{
    static const float k_s[3] = { 1.5f, 1.5f, 1.5f };
    if (o->state[0] != 2 || o->point != 0 || !(135.0f < o->ctl[0].t)) return;
    const float *p = pos1(o);
    const float at[3] = { xf32((long double)p[0] + 0.0f), xf32((long double)p[1] + 6.5f), xf32(0.0f + (long double)p[2]) };
    fx_spawn(id, at, s_o, k_s, 0, 1, &o->h.stats, 0.0f, 1.0f, -1, 0, -1);
    o->point = 1;
    gs_play_at(se, p);
}

/* the whirl's blow, every tenth call: whoever is near its effect, by the boss's own numbers changed for the while */
static void whirl_hit(yboss3 *o)
{
    const float *c = &F(float, o->fx[0], 0x50), *t = PL->pos;
    const float dx = xf32((long double)t[0] - c[0]), dy = xf32((long double)t[1] - c[1]), dz = xf32((long double)t[2] - c[2]);
    if (!((long double)dx * dx + (long double)dy * dy + (long double)dz * dz < 56.25f)) return;
    float at[3];
    float *hit = &F(float, o, 0x11c), *str = &F(float, o, 0xe4), *r = &F(float, o, 0x144);
    memcpy(at, hit, 12);
    const float str0 = *str, r0 = *r;
    const uint8_t kind = F(uint8_t, o, 0x148);
    memcpy(hit, pos1(o), 12);
    F(uint8_t, o, 0x148) = 2;
    *str = xf32((long double)*str + 15.0f);
    *r = 20.0f;
    if (DIFF == 1) *str = xf32((long double)*str + 10.0f);
    if (DIFF >= 2) *str = xf32((long double)*str + 10.0f);
    hit_player((ghit_src *)(void *)o, PL, 1);
    memcpy(hit, at, 12);
    F(uint8_t, o, 0x148) = kind;
    *str = str0;
    *r = r0;
}

/* 0x48b947 .. 0x48c466, act 23: it whirls after the player */
static uint8_t act_whirl(yboss3 *o)
{
    wg_bqueue *q = &o->q[0];
    const float *p = pos1(o);
    if (10.0f < o->t && o->step == 0 && o->state[0] == 2 && over(&o->ctl[0])) {
        o->step = 1;
        if (o->state[0] != 7) {
            blend_to(o, 7);
            gs_play_at(130, p);
        }
        attack(o);
        o->speed = 0.0f;
        o->speed_max = 0.0f;
        o->turn = 0.0f;
        o->turn_max = 0.0f;
        o->turn_acc = 0.0f;
        o->t = t_start(o, 30.0f, 0.5f);
    } else if (1.0f > o->t) crouch(o);
    crouch_fx(o, 127, 128);
    open_by_node(o, 36.0f);
    if (o->step == 0) {
        const long double a = (long double)yboss3_paced(o, 1.0f) * 0.5f;
        o->t = xf32(o->t - (a - yboss3_paced(o, 0.75f) * (1.0f - o->h.stats.hp / ((long double)o->h.stats.max_hp * 0.5f))));
    } else o->t = xf32((long double)o->t - (long double)yboss3_paced(o, 1.0f) * 0.5f);
    if (o->state[0] == 8) {
        if (!o->n2) gs_play_at(148, p);
        if (o->fx[0] && o->n2 % 10 == 0) whirl_hit(o);
        o->n2++;
        q->r = reach_of(0.1f);
        o->speed_acc = 0.005f;
        o->speed_max = pace_of(0.1f);
        o->lag = 0.0f;
        o->brake = 0.0f;
        o->brake_n = 0;
        o->turn_max = by_diff(0.5f);
        o->turn_acc = 0.0f;
        o->turn = by_diff(0.5f);
        if (DIFF >= 1) {
            q->r = xf32(2.0f * (long double)q->r);
            o->speed_max = pace_of(DIFF == 1 ? 0.2f : 0.3f);
            o->speed_acc = 0.0075f;
            o->turn_max = by_diff(DIFF == 1 ? 0.8f : 1.0f);
            o->turn = by_diff(DIFF == 1 ? 0.8f : 1.0f);
        }
        vel_ahead(o);
        norm0(q->vel);
        vel_scale(o);
        for (int k = 0; k < 3; k++) q->to[k] = xf32((long double)p[k] + q->vel[k]);
        look_at_player(o);
    }
    if (o->step == 1 && o->fx[0] && F(uint8_t, o->fx[0], 0x194)) fx_ride(o, 86);
    if (135.0f < o->t && o->step == 1 && over(&o->ctl[0])) {
        o->step = 2;
        o->t = 125.0f;
        cut_to(o, 9);
        attack(o);
        fx_end(o, 0);
    }
    if (!(135.0f < o->t) || o->step != 2 || !over(&o->ctl[0])) return 0;
    if (o->state[0] != 0) blend_to(o, 0);
    gs_play_at(132, p);
    return 1;
}

/* drops around it, h away at the ground: n of them from the points of its body */
static void drops(yboss3 *o, int32_t n, float h)
{
    int32_t i = rnd(50);
    if (n <= 0) return;
    const int32_t k = crt_ftol(x87_rt(50.0L) / n + 0.5f);
    const float *p = pos1(o);
    for (; n > 0; n--) {
        i += rnd(k) + 1;
        if (i > 49) i -= 50;
        char name[16];
        snprintf(name, sizeof name, "f_%04d", (int)(i + 11));
        const float *m = (const float *)(const void *)model_node_world(o->mdl[0], name);
        float at[3] = { m[12], m[13], m[14] };
        while (10.0f < at[1] && 2.0f > at[1]) {                          /* retail's: never both */
            snprintf(name, sizeof name, "f_%04d", (int)(rnd(50) + 11));
            m = (const float *)(const void *)model_node_world(o->mdl[0], name);
            memcpy(at, m + 12, 12);
        }
        const float dx = xf32((long double)p[0] - at[0]), dz = xf32((long double)p[2] - at[2]);
        const float d2 = xf32((long double)dz * dz + (long double)dx * dx);
        const float far_ = xf32((long double)h - actor_sqrt(&d2));
        const float a = xf32((long double)(rnd(30) - 15) * PI_D / 180.0f);
        const float down = xf32(crt_atan2(at[1], far_));
        float v[3] = { xf32((long double)at[0] - p[0]), 0.0f, xf32((long double)at[2] - p[2]) };
        norm0(v);
        const float c = xf32(input_fcos(down));
        const float y = xf32(input_fsin(down) * -1.0f), x = xf32((long double)c * v[0]), z = xf32((long double)c * v[2]);
        turned(v, x, z, a);
        v[1] = y;
        norm0(v);
        for (int j = 0; j < 90; j++) {
            if (!slot_free(o->drop_t[j])) continue;
            xx_projectile((struct gplayer *)(void *)o, 2, 216, at[0], at[1], at[2], v[0], v[1], v[2], 0.4f, 0.0f, 0.0f, 10.0f, 5.0f, 0, 0, 0, 0.0f, 0.0f, 3.0f, 240.0f, 0.0f);
            o->drop_t[j] = 45.0f;
            for (int q = 0; q < 3; q++) o->drop_v[j][q] = xf32((long double)v[q] * 0.4f);
            memcpy(o->drop_at[j], at, 12);
            break;
        }
    }
}

/* 0x48c466 .. 0x48d114, act 24: it glows and throws drops six times */
static uint8_t act_drops(yboss3 *o)
{
    const float *p = pos1(o);
    if (20.0f < o->t && o->step == 0 && o->state[0] == 2 && over(&o->ctl[0])) {
        o->step = 1;
        if (o->state[0] != 12) {
            cut_to(o, 12);
            gs_play_at(131, p);
            gs_play_at(152, p);
        }
        attack(o);
        o->turn = 0.0f;
        o->turn_max = 0.0f;
        o->turn_acc = 0.0f;
        o->t = t_start(o, 30.0f, 0.5f);
    } else if (1.0f > o->t) crouch(o);
    crouch_fx(o, 128, 129);
    const float m = o->ctl[0].t;
    if (o->state[0] == 12) {
        if (m >= 330.0f && 350.0f >= m) {
            const float k = xf32(20.0f - ((long double)m - 330.0f)), v = xf32((long double)k * k / 400.0f);
            o->glow_a = v;
            o->glow_b = xf32(1.0f - (long double)v);
        }
    } else if (o->state[0] == 10) {
        o->glow_a = 0.0f;
        o->glow_b = 1.0f;
    } else if (o->state[0] == 13) {
        if (m >= 390.0f && m <= 410.0f) {
            const float k = xf32(20.0f - ((long double)m - 390.0f)), v = xf32((long double)k * k / 400.0f);
            o->glow_b = v;
            o->glow_a = xf32(1.0f - (long double)v);
        }
    }
    if (o->step == 1 && o->state[0] == 10) {
        o->t = t_start(o, 30.0f, 0.5f);
        o->step = 2;
    }
    open_by_node(o, 25.0f);
    const float k = xf32((long double)o->pace * 1.25f);
    const float t = xf32(o->t - ((long double)o->pace * 0.5f - (1.0f - o->h.stats.hp / (0.5f * (long double)o->h.stats.max_hp)) * k));
    o->t = t;
    int32_t n = 0;
    float h = 0.0f;
    if ((t > 50.0f && o->step == 2) || (170.0f < t && o->step == 5)) n = 12, h = 9.0f;
    else if ((85.0f < t && o->step == 3) || (t > 205.0f && o->step == 6)) n = 24, h = 12.0f;
    else if ((t > 120.0f && o->step == 4) || (t > 240.0f && o->step == 7)) n = 36, h = 15.0f;
    if (n) {
        o->step++;
        gs_play_at(146, p);
    }
    drops(o, n, h);
    if (260.0f < o->t) o->t = 251.0f;
    if (250.0f < o->t && o->step == 8 && over(&o->ctl[0])) {
        o->step = 9;
        o->t = 240.0f;
        cut_to(o, 13);
        attack(o);
        fx_end(o, 0);
        return 0;
    }
    if (!(o->t > 250.0f) || o->step != 9 || !over(&o->ctl[0])) return 0;
    o->glow_a = 1.0f;
    o->glow_b = 0.0f;
    if (o->state[0] != 0) blend_to(o, 0);
    gs_play_at(133, p);
    return 1;
}

static void burst(yboss3 *o, const float *at)
{
    static const float k_rot[3] = { 0.0f, 0x1.921fb6p+1f, 0.0f };
    fx_spawn(138, at, k_rot, s_i, 0, 1, &o->h.stats, 0.0f, 1.0f, 0, 0, -1);
}
static void shaken(int32_t n, float a, float b, float c)
{
    *G.shake_t = n;
    G.shake[0] = a;
    G.shake[1] = b;
    G.shake[2] = c;
}

/* 0x48d114 .. 0x48d5a6, act 14: the fight's opening */
static void act_open(yboss3 *o)
{
    const float *p = pos1(o);
    if (1.0f > o->t) {
        o->t = t_start(o, 1.0f, 1.0f);
        o->step = 0;
    }
    if (300.0f <= o->t && 330.0f > o->t && o->step == 0) {
        *G.cam_blend = 3;
        *G.cam_rate = 0.015f;
        o->step = 1;
    }
    if (330.0f <= o->t && o->t < 420.0f) {
        shaken(90, 0.05f, 0.1f, 0.05f);
        if (o->step == 1) {
            gs_play_at(449, p);
            o->step = 2;
        }
    }
    float at[3] = { p[0], xf32((long double)p[1] + 6.5f), xf32((long double)p[2] - 3.0f) };
    if (o->t >= 420.0f && o->t <= 450.0f) {
        shaken(10, 1.0f, 1.0f, 1.0f);
        if (o->step == 2) {
            burst(o, at);
            o->step = 3;
            gs_play_at(150, p);
        }
    }
    if (!(o->t > 450.0f)) return;
    o->act = 15;
    o->t = t_start(o, 0.0f, 1.0f);
    burst(o, at);
    at[0] = xf32((long double)at[0] - 3.0f);
    at[1] = xf32(3.0f + (long double)at[1]);
    burst(o, at);
    at[0] = xf32((long double)at[0] + 6.0f);
    burst(o, at);
    at[1] = xf32((long double)at[1] - 6.0f);
    burst(o, at);
    at[0] = xf32((long double)at[0] - 6.0f);
    burst(o, at);
}

/* 0x48d5a6 .. 0x48d80d, act 15: down to the ground before the player */
static uint8_t act_down(yboss3 *o)
{
    uint8_t done = 0;
    wg_bqueue *q = &o->q[0];
    if (1.0f > o->t) {
        q->r = reach_of(0.1f);
        o->brake_n = 0;
        o->lag = 0.0f;
        o->speed = pace_of(0.5f);
        o->speed_max = pace_of(0.5f);
        o->turn = by_diff(2.0f);
        turning(o, 2.0f, 0.0f);
        q->to[0] = pos1(o)[0];
        q->to[1] = 0.0f;
        q->to[2] = 11.5f;
        o->step = 1;
        o->brake = 0.9f;
    }
    vel_to(o);
    if (o->step != 0 && q->vel[1] < 0.1f) {
        o->step = 0;
        done = 1;
    }
    norm0(q->vel);
    vel_scale(o);
    look_at_player(o);
    if (0.01f >= q->r) {
        q->f_3c = 0.0f;
        done = 1;
    }
    return done;
}

/* ---- the second body's acts ---- */
static float *pos2(yboss3 *o) { return &o->xform2[12]; }
static void set2(yboss3 *o, int32_t m, int32_t blend)
{
    if (blend) anim_snap_blend(o->mdl[1]);
    anim_set(&o->ctl[1], m, blend, 0, 0xffffffffu);
    o->prev[1] = m;
    o->state[1] = m;
}
static void look2(yboss3 *o) { o->q[1].yaw = way_to(pos2(o), PL->pos); }
static void hole(yboss3 *o, float *at)                                   /* its hole in the ground, at the surface */
{
    at[0] = pos2(o)[0];
    at[1] = 0.0f;
    at[2] = pos2(o)[2];
}

/* 0x48d876 .. 0x48de7b, act 2: it comes out and dives at the player */
static uint8_t act2_leap(yboss3 *o)
{
    uint8_t done = 0;
    wg_bqueue *q = &o->q[1];
    float *p = pos2(o);
    if (1.0f > o->t2) {
        float at[3];
        hole(o, at);
        at[1] = 0.0f;
        fx_plain(o, 210, at);
        fx_plain(o, 214, at);
        fx_end(o, 1);
        o->fx[1] = fx_plain(o, 134, at);
        o->t2 = t_start(o, 1.0f, 1.0f);
        memcpy(q->to, p, 12);
        o->lag2 = 0.5f;
        o->speed2 = 0.0f;
        o->turn2_max = by_diff(1.0f);
        o->speed2_acc = 0.01f;
        o->speed2_max = pace_of(5.0f);
        q->r = reach_of(0.5f);
        q->f_3c = by_diff(12.0f);
        memset(q->vel, 0, 12);
        look2(o);
        set2(o, 2, 0);
        gs_play_at(134, p);
    }
    o->on2 = 10.0f < o->t2;
    if (40.0f < o->t2 && over(&o->ctl[1])) {
        o->t2 = 40.0f;
        done = 1;
        if (0.0f > p[1]) p[1] = 0.0f;
    }
    if (o->t2 < 25.0f) look2(o);
    q->to[1] = 0.0f;
    if (0.0f < p[1]) {
        p[1] = 0.0f;
        q->r = 0.0f;
        o->brake2 = 0.0f;
        o->brake2_n = 0;
        memset(q->vel, 0, 12);
    }
    if (p[1] < -0.2f && 18.0f < o->t2) {
        done = 0;
        o->t2 = t_start(o, 18.0f, 1.0f);
        q->r = reach_of(0.5f);
        const float dx = xf32((long double)q->to[0] - p[0]), dy = xf32((long double)q->to[1] - p[1]), dz = xf32((long double)q->to[2] - p[2]);
        const float d = xf32((long double)dy * dy + (long double)dx * dx + (long double)dz * dz);
        if ((long double)q->vel[1] * q->vel[1] + (long double)q->vel[0] * q->vel[0] + (long double)q->vel[2] * q->vel[2] > d) {
            norm0(q->vel);
            const float s = actor_sqrt(&d);
            for (int k = 0; k < 3; k++) q->vel[k] = xf32((long double)q->vel[k] * s);
        }
        if (d < (long double)o->speed2 * o->speed2) o->speed2 = xf32((long double)actor_sqrt(&d) * 0.9f);
    }
    o->point = 1;
    return done;
}

/* 0x48de7b .. 0x48df2a and 0x48df74, act 3: up, waiting: near, it strikes */
static uint8_t act2_wait(yboss3 *o)
{
    o->on2 = 1;
    if (rnd(100) < 35 && dist2(pos2(o)) < 64.0f) {
        o->act2 = yboss3_ahead(o) ? 4 : 5;
        o->t2 = t_start(o, 0.0f, 1.0f);
        o->struck = 0;
        return 0;
    }
    return 150.0f < o->t2 && over(&o->ctl[1]);
}

/* 0x48df97 .. 0x48e2d2, act 1: it brings monsters */
static uint8_t act2_call(yboss3 *o)
{
    const float *p = pos2(o);
    if (1.0f > o->t2) set2(o, 3, 1);
    if (crt_ftol(yfloor(o->ctl[1].t)) == 122 && o->n == 0) {
        o->n = 1;
        const float *m = (const float *)(const void *)model_node_world(o->mdl[1], s_node_club);
        float d[3] = { xf32((long double)m[12] - p[0]), 0.0f, xf32((long double)m[14] - p[2]) };
        norm0(d);
        d[0] = xf32((long double)d[0] * 1.5f);
        d[2] = xf32(1.5f * (long double)d[2]);
        const float x = xf32((long double)d[0] + m[12]), y = xf32((long double)m[13] - 0.5f), z = xf32((long double)d[2] + m[14]);
        int32_t n = rnd(3) ? 1 : 2;
        if (DIFF >= 1 && rnd(100) < 5 * DIFF * DIFF) n++;
        if (n > 6 - FOES) n = 6 - FOES;
        for (; n > 0; n--) {
            const float rx = xf32((long double)(rnd(30) - 15) / 100.0f);
            const float rz = xf32((long double)(rnd(30) - 15) / 100.0f);
            const float at[3] = { xf32((long double)rx + x), xf32(0.0f + (long double)y), xf32((long double)rz + z) };
            uint32_t u[3];
            memcpy(u, at, 12);
            yactor_spawn(62, u[0], u[1], u[2], 180, (uint32_t)DIFF + 17);
        }
        gs_play_at(138, p);
    }
    const uint8_t done = 70.0f < o->t2 && over(&o->ctl[1]);
    o->on2 = 1;
    return done;
}

/* 0x48e2d2 .. 0x48e714, act 6: back into its hole */
static uint8_t act2_dive(yboss3 *o)
{
    uint8_t done = 0;
    wg_bqueue *q = &o->q[1];
    float *p = pos2(o), at[3];
    if (1.0f > o->t2) {
        hole(o, at);
        fx_plain(o, 210, at);
        o->t2 = t_start(o, 1.0f, 1.0f);
        memcpy(q->to, p, 12);
        o->lag2 = 0.5f;
        o->speed2 = 0.0f;
        o->speed2_acc = 0.01f;
        o->speed_max = 0.0f;
        q->r = 0.0f;
        set2(o, 1, 1);
    }
    if (o->t2 > 27.0f && o->n == 0) {
        hole(o, at);
        fx_plain(o, 210, at);
        fx_plain(o, 214, at);
        o->n = 1;
        fx_end(o, 1);
        fx_plain(o, 135, at);
        gs_play_at(135, p);
    }
    o->on2 = !(32.0f < o->t2);
    if (o->t2 > 50.0f && over(&o->ctl[1])) {
        done = 1;
        o->t2 = 50.0f;
        if (-1.0f < p[1]) {
            p[1] = -1.0f;
            q->to[1] = -1.0f;
        }
    }
    if (o->t2 > 30.0f && 37.0f > o->t2) {
        q->to[1] = -1.0f;
        o->speed2_acc = 0.01f;
        q->r = reach_of(0.5f);
        o->speed2_max = pace_of(5.0f);
    }
    if (0.0f < q->to[1]) q->to[1] = 0.0f;
    o->point = 1;
    return done;
}

static uint8_t strike_over(yboss3 *o)
{
    const uint8_t done = o->t2 > 30.0f && over(&o->ctl[1]);
    o->on2 = 1;
    return done;
}

/* 0x48e714 .. 0x48ea71, act 4: a blow ahead that shakes the ground */
static uint8_t act2_slam(yboss3 *o)
{
    wg_bqueue *q = &o->q[1];
    const float *p = pos2(o);
    if (1.0f > o->t2) {
        set2(o, 5, 0);
        o->t2 = t_start(o, 1.0f, 1.0f);
        memcpy(q->to, p, 12);
        o->lag2 = 0.5f;
        o->speed2 = pace_of(2.0f);
        o->turn2_max = by_diff(1.0f);
        o->speed2_acc = 0.0f;
        q->r = 0.0f;
        q->f_3c = by_diff(4.0f);
        o->point = 0;
    }
    if (189.0f > o->ctl[1].t && o->state[1] == 5) look2(o);
    if (crt_ftol(o->ctl[1].t) == 189 && o->point == 0) {
        o->point = 1;
        const float *m = (const float *)(const void *)model_node_world(o->mdl[1], s_node_club);
        float d[3] = { xf32((long double)m[12] - p[0]), 0.0f, xf32((long double)m[14] - p[2]) };
        norm0(d);
        const float at[3] = { xf32((long double)d[0] + m[12]), xf32((long double)d[1] + 0.0f), xf32((long double)d[2] + m[14]) };
        fx_spawn(129, at, s_o, s_i, 0, 1, &o->h.stats, 3.0f, 1.0f, 2, 0, -1);
        shaken(15, 0.15f, 0.3f, 0.15f);
        gs_play_at(137, p);
    }
    return strike_over(o);
}

/* 0x48ea71 .. 0x48ebda, act 5: a sweep */
static uint8_t act2_sweep(yboss3 *o)
{
    static const float k_s[3] = { -1.2f, 1.2f, 1.2f };
    const float *p = pos2(o);
    if (1.0f > o->t2) {
        set2(o, 4, 0);
        o->t2 = t_start(o, 1.0f, 1.0f);
        o->point = 0;
        gs_play_at(136, p);
    }
    if (crt_ftol(o->ctl[1].t) >= 141 && o->point == 0) {
        o->point = 1;
        const float rot[3] = { 0.0f, xf32((long double)o->yaw2 - 0x1.921fb6p+0), 0.0f }, at[3] = { p[0], xf32((long double)p[1] + 1.0f), p[2] };
        fx_spawn(130, at, rot, k_s, 0, 1, &o->h.stats, 3.0f, 1.0f, 2, 0, -1);
    }
    return strike_over(o);
}

static uint8_t lie(yboss3 *o)
{
    if (o->state[1] == 1) return 0;
    anim_set(&o->ctl[1], 1, 0, 25, 0xffffffffu);
    o->state[1] = 1;
    o->prev[1] = 1;
    return 1;
}
/* 0x48ec07 .. 0x48ec9a, act 7: under the ground a while */
static uint8_t act2_under(yboss3 *o)
{
    if (lie(o)) pos2(o)[1] = -1.0f;
    if (!(o->t2 > 60.0f)) return 0;
    const int32_t r = (int32_t)random_u15();
    if (r % crt_ftol(o->t2) <= 60) return 0;
    o->on2 = 0;
    o->n = 0;
    return 1;
}

/* 0x48ec9a .. 0x48ed6a, act 8: deep until few monsters are left */
static uint8_t act2_deep(yboss3 *o)
{
    lie(o);
    o->t2 = -o->pace;
    pos2(o)[1] = -7.0f;
    o->q[1].to[1] = -7.0f;
    if (!((FOES < 3 && rnd(1000) < 5) || (FOES < 2 && rnd(1000) < 20) || FOES < 1)) return 0;
    o->on2 = 0;
    o->n = 0;
    pos2(o)[1] = -0.4f;
    o->q[1].to[1] = -0.4f;
    return 1;
}

/* 0x48ed6a .. 0x48ef68, act 10: under the ground to another place */
static uint8_t act2_move(yboss3 *o)
{
    wg_bqueue *q = &o->q[1];
    const float *p = pos2(o);
    if (1.0f > o->t2) {
        q->to[0] = xf32((long double)(rnd(110) + 165) / 10.0f);
        q->to[1] = p[1];
        q->to[2] = xf32((long double)(rnd(100) - 55) / 10.0f);
        o->lag2 = 0.2f;
        o->speed2 = pace_of(2.0f);
        o->turn2_max = by_diff(1.0f);
        o->speed2_acc = 0.001f;
        q->r = reach_of(0.5f);
        q->f_3c = by_diff(12.0f);
        q->yaw = way_to(p, q->to);
        o->point = 1;
        o->brake = 0.95f;
    }
    if (!(0.01f > q->r)) {
        const float dx = xf32((long double)q->to[0] - p[0]), dy = xf32((long double)q->to[1] - p[1]), dz = xf32((long double)q->to[2] - p[2]);
        if (!((long double)dx * dx + (long double)dy * dy + (long double)dz * dz < 0.2f)) return 0;
    }
    o->on2 = 0;
    return 1;
}

/* the monsters fall with it: the first that lives from i on; its index, or n */
static uint32_t fell(yboss3 *o, uint32_t i, uint8_t dice)
{
    static const float k_s[3] = { 1.2f, 1.2f, 1.2f };
    const uint32_t n = *g_ysound.n_actors;
    gplayer *const *v = *g_ysound.actors;
    for (; i < n; i++) {
        if (dice && rnd(100) >= 10) continue;
        gplayer *a = v[i];
        if (a == PL || !(1.0f <= F(float, a, 0xd8)) || (F(uint8_t, a, 0x16c) & 0x80) || !(F(uint8_t, a, 0xa0) & 8)) continue;
        F(float, a, 0xd8) = 0.0f;
        if (F(int32_t, a, 0x928) != 5) chan_motion((gchan *)(void *)&F(uint8_t, a, 0x8b0), 5, 0);
        const float at[3] = { xf32((long double)a->pos[0] + 0.0f), xf32((long double)a->pos[1] + 0.2f), xf32(0.0f + (long double)a->pos[2]) };
        fx_spawn(136, at, s_o, k_s, 0, 1, &o->h.stats, 3.0f, 1.0f, 2, 0, -1);
        break;
    }
    return i;
}

/* 0x48ef68 .. 0x48f724, act 11: beaten, it melts away */
static void act2_die(yboss3 *o)
{
    if (1.0f > o->t2) {
        o->t2 = t_start(o, 1.0f, 1.0f);
        o->n = 0;
    }
    if (o->t2 > 120.0f) {
        o->alpha[1] = xf32((long double)o->alpha[1] - (long double)yboss3_paced(o, 1.0f) * 0.006f);
        o->t2 = xf32(121.0f - (long double)yboss3_paced(o, 1.0f));
    }
    if (0.25f < o->alpha[1]) {
        float s0 = 2.4f, s1 = 4.0f, s2 = 3.5f;
        char name[16];
        snprintf(name, sizeof name, "f_%04d", (int)(rnd(7) + 3));
        const float *m = (const float *)(const void *)model_node_world(o->mdl[1], name);
        const float at[3] = { m[12], m[13], m[14] };
        const int32_t r2 = (int32_t)random_u15(), r1 = (int32_t)random_u15(), r0 = (int32_t)random_u15();
        const float dx = xf32((long double)(r0 % 200 - 100) / 100.0f), dy = xf32((long double)(r1 % 150) / 100.0f),
                    dz = xf32((long double)(r2 % 200 - 100) / 100.0f);
        if (o->t2 > 60.0f && o->t2 < 120.0f) s0 = 4.8f, s1 = 8.0f, s2 = 5.25f;
        if (*G.whole) {
            if (o->t2 > 30.0f && o->n % 15 == 0 && o->alpha[1] > 0.2f) {
                const float a[3] = { xf32((long double)dx + at[0]), xf32((long double)at[1] + 0.0f), xf32((long double)dz + at[2]) };
                fx_spawn(215, a, s_o, s_i, 0, 0, &o->h.stats, 0.0f, 1.0f, 0, 0, -1);
                if (rnd(3) == 0) g_yboss_calls.blood3a(at, 3, 0xff22cc44u, 5, s0, s1, s2, 0, 0);
                o->n++;
            }
            const uint32_t t = (uint32_t)(int64_t)o->t2;
            if (t > o->n) o->n = t;
            if (rnd(30) == 0) g_yboss_calls.blood3b(at, 3, 0xff22cc44u, 5, s0, s1, s2, 0, 0);
            const float b[3] = { xf32((long double)dx + at[0]), xf32((long double)dy + at[1]), xf32((long double)dz + at[2]) };
            fx_spawn(90, b, s_o, s_i, 0, 0, &o->h.stats, 0.0f, 1.0f, 0, 0, -1);
        }
        if (90.0f < o->t2 && FOES && rnd(100) < 10) fell(o, 0, 1);
    } else {
        fx_end(o, 1);
        if (FOES)
            for (uint32_t i = 0; i < *g_ysound.n_actors;) i = fell(o, i, 0) + 1;
    }
    if (0.0f >= o->alpha[1]) {
        o->alpha[1] = 0.0f;
        o->act2 = 12;
    }
    o->point = 0;
    o->on2 = 1;
}

/* ---- what comes next ---- */
/* 0x48f79e .. 0x48f7ff: the second body's motion is over */
static void motion2_next(yboss3 *o)
{
    if (!over(&o->ctl[1])) return;
    const int32_t was = o->prev[1];
    if (was >= 1 && was <= 6) {
        anim_snap_blend(o->mdl[1]);
        o->state[1] = was == 1 ? was : 0;
        if (was == 6) {
            o->act2 = 12;
            o->alpha[1] = 0.0f;
        }
    }
    if (o->prev[1] == o->state[1]) return;
    anim_set(&o->ctl[1], o->state[1], 0, 0, 0xffffffffu);
    o->atk_id = yboss3_seq() | 0x4000000u;
    o->prev[1] = o->state[1];
}

/* 0x48f7ff .. 0x48fb59: the second body's next act */
static void act2_next(yboss3 *o)
{
    const uint32_t was = o->act2;
    o->t2 = 0.0f;
    o->struck = 0;
    o->brake2_n = 0;
    o->brake2 = 0.0f;
    o->q[1].r = 0.0f;
    if (-10000.0f < pos2(o)[0]) o->n = 0;
    switch (was) {
    case 2:
        if (rnd(100) < 40 && dist2(pos2(o)) < 64.0f) o->act2 = yboss3_ahead(o) ? 4 : 5;
        else o->act2 = rnd(100) >= 70 || FOES >= 6 || o->act2_was == 0 ? 3 : 1;
        break;
    case 3:
        if (rnd(100) < 40 && dist2(pos2(o)) < 64.0f) o->act2 = yboss3_ahead(o) ? 4 : 5;
        else o->act2 = rnd(100) < 50 && FOES < 6 ? 1 : 6;
        break;
    case 1:
    case 4:
    case 5:
        if (rnd(100) < 35 && dist2(pos2(o)) < 64.0f) o->act2 = yboss3_ahead(o) ? 4 : 5;
        else if (FOES < 6 && (rnd(100) < 10 || (o->act != 1 && rnd(100) < 50))) o->act2 = 1;
        else o->act2 = rnd(100) < 10 && dist2(pos2(o)) > 64.0f ? 3 : 6;
        break;
    case 6:
    case 8:
        o->act2 = rnd(100) >= 10 ? 10 : 7;
        if (FOES >= 6) o->act2 = 8;
        break;
    case 10: o->act2 = 2; break;
    case 11:
    case 12: break;
    default: o->act2 = o->act2_was == 6 ? 10 : 2; break;
    }
    if (1.0f > PL->stats.hp && o->act2 == 1) o->act2 = 3;
    o->act2_was = was;
}

/* 0x48fb5b .. 0x48fe82: the first body's motion is over */
static void motion1_next(yboss3 *o)
{
    if (!over(&o->ctl[0])) return;
    const int32_t was = o->state[0];
    int32_t blend = 0;
    switch (was) {
    case 3: o->state[0] = o->act == 19 ? 14 : 4; break;
    case 5:
    case 9:
        anim_snap_blend(o->mdl[0]);
        o->state[0] = 0;
        blend = 1;
        break;
    case 7:
    case 12:
        o->state[0] = o->act == 23 ? 8 : 10;
        fx_ride(o, o->act == 23 ? 86 : 217);
        break;
    default: break;
    }
    if (o->act < 16) {
        anim_snap_blend(o->mdl[0]);
        o->state[0] = 0;
        blend = 1;
    }
    if (was != o->state[0]) anim_set(&o->ctl[0], o->state[0], blend, 0, 0xffffffffu);
    attack(o);
}

/* 0x48fe84 .. 0x490bce: the first body's next act, by dice, by how near the player is, by its HP */
static void act_next(yboss3 *o)
{
    const uint32_t was = o->act;
    const pstats *s = &o->h.stats;
    if (was > 13) o->n = 0;
    halt(o);
    o->step = 0;
    o->t = 0.0f;
    float d;
    int32_t r;
    switch (was) {
    case 0: o->t = 300.0f; break;
    case 13: o->act = 0; break;
    case 15:
        o->act = 16;
        yboss3_cam(0.015f);
        break;
    case 16: o->act = 26; break;
    case 17:
        r = rnd(200);
        d = dist2(pos1(o));
        if (d < 16.0f) o->act = r < 50 ? 20 : r < 150 ? 23 : 19;
        else o->act = r < 100 ? 19 : r < 180 ? 20 : 16;
        break;
    case 19:
    case 21:
        d = dist2(pos1(o));
        r = rnd(200);
        if (64.0f < d && rnd(100) < 70) o->act = r < 100 ? 20 : r >= 140 ? 19 : 16;
        else if (16.0f > d && rnd(100) < 60) o->act = r < 90 ? 20 : r < 140 ? 23 : r >= 190 ? 19 : 16;
        else o->act = r < 50 ? 20 : r < 100 ? 16 : r < 150 ? 23 : 19;
        break;
    case 20:
        d = dist2(pos1(o));
        r = rnd(200);
        if (64.0f < d && rnd(100) < 70) o->act = r < 60 ? 20 : r < 80 ? 23 : r >= 150 ? 19 : 16;
        else if (16.0f > d && rnd(100) < 60) o->act = r < 60 ? 20 : r < 120 ? 23 : r >= 180 ? 19 : 16;
        else o->act = r < 80 ? 19 : r < 130 ? 16 : r >= 160 ? 20 : 23;
        break;
    case 22:
        o->act = o->act_next;
        o->act_next = 0;
        if (!o->act) o->act = 16;
        break;
    case 23:
    case 24:
        open_up(o, 0);
        d = dist2(pos1(o));
        if (d < 16.0f && rnd(100) < (was == 23 ? 40 : 60)) o->act = 23;
        else if (was == 23 && rnd(100) < 30) o->act = 20;
        else if (rnd(100) < 30) o->act = 19;
        else o->act = rnd(100) >= 30 ? 17 : 16;
        break;
    case 26:
        d = dist2(pos1(o));
        r = rnd(200);
        if (d < 16.0f) o->act = r < 40 ? 20 : r < 80 ? 16 : r < 160 ? 23 : 19;
        else if (d > 81.0f) o->act = r < 50 ? 19 : r < 100 ? 20 : r >= 160 ? 17 : 16;
        else o->act = r < 60 ? 19 : r < 140 ? 20 : r < 180 ? 23 : 16;
        break;
    default: break;
    }
    const uint8_t weak = (long double)s->max_hp * 0.25f > s->hp;
    static const uint8_t k_four[4] = { 19, 20, 16, 23 };
    if (weak) {
        if (o->act == 24 && rnd(100) < 50) o->act = k_four[random_u15() % 4];
    } else if (o->act == 23) o->act = k_four[rnd(3)];
    if (o->act == 19 && weak && (was == 19 || (was != 21 && rnd(100) < 75))) o->act = 21;
    if (o->act == 24) o->since = 0;
    else if (o->act == 16 || (o->act >= 19 && o->act <= 23 && o->act != 22)) o->since++;
    const uint32_t n = (uint32_t)(int64_t)((1.0f - s->hp / ((long double)s->max_hp * 0.5f)) * 3.0f + 0.5f) + 1;
    if (o->since > n) {
        r = (int32_t)random_u15();
        const uint32_t k = ((uint32_t)(int64_t)(s->hp / ((long double)s->max_hp * 0.5f) * 7.0f + 0.5f) + 3) * o->since;
        if ((uint32_t)(r % 100) < k) {
            o->since = 0;
            o->act = 24;
        }
    }
    if ((o->state[0] == 4 || o->state[0] == 14) && (o->act == 23 || o->act == 24 || o->act == 17 || o->act == 16)) {
        o->act_next = o->act;
        o->act = 22;
    }
}

/* 0x4907a6 .. 0x490bce: beaten: it falls, it fades, the fight's end */
static void dying(yboss3 *o)
{
    if (o->fx[0]) fx_end(o, 0);
    if (1.0f <= g_ps->stats.hp) {
        actors_fell();
        for (gcoll *c = o->body[0].next; c; c = c->next) {
            c->mask = 0;
            c->flags = 0;
        }
    }
    *G.ta_run = 0;
    if (o->state[0] != 1) {
        blend_to(o, 1);
        yboss_award(&o->h.stats);
        o->t = 0.0f;
        o->turn_acc = 0.0f;
        o->turn_max = 0.0f;
        o->n = 0;
        yboss3_touch(o, 0);
    }
    if (0.0f < o->q[0].f_3c) {
        o->q[0].f_3c = xf32((long double)o->q[0].f_3c * 0.9f);
        if (o->q[0].f_3c < 0.001f) o->q[0].f_3c = 0.0f;
    }
    if (o->state[0] != 1) return;
    o->t = xf32((long double)o->pace + o->t);
    if (o->t > 120.0f) {
        if (o->t > 150.0f) {
            o->alpha[0] = xf32((long double)o->alpha[0] - (long double)yboss3_paced(o, 1.0f) * 0.0065f);
            if (0.0f >= o->alpha[0]) {
                o->alpha[0] = 0.0f;
                F(int32_t, G.bar, 4) = 0;
            }
        }
        if (*G.whole && 330.0f > o->t) {
            int32_t i = 0;
            for (gcoll *c = &o->body[0]; c && i < 100 && o->n > 4; c = c->next, i++) {
                if (rnd(100) || o->unk_590[i]) continue;
                const int32_t rz = (int32_t)random_u15(), ry = (int32_t)random_u15(), rx = (int32_t)random_u15();
                const float at[3] = { c->at[0], c->at[1], xf32((long double)c->at[2] - 1.0f) };
                const float k[3] = { xf32((long double)(rx % 50) * 0.01f + 0.3f), xf32((long double)(ry % 50) * 0.01f + 0.3f),
                                     xf32(0.3f + 0.01f * (long double)(rz % 50)) };
                fx_spawn(281, at, s_o, k, 0, 1, &o->h.stats, 0.0f, 1.0f, -1, 0, -1);
                o->n = 1;
            }
            if (!o->n) gs_play_at(151, pos1(o));
            o->n++;
        }
    }
    if (o->t > 240.0f) {
        if (g_ps->ta_on) g_ps->unk_1394 = 0;
        else if (1.0f <= g_ps->stats.hp && !o->ended) {
            o->ended = 1;
            G.won[14] = 1;
            G.won_b[0x30] = 1;
            g_yboss_calls.ach_boss3();
            actors_fell();
            ypl_boosts_end();
        }
    }
    if (over(&o->ctl[0]))
        for (int i = 0; i < 6; i++) F(int32_t, o->parts[i], 0x1cc) = 0;
}

/* YSF_00488400 */
void yboss3_think(yboss3 *o)
{
    const pstats *s = &o->h.stats;
    if (!*G.whole) return;
    if (1.0f <= s->hp) {
        if (!g_ps->unk_1394) return;
        if (s->hp < (long double)s->max_hp * 0.5f) o->accel_k = xf32(2.0f - s->hp / ((long double)s->max_hp * 0.5f));
        uint8_t done = 0, done2 = 0;
        switch (o->act) {
        case 13: done = act_rain(o); break;
        case 14: act_open(o); break;
        case 15: done = act_down(o); break;
        case 16: done = act_go(o); break;
        case 17: done = act_wait(o); break;
        case 18: act_turn(o); break;
        case 19: done = act_ring(o); break;
        case 20: done = act_bolts(o); break;
        case 21: done = act_barrage(o); break;
        case 22: done = act_rise(o); break;
        case 23: done = act_whirl(o); break;
        case 24: done = act_drops(o); break;
        case 26: done = act_face(o); break;
        default:                                                         /* 0x48d80d */
            if (270.0f < o->t && (FOES >= 6 || o->act2 == 8) && FOES > 0) {
                o->act = 13;
                o->t = 0.0f;
            }
        }
        switch (o->act2) {
        case 0:                                                          /* 0x48ebda */
            if (!(o->t2 > 120.0f)) break;
            o->t2 = 20000.0f;
            o->on2 = 0;
            done2 = act2_under(o);
            break;
        case 1: done2 = act2_call(o); break;
        case 2: done2 = act2_leap(o); break;
        case 3: done2 = act2_wait(o); break;
        case 4: done2 = act2_slam(o); break;
        case 5: done2 = act2_sweep(o); break;
        case 6: done2 = act2_dive(o); break;
        case 7: done2 = act2_under(o); break;
        case 8: done2 = act2_deep(o); break;
        case 10: done2 = act2_move(o); break;
        case 11: act2_die(o); break;
        case 12:                                                         /* 0x48f724: gone */
            if (!(-10000.0f < pos2(o)[0])) break;
            pos2(o)[0] = -20000.0f;
            o->point = 0;
            o->alpha[1] = 0.0f;
            o->on2 = 0;
            break;
        default: break;
        }
        o->t2 = xf32((long double)o->pace + o->t2);
        o->t = xf32((long double)o->pace + o->t);
        motion2_next(o);
        if (done2 || 300.0f < o->t2) act2_next(o);
        motion1_next(o);
        if (done || (300.0f < o->t && o->act != 14 && o->act != 15)) act_next(o);
    } else dying(o);
    if (!g_ps->unk_1394 || s->hp == o->hud_hp) return;
    o->hud_hp = s->hp;
    hud_set(G.bar, o->h.id, 6, s->hp, s->max_hp);
}
