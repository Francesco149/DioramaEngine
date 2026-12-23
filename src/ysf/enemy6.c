/* ysf/enemy6.c — the AIs of the states 71 .. 79 (0x46ee50 .. 0x475250); 73, 74 also serve enemy7.c's 81, 83. See ysf/enemy.h. */
#include "ysf/enemy.h"
#include "crandom.h"
#include "crt.h"
#include "fild.h"
#include "gactmove.h"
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
#include "ysf/scene.h"
#include <string.h>

#define QUARTER 0x1.921fb6p-1f                                       /* 45 degrees */
#define DEG 0x1.1df46ap-6f
#define HIGH 0x2000040u                                              /* flags16c: out of reach */
#define FX(a) (*(uint8_t **)(void *)(a)->ai.unk_81c)
#define ONCE(a) (*(uint8_t *)(void *)&(a)->ai.def_keep)              /* state 71: its burst is spent */
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static float u32f(int32_t v) { return xf32(fild_u32((uint32_t)v)); }
static const float s_zero[3], s_one[3] = { 1.0f, 1.0f, 1.0f };

static void steps(gai *x, int32_t ev, int32_t t)
{
    x->unk_690 = ev;
    x->unk_694 = t;
}
static uint8_t part_above(const gplayer *a, float p) { return (long double)a->stats.hp / a->stats.max_hp > p; }
static uint8_t part_below(const gplayer *a, float p) { return (long double)a->stats.hp / a->stats.max_hp < p; }
static void says(const char *v)
{
    if (*g_yen.hp > 0.0f) yvoice_say(v, 0x400);
}
/* x, z turned by an */
static void turned(float *x, float *z, float an)
{
    const float x0 = *x, s = xf32(input_fsin(an) * *z);
    *x = xf32(input_fcos(an) * x0 + s);
    const float c = xf32(input_fcos(an) * *z);
    *z = xf32(c - input_fsin(an) * x0);
}
static void *fx_at(gplayer *a, int32_t id, const float *at, int32_t mode)
{
    return fx_spawn(id, at, s_zero, s_one, 0, 1, &a->stats, 0.0f, 1.0f, mode, 0, -1);
}
static void shove(gplayer *a, float x, float y, float z)
{
    a->move_v[0] = xf32((long double)a->move_v[0] + x);
    a->move_v[1] = xf32((long double)a->move_v[1] + y);
    a->move_v[2] = xf32((long double)a->move_v[2] + z);
}

/* ---- state 71: state 63's sister; it comes back among copies of itself ---- */
static void aside(gplayer *a, int32_t way)                           /* 7.5 off, one of six ways */
{
    const float an = xf32((long double)(way * 60 + 30) * DEG);
    a->pos[0] = xf32(input_fcos(an) * 7.5 + a->pos[0]);
    a->pos[2] = xf32(input_fsin(an) * 7.5 + a->pos[2]);
}

static void scatters(gplayer *a)
{
    static const float part[4] = { 0.8f, 0.7f, 0.6f, 0.5f };
    int32_t k[6];
    k[0] = yen_rnd(6);
    memcpy(a->pos, a->spawn, 12);
    aside(a, k[0]);
    for (int i = 1; i < 6; i++) {
        if (i > 1 && !part_below(a, part[i - 2])) break;
        for (int j = 0; j < i;) {                                    /* a way none has yet */
            if (!j) k[i] = yen_rnd(6);
            j = k[i] == k[j] ? 0 : j + 1;
        }
        gplayer *c = yactor_child(a, 82, 0.0f, 0.0f, 0.0f, 0, 0);
        if (!c) continue;
        c->coll.flags = 8;
        c->coll.mask = 0;
        memcpy(c->pos, a->spawn, 12);
        aside(c, k[i]);
    }
    if (*g_yen.hp > 0.0f) {
        const int32_t n = yen_rnd(3);
        yvoice_say(n <= 0 ? "vo_07075" : n == 1 ? "vo_07076" : "vo_07077", 0x400);
    }
    yen_shock(a);
}

static void shades(gplayer *a)                                       /* below the third difficulty a copy is tinted */
{
    static const float violet[3] = { 128.0f, 0.0f, 255.0f };
    if (*g_yen.difficulty < 2) act_blend(a, violet, violet, 1.0f, (uint32_t)-1);
}

/* a copy: it comes, strikes (motion 302), goes and is gone */
static void copy_ai(gplayer *a)
{
    gai *x = &a->ai;
    if (x->phase == 0) {
        ai_init(a);
        memcpy(&x->mv, *g_ydmg.kinds + 68 * 0x108 + 0x90, 32);
        a->d0 = 0xffffffffu;
        shades(a);
        x->state = 4;
        x->frames = 0;
        a->alpha = 0.0f;
        x->phase = 1;
        const gplayer *p = g_ydmg.players[0];
        for (int i = 0; i < 3; i++) x->dir[i] = xf32((long double)p->pos[i] - a->pos[i]);
        a->heading = a->yaw = xf32(crt_atan2(x->dir[2], x->dir[0]));
        yen_shock(a);
    } else if (x->phase == 1) {
        x->aim = 0;
        steps(x, 2, 1);
        const int32_t v = x->timer3 * 6;
        if (v <= 255) {
            x->timer3++;
            a->alpha = xf32((long double)v * 0x1.010102p-8f);
            return;
        }
        x->timer3 = 0;
        x->phase = 2;
        a->alpha = 1.0f;
        if (a->coll.flags & 0x80u) a->coll.flags ^= 0x80u;
        a->unk_470 = 0;
    } else if (x->phase == 2) {
        shades(a);
        x->cnt3++;
        x->aim = 0;
        steps(x, 2, 1);
        if (x->cnt3 == 10) chan_motion(&a->spr, 302, 0);
        else if ((uint32_t)x->cnt3 > 190) {
            x->phase++;
            x->cnt3 = 0;
            x->hits = 0;
            x->frames = 0;
            yen_shock(a);
        }
    } else if (x->phase == 3) {
        ai_aim(a, 1);
        ai_face(a, x->dir, x->mv.turn);
        ai_stop(a, 0);
        int32_t v = 255 - x->frames * 8;
        if (v < 0) {
            v = 0;
            actor_kill((gobj *)(void *)a);
        }
        a->alpha = xf32((long double)v * 0x1.010102p-8f);
    }
}

