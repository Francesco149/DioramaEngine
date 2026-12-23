/* ysf/enemy1.c — the AIs of states 4 .. 17 (kinds 0x0f .. 0x1c), see ysf/enemy.h. The AI blocks' spare fields (timer .. unk_730) are each kind's own. */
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
#include "ysf/damage.h"
#include "ysf/mesh.h"
#include <string.h>

#define QUARTER 0x1.921fb6p-1f                                       /* 45 degrees */
#define SIXTH 0x1.0c1524p+0f                                         /* 60 */
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static float u32f(int32_t v) { return xf32(fild_u32((uint32_t)v)); }

/* ---- state 4: it climbs the walls ---------------------------------------------------------------------------------- */
static void crawl_ray(gplayer *a, gray *r)                            /* what is over it */
{
    static const float up[3] = { 0.0f, 10.0f, 0.0f };
    ray_init(r, a->pos, up);
}
static float crawl_y(const gplayer *a) { return xf32(((long double)a->pos[2] + 2.825f) * -0.125 + ((long double)a->ai.turn0 - 0.5)); }
static void crawl_start(gplayer *a, const gray *r)
{
    a->ai.state = 999;
    a->ai.aim = 0;
    a->ai.unk_690 = 2;
    a->ai.unk_694 = 30;
    a->unk_46f = 1;
    ai_stop(a, 1);
    a->ai.turn0 = r->hit[1];
    a->ai.timer = 0;
}
static void crawl_end(gplayer *a)
{
    a->ai.state = 2;
    a->ai.unk_690 = 32;
    a->ai.aim = 0;
    a->ai.unk_694 = yen_rnd(10) + 10;
    a->unk_46f = 0;
    a->ai.timer = 0;
}
/* every 15th call: still a ceiling, its height */
static uint8_t crawl_holds(gplayer *a, gray *r, uint32_t clock)
{
    if (clock % 15) return 1;
    if (!ray_cast_a(r)) return 0;
    a->ai.turn0 = r->hit[1];
    return 1;
}

/* YSF_0043d600: state 4. On the ground it keeps near and by the dice jumps up under a ceiling (999: 30 calls up to it, 998: along it, 997: a strike) */
void yen_ai4(gplayer *a)
{
    gray r;
    yen_keep_out(a);
    memcpy(a->ai.floor, a->pos, 12);
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        yen_start(a, 1, 0);
        memcpy(a->ai.floor, a->pos, 12);
        return;
    case 1:
        ai_idle(a);
        crawl_ray(a, &r);
        if (a->ai.clock % 15u || yen_rnd(1000) >= 40 || !ray_cast_a(&r)) return;
        crawl_start(a, &r);
        return;
    case 2:
        if (!a->ai.unk_690) {
            crawl_ray(a, &r);
            if (a->ai.timer == 0x800 && yen_rnd(1000) < 100) {
                a->ai.aim = 3;
                a->ai.unk_690 = 2;
                a->ai.unk_694 = 60;
                chan_motion(&a->spr, 7, 0);
                a->ai.timer = 0;
            } else if (!(a->ai.clock % 15u) && yen_rnd(1000) < 40 && ray_cast_a(&r)) crawl_start(a, &r);
            else if (5.0f > a->ai.unk_6bc) {
                a->ai.aim = 3;
                a->ai.timer = 0x800;
                a->ai.unk_690 = 0x800;
                a->ai.unk_694 = yen_rnd(60) + 30;
            } else if (yen_rnd(1000) < 70 && 5.0f <= a->ai.unk_6bc) {
                a->ai.unk_690 = 2;
                a->ai.unk_694 = yen_rnd(45) + 30;
            } else {
                a->ai.aim = 0;
                a->ai.unk_690 = 32;
                a->ai.unk_694 = yen_rnd(10) + 10;
            }
        }
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        return;
    case 3:
        if (a->unk_46f) a->unk_46f = 0;
        return;
    case 997:
        if (a->spr.id == 2) chan_motion(&a->spr, 300, 0);
        if (!a->ai.unk_694) a->ai.state = 998;
        crawl_ray(a, &r);
        if (crawl_holds(a, &r, a->ai.tick)) a->pos[1] = crawl_y(a);
        if (a->spr.id != 300 && a->spr.id != 8) crawl_end(a);
        return;
    case 998:
        crawl_ray(a, &r);
        if (crawl_holds(a, &r, a->ai.clock)) a->pos[1] = crawl_y(a);
        if (0.5f > a->ai.vec[1]) ai_face(a, a->ai.vec, a->ai.mv.turn);
        if (!a->ai.unk_694) {
            if (0.5f > a->ai.vec[1] && yen_rnd(1000) < 150) {
                a->ai.timer++;
                a->ai.state = 997;
                a->ai.unk_694 = yen_rnd(75) + 60;
                chan_motion(&a->spr, 8, 0);
            } else {
                const uint32_t q = (uint32_t)yen_rnd(1000), lim = random_u15() % (uint32_t)((a->ai.timer + 1) * 50) + 20u;
                if (q < lim && a->ai.timer) crawl_end(a);
                else a->ai.unk_694 = yen_rnd(10) + 10;
            }
        }
        if (a->spr.id != 300 && a->spr.id != 8) crawl_end(a);
        return;
    case 999: {
        crawl_ray(a, &r);
        if (!crawl_holds(a, &r, a->ai.clock)) crawl_end(a);
        else if (a->ai.unk_694) {
            const int32_t id = a->spr.id;
            if ((uint32_t)a->ai.unk_694 < 15 && id != 300 && id != 315 && id != 5 && id != 4) chan_set(&a->spr, 300);
            const float n = u32f(a->ai.unk_694);
            a->pos[1] = xf32((((long double)a->ai.turn0 - a->pos[1] - 0.5) + ((long double)a->pos[2] + 2.825f) * -0.125) / n + a->pos[1]);
        } else a->ai.state = 998;
        if (a->spr.id == 315 || a->spr.id == 5 || a->spr.id == 4) crawl_end(a);
        return;
    }
    }
}

/* YSF_0043dff0: state 5. It walks up and strikes; hops over a step, and turns away where it gets stuck (its way of two calls by the time between
 * them, turn0 / def0 / unk_730; timer2 counts) */
