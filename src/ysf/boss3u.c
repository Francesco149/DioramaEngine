/* ysf/boss3u.c — GoBoss3's update (YSF_00490d80), see ysf/boss.h: both bodies' motions, ways and turns, their volumes, the hits, what a motion does
 * at a frame, the drops, the bolts, the shadows. One function in retail; here a function per part, its range of addresses above it. */
#include "ysf/boss.h"
#include <d3dx9math.h>
#include <stdio.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gactpush.h"
#include "gai.h"
#include "gdamage.h"
#include "geffect.h"
#include "ghit.h"
#include "gmath.h"
#include "gmodel.h"
#include "gres.h"
#include "gshadow.h"
#include "gsound.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "ranim.h"
#include "rdevice.h"
#include "rgoxx.h"
#include "rinput.h"
#include "rview.h"
#include "ysf/gdraw.h"
#include "ysf/gplayer.h"
#include "ysf/gstats.h"
#include "ysf/plstate.h"
#include "ysf/sysboot.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define F(T, p, off) (*(T *)(void *)((uint8_t *)(p) + (off)))
#define G g_yboss
#define PL (*G.player)
#define DIFF (g_ps->difficulty)
#define STEP (*G.step)
#define M_HPI x87_rt(-0x1.921fb6p+0)
#define PI_D 0x1.921fb6p+1
#define PI2_D 0x1.921fb6p+2
static const float s_o[3] = { 0.0f, 0.0f, 0.0f }, s_i[3] = { 1.0f, 1.0f, 1.0f };

static float *pos1(yboss3 *o) { return &o->h.xform._41; }
static float *pos2(yboss3 *o) { return &o->xform2[12]; }
static int32_t rnd(int32_t n) { return (int32_t)random_u15() % n; }
static void zero3(float *v) { v[0] = v[1] = v[2] = 0.0f; }
static void norm0(float *v)
{
    if (0.01f > vec3_normalize(v, v)) zero3(v);
}
static void diff3(float *d, const float *a, const float *b)
{
    for (int k = 0; k < 3; k++) d[k] = xf32((long double)a[k] - b[k]);
}
static float len2(const float *d) { return xf32((long double)d[0] * d[0] + (long double)d[1] * d[1] + (long double)d[2] * d[2]); }
static float wrapped(float d)
{
    while (d > PI_D) d = xf32((long double)d - PI2_D);
    while (d < -PI_D) d = xf32((long double)d + PI2_D);
    return d;
}
static float way(float dz, float dx) { return xf32(M_HPI - xf32(crt_atan2(dz, dx))); }
static float way_to(const float *from, const float *to)
{
    const float dx = xf32((long double)to[0] - from[0]), dz = xf32((long double)to[2] - from[2]);
    return way(dz, dx);
}
static const float *node(yboss3 *o, int b, const char *name) { return (const float *)(const void *)model_node_world(o->mdl[b], name); }
/* (x, z) turned by a about y; y stays */
static void turn_xz(float *v, float a)
{
    const float x = v[0], z = v[2];
    v[0] = xf32(input_fcos(a) * x + input_fsin(a) * z);
    v[2] = xf32(input_fcos(a) * z - input_fsin(a) * x);
}
static void fx_at(yboss3 *o, int32_t id, const float *at) { fx_spawn(id, at, s_o, s_i, 0, 1, &o->h.stats, 0.0f, 1.0f, 0, 0, -1); }

/* 0x490dd1 .. 0x490fa4: the motions' clocks: the first's faster the less HP it has */
static void motions(yboss3 *o)
{
    if (o->alpha[0] > 0.2f && (o->act >= 14 || !o->started)) {
        const float lost = o->h.stats.max_hp;
        float dt = STEP;
        o->started = 1;
        switch (o->state[0]) {
        case 14:
            if (DIFF == 1) dt = xf32((long double)STEP * 1.25f);
            else if (DIFF != 0) dt = xf32((long double)STEP * 1.3333f);
            break;
        case 7: case 9: case 12: case 13: {
            const float a = xf32((x87_rt(1.0L) - (long double)o->h.stats.hp / ((long double)lost * 0.5f)) * 0.5f);
            const float b = xf32((long double)a * STEP);
            dt = xf32(((long double)DIFF / 3.0f + 1.0f) * b + STEP);
            break;
        }
        case 10: {
            const float b = xf32((long double)STEP * 0.5f);
            dt = xf32((x87_rt(1.0L) - (long double)o->h.stats.hp / ((long double)lost * 0.5f)) * b + STEP);
            break;
        }
        }
        anim_step(&o->ctl[0], dt);
    }
    if (o->act2 == 12) return;
    const int32_t m = o->state[1];
    anim_step(&o->ctl[1], m >= 1 && m <= 3 ? xf32((long double)STEP * 1.5f) : STEP);
}