/* twice the difficulty and two more shots, 3 from it, fanning out by 30 degrees, away from the player */
static void bursts(gplayer *a)
{
    float an = 0.0f;
    for (uint32_t n = (uint32_t)(*g_yen.difficulty * 2 + 2); n; n--) {
        an = xf32((long double)an + 0x1.0c1524p-1f);
        const float b = xf32((long double)a->yaw + an), px = a->pos[0], py = a->pos[1], pz = a->pos[2];
        const float x = xf32(input_fcos(b) * 3.0 + px), y = xf32((long double)py + 0.65f), z = xf32(input_fsin(b) * 3.0 + pz);
        const float *p = g_ydmg.players[0]->pos, dx = xf32((long double)p[0] - x), dy = xf32((long double)p[1] - y), dz = xf32((long double)p[2] - z);
        float d[3] = { xf32(dx * -1.0L), xf32(dy * -1.0L), xf32(dz * -1.0L) };
        vec3_normalize(d, d);
        xx_projectile(a, 29, 183, x, y, z, d[0], d[1], d[2], 0.3f, 0.0f, 0.0f, 10.0f, 1.0f, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

static void closed_71(gplayer *a)
{
    gai *x = &a->ai;
    if (!x->timer2) {
        a->coll.flags |= 0x80u;
        a->flags16c |= HIGH;
        a->unk_470 = 1;
        if (a->alpha == 1.0f) ai_attack(a, 2, 1.0f, 10.0f, 3.0f, 1.0f, 0.0f, 0.1f, 0.0f, 2, 0);
    }
    if (!x->unk_690) {
        if ((uint32_t)x->timer >= 3) {
            x->timer = 0;
            a->flags16c ^= HIGH;
            a->hit_left = 0;
            FX(a)[0x194] = 1;
            if (part_above(a, 0.9f)) {
                x->timer2 = 180;
                x->phase = 1;
            } else {
                const uint8_t low = !part_above(a, 0.3f);
                a->coll.flags ^= 0x80u;
                x->phase = 4;
                if (low && !ONCE(a)) {
                    ONCE(a) = 1;
                    chan_motion(&a->spr, 303, 0);
                    bursts(a);
                }
            }
        } else steps(x, 2, 1);
    }
    if (!yen_shell_strikes(a, 0.9f)) return;
    if (!ONCE(a)) {
        yen_shell_rests(a, 120, 50);
        return;
    }
    if (*g_yen.difficulty == 2) {
        const float *p = g_ydmg.players[0]->pos, at[3] = { p[0], 1.0f, p[2] };
        fx_spawn(182, at, s_zero, s_one, a->under, 1, &a->stats, 20.0f, 1.0f, 2, 0, -1);
    }
    yen_shell_rests(a, 360, 150);
}

static void ends_71(gplayer *a)                                      /* open no longer */
{
    if (!part_above(a, 0.3f)) says("vo_07082");
    a->ai.phase++;
    a->ai.timer2 = 0;
    a->ai.hits = 0;
    a->coll.flags ^= 0x80u;
    yen_shock(a);
}

/* YSF_0046ee50: state 71 */
void yen_ai71(gplayer *a)
{
    gai *x = &a->ai;
    if (a->unk_590) return;
    if (x->state == 0) {
        int32_t level;
        memcpy(&level, *g_yen.actors + 0xa460, 4);
        enemy_stats(a, (uint32_t)(level - 14), 0);
        a->coll.flags = 0x88;
        a->coll.mask = 0x2f;
        a->steps = 0;
        a->flags16c = 0x1180000;
        yen_start(a, 68, 1);
        a->spawn[0] = -0.0f;
        a->spawn[1] = 0.0f;
        a->spawn[2] = 68.0f;
        yen_shell(a);
        x->idle = 2;
        x->fx_on = 1;
        ai_reset2(a);
        x->idle = 2;
    } else if (x->state == 1) ai_idle(a);
    else if (x->state == 4) copy_ai(a);
    else if (x->state == 2) switch (x->phase) {
    case 0:
        closed_71(a);
        break;
    case 1:
        steps(x, 2, yen_rnd(30) + 30);
        if (yen_struck(a, 6)) ends_71(a);
        else if (x->timer2) {
            a->unk_470 = 0;
            if (!--x->timer2) ends_71(a);
        }
        break;
    case 2: case 3: case 5:
        yen_shell_fades(a);
        break;
    case 4: {
        const int32_t v = 255 - x->timer3 * 6;
        x->aim = 0;
        steps(x, 2, 1);
        if (v >= 0) {
            x->timer3++;
            a->alpha = xf32((long double)v * 0x1.010102p-8f);
            break;
        }
        x->timer3 = 0;
        x->phase = 5;
        scatters(a);
        break;
    }
    case 6: {
        x->aim = 0;
        steps(x, 2, 1);
        const uint8_t struck = yen_struck(a, 6);
        if (struck) x->timer2 = 0;
        else if (++x->cnt3 == 10) {
            chan_motion(&a->spr, 7, 0);
            break;
        } else if ((uint32_t)x->cnt3 <= 190) break;
        x->cnt3 = 0;
        x->hits = 0;
        a->coll.flags ^= 0x80u;
        x->phase = 2;
        if (!struck) yen_shock(a);
        break;
    }
    }
    if (x->parent || a->stats.hp == x->bar_hp) return;
    x->bar_hp = a->stats.hp;
    hud_set(g_yen.bar, *(const int32_t *)(const void *)(a->unk_000 + 0x14), 6, a->stats.hp, a->stats.max_hp);
}

/* ---- state 72: a partner (players[1 .. 3]) follows the player ---- */
/* YSF_004706e0: state 72 */
void yen_ai72(gplayer *a)
{
    gai *x = &a->ai;
    gplayer *const *pl = g_ydmg.players;
    if (a->unk_590) return;
    if (*g_yen.held) {
        x->wait = 1;
        x->move = 0;
        a->speed = 0.0f;
        a->vel[0] = 0.0f;
        a->vel[2] = 0.0f;
        return;
    }
    if (x->state == 0) {
        int32_t level;
        memcpy(&level, *g_yen.actors + 0xa660, 4);
        enemy_stats(a, (uint32_t)(level - 14), 0);                   /* (retail also slows the walk by 0.8, 0.9 here: the record's copy below undoes it) */
        if (a == pl[1]) {
            a->stats.str = 150.0f;
            a->stats.def = 120.0f;
        }
        if (a == pl[2]) {
            a->stats.str = 80.0f;
            a->stats.def = 60.0f;
        }
        if (a == pl[3]) a->stats.str = a->stats.def = 60.0f;
        a->coll.flags = 0x84;
        a->coll.mask = 0x3f;
        a->steps = 0;
        a->flags16c = 0x110;
        yen_start(a, 69, 0);
        if (*g_yen.partner_hp < 1.0f) *g_yen.partner_hp = a->stats.hp = a->stats.max_hp;
        else a->stats.hp = *g_yen.partner_hp;
        x->idle = 2;
        ai_reset2(a);
        *g_yen.follows = 1;
    } else if (x->state == 1) {
        ai_idle(a);
        *g_yen.follows = 0;
    } else if (x->state == 2) {
        if (!x->unk_690) {
            steps(x, 0x400, 1);
            *g_yen.follows = 1;
            if (1.5f > x->unk_6bc) steps(x, 0x10, 1);
            if (1.2f > x->unk_6bc) steps(x, 2, 1);
        }
        if (x->unk_6bc > 15.0f) {
            ai_reset(a);
            if (a == pl[2]) says("vo_02276");
            if (a == pl[1]) says("vo_04225");
            *g_yen.follows = 0;
        }
    }
    if (pl[0]) x->target = pl[0];
    if (1.0f > x->target->stats.hp) x->target = pl[0];
    *g_yen.partner_hp = a->stats.hp;
}

/* ---- the states 73, 81: a leaper; in the air by the dice it fades, comes over the player and drops on him (the event -1) ---- */
static void hops(gplayer *a, uint8_t late)
{
    gai *x = &a->ai;
    const float an = xf32(random_range(-0.5f, 0.5f) + (long double)a->heading);
    const float d[3] = { xf32(input_fcos(an) * -2.0), 0.0f, xf32(input_fsin(an) * -2.0) }, down[3] = { 0.0f, -5.0f, 0.0f };
    const float from[3] = { a->pos[0], xf32((long double)a->pos[1] + 1.0), a->pos[2] };
    gray r, r1, r2;
    ray_init(&r, from, d);
    uint8_t back = 0;                                                /* room behind it, ground there and further */
    if (!ray_cast_a(&r)) {
        const float p1[3] = { xf32((long double)from[0] + d[0]), from[1], xf32((long double)from[2] + d[2]) };
        const float p2[3] = { xf32((long double)d[0] + p1[0]), p1[1], xf32((long double)p1[2] + d[2]) };
        ray_init(&r1, p1, down);
        ray_init(&r2, p2, down);
        back = ray_cast_a(&r1) && ray_cast_a(&r2) && yen_rnd(1000) >= 100;
    }
    const int32_t q = *g_yen.difficulty, less = late ? 10 : 0;
    if (back) {
        const float vx = xf32(input_fcos(an) * -0.7f), vz = xf32(input_fsin(an) * -0.7f);
        shove(a, vx, 0.0f, vz);
        ai_take_off(a, 0.15f);
        if (!late) x->unk_690 = 2;
        x->unk_694 = x->phase_was = 115 - q * 25;
        x->unk_680 = (5 - q) * 15 - less + yen_rnd(30);
        return;
    }
    const float vx = xf32(input_fcos(an) * 0.9f), vz = xf32(input_fsin(an) * 0.9f);
    shove(a, vx, 0.0f, vz);
    ai_take_off(a, 0.325f);
    const uint8_t strikes = !x->unk_680;
    if (strikes) chan_motion(&a->spr, 7, 0);
    steps(x, 2, 240 - q * 45);
    x->phase_was = x->unk_694;
    x->unk_680 = strikes ? (5 - q) * 60 - less + yen_rnd(30) : (240 - q * 45) / 2 + 60 - less - q * 15 + yen_rnd(30);
    x->timer = 0;
    x->timer2 = 1;
}

/* the event -1: 15 calls it fades, 30 it is gone, 30 on the way, 30 it comes back over at2 */
static void pounces(gplayer *a)
{
    gai *x = &a->ai;
    if (x->timer3 == 0 || x->timer3 == 75) {
        yen_rides(a, yen_fx(a, 304));
        gs_play_at(377, a->pos);
    }
    const uint32_t t = (uint32_t)++x->timer3;
    if (t < 15) a->alpha = xf32(fild_u32(15 - t) / 15.0);
    else if (t < 45) {
        a->alpha = 0.0f;
        a->vy = 0.0f;
    } else if (t < 75) {
        a->vy = 0.0f;
        float d[3] = { xf32((long double)x->at2[0] - a->pos[0]), 0.0f, xf32((long double)x->at2[2] - a->pos[2]) };
        vec3_normalize(d, d);
        for (int i = 0; i < 3; i++) d[i] = xf32((long double)d[i] * 0.1f);
        shove(a, d[0], d[1], d[2]);
    } else if (t < 105) {
        const float v = xf32(fild_u32(t) - 75.0);
        a->alpha = xf32((long double)v / 30.0);
        a->vy = 0.0f;
    } else {
        x->timer3 = 0;
        x->unk_690 = 0;
        a->alpha = 1.0f;
    }
}

void yen_leaper(gplayer *a, int32_t rec, uint8_t late)
{
    gai *x = &a->ai;
    yen_keep_out(a);
    memcpy(x->floor, a->pos, 12);
    if (a->unk_590) return;
    if (x->state == 0) {
        yen_start(a, rec, 1);
        a->flags16c &= 0xffefffffu;
        x->phase_was = 0;
    } else if (x->state == 1) ai_idle(a);
    else if (x->state == 3) x->timer2 = 0;
    else if (x->state == 2 && x->unk_690 != -1) {
        if (!x->unk_680) x->unk_690 = x->cnt3;
        else if (a->spr.id != 7 && x->unk_690 != 1) x->unk_690 = 2;
        if (!x->unk_690) {
            steps(x, 0x400, 60);
            x->cnt3 = 0x400;
            if ((yen_rnd(1000) < 500 && 4.0f < x->unk_6bc) || (yen_rnd(1000) < 600 && x->unk_6bc > 7.5f)) {
                steps(x, 2, 50);
                x->cnt3 = 2;
            }
        }
        if (5.5f > x->unk_6bc && yen_rnd(1000) < 200 && a->spr.id != 7 && a->on_ground == 1 && (uint32_t)(late ? x->unk_680 : x->phase_was) < 30) hops(a, late);
        if (x->unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 11.5f, 100, QUARTER)) yen_strike(a, 7, 1, late ? 38 : 45, 30, (late ? 50 : 60) - *g_yen.difficulty * 15);
    }
    if (a->on_ground == 1) x->timer2 = 0;
    if (x->timer2 && a->vy < 0.1f && a->spr.id != 4) {
        const float dx = random_range(-8.0f, 8.0f), dz = random_range(-8.0f, 8.0f);
        const float *p = g_ydmg.players[0]->pos;
        x->at2[0] = xf32((long double)dx + p[0]);
        x->at2[1] = a->pos[1];
        x->at2[2] = xf32((long double)p[2] + dz);
        x->unk_690 = -1;
        x->timer3 = 0;
        x->timer2 = 0;
    }
    if (a->spr.id != 7) x->timer = 0;
    else if (x->timer == a->spr.mark - 1) {                          /* a blade a mark */
        x->timer = a->spr.mark;
        float u = random_range(-2.0f, 2.0f);
        const float w = xf32(__builtin_fabsl(u));
        float v = random_range(-0.3f, 0.3f);
        const float h = xf32((2.0L - w) * 0.75 + 0.5);
        float d[3];
        d[0] = random_range(-0.2f, 0.2f);
        d[1] = random_range(0.1f, 0.3f);
        d[2] = -1.0f;
        vec3_normalize(d, d);
        turned(&u, &v, a->yaw);
        const float px = xf32((long double)a->pos[0] + u), py = xf32((long double)a->pos[1] + h), pz = xf32((long double)a->pos[2] + v);
        turned(&d[0], &d[2], a->yaw);
        xx_projectile(a, 2, 205, px, py, pz, d[0], d[1], d[2], 0.15f, 0.001f, 0.0f, 0.0f, 1.0f, 204, 1, late ? 1 : 30, late ? 0.11219974f : 2.984513f, 15.0f, 0.0f,
                      late ? 41.0f : 61.0f, 0.0f);
    }
    if (!late && x->phase_was) x->phase_was--;
    a->coll.flags = (a->coll.flags & ~4u) | 8u;
    if (x->unk_690 != -1) return;
    a->coll.flags = (a->coll.flags & ~8u) | 4u;
    pounces(a);
}
/* YSF_00470b20: state 73 */
void yen_ai73(gplayer *a) { yen_leaper(a, 70, 0); }

/* ---- the states 74, 83: it circles the player, leaps at him (phase 1), and stands against his swings ---- */
/* the player's motions: he strikes (the ones its guard answers) */
uint8_t yen_he_swings(int32_t m) { return m == 268 || m == 271 || m == 270 || m == 273; }

/* on its way through the air: braked where it would pass him while he is in the air or strikes, else drawn to him, at most 0.85 */
void yen_flies(gplayer *a, int32_t m)
{
    float *v = a->move_v;
    const float *to = a->ai.vec;
    const gplayer *p = g_ydmg.players[0];
    const float x = xf32((long double)to[0] - xf32((long double)v[0] * 40.0)), z = xf32((long double)to[2] - xf32((long double)v[2] * 40.0));
    const float d2 = xf32((long double)x * x + (long double)z * z);
    const uint8_t brake = d2 < 36.0f && (((uint32_t)m >= 262 && (uint32_t)m <= 265) || m == 269 || m == 272 || (!p->on_ground && p->vy > -0.1f));
    const float ahead[3] = { xf32((long double)v[0] * 20.0), xf32((long double)v[1] * 20.0), xf32((long double)v[2] * 20.0) };
    uint8_t past = xf32((long double)vec3_length(ahead) / vec3_length(to)) > 1.0f;
    if (!past) past = xf32(((long double)v[1] * to[1] + (long double)to[0] * v[0]) + (long double)v[2] * to[2]) < 0.0f;
    const float k = past == brake ? 0.125f : -0.125f;
    float n[3] = { to[0], 0.0f, to[2] };
    if (brake) {
        n[0] = xf32((long double)to[0] * -1.0);
        n[2] = xf32((long double)to[2] * -1.0);
    }
    vec3_normalize(n, n);
    const float l = vec3_length(v);
    for (int i = 0; i < 3; i++) {
        const float keep = xf32((long double)xf32((long double)v[i] * k) + 0.0), pull = xf32((long double)xf32((long double)l * n[i]) * (brake ? 0.15f : 0.1f));
        v[i] = xf32((long double)v[i] + xf32((long double)pull + keep));
    }
    if (brake || !(xf32(((long double)v[1] * v[1] + (long double)v[0] * v[0]) + (long double)v[2] * v[2]) > 0.7225f)) return;
    vec3_normalize(v, v);
    for (int i = 0; i < 3; i++) v[i] = xf32((long double)v[i] * 0.85f);
}

/* phase 0: turned to him, 100 */
void yen_circles(gplayer *a)
{
    steps(&a->ai, 2, 30);
    if (yen_faces(a, QUARTER)) a->ai.phase = 100;
}

/* phase 2, the step by which it keeps 5 to 6 from him: v; back against a wall: phase 0 */
void yen_keeps_off(gplayer *a, float dist, float *v)
{
    gai *x = &a->ai;
    v[0] = v[1] = v[2] = 0.0f;
    const uint8_t back = dist < 5.0f;
    if (!back && !(6.0f < dist)) return;
    x->unk_690 = 32;
    v[0] = back ? xf32((long double)x->vec[0] * -1.0) : x->vec[0];
    v[2] = back ? xf32((long double)x->vec[2] * -1.0) : x->vec[2];
    vec3_normalize(v, v);
    for (int i = 0; i < 3; i++) v[i] = xf32((long double)v[i] * 0.03f);
    if (back) {
        const float from[3] = { a->pos[0], xf32((long double)a->pos[1] + 1.0), a->pos[2] };
        const float d[3] = { xf32((long double)v[0] * 60.0), xf32((long double)v[1] * 60.0), xf32((long double)v[2] * 60.0) };
        gray r;
        ray_init(&r, from, d);
        if (ray_cast_a(&r)) x->phase = x->timer = 0;
    }
    for (int i = 0; i < 3; i++) v[i] = xf32((long double)v[i] + 0.0);
}

/* away from him by 0.6, up to half a radian aside, 0.17 up */
void yen_leaps_off(gplayer *a, float vx, float vz)
{
    float d[3] = { xf32((long double)vx * -1.0), -0.0f, xf32((long double)vz * -1.0) };
    vec3_normalize(d, d);
    for (int i = 0; i < 3; i++) d[i] = xf32((long double)d[i] * 0.6f);
    turned(&d[0], &d[2], random_range(-0.5f, 0.5f));
    shove(a, d[0], d[1], d[2]);
    ai_take_off(a, 0.17f);
}

static void phase_74(gplayer *a, int32_t m, float dist)
{
    gai *x = &a->ai;
    const float vx = x->vec[0], vz = x->vec[2];
    const int32_t q = *g_yen.difficulty;
    x->mv.base = 0.0f;
    steps(x, x->phase, 30);
    if (x->unk_680) {
        if (a->spr.id == 7) x->unk_690 = 1;
        return;
    }
    float v[3];
    yen_keeps_off(a, dist, v);
    for (int i = 0; i < 3; i++) a->push_v[i] = xf32((long double)a->push_v[i] + v[i]);
    const float up = xf32(__builtin_fabsl(x->vec[1]));
    enum { REST, GUARD, UP, NONE } what = NONE;
    if (up < 2.0f && (yen_he_swings(m) || 9.0f < dist)) what = yen_rnd(1000) < 60 && yen_he_swings(m) ? GUARD : REST;
    else if (6.0f > dist && (((uint32_t)m >= 256 && (uint32_t)m <= 264) || m == 269 || m == 272 || m == 274 || m == 267)) {
        if (m == 267 && 3.0f > dist && 3.0f < x->vec[1] && yen_rnd(1000) < 800) what = UP;
        else if (yen_rnd(1000) < 300) what = REST;
        else {
            yen_leaps_off(a, vx, vz);
            x->unk_680 = yen_rnd(30) - q * 15 + 55;
            chan_motion(&a->spr, 300, 0);
        }
    } else if (3.0f > dist && 3.0f < x->vec[1] && yen_rnd(1000) < 400) what = UP;
    else if ((yen_rnd(1000) < 60 && (m == 266 || m == 0 || m == 2 || m == 1 || g_ydmg.players[0]->spr.speed < 0.1f)) || 0.75f > dist)
        what = yen_rnd(1000) >= 300 ? GUARD : REST;
    if (what == GUARD) {
        x->unk_680 = yen_rnd(50) - q * 25 + 110;
        chan_motion(&a->spr, 7, 0);
    } else if (what == UP) {
        x->unk_680 = yen_rnd(30) - q * 30 + 95;
        chan_motion(&a->spr, 8, 0);
    } else if (what == REST) x->phase = x->timer = 0;
}

/* YSF_00471bb0: state 74 */
void yen_ai74(gplayer *a)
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
                const float vx = xf32(input_fcos(a->heading) * 0.8f), vz = xf32(input_fsin(a->heading) * 0.8f);
                shove(a, vx, 0.0f, vz);
            } else if ((uint32_t)a->spr.mark < 2 && !a->on_ground) yen_flies(a, m);
            if ((uint32_t)x->timer > 10 && a->on_ground && a->spr.id != 3) x->phase = 100;
        } else if (x->phase == 2) phase_74(a, m, dist);
        if (x->phase == 100) {
            if (!x->phase_was) {
                x->phase = 1;
                x->unk_680 = yen_rnd(30) + (3 - *g_yen.difficulty) * 30;
            } else x->phase = x->phase_was == 1 ? 2 : 0;
            x->timer = 0;
        }
        x->phase_was = x->phase;
        if (x->unk_6bc > 15.0f) ai_reset(a);
    } else if (x->state == 1) {
        ai_idle(a);
        x->turn0 = x->mv.base;
        x->phase = 0;
        x->phase_was = 0;
        yen_wakes(a, m);
        x->def0 = a->stats.def;
    } else if (x->state == 0) {
        yen_start(a, 71, 1);
        x->def0 = a->stats.def;
    }
    a->stats.def = x->def0;
    a->unk_470 = 0;
    if (a->spr.id != 7 || a->spr.mark != 1) return;
    if (yen_he_swings(m)) a->stats.def = 999.0f;
    a->unk_470 = 1;
}