void yen_ai5(gplayer *a)
{
    yen_keep_out(a);
    memcpy(a->ai.floor, a->pos, 12);
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        yen_start(a, 2, 0);
        memcpy(a->ai.floor, a->pos, 12);
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) yen_pick(a, 0x400, 20, 20, 70, 4.0f, 30, 30);
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 3.15f, 90, QUARTER)) yen_strike(a, 7, 1, 65, 25, 0);
    }
    if (ai_step_ahead(a, 0.25f, 1.5f) && a->on_ground) yen_hop_up(a, 0.15f);
    if (!(a->ai.timer & 1) && a->ai.move) {
        const float dx = xf32((long double)a->pos[0] - a->ai.turn0), dz = xf32((long double)a->pos[2] - a->ai.def0);
        float d = xf32((long double)dz * dz + (long double)dx * dx);
        if (1.0f > a->ai.unk_730) d = xf32((long double)d / a->ai.unk_730);
        if (0.0005f > d) {
            if ((uint32_t)a->ai.timer2 < 5) a->ai.timer2++;
        } else if (a->ai.timer2) a->ai.timer2--;
        a->ai.turn0 = a->pos[0];
        a->ai.def0 = a->pos[2];
        if ((uint32_t)a->ai.timer2 > 4 && yen_rnd(100) < 30) {
            a->ai.aim = 4;
            yen_turn_away(a, 1.2f);
            a->ai.timer = 20;
        }
    }
    if (a->ai.timer) {
        a->ai.timer--;
        a->ai.aim = a->ai.timer ? 4 : 0;
    }
    a->ai.unk_730 = 0.0f;
}

/* ---- state 6: a flyer ---------------------------------------------------------------------------------------------- */
static void fly_amp(gplayer *a) { a->ai.hv.amp = xf32((long double)(yen_rnd(30) - 25) / 100.0 + a->ai.def0); }
static void fly_height(gplayer *a, int32_t n)                          /* a new height, a new bob */
{
    a->ai.hv.off = xf32((long double)(yen_rnd(n) - 15) / 20.0 + a->ai.turn0);
    fly_amp(a);
}
static void fly_circle(gplayer *a)                                     /* it circles, to the side `timer` says */
{
    a->ai.unk_690 = -1;
    a->ai.timer = yen_rnd(2);
    ai_stop(a, 0);
    fly_height(a, 30);
}

/* YSF_0043e7a0: state 6. It comes near, circles 4 .. 4.4 about the target (pushed sideways, out or in, eased by timer3), strikes from there */
void yen_ai6(gplayer *a)
{
    yen_keep_out(a);
    memcpy(a->ai.floor, a->pos, 12);
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        yen_start(a, 3, 1);
        a->ai.turn0 = a->ai.hv.off;
        a->ai.def0 = a->ai.hv.amp;
        memcpy(a->ai.floor, a->pos, 12);
        return;
    }
    if (a->ai.state == 1) {
        ai_idle(a);
        return;
    }
    if (a->ai.state != 2) return;
    const uint8_t done = !a->ai.unk_680 && !a->ai.unk_694;
    if (done && a->ai.unk_690 == -1) a->ai.unk_690 = 0;
    if (!a->ai.unk_690) yen_pick(a, 0x400, 30, 30, 90, 4.5f, 30, 30);
    else if (done) fly_circle(a);
    if (a->ai.unk_690 == -1) {
        if (4.5f < a->ai.unk_6bc) {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = yen_rnd(30) + 30;
            fly_height(a, 50);
        } else {
            if ((uint32_t)a->ai.aim <= 4) ai_aim(a, a->ai.aim);
            ai_face(a, a->ai.dir, a->ai.timer2 ? xf32((long double)a->ai.mv.turn * 0.2f) : xf32((long double)a->ai.mv.turn + a->ai.mv.turn));
            if (a->unk_46f) ai_hover(a, 0);
            if (a->ai.timer2 && !--a->ai.timer2) a->ai.timer = yen_rnd(2);
            a->ai.move = 2;
            a->speed = a->push_k;
            const float run = a->ai.mv.run;
            if (a->ai.timer2) {
                if ((long double)run / 9.0 > a->push_k) a->speed = xf32((long double)run / 18.0 + a->push_k);
                a->push_k = xf32((long double)a->speed * 0.75);
            } else if ((long double)run * 0.5 > a->push_k) {
                a->speed = xf32((long double)run / 18.0 + a->push_k);
                a->push_k = xf32((long double)a->speed * 0.95f);
            }
            const float side = a->ai.timer ? xf32((long double)a->heading + 1.5) : xf32((long double)a->heading - 1.5);
            const float k = xf32((long double)a->push_k * a->ai.mv.base);
            float v[3] = { xf32(input_fcos(side) * k), 0.0f, xf32(input_fsin(side) * k) }, p[3] = { 0.0f, 0.0f, 0.0f };
            const uint8_t near_ = 4.0f > a->ai.unk_6bc;
            if (near_ || 4.4f < a->ai.unk_6bc) {                       /* back from it, or up to it */
                p[0] = near_ ? -a->ai.vec[0] : a->ai.vec[0];
                p[2] = near_ ? -a->ai.vec[2] : a->ai.vec[2];
                vec3_normalize(p, p);
                const float d = near_ ? xf32(4.0 - (long double)a->ai.unk_6bc) : xf32((long double)a->ai.unk_6bc - 4.4f);
                for (int i = 0; i < 3; i++) p[i] = xf32((long double)xf32((long double)d * p[i]) * 0.05f);
                if ((uint32_t)a->ai.timer3 < 30) a->ai.timer3++;
            } else if (a->ai.timer3) a->ai.timer3--;
            if (a->ai.timer3) {
                if (a->ai.timer2)
                    for (int i = 0; i < 3; i++) p[i] = xf32((long double)p[i] * 0.1f);
                const float t = xf32(fild_u32((uint32_t)a->ai.timer3) / 70.0), u = xf32(1.0 - (long double)t);
                for (int i = 0; i < 3; i++) v[i] = xf32((long double)xf32((long double)u * v[i]) + xf32((long double)t * p[i]));
            }
            for (int i = 0; i < 3; i++) a->push_v[i] = xf32((long double)a->push_v[i] + v[i]);
            a->speed = 0.0f;
        }
    } else if (4.0f > a->ai.unk_6bc) fly_circle(a);
    if (a->ai.unk_6bc > 15.0f) {
        a->ai.unk_690 = 2;
        ai_reset(a);
    } else if (a->spr.id != 7) {
        const uint8_t near_ = 0.75f > a->ai.unk_6bc;
        if (near_ || 9.25f > a->ai.unk_6bc) {
            if (a->ai.unk_680) return;
            if (a->on_ground == 1 && (near_ || yen_rnd(1000) < 90) && yen_faces(a, QUARTER)) {
                yen_strike(a, 7, -1, 80, 40, 60);
                a->ai.timer2 = a->ai.unk_694;
                ai_stop(a, 0);
                fly_height(a, 30);
            }
        }
    }
    if (!a->ai.unk_680) a->ai.unk_680 = yen_rnd(30);
}

