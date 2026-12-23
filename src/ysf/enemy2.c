/* ysf/enemy2.c — the AIs of states 18 .. 36 (kinds 0x1d .. 0x2f), see ysf/enemy.h. The AI blocks' spare fields (timer .. unk_730) are each kind's own. */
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
#include "rinput.h"
#include "ysf/actai.h"
#include "ysf/aistep.h"
#include "ysf/damage.h"
#include "ysf/effect.h"
#include "ysf/mesh.h"
#include "ysf/region.h"
#include <string.h>

#define QUARTER 0x1.921fb6p-1f                                       /* 45 degrees */
#define UNSEEN(p) ((p)->spr.id == 268 || (p)->spr.id == 271)         /* the player's motions that break a guard */
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static const float s_zero[3], s_one[3] = { 1.0f, 1.0f, 1.0f };

static void push(gplayer *a, float x, float z)
{
    a->push_v[0] = xf32((long double)x + a->push_v[0]);
    a->push_v[1] = xf32((long double)a->push_v[1] + 0.0f);
    a->push_v[2] = xf32((long double)z + a->push_v[2]);
}
static float along_x(const gplayer *a, long double k) { return xf32(input_fcos(a->heading) * k); }
static float along_z(const gplayer *a, long double k) { return xf32(input_fsin(a->heading) * k); }
static uint8_t reach(const gplayer *a, float range) { return a->ai.unk_6bc < range; }

/* YSF_00444b80: state 18, a guard: it blocks but when stunned or hit out of the bracelets' motions; walks up, strikes, now and then hops back from a player who moves */
void yen_ai18(gplayer *a)
{
    if (a->unk_590) return;
    const gplayer *p = g_ydmg.players[0];
    const int32_t seen = p->spr.id;
    a->unk_470 = a->ai.state != 3;
    if (a->ai.state == 0) {
        yen_start(a, 15, 1);
        a->ai.turn0 = a->stats.def;
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) yen_pick(a, 0x400, 30, 30, 70, 5.0f, 30, 30);
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 3.0f, 90, QUARTER)) yen_strike(a, 7, 1, 45, 15, 0);
        if (!a->ai.unk_680) {
            if (!a->ai.unk_694) {
                if (a->ai.unk_690 == 2) {
                    a->ai.unk_690 = 0x400;
                    a->ai.unk_694 = yen_rnd(30) + 30;
                } else if (yen_rnd(1000) < 70) {
                    a->ai.unk_690 = 2;
                    a->ai.unk_694 = yen_rnd(30) + 30;
                } else a->ai.unk_694 = 30;
                a->ai.unk_680 = 5;
            }
            p = g_ydmg.players[0];
            if (!((uint32_t)a->ai.unk_694 % 5u) && 6.0f > a->ai.unk_6bc && p->on_ground && p->vel[0] != 0.0f && p->vel[2] != 0.0f && yen_rnd(1000) < 50) {
                float d[3] = { xf32((long double)a->ai.vec[0] * -1.0f), 0.0f, xf32((long double)-1.0f * a->ai.vec[2]) };
                vec3_normalize(d, d);
                for (int i = 0; i < 3; i++) a->move_v[i] = xf32((long double)d[i] * 0.3f);
                a->vy = 0.15f;
                a->vy_prev = 0.15f;
                a->pos[1] = xf32((long double)a->pos[1] + 0.15f);
                a->on_ground = 0;
                a->spr.unk_ba = 1;
                a->ai.unk_680 = 30;
            }
        }
    }
    if (ai_step_ahead(a, 0.5f, 3.0f) && a->on_ground) yen_hop_up(a, 0.3f);
    if (seen == 268 || seen == 271) a->unk_470 = 0;
}

/* state 19's cloud: a projectile (kind 9) somewhere about it, let go at once: its hit volume dies, its effect takes the enemy's stats */
static void cloud(gplayer *a)
{
    a->ai.timer = yen_rnd(120);
    const float at0[3] = { a->pos[0], a->pos[1], a->pos[2] };
    float at[3];
    at[0] = xf32((long double)random_range(-1.5f, 1.5f) + at0[0]);
    at[1] = xf32((long double)random_range(-0.5f, 0.5f) + at0[1]);
    at[2] = xf32((long double)random_range(-1.5f, 1.5f) + at0[2]);
    xx_projectile(a, 9, 307, at[0], at[1], at[2], 0.0f, -1.0f, 0.0f, 0.09f, 0.0f, 0.0f, 0.0f, 1.0f, 0, 0, 0, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f);
    const gpool *q = &g_gobj.pool[GP_XX];
    void **live = q->live;
    for (uint32_t i = 0; i < q->n; i++) {
        uint8_t *o = live[i], *h = *(uint8_t **)(void *)(o + 0x160);
        if (*(uint16_t *)(void *)(o + 0x12) != 17 || *(int32_t *)(void *)(o + 0x164) != 9 || !h) continue;
        *(float *)(void *)(h + 0xe4) = a->stats.str;
        h[0x11] |= 2;
        *(uint32_t *)(void *)(h + 0xa0) &= ~0x80u;
        *(uint8_t **)(void *)(o + 0x160) = 0;
        const float k = xf32(random_range(1.1f, 2.3f));
        uint8_t *fx = *(uint8_t **)(void *)(o + 0x1c0);
        if (!fx) return;
        const float scale[3] = { k, k, k };
        yfx_place(fx, at, s_zero, scale);
        memcpy(fx + 0xd4, &a->stats, 60);
        return;
    }
}

static float gap2(const gplayer *a, const gplayer *p, uint8_t next)    /* to the player, now or a call on */
{
    float d[3];
    for (int i = 0; i < 3; i++) d[i] = next ? xf32((long double)xf32((long double)a->vel[i] + a->pos[i]) - p->pos[i]) : xf32((long double)a->pos[i] - p->pos[i]);
    return xf32((long double)d[2] * d[2] + ((long double)d[0] * d[0] + (long double)d[1] * d[1]));
}

/* YSF_004451a0: state 19, a flying swarm: clouds about it; it goes to points within 8 of the player (aim 4), by timer2 after him; strikes with a dash */
void yen_ai19(gplayer *a)
{
    yen_keep_out(a);
    memcpy(a->ai.floor, a->pos, 12);
    if (a->unk_590) return;
    if (a->ai.timer2 || a->spr.id == 7) {
        a->ai.timer2--;
        if (!(a->ai.clock % 60u) || (a->spr.id == 7 && !(a->ai.clock % 15u))) yen_fx(a, 196);
        if (!(a->ai.clock % (uint32_t)(a->ai.timer + 50)) || (a->spr.id == 7 && !(a->ai.clock % 10u))) cloud(a);
    }
    switch (a->ai.state) {
    case 0:
        yen_start(a, 16, 1);
        a->ai.turn0 = a->ai.hv.off;
        a->ai.def0 = a->ai.mv.turn;
        a->ai.unk_730 = a->ai.mv.run;
        memcpy(a->ai.floor, a->pos, 12);
        return;
    case 1:
        ai_idle(a);
        return;
    case 3:
        a->ai.timer3 = 0;
        a->ai.timer2 = 0;
        return;
    case 2: break;
    default: return;
    }
    const uint8_t near_ = 5.5f > a->ai.unk_6bc;
    a->ai.hv.off = near_ ? xf32((long double)a->ai.turn0 * 1.5f) : a->ai.turn0;
    a->ai.mv.turn = near_ ? xf32((long double)a->ai.def0 * 1.2f) : a->ai.def0;
    if (!a->ai.timer3 && yen_rnd(1000) < 50 && a->spr.id != 7) {
        a->ai.timer2 = yen_rnd(240) + 60;
        a->ai.timer3 = a->ai.timer2 + yen_rnd(360) + 60;
    } else if (a->ai.timer3) a->ai.timer3--;
    if (a->ai.timer2) {
        a->ai.aim = 0;
        if (a->ai.unk_690 == 2) a->ai.unk_690 = 0x400;
    } else a->ai.aim = 4;
    const float to[3] = { xf32((long double)a->pos[0] - a->ai.at2[0]), xf32((long double)a->pos[1] - a->ai.at2[1]), xf32((long double)a->pos[2] - a->ai.at2[2]) };
    if (vec3_length(to) < 2.0f) a->ai.unk_690 = 0;
    if (!a->ai.unk_690) {
        a->ai.unk_690 = 0x400;
        a->ai.aim = 4;
        a->ai.unk_694 = yen_rnd(120) + 60;
        float d2;
        do {
            memcpy(a->ai.at2, g_ydmg.players[0]->pos, 12);
            a->ai.at2[0] = xf32((long double)random_range(-8.0f, 8.0f) + a->ai.at2[0]);
            a->ai.at2[2] = xf32((long double)random_range(-8.0f, 8.0f) + a->ai.at2[2]);
            const long double dz = (long double)a->ai.at2[2] - a->pos[2], dx = (long double)a->ai.at2[0] - a->pos[0];
            d2 = xf32(dz * dz + dx * dx);
        } while (d2 < 2.0f);
        if (yen_rnd(1000) < 300 && 1.0f < a->ai.unk_6bc) {
            a->ai.unk_690 = 2;
            a->ai.unk_694 = yen_rnd(120) + 60;
        }
    }
    if (a->ai.unk_690 != 2) {
        if (8.0f < a->ai.unk_6bc) {                                    /* it nears him: on */
            const gplayer *p = g_ydmg.players[0];
            if (gap2(a, p, 1) < gap2(a, p, 0)) a->ai.unk_690 = 0x400;
        } else a->ai.unk_690 = 16;
    }
    if (a->ai.unk_6bc > 15.0f) ai_reset(a);
    else if (!a->ai.timer2 && (uint32_t)a->ai.timer3 < 150 && 8.0f > a->ai.unk_6bc && a->spr.id != 7 && yen_ready(a) && yen_rnd(1000) < 100 && yen_faces(a, QUARTER))
        yen_strike(a, 7, 1, 50, 15, 0);
    if (a->spr.id != 7 || a->spr.mark != 1) return;
    const float x = along_x(a, (long double)a->ai.unk_730 * 0.06f), z = along_z(a, (long double)a->ai.unk_730 * 0.06f);
    push(a, x, z);
    a->ai.aim = 1;
}

