/* gaistep.c — GoActor's enemy AI frame: the pre-step, the hit reaction, the death. See gaistep.h. x87: each retail
 * `fstp dword` forced (xf32); compares as retail orders them (each one's NaN case noted where it decides). RNG draws
 * (random_f, random_u15 with cdq / idiv: signed remainders) in retail's order and count. */
#include "gaistep.h"
#include "crandom.h"
#include "crt.h"
#include "gai.h"
#include "gactmove.h"
#include "gcast.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gobj.h"
#include "gplitem.h"
#include "gsound.h"
#include "gxxnew.h"
#include "rgoxx.h"
#include "rhud.h"
#include "rview.h"
#include <string.h>

#ifdef DE_GAME_YSF
#include "ysf/aistep.h"
#include "ysf/damage.h"
#include "ysf/effect.h"
#define BLOOD (*g_ydmg.blood)
#define SIGHT_OFF 10.0
#define MOT_STUN 0x13b
#define HIT(c, a, lo, hi) yai_hit(a, lo, hi)
#define HIT_SE(c, id, at) gs_play_at(0x48, at)
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline int32_t dec(int32_t v) { return (int32_t)((uint32_t)v - 1u); }
#else
#define BLOOD (*g_gaistep.blood)
#define SIGHT_OFF 2.5
#define MOT_STUN 0x133
#define HIT(c, a, lo, hi) (c)->hit_p(a, lo, hi)
#define HIT_SE(c, id, at) (c)->hit_se(id, at)
static uint8_t s_blood;
static int32_t s_flags[0x180];
gaistep_refs g_gaistep = { &s_blood, s_flags };

static void fx_end_owned_v(void *owner) { fx_end_owned(owner); }   /* fx_end_owned for the pointers' non-const owner */
gaistep_calls g_gaistep_calls = { gs_play_at, fx_spawn, fx_spawn, xx_puffs, xx_pickups, xx_pickups, xx_blood, gold_add,
                                  emel_add, fx_spawn, xx_blood, gs_play_at, fx_end_owned_v, gs_play_at, fx_end_owned_v,
                                  game_over, ai_hit, ai_hit };

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline int32_t f2i(float f) { int32_t i; memcpy(&i, &f, 4); return i; }
static inline int32_t dec(int32_t v) { return (int32_t)((uint32_t)v - 1u); }

#define NEG_HALF_PI_D -0x1.921fb6p+0      /* .rdata 0x52ff08: −(double)(float)(π/2) */

typedef struct rec_drops {                /* an enemy record (gai.h gai_rec, 0x108 bytes) as the hit reaction reads it */
    uint8_t unk_00[0x50];
    int32_t drop[8];                      /* +0x50 the pickups it may drop (−1: none) */
    float rate[8];                        /* +0x70 … their odds (percent, before the bonuses) */
    uint8_t unk_90[0x50];
    uint32_t rgb;                         /* +0xE0 its blood's colour (0: none) */
    uint8_t unk_e4[0x24];
} rec_drops;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rec_drops) == 0x108 && __builtin_offsetof(rec_drops, rate) == 0x70 &&
               __builtin_offsetof(rec_drops, rgb) == 0xe0, "rec_drops");
#endif
#endif

/* the actor's target, or the player (0x454f10 and 0x454a00 inline it at each use) */
static const gplayer *target(const gplayer *a) { return a->ai.target ? a->ai.target : *g_gai.player; }

/* the sight's height range: hv.off × 0.5 + 2.5 (.rdata 0x52dab8, 0x530cb0: doubles) as a float */
static float sight_h(const gplayer *a) { return xf32((long double)a->ai.hv.off * 0.5 + SIGHT_OFF); }

/* FUN_00454e90 / YSF_0043c7f0 (thiscall, retn 4): the sub-action's event (signed compares) — 0x10: the walk 0x454830(1, 1), 0x20: (0, 1),
 * 0x400: (1, 0), 0x800: (0, 0); 1 / 2: the stop 0x453a20 with wait 1 / 0 (tail jumps over its own argument slot) */
