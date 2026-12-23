/* ysf/enemy4.c — the AIs of the states 55 .. 58 (kinds 0x42 .. 0x45), see ysf/enemy.h; state 54's is enemy1.c's ghost, 59's not ported yet. */
#include "ysf/enemy.h"
#include "crandom.h"
#include "crt.h"
#include "gactmove.h"
#include "gai.h"
#include "gcast.h"
#include "gdamage.h"
#include "gmath.h"
#include "gmotion.h"
#include "rgoxx.h"
#include "rinput.h"
#include "ysf/damage.h"
#include <string.h>

#define QUARTER 0x1.921fb6p-1f                                       /* 45 degrees */
static inline float xf32(long double x) { volatile float v = (float)x; return v; }

/* YSF_004571f0: state 55, a flyer. In its strike it stoops (timer 7 .. 24: down from 2.5 to 1 and up again) and stands but for the first six calls */
void yen_ai55(gplayer *a)
{
    yen_keep_out(a);
    memcpy(a->ai.floor, a->pos, 12);
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        yen_start(a, 52, 1);
        a->ai.hv.off = 2.5f;
        a->ai.hv.fall = 0.1f;
        a->ai.hv.rise = 0.1f;
        a->ai.turn0 = a->ai.mv.turn;
        memcpy(a->ai.floor, a->pos, 12);
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = yen_rnd(30) + 30;
            if (yen_rnd(1000) < 90 && (a->ai.unk_6bc > 6.5f || 5.0f > a->ai.unk_6bc)) {
                a->ai.unk_690 = 2;
                a->ai.unk_694 = yen_rnd(30) + 30;
            }
        }
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 7.0f, 70, QUARTER)) yen_strike(a, 7, 1, 40, 120, 0);
        if (!a->ai.unk_680) a->ai.unk_680 = 3;
        if (a->spr.id == 7) {
            const int32_t t = ++a->ai.timer;
            a->ai.unk_690 = (uint32_t)t < 7 ? 2 : 1;
            if ((uint32_t)t > 12) {
                const int32_t d = 25 - t;
                const float k = xf32((long double)(11 - (d < 0 ? -d : d)) / 10.0);
                a->ai.hv.off = xf32((long double)k + (1.0L - k) * 2.5);
            }
        } else a->ai.timer = 0;
    }
    a->ai.mv.turn = a->ai.unk_690 == 2 ? xf32((long double)a->ai.turn0 * 2.5) : a->ai.turn0;
}

