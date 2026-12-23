/* ysf/aistep.c — see ysf/aistep.h. x87: each retail `fstp dword` forced (xf32); compares as retail orders them; the RNG's draws in retail's order. */
#include "ysf/aistep.h"
#include "crandom.h"
#include "crt.h"
#include "fild.h"
#include "gactmove.h"
#include "gactnew.h"
#include "gai.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gmath.h"
#include "gobj.h"
#include "gsound.h"
#include "pstats.h"
#include "rgoxx.h"
#include "rhud.h"
#include "rview.h"
#include "ysf/actai.h"
#include "ysf/damage.h"
#include "ysf/effect.h"
#include "ysf/gdraw.h"
#include "ysf/plstate.h"
#include "ysf/scene.h"
#include "ysf/update.h"
#include <string.h>
#include "../retail_data.h"

yaistep_refs g_yaistep;
yaistep_calls g_yaistep_calls;
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static const float s_zero[3], s_one[3] = { 1.0f, 1.0f, 1.0f };
#define HALF_PI_F 0x1.921fb6p+0
static int32_t obj_id(const gplayer *a) { return *(const int32_t *)(const void *)((const uint8_t *)a + 0x14); }   /* GoBase's number */
static int32_t rnd(int32_t n) { return (int32_t)random_u15() % n; }

/* YSF_0042e310 (ECX; Ys VI 0x448f20 actor_update): by the state's table, unchecked */
void yactor_update(gplayer *a) { g_yaistep_calls.state(g_yaistep.states[a->state], a); }

/* the boss's end by kind: no fight, the bar set (as hud_set) and off, the end's motion, the player's boosts over */
static void boss_end(gplayer *a, float hp, int32_t mot)
{
    g_ps->unk_1394 = 0;
    *g_yai.flag_a = 0;
    a->stats.hp = hp;
    hud_set(g_yaistep.bar, obj_id(a), 6, hp, a->stats.max_hp);
    chan_set(&a->spr, mot);
    *g_yai.flag_b = 0;
    ypl_boosts_end();
}
/* it stands where it looks, facing on */
static void boss_still(gplayer *a)
{
    a->ai.mv.turn = 0.0f;
    a->ai.move = 0;
    a->ai.aim = 1;
    const float t = xf32(a->heading);
    a->look = 3;
    a->yaw = t;
    a->look_yaw = t;
}

/* YSF_0043b520 (Ys VI 0x4556d0 ai_die): below 1 HP. The first call: a partner's voice, the walk stopped, the hit reaction, the achievements' counts;
 * then the fade (flags16c bit 27: 255 calls, bit 30: 204); faded, killed. The bosses by kind */