/* state 20's charge (motion 7's mark 2): walls ahead of its middle and its two sides; one with a surface shakes the view and ends it (timer 1) */
static void charge(gplayer *a)
{
    const float x = along_x(a, (long double)a->ai.mv.run * 0.075f), z = along_z(a, (long double)a->ai.mv.run * 0.075f);
    const float at[3] = { a->pos[0], xf32((long double)a->radius + 0.01f + a->pos[1]), a->pos[2] };
    push(a, x, z);
    float v[3];
    memcpy(v, a->push_v, 12);
    vec3_normalize(v, v);
    a->ai.timer = 0;
    gray r[3], q[3];
    ray_init(&r[0], at, v);
    const float an = xf32((long double)a->heading * 0.5 * 0x1.921fb6p+1f);
    for (int i = 0; i < 2; i++) {
        const long double k = i ? -0.5 : 0.5;
        const float c = xf32(input_fcos(an) * k), s = xf32(input_fsin(an) * k);
        const float p[3] = { xf32((long double)c + at[0]), xf32((long double)at[1] + 0.0f), xf32((long double)s + at[2]) };
        ray_init(&r[i + 1], p, v);
    }
    memcpy(q, r, sizeof q);
    for (int i = 0; i < 3; i++) {
        if (!ray_cast_a(&r[i])) continue;
        if (ray_cast_c(&q[i])) {
            a->ai.timer = 1;
            g_yen.shake[0] = 0.1f;
            *g_yen.shake_t = 15;
            g_yen.shake[1] = 0.1f;
            g_yen.shake[2] = 0.0f;
        } else a->ai.unk_694 = 46;
        break;
    }
    if ((uint32_t)a->ai.unk_694 >= 47 && !a->ai.timer) return;
    chan_motion(&a->spr, 8, 0);
    a->ai.unk_694 = 46;
    a->ai.unk_680 = a->ai.unk_694 + yen_rnd(20);
}

/* YSF_00445db0: state 20. It charges (motion 7: back, on, out by 8), not to be hurt in it but out of the bracelets' motions */
void yen_ai20(gplayer *a)
{
    yen_keep_out(a);
    memcpy(a->ai.floor, a->pos, 12);
    if (a->unk_590) return;
    const gplayer *p = g_ydmg.players[0];
    if (a->ai.state == 0) {
        yen_start(a, 17, 1);
        a->ai.turn0 = a->stats.def;
        memcpy(a->ai.floor, a->pos, 12);
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 3) a->ai.unk_680 = 0;
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690 && a->spr.id != 7 && a->spr.id != 8) yen_pick(a, 0x400, 30, 30, 70, 5.0f, 30, 30);
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (a->spr.id != 8 && yen_wants(a, 12.5f, 90, 0.31415927f)) {
            chan_motion(&a->spr, 7, 0);
            a->ai.unk_690 = 1;
            a->ai.unk_694 = yen_rnd(60) + 120;
            a->ai.unk_680 = a->ai.unk_694 + yen_rnd(20);
        }
        if (!a->ai.unk_680) a->ai.unk_680 = 5;
        if (a->spr.id == 7 || a->spr.id == 8) {
            const int32_t m = a->spr.mark;
            if (m == 2) charge(a);
            else if (m == 1 || m == 3 || m == 4) {
                const long double k = m == 1 || a->ai.timer ? (long double)-0.02f : m == 3 ? (long double)a->ai.mv.run * 0.025f : (long double)a->ai.mv.run * 0.005f;
                const float x = along_x(a, k), z = along_z(a, k);
                push(a, x, z);
            }
        }
    }
    if ((a->ai.state != 2 && a->spr.id == 7) || gentry_at(a->pos[0], a->pos[1], a->pos[2])) {
        a->ai.unk_694 = 0;
        chan_motion(&a->spr, 8, 0);
    }
    const uint8_t hard = a->ai.state == 2 && ((a->spr.id == 7 && a->spr.mark == 2) || (a->spr.id == 8 && (uint32_t)a->spr.mark < 4)) && !UNSEEN(p);
    a->unk_470 = hard;
    a->stats.def = hard ? 999.0f : a->ai.turn0;
    if (a->ai.state != 3 && a->spr.id == 315) chan_set(&a->spr, 2);
    if (ai_step_ahead(a, 0.25f, 2.5f) && a->on_ground) yen_hop_up(a, 0.25f);
}

/* YSF_00446970: state 21. It walks up and strikes; jumps over steps and over the others in its way */
void yen_ai21(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 0) yen_start(a, 18, 1);
    else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) yen_pick(a, 0x400, 60, 60, 70, 5.25f, 60, 60);
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (reach(a, 3.5f) && a->spr.id != 7) {
            if (yen_wants(a, 3.5f, 90, QUARTER)) yen_strike(a, 7, 1, 75, 30, 30);
        } else if (!a->ai.unk_680) a->ai.unk_680 = 5;
    }
    if (!a->on_ground) return;
    uint8_t over = 0;
    if (yen_rnd(1000) < 40 && (a->ai.unk_690 == 0x800 || a->ai.unk_690 == 0x400)) {
        const float n[3] = { xf32((long double)a->vel[0] + a->pos[0]), xf32((long double)a->vel[1] + a->pos[1]), xf32((long double)a->vel[2] + a->pos[2]) };
        const gpool *q = &g_gobj.pool[GP_ACTOR];
        for (uint32_t i = 0; i < q->n && !over; i++) {
            const gplayer *o = q->live[i];
            if (o == *g_yai.subject || o == a || o == g_ydmg.players[0] || 1.0f > o->stats.hp) continue;
            float d[3];
            for (int k = 0; k < 3; k++) d[k] = xf32((long double)xf32((long double)o->vel[k] + o->pos[k]) - n[k]);
            over = xf32(((long double)d[1] * d[1] + (long double)d[0] * d[0]) + (long double)d[2] * d[2]) < 1.0f;
        }
    }
    if (over) {
        const float x = along_x(a, 0.15f), z = along_z(a, 0.15f);
        a->move_v[0] = xf32((long double)a->move_v[0] + x);
        a->move_v[1] = xf32((long double)a->move_v[1] + 0.0f);
        a->move_v[2] = xf32((long double)a->move_v[2] + z);
    } else if (!ai_step_ahead(a, 0.25f, 3.0f)) return;
    yen_hop_up(a, 0.3f);
    gs_play_at(344, a->pos);
}

/* YSF_00446fb0: state 22. It stands and throws eight at a time in a ring (motion 7's mark 1), as far out as the target, every other ring turned by half a step */
void yen_ai22(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        yen_start(a, 19, 1);
        a->flags16c |= 0x2000040u;
        return;
    }
    if (a->ai.state == 1) {
        ai_idle(a);
        return;
    }
    if (a->ai.state != 2) return;
    if (!a->ai.unk_690) {
        a->ai.unk_690 = 1;
        a->ai.unk_694 = 0;
    }
    if (a->ai.unk_6bc > 15.0f) ai_reset(a);
    else if (reach(a, 10.0f) && a->spr.id != 7 && yen_ready(a) && (0.75f > a->ai.unk_6bc || yen_rnd(1000) < 70)) yen_strike(a, 7, 1, 75, 120, 60);
    if (!a->ai.unk_680) a->ai.unk_680 = 3;
    if (a->spr.mark != 1) return;
    float up = xf32((long double)a->ai.unk_6bc / 10.0f);
    if (1.0f < up) up = 0.7854f;
    float an = a->ai.timer ? 0.3926991f : 0.0f;
    if (++a->ai.timer == 2) a->ai.timer = 0;
    for (int i = 0; i < 8; i++) {
        const float at[3] = { a->pos[0], a->pos[1], a->pos[2] };
        const float s = xf32(input_fsin(up));
        const long double c = input_fcos(up);
        float vy = xf32(c + c), vx = xf32(input_fcos(an) * s), vz = xf32(input_fsin(an) * s);
        const float x = xf32((long double)random_range(-0.25f, 0.25f) + vx + at[0]);
        const float z = xf32((long double)random_range(-0.25f, 0.25f) + vz + at[2]);
        const float y = xf32((long double)random_range(-1.0f, 0.5f) + at[1]);
        vx = xf32((long double)random_range(-0.03f, 0.03f) + vx);
        vz = xf32((long double)random_range(-0.03f, 0.03f) + vz);
        vy = xf32((long double)random_range(-0.3f, 0.3f) + vy);
        xx_projectile(a, 1, 319, x, y, z, vx, vy, vz, 0.1f, 0.0f, 0.004f, 0.0f, 1.0f, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        an = xf32((long double)an + QUARTER);
    }
}

