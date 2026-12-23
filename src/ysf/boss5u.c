/* ysf/boss5u.c — GoBoss5's update (YSF_004a0290), see ysf/boss.h: the camera, the script's or its own motion, the shield, what a motion does at a frame, what an
 * act does by its clock, the shots beside. One function in retail; here a function per motion / act, its range of addresses above it.
 * Retail computes most damages as k × 0 + d, k × 25 the others; k is 1 with the last sword, 10 without. */
#include "ysf/boss.h"
#include <d3dx9math.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gai.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "ghit.h"
#include "gmath.h"
#include "gmodel.h"
#include "gscr_obj.h"
#include "gres.h"
#include "gscr_scene.h"
#include "gscr_xx.h"
#include "gshadow.h"
#include "gsound.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "ranim.h"
#include "rdevice.h"
#include "rflush.h"
#include "rgoxx.h"
#include "rscene.h"
#include "rstate.h"
#include "rxform.h"
#include "sysapi.h"
#include "rhud.h"
#include "rinput.h"
#include "rview.h"
#include "ysf/actai.h"
#include "ysf/audio.h"
#include "ysf/cursor.h"
#include "ysf/damage.h"
#include "ysf/effect.h"
#include "ysf/gdraw.h"
#include "ysf/gplayer.h"
#include "ysf/gstats.h"
#include "ysf/mesh.h"
#include "ysf/plstate.h"
#include "ysf/sound.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define F(T, p, off) (*(T *)(void *)((uint8_t *)(p) + (off)))
#define G g_yboss
#define PL (*G.player)
#define DIFF (g_ps->difficulty)
#define STEP (*G.step)
#define HEAD(o) ((yboss *)(void *)(o))
#define M_HPI x87_rt(-0x1.921fb6p+0)
#define PI_F 0x1.921fb6p+1f
#define DEG 0x1.1df46ap-6f
static const float s_o[3] = { 0.0f, 0.0f, 0.0f }, s_i[3] = { 1.0f, 1.0f, 1.0f }, s_pi[3] = { 0.0f, PI_F, 0.0f };

/* ---- pieces retail has inlined ---- */
static float *pos(yboss5 *o) { return &o->h.xform._41; }
static int32_t rnd(int32_t n) { return (int32_t)random_u15() % n; }
static float k25(void) { return g_ps->sword == 5 ? 25.0f : 250.0f; }

static void *fx(yboss5 *o, int32_t id, const float *at, const float *rot, const float *scale, float dmg, float knock)
{
    return fx_spawn(id, at, rot, scale, 0, 1, &o->h.stats, dmg, knock, 2, 0, -1);
}
static void *fx1(yboss5 *o, int32_t id, float x, float y, float z, float scale, float dmg, float knock)
{
    const float at[3] = { x, y, z }, s[3] = { scale, scale, scale };
    return fx(o, id, at, s_o, s, dmg, knock);
}
static void fx_end(void *x) { if (x) F(uint8_t, x, 0x194) = 1; }
static uint8_t fx_is(const void *x, int32_t id) { return x && F(const int16_t, x, 0x198) == id; }

/* the player's place from the boss's; flat: without the height */
static void way(yboss5 *o, float *v, uint8_t flat)
{
    const float *p = pos(o), *to = PL->pos;
    v[0] = xf32((long double)to[0] - p[0]);
    v[1] = flat ? 0.0f : xf32((long double)to[1] - p[1]);
    v[2] = xf32((long double)to[2] - p[2]);
}
static float dist_to(const float *a, const float *b)
{
    const float v[3] = { xf32((long double)a[0] - b[0]), xf32((long double)a[1] - b[1]), xf32((long double)a[2] - b[2]) };
    return vec3_length(v);
}
static void push(const float *d, float k)                                /* the player's way, by k × d */
{
    for (int i = 0; i < 3; i++) PL->move_v[i] = xf32(xf32((long double)d[i] * k) + (long double)PL->move_v[i]);
}
static void kick(yboss5 *o, const float *d, float k)
{
    for (int i = 0; i < 3; i++) o->kick[i] = xf32((long double)d[i] * k);
}
static void pull(yboss5 *o)                                              /* it draws the player in */
{
    float d[3];
    way(o, d, 0);
    vec3_normalize(d, d);
    const float k = xf32((long double)DIFF * x87_rt(0.002f) + 0.024f);
    for (int i = 0; i < 3; i++) PL->move_v[i] = xf32((long double)PL->move_v[i] - xf32((long double)d[i] * k));
}

static void blur(float a)
{
    G.blur[0] = a;
    G.blur[1] = -0.01f;
}
static void flash_to(float target, float speed)
{
    yflash_colors(0xffffffu, 0);
    G.fade->target = target;
    G.fade->speed = speed;
}
static void play(yboss5 *o, int32_t state, int32_t blend)
{
    if (blend) anim_snap_blend(o->h.mdl[0]);
    o->state = state;
    anim_set(&o->h.ctl, state, blend, 0, 0xffffffffu);
}
static void fade_to(yboss5 *o, float rate, float to)
{
    o->q.alpha_rate = rate;
    o->q.alpha = to;
}
static const float *node(yboss5 *o, const char *name) { return (const float *)model_node_world(o->h.mdl[0], name); }

/* a hit on the player from its own place, its STR and its volume lent for it */
static void hit(yboss5 *o, float str, float r, uint8_t kind)
{
    float at[3], *h = &F(float, o, 0x11c);
    memcpy(at, h, 12);
    const float str0 = o->h.stats.str, r0 = F(float, o, 0x144);
    const uint8_t kind0 = F(uint8_t, o, 0x148);
    memcpy(h, pos(o), 12);
    o->h.stats.str = str;
    F(float, o, 0x144) = r;
    F(uint8_t, o, 0x148) = kind;
    hit_player((ghit_src *)(void *)o, PL, 1);
    o->h.stats.str = str0;
    F(float, o, 0x144) = r0;
    memcpy(h, at, 12);
    F(uint8_t, o, 0x148) = kind0;
}

