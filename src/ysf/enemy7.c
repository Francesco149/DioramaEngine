/* ysf/enemy7.c — the AIs of the states 80 .. 84 (0x475370 .. 0x479bc0): the thief, state 73's sister, a hovering one, the game's hidden fight (kind 0xb0:
 * state 74's moves, 9,999 HP and a rage), and a guard of S_TEST1's. See ysf/enemy.h. */
#include "ysf/enemy.h"
#include "crandom.h"
#include "crt.h"
#include "fild.h"
#include "gactmove.h"
#include "gactpush.h"
#include "gai.h"
#include "gcast.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gmath.h"
#include "gmotion.h"
#include "gobj.h"
#include "gsound.h"
#include "gxxnew.h"
#include "rgoxx.h"
#include "rhud.h"
#include "rinput.h"
#include "ysf/actai.h"
#include "ysf/aistep.h"
#include "ysf/damage.h"
#include "ysf/effect.h"
#include "ysf/plstate.h"
#include "ysf/scene.h"
#include "ysf/sysboot.h"
#include <string.h>

#define QUARTER 0x1.921fb6p-1f                                       /* 45 degrees */
#define FX(a) (*(uint8_t **)(void *)(a)->ai.unk_81c)
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static const float s_zero[3], s_one[3] = { 1.0f, 1.0f, 1.0f };

static void steps(gai *x, int32_t ev, int32_t t)
{
    x->unk_690 = ev;
    x->unk_694 = t;
}
static void shove(gplayer *a, float x, float y, float z)
{
    a->move_v[0] = xf32((long double)a->move_v[0] + x);
    a->move_v[1] = xf32((long double)a->move_v[1] + y);
    a->move_v[2] = xf32((long double)a->move_v[2] + z);
}
static void bar(gplayer *a)
{
    a->ai.bar_hp = a->stats.hp;
    hud_set(g_yen.bar, *(const int32_t *)(const void *)(a->unk_000 + 0x14), 6, a->stats.hp, a->stats.max_hp);
}

/* ---- state 80: the thief: its grab (motion 8) knocks the player down and spills up to half his gold and raval ---- */
static int32_t spilt(int32_t n)                                      /* of a sum: its half and up to as much again */
{
    if (n <= 0) return n;
    const int32_t h = n / 2;
    return yen_rnd(n - h) + h;
}
static void spills(const int32_t *n, int32_t kinds, int32_t first)
{
    for (int k = 0; k < kinds; k++)
        for (int32_t i = n[k]; i > 0; i--) {
            const float *p = g_ydmg.players[0]->pos;
            const float at[3] = { xf32((long double)p[0] + 0.0), xf32((long double)p[1] - 0.5), xf32((long double)p[2] + 0.0) };
            const int32_t id = first + k;
            g_yen_calls.items(&id, 1, 0x270, 1, 2, 1, 5, at, 0.9f, 0.0f, 0.01f, 0.045f, 0.04f, 0.065f, -3.1415927f, 3.1415927f, 0);
        }
}