/* YSF_0043f530: state 7. It walks up and strikes; its motion's mark 9 (hurt) or a stop splits it: a second one with half its HP, 24 actors at most */
void yen_ai7(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        yen_start(a, 4, 1);
        a->ai.turn0 = a->stats.hp;
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) yen_pick(a, 0x400, 30, 30, 250, 3.5f, 60, 20);
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 4.0f, 100, QUARTER)) yen_strike(a, 7, 1, 60, 60, 0);
    }
    const uint8_t stop = a->ai.state == 2 && a->ai.unk_690 == 2 && !a->ai.unk_680;
    if ((a->spr.mark != 9 && !stop) || a->ai.timer) {
        if (a->spr.mark == 10) a->ai.timer = 0;
        return;
    }
    if (a->spr.mark == 9) a->ai.timer = 1;
    if (a->ai.unk_690 == 2) a->ai.unk_680 = a->ai.unk_694;
    if (yen_rnd(1000) >= 100 || g_gobj.pool[GP_ACTOR].n >= 24) return;
    if (a->spr.mark != 9 || !((long double)a->ai.turn0 - a->stats.hp >= 10.0)) {
        if (a->ai.unk_690 != 2 || !(20.0f <= a->stats.hp)) return;
    }
    gplayer *c = yactor_child(a, 0x12, 0.0f, 0.0f, 0.0f, (uint32_t)a->stats.level, 0);
    if (!c) return;
    c->coll.flags = a->coll.flags;
    c->coll.mask = a->coll.mask;
    c->ai.state = 0;
    const float half = xf32((long double)a->stats.hp * 0.5);
    c->stats.hp = half;
    if (1.0f > half) c->stats.hp = 1.1f;
    const float rest = xf32((long double)a->stats.hp - (long double)a->stats.hp * 0.5);
    a->stats.hp = xf32((long double)a->stats.hp - (20.0f > rest ? 20.0f : rest));
    if (a->stats.hp < 1.0f) a->stats.hp = 1.1f;
}

/* the player's next place, as far as it (squared) */
static float next_d2(const gplayer *a)
{
    const gplayer *p = g_ydmg.players[0];
    const float x = xf32((long double)p->vel[0] + p->pos[0]), y = xf32((long double)p->vel[1] + p->pos[1]), z = xf32((long double)p->vel[2] + p->pos[2]);
    const float dx = xf32((long double)x - a->pos[0]), dy = xf32((long double)y - a->pos[1]), dz = xf32((long double)z - a->pos[2]);
    return xf32(((long double)dy * dy + (long double)dx * dx) + (long double)dz * dz);
}

/* YSF_0043fb30: state 8. It stands; the target near (now or by its next step) it snaps shut: motion 7 (its hit every 5th call of mark 1), 8 when the target
 * gets away */
void yen_ai8(gplayer *a)
{
    if (a->unk_590) return;
    if (a->spr.id == 7 && a->spr.mark == 1 && !(a->ai.clock % 5u)) {
        int32_t d[13] = { 1, 0, 0, 0, 0, 0, 5, 30, 0, 1, 0, 0, 0 };
        const float f1 = 2.3f, f4 = 0.1f, f5 = 0.2f, f12 = 1.7f;
        memcpy(&d[1], &f1, 4);
        memcpy(&d[4], &f4, 4);
        memcpy(&d[5], &f5, 4);
        memcpy(&d[12], &f12, 4);
        mot_attack(0, a, d);
    }
    if (a->ai.state == 0) {
        yen_start(a, 5, 1);
        return;
    }
    if (a->ai.state == 1) {
        ai_idle(a);
        return;
    }
    if (a->ai.state != 2) return;
    if (!a->ai.unk_690) {
        a->ai.unk_690 = 2;
        a->ai.unk_694 = 60;
    }
    if (a->ai.unk_6bc > 15.0f) ai_reset(a);
    else if (0.75f > a->ai.unk_6bc && a->spr.id != 7) {
        if (yen_ready(a) && yen_faces(a, 0x1.921fb6p+1f)) yen_strike(a, 7, 1, 40, 30, 0);
    } else if (a->ai.unk_6bc < 3.25f || next_d2(a) < 10.5625f) {
        if (a->spr.id != 7 && yen_ready(a) && yen_rnd(1000) < 100 && yen_faces(a, 0x1.921fb6p+1f)) yen_strike(a, 7, 1, 40, 30, 0);
    }
    if (a->spr.id != 7) return;
    a->ai.unk_694 = 12;
    a->ai.unk_680 = yen_rnd(30) + a->ai.unk_694;
    if (a->spr.mark == 1 && next_d2(a) > 10.5625f) chan_motion(&a->spr, 8, 0);
}

/* YSF_00440070: state 9. It walks up and strikes; jumps (motion 3) down a ledge, over a step or away from the player's bracelets (his motions 270, 273) */
void yen_ai9(gplayer *a)
{
    gray r;
    yen_keep_out(a);
    memcpy(a->ai.floor, a->pos, 12);
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        yen_start(a, 6, 0);
        a->ai.turn0 = a->ai.mv.base;
        a->ai.def0 = a->heading;
        a->ai.unk_730 = a->ai.mv.turn;
        memcpy(a->ai.floor, a->pos, 12);
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) yen_pick(a, 0x400, 20, 20, 70, 4.0f, 30, 30);
        if (!(a->ai.clock % 600u)) {                                   /* a wall between: it gives up */
            const float d[3] = { a->ai.vec[0], a->ai.vec[1], a->ai.vec[2] };
            ray_init(&r, a->pos, d);
            if (ray_cast_a(&r)) a->ai.unk_6bc = 16.0f;
        }
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 3.35f, 90, QUARTER)) yen_strike(a, 7, 1, 65, 25, 0);
    }
    if (a->ai.state != 3 && a->spr.id != 3) {
        if (a->on_ground) {
            const gplayer *p = g_ydmg.players[0];
            const uint8_t flee = a->ai.unk_6bc < 7.0f && (p->spr.id == 270 || p->spr.id == 273);
            int32_t jump = flee, step = !flee;
            if (a->ai.state == 2) {
                if (!flee && ai_probe(a, a->pos[0], a->pos[1], a->pos[2]) && -0.5f < a->ai.vec[1]) {
                    const float x = xf32(input_fcos(a->heading) * 2.5), z = xf32(input_fsin(a->heading) * 2.5);
                    jump = !ai_probe(a, xf32((long double)xf32((long double)x * 1.6f) + a->pos[0]), a->pos[1], xf32((long double)a->pos[2] + xf32((long double)z * 1.6f)))
                        || !ai_probe(a, xf32((long double)x + a->pos[0]), xf32((long double)a->pos[1] + 2.2f), xf32((long double)z + a->pos[2]));
                    step = !jump;
                } else if (2.0f < a->ai.vec[1] && g_ydmg.players[0]->on_ground) {
                    const float x = xf32(input_fcos(a->heading) * 2.5), z = xf32(input_fsin(a->heading) * 2.5);
                    if (!(a->ai.tick & 15)) {                          /* ground ahead, higher */
                        const float k = a->ai.move ? 1.0f : 1.5f;
                        const float fx = xf32((long double)a->pos[0] + x), fz = xf32((long double)a->pos[2] + z);
                        const float at[3] = { xf32(input_fcos(a->heading) * k + fx), xf32(2.5 + (long double)a->pos[1]), xf32(input_fsin(a->heading) * k + fz) };
                        static const float down[3] = { 0.0f, -1.5f, 0.0f };
                        ray_init(&r, at, down);
                        if (ray_cast_a(&r)) {
                            jump = 1;
                            step = 0;
                        }
                    }
                }
            }
            if (step) jump = ai_step_ahead(a, 0.4f, 3.0f) != 0;
            if (jump) {
                chan_motion(&a->spr, 3, 0);
                a->ai.def0 = a->heading;
            }
        } else if (a->ai.unk_690 == 2 || a->ai.unk_690 == 1) a->ai.unk_690 = 0x800;
    }
    if (a->spr.id != 3) {
        a->ai.mv.base = a->ai.turn0;
        a->ai.def0 = a->heading;
        a->ai.mv.turn = a->ai.unk_730;
        return;
    }
    if (a->spr.mark == 0) {
        a->ai.mv.base = 0.0f;
        a->ai.mv.turn = a->ai.unk_730;
        a->ai.def0 = a->heading;
    } else {
        a->ai.mv.base = a->ai.turn0;
        a->ai.mv.turn = 0.0f;
        a->heading = a->ai.def0;
    }
    if (!a->on_ground || a->spr.mark != 1) return;
    yen_hop_up(a, 0.3f);
    a->move_v[0] = xf32((long double)a->move_v[0] + xf32(input_fcos(a->heading) * 0.15f));
    a->move_v[1] = xf32((long double)a->move_v[1] + 0.0f);
    a->move_v[2] = xf32((long double)a->move_v[2] + xf32(input_fsin(a->heading) * 0.15f));
}