/* 0x491006 .. 0x491805: a scene's: the second body comes up under the player and strikes */
static void scene(yboss3 *o)
{
    wg_bqueue *q = &o->q[1];
    float *p = pos2(o);
    if (o->act == 0 && o->act2 != 2 && o->act2 != 3) {
        o->act2 = 2;
        memcpy(p, PL->pos, 12);
        p[1] = -3.5f;
        p[2] = xf32((long double)p[2] + 1.5f);
    }
    if (o->act2 != 2) return;
    if (1.0f > o->t2) {
        const float at[3] = { p[0], 0.0f, p[2] };
        fx_at(o, 210, at);
        fx_at(o, 214, at);
        memcpy(q->to, p, 12);
        o->t2 = xf32((x87_rt(1.0L) - (long double)o->pace) + 0.01f);
        o->lag2 = 0.5f;
        o->speed2 = 0.0f;
        o->turn2_max = xf32((long double)DIFF * 0.015f + 0.01f);
        o->speed2_acc = 0.01f;
        o->speed2_max = xf32(((long double)DIFF * 0.25f + 0.4f) * 5.0f);
        q->r = xf32(((long double)DIFF + 2.0f) * 0.5f);
        q->f_3c = xf32(((long double)DIFF * 0.015f + 0.01f) * 12.0f);
        zero3(q->vel);
        q->yaw = way_to(p, PL->pos);
        anim_set(&o->ctl[1], 2, 0, 0, 0xffffffffu);
        o->prev[1] = 2;
        o->state[1] = 2;
        q->act = 2;
        o->struck = 0;
        gs_play_at(134, p);
    }
    if (!o->struck && node(o, 1, "f_0009")[13] > -0.2f) {
        gplayer *pl = PL;
        gcoll *c = &F(gcoll, o, 0x110);
        float keep[3];
        gcoll_hit hit;
        o->struck = 1;
        memcpy(keep, c->at, 12);
        memcpy(c->at, pos1(o), 12);
        const float dx = xf32((long double)F(float, pl, 0xac) - c->at[0]), dz = xf32((long double)F(float, pl, 0xb4) - c->at[2]);
        const float a = xf32(crt_atan2(dz, dx));
        coll_test(&hit, c, &F(const gcoll, pl, 0xa0));
        if (F(uint32_t, pl, 0xcc)) contact_seen(pl, NULL, c);
        chan_motion(&pl->spr, 9, 0);
        rumble_play(3);
        pl->touch |= 6;
        pl->heading = a;
        pl->yaw = a;
        const float vx = xf32(input_fcos(a) * 1.2f), vz = xf32(input_fsin(a) * 1.2f);
        F(int32_t, pl, 0x5cc) = 120;
        pl->move_v[0] = xf32((long double)pl->move_v[0] + vx);
        pl->move_v[2] = xf32((long double)pl->move_v[2] + vz);
        memcpy(c->at, keep, 12);
        ypl_magic(200.0f, 1, 0);
        pl->no_hit = 16;
    }
    o->on2 = 10.0f < o->t2;
    if (40.0f < o->t2 && (o->ctl[1].flags & 1)) {
        o->t2 = 40.0f;
        if (0.0f > p[1]) p[1] = 0.0f;
    }
    if (o->t2 < 25.0f) q->yaw = way_to(p, PL->pos);
    q->to[1] = 0.0f;
    if (0.0f < p[1]) {
        p[1] = 0.0f;
        o->brake2_n = 0;
        q->r = 0.0f;
        o->brake2 = 0.0f;
        zero3(q->vel);
    }
    if (p[1] < -0.2f && 18.0f < o->t2) {
        o->t2 = xf32((x87_rt(18.0L) - (long double)o->pace) + 0.01f);
        q->r = xf32(((long double)DIFF + 2.0f) * 0.5f);
        float d[3];
        diff3(d, q->to, p);
        const float d2 = len2(d);
        if (len2(q->vel) > d2) {
            norm0(q->vel);
            const float l = xf32(actor_sqrt(&d2));
            for (int k = 0; k < 3; k++) q->vel[k] = xf32((long double)q->vel[k] * l);
        }
        if (d2 < (long double)o->speed2 * o->speed2) o->speed2 = xf32((long double)actor_sqrt(&d2) * 0.9f);
    }
    o->point = 1;
    o->t2 = xf32((long double)o->pace + o->t2);
}