static void grabs(gplayer *a)
{
    gplayer *p = g_ydmg.players[0];
    if (p->spr.id == 268 || p->spr.id == 271 || p->no_hit) return;
    p->no_hit = 16;
    a->spr.mark = 2;
    a->ai.timer++;
    int32_t gold = crt_ftol((long double)p->stats.gold * 0.25), raval = crt_ftol((long double)*g_yen.raval * 0.125);
    if (gold > 10000) gold = 10000;
    if (raval > 1000) raval = 1000;
    gold = spilt(gold);
    raval = spilt(raval);
    gold_add(-gold);
    emel_add(-raval);
    const int32_t g[6] = { gold % 500 % 100 % 50 % 10 % 5, gold % 500 % 100 % 50 % 10 / 5, gold % 500 % 100 % 50 / 10, gold % 500 % 100 / 50, gold % 500 / 100, gold / 500 };
    const int32_t r[4] = { raval % 25 % 10 % 5, raval % 25 % 10 / 5, raval % 25 / 10, raval / 25 };
    spills(g, 6, 0x4e);
    spills(r, 4, 0x1e);
    float *at = (float *)(void *)((uint8_t *)&a->hit + 0xc), was[3];
    memcpy(was, at, 12);
    memcpy(at, a->pos, 12);
    const float *to = (const float *)(const void *)((const uint8_t *)&p->coll + 0xc);
    const float dz = xf32((long double)to[2] - at[2]), dx = xf32((long double)to[0] - at[0]), an = xf32(crt_atan2(dz, dx));
    gcoll_hit h;
    coll_test(&h, &a->hit, &p->coll);
    if (p->ncontact) contact_seen(p, a, &a->hit);
    chan_motion(&p->spr, 9, 0);
    rumble_play(3);
    p->touch |= 6u;
    p->heading = p->yaw = an;
    const float vx = xf32(input_fcos(an) * 0.4f), vz = xf32(input_fsin(an) * 0.4f);
    p->hurt_t = 120;
    p->move_v[0] = xf32((long double)p->move_v[0] + vx);
    p->move_v[2] = xf32((long double)p->move_v[2] + vz);
    memcpy(at, was, 12);
    ypl_magic(200.0f, 1, 0);
}

/* YSF_00475370: state 80 */
void yen_ai80(gplayer *a)
{
    gai *x = &a->ai;
    if (a->unk_590) return;
    if (x->state == 0) yen_start(a, 77, 1);
    else if (x->state == 1) {
        ai_idle(a);
        x->timer = 0;
        x->timer3 = 0;
    } else if (x->state == 2) {
        x->aim = (uint32_t)x->timer > 1 && !x->timer2 ? 3 : 0;
        if (!x->unk_690) {
            steps(x, 0x400, yen_rnd(60) + 30);
            if (yen_rnd(1000) < 150 && 5.0f < x->unk_6bc) steps(x, 2, yen_rnd(60) + 30);
        }
        const float d = x->unk_6bc;
        if (d > 15.0f) ai_reset(a);
        else if (a->spr.id != 7 && a->spr.id != 8 && a->spr.id != 300 && !x->unk_680 && a->on_ground && yen_faces(a, QUARTER)) {
            if (d < 3.5f && yen_rnd(1000) < 100) yen_strike(a, 7, 1, 45, 30, 0);
            else if (6.0f > d && 4.0f < d && yen_rnd(1000) < 100) yen_strike(a, 300, 1, 150, 60, 30);
            else if (4.5f > d && (uint32_t)yen_rnd(1000) < (uint32_t)(x->timer ? (6 - (x->timer + 1) * (x->timer + 1)) * 20 : 120)) {
                chan_motion(&a->spr, 8, 0);
                steps(x, 1, 59);
                x->unk_680 = 119;
            }
        }
    }
    if (a->spr.id == 8 && a->spr.mark == 1 && 1.0f > x->unk_6bc) grabs(a);
    if (a->spr.id == 300) {                                          /* its leap: 1 up, 2 down, 3 */
        const int32_t k = a->spr.mark;
        uint8_t next = 1;
        if (k == 1) {
            a->spr.stop = 2;
            next = 0.0f > a->vy;
        } else if (k == 2) {
            a->spr.stop = 3;
            next = a->on_ground != 0;
        }
        if (next) {
            if (k == 1 || k == 2) mot_start(&a->spr, a, k + 1);
            a->spr.stop = -1;
        }
    }
    if (x->aim == 3) {                                               /* it runs from him; stuck for 5 calls: 115 calls it does not */
        const float dx = xf32((long double)a->pos[0] - x->floor[0]), dy = xf32((long double)a->pos[1] - x->floor[1]), dz = xf32((long double)a->pos[2] - x->floor[2]);
        if (a->spr.id == 1 && xf32(((long double)dy * dy + (long double)dx * dx) + (long double)dz * dz) < 0x1.a36e2ep-16f) {
            if ((uint32_t)++x->timer3 >= 5) {
                x->timer3 = 120;
                x->timer2 = 1;
            }
        } else x->timer3 = 0;
    } else if ((uint32_t)x->timer3 > 5 && --x->timer3 == 5) {
        x->timer2 = 0;
        x->timer3 = 0;
    }
    memcpy(x->floor, a->pos, 12);
    if (ai_step_ahead(a, 0.35f, 2.5f) && a->on_ground) ai_take_off(a, 0.25f);
}