/* ---- what the later ones share ---- */
#define HALF_TURN 0x1.921fb6p+1f
static float flat_d(const gplayer *a)                                  /* to the target, x and z, by the table root */
{
    const float t = xf32((long double)a->ai.vec[2] * a->ai.vec[2] + (long double)a->ai.vec[0] * a->ai.vec[0]);
    return actor_sqrt(&t);
}
/* a place about the player: floor its offset, a random way, half the distance to him kept in 3 .. 6.5 */
static void about_him(gplayer *a)
{
    const float h = xf32((long double)a->ai.unk_6bc * 0.5);
    const float d = xf32(random_range(3.0f > h ? h : 3.0f, 6.5f > h ? 6.5f : h));
    const float an = xf32((long double)yen_rnd(360) * HALF_TURN / 180.0);
    a->ai.floor[0] = xf32(input_fcos(an) * d);
    a->ai.floor[1] = 0.0f;
    a->ai.floor[2] = xf32(input_fsin(an) * d);
}
static void to_him(gplayer *a)
{
    const gplayer *p = g_ydmg.players[0];
    for (int i = 0; i < 3; i++) a->ai.at2[i] = xf32((long double)p->pos[i] + a->ai.floor[i]);
}
static float over_ground(const gplayer *a) { return a->ground_y < a->ai.ground ? a->ai.ground : a->ground_y; }

/* YSF_004474d0: state 23, a slime that sinks: phase 1 it melts away (15 calls), 2 unseen it goes to a place about the player, 3 it rises; else it hops at him */
void yen_ai23(gplayer *a)
{
    if (a->unk_590) return;
    const gplayer *p;
    switch (a->ai.state) {
    case 0:
        yen_start(a, 20, 1);
        a->ai.turn0 = a->ai.mv.walk;
        a->ai.def0 = a->ai.mv.turn;
        break;
    case 1:
        a->ai.idle = 1;
        if (a->ai.phase == 1 || a->ai.phase == 2) {
            a->ai.unk_694 = a->ai.phase == 1 ? 15 - a->ai.unk_694 : 15;
            a->ai.phase = 3;
        } else if (a->ai.phase != 3) ai_idle(a);
        a->flags16c |= 0x2080040u;
        break;
    case 2:
        if (a->ai.phase == 1 || a->ai.phase == 3) {
            a->ai.unk_690 = 1;
            a->ai.timer = 0;
        } else if (a->ai.phase == 2) {
            a->ai.unk_690 = 32;
            a->ai.timer = 0;
            a->ai.aim = 4;
            a->ai.mv.walk = xf32((long double)a->ai.turn0 * 10.0);
            a->ai.mv.turn = xf32(10.0 * (long double)a->ai.def0);
            if (a->ai.unk_694) break;
            p = g_ydmg.players[0];
            if (xf32(__builtin_fabsl((long double)a->pos[1] - p->pos[1])) > 1.0f) {   /* the ground at the player's height, in his sight */
                static const float down[3] = { 0.0f, -3.0f, 0.0f };
                gray r;
                float at[3] = { a->pos[0], xf32((long double)0.5f + p->pos[1]), a->pos[2] };
                ray_init(&r, at, down);
                if (ray_cast_a(&r)) {
                    gray q;
                    p = g_ydmg.players[0];
                    const float d[3] = { xf32((long double)p->pos[0] - at[0]), xf32((long double)p->pos[1] - r.hit[1]), xf32((long double)p->pos[2] - at[2]) };
                    at[1] = xf32((long double)r.hit[1] + 0.1f);
                    ray_init(&q, at, d);
                    if (!ray_cast_a(&q)) a->pos[1] = at[1];
                }
            }
            a->ai.phase = 3;
            a->ai.unk_694 = 15;
            a->heading = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
            a->ai.aim = 0;
        } else if (!a->ai.unk_690) {
            a->ai.unk_690 = 2;
            if (!(4.5f > a->ai.unk_6bc) || a->ai.unk_680) break;
            a->ai.unk_690 = 0x800;
            a->ai.unk_694 = 90;
            a->ai.unk_680 = a->ai.unk_694 + yen_rnd(60);
            a->ai.aim = 1;
            a->ai.wait = 0;
            ai_face(a, a->ai.vec, xf32((long double)a->ai.mv.turn * 50.0));
            a->ai.timer2 = 0;
        } else {
            if (!a->on_ground) {                                       /* it falls half as fast */
                if (!a->ai.timer2) {
                    a->ai.timer2 = 1;
                    a->ai.unk_730 = a->vy;
                }
                a->vy = xf32((long double)a->vy - (long double)0.5f * ((long double)a->vy - a->ai.unk_730));
            }
            a->ai.unk_730 = a->vy;
            if (a->spr.id != 1 || (a->spr.mark & 7) != 1 || !a->on_ground) break;
            a->ai.unk_690 = 1;
            a->ai.aim = 0;
            a->ai.timer3 = 1;
        }
        break;
    case 3:
        if (a->ai.phase == 1 || a->ai.phase == 2) {
            a->ai.phase = 0;
            a->alpha = 1.0f;
        }
        a->spr.mark = 32;
        break;
    }
    if (((a->spr.mark & 7) == 2 && g_ydmg.players[0]->spr.id != 267) || 0.5f > a->alpha) a->flags16c |= 0x2080040u;
    else a->flags16c &= ~0x2080040u;
    if (a->ai.phase == 1) {
        a->alpha = xf32(fild_u32((uint32_t)a->ai.unk_694) / 15.0);
        if (!a->ai.unk_694) {
            a->ai.phase = 2;
            a->alpha = 0.0f;
            about_him(a);
            to_him(a);
            a->ai.unk_694 = yen_rnd(60) + 30;
            a->ai.unk_680 = yen_rnd(90) + 40;
        }
    } else if (a->ai.phase == 2) {
        to_him(a);
        a->ai.unk_680 = yen_rnd(90) + 40;
    } else if (a->ai.phase == 3) {
        if (a->ai.unk_694 == 15) {
            chan_motion(&a->spr, 2, 0);
            chan_motion(&a->spr, 2, 0);
        }
        a->alpha = xf32(1.0 - fild_u32((uint32_t)a->ai.unk_694) / 15.0);
        if (!a->ai.unk_694) {
            a->ai.phase = 0;
            a->ai.unk_680 = yen_rnd(90) + 40;
            a->alpha = 1.0f;
        }
    }
    if (a->ai.phase != 2) {
        a->ai.mv.walk = a->ai.turn0;
        a->ai.mv.turn = a->ai.def0;
    }
    const int32_t m = a->spr.mark;
    if (m & 0x20) a->shadow_size = 0.1f;
    else if (m & 0x18) a->shadow_size = xf32(fild_u32((uint32_t)(m & 8 ? 7 - a->spr.frame : a->spr.frame)) / 7.0 * 0.9f + 0.125);
    else a->shadow_size = 1.0f;
}