/* 0x4a02d0 .. 0x4a0705: what the camera is to see */
static void camera(yboss5 *o)
{
    const float *p = pos(o), *to = PL->pos;
    const float v[3] = { xf32((long double)to[0] - p[0]), 0.0f, xf32((long double)to[2] - p[2]) };
    const float d = vec3_length(v);
    float at[3], eye[3];
    if (o->act == 19) {
        const rnode *n = model_node(o->h.mdl[0], "f_0006");
        const float *w = (const float *)(const void *)((const uint8_t *)n + (n ? 0x40 : 0));
        at[0] = 0.0f;
        at[1] = 2.0f;
        at[2] = 0.0f;
        o->cam_to[0] = w[12];
        o->cam_to[1] = xf32((long double)xf32((long double)w[13] - 1.0f) + 2.0f);
        o->cam_to[2] = w[14];
        for (int k = 0; k < 3; k++) {
            const float a = xf32((long double)o->cam_to[k] * 5.0f), b = xf32((long double)o->cam_eye[k] * 95.0f);
            eye[k] = xf32((long double)xf32((long double)b + a) * 0.01f);
        }
    } else {
        at[0] = to[0];
        at[1] = xf32(-(long double)d / 30.0f);
        at[2] = to[2];
        const float h = xf32((40.0f - (long double)d) / 10.0f);
        if (o->state == 12 && (long double)o->cam_n < 92.0f) o->cam_n++;
        else if (o->cam_n) o->cam_n--;
        o->cam_to[0] = p[0];
        o->cam_to[1] = h;
        o->cam_to[2] = p[2];
        const float n = xf32((long double)o->cam_n), m = xf32(100.0f - (long double)n);
        for (int k = 0; k < 3; k++) {
            const float a = xf32((long double)o->cam_to[k] * m), b = xf32((long double)o->cam_eye[k] * n);
            eye[k] = xf32((long double)xf32((long double)b + a) * 0.01f);
        }
    }
    memcpy(o->cam_eye, eye, 12);
    memcpy(o->cam_at, at, 12);
    if (o->act == 19) {
        o->cam_dist = 20.0f;
        o->cam_pitch = 0x1.657184p-4f;
        o->cam_fov = 0x1.38c354p-1f;
    } else if (o->half != 2) {
        o->cam_dist = xf32((long double)d * 0.1f + 27.0f);
        o->cam_pitch = xf32(((long double)d * 0.6f + 14.0f) * DEG);
        o->cam_fov = 0x1.38c354p-1f;
    } else {
        o->cam_dist = 25.0f;
        o->cam_pitch = xf32(((long double)d * 0.4f + 15.0f) * DEG);
        o->cam_fov = xf32(((long double)d * 0.3f + 35.0f) * DEG);
    }
    rv_build();
}

/* 0x4a07ce .. 0x4a09cc: as yboss_ease, its way × pace, and never past the point */
static void to_script(yboss5 *o)
{
    float *p = pos(o);
    if (!(o->q.alpha == o->h.alpha)) {
        if (1.0f <= o->q.alpha_rate) o->h.alpha = o->q.alpha;
        else approach(&o->h.alpha, o->q.alpha, xf32((long double)STEP * o->q.alpha_rate));
    }
    if (!(0.0f == o->q.r)) {
        float d[3], v[3];
        for (int k = 0; k < 3; k++) d[k] = xf32((long double)o->q.to[k] - p[k]);
        for (int k = 0; k < 3; k++) v[k] = xf32((long double)xf32((long double)o->q.vel[k] * STEP) * o->pace);
        const float left = xf32(((long double)d[1] * d[1] + (long double)d[0] * d[0]) + (long double)d[2] * d[2]);
        if (left <= (long double)o->q.r * o->q.r) o->q.r = 0.0f;
        const float go = xf32(((long double)v[1] * v[1] + (long double)v[0] * v[0]) + (long double)v[2] * v[2]);
        if (go < left) for (int k = 0; k < 3; k++) p[k] = xf32((long double)v[k] + p[k]);
        else memcpy(p, o->q.to, 12);
    }
    if (!(o->q.yaw == o->h.yaw)) {
        o->h.yaw = ang_turn(xf32((long double)STEP * o->q.f_3c), o->h.yaw, o->q.yaw);
        D3DXMatrixRotationY((D3DXMATRIX *)&o->h.local, o->h.yaw);
    }
}

/* 0x4a0a31 .. 0x4a0c2e: its weak spot on the volumes 70 .., the damage it took */
static void part(yboss5 *o)
{
    gxx *x = o->parts[0];
    const int32_t s = o->state;
    const uint8_t open = 1.0f == o->h.alpha && s != 7 && s != 12 && s != 14 && s != 21 && s != 22 && !o->shield;
    F(float, x, 0xe8) = open ? o->h.stats.def : 999.0f;
    F(uint32_t, x, 0x174) = !open;
    const gcoll *v = &o->vols[69];
    memcpy(x->pos, v->at, 12);
    memcpy(x->coll.at, v->at, 12);
    x->coll.r = v->r;
    memcpy(&F(float, x, 0x11c), v->at, 12);
    F(float, x, 0x118) = v->r;
    float sum = 0.0f;
    if (!(0.0f == x->u.attack.dealt)) {
        sum = x->u.attack.dealt;
        x->u.attack.dealt = 0.0f;
    }
    int k = 68;                                                          /* .rdata 0x55ca70: 69, 70, .. the volumes, 0 the first */
    for (gcoll *c = x->coll.next; c; c = c->next, k++) {
        memcpy(c->at, o->vols[k].at, 12);
        c->r = o->vols[k].r;
    }
    if (!(sum > 0.0f)) return;
    o->h.stats.hp = xf32((long double)o->h.stats.hp - sum);
    if (o->h.stats.hp < 1.0f) o->h.stats.hp = 0.0f;
    if (o->clock > 50) {
        o->rage += 110;
        o->clock = 0;
    }
}

/* 0x4a0c56 .. 0x4a0e9a: the fight's start, its second half */
static void halves(yboss5 *o)
{
    if (!o->half) {
        o->half = 1;
        o->cue = 0;
        o->again = 0;
        o->t = 0;
        o->act = 6;
        o->next_act = 6;
        o->next_state = 9;
        o->hold = 0;
        play(o, 7, 1);
    }
    if (!((long double)o->h.stats.max_hp * 0.5f > o->h.stats.hp) || o->half != 1) return;
    o->rain = 0;
    if (fx_is(o->fx_hand, 231)) fx_end(o->fx_hand);
    o->cue = 0;
    o->again = 0;
    o->t = 0;
    o->act = 6;
    o->next_act = 11;
    o->next_state = 12;
    play(o, 7, 1);
    o->hold = 0;
    if (o->mesh[0]) F(float, o->mesh[0], 0x54) = -1000.0f;
    if (o->mesh[3]) F(float, o->mesh[3], 0x54) = -1000.0f;
    fx_end(o->fx_void);
    o->shield = 0;
    o->half = 2;
    o->rage = 0;
}

/* 0x4a0f8d .. 0x4a13b5: hit often: a glow that grows, then it breaks off */
static void rage(yboss5 *o)
{
    if (!o->rage || o->unk_298) return;
    const uint32_t r = o->rage;
    const uint8_t *n = (const uint8_t *)model_node(o->h.mdl[0], "f_0006");
    const float *w = n ? (const float *)(const void *)(n + 0x40) : 0;
    if ((o->half == 1 && r > 400) || (o->half == 2 && r > 500)) {
        fx1(o, 75, w[12], xf32((long double)w[13] - 1.0f), w[14], 2.5f, 0.0f, 1.0f);
        if (fx_is(o->fx_hand, 231)) fx_end(o->fx_hand);
        o->cue = 0;
        o->t = 0;
        if (o->half == 2) {
            o->act = 17;
            o->next_act = 17;
            o->again = 6;
            o->next_state = 20;
            play(o, 20, 1);
        } else {
            o->again = 0;
            o->act = 6;
            o->next_act = 6;
            o->next_state = 9;
            play(o, 7, 1);
        }
        o->hold = 0;
        o->rage = 0;
        return;
    }
    if (o->n % 40 == 0) o->fx_rage = fx1(o, 79, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f);
    if (fx_is(o->fx_rage, 79)) {
        float s = xf32((long double)o->rage / 200.0f);
        if (s < 0.35f) s = 0.35f;
        const float k[3] = { s, s, s };
        yfx_attach(o->fx_rage, w, s_o, s_pi, k, 1);
    }
    if (o->half == 1 && o->n % 6 == 0 && o->rage) o->rage--;
}