static void script(yboss3 *o)
{
    for (int b = 0; b < 2; b++) {
        const wg_bqueue *q = &o->q[b];
        if (o->state[b] == q->act) continue;
        anim_set(&o->ctl[b], q->act, q->blend, q->ofs, q->stop);
        o->state[b] = q->act;
    }
}

static float lag_up(float v) { return 0.0f <= v && 1.0f > v ? xf32((long double)v + 0.035f) : 1.0f; }

/* 0x4918e5 .. 0x491f2d: the first body's way: turned toward what is asked by 0.05 a call, thrown back at the room's walls */
static void way1(yboss3 *o)
{
    wg_bqueue *q = &o->q[0];
    float *p = pos1(o);
    if (0.0f == q->r) {
        if (*G.whole)
            for (int k = 0; k < 3; k++) o->drift[k] = xf32((long double)o->drift[k] * 0.95f);
        return;
    }
    norm0(q->vel);
    for (int k = 0; k < 3; k++) {
        const float a = xf32((long double)q->vel[k] * 0.05f), b = xf32((long double)o->drift[k] * 0.95f);
        q->vel[k] = xf32((long double)b + a);
    }
    if (*G.whole) {
        o->lag = lag_up(o->lag);
        if (o->speed < (long double)o->speed_max * o->accel_k) o->speed = xf32((long double)o->speed_acc * o->accel_k + o->speed);
        memcpy(o->drift, q->vel, 12);
    }
    norm0(q->vel);
    float v[3], d[3];
    for (int k = 0; k < 3; k++) v[k] = xf32((long double)q->vel[k] * o->speed);
    diff3(d, q->to, p);
    const float was = len2(d);
    const long double z = (long double)v[2] * STEP + p[2], x = (long double)v[0] * STEP + p[0];
    if (9.0f < z && v[2] > 0.0f) {
        v[2] = xf32((long double)v[2] * -1.0f);
        if (0.0f < o->drift[2]) o->drift[2] = xf32((long double)o->drift[2] * -1.0f);
    } else if (-19.0f > z && v[2] < 0.0f) {
        v[2] = xf32((long double)v[2] * -1.0f);
        if (0.0f > o->drift[2]) o->drift[2] = xf32((long double)o->drift[2] * -1.0f);
    }
    if (37.0f < x && v[0] > 0.0f) {
        v[0] = xf32((long double)v[0] * -1.0f);
        if (0.0f < o->drift[0]) o->drift[0] = xf32((long double)o->drift[0] * -1.0f);
    } else if (x < 9.0f && 0.0f > v[0]) {
        v[0] = xf32((long double)v[0] * -1.0f);
        if (0.0f > o->drift[0]) o->drift[0] = xf32((long double)o->drift[0] * -1.0f);
    }
    for (int k = 0; k < 3; k++) {
        const float s = xf32((long double)v[k] * STEP);
        p[k] = xf32((long double)p[k] + s);
    }
    diff3(d, q->to, p);
    const float r2 = xf32((long double)q->r * q->r);
    const long double far_ = (long double)q->r * 20.0f;
    const float far2 = xf32(far_ * far_);
    if (0.0f < o->brake && 1.0f > o->brake) {
        if (*G.whole) {
            if (far2 >= len2(d)) {
                o->speed = xf32((long double)o->brake * o->speed);
                if (0.01f > o->speed) o->speed = 0.01f;
            }
            o->brake_n++;
        }
        if ((uint32_t)o->brake_n > 80) {
            o->brake_n = 0;
            o->brake = 0.0f;
            q->r = 0.0f;
        }
    }
    const float now = len2(d);
    if (r2 >= now || was < now) q->r = 0.0f;
}

/* 0x491e2a .. 0x49218d: its turn, at most 2 degrees a call */
static void turn1(yboss3 *o)
{
    wg_bqueue *q = &o->q[0];
    if (*G.whole) {
        if (o->turn < (long double)o->turn_max * o->accel_k && !(q->yaw == o->yaw)) {
            const float d = xf32(__builtin_fabsl((long double)xf32((long double)o->yaw - q->yaw)));
            if (d < 0.05f) o->turn = xf32((long double)o->turn * 0.75f);
            else o->turn = xf32((long double)o->turn_acc * o->accel_k + o->turn);
        } else o->turn = xf32((long double)o->turn * 0.9f);
    }
    if (q->yaw == o->yaw) return;
    q->yaw = wrapped(q->yaw);
    const float to = ang_turn(xf32((long double)STEP * q->f_3c), o->yaw, q->yaw);
    float d = wrapped(xf32((long double)to - o->yaw));
    if (STEP > 0.0001f) {
        const float v = xf32((long double)d / STEP);
        d = xf32((long double)o->turn_v * 0.95f + (long double)v * 0.05f);
    }
    o->turn_v = d;
    if (0.03491f < d) {
        d = 0.03491f;
        o->turn = xf32((long double)o->turn * 0.95f);
    } else if (-0.03491f > d) {
        d = -0.03491f;
        o->turn = xf32((long double)o->turn * 0.95f);
    }
    o->yaw = wrapped(xf32((long double)d * STEP + o->yaw));
    D3DXMatrixRotationY((D3DXMATRIX *)&o->h.local, o->yaw);
}