/* YSF_00440a20: state 10. A flyer, lower and quicker to turn within 5 */
void yen_ai10(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        yen_start(a, 7, 1);
        a->ai.turn0 = a->ai.hv.off;
        a->ai.def0 = a->ai.mv.turn;
        a->ai.unk_730 = a->ai.mv.base;
        return;
    }
    if (a->ai.state == 1) {
        ai_idle(a);
        return;
    }
    if (a->ai.state != 2) return;
    const uint8_t near_ = 5.0f > a->ai.unk_6bc;
    a->ai.hv.off = near_ ? xf32((long double)a->ai.turn0 * 0.7f) : a->ai.turn0;
    a->ai.mv.turn = near_ ? xf32((long double)a->ai.def0 * 1.75) : a->ai.def0;
    a->ai.mv.base = a->ai.unk_690 == 16 ? xf32(1.75 * (long double)a->ai.unk_730) : a->ai.unk_730;
    if (!a->ai.unk_690) yen_pick(a, near_ ? 0x400 : 16, 60, 45, 300, 4.5f, 60, 45);
    if (a->ai.unk_6bc > 15.0f) ai_reset(a);
    else if (0.75f > a->ai.unk_6bc && a->spr.id != 7 && yen_ready(a)) yen_strike(a, 7, 1, 70, 20, 0);
    if (2.75f > a->ai.unk_6bc && a->spr.id != 7 && yen_ready(a) && yen_rnd(1000) < 999) yen_strike(a, 7, 1, 70, 20, 0);
}

/* YSF_00440e60: state 11. Placed under a ceiling-less spot it waits unseen 8 above (unk_690 -1, phase 0), falls when the target passes below, appears; then as the
 * others */
void yen_ai11(gplayer *a)
{
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0: {
        yen_start(a, 8, 0);
        a->ai.mv.base = *g_yen.rush ? xf32((long double)a->ai.mv.base * 0.8f) : xf32((long double)g_yen.speed_by[*g_yen.difficulty] * a->ai.mv.base);
        static const float up[3] = { 0.0f, 9.0f, 0.0f };
        const float at[3] = { a->pos[0], a->pos[1], a->pos[2] };
        gray r;
        ray_init(&r, at, up);
        if (ray_cast_a(&r)) return;
        memcpy(a->ai.floor, a->pos, 12);
        a->ai.floor[1] = xf32((long double)a->ai.floor[1] + 8.0);
        memcpy(a->pos, a->ai.floor, 12);
        a->alpha = 0.0f;
        a->ai.state = 2;
        a->ai.unk_690 = -1;
        a->ai.phase = 0;
        a->unk_46f = 1;
        return;
    }
    case 1:
        ai_idle(a);
        return;
    case 3:
        if (a->ai.unk_690 != -1) return;
        a->alpha = 1.0f;
        a->ai.phase = 0;
        a->ai.unk_680 = yen_rnd(60) + 30;
        return;
    case 2: break;
    default: return;
    }
    if (a->ai.unk_690 == -1) {
        a->unk_46f = 1;
        a->ai.hv.fall = 0.0f;
        a->ai.hv.rise = 0.0f;
        if (a->ai.phase == 0) {
            const float *v = a->ai.vec;
            if (-2.0f > v[1] && xf32((long double)v[2] * v[2] + (long double)v[0] * v[0]) < 39.0625f) a->ai.phase = 1;
            memcpy(a->pos, a->ai.floor, 12);
            a->vy = 0.0f;
            memset(a->vel, 0, 12);
            return;
        }
        if (a->ai.phase != 1) return;
        a->unk_46f = 0;
        if (1.0f > a->alpha) a->alpha = xf32((long double)a->alpha + 0.05f);
        if (!(1.0f <= a->alpha)) return;
        a->alpha = 1.0f;
        a->ai.phase = 0;
        a->ai.unk_690 = 0;
        a->ai.unk_680 = yen_rnd(60) + 30;
        return;
    }
    if (!a->ai.unk_690) yen_pick(a, 0x400, 30, 30, 50, 6.25f, 30, 30);
    if (a->ai.unk_6bc > 15.0f) ai_reset(a);
    else if (yen_wants(a, 5.25f, 55, QUARTER)) yen_strike(a, 7, 1, 80, 60, 30);
    if (!a->ai.unk_680) a->ai.unk_680 = yen_rnd(10);
}