void yai_die(gplayer *a)
{
    static const char *const partner[3] = { "vo_04155", "vo_02275", "vo_33022" }, *const trio[3] = { "vo_35013", "vo_35113", "vo_35213" };
    const yaistep_calls *C = &g_yaistep_calls;
    const uint32_t t = a->death_t;
    if (t == 0) {
        for (int i = 0; i < 3; i++)
            if (g_yaistep.party[i] && a == g_ydmg.players[1 + i] && 0.0f < g_ps->stats.hp) yvoice_say(partner[i], 0x400);
        a->death_t++;
        a->unk_5ac = 0.0f;
        a->ai_req = 0;
        a->ai_flags = 0;
        a->moving = 0;
        memset(a->unk_5b9, 0, sizeof a->unk_5b9);
        a->unk_5bc = 0;
        a->move_x = 0.0f;
        a->coll.flags &= ~0x80u;
        a->move_z = 0.0f;
        a->vel[0] = 0.0f;
        a->vel[2] = 0.0f;
        a->hit_left = 0;
        yai_hit(a, 1.0f, 1.5f);
        gs_play_at(0x48, a->pos);
        a->ai.dead_t = 1200;
        if (a->ai.fx_on) yfx_end_owned(a->rot);
        const int32_t k = a->kind;
        if (k == 0x3d) C->ach_3d();
        else if ((k == 0x36 || k == 0x37) && !(((pequip_fx *)&g_ps->equip)->flags & 0x8000)) C->ach_36();
        else C->ach_kill();
        if (a->kind == 0x34) C->ach_34();
    } else {
        if (t > 0xff) {
            actor_kill((gobj *)a);                                    /* jmp */
            return;
        }
        const uint32_t n = t + 1;
        a->death_t = n;
        int32_t v = 255 - (int32_t)(6u * n);
        if (a->flags16c & 0x8000000u) v = 255 - (int32_t)n;
        else if (a->flags16c & 0x40000000u) v = 255 - crt_ftol(yfloor(xf32(fild_u32(n) / 1.25)));
        if (v < 0) {
            v = 0;
            a->death_t = 0x100;
        }
        a->alpha = xf32((long double)v * 0x1.010102p-8);
    }
    const int32_t k = a->kind;
    const uint8_t first = a->death_t == 1;
    switch (k) {
    case 0x56: case 0x57: case 0x81: {
        a->alpha = 255.0f;
        if (a->death_t < 100) return;
        a->death_t = 0;
        a->stats.hp = 1.0f;
        ygame_over();
        gplayer *p = g_ydmg.players[0];
        if (!p) return;
        p->walk_to[0] = 0.0f;
        p->walk_to[1] = 0.0f;
        p->unk_448 = 0.0f;
        p->unk_44c = 0.0f;
        p->flags16c &= ~0x20u;
        return;
    }
    case 0x47: case 0x48: case 0x49: {                                /* the three: the bar shows what is left of them all */
        if (!first) return;
        yvoice_say(trio[k - 0x47], 0x400);
        float hp = 0.0f, max = 0.0f;
        const uint32_t n = g_gobj.pool[GP_ACTOR].n;
        void *const *live = g_gobj.pool[GP_ACTOR].live;
        for (uint32_t i = 0; i < n; i++) {
            const gplayer *o = live[i];
            if ((uint32_t)o->kind - 0x47u > 2 || !(1.0f <= o->stats.hp)) continue;
            hp = xf32((long double)o->stats.hp + hp);
            max = xf32((long double)o->stats.max_hp + max);
        }
        hud_set(g_yaistep.bar, obj_id(a), 6, hp, max);
        chan_set(&a->spr, 5);
        return;
    }
    case 0x4a: case 0x50: case 0x52:
        if (!first) {
            a->death_t = 2;
            return;
        }
        yvoice_say(k == 0x4a ? "vo_07083" : k == 0x52 ? "vo_07084" : g_ps->unk_1398 == 2 ? "vo_03226" : "vo_03225", 0x400);
        boss_still(a);
        if (k == 0x50) a->alpha = 1.0f;
        boss_end(a, 1.0f, k == 0x50 ? 11 : 5);
        if (k == 0x50) *g_yaistep.unk_57d4d2 = 0;
        return;
    case 0x4b: case 0x4e: case 0x4f: case 0x51:
        if (first) boss_end(a, a->stats.hp, 5);
        return;
    case 0xb0: {
        if (!first) return;
        yvoice_say("vo_10090", 0x400);
        uint8_t *fx = *(uint8_t **)(void *)((uint8_t *)a + 0x81c);
        if (fx) {
            fx[0x194] = 1;
            chan_set(&a->spr, 5);
            ypl_boosts_end();
        }
    }
    /* fall through */
    case 0x7b:
        if (!first) return;
        hud_set(g_yaistep.bar, obj_id(a), 6, a->stats.hp, a->stats.max_hp);
        *g_yai.flag_b = 0;
        return;
    }
}

typedef struct yrec {                     /* a kind's record (0x108 bytes) as the hit reaction reads it */
    uint8_t unk_00[0x50];
    int32_t drop[8];
    float rate[8];
    uint8_t unk_90[0x50];
    uint32_t rgb;                         /* +0xE0 */
    uint8_t unk_e4[0x24];
} yrec;

/* what a kill throws: the record's drops by the target's luck, item 66, the hits it took and the chain; without a boss's fight the raisins of
 * three sizes */
