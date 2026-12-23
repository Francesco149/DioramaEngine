/* ysf/enemy3.c — the AIs of the states 37, 38, 41, 45 .. 47, 49, 50, 52, 53 (kinds 0x30 .. 0x40), see ysf/enemy.h. The AI blocks' spare fields (timer .. unk_730,
 * phase_was) are each kind's own. */
#include "ysf/enemy.h"
#include "crandom.h"
#include "crt.h"
#include "gactmove.h"
#include "gai.h"
#include "gdamage.h"
#include "geffect.h"
#include "gmath.h"
#include "gmotion.h"
#include "gobj.h"
#include "rgoxx.h"
#include "rinput.h"
#include "ysf/actai.h"
#include "ysf/aistep.h"
#include "ysf/damage.h"
#include "ysf/mesh.h"
#include <string.h>

#define QUARTER 0x1.921fb6p-1f                                       /* 45 degrees */
#define SIXTH 0x1.0c1524p+0f                                         /* 60 */
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static uint8_t bracelet(const gplayer *p) { return p->spr.id == 270 || p->spr.id == 273; }

/* YSF_0044ed30: state 37. It keeps 6.5 away until the target has been that near once (timer); parries a bracelet face to face (motion 8, whose frames 5 .. 10 put out
 * his effects 20, 21 within 4) */
void yen_ai37(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        yen_start(a, 34, 1);
        a->ai.idle = 1;
    } else if (a->ai.state == 1) {
        ai_idle(a);
        ai_face(a, a->ai.vec, a->ai.mv.turn);
        a->ai.timer = 0;
    } else if (a->ai.state == 2) {
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = 60;
            if (yen_rnd(1000) < 50 && a->ai.unk_6bc > 6.5f) {
                a->ai.unk_690 = 2;
                a->ai.unk_694 = 60;
                a->ai.timer = 0;
            }
        }
        if ((a->ai.unk_694 == 1 || a->ai.unk_690 == 0x400) && !a->ai.timer && a->ai.unk_6bc > 6.5f) {
            a->ai.unk_690 = 2;
            a->ai.unk_694 = 60;
        } else if (a->ai.unk_6bc < 6.5f) a->ai.timer = 1;
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 4.0f, 150, QUARTER)) yen_strike(a, 7, 1, 120, 30, 10);
    }
    const gplayer *p = g_ydmg.players[0];
    if (!a->ai.timer && bracelet(p) && !a->ai.unk_680 && yen_faces(a, SIXTH)) {
        const float an = xf32(crt_atan2(-a->ai.vec[2], -a->ai.vec[0]));
        if (xf32(__builtin_fabsl(ang_delta(p->heading, an))) < SIXTH) {
            chan_motion(&a->spr, 8, 0);
            a->ai.unk_690 = 1;
            a->ai.unk_694 = 38;
            a->ai.unk_680 = 38;
        }
    }
    if (a->spr.id != 8 || a->spr.frame <= 4 || a->spr.frame >= 11 || a->ai.tick % 5u) return;
    const float c = xf32(input_fcos(a->heading)), s = xf32(input_fsin(a->heading));
    const float at[3] = { xf32((long double)a->pos[0] + c), xf32((long double)a->pos[1] + 0.0f), xf32((long double)a->pos[2] + s) };
    const gpool *q = &g_gobj.pool[GP_PARTICLE];
    for (int32_t i = 0; i < (int32_t)q->n; i++) {
        uint8_t *o = q->live[i];
        if (o[0x11] || !o[0x250]) continue;
        uint16_t id;
        memcpy(&id, *(uint8_t **)(void *)(o + 0x160) + 0x198, 2);
        if (id != 20 && id != 21) continue;
        const float *v = (const float *)(const void *)(o + 0x90);
        const float dx = xf32((long double)v[0] - at[0]), dy = xf32((long double)v[1] - at[1]), dz = xf32((long double)v[2] - at[2]);
        if (xf32(((long double)dx * dx + (long double)dy * dy) + (long double)dz * dz) < 16.0f) yparticle_hit0(o, 1);
    }
}