/* YSF_004577b0: state 56, state 9's (enemy1.c) stronger sister: near him she backs off (aim 3, run x 1.2, until she no longer gets away) or leaps back (timer 1, 2) */
void yen_ai56(gplayer *a)
{
    gray r;
    yen_keep_out(a);
    if (a->unk_590) {
        memcpy(a->ai.floor, a->pos, 12);
        return;
    }
    if (a->ai.state == 0) {
        yen_start(a, 6, 0);
        a->ai.turn0 = a->ai.mv.base;
        a->ai.def0 = a->heading;
        a->ai.unk_730 = a->ai.mv.turn;
        a->ai.unk_734 = a->ai.mv.run;
        memcpy(a->ai.floor, a->pos, 12);
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 0x400;
            a->ai.aim = 0;
            a->ai.unk_694 = yen_rnd(20) + 20;
            if ((yen_rnd(1000) < 70 && 9.0f < a->ai.unk_6bc) || (yen_rnd(1000) < 900 && 8.0f > a->ai.unk_6bc)) {
                a->ai.unk_690 = 2;
                a->ai.unk_694 = yen_rnd(30) + 30;
                if (6.0f > a->ai.unk_6bc) {
                    if (yen_rnd(1000) < 400 && a->on_ground) {
                        a->ai.unk_690 = 1;
                        a->ai.unk_694 = 30;
                        chan_motion(&a->spr, 3, 0);
                        a->ai.timer = 1;
                    } else {
                        a->ai.unk_690 = 0x400;
                        a->ai.aim = 3;
                        a->ai.unk_694 = yen_rnd(20) + 20;
                    }
                }
            }
        }
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 8.0f, 90, QUARTER)) yen_strike(a, 7, 1, 65, 25, 0);
    }
    if (a->ai.state != 3 && a->spr.id != 3) {
        const gplayer *p = g_ydmg.players[0];
        const uint8_t flee = a->on_ground && 11.0f > a->ai.unk_6bc && (p->spr.id == 270 || p->spr.id == 273);
        uint8_t jump = flee;
        if (a->ai.state == 2) {
            if (!flee && ai_probe(a, a->pos[0], a->pos[1], a->pos[2]) && -0.5f < a->ai.vec[1]) {
                const float x = xf32(input_fcos(a->heading) * 2.5), z = xf32(input_fsin(a->heading) * 2.5);
                jump = !ai_probe(a, xf32((long double)x + a->pos[0]), xf32((long double)a->pos[1] + 2.2f), xf32((long double)z + a->pos[2]))
                    || !ai_probe(a, xf32((long double)xf32((long double)x * 1.6f) + a->pos[0]), a->pos[1], xf32((long double)a->pos[2] + xf32((long double)z * 1.6f)));
            } else if (a->on_ground && 2.0f < a->ai.vec[1] && g_ydmg.players[0]->on_ground && !(a->ai.tick & 15)) {
                const float x = xf32(input_fcos(a->heading) * 2.5), z = xf32(input_fsin(a->heading) * 2.5), k = a->ai.move ? 1.0f : 1.5f;
                const float fx = xf32((long double)a->pos[0] + x), fz = xf32((long double)a->pos[2] + z);
                const float at[3] = { xf32(input_fcos(a->heading) * k + fx), xf32(2.5 + (long double)a->pos[1]), xf32(input_fsin(a->heading) * k + fz) };
                static const float down[3] = { 0.0f, -1.5f, 0.0f };
                ray_init(&r, at, down);
                if (ray_cast_a(&r)) jump = 1;
            }
        }
        if (a->on_ground) {
            if (jump || ai_step_ahead(a, 0.4f, 3.3f)) {
                chan_motion(&a->spr, 3, 0);
                if (flee && a->spr.id == 7) chan_set(&a->spr, 3);
                a->ai.def0 = a->heading;
            }
        } else if (a->ai.unk_690 == 2 || a->ai.unk_690 == 1) a->ai.unk_690 = 0x800;
    }
    if (a->spr.id == 3) {
        if (!a->spr.mark || a->ai.timer == 2) {
            a->ai.mv.base = 0.0f;
            a->ai.mv.turn = a->ai.unk_730;
            a->ai.def0 = a->heading;
        } else {
            a->ai.mv.base = a->ai.turn0;
            a->ai.mv.turn = 0.0f;
            a->heading = a->ai.def0;
        }
        if (a->on_ground && a->spr.mark == 1) {
            yen_hop_up(a, 0.33f);
            if (a->ai.timer == 1) {
                const float *v = a->ai.vec, an = xf32(random_range(-1.0f, 1.0f));
                const float sz = xf32(input_fsin(an) * v[2]), cz = xf32(input_fcos(an) * v[2]);
                float n[3] = { xf32(input_fcos(an) * v[0] + sz), 0.0f, xf32((long double)cz - input_fsin(an) * v[0]) };
                vec3_normalize(n, n);
                a->ai.timer = 2;
                for (int i = 0; i < 3; i++) n[i] = xf32((long double)xf32((long double)n[i] * 0.15f) * 4.0);
                for (int i = 0; i < 3; i++) a->move_v[i] = xf32((long double)a->move_v[i] - n[i]);
                a->vy = xf32((long double)a->vy * 0.5);
            } else {
                a->move_v[0] = xf32((long double)a->move_v[0] + xf32(input_fcos(a->heading) * 0.15f));
                a->move_v[1] = xf32((long double)a->move_v[1] + 0.0f);
                a->move_v[2] = xf32((long double)a->move_v[2] + xf32(input_fsin(a->heading) * 0.15f));
            }
        }
    } else {
        a->ai.mv.base = a->ai.turn0;
        a->ai.def0 = a->heading;
        a->ai.mv.turn = a->ai.unk_730;
    }
    if (a->ai.timer == 2 && a->on_ground) a->ai.timer = 0;
    if (a->ai.aim == 3) {
        float d[3];
        a->ai.mv.run = xf32((long double)a->ai.unk_734 * 1.2f);
        for (int i = 0; i < 3; i++) d[i] = xf32((long double)a->pos[i] - a->ai.floor[i]);
        if (a->spr.id == 1 && xf32(((long double)d[0] * d[0] + (long double)d[1] * d[1]) + (long double)d[2] * d[2]) < 0.01f) {
            if ((uint32_t)a->ai.timer2 < 2) a->ai.timer2++;
            else a->ai.aim = 0;
        } else if (a->ai.timer2) a->ai.timer2--;
    } else a->ai.mv.run = a->ai.unk_734;
    memcpy(a->ai.floor, a->pos, 12);
}

