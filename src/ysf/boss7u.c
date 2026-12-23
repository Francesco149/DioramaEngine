/* ysf/boss7u.c — GoBoss7's update (0x4ab440), see ysf/boss.h, boss7.c, boss7a.c: the three bodies moved and posed, the six orbs, the parts on their
 * models' points, what each motion does at its frames. */
#include "ysf/boss.h"
#include <d3dx9math.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gacttick.h"
#include "gboss2.h"
#include "gdamage.h"
#include "geffect.h"
#include "ghit.h"
#include "gmath.h"
#include "gmodel.h"
#include "gshadow.h"
#include "gsound.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "ranim.h"
#include "rdevice.h"
#include "rgoxx.h"
#include "rinput.h"
#include "rstate.h"
#include "rview.h"
#include "ysf/effect.h"
#include "ysf/gplayer.h"
#include "ysf/gstats.h"
#include "ysf/sound.h"
#include "../retail_data.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define F(T, p, off) (*(T *)(void *)((uint8_t *)(p) + (off)))
#define G g_yboss
#define PL (*G.player)
#define STEP (*G.step)
static const float s_o[3] = { 0.0f, 0.0f, 0.0f }, s_i[3] = { 1.0f, 1.0f, 1.0f };
static const char *const s_orb[6] = { "f_0046", "f_0048", "f_0050", "f_0059", "f_0061", "f_0063" };   /* .rdata 0x559da0 */
static int32_t rnd(int32_t n) { return (int32_t)random_u15() % n; }

static float *node(yboss7 *o, int32_t i, const char *name) { return (float *)(void *)model_node_world(o->mdl[i], name); }
static void *fx(yboss7 *o, int32_t id, const float *at, float h, int32_t j) { return fx_spawn(id, at, s_o, s_i, 0, 1, &o->h.stats, h, 1.0f, j, 0, -1); }
static void *fx_on(yboss7 *o, int32_t id, const float *m, float h, int32_t j, const float *ofs, uint8_t mode)
{
    void *x = fx(o, id, s_o, h, j);
    if (x) yfx_attach(x, m, ofs, s_o, s_i, mode);
    return x;
}
static void end_of(void *x)
{
    if (x) F(uint8_t, x, 0x194) = 1;
}
static void play_on(int32_t id, const float *m)
{
    const float at[3] = { m[12], m[13], m[14] };
    gs_play_at(id, at);
}
/* a motion's frame, once */
static uint8_t first(yboss7 *o, int32_t i, int32_t f)
{
    if (o->cue[i] == f) return 0;
    o->cue[i] = f;
    return 1;
}
static uint8_t among(int32_t f, const int16_t *t, int32_t n)
{
    for (int32_t k = 0; k < n; k++)
        if (t[k] == f) return 1;
    return 0;
}

/* ---- where they are ---- */
static void ease_alpha(float *a, const wg_bqueue *q)
{
    if (q->alpha == *a) return;
    if (1.0f <= q->alpha_rate) *a = q->alpha;
    else approach(a, q->alpha, xf32((long double)STEP * q->alpha_rate));
}
static void ease_yaw(float *yaw, D3DMATRIX *m, const wg_bqueue *q)
{
    if (q->yaw == *yaw) return;
    *yaw = ang_turn(xf32((long double)STEP * q->f_3c), *yaw, q->yaw);
    D3DXMatrixRotationY((D3DXMATRIX *)m, *yaw);
}
/* 0x4ab5fa .. 0x4ab6c5: where the script sent it */
static void sent(yboss7 *o)
{
    wg_bqueue *q = &o->q[0];
    float *p = &o->h.xform._41;
    if (0.0f == q->r) return;
    for (int k = 0; k < 3; k++) p[k] = xf32((long double)STEP * q->vel[k] + p[k]);
    const float dx = xf32((long double)q->to[0] - p[0]), dy = xf32((long double)q->to[1] - p[1]), dz = xf32((long double)q->to[2] - p[2]);
    if ((long double)dy * dy + (long double)dx * dx + (long double)dz * dz <= (long double)q->r * q->r) q->r = 0.0f;
}
/* 0x4ab792 .. 0x4ab961, 0x4ab961 .. 0x4abb4b: the way to its place, faster and faster */
static void goes(yboss7_way *w, float *p)
{
    if (0.0f == w->r) return;
    float d[3];
    for (int k = 0; k < 3; k++) w->v[k] = d[k] = xf32((long double)w->to[k] - p[k]);
    vec3_normalize(w->v, w->v);
    if ((long double)w->more + w->v0 < w->top) w->more = xf32((long double)w->acc + w->more);
    for (int k = 0; k < 3; k++) w->v[k] = xf32((long double)xf32((long double)w->v0 * w->v[k]) + xf32((long double)w->more * w->v[k]));
    for (int k = 0; k < 3; k++) p[k] = xf32((long double)xf32((long double)w->v[k] * STEP) + p[k]);
    if ((long double)d[0] * d[0] + (long double)d[1] * d[1] + (long double)d[2] * d[2] <= (long double)w->r * w->r) w->r = 0.0f;
}