/* YSF_0044f440: state 38. It backs off (aim 3) where the ground behind lets it, strikes from 12.5, turned at once */
void yen_ai38(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        yen_start(a, 35, 1);
        a->flags16c = (a->flags16c & ~0x100000u) | 0x1c802u;
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = 30;
            uint8_t stop = yen_rnd(1000) < 350 && 8.0f < a->ai.unk_6bc;
            if (!stop && 8.0f > a->ai.unk_6bc) {
                stop = ai_probe(a, a->pos[0], a->pos[1], a->pos[2]) != 0;
                if (!stop) {
                    a->ai.aim = 3;
                    a->ai.unk_690 = 0x800;
                    a->ai.unk_694 = yen_rnd(10) + 5;
                }
            }
            if (stop) {
                a->ai.unk_694 = 60;
                a->ai.unk_690 = 2;
            }
        }
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 12.5f, 100, QUARTER)) {
            ai_face(a, a->ai.vec, xf32((long double)a->ai.mv.turn * 10.0));
            yen_strike(a, 7, 1, 60, 30, 15);
        }
    }
}

/* YSF_00450a30: state 41. It appears (motion 13), throws three times (7; phase_was counts), then closes in for one blow (phase 1, motion 8) */
void yen_ai41(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        yen_start(a, 38, 1);
        a->ai.turn0 = a->ai.mv.base;
        return;
    }
    if (a->ai.state == 1) {
        ai_idle(a);
        a->ai.timer = 0;
        a->ai.phase = 0;
        a->ai.phase_was = 0;
        return;
    }
    if (a->ai.state != 2) return;
    a->ai.mv.base = a->ai.turn0;
    if (!a->ai.timer) {
        a->heading = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
        a->ai.unk_694 = 48;
        a->ai.unk_680 = 48;
        a->ai.unk_690 = 1;
        chan_motion(&a->spr, 13, 0);
        a->ai.timer = 1;
    }
    if (a->ai.unk_6bc > 15.0f) ai_reset(a);
    if (a->ai.phase) {
        if (!a->ai.unk_690) {
            a->ai.aim = 0;
            yen_pick(a, 0x400, 20, 20, 60, 12.0f, 30, 30);
        }
        const uint8_t near_ = 0.75f > a->ai.unk_6bc;
        if (!yen_wants(a, 3.0f, 720, QUARTER)) return;
        yen_strike(a, 8, 1, 60, 60, 0);
        if (!near_) a->ai.phase = 0;
        return;
    }
    if (!a->ai.unk_690) {
        a->ai.aim = 0;
        yen_pick(a, 0x400, 20, 20, 60, 12.0f, 30, 30);
        if (a->ai.phase_was) a->ai.unk_690 = 2;
        else if (a->ai.unk_6bc < 7.0f) a->ai.aim = 3;
    }
    if (a->ai.aim == 3) a->ai.mv.base = xf32((long double)a->ai.mv.base * 1.75);
    if (!a->ai.phase_was && (!(9.0f > a->ai.unk_6bc) || a->spr.id == 7)) return;
    if (!yen_ready(a) || (!a->ai.phase_was && yen_rnd(1000) >= 70) || !yen_faces(a, QUARTER)) return;
    chan_motion(&a->spr, 7, 0);
    a->ai.phase_was++;
    a->ai.unk_694 = 25;
    a->ai.unk_680 = 40;
    a->ai.unk_690 = 1;
    if ((uint32_t)a->ai.phase_was <= 2) return;
    a->ai.phase = 1;
    a->ai.phase_was = 0;
}

/* stuck, as yen_turn_away, but retail takes the sine for the cosine */
static void turn_aside(gplayer *a)
{
    float *d = a->ai.dir;
    const float l = xf32(((long double)d[1] * d[1] + (long double)d[0] * d[0]) + (long double)d[2] * d[2]);
    if (l < 0x1.0c6f7ap-20f) memcpy(d, a->vel, 12);
    const float x = d[0], z = d[2];
    const long double s = input_fsin(1.2f), c = input_fcos(1.2f);
    const float cz = xf32(c * z), sz = xf32(s * z);
    d[0] = xf32(s * x + cz);
    d[2] = xf32((long double)sz - c * x);
    vec3_normalize(d, d);
    for (int i = 0; i < 3; i++) a->ai.at2[i] = xf32((long double)d[i] * 30.0 + a->pos[i]);
}