static void glow(yboss3 *o)
{
    if (0.0f == o->glow) return;
    o->glow = xf32((long double)o->glow - xf32((long double)STEP * 0.075f));
    if (o->glow < 0.0f) o->glow = 0.0f;
}

/* 0x4921d3 .. 0x4926f6: the second body's way */
static void way2(yboss3 *o)
{
    wg_bqueue *q = &o->q[1];
    float *p = pos2(o);
    if (0.0f == q->r) {
        if (!*G.whole) return;
        for (int k = 0; k < 3; k++) q->vel[k] = xf32((long double)q->vel[k] * 0.9f);
        o->speed2 = xf32((long double)o->speed2 * 0.9f);
        return;
    }
    if (*G.whole) {
        o->lag2 = lag_up(o->lag2);
        if (o->speed2 < o->speed2_max) o->speed2 = xf32((long double)o->speed2_acc + o->speed2);
    }
    float was[3], d[3];
    memcpy(was, q->vel, 12);
    diff3(q->vel, q->to, p);
    norm0(q->vel);
    for (int k = 0; k < 3; k++) q->vel[k] = xf32((long double)q->vel[k] * o->speed2);
    if ((0.0f >= o->brake2 || 1.0f <= o->brake2) && !(0.0f == q->r)) {
        diff3(d, q->to, p);
        const float d2 = len2(d);
        if (len2(q->vel) > d2) {
            norm0(q->vel);
            diff3(d, q->to, p);
            const float l = xf32((long double)vec3_length(d) * 0.7f);
            for (int k = 0; k < 3; k++) q->vel[k] = xf32((long double)q->vel[k] * l);
            o->brake2 = 0.7f;
            o->lag2 = xf32(x87_rt(1.0L) - (x87_rt(1.0L) - (long double)o->lag2) * 0.9f);
        }
    }
    for (int k = 0; k < 3; k++) {
        const float v = xf32(((long double)q->vel[k] - was[k]) * o->lag2 + was[k]);
        const float s = xf32((long double)v * STEP);
        p[k] = xf32((long double)s + p[k]);
    }
    diff3(d, q->to, pos1(o));                                            /* retail's: from the first body */
    const float r2 = xf32((long double)q->r * q->r);
    const long double far_ = (long double)q->r * 20.0f;
    const float far2 = xf32(far_ * far_);
    if (0.0f < o->brake2 && 1.0f > o->brake2) {
        if (*G.whole) {
            if (far2 >= len2(d)) {
                o->speed2 = xf32((long double)o->brake2 * o->speed2);
                if (0.01f > o->speed2) o->speed2 = 0.01f;
            }
            o->brake2_n++;
        }
        if ((uint32_t)o->brake2_n > 80) {
            o->brake2_n = 0;
            o->brake2 = 0.0f;
            q->r = 0.0f;
        }
    }
    if (r2 >= len2(d)) {
        q->r = 0.0f;
        o->brake2_n = 0;
        o->brake2 = 0.0f;
    }
}

/* 0x4926f6 .. 0x492894: its turn, not past what is asked */
static void turn2(yboss3 *o)
{
    const wg_bqueue *q = &o->q[1];
    if (q->yaw == o->yaw2) return;
    const float was = o->yaw2;
    const float to = ang_turn(xf32((long double)q->f_3c * STEP), was, q->yaw);
    o->yaw2 = to;
    float want = wrapped(xf32((long double)was - q->yaw)), did = wrapped(xf32((long double)was - to));
    if (0.0f < want && 0.0f >= did) did = xf32((long double)did + PI2_D);
    else if (0.0f >= want && 0.0f < did) want = xf32((long double)want + PI2_D);
    if ((long double)did * did > (long double)want * want) o->yaw2 = q->yaw;
    D3DXMatrixRotationY((D3DXMATRIX *)(void *)o->local2, o->yaw2);
}