/* ---- the orbs ---- */
/* 0x4abc09 .. 0x4abe80: they fly; their nodes are put where they are */
static void orbs_fly(yboss7 *o)
{
    for (int32_t i = 0; i < 6; i++) {
        if (!(0.0f == o->orb_r[i])) {
            float d[3], *v = o->orb_v[i], *p = o->orb_at[i];
            for (int k = 0; k < 3; k++) v[k] = d[k] = xf32((long double)o->orb_to[i][k] - p[k]);
            vec3_normalize(v, v);
            for (int k = 0; k < 3; k++) v[k] = xf32((long double)o->orb_speed * v[k]);
            for (int k = 0; k < 3; k++) p[k] = xf32((long double)xf32((long double)v[k] * STEP) + p[k]);
            if ((long double)d[0] * d[0] + (long double)d[1] * d[1] + (long double)d[2] * d[2] <= (long double)o->orb_r[i] * o->orb_r[i]) o->orb_r[i] = 0.0f;
        }
        if (0.0f == o->orb_r[i] && o->orbs == 3) continue;
        float *m = node(o, 0, s_orb[i]);
        memcpy(o->orb_home[i], m + 12, 12);
        memcpy(m + 12, o->orb_at[i], 12);
    }
}
static void orbs_rate(yboss7 *o, int32_t i, float v)
{
    o->orb_r[i] = v;
    o->orb_speed2 = v;
    o->orb_speed = v;
}
/* 0x4ac4fc .. 0x4ad133: their time: 1 out into a row, 160 lit, 240 they rush, 500 dark, 550 again or back, 620 the end */
static void orbs_step(yboss7 *o)
{
    if (!o->orbs) return;
    o->orb_t++;
    switch (o->orb_t) {
    case 1:
        for (int32_t i = 0; i < 6; i++) {
            float *p = o->orb_at[i], *to = o->orb_to[i];
            if (!o->orb_free) memcpy(p, node(o, 0, s_orb[i]) + 12, 12);
            if (o->orb_kind < 3) {
                const long double x = (long double)i * 5.0f;
                to[2] = p[2];
                to[1] = 1.0f;
                to[0] = xf32(o->orb_kind == 0 ? x - 12.5f : o->orb_kind == 1 ? x - 25.0f - 12.5f : x + 12.5f);
            }
            orbs_rate(o, i, 0.25f);
        }
        o->orbs = 2;
        break;
    case 160:
        for (int32_t i = 0; i < 6; i++) {
            o->orb_fx[i] = fx_on(o, 239, node(o, 0, s_orb[i]), 0.0f, 2, s_o, 2);
            gs_play(213, 1024);
        }
        break;
    case 240:
        for (int32_t i = 0; i < 6; i++) {
            float *to = o->orb_to[i];
            memcpy(o->orb_at[i], to, 12);
            if (o->orb_kind > 2) continue;
            const float way = o->orb_kind ? 48.0f : 16.0f;
            const uint8_t right = o->orb_kind ? o->orb_kind == 1 : i < 3;
            to[0] = xf32(right ? (long double)to[0] + way : (long double)to[0] - way);
            orbs_rate(o, i, o->orb_kind ? 0.1875f : 0.0625f);
        }
        break;
    case 500:
        for (int32_t i = 0; i < 6; i++) end_of(o->orb_fx[i]);
        break;
    case 550:
        if (o->orb_again) {
            o->orb_kind++;
            o->orbs = 2;
            o->orb_t = 0;
            o->orb_free = 1;
            if (o->orb_kind >= 3) o->orb_kind = 0;
            break;
        }
        o->orb_free = 0;
        memcpy(o->orb_at, o->orb_to, sizeof o->orb_at);
        memcpy(o->orb_to, o->orb_home, sizeof o->orb_to);
        for (int32_t i = 0; i < 6; i++) orbs_rate(o, i, 0.6f);
        o->orbs = 3;
        break;
    case 620:
        o->orb_kind++;
        o->orb_t = 0;
        o->orbs = 0;
        if (o->orb_kind >= 3) o->orb_kind = 0;
        memset(o->orb_at, 0, sizeof o->orb_at);
        memset(o->orb_to, 0, sizeof o->orb_to);
        for (int32_t i = 0; i < 6; i++) orbs_rate(o, i, 0.0f);
        break;
    }
}