/* idle: he strikes (270, 273) turned to it: it is awake at once */
void yen_wakes(gplayer *a, int32_t m)
{
    gai *x = &a->ai;
    if (m != 270 && m != 273) return;
    const float an = xf32(crt_atan2(-(long double)x->vec[2], -(long double)x->vec[0]));
    if (!(xf32(__builtin_fabsl(ang_delta(g_ydmg.players[0]->heading, an))) < QUARTER)) return;
    ai_reset2(a);
    a->heading = xf32(crt_atan2(x->vec[2], x->vec[0]));
}

/* ---- state 75: a hovering breather: a fan of ten jets (motion 8) near, its breath (7) ---- */
/* YSF_00472cd0: state 75 */
void yen_ai75(gplayer *a)
{
    gai *x = &a->ai;
    if (a->unk_590) return;
    if (x->state == 0) {
        yen_start(a, 72, 1);
        a->flags16c |= 0x2080040u;
        x->mv.base = 0.1f;
        x->mv.run = 2.0f;
        x->mv.turn = 0.05f;
        x->mv.walk = 1.0f;
        x->hv.off = 0.5f;
        x->hv.fall = 0.1f;
        x->hv.rise = 0.1f;
        x->turn0 = 0.05f;
    } else if (x->state == 1) {
        x->idle = x->phase == 0;
        ai_idle(a);
        ai_aim(a, 0);
        ai_face(a, x->dir, x->mv.turn);
        x->timer = 0;
    } else if (x->state == 2 && x->phase == 0) {
        if (!x->unk_690) steps(x, 2, 30);
        if (x->unk_6bc > 15.0f && a->spr.id != 7 && a->spr.id != 302) ai_reset(a);
        else if (9.0f > x->unk_6bc && a->spr.id != 7) {
            if (yen_ready(a) && yen_rnd(1000) < 90 && yen_faces(a, QUARTER)) {
                yen_strike(a, 7, 1, 100, 60, 30);
                x->timer = 1;
            }
        } else if (x->timer && 8.0f < x->unk_6bc && a->spr.id != 7) {
            yen_strike(a, 301, 1, 90, 20, 10);
            x->timer = 0;
            x->phase = 1;
        }
    } else if (x->state == 2) {
        if (!x->unk_690) {
            steps(x, 0x400, 30);
            if (yen_rnd(1000) < 150 && 10.0f < x->unk_6bc) steps(x, 2, 30);
        }
        if ((x->unk_6bc > 15.0f || (x->timer && 5.0f > x->unk_6bc && yen_rnd(1000) < 100)) && a->spr.id != 301 && a->spr.id != 8 && !x->unk_680) {
            yen_strike(a, 302, 1, 90, 20, 10);
            x->timer = 0;
            x->phase = 0;
        } else if (6.0f > x->unk_6bc && a->spr.id != 8 && yen_ready(a) && yen_rnd(1000) < 500 && yen_faces(a, QUARTER)) {
            yen_strike(a, 8, 1, 125, 60, 0);
            x->timer = 1;
            x->timer2 = 0;
        }
    }
    if (a->spr.id == 8 && a->spr.mark == 1) {
        static const float way[10] = { 80.0f, 70.0f, 50.0f, 30.0f, 10.0f, -10.0f, -30.0f, -50.0f, -70.0f, -80.0f }, at[3] = { 0.0f, 1.5f, -2.2f };
        const float rot[3] = { -0.3f, xf32((long double)way[x->timer2] * DEG), 0.0f };
        void *fx = fx_at(a, 321, s_zero, 0);
        if (fx) yfx_attach(fx, a->rot, at, rot, s_one, 1);
        a->spr.mark = 2;
        if ((uint32_t)x->timer2 < 9) x->timer2++;
    }
    if ((a->spr.id == 301 && a->spr.mark == 1) || (a->spr.id == 8 && a->spr.mark == 3)) chan_motion(&a->spr, 300, 0);
    x->mv.turn = x->turn0;
    if (a->spr.id != 7) return;
    if (a->spr.mark == 1) {
        static const float at[3] = { 0.0f, -0.1f, -1.5f };
        a->spr.mark = 2;
        void *fx = fx_at(a, 320, s_zero, 2);
        if (fx) yfx_attach(fx, a->rot, at, s_zero, s_one, 1);
    } else if (a->spr.mark == 3) x->unk_690 = 2;
    if (a->spr.mark) x->mv.turn = xf32((long double)x->turn0 * 0.45f);
}