/* the blow toward the player from 2 over its place */
static void blow(yboss5 *o)
{
    const float *p = pos(o), *to = PL->pos;
    const float at[3] = { xf32((long double)p[0] + 0.0f), xf32((long double)p[1] + 2.0f), xf32((long double)p[2] + 0.0f) };
    const float dx = xf32((long double)to[0] - at[0]), dy = xf32((long double)to[1] - at[1]), dz = xf32((long double)to[2] - at[2]);
    const float v[3] = { dx, 0.0f, dz };
    const float d = vec3_length(v);
    const float rot[3] = { xf32(0x1.921fb6p+0 - (long double)xf32(crt_atan2(d, dy))), xf32(M_HPI - xf32(crt_atan2(dz, dx))), 0.0f };
    fx(o, 277, at, rot, s_i, 0.0f, 1.0f);
}

/* 0x4a13cd .. 0x4a1c8b: the shield: struck (its alpha 0 then) it breaks under the last sword, else throws the player back; close to it he is pushed off */
static void shield(yboss5 *o)
{
    uint8_t *a = o->mesh[0], *b = o->mesh[3];
    float d[3];
    if (a && 0.0f == F(float, a, 0xd8) && !(F(float, a, 0x54) == -1000.0f) && o->shield == 1) {
        if (g_ps->sword == 5 && o->state != 7) {
            F(float, a, 0x54) = -1000.0f;
            if (b) F(float, b, 0x54) = -1000.0f;
            fx_end(o->fx_ring);
            o->shield = 0;
            fx1(o, 278, pos(o)[0], pos(o)[1], pos(o)[2], 1.0f, 0.0f, 1.0f);
            blow(o);
            gs_play(185, 1024);
            blur(1.0f);
            way(o, d, 1);
            vec3_normalize(d, d);
            kick(o, d, 0.5f);
            if (!o->arena) push(d, 0.5f);
        }
        if (o->mesh[0]) F(float, o->mesh[0], 0xd8) = 1.0f;
        if (b) F(float, b, 0xd8) = 1.0f;
        if (o->arena) F(float, b, 0xd8) = 0.0f;
    }
    if (b && 0.0f == F(float, b, 0xd8) && !(F(float, b, 0x54) == -1000.0f) && o->shield == 1) {
        if (!o->ring_wait) {
            o->ring_wait = 20;
            blow(o);
        }
        if (o->mesh[0]) F(float, o->mesh[0], 0xd8) = 1.0f;
        F(float, b, 0xd8) = 1.0f;
    }
    if (o->ring_wait) o->ring_wait--;
    way(o, d, 1);
    const float d2 = xf32(((long double)d[0] * d[0] + (long double)d[1] * d[1]) + (long double)d[2] * d[2]);
    if (d2 < 7.0f) {
        vec3_normalize(d, d);
        for (int k = 0; k < 3; k++) PL->pos[k] = xf32((long double)d[k] * 0.25f + PL->pos[k]);
        push(d, 0.2f);
        return;
    }
    if (o->shield != 1) return;
    if (vec3_length(d) < 6.0f) {
        vec3_normalize(d, d);
        push(d, 0.2f);
    } else {
        vec3_normalize(d, d);
        if (vec3_length(PL->pos) < 20.0f && !o->arena) kick(o, d, xf32((long double)DIFF * x87_rt(0.01f) + 0.07f));
    }
    if (o->n % 250 == 0) o->fx_ring = fx1(o, 276, pos(o)[0], o->arena ? 2.1f : 0.1f, pos(o)[2], 1.0f, 0.0f, 1.0f);
}

/* 0x4a1c8b .. 0x4a1d3a: the kick runs out */
static void kicked(yboss5 *o)
{
    if (o->arena || !(1.0f <= g_ps->stats.hp)) return;
    const float k = vec3_length(PL->pos) < 20.0f ? 0.9f : 0.1f;
    for (int i = 0; i < 3; i++) o->kick[i] = xf32((long double)o->kick[i] * k);
    if (!(vec3_length(o->kick) > 0.004f)) return;
    for (int i = 0; i < 3; i++) PL->pos[i] = xf32((long double)o->kick[i] + PL->pos[i]);
}

/* ---- what a motion does at its frame f ---- */
/* 0x4a1d9d: it calls the shield, in the second half the ring that grows */
static void mot_shield(yboss5 *o, int32_t f)
{
    float d[3];
    o->rage = 0;
    if (f == 113) {
        if (!o->cue) {
            o->cue = 1;
            blur(0.5f);
        }
        return;
    }
    if (f < 115) return;
    if (f == 115 && o->cue == 1) {
        const float y = o->arena ? 2.2f : 0.2f;
        o->cue = 2;
        o->fx_ring = fx1(o, 276, 0.0f, y, 0.0f, 1.0f, 0.0f, 1.0f);
        if (o->half == 2) o->fx_ring2 = fx1(o, 282, 0.0f, y, 0.0f, 1.0f, 0.0f, 1.0f);
        else {
            if (o->mesh[0]) F(float, o->mesh[0], 0x54) = 0.0f;
            if (o->mesh[3]) F(float, o->mesh[3], 0x54) = 0.0f;
            if (o->mesh[0]) F(float, o->mesh[0], 0xd8) = 1.0f;
            if (o->mesh[3]) F(float, o->mesh[3], 0xd8) = 1.0f;
            o->shield = 1;
        }
        gs_play(186, 1024);
        fx(o, 234, pos(o), s_o, s_i, 0.0f, 3.0f);
        o->n = 1;
        way(o, d, 1);
        vec3_normalize(d, d);
        kick(o, d, 0.9f);
    }
    if (o->half == 2 && o->ring < 7.0f) {
        o->ring = xf32((long double)o->ring + 0.09f);
        const float at[3] = { pos(o)[0], -15.0f, pos(o)[2] }, s[3] = { o->ring, o->ring, o->ring };
        if (o->fx_ring) fx_place(o->fx_ring, at, s_o, s);
        if (o->fx_ring2) fx_place(o->fx_ring2, at, s_o, s);
    }
    if (f <= 130) {
        if (!(vec3_length(PL->pos) < 20.0f)) return;
        way(o, d, 0);
        vec3_normalize(d, d);
        if (!o->arena) push(d, 0.05f);
    } else if (o->half == 2 && o->ring >= 7.0f) {
        fx_end(o->fx_ring);
        o->cue = 0;
        o->again = 0;
        o->t = 0;
        o->act = 6;
        play(o, 9, 1);
        o->hold = 0;
    }
}

/* the dash's trail on the node f_0008 */
static void trail(yboss5 *o)
{
    const float *w = node(o, "f_0008");
    void *x = fx(o, 238, s_o, s_o, s_i, 5.0f, 1.0f);
    if (x) yfx_attach(x, w, s_o, s_pi, s_i, 1);
}