/* YSF_00452f60: state 45. It strikes (7) or jumps at him (8: mark 1 it turns, mark 2 off the ground by his height); steps and dead ends as state 5's */
void yen_ai45(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 0) yen_start(a, 2, 0);
    else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) yen_pick(a, 0x400, 20, 20, 70, 4.0f, 30, 30);
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 3.5f, 150, QUARTER)) {
            const uint8_t jump = yen_rnd(1000) < 550;
            yen_strike(a, jump ? 8 : 7, 1, jump ? 65 : 45, 25, 0);
        }
    }
    const float n = yen_rnd(1000) < 300 ? 4.0f : 3.0f;
    if (ai_step_ahead(a, 0.35f, n)) {
        const float v = xf32((long double)n * 0.1f);
        if (v > 0.0f && a->on_ground) yen_hop_up(a, v);
    }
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
            turn_aside(a);
            a->ai.timer = 20;
        }
    }
    if (a->ai.timer) {
        a->ai.timer--;
        a->ai.aim = a->ai.timer ? 4 : 0;
    }
    a->ai.unk_730 = 0.0f;
    if (a->spr.id != 8) return;
    if (a->spr.mark == 1) {
        a->ai.wait = 0;
        ai_face(a, a->ai.vec, xf32((long double)a->ai.mv.turn * 8.0));
    } else if (a->spr.mark == 2 && a->on_ground) yen_hop_up(a, 1.5f < a->ai.vec[1] ? 0.3f : a->ai.vec[1] > 3.5f ? 0.4f : 0.15f);
}

/* YSF_004536b0: state 46. A guard like state 18's without the guard; its strike breathes effect 193 every 6th call of mark 1 */
void yen_ai46(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        yen_start(a, 43, 1);
        a->ai.turn0 = a->stats.def;
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) yen_pick(a, 0x400, 30, 30, 70, 9.0f, 30, 30);
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 6.0f, 90, QUARTER)) yen_strike(a, 7, 1, 150, 15, 0);
        yen_hop_back(a, 12.0f);
    }
    if (a->spr.id == 7 && a->spr.mark == 1 && !(a->ai.clock % 6u)) {
        static const float one[3] = { 1.0f, 1.0f, 1.0f };
        const float an = xf32((long double)0.0f + a->yaw);
        const float at[3] = { xf32(input_fcos(an) * 0.0f + a->pos[0]), xf32((long double)0.0f + a->pos[1]), xf32(input_fsin(an) * 0.0f + a->pos[2]) };
        const float rot[3] = { 0.0f, xf32((long double)0.0f - ((long double)a->yaw + 0x1.921fb6p+0f)), 0.0f };
        fx_spawn(193, at, rot, one, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
    }
    if (ai_step_ahead(a, 0.5f, 3.0f) && a->on_ground) yen_hop_up(a, 0.3f);
}

/* YSF_00453db0: state 47. It goes for one of three (timer): the player, or players[2], [3] where there are; another one a strike after timer3 calls */
void yen_ai47(gplayer *a)
{
    if (a->unk_590) return;
    const gplayer *const who[3] = { g_ydmg.players[0], g_ydmg.players[2], g_ydmg.players[3] };
    if (a->ai.state == 0 || a->ai.state == 1) {
        if (a->ai.state) ai_idle(a);
        else yen_start(a, 44, 1);
        a->ai.timer = 0;
        a->ai.timer2 = 1;
        a->ai.timer3 = yen_rnd(240) + 120;
    } else if (a->ai.state == 2) {
        if (a->ai.timer2) {
            do a->ai.timer = yen_rnd(3);
            while (!who[a->ai.timer]);
            if (g_ydmg.players[2] && !a->ai.timer && yen_rnd(3)) a->ai.timer = 1;
            if (g_ydmg.players[3] && !a->ai.timer && !yen_rnd(3)) a->ai.timer = 2;
            a->ai.timer2 = 0;
            a->ai.timer3 = yen_rnd(240) + 120;
        }
        if (!a->ai.unk_690) yen_pick(a, 0x400, 20, 20, 90, 5.0f, 60, 45);
        if (a->ai.timer == 1 || a->ai.timer == 2) {
            a->ai.aim = 4;
            memcpy(a->ai.at2, who[a->ai.timer]->pos, 12);
            for (int i = 0; i < 3; i++) a->ai.vec[i] = xf32((long double)a->ai.at2[i] - a->pos[i]);
            a->ai.unk_6bc = xf32(vec3_length(a->ai.vec));
        } else a->ai.aim = 0;
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 4.0f, 90, QUARTER)) {
            yen_strike(a, 7, 1, 80, 35, 0);
            if (!a->ai.timer3) a->ai.timer2 = 1;
        }
    }
    if (a->ai.timer3) a->ai.timer3--;
}