/* state 24's two spores, each way by chance, the second further: the projectile just made (kind 190, there, that way) gets its effect scaled */
static void spores(gplayer *a)
{
    for (int32_t i = 0; i < 2; i++) {
        const float turn = xf32((long double)random_range(-0.57f, 0.57f) * ((long double)i + 0.2f)), k = xf32(random_range(1.0f, 2.0f));
        const float at[3] = { xf32((long double)a->pos[0] + 0.0f), xf32((long double)xf32((long double)a->pos[1] - 1.0) + 0.0f), xf32((long double)0.0f + a->pos[2]) };
        const float an = xf32((long double)a->heading + turn);
        const float c = xf32(input_fcos(an)), s = xf32(input_fsin(an));
        xx_projectile(a, 2, 190, at[0], at[1], at[2], c, 0.0f, s, 0.001f, 0.0f, 0.0f, 1.5f, 1.1f, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        const gpool *q = &g_gobj.pool[GP_XX];
        for (uint32_t j = 0; j < q->n; j++) {
            const uint8_t *o = q->live[j];
            const float *p = (const float *)(const void *)(o + 0x16c), *d = (const float *)(const void *)(o + 0x178);
            if (*(const uint16_t *)(const void *)(o + 0x12) != 17 || *(const int32_t *)(const void *)(o + 0x168) != 190) continue;
            const float x = xf32((long double)p[0] - at[0]), y = xf32((long double)p[1] - at[1]), z = xf32((long double)p[2] - at[2]);
            if (!(xf32(((long double)y * y + (long double)x * x) + (long double)z * z) < 0.01f)) continue;
            if (!(xf32(((long double)c * d[0] + (long double)d[1] * 0.0f) + (long double)d[2] * s) > 0.95f)) continue;
            void *fx = *(void *const *)(const void *)(o + 0x1c0);
            const float scale[3] = { k, k, k };
            if (fx) yfx_place0(fx, scale);
            break;
        }
    }
}

/* state 24 below the ground (unk_690 -1): unseen to its place about the player, up a step where one is ahead; up again when its calls are out */
static void burrow(gplayer *a)
{
    a->ai.timer3 = 3;
    a->coll.flags &= ~0x80u;
    a->flags16c &= ~0x2000040u;
    if (a->spr.id != 302 || a->spr.frame) chan_set(&a->spr, 302);
    a->alpha = 0.0f;
    if (a->ai.unk_694) a->ai.unk_694--;
    if (!a->ai.unk_694 && a->on_ground) {
        a->ai.move = 0;
        a->ai.unk_690 = 0;
        a->alpha = 0.0f;
        a->flags16c |= 0x2000040u;
        a->ai.mv.run = 0.0f;
        a->ai.mv.base = 0.0f;
        a->ai.move = 0;
        chan_set(&a->spr, 301);
        chan_motion(&a->spr, 301, 0);
        return;
    }
    if (!a->on_ground && xf32(__builtin_fabsl((long double)a->ai.def0 - a->pos[1])) < 0.01f) {    /* it hangs: down */
        if ((uint32_t)++a->ai.cnt3 > 2) {
            a->ai.cnt3 = 0;
            a->pos[1] = xf32((long double)a->pos[1] - 1.0);
        }
    } else a->ai.cnt3 = 0;
    a->ai.def0 = a->pos[1];
    to_him(a);
    float d[3] = { xf32((long double)a->ai.at2[0] - a->pos[0]), 0.0f, xf32((long double)a->ai.at2[2] - a->pos[2]) };
    vec3_normalize(d, d);
    a->heading = xf32(crt_atan2(d[2], d[0]));
    a->ai.mv.run = 1.0f;
    a->ai.move = 2;
    a->ai.mv.base = 0.25f;
    ai_walk(a, 0, 0);
    const float up = yen_rnd(1000) < 300 ? 4.0f : 3.0f;
    const long double c = input_fcos(a->heading), s = input_fsin(a->heading);
    d[0] = xf32(c + c);
    d[1] = 0.0f;
    d[2] = xf32(s + s);
    float at[3];
    at[0] = xf32((long double)a->pos[0] - input_fcos(a->heading) * 0.1f);
    at[1] = xf32((long double)a->ground_y + 0.35f);
    at[2] = xf32((long double)a->pos[2] - input_fsin(a->heading) * 0.1f);
    gray r;
    ray_init(&r, at, d);
    if (!ray_cast_a(&r)) return;
    d[0] = along_x(a, 3.0);
    d[2] = along_z(a, 3.0);
    at[1] = xf32((long double)a->ground_y + 0.35f + up);
    ray_init(&r, at, d);
    if (ray_cast_a(&r)) return;
    const float v = xf32((long double)up * 0.1f);
    if (v > 0.0f && a->on_ground) yen_hop_up(a, v);
}

/* YSF_00447df0: state 24, a plant: it opens (motion 300) with the player near, shuts (301), spits two spores (7), now and then goes below the ground */
void yen_ai24(gplayer *a)
{
    if (a->unk_590) return;
    a->coll.flags |= 0x80u;
    a->alpha = 1.0f;
    a->flags16c |= 0x2000040u;
    a->ai.mv.run = 0.0f;
    a->ai.mv.base = 0.0f;
    a->ai.move = 0;
    if (a->ai.state == 0) {
        yen_start(a, 21, 1);
        chan_motion(&a->spr, 301, 0);
        chan_motion(&a->spr, 301, 0);
        a->ai.turn0 = a->shadow_size;
    } else if (a->ai.state == 1) {
        if (a->spr.id != 301) chan_motion(&a->spr, 301, 0);
        a->ai.idle = 2;
        ai_idle(a);
    } else if (a->ai.state == 2 && a->ai.unk_690 == -1) burrow(a);
    else if (a->ai.state == 2) {
        if (a->spr.id == 301 && !a->spr.frame && a->ai.timer3) {
            a->ai.unk_690 = -1;
            a->ai.unk_694 = yen_rnd(120) + 60;
            about_him(a);
            to_him(a);
        }
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 2;
            a->ai.unk_694 = 5;
            if (a->ai.timer3 == 3) {
                a->ai.timer3 = 0;
                chan_motion(&a->spr, 301, 0);
            }
        }
        if (reach(a, 7.5f) && (a->ai.unk_694 || a->ai.timer3 != 2 || yen_rnd(1000) >= 30)) {
            if (a->spr.id == 301 && !a->spr.frame) {
                chan_motion(&a->spr, 300, 0);
                a->ai.timer3 = 1;
                if (!yen_rnd(10)) a->ai.unk_680 = yen_rnd(90) * 2 + 60;
            }
        } else if (a->spr.id != 301 && a->spr.id != 300 && a->spr.id != 7) chan_motion(&a->spr, 301, 0);
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (a->spr.id == 2 && yen_ready(a) && (0.75f > a->ai.unk_6bc || (yen_rnd(1000) < 120 && reach(a, 7.0f))) && yen_faces(a, QUARTER)) {
            yen_strike(a, 7, 1, 60, 90, 30);
            a->ai.timer = 0;
            a->ai.timer3 = 2;
        }
    }
    const int32_t id = a->spr.id;
    uint8_t open = 1;
    if (id == 300 || id == 301 || id == 302) {
        a->shadow_size = xf32(fild_u32((uint32_t)a->spr.frame) * a->ai.turn0 / 7.0);
        open = a->spr.mark != 1;
    } else a->shadow_size = a->ai.turn0;
    a->coll.flags = open ? (a->coll.flags & ~4u) | 8u : (a->coll.flags & ~8u) | 4u;
    if (a->spr.id == 300) a->flags16c &= ~0x2000000u;
    if (a->spr.id == 7 && a->spr.mark == 1 && !a->ai.timer) {
        a->ai.timer = 1;
        spores(a);
    }
}

/* YSF_00448b30: state 25, a big flyer that drops an egg (effect 195, kept in `timer`; def0 its fall, unk_730 its way) */
void yen_ai25(gplayer *a)
{
    if (a->unk_590) return;
    const float d = flat_d(a);
    if (a->ai.state == 0) {
        yen_start(a, 22, 1);
        a->ai.turn0 = a->ai.hv.off;
    } else if (a->ai.state == 1) {
        a->ai.hv.off = 7.0f;
        ai_idle(a);
    } else if (a->ai.state == 2) {
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = yen_rnd(420) + 90;
            if (yen_rnd(1000) < 300 && a->ai.unk_6bc > 3.5f) {
                a->ai.unk_690 = 2;
                a->ai.unk_694 = yen_rnd(420) + 90;
            }
            a->ai.hv.off = 7.0f;
        }
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (!a->ai.timer2 && g_gobj.pool[GP_ACTOR].n < 40u && a->spr.id != 7 &&
                 (0.75f > a->ai.unk_6bc ? yen_ready(a) : 4.5f > d && yen_ready(a) && yen_rnd(1000) < 20) && yen_faces(a, QUARTER)) yen_strike(a, 7, 1, 90, 120, 0);
    }
    if (a->spr.id != 7 || a->spr.mark != 1) return;
    const float an = xf32((long double)a->yaw + HALF_TURN);
    const float c = xf32(input_fcos(an) * 1.2f), s = xf32(input_fsin(an) * 1.2f);
    const float at[3] = { xf32((long double)c + a->pos[0]), xf32((long double)a->pos[1] - 0.3f), xf32((long double)a->pos[2] + s) };
    uint8_t *fx = fx_spawn(195, at, s_zero, s_one, 0, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
    a->ai.unk_730 = xf32((long double)a->heading + HALF_TURN);
    if (!fx) return;
    a->ai.timer = (int32_t)(uintptr_t)fx;
    a->ai.def0 = -0.0098f;
    a->ai.timer2 = 132;
}

void yen_egg(gplayer *a)
{
    gray r;
    if (!a->ai.timer || !a->ai.timer2) return;
    uint8_t *fx = (uint8_t *)(uintptr_t)(uint32_t)a->ai.timer;
    float *p = (float *)(void *)(fx + 0x50);
    a->ai.timer2--;
    if (a->ai.def0 != 0.0f) {
        const float v = xf32((long double)a->ai.def0 - 0.0098f);
        a->ai.def0 = v;
        if (v < -0.98f) a->ai.def0 = -0.98f;
        const float d[3] = { xf32(input_fcos(a->ai.unk_730) * 0.1f), a->ai.def0, xf32(input_fsin(a->ai.unk_730) * 0.1f) };
        float n[3], to[3];
        vec3_normalize(n, d);
        for (int i = 0; i < 3; i++) n[i] = xf32((long double)n[i] * 0.5);
        for (int i = 0; i < 3; i++) to[i] = xf32((long double)n[i] + d[i]);
        ray_init(&r, p, to);
        if (ray_cast_c(&r)) {                                          /* down: it lies half above the ground */
            a->ai.def0 = 0.0f;
            p[0] = xf32((long double)r.hit[0] - n[0]);
            p[2] = xf32((long double)r.hit[2] - n[2]);
            p[1] = xf32((long double)r.hit[1] + 0.5);
        } else
            for (int i = 0; i < 3; i++) p[i] = xf32((long double)p[i] + d[i]);
    }
    if (a->ai.timer2 == 64) {                                          /* it hatches on flat ground */
        static const float down[3] = { 0.0f, -8.0f, 0.0f };
        const float at[3] = { p[0], xf32((long double)p[1] + 0.5), p[2] };
        gray q;
        float n[3];
        ray_init(&r, at, down);
        ray_init(&q, at, down);
        uint8_t flat = ray_cast_c(&r) && ray_cast_a(&q);
        if (flat) {
            vec3_normalize(n, r.n);
            flat = xf32(((long double)n[0] * 0.0f + n[1]) + (long double)0.0f * n[2]) > 0.25f;
        }
        if (flat) {
            vec3_normalize(n, q.n);
            flat = xf32(((long double)n[0] * 0.0f + n[1]) + (long double)0.0f * n[2]) > 0.25f;
        }
        if (flat) {
            const uint8_t odd = yen_rnd(2) != 0;
            uint32_t w[3];
            memcpy(w, p, 12);
            gplayer *c = yactor_spawn(odd ? 42 : 37, w[0], w[1], w[2], 0, (uint32_t)(a->stats.level - (odd ? 2 : 4)));
            if (c) {
                c->ai.state = 0;
                c->stats.exp = xf32((long double)c->stats.exp * 0.5);
                c->stats.gold = (int32_t)crt_ftol((long double)c->stats.gold * 0.25);
                gs_play_at(362, a->pos);
            }
        }
    }
    if (!a->ai.timer2) a->ai.timer = 0;
}

