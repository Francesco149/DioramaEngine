/* ysf/boss4u.c — GoBoss4's update (0x499300), see ysf/boss.h, boss4.c: the motions' frames grow the stones. */
#include "ysf/boss.h"
#include <d3dx9math.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gactmove.h"
#include "gai.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gmath.h"
#include "gmodel.h"
#include "gscr_xx.h"
#include "gshadow.h"
#include "gsound.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "ranim.h"
#include "rgoxx.h"
#include "rinput.h"
#include "ysf/damage.h"
#include "ysf/effect.h"
#include "ysf/gdraw.h"
#include "ysf/gplayer.h"
#include "ysf/gstats.h"
#include "ysf/plstate.h"
#include "ysf/sound.h"
#include "../retail_data.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define F(T, p, off) (*(T *)(void *)((uint8_t *)(p) + (off)))
#define G g_yboss
#define PL (*G.player)
#define STEP (*G.step)
#define PI_D 0x1.921fb6p+1
#define HPI_D 0x1.921fb6p+0
static const float s_o[3] = { 0.0f, 0.0f, 0.0f }, s_i[3] = { 1.0f, 1.0f, 1.0f };
static int32_t rnd(int32_t n) { return (int32_t)random_u15() % n; }
static int32_t mod10(uint32_t r) { return (int32_t)r % 10; }

/* the CRT's __CIcos / __CIsin, rounded (YSF_0049ea60, YSF_0049ea80) */
static long double ci(void *fn, long double x)
{
    long double r;
    __asm__ volatile("call *%1" : "=t"(r) : "r"(fn), "0"(x) : "eax", "ecx", "edx", "cc", "memory");
    return r;
}
float yboss4_cos(float a) { return xf32(ci(g_yactmove.ci_cos, a)); }
float yboss4_sin(float a) { return xf32(ci(g_yactmove.ci_sin, a)); }

static const float *node(yboss4 *o, const char *name) { return (const float *)(const void *)model_node_world(o->b.mdl[0], name); }
static void *fx(yboss4 *o, int32_t id, const float *at, const float *scale, float dur) { return fx_spawn(id, at, s_o, scale, 0, 1, &o->b.stats, 0.0f, dur, 2, 0, -1); }
static void ride(void *x, const void *m)
{
    if (x) yfx_attach(x, m, s_o, s_o, s_i, 1);
}
static void *fx_on(yboss4 *o, int32_t id, const void *m, float dur)
{
    void *x = fx(o, id, s_o, s_i, dur);
    ride(x, m);
    return x;
}
static void identity(float *m)
{
    memset(m, 0, 64);
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}
static void play_at(int32_t id, const float *m)
{
    const float at[3] = { m[12], m[13], m[14] };
    gs_play_at(id, at);
}
static void shake(int32_t t)
{
    G.shake[0] = 0.0f;
    *G.shake_t = t;
    G.shake[1] = 0.4f;
    G.shake[2] = 0.0f;
}
static void blur(float a, float v)
{
    G.blur[0] = a;
    G.blur[1] = v;
}

/* ---- before the fight ---- */
/* 0x4994d3 .. 0x4996c9: the script's 101: thirty stones around it, an effect until it stands there */
static void wakes(yboss4 *o)
{
    const float *p = yboss_pos(&o->b), at[3] = { p[0], p[1], p[2] };
    for (int32_t i = 0; i < 30; i++) {
        const float r = xf32(rnd(5) + 5);
        const float a = xf32((long double)i * 0.19625f);
        const float s = yboss4_sin(a);
        const int32_t nz = rnd(20);
        const float c = yboss4_cos(a);
        const float z = xf32((long double)s * r + at[2] + (long double)nz / 10.0f);
        const int32_t nx = rnd(20);
        const float x = xf32((long double)c * r + at[0] + (long double)nx / 10.0f);
        yboss4_grow(o, x, 10.0f, z, 0.8f, 0, 0);
    }
    o->rise_fx = fx(o, 84, p, s_i, 3.0f);
    o->asleep = 0;
    o->b.q.on = 1;
}
/* 0x4999e5 .. 0x499bcf: it comes out of the floor */
static void rises(yboss4 *o)
{
    static const float k_s[3] = { 1.2f, 1.2f, 1.2f };
    yboss *b = &o->b;
    if (!o->rises) return;
    o->shown = xf32((long double)STEP * 0.0075f + o->shown);
    if (!(1.0f <= o->shown)) return;
    o->shown = 1.0f;
    o->rises = 0;
    if (!o->rise_fx) return;
    gs_play_at(162, yboss_pos(b));
    F(uint8_t, o->rise_fx, 0x194) = 1;
    o->rise_fx = 0;
    fx(o, 85, yboss_pos(b), k_s, 3.0f);
    blur(0.4f, -0.001f);
    shake(120);
    b->state = 12;
    b->q.act = 12;
    anim_set(&b->ctl, 12, 0, 0, 0xffffffffu);
    b->atk_id = (++*G.seq5 & 0xffffffu) | 0x5000000u;
    b->prev = b->state;
}