/* ---- the parts ---- */
/* 0x4abf0c .. 0x4ac453: the volumes on the points (a fight lost in the last map: the hands' far away), the parts on the volumes */
static void put_on(gcoll *c, const gcoll *from)
{
    memcpy(c->at, from->at, 12);
    c->r = from->r;
}
static const gcoll *volume(const yboss7 *o, int32_t part, int32_t v)
{
    const int32_t b = part >= 32 ? 2 : part >= 29 ? 1 : 0;
    return v ? &o->vols[b][v - 1] : &o->body[b];
}
static float parts(yboss7 *o)
{
    YSF_TABLE(0x55cc98, const int8_t, k_own, [35]) = { 0, 6, 12, 23, 22, 25, 28, 31, 33, 35, 37, 39, 43, 45, 47, 50, 53, 56, 58, 62, 66, 70, 74, 78, 81, 84, 85, 88, 91, 0, 10, 16,
                                      0, 10, 16 };                         /* .rdata 0x55cc98 */
    YSF_TABLE(0x55cce0, const int8_t, k_more, [91]) = { 1,  2,  3,  4,  5,  7,  8,  9,  10, 11, 13, 14, 15, 16, 17, 18, 19, 20, 21, 24, 26, 27, 29, 30, 32, 34, 36, 38, 40, 41, 42,
                                       44, 46, 48, 49, 51, 52, 54, 55, 57, 59, 60, 61, 63, 64, 65, 67, 68, 69, 71, 72, 73, 75, 76, 77, 79, 80, 82, 83, 86, 87, 89,
                                       90, 1,  2,  3,  4,  5,  6,  7,  8,  9,  11, 12, 13, 14, 15, 1,  2,  3,  4,  5,  6,  7,  8,  9,  11, 12, 13, 14, 15 };   /* 0x55cce0 */
    for (int32_t i = 0; i < 3; i++) anim_points(o->mdl[i]);
    for (int32_t i = 0; i < 3; i++) {
        const ranim_pt *pt = o->mdl[i]->pts;
        for (gcoll *c = &o->body[i]; c; c = c->next, pt++) {
            memcpy(c->at, pt, 12);
            if (i > 0 && o->mute) c->at[0] = c->at[1] = c->at[2] = 99999.0f;
        }
    }
    float sum = 0.0f;
    for (int32_t i = 0; i < 35; i++) {
        uint8_t *x = (uint8_t *)o->parts[i];
        const gcoll *c = volume(o, i, k_own[i]);
        memcpy(x + 0x50, c->at, 12);
        put_on((gcoll *)(void *)(x + 0xa0), c);
        memcpy(x + 0x11c, c->at, 12);
        F(float, x, 0x118) = c->r;
        if (0.0f == F(float, x, 0x170)) continue;
        sum = xf32((long double)sum + F(float, x, 0x170));
        F(float, x, 0x170) = 0.0f;
    }
    int32_t n = 0;
    for (int32_t i = 0; i < 35; i++)
        for (gcoll *c = F(gcoll *, o->parts[i], 0xc8); c; c = c->next) put_on(c, volume(o, i, k_more[n++]));
    return sum;
}