/* states 26 and 31, flyers that shoot (effect 199) when the target is not above: low over the ground, higher near it */
static float shooter_d(const gplayer *a, uint8_t *below)
{
    const float r = flat_d(a);
    const float far_ = (long double)a->pos[1] - a->ai.ground > 6.6f || 1.0f < a->ai.vec[1] ? 10000.0f : 0.0f;
    float n[3];
    memcpy(n, a->ai.vec, 12);
    const float d = xf32((long double)far_ + r);
    vec3_normalize(n, n);
    *below = !(xf32(((long double)n[0] * 0.0f + n[1]) + (long double)0.0f * n[2]) > -0.1f);
    return d;
}
static void shooter(gplayer *a, int32_t kind)
{
    uint8_t below;
    const float d = shooter_d(a, &below);
    if (a->ai.timer) a->ai.timer--;
    else if (yen_rnd(1000) < 100) {
        a->ai.timer2 = yen_rnd(2);
        a->ai.timer = yen_rnd(120) + 60;
    }
    if (a->ai.state == 0) {
        if (kind == 26) {
            yen_start(a, 23, 1);
            a->ai.hv.rise = 0.025f;
            a->ai.hv.fall = xf32((long double)a->ai.hv.fall + a->ai.hv.fall);
        } else {
            yen_start(a, 28, 1);
            a->ai.hv.rise = 0.035f;
            a->ai.hv.fall = 0.02f;
            a->ai.hv.off = 1.0f;
            a->unk_46f = 1;
        }
        a->ai.turn0 = a->ai.hv.rise;
        a->ai.def0 = a->ai.hv.fall;
    } else if (a->ai.state == 1) {
        ai_idle(a);
        a->ai.hv.off = a->ai.timer2 ? 3.5f : 1.0f;
    } else if (a->ai.state == 2) {
        a->ai.hv.off = (kind == 26 ? 6.0f > d : d < 5.0f || d < 7.0f) ? 3.5f : 1.0f;
        if (!a->ai.unk_690) yen_pick(a, 0x400, 90, 60, 90, 8.0f, 90, 30);
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (below && a->spr.id != 7 && d < 6.0f && yen_ready(a) && (d < 0.75f || yen_rnd(1000) < 120) && yen_faces(a, QUARTER)) yen_strike(a, 7, 1, 60, 80, 40);
        if (!a->ai.unk_680) a->ai.unk_680 = 2;
    }
    if (a->spr.id == 7 && a->spr.mark == 1) {
        float n[3];
        memcpy(n, a->ai.vec, 12);
        if (n[1] > -0.1f) n[1] = -0.1f;
        vec3_normalize(n, n);
        xx_projectile(a, 2, 199, a->pos[0], a->pos[1], a->pos[2], n[0], n[1], n[2], 0.01f, 0.0f, 0.0f, 0.0f, 1.0f, 0, 0, 0, 0.0f, 0.0f, 3.0f, 240.0f, 0.0f);
    }
    a->ai.hv.rise = a->ai.unk_690 == 1 ? 0.0f : a->ai.turn0;
    a->ai.hv.fall = a->ai.unk_690 == 1 ? 0.0f : a->ai.def0;
}
/* YSF_00449510: state 26 */
void yen_ai26(gplayer *a)
{
    if (!a->unk_590) shooter(a, 26);
}
/* YSF_0044b3b0: state 31 */
void yen_ai31(gplayer *a)
{
    if (!a->unk_590) shooter(a, 31);
}

/* YSF_00449bb0: state 27, what state 24's shell sets free: never on the ground, it keeps def0 away from the target, eased in and out, its height by hv.off */
void yen_ai27(gplayer *a)
{
    if (a->unk_590) return;
    a->ground_kind = 0;
    a->on_ground = 0;
    const float r = flat_d(a);
    if (a->ai.state && !a->ai.unk_680) a->coll.flags |= 0x80u;
    if (a->ai.state == 0) {
        yen_start(a, 24, 1);
        a->ai.turn0 = a->ai.hv.off;
        a->ai.def0 = xf32(random_range(4.0f, 6.0f));
        a->ai.unk_730 = a->ai.hv.rise;
        a->ai.unk_734 = a->ai.hv.fall;
        a->ai.hv.off = xf32((long double)random_range(1.0f, 4.5f) * a->ai.turn0);
        ai_reset2(a);
        a->ai.unk_680 = 60;
        a->coll.flags &= ~0x80u;
        return;
    }
    if (a->ai.state == 1) {
        ai_idle(a);
        return;
    }
    if (a->ai.state != 2) return;
    if (!a->ai.unk_694) {
        if (yen_rnd(1000) < 90) a->ai.hv.off = xf32((long double)random_range(1.0f, 4.5f) * a->ai.turn0);
        if (yen_rnd(1000) < 60) a->ai.def0 = xf32(random_range(4.0f, 6.0f));
    }
    if (a->spr.id != 7) {
        float x, z;
        if (a->ai.def0 < r) {
            const float t = xf32((long double)r - a->ai.def0);
            const long double q = (long double)t * t / 25.0, m = (long double)a->ai.mv.run * a->ai.mv.base;
            const float k = xf32(q < m ? q : m);
            x = along_x(a, k);
            z = along_z(a, k);
        } else {
            const float t = xf32((long double)a->ai.def0 - r);
            const long double q = (long double)t * t / 25.0, m = (long double)a->ai.mv.walk * a->ai.mv.base;
            const float k = xf32((long double)xf32((q < m ? q : m) * 0.5) * -1.0);
            const float an = xf32((long double)-0x1.921fb6p+0f - xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0])));
            x = xf32(input_fcos(an) * k);
            z = xf32(input_fsin(an) * k);
        }
        push(a, x, z);
        const float d = xf32((long double)a->ai.hv.off - a->pos[1] + over_ground(a));
        if (d > 0.0f) a->ai.hv.rise = xf32((long double)a->ai.unk_730 * (d < 1.0f ? 1.0f : d));
        else {
            const long double e = (long double)d * -1.0;
            a->ai.hv.fall = xf32((1.0 > e ? 1.0 : e) * a->ai.unk_730);
        }
    }
    if (!a->ai.unk_690) {
        a->ai.unk_690 = 2;
        a->ai.unk_694 = yen_rnd(30) + 60;
    }
    if (a->ai.unk_6bc > 15.0f) {
        ai_reset(a);
        return;
    }
    if (a->ai.unk_680) return;
    if (a->spr.id != 7 && (0.75f > a->ai.unk_6bc || (yen_rnd(1000) < 90 && reach(a, 6.5f))) && yen_faces(a, QUARTER)) yen_strike(a, 7, 1, 60, 180, 45);
    if (!a->ai.unk_680) a->ai.unk_680 = 6;
}

/* YSF_0044a250: state 28. It stands and shoots left and right (effect 168; motion 7's marks 1, 2), lower while it bows (mark 2, from 4 on) */
static void side_shot(gplayer *a, long double k)
{
    const float x = xf32(input_fsin(a->heading) * k), z = xf32(input_fcos(a->heading) * -k);
    const float at[3] = { xf32((long double)a->pos[0] + x), xf32((long double)a->pos[1] + 0.0f), xf32((long double)a->pos[2] + z) };
    const float c = xf32(input_fcos(a->heading)), s = xf32(input_fsin(a->heading));
    xx_projectile(a, 8, 168, at[0], at[1], at[2], c, 0.0f, s, 0.225f, 0.0f, 0.0f, 0.0f, 1.35f, 0, 0, 0, 0.0f, 12.0f, 8.0f, -0.0016f, 0.0f);
}
void yen_ai28(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        yen_start(a, 25, 1);
        a->ai.unk_730 = a->centre_h;
        a->ai.unk_734 = a->coll.h;
        a->flags16c |= 0x2000040u;
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (a->spr.id == 7) {
            if (a->spr.mark == 1 || a->spr.mark == 2) {
                if (!a->ai.timer) {
                    side_shot(a, -0.25);
                    a->ai.timer = 1;
                }
                if (a->spr.mark == 2 && a->ai.timer == 1) {
                    side_shot(a, 0.25);
                    a->ai.timer = 2;
                }
            } else a->ai.timer = 0;
        }
        a->ai.unk_690 = a->spr.id == 7 ? 1 : 2;
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 8.0f, 50, QUARTER)) yen_strike(a, 7, 1, 281, 90, 30);
    }
    if (a->spr.id == 7 && (uint32_t)a->spr.mark > 1 && a->spr.mark != 3) {
        a->flags16c |= 0x80000u;
        a->centre_h = xf32((long double)a->ai.unk_730 - 0.65f);
        a->coll.h = xf32((long double)a->ai.unk_734 * 0.25);
    } else {
        a->flags16c &= ~0x80000u;
        a->coll.h = a->ai.unk_734;
        a->centre_h = a->ai.unk_730;
    }
}