/* YSF_00475eb0: state 81 */
void yen_ai81(gplayer *a) { yen_leaper(a, 78, 1); }

/* YSF_00476f30: state 82, a hovering one out of reach; its strike throws two waves (effect 312), one straight, one askew */
static void wave(gplayer *a, float yaw, float size)
{
    const float rot[3] = { 0.0f, yaw, 0.0f }, s[3] = { size, size, size };
    fx_spawn(312, a->pos, rot, s, 0, 1, &a->stats, 0.0f, 1.25f, 0, 0, -1);
}
void yen_ai82(gplayer *a)
{
    gai *x = &a->ai;
    if (a->unk_590) return;
    if (x->state == 0) {
        yen_start(a, 79, 1);
        x->mv.turn = 0.075f;
        a->flags16c |= 0x2000040u;
    } else if (x->state == 1) ai_idle(a);
    else if (x->state == 2) {
        if (!x->unk_690) steps(x, 2, 20);
        if (x->unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 7.5f, 90, QUARTER)) yen_strike(a, 7, 1, 155, 30, 30);
    }
    if (a->spr.id != 7 || a->spr.mark != 1) return;
    const float s1 = random_range(0.8f, 1.5f);
    wave(a, xf32(-0x1.921fb6p+0f - (long double)a->yaw), s1);
    const float skew = random_range(-0.5f, 0.5f), yaw = xf32((long double)skew - ((long double)a->yaw + 0x1.921fb6p+0f));
    wave(a, yaw, random_range(0.8f, 1.5f));
    a->spr.mark = 2;
}

/* ---- state 83 (kind 0xb0): state 74's moves; every 1,800 calls (its wounds count) a rage of 900, below 1,000 HP for good ---- */
#define RAGE_T(x) (*(int32_t *)(void *)(x)->vel)