/* ---- the body's motions ---- */
static const float s_h_ray[3] = { 6.0f, 12.0f, 24.0f };                    /* 0x559dfc */
static void takes(yboss7 *o, int32_t i, float v)
{
    for (int k = 0; k < 4; k++) F(float, o->parts[i], 0xf4 + 4 * k) = v;
}
/* 0x4ac7fa .. 0x4ad7e9 */
static void at_body(yboss7 *o, int32_t f)
{
    switch (o->state[0]) {
    case 2:
        if (o->act != 2 || f != 180) return;
        o->cue[0] = 180;
        takes(o, 28, 1.0f);
        F(float, o->parts[28], 0x100) = 0.0f;
        break;
    case 5:
        if (f == 265 && first(o, 0, f)) {
            const float *m = node(o, 0, "f_0113"), at[3] = { m[12], m[13], m[14] };
            fx_on(o, 346, m, s_h_ray[g_ps->difficulty], 2, s_o, 2);
            gs_play_at(215, at);
            yboss_shake(20, 0.35f, 0.35f, 0.25f);
        } else if (f == 276 && first(o, 0, f)) fx(o, 230, s_o, s_h_ray[g_ps->difficulty], 2);
        break;
    case 8:
        if (f == 409) {
            if (first(o, 0, f))
                for (int32_t i = 0; i < 6; i++) end_of(o->trail[i]);
        } else if (f == 435) {
            const float *m = node(o, 0, "f_0031");
            if (o->ball) {
                end_of(o->ball);
                o->ball = 0;
            }
            o->ball = fx_on(o, 345, m, 0.0f, 0, s_o, 1);
        }
        break;
    case 10:
        if (f != 470 || !first(o, 0, f)) return;
        for (int32_t i = 0; i < 6; i++) o->trail[i] = fx_on(o, 339, node(o, 0, s_orb[i]), 0.0f, 2, s_o, 2);
        break;
    }
}

/* ---- the hands' (i 1: 0x4ad81f .. 0x4af1c7, 2: 0x4af1c7 .. 0x4b0125) ---- */
static const float s_h_claw[3] = { 4.0f, 8.0f, 16.0f };                    /* 0x559dd8 */
static const float s_h_blow[3] = { 3.0f, 4.0f, 5.0f };                     /* 0x559de4 */
static const char *const s_tips[2] = { "f_0010", "f_0014" };               /* 0x55cd84 */