/* YSF_004414a0: state 12. It charges (motion 7, now and then 8): the turn first, then a run of turn0 times its speed, slowing by 0.85 a call */
void yen_ai12(gplayer *a)
{
    if (a->unk_590) return;
    a->spr.unk_bc = 1;
    if (a->ai.state == 0) {
        yen_start(a, 9, 0);
        a->flags16c |= 0x80000u;
        a->ai.turn0 = 0.0f;
        a->ai.def0 = a->ai.mv.run;
        a->ai.unk_730 = a->ai.mv.turn;
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) {
            if (yen_rnd(1000) < 100 && 10.0f < a->ai.unk_6bc) {
                a->ai.unk_690 = 2;
                a->ai.unk_694 = yen_rnd(50) + 50;
            } else {
                a->ai.unk_690 = 0x400;
                a->ai.unk_694 = yen_rnd(40) + 40;
            }
        }
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (a->ai.unk_6bc < 3.5f && a->spr.id != 7 && (yen_rnd(1000) < 100 || 0.75f > a->ai.unk_6bc) && yen_ready(a) && yen_faces(a, QUARTER)) {
            const uint8_t far_ = yen_rnd(1000) < 200;
            yen_strike(a, far_ ? 8 : 7, 1, far_ ? 240 : 90, 90, 0);
            a->ai.turn0 = far_ ? 9.0f : 6.0f;
        }
    }
    a->ai.mv.run = a->ai.def0;
    a->ai.aim = 0;
    a->ai.mv.turn = a->ai.unk_730;
    if (a->spr.id != 7 && a->spr.id != 8) return;
    if (a->spr.mark == 1) {
        a->ai.move = 2;
        a->ai.mv.run = xf32((long double)a->ai.def0 * a->ai.turn0);
        a->ai.aim = 1;
        a->ai.unk_690 = 0x800;
        a->ai.turn0 = xf32((long double)a->ai.turn0 * 0.85f);
        ai_walk(a, 0, 0);
    } else if (a->spr.mark == 0) {
        a->ai.mv.turn = a->spr.id == 8 ? xf32((long double)a->ai.unk_730 * 1.5) : xf32((long double)a->ai.unk_730 * 0.25);
        a->ai.turn0 = a->spr.id == 8 ? 12.0f : 6.0f;
        a->ai.unk_690 = 2;
    } else {
        a->ai.move = 0;
        a->ai.unk_690 = 1;
    }
}

/* YSF_00441950 (ECX): state 13, a burning flyer: its hit every 4th call, its flames (effect 170) every 64th, a trail of shots while it dives (motion 7,
 * unk_690 -1: unk_694 calls, 30 to aim) */
void yen_ai13(gplayer *a)
{
    if (a->unk_590) return;
    if (a->spr.id == 4) a->ai.timer3 = 5;
    if (a->ai.timer3) {
        a->ai.timer3--;
        return;
    }
    if (a->spr.id != 7 && a->spr.id != 4 && a->spr.id != 315 && !(a->ai.clock & 3u)) ai_attack(a, 2, 1.0f, 0.0f, 1.0f, 0.48f, 0.0f, 0.1f, 0.0f, 0, 0);
    if (!(a->ai.clock & 63u) && a->spr.id != 315 && a->spr.id != 4) yen_rides(a, yen_fx(a, 170));
    if (!(a->ai.clock % 20u) && a->spr.id == 7)
        xx_projectile(a, 1, 170, a->pos[0], a->pos[1], a->pos[2], a->vel[0], a->vel[1], a->vel[2], 0.35f, 0.0f, 0.0f, 0.0f, 1.0f, 0, 0, 0, 0.0f, 0.0f, 0.0f,
                           0.0f, 0.0f);
    if (a->ai.state == 0) {
        yen_start(a, 10, 1);
        a->ai.turn0 = a->ai.mv.run;
        return;
    }
    if (a->ai.state == 1) {
        ai_idle(a);
        if (a->ai.unk_694) return;
        a->ai.unk_694 = yen_rnd(300) + 120;
        a->ai.hv.off = random_range(0.5f, 3.5f);
        a->ai.mv.run = a->ai.turn0;
        return;
    }
    if (a->ai.state != 2) return;
    if (a->ai.unk_690 != -1) {
        a->ai.unk_690 = 32;
        a->ai.aim = 1;
        ai_idle(a);
        a->ai.mv.run = a->ai.turn0;
        if (!a->ai.unk_694) {
            a->ai.unk_694 = yen_rnd(300) + 120;
            a->ai.hv.off = random_range(0.5f, 3.5f);
            if (yen_rnd(1000) < 150) ai_face(a, a->ai.vec, a->ai.mv.turn);
        }
        if (!(6.0f > a->ai.unk_6bc) || a->spr.id == 7 || a->ai.unk_680) return;
        if (yen_rnd(1000) < 150 && yen_faces(a, QUARTER)) {
            chan_motion(&a->spr, 7, 0);
            a->ai.unk_694 = yen_rnd(180) + 90;
            a->ai.unk_680 = yen_rnd(25) + a->ai.unk_694;
            a->ai.unk_690 = -1;
            a->ai.timer2 = a->ai.unk_694;
        }
        if (!a->ai.unk_680) a->ai.unk_680 = 8;
        return;
    }
    if (!--a->ai.unk_694) {
        chan_set(&a->spr, 0);
        a->ai.unk_690 = 32;
    }
    a->ai.mv.run = xf32((long double)a->ai.turn0 * 0.1f * 3.0 + (long double)a->ai.mv.run * 0.9f);
    if (!((uint32_t)a->ai.unk_694 % 30u)) ai_aim(a, 0);
    if (a->ai.unk_694 & 1) ai_face(a, a->ai.dir, a->ai.mv.turn);
    a->ai.hv.off = 1.0f;
    ai_hover(a, 0);
    if ((uint32_t)(a->ai.timer2 - a->ai.unk_694) <= 30) return;
    a->ai.move = 2;
    ai_walk(a, 0, 0);
}

typedef struct yghost { int32_t rec, per_mille, ev, t; uint8_t turns; float lo, hi; } yghost;
/* YSF_004421d0, YSF_00456640 (state 54): state 14, a ghost. Phase 1: it fades out (60 calls, effect 304), 2: unseen it goes to a point about the player (floor: its offset), 3: it fades in;
 * else it walks up and strikes from 12.5, `timer` strikes let it vanish */
