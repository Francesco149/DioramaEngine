/* ysf/enemy3.c — the AIs of the states 37 .. 53 (kinds 0x30 .. 0x40), see ysf/enemy.h. The AI blocks' spare fields (timer .. unk_730,
 * phase_was) are each kind's own. */
#include "ysf/enemy.h"
#include "crandom.h"
#include "crt.h"
#include "gactmove.h"
#include "gactnew.h"
#include "gai.h"
#include "gcast.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gmath.h"
#include "gmotion.h"
#include "gobj.h"
#include "gscr_actor.h"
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
    const double cz = (double)(c * z), sz = (double)(s * z);           /* fstp qword */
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

/* ---- the rest of the group: 39, 40, 42 .. 44, 48, 51 ---- */
static float dir_x(float an, long double k) { return xf32(input_fcos(an) * k); }
static float dir_z(float an, long double k) { return xf32(input_fsin(an) * k); }
static void throw_v(gplayer *a, float x, float y, float z)
{
    a->move_v[0] = xf32((long double)a->move_v[0] + x);
    a->move_v[1] = xf32((long double)a->move_v[1] + y);
    a->move_v[2] = xf32((long double)a->move_v[2] + z);
}

/* YSF_0044f8a0: state 39. Its strikes go by the distance after both next steps; every third call it bleeds */
void yen_ai39(gplayer *a)
{
    if (a->unk_590) return;
    const gplayer *p = g_ydmg.players[0];
    float at[3], v[3];
    for (int i = 0; i < 3; i++) at[i] = xf32((long double)p->pos[i] - p->vel[i]);
    for (int i = 0; i < 3; i++) v[i] = xf32((long double)a->vel[i] + a->pos[i]);
    for (int i = 0; i < 3; i++) v[i] = xf32((long double)v[i] - at[i]);
    const float d = vec3_length(v);
    if (a->ai.state == 0) {
        yen_start(a, 36, 1);
        a->flags16c = (a->flags16c & ~0x100000u) | 0x1c802u;
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = 30;
            if (yen_rnd(1000) < 50 && 5.0f < a->ai.unk_6bc) {
                a->ai.unk_690 = 2;
                a->ai.unk_694 = 30;
            } else if (a->ai.unk_6bc < 3.25f && !ai_probe(a, a->pos[0], a->pos[1], a->pos[2])) {
                a->ai.aim = 3;
                a->ai.unk_690 = 0x800;
                a->ai.unk_694 = yen_rnd(5) + 5;
            }
        }
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (a->spr.id != 7 && (d < 3.25f ? yen_ready(a) && yen_faces(a, QUARTER)
                                              : d < 4.75f && yen_ready(a) && yen_rnd(1000) < 150 && yen_faces(a, QUARTER))) yen_strike(a, 7, 1, 50, 30, 30);
    }
    if (a->ai.clock % 3u) return;
    memcpy(v, a->pos, 12);
    g_yen_calls.blood(v, 1, 0xff22cc44u, 10, 0.4f, 0.8f, 0.2f, 0, 1);
}