void ai_event(gplayer *a, int32_t ev)
{
    if (ev > 0x20) {
        if (ev == 0x400) ai_walk(a, 1, 0);
        else if (ev == 0x800) ai_walk(a, 0, 0);
        return;
    }
    switch (ev) {
    case 0x20: ai_walk(a, 0, 1); break;
    case 1: ai_stop(a, 1); break;
    case 2: ai_stop(a, 0); break;
    case 0x10: ai_walk(a, 1, 1); break;
    }
}

/* FUN_00454f10 / YSF_0043c8a0 (thiscall; a /GS cookie; Felghana: the stun by an element, its end, flags16c bits 13, 21): the enemies' AI pre-step, after each kind's routine. Hit (touch bit 1): the hit
 * reaction (0x454a00(1.5, 2.0)) and sound 0x40 at pos. Nothing more while juggled (unk_590). vec = target − pos (floats),
 * unk_6bc its length, spawn_d |pos − spawn| (0x403940). A changed state: a ray (0x437bd0) from pos through the spawn point
 * to twice as far — hitting, the spawn point becomes pos and unk_7b4 >>= 2 (unsigned) —; home the spawn point. By state:
 * 1 (target alive or BloodyEffectLevel above 1): every 16th tick it sees the target within 10 (r² 100, cone π/4,
 * sight_h; 0x4541c0) or touch bit 2 → alert (0x453730); within 8 every 32nd tick (r² 64, cone π) alike. 2 (unless sub
 * −1): the target dead — off cooldown: state 1, tick 0; alive: flags16c bit 23, spawn_d past 12.5 and the target beyond
 * 4 → the AI resets (0x453700), unk_7b4 20; aim 0, every 16th tick the chase (0x454310) losing it → resets; then the
 * pick (0x453d40 aim), the turn to dir (0x453770 mv.turn), the hover (0x4537e0, unk_46f), the event (0x454e90 sub).
 * 3: stunned, motion 0x133 (unless 0x133 / 4); the hover; wait 1, stopped; unk_694 out and stunned: motion 0x132, state 2.
 * Then: clock + 1, the cooldown unk_680 down (not from 0 / −1), frames + 1; sub not −1: unk_694 down (not −1), at 0 the sub,
 * mv.adj, aim zeroed; sub −1: unk_69c down (not from 0 / −1); unk_7b4 down to 0 */
