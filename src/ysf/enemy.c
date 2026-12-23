/* ysf/enemy.c — see ysf/enemy.h. */
#include "ysf/enemy.h"
#include "crandom.h"
#include "crt.h"
#include "gactdraw.h"
#include "gactidle.h"
#include "gactmove.h"
#include "gactpush.h"
#include "gacttick.h"
#include "gai.h"
#include "gaistep.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "ghit.h"
#include "gmath.h"
#include "gmotion.h"
#include "gsound.h"
#include "rgoxx.h"
#include "rinput.h"
#include "rview.h"
#include "ysf/actai.h"
#include "ysf/aistep.h"
#include "ysf/damage.h"
#include "ysf/plstate.h"
#include "ysf/region.h"
#include <string.h>

yen_refs g_yen;
yen_calls g_yen_calls;
static inline float xf32(long double x) { volatile float v = (float)x; return v; }

/* ---- what the AIs share (retail has each inlined) ---- */
int32_t yen_rnd(int32_t n) { return (int32_t)random_u15() % n; }

void yen_start(gplayer *a, int32_t rec, uint8_t hover)
{
    ai_init(a);
    const uint8_t *r = *g_ydmg.kinds + rec * 0x108;
    memcpy(&a->ai.mv, r + 0x90, 32);
    if (hover) memcpy(&a->ai.hv, r + 0xb0, 32);
}

/* an AI's first lines: past its first call, a step into a map exit (0x41fbb0) is taken back, x or z alone where that is enough. The AI stores the place then */
void yen_keep_out(gplayer *a)
{
    float *p = a->pos;
    const float *f = a->ai.floor;
    if (!a->ai.state || !gentry_at(p[0], p[1], p[2])) return;
    const float x = xf32(((long double)p[0] - f[0]) + f[0]);
    if (!gentry_at(x, f[1], f[2])) {
        const float y = f[1], z = f[2];
        p[0] = x;
        p[1] = y;
        p[2] = z;
        return;
    }
    const float z = xf32(((long double)p[2] - f[2]) + f[2]);
    p[2] = gentry_at(f[0], f[1], z) ? f[2] : z;
    p[0] = f[0];
    p[1] = f[1];
}

/* the next step (ai.unk_690 = ev) for rnd % n + m calls; now and then, the target further than range, a stop */
void yen_pick(gplayer *a, int32_t ev, int32_t n, int32_t m, int32_t per_mille, float range, int32_t n2, int32_t m2)
{
    a->ai.unk_690 = ev;
    a->ai.unk_694 = yen_rnd(n) + m;
    if (yen_rnd(1000) >= per_mille || !(range < a->ai.unk_6bc)) return;
    a->ai.unk_690 = 2;
    a->ai.unk_694 = yen_rnd(n2) + m2;
}

/* turned to the target within cone */
uint8_t yen_faces(const gplayer *a, float cone)
{
    const float an = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
    return xf32(__builtin_fabsl(ang_delta(a->heading, an))) < cone;
}

uint8_t yen_ready(const gplayer *a) { return !a->ai.unk_680 && a->on_ground == 1; }

/* it strikes: not in motion 7, ready, turned to the target; that below 0.75 away always, below range by the dice */
uint8_t yen_wants(gplayer *a, float range, int32_t per_mille, float cone)
{
    if (a->spr.id == 7) return 0;
    if (0.75f > a->ai.unk_6bc) return yen_ready(a) && yen_faces(a, cone);
    return range > a->ai.unk_6bc && yen_ready(a) && yen_rnd(1000) < per_mille && yen_faces(a, cone);
}

/* the motion mot, the step ev for t calls, the next strike rnd % n + m calls after it */
void yen_strike(gplayer *a, int32_t mot, int32_t ev, int32_t t, int32_t n, int32_t m)
{
    chan_motion(&a->spr, mot, 0);
    a->ai.unk_690 = ev;
    a->ai.unk_694 = t;
    a->ai.unk_680 = t + yen_rnd(n) + m;
}