/* state 40's hop: away from the target onto ground it has probed twice, else at him with motion 7; phase_was its wait */
static void hop40(gplayer *a)
{
    if (a->spr.id == 7 || a->on_ground != 1 || (uint32_t)a->ai.phase_was >= 30) return;
    const float an = xf32((long double)random_range(-0.5f, 0.5f) + a->heading);
    float d[3] = { dir_x(an, -2.0), 0.0f, 0.0f };
    d[2] = dir_z(an, -2.0);
    float at[3] = { a->pos[0], xf32((long double)a->pos[1] + 1.0), a->pos[2] }, to[3];
    gray r, q[2];
    ray_init(&r, at, d);
    if (!ray_cast_a(&r)) {
        static const float down[3] = { 0.0f, -5.0f, 0.0f };
        for (int i = 0; i < 3; i++) at[i] = xf32((long double)at[i] + d[i]);
        for (int i = 0; i < 3; i++) to[i] = xf32((long double)at[i] + d[i]);
        ray_init(&q[0], at, down);
        ray_init(&q[1], to, down);
        if (ray_cast_a(&q[0]) && ray_cast_a(&q[1]) && yen_rnd(1000) >= 100) {
            const float x = dir_x(an, -0.7f), z = dir_z(an, -0.7f);
            throw_v(a, x, 0.0f, z);
            ai_take_off(a, 0.15f);
            a->ai.unk_690 = 2;
            a->ai.unk_694 = 135 - *g_yen.difficulty * 35;
            a->ai.phase_was = a->ai.unk_694;
            a->ai.unk_680 = yen_rnd(30) + 115;
            return;
        }
    }
    const float x = dir_x(an, 0.9f), z = dir_z(an, 0.9f);
    throw_v(a, x, 0.0f, z);
    ai_take_off(a, 0.325f);
    a->ai.unk_690 = 2;
    if (!a->ai.unk_680) {
        chan_motion(&a->spr, 7, 0);
        a->ai.unk_694 = 280 - *g_yen.difficulty * 80;
        a->ai.phase_was = a->ai.unk_694;
        a->ai.unk_680 = yen_rnd(30) + 75;
    }
    a->ai.timer = 0;
}

/* YSF_0044fe40: state 40. It stands while its strike waits (cnt3: the step it goes on with after); motion 7 throws a projectile 205 a mark (timer the last) */
void yen_ai40(gplayer *a)
{
    yen_keep_out(a);
    memcpy(a->ai.floor, a->pos, 12);
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        yen_start(a, 37, 1);
        a->flags16c &= ~0x100000u;
        a->ai.phase_was = 0;
        memcpy(a->ai.floor, a->pos, 12);
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_680) a->ai.unk_690 = a->ai.cnt3;
        else if (a->spr.id != 7 && a->ai.unk_690 != 1) a->ai.unk_690 = 2;
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 0x400;
            a->ai.cnt3 = 0x400;
            a->ai.unk_694 = 60;
            if ((yen_rnd(1000) < 500 && 4.0f < a->ai.unk_6bc) || (yen_rnd(1000) < 600 && a->ai.unk_6bc > 7.5f)) {
                a->ai.unk_690 = 2;
                a->ai.cnt3 = 2;
                a->ai.unk_694 = 50;
            }
        }
        if (5.5f > a->ai.unk_6bc && yen_rnd(1000) < 175) hop40(a);
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 11.5f, 100, QUARTER)) yen_strike(a, 7, 1, 45, 30, 30);
    }
    if (a->spr.id != 7) a->ai.timer = 0;
    else if (a->ai.timer == a->spr.mark - 1) {
        a->ai.timer = a->spr.mark;
        const float side = xf32(random_range(-2.0f, 2.0f)), wide = xf32(__builtin_fabsl(side));
        const float up = xf32((2.0 - (long double)wide) * 0.75 + 0.5);
        const float on = xf32(random_range(-0.3f, 0.3f));
        float n[3];
        n[0] = xf32(random_range(-0.2f, 0.2f));
        n[1] = xf32(random_range(0.1f, 0.3f));
        n[2] = -1.0f;
        vec3_normalize(n, n);
        float s = xf32(input_fsin(a->yaw) * on);
        float x = xf32(input_fcos(a->yaw) * side + s);
        float c = xf32(input_fcos(a->yaw) * on);
        float z = xf32((long double)c - input_fsin(a->yaw) * side);
        x = xf32((long double)a->pos[0] + x);
        const float y = xf32((long double)a->pos[1] + up);
        z = xf32((long double)a->pos[2] + z);
        s = xf32(input_fsin(a->yaw) * n[2]);
        const float dx = xf32(input_fcos(a->yaw) * n[0] + s);
        c = xf32(input_fcos(a->yaw) * n[2]);
        const float dz = xf32((long double)c - input_fsin(a->yaw) * n[0]);
        xx_projectile(a, 2, 205, x, y, z, dx, n[1], dz, 0.15f, 0.001f, 0.0f, 0.0f, 1.0f, 204, 1, 1, 0x1.cb91f4p-4f, 15.0f, 0.0f, 31.0f, 0.0f);
    }
    if (a->ai.phase_was) a->ai.phase_was--;
}