/* 0x4928cd .. 0x492991: the volumes on the bodies' points; one that takes no part away */
static void points(yboss3 *o)
{
    anim_points(o->mdl[0]);
    anim_points(o->mdl[1]);
    for (int b = 0; b < 2; b++) {
        const ranim_pt *pt = o->mdl[b]->pts;
        uint32_t i = 0;
        for (gcoll *c = &o->body[b]; c; c = c->next, pt++) {
            if (!c->mask && o->state[0] != 1) {
                c->at[0] = -2000.0f;
                c->at[1] = 0.0f;
                c->at[2] = 0.0f;
            } else memcpy(c->at, pt, 12);
            if (o->nvol[b] <= ++i) break;
        }
    }
}

/* 0x492a86 .. 0x492f03: the second body hurt: blood, sparks */
static void bleed(yboss3 *o)
{
    char name[32];
    for (int32_t i = 0; i < rnd(3) + 1; i++) {
        snprintf(name, sizeof name, "f_%04d", (int)(rnd(7) + 3));
        const float *m = node(o, 1, name);
        const float at[3] = { m[12], m[13], m[14] };
        random_u15();
        random_u15();
        random_u15();
        g_yboss_calls.blood3u(at, 3, 0xff22cc44u, 300, 1.2f, 2.6f, 4.0f, 0, 1);
    }
    for (int32_t i = 0; i < rnd(10); i++) {
        static const float k_two[3] = { 2.0f, 2.0f, 2.0f };
        snprintf(name, sizeof name, "f_%04d", (int)(rnd(7) + 3));
        const float *m = node(o, 1, name);
        const float p[3] = { m[12], m[13], m[14] };
        const uint32_t rz = random_u15(), ry = random_u15(), rx = random_u15();
        const float dx = xf32((long double)((int32_t)(rx % 200) - 100) / 100.0f), dy = xf32((long double)(int32_t)(ry % 150) / 100.0f),
                    dz = xf32((long double)((int32_t)(rz % 200) - 100) / 100.0f);
        const float at[3] = { xf32((long double)dx + p[0]), xf32((long double)dy + p[1]), xf32((long double)dz + p[2]) };
        fx_spawn(90, at, s_o, k_two, 0, 0, &o->h.stats, 0.0f, 1.0f, 0, 0, -1);
    }
}

/* 0x492991 .. 0x492fc5: the parts on their volumes; what they took */
static float parts(yboss3 *o)
{
    static const uint8_t k_at[6] = { 3, 55, 58, 0, 3, 4 };                                                      /* .rdata 0x55c798 */
    float sum = 0.0f;
    for (int i = 0; i < 6; i++) {
        const int b = i >= 5;
        const gcoll *v = k_at[i] ? &o->vols[b][k_at[i] - 1] : &o->body[b];
        gxx *x = o->parts[i];
        memcpy(x->pos, v->at, 12);
        memcpy(x->coll.at, v->at, 12);
        x->coll.r = v->r;
        memcpy(&F(float, x, 0x11c), v->at, 12);
        F(float, x, 0x118) = v->r;
        if (0.0f == x->u.attack.dealt) continue;
        sum = xf32((long double)sum + x->u.attack.dealt);
        x->u.attack.dealt = 0.0f;
        const uint8_t k = F(uint8_t, PL, 0x149);
        if (k != 5 && k != 1 && b == 1) bleed(o);
    }
    static const uint8_t k_v[68] = { 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36,
                                     37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 0, 1, 2, 60, 3, 0, 1, 2, 3, 4, 5, 6 };
    int32_t k = 0;                                                       /* .rdata 0x55c7a0 */
    for (int i = 0; i < 6; i++) {
        const int b = i >= 5;
        uint32_t j = 0;
        for (gcoll *c = o->parts[i]->coll.next; c && (uint32_t)o->part_n[i] > j; c = c->next, j++) {
            const int32_t n = k_v[k++];
            const gcoll *v = n ? &o->vols[b][n - 1] : &o->body[b];
            memcpy(c->at, v->at, 12);
            c->r = v->r;
        }
    }
    return sum;
}