/* 0x4a22ef */
static void mot_hand(yboss5 *o, int32_t f)
{
    if (f != 185 || o->cue) return;
    const float *w = node(o, "f_0000");
    gs_play(190, 1024);
    o->fx_hand = fx(o, 231, s_o, s_o, s_i, 5.0f, 1.0f);
    if (o->fx_hand) {
        const float at[3] = { 0.0f, rnd(3) == 0 ? 1.2f : -1.0f, 0.0f };
        yfx_attach(o->fx_hand, w, at, s_o, s_i, 1);
    }
    yboss5_face(o, 1.0f);
    o->cue++;
}

/* 0x4a2443: both hands */
static void mot_hands(yboss5 *o, int32_t f)
{
    if (f < 243) yboss5_face(o, 10.0f);
    if (f == 243) {
        if (o->cue) return;
        const float *w = node(o, "f_0028");
        fx1(o, 233, w[12], xf32((long double)w[13] + 1.0f), w[14], 1.0f, 0.0f, 1.0f);
        w = node(o, "f_0067");
        fx1(o, 233, w[12], xf32((long double)w[13] + 1.0f), w[14], 1.0f, 0.0f, 1.0f);
        o->cue++;
    } else if (f == 259 && o->cue == 1) {
        gs_play(172, 1024);
        o->cue++;
    }
}

/* 0x4a25e7: the dash's start */
static void mot_dash(yboss5 *o, int32_t f)
{
    if (f == 283) {
        if (o->cue) return;
        gs_play(177, 1024);
        o->cue++;
    } else if (f == 310 && o->cue == 1) {
        o->cue = 2;
        way(o, o->q.vel, 0);
        vec3_normalize(o->q.vel, o->q.vel);
        for (int k = 0; k < 3; k++) o->q.to[k] = xf32((long double)PL->pos[k] + xf32((long double)o->q.vel[k] * 10.0f));
        o->q.r = 0.1f;
        o->pace = 0.0f;
        const float *w = node(o, "f_0008");
        gs_play(171, 1024);
        void *x = fx(o, 238, s_o, s_o, s_i, 5.0f, 1.0f);
        if (x) yfx_attach(x, w, s_o, s_pi, s_i, 1);
        o->hold = 1;
    }
}

/* 0x4a2804 */
static void mot_breath(yboss5 *o, int32_t f)
{
    if (f < 400) yboss5_face(o, 6.0f);
    if (f != 336 || o->cue) return;
    const float *w = node(o, "f_0000");
    void *x = fx(o, 237, s_o, s_o, s_i, 0.0f, 1.0f);
    if (x) yfx_attach(x, w, s_o, s_o, s_i, 1);
    o->cue++;
}

/* 0x4a2910 .. 0x4a3540, motions 15 .. 19: the five cuts out of the dark */
static void mot_cut(yboss5 *o, int32_t f)
{
    static const float k_roll[5] = { -0x1.921fb6p-1f, 0.0f, 0x1.921fb6p+0f, 0x1.2d97c8p+1f, 0x1.921fb6p-1f };
    const int32_t i = o->state - 15, f0 = 434 + 31 * i;
    if (f == f0) {
        if (o->cue) return;
        fade_to(o, 0.1f, 0.9f);
        o->cue = 1;
        o->h.alpha = i ? 0.0f : 1.0f;
        anim_seek(&o->h.ctl, (float)(f0 + 10));
    } else if (f == f0 + 15) {
        if (o->cue != 1) return;
        o->cue = 2;
        gs_play(178, 1024);
        if (i == 4) gs_play(192, 1024);
        const float at[3] = { 0.0f, 1000.0f, 0.0f }, rot[3] = { 0.0f, 0.0f, k_roll[i] };
        fx(o, 82, at, rot, s_i, k25(), 3.0f);
        if (1.0f <= g_ps->stats.hp) chan_set(&PL->spr, 11);
        hit(o, o->h.stats.str, 20.0f, 1);
        PL->heading = 0x1.921fb6p+0f;
        yboss_shake(20, 0.5f, 0.0f, 0.5f);
        blur(0.5f);
        if (i == 4) flash_to(1.0f, 0.05f);
        else {
            flash_to(0.0f, 0.033333335f);
            G.fade->alpha = 1.0f;
        }
    } else if (f == f0 + 25 && o->cue == 2) {
        if (i == 4) {
            fade_to(o, 0.1f, 1.0f);
            o->cue = 3;
            o->hold = 1;
            o->act = 19;
            o->h.alpha = 1.0f;
            o->next_act = 19;
            o->again = 10;
            o->t = 0;
        } else {
            o->cue = 0;
            fade_to(o, 0.1f, 0.0f);
            o->next_state = 16 + i;
            o->h.alpha = i ? 1.0f : 0.0f;
        }
    }
}

/* 0x4a3540: beaten */
static void mot_fall(yboss5 *o, int32_t f)
{
    if (f == 382 && !o->cue) {
        o->cue = 1;
        blur(0.3f);
    }
    if (o->t % 40 == 5 && f < 417) gs_play(193, 1024);
    if (f == 383) {
        if (o->cue == 1) {
            o->cue = 2;
            fx1(o, 271, pos(o)[0], 0.0f, pos(o)[2], 1.0f, k25(), 3.0f);
        }
    } else if (f == 397) {
        if (o->cue == 2) {
            o->cue = 3;
            fx1(o, 271, pos(o)[0], -1.0f, pos(o)[2], 1.0f, k25(), 3.0f);
        }
    } else if (f == 433 && o->next_state != 21 && o->cue == 3) {
        o->cue = 4;
        o->hold = 1;
    }
    if (o->t != 279 || o->cue != 4) return;
    o->cue = 5;
    gs_play(193, 1024);
    o->again = 0;
    o->t = 0;
    o->hold = 0;
    o->next_act = 6;
    o->next_state = 21;
    o->act = 6;
    play(o, 21, 0);
    anim_step(&o->h.ctl, 1.0f);
}

/* 0x4a37e7: it draws all in */
static void mot_draw_in(yboss5 *o, int32_t f)
{
    if (o->t == 10) gs_play(195, 1024);
    if (f < 660 && o->t % 30 == 0) {
        const float at[3] = { pos(o)[0], 0.1f, pos(o)[2] }, s[3] = { 1.0f, xf32((long double)o->t / 50.0f), 1.0f };
        fx(o, 272, at, s_o, s, k25(), 3.0f);
        yboss_shake(20, 0.2f, 0.0f, 0.2f);
        blur(0.3f);
    }
    if (f == 670 && !o->cue) {
        yse_fade(195, 1000);
        o->cue++;
        o->next_act = 6;
        o->next_state = 22;
    }
    pull(o);
}

static void halve(yboss5 *o, uint8_t *m, const D3DXMATRIX *turn)
{
    ranim_ctl *c = &F(ranim_ctl, m, 0x2e0);
    anim_ctl_pose(c, &F(const D3DMATRIX, m, 0x20), (const D3DMATRIX *)turn);
    memcpy(m + 0x50, pos(o), 12);
    anim_set(c, 1, 0, 0, 30);
    F(float, m, 0x384) = 1.0f;
    F(float, m, 0x388) = 0.0f;
    F(float, m, 0x38c) = 0.011111111f;
}