static void drops(const gplayer *a, const gplayer *t, const yrec *rec, const float *at)
{
    YSF_TABLE(0x55bfac, const uint32_t, lim, [3]) = { 1200, 2000, 1600 };
    YSF_TABLE(0x55bfb8, const int32_t, id_a, [3]) = { 34, 36, 38 };
    YSF_TABLE(0x55bfc4, const int32_t, id_b, [3]) = { 35, 37, 39 };
    const yaistep_calls *C = &g_yaistep_calls;
    for (int i = 0; i < 8; i++) {
        if (rec->drop[i] == -1) continue;
        const float luck = xf32((long double)t->stats.unk_10 + (g_ps->count[66] == 1 ? 2.5f : 0.0f));
        const float w = xf32(((long double)luck * 0x1.99999ap-4 + 1.0) * rec->rate[i]);
        float u = xf32(fild_u32(a->unk_590) * 0x1.99999ap-6);
        if (0.25f < u) u = 0.25f;
        float c = xf32(fild_u32(*g_ydmg.combo) * 0x1.47ae14p-7);
        if (0.25f < c) c = 0.25f;
        const int32_t m = rnd(100);
        const float q = xf32(((long double)u + 1.0 + c) * w);
        if (!(q > (long double)m)) continue;
        const int32_t id = rec->drop[i];
        C->pickups(&id, 1, 1, at, 0, 0, 0);
    }
    if (g_ps->unk_1394) return;
    for (int i = 0; i < 3; i++) {
        float f = xf32(fild_u32(a->unk_590 + *g_ydmg.combo));
        if (99.0f < f) f = 99.0f;
        f = xf32((long double)f * f);
        const uint8_t lucky = rnd(100) == 0;
        const uint32_t r = random_u15() % lim[i];
        if (!((long double)f > fild_u32(r)) && !lucky) continue;
        if (rnd(3)) continue;
        const int32_t id = rnd(2) ? id_a[i] : id_b[i];
        C->items(&id, 1, 0x270, 1, 2, 1, 5, at, 0x1.ccccccp-1f, 0.0f, 0x1.47ae14p-7f, 0x1.70a3d8p-5f, 0x1.47ae14p-5f, 0x1.0a3d7p-4f,
                 -0x1.921fb6p+1f, 0x1.921fb6p+1f, 0);
    }
}

/* YSF_0043bfb0 (Ys VI 0x454a00 ai_hit): a hit's look; dead, what it throws and pays (nothing for the kinds 0x36, 0x37 without the equipment's flag
 * 0x8000, with flags170 bit 0, or while 0x5c5bc8) */
void yai_hit(gplayer *a, float lo, float hi)
{
    const yaistep_calls *C = &g_yaistep_calls;
    const gplayer *t = a->ai.target ? a->ai.target : g_ydmg.players[0];
    float at[3], from[3];
    a->unk_388 = 0x1.a66666p+0f;
    memcpy(from, a->pos, 12);
    for (int i = 0; i < 3; i++) at[i] = xf32((long double)a->pos[i] - g_view->dir[i]);
    const float ang = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
    const float rot[3] = { 0.0f, xf32(-HALF_PI_F - (long double)ang), 0.0f };
    const float s = xf32(random_range(lo, hi));
    const float scale[3] = { s, s, s };
    const uint8_t blood = *g_ydmg.blood, no_blood = blood <= 1 && a->kind == 0x50;
    uint32_t r = (uint32_t)a->kind - 14u;
    if (r > 0x53) r -= 0x52;
    const yrec *rec = (const yrec *)(const void *)(*g_ydmg.kinds + r * 0x108u);
    if (!a->death_t) {
        fx_spawn(0x97, at, rot, scale, a->under, 0, 0, 0.0f, 1.0f, 0, 0, -1);
        if (no_blood || !blood || a->under) return;
        uint32_t rgb = rec->rgb;
        if (!rgb) {
            if (!(1.0f > a->stats.hp)) return;                        /* test 41h jne (NaN: none) */
            rgb = a->kind == 0x3c ? 0x50f0f0f0u : 0x40101010u;
        }
        C->blood(a->pos, 3, rgb, 0x18, 0x1.4cccccp+0f, 0x1.ccccccp+0f, 0x1.4cccccp-1f, 0, 0);
        return;
    }
    fx_spawn(0x9a, at, rot, scale, a->under, 0, 0, 0.0f, 1.0f, 0, 0, -1);
    fx_spawn(0x97, at, rot, scale, a->under, 0, 0, 0.0f, 1.0f, 0, 0, -1);
    const float an2 = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
    C->burst(a->pos, xf32(-(-HALF_PI_F - (long double)an2)), 0x1.c28f5cp-4f, 0x1.70a3d8p-3f, 0x1.99999ap-4f);
    const int32_t k = a->kind;
    if (k != 0x56 && k != 0x57 && k != 0x81 && !(k >= 0x47 && k <= 0x52)) {
        if (*g_yaistep.no_drops) return;
        if ((k == 0x36 || k == 0x37) && !(((pequip_fx *)&g_ps->equip)->flags & 0x8000)) return;
        if (a->flags170 & 1) return;
        drops(a, t, rec, from);
    }
    if (!no_blood && rec->rgb && *g_ydmg.blood)
        C->blood_dead(a->pos, 3, rec->rgb | 0xff000000u, 0x18, 0x1.4cccccp+0f, 0x1.ccccccp+0f, 0x1.4cccccp-1f, 0, 0);
    gold_add(a->ai.gold);
    emel_add(a->ai.emel);
}