static void rages(gplayer *a, float def)
{
    a->stats.def = xf32((long double)a->stats.def - def);
    RAGE_T(&a->ai) = 900;
    *g_yen.rage = 1;
    uint8_t *fx = fx_spawn(267, s_zero, s_zero, s_one, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
    FX(a) = fx;
    if (!fx) return;
    yfx_attach(fx, a->rot, s_zero, s_zero, s_one, 2);
    a->ai.fx_on = 1;
    gs_play_at(109, a->pos);
}

static void does_83(gplayer *a, int32_t mot, int32_t t)              /* retail draws and reckons: (rnd % 40 + 110 - rage) != 0 ? t : 0, never 0 */
{
    random_u15();
    a->ai.unk_680 = t;
    if (mot) chan_motion(&a->spr, mot, 0);
}

static void phase_83(gplayer *a, int32_t m, float dist)
{
    gai *x = &a->ai;
    const float vx = x->vec[0], vz = x->vec[2];
    x->mv.base = 0.0f;
    steps(x, x->phase, 30);
    if (x->unk_680) {
        if (a->spr.id == 7 || a->spr.id == 300) x->unk_690 = 2;
        return;
    }
    float v[3] = { 0.0f, 0.0f, 0.0f };
    if (a->spr.id != 7 && a->spr.id != 8 && a->spr.id != 300 && a->spr.id != 301) yen_keeps_off(a, dist, v);
    if (*g_yen.rage)
        for (int i = 0; i < 3; i++) v[i] = xf32((long double)v[i] * 2.0);
    shove(a, v[0], v[1], v[2]);
    const float up = xf32(__builtin_fabsl(x->vec[1]));
    const uint8_t swings = yen_he_swings(m);
    if (up < 2.0f && (swings || 9.0f < dist)) {
        if (yen_rnd(1000) < 60 && swings) {
            if (3.0f < dist) does_83(a, 300, 30);
            else does_83(a, 7, 50);
        } else x->phase = x->timer = 0;
    } else if (6.0f > dist && (((uint32_t)m >= 256 && (uint32_t)m <= 264) || m == 269 || m == 272 || m == 274 || m == 267)) {
        if (m == 267 && 3.0f > dist && 3.0f < x->vec[1] && yen_rnd(1000) < 800) does_83(a, 8, 60);
        else if (yen_rnd(1000) < 300) x->phase = x->timer = 0;
        else {
            yen_leaps_off(a, vx, vz);
            does_83(a, 300, 30);
        }
    } else if (3.0f > dist && 3.0f < x->vec[1] && yen_rnd(1000) < 400) does_83(a, 8, 60);
    else if ((yen_rnd(1000) < 60 && (m == 266 || m == 0 || m == 2 || m == 1 || g_ydmg.players[0]->spr.speed < 0.1f)) || 0.75f > dist) {
        if (yen_rnd(1000) < 300) x->phase = x->timer = 0;
        else if (3.0f < dist && yen_rnd(1000) < 400) does_83(a, 300, 30);
        else if (a->spr.id != 7) does_83(a, 7, 50);
        else if (3.0f < dist) does_83(a, 300, 30);
        else does_83(a, 0, 50);
    }
}

/* YSF_00477570: state 83 */
void yen_ai83(gplayer *a)
{
    gai *x = &a->ai;
    yen_keep_out(a);
    memcpy(x->floor, a->pos, 12);
    if (a->unk_590) return;
    const int32_t m = g_ydmg.players[0]->spr.id;
    const float flat[3] = { x->vec[0], 0.0f, x->vec[2] }, dist = vec3_length(flat);
    if (x->state == 2) {
        x->timer++;
        x->mv.base = x->turn0;
        if (x->phase == 0) yen_circles(a);
        else if (x->phase == 1) {
            steps(x, 2, 30);
            if (x->timer == 1) chan_motion(&a->spr, 3, 0);
            if (a->spr.mark == 1 && a->on_ground) {
                ai_take_off(a, 0.35f);
                float vx = xf32(input_fcos(a->heading) * 0.9f), vz = xf32(input_fsin(a->heading) * 0.9f);
                if (*g_yen.rage) {
                    vx = xf32((long double)vx * 1.5);
                    vz = xf32((long double)vz * 1.5);
                }
                shove(a, vx, 0.0f, vz);
            } else if ((uint32_t)a->spr.mark < 2 && !a->on_ground) yen_flies(a, m);
            if ((uint32_t)x->timer > 10 && a->on_ground && a->spr.id != 3) x->phase = 100;
        } else if (x->phase == 2) phase_83(a, m, dist);
        if (x->phase == 100) {
            if (!x->phase_was) {
                x->phase = 1;
                x->unk_680 = yen_rnd(30) + 30;
            } else x->phase = x->phase_was == 1 ? 2 : 0;
            x->timer = 0;
        }
        x->phase_was = x->phase;
    } else if (x->state == 1) {
        ai_idle(a);
        x->turn0 = x->mv.base;
        x->phase = 0;
        x->phase_was = 0;
        yen_wakes(a, m);
        x->def0 = a->stats.def;
    } else if (x->state == 0) {
        *g_yen.ring = 1;
        *g_yen.rage = 0;
        yen_start(a, 80, 1);
        x->idle = 2;
        RAGE_T(x) = 0;
        x->def0 = a->stats.def;
        a->stats.hp = a->stats.max_hp = 9999.0f;
    }
    if (a->stats.hp < 1000.0f) {
        if (!*g_yen.rage) rages(a, 10.0f);
    } else if (!*g_yen.rage) {
        if ((uint32_t)++RAGE_T(x) > 1800) rages(a, 20.0f);
    } else if (!--RAGE_T(x)) {
        a->stats.def = x->def0;
        *g_yen.rage = 0;
        if (FX(a)) FX(a)[0x194] = 1;
    }
    if (a->stats.hp == x->bar_hp) return;
    if (!*g_yen.rage && x->clock > 60) RAGE_T(x) = (int32_t)(int64_t)(((long double)x->bar_hp - a->stats.hp) + fild_u32((uint32_t)RAGE_T(x)));
    bar(a);
}

/* YSF_00478c60's end: it lands on him: the ground shakes, a ring of 10 (raging 16) shots; in the fight both are kept inside */
static void kept(float *v, float lo, float hi)
{
    if (hi < *v) *v = hi;
    else if (lo > *v) *v = lo;
}
void yen_lands(gplayer *a)
{
    static const float v0[3] = { 0.25f, 0.3f, 0.35f }, acc[3] = { 0.003f, 0.0035f, 0.004f };
    if (a->touch & 1u) {
        a->touch &= ~1u;
        if (a->spr.id == 3) {
            g_yen.shake[0] = 0.2f;
            *g_yen.shake_t = 10;
            g_yen.shake[1] = 0.2f;
            g_yen.shake[2] = 0.0f;
            const int32_t q = *g_yen.difficulty;
            float an = xf32((long double)ang_from_deg(yen_rnd(360)) + a->yaw);
            const float s = xf32((long double)random_range(-0.002f, 0.0015f) + v0[q]);
            const float c = xf32((long double)random_range(-0.002f, 0.0015f) + acc[q]);
            gs_play_at(245, a->pos);
            const uint32_t n = *g_yen.rage ? 16 : 10;
            const int32_t by = (int32_t)xf32(360.0 / fild_u32(n));
            for (uint32_t i = 0; i < n; i++) {
                an = xf32((long double)ang_from_deg(by) + an);
                float d[3] = { xf32(input_fcos(an)), 0.0f, xf32(input_fsin(an)) };
                vec3_normalize(d, d);
                xx_projectile(a, 1, 11, a->pos[0], a->pos[1], a->pos[2], d[0], d[1], d[2], s, c, 0.0f, 0.0f, 1.0f, 38, 9, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            }
        }
    }
    if (!*g_yen.ring) return;
    gplayer *p = g_ydmg.players[0];
    kept(&p->pos[0], 34.093f, 60.097f);
    kept(&p->pos[2], -5.7f, 5.075f);
    kept(&a->pos[0], 34.093f, 60.097f);
    kept(&a->pos[2], -5.7f, 5.075f);
}

/* ---- state 84: a guard who calls three helpers (the kinds 167, 166, 171) and fights when they are gone, five attacks in turn ---- */
#define TURN(x) (*(int32_t *)(void *)(x)->unk_6ac)                   /* the attack, */
#define SHOTS(x) (*(int32_t *)(void *)(x)->unk_834)                  /* its shots so far, */
#define ODD(x) (*(uint8_t *)(void *)&(x)->def_keep)                  /* and which form the second takes */

static void helper(gplayer *a, int32_t kind, float x, float z)
{
    gplayer *c = yactor_child(a, kind, 0.0f, 0.0f, 0.0f, (uint32_t)a->stats.level, 1);
    c->pos[0] = x;
    c->pos[1] = 20.0f;
    c->pos[2] = z;
    c->stats.str = xf32((long double)c->stats.str - 30.0);
}

static void shot_84(gplayer *a)
{
    gai *x = &a->ai;
    static const int32_t life[3] = { -20, -10, 0 };
    if (TURN(x) == 0) {
        const float px = a->pos[0], py = xf32((long double)a->pos[1] + 1.875f), pz = xf32((long double)a->pos[2] - 2.5);
        xx_projectile(a, 2, 109, px, py, pz, 0.0f, 0.0f, -1.0f, 0.004f, 0.0008f, 0.0f, 0.0f, 1.1f, 39, 1, 1, 0.02617994f, 0.0f, 0.0f,
                      (float)(220 - life[*g_yen.difficulty]), 0.0f);
        gs_play(116, 1024);
        steps(x, 1, 45);
        x->unk_680 = 90;
    } else if (TURN(x) == 1) {
        xx_projectile(a, ODD(x) ? 39 : 38, 246, a->pos[0], a->pos[1], a->pos[2], 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        gs_play_at(221, a->pos);
        steps(x, 1, 20);
        x->unk_680 = 40;
    } else if (TURN(x) == 2) {
        float d[3];
        vec3_normalize(d, x->vec);
        xx_projectile(a, 2, 91, a->pos[0], a->pos[1], a->pos[2], d[0], d[1], d[2], 0.4f, -0.0003f, 0.0f, 0.0f, 1.0f, 0, 0, 1, 0.02617994f, 0.0f, 0.0f, 10.0f, 1.0f);
        gs_play_at(125, a->pos);
        steps(x, 1, 8);
        x->unk_680 = 16;
    } else for (int i = 0; i < 3; i++) {
        float d[3];
        vec3_normalize(d, x->vec);
        const float an = xf32((long double)(yen_rnd(40) - 20) * 0x1.921fb6p+1 / 180.0), x0 = d[0], z0 = d[2];
        const float s = xf32(input_fsin(an) * z0);
        d[0] = xf32(input_fcos(an) * x0 + s);
        const float c = xf32(input_fcos(an) * z0);
        d[2] = xf32(c - input_fsin(an) * x0);
        d[1] = xf32(-(long double)(yen_rnd(100) + 40) / 100.0);
        vec3_normalize(d, d);
        xx_projectile(a, 9, 133, a->pos[0], a->pos[1], a->pos[2], d[0], d[1], d[2], 0.1f, -1e-05f, 0.003f, 0.0f, 8.0f, 0, 0, 1, 0.01048f, -1.0f, -1.0f, 0.0f, 0.0f);
        gs_play_at(145, a->pos);
        x->unk_694 = 8;
        x->unk_680 = 16;
    }
    SHOTS(x)++;
}

/* YSF_00479040: state 84 */
void yen_ai84(gplayer *a)
{
    gai *x = &a->ai;
    yen_keep_out(a);
    memcpy(x->floor, a->pos, 12);
    if (a->unk_590) return;
    if (x->state == 0) {
        yen_start(a, 75, 1);
        memcpy(x->floor, a->pos, 12);
        x->mv.base = xf32((long double)x->mv.base * 0.75);
        x->mv.turn = xf32((long double)x->mv.turn * 1.25);
        ai_reset2(a);
        *g_yen.ring = 1;
        *g_yen.no_drops = 1;
        a->stats.def = 999.0f;
        x->phase_was = 14;
        ai_reset2(a);
    } else if (x->state == 1) ai_reset2(a);
    else if (x->state == 2 && (x->phase_was == 14 || x->phase_was == 999)) {
        if (*g_yen.alive == 1) {
            if (x->phase_was == 999) {
                x->phase_was = 9999;
                a->stats.def = 300.0f;
            } else {
                helper(a, 167, -6.8f, 6.5f);
                helper(a, 166, 6.8f, 6.5f);
                helper(a, 171, 0.0f, 8.5f);
                x->phase_was = 999;
            }
        }
        if (!x->unk_690) steps(x, 2, 1);
    } else if (x->state == 2 && x->phase_was == 9999) {
        const uint32_t k = (uint32_t)TURN(x);
        if (!x->unk_690) {
            if (k == 1 || k == 3) steps(x, 0x400, 50);
            else steps(x, 2, 1);
        }
        if (k < 4) {
            if ((k != 1 || x->unk_6bc < 7.5f) && yen_ready(a) && yen_faces(a, QUARTER)) shot_84(a);
            if ((uint32_t)SHOTS(x) > (k == 3 ? 10u : k == 2 ? 8u : 2u)) {
                TURN(x)++;
                SHOTS(x) = 0;
                if (k == 1) {
                    x->unk_680 = 120;
                    ODD(x) = !ODD(x);
                }
            }
        } else if (k == 4 && (uint32_t)++SHOTS(x) > 200) {
            SHOTS(x) = 0;
            TURN(x) = 0;
        }
    }
    if (a->stats.hp != x->bar_hp) bar(a);
}