/* ---- the climb (motion 23): it holds the player ---- */
/* 0x499bcf .. 0x499e14 */
static void climb(yboss4 *o)
{
    yboss *b = &o->b;
    const float *m = node(o, "f_0037");
    const float at[3] = { xf32(o->climbs % 2 == 1 ? (long double)m[12] + 1.0f : (long double)m[12] - 1.0f), xf32((long double)m[13] + 0.5f), m[14] };
    if (b->state == 23) {
        if (!o->shaft) {
            yboss_pos(b)[0] = PL->pos[0];
            yboss_pos(b)[2] = PL->pos[2];
        }
        const float *p = PL->pos;
        const float dx = xf32((long double)at[0] - p[0]), dy = xf32((long double)at[1] - p[1]), dz = xf32((long double)at[2] - p[2]);
        const float d2 = xf32((long double)dy * dy + (long double)dx * dx + (long double)dz * dz);
        if (!o->shaft && 2.5f > d2 && 0.0f < g_ps->stats.hp) {
            o->shaft = 1;
            chan_set(&F(gchan, PL, 0x8b0), 0);
            F(int32_t, PL, 0x990) = 0;
            F(int32_t, PL, 0x744) = 0;
            F(float, PL, 0x4d4) = 505.0f;
            uint8_t *c = *G.cam;
            F(int32_t, c, 0x4e8) = 0;
            memcpy(c + 0x508, PL->pos, 12);
            G.fade->target = 1.0f;
            G.fade->speed = 0.03f;
            G.fade->rgb = 0xffffffu;
            G.fade->rgb2 = 0;
            gs_play_at(163, yboss_pos(b));
        }
    }
    float *p = PL->pos;
    if (o->shaft == 2) {
        o->shaft = 3;
        p[0] = 35.0f;
        p[1] = 500.0f;
        p[2] = 35.0f;
        G.fade->alpha = 1.0f;
    } else if (o->shaft == 1) memcpy(p, at, 12);
    else return;
    actor_place(PL, PL->pos, 0.0f);
}

/* 0x499e14 .. 0x499f52: the clock, the end's fade */
static void clocks(yboss4 *o)
{
    yboss *b = &o->b;
    o->tick = xf32((long double)STEP + o->tick);
    o->drip = 0;
    if (1.0f < o->tick) {
        o->tick = -1.0f;
        o->clock++;
        if (o->wish_wait) o->wish_wait--;
        if (o->hurt_n) o->hurt_n--;
        if (o->dead_n > 1 && o->dead_n < 200) o->dead_n++;
        o->drip = 1;
    }
    if (!(1.0f > b->stats.hp)) return;
    o->flash = xf32((long double)xf32((long double)STEP * 0.003f) + o->flash);
    if (o->flash > 1.0f) o->flash = 1.0f;
    if (o->dead_n <= 80) return;
    b->alpha = xf32((long double)b->alpha - xf32((long double)STEP * 0.007f));
    if (0.0f > b->alpha) b->alpha = 0.0f;
}