static void shot(yboss7 *o, int32_t b, int32_t kind, const float *at, const float *d, float speed, float acc, float f13, float f14, int32_t i15, int32_t i16, int32_t i17,
                 float f18, float f19, float f20, float f21)
{
    xx_projectile((gplayer *)(void *)o, b, kind, at[0], at[1], at[2], d[0], d[1], d[2], speed, acc, 0.0f, f13, f14, i15, i16, i17, f18, f19, f20, f21, 0.0f);
}
/* motion 1: a ball at the player */
static void throws(yboss7 *o, int32_t i)
{
    static const float k_v[3] = { 0.9f, 0.95f, 1.0f };                     /* 0x559dc0 */
    const int32_t diff = g_ps->difficulty;
    const float *m = node(o, i, "f_0006"), at[3] = { m[12], m[13], m[14] };
    float d[3];
    for (int k = 0; k < 3; k++) d[k] = xf32((long double)PL->pos[k] - at[k]);
    vec3_normalize(d, d);
    shot(o, 2, 241, at, d, xf32((long double)k_v[diff] * 0.2f), xf32((long double)k_v[diff] * 0.014f), 0.0f, 1.0f, 0, 0, 1, 0.10471976f, 0.0f, xf32(5 - diff), xf32(diff + 19));
    yboss_shake(6, 0.095f, 0.095f, 0.095f);
    gs_play_at(200, at);
}
/* motion 12: both hands down */
static void stamps(yboss7 *o, int32_t i)
{
    static const char *const k_a[5] = { "f_0016", "f_0017", "f_0018", "f_0019", "f_0020" };             /* 0x55cd4c */
    static const char *const k_b[6] = { "f_0015", "f_0016", "f_0017", "f_0018", "f_0019", "f_0020" };   /* 0x55cd60 */
    static const float k_up[3] = { 0.0f, 0.1f, 0.0f };
    for (int k = 0; k < 5; k++) fx_on(o, 245, node(o, i, k_a[k]), 10.0f, 2, k_up, 2);
    for (int k = 0; k < 6; k++) fx_on(o, 397, node(o, i, k_b[k]), 10.0f, 2, s_o, 1);
    yboss_shake(60, 0.1f, 0.1f, 0.0f);
    if (i == 1) gs_play(209, 1024);
}
/* YSF_00501170 (EDI x, the spec): GoXx sub 15, a spinning shot: gboss1.c xx_spin_setup */
void yxx_spin_setup(gxx *x, const yxx_spin_spec *s)
{
    F(uint16_t, x, 0x12) = 15;
    g_fxnew.xx_live[15]++;
    memcpy(x->pos, s->at, 12);
    F(int32_t, x, 0x160) = 84;
    F(float, x, 0x16c) = s->rot;
    F(float, x, 0x170) = s->spin;
    F(uint32_t, x, 0x164) = s->id;
    F(float, x, 0x168) = s->scale;
    F(float, x, 0x90) = xf32(input_fcos(s->ang) * s->speed);
    F(float, x, 0x98) = xf32(input_fsin(s->ang) * s->speed);
    F(float, x, 0x94) = s->vy;
    if (g_gobj.pool[GP_BOSS7].live[0]) ystats_by_kind(6, &F(pstats, x, 0xd4));
    hit_start(x, 1, 0x36, 7, 0.0f, 1.0f, F(float, x, 0x168), (int32_t)s->id, 0, 0, -1);
    memcpy((uint8_t *)x + 0x11c, x->pos, 12);
    F(float, x, 0x128) = xf32((long double)F(float, x, 0x118) * 0.5f);
    F(int32_t, x, 0x12c) = 1;
    F(float, x, 0x120) = xf32((long double)F(float, x, 0x120) - 0.75f);
    F(float, x, 0x140) = 1.0f;
    static const uint16_t k_0[8] = { 0x180, 0x188, 0x18c, 0x198, 0x1a0, 0x1b0, 0x1bc, 0x1c8 }, k_1[4] = { 0x1a4, 0x1b8, 0x1d0, 0x1d4 };
    for (int k = 0; k < 8; k++) F(float, x, k_0[k]) = 0.0f;
    for (int k = 0; k < 4; k++) F(float, x, k_1[k]) = 1.0f;
}
/* motion 15: spinning shots from between the hands */
static void spins(yboss7 *o, int32_t i, int32_t f)
{
    if (f < 604 || f > 624 || (f >= 614 && !(o->clock & 1))) return;
    void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    gxx *x = slot ? xx_new(slot) : 0;
    if (!x) return;
    yxx_spin_spec s;
    memset(&s, 0, sizeof s);
    const float *m = node(o, i, "f_0006");
    if (m) {
        s.at[0] = xf32(i == 1 ? (long double)m[12] + 1.1f : (long double)m[12] - 1.1f);
        s.at[1] = xf32((long double)m[13] + x87_rt(0.0L));
        s.at[2] = m[14];
    }
    m = node(o, 0, "f_0013");
    const float dx = xf32((long double)s.at[0] - m[12]), dz = xf32((long double)s.at[2] - m[14]);
    const float a = xf32(crt_atan2(dz, dx));
    s.ang = xf32((long double)(int32_t)random_u15() * 0x1.0002p-16f + a);
    s.speed = 0.3f;
    s.scale = 1.25f;
    s.vy = -0.06f;
    s.rot = xf32((long double)random_f() * 0x1.921fb6p+2f);
    s.spin = f % 4 ? -0.03f : 0.03f;
    s.id = o->atk_id;
    yxx_spin_setup(x, &s);
    if (f == 605 && first(o, i, f)) play_on(206, node(o, i, "f_0006"));
}
/* motion 16: at 639 an effect on two fingers, at 659 four shots down from each, at the player or (act 1) at two places */
static void rains(yboss7 *o, int32_t i, int32_t f)
{
    if (f == 639 && first(o, i, f)) {
        for (int k = 0; k < 2; k++) fx_on(o, 330, node(o, i, s_tips[k]), 0.0f, 1, s_o, 2);
        if (i == 2) play_on(203, node(o, i, "f_0006"));
    }
    if (f != 659 || !first(o, i, f)) return;
    yboss_spot *t = G.rain[i - 1];
    if (!(*G.rain_set & (uint32_t)i)) {
        *G.rain_set |= (uint32_t)i;
        t[0][0] = -5.2f;
        t[0][1] = 0.0f;
        t[0][2] = i == 1 ? 8.0f : 2.1f;
        t[1][0] = 5.2f;
        t[1][1] = 0.0f;
        t[1][2] = i == 1 ? 2.1f : 8.0f;
    }
    for (int k = 0; k < 2; k++) {
        const float *m = node(o, i, s_tips[k]), at[3] = { m[12], m[13], m[14] };
        float to[3];
        memcpy(to, o->act > 0 ? t[k] : PL->pos, 12);
        to[0] = xf32((long double)random_range(-3.0f, 3.0f) + to[0]);
        to[2] = xf32((long double)random_range(-1.5f, 1.5f) + to[2]);
        float d[3] = { xf32((long double)to[0] - at[0]), xf32((i == 1 ? x87_rt(-0.1f) : x87_rt(-0.25f)) - at[1]), xf32((long double)to[2] - at[2]) };
        vec3_normalize(d, d);
        shot(o, 34, 336, at, d, 0.5f, 0.05f, 5.0f, i == 1 ? 1.5f : 1.0f, 343, 3, 6, 0.017453292f, 0.0f, 3.0f, 6.0f);
    }
    if (i == 1) play_on(203, node(o, i, "f_0006"));
}
/* motions 19 / 25: the ground struck */
static void strikes(yboss7 *o, int32_t i)
{
    play_on(214, node(o, i, "f_0006"));
    yboss_shake(8, 0.3f, 0.3f, 0.0f);
}
static void slams(yboss7 *o, int32_t i)
{
    const float *m = node(o, i, "f_0006"), at[3] = { m[12], 0.0f, m[14] };
    fx(o, 350, at, s_h_blow[g_ps->difficulty], 1);
    strikes(o, i);
}
/* motion 23: dust drawn to the player */
static void dust(yboss7 *o, int32_t i)
{
    const float *m = node(o, i, "f_0006"), at[3] = { m[12], m[13], m[14] };
    const float to[3] = { PL->pos[0], PL->pos[1], PL->pos[2] };
    const float x = xf32((long double)random_range(-2.5f, 2.5f) + at[0]);
    const float z = xf32((long double)random_range(-2.5f, 2.5f) + at[2]);
    const float y = xf32((long double)random_range(-2.5f, 2.5f) + at[1]);
    float d[3] = { xf32((long double)x - to[0]), xf32((long double)y - to[1]), xf32((long double)z - to[2]) };
    vec3_normalize(d, d);
    shot(o, 35, 347, to, d, i == 1 ? 0.05f : 0.03f, i == 1 ? 0.01f : 0.005f, 0.0f, 0.0f, 0, 0, 1, 0x1.921fb6p+2f, i == 1 ? 1.0f : 2.0f, 30.0f, 9999.0f);
}
/* 0x4adad0: motion 2, the first hand: a ray charged, let go at the ground under the player */
static void ray(yboss7 *o, int32_t f)
{
    static const float k_h[3] = { 5.0f, 10.0f, 20.0f };                    /* 0x559dcc */
    if (f == 144 && first(o, 1, f)) {
        const float *m = node(o, 1, "f_0022"), at[3] = { m[12], m[13], m[14] };
        fx_on(o, 242, m, 0.0f, 0, s_o, 2);
        gs_play_at(201, at);
    } else if (f == 210 && first(o, 1, f)) {
        const float *m = node(o, 1, "f_0022"), at[3] = { m[12], m[13], m[14] };
        float d[3] = { xf32((long double)PL->pos[0] - at[0]), xf32(x87_rt(-0.1f) - at[1]), xf32((long double)PL->pos[2] - at[2]) };
        vec3_normalize(d, d);
        shot(o, 34, 325, at, d, 0.2f, 0.05f, k_h[g_ps->difficulty], 3.0f, 0, 0, 0, 0.0f, 0.0f, 0.0f, 15.0f);
        gs_play_at(217, at);
    }
}
/* 0x4ae056: motions 5 .. 10: six blows down, it follows the player between them */
static void pounds(yboss7 *o, int32_t f)
{
    static const int16_t k_go[6] = { 331, 351, 371, 391, 411, 431 }, k_hit[6] = { 348, 368, 388, 408, 428, 448 };
    static const float k_h[3] = { 2.0f, 4.0f, 8.0f };                      /* 0x559df0 */
    const float x = PL->pos[0];
    if (f == 324 && first(o, 1, f)) gs_play_at(207, &o->h.xform._41);
    else if (among(f, k_go, 6) && first(o, 1, f)) {
        yboss7_way *w = &o->hand_way;
        memcpy(w->to, o->hand_at, 12);
        w->to[0] = x;
        w->r = 1.25f;
        w->top = 2.5f;
        w->v0 = 0.099999994f;
        w->acc = 0.020000001f;
        w->more = 0.0f;
        o->hand_wait = (uint32_t)rnd(20);
    }
    o->way.to[0] = PL->pos[0];
    if (!among(f, k_hit, 6) || !first(o, 1, f)) return;
    const float *m = node(o, 1, "f_0016"), at[3] = { m[12], 0.0f, m[14] };
    fx(o, 326, at, k_h[g_ps->difficulty], 0);
    play_on(208, node(o, 1, "f_0006"));
    yboss_shake(20, 0.25f, 0.25f, 0.0f);
}
/* 0x4ae349: motion 11: back to the body */
static void returns(yboss7 *o, int32_t f)
{
    if (f == 464 && first(o, 1, f)) gs_play_at(207, &o->h.xform._41);
    else if (f == 451 && first(o, 1, f)) {
        yboss7_way *w = &o->hand_way;
        memcpy(w->to, &o->h.xform._41, 12);
        w->r = 0.125f;
        w->top = 0.25f;
        w->v0 = 0.01f;
        w->acc = 0.002f;
        w->more = 0.0f;
    } else if (f == 490) first(o, 1, f);
}
static void at_hand(yboss7 *o, int32_t i, int32_t f)
{
    static const int16_t k_1[2][6] = { { 57, 70, 83, 96, 109, 122 }, { 46, 62, 75, 88, 101, 122 } }, k_25[2][3] = { { 1048, 1088, 1124 }, { 1042, 1077, 1124 } };
    const int32_t s = o->state[i];
    switch (s) {
    case 1:
        if (among(f, k_1[i - 1], 6) && first(o, i, f)) throws(o, i);
        break;
    case 2:
        if (i == 1) ray(o, f);
        break;
    case 5: case 6: case 7: case 8: case 9: case 10:
        if (i == 1) pounds(o, f);
        break;
    case 11:
        if (i == 1) returns(o, f);
        break;
    case 12:
        if (f == 506 && first(o, i, f)) stamps(o, i);
        break;
    case 15: spins(o, i, f); break;
    case 16: rains(o, i, f); break;
    case 17:
        if (i == 1 && f == 695 && first(o, i, f)) {
            o->ray_fx = fx_on(o, 331, node(o, i, "f_0022"), s_h_claw[g_ps->difficulty], 2, s_o, 2);
            play_on(212, node(o, i, "f_0006"));
        }
        break;
    case 19:
        if (f == 823 && first(o, i, f)) {
            fx_on(o, 244, node(o, i, "f_0006"), s_h_blow[g_ps->difficulty], 1, s_o, 2);
            strikes(o, i);
        }
        break;
    case 21:
        if (i == 1 && f == 888 && first(o, i, f)) fx_on(o, 345, node(o, i, "f_0022"), s_h_claw[g_ps->difficulty], 2, s_o, 2);
        break;
    case 23:
        if (f % 6 == (i == 1 ? 0 : 3) && f >= 960 && f <= 985 && first(o, i, f)) dust(o, i);
        break;
    case 25:
        if (among(f, k_25[i - 1], 3) && first(o, i, f)) slams(o, i);
        break;
    }
}