/* 0x492fd6 .. 0x493381: the HP: at half of it both bodies start over, at 0 the end */
static void hurt(yboss3 *o, float sum)
{
    pstats *s = &o->h.stats;
    s->hp = xf32((long double)s->hp - sum);
    if (1.0f > s->hp && o->act != 25) {
        s->hp = 0.0f;
        o->q[0].r = 0.0f;
        o->speed_max = 0.0f;
        o->act = 25;
        o->speed_acc = 0.0f;
        o->n = 0;
        o->lag = 0.0f;
        o->step = 0;
        o->brake = 0.0f;
        o->brake_n = 0;
        o->t = 0.0f;
        o->turn = 0.0f;
        o->turn_max = 0.0f;
        o->turn_acc = 0.0f;
        F(float, o->parts[4], 0xe8) = 999.0f;
        F(float, o->parts[3], 0xe8) = 999.0f;
    }
    if (o->act >= 14) return;
    if (o->act == 0 && o->t > 240.0f && rnd(100) < 20 && g_gobj.pool[0].n > 1) {
        o->t = 0.0f;
        o->act = 13;
    }
    const float half = xf32((long double)s->max_hp * 0.5f);
    if (!(s->hp <= half)) return;
    s->hp = half;
    o->act = 14;
    o->act2 = 11;
    o->t2 = 0.0f;
    o->t = 0.0f;
    anim_set(&o->ctl[0], 0, 0, 0, 0xffffffffu);
    o->atk_id = yboss3_seq() | 0x4000000u;
    o->prev[0] = 0;
    o->state[0] = 0;
    anim_snap_blend(o->mdl[1]);
    anim_set(&o->ctl[1], 6, 1, 0, 0xffffffffu);
    o->prev[1] = 6;
    o->state[1] = 6;
    o->body[1].flags = 8;
    uint32_t i = 0;
    for (gcoll *c = &o->body[1]; c && i < o->nvol[1]; c = c->next, i++) c->flags = o->body[1].flags;
    for (gcoll *c = &o->parts[5]->coll; c; c = c->next) {
        c->flags = o->body[1].flags;
        c->mask = o->body[1].mask;
    }
    F(float, o->parts[3], 0xe8) = F(float, o, 0xe8);
    gs_play_at(140, pos2(o));
}

/* ---- what a motion does at a frame ---- */
static void ball(yboss3 *o, const float *at, const float *d, float drop)
{
    xx_projectile((struct gplayer *)(void *)o, 2, 211, at[0], at[1], at[2], d[0], d[1], d[2], 0.18f, 0.001f, 0.0f, drop, 1.0f, 0, 0, 1, 0.001f, 0.0f, 3.0f, 240.0f, 0.0f);
}
/* a hand's two balls: one at the player, one beside it */
static void hand(yboss3 *o, const char *name, float ofs, float beside, float drop)
{
    const float *m = node(o, 0, name);
    const float at[3] = { m[12], m[13], m[14] };
    const float dx = xf32((long double)PL->pos[0] - at[0]), dz = xf32((long double)PL->pos[2] - at[2]);
    const float a = xf32(M_HPI - xf32(crt_atan2(dz, dx)) - o->yaw);
    float d[3] = { m[8], 0.0f, m[10] };
    const float rot[3] = { 0.0f, way(m[10], m[8]), 0.0f };
    fx_spawn(131, at, rot, s_i, 0, 1, &o->h.stats, 0.0f, 1.0f, 0, 0, -1);
    turn_xz(d, xf32((long double)a + ofs));
    norm0(d);
    ball(o, at, d, drop);
    turn_xz(d, beside < 0.0f ? xf32((long double)ofs - 0.5236f) : xf32((long double)ofs + 0.5236f));
    norm0(d);
    ball(o, at, d, drop);
}
/* 0x4933dc .. 0x493e69, motion 14: balls from both hands while it goes round (act 19) */
static void at_14(yboss3 *o)
{
    const uint32_t n = o->n;
    uint8_t fire;
    if (DIFF == 0) fire = g_ps->rush ? n % 30 == 10 : n % 22 == 10;
    else if (DIFF == 1) fire = n % 17 == 8;
    else fire = n % 12 == 6;
    if (o->act != 19) return;
    if (fire && (0.0f == o->q[0].r || (1.0f > o->brake && 0.0f < o->brake)) && 0.03491f > o->q[0].f_3c) {
        const float drop = g_ps->rush ? -10.0f : -5.0f;
        float ofs = 0.0f;
        if (DIFF == 1) {
            const float g = xf32((long double)(n / 15 % 10) * 36.0f);
            ofs = xf32(input_fsin(xf32((long double)g * PI_D / 180.0f)) * 0.1309f);
        } else if (DIFF >= 2) {
            const float g = xf32((long double)(n / 12 & 7) * 45.0f);
            ofs = xf32(input_fsin(xf32((long double)g * PI_D / 180.0f)) * 0.17453f);
        }
        gs_play_at(141, pos1(o));
        hand(o, "f_0063", ofs, -1.0f, drop);
        hand(o, "f_0066", ofs, 1.0f, drop);
    }
    o->n++;
}

