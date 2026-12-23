/* ysf/enemy5.c — the AIs of the states 64 .. 70 (0x4628f0 .. 0x46bd50); 65, 66: the parts of state 64's (kinds 0x4c, 0x4d). See ysf/enemy.h. */
#include "ysf/enemy.h"
#include "ysf/xx1.h"
#include "crandom.h"
#include "crt.h"
#include "fild.h"
#include "gactmove.h"
#include "gai.h"
#include "gaim.h"
#include "gcast.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gmath.h"
#include "gmotion.h"
#include "gobj.h"
#include "gscr_act.h"
#include "gsound.h"
#include "gxxnew.h"
#include "rgoxx.h"
#include "rhud.h"
#include "rinput.h"
#include "ysf/actai.h"
#include "ysf/aistep.h"
#include "ysf/scene.h"
#include "ysf/sprite.h"
#include "ysf/damage.h"
#include "ysf/effect.h"
#include <string.h>
#include "../retail_data.h"

#define QUARTER 0x1.921fb6p-1f                                       /* 45 degrees */
#define DEG 0x1.1df46ap-6f
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static float u32f(int32_t v) { return xf32(fild_u32((uint32_t)v)); }
static void shakes(int32_t t, float xy, float z)
{
    *g_yen.shake_t = t;
    g_yen.shake[0] = xy;
    g_yen.shake[1] = xy;
    g_yen.shake[2] = z;
}
static void shows_hp(gplayer *a)
{
    a->ai.bar_hp = a->stats.hp;
    hud_set(g_yen.bar, *(const int32_t *)(const void *)(a->unk_000 + 0x14), 6, a->stats.hp, a->stats.max_hp);
}

/* while its owner's cnt3 runs it hits what it touches, every 21st call by the dice an effect (142) under it */
static void part_ai(gplayer *a, int32_t rec)
{
    gai *x = &a->ai;
    if (a->unk_590) return;
    if (x->parent && x->parent->ai.cnt3) {
        static const float zero[3], one[3] = { 1.0f, 1.0f, 1.0f }, at[3] = { 0.0f, -0.75f, 0.0f };
        ai_attack(a, 2, 1.0f, g_yen.part_reach[*g_yen.difficulty], 2.5f, 0.5f, 0.0f, 0.1f, 0.0f, 2, 0);
        uint8_t *fx = x->clock % 21 == 0 && !yen_rnd(2) ? yen_fx(a, 142) : NULL;
        if (fx) {
            yfx_attach(fx, a->rot, at, zero, one, 1);
            x->fx_on = 1;
        }
    }
    if (x->phase) return;
    const uint8_t *r = *g_ydmg.kinds + rec * 0x108;
    memcpy(&x->mv, r + 0x90, 32);
    memcpy(&x->hv, r + 0xb0, 32);
    x->state = 0;
    a->coll.flags = 0x88;
    a->coll.mask = 0x27;
    if (rec == 63) a->stats.def = 998.0f;
    x->phase++;
}
/* YSF_00464fa0: state 65 */
void yen_ai65(gplayer *a) { part_ai(a, 62); }
/* YSF_00465340: state 66 */
void yen_ai66(gplayer *a) { part_ai(a, 63); }

/* ---- state 64: the head of nine parts (0x59487c, [8] the tail: states 65, 66), that swims between five places ---- */
#define PARTS 9
#define SWUM(a) (*(int32_t *)(void *)&(a)->ai.vel[0])                /* the calls toward at2; a part's: it can be hurt */
#define SLACK(a) (*(float *)(void *)((a)->ai.unk_784y + 4))          /* what the arrival's distance grows by past 600 of them */
static float pace(void) { return g_yen.pace[*g_yen.difficulty]; }
static uint8_t angry(const gplayer *a) { return (uint32_t)a->ai.cnt3 > 0; }
static float follows_by(const gplayer *a, long double k) { return xf32((long double)pace() * (angry(a) ? 0.275f : 0.195f) * k); }
static float turns_by(const gplayer *a, long double k) { return xf32((long double)pace() * (angry(a) ? 0.11f : 0.09f) * k); }
static float swims_by(const gplayer *a, long double k)
{
    const long double r = random_range(-0.01f, 0.005f);
    return xf32((r + (long double)pace() * (angry(a) ? 0.13f : 0.12f)) * k);
}
static void gaits(gplayer *a, long double follow, long double swim, long double turn)
{
    gai *x = &a->ai;
    x->def0 = follows_by(a, follow);
    x->mv.base = swims_by(a, swim);
    x->mv.turn = turns_by(a, turn);
    x->hv.off = angry(a) ? 1.25f : 4.0f;
    x->hv.rise = x->hv.fall = xf32((long double)pace() * (angry(a) ? 0.1f : 0.05f));
}

static void shows_part(gplayer *a, int32_t n)                           /* the parts' look: all start again */
{
    *g_yen.part_look = n;
    chan_motion(&a->spr, 0, 0);
    for (int i = 0; i < PARTS; i++)
        if (g_yen.parts[i]) chan_motion(&g_yen.parts[i]->spr, 0, 0);
}

static void all_at(gplayer *a, int32_t n)                               /* it and its parts at the place n, below the floor */
{
    memcpy(a->pos, g_yen.places + n * 3, 12);
    a->pos[1] = -10.0f;
    for (int i = 0; i < PARTS; i++)
        if (g_yen.parts[i]) memcpy(g_yen.parts[i]->pos, a->pos, 12);
    memcpy(a->ai.floor, a->pos, 12);
}

static void splash_64(gplayer *a)                                       /* effect 141 on the floor below it */
{
    static const float zero[3], one[3] = { 1.0f, 1.0f, 1.0f };
    const float at[3] = { a->pos[0], -3.6f, a->pos[2] };
    gs_play_at(248, a->pos);
    fx_spawn(141, at, zero, one, 1, 1, &a->stats, xf32((long double)(*g_yen.difficulty * 2) + 4.0), 1.0f, 0, 0, -1);
}

static uint8_t meets_floor(const gplayer *a)                            /* its next step down goes through one */
{
    const float t = a->ai.turn0, down[3] = { 0.0f, -t, 0.0f };
    gray ray;
    ray_init(&ray, a->pos, down);
    if (!ray_cast_b(&ray)) return 0;
    return 0.0f > xf32(((long double)down[1] * ray.n[1] + (long double)ray.n[0] * down[0]) + (long double)ray.n[2] * down[2]);
}