static void puff(gplayer *a, float yaw, float size)                    /* effect 191, a burst of the kind 0x35 */
{
    const float rot[3] = { 0.0f, yaw, 0.0f }, scale[3] = { size, size, size };
    fx_spawn(191, a->pos, rot, scale, 0, 1, &a->stats, 0.0f, 1.25f, 0, 0, -1);
}

/* YSF_004510c0: state 42. It stands and bursts (motion 7, mark 1); struck (motion 4, timer2 counts to 15) it turns to him and bursts back */
void yen_ai42(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 0) yen_start(a, 39, 1);
    else if (a->ai.state == 1) {
        ai_idle(a);
        a->ai.timer = 0;
        ai_aim(a, 0);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
    } else if (a->ai.state == 2) {
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 2;
            a->ai.unk_694 = 10;
        }
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 12.0f, 50, QUARTER)) {
            yen_strike(a, 7, 1, 240, 240, 150);
            a->ai.timer = 1;
        }
        if (a->spr.id != 7 && !a->ai.unk_680) a->ai.timer = 0;
    }
    if (a->spr.id == 4 && (uint32_t)a->ai.timer2 < 15) {
        a->ai.timer2++;
        ai_aim(a, 0);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
    } else if ((a->ai.state == 1 || a->ai.state == 2 || (uint32_t)a->ai.timer2 >= 15) && a->ai.state != 3 && 1.0f <= a->stats.hp && a->spr.id != 7 && a->ai.timer2 &&
               (!a->ai.unk_680 || (a->ai.timer && (uint32_t)a->ai.unk_680 < (uint32_t)(yen_rnd(240) + 330)))) {
        if (a->ai.state == 1) ai_reset2(a);
        if ((uint32_t)a->ai.timer2 >= 15) chan_set(&a->spr, 7);
        else chan_motion(&a->spr, 7, 0);
        a->ai.unk_690 = 1;
        a->ai.unk_694 = 90;
        a->ai.unk_680 = 90 + yen_rnd(45) + 45;
        a->ai.timer = 0;
    }
    if (a->spr.id != 7 || a->spr.mark != 1) return;
    a->ai.timer2 = 0;
    const float yaw = xf32(-0x1.921fb6p+0 - (long double)a->heading);
    puff(a, yaw, xf32(random_range(0.5f, 1.0f)));
    a->spr.mark = 2;
}

/* in 0x451610, after a call of the death: motion 5's mark 1, two bursts to its sides or along it */
void yen_burst(gplayer *a)
{
    if (a->spr.id != 5 || a->spr.mark != 1) return;
    const float right = xf32(-0x1.921fb6p+0 - (long double)a->heading), ahead = xf32(-(long double)a->heading);
    const float left = xf32(0x1.921fb6p+0 - (long double)a->heading), behind = xf32(0x1.921fb6p+1 - (long double)a->heading);
    const float size = xf32(random_range(0.5f, 1.0f));
    const uint8_t along = yen_rnd(2) != 0;
    puff(a, along ? ahead : right, size);
    puff(a, along ? behind : left, size);
    a->spr.mark = 2;
}

/* ---- states 43, 44: they rise again ---- */
#define VEIL(a) (*(uint8_t **)(void *)(a)->ai.unk_81c)                 /* state 44's effect on its body */