/* 0x4abe80 .. 0x4b0131 */
static void acts(yboss7 *o)
{
    int32_t f[3];
    for (int i = 0; i < 3; i++) f[i] = crt_ftol(o->ctl[i].t);
    obj_dec_counts(o);
    const float hit = parts(o);
    float *hp = &o->h.stats.hp;
    if (hit > 0.0f && !o->safe) {
        o->taken = xf32((long double)hit + o->taken);
        *hp = xf32((long double)*hp - hit);
        if (1.0f > *hp) *hp = 0.0f;
    }
    if ((uint32_t)o->act <= 2 && o->floored && *hp < 1000.0f) *hp = 1000.0f;
    if (1.0f <= *hp) {
        orbs_step(o);
        at_body(o, f[0]);
        at_hand(o, 1, f[1]);
        at_hand(o, 2, f[2]);
    }
    o->clock++;
}
/* 0x4b0131 .. 0x4b0346: it bursts, by volume */
static void bursts(yboss7 *o)
{
    for (int32_t i = 0; i < 3; i++) {
        int32_t k = 0;
        for (gcoll *c = &o->body[i]; c; c = c->next, k++) {
            if (rnd(32) || o->burst[k] || k >= 36) continue;
            const uint32_t rz = random_u15(), ry = random_u15(), rx = random_u15();
            const float size[3] = { xf32((long double)(int32_t)(rx % 50) * 0.01f + 0.3f), xf32((long double)(int32_t)(ry % 50) * 0.01f + 0.3f),
                                    xf32((long double)(int32_t)(rz % 50) * 0.01f + 0.3f) };
            if (rnd(8)) fx_spawn(280, c->at, s_o, size, 0, 1, &o->h.stats, 0.0f, 1.0f, 2, 0, -1);
            else yxx_dust(7, 0xc0bda684u, 0, c->at, xf32((long double)rnd(100) * 0.005f + 0.55f), 0.32f, 0.012f, 0.0f, 0);
            o->burst[k] = 1;
        }
    }
}