/* ---- where it looks ---- */
static uint8_t looks(const yboss4 *o, int32_t f)
{
    const yboss *b = &o->b;
    if (b->state == 11 && (f < 397 || b->stats.hp > (long double)b->stats.max_hp - (long double)b->stats.max_hp * 0.25f)) return 1;
    return b->state == 0 && !b->q.on;
}
static void node_turn(yboss4 *o, const char *name, float pitch, float roll)
{
    rnode *n0 = model_node(o->b.mdl[0], name), *n1 = model_node(o->b.mdl[1], name);
    n0->rot_ex_w = 1.0f;
    n1->rot_ex_w = 1.0f;
    D3DXQuaternionRotationYawPitchRoll((D3DXQUATERNION *)n0->rot_ex, 0.0f, pitch, roll);
    memcpy(n1->rot_ex, n0->rot_ex, 16);
}
/* 0x499f52 .. 0x49a325: the head after the player, never behind it; its gaze up and down */
static void head(yboss4 *o, int32_t f)
{
    const rnode *n = model_node(o->b.mdl[0], "f_0008");
    if (n) {
        const float mx = F(const float, n, 0x70), mz = F(const float, n, 0x78);
        if (looks(o, f)) {
            memcpy(o->seen, PL->pos, 12);
            const float dx = xf32((long double)o->seen[0] - mx);
            const long double lim = (long double)mz - 1.0f;
            const float z = o->seen[2] > lim ? xf32(lim) : o->seen[2];
            o->face_to = xf32(crt_atan2(xf32((long double)z - mz), dx));
        } else o->face_to = -0x1.921fb6p+0f;
        o->face = ang_turn(xf32((long double)STEP * 0.02f), o->face, o->face_to);
        node_turn(o, "f_0008", 0.0f, ang_norm(xf32((PI_D - (long double)o->face) + HPI_D)));
    }
    n = model_node(o->b.mdl[0], "f_0012");
    if (!n) return;
    const float my = F(const float, n, 0x74), mz = F(const float, n, 0x78);
    if (looks(o, f)) {
        memcpy(o->seen, PL->pos, 12);
        const long double lim = (long double)mz - 1.0f;
        const float z = o->seen[2] > lim ? xf32(lim) : o->seen[2];
        const float dz = xf32((long double)z - mz);
        float y = 1.0f;
        if (o->b.state == 0) {
            const long double top = (long double)my + 3.0f;
            y = o->seen[1] > top ? xf32(top) : o->seen[1];
        }
        o->look_to = xf32(crt_atan2(xf32((long double)y - my), dz));
    } else o->look_to = -2.1991148f;
    o->look = ang_turn(xf32((long double)STEP * 0.04f), o->look, o->look_to);
    node_turn(o, "f_0012", ang_norm(xf32((PI_D - (long double)o->look) + HPI_D - 0x1.921fb6p-2)), 0.0f);
}

/* ---- its volumes, its parts ---- */
static const gcoll *volume(const yboss4 *o, int32_t i) { return i ? &o->vols[i - 1] : &o->b.coll; }
/* 0x49a3a2 .. 0x49a788 */
static void parts(yboss4 *o)
{
    static const uint8_t k_at[9] = { 1, 7, 10, 17, 24, 27, 42, 45, 54 };   /* .rdata 0x55c8f8 */
    YSF_TABLE(0x55c910, const uint8_t, k_chain, [53]) = { 0,  2,  3,  4,  5,  6,  8,  9,  11, 12, 13, 14, 15, 16, 18, 19, 20, 21, 22, 23, 25, 26, 28, 29, 30, 31, 32,
                                         33, 34, 35, 36, 37, 38, 39, 40, 41, 43, 44, 46, 47, 48, 49, 50, 51, 52, 53, 55, 56, 57, 58, 59, 60, 61 };   /* 0x55c910 */
    pstats *s = &o->b.stats;
    const int32_t st = o->b.state;
    float sum = 0.0f;
    for (int i = 0; i < 9; i++) {
        const gcoll *v = volume(o, k_at[i]);
        gxx *x = o->parts[i];
        memcpy(x->pos, v->at, 12);
        memcpy(x->coll.at, v->at, 12);
        x->coll.r = v->r;
        memcpy(&F(float, x, 0x11c), v->at, 12);
        F(float, x, 0x118) = v->r;
        const float hit = F(float, x, 0x170);
        if (!(0.0f == hit)) {
            if (i >= 7 && !o->hurt_n) o->hurt_n = 30;
            if (st != 19 && st != 23 && i >= 7 && !o->wish) o->wish = i == 7 ? 1 : 2;
            sum = xf32((long double)hit + sum);
            F(float, x, 0x170) = 0.0f;
        }
        if (F(int32_t, x, 0x180) && k_at[i] == 7) o->close = 1;
    }
    int32_t k = 0;
    for (int i = 0; i < 9; i++)
        for (gcoll *c = o->parts[i]->coll.next; c; c = c->next, k++) {
            const gcoll *v = volume(o, k_chain[k]);
            memcpy(c->at, v->at, 12);
            const float r = v->r;
            c->r = r;
            yboss4_smash(o, c->at[0], c->at[1], c->at[2], r);
            if (!o->drip || o->clock % 12 != (uint32_t)(k % 12) || o->dead_n >= 60 || rnd(10) >= 5) continue;
            const float d = xf32((long double)v->r + v->r), size[3] = { d, d, d };
            fx(o, 229, c->at, size, 3.0f);
        }
    if (!(sum > 0.0f)) return;
    if (o->b.state != 19 && o->b.state != 23) s->hp = xf32((long double)s->hp - sum);
    if (1.0f > s->hp) s->hp = 0.0f;
}