/* YSF_0044a8d0: state 29. It walks into the target (its hit every 5th call); harder to all but the player's motion 267 while it walks; stuck (aim 1) it turns to him */
void yen_ai29(gplayer *a)
{
    if (a->unk_590) return;
    if (a->spr.id == 1 && !(a->ai.clock % 5u)) {
        uint8_t hits = 1;
        if (g_ydmg.players[0]->spr.id == 267) {
            float n[3];
            memcpy(n, a->ai.vec, 12);
            vec3_normalize(n, n);
            hits = !(xf32(((long double)n[0] * 0.0f + n[1]) + (long double)0.0f * n[2]) > -0.5f);
        }
        if (hits) {
            int32_t d[13] = { 0, 0, 0, 0, 0, 0, 5, 42, 0, 0, 0, 0, 0 };
            const float f1 = 1.2f, f12 = 1.0f;
            memcpy(&d[1], &f1, 4);
            memcpy(&d[12], &f12, 4);
            mot_attack(0, a, d);
        }
    }
    if (2.5f > a->ai.unk_6bc && a->ai.unk_690 == 0x400) a->ai.timer++;
    else if (a->ai.timer) a->ai.timer--;
    float *res = (float *)(void *)a->stats.unk_18;                     /* its resistances */
    if (a->ai.state == 0) {
        yen_start(a, 26, 1);
        a->ai.turn0 = res[0];
        a->ai.def0 = res[1];
        a->ai.unk_730 = res[2];
        a->ai.unk_734 = res[3];
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 0x400;
            const int32_t n = yen_rnd(180);
            a->ai.aim = 0;
            a->ai.unk_694 = n + 120;
            if (yen_rnd(1000) < 100 || (uint32_t)a->ai.timer > 60) {
                a->ai.timer = 0;
                a->ai.unk_690 = yen_rnd(2) ? 2 : 16;
                a->ai.unk_694 = yen_rnd(180) + 60;
                a->ai.aim = 0;
            } else if (yen_rnd(1000) < 200) {
                a->ai.aim = 1;
                a->ai.unk_694 = yen_rnd(180) + 120;
            }
        }
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
    }
    if (a->ai.aim == 1) {
        const float dx = xf32((long double)a->pos[0] - a->ai.floor[0]), dz = xf32((long double)a->pos[2] - a->ai.floor[2]);
        if (xf32((long double)dz * dz + (long double)dx * dx) < 0.001f) {
            if ((uint32_t)a->ai.timer2 < 3) a->ai.timer2++;
        } else if (a->ai.timer2) a->ai.timer2--;
        memcpy(a->ai.floor, a->pos, 12);
        if ((uint32_t)a->ai.timer2 > 2) a->ai.aim = 0;
    } else a->ai.timer2 = 0;
    if (g_ydmg.players[0]->spr.id == 267 || a->spr.id == 4 || a->ai.state == 3) res[3] = a->ai.unk_734;
    else if (a->spr.id == 1) res[3] = 1.0f;
    else res[3] = xf32((1.0 - (long double)a->ai.unk_734) * 0.75 + a->ai.unk_734);
    const uint8_t walks = a->spr.id == 1;
    res[0] = walks ? 1.0f : a->ai.turn0;
    res[1] = walks ? 1.0f : a->ai.def0;
    res[2] = walks ? xf32((1.0 - (long double)a->ai.unk_730) * 0.5 + a->ai.unk_730) : a->ai.unk_730;
}

/* YSF_0044adf0: state 30. It walks up and strikes from the target's height, jumps up at steps of up to 4.5 */
void yen_ai30(gplayer *a)
{
    if (a->unk_590) return;
    const gplayer *p = g_ydmg.players[0];
    if (p->on_ground) a->ai.ground = p->ground_y;
    a->ai.mv.turn = a->ai.unk_690 == 2 ? xf32((long double)a->ai.turn0 + a->ai.turn0) : a->ai.turn0;
    if (a->ai.state == 0) {
        yen_start(a, 27, 1);
        a->ai.turn0 = a->ai.mv.turn;
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) yen_pick(a, 0x800, 100, 60, 100, 0.0f, 120, 120);
        const uint8_t level = __builtin_fabsl((long double)a->ai.ground - a->pos[1]) < 1.0;
        if (a->ai.unk_690 == 0x800 && 5.5f > a->ai.unk_6bc && level && a->on_ground) a->ai.unk_690 = 2;
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if ((0.75f > a->ai.unk_6bc || level) && yen_wants(a, 5.5f, 200, QUARTER)) yen_strike(a, 7, 1, 60, 30, 0);
    }
    if (a->ai.unk_690 != 0x800) return;
    float n = yen_rnd(1000) < 100 ? 4.5f : 2.5f;
    if (!ai_step_ahead(a, 0.35f, n)) return;
    if (yen_rnd(1000) < 300) n = 1.5f;
    const float v = n > 4.0f ? 0.35f : xf32((long double)0.1f * n);
    if (v > 0.0f && a->on_ground) yen_hop_up(a, v);
}

/* ---- states 32 and 34: a bomb and its twin, each turns into the other in motion 8 / 300 ---- */
static const float s_glow[3] = { 196.0f, 98.0f, 0.0f };
/* the motion's marks: 1 a puff, 2 this one ends, a kind `into` stands there */
static void turns_into(gplayer *a, int32_t into, float dy)
{
    if (a->spr.mark == 1) {
        fx_spawn(304, a->pos, s_zero, s_one, 0, 1, &a->stats, 0.0f, 0.0f, 0, 0, -1);
        a->spr.mark = 3;
    }
    if (a->spr.mark != 2) return;
    a->spr.mark = 4;
    actor_kill((gobj *)a);
    gplayer *c = yactor_child(a, into, 0.0f, dy, 0.0f, 0, 0);
    if (!c) return;
    c->heading = a->heading;
    chan_motion(&c->spr, 8, 0);
}
static void bomb_near(gplayer *a)                                      /* the nearest of its kind within 3.75 goes off after it */
{
    const gpool *q = &g_gobj.pool[GP_ACTOR];
    gplayer *best = 0;
    float d2 = 10000.0f;
    for (uint32_t i = 0; i < q->n; i++) {
        gplayer *o = q->live[i];
        if (o == a || o->kind != a->kind || !(1.0f <= o->stats.hp)) continue;
        const float x = xf32((long double)a->pos[0] - o->pos[0]), y = xf32((long double)a->pos[1] - o->pos[1]), z = xf32((long double)a->pos[2] - o->pos[2]);
        const float t = xf32(((long double)y * y + (long double)x * x) + (long double)z * z);
        if (!(t < 14.0625f) || d2 < t) continue;
        d2 = t;
        best = o;
    }
    if (!best) return;
    const uint32_t n = (uint32_t)yen_rnd(30) + 150u;
    if ((uint32_t)best->ai.timer >= n) return;
    best->ai.timer = (int32_t)n;
    best->ai.timer2 = 0;
    act_blend(best, s_glow, s_glow, 0.075f, 0);
}

/* YSF_0044ba80: state 32. Lit (timer) by the player within 5: it glows, stands from 120 calls on, blows up at 180; out if he is away for 30 before that */
void yen_ai32(gplayer *a)
{
    if (a->unk_590) return;
    const float d = flat_d(a);
    if (a->spr.id == 8) {
        turns_into(a, 45, 0.0f);
        return;
    }
    if (a->ai.state == 0) yen_start(a, 29, 1);
    else if (a->ai.state == 1) {
        ai_idle(a);
        a->ai.timer = 0;
        a->ai.timer2 = 0;
        a->flags16c |= 0x31c802u;
    } else if (a->ai.state == 2) {
        const uint8_t near_ = 5.0f > d;
        if (near_) random_u15();
        if (near_ && a->ai.timer) {
            a->ai.timer++;
            a->ai.timer2 = 0;
        } else if (!a->ai.timer) a->ai.timer2 = 0;
        else {
            a->ai.timer2++;
            a->ai.timer++;
            if ((uint32_t)a->ai.timer <= 120 && (uint32_t)a->ai.timer2 >= 30) {
                a->ai.timer = 0;
                a->ai.timer2 = 0;
            }
        }
        if (a->ai.timer && !((uint32_t)a->ai.timer % 60u)) act_blend(a, s_glow, s_glow, 0.075f, 0);
        if ((uint32_t)a->ai.timer > 120) {
            a->ai.unk_690 = 1;
            a->ai.unk_694 = yen_rnd(90) + 30;
        }
        if (a->ai.timer == 180) {
            static const float big[3] = { 1.5f, 1.5f, 1.5f };
            actor_kill((gobj *)a);
            fx_spawn(136, a->pos, s_zero, big, 0, 1, &a->stats, 10.0f, 1.0f, 2, 0, -1);
            gs_play_at(291, a->pos);
            bomb_near(a);
        }
        if (!a->ai.unk_690) {
            yen_pick(a, 0x800, 90, 30, 80, 0.0f, 90, 30);
            if (!a->ai.timer && 5.0f > d && yen_rnd(1000) < 60) {
                a->ai.timer = 1;
                act_blend(a, s_glow, s_glow, 0.075f, 0);
            }
        }
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
    }
    if (a->spr.id != 4) return;
    a->ai.unk_690 = 1;
    a->ai.unk_694 = 15;
}