static void swims(gplayer *a)                                           /* phase 0 */
{
    gai *x = &a->ai;
    if (!x->unk_690) {
        x->aim = 0;
        if (!*g_yen.part_look) gaits(a, 1.0L, 1.0L, 1.0L);
        x->unk_690 = 0x400;
        if (angry(a) && !yen_rnd(2)) x->unk_694 = yen_rnd(120) + 120;
        else {
            if (yen_rnd(100) < 20) x->aim = 3;
            x->unk_694 = yen_rnd(26) + 4;
            if (yen_rnd(50) < 30 && !x->wait) x->wait = x->unk_694;
        }
    }
    const int32_t hard = *g_yen.difficulty;
    if (angry(a)) {
        const gplayer *p = g_ydmg.players[0];
        if (!(x->clock & 1)) gs_play_at(337, a->pos);
        if ((uint32_t)x->cnt3 % 60 && !yen_rnd(2)) x->mv.turn = xf32((long double)random_range(-0.01f, 0.03f) + 0.06);
        if (!p || (p->spr.id != 9 && p->spr.id != 5)) return;
        if (hard > 0) x->phase = 5;
        else x->aim = 3;
        return;
    }
    if ((uint32_t)x->phase_was >= 3 && !x->unk_680) {
        x->phase_was = 0;
        x->phase = 5;
        return;
    }
    if (!(10.0f > x->unk_6bc) || a->spr.id == 7 || x->unk_680 || yen_rnd(1000) >= 40) return;
    if (yen_rnd(1000) < g_yen.dives[hard] + 400 || !yen_faces(a, hard ? 2.7318199f : 1.5707964f)) {
        x->phase = 4;
        x->hv.off = 1.85f;
        x->timer = 0;
        return;
    }
    gs_play_at(264, a->pos);
    const float px = xf32(input_fcos(a->yaw) * 0.6f + a->pos[0]), pz = xf32(input_fsin(a->yaw) * 0.6f + a->pos[2]), py = xf32((long double)a->pos[1] - 0.725f);
    float d[3] = { x->vec[0], x->vec[1], x->vec[2] };
    vec3_normalize(d, d);
    xx_projectile(a, 2, 367, px, py, pz, d[0], d[1], d[2], 1e-08f, 1e-09f, 1e-10f, 0.0f, 0.0f, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    x->def0 = follows_by(a, 0.175f);
    chan_motion(&a->spr, 8, 0);
    x->unk_690 = 2;
    x->unk_694 = 50;
    x->unk_680 = 100;
    x->phase_was++;
    x->timer = 0;
    x->phase = 0;
}

static void sinks(gplayer *a)                                           /* phase 1: down through the floor, up at another place */
{
    gai *x = &a->ai;
    x->unk_690 = 2;
    x->unk_694 = 1;
    a->pos[1] = xf32((long double)a->pos[1] - x->turn0);
    if (-10.0f > a->pos[1]) a->pos[1] = -10.0f;
    x->turn0 = xf32((long double)x->turn0 * 1.025f);
    if (!x->timer3 && meets_floor(a)) {
        splash_64(a);
        x->timer3 = 1;
        if (!(a->flags16c & 1u)) {
            a->flags16c |= 1u;
            shakes(60, 0.1f, 0.0f);
        }
    }
    if (!x->timer) {
        x->def0 = 0.15f;
        shows_part(a, 1);
    } else if (x->timer == 10) shows_part(a, 4);
    else if (x->timer == 20) shows_part(a, 5);
    else if (x->timer == 140) {
        x->timer = 0;
        x->turn0 = 0.1f;
        all_at(a, yen_rnd(5));
        x->phase++;
    }
    x->timer++;
}

static void waits_below(gplayer *a)                                     /* phase 2: 180 calls, the floor shakes */
{
    static const float zero[3];
    gai *x = &a->ai;
    x->unk_690 = 1;
    x->unk_694 = 1;
    a->pos[1] = xf32((long double)a->pos[1] - x->turn0);
    if (-10.0f > a->pos[1]) a->pos[1] = -10.0f;
    if (!yen_rnd(6)) {
        shakes(6, 0.075f, 0.075f);
        const float px = xf32((long double)random_range(-0.5f, 0.5f) + a->pos[0]), pz = xf32((long double)random_range(-0.5f, 0.5f) + a->pos[2]);
        const float sx = xf32((long double)random_range(-0.75f, 0.45f) + 0.6f), sz = xf32((long double)random_range(-0.75f, 0.45f) + 0.6f);
        const float at[3] = { px, -3.6f, pz }, size[3] = { sx, xf32((long double)random_range(-0.75f, 0.45f) + 0.6f), sz };
        fx_spawn(140, at, zero, size, 1, 1, NULL, 0.0f, 1.0f, 0, 0, -1);
    }
    if (x->timer == 1) {
        const float at[3] = { a->pos[0], -3.6f, a->pos[2] };
        gs_play_at(249, at);
    }
    if ((uint32_t)x->timer >= 180) {
        x->timer = 0;
        a->pos[0] = x->floor[0];
        a->pos[2] = x->floor[2];
        x->def0 = 0.22f;
        x->cnt3 = yen_rnd(300) + 200;
        x->phase++;
        *g_yen.cam_rate = 0.01f;
        *g_yen.cam_blend = 3;
    }
    x->timer++;
}

static void rises(gplayer *a)                                           /* phase 3 */
{
    static const float zero[3], one[3] = { 1.0f, 1.0f, 1.0f };
    gai *x = &a->ai;
    if (x->timer == 30) {
        splash_64(a);
        if (a->flags16c & 1u) {
            a->flags16c ^= 1u;
            shakes(60, 0.1f, 0.0f);
        }
    }
    if ((uint32_t)x->timer < 70) {
        x->unk_690 = 2;
        a->pos[0] = x->floor[0];
        a->pos[2] = x->floor[2];
    } else x->unk_690 = 0x400;
    x->unk_694 = 1;
    a->pos[1] = xf32((long double)x->turn0 + a->pos[1]);
    x->turn0 = xf32((long double)x->turn0 * 1.0001f);
    if (x->timer3 == 1 && meets_floor(a)) {
        x->timer3 = 2;
        fx_spawn(141, a->pos, zero, one, 0, 1, NULL, 0.0f, 1.0f, 0, 0, -1);
    }
    if (x->timer == 1) shows_part(a, 3);
    else if (x->timer == 70) shows_part(a, 2);
    else if (x->timer == 78) shows_part(a, 1);
    else if (x->timer == 94) {
        *g_yen.part_look = 0;
        x->turn0 = 0.1f;
        x->timer = 0;
        x->def0 = 0.22f;
        x->phase = 0;
        x->unk_680 = yen_rnd(120) + 60;
    }
    x->timer++;
}

static void dives(gplayer *a)                                           /* phases 5, 6: to a place's middle, then down */
{
    gai *x = &a->ai;
    if (x->phase == 5) {
        memcpy(x->at2, g_yen.places + yen_rnd(5) * 3, 12);
        x->cnt3 = 0;
        *g_yen.part_look = 0;
        gaits(a, 1.4f, 1.5L, 3.0L);
        x->phase = 6;
    }
    const float r = xf32((long double)SLACK(a) + 1.0), dx = xf32((long double)x->at2[0] - a->pos[0]), dy = xf32((long double)x->at2[1] - 0.0), dz = xf32((long double)x->at2[2] - a->pos[2]);
    if (xf32(((long double)dy * dy + (long double)dx * dx) + (long double)dz * dz) > (long double)r * r) {
        SWUM(a) += 1;
        x->aim = 4;
        x->unk_690 = 0x400;
        x->unk_694 = 1;
        if ((uint32_t)SWUM(a) > 600) SLACK(a) = xf32((long double)SLACK(a) + 0.005f);
        return;
    }
    SLACK(a) = 0.0f;
    SWUM(a) = 0;
    x->phase = 1;
    x->turn0 = 0.1f;
    x->timer = 0;
    x->timer3 = 0;
    x->def0 = follows_by(a, 1.0L);
    x->mv.base = swims_by(a, 1.0L);
    x->mv.turn = turns_by(a, 1.0L);
}

static void acts_64(gplayer *a)
{
    gai *x = &a->ai;
    switch (x->phase) {
    case 0: swims(a); return;
    case 1: sinks(a); return;
    case 2: waits_below(a); return;
    case 3: rises(a); return;
    case 4:
        x->timer++;
        x->mv.turn = turns_by(a, 0.7777f);
        if (x->timer != 60) return;
        x->mv.turn = turns_by(a, 0.5555f);
        chan_motion(&a->spr, 7, 0);
        x->unk_690 = 16;
        x->unk_694 = 60;
        x->unk_680 = 120;
        x->phase_was++;
        x->timer = 0;
        x->phase = 0;
        return;
    case 5: case 6: dives(a); return;
    }
}

static void grows(gplayer *a)                                           /* its first call: the parts, their HP on top of its own */
{
    gai *x = &a->ai;
    yen_start(a, 61, 1);
    a->coll.flags = 0x88;
    a->coll.mask = 0x27;
    x->def0 = follows_by(a, 1.0L);
    for (int i = 0; i < PARTS; i++) {
        gplayer *c = g_yen.parts[i] = yactor_child(a, i == PARTS - 1 ? 0x4d : 0x4c, 0.0f, 0.0f, 0.0f, 0, 0);
        if (!c) continue;
        c->ai.parent = a;
        c->stats.def = 998.0f;
    }
    x->unk_730 = a->stats.def;
    a->stats.def = 999.0f;
    g_yen.parts[7]->stats.def = x->unk_730;
    SWUM(g_yen.parts[7]) = 1;
    x->turn0 = 0.1f;
    x->timer = 0;
    all_at(a, 3);
    x->phase = 2;
    for (int i = 0; i < PARTS && g_yen.parts[i]; i++) a->stats.max_hp = xf32((long double)g_yen.parts[i]->stats.max_hp + a->stats.max_hp);
    ai_reset2(a);
}

/* each part drawn to the one before it; a dead one's place taken by the next, the last but one alone can be hurt */
static void trails(gplayer *a)
{
    gai *x = &a->ai;
    gplayer **part = g_yen.parts;
    for (int i = 0; i < PARTS; i++) {
        gplayer *c = part[i];
        if (!c) break;
        if (!SWUM(c)) {
            if (2.0f > c->stats.hp) c->stats.def = 999.0f;
        } else if (c->stats.def != x->unk_730) c->stats.def = x->unk_730;
        if (1.0f > c->stats.hp)
            for (int k = i; k < PARTS - 1 && part[k + 1]; k++) {
                if (k >= 1) {
                    part[k - 1]->stats.def = part[k]->stats.def;
                    SWUM(part[k - 1]) = 1;
                }
                part[k] = part[k + 1];
                part[k + 1] = NULL;
            }
        c = part[i];
        const gplayer *to = i ? part[i - 1] : a;
        if (c && to) {
            for (int k = 0; k < 3; k++) c->pos[k] = xf32(((long double)to->pos[k] - c->pos[k]) * x->def0 + c->pos[k]);
            const float dz = xf32((long double)to->pos[2] - c->pos[2]), dx = xf32((long double)to->pos[0] - c->pos[0]);
            c->yaw = xf32(crt_atan2(dz, dx));
        }
        x->timer2++;
    }
    if (!part[0]) {
        a->stats.def = x->unk_730;
        if (angry(a) && (uint32_t)x->clock % 3 == 0) {
            const float px = xf32(input_fcos(a->yaw) * 0.6f + a->pos[0]), pz = xf32(input_fsin(a->yaw) * 0.6f + a->pos[2]), py = xf32((long double)a->pos[1] - 0.725f);
            float d[3] = { px, py, pz };                                /* its place, as a direction */
            vec3_normalize(d, d);
            xx_projectile(a, 0, 142, px, py, pz, d[0], d[1], d[2], 0.0f, -0.001f, 1e-05f, 1.0f, 1.0f, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        }
    } else if (!part[1]) {
        part[0]->stats.def = x->unk_730;
        if (1.0f > part[0]->stats.hp) part[0] = NULL;
    }
}

static void flat_ahead(const gplayer *a, float d[3])
{
    d[0] = xf32(input_fcos(a->yaw));
    d[1] = 0.0f;
    d[2] = xf32(input_fsin(a->yaw));
    vec3_normalize(d, d);
}

/* YSF_004628f0: state 64 */
void yen_ai64(gplayer *a)
{
    gai *x = &a->ai;
    if (a->unk_590) return;
    if (angry(a)) {
        static const float zero[3], one[3] = { 1.0f, 1.0f, 1.0f }, at[3] = { 0.0f, -0.75f, 0.0f };
        ai_attack(a, 2, 1.0f, g_yen.part_reach[*g_yen.difficulty], 2.5f, 0.5f, 0.0f, 0.1f, 0.0f, 2, 0);
        uint8_t *fx = (uint32_t)x->clock % 40 == 0 ? yen_fx(a, 142) : NULL;
        if (fx) {
            yfx_attach(fx, a->rot, at, zero, one, 1);
            x->fx_on = 1;
        }
    }
    if (!x->state) grows(a);
    else if (x->state == 1 || x->state == 2) acts_64(a);
    trails(a);
    float hp = a->stats.hp;
    for (int i = 0; i < PARTS && g_yen.parts[i]; i++) hp = xf32((long double)g_yen.parts[i]->stats.hp + hp);
    if (x->bar_hp != hp) {
        x->bar_hp = hp;
        hud_set(g_yen.bar, *(const int32_t *)(const void *)(a->unk_000 + 0x14), 6, hp, a->stats.max_hp);
    }
    const int32_t hard = *g_yen.difficulty;
    if (a->spr.id == 7 && (uint32_t)x->unk_694 < 50 && (uint32_t)x->clock % 3 == 0) {
        float d[3];
        shakes(4, 0.055f, 0.055f);
        flat_ahead(a, d);
        const float px = xf32(input_fcos(a->yaw) * 0.6f + a->pos[0]), pz = xf32(input_fsin(a->yaw) * 0.6f + a->pos[2]), py = xf32((long double)a->pos[1] - 0.725f);
        xx_projectile(a, 2, 142, px, py, pz, d[0], d[1], d[2], 0.2f, 0.00225f, 0.00002f, xf32((long double)(hard * 2) + 1.0), 1.0f, 0, 0, 1, 0.05235988f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    if (a->spr.id == 8 && x->unk_694 == 26) {
        shakes(20, 0.2f, 0.0f);
        const float px = xf32(input_fcos(a->yaw) * 0.6f + a->pos[0]), pz = xf32(input_fsin(a->yaw) * 0.6f + a->pos[2]);
        float d[3] = { x->vec[0], x->vec[1], x->vec[2] };
        vec3_normalize(d, d);
        xx_projectile(a, 2, 251, px, a->pos[1], pz, d[0], d[1], d[2], 0.02f, 0.005f, 0.000035f, xf32((long double)(hard * 2) + 2.0), 1.0f, 0, 0, 1, 0.021816615f, 0.0f, 10.0f, 40.0f, 0.0f);
    }
    if ((uint32_t)x->clock % 10) {
        float d[3];
        gray ray;
        flat_ahead(a, d);
        ray_init(&ray, a->pos, d);
        if (ray_cast_a(&ray)) {
            x->aim = 2;
            x->wait = 0;
        }
    }
    if (!x->cnt3 || --x->cnt3) return;
    x->unk_680 = 180;
    *g_yen.cam_rate = 0.01f;
    *g_yen.cam_blend = 0;
}

/* ---- state 67 ---- */
typedef struct waves {                    /* ai + 0xCC (vel on): two rings of spouts that spread about where it stood */
    int32_t far_t, near_t;                /* their calls, 0 none: the second motion's (4 spouts, 90 calls), the shots' (10, or 5; 49 calls) */
    uint8_t unk_08[4];
    int32_t hurt;                         /* state 68's: what it lost */
    float r, an, x, z;
} waves;
#define WAVES(a) ((waves *)(void *)&(a)->ai.vel[0])
#define SHOWN(a) (*(int32_t *)(void *)(a)->spr.unk_fc)
_Static_assert(__builtin_offsetof(gai, floor) - __builtin_offsetof(gai, vel) == sizeof(waves), "waves");

static void waves_at(gplayer *a)
{
    waves *w = WAVES(a);
    w->an = a->heading;
    w->x = a->pos[0];
    w->z = a->pos[2];
    w->r = 0.0f;
}

static void ring(gplayer *a, int32_t n, long double step, float drop)        /* n spouts, r out, where there is ground */
{
    static const float down[3] = { 0.0f, -7.5f, 0.0f };
    const waves *w = WAVES(a);
    float an = w->an;
    for (; n; n--) {
        an = xf32((long double)an + step);
        const float y = xf32((long double)a->pos[1] - 0.25);
        float d[3] = { xf32(input_fcos(an)), 0.0f, xf32(input_fsin(an)) };
        vec3_normalize(d, d);
        for (int i = 0; i < 3; i++) d[i] = xf32((long double)w->r * d[i]);
        const float at[3] = { xf32((long double)w->x + d[0]), xf32((long double)d[1] + y), xf32((long double)w->z + d[2]) };
        gray ray;
        ray_init(&ray, at, down);
        if (!ray_cast_a(&ray)) continue;
        void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
        gxx *x = slot ? xx_new(slot) : 0;
        if (x) yxx_s37_setup(x, 11, at[0], xf32((long double)at[1] - drop), at[2]);
    }
}

static void waves_step(gplayer *a)
{
    waves *w = WAVES(a);
    const float *p = g_ydmg.players[0]->pos;
    if (w->near_t) {
        if ((uint32_t)w->near_t >= 20 && (uint32_t)w->near_t % 3 == 0) gs_play_at(267, p);
        if (w->near_t == 1) {
            const float *v = a->ai.vec, l2 = xf32((long double)v[2] * v[2] + (long double)v[0] * v[0]), l = xf32(actor_sqrt(&l2));
            w->r = xf32((long double)l * 0.6f + w->r);
            const int32_t n = *g_yen.rush ? 5 : 10;
            ring(a, n, (long double)xf32(360.0 / (long double)u32f(n)) * DEG, 1.0f);
        }
        if ((uint32_t)++w->near_t >= 50) {
            w->r = 0.0f;
            w->near_t = 0;
        }
    }
    if (w->far_t) {
        if ((uint32_t)w->far_t >= 20 && (uint32_t)w->far_t % 6 == 0) gs_play_at(267, p);
        if ((uint32_t)w->far_t % 6 == 0) {
            w->r = xf32((long double)(*g_yen.rush ? 3 : 1) + w->r);
            ring(a, 4, 0x1.921fb6p+0f, 0.0f);
        }
        if ((uint32_t)++w->far_t >= 91) {
            w->r = 0.0f;
            w->far_t = 0;
        }
    }
}

static uint8_t may_67(gplayer *a, float range, int32_t per_mille, float cone)
{
    return a->ai.unk_6bc < range && a->spr.id != 7 && a->spr.id != 8 && yen_ready(a) && yen_rnd(1000) < per_mille && yen_faces(a, cone);
}
static void strikes_67(gplayer *a, int32_t mot, int32_t ev, int32_t t, int32_t n, int32_t m)
{
    yen_strike(a, mot, ev, t, n, m);
    a->ai.turn0 = xf32((long double)a->ai.turn0 + 1.0);
}
static void shoots_67(gplayer *a, int32_t n, int32_t m)
{
    if (!(a->ai.def0 == 0.0f) || !may_67(a, 15.0f, 30, 0x1.921fb6p-2f)) return;
    a->ai.timer = 0;
    strikes_67(a, 301, 1, 170, n, m);
    a->ai.def0 = 300.0f;
}
static void sweeps_67(gplayer *a)
{
    if (may_67(a, 10.0f, 50, QUARTER)) strikes_67(a, 8, 2, 200, 10, 10);
}
static void bites_67(gplayer *a)
{
    if (4.0f > a->ai.unk_6bc && a->spr.id != 7 && a->spr.id != 8 && yen_ready(a) && (yen_rnd(1000) < 50 || 1.5f > a->ai.unk_6bc) && yen_faces(a, QUARTER))
        strikes_67(a, 7, 2, 60, 10, 10);
}

/* after four strikes or a fifth of its HP lost: motion 300, its tint and a light of the next colour, the far ring */
static void turns_67(gplayer *a)
{
    gai *x = &a->ai;
    if (!(x->turn0 >= 4.0f && a->spr.id != 7 && a->spr.id != 8 && !x->unk_680) && !((long double)a->stats.max_hp * 0.2f < x->unk_730)) return;
    if (a->on_ground != 1) return;
    x->unk_730 = 0.0f;
    x->turn0 = 0.0f;
    yen_strike(a, 300, 1, 110, 25, 0);
    const int32_t k = x->cnt3;
    stats_tint(&a->stats, k);
    if ((uint32_t)++x->cnt3 >= 4) x->cnt3 = 0;
    float *c = g_yen.tint4;
    uint32_t *set = (uint32_t *)(void *)(c + 12);
    if (!(*set & 1u)) {
        static const float tint[12] = { 0.0f, 0.3f, 0.4f, 0.6f, 0.0f, 0.0f, 0.35f, 0.35f, 0.0f, 0.4f, 0.4f, 0.4f };
        *set |= 1u;
        memcpy(c, tint, sizeof tint);
    }
    void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    gxx *l = slot ? xx_new(slot) : 0;
    if (l) {
        if (!(*set & 2u)) {
            static const gxx_lightrec rest = { { { 0 } }, { 4.0f, 12.0f, 0.0f }, { 4.0f, 12.0f, 0.0f }, { 60, 60 }, 1, 0 };
            *set |= 2u;
            memcpy(g_yen.tint_light->color[1], c + k * 3, 12);
            memcpy(g_yen.tint_light->color[2], rest.color[2], sizeof rest - 24);
        }
        memcpy(l->pos, a->pos, 12);
        yxx_light_init(l, g_yen.tint_light);
    }
    WAVES(a)->far_t = 1;
    waves_at(a);
}

static void six_shots(gplayer *a)
{
    static const float deg[6] = { 150.0f, 170.0f, 130.0f, 190.0f, 210.0f, 230.0f };
    YSF_TABLE(0x55c1c8, const float, up, [6]) = { 3.0f, 3.5f, 2.5f, 3.5f, 3.0f, 2.0f };
    for (int32_t i = 0; i < 6; i++) {
        const float an = xf32((long double)deg[i] * DEG + a->yaw), c = xf32(input_fcos(an)), s = xf32(input_fsin(an));
        const float y = xf32((long double)up[i] + a->pos[1]), x = xf32(input_fcos(an) * 0.5 + a->pos[0]), z = xf32(input_fsin(an) * 0.5 + a->pos[2]);
        const int32_t t = yen_rnd(4) + 6;
        const float v = xf32((long double)i * 0.003f * 0.2f + 0.003f);
        xx_projectile(a, 2, 54, x, y, z, c, 1.0f, s, 0.125f, v, 0.0f, 0.0f, 1.0f, 39, t, 1, 0.06719518f, 0.0f, 12.0f, 66.0f, 0.0f);
    }
}

/* YSF_004656f0: state 67. Below three quarters of its HP it charges (motion 302), 2 more times by the difficulty at once, then not for 600 calls */
void yen_ai67(gplayer *a)
{
    gai *x = &a->ai;
    if (a->unk_590) return;
    if (a->spr.id == 8) a->flags16c |= 0x2000040u;
    else if (a->flags16c & 0x2000000u) a->flags16c ^= 0x2000040u;
    if (x->state == 0) {
        yen_start(a, 64, 1);
        x->timer3 = 0;
        x->timer2 = 0;
        x->idle = 2;
        ai_reset2(a);
    } else if (x->state == 1) ai_idle(a);
    else if (x->state == 2) {
        x->phase = !((long double)a->stats.max_hp * 0.75f < a->stats.hp);
        if (!x->unk_690) {
            x->unk_690 = 0x400;
            x->unk_694 = yen_rnd(20) + 20;
        }
        if (x->phase) {
            shoots_67(a, 25, 0);
            sweeps_67(a);
            if (!x->timer2 && !x->timer3 && may_67(a, 8.0f, 45, QUARTER)) {
                SHOWN(a) = 0;
                x->stance = 302;
                strikes_67(a, 302, 2, 220, 10, 10);
                x->timer2++;
            }
            bites_67(a);
        } else {
            bites_67(a);
            shoots_67(a, 10, 10);
            sweeps_67(a);
        }
    }
    const uint32_t most = (uint32_t)(*g_yen.difficulty + 3);
    if (x->timer2 && (uint32_t)x->timer2 < most && a->spr.id != 302) {
        const float *p = g_ydmg.players[0]->pos;
        for (int i = 0; i < 3; i++) x->dir[i] = xf32((long double)p[i] - a->pos[i]);
        a->heading = a->yaw = xf32(crt_atan2(x->dir[2], x->dir[0]));
        SHOWN(a) = 1;
        x->stance = 302;
        yen_strike(a, 302, 1, 220, 10, 10);
        if ((uint32_t)++x->timer2 == most) {
            x->timer2 = 0;
            x->timer3 = 600;
        }
    }
    if (x->timer3) x->timer3--;
    if (!(x->def0 == 0.0f)) {
        x->def0 = xf32((long double)x->def0 - 1.0);
        if (x->def0 < 0.0f) x->def0 = 0.0f;
    }
    turns_67(a);
    waves_step(a);
    if (a->spr.id == 7 && x->unk_694 == 42) x->unk_690 = 1;
    if (a->spr.id == 8 && x->unk_694 == 152) x->unk_690 = 1;
    if (a->spr.id == 302 && x->unk_694 == 184) x->unk_690 = 1;
    if (a->spr.id == 301 && x->unk_694 == 124 && !x->timer) {
        x->timer = 1;
        six_shots(a);
        WAVES(a)->near_t = 1;
        waves_at(a);
    }
    if (a->stats.hp == x->bar_hp) return;
    x->unk_730 = xf32((long double)x->bar_hp - a->stats.hp + x->unk_730);
    shows_hp(a);
}

/* ---- state 68 ---- */
/* n stones (projectile 370) out of its back, within cone degrees of its heading */
static void stones(gplayer *a, int32_t n, int32_t cone, int32_t vn, int32_t vm)
{
    static const float zero[3];
    for (int32_t i = 0; i < n; i++) {
        const float x = xf32(a->pos[0] - input_fcos(a->yaw) * 2.25), z = xf32(a->pos[2] - input_fsin(a->yaw) * 2.25), y = xf32((long double)a->pos[1] - 1.7f);
        const float c = xf32(input_fcos(xf32((long double)(yen_rnd(cone) - cone / 2) * DEG + a->heading)));
        const float s = xf32(input_fsin(xf32((long double)(yen_rnd(cone) - cone / 2) * DEG + a->heading)));
        float d[3] = { c, -0.5f, s };
        yspr_dir_flat(d, d);
        const float most = xf32((long double)yen_rnd(16) * 0x1.1df406p-6 + 0x1.921f28p-1);
        aim_turn(d, zero, d, g_yen.up, most);
        const float v = xf32((long double)(yen_rnd(vn) + vm) / 60.0);
        xx_projectile(a, 3, 370, x, y, z, -d[0], -d[1], -d[2], v, 0.0f, 0x1.7e4b18p-6f, 0.0f, 1.0f, 0, 0, 0, 0.0f, 360.0f, 0.0f, 0.0f, 0.0f);
    }
}

/* two shots (46) to its sides */
static void two_shots(gplayer *a, float v, float by, float f21)
{
    static const float part[2] = { 0.75f, 1.0f };
    for (int i = 0; i < 2; i++) {
        const float side = i == 1 ? -1.0f : 1.0f, off = xf32((long double)side * x87_rt(-100.0f));
        const float at = xf32((long double)off * DEG + a->yaw), an = xf32((long double)side * x87_rt(-90.0f) * DEG + a->yaw);
        float d[3] = { xf32(input_fcos(an)), 1.0f, xf32(input_fsin(an)) };
        const float y = xf32((long double)a->pos[1] + 1.25), x = xf32(input_fcos(at) * 1.5 + a->pos[0]), z = xf32(input_fsin(at) * 1.5 + a->pos[2]);
        vec3_normalize(d, d);
        xx_projectile(a, 31, 46, x, y, z, d[0], d[1], d[2], v, xf32((long double)by * part[i]), 0.0f, 5.0f, 1.0f, 0, 0, 2, 0.13962634f, 0.0f, 60.0f, f21, 0.0f);
    }
    shakes(20, 0.1f, 0.0f);
}

static void hail(gplayer *a)                                            /* motion 8: 30 above it */
{
    WAVES(a)->far_t = 0;
    const float x = a->pos[0], y = xf32((long double)a->pos[1] + 30.0), z = a->pos[2];
    const float f = *g_yen.difficulty > 0 ? random_range(0.01f, 0.05f) : 0.01f;
    gs_play_at(282, a->pos);
    for (int32_t i = 0; i < *g_yen.difficulty * 3 + 12; i++)
        xx_projectile(a, 32, 44, x, y, z, 0.0f, -1.0f, 0.0f, 0.3f, f, 0.0f, 0.0f, 1.0f, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
}

static void circles_68(gplayer *a)                                      /* motion 300: every 6th call from the 90th, one step on about it, at the player's distance */
{
    gai *x = &a->ai;
    if ((uint32_t)x->timer >= 90 && (uint32_t)x->timer % 6 == 0 && -5.934119f <= x->turn0) {
        const float *p = g_ydmg.players[0]->pos;
        const float to[3] = { xf32((long double)p[0] - a->pos[0]), xf32((long double)p[1] - a->pos[1]), xf32((long double)p[2] - a->pos[2]) };
        const float l = vec3_length(to);
        x->turn0 = xf32((long double)x->turn0 - 0x1.657184p-2);
        for (int32_t i = 0; i < *g_yen.difficulty + 3; i++) {
            const long double r = (long double)i * 1.5 - 1.5 + l;
            const float an = xf32((long double)x->turn0 + a->yaw), px = xf32(input_fcos(an) * r + a->pos[0]), pz = xf32(input_fsin(an) * r + a->pos[2]);
            float d[3] = { px, 0.5f, pz };
            vec3_normalize(d, d);
            xx_projectile(a, 0, 35, px, 0.5f, pz, d[0], d[1], d[2], 0.0f, 0.0f, 0.0f, 5.0f, 1.0f, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        shakes(46, 0.05f, 0.0f);
    }
    x->timer++;
}

static uint8_t strikes_68(gplayer *a, float range, int32_t mot, int32_t per_mille, float cone, int32_t ev, int32_t t)
{
    if (!(a->ai.unk_6bc < range) || a->spr.id == mot || !yen_ready(a) || yen_rnd(1000) >= per_mille || (cone > 0.0f && !yen_faces(a, cone))) return 0;
    yen_strike(a, mot, ev, t, 25, 0);
    a->ai.timer3++;
    return 1;
}

static void acts_68(gplayer *a)
{
    gai *x = &a->ai;
    if (x->unk_690 == 302 && x->unk_694 == 20) x->unk_690 = 2;
    if (!x->unk_690) {
        x->unk_694 = 1;
        x->unk_690 = 2;
        if (x->cnt3) {                                                 /* back to its place */
            memcpy(x->at2, a->spawn, 12);
            x->at2[1] = 0.0f;
            const float dx = xf32((long double)x->at2[0] - a->pos[0]), dy = x->at2[1], dz = xf32((long double)x->at2[2] - a->pos[2]);
            if (xf32(((long double)dy * dy + (long double)dx * dx) + (long double)dz * dz) > 0.0625f) {
                x->aim = 4;
                x->unk_690 = 0x400;
                x->mv.turn = xf32((long double)x->def0 * 4.0);
            } else {
                x->cnt3 = 0;
                x->mv.turn = x->def0;
            }
        }
    }
    if (x->unk_690 != 2 || x->cnt3) return;
    if ((long double)a->stats.max_hp * 0.9f > a->stats.hp) strikes_68(a, 25.0f, 7, 30, QUARTER, 2, 136);
    strikes_68(a, 15.0f, 8, 35, 0.0f, 1, 110);
    strikes_68(a, 15.0f, 301, 38, 0.0f, 1, 146);
    if (strikes_68(a, 12.0f, 300, 30, 0.0f, 1, 270)) {
        x->turn0 = 0.0f;
        x->timer = 0;
    }
    strikes_68(a, 5.0f, 304, 80, 0.0f, 1, 132);
    if (!((uint32_t)x->timer3 > 5) && !((long double)a->stats.max_hp * 0.2f < fild_u32((uint32_t)WAVES(a)->hurt))) return;
    if (a->spr.id == 302 || !yen_ready(a) || yen_rnd(1000) >= 200) return;
    WAVES(a)->hurt = 0;
    x->timer3 = 0;
    chan_motion(&a->spr, 302, 0);
    x->stance = 16;
    x->unk_690 = 16;
    x->unk_694 = 100;
    x->unk_680 = 100;
    x->cnt3 = 1;
}

/* YSF_00466f40: state 68 */
void yen_ai68(gplayer *a)
{
    YSF_TABLE(0x55c1ec, const float, walk_by, [3]) = { 0.8f, 0.9f, 1.0f };
    static const float turn_by[3] = { 0.9f, 0.95f, 1.0f }, turn_7[3] = { 0.28f, 0.29f, 0.3f };
    gai *x = &a->ai;
    const int32_t hard = *g_yen.difficulty;
    if (a->unk_590) return;
    if (x->clock < 10) {
        a->coll.flags &= ~0x80u;
        if (x->clock == 9) a->coll.flags |= 0x80u;
    }
    a->unk_470 = 1;
    if (a->touch & 2u) {
        x->timer2++;
        if (a->spr.id != 302 && (uint32_t)x->timer2 > 3 && yen_ready(a)) {
            x->timer2 = 0;
            yen_strike(a, 302, 1, 132, 25, 0);
        }
    }
    if (x->state == 0) {
        yen_start(a, 65, 1);
        x->mv.turn = xf32((long double)turn_by[hard] * x->mv.turn);
        x->mv.walk = xf32((long double)walk_by[hard] * x->mv.walk);
        x->def0 = x->mv.turn;
        x->unk_730 = x->mv.base;
        memcpy(a->spawn, a->pos, 12);
        x->idle = 2;
        ai_reset2(a);
    } else if (x->state == 1) ai_idle(a);
    else if (x->state == 2) acts_68(a);
    int32_t *cue = &a->spr.cue;
    if (cue[0]) {
        cue[0] = 0;
        shakes(22, 0.2f, 0.0f);
        stones(a, hard * 2 + 6, 360, 24, 6);
    }
    if (cue[1]) {
        cue[1] = 0;
        shakes(22, 0.2f, 0.0f);
        stones(a, hard * 2 + 6, 360, 24, 6);
    }
    if (cue[2]) {
        cue[2] = 0;
        shakes(28, 0.225f, 0.0f);
        stones(a, hard * 2 + 24, 360, 26, 8);
    }
    if (a->spr.id == 7) {
        x->mv.turn = xf32((long double)turn_7[hard] * x->def0);
        if (x->unk_694 == 120) {
            shakes(40, 0.05f, 0.05f);
            g_yen.sway[0] = 0.5f;
            g_yen.sway[1] = -0.01f;
        }
    } else x->mv.turn = x->def0;
    if (a->spr.id == 8 && x->unk_694 == 30) hail(a);
    if (a->spr.id == 300) circles_68(a);
    if (a->spr.id == 301) {
        if (x->unk_694 == 76) two_shots(a, 0.015f, 0.001f, 290.0f);
        if (x->unk_694 == 56 && hard > 0) two_shots(a, 0.02f, 0.001f, 195.0f);
        if (x->unk_694 == 36 && hard == 2) two_shots(a, 0.0225f, 0.0025f, 110.0f);
    }
    if (a->spr.id == 304 && x->unk_694 == 102) stones(a, hard * 2 + 24, 140, 24, 6);
    if (a->stats.hp == x->bar_hp) return;
    WAVES(a)->hurt = (int32_t)(int64_t)(((long double)x->bar_hp - a->stats.hp) + fild_u32((uint32_t)WAVES(a)->hurt));
    shows_hp(a);
}

/* ---- state 69: a duellist, met twice (0x5c567c: 1, 2): the second time (late) with other motions and a ring of eight ---- */
static void says(const char *v)
{
    if (0.0f < *g_yen.hp) yvoice_say(v, 0x400);
}
static uint8_t late(void) { return *g_yen.duel > 1; }
static uint8_t half_down(const gplayer *a) { return (long double)a->stats.max_hp * 0.5 > a->stats.hp; }
static uint8_t striking(int32_t m) { return m == 7 || m == 8 || m == 311 || (m >= 300 && m <= 306); }
static void to_player(gplayer *a)
{
    const float *p = g_ydmg.players[0]->pos;
    for (int i = 0; i < 3; i++) a->ai.dir[i] = xf32((long double)p[i] - a->pos[i]);
    a->heading = a->yaw = xf32(crt_atan2(a->ai.dir[2], a->ai.dir[0]));
}
static void more(float *v) { *v = xf32((long double)*v + 1.0); }
static void act(gplayer *a, int32_t mot, int32_t ev, int32_t t)
{
    chan_motion(&a->spr, mot, 0);
    a->ai.unk_690 = ev;
    a->ai.unk_694 = t;
}

/* YSF_00469320: one shot at him, three from the third difficulty on */
void yen_throws(gplayer *a)
{
    static const float deg[3] = { 0.0f, 22.5f, -22.5f }, v2[3] = { 0.24f, 0.245f, 0.25f }, by2[3] = { 0.0024f, 0.00245f, 0.0025f };
    if (!g_ydmg.players[0]) return;
    const uint8_t l = late();
    const int32_t hard = *g_yen.difficulty;
    const float v = l ? v2[hard] : 0.25f, by = l ? by2[hard] : 0.0025f, x = a->pos[0], y = xf32((long double)a->pos[1] - 0.5), z = a->pos[2];
    for (int i = 0; i < 3; i++) {
        const float *p = g_ydmg.players[0]->pos;
        const float dx = xf32((long double)p[0] - a->pos[0]), dz = xf32((long double)p[2] - a->pos[2]);
        if (i >= 1 && *g_yen.difficulty <= 1) return;
        const float an = xf32((long double)deg[i] * DEG + xf32(crt_atan2(dz, dx)));
        float d[3] = { xf32(input_fcos(an)), 0.0f, xf32(input_fsin(an)) };
        vec3_normalize(d, d);
        xx_projectile(a, 2, l ? 11 : 34, x, y, z, d[0], d[1], d[2], v, by, 0.0f, 0.0f, 3.0f, 0, 0, 1, DEG, 1.0f, 0.0f, 12.0f, 0.0f);
    }
}

static void guards(gplayer *a)                                          /* motion 6 */
{
    a->ai.hits6 = 0;
    a->ai.stance = 6;
}
static void answers(gplayer *a)                                         /* the strike out of the guard */
{
    if (late()) more(&a->ai.unk_734);
    a->ai.stance = 0;
    act(a, late() ? 304 : 302, 1, 136);
    a->ai.unk_680 = 147 - *g_yen.difficulty * 5;
}

static void touched_69(gplayer *a)
{
    static const char *const hurt[4] = { "vo_03221", "vo_03222", "vo_03223", "vo_03224" };
    gai *x = &a->ai;
    if (a->touch & 2u) {
        if (0.0f < *g_yen.hp && a->spr.id != 304 && a->spr.id != 6) yvoice_say(hurt[yen_rnd(4)], 0x400);
        x->hits++;
        if ((uint32_t)x->hits > 6) {
            x->hits = 0;
            if (half_down(a)) {
                x->hits6 = 0;
                x->timer3 = 1;
            } else {
                guards(a);
                says("vo_03216");
                act(a, 6, 2, 60);
            }
        }
    }
    if ((a->touch & 2u) || !(a->touch & 4u) || a->spr.id != 6) return;
    x->hits6++;
    x->unk_694 += 3;
    if ((uint32_t)x->hits6 <= (uint32_t)(2 - *g_yen.difficulty)) return;
    x->hits6 = 0;
    if (half_down(a) && !yen_rnd(2)) {
        x->timer3 = 1;
        return;
    }
    says("vo_03218");
    answers(a);
}

static void eight(gplayer *a)
{
    static const float v[3] = { 0.2f, 0.225f, 0.25f }, by[3] = { 0.002f, 0.00225f, 0.0025f };
    const int32_t hard = *g_yen.difficulty;
    float an = a->yaw;
    gs_play_at(245, a->pos);
    for (int i = 0; i < 8; i++) {
        an = xf32((long double)an + QUARTER);
        float d[3] = { xf32(input_fcos(an)), 0.0f, xf32(input_fsin(an)) };
        vec3_normalize(d, d);
        xx_projectile(a, 1, 11, a->pos[0], a->pos[1], a->pos[2], d[0], d[1], d[2], v[hard], by[hard], 0.0f, 0.0f, 1.0f, 38, 9, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

static void turns_69(gplayer *a)                                        /* a throw's (311, 300) and the rush's (305) turns to him */
{
    gai *x = &a->ai;
    if (late()) {
        if (a->spr.id == 305) {
            if (x->unk_694 == 118) {
                says("vo_03213");
                to_player(a);
                x->unk_690 = 2;
            } else if (x->unk_694 == 110) x->unk_690 = 1;
        }
        if (a->spr.id == 303 && x->unk_694 == 25) eight(a);
        return;
    }
    if (a->spr.id == 311 && x->unk_694 == 126) {
        to_player(a);
        x->unk_690 = 2;
        chan_motion(&a->spr, 300, 0);
        x->stance = 300;
    }
    if (a->spr.id == 300 && x->unk_694 == 100) {
        says("vo_03213");
        to_player(a);
        x->unk_690 = 1;
    }
}

static void steps_69(gplayer *a)                                        /* the next step */
{
    gai *x = &a->ai;
    x->aim = 2;
    if (x->clock < 60) {
        x->unk_690 = 2;
        x->unk_694 = 1;
    } else if (x->stance == 6 || x->stance == (late() ? 302 : 3)) {
        if (3.0f > x->unk_6bc) answers(a);
        else {
            if (x->stance == 6) act(a, 308, 2, 11);
            x->stance = 0;
        }
    } else if (x->stance == (late() ? 305 : 300) && x->hits) {
        guards(a);
        says("vo_03217");
        act(a, 6, 2, 60);
    } else {
        x->unk_690 = 0x400;
        x->unk_694 = yen_rnd(30) + 30;
        if (yen_rnd(100) < 7 && 6.0f < x->unk_6bc) {
            x->unk_690 = 2;
            x->unk_694 = yen_rnd(20) + 20;
        }
    }
}

static void vanishes(gplayer *a)                                        /* phase 1: it fades and runs to at2 */
{
    gai *x = &a->ai;
    says("vo_03208");
    if (++x->timer == 1) {
        if (late()) more(&x->unk_734);
        yen_throws(a);
    }
    if ((uint32_t)a->spr.mark >= 1) {
        a->alpha = xf32((long double)x->turn0 * 0x1.010102p-8f);
        x->turn0 = xf32((long double)x->turn0 - 25.0);
        if (0.0f > x->turn0) x->turn0 = 0.0f;
    }
    const float dx = xf32((long double)x->at2[0] - a->pos[0]), dy = xf32((long double)x->at2[1] - 0.0f), dz = xf32((long double)x->at2[2] - a->pos[2]);
    if (xf32(((long double)dy * dy + (long double)dx * dx) + (long double)dz * dz) > 0.16000001f && (uint32_t)x->timer < (uint32_t)(yen_rnd(40) + 20) &&
        !(a->pos[0] == x->floor[0] && a->pos[1] == x->floor[1] && a->pos[2] == x->floor[2])) {
        x->wait = 1;
        x->aim = 4;
        *(uint32_t *)(void *)((uint8_t *)a + 0x4c8) |= 1u;
    } else {
        x->wait = 9;
        x->phase = 0;
        chan_motion(&a->spr, 314, 0);
        x->aim = 0;
    }
    x->unk_690 = 0x800;
    x->unk_694 = 1;
    memcpy(x->floor, a->pos, 12);
}

static uint8_t may_69(const gplayer *a, float cone) { return yen_ready(a) && yen_faces(a, cone); }
static void waits_69(gplayer *a, int32_t n) { a->ai.unk_680 = n - *g_yen.difficulty * 5; }
static void cuts(gplayer *a)                                            /* motion 7 */
{
    static const char *const cry[5] = { "vo_03206", "vo_03207", "vo_03209", "vo_03210", "vo_03211" };
    if (0.0f < *g_yen.hp) yvoice_say(cry[yen_rnd(5)], 0x400);
    act(a, 7, 2, 110);
    waits_69(a, 128);
    a->ai.def0 = 0.0f;
}
static void leaps(gplayer *a, int32_t mot)                              /* 302, 303 of the second time */
{
    act(a, mot, 1, 60);
    waits_69(a, 78);
    a->ai.def0 = 0.0f;
}
static void cries_69(const gplayer *a) { says(a->ai.def0 == 0.0f ? "vo_03214" : "vo_03215"); }

static void strikes_first(gplayer *a)
{
    gai *x = &a->ai;
    const float d = x->unk_6bc;
    if (1.25f >= d && a->spr.id == 1) {
        if (!may_69(a, QUARTER)) return;
        if (yen_rnd(10) < 8) cuts(a);
        else {
            x->stance = 3;
            act(a, 3, 1, 28);
            x->def0 = 0.0f;
        }
    } else if (3.0f > d && a->spr.id != 7) {
        if (may_69(a, QUARTER)) cuts(a);
    } else if (6.0f > d && a->spr.id != 311) {
        if (!yen_ready(a) || yen_rnd(1000) >= 120) return;
        x->hits = 0;
        to_player(a);
        act(a, 311, 1, 156);
        waits_69(a, 176);
        x->def0 = 0.0f;
    } else if (d >= 4.25f && a->spr.id != 301) {
        if (!yen_ready(a) || !(2.0f > x->def0)) return;
        cries_69(a);
        if (!yen_faces(a, 0x1.921fb6p+0f)) return;
        to_player(a);
        chan_motion(&a->spr, 301, 0);
        x->unk_690 = 2;
        x->unk_694 = yen_rnd(3) > 0 ? 14 : 18;
        x->unk_680 = x->unk_694 + 8 - *g_yen.difficulty * 3;
        more(&x->def0);
    }
}

static void strikes_second(gplayer *a)
{
    gai *x = &a->ai;
    const float d = x->unk_6bc;
    if (1.25f >= d && a->spr.id == 1) {
        if (!may_69(a, QUARTER)) return;
        more(&x->unk_734);
        if (yen_rnd(1000) < 750) cuts(a);
        else leaps(a, 302);
    } else if (3.0f > d && a->spr.id != 7 && a->spr.id != 302) {
        if (!may_69(a, QUARTER)) return;
        more(&x->unk_734);
        cuts(a);
    } else if (6.0f > d && a->spr.id != 303 && a->spr.id != 311) {
        if (!yen_ready(a) || yen_rnd(1000) >= 120) return;
        more(&x->unk_734);
        const int32_t r = yen_rnd(2);
        to_player(a);
        if (!r) {
            leaps(a, 303);
            return;
        }
        says("vo_03213");
        act(a, 311, 2, 70);
        waits_69(a, 88);
        x->def0 = 0.0f;
    } else if (d >= 4.25f && a->spr.id != 306) {
        if (!yen_ready(a) || yen_rnd(1000) >= 120 || !yen_faces(a, 0x1.921fb6p+0f)) return;
        more(&x->unk_734);
        if (!(2.0f > x->def0)) return;
        cries_69(a);
        act(a, 306, 1, 30);
        waits_69(a, 48);
        more(&x->def0);
    } else if (x->unk_734 >= 5.0f && a->spr.id != 305) {
        if (!yen_ready(a) || yen_rnd(1000) >= 120 || !yen_faces(a, 0x1.921fb6p+0f)) return;
        x->hits = 0;
        x->unk_734 = 0.0f;
        to_player(a);
        x->stance = 305;
        act(a, 305, 2, 156);
        x->unk_680 = 174;
        x->def0 = 0.0f;
    }
}

static void slips_away(gplayer *a)                                      /* below half its HP: a place with ground near him, phase 1 */
{
    static const float down[3] = { 0.0f, -50.0f, 0.0f };
    gai *x = &a->ai;
    if (!half_down(a)) return;
    if (!(a->alpha == 1.0f && x->unk_6bc > 3.5f && x->unk_690 == 0x400 && !striking(a->spr.id)) && !x->timer3) return;
    if (yen_rnd(1000) >= 250 && !x->timer3) return;
    x->phase++;
    if (!late()) x->hits = 0;
    x->timer3 = 0;
    gray ray;
    do {
        if (yen_rnd(100) >= 20 && (uint32_t)x->timer2 < 4) {
            x->timer2++;
            x->at2[0] = xf32((long double)random_range(-3.5f, 3.5f) + x->at2[0]);
            x->at2[2] = xf32((long double)random_range(-3.5f, 3.5f) + x->at2[2]);
        } else {
            const float *p = g_ydmg.players[0]->pos;
            x->timer2 = 0;
            for (int i = 0; i < 3; i++) x->at2[i] = xf32(((long double)p[i] - a->pos[i]) * 0.95f + a->pos[i]);
        }
        x->at2[1] = xf32((long double)x->at2[1] + 5.0);
        ray_init(&ray, x->at2, down);
    } while (!ray_cast_a(&ray));
    x->at2[1] = 0.0f;
    chan_set(&a->spr, 313);
    for (int i = 0; i < 3; i++) x->dir[i] = xf32((long double)x->at2[i] - a->pos[i]);
    a->heading = a->yaw = xf32(crt_atan2(x->dir[2], x->dir[0]));
    x->timer = 0;
}

static void stands_69(gplayer *a)
{
    gai *x = &a->ai;
    const int32_t hard = *g_yen.difficulty;
    if (!(a->alpha == 1.0f)) {
        a->alpha = xf32((long double)x->turn0 * 0x1.010102p-8f);
        x->turn0 = xf32((long double)x->turn0 + 25.0);
        if (x->turn0 > 255.0f) x->turn0 = 255.0f;
    }
    if (x->clock < 60) return;
    if (!x->cnt3 && yen_rnd(1000) < (late() ? (hard * 3 + 12) * 2 : hard * 2 + 6) && 5.0f >= x->unk_6bc && a->spr.id != 6 && !striking(a->spr.id) &&
        a->on_ground == 1 && yen_faces(a, QUARTER)) {
        if (late()) {
            more(&x->unk_734);
            x->stance = 302;
            leaps(a, 302);
            x->cnt3 = 100;
        } else {
            x->stance = 3;
            act(a, 3, 1, 18);
            x->def0 = 0.0f;
            x->cnt3 = 120;
        }
    }
    if (late()) strikes_second(a);
    else strikes_first(a);
    slips_away(a);
}

static void acts_69(gplayer *a)
{
    gai *x = &a->ai;
    if (!x->unk_690 && !x->phase) steps_69(a);
    if (x->phase == 1) vanishes(a);
    else if (!x->phase) stands_69(a);
}

/* YSF_00469500: state 69 */
void yen_ai69(gplayer *a)
{
    gai *x = &a->ai;
    if (a->unk_590) return;
    touched_69(a);
    turns_69(a);
    if (x->cnt3) x->cnt3--;
    x->mv.turn = a->spr.id == 7 ? xf32(((long double)*g_yen.difficulty * 0.2f + 0.2f) * x->unk_730) : x->unk_730;
    if (x->state == 0) {
        int32_t level;
        memcpy(&level, *g_yen.actors + 0xa060, 4);
        enemy_stats(a, (uint32_t)(level - 14), late() ? 42 : 13);
        a->coll.flags = 0x88;
        a->coll.mask = 0x2f;
        a->steps = 0;
        a->flags16c = 0x1180000;
        yen_start(a, 66, 0);
        x->turn0 = 255.0f;
        x->unk_730 = x->mv.turn;
        x->idle = 2;
        ai_reset2(a);
        says("vo_03205");
    } else if (x->state == 1) ai_idle(a);
    else if (x->state == 2) acts_69(a);
    if (a->stats.hp == x->bar_hp) return;
    const long double half = (long double)a->stats.max_hp * 0.5;
    if (0.0f < *g_yen.hp && x->bar_hp > half && a->stats.hp <= half) yvoice_say(*g_yen.duel == 2 ? "vo_03220" : "vo_03219", 0x400);
    shows_hp(a);
}

/* ---- state 70: phases 0 turns, 1 comes near, 2, 3 leap (300: 9 from above, 10 the ricochet), 4 the breath, 5 the leap's strike, 6 the bite, 8 gets away, 11 calls
 * for others (kinds 58, 63: AI state 4, which only run through) ---- */
#define PI_F 3.1415927f
#define HALF_PI 1.5707964f
#define STEP(a) ((a)->ai.phase_was)                                 /* the phase's step */
#define FLING(a) ((a)->ai.floor)                                    /* the ricochet's velocity */
#define CALLS(a) (*(int32_t *)(void *)&(a)->ai.vel[0])              /* the calls since it called, 0: never */
static const float s_nil[3], s_ones[3] = { 1.0f, 1.0f, 1.0f };
static uint8_t under_half(const gplayer *a) { return (long double)a->stats.max_hp * 0.5 > a->stats.hp; }
static float to_him(const gplayer *a) { return xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0])); }
static uint8_t looks_left(const gplayer *a) { return 0.0f > input_fcos(a->heading); }
static uint8_t behind(const gplayer *a) { return input_fcos(a->heading) * a->ai.vec[0] < 0.0; }
static void turns_to(gplayer *a, float rate, float an) { a->heading = ang_turn(rate, a->heading, an); }
static uint8_t nearer_0(float an) { return (long double)an * an < 2.4674013f; }     /* than to pi */
static float level_with(const gplayer *a) { return xf32((long double)g_ydmg.players[0]->pos[2] - a->pos[2]); }
static void drifts(gplayer *a)                                      /* in the air: pushed toward his depth */
{
    const float dz = level_with(a);
    if (dz < -0.75f) a->push_v[2] = xf32((long double)a->push_v[2] - 0.5);
    else if (dz > 0.75f) a->push_v[2] = xf32((long double)a->push_v[2] + 0.5);
}
static void jumps_70(gplayer *a)
{
    a->vy = 0.3f;
    a->vy_prev = 0.3f;
    a->pos[1] = xf32((long double)a->pos[1] + 0.3f);
    a->on_ground = 0;
    a->spr.unk_ba = 1;
}
static uint8_t wall_at(const gplayer *a, float dx)
{
    const float from[3] = { a->pos[0], xf32((long double)a->pos[1] + 1.0), a->pos[2] }, d[3] = { dx, 0.0f, 0.0f };
    gray ray;
    ray_init(&ray, from, d);
    return ray_cast_a(&ray);
}
static void steps(gplayer *a, int32_t phase)
{
    a->ai.phase = phase;
    STEP(a) = 0;
}

static void picks_70(gplayer *a, float dist)                                   /* the next phase, by the distance and what he does */
{
    gai *x = &a->ai;
    const gplayer *p = g_ydmg.players[0];
    const uint8_t near4 = 4.0f > dist;
    const float dz = level_with(a);
    enum { STANDS = -1, RISES, HANGS, FALLS } him = STANDS;
    STEP(a) = 0;
    if (!p->on_ground) him = xf32(__builtin_fabsl((long double)p->vy)) < 0.1f ? HANGS : 0.0f < p->vy ? RISES : FALLS;
    if (!near4) {
        const int32_t r = yen_rnd(under_half(a) ? 375 : 300);
        x->phase = r < 100 ? 6 : r < 200 ? 4 : !under_half(a) || r < 300 ? 5 : 11;
        return;
    }
    if (him == RISES && !(dz < 1.0f)) x->phase = dz < 3.0f ? 5 : 8;
    else if (him == HANGS) x->phase = 3.0f > dz ? (yen_rnd(150) >= 100) + 4 : 5;
    else x->phase = (yen_rnd(200) < 100) * 2 + 4;
}

static void comes_near(gplayer *a, float dist)                      /* phase 1 */
{
    gai *x = &a->ai;
    float side = level_with(a);
    side = side < -0.75f ? -0.5f : side > 0.75f ? 0.5f : 0.0f;
    uint8_t off = 0;
    x->aim = 1;
    if (dist > 6.0f) {
        if (x->unk_690 != 1 || dist > 7.0f) x->unk_690 = 0x800;
    } else x->unk_690 = 1;
    float an;
    if (x->unk_690 != 1) an = xf32(crt_atan2(side, input_fcos(a->heading) < 0.0f ? -1.0f : 1.0f));
    else if (-8.0f < a->pos[2]) {
        x->unk_690 = 0x800;
        an = -HALF_PI;
        off = 1;
    } else an = looks_left(a) ? PI_F : 0.0f;
    turns_to(a, x->mv.turn, an);
    if (dist > 6.0f || off) return;
    if (dist < 5.0f) {
        if (!a->on_ground) return;
        const int32_t n = (long double)a->stats.max_hp * 0.5 < a->stats.hp ? 250 : 500, r = yen_rnd(n + 700);
        STEP(a) = 0;
        const uint8_t wall = wall_at(a, input_fcos(a->heading) < 0.0f ? -8.0f : 8.0f);
        if (r < n + 200 && !wall) {
            x->phase = r < n ? 3 : 2;
            return;
        }
    } else {
        if (x->unk_680 || !a->on_ground) return;
        x->unk_680 = 10;
        STEP(a) = 1;
        if (yen_rnd(1000) >= 350) return;
    }
    picks_70(a, dist);
}

static void lands_70(gplayer *a)                                    /* down again: away from him if it does not face him */
{
    a->ai.unk_690 = 1;
    a->spr.stop = -1;
    STEP(a) = 0;
    a->ai.phase = behind(a) ? 8 : 0;
}

static void hops_70(gplayer *a)                                     /* phase 2 */
{
    gai *x = &a->ai;
    x->unk_690 = 0x800;
    x->aim = 1;
    if (!STEP(a)) {
        chan_motion(&a->spr, 3, 0);
        if (a->spr.id != 3) return;
        STEP(a) = 1;
        x->unk_680 = yen_rnd(30) + 60;
        return;
    }
    if ((!(uint32_t)a->spr.mark && a->spr.id == 3) || !a->on_ground) return;
    x->unk_690 = 1;
    steps(a, behind(a) ? 8 : 0);
}

static void flings_70(gplayer *a)                                   /* phase 10 starts: 38 .. 50 degrees up, by the difficulty as fast */
{
    gai *x = &a->ai;
    const int32_t hard = *g_yen.difficulty;
    chan_motion(&a->spr, 304, 0);
    steps(a, 10);
    jumps_70(a);
    while (a->heading >= 3.1415927f) a->heading = xf32((long double)a->heading - 6.2831855f);
    while (a->heading < -3.1415927f) a->heading = xf32((long double)a->heading + 6.2831855f);
    a->heading = nearer_0(a->heading) ? 0.0f : PI_F;
    const float v = xf32(((long double)x->mv.run * x->mv.base) * ((long double)hard * 0.5 + 2.0)), an = random_range(0.68539816f, 0.8853982f);
    FLING(a)[1] = xf32(input_fcos(an) * v);
    const float flat = xf32(__builtin_fabsl((long double)xf32(input_fsin(an) * v)));
    FLING(a)[0] = xf32(input_fcos(a->heading) * flat);
    FLING(a)[2] = xf32(input_fsin(a->heading) * flat);
    x->unk_694 = yen_rnd(330) + 330 - hard * 45;
    x->unk_680 = yen_rnd(30) + x->unk_694 + 75 - hard * 35;
}

static void leaps_70(gplayer *a)                                    /* phase 3 */
{
    gai *x = &a->ai;
    x->unk_690 = 0x800;
    x->aim = 1;
    switch (STEP(a)) {
    case 0:
        a->spr.unk_ba = 1;
        chan_motion(&a->spr, 3, 0);
        if (a->spr.id != 3) break;
        STEP(a) = 1;
        x->unk_694 = 60;
        x->unk_680 = yen_rnd(30) + 60;
        break;
    case 1:
        if (a->spr.id != 3) {
            steps(a, 0);
            break;
        }
        if (!(0.01f > a->vy) || a->on_ground) break;
        chan_motion(&a->spr, 300, 0);
        if (a->spr.id != 300) break;
        a->spr.stop = 2;
        STEP(a) = 2;
        break;
    case 2: {
        if (a->spr.id != 300 || a->spr.mark != 1) break;
        const int32_t n = input_fcos(a->heading) * x->vec[0] > 0.0 ? 750 : 300;
        if (under_half(a) && yen_rnd(1000) < 250) flings_70(a);
        else if (yen_rnd(1000) < n) {
            chan_motion(&a->spr, 302, 0);
            steps(a, 9);
            jumps_70(a);
            a->heading = to_him(a);
        } else {
            STEP(a) = 3;
            jumps_70(a);
        }
        break;
    }
    case 3:
        if (!(uint32_t)a->spr.mark || !(0.01f > a->vy)) break;
        mot_start(&a->spr, a, 2);
        a->spr.stop = 3;
        STEP(a) = 4;
        break;
    case 4:
        if (!a->on_ground) break;
        mot_start(&a->spr, a, 3);
        a->spr.stop = -1;
        STEP(a) = 5;
        break;
    case 5:
        if (!a->on_ground) break;
        x->unk_690 = 1;
        STEP(a) = 2;
        a->spr.mark = 1;
        break;
    }
    if ((uint32_t)STEP(a) < 3 && (uint32_t)a->spr.mark && a->on_ground) lands_70(a);
}

static void breath(gplayer *a, float rx, float ry)
{
    static const float at[3] = { 0.0f, -1.0f, -9.5f }, size[3] = { 0.6f, 0.6f, 0.6f };
    const float rot[3] = { rx, ry, 0.0f };
    void *fx = fx_spawn(56, s_nil, s_nil, s_ones, 0, 1, &a->stats, 0.0f, 1.0f, 1, 0, -1);
    if (fx) yfx_attach(fx, a->rot, at, rot, size, 1);
}

static void breathes(gplayer *a)                                    /* phase 4 */
{
    gai *x = &a->ai;
    const int32_t hard = *g_yen.difficulty;
    x->aim = 1;
    x->unk_690 = 1;
    if (!STEP(a)) {
        chan_motion(&a->spr, 8, 0);
        a->spr.mark = 0;
        x->unk_694 = 110 - hard * 15;
        STEP(a) = 1;
        x->unk_680 = yen_rnd(25) + x->unk_694;
    } else if (STEP(a) == 1) {
        const float an = to_him(a);
        turns_to(a, xf32((long double)x->mv.turn * 0.125), an);
        if (a->spr.id != 8 || x->unk_694 == 2) STEP(a) = 2;
    } else if (x->unk_694 == 2) steps(a, 0);
    if (a->spr.id != 8 || a->spr.mark != 1) return;
    a->spr.mark = 2;
    if (!hard) breath(a, 0.0f, 0.0f);
    if (hard != 1 && hard != 2) return;
    for (int i = -1; i < 2; i++) breath(a, 0.0f, xf32((long double)i * 0.25));
    if (hard == 2) breath(a, 0.125f, 0.0f);
}

static void pounces(gplayer *a)                                     /* phase 5 */
{
    gai *x = &a->ai;
    x->aim = 1;
    x->unk_690 = a->on_ground ? 0x800 : 1;
    if (!STEP(a)) {
        chan_motion(&a->spr, 301, 0);
        a->spr.stop = 1;
        x->unk_694 = 43;
        x->unk_690 = 1;
        x->unk_680 = yen_rnd(30) + x->unk_694;
        STEP(a) = 1;
    } else if (STEP(a) == 1) {
        if (a->spr.mark == 1 && a->on_ground) {
            a->spr.mark = 2;
            a->spr.stop = -1;
        }
        if ((a->spr.id == 301 && x->unk_694 != 2) || !a->on_ground) return;
        STEP(a) = 2;
        a->spr.stop = -1;
    } else if (x->unk_694 == 2) {
        steps(a, 0);
        a->spr.stop = -1;
    }
}

static void bites_70(gplayer *a)                                    /* phase 6 */
{
    gai *x = &a->ai;
    x->aim = 0;
    x->unk_690 = 2;
    if (!STEP(a)) {
        chan_motion(&a->spr, 7, 0);
        x->unk_694 = 60;
        x->unk_690 = 1;
        x->unk_680 = yen_rnd(30) + x->unk_694;
        STEP(a) = 1;
        return;
    }
    if (STEP(a) != 1) return;
    if (a->spr.mark) x->unk_690 = 1;
    if (x->unk_694 != 2 && a->spr.id == 7) return;
    steps(a, 0);
    if (yen_faces(a, 0.7853982f) && !yen_rnd(3)) x->phase = 5;
}

static void gets_away(gplayer *a, float dist)                       /* phase 8: straight on until a wall or past him */
{
    a->ai.aim = 1;
    a->ai.unk_690 = 0x800;
    const float dx = input_fcos(a->heading) < 0.0f ? -3.0f : 3.0f;
    if ((behind(a) && dist > 7.0f) || wall_at(a, dx)) steps(a, 0);
    turns_to(a, a->ai.mv.turn, looks_left(a) ? PI_F : 0.0f);
}

static void falls_on(gplayer *a)                                    /* phase 9 */
{
    gai *x = &a->ai;
    const int32_t hard = *g_yen.difficulty;
    x->aim = 1;
    x->unk_690 = x->cnt3 == 1 ? 1 : 0x800;
    switch (STEP(a)) {
    case 0:
        if (!(uint32_t)a->spr.mark || !(0.01f > a->vy)) break;
        mot_start(&a->spr, a, 2);
        a->spr.stop = -1;
        STEP(a) = 1;
        a->vy = xf32((long double)a->vy - 0.2f);
        if (!(2.5f > a->pos[1])) break;
        chan_set(&a->spr, 3);
        mot_start(&a->spr, a, 2);
        STEP(a) = 2;
        break;
    case 1:
        if (2.0f > a->pos[1]) ai_attack(a, 2, 1.0f, 5.0f, 1.0f, 1.5f, -1.5f, 0.5f, 0.0f, 2, 0);
        if (!a->on_ground) break;
        chan_motion(&a->spr, 303, 0);
        STEP(a) = 2;
        shakes(20, 0.2f, 0.0f);
        gs_play_at(396, a->pos);
        {
            const float at[3] = { a->pos[0], a->pos[1], xf32((long double)a->pos[2] - 2.5) };
            fx_spawn(378, at, s_nil, s_ones, 0, 1, &a->stats, 5.0f, 1.0f, 2, 0, -1);
        }
        break;
    case 2:
        x->unk_690 = 1;
        if (!a->on_ground) break;
        if (x->cnt3 == 1) {                                             /* out of the ricochet: stunned */
            x->cnt3 = 0;
            x->unk_694 = yen_rnd(30) + 75 - hard * 35;
            x->unk_680 = yen_rnd(30) + x->unk_694;
            x->stun = 1;
            x->state = 3;
            a->flags16c &= ~0x80000u;
            chan_set(&a->spr, 315);
            const float rot[3] = { 0.0f, xf32(-1.5707964f - (long double)a->yaw), 0.0f };
            static const float size[3] = { 0.8f, 0.8f, 0.8f };
            yen_rides(a, fx_spawn(37, a->pos, rot, size, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1));
        } else {
            x->unk_694 = yen_rnd(30) + 45 - hard * 15;
            x->unk_680 = yen_rnd(30) + 45 - hard * 15;
            STEP(a) = 3;
        }
        break;
    case 3:
        x->unk_690 = 1;
        if (x->unk_694 != 2) break;
        STEP(a) = 0;
        a->spr.mark = 1;
        break;
    }
    if (!STEP(a) && (uint32_t)a->spr.mark && a->on_ground) lands_70(a);
}

static void bounces(float *v, const float *at)
{
    *v = xf32(-1.0 * (long double)*v);
    gs_play_at(402, at);
}

static void ricochets(gplayer *a)                                   /* phase 10: off the view's sides, the floor and 7.5 up */
{
    gai *x = &a->ai;
    float *v = FLING(a), cam[3];
    if (STEP(a)) return;
    if (a->spr.mark == 1 && a->spr.id == 304) {
        void *fx = fx_spawn(250, s_nil, s_nil, s_ones, 0, 1, &a->stats, 2.0f, 1.0f, 2, 0, -1);
        if (fx) {
            static const float at[3] = { 0.0f, -1.0f, 0.0f };
            const float c = xf32(input_fcos(a->heading)), s = xf32(input_fsin(a->heading));
            const float on = xf32(((long double)v[0] * c + (long double)v[1] * 0.0) + (long double)v[2] * s);
            const float rot[3] = { 0.0f, 0.0f > on ? PI_F : 0.0f, 0.0f };
            yfx_attach(fx, a->rot, at, rot, NULL, 1);
        }
        a->spr.mark = 2;
    }
    x->unk_690 = 1;
    x->aim = 1;
    a->unk_46f = 1;
    const float px = xf32((long double)a->pos[0] + v[0]), py = xf32((long double)v[1] + a->pos[1]);
    gcam_subject(*g_yai.subject, cam);
    if (px > 22.5f || (long double)cam[0] + 10.0 < px) {
        if (0.0f < v[0]) bounces(&v[0], a->pos);
    } else if ((-22.5f > px || (long double)cam[0] - 10.0 > px) && 0.0f > v[0]) bounces(&v[0], a->pos);
    if (py > 7.5f) {
        if (0.0f < v[1]) bounces(&v[1], a->pos);
    } else if (py < -0.55f && 0.0f > v[1]) bounces(&v[1], a->pos);
    const uint8_t whole = a->spr.mark != 0;
    for (int i = 0; i < 3; i++) a->pos[i] = xf32((long double)a->pos[i] + (whole ? v[i] : xf32((long double)v[i] * 0.5)));
    drifts(a);
    if (a->spr.id == 304 && x->unk_694 != 2) return;
    steps(a, 9);
    chan_motion(&a->spr, 302, 0);
    a->move_v[0] = xf32((long double)v[0] * 5.0 + a->move_v[0]);
    a->vy = xf32((long double)v[1] * 0.1f);
    x->cnt3 = 1;
    a->unk_46f = 0;
}

static void in_a_flash(const gplayer *a, float x, float y, float z)   /* effect 304 upright, by the side of the arena */
{
    const float at[3] = { x, y, z }, rot[3] = { HALF_PI, x < 0.0f ? HALF_PI : -HALF_PI, 0.0f };
    fx_spawn(304, at, rot, s_ones, 0, 1, &a->stats, 0.0f, 0.0f, 0, 0, -1);
}

static void sends_one(gplayer *a)
{
    const float x = a->ai.timer3 ? -23.5f : 23.5f, y = random_range(0.0f, 1.5f), z = random_range(-10.0f, -8.0f);
    const float an = 0.0f > x ? 0.0f : PI_F;
    uint32_t u[3];
    memcpy(u, &x, 4);
    memcpy(u + 1, &y, 4);
    memcpy(u + 2, &z, 4);
    gplayer *c = yactor_spawn(yen_rnd(2) ? 58 : 63, u[0], u[1], u[2], (int32_t)an, (uint32_t)a->stats.level);
    if (!c) return;
    yen_start(c, 67, 1);
    c->heading = an;
    c->state = 70;
    c->ai.state = 4;
    c->flags16c |= 0x2080040u;
    c->stats.def = 999.0f;
    c->alpha = 0.0f;
    in_a_flash(a, x, y, z);
    SHOWN(c) = 1;
}

static void calls_others(gplayer *a)                                /* phase 11 */
{
    gai *x = &a->ai;
    const uint32_t t = (uint32_t)STEP(a);
    x->unk_690 = 1;
    x->aim = 1;
    if (t == 0) {
        chan_motion(&a->spr, 305, 0);
        if (a->spr.id == 305) {
            STEP(a) = 1;
            x->timer3 = 0.0f > a->pos[0];
            CALLS(a) = 1;
        }
    } else if (t < 60) {
        STEP(a)++;
        if (t > 1) x->timer = 60;
    } else if (t < 180) {
        if (t == 90) {
            a->heading = x->timer3 ? PI_F : 0.0f;
            chan_motion(&a->spr, 301, 0);
        }
        if (t >= (uint32_t)x->timer) {
            x->timer += yen_rnd(13) + 7;
            sends_one(a);
        }
        STEP(a)++;
    } else if (t < 360) STEP(a)++;
    else if (t == 360) steps(a, 0);
    if (a->spr.id != 301 || a->spr.mark != 1) return;
    a->on_ground = 1;
    a->spr.mark = 2;
    ai_take_off(a, 0.3f);
}

static void acts_70(gplayer *a, float dist)
{
    gai *x = &a->ai;
    if ((uint32_t)x->unk_694 < 2) x->unk_694 = 2;
    switch (x->phase) {
    case 0: {
        x->unk_690 = 1;
        x->aim = 1;
        STEP(a) = 0;
        float an = to_him(a);
        while (an >= 3.1415927f) an = xf32((long double)an - 6.2831855f);
        while (an < -3.1415927f) an = xf32((long double)an + 6.2831855f);
        const float to = nearer_0(an) ? 0.0f : PI_F;
        turns_to(a, xf32((long double)x->mv.turn * 4.0), to);
        if (xf32(__builtin_fabsl((long double)ang_delta(a->heading, to))) < 0.19634955f) x->phase = 1;
        break;
    }
    case 1: comes_near(a, dist); break;
    case 2: hops_70(a); break;
    case 3: leaps_70(a); break;
    case 4: breathes(a); break;
    case 5: pounces(a); break;
    case 6: bites_70(a); break;
    case 8: gets_away(a, dist); break;
    case 9: falls_on(a); break;
    case 10: ricochets(a); break;
    case 11: calls_others(a); break;
    default: steps(a, 0); break;
    }
    if (!a->on_ground && a->spr.id != 304 && x->cnt3 != 1) x->unk_690 = 0x800;
}

static void runs_through(gplayer *a)                                /* AI state 4: a called one; in, across, out */
{
    static const float at[3] = { 0.0f, -0.55f, -0.7f }, size[3] = { 0.4f, 0.4f, 0.4f };
    gai *x = &a->ai;
    const int32_t hard = *g_yen.difficulty;
    x->timer3++;
    if (!x->phase) {
        if (1.0f > a->alpha) {
            const float al = xf32((long double)a->alpha + 0.05f);
            a->alpha = 1.0f > al ? al : 1.0f;
            if (a->alpha > 0.99f) {
                x->phase = 1;
                x->timer3 = 0;
            }
        }
    } else if (x->phase == 1) {
        const uint8_t left = looks_left(a);
        if (left ? -21.5f > a->pos[0] : 21.5f < a->pos[0]) {
            x->phase = 2;
            const float r = random_range(0.0f, 0.15f);
            a->on_ground = 1;
            ai_take_off(a, xf32((long double)r + 0.15f));
            const float px = xf32((long double)(0.0f > a->pos[0] ? -2.0f : 2.0f) + a->pos[0]);
            in_a_flash(a, px, xf32((long double)a->pos[1] + xf32((long double)r * 11.0)), a->pos[2]);
        } else if (hard > 0 && (left ? -18.5f < a->pos[0] : 18.5f > a->pos[0]) && a->on_ground && yen_rnd(1000) < 30)
            ai_take_off(a, hard == 2 && yen_rnd(2) ? 0.3f : 0.2f);
    } else if (x->phase == 2) {
        a->flags16c |= 0x1000u;
        if (0.0f < a->alpha) {
            const float al = xf32((long double)a->alpha - 0.05f);
            a->alpha = 0.0f > al ? 0.0f : al;
        } else actor_kill((gobj *)(void *)a);
    }
    ai_walk(a, 0, 0);
    ai_attack(a, 2, 1.0f, 1.0f, 3.0f, 1.5f, -0.5f, 0.1f, 0.0f, 0, 0);
    if ((uint32_t)x->timer3 % 18) return;
    void *fx = fx_spawn(57, s_nil, s_nil, s_ones, 0, 1, &a->stats, 1.0f, 3.0f, 0, 0, -1);
    if (fx) yfx_attach(fx, a->rot, at, s_nil, size, 1);
}

static void motions_70(gplayer *a)
{
    static const float mouth[8][2] = { { 1.2f, -0.1f }, { 0.8f, 0.5f }, { 0.6f, 0.5f }, { 1.1f, 0.0f }, { 1.3f, -0.6f }, { 1.2f, -0.9f }, { 1.1f, -0.9f }, { 1.0f, -0.7f } };
    gai *x = &a->ai;
    if (a->spr.id == 301) {
        if (a->spr.mark == 2) {
            a->spr.mark = 3;
            ai_take_off(a, 0.25f);
            x->turn0 = a->vy;
        }
        if (!a->on_ground) {
            a->vy = xf32(((long double)x->turn0 - a->vy) * 0.25 + a->vy);
            x->turn0 = a->vy;
            drifts(a);
        }
        turns_to(a, x->mv.turn, looks_left(a) ? PI_F : 0.0f);
    }
    if (a->spr.id == 8 && ((a->spr.frame < 4 && !(x->clock & 3)) || !(x->clock & 15))) {
        const float *m = mouth[a->spr.frame];
        const float dx = xf32(input_fcos(a->yaw) * m[0]), dz = xf32(input_fsin(a->yaw) * m[0]);
        const float at[3] = { xf32((long double)a->pos[0] + dx), xf32((long double)a->pos[1] + m[1]), xf32((long double)a->pos[2] + dz) };
        fx_spawn(170, at, s_nil, s_ones, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
    }
}

/* YSF_0046bd50: state 70 */
void yen_ai70(gplayer *a)
{
    gai *x = &a->ai;
    if (a->unk_590) {
        if (x->unk_680) x->unk_680--;
        return;
    }
    const gplayer *p = g_ydmg.players[0];
    const float dx = xf32((long double)a->pos[0] - p->pos[0]), dz = xf32((long double)a->pos[2] - p->pos[2]), d2 = xf32((long double)dz * dz + (long double)dx * dx);
    const float dist = xf32(actor_sqrt(&d2));
    if (x->clock < 10) {
        a->coll.flags &= ~0x80u;
        if (x->clock == 9) a->coll.flags |= 0x80u;
    }
    if (x->state != 3) a->flags16c |= 0x80000u;
    if (x->state == 0) {
        yen_start(a, 67, 1);
        if (!*g_yen.rush) {
            a->stats.def = xf32((long double)a->stats.def + 4.0);
            a->stats.str = xf32((long double)a->stats.str + 7.0);
        }
    } else if (x->state == 1) {
        ai_idle(a);
        ai_reset2(a);
        steps(a, 0);
        if ((uint32_t)a->spr.id > 3) chan_set(&a->spr, 2);
        a->unk_46f = 0;
    } else if (x->state == 2) acts_70(a, dist);
    else if (x->state == 3) {
        steps(a, 0);
        if (!x->unk_680) x->unk_694 = 0;
    } else if (x->state == 4) runs_through(a);
    if (a->stats.hp != x->bar_hp && a->kind == 81) shows_hp(a);
    motions_70(a);
    const uint32_t t = (uint32_t)CALLS(a);
    if (!t) return;
    if (t > 60 && t < 400 && x->clock % 3 == 0 && yen_rnd(2)) gs_play_at(288, a->pos);
    if (t <= 400) CALLS(a)++;
}

/* its update's own: as it dies the ones it called go too */
void yen_takes_along(gplayer *a)
{
    if (a->death_t) return;
    const gpool *q = &g_gobj.pool[GP_ACTOR];
    void *const *live = q->live;
    const int32_t n = (int32_t)q->n;
    for (int32_t i = 0; i < n; i++) {
        gplayer *c = live[i];
        if ((c->kind == 58 || c->kind == 63) && !(1.0f > c->stats.hp)) actor_kill((gobj *)(void *)c);
    }
}