/* ---- what a motion does at a frame ---- */
/* a stone about (x, z): the size, z, x drawn in that order */
static void stone(yboss4 *o, float x, float z, int32_t late, int32_t hard)
{
    const uint32_t rs = random_u15(), rz = random_u15(), rx = random_u15();
    const float s = xf32((long double)((int32_t)rs % 5) / 10.0f + 0.6);
    yboss4_grow(o, xf32((long double)mod10(rx) / 10.0f + x), 10.0f, xf32((long double)mod10(rz) / 10.0f + z), s, late, hard);
}
/* twelve around (x, z) */
static void ring(yboss4 *o, double x, double z)
{
    for (int32_t i = 0; i < 12; i++) {
        const float a = xf32((long double)i * 0x1.0bf258bf258bfp-1);
        const uint32_t rs = random_u15(), rz = random_u15(), rx = random_u15();
        const float s = xf32((long double)((int32_t)rs % 5) / 10.0f + 0.6);
        const float az = xf32((long double)yboss4_sin(a) * 2.2f + z + (long double)mod10(rz) / 10.0f);
        const float ax = xf32((long double)yboss4_cos(a) * 2.2f + x + (long double)mod10(rx) / 10.0f);
        yboss4_grow(o, ax, 10.0f, az, s, 0, 0);
    }
}
/* 32 around where its hand came down */
static void circle(yboss4 *o, float r, float s)
{
    for (int32_t i = 0; i < 32; i++) {
        const float a = xf32((long double)i * 0.19625);
        const uint32_t rz = random_u15(), rx = random_u15();
        const float z = xf32((long double)yboss4_sin(a) * r + o->strike_at[2] + (long double)mod10(rz) / 10.0f);
        const float x = xf32((long double)yboss4_cos(a) * r + o->strike_at[0] + (long double)mod10(rx) / 10.0f);
        yboss4_grow(o, x, 10.0f, z, s, 0, 0);
    }
}
/* a place on the floor by chance */
static int32_t chance(float *x, float *z)
{
    *x = xf32(rnd(40) + 15);
    *z = xf32(rnd(40) + 15);
    return yboss4_room(*x, *z);
}
/* one falling stone's effect by `cue`, its matrix (retail lets the cue run past the 64 there are), three stones 22 frames later */
static void falls(yboss4 *o, const float (*spots)[2], const uint8_t *fixed, int32_t nfixed, uint8_t sound)
{
    void *e = fx(o, 69, s_o, s_i, 1.0f);
    if (e) {
        float *m = (float *)(void *)((uint8_t *)o + 0x12060 + o->cue * 64);
        float x = 0.0f, z = 0.0f;
        int32_t hard = 0;
        identity(m);
        if (o->cue < nfixed && fixed[o->cue]) {
            x = spots[o->cue][0];
            z = spots[o->cue][1];
            hard = 1;
        } else
            for (int i = 0; i < 100 && !chance(&x, &z); i++) {}
        m[12] = x;
        m[13] = 10.0f;
        m[14] = z;
        yfx_attach(e, m, s_o, s_o, s_i, 1);
        for (int i = 0; i < 3; i++) stone(o, x, z, 22, hard);
        if (sound) {
            const float at[3] = { x, 10.0f, z };
            gs_play_at(167, at);
            gs_play_at(349, at);
        }
    }
    o->cue++;
}

