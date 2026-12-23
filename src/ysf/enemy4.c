/* ysf/enemy4.c — the AIs of the states 55 .. 59, 63 (kinds 0x42 .. 0x46, 0x4a), see ysf/enemy.h; state 54's is enemy1.c's ghost, 60 .. 62 are entrio.c's. */
#include "ysf/enemy.h"
#include "crandom.h"
#include "crt.h"
#include "gactmove.h"
#include "gai.h"
#include "gcast.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gmath.h"
#include "gmotion.h"
#include "gsound.h"
#include "rgoxx.h"
#include "rhud.h"
#include "rinput.h"
#include "ysf/damage.h"
#include "ysf/effect.h"
#include "ysf/scene.h"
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

/* a guard's strike (as state 16's), turning to him at once */
static void lunge(gplayer *a, float turn)
{
    chan_motion(&a->spr, 7, 0);
    a->ai.unk_690 = 1;
    a->ai.unk_694 = yen_rnd(30) + 45;
    a->ai.unk_680 = yen_rnd(30) + a->ai.unk_694;
    const int32_t w = a->ai.wait;
    a->ai.wait = 0;
    ai_face(a, a->ai.vec, xf32((long double)a->ai.mv.turn * turn));
    a->ai.wait = w;
}

static void own_walk(gplayer *a)
{
    a->ai.mv.turn = a->ai.turn0;
    a->ai.mv.run = a->ai.def0;
}