/* 0x4a39fd: it bursts; the fight is won unless the blast takes the player */
static void mot_burst(yboss5 *o)
{
    o->next_state = 22;
    if (o->t == 20) {
        fx1(o, 273, pos(o)[0], 0.0f, pos(o)[2], 1.0f, k25(), 3.0f);
        blur(0.5f);
    }
    if (o->t == 57) gs_play(194, 1024);
    if (o->t == 70) {
        D3DXMATRIX turn;
        D3DXMatrixRotationY(&turn, xf32((long double)o->h.yaw - 0x1.921fb6p+0));
        halve(o, o->mesh[1], &turn);
        halve(o, o->mesh[2], &turn);
        o->q.alpha = 0.0f;
        o->h.alpha = 0.0f;
        yboss_shake(20, 0.9f, 0.0f, 0.9f);
        blur(0.5f);
    }
    if (o->t <= 20) return;
    if (o->t == 50) flash_to(1.0f, 0.01f);
    if (o->t > 50 && o->t < 120) {
        const float d = dist_to(PL->pos, pos(o));
        if ((long double)(o->t - 50) * 0.3f > d) {
            hit(o, xf32(40.0f + (long double)o->h.stats.str), 20.0f, 2);
            if (1.0f > g_ps->stats.hp) flash_to(0.0f, 0.01f);
        }
    }
    if (1.0f <= g_ps->stats.hp && o->t == 120) {
        yboss_award(&o->h.stats);
        G.bar->on = 0;
    }
    if (!(1.0f <= g_ps->stats.hp) || o->t != 150) return;
    if (g_ps->ta_on) g_ps->unk_1394 = 0;
    else if (!o->ended) {
        o->ended = 1;
        G.won[41] = 1;
        G.won_b[0x60] = 1;
        g_yboss_calls.ach_boss5();
        ypl_boosts_end();
    }
}

static void motion(yboss5 *o, int32_t f)
{
    switch (o->state) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: yboss5_face(o, 2.0f); break;
    case 7: mot_shield(o, f); break;
    case 8: yboss5_face(o, 3.0f); break;
    case 9:                                                              /* 0x4a2298 */
        if (f == 172 && !o->cue) {
            o->unk_298 = 0;
            o->cue = 1;
            fade_to(o, 0.03f, 1.0f);
        }
        yboss5_face(o, 5.0f);
        break;
    case 10: mot_hand(o, f); break;
    case 11: mot_hands(o, f); break;
    case 12: mot_dash(o, f); break;
    case 13: mot_breath(o, f); break;
    case 14: mot_fall(o, f); break;
    case 15: case 16: case 17: case 18: case 19: mot_cut(o, f); break;
    case 21: mot_draw_in(o, f); break;
    case 22: mot_burst(o); break;
    }
}

/* ---- what an act does by its clock t ---- */
static void shot(yboss5 *o, int32_t kind, const float *at, const float *d, float speed, float turn, float size, int32_t c0, int32_t c1, int32_t c2, float a, float b, float c,
                 float life, float to)
{
    xx_projectile((gplayer *)(void *)o, 2, kind, at[0], at[1], at[2], d[0], d[1], d[2], speed, turn, 0.0f, 5.0f, size, c0, c1, c2, a, b, c, life, to);
}
/* a place as a colour's three bytes (y, x, z; + 128), handed on in a float's bits */
static float packed(int32_t n, float x, float y, float z)
{
    const uint32_t a = (uint8_t)(int32_t)(((long double)n + y) + 128.0f), b = (uint8_t)(int32_t)((long double)x + 128.0f), c = (uint8_t)(int32_t)((long double)z + 128.0f);
    const uint32_t v = (a | b << 8) << 8 | c;
    float r;
    memcpy(&r, &v, 4);
    return r;
}
/* its heading, a off it, as a direction */
static float ahead(const yboss5 *o) { return xf32(M_HPI - (long double)o->h.yaw); }
static void set_way(yboss5 *o, const float *v)
{
    memcpy(o->q.vel, v, 12);
    for (int k = 0; k < 3; k++) o->q.to[k] = xf32((long double)pos(o)[k] + o->q.vel[k]);
}

/* 0x4a3eb7: pillars near the player */
static void act_pillars(yboss5 *o)
{
    if (o->t % 30 == 0 && o->t > 150 && o->cue < 9) {
        float at[3];
        memcpy(at, PL->pos, 12);
        gs_play(189, 1024);
        const float h = xf32((long double)rnd(360) * PI_F / 360.0f);
        const float m = (float)rnd(17), a = xf32((long double)h + h);
        at[0] = xf32(input_fcos(a) * m + at[0]);
        at[2] = xf32(input_fsin(a) * m + at[2]);
        fx1(o, 232, at[0], 0.0f, at[2], 1.0f, 5.0f, 3.0f);
        o->cue++;
    }
    if (o->t % 30 == 5 && o->t > 200 && o->cue < 11) {
        gs_play(173, 1024);
        if (o->cue == 9) o->cue = 10;
    }
}

/* 0x4a408b: nine shots in an arc over it */
static void act_arc(yboss5 *o)
{
    if ((o->t & 1) || o->cue >= 9) return;
    float at[3], d[3];
    memcpy(at, pos(o), 12);
    d[0] = xf32(input_fcos(ahead(o)));
    d[1] = 0.0f;
    d[2] = xf32(input_fsin(ahead(o)));
    const float a = xf32((long double)o->cue * 0x1.921fb6p-2f);
    at[0] = xf32(input_fcos(xf32((long double)a - o->h.yaw)) * 10.0f + at[0]);
    at[1] = xf32(input_fsin(a) * 3.0f + 5.0f);
    at[2] = xf32(input_fsin(xf32((long double)a - o->h.yaw)) * 10.0f + at[2]);
    gs_play(180, 1024);
    shot(o, 236, at, d, 0.0001f, 0.004f, 1.0f, 0, 0, 1, 0.017453292f, 0.0f, 3.0f, 80.0f, 0.0f);
    o->cue++;
}