static void ghost(gplayer *a, const yghost *g)
{
    gray r;
    if (a->unk_590) return;
    const gplayer *p;
    switch (a->ai.state) {
    case 0:
        yen_start(a, g->rec, 1);
        a->ai.turn0 = a->ai.mv.run;
        a->ai.def0 = a->ai.mv.turn;
        break;
    case 1:
        if (a->ai.phase == 1) {
            a->ai.phase = 3;
            a->ai.unk_694 = 60 - a->ai.unk_694;
        } else if (a->ai.phase == 2) {
            a->ai.phase = 3;
            a->ai.unk_694 = 60;
        } else if (a->ai.phase != 3) ai_idle(a);
        a->ai.timer = 0;
        break;
    case 2:
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        if (a->ai.phase == 1 || a->ai.phase == 3) {
            a->ai.unk_690 = 1;
            a->ai.timer = 0;
        } else if (a->ai.phase == 2) {
            a->ai.unk_690 = 0x800;
            a->ai.timer = 0;
            a->ai.aim = 4;
            a->ai.mv.run = xf32((long double)a->ai.turn0 * 5.0);
            a->ai.mv.turn = xf32(5.0 * (long double)a->ai.def0);
            if (a->ai.unk_694) break;
            p = g_ydmg.players[0];
            if (__builtin_fabsl((long double)a->pos[1] - p->pos[1]) > 1.0) {      /* the ground at the player's height, in his sight */
                static const float down[3] = { 0.0f, -3.0f, 0.0f };
                float at[3] = { a->pos[0], xf32((long double)p->pos[1] + 0.5), a->pos[2] };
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
            a->ai.unk_694 = 60;
            a->heading = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
            a->ai.aim = 0;
        } else {
            a->ai.aim = 0;
            if (!a->ai.unk_690) yen_pick(a, 16, 30, 30, 70, 5.0f, 30, 30);
            if (yen_ready(a)) {
                if (((0.75f > a->ai.unk_6bc && a->spr.id != 7) || (a->ai.unk_6bc < 12.5f && a->spr.id != 7 && yen_rnd(1000) < g->per_mille)) && yen_faces(a, SIXTH)) {
                    chan_motion(&a->spr, 7, 0);
                    a->ai.unk_690 = g->ev;
                    a->ai.unk_694 = yen_rnd(30) + g->t;
                    a->ai.unk_680 = yen_rnd(20) + a->ai.unk_694;
                    a->ai.timer++;
                    if (g->turns) a->heading = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
                } else if (a->ai.timer && yen_rnd(1000) < g->per_mille) {
                    a->ai.unk_690 = 1;
                    a->ai.unk_694 = 60;
                    a->ai.phase = 1;
                    a->ai.timer = 0;
                    a->ai.unk_680 = 60;
                    if (g->turns) a->heading = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
                }
            }
            if (a->spr.id == 7) a->ai.unk_690 = g->ev;
        }
        break;
    case 3:
        if (a->ai.phase == 1 || a->ai.phase == 2) {
            a->ai.phase = 0;
            a->alpha = 1.0f;
        }
        break;
    }
    if (0.5f > a->alpha) a->coll.flags &= ~0x80u;
    else a->coll.flags |= 0x80u;
    if (a->ai.phase == 1) {
        if (a->ai.unk_694 == 60) {
            yen_rides(a, yen_fx(a, 304));
            gs_play_at(339, a->pos);
        }
        a->alpha = xf32(fild_u32((uint32_t)a->ai.unk_694) / 60.0);
        if (!a->ai.unk_694) {
            a->ai.phase = 2;
            a->alpha = 0.0f;
            const float h = xf32((long double)a->ai.unk_6bc * 0.5);
            const float d = xf32(random_range(g->lo > h ? h : g->lo, g->hi > h ? g->hi : h));
            const float an = xf32((long double)yen_rnd(360) * 0x1.921fb6p+1f / 180.0);
            a->ai.floor[0] = xf32(input_fcos(an) * d);
            a->ai.floor[1] = 0.0f;
            a->ai.floor[2] = xf32(input_fsin(an) * d);
            p = g_ydmg.players[0];
            for (int i = 0; i < 3; i++) a->ai.at2[i] = xf32((long double)p->pos[i] + a->ai.floor[i]);
            a->ai.unk_694 = yen_rnd(120) + 30;
        }
    } else if (a->ai.phase == 2) {
        p = g_ydmg.players[0];
        for (int i = 0; i < 3; i++) a->ai.at2[i] = xf32((long double)p->pos[i] + a->ai.floor[i]);
    } else if (a->ai.phase == 3) {
        if (a->ai.unk_694 == 60) {
            yen_rides(a, yen_fx(a, 304));
            gs_play_at(339, a->pos);
        }
        a->alpha = xf32(1.0 - fild_u32((uint32_t)a->ai.unk_694) / 60.0);
        if (!a->ai.unk_694) {
            a->ai.phase = 0;
            a->alpha = 1.0f;
        }
    }
    if (a->ai.phase == 2) return;
    a->ai.mv.run = a->ai.turn0;
    a->ai.mv.turn = a->ai.def0;
}
void yen_ai14(gplayer *a)
{
    static const yghost g = { 11, 90, 2, 110, 0, 3.5f, 5.5f };
    ghost(a, &g);
}
void yen_ai54(gplayer *a)
{
    static const yghost g = { 51, 80, 1, 95, 1, 4.0f, 7.5f };
    ghost(a, &g);
}

/* YSF_00442d40: state 15, a burning walker: its flames by `timer`, a trail of shots in the motions 7, 8; 8 near, 7 when the player swings (his motion 3) */
void yen_ai15(gplayer *a)
{
    if (a->unk_590) return;
    if (!(a->ai.timer & 63)) yen_rides(a, yen_fx(a, 170));
    if ((a->spr.id == 7 || a->spr.id == 8) && !((uint32_t)a->ai.timer % 10u))
        xx_projectile(a, 1, 170, a->pos[0], a->pos[1], a->pos[2], a->vel[0], a->vel[1], a->vel[2], 0.1f, 0.0f, 0.0f, 0.0f, 1.0f, 0, 0, 0, 0.0f, 0.0f, 0.0f,
                           0.0f, 0.0f);
    if (a->spr.id != 4 && a->spr.id != 315) a->ai.timer = (a->ai.timer + 1) & 255;
    else if (!((uint32_t)a->ai.timer % 10u) || !(a->ai.timer & 63)) a->ai.timer++;
    if (a->ai.state == 0) yen_start(a, 12, 0);
    else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = yen_rnd(150) + 40;
            if (yen_rnd(1000) < 450) {
                a->ai.unk_690 = 2;
                a->ai.unk_694 = yen_rnd(450) + 60;
            }
        }
        const gplayer *p = g_ydmg.players[0];
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (a->ai.unk_6bc < 3.15f && a->spr.id != 8) {
            if (yen_ready(a) && yen_faces(a, QUARTER)) yen_strike(a, 8, 1, 80, 95, 15);
        } else if (p && p->spr.id == 3 && a->spr.id != 7 && yen_ready(a)) {
            if (yen_rnd(1000) < 90 && yen_faces(a, QUARTER)) yen_strike(a, 7, 1, 80, 95, 15);
            else a->ai.unk_680 = 3;
        }
    }
    if (ai_step_ahead(a, 0.35f, 1.75f) && a->on_ground) yen_hop_up(a, 0.175f);
}

/* a guard's strike: rnd % 30 + 45 calls, the next rnd % 30 after it */
static void guard_strike(gplayer *a)
{
    chan_motion(&a->spr, 7, 0);
    a->ai.unk_690 = 1;
    a->ai.unk_694 = yen_rnd(30) + 45;
    a->ai.unk_680 = yen_rnd(30) + a->ai.unk_694;
}