/* in 0x43c8a0's state 2 (flags16c bit 19 against it): a hit by the element 0x2000 / 0x4000 stuns it at 31 / 61 of 100 for 99 calls: two effects, one
 * riding it, the motion 0x13b, a sound */
void yai_stun(gplayer *a)
{
    if ((a->flags16c & 0x80000u) || !(a->touch & 0x6000u)) return;
    if (rnd(100) > (a->touch & 0x4000u ? 60 : 30)) return;
    const float rot[3] = { 0.0f, xf32(-HALF_PI_F - (long double)a->yaw), 0.0f };
    float *sc = g_yaistep.stun_scale;
    if (!(*g_yaistep.stun_guard & 1u)) {
        *g_yaistep.stun_guard |= 1u;
        sc[0] = sc[1] = sc[2] = 0x1.99999ap-1f;
    }
    fx_spawn(0, a->pos, rot, s_one, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
    uint8_t *fx = fx_spawn(0x25, a->pos, rot, sc, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
    if (fx) {
        *(void **)(void *)(fx + 0x160) = a->rot;
        fx[0x195] = 1;
        a->ai.fx_on = 1;
    }
    a->ai.state = 3;
    a->ai.unk_694 = 99;
    a->ai.stun = 1;
    chan_motion(&a->spr, 0x13b, 0);
    gs_play_at(0x6e, a->pos);
}

/* YSF_0043d130 (no Ys VI twin; the AI of state 3 alone, called by its update 0x43d4e0): it walks at the target, hops (motion 7) when near and turned to it, slows its push */
void yai_hop(gplayer *a)
{
    if (a->unk_590) return;
    if (a->ai.state == 0) {
        const uint8_t *rec = *g_ydmg.kinds;
        ai_init(a);
        memcpy(&a->ai.mv, rec + 0x90, 32);
        memcpy(&a->ai.hv, rec + 0xb0, 32);
        return;
    }
    if (a->ai.state == 1) {
        ai_idle(a);
        return;
    }
    if (a->ai.state != 2) return;
    if (a->ai.unk_690 == 0) {
        a->ai.unk_690 = 0x400;
        a->ai.unk_694 = rnd(30) + 30;
        if (rnd(1000) < 70 && 5.0f < a->ai.unk_6bc) {
            a->ai.unk_690 = 2;
            a->ai.unk_694 = rnd(30) + 30;
        }
    }
    if (a->ai.unk_6bc > 15.0f) {
        ai_reset(a);
        return;
    }
    const uint8_t near_ = 0.75f > a->ai.unk_6bc;
    if (a->spr.id != 7 && (near_ || 2.5f > a->ai.unk_6bc)) {
        if (a->ai.unk_680 || a->on_ground != 1) return;
        if (!near_ && rnd(1000) >= 100) return;
        const float an = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
        if (!(xf32(__builtin_fabsl(ang_delta(a->heading, an))) < 0x1.921fb6p-1)) return;
        chan_motion(&a->spr, 7, 0);
        a->ai.unk_690 = 1;
        a->ai.unk_694 = 75;
        a->ai.unk_680 = rnd(60) + a->ai.unk_694;
        return;
    }
    if ((uint32_t)a->ai.unk_694 <= 51) return;
    float *v = a->move_v;
    const float l = xf32(((long double)v[0] * v[0] + (long double)v[1] * v[1]) + (long double)v[2] * v[2]);
    if (!(l > 0x1.a36e2ep-16)) return;
    vec3_normalize(v, v);
    float k = xf32(fild_u32((uint32_t)a->ai.unk_694 - 51u) / 24.0);
    k = xf32((long double)k * 0x1.99999ap-5);
    for (int i = 0; i < 3; i++) v[i] = xf32((long double)v[i] * k);
}