/* state 4, risen: motion 10, then 60 calls; 1 when these run (first: the first of them) */
static uint8_t risen(gplayer *a, uint8_t veil)
{
    a->coll.flags &= ~0x80u;
    if (a->spr.id == 10) return 0;
    a->coll.flags |= 0x80u;
    if (!a->ai.timer) {
        a->ai.timer = 60;
        if (veil) {
            static const float zero[3], one[3] = { 1.0f, 1.0f, 1.0f }, low[3] = { 0.0f, -0.5f, 0.0f };
            uint8_t *fx = fx_spawn(178, zero, zero, one, 0, 1, &a->stats, -2.0f, 1.0f, 0, 0, -1);
            VEIL(a) = fx;
            if (fx) yfx_attach(fx, a->rot, low, NULL, NULL, 2);
        }
    }
    if (!--a->ai.timer) ai_reset(a);
    return 1;
}

/* the death's calls of both updates, about yai_die: gone for good only by equipment flag 15 (timer3) */
void yen_rise_before(gplayer *a, uint8_t veil)
{
    if (!a->death_t) {
        uint8_t *fx = veil ? VEIL(a) : NULL;
        if (fx) {
            const gpool *q = &g_gobj.pool[GP_PARTICLE];
            fx[0x194] = 1;
            for (uint32_t i = 0; i < q->n; i++) {
                uint8_t *o = q->live[i];
                if (*(uint8_t **)(void *)(o + 0x160) == VEIL(a) && !o[0x11]) o[0x174] = 1;
            }
            VEIL(a) = NULL;
        }
        if (*g_yen.equip & 0x8000u) a->ai.timer3 = 1;
    }
    if (a->death_t > 254 && !a->ai.timer3) a->death_t = 254;
}
void yen_rise_after(gplayer *a, uint8_t veil)
{
    if (a->ai.timer3) return;
    if (veil) {
        a->ai.turn0 = 1.0f > a->ai.turn0 ? xf32((long double)a->ai.turn0 + 0.03f) : 1.0f;
        a->alpha = a->ai.turn0;
    } else a->alpha = 1.0f;
    if ((uint32_t)a->ai.dead_t > 600) a->ai.dead_t = 600;
    if (--a->ai.dead_t) return;
    const float yaw = a->heading;
    const uint8_t *k = *g_yai.kinds + ((size_t)a->kind << 9);
    int32_t w[4];                                                      /* +0x60 the kind, the state, the .aso, the side */
    memcpy(w, k + 0x60, 16);
    actor_init(a, actor_id(a->kind), w[1], w[0], w[2], w[3]);
    enemy_stats(a, (uint32_t)(w[0] - 14), 0);
    a->alpha = 1.0f;
    memcpy(a->spawn, a->pos, 12);
    pl_reset(a, 1);
    yen_start(a, veil ? 41 : 40, 1);
    a->ai.state = 4;
    chan_motion(&a->spr, 10, 0);
    a->coll.flags &= ~0x80u;
    a->unk_590 = 0;
    a->yaw = yaw;
    a->heading = yaw;
}