static float spread(void) { return DIFF == 1 ? 0.0035f : DIFF >= 2 ? 0.01048f : 0.0f; }
/* a glob spat down from a node, up to 20 degrees aside */
static void spit(yboss3 *o, const char *name, uint8_t spark)
{
    const float *m = node(o, 0, name);
    const float at[3] = { m[12], m[13], m[14] };
    if (spark) fx_at(o, 90, at);
    float d[3] = { m[8], 0.0f, m[10] };
    const float a = xf32((long double)(rnd(40) - 20) * PI_D / 180.0f);
    norm0(d);
    turn_xz(d, a);
    d[1] = xf32(-(long double)(rnd(100) + 40) / 100.0f);
    norm0(d);
    xx_projectile((struct gplayer *)(void *)o, 9, 133, at[0], at[1], at[2], d[0], d[1], d[2], 0.1f, -1e-05f, 0.003f, 4.0f, 8.0f, 0, 0, 1, spread(), -1.0f, -1.0f, 0.0f, 0.0f);
    gs_play_at(145, at);
}
/* 0x493387 .. 0x494956 */
static void at_frame(yboss3 *o)
{
    const int32_t f = crt_ftol(yfloor(o->ctl[0].t));
    switch (o->state[0]) {
    case 6:
        if (rnd(32) == 0) spit(o, "f_0009", 1);
        if (rnd(32) == 0) spit(o, "f_0081", 1);
        break;
    case 12:
        if (DIFF < 2 || (uint32_t)(f - 332) > 8) break;
        if (++o->n2 & 1) break;
        if (rnd(3) == 0) spit(o, "f_0009", 0);
        if (rnd(2) == 0) spit(o, "f_0081", 0);
        break;
    case 14: at_14(o); break;
    }
}

/* 0x494958 .. 0x494afb: act 24's drops until they are down */
static void drops(yboss3 *o)
{
    for (int i = 0; i < 90; i++) {
        float *t = &o->drop_t[i], *p = o->drop_at[i], s[3];
        if (!(0.0f < *t)) continue;
        for (int k = 0; k < 3; k++) s[k] = xf32((long double)o->drop_v[i][k] * STEP);
        for (int k = 0; k < 3; k++) p[k] = xf32((long double)p[k] + s[k]);
        *t = xf32((long double)*t - STEP);
        if (0.0f > p[1]) {
            if (p[0] > 12.5f && p[0] < 34.0f && p[2] > -10.5f && p[2] < 9.5f) {
                const float at[3] = { p[0], 0.01f, p[2] };
                fx_at(o, 218, at);
                gs_play_at(147, at);
            }
            *t = 0.0f;
        } else if (0.0f >= *t) *t = 0.0f;
    }
}

/* 0x494afb .. 0x49508f: the bolts: down to the player's height, after the player from Normal on, at their end six balls */
static void bolts(yboss3 *o)
{
    for (int i = 0; i < 10; i++) {
        if (!(0.0f < o->bolt_t[i])) continue;
        uint8_t *x = o->bolt_fx[i];
        float *p = &F(float, x, 0x50), *v = o->bolt_v[i], s[3];
        for (int k = 0; k < 3; k++) s[k] = xf32((long double)v[k] * STEP);
        for (int k = 0; k < 3; k++) p[k] = xf32((long double)p[k] + s[k]);
        if (0.75f < p[1] && v[1] < 0.05f) p[1] = xf32((long double)p[1] - (long double)STEP * 0.02f);
        if (*G.whole && DIFF >= 1) {
            const float dz = xf32((long double)PL->pos[2] - p[2]), dx = xf32((long double)PL->pos[0] - p[0]);
            const float a = way(dz, dx), b = way(v[2], v[0]);
            float d = wrapped(xf32((long double)a - b));
            if ((long double)d * d > 0.0012187f) d = 0.0f > d ? -0.03491f : 0.03491f;
            else {
                const float k = xf32((long double)o->pace * 0.015f);
                const float ax = xf32((long double)v[0] * k), az = xf32((long double)k * v[2]);
                v[0] = xf32((long double)v[0] + ax);
                v[2] = xf32((long double)az + v[2]);
            }
            turn_xz(v, xf32((long double)d * o->pace));
        }
        o->bolt_t[i] = xf32((long double)o->bolt_t[i] - STEP);
        if (!(o->bolt_t[i] <= 0.0f)) continue;
        o->bolt_t[i] = 0.0f;
        float m[3] = { 0.0f, 0.0f, 0.0f };
        if (F(const float *, x, 0x164)) memcpy(m, F(const float *, x, 0x164) + 12, 12);
        const float at[3] = { xf32((long double)m[0] + p[0]), xf32((long double)m[1] + p[1]), xf32((long double)m[2] + p[2]) };
        float a = xf32((long double)rnd(360) * PI_D / 180.0f);
        float sp = 0.15f, acc = 0.001f, aim = 0.0f;
        if (DIFF == 1) {
            sp = 0.07f;
            acc = 0.002f;
            aim = 0.01964f;
        } else if (DIFF >= 2) {
            sp = 0.035f;
            acc = 0.004f;
            aim = 0.02618f;
        }
        for (int k = 0; k < 6; k++) {
            a = xf32((long double)a + 1.0472f);
            const float dx = xf32(input_fsin(a)), dz = xf32(input_fcos(a));
            xx_projectile((struct gplayer *)(void *)o, 26, 213, at[0], at[1], at[2], dx, 0.0f, dz, sp, acc, 0.0f, 5.0f, 1.0f, 0, 0, 1, aim, 0.0f, 3.0f, 240.0f, 0.0f);
        }
        gs_play_at(143, at);
    }
}