/* ---- the draw ---- */
static void queue(yboss7 *o, float alpha, const float *p, void (*fn)(drawrec *, uint32_t))
{
    if (0.0f < alpha) yboss_queue_at(o, 1.0f == o->alpha ? 1.0f : 0.5f, p, fn);
}
static void shadow(int32_t list, uint32_t c, const float *at, float ground)
{
    if (shadow_decal(list, c, at, 18.0f, ground, 2)) shadow_blob(list, c, at, 18.0f, ground, 2, G.up);
}
static void mirrored(void)
{
    IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, 4, (const float *)&g_view->proj_t, 4);
    rs_rt_restore();
}
/* 0x4b055c .. 0x4b07fb */
static void shadows(yboss7 *o)
{
    const float *p = &o->h.xform._41;
    gxx_mirror *m = (gxx_mirror *)(void *)o->mirror[0];
    if (mirror_rt_begin(m) >= 0) {
        const float at[3] = { p[0], 0.0f, p[2] };
        anim_pose(o->mdl[3], &o->h.xform, &o->h.local, o->ctl[0].t, 0, 0x7fffffff, 0.0f);
        mirror_pass((const D3DMATRIX *)(const void *)m, o->mdl[3], p, 30.0f, 0, NULL);
        mirrored();
        shadow(4, yboss_rgba(o->alpha, 88.0f), at, 0.0f);
    }
    m = (gxx_mirror *)(void *)o->mirror[1];
    if (mirror_rt_begin(m) < 0) return;
    const float at[3] = { o->hand_at[0], 0.0f, xf32((long double)o->hand_at[2] + 1.5f) };
    for (int i = 1; i < 3; i++) anim_pose(o->mdl[3 + i], &o->hand_xform, &o->hand_local, o->ctl[i].t, 0, 0x7fffffff, 0.0f);
    for (int i = 1; i < 3; i++) mirror_pass((const D3DMATRIX *)(const void *)m, o->mdl[3 + i], o->hand_at, 30.0f, 0, NULL);
    mirrored();
    shadow(10, yboss_rgba(o->hand_alpha, 88.0f), at, 0.1f);
}
static uint8_t seen(const yboss7 *o)
{
    const uint8_t *m = (const uint8_t *)o->mdl[0];
    const float *p = &o->h.xform._41;
    const float c[3] = { xf32((long double)F(const float, m, 0x94) + p[0]), xf32((long double)F(const float, m, 0x98) + p[1]),
                         xf32((long double)F(const float, m, 0x9c) + p[2]) };
    return rs_frustum_sphere(c, F(const float, m, 0xa0));
}