/* YSF_00455160: state 49, a low flyer: it hits what it runs into (every 5th call; not the player's motion 267 but from below) */
static void new_height(gplayer *a)
{
    if (yen_rnd(2)) a->ai.hv.off = xf32(random_range(0.8f, 1.7f));
}
void yen_ai49(gplayer *a)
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
            const float f1 = 0.5f, f12 = 1.0f;
            memcpy(&d[1], &f1, 4);
            memcpy(&d[12], &f12, 4);
            mot_attack(0, a, d);
        }
    }
    if (a->ai.state == 0) {
        yen_start(a, 46, 1);
        a->ai.hv.off = 1.0f;
        a->ai.hv.fall = 0.05f;
        a->ai.hv.rise = 0.05f;
        a->ai.hv.amp = 0.1f;
        a->ai.hv.rate = 15.0f;
        a->unk_46f = 1;
        a->ai.timer = yen_rnd(240) + 120;
    } else if (a->ai.state == 1) {
        ai_idle(a);
        if (a->ai.timer) a->ai.timer--;
        if (a->ai.timer) return;
        new_height(a);
        a->ai.timer = yen_rnd(240) + 120;
    } else if (a->ai.state == 2) {
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = yen_rnd(240) + 120;
            new_height(a);
        }
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 4.5f, 200, QUARTER)) yen_strike(a, 7, 1, 60, 90, 45);
    }
}

/* YSF_00455690: state 50, a hopper without a strike, slower on Normal and Easy */
void yen_ai50(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        yen_start(a, 47, 1);
        a->ai.idle = 1;
        if (!*g_yen.difficulty) a->ai.mv.base = xf32((long double)a->ai.mv.base - 0.01f);
        else if (*g_yen.difficulty == 1) a->ai.mv.base = xf32((long double)a->ai.mv.base - 0.0025f);
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) yen_pick(a, 0x400, 20, 20, 100, 3.0f, 30, 30);
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
    }
    if (((!a->ai.unk_680 && yen_rnd(1000) < 30) || ai_step_ahead(a, 0.25f, 3.0f)) && a->on_ground) yen_hop_up(a, 0.3f);
    if (!a->ai.unk_680) a->ai.unk_680 = 10;
}

/* YSF_00456060: state 52. It walks up and strikes; 0x5c5654: it never loses its target */
void yen_ai52(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 2) {
        if (!a->ai.unk_690) yen_pick(a, 0x400, 20, 20, 90, 4.0f, 60, 45);
        if (a->ai.unk_6bc > 15.0f) {
            if (!*g_yen.alone) ai_reset(a);
        } else if (yen_wants(a, 3.5f, 90, QUARTER)) yen_strike(a, 7, 1, 95, 35, 0);
        return;
    }
    if (a->ai.state == 0) yen_start(a, 49, 1);
    else if (a->ai.state == 1) ai_idle(a);
    else return;
    if (!*g_yen.alone) return;
    a->flags16c |= 0x1000000u;
    ai_reset2(a);
}

/* YSF_004564a0: state 53. It stands, motion 7 every 120th call */
void yen_ai53(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        yen_start(a, 50, 0);
        a->ai.state = 4;
    } else if (a->ai.state == 4) {
        if (!((uint32_t)a->ai.timer % 120u)) chan_motion(&a->spr, 7, 0);
        a->ai.timer++;
    }
}