/* YSF_00490d80 (ECX): GoBoss3's update */
void yboss3_update(yboss3 *o)
{
    if (!*G.paused) {
        motions(o);
        o->clock = xf32((long double)o->clock + STEP);
        if (*G.whole) {
            o->pace = o->clock;
            o->clock = 0.0f;
        }
        if (!o->q[0].on) yboss3_think(o);
        else {
            if (o->q[0].on == 2 && *G.whole) scene(o);
            script(o);
        }
        for (int b = 0; b < 2; b++) {
            const wg_bqueue *q = &o->q[b];
            if (q->alpha == o->alpha[b]) continue;
            if (1.0f <= q->alpha_rate) o->alpha[b] = q->alpha;
            else approach(&o->alpha[b], q->alpha, xf32((long double)q->alpha_rate * STEP));
        }
        way1(o);
        turn1(o);
        glow(o);
        way2(o);
        turn2(o);
        anim_ctl_pose(&o->ctl[0], &o->h.xform, &o->h.local);
        anim_ctl_pose(&o->ctl[1], (const D3DMATRIX *)(const void *)o->xform2, (const D3DMATRIX *)(const void *)o->local2);
        if (*G.whole) {
            obj_dec_counts(o);
            points(o);
            const float sum = parts(o);
            if (sum > 0.0f) hurt(o, sum);
            if (1.0f <= o->h.stats.hp) at_frame(o);
        }
        drops(o);
        bolts(o);
    }
    /* 0x49508f: the draw's record, both bodies' shadows */
    if (!*G.drawn) return;
    const float *p = pos1(o);
    for (int b = 0; b < 2; b++) {
        const uint8_t *m = (const uint8_t *)o->mdl[b];
        const float c[3] = { xf32((long double)p[0] + F(const float, m, 0x94)), xf32((long double)F(const float, m, 0x98) + p[1]),
                             xf32((long double)F(const float, m, 0x9c) + p[2]) };
        if (!rs_frustum_sphere(c, F(const float, m, 0xa0))) return;
    }
    yboss_queue_at(o, o->alpha[0], p, G.cb_draw3);
    for (int b = 0; b < 2; b++) {
        if (0.01f > o->alpha[b]) continue;
        if (b == 0 ? o->act < 15 : !o->on2) continue;
        const float *q = b ? pos2(o) : p;
        const float at[3] = { q[0], 0.0f, q[2] };
        const D3DMATRIX *w = b ? (const D3DMATRIX *)(const void *)o->xform2 : &o->h.xform, *l = b ? (const D3DMATRIX *)(const void *)o->local2 : &o->h.local;
        int32_t list = 3;
        float size = 2.1f, k = 192.0f;
        if (mirror_rt_begin(&o->mirror) >= 0) {
            anim_pose(o->mdl[2 + b], w, l, o->ctl[b].t, 0, 0x7fffffff, 0.0f);
            mirror_pass((const D3DMATRIX *)(const void *)&o->mirror, o->mdl[2 + b], q, 40.0f, 0, NULL);
            IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, 4, (const float *)&g_view->proj_t, 4);
            rs_rt_restore();
            list = 4;
            size = 14.0f;
            k = o->q[0].on ? 128.0f : 96.0f;
        }
        const uint32_t c = yboss_rgba(o->alpha[b], k);
        if (shadow_decal(list, c, at, size, 0.0f, 2)) shadow_blob(list, c, at, size, 0.0f, 2, G.up);
    }
}