/* ---- state 76: a caster out of reach: 300 calls of falling debris (its update: yen_rain) ---- */
/* YSF_00473730: state 76 */
void yen_ai76(gplayer *a)
{
    gai *x = &a->ai;
    if (a->unk_590) return;
    if (x->state == 0) {
        yen_start(a, 73, 1);
        a->flags16c |= HIGH;
    } else if (x->state == 1) ai_idle(a);
    else if (x->state == 2) {
        if (!x->unk_690) steps(x, 2, 10);
        if (x->unk_6bc > 15.0f) ai_reset(a);
        else if (a->spr.id != 7 && yen_ready(a) && (0.75f > x->unk_6bc || (10.0f > x->unk_6bc && yen_rnd(1000) < 90))) yen_strike(a, 7, 1, 300, 60, 120);
    }
    if (a->spr.id != 7 || a->spr.mark != 1) return;
    x->timer = 0;
    x->timer2 = yen_rnd(240) < 120 ? yen_rnd(240) : 120;             /* a macro's min: the dice twice */
    x->timer3 = 1;
    a->spr.mark = 2;
    static const float at[3] = { 0.0f, 2.5f, 0.0f };
    void *fx = fx_at(a, 162, s_zero, 1);
    if (fx) yfx_attach(fx, a->rot, at, NULL, NULL, 1);
    gs_play_at(279, a->pos);
}