/* 0x49a7d9 .. 0x49bb14: the roar: stones fall, it draws the player in, some stones topple */
static void at_12(yboss4 *o, int32_t f)
{
    static const float k_at[5][2] = { { 43.0f, 33.0f }, { 27.0f, 33.0f }, { 35.0f, 41.0f }, { 38.0f, 41.0f }, { 32.0f, 41.0f } };
    static const uint8_t k_on[5] = { 1, 1, 1, 1, 1 };
    if ((f == 420 || f == 434 || f == 449 || f == 464) && o->unk_278 != f) {
        o->unk_278 = f;
        gs_play(328, 1024);
    }
    if (f == 420 && !o->cue) {
        const float *m = node(o, "f_0017");
        identity(&F(float, o, 0xb90));
        o->ring_at[0] = m[12];
        o->ring_at[1] = xf32((long double)m[13] - 5.0f);
        o->ring_at[2] = m[14];
        o->fx = fx_on(o, 68, o->ring_m, 1.0f);
        blur(0.8f, -0.004f);
        play_at(156, m);
    }
    if (f < 420) return;
    if (o->cue == f - 420 && (o->diff == 2 ? f < 427 : o->diff < 2 && f < 425)) falls(o, k_at, k_on, 5, 0);
    if (f <= 480 && PL) {
        const float d = xf32((long double)PL->pos[2] - yboss_pos(&o->b)[2]);
        long double near_by = 15.0f - (long double)xf32(__builtin_fabsl(d));
        if (0.0f > near_by) near_by = 0.0f;
        const float k = xf32(near_by / 15.0f * 0.5f + 0.7f);
        const float by = f >= 470 ? xf32((long double)(480 - f) / 10.0f) : f < 430 ? xf32((long double)(f - 420) / 10.0f) : 1.0f;
        F(float, PL, 0x458) = xf32((long double)F(float, PL, 0x458) - (long double)k * 0.0245f * by);
    }
    if (f <= 470) yboss4_topple(o);
}
/* 0x49c3af .. 0x49cb3e: before the climb */
static void at_16(yboss4 *o, int32_t f)
{
    static const float k_at[7][2] = { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 34.0f, 40.0f }, { 0.0f, 0.0f }, { 36.0f, 40.0f }, { 35.0f, 41.0f } };
    static const uint8_t k_on[7] = { 0, 0, 0, 1, 0, 1, 1 };
    if (f == 564 && o->unk_278 != 564) {
        o->unk_278 = 564;
        gs_play_at(125, yboss_pos(&o->b));
    }
    if (o->dive && o->diff != 1 && o->diff != 2) return;
    if (f < 585 || o->cue != f - 585) return;
    o->unk_278 = 0;
    falls(o, k_at, k_on, o->diff == 2 ? 7 : o->diff >= 1 ? 6 : 0, 1);
}