/* YSF_00458430: state 57. It looks along -z and does not turn; motion 7, 688 calls, whenever he is within 12 */
void yen_ai57(gplayer *a)
{
    if (a->unk_590) return;
    a->heading = -0x1.921fb6p+0f;
    if (a->ai.state == 0) {
        yen_start(a, 54, 1);
        a->flags16c |= 0x2000040u;
        a->ai.mv.turn = 0.0f;
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 1;
            a->ai.unk_694 = 30;
        }
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (12.0f > a->ai.unk_6bc && a->spr.id != 7 && yen_ready(a) && yen_rnd(1000) < 1000) {
            chan_motion(&a->spr, 7, 0);
            a->ai.unk_690 = 1;
            a->ai.unk_694 = 688;
            a->ai.unk_680 = 688;
        }
    }
}

/* YSF_004586b0: state 58. What it touches walking (1) or striking (7) it hits, harder at the mark 1; not the player's motion 267 but from below */
void yen_ai58(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 0) yen_start(a, 55, 1);
    else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 0x800;
            a->ai.unk_694 = 90;
            if (yen_rnd(1000) < 100 && 12.0f < a->ai.unk_6bc) {
                a->ai.unk_690 = 2;
                a->ai.unk_694 = yen_rnd(30) + 30;
            }
        }
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 6.0f, 30, QUARTER)) yen_strike(a, 7, 1, 105, 60, 0);
    }
    if (a->spr.id == 1 || a->spr.id == 7) {
        const uint8_t hard = a->spr.mark == 1;
        uint8_t hits = 1;
        if (!hard && g_ydmg.players[0]->spr.id == 267) {
            float n[3];
            memcpy(n, a->ai.vec, 12);
            vec3_normalize(n, n);
            hits = !(xf32(((long double)n[0] * 0.0f + n[1]) + (long double)0.0f * n[2]) > -0.5f);
        }
        if (hits) {
            const float f1 = hard ? 0x1.ccccccp-1f : 0.8f, f2 = hard ? 1.75f : 1.5f, f11 = hard ? 4.0f : 0.0f, f12 = 1.5f;
            int32_t d[13] = { 0, 0, 0, 0, 0, 0, 2, hard ? 20 : 42, 0, hard ? 2 : 0, 0, 0, 0 };
            memcpy(&d[1], &f1, 4);
            memcpy(&d[2], &f2, 4);
            memcpy(&d[11], &f11, 4);
            memcpy(&d[12], &f12, 4);
            mot_attack(0, a, d);
        }
    }
    if (a->spr.id != 4) return;
    a->ai.unk_690 = 1;
    a->ai.unk_694 = yen_rnd(30) + 30;
    a->ai.unk_680 = yen_rnd(30) + 30;
}