void yen_reflect(gplayer *a, float reach, float r2, uint32_t first, uint32_t last)
{
    if (a->spr.id == 7 && a->spr.frame >= first && a->spr.frame <= last && !(a->ai.tick % 5u)) {
        const long double c = input_fcos(a->heading), s = input_fsin(a->heading);
        const float at[3] = { xf32((long double)a->pos[0] + xf32(c * reach)), a->pos[1], xf32((long double)a->pos[2] + xf32(s * reach)) };
        const gpool *q = &g_gobj.pool[GP_PARTICLE];
        for (int32_t i = 0; i < (int32_t)q->n; i++) {
            uint8_t *o = q->live[i];
            if (o[0x11] || !o[0x250]) continue;
            uint16_t id;
            memcpy(&id, *(uint8_t **)(void *)(o + 0x160) + 0x198, 2);
            if (id != 20 && id != 21) continue;
            const float *v = (const float *)(const void *)(o + 0x90);
            const float dx = xf32((long double)v[0] - at[0]), dy = xf32((long double)v[1] - at[1]), dz = xf32((long double)v[2] - at[2]);
            if (xf32(((long double)dy * dy + (long double)dx * dx) + (long double)dz * dz) < r2) yparticle_hit0(o, 1);
        }
    }
}

/* YSF_00443370: state 16. It walks up, backs off within 3 (timer 1: aim 3), strikes; the player's bracelets (motions 270, 273) face to face it answers at once, and its
 * strike's frames 3 .. 6 put out his effects 20, 21; turns away where it gets stuck */
void yen_ai16(gplayer *a)
{
    yen_keep_out(a);
    if (a->unk_590) {
        memcpy(a->ai.floor, a->pos, 12);
        return;
    }
    if (a->ai.state == 0) {
        yen_start(a, 13, 1);
        a->ai.turn0 = a->ai.mv.turn;
        a->ai.def0 = a->ai.mv.run;
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) yen_pick(a, 0x400, 45, 60, 60, 4.0f, 60, 30);
        if (a->spr.id != 7) {
            if (a->ai.unk_680) {
                a->ai.unk_690 = 1;
                a->ai.unk_694 = a->ai.unk_680;
            } else {
                if (!a->ai.cnt3 && 3.0f > a->ai.unk_6bc) {
                    a->ai.unk_690 = 0x800;
                    const int32_t n = yen_rnd(60);
                    a->ai.mv.turn = xf32((long double)a->ai.turn0 + a->ai.turn0);
                    a->ai.mv.run = xf32((long double)a->ai.def0 * 1.5);
                    a->ai.aim = 3;
                    a->ai.timer = 1;
                    a->ai.unk_694 = n + 15;
                    a->ai.cnt3 = yen_rnd(90) + 30;
                }
                if (a->ai.timer == 1 && (5.0f < a->ai.unk_6bc || !a->ai.unk_694)) {
                    random_u15();
                    a->ai.mv.turn = a->ai.turn0;
                    a->ai.mv.run = a->ai.def0;
                    a->ai.timer = 0;
                    a->ai.unk_690 = 2;
                    a->ai.unk_694 = yen_rnd(60) + 30;
                }
                if (a->ai.aim == 3 && a->ai.timer != 1) {
                    a->ai.aim = 0;
                    a->ai.mv.turn = a->ai.turn0;
                    a->ai.unk_690 = 2;
                    a->ai.mv.run = a->ai.def0;
                    a->ai.unk_694 = yen_rnd(60) + 30;
                }
            }
        }
        if (a->ai.timer == 1 && a->ai.aim != 3 && a->ai.aim != 4) a->ai.aim = 3;
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 5.5f, 80, QUARTER)) guard_strike(a);
        const gplayer *p = g_ydmg.players[0];
        if (a->spr.id != 7 && a->on_ground == 1 && p && (p->spr.id == 270 || p->spr.id == 273) && yen_faces(a, SIXTH)) {
            const float an = xf32(crt_atan2(-a->ai.vec[2], -a->ai.vec[0]));
            if (xf32(__builtin_fabsl(ang_delta(p->heading, an))) < SIXTH) {
                guard_strike(a);
                const int32_t w = a->ai.wait;
                a->ai.wait = 0;
                ai_face(a, a->ai.vec, xf32((long double)a->ai.mv.turn * 5.0));
                a->ai.wait = w;
            }
        }
    }
    yen_reflect(a, 2.0f, 4.0f, 3, 6);
    if (a->ai.cnt3) a->ai.cnt3--;
    if (a->ai.unk_690 != 1 && a->ai.unk_690 != 2 && !a->ai.unk_680) {
        const float dx = xf32((long double)a->pos[0] - a->ai.floor[0]), dz = xf32((long double)a->pos[2] - a->ai.floor[2]);
        if (xf32((long double)dz * dz + (long double)dx * dx) < 0.001f) {
            if ((uint32_t)a->ai.timer2 < 3) a->ai.timer2++;
        } else if (a->ai.timer2) a->ai.timer2--;
        if ((uint32_t)a->ai.timer2 > 2) {
            a->ai.aim = 4;
            yen_turn_away(a, yen_rnd(2) ? 1.2f : -1.2f);
            a->ai.timer3 = 20;
        }
    }
    if (a->ai.timer3) {
        a->ai.timer3--;
        a->ai.aim = a->ai.timer3 ? 4 : 0;
    }
    memcpy(a->ai.floor, a->pos, 12);
}

/* ---- state 17: a diving bird ---------------------------------------------------------------------------------------- */
static void bird_ease(gplayer *a)                                      /* its speed back to its own */
{
    a->ai.mv.run = a->spr.id == 7 ? xf32((long double)a->ai.turn0 * 0.1f + (long double)a->ai.mv.run * 0.9f)
                                  : xf32((long double)a->ai.turn0 * 0.05f + (long double)a->ai.mv.run * 0.95f);
}
static float bird_ground(const gplayer *a) { return a->ground_y < a->ai.ground ? a->ai.ground : a->ground_y; }
static void bird_again(gplayer *a)
{
    a->ai.unk_690 = 0;
    a->ai.phase = 0;
    a->ai.unk_680 = 120;
}