/* YSF_0044cf10: state 34 */
void yen_ai34(gplayer *a)
{
    yen_keep_out(a);
    memcpy(a->ai.floor, a->pos, 12);
    if (a->unk_590) return;
    const float d = flat_d(a);
    if (a->spr.id == 300) {
        turns_into(a, 44, -1.0f);
        return;
    }
    if (a->ai.state == 0) {
        yen_start(a, 31, 1);
        a->ai.turn0 = a->stats.def;
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 4) {
        a->ai.turn0 = a->stats.def;
        if (a->spr.id != 8) a->ai.state = 0;
    } else if (a->ai.state == 2) {
        if (5.0f > d) random_u15();
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = 90;
            if (yen_rnd(1000) < 50 && 5.0f < a->ai.unk_6bc) {
                a->ai.unk_690 = 2;
                a->ai.unk_694 = yen_rnd(30) + 30;
            }
        }
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 6.0f, 100, QUARTER)) {
            chan_motion(&a->spr, 7, 0);
            a->ai.unk_690 = 1;
            a->ai.unk_694 = yen_rnd(30) + 135;
            a->ai.unk_680 = yen_rnd(60) + a->ai.unk_694;
        }
    }
    a->stats.def = a->ai.turn0;
    if (a->spr.id != 7) return;
    if (a->on_ground) ai_face(a, a->ai.vec, xf32((long double)a->ai.mv.turn * 3.0));
    if (a->spr.mark == 1) a->stats.def = xf32((long double)a->ai.turn0 * 1.1f);
}

/* YSF_0044c4a0 (ECX): state 33, a fire spirit: its flames by its motion; from Hard on it swoops (phase 1 down at the target, 2 strikes, 3 up again) */
void yen_ai33(gplayer *a)
{
    if (a->unk_590) return;
    const float d = flat_d(a);
    if (a->spr.id == 0 || a->spr.id == 1) {
        if (!(a->ai.clock % 30u)) yen_rides(a, yen_fx(a, 208));
    } else if (a->spr.id == 7 || a->spr.id == 300) {
        if (!(a->ai.clock % 10u)) yen_rides(a, yen_fx(a, 207));
    } else if (!(a->ai.clock % 50u) && a->spr.id != 8) yen_fx(a, 305);
    if (a->ai.state == 0) {
        yen_start(a, 30, 1);
        a->ai.hv.off = 5.5f;
        a->ai.turn0 = 5.5f;
        a->ai.def0 = a->ai.mv.run;
        a->ai.unk_730 = a->ai.hv.fall;
        a->ai.unk_734 = a->ai.hv.rise;
        a->ai.timer = 1;
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 4) {
        if (a->spr.id != 8) a->ai.state = 0;
    } else if (a->ai.state == 2) {
        if (!a->ai.unk_690) {
            a->ai.unk_690 = a->ai.phase ? 0x800 : 8.0f < a->ai.unk_6bc ? 16 : 0x400;
            a->ai.unk_694 = yen_rnd(20) + 10;
            if (!a->ai.phase && ((yen_rnd(1000) < 100 && 8.0f < d) || (yen_rnd(1000) < 200 && 1.5f > d))) {
                a->ai.unk_690 = 2;
                a->ai.unk_694 = yen_rnd(80) + 80;
                const int32_t n = yen_rnd(80);
                a->ai.unk_680 = yen_rnd(90) + n + 110;
            }
        }
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (*g_yen.difficulty >= 1 && d < 7.5f && a->spr.id != 7 && yen_ready(a) && yen_rnd(1000) < 70 && yen_faces(a, QUARTER)) {
            yen_strike(a, 300, 0x800, 90, 90, 30);
            a->ai.aim = 1;
            a->ai.phase = 1;
        }
    }
    if (a->spr.id == 4) {
        a->ai.phase = 0;
        a->ai.aim = 0;
        a->ai.unk_680 = 10;
        a->ai.unk_694 = 1;
    }
    if (a->ai.timer) {
        a->ai.hv.off = a->ai.turn0;
        a->ai.mv.run = a->ai.def0;
        a->ai.hv.fall = a->ai.unk_730;
        a->ai.hv.rise = a->ai.unk_734;
    }
    const float g = (uint32_t)a->ai.state <= 1 ? a->unk_434 : over_ground(a);
    if (a->ai.phase == 1) {
        a->ai.hv.fall = xf32((long double)a->ai.unk_730 * 6.0);
        a->ai.mv.run = xf32((long double)a->ai.def0 + a->ai.def0);
        a->ai.hv.off = 1.5f;
        if (a->ai.clock & 1u) {
            ai_aim(a, 0);
            ai_face(a, a->ai.dir, a->ai.mv.turn);
        }
        if ((long double)a->pos[1] - 0.5 < (long double)g + a->ai.hv.off) {
            if (!(a->ai.clock & 1u)) {
                ai_aim(a, 0);
                ai_face(a, a->ai.dir, a->ai.mv.turn);
            }
            if (5.0f > d && yen_faces(a, QUARTER)) {
                a->ai.phase = 2;
                chan_motion(&a->spr, 7, 0);
            }
        }
        if (a->ai.unk_694 != 1) return;
        a->ai.phase = 2;
        chan_motion(&a->spr, 7, 0);
    } else if (a->ai.phase == 2) {
        a->ai.mv.run = xf32((long double)a->ai.def0 + a->ai.def0);
        if (a->spr.id != 7) a->ai.phase = 3;
    } else if (a->ai.phase == 3) {
        a->ai.hv.rise = xf32((long double)a->ai.unk_734 * 6.0);
        a->ai.hv.off = a->ai.turn0;
        a->ai.mv.run = xf32((long double)a->ai.def0 + a->ai.def0);
        if (!((long double)a->pos[1] >= (long double)a->ai.turn0 + g)) return;
        a->ai.phase = 0;
        a->ai.unk_690 = 2;
        a->ai.aim = 0;
        const int32_t n = yen_rnd(80);
        a->ai.unk_680 = yen_rnd(90) + n + 110;
        a->ai.unk_694 = yen_rnd(80) + 80;
    }
}

/* YSF_0044d660: state 35, a knight: he guards (motion 6; hits6 the blows taken) against the player's attacks, answers with motion 300, then waits (vel[0], a count
 * here) before the next guard */
#define GUARD_WAIT(a) (*(int32_t *)(void *)&(a)->ai.vel[0])
static void guard_stand(gplayer *a)
{
    a->ai.unk_690 = 2;
    a->ai.unk_694 = 60;
    a->ai.unk_680 = 3;
}
static int32_t guard_blows(void)
{
    if (*g_yen.rush) return 1;
    if (!*g_yen.difficulty) return *g_yen.alone == 0 ? 3 : 1;
    return *g_yen.difficulty == 1 ? 5 : 999;
}
void yen_ai35(gplayer *a)
{
    if (a->unk_590) return;
    a->unk_470 = 0;
    if (a->ai.state == 0) {
        yen_start(a, 32, 1);
        a->flags16c &= ~0x100000u;
        if (*g_yen.alone) {
            a->flags16c |= 0x1000000u;
            ai_reset2(a);
        }
    } else if (a->ai.state == 1) {
        ai_idle(a);
        if (*g_yen.alone) {
            a->flags16c |= 0x1000000u;
            ai_reset2(a);
        }
    } else if (a->ai.state == 2) {
        if (!a->ai.hits6 || a->spr.id == 6) {
            const int32_t m = g_ydmg.players[0]->spr.id;
            if ((uint32_t)(m - 256) <= 18 && m != 265 && m != 267 && m != 266 && m != 268 && m != 271 && a->spr.id != 300 && !GUARD_WAIT(a) &&
                (5.0f > a->ai.unk_6bc || ((m == 270 || m == 273) && 9.5f > a->ai.unk_6bc)) && yen_faces(a, 0x1.921fb6p+0f)) {
                chan_motion(&a->spr, 6, 1);
                guard_stand(a);
            }
            if (a->spr.id == 6) {
                if (a->spr.mark == 1) a->unk_470 = 1;
                if ((uint32_t)a->ai.hits6 >= (uint32_t)guard_blows() || !a->ai.unk_694) {
                    chan_motion(&a->spr, 300, 0);
                    a->ai.unk_694 = 5;
                    a->ai.unk_680 = 2;
                    GUARD_WAIT(a) = g_yen.guard_wait[*g_yen.difficulty];
                }
            }
        }
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = yen_rnd(20) + 20;
            if (yen_rnd(1000) < 70 && 4.0f < a->ai.unk_6bc) {
                a->ai.unk_690 = 2;
                a->ai.unk_694 = yen_rnd(30) + 30;
            } else if (!GUARD_WAIT(a) && yen_rnd(1000) < 180 && yen_faces(a, 0x1.921fb6p+0f) && 9.5f > a->ai.unk_6bc) {
                chan_motion(&a->spr, 6, 0);
                if (a->spr.id == 6) guard_stand(a);
            }
        }
        if (a->ai.unk_6bc > 15.0f) {
            if (!*g_yen.alone) ai_reset(a);
        } else if (yen_wants(a, 4.5f, 90, QUARTER)) yen_strike(a, 7, 1, 65, 25, 0);
    }
    if (a->unk_470) {
        if ((a->touch & 4u) && !(a->touch & 2u)) {
            a->ai.hits6++;
            if (*g_yen.rush && (uint32_t)a->ai.hits6 < 3) a->ai.hits6 = 3;
        }
    } else if ((a->touch & 2u) || a->spr.id == 7) {
        const uint32_t most = (uint32_t)(3 - *g_yen.difficulty);
        if ((uint32_t)a->ai.hits6 > most) a->ai.hits6 = (int32_t)most;
        if (a->ai.hits6) a->ai.hits6--;
    }
    if (GUARD_WAIT(a)) GUARD_WAIT(a)--;
    if (a->touch & 2u) {
        yai_hit(a, 1.5f, 2.0f);
        gs_play_at(72, a->pos);
    }
    a->touch &= ~6u;
}