/* YSF_00451a50: state 43. The harder the game the more it hops back from the player's attacks; motion 7 carries it 4 and more to him; steps of three heights */
void yen_ai43(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 0) yen_start(a, 40, 1);
    else if (a->ai.state == 1) {
        a->flags16c &= ~0x100000u;
        ai_idle(a);
    } else if (a->ai.state == 4) risen(a, 0);
    else if (a->ai.state == 2) {
        a->flags16c |= 0x100000u;
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = 30;
            if (yen_rnd(1000) < 150 && a->ai.unk_6bc > 7.0f) {
                a->ai.unk_690 = 2;
                a->ai.unk_694 = yen_rnd(45) + 15;
            }
        }
        const int32_t k = *g_yen.difficulty, m = g_ydmg.players[0]->spr.id;
        if (a->ai.unk_690 != 1 && 5.5f > a->ai.unk_6bc && yen_rnd(1000) < k * k * k * 75 && (uint32_t)(m - 256) <= 18 && m != 266 && !(a->ai.clock % 5u)) {
            a->ai.unk_694 = 15;
            a->ai.unk_680 = 15;
            a->ai.unk_690 = 1;
            float n[3] = { xf32((long double)a->ai.vec[0] * -1.0), 0.0f, xf32(-1.0 * (long double)a->ai.vec[2]) }, d[3];
            vec3_normalize(n, n);
            for (int i = 0; i < 3; i++) n[i] = xf32((long double)n[i] * 0.55f);
            const float x = n[0], an = xf32(random_range(-0.2f, 0.2f));
            const float sz = xf32(input_fsin(an) * n[2]);
            n[0] = xf32(input_fcos(an) * x + sz);
            const float cz = xf32(input_fcos(an) * n[2]);
            n[2] = xf32((long double)cz - input_fsin(an) * x);
            const float at[3] = { a->pos[0], xf32((long double)a->pos[1] + 1.0), a->pos[2] };
            gray r;
            for (int i = 0; i < 3; i++) d[i] = xf32((long double)n[i] * 10.0);
            ray_init(&r, at, d);
            if (!ray_cast_a(&r)) {
                throw_v(a, n[0], n[1], n[2]);
                ai_take_off(a, 0.17f);
            }
        }
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 6.0f, 90, QUARTER)) yen_strike(a, 7, 1, 60, 45, 30);
    }
    if (a->spr.id == 7 && a->spr.frame == 2 && !a->spr.mark && (long double)a->ai.vec[2] * a->ai.vec[2] + (long double)a->ai.vec[0] * a->ai.vec[0] > 16.0) {
        float n[3] = { a->ai.vec[0], 0.0f, a->ai.vec[2] };
        vec3_normalize(n, n);
        for (int i = 0; i < 3; i++) n[i] = xf32((long double)n[i] * 0.15f);
        throw_v(a, n[0], n[1], n[2]);
        ai_take_off(a, 0.12f);
        a->spr.mark = 1;
    }
    const float v = ai_step_ahead(a, 0.35f, 2.0f) ? 0.2f : ai_step_ahead(a, 0.35f, 4.0f) ? 0.32f : ai_step_ahead(a, 0.35f, 8.0f) ? 0.44f : 0.0f;
    if (v > 0.0f && a->on_ground) yen_hop_up(a, v);
}