/* phases 2, 3: down at the target; its speed so that it is there as it is down */
static void bird_dive(gplayer *a)
{
    a->ai.unk_690 = -1;
    ai_aim(a, 2);
    ai_face(a, a->ai.dir, a->ai.mv.turn);
    const float y0 = a->pos[1];
    ai_hover(a, 0);
    const float dy = xf32((long double)a->pos[1] - y0);
    ai_walk(a, 0, 0);
    const gplayer *p = g_ydmg.players[0];
    float d[3], n[3];
    for (int i = 0; i < 3; i++) d[i] = xf32((long double)a->pos[i] - p->pos[i]);
    for (int i = 0; i < 3; i++) n[i] = xf32((long double)xf32((long double)xf32((long double)a->pos[i] + a->vel[i]) + (i == 1 ? dy : 0.0f)) - p->pos[i]);
    const float d2 = xf32((long double)d[2] * d[2] + ((long double)d[0] * d[0] + (long double)d[1] * d[1]));
    const float n2 = xf32((long double)n[2] * n[2] + ((long double)n[0] * n[0] + (long double)n[1] * n[1]));
    if (n2 < d2) {
        const float g = bird_ground(a);
        const float down = dy < -0x1.4f8b58p-17f ? xf32(((long double)a->pos[1] - ((long double)a->ai.hv.off + g)) / -(long double)dy) : 0.0f;
        const float v2 = xf32((long double)a->vel[2] * a->vel[2] + (long double)a->vel[0] * a->vel[0]);
        float there = 0.0f;
        if (v2 != 0.0f) {
            const float h2 = xf32((long double)d[2] * d[2] + (long double)d[0] * d[0]);
            const float l = actor_sqrt(&h2);
            there = xf32((long double)l / actor_sqrt(&v2));
        }
        const float t = xf32((long double)down * 0.9f);
        if (there < t) {
            const float r = xf32((long double)there / t);
            a->ai.mv.run = xf32((long double)(a->ai.phase != 2 && 0.85f > r ? 0.85f : r) * a->ai.mv.run);
        }
    } else bird_ease(a);
    if (a->ai.unk_6bc < 3.5f && a->spr.id != 7 && yen_faces(a, QUARTER)) chan_motion(&a->spr, 7, 0);
    if (!a->ai.unk_680) {
        const int32_t w = yen_rnd(30);
        bird_again(a);
        a->ai.wait = w + 30;
    }
    if (a->ai.phase == 2) a->ai.phase = 3;
}

/* YSF_00443f10 (ECX): state 17. Phase 0: about in the air; 1: up to 6.5, then it dives (2, 3); 4: up to 7, then motion 8 (5) and down like a stone (6): effect 313, the
 * view shaken, thrown back; 7: up again */
void yen_ai17(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        yen_start(a, 14, 1);
        a->unk_46f = 1;
        const float f = xf32(random_range(-1.0f, 2.5f));
        a->ai.state = 1;
        a->ai.phase = 0;
        a->ai.hv.off = xf32((long double)f + a->ai.hv.off);
        a->ai.turn0 = a->ai.mv.run;
        return;
    }
    if (a->ai.state == 1) {
        ai_idle(a);
        return;
    }
    if (a->ai.state != 2) return;
    switch (a->ai.phase) {
    case 0:
        if (!a->ai.unk_690) {
            memcpy(&a->ai.hv, *g_ydmg.kinds + 14 * 0x108 + 0xb0, 32);
            float h = xf32((long double)xf32(random_range(-0.5f, 1.0f)) + a->ai.hv.off);
            if (2.5f > h) h = 2.5f;
            a->ai.hv.off = h < 5.5f ? h : 5.5f;
            const uint8_t rest = yen_rnd(50) < 30 && !a->ai.wait;
            a->unk_46f = 1;
            a->ai.unk_690 = 32;
            const int32_t n = yen_rnd(8);
            a->ai.unk_694 = n + 7;
            if (rest) a->ai.wait = n + 8;
        }
        if (!a->ai.unk_680) {
            const uint8_t dive = yen_rnd(1000) < 100 && yen_faces(a, QUARTER);
            if (dive || (yen_rnd(1000) < 80 && yen_faces(a, QUARTER))) {
                a->unk_46f = 1;
                a->ai.phase = dive ? a->ai.phase + 1 : 4;
                a->ai.hv.off = dive ? 6.5f : 7.0f;
                a->ai.unk_694 = 0;
                a->ai.hv.fall = dive ? 0.165f : 0.305f;
                a->ai.hv.rise = 0.05f;
            } else a->ai.unk_680 = yen_rnd(30) + 15;
        }
        bird_ease(a);
        break;
    case 1: case 4:
        a->ai.unk_690 = -1;
        ai_aim(a, 2);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
        ai_hover(a, 0);
        ai_stop(a, 0);
        if ((long double)a->ai.hv.off - 1.0 < (long double)a->pos[1] - a->ground_y) {
            if (a->ai.phase == 1) {
                a->ai.unk_680 = 50;
                a->ai.hv.off = 1.85f;
                a->ai.phase = 2;
            } else if (a->ai.phase == 4) {
                a->ai.phase = 5;
                chan_motion(&a->spr, 8, 0);
                const float g = bird_ground(a), t = xf32(((long double)a->pos[1] - g) / a->ai.hv.fall);
                const gplayer *p = g_ydmg.players[0];
                const float d[3] = { xf32((long double)a->pos[0] - p->pos[0]), xf32((long double)a->pos[1] - p->pos[1]), xf32((long double)a->pos[2] - p->pos[2]) };
                a->ai.mv.run = xf32((long double)xf32((long double)vec3_length(d) / ((long double)a->ai.mv.base * a->ai.mv.run)) / t);
            }
        }
        if (a->ai.phase != 5) bird_ease(a);
        break;
    case 2: case 3:
        bird_dive(a);
        break;
    case 5:
        if (a->spr.id != 8) {
            a->ai.phase = 6;
            a->ai.hv.off = 0.0f;
        }
        break;
    case 6: {
        ai_hover(a, 0);
        ai_walk(a, 0, 0);
        const float y = xf32((long double)bird_ground(a) + 0.1f);
        if (!(a->pos[1] < y)) break;
        static const float zero[3], one[3] = { 1.0f, 1.0f, 1.0f };
        const float at[3] = { a->pos[0], y, a->pos[2] };
        fx_spawn(313, at, zero, one, a->under, 1, &a->stats, 10.0f, 1.0f, 2, 0, -1);
        *g_yen.shake_t = 20;
        g_yen.shake[0] = 0.2f;
        g_yen.shake[1] = 0.2f;
        g_yen.shake[2] = 0.0f;
        a->ai.hv.off = 6.5f;
        a->ai.hv.fall = 0.165f;
        a->ai.hv.rise = 0.3f;
        a->move_v[0] = xf32((long double)xf32(input_fcos(a->heading) * -0.4f) + a->move_v[0]);
        a->move_v[1] = xf32((long double)a->move_v[1] + 0.0f);
        a->move_v[2] = xf32((long double)xf32(input_fsin(a->heading) * -0.4f) + a->move_v[2]);
        a->pos[1] = xf32((long double)a->pos[1] + 0.1f);
        ai_stop(a, 0);
        a->ai.phase++;
        a->ai.unk_680 = 60;
        gs_play_at(333, a->pos);
        break;
    }
    case 7:
        ai_hover(a, 0);
        ai_stop(a, 0);
        a->ai.hv.rise = xf32((long double)a->ai.hv.rise * 0.9f);
        if (!a->ai.unk_680) {
            a->ai.hv.rise = 0.05f;
            bird_again(a);
        }
        break;
    }
    if ((uint32_t)a->ai.phase <= 4 || !a->culled) return;
    a->ai.hv.rise = 0.05f;
    bird_again(a);
}