/* 0x49d58b .. 0x49dfea: an arm's blow: rocks run from it in three ways, on Normal and up one back */
static void arm(yboss4 *o, int32_t f, int32_t at_f, const char *name)
{
    static const float k_way[4] = { 0.0f, 0.5f, -0.5f, 0x1.921fb6p+1f };
    if (f == at_f) {
        if (o->cue) return;
        const float *m = node(o, name), at[3] = { m[12], m[13], m[14] };
        memcpy(o->strike_at, at, 12);
        gs_play_at(157, at);
        o->ray = xf32((long double)random_range(-8.0f, 8.0f) * 0x1.1df46ap-6f + o->b.yaw);
        const float rot[3] = { 0.0f, xf32((long double)o->ray + PI_D), 0.0f };
        fx_spawn(225, at, rot, s_i, 0, 1, &o->b.stats, 0.0f, 3.0f, 2, 0, -1);
        o->cue++;
        gs_play_at(167, at);
        return;
    }
    if (f < at_f + 1 || o->cue != f - at_f) return;
    for (int i = 0; i < (o->diff >= 1 ? 4 : 3); i++) {
        D3DXVECTOR3 v = { 0.0f, 0.0f, xf32((long double)(uint32_t)(o->cue - 1) * 1.9) };
        D3DXMATRIX m;
        D3DXMatrixRotationY(&m, xf32((long double)k_way[i] - o->ray));
        D3DXVec3TransformCoord(&v, &v, &m);
        const uint32_t rz = random_u15(), rx = random_u15();
        const float z = xf32(((long double)o->strike_at[2] - v.z) + (long double)((int32_t)rz % 5) / 10.0f);
        const float x = xf32(((long double)o->strike_at[0] + v.x) + (long double)((int32_t)rx % 5) / 10.0f);
        yboss4_grow(o, x, 10.0f, z, 1.0f, 0, i == 3);
    }
    o->cue++;
}
/* 0x49cf71 .. 0x49d58b: a hand comes down: two circles of rocks */
static void hand(yboss4 *o, int32_t f, int32_t at_f, float dur, float r2)
{
    if (f == at_f) {
        if (o->cue) return;
        const float *m = node(o, "f_0120"), at[3] = { m[12], m[13], m[14] };
        memcpy(o->strike_at, at, 12);
        fx(o, 224, at, s_i, dur);
        gs_play_at(167, at);
        gs_play_at(134, at);
        o->cue++;
    } else if (f == at_f + 8 && o->cue == 1) {
        circle(o, 7.0f, 1.0f);
        circle(o, r2, 0.5f);
        o->cue++;
    }
}
/* 0x49bc88 .. 0x49bf17, 0x49cb3e .. 0x49cf71: it spits: a ring of rocks (motion 8's sound comes from f_0037) */
static void spit(yboss4 *o, int32_t f, int32_t at_f, const char *snd, double x, double z)
{
    if (f == at_f) {
        if (o->cue) return;
        const float *m = node(o, "f_0017");
        fx_on(o, 226, m, 1.0f);
        play_at(154, m);
        o->cue++;
    } else if (f == at_f + 20 && o->cue == 1) {
        play_at(167, node(o, snd));
        ring(o, x, z);
    }
}
/* 0x49bb14, 0x49dfea, 0x49e16f, 0x49e2bf */
static void once(yboss4 *o, int32_t f)
{
    const float *m;
    switch (o->b.state) {
    case 2:
        if (!(f == 34 && o->cue == 0) && !(f == 49 && o->cue == 1)) return;
        m = node(o, f == 34 ? "f_0133" : "f_0148");
        fx(o, 229, m + 12, s_i, 3.0f);
        break;
    case 11:
        if (f != 388 || o->cue) return;
        m = node(o, "f_0037");
        identity(&F(float, o, 0xb90));
        fx_on(o, 72, m, 0.2f);
        play_at(158, m);
        break;
    case 13:
    case 20:
        if (f != (o->b.state == 13 ? 503 : 736) || o->cue) return;
        gs_play(134, 1024);
        break;
    case 17:
        if (f != 610 || o->cue) return;
        gs_play_at(166, yboss_pos(&o->b));
        m = node(o, "f_0017");
        identity(&F(float, o, 0xb90));
        o->ring_at[0] = m[12];
        o->ring_at[1] = 11.0f;
        o->ring_at[2] = m[14];
        fx_on(o, 71, o->ring_m, 1.0f);
        shake(30);
        break;
    default: return;
    }
    o->cue++;
}
/* 0x49a788 .. 0x49e2f0 */
static void at_frame(yboss4 *o)
{
    const int32_t f = crt_ftol(yfloor(o->b.ctl.t));
    switch (o->b.state) {
    case 4: arm(o, f, 93, "f_0148"); break;
    case 5: arm(o, f, 124, "f_0133"); break;
    case 6: hand(o, f, 160, 3.0f, 0x1.933334p+2f); break;
    case 7: hand(o, f, 206, 1.0f, 6.0f); break;
    case 8: spit(o, f, 228, "f_0037", 28.7, 25.7); break;
    case 9: spit(o, f, 279, "f_0017", 34.7, 22.7); break;
    case 10: spit(o, f, 330, "f_0017", 41.8, 25.9); break;
    case 12: at_12(o, f); break;
    case 16: at_16(o, f); break;
    case 23:
        if (o->diff == 2 && f >= 787 && f < 794 && o->cue == f - 787) falls(o, 0, 0, 0, 1);
        break;
    default: once(o, f);
    }
}