/* YSF_00452430: state 44. Faint (alpha = turn0, 0.25 while it walks and not to be hit below 0.5) but in its strikes: 7, or 8's fan of four projectiles 192 */
void yen_ai44(gplayer *a)
{
    static const float zero[3], one[3] = { 1.0f, 1.0f, 1.0f }, low[3] = { 0.0f, -0.5f, 0.0f }, big[3] = { 1.7f, 1.7f, 1.7f };
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        yen_start(a, 41, 1);
        uint8_t *fx = fx_spawn(178, zero, zero, one, 0, 1, &a->stats, -2.0f, 1.0f, 0, 0, -1);
        VEIL(a) = fx;
        if (fx) yfx_attach(fx, a->rot, low, NULL, big, 2);
        a->ai.turn0 = 0.25f;
        a->flags16c &= ~0x100000u;
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 4) {
        a->ai.turn0 = 1.0f;
        if (risen(a, 1)) a->flags16c &= ~0x100000u;
    } else if (a->ai.state == 2) {
        if (!a->ai.unk_690) {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = 60;
            if (yen_rnd(1000) < 450 && 0.0f < a->ai.unk_6bc) {
                a->ai.unk_690 = 2;
                a->ai.unk_694 = yen_rnd(120) + 60;
            }
        }
        const float cone = 0x1.921fb4p-2f;
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (0.75f > a->ai.unk_6bc && a->spr.id != 7) {
            if (yen_ready(a) && yen_faces(a, cone)) yen_strike(a, 7, 1, 45, 60, 90);
        } else if (yen_ready(a) && a->spr.id != 7 && a->spr.id != 8 && yen_faces(a, cone) && a->ai.unk_6bc < 12.5f) {
            if (yen_rnd(1000) < 100) yen_strike(a, 7, 1, 45, 60, 90);
            else if (8.0f > a->ai.unk_6bc && yen_rnd(1000) < 100) yen_strike(a, 8, 1, 90, 60, 120);
        }
    }
    if (a->spr.id == 8 && a->spr.mark == 1) {
        float k = -0x1.226c3cp+0f;                                     /* -65 degrees, 26 more each */
        for (int i = 0; i < 4; i++) {
            k = xf32((long double)k + 0x1.d0ad2ep-2);
            const float an = xf32((long double)a->heading + k), c = xf32(input_fcos(an)), s = xf32(input_fsin(an));
            const float ox = dir_x(a->yaw, 0.5), oz = dir_z(a->yaw, 0.5), y = xf32((long double)a->pos[1] - 0.5);
            xx_projectile(a, 2, 192, xf32((long double)xf32((long double)a->pos[0] + 0.0f) + ox), y, xf32((long double)xf32((long double)a->pos[2] + 0.0f) + oz),
                          c, 0.0f, s, 0.05f, 0.0f, 0.0f, 0.0f, 1.0f, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        a->spr.mark = 2;
    }
    if ((a->spr.id == 0 || a->spr.id == 1) && a->ai.state != 4) {
        if (0.25f < a->ai.turn0) a->ai.turn0 = xf32((long double)a->ai.turn0 - 0.02f);
    } else a->ai.turn0 = 1.0f > a->ai.turn0 ? xf32((long double)a->ai.turn0 + 0.04f) : 1.0f;
    a->alpha = a->ai.turn0;
    if (a->ai.state == 4) return;
    if (a->alpha < 0.5f) a->coll.flags &= ~0x80u;
    else a->coll.flags |= 0x80u;
}

/* ---- state 48: it runs about, turned at walls (turn0 its way, timer2 the side), up what it can climb ---- */
static void feet(const gplayer *a, float y, float *at)
{
    at[0] = xf32((long double)a->pos[0] - input_fcos(a->heading) * 0.1f);
    at[1] = y;
    at[2] = xf32((long double)a->pos[2] - input_fsin(a->heading) * 0.1f);
}
/* a wall within reach whose top is below h */
static uint8_t ledge(const gplayer *a, gray *const r[3], float reach, float h)
{
    float at[3], d[3] = { dir_x(a->heading, reach), 0.0f, 0.0f };
    d[2] = dir_z(a->heading, reach);
    feet(a, xf32((long double)a->ground_y + 0.5), at);
    ray_init(r[0], at, d);
    if (!ray_cast_a(r[0])) return 0;
    d[0] = dir_x(a->heading, 4.0);
    d[2] = dir_z(a->heading, 4.0);
    at[1] = xf32((long double)a->ground_y + 0.5 + h);
    ray_init(r[1], at, d);
    if (ray_cast_a(r[1])) return 0;
    const float up[3] = { 0.0f, 0.0f, xf32((long double)h + 0.4f) };   /* z, not y: retail's */
    feet(a, a->ground_y, at);
    ray_init(r[2], at, up);
    return !ray_cast_a(r[2]);
}
static uint8_t steep(const gray *r, float *n)
{
    vec3_normalize(n, r->n);
    const float zero = x87_rt(0.0f);
    const float up = xf32(((long double)n[1] + (long double)n[0] * zero) + (long double)n[2] * zero);
    if (!(0.25f > up)) return 0;
    return xf32((long double)n[2] * zero + ((long double)n[0] * zero - (long double)n[1])) < 0.25f;
}
static void turn_side(gplayer *a)
{
    const float side = a->ai.timer2 ? -1.0f : 1.0f;
    a->ai.turn0 = xf32((((long double)random_range(-15.0f, 45.0f) + 20.0) * 0x1.921fb6p+1 / 180.0) * side + a->heading);
}

/* YSF_00454380 */
void yen_ai48(gplayer *a)
{
    if (a->unk_590) return;
    gray r[3], q[3];                                                   /* r twice used: the walls' normals below may be the first use's, or retail's dead stack */
    memset(r, 0, sizeof r);
    ai_attack(a, 2, 20.0f, 0.0f, 1.0f, 0.75f, 0.0f, 0.0f, 0.0f, 2, 0);
    if (a->ai.state == 0) {
        yen_start(a, 45, 1);
        a->ai.timer2 = yen_rnd(2);
        a->flags16c |= 0x80000u;
        memcpy(a->ai.floor, a->pos, 12);
        a->ai.timer = 0;
        if (*g_yen.half > 0) memset(a->stats.unk_18, 0, 16);
    } else if (a->ai.state == 1 || a->ai.state == 2) {
        if (a->ai.state == 1) ai_reset2(a);
        a->ai.unk_690 = 0x400;
        a->ai.aim = 1;
        if (!a->ai.unk_694) {
            a->ai.unk_694 = yen_rnd(300) + 120;
            a->ai.timer2 = yen_rnd(2);
        }
        const float h = (a->ai.clock & 1u) ? 2.7f : 4.5f;
        if (a->on_ground && ledge(a, (gray *const[3]){ &r[0], &r[1], &r[2] }, 2.0f, h)) {
            float v = xf32((long double)h * 0.1f);
            if (h > 2.8f) v = xf32((long double)v * 0.8f);
            if (v > 0.0f && a->on_ground) yen_hop_up(a, v);
        }
        if (!(a->ai.clock % 10u) && a->on_ground) {
            float d[3] = { dir_x(a->heading, 2.0), 0.0f, 0.0f }, at[3] = { a->pos[0], 0.0f, a->pos[2] }, p[3], n[3];
            d[2] = dir_z(a->heading, 2.0);
            at[1] = xf32((long double)a->pos[1] + 0.5);
            ray_init(&r[2], at, d);
            const float an = xf32((long double)a->heading * 0.5 * 0x1.921fb6p+1);
            float x = dir_x(an, 0.5), z = dir_z(an, 0.5);
            p[0] = xf32((long double)at[0] + x);
            p[1] = at[1];
            p[2] = xf32((long double)at[2] + z);
            ray_init(&r[1], p, d);
            x = dir_x(an, -0.5);
            z = dir_z(an, -0.5);
            p[0] = xf32((long double)x + at[0]);
            p[2] = xf32((long double)z + at[2]);
            ray_init(&r[0], p, d);
            if (ray_cast_a(&r[2]) || ray_cast_a(&r[1]) || ray_cast_a(&r[0])) {
                vec3_normalize(d, d);
                if (steep(&r[2], n) || steep(&r[1], n) || steep(&r[0], n)) {
                    const float dot = xf32(((long double)n[0] * d[0] + (long double)n[1] * d[1]) + (long double)n[2] * d[2]);
                    const uint8_t up = ledge(a, (gray *const[3]){ &q[0], &q[1], &q[2] }, 4.0f, h);
                    if (up && a->on_ground) yen_hop_up(a, 0x1.70a3d6p-2f);
                    if (a->on_ground) {
                        if (dot < -0x1.b33334p-1f) turn_side(a);
                        else {
                            const float dz = xf32((long double)a->pos[2] - a->ai.floor[2]), dx = xf32((long double)a->pos[0] - a->ai.floor[0]);
                            a->ai.turn0 = xf32(crt_atan2(dz, dx));
                        }
                    }
                }
            }
        }
        const float to[3] = { xf32(input_fcos(a->ai.turn0)), 0.0f, xf32(input_fsin(a->ai.turn0)) };
        ai_face(a, to, a->ai.mv.turn);
    }
    float *f = a->ai.floor;
    if (gentry_at(a->pos[0], a->pos[1], a->pos[2])) memcpy(a->pos, f, 12);
    const float mx = xf32((long double)f[0] - a->push_v[0]), mz = xf32((long double)f[2] - a->push_v[2]);
    f[0] = xf32((long double)mx - a->pos[0]);
    f[1] = 0.0f;
    f[2] = xf32((long double)mz - a->pos[2]);
    const float *w = a->push_v;
    const float pushed = xf32(((long double)w[1] * w[1] + (long double)w[0] * w[0]) + (long double)w[2] * w[2]);
    const float moved = xf32(((long double)f[1] * f[1] + (long double)f[0] * f[0]) + (long double)f[2] * f[2]);
    if (moved < 0.001f || 0.01f < pushed) {                            /* stuck, or pushed */
        if (0.01f < pushed) a->ai.timer += 3;
        a->ai.timer++;
        if ((uint32_t)a->ai.timer > 2) {
            turn_side(a);
            a->ai.timer = 0;
        }
    } else a->ai.timer = 0;
    memcpy(f, a->pos, 12);
}

/* YSF_00455980: state 51, a guard of one map: each of its kind walks to its own of six posts, and strikes from there */
void yen_ai51(gplayer *a)
{
    static const float s_post[6][3] = { { 14.0f, 0.0f, 7.2f }, { 14.5f, 0.0f, -7.3f }, { 23.1f, 0.0f, -9.5f }, { 31.9f, 0.0f, -9.1f }, { 33.2f, 0.0f, 7.8f }, { 22.2f, 0.0f, 9.5f } };
    if (a->unk_590) return;
    const gpool *q = &g_gobj.pool[GP_ACTOR];
    uint32_t n = 0;
    for (uint32_t i = 0; i < q->n; i++) {
        const gplayer *o = (const gplayer *)q->live[i];
        if (o->kind != 62) continue;
        if (o == a) break;
        n++;
    }
    const float *to = s_post[n > 5 ? 5 : n];
    if (a->ai.state == 0) {
        yen_start(a, 48, 1);
        return;
    }
    if (a->ai.state == 4) {
        a->ai.state = 0;
        return;
    }
    if (a->ai.state != 1 && a->ai.state != 2) return;
    if (a->ai.state == 2) {
        a->ai.unk_690 = -1;
        const float dx = xf32((long double)to[0] - a->pos[0]), dz = xf32((long double)to[2] - a->pos[2]), k = *g_yen.step > 1.0f ? *g_yen.step : 1.0f;
        if ((long double)k * 0.2f > (long double)dz * dz + (long double)dx * dx) {
            if ((uint32_t)a->ai.aim <= 4) ai_aim(a, a->ai.aim);
            ai_face(a, a->ai.dir, a->ai.mv.turn);
            if (a->moving) {
                a->moving = 0;
                ai_stop(a, 1);
                a->ai.state = 2;
                a->ai.aim = 0;
            }
            if (!*g_yen.rush && yen_wants(a, 8.0f, 110, QUARTER)) yen_strike(a, 7, 1, 75, 20, 0);
            return;
        }
    }
    if (1.0f > g_ydmg.players[0]->stats.hp) {
        if (a->moving) {
            a->moving = 0;
            a->ai.aim = 0;
        }
        a->ai.wait = 1;
        a->ai.move = 0;
        a->speed = 0.0f;
        a->vel[0] = 0.0f;
        a->vel[2] = 0.0f;
        return;
    }
    memcpy(a->wander.to, to, 12);
    a->moving = 1;
    const float z = xf32((long double)a->wander.to[2] - a->pos[2]), x = xf32((long double)a->wander.to[0] - a->pos[0]);
    a->heading = xf32(crt_atan2(z, x));
    ai_walk(a, 0, 0);
    if (a->ai.state != 1) return;
    const float dx = xf32((long double)to[0] - a->pos[0]), dz = xf32((long double)to[2] - a->pos[2]), k = *g_yen.step > 1.0f ? *g_yen.step : 1.0f;
    if ((long double)k * 0.2f > (long double)dz * dz + (long double)dx * dx) a->ai.state = 2;
}