void ai_prestep(gplayer *a)
{
#ifndef DE_GAME_YSF
    const gaistep_calls *c = &g_gaistep_calls;
#endif
    if (a->touch & 2u) {
        HIT(c, a, 1.5f, 2.0f);                                      /* .rdata 0x52c0b8, 0x52eb18 */
        HIT_SE(c, 0x40, a->pos);
    }
    if (a->unk_590) return;
    const gplayer *t = target(a);
    const float vx = xf32((long double)t->pos[0] - a->pos[0]);
    const float vy = xf32((long double)t->pos[1] - a->pos[1]);
    const float vz = xf32((long double)t->pos[2] - a->pos[2]);
    a->ai.vec[0] = vx;
    a->ai.vec[1] = vy;
    a->ai.vec[2] = vz;
    a->ai.unk_6bc = vec3_length(a->ai.vec);
    float d[3];
    d[0] = xf32((long double)a->pos[0] - a->spawn[0]);
    d[1] = xf32((long double)a->pos[1] - a->spawn[1]);
    d[2] = xf32((long double)a->pos[2] - a->spawn[2]);
    a->ai.spawn_d = vec3_length(d);
    if (a->ai.prev_state != a->ai.state) {
        float from[3], dir[3];
        gray ray;                                                     /* retail's: at its entry esp − 0xC4 */
        memcpy(from, a->pos, sizeof from);
        dir[0] = xf32((long double)a->spawn[0] - from[0]);
        dir[1] = xf32((long double)a->spawn[1] - from[1]);
        dir[2] = xf32((long double)a->spawn[2] - from[2]);
        dir[0] = xf32((long double)dir[0] * 2.0);                     /* .rdata 0x52e900 */
        dir[1] = xf32((long double)dir[1] * 2.0);
        dir[2] = xf32(2.0 * (long double)dir[2]);
        ray_init(&ray, from, dir);
        if (!ray_cast_c(&ray))
            memcpy(a->ai.home, a->spawn, sizeof a->ai.home);
        else {
            memcpy(a->spawn, a->pos, sizeof a->spawn);
            memcpy(a->ai.home, a->pos, sizeof a->ai.home);
            a->ai.unk_7b4 = (int32_t)((uint32_t)a->ai.unk_7b4 >> 2);
        }
    }
    const int32_t st = a->ai.state;
    a->ai.prev_state = st;
    switch (st) {
    case 1:
        if (BLOOD > 1u || 1.0f <= t->stats.hp) {           /* fcomp: test 41h jp (NaN: neither) */
            if (!(a->ai.tick & 0xfu)) {
                const gplayer *s = target(a);
                const float h = sight_h(a);
                if (ai_sees(a, s, 100.0f, 0x1.921fb6p-1f, h)) ai_reset2(a);   /* .rdata 0x52f934, 0x5312b0 */
            }
            if (a->touch & 4u) ai_reset2(a);
            if (8.0f > a->ai.unk_6bc && !(a->ai.tick & 0x1fu)) {       /* .rdata 0x52d628: test 41h jnz (NaN: not) */
                const gplayer *s = target(a);
                const float h = sight_h(a);
                if (ai_sees(a, s, 64.0f, 0x1.921fb6p+1f, h)) ai_reset2(a);    /* 0x52d668, 0x5312b4 */
            }
        }
        break;
    case 2:
        if (a->ai.unk_690 == -1) break;
#ifdef DE_GAME_YSF
        yai_stun(a);
        if (!(a->flags16c & 0x2000u) && BLOOD <= 1u && 1.0f > t->stats.hp) {
#else
        if (1.0f > t->stats.hp) {                                     /* fcomp: test 41h jnz (NaN: alive) */
#endif
            if (a->ai.unk_680 == 0) {
                a->ai.state = 1;
                a->ai.tick = 0;
            }
            break;
        }
        if (a->flags16c & 0x800000u) {
            if (a->ai.spawn_d > 12.5 && 4.0f < a->ai.unk_6bc) {      /* .rdata 0x5312b8 test 41h jnz, 0x52fbc8 test 5 jp (NaN:
                                                                       * neither) */
                ai_reset(a);
                a->ai.unk_7b4 = 20;
            }
        }
        if (a->ai.aim == 0 && !(a->ai.tick & 0xfu)) {
            const gplayer *s = target(a);
            const float h = sight_h(a);
#ifdef DE_GAME_YSF
            if (!(a->flags16c & 0x200000u) && !ai_chase(a, s, h)) ai_reset(a);
#else
            if (!ai_chase(a, s, f2i(100.0f), f2i(0x1.921fb6p+1f), f2i(h))) ai_reset(a);   /* 0x52f934, 0x5312b4 (unread) */
#endif
        }
#ifdef DE_GAME_YSF
        if ((uint32_t)a->ai.aim <= 4u)
#endif
        ai_aim(a, a->ai.aim);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
        if (a->unk_46f) ai_hover(a, a->ai.unk_6a0);
        ai_event(a, a->ai.unk_690);
        break;
    case 3:
        if (a->ai.stun) {
            const int32_t id = a->spr.id;
            if (id != MOT_STUN && id != 4) chan_motion(&a->spr, MOT_STUN, 0);
        }
        if (a->unk_46f) ai_hover(a, a->ai.unk_6a0);
        a->ai.wait = 1;
        a->ai.move = 0;
        a->speed = 0.0f;
        a->vel[0] = 0.0f;
        a->vel[2] = 0.0f;
        if (a->ai.unk_694 == 0 && a->ai.stun) {
            a->ai.stun = 0;
#ifdef DE_GAME_YSF
            yfx_end_owned(a->rot);
            chan_set(&a->spr, 4);
            a->ai.unk_694 = 0;
            a->ai.unk_680 = 0;
            a->unk_590 = 0;
#else
            chan_motion(&a->spr, 0x132, 0);
#endif
            a->ai.state = 2;
        }
        break;
    }
    const int32_t cd = a->ai.unk_680;
    a->ai.clock++;
    if (cd != 0 && cd != -1) a->ai.unk_680 = dec(cd);
    a->ai.frames = (int32_t)((uint32_t)a->ai.frames + 1u);
    if (a->ai.unk_690 != -1) {
        const int32_t n = a->ai.unk_694;
        if (n == 0) {
            a->ai.unk_690 = 0;
            a->ai.mv.adj = 0.0f;
            a->ai.aim = 0;
        } else if (n != -1)
            a->ai.unk_694 = dec(n);
    } else {
        const int32_t n = a->ai.unk_69c;
        if (n != 0 && n != -1) a->ai.unk_69c = dec(n);
    }
    if (a->ai.unk_7b4 != 0) a->ai.unk_7b4 = dec(a->ai.unk_7b4);
}

#ifndef DE_GAME_YSF
/* FUN_00454a00 (thiscall, retn 8; its argument slots reused as temporaries): the hit reaction — the flash (unk_388 1.65:
 * .rdata 0x530ff0); at = pos − the view's direction; rot (0, −π/2 − atan2(vec z, vec x), 0); the scale lo + random_f ×
 * (hi − lo) (the difference, product, sum each a float). No blood (BloodyEffectLevel ≤ 1 and kind 74, 82, 83, 72, 73).
 * Dying (death_t): effects 154 and 151 (0x429a20), the burst 0x4ab970 (yaw π/2 + the angle); but for kinds 82, 83, 76..78
 * the drops — each id of its record (not −1) when (min(juggle × 0.05, 0.5) + 1) × (target's stats.unk_10 × 0.1 + 1) ×
 * rate is above random % 100 (0x4a87a0, one) — and, its stats byte +0x105 not 0xFF, (random >> 8) % 3 + 3 of its first
 * id from 72 on (else 68); blood (0x4aaa60, the record's colour | 0xFF000000, BloodyEffectLevel non-zero); its gold and Emel
 * paid (0x46c880, 0x46c840). Alive: effect 151; blood (BloodyEffectLevel, not under water) in the record's colour — none:
 * below 1 HP only, 0x50F0F0F0 for kind 60, else 0x40101010 */
void ai_hit(gplayer *a, float lo, float hi)
{
    const gaistep_calls *c = &g_gaistep_calls;
    const gplayer *t = target(a);
    float at[3], rot[3], scale[3];
    a->unk_388 = 1.65f;
    at[0] = xf32((long double)a->pos[0] - g_view->dir[0]);           /* 0x5da674 */
    at[1] = xf32((long double)a->pos[1] - g_view->dir[1]);
    at[2] = xf32((long double)a->pos[2] - g_view->dir[2]);
    rot[0] = 0.0f;
    const float ang = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
    rot[1] = xf32((long double)NEG_HALF_PI_D - ang);                  /* fsubr qword */
    rot[2] = 0.0f;
    const long double r = random_f();
    const float d = xf32((long double)hi - lo);
    const float p = xf32(r * d);
    const float s = xf32((long double)lo + p);
    scale[0] = s;
    scale[1] = s;
    scale[2] = s;
    uint8_t no_blood = 0;
    if (*g_gaistep.blood <= 1u) {
        const int32_t k = a->kind;
        if (k == 0x4a || k == 0x52 || k == 0x53 || k == 0x48 || k == 0x49) no_blood = 1;
    }
    const rec_drops *rec = (const rec_drops *)((const uint8_t *)*g_gai.recs + ((uint32_t)a->kind - 14u) * 0x108u);
    if (!a->death_t) {
        c->fx(151, at, rot, scale, a->under, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
        if (no_blood || !*g_gaistep.blood || a->under) return;
        uint32_t rgb = rec->rgb;
        if (!rgb) {
            if (!(1.0f > a->stats.hp)) return;                        /* fcomp 1.0: test 41h jnz (NaN: none) */
            rgb = a->kind == 0x3c ? 0x50f0f0f0u : 0x40101010u;
        }
        c->blood(3, rgb, 2, 0x18, 1.3f, 1.8f, a->pos, 0.65f, 0, 0);   /* .rdata 0x52f81c, 0x52f820, 0x52f824 */
        return;
    }
    c->fx_dead(154, at, rot, scale, a->under, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
    c->fx_dead2(151, at, rot, scale, a->under, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
    const float ang2 = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
    const float yaw = xf32(-((long double)NEG_HALF_PI_D - ang2));    /* fsubr qword; fchs */
    c->burst(2, 0x12, 0x1c, -1, 2, 0, a->pos, yaw, 0.11f, 0.18f, 0.1f);   /* .rdata 0x5312ac, 0x531088, 0x530fa0 */
    const int32_t k = a->kind;
    if (k != 0x52 && k != 0x53 && k != 0x4c && k != 0x4d && k != 0x4e) {
        for (uint32_t i = 0; i < 8; i++) {
            if (rec->drop[i] == -1) continue;
            const float w = xf32(((long double)t->stats.unk_10 * 0x1.99999ap-4 + 1.0) * rec->rate[i]);   /* .rdata 0x52fde0,
                                                                       * 0x52c080 */
            long double u = (long double)a->unk_590;                  /* fild; negative: + 2^32 (.rdata 0x52dd58) */
            if (a->unk_590 < 0) u += 4294967296.0f;
            float b = xf32(u * 0x1.99999ap-5);                        /* .rdata 0x52fea0 (double)0.05f */
            if (0.5f < b) b = 0.5f;                                   /* .rdata 0x52c64c: fcom test 5 jp (NaN: kept) */
            const int32_t m = (int32_t)random_u15() % 100;
            const float q = xf32(((long double)b + 1.0) * w);
            if (q > (long double)m) {                                 /* fcompp: test 41h jnz (NaN: none) */
                int32_t id = rec->drop[i];                            /* retail: in its argument slot */
                c->drop(&id, 1, 1, at, 0, 0, 0);
            }
        }
        if ((uint8_t)(a->stats.unk_30 >> 8) != 0xffu) {              /* +0x105 */
            int32_t id = 0x44;                                        /* retail: in its argument slot */
            for (uint32_t i = 0; i < 8; i++) {
                const int32_t v = rec->drop[i];
                if (v != -1 && v >= 0x44 && v >= 0x48) {
                    id = rec->drop[i];
                    break;
                }
            }
            const uint32_t n = (uint32_t)(((int32_t)random_u15() >> 8) % 3 + 3);
            c->drop_extra(&id, 1, n, at, 0, 0, 0);
        }
    }
    if (!no_blood && rec->rgb && *g_gaistep.blood)
        c->blood_dead(3, rec->rgb | 0xff000000u, 2, 0x18, 1.3f, 1.8f, a->pos, 0.65f, 0, 0);
    c->gold(a->ai.gold);
    c->emel(a->ai.emel);
}

/* a boss kind's end (0x4556d0, inlined by kind): no boss fight, its HUD bar set (0x444270: objs[2], flags 6) and off, its
 * flag set */
static void boss_end(gplayer *a, int32_t f)
{
    g_gaistep.flags[GF_BOSS_ON] = 0;
    hud_set(&g_hud.objs[2], a->id, 6, a->stats.hp, a->stats.max_hp);  /* retail 0x567788 */
    g_gaistep.flags[f] = 1;
    g_hud.objs[2].on = 0;
}

/* FUN_004556d0 (thiscall): the enemy's death (the template runs it below 1 HP). Its first frame: death_t 1, 0x5AC..0x5BC
 * zeroed, move_x / move_z / vel x, z 0, coll bit 7 off, hit_left 0, the hit reaction (0x454a00(1.0, 1.5)), sound 0x40,
 * dead_t 1200, its riding effects freed (fx_bound: 0x4286d0). Then up to 0xFF the fade: death_t + 1, alpha (255 −
 * 6·death_t) / 255 (.rdata 0x52ff58; below 0: 0, death_t 0x100); faded: with a parent or unk_79c killed (0x448ed0, a tail
 * jmp), else dead_t down to 0. By kind: 82, 83 alpha 255.0, from death_t 100 revived (HP 1, death_t 0) and the ending
 * 0x437790 (tail jmp); 76..78 revived stunned (alpha 255.0, state 3, coll bit 7 flipped, motion 0x100, HP 1, hv.off 0.65);
 * the bosses — 57 (first frame), 52 / 79, 16 / 70 / 81, 39 / 80, 58 (every frame; 58 then 0x42e590) — boss_end; 72 / 73 /
 * 74 their first frame (else death_t 2): 72 sound 0x50 at the player, revived (HP 1, coll flags 4, motion 5), its bar, and
 * every live kind 76..78 back (coll flags 4 if bit 7, motion 2, death_t 0, HP its max, 0x4286d0); 73 its flags, bar
 * (HP 1); 74 one counted actor less (0x579bfc, not below 0), no_shade */
void ai_die(gplayer *a)
{
    const gaistep_calls *c = &g_gaistep_calls;
    int32_t *const fl = g_gaistep.flags;
    const uint32_t k = a->death_t;
    if (k == 0) {
        a->death_t = 1;
        a->unk_5ac = 0.0f;
        a->ai_req = 0;
        a->ai_flags = 0;
        a->moving = 0;                                                /* the dword 0x5B8 */
        memset(a->unk_5b9, 0, sizeof a->unk_5b9);
        a->unk_5bc = 0;
        a->move_x = 0.0f;
        a->coll.flags &= ~0x80u;
        a->move_z = 0.0f;
        a->vel[0] = 0.0f;
        a->vel[2] = 0.0f;
        a->hit_left = 0;
        c->hit_d(a, 1.0f, 1.5f);                                      /* the entry's fld1; .rdata 0x52c0b8 */
        c->die_se(0x40, a->pos);
        a->ai.dead_t = 1200;
        if (a->ai.fx_on) c->fx_free(a->rot);
    } else if (k <= 0xffu) {
        const uint32_t n = k + 1;
        a->death_t = n;
        int32_t v = 255 - (int32_t)(6u * n);
        if (v < 0) {
            v = 0;
            a->death_t = 0x100;
        }
        a->alpha = xf32((long double)v * 0x1.010102p-8);              /* .rdata 0x52ff58 (double)(float)(1 / 255) */
    } else {
        if (a->ai.parent || a->ai.unk_79c) {
            actor_kill((gobj *)a);                                    /* jmp */
            return;
        }
        if (a->ai.dead_t != 0) a->ai.dead_t = dec(a->ai.dead_t);
    }
    switch (a->kind) {
    case 0x52:
    case 0x53:
        a->alpha = 255.0f;                                            /* .rdata 0x531168 */
        if (a->death_t < 100u) return;
        a->stats.hp = 1.0f;
        a->death_t = 0;
        c->end();                                                     /* jmp */
        return;
    case 0x4c:
    case 0x4d:
    case 0x4e:
        a->alpha = 255.0f;
        a->ai.state = 3;
        a->coll.flags ^= 0x80u;
        chan_motion(&a->spr, 0x100, 0);
        a->stats.hp = 1.0f;
        a->ai.hv.off = 0.65f;                                         /* .rdata 0x52f824 */
        return;
    case 0x39:
        if (a->death_t != 1) return;
        fl[GF_BOSS_ON] = 0;
        fl[GF_END57] = 1;
        hud_set(&g_hud.objs[2], a->id, 6, a->stats.hp, a->stats.max_hp);
        fl[GF_END57] = 1;
        g_hud.objs[2].on = 0;
        return;
    case 0x34:
    case 0x4f:
        boss_end(a, GF_END52);
        return;
    case 0x10:
    case 0x46:
    case 0x51:
        boss_end(a, GF_END16);
        return;
    case 0x27:
    case 0x50:
        boss_end(a, GF_END39);
        return;
    case 0x3a:
        boss_end(a, GF_END58);
        actors_fell();                                                /* jmp */
        return;
    case 0x48: {
        if (a->death_t != 1) {
            a->death_t = 2;
            return;
        }
        c->end_se(0x50, (*g_gai.player)->pos);
        fl[GF_BF4] = 0;
        fl[GF_END72] = 1;
        a->stats.hp = 1.0f;
        const int32_t id = a->spr.id;
        a->coll.flags = 4;
        a->death_t = 0;
        if (id != 5) chan_motion(&a->spr, 5, 0);
        hud_set(&g_hud.objs[2], a->id, 6, a->stats.hp, a->stats.max_hp);
        const uint32_t n = g_gobj.pool[GP_ACTOR].n;
        void *const *live = g_gobj.pool[GP_ACTOR].live;
        g_hud.objs[2].on = 0;
#define L(i) ((gplayer *)live[i])                                     /* re-read at each use, as retail */
        for (uint32_t i = 0; i < n; i++) {
            const int32_t kk = L(i)->kind;
            if (kk != 0x4c && kk != 0x4d && kk != 0x4e) continue;
            if (L(i)->coll.flags & 0x80u) L(i)->coll.flags = 4;
            chan_motion(&L(i)->spr, 2, 0);
            L(i)->death_t = 0;
            L(i)->stats.hp = a->stats.max_hp;
            c->fx_free_n(L(i)->rot);
        }
#undef L
        return;
    }
    case 0x49:
        if (a->death_t != 1) {
            a->death_t = 2;
            return;
        }
        fl[GF_END73A] = 1;
        fl[GF_BOSS_ON] = 0;
        fl[GF_END73B] = 1;
        fl[GF_BF4] = 0;
        a->stats.hp = 1.0f;
        a->death_t = 0;
        hud_set(&g_hud.objs[2], a->id, 6, 1.0f, a->stats.max_hp);
        g_hud.objs[2].on = 0;
        return;
    case 0x4a:
        if (a->death_t != 1) {
            a->death_t = 2;
            return;
        }
        if (*g_gobj.counted > 0) *g_gobj.counted = dec(*g_gobj.counted);
        a->no_shade = 1;
        return;
    }
}

#endif
/* FUN_0042e590 / YSF_00413de0 (cdecl): every live actor (the pool's count and list as at entry) but the player, alive (HP ≥ 1: fcomp
 * test 41h jp, NaN skipped), flags16c bit 7 clear and coll bit 3 (counted) set: HP 0 and, unless in it, motion 5 */
void actors_fell(void)
{
    const uint32_t n = g_gobj.pool[GP_ACTOR].n;
    void *const *live = g_gobj.pool[GP_ACTOR].live;
    for (uint32_t i = 0; i < n; i++) {
        gplayer *o = live[i];
        if (o == *g_gai.player) continue;
        if (!(1.0f <= o->stats.hp)) continue;
        if (o->flags16c & 0x80u) continue;
        if (!(o->coll.flags & 8u)) continue;
        o->stats.hp = 0.0f;
        gplayer *q = live[i];
        if (q->spr.id != 5) chan_motion(&q->spr, 5, 0);
    }
}
#ifndef DE_GAME_YSF

#endif