/* effect id at the actor, its stats' */
uint8_t *yen_fx(gplayer *a, int32_t id)
{
    static const float zero[3], one[3] = { 1.0f, 1.0f, 1.0f };
    return fx_spawn(id, a->pos, zero, one, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
}

/* the effect rides the actor, until its death */
void yen_rides(gplayer *a, uint8_t *fx)
{
    if (!fx) return;
    *(void **)(void *)(fx + 0x160) = a->rot;
    fx[0x195] = 1;
    a->ai.fx_on = 1;
}

/* stuck: a point 30 ahead of its direction (its velocity without one) turned by ang, for ai_aim(4) */
void yen_turn_away(gplayer *a, float ang)
{
    float *d = a->ai.dir;
    const float l = xf32(((long double)d[1] * d[1] + (long double)d[0] * d[0]) + (long double)d[2] * d[2]);
    if (l < 0x1.0c6f7ap-20f) memcpy(d, a->vel, 12);
    const float x = d[0];
    const long double s = input_fsin(ang), c = input_fcos(ang);        /* not rounded: the products are */
    d[0] = xf32(c * x + s * d[2]);
    d[2] = xf32(c * d[2] - s * x);
    vec3_normalize(d, d);
    for (int i = 0; i < 3; i++) a->ai.at2[i] = xf32((long double)a->pos[i] + (long double)d[i] * 30.0);
}

/* off the ground: 0x43b0b0's jump inlined */
void yen_hop_up(gplayer *a, float v)
{
    a->on_ground = 0;
    a->vy = v;
    a->pos[1] = xf32((long double)a->pos[1] + v);
    a->on_ground = 0;
    a->spr.unk_ba = 1;
}

/* ---- the template ---- */
enum { YF_STD, YF_STEP, YF_FALL, YF_CHILD, YF_NOSHADOW, YF_EGG, YF_CLAMPZ, YF_ZMIN, YF_YAW, YF_BURST, YF_RISE, YF_RISE2, YF_TRIO, YF_SHELL, YF_SHELL2, YF_PARTNER, YF_RAIN, YF_LANDS, YF_ZMIN17, YF_DUEL, YF_CALLS };              /* what a state has beside it (enemy.h) */
typedef struct yen_row { uint8_t form; yen_ai_fn *ai; } yen_row;
static const yen_row s_rows[85] = {
    [3] = { YF_STD, yai_hop },            /* YSF_0043d4e0 */
    [4] = { YF_STD, yen_ai4 },            /* YSF_0043ded0 */
    [5] = { YF_STEP, yen_ai5 },           /* YSF_0043e670 */
    [6] = { YF_STD, yen_ai6 },            /* YSF_0043f410 */
    [7] = { YF_STD, yen_ai7 },            /* YSF_0043fa10 */
    [8] = { YF_STD, yen_ai8 },            /* YSF_0043ff50 */
    [9] = { YF_STD, yen_ai9 },            /* YSF_00440900 */
    [10] = { YF_STD, yen_ai10 },          /* YSF_00440d40 */
    [11] = { YF_STD, yen_ai11 },          /* YSF_00441380 */
    [12] = { YF_STD, yen_ai12 },          /* YSF_00441830 */
    [13] = { YF_FALL, yen_ai13 },         /* YSF_00441ef0 */
    [14] = { YF_STD, yen_ai14 },          /* YSF_00442c20 */
    [15] = { YF_STD, yen_ai15 },          /* YSF_00443250 */
    [16] = { YF_STD, yen_ai16 },          /* YSF_00443df0 */
    [17] = { YF_STD, yen_ai17 },          /* YSF_00444a60 */
    [18] = { YF_STD, yen_ai18 },          /* YSF_00445080 */
    [19] = { YF_STD, yen_ai19 },          /* YSF_00445c90 */
    [20] = { YF_STD, yen_ai20 },          /* YSF_00446850 */
    [21] = { YF_STD, yen_ai21 },          /* YSF_00446e90 */
    [22] = { YF_STD, yen_ai22 },          /* YSF_004473b0 */
    [23] = { YF_STD, yen_ai23 },          /* YSF_00447cd0 */
    [24] = { YF_CHILD, yen_ai24 },        /* YSF_00448980 */
    [25] = { YF_EGG, yen_ai25 },          /* YSF_00449060 */
    [26] = { YF_STD, yen_ai26 },          /* YSF_00449a90 */
    [27] = { YF_NOSHADOW, yen_ai27 },     /* YSF_0044a120 */
    [28] = { YF_STD, yen_ai28 },          /* YSF_0044a7b0 */
    [29] = { YF_STD, yen_ai29 },          /* YSF_0044acd0 */
    [30] = { YF_STD, yen_ai30 },          /* YSF_0044b290 */
    [31] = { YF_STD, yen_ai31 },          /* YSF_0044b960 */
    [32] = { YF_STD, yen_ai32 },          /* YSF_0044c380 */
    [33] = { YF_STD, yen_ai33 },          /* YSF_0044cdf0 */
    [34] = { YF_STD, yen_ai34 },          /* YSF_0044d540 */
    [35] = { YF_STD, yen_ai35 },          /* YSF_0044dca0 */
    [36] = { YF_STD, yen_ai36 },          /* YSF_0044ec10 */
    [37] = { YF_CLAMPZ, yen_ai37 },       /* YSF_0044f2e0 */
    [38] = { YF_STD, yen_ai38 },          /* YSF_0044f780 */
    [39] = { YF_STD, yen_ai39 },          /* YSF_0044fd20 */
    [40] = { YF_STD, yen_ai40 },          /* YSF_00450910 */
    [41] = { YF_STD, yen_ai41 },          /* YSF_00450fa0 */
    [42] = { YF_BURST, yen_ai42 },        /* YSF_00451610 */
    [43] = { YF_RISE, yen_ai43 },         /* YSF_004521b0 */
    [44] = { YF_RISE2, yen_ai44 },        /* YSF_00452c60 */
    [45] = { YF_STD, yen_ai45 },          /* YSF_00453590 */
    [46] = { YF_ZMIN, yen_ai46 },         /* YSF_00453c70 */
    [47] = { YF_YAW, yen_ai47 },          /* YSF_00454250 */
    [48] = { YF_STD, yen_ai48 },          /* YSF_00455040 */
    [49] = { YF_STD, yen_ai49 },          /* YSF_00455570 */
    [50] = { YF_STD, yen_ai50 },          /* YSF_00455860 */
    [51] = { YF_STD, yen_ai51 },          /* YSF_00455f40 */
    [52] = { YF_STD, yen_ai52 },          /* YSF_00456380 */
    [53] = { YF_STD, yen_ai53 },          /* YSF_00456520 */
    [54] = { YF_STD, yen_ai54 },          /* YSF_004570d0 */
    [55] = { YF_STD, yen_ai55 },          /* YSF_00457690 */
    [56] = { YF_STD, yen_ai56 },          /* YSF_00458310 */
    [57] = { YF_STD, yen_ai57 },          /* YSF_00458590 */
    [58] = { YF_STD, yen_ai58 },          /* YSF_00458af0 */
    [59] = { YF_STD, yen_ai59 },          /* YSF_00459940 */
    [60] = { YF_TRIO, yen_ai60 },         /* YSF_0045dbd0 */
    [61] = { YF_TRIO, yen_ai61 },         /* YSF_0045fad0 */
    [62] = { YF_TRIO, yen_ai62 },         /* YSF_00461720 */
    [63] = { YF_SHELL, yen_ai63 },        /* YSF_00462750 */
    [64] = { YF_STD, yen_ai64 },          /* YSF_00464e80 */
    [65] = { YF_STD, yen_ai65 },          /* YSF_00465220 */
    [66] = { YF_STD, yen_ai66 },          /* YSF_004655d0 */
    [67] = { YF_ZMIN17, yen_ai67 },       /* YSF_00466e00 */
    [68] = { YF_STD, yen_ai68 },          /* YSF_00469200 */
    [69] = { YF_DUEL, yen_ai69 },         /* YSF_0046bb40 */
    [70] = { YF_CALLS, yen_ai70 },        /* YSF_0046ecd0 */
    [71] = { YF_SHELL2, yen_ai71 },       /* YSF_00470540 */
    [72] = { YF_PARTNER, yen_ai72 },      /* YSF_004709b0 */
    [73] = { YF_STD, yen_ai73 },          /* YSF_00471a90 */
    [74] = { YF_STD, yen_ai74 },          /* YSF_00472bb0 */
    [75] = { YF_STD, yen_ai75 },          /* YSF_00473610 */
    [76] = { YF_RAIN, yen_ai76 },         /* YSF_00473b10 */
    [77] = { YF_STD, yen_ai77 },          /* YSF_00474600 */
    [78] = { YF_STD, yen_ai78 },          /* YSF_00474ec0 */
    [79] = { YF_STD, yen_ai79 },          /* YSF_00475250 */
    [80] = { YF_STD, yen_ai80 },          /* YSF_00475d90 */
    [81] = { YF_STD, yen_ai81 },          /* YSF_00476e10 */
    [82] = { YF_STD, yen_ai82 },          /* YSF_00477450 */
    [83] = { YF_LANDS, yen_ai83 },        /* YSF_00478c60 */
    [84] = { YF_STD, yen_ai84 },          /* YSF_00479bc0 */
};

/* state 13 below 1 HP: struck down out of the air. The first call the death and a throw (rnd in -2.5 .. 2.5, 0.1 up), 179 calls it slides on, dark from
 * the 60th, then the usual death */
static void fall(gplayer *a)
{
    if (!a->ai.timer) {
        yai_die(a);
        a->unk_46f = 0;
        a->ai.move = 0;
        a->ai.unk_690 = 1;
        a->ai.wait = 0;
        a->speed = 0.0f;
        a->vel[0] = 0.0f;
        a->vel[2] = 0.0f;
        a->ai.timer++;
        const float x = xf32(random_range(-2.5f, 2.5f)), z = xf32(random_range(-2.5f, 2.5f));
        a->move_v[0] = xf32((long double)a->move_v[0] + x);
        a->move_v[1] = xf32((long double)a->move_v[1] + 0.1f);
        a->move_v[2] = xf32((long double)a->move_v[2] + z);
        a->move_x = x;
        a->vy = 0.1f;
        a->move_z = z;
        a->on_ground = 0;
        a->pos[1] = xf32((long double)a->vy + a->pos[1]);
        a->on_ground = 0;
        a->spr.unk_ba = 1;
        return;
    }
    if ((uint32_t)a->ai.timer >= 180) {
        yai_die(a);
        mot_step(&a->spr, a);
        return;
    }
    if ((uint32_t)a->ai.timer % 60 == 0) {
        static const float from[3] = { 192.0f, 192.0f, 192.0f }, to[3];
        act_blend(a, from, to, 0.075f, 0);
        if (a->ai.timer == 120) gs_play_at(0x18d, a->pos);
    }
    a->move_x = xf32((long double)a->move_v[0] + a->move_x);
    a->move_z = xf32((long double)a->move_v[2] + a->move_z);
    a->ai.timer++;
}

/* a partner who is not along */
static uint8_t stays(const gplayer *a)
{
    const int32_t *p = g_yaistep.party;
    return (a->kind == 0x56 && !p[1]) || (a->kind == 0x57 && !p[0]) || (a->kind == 0x81 && !p[2]);
}

/* an enemy's update (Ys VI: gactor.c actor_shell): out of view it idles only in the AI's states 0, 1; frozen by 0x59373a, the cameras by 0x59373b */
void yenemy_update(gplayer *a, int32_t state)
{
    const yen_row *r = &s_rows[state];
    const uint8_t still = r->form == YF_SHELL || r->form == YF_DUEL ? !*g_yen.boss_on : r->form == YF_SHELL2 ? !*g_yen.boss_on && !a->ai.parent : r->form == YF_PARTNER && stays(a);
    if (still) {
        yactor_state1(a);
        return;
    }
    if (!*g_yen.frozen) {
        if (r->form == YF_STEP) a->ai.unk_730 = xf32((long double)a->ai.unk_730 + *g_yen.step);
        if (*g_yai.whole) {
            yen_trio w = { { NULL }, { NULL } };
            if (r->form == YF_TRIO && a->ai.state) yen_trio_turn(w.x, w.t, &a->ai, a, state - 60);
            if (1.0f > a->stats.hp) {
                if (r->form == YF_TRIO) yen_trio_dies(&w, a, state - 60);
                if (r->form == YF_NOSHADOW) a->flags16c |= 1u;
                if (r->form == YF_FALL) fall(a);
                else {
                    const uint8_t rises = r->form == YF_RISE || r->form == YF_RISE2;
                    if (rises) yen_rise_before(a, r->form == YF_RISE2);
                    if (r->form == YF_CALLS) yen_takes_along(a);
                    yai_die(a);
                    mot_step(&a->spr, a);
                    if (rises) yen_rise_after(a, r->form == YF_RISE2);
                    else if (r->form == YF_BURST) yen_burst(a);
                    else if (r->form == YF_RAIN && a->ai.timer3 && a->death_t > 253) a->death_t = 253;      /* until its cast is over */
                }
                if (r->form == YF_CHILD && (a->touch & 0x1200u) && !a->ai.timer2) {      /* its shell breaks off */
                    a->ai.timer2 = 1;
                    gplayer *c = yactor_child(a, 0x26, 0.0f, 0.0f, 0.0f, (uint32_t)a->stats.level, 0);
                    if (c) {
                        c->ai.state = 0;
                        c->coll.flags &= ~0x80u;
                    }
                }
            } else {
                const uint8_t out = (uint32_t)a->ai.state <= 1 && a->culled && !(a->flags16c & 0x1000000u) && !view_sees(a->pos, 5.0f);
                if (!*g_yen.idle && !out) {
                    r->ai(a);
                    ai_prestep(a);
                    act_ai_move(a);
                } else act_idle(a);
            }
            actor_move(a);
            act_push(a);
            hit_test(1, a, a->pos, a->yaw);
            act_tick(a);
            if (r->form == YF_EGG) yen_egg(a);
            else if (r->form == YF_RAIN) yen_rain(a);
        } else actor_move(a);
        if (r->form == YF_CLAMPZ && *g_yen.ring) {
            if (a->pos[2] > 7.325f) a->pos[2] = 7.325f;
            if (-4.0f > a->pos[2]) a->pos[2] = -4.0f;
        } else if (r->form == YF_ZMIN && *g_yen.ring) {
            if (-2.75f > a->pos[2]) a->pos[2] = -2.75f;
        } else if (r->form == YF_TRIO) {
            if (24.5f > a->pos[0]) a->pos[0] = 24.5f;
            else if (a->pos[0] > 53.0f) a->pos[0] = 53.0f;
        } else if (r->form == YF_SHELL && *g_yen.ring) {              /* he and it kept inside */
            gplayer *p = g_ydmg.players[0];
            if (9.325f < p->pos[0]) p->pos[0] = 9.325f;
            if (-3.825f > p->pos[2]) p->pos[2] = -3.825f;
            if (9.325f < a->pos[0]) a->pos[0] = 9.325f;
            if (a->pos[2] < -3.825f) a->pos[2] = -3.825f;
        } else if (r->form == YF_SHELL2 && *g_yen.ring) {
            gplayer *p = g_ydmg.players[0];
            if (79.3f < p->pos[2]) p->pos[2] = 79.3f;
            if (56.925f > p->pos[2]) p->pos[2] = 56.925f;
            if (79.3f < a->pos[2]) a->pos[2] = 79.3f;
            if (a->pos[2] < 56.925f) a->pos[2] = 56.925f;
        } else if (r->form == YF_DUEL && *g_yen.ring) {
            gplayer *p = g_ydmg.players[0];
            if (*g_yen.duel == 1) {
                if (30.675f > p->pos[0]) p->pos[0] = 30.675f;
                if (13.062f < p->pos[2]) p->pos[2] = 13.062f;
                if (a->pos[0] < 30.675f) a->pos[0] = 30.675f;
                if (a->pos[2] > 13.062f) a->pos[2] = 13.062f;
            } else if (*g_yen.duel == 2) {
                if (16.225f > p->pos[2]) p->pos[2] = 16.225f;
                if (33.775f < p->pos[2]) p->pos[2] = 33.775f;
                if (16.225f > a->pos[2]) a->pos[2] = 16.225f;
                if (33.775f < a->pos[2]) a->pos[2] = 33.775f;
            }
        } else if (r->form == YF_ZMIN17) {
            if (-17.0f > a->pos[2]) a->pos[2] = -17.0f;
        } else if (r->form == YF_CALLS) {
            if (-8.0f < a->pos[2]) a->pos[2] = -8.0f;
        } else if (r->form == YF_LANDS) yen_lands(a);
        else if (r->form == YF_YAW) a->ai.turn0 = a->yaw;
    }
    if (a == *g_yai.subject && !*g_yai.paused) {
        if (*g_yai.whole) {
            gentries_update(g_genv.entries);
            fog_blend(g_genv.fog);
        }
        gcams_update(g_genv.cams);
    }
    if (*g_yai.follow) g_yai_calls.draw(a);
}