/* YSF_004ab440 (ECX): GoBoss7's update */
void yboss7_update(yboss7 *o)
{
    if (!*G.paused) {
        for (int32_t i = 0; i < 3; i++) {
            if (o->alpha > 0.8f) anim_step(&o->ctl[i], STEP);
            const wg_bqueue *q = &o->q[i];
            if (!o->q[0].on) {                                         /* 0x4ab4c0: the first's for all three */
                if (i == 0) yboss7_think(o);
            } else if (o->state[i] != q->act) {
                anim_set(&o->ctl[i], q->act, q->blend, q->ofs, q->stop);
                o->state[i] = q->act;
            }
        }
        ease_alpha(&o->alpha, &o->q[0]);
        ease_alpha(&o->hand_alpha, &o->q[1]);
        sent(o);
        ease_yaw(&o->yaw, &o->h.local, &o->q[0]);
        ease_yaw(&o->hand_yaw, &o->hand_local, &o->q[1]);
        goes(&o->way, &o->h.xform._41);
        goes(&o->hand_way, o->hand_at);
        if (!(0.0f == o->glow)) {
            o->glow = xf32((long double)o->glow - xf32((long double)STEP * 0.075f));
            if (o->glow < 0.0f) o->glow = 0.0f;
        }
        anim_ctl_pose(&o->ctl[0], &o->h.xform, &o->h.local);
        for (int i = 1; i < 3; i++) {
            memcpy(&o->hand_xform._41, o->hand_at, 12);
            anim_ctl_pose(&o->ctl[i], &o->hand_xform, &o->hand_local);
        }
        if (o->orbs > 1) orbs_fly(o);
        if (*G.whole) acts(o);
        if (1.0f > o->h.stats.hp && o->dead) bursts(o);
    }
    if (*G.drawn) {
        if (!seen(o)) return;
        queue(o, o->alpha, &o->h.xform._41, G.cb_draw7);
        queue(o, o->hand_alpha, o->hand_at, G.cb_draw7h);
        shadows(o);
    }
    if (*G.whole) o->hurt = 0;
}