/* 0x49e2f0 .. 0x49e53f: dying: by volume an effect, two sounds */
static void ends(yboss4 *o)
{
    int32_t k = 0;
    for (gcoll *c = &o->b.coll; c; c = c->next, k++) {
        if (o->drip && !(o->clock % 5) && rnd(32) == 0 && !o->puffed[k] && o->dead_n > 1 && o->dead_n < 110) {
            const uint32_t rz = random_u15(), ry = random_u15(), rx = random_u15();
            const float size[3] = { xf32((long double)(int32_t)(rx % 50) * 0.01f + 0.5f), xf32((long double)(int32_t)(ry % 50) * 0.01f + 0.5f),
                                    xf32((long double)(int32_t)(rz % 50) * 0.01f + 0.5f) };
            fx_spawn(66, c->at, s_o, size, 0, 0, &o->b.stats, 0.0f, 1.0f, -1, 0, -1);
            o->puffed[k] = 1;
        }
        if (o->dead_n == 6) {
            o->dead_n = 7;
            gs_play(292, 1024);
        }
        if (o->dead_n == 9) {
            o->dead_n = 10;
            gs_play(113, 1024);
        }
    }
}

/* 0x49e651 .. 0x49e7f3: its shadow, fainter the higher it is */
static void shadow(yboss4 *o)
{
    yboss *b = &o->b;
    const float *p = yboss_pos(b), at[3] = { p[0], 10.0f, p[2] };
    int32_t list = 3, k = 192;
    float size = 2.1f;
    if (yboss_reflect(b, (gxx_mirror *)(void *)o->mirror, b->mdl[1], 40.0f)) {
        list = 4;
        size = 18.0f;
        k = b->q.on ? 96 : 64;
    }
    const float *m = node(o, "f_0004");
    long double h = (10.0f - ((long double)m[13] - 10.0f)) / 10.0f;
    if (0.0f < h) {
        if (1.0f < h) h = 1.0f;
    } else h = 0.0f;
    const uint32_t c = (uint32_t)(uint8_t)(int32_t)((long double)o->shown * b->alpha * o->shade * h * (long double)k) << 24;
    shadow_put(list, c, at, size, 10.0f, 2, G.up, 0);
}

/* YSF_00499300 (ECX): GoBoss4's update */
void yboss4_update(yboss4 *o)
{
    yboss *b = &o->b;
    if (!*G.paused) {
        if ((b->alpha > 0.7f || o->dead_n) && (!b->q.on || o->shown > 0.9f || b->state)) anim_step(&b->ctl, STEP);
        if (o->ahead) {
            const float *p = PL->pos, *q = yboss_pos(b);
            float d[3];
            for (int k = 0; k < 3; k++) d[k] = xf32((long double)p[k] - q[k]);
            vec3_normalize(d, d);
            for (int k = 0; k < 3; k++) d[k] = xf32((long double)d[k] * 20.0f);
            for (int k = 0; k < 3; k++) o->ahead[k] = xf32((long double)PL->pos[k] + d[k]);
            o->ahead[1] = 20.0f;
        }
        if (o->asleep && b->q.on == 101) wakes(o);
        if (b->q.on == 100) {
            shake(120);
            gs_play_at(161, yboss_pos(b));
            o->rises = 1;
            b->q.on = 1;
        } else if (!b->q.on) yboss4_think(o);
        else yboss_script(b);
        if (o->fresh && !b->q.on) {
            o->rises = 0;
            o->shown = 1.0f;
            o->fresh = 0;
        }
        yboss_ease(b);
        if (!(o->shade_to == o->shade)) {
            if (1.0f <= o->shade_rate) o->shade = o->shade_to;
            else approach(&o->shade, o->shade_to, xf32((long double)STEP * o->shade_rate));
        }
        yboss_glow(b);
        rises(o);
        climb(o);
        const int32_t f = crt_ftol(yfloor(b->ctl.t));
        clocks(o);
        head(o, f);
        if (o->was_idle == 1) o->was_idle = 0;
        yboss4_rocks_step(o);
        anim_ctl_pose(&b->ctl, &b->xform, &b->local);
        if (*G.whole) {
            obj_dec_counts(o);
            yboss_points(b);
            parts(o);
            if (1.0f <= b->stats.hp) at_frame(o);
        }
        *G.faded = b->q.on == 1;
        if (1.0f > b->stats.hp) ends(o);
    }
    if (!*G.drawn || !yboss_seen(b)) return;
    yboss_queue(b, G.cb_draw4);
    shadow(o);
}