/* 0x4a4263: a fan of four */
static void act_fan(yboss5 *o)
{
    if (o->t < 80) yboss5_face(o, 5.0f);
    if (o->t == 80) gs_play(170, 1024);
    if (o->t <= 80 || (o->t & 3) || o->cue >= 4) return;
    float at[3], d[3];
    memcpy(at, pos(o), 12);
    const float a = xf32((long double)o->cue * 0x1.0c1524p-1f - 0x1.921fb6p+0f - 0x1.0c1524p+0f);
    const float h = xf32((long double)a - o->h.yaw);
    d[0] = xf32(input_fcos(h));
    d[1] = 0.0f;
    d[2] = xf32(input_fsin(h));
    at[0] = xf32(input_fcos(h) * 6.0f + at[0]);
    at[1] = 1.5f;
    at[2] = xf32(input_fsin(h) * 6.0f + at[2]);
    gs_play(188, 1024);
    if (o->arena) at[1] = 3.5f;
    shot(o, 74, at, d, o->arena ? 0.38f : 0.78f, o->arena ? -0.04f : -0.02f, 3.0f, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    o->cue++;
}

/* 0x4a44ca: four shots from its head */
static void act_head(yboss5 *o)
{
    if (o->t == 0) {
        const float *w = node(o, "f_0006");
        const float at[3] = { w[12], xf32((long double)w[13] - 1.0f), w[14] };
        gs_play(191, 1024);
        fx(o, 78, at, s_pi, s_i, 0.0f, 1.0f);
    }
    if (o->t == 40) {
        static const float k[3] = { 1.5f, 1.5f, 1.5f };
        const float *w = node(o, "f_0006");
        const float at[3] = { w[12], xf32((long double)w[13] - 1.0f), w[14] };
        fx(o, 78, at, s_pi, k, 0.0f, 1.0f);
    }
    if (o->t != 100) return;
    const float *w = node(o, "f_0006");
    const float at[3] = { w[12], w[13], w[14] };
    gs_play(174, 1024);
    for (int i = 0; i < 4; i++) {
        const float *p = pos(o), *to = PL->pos;
        float d[3], x, z;
        const float a = xf32((long double)rnd(200) * PI_F / 100.0f + PI_F);
        const float h = xf32((M_HPI - (long double)o->h.yaw) - a);
        d[0] = xf32(input_fcos(h));
        d[1] = xf32(((long double)a - PI_F) * 0.25f);
        d[2] = xf32(input_fsin(h));
        vec3_normalize(d, d);
        const float dx = xf32((long double)to[0] - p[0]), dz = xf32((long double)to[2] - p[2]);
        if (o->half == 2) {
            x = xf32((long double)dx * 0.8f + p[0]);
            z = xf32((long double)dz * 0.8f + p[2]);
        } else {
            x = xf32((long double)to[0] * 0.4f + p[0]);
            z = xf32((long double)to[2] * 0.4f + p[2]);
        }
        const float y = xf32((long double)to[1] * 0.5f + 3.0f);
        shot(o, 275, at, d, 1.3f, 0.0f, 1.0f, 73, 2, 2, 0x1.aceeap-2f, 1.0f, 0.0f, 140.0f, packed(rnd(3), x, y, z));
    }
}

/* 0x4a48df: a hand out of the ground beside the player */
static void act_grab(yboss5 *o)
{
    if (o->t) return;
    const float a = xf32((long double)rnd(200) * PI_F / 100.0f);
    float at[3], rot[3] = { 0.0f, xf32((long double)a + 0x1.921fb6p+0f), 0.0f };
    at[0] = xf32(input_fcos(-a) * 7.0f + PL->pos[0]);
    at[1] = 0.0f;
    at[2] = xf32(input_fsin(-a) * 7.0f + PL->pos[2]);
    if (rnd(2) == 0) {
        at[1] = 3.0f;
        rot[0] = -0.2f;
    }
    gs_play(170, 1024);
    o->fx_hand = fx(o, 231, at, rot, s_i, 5.0f, 3.0f);
}

/* 0x4a4a32: the dash, back and forth */
static void act_dash(yboss5 *o, int32_t f)
{
    if (f < 310) {
        yboss5_face(o, 4.0f);
        return;
    }
    if (o->t > 140 && vec3_length(pos(o)) > 28.0f) {
        yboss5_face(o, 12.0f);
        if (o->pace > 0.1f) {
            o->pace = xf32((long double)o->pace - 0.05f);
            return;
        }
        o->pace = 0.0f;
        if (o->cue > 3) {
            gs_play(177, 1024);
            o->q.r = 0.0f;
            o->pace = 0.0f;
            o->hold = 0;
            o->next_act = 14;
            o->next_state = 0;
            return;
        }
        o->cue++;
        o->t = 80;
        gs_play(171, 1024);
        trail(o);
        return;
    }
    if (0.6f < o->pace) {
        if (o->t % 10 == 0 && vec3_length(pos(o)) < 25.0f) {
            const float x = pos(o)[0], z = pos(o)[2];
            gs_play(192, 1024);
            fx1(o, 77, x, 1.1f, z, 3.0f, 5.0f, 3.0f);
        }
        float d[3];
        way(o, d, 0);
        const float d2 = xf32(((long double)d[1] * d[1] + (long double)d[0] * d[0]) + (long double)d[2] * d[2]);
        if (d2 < 150.0f && !*G.shake_t) {
            yboss_shake(20, 0.5f, 0.0f, 0.5f);
            blur(0.5f);
        }
        if (o->t == 125) trail(o);
    }
    if (0.7f > o->pace) o->pace = xf32((long double)o->pace + 0.02f);
    o->q.r = 0.1f;
    const float c = xf32(input_fcos(ahead(o))), s = xf32(input_fsin(ahead(o)));
    o->q.vel[0] = c;
    o->q.vel[1] = 0.0f;
    o->q.vel[2] = s;
    for (int k = 0; k < 3; k++) o->q.to[k] = xf32((long double)pos(o)[k] + xf32((long double)o->q.vel[k] * 10.0f));
}

/* the way to n this side of the player, flat */
static void short_of(yboss5 *o, float n, float *v)
{
    float d[3], e[3];
    way(o, d, 0);
    vec3_normalize(d, d);
    way(o, e, 0);
    v[0] = xf32((long double)e[0] - xf32((long double)d[0] * n));
    v[1] = 0.0f;
    v[2] = xf32((long double)e[2] - xf32((long double)d[2] * n));
}
static void go(yboss5 *o, float *v, float pace)
{
    vec3_normalize(v, v);
    fade_to(o, 0.04f, 0.0f);
    memcpy(o->q.vel, v, 12);
    o->pace = pace;
    o->q.r = 1.0f;
}
static void goal(yboss5 *o, const float *v)
{
    for (int k = 0; k < 3; k++) o->q.to[k] = xf32((long double)pos(o)[k] + v[k]);
}

/* 0x4a500a: unseen to a place away from the player */
static void act_away(yboss5 *o)
{
    yboss5_face(o, 5.0f);
    if (o->t == 0) {
        float v[3];
        gs_play(177, 1024);
        short_of(o, 30.0f, v);
        goal(o, v);
        if (vec3_length(o->q.to) > 35.0f) {
            const float a = xf32((rnd(2) == 0 ? -0x1.6571855555555p-1 : 0x1.eb7c175555555p+1) - (long double)o->q.yaw);
            v[0] = xf32(input_fcos(a) * 20.0f);
            v[1] = 0.0f;
            v[2] = xf32(input_fsin(a) * 20.0f);
            goal(o, v);
        }
        go(o, v, 0.01f);
    }
    if (o->t == 50) fade_to(o, 0.04f, 1.0f);
    if (dist_to(o->q.to, pos(o)) > 10.0f) o->pace = xf32((long double)o->pace + 0.008f);
    else if (0.008f < o->pace) o->pace = xf32((long double)o->pace - 0.008f);
}

/* 0x4a52df: unseen to the player */
static void act_near(yboss5 *o)
{
    yboss5_face(o, 5.0f);
    if (o->t == 0) {
        float v[3];
        gs_play(177, 1024);
        short_of(o, 3.0f, v);
        goal(o, v);
        go(o, v, 0.02f);
    }
    if (o->t == 50) {
        fade_to(o, 0.04f, 1.0f);
        o->h.alpha = 0.0f;
    }
    if (dist_to(o->q.to, pos(o)) > 5.0f) {
        const float d = dist_to(PL->pos, pos(o));
        if (d > 3.0f) {
            if ((long double)d / 5.0f + 0.2f > o->pace) o->pace = xf32((long double)o->pace + 0.008f);
            return;
        }
    }
    if (0.008f < o->pace) o->pace = xf32((long double)o->pace - (long double)o->pace / 10.0f);
}

/* after the player, n short of him, the pace by what is left */
static void follow(yboss5 *o, float n, float k, float max, uint8_t inside)
{
    float v[3];
    short_of(o, n, v);
    vec3_normalize(v, v);
    o->pace = xf32((long double)dist_to(v, pos(o)) * k);
    if (max < o->pace) o->pace = max;
    if (inside && vec3_length(pos(o)) > 25.0f) o->pace = 0.0f;
    set_way(o, v);
    o->q.r = 1.0f;
}

/* 0x4a5545: the stamp */
static void act_stamp(yboss5 *o)
{
    if (o->t < 104) {
        yboss5_face(o, 20.0f);
        follow(o, 10.0f, 0.03f, 2.0f, 1);
    }
    if (o->t == 90) gs_play(177, 1024);
    if (o->t == 104) {
        yboss5_face(o, 0.0f);
        yboss_shake(12, 0.0f, 1.7f, 0.0f);
        const float *p = pos(o);
        const float x = xf32(input_fcos(ahead(o)) * 9.0f + p[0]), z = xf32(input_fsin(ahead(o)) * 9.0f + p[2]);
        if (1.0f > PL->pos[1]) hit(o, 0.0f, 0.0f, 2);
        gs_play(176, 1024);
        fx1(o, 83, x, 0.5f, z, 1.0f, 10.0f, 3.0f);
    }
    if (o->t == 105) o->hold = 1;
    if (o->t == 125) o->hold = 0;
}

/* 0x4a592b: closer, then a wide fan */
static void act_wide(yboss5 *o)
{
    if (o->t == 80) gs_play(170, 1024);
    if (o->t < 80) {
        yboss5_face(o, 5.0f);
        follow(o, 5.0f, 0.007f, 0.6f, 0);
    }
    if (o->t <= 80 || (o->t & 3) || o->cue >= 4) return;
    float at[3], d[3];
    memcpy(at, pos(o), 12);
    const float a = xf32((long double)o->cue * 0x1.921fb6p-1f - 0x1.921fb6p+0f - 0x1.921fb6p+0f);
    const float h = xf32((long double)a - o->h.yaw);
    d[0] = xf32(input_fcos(h));
    d[1] = 0.0f;
    d[2] = xf32(input_fsin(h));
    at[0] = xf32(input_fcos(h) * 10.0f + at[0]);
    at[1] = 2.0f;
    at[2] = xf32(input_fsin(h) * 10.0f + at[2]);
    gs_play(188, 1024);
    shot(o, 74, at, d, 0.4f, -0.01f, 3.0f, 0, 0, 1, 0x1.1df46ap-5f, 1.0f, 0.0f, 0.0f, 0.0f);
    o->cue++;
}

/* 0x4a5c5f: to the middle, there it draws the player in; one it has goes to the dark (act 19) */
static void act_swallow(yboss5 *o)
{
    if (1.0f > o->h.stats.hp || 1.0f > g_ps->stats.hp) return;
    o->rage = 0;
    yboss5_face(o, 10.0f);
    float d[3];
    way(o, d, 1);
    const float dist = vec3_length(d);
    if (o->next_state != 255) {
        if (o->t == 0) {
            gs_play(187, 1024);
            float v[3] = { xf32(0.0f - (long double)pos(o)[0]), 0.0f, xf32(0.0f - (long double)pos(o)[2]) };
            memset(o->q.to, 0, 12);
            go(o, v, 0.02f);
        }
        if (o->t == 50) {
            fade_to(o, 0.04f, 1.0f);
            o->h.alpha = 0.0f;
        }
        if (3.0f < dist) {
            if (o->pace < 0.2f) o->pace = xf32((long double)o->pace + 0.008f);
        } else if (o->pace > 0.1f) o->pace = xf32((long double)o->pace - (long double)o->pace / 10.0f);
        if (0.3f > o->pace) o->pace = 0.3f;
        return;
    }
    o->pace = dist > 0.1f ? 0.3f : 0.0f;
    if (o->t % 30 == 0) fx1(o, 80, pos(o)[0], 0.1f, pos(o)[2], 1.0f, k25(), 3.0f);
    if (((uint32_t)o->again < 6 || o->t > 30) && !o->arena) pull(o);
    if (o->again == 1) {
        yse_fade(187, 1000);
        o->cue = 0;
        o->again = 0;
        o->t = 0;
        o->next_state = 0;
        o->next_act = 13;
        o->act = 13;
        o->hold = 0;
        play(o, 0, 1);
        return;
    }
    if (!o->cue && 3.0f > dist) {
        yse_fade(187, 1000);
        gs_play(196, 1024);
        flash_to(1.0f, 0.1f);
        o->act = 17;
        o->cue = 1;
        o->t = 0;
        gs_play(194, 1024);
        fx(o, 79, PL->pos, s_o, s_i, k25(), 3.0f);
        memset(PL->move_v, 0, 12);
        fade_to(o, 0.05f, 0.0f);
        o->h.alpha = 0.9f;
        yboss_shake(30, 0.9f, 0.0f, 0.9f);
        blur(0.5f);
        o->again = 5;
        play(o, 0, 1);
    }
    if (o->cue != 1 || o->t != 10) return;
    fade_to(o, 0.05f, 0.0f);
    o->act = 19;
    o->next_act = 19;
    o->h.alpha = 0.0f;
    o->cue = 0;
    o->t = 0;
    o->next_state = 15;
    o->again = 10;
    o->rage = 0;
    play(o, 15, 1);
}

/* 0x4a6317: in the dark: both far above, the five cuts */
static void act_dark(yboss5 *o)
{
    static const float k_up[3] = { 0.0f, 1000.0f, 0.0f };
    o->rage = 0;
    memcpy(pos(o), k_up, 12);
    PL->flags16c |= 0x1000u;
    F(uint8_t, PL, 0x4a4) = 1;
    actor_place(PL, k_up, PL->heading);
    if (F(int32_t, PL, 0x928) != 11 && 1.0f <= g_ps->stats.hp) {
        chan_set(&PL->spr, 3);
        F(int32_t, PL, 0x990) = 0;
        F(int32_t, PL, 0x744) = 0;
    }
    o->h.yaw = 0.0f;
    if (o->state == 15) {
        if (o->t == 1) {
            static const float k[3] = { 3.0f, 3.0f, 0.3f };
            actor_place(PL, s_o, 0.0f);
            o->hold = 1;
            o->fx_void = fx(o, 81, k_up, s_o, k, k25(), 3.0f);
        }
        if (o->t == 15) flash_to(0.0f, 0.01f);
        if (o->t == 30) o->hold = 0;
        if (o->t < 30) {
            const float *w = node(o, "f_0006");
            o->cam_eye[0] = w[12];
            o->cam_eye[1] = xf32((long double)w[13] + 2.0f);
            o->cam_eye[2] = w[14];
        }
    }
    if (o->state != 19 || o->t != 10) return;
    yse_fade(196, 1000);
    fx_end(o->fx_void);
    fx1(o, 82, PL->pos[0], PL->pos[1], PL->pos[2], 0.5f, k25(), 3.0f);
    flash_to(0.0f, 0.01f);
    PL->flags16c &= ~0x1000u;
    const float at[3] = { 5.0f, 20.0f, 0.0f };
    actor_place(PL, at, 0.0f);
    if (1.0f <= g_ps->stats.hp) chan_set(&PL->spr, 9);
    F(uint8_t, PL, 0x4a4) = 0;
    memset(pos(o), 0, 12);
    o->cue = 0;
    o->again = 0;
    o->t = 0;
    o->next_act = 255;
    o->next_state = 255;
    o->act = 13;
    o->hold = 0;
    play(o, 0, 0);
}

/* 0x4a5e35 .. 0x4a6998: a shot of its head beside the acts */
static void aside(yboss5 *o)
{
    o->clock++;
    if (o->clock % 40 != 1 || !(o->clock < (uint32_t)DIFF * 40u + 41u || o->arena) || o->act == 5) return;
    if (!o->rage && !(o->arena && o->clock > 800)) return;
    const uint8_t *n = (const uint8_t *)model_node(o->h.mdl[0], "f_0006");
    const float *w = n ? (const float *)(const void *)(n + 0x40) : 0;
    const float at[3] = { w[12], w[13], w[14] }, *to = PL->pos;
    const float a = xf32(((long double)rnd(8) * PI_F / 80.0f - 0x1.41b2f8p-3f) * 10.0f);
    const float h = xf32((M_HPI - (long double)o->h.yaw) - a);
    float d[3];
    d[0] = xf32(input_fcos(h));
    d[1] = xf32(PI_F / (long double)(o->clock / 10 + 4));
    if (o->arena) d[1] = PI_F;
    d[2] = xf32(input_fsin(h));
    vec3_normalize(d, d);
    gs_play(174, 1024);
    const float t = packed(rnd(5), to[0], to[1], to[2]);
    if (o->arena) shot(o, 275, at, d, 1.3f, 0.0f, 1.0f, 73, 2, 2, 0x1.aceeap-2f, 1.0f, 0.0f, 140.0f, t);
    else shot(o, 275, at, d, 1.3f, 0.0f, 1.0f, 73, 2, 2, 0x1.2fd3bp-2f, 1.0f, 2.0f, 60.0f, t);
}

/* 0x4a6998 .. 0x4a6b98: above Normal, in the second half, what falls about the middle */
static void rain(yboss5 *o)
{
    const int32_t s = o->state;
    if (DIFF <= 0 || o->half != 2 || s == 14 || s == 21 || s == 22 || s == 19) return;
    if (++o->rain > 400) o->rain = 0;
    if (o->rain % 30 || o->rain >= 100) return;
    static const float k_rot[3] = { 0x1.921fb6p+0f, 0.0f, 0.0f };
    const float a = xf32((long double)rnd(200) * PI_F / 100.0f), m = (float)(rnd(18) + 10);
    float at[3];
    at[0] = xf32(input_fcos(-a) * m);
    at[1] = 0.0f;
    at[2] = xf32(input_fsin(-a) * m);
    fx(o, 76, at, k_rot, s_i, k25(), 3.0f);
    gs_play(188, 1024);
    fx1(o, 74, at[0], 1.5f, at[2], 1.0f, 5.0f, 3.0f);
}

static void act(yboss5 *o, int32_t f)
{
    switch (o->act) {
    case 0: act_pillars(o); break;
    case 1: act_arc(o); break;
    case 2: case 3: act_fan(o); break;
    case 5: act_head(o); break;
    case 7: act_grab(o); break;
    case 11: act_dash(o, f); break;
    case 12: act_stamp(o); break;
    case 13: act_away(o); break;
    case 14: act_near(o); break;
    case 16: act_wide(o); break;
    case 17: act_swallow(o); break;
    case 19: act_dark(o); break;
    }
    if (o->t < 1000) o->t++;
    aside(o);
    rain(o);
}

static void fight(yboss5 *o)
{
    if (!o->q.on) {
        halves(o);
        if (o->half == 2 && 1.0f < o->h.stats.hp && fx_is(o->fx_ring2, 282)) {
            const float at[3] = { 0.0f, -15.0f, 0.0f }, rot[3] = { 0.0f, o->ring_yaw, 0.0f }, s[3] = { o->ring, o->ring, o->ring };
            fx_place(o->fx_ring2, at, rot, s);
            o->ring_yaw = xf32((long double)o->ring_yaw + 0.005f);
        }
        rage(o);
        if (++o->n > 10000) o->n = 0;
        shield(o);
    }
    kicked(o);
    const int32_t f = crt_ftol(yfloor(o->h.ctl.t));
    motion(o, f);
    if (!o->q.on) act(o, f);
}

/* 0x4a6b9c: the record, the mirror, the shadow */
static void queue(yboss5 *o)
{
    const float *p = pos(o), alpha = o->h.alpha;
    if (0.0f < alpha) {
        const float *e = g_view->eye;
        const uint32_t layer = 1.0f == alpha && !*G.faded ? 6 : 11;
        const float dx = xf32((long double)e[0] - p[0]), dy = xf32((long double)e[1] - p[1]), dz = xf32((long double)e[2] - p[2]);
        const int32_t key = crt_ftol(((long double)dy * dy + (long double)dx * dx + (long double)dz * dz) * x87_rt(10000.0L));
        drawrec_cb *r = draw_alloc(layer, 0, 36);
        if (r) {
            r->h.key0 = (int32_t)(g_rspecial->seq++ & 0xffffffu);
            r->h.key1 = 1.0f == alpha ? key : 0;
            r->fn = G.cb_draw5;
            r->arg = (uint32_t)(uintptr_t)o;
        }
    }
    const float x = p[0], z = p[2];
    const int32_t in = yboss_reflect(HEAD(o), &o->mirror, o->h.mdl[1], 18.0f);
    const float at[3] = { x, o->arena ? 2.0f : 0.0f, z };
    shadow_put(in ? 4 : 3, yboss_rgba(o->h.alpha, in ? 144.0f : 192.0f), at, in ? 8.0f : 2.1f, at[1], 2, G.up, 0);
}

/* YSF_004a0290 (ECX) */
void yboss5_update(yboss5 *o)
{
    if (G.won[41] != 1) camera(o);
    if (!*G.paused) {
        if (o->hold != 1) anim_step(&o->h.ctl, STEP);
        if (!o->q.on) yboss5_think(o);
        else if (o->state != o->q.act) {
            anim_set(&o->h.ctl, o->q.act, o->q.blend, o->q.ofs, o->q.stop);
            o->state = o->q.act;
        }
        yboss_glow(HEAD(o));
        to_script(o);
        anim_ctl_pose(&o->h.ctl, &o->h.xform, &o->h.local);
        if (*G.whole) {
            obj_dec_counts(o);
            yboss_points(HEAD(o));
            part(o);
            if (1.0f <= o->h.stats.hp) fight(o);
        }
    }
    if (*G.drawn && yboss_seen(HEAD(o))) queue(o);
}