/* ---- state 36: a leaping beast ------------------------------------------------------------------------------------- */
/* in the air: its throw kept (k), `by` of its length added toward the target or away */
static void steer(gplayer *a, long double k, long double by, uint8_t away)
{
    float s[3], d[3];
    for (int i = 0; i < 3; i++) s[i] = xf32((long double)xf32((long double)a->move_v[i] * k) + 0.0f);
    d[0] = away ? xf32((long double)a->ai.vec[0] * -1.0) : a->ai.vec[0];
    d[1] = 0.0f;
    d[2] = away ? xf32(-1.0 * (long double)a->ai.vec[2]) : a->ai.vec[2];
    vec3_normalize(d, d);
    const float l = vec3_length(a->move_v);
    for (int i = 0; i < 3; i++) d[i] = xf32((long double)xf32((long double)l * d[i]) * by);
    for (int i = 0; i < 3; i++) s[i] = xf32((long double)d[i] + s[i]);
    for (int i = 0; i < 3; i++) a->move_v[i] = xf32((long double)a->move_v[i] + s[i]);
}
/* its next 20 calls go past the target, or it flies from it */
static uint8_t past(const gplayer *a)
{
    const float *v = a->move_v, *t = a->ai.vec;
    const float n[3] = { xf32((long double)v[0] * 20.0), xf32((long double)v[1] * 20.0), xf32((long double)20.0 * v[2]) };
    const float l = vec3_length(n);
    if (xf32((long double)l / vec3_length(t)) > 1.0f) return 1;
    return xf32(((long double)v[1] * t[1] + (long double)t[0] * v[0]) + (long double)v[2] * t[2]) < 0.0f;
}
static void leap(gplayer *a, int32_t m)                                /* phase 1 */
{
    a->ai.unk_690 = 2;
    a->ai.unk_694 = 30;
    if (a->ai.timer == 1) chan_motion(&a->spr, 3, 0);
    if (a->spr.mark == 1 && a->on_ground) {
        ai_take_off(a, 0.35f);
        const float x = along_x(a, 0.8f), z = along_z(a, 0.8f);
        a->move_v[0] = xf32((long double)a->move_v[0] + x);
        a->move_v[1] = xf32((long double)a->move_v[1] + 0.0f);
        a->move_v[2] = xf32((long double)z + a->move_v[2]);
    } else if ((uint32_t)a->spr.mark < 2 && !a->on_ground) {
        const gplayer *p = g_ydmg.players[0];
        const float mx = xf32((long double)a->move_v[0] * 40.0), mz = xf32((long double)40.0 * a->move_v[2]);
        const float x = xf32((long double)a->ai.vec[0] - mx), z = xf32((long double)a->ai.vec[2] - mz);
        if (xf32((long double)x * x + (long double)z * z) < 36.0f &&
            ((m >= 262 && m <= 265) || m == 269 || m == 272 || (!p->on_ground && p->vy > -0.1f))) steer(a, past(a) ? 0.125 : -0.125, 0.15f, 1);
        else {
            steer(a, past(a) ? -0.0625 : 0.0625, 0.05f, 0);
            float *v = a->move_v;
            if (xf32(((long double)v[1] * v[1] + (long double)v[0] * v[0]) + (long double)v[2] * v[2]) > 0.5625f) {
                vec3_normalize(v, v);
                for (int i = 0; i < 3; i++) v[i] = xf32((long double)v[i] * 0.75);
            }
        }
    }
    if ((uint32_t)a->ai.timer > 10 && a->on_ground && a->spr.id != 3) a->ai.phase = 100;
}
static void beast_again(gplayer *a)
{
    a->ai.phase = 0;
    a->ai.timer = 0;
}
static void prowl(gplayer *a, int32_t m, float d)                      /* phase 2: 5 .. 6 from the target; a leap back from his attacks, or a strike */
{
    a->ai.unk_690 = 2;
    a->ai.mv.base = 0.0f;
    a->ai.unk_694 = 30;
    if (a->ai.unk_680) return;
    float e[3] = { 0.0f, 0.0f, 0.0f };
    if (d < 5.0f || d > 6.0f) {
        const uint8_t back = d < 5.0f;
        a->ai.unk_690 = 32;
        float n[3] = { back ? xf32((long double)a->ai.vec[0] * -1.0) : a->ai.vec[0], 0.0f, back ? xf32(-1.0 * (long double)a->ai.vec[2]) : a->ai.vec[2] };
        vec3_normalize(n, n);
        for (int i = 0; i < 3; i++) {
            n[i] = xf32((long double)n[i] * 0.03f);
            e[i] = xf32((long double)n[i] + 0.0f);
        }
        if (back) {                                                    /* a wall behind it */
            gray r;
            const float at[3] = { a->pos[0], xf32((long double)a->pos[1] + 1.0), a->pos[2] };
            for (int i = 0; i < 3; i++) n[i] = xf32((long double)n[i] * 60.0);
            ray_init(&r, at, n);
            if (ray_cast_a(&r)) beast_again(a);
        }
    }
    for (int i = 0; i < 3; i++) a->push_v[i] = xf32((long double)e[i] + a->push_v[i]);
    if (__builtin_fabsl((long double)a->ai.vec[1]) < 2.0 && (m == 268 || m == 271 || m == 270 || m == 273 || 9.0f < d)) {
        beast_again(a);
        return;
    }
    if (6.0f > d && ((m >= 256 && m <= 264) || m == 269 || m == 272 || m == 274 || m == 267)) {
        if (yen_rnd(1000) < 300) {
            beast_again(a);
            return;
        }
        float n[3] = { xf32((long double)a->ai.vec[0] * -1.0), 0.0f, xf32(-1.0 * (long double)a->ai.vec[2]) };
        vec3_normalize(n, n);
        for (int i = 0; i < 3; i++) n[i] = xf32((long double)n[i] * 0.6f);
        const float x = n[0], z = n[2], an = xf32(random_range(-0.5f, 0.5f));
        const float sz = xf32(input_fsin(an) * z);
        n[0] = xf32(input_fcos(an) * x + sz);
        const float cz = xf32(input_fcos(an) * z);
        n[2] = xf32((long double)cz - input_fsin(an) * x);
        for (int i = 0; i < 3; i++) a->move_v[i] = xf32((long double)a->move_v[i] + n[i]);
        ai_take_off(a, 0.17f);
        a->ai.unk_680 = yen_rnd(30) + 60 - *g_yen.difficulty * 15;
        chan_motion(&a->spr, 300, 0);
        return;
    }
    if (!((yen_rnd(1000) < 60 && (m == 266 || m == 0 || m == 2 || m == 1 || g_ydmg.players[0]->spr.speed < 0.1f)) || 0.75f > d)) return;
    if (yen_rnd(1000) < 300) {
        beast_again(a);
        return;
    }
    a->ai.unk_680 = yen_rnd(50) + 120 - *g_yen.difficulty * 25;
    chan_motion(&a->spr, 7, 0);
}

/* YSF_0044ddc0: state 36. Phase 0 it turns to the target, 100 the next: 1 the leap (after a 0), 2 the prowl (after a 1), else 0 */
void yen_ai36(gplayer *a)
{
    yen_keep_out(a);
    memcpy(a->ai.floor, a->pos, 12);
    if (a->unk_590) return;
    const int32_t m = g_ydmg.players[0]->spr.id;
    const float flat[3] = { a->ai.vec[0], 0.0f, a->ai.vec[2] };
    const float d = vec3_length(flat);
    if (a->ai.state == 0) {
        yen_start(a, 33, 1);
        return;
    }
    if (a->ai.state == 1) {
        ai_idle(a);
        a->ai.turn0 = a->ai.mv.base;
        a->ai.phase = 0;
        a->ai.phase_was = 0;
        if (m != 270 && m != 273) return;
        const float an = xf32(crt_atan2(-a->ai.vec[2], -a->ai.vec[0]));
        if (!(xf32(__builtin_fabsl(ang_delta(g_ydmg.players[0]->heading, an))) < QUARTER)) return;
        ai_reset2(a);
        a->heading = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
        return;
    }
    if (a->ai.state != 2) return;
    a->ai.timer++;
    a->ai.mv.base = a->ai.turn0;
    if (a->ai.phase == 0) {
        a->ai.unk_690 = 2;
        a->ai.unk_694 = 30;
        if (yen_faces(a, QUARTER)) a->ai.phase = 100;
    } else if (a->ai.phase == 1) leap(a, m);
    else if (a->ai.phase == 2) prowl(a, m, d);
    if (a->ai.phase == 100) {
        if (!a->ai.phase_was) {
            a->ai.phase = 1;
            a->ai.unk_680 = yen_rnd(30) + 90 - *g_yen.difficulty * 30;
        } else a->ai.phase = a->ai.phase_was == 1 ? 2 : 0;
        a->ai.timer = 0;
    }
    a->ai.phase_was = a->ai.phase;
    if (a->ai.unk_6bc > 15.0f) ai_reset(a);
}