/* after its body: a rock now and then, once in a cast over the player, else 2.5 to 9 around it where nothing is within 7.5 below */
void yen_rain(gplayer *a)
{
    gai *x = &a->ai;
    if (!x->timer3) return;
    if ((uint32_t)++x->timer >= (uint32_t)x->timer2) {
        float p[3];
        x->timer2 += yen_rnd(20) + 10;
        if (a->spr.mark == 2 && (uint32_t)yen_rnd(300) < (uint32_t)x->timer) {
            const float *q = g_ydmg.players[0]->pos;
            a->spr.mark = 3;
            p[0] = xf32((long double)q[0] + 0.0);
            p[1] = xf32((long double)q[1] + 15.0);
            p[2] = xf32((long double)q[2] + 0.0);
        } else {
            static const float down[3] = { 0.0f, -15.0f, 0.0f };
            for (int i = 0; i < 5; i++) {
                const float an = xf32((long double)yen_rnd(720) * 0x1.921fb6p+1 / 360.0), r = random_range(2.5f, 9.0f);
                const float dx = xf32(input_fcos(an) * r), dz = xf32(input_fsin(an) * r);
                p[0] = xf32((long double)a->pos[0] + dx);
                p[1] = xf32((long double)a->pos[1] + 15.0);
                p[2] = xf32((long double)a->pos[2] + dz);
                gray ray;
                ray_init(&ray, p, down);
                if (!ray_cast_a(&ray) || (long double)p[1] - ray.hit[1] > 7.5) break;
            }
        }
        xx_projectile(a, 2, 247, p[0], p[1], p[2], 0.0f, -1.0f, 0.0f, 0.25f, 0.0f, 0.0f, 0.0f, 1.0f, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    if ((uint32_t)x->timer < 300) return;
    x->timer3 = x->timer = x->timer2 = 0;
}

/* ---- state 77: it dives from its leap (motion 7: up to mark 2, then 3 on the ground), its sparks (87) under it ---- */
static void sparks_77(gplayer *a)
{
    const float at[3] = { xf32((long double)a->pos[0] + 0.0), xf32((long double)a->pos[1] - 5.0), xf32((long double)a->pos[2] + 0.0) };
    fx_at(a, 87, at, 1);
}

/* YSF_00473f00: state 77 */
void yen_ai77(gplayer *a)
{
    gai *x = &a->ai;
    if (a->unk_590) return;
    if (a->spr.id != 4 && a->spr.id != 315) x->timer = (x->timer + 1) & 255;
    else if ((uint32_t)x->timer % 10 == 0 || !(x->timer & 63)) x->timer++;
    if (x->state == 0) yen_start(a, 74, 0);
    else if (x->state == 1) ai_idle(a);
    else if (x->state == 2) {
        if (!x->unk_690) {
            steps(x, 0x400, yen_rnd(150) + 40);
            if (yen_rnd(1000) < 450) steps(x, 2, yen_rnd(450) + 60);
        }
        if (x->unk_6bc > 15.0f) ai_reset(a);
        else {
            uint8_t go = 0;
            if (5.15f > x->unk_6bc && a->spr.id != 7) go = yen_ready(a) && yen_faces(a, QUARTER);
            else if (g_ydmg.players[0] && g_ydmg.players[0]->spr.id == 3 && a->spr.id != 7 && yen_ready(a)) {
                go = yen_rnd(1000) < 80 && yen_faces(a, QUARTER);
                if (!go) x->unk_680 = 3;
            }
            if (go) {
                yen_strike(a, 7, 1, 120, 120, 70);
                x->phase = 0;
            }
        }
    }
    if (a->spr.id != 7) {
        if (x->phase) {
            x->phase = 0;
            a->spr.stop = -1;
        }
    } else if (x->phase == 0) {
        a->spr.stop = 2;
        x->phase = 1;
        x->timer2 = (int32_t)x->clock;
    } else if (x->phase == 1) {
        if (0.0f > a->vy) {
            mot_start(&a->spr, a, 2);
            a->spr.stop = 3;
            x->phase = 2;
            x->timer2 = (int32_t)(int64_t)(fild_u32(x->clock - (uint32_t)x->timer2) * 0.5 + fild_u32(x->clock));
        }
        if ((uint32_t)a->spr.frame > 2 && x->clock % 12 == 0) sparks_77(a);
    } else if (x->phase == 2) {
        if (x->clock % 12 == 0 && (uint32_t)x->timer2 > x->clock) sparks_77(a);
        if (a->on_ground) {
            mot_start(&a->spr, a, 3);
            a->spr.stop = -1;
            x->phase = 3;
        }
    }
    if (ai_step_ahead(a, 0.35f, 1.75f) && a->on_ground) yen_hop_up(a, 0.175f);
}

/* ---- state 78: a stomper: it curls up first (motion 1), its stomp (3) shakes the ground, its rush (7) goes on by the dice ---- */
/* YSF_00474720: state 78 */
void yen_ai78(gplayer *a)
{
    gai *x = &a->ai;
    if (a->unk_590) return;
    if (x->state == 0) yen_start(a, 75, 1);
    else if (x->state == 4) {
        yen_start(a, 75, 1);
        a->flags16c |= 0x1000000u;
        ai_reset2(a);
    } else if (x->state == 1) {
        ai_idle(a);
        x->timer = 0;
    } else if (x->state == 2) {
        if (!x->unk_690) {
            steps(x, 0x400, 30);
            if (x->timer && yen_rnd(1000) < 500 && 6.0f < x->unk_6bc) steps(x, 2, 30);
        }
        if (x->unk_6bc > 15.0f && a->on_ground && (x->unk_690 == 0x400 || x->unk_690 == 2)) ai_reset(a);
        if (!x->unk_680 && a->on_ground && x->timer) {
            const float d = x->unk_6bc;
            if (5.5f < d && d < 12.5f && yen_rnd(1000) < 100 && yen_faces(a, 0x1.921fb6p+0f)) {
                yen_strike(a, 7, 2, 185, 60, 60);
                x->timer3 = 0;
            } else if (d < 7.0f && x->unk_690 == 0x400 && yen_rnd(1000) < 100 && yen_faces(a, QUARTER)) yen_strike(a, 301, 1, 95, 60, 30);
            else if (d < 7.0f && x->unk_690 == 0x400 && yen_rnd(1000) < 100 && yen_faces(a, QUARTER)) yen_strike(a, 302, 1, 225, 60, 30);
            else if (9.0f > d && yen_rnd(1000) < 20) {
                yen_strike(a, 3, 1, 165, 60, 30);
                x->timer2 = 1;
            }
        }
    }
    if (a->spr.id == 3 && a->spr.mark == 3) {
        a->spr.mark = 4;
        const float at[3] = { xf32((long double)a->pos[0] + 0.0), xf32((long double)a->pos[1] - 0.3f), xf32((long double)a->pos[2] + 0.0) };
        fx_at(a, 249, at, 2);
        g_yen.shake[0] = 0.2f;
        g_yen.shake[1] = 0.2f;
        *g_yen.shake_t = 20;
        g_yen.shake[2] = 0.0f;
        gs_play_at(277, a->pos);
    }
    if (a->spr.id == 1) {
        if (a->spr.mark) {
            if (!x->timer) x->timer = 1;
        } else if (x->timer) mot_start(&a->spr, a, 1);
    }
    if (x->timer2) {
        if (a->spr.id != 3) x->timer2 = 0;
        else if (a->spr.mark == 1 && a->on_ground) ai_take_off(a, 0.4f);
    }
    if (a->spr.id != 7 || a->spr.mark != 2 || (uint32_t)yen_rnd(1000) <= (uint32_t)x->timer3 * 300u) return;
    chan_set(&a->spr, 7);
    steps(x, 2, 185);
    x->unk_680 = x->unk_694 + 60 + yen_rnd(60);
    x->timer3++;
    mot_start(&a->spr, a, 1);
}

/* YSF_00474fe0: state 79, a hovering one out of reach */
void yen_ai79(gplayer *a)
{
    gai *x = &a->ai;
    if (a->unk_590) return;
    if (x->state == 0) {
        yen_start(a, 76, 1);
        x->mv.turn = 0.075f;
        a->flags16c |= HIGH;
    } else if (x->state == 1) ai_idle(a);
    else if (x->state == 2) {
        if (!x->unk_690) steps(x, 2, 20);
        if (x->unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 5.5f, 90, QUARTER)) yen_strike(a, 7, 1, 105, 30, 30);
    }
}