/* YSF_00458c10: state 59, state 16's (enemy1.c) stronger brother: quicker with everything, hit it now and then throws itself back */
void yen_ai59(gplayer *a)
{
    yen_keep_out(a);
    if (a->unk_590) {
        memcpy(a->ai.floor, a->pos, 12);
        return;
    }
    if (a->ai.state == 0) {
        yen_start(a, 56, 1);
        a->ai.turn0 = a->ai.mv.turn;
        a->ai.def0 = a->ai.mv.run;
    } else if (a->ai.state == 1) ai_idle(a);
    else if (a->ai.state == 2) {
        if (!a->ai.unk_690) yen_pick(a, 0x400, 45, 60, 90, 4.0f, 60, 30);
        if (a->spr.id != 7) {
            if (a->ai.unk_680) {
                a->ai.unk_690 = 1;
                a->ai.unk_694 = a->ai.unk_680;
            } else {
                if (!a->ai.cnt3 && a->ai.unk_6bc < 3.5f) {
                    a->ai.unk_690 = 0x800;
                    a->ai.mv.turn = xf32((long double)a->ai.turn0 + a->ai.turn0);
                    a->ai.mv.run = xf32((long double)a->ai.def0 * 1.5);
                    a->ai.aim = 3;
                    a->ai.timer = 1;
                    a->ai.unk_694 = yen_rnd(30) + 15;
                    a->ai.cnt3 = yen_rnd(60) + 30;
                }
                if (a->ai.timer == 1 && (6.0f < a->ai.unk_6bc || !a->ai.unk_694)) {
                    random_u15();
                    own_walk(a);
                    a->ai.timer = 0;
                    a->ai.unk_690 = 2;
                    a->ai.unk_694 = yen_rnd(60) + 30;
                }
                if (a->ai.aim == 3 && a->ai.timer != 1) {
                    a->ai.aim = 0;
                    own_walk(a);
                    a->ai.unk_690 = 2;
                    a->ai.unk_694 = yen_rnd(60) + 30;
                }
            }
        }
        if (a->ai.timer == 1 && a->ai.aim != 3 && a->ai.aim != 4) a->ai.aim = 3;
        if (a->ai.unk_6bc > 15.0f) ai_reset(a);
        else if (yen_wants(a, 6.5f, 80, QUARTER)) lunge(a, 5.0f);
        const gplayer *p = g_ydmg.players[0];
        if (a->spr.id != 7 && a->on_ground == 1 && p && (p->spr.id == 270 || p->spr.id == 273) && yen_faces(a, 0x1.921fb6p+0f)) {
            const float an = xf32(crt_atan2(-a->ai.vec[2], -a->ai.vec[0]));
            if (xf32(__builtin_fabsl(ang_delta(p->heading, an))) < 0x1.921fb6p+0f) lunge(a, 7.5f);
        }
    }
    if (a->spr.id == 4 && a->spr.frame == 1 && yen_rnd(1000) < 75) {
        const float to = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
        const float an = xf32((long double)(yen_rnd(100) - 50) / 30.0 + to);
        const float x = xf32(input_fcos(an) * -0.8f), z = xf32(input_fsin(an) * -0.8f);
        a->move_v[0] = xf32((long double)x + a->move_v[0]);
        a->move_v[1] = xf32((long double)a->move_v[1] + 0.0);
        a->move_v[2] = xf32((long double)a->move_v[2] + z);
        if (a->on_ground) yen_hop_up(a, 0.2f);
    }
    yen_reflect(a, 3.0f, 9.0f, 2, 6);
    if (a->ai.cnt3) a->ai.cnt3--;
    yen_keep_out(a);
    if (a->ai.unk_690 != 1 && a->ai.unk_690 != 2 && !a->ai.unk_680) {
        const float dx = xf32((long double)a->pos[0] - a->ai.floor[0]), dz = xf32((long double)a->pos[2] - a->ai.floor[2]);
        if (xf32((long double)dz * dz + (long double)dx * dx) < 0.001f) {
            if ((uint32_t)a->ai.timer2 < 2) a->ai.timer2++;
        } else if (a->ai.timer2) a->ai.timer2--;
        if ((uint32_t)a->ai.timer2 > 1) {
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

/* ---- state 63: closed in its shell it takes no harm; opened for a while; gone and back elsewhere ---- */
#define HIGH 0x2000040u                                              /* flags16c: out of reach */
#define FX(a) (*(uint8_t **)(void *)(a)->ai.unk_81c)                 /* the shell's effect */

static const float *once(float *v, float size)                       /* a function static as retail has it: [3] the guard */
{
    uint32_t g;
    memcpy(&g, &v[3], 4);
    if (g & 1u) return v;
    g |= 1u;
    memcpy(&v[3], &g, 4);
    v[0] = v[1] = v[2] = size;
    return v;
}

void yen_shell(gplayer *a)
{
    static const float at[3] = { 0.0f, 0.0f, -0.1f }, zero[3];
    gs_play_at(232, a->pos);
    const float *size = once(g_yen.shell, 1.25f), rot[3] = { 0.0f, xf32(-0x1.921fb6p+0f - (long double)a->yaw), 0.0f };
    uint8_t *fx = fx_spawn(104, a->pos, rot, size, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
    FX(a) = fx;
    if (!fx) return;
    yfx_attach(fx, a->rot, at, zero, size, 1);
    a->ai.fx_on = 1;
}

void yen_shock(gplayer *a)
{
    static const float at[3] = { 0.0f, -1.0f, -0.0f }, zero[3];
    gs_play_at(231, a->pos);
    const float *size = once(g_yen.shock, 1.0f), rot[3] = { 0.0f, xf32(-0x1.921fb6p+0f - (long double)a->yaw), 0.0f };
    uint8_t *fx = fx_spawn(300, a->pos, rot, size, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
    if (fx) yfx_attach(fx, a->rot, at, zero, size, 1);
}

static void cries(const char *v)
{
    if (*g_yen.hp > 0.0f) yvoice_say(v, 0x400);
}
static uint8_t above(const gplayer *a, float part) { return (long double)a->stats.hp / a->stats.max_hp > part; }
static int32_t hp_part(const gplayer *a) { return (int32_t)((long double)a->stats.hp / a->stats.max_hp); }   /* 0 but at full HP */

static void fades(gplayer *a, int32_t v)
{
    a->ai.timer3++;
    a->alpha = xf32((long double)v * 0x1.010102p-8f);
}

/* struck: the n-th time 1 */
uint8_t yen_struck(gplayer *a, uint32_t n)
{
    if (!(a->touch & 2u)) return 0;
    if (*g_yen.hp > 0.0f) {
        const int32_t k = yen_rnd(3);
        yvoice_say(k <= 0 ? "vo_07078" : k == 1 ? "vo_07079" : "vo_07080", 0x400);
    }
    return (uint32_t)++a->ai.hits >= n;
}

/* closed: one of its three attacks (above part of its HP in turn, else by the dice) */
uint8_t yen_shell_strikes(gplayer *a, float part)
{
    if (!(a->ai.unk_6bc < 50.0f) || a->spr.id == 7 || !yen_ready(a) || yen_rnd(1000) >= 100 || !yen_faces(a, QUARTER)) return 0;
    gai *x = &a->ai;
    const int32_t k = above(a, part) ? x->timer : yen_rnd(3);
    if (k >= 0 && k <= 2) {
        x->unk_690 = 2;
        chan_motion(&a->spr, k == 0 ? 8 : k == 1 ? 300 : 301, 0);
        if (*g_yen.hp > 0.0f) yvoice_say(k == 0 ? "vo_07073" : k == 1 ? "vo_07072" : yen_rnd(2) > 0 ? "vo_07074" : "vo_07071", 0x400);
    }
    return 1;
}

/* the calls it takes, at full HP n more; the third 40 */
void yen_shell_rests(gplayer *a, int32_t n, int32_t m)
{
    gai *x = &a->ai;
    const int32_t full = hp_part(a);
    x->unk_694 = full * n + m;
    x->timer++;
    x->unk_680 = x->unk_694 + full * 12 + 20;
    if ((uint32_t)x->timer < 3) return;
    x->unk_694 = 40;
    x->unk_680 = (hp_part(a) + 5) * 12;
}

/* the phases 2 (it goes, back to where it came from), 3 (it comes, closed), 5 (it comes, open) */
void yen_shell_fades(gplayer *a)
{
    gai *x = &a->ai;
    const int32_t t = x->timer3;
    x->aim = x->phase == 2;
    x->unk_690 = x->phase == 2 ? 1 : 2;
    x->unk_694 = 1;
    if (x->phase == 2) {
        if (85 - t >= 0) fades(a, (85 - t) * 3);
        else {
            x->timer3 = 0;
            x->phase = 3;
            memcpy(a->pos, a->spawn, 12);
            yen_shock(a);
        }
    } else if (x->phase == 3) {
        if (t * 3 <= 255) fades(a, t * 3);
        else {
            x->timer3 = 0;
            x->phase = 0;
            a->alpha = 1.0f;
            yen_shell(a);
        }
    } else if (t * 6 <= 255) fades(a, t * 6);
    else {
        x->timer3 = 0;
        x->phase = 6;
        a->alpha = 1.0f;
        a->coll.flags |= 0x80u;
        a->unk_470 = 0;
    }
}

/* closed: three attacks, then open (180 calls), below half its HP gone */
static void shell_closed(gplayer *a)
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
            if (above(a, 0.5f)) {
                x->phase++;
                x->timer2 = 180;
            } else {
                a->coll.flags ^= 0x80u;
                x->phase = 4;
            }
        } else {
            x->unk_690 = 2;
            x->unk_694 = 1;
        }
    }
    if (yen_shell_strikes(a, 0.75f)) yen_shell_rests(a, 100, 50);
}

/* YSF_00461de0: state 63 */
void yen_ai63(gplayer *a)
{
    gai *x = &a->ai;
    if (a->unk_590) return;
    if (x->state == 0) {
        int32_t level;
        memcpy(&level, *g_yen.actors + 0x9460, 4);
        enemy_stats(a, (uint32_t)(level - 14), 0);
        a->coll.flags = 0x88;
        a->coll.mask = 0x2f;
        a->steps = 0;
        a->flags16c = 0x1180000;
        yen_start(a, 60, 1);
        x->idle = 2;
        yen_shell(a);
        x->idle = 2;
        ai_reset2(a);
    } else if (x->state == 1) ai_idle(a);
    else if (x->state == 2 && x->phase == 0) shell_closed(a);
    else if (x->state == 2 && x->phase == 1) {                       /* open */
        x->unk_690 = 2;
        x->unk_694 = yen_rnd(30) + 30;
        uint8_t over = yen_struck(a, 3);
        if (over) {
            if (!above(a, 0.5f)) cries("vo_07081");
            x->timer2 = 0;
        } else if (x->timer2) {
            a->unk_470 = 0;
            if (!--x->timer2) {
                over = 1;
                if (!above(a, 0.5f)) cries("vo_07081");
            }
        }
        if (over) {
            x->phase++;
            x->hits = 0;
            a->coll.flags ^= 0x80u;
            yen_shock(a);
        }
    } else if (x->state == 2 && (x->phase == 2 || x->phase == 3 || x->phase == 5)) yen_shell_fades(a);
    else if (x->state == 2 && (x->phase == 4 || x->phase == 6)) {
        const int32_t t = x->timer3;
        x->aim = 0;
        x->unk_690 = 2;
        x->unk_694 = 1;
        if (x->phase == 4) { /* 7.5 away, one of six ways */
            static const int32_t way[6] = { 30, 90, 150, 210, 270, 330 };
            if (255 - t * 6 >= 0) fades(a, 255 - t * 6);
            else {
                x->timer3 = 0;
                x->phase = 5;
                const float an = xf32((long double)way[yen_rnd(6)] * 0x1.1df46ap-6f);
                a->pos[0] = xf32(input_fcos(an) * 7.5 + a->pos[0]);
                a->pos[2] = xf32(input_fsin(an) * 7.5 + a->pos[2]);
                yen_shock(a);
            }
        } else {
            uint8_t over = yen_struck(a, 3);
            if (over) x->timer2 = 0;
            else if (++x->cnt3 == 10) {
                const uint8_t odd = yen_rnd(2) != 0;
                cries(odd ? "vo_07077" : "vo_07075");
                chan_motion(&a->spr, odd ? 302 : 7, 0);
            } else over = (uint32_t)x->cnt3 > (uint32_t)g_yen.shell_wait[*g_yen.difficulty] + 160;
            if (over) {
                x->hits = 0;
                x->cnt3 = 0;
                a->coll.flags ^= 0x80u;
                x->phase = 2;
            }
        }
    }
    if (a->stats.hp == x->bar_hp) return;
    x->bar_hp = a->stats.hp;
    hud_set(g_yen.bar, *(const int32_t *)(const void *)(a->unk_000 + 0x14), 6, a->stats.hp, a->stats.max_hp);
}
