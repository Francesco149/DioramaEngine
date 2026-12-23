/* genemy_c.c — per-enemy AI routines of GoActor, group C, and their helpers. See genemy_c.h. x87: each retail `fstp
 * dword` forced (xf32), the rest kept in long double as retail keeps it in st; compares as retail orders them (each one's
 * NaN case noted where it decides). Retail's fsin / fcos wrappers FUN_00455cc0 / FUN_00455cd0 (stdcall, retn 4: fld the
 * float, fsin / fcos) are inlined as x87_fsin / x87_fcos (gmath.h). The random draws (random_u15, `cdq; idiv`: signed
 * remainders) in retail's order and count. */
#include "genemy_c.h"
#include "crandom.h"
#include "crt.h"
#include "crtm.h"
#include "gactmove.h"
#include "gai.h"
#include "gcast.h"
#include "gmath.h"
#include "gmotion.h"
#include "gobj.h"
#include "rhud.h"
#include <math.h>
#include <string.h>
#include "retail_data.h"
#ifdef DE_GAME_YSF
#include "gacttick.h"
#include "ysf/model.h"
#endif

#ifndef DE_GAME_YSF
static gplayer *s_players[3];
static const uint8_t s_no_exit;
static int32_t s_near_a, s_near_b, s_boss_on, s_c68, s_bf4, s_difficulty, s_map;
static float s_carry_a, s_carry_b;
static const int32_t s_flags[3];
static const gestat_curve s_curve;
static int32_t s_emel, s_gold;
static const float s_down[3] = { 0.0f, -50.0f, 0.0f };             /* retail .data 0x5677cc */
static const float s_probe[3] = { 0.0f, 50.0f, 0.0f };             /* retail .data 0x5677d8 */
genemy_c_refs g_genemy_c = { &s_no_exit, s_players, &s_near_a, &s_near_b, &s_carry_a, &s_carry_b, &s_boss_on, &s_c68, &s_bf4,
                             &s_difficulty, &s_map, s_flags, &s_curve, &s_emel, &s_gold, s_down, s_probe };

genemy_c_calls g_genemy_c_calls = { crt_ci_pow, crt_ci_pow, crt_ci_pow, crt_ci_pow, crt_ci_pow, crt_ci_pow, enemy_stats, enemy_stats, enemy_stats };
#endif
static inline float xf32(long double x) { volatile float v = (float)x; return v; }

#ifndef DE_GAME_YSF   /* Felghana: only the functions with a YSF_ address so far */
#define PI4 0x1.921fb6p-1                 /* .rdata 0x52fda8: (double)(float)(π/4) */

static inline int32_t rnd(void) { return (int32_t)random_u15(); }

/* |the heading's turn to the target| (0x4e5b90 = ang_delta(heading, atan2(vec z, vec x) as a float)), a float (the
 * frame's var_4 spills) — inlined in each routine */
static float aim_err(const gplayer *a)
{
    const float t = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
    return xf32(__builtin_fabsl(ang_delta(a->heading, t)));
}

/* the hover's height jittered: + (random % 50) / 100 (signed, so always 0: fild, fadd — a −0 offset becomes +0) */
static void hover_jitter(gplayer *a)
{
    a->ai.hv.off = xf32((long double)(rnd() % 50 / 100) + a->ai.hv.off);
}

/* the kind record's dword at `ofs` of the kinds' table (0x578bf0: 128-byte records; kind 0x52's +0x60 = 0x2960, …) */
static int32_t kind_dword(uint32_t ofs)
{
    int32_t v;
    memcpy(&v, *g_gobj.actor_kinds + ofs, 4);
    return v;
}

/* a uint32 as fild loads it, with retail's fix-up for the sign bit (fadd 2^32 as a float: .rdata 0x52dd58, rounded) */
static long double u2ld(uint32_t v)
{
    long double f = (int32_t)v;
    if ((int32_t)v < 0) f += 0x1p32f;
    return f;
}

static void put_f(uint32_t *d, float v) { memcpy(d, &v, 4); }

#endif
/* FUN_004539f0 / YSF_0043b0b0 (thiscall, retn 4): the take-off with vy v (0x4033e0 on the channel: on the ground only; v spilled as a
 * float into its own argument's slot first), then the dust request (unk_494 bit 0) */
void ai_take_off(gplayer *a, float v)
{
    const float f = xf32(v);
    int32_t d;
    memcpy(&d, &f, 4);
    mot_take_off(&a->spr, a, &d);
    a->unk_494 |= 1u;
}

#ifndef DE_GAME_YSF
/* FUN_00453fe0 (thiscall; EAX): the live actors (pool order, unrolled by 4) whose parent is a and whose hp is not 0 (fcom
 * 0: test 44h jnp — NaN counts) */
int32_t ai_children(const gplayer *a)
{
    int32_t k = 0;
    void *const *live = g_gobj.pool[GP_ACTOR].live;                   /* .data 0x559d40 */
    const uint32_t n = g_gobj.pool[GP_ACTOR].n;                       /* .data 0x559d44 */
    for (uint32_t i = 0; i < n; i++) {
        const gplayer *o = live[i];
        if (!(0.0f == o->stats.hp) && o->ai.parent == a) k++;
    }
    return k;
}

#endif
/* FUN_00446eb0 / YSF_0042b950 (cdecl; st0, a float — spilled into its own argument's slot): a script's degrees as the engine's radians:
 * 90 − deg wrapped into [0, 360) (signed remainders), past 179 less 360, × (double)(float)(π/180) (.rdata 0x52c010). −1
 * and 360: 45 × ((random_u15 >> 16) % 7) — always 0 (a 15-bit draw), the draw still taken */
float ang_from_deg(int32_t deg)
{
    int32_t v;
    if (deg == -1 || deg == 360)
        v = (((int32_t)random_u15() >> 16) % 7) * 45;
    else {
        int32_t c = (int32_t)(90u - (uint32_t)deg);
        if (c < 0) c = 360 - (int32_t)(0u - (uint32_t)c) % 360;       /* neg; cdq; idiv 360; sub 360, edx */
        else c %= 360;
        if (c >= 180) c -= 360;
        v = c;
    }
    return xf32((long double)v * 0x1.1df46ap-6);
}
#ifndef DE_GAME_YSF

/* .rdata 0x52fc1c..0x52fc80: the difficulty's HP factors, two per kind group, indexed by difficulty from each group's
 * base (its [0] the previous group's [2]; the ends are string bytes) */
RETAIL_STATIC(0x52fc1c, const uint32_t, s_diff_k, [26]) = {
    0x0074696eu, 0x3fd9999au, 0x40133333u, 0x3fb33333u, 0x3fe66666u, 0x3fd9999au, 0x40133333u, 0x3fd9999au, 0x40133333u,
    0x3fa3d70au, 0x3fd28f5cu, 0x40000000u, 0x40800000u, 0x3fd9999au, 0x40133333u, 0x3fbc49bau, 0x40070a3du, 0x3f8ccccdu,
    0x3f99999au, 0x3fd9999au, 0x40133333u, 0x3fa66666u, 0x3fcccccdu, 0x3fb33333u, 0x3fe66666u, 0x726f7773u };
static float diff_k(uint32_t va, int32_t d)
{
    float f;
    memcpy(&f, &s_diff_k[(va - 0x52fc1cu) / 4 + (uint32_t)d], 4);
    return f;
}

/* a stat from its curve: floor(2^((k − 50) / 20) × ((hi − lo) × t + lo)) — each step a float, the floor's argument the
 * float as a double (the C library's floor is exact) */
static float stat_curve(double (*pw)(double, double), float k, const float *c, float t)
{
    const float e = xf32(((long double)k - 50.0) / 20.0);             /* .rdata 0x52fbe0, 0x52fbd8 */
    const float p = xf32(pw(2.0, e));                                 /* 0x52e900 */
    const float m = xf32(((long double)c[1] - c[0]) * t + c[0]);
    const float q = xf32((long double)p * m);
    return xf32(floor(q));
}

/* FUN_0042f5e0 (cdecl; Felghana: ysf/gstats.c): an enemy's stats from record rec and level (0: the record's; with a difficulty: record 65 at 48,
 * 67 at 47, 12 at 26 on map 89) — level, unk_10 = mul × level + add, max HP / STR / DEF / Exp from the curves (t =
 * (level − 1) / 59.0, unsigned), gold = floor(2^((gold_k − 50) / 20) × (level ≤ 30: 4 × 5^(level / 15); else 10 ×
 * level − 200, unsigned)), the four resistances and byte +0x104 from the record. With a difficulty (> 0): in a boss
 * fight records 6 (DEF + 15), 15 (STR + 10), 35 (STR + 20, DEF − 1); max HP × the difficulty's factor by record group,
 * some groups' STR / DEF moved; then (but records 2, 6, 25, 32, 38, 43..45, 56, 58..60, above 61, and 35 / 42 in a boss
 * fight) the champion roll: n elements (3 at difficulty 2, else the scripts' flags 0..2 above −1), a full draw r (the
 * inlined twister: random_u32), r % 100 ≤ n + 1: tint (byte +0x105) = (r >> 8) % n, unk_4d0 and max HP doubled, the
 * resistances 1 but the tint's −0.05 (tint 3+: none). HP = max HP (every path) */
void enemy_stats(gplayer *a, uint32_t rec, uint32_t level)
{
    const genemy_c_refs *R = &g_genemy_c;
    const genemy_c_calls *C = &g_genemy_c_calls;
    const gestat_rec *r = (const gestat_rec *)((const uint8_t *)*g_gai.recs + rec * 0x108u);
    uint8_t *sb = (uint8_t *)&a->stats.unk_30;                        /* +0x104, +0x105 */
    uint32_t lv = level;
    if (lv == 0) lv = r->level;
    const uint32_t k = rec + 14;                                      /* var_8: the jump table's index */
    if (*R->difficulty > 0) {
        if (k == 0x4f) lv = 48;
        else if (k == 0x51) lv = 47;
        else if (k == 0x1a && *R->map == 0x59) lv = k;
    }
    a->stats.level = (int32_t)lv;
    a->stats.unk_10 = xf32((long double)r->atk_mul * u2ld(lv) + r->atk_add);
    const float t = xf32(x87_rt(u2ld(lv - 1)) / 59.0);                /* 0x42f67e: fdiv qword .rdata 0x52fc08 */
    const gestat_curve *cv = R->curve;
    a->stats.max_hp = stat_curve(C->pow_hp, r->hp_k, cv->hp, t);
    a->stats.str = stat_curve(C->pow_str, r->str_k, cv->str, t);
    a->stats.def = stat_curve(C->pow_def, r->def_k, cv->def, t);
    a->stats.exp = stat_curve(C->pow_exp, r->exp_k, cv->exp, t);
    volatile double g;                                                /* var_10, here a qword (fstp qword [esp+30h]) */
    if (lv > 30u) g = (double)u2ld(lv * 10u - 200u);
    else {
        const float p5 = xf32(C->pow_lv(5.0, (double)u2ld(lv / 15u)));   /* .rdata 0x52ebe8 */
        g = (double)((long double)p5 * 4.0);                          /* 0x52e8e8 */
    }
    const float e = xf32(((long double)r->gold_k - 50.0) / 20.0);
    const float pg = xf32(C->pow_gold(2.0, e));
    const float gf = xf32(g);                                         /* var_4 */
    const float q = xf32((long double)pg * gf);
    a->stats.gold = crt_ftol(xf32(floor(q)));
    put_f(&a->stats.unk_18[0], xf32(r->res[0]));
    put_f(&a->stats.unk_18[1], xf32(r->res[1]));
    put_f(&a->stats.unk_18[2], xf32(r->res[2]));
    put_f(&a->stats.unk_18[3], xf32(r->res[3]));
    sb[0] = r->b4f;
    const int32_t d = *R->difficulty;
    if (d <= 0) goto done;
    const long double ten = 10.0;                                     /* fld .rdata 0x52eb30: kept in st through the switch */
    if (*R->boss_on) {
        if (k == 0x14) a->stats.def = xf32((long double)a->stats.def + 15.0);   /* 0x52bf50 */
        else if (k == 0x1d) a->stats.str = xf32((long double)a->stats.str + ten);
        else if (k == 0x31) {
            a->stats.str = xf32((long double)a->stats.str + 20.0);   /* 0x52fbd8 */
            a->stats.def = xf32((long double)a->stats.def - 1.0);    /* 0x52c080 */
        }
    }
    switch (k) {                                                      /* the table 0x42fd6c by k − 0x14 (above 0x3D: default) */
    case 21:
        a->stats.max_hp = xf32((long double)diff_k(0x52fc74u, d) * a->stats.max_hp);
        break;
    case 20: case 46:
        a->stats.max_hp = xf32((long double)diff_k(0x52fc6cu, d) * a->stats.max_hp);
        break;
    case 52: case 58:
        a->stats.max_hp = xf32((long double)diff_k(k == 52 ? 0x52fc64u : 0x52fc4cu, d) * a->stats.max_hp);
        a->stats.str = xf32((long double)a->stats.str + 5.0);        /* 0x52ebe8 */
        break;
    case 57:
        a->stats.max_hp = xf32((long double)diff_k(0x52fc5cu, d) * a->stats.max_hp);
        break;
    case 39: case 80:
        a->stats.max_hp = xf32((long double)diff_k(0x52fc54u, d) * a->stats.max_hp);
        a->stats.str = xf32((long double)a->stats.str + 8.0);        /* 0x52dad0 */
        break;
    case 69:
        a->stats.max_hp = xf32((long double)diff_k(0x52fc44u, d) * a->stats.max_hp);
        break;
    case 72:
        a->stats.max_hp = xf32((long double)diff_k(0x52fc3cu, d) * a->stats.max_hp);
        a->stats.str = xf32((long double)a->stats.str - 5.0);
        break;
    case 79:                                                          /* the kept 10: fadd [STR] */
        a->stats.max_hp = xf32((long double)diff_k(0x52fc34u, d) * a->stats.max_hp);
        a->stats.str = xf32(ten + a->stats.str);
        break;
    case 77:
        a->stats.max_hp = xf32((long double)diff_k(0x52fc2cu, d) * a->stats.max_hp);
        a->stats.str = xf32((long double)a->stats.str - 3.0);        /* 0x52ddc0 */
        break;
    case 81:                                                          /* the kept 10: fsubr [STR] */
        a->stats.max_hp = xf32((long double)diff_k(0x52fc24u, d) * a->stats.max_hp);
        a->stats.str = xf32((long double)a->stats.str - ten);
        a->stats.def = xf32((long double)a->stats.def - 5.0);
        break;
    default:
        a->stats.max_hp = xf32((long double)diff_k(0x52fc1cu, d) * a->stats.max_hp);
        break;
    }
    if (k - 14u > 0x3du) goto done;
    switch (k) {
    case 0x10: case 0x14: case 0x27: case 0x2e: case 0x34: case 0x39: case 0x3a: case 0x3b: case 0x46: case 0x48: case 0x49:
    case 0x4a:
        goto done;
    default:
        break;
    }
    if (*R->boss_on && (k == 0x31 || k == 0x38)) goto done;
    uint32_t n = 0;
    if (*R->difficulty == 2) n = 3;
    else {
        if (R->flags[0] > -1) n = 1;
        if (R->flags[1] > -1) n++;
        if (R->flags[2] > -1) n++;
    }
    const uint32_t w = random_u32();                                  /* inlined: 0x5e6a9c == 351 reloads (0x40c550) */
    if (n == 0) goto done;
    if (w % 100u > n + 1) goto done;
    sb[1] = (uint8_t)((w >> 8) % n);
    a->unk_4d0 = xf32((long double)a->unk_4d0 * 2.0);                 /* .rdata 0x52e900 */
    const uint8_t tint = sb[1];
    sb[1] = tint;
    a->stats.max_hp = xf32(2.0 * (long double)a->stats.max_hp);
    /* (cmp tint, −1: never equal — the resistances 0, then +0xEC 0, dead) */
    put_f(&a->stats.unk_18[3], 1.0f);
    put_f(&a->stats.unk_18[2], 1.0f);
    put_f(&a->stats.unk_18[1], 1.0f);
    put_f(&a->stats.unk_18[0], 1.0f);
    switch (tint) {
    case 0: put_f(&a->stats.unk_18[0], -0.05f); break;              /* .rdata 0x52fbe8 */
    case 1: put_f(&a->stats.unk_18[1], -0.05f); break;
    case 2: put_f(&a->stats.unk_18[2], -0.05f); break;
    default: break;
    }
done:
    a->stats.hp = xf32(a->stats.max_hp);
}

#endif
#ifdef DE_GAME_YSF
#define EMEL_AT ((int32_t *)(void *)((uint8_t *)g_ps + 0x13ac))   /* 0x5c5690 */
#define EMEL_MAX 9999
#define GOLD_AT (&g_ps->stats.gold)
#define GOLD_PL (*g_ps_update.player)
#else
#define EMEL_AT g_genemy_c.emel
#define EMEL_MAX 999999
#define GOLD_AT g_genemy_c.gold
#define GOLD_PL g_genemy_c.players[0]
#endif
/* FUN_0046c840 / YSF_0047a430 (at most 9999 there) (cdecl; AL): Emel += d (wrapping), clamped to 0..999999 (999999 or more: 999999); AL: it changed */
uint8_t emel_add(int32_t d)
{
    int32_t *e = EMEL_AT;
    const int32_t old = *e;
    int32_t v = (int32_t)((uint32_t)old + (uint32_t)d);
    *e = v;
    if (v >= EMEL_MAX) {
        *e = EMEL_MAX;
        return old != EMEL_MAX;
    }
    if (v < 0) {
        v = 0;
        *e = 0;
    }
    return old != v;
}

/* FUN_0046c880 / YSF_0047a470 (cdecl; AL): gold += d (wrapping), clamped to 0..999999; changed: the player's copy (stats.gold) too, AL 1 */
uint8_t gold_add(int32_t d)
{
    int32_t *g = GOLD_AT;
    const int32_t old = *g;
    int32_t v = (int32_t)((uint32_t)old + (uint32_t)d);
    *g = v;
    if (v > 999999) {
        v = 999999;
        *g = v;
    } else if (v < 0) {
        v = 0;
        *g = v;
    }
    if (old == v) return 0;
    gplayer *p = GOLD_PL;
    if (p) p->stats.gold = v;
    return 1;
}

#ifndef DE_GAME_YSF

/* FUN_004286d0 (cdecl): every live effect (pool order; the list and count read once) not dead (+0x11 0) and owned by m
 * (+0x160: the matrix it follows) or marked +0x1CC 1 gets +0x194 1 (rfx.h geffect.check: its end runs) */
void fx_end_owned(const void *m)
{
    void *const *live = g_gobj.pool[GP_EFFECT].live;                  /* .data 0x559e84 */
    const uint32_t n = g_gobj.pool[GP_EFFECT].n;                      /* .data 0x559e88 */
    for (uint32_t i = 0; i < n; i++) {
        uint8_t *e = live[i];
        if (e[0x11]) continue;
        const void *own;
        memcpy(&own, e + 0x160, sizeof own);
        if (own == m || e[0x1cc] == 1) e[0x194] = 1;
    }
}

/* FUN_0041f810 (cdecl): out = in's (x, 0, z) made unit — out y 0 first; s = x² + z² (a float, spilled into its own first
 * argument's slot); 0 == s (fcom: test 44h jnp; NaN: the root): x, z 0; else × 1 / the table root (rgoxx.h, as 0x402460),
 * each a float */
void vec_xz_unit(float *out, const float *in)
{
    out[1] = 0.0f;
    const float s = xf32((long double)in[2] * in[2] + (long double)in[0] * in[0]);
    if (0.0f == s) {
        out[0] = 0.0f;
        out[2] = 0.0f;
        return;
    }
    const float inv = xf32(1.0L / actor_sqrt(&s));
    out[0] = xf32((long double)in[0] * inv);
    out[2] = xf32((long double)inv * in[2]);
}

#endif
/* FUN_0044a590 / YSF_0042e080 (thiscall, retn 8; EAX the last water ray's AL — a /GS frame, its cookie at entry ESP − 0x14): placed at p
 * facing yaw — ground_y p's y; a ray 50 down from p (0x429160, 0x437aa0) hitting within 1.5 (0.25 with coll.flags bit 3)
 * of it (|ground_y − hit y| as a float; fcompp: test 41h jz, NaN: p's y) puts ground_y on the hit; y = (unk_4d8 + …) +
 * unk_408 each way. spawn = (p x, y, p z), spawn_yaw, heading, yaw; unk_380 / unk_384 = unk_408 + ground_y; pos,
 * last_pos and the volume's centre (p x, y, p z) as dwords. Two water rays (0x437970) toward (p x, ground_y − 0.05, p z):
 * from pos (a hit: wading, water_y the hit y) and from pos + (0, 50, 0) (a hit: under, water_y).
 * Felghana: the second is cast only when the first hit: water_y the point 50 up (its end's start), under whatever it finds */
uint8_t actor_place(gplayer *a, const float *p, float yaw)
{
#ifdef DE_GAME_YSF
    const struct { const float *down, *probe; } R_ = { *g_ray_dir, g_gact_tick.probe }, *R = &R_;
#else
    const genemy_c_refs *R = &g_genemy_c;
#endif
    gray r1, r2, r3;                                                  /* var_184, var_244, var_C4 */
#ifdef DE_GAME_YSF
    a->unk_434 = xf32(p[1]);                                          /* 0x42e0b1 */
#endif
    a->ground_y = xf32(p[1]);
    uint32_t py, px, pz;                                              /* var_268, ebx, ebp */
    memcpy(&py, &p[1], 4);
    memcpy(&px, &p[0], 4);
    memcpy(&pz, &p[2], 4);
    float pyf;
    memcpy(&pyf, &py, 4);
    float y = xf32(((long double)a->unk_4d8 + a->unk_408) + pyf);
    ray_init(&r1, p, R->down);
    if (ray_cast_a(&r1)) {
        const float k = (a->coll.flags & 8u) ? 0.25f : 1.5f;           /* .rdata 0x52d66c, 0x52c0b8 */
        const float dy = xf32((long double)a->ground_y - r1.hit[1]);
        const float ady = xf32(__builtin_fabsl(dy));
        a->ground_y = k > ady ? xf32(r1.hit[1]) : xf32(p[1]);
        y = xf32(((long double)a->unk_4d8 + a->ground_y) + a->unk_408);
    }
    float px2, pz2;                                                   /* var_260, var_258 (p re-read) */
    memcpy(&px2, &p[0], 4);
    memcpy(&pz2, &p[2], 4);
    const float gy5 = xf32((long double)a->ground_y - 0x1.99999ap-5);  /* var_25C; .rdata 0x52fea0 */
    uint32_t yb;
    memcpy(&yb, &y, 4);
    const float yw = xf32(yaw);                                       /* fld arg_4; fst, fst, fstp */
    memcpy(&a->spawn[0], &px, 4);
    a->spawn_yaw = yw;
    memcpy(&a->spawn[1], &yb, 4);
    a->heading = yw;
    a->yaw = yw;
    memcpy(&a->spawn[2], &pz, 4);
    const float h = xf32((long double)a->unk_408 + a->ground_y);      /* var_270 */
    a->unk_384 = h;
    a->unk_380 = h;
    memcpy(&a->pos[0], &px, 4);
    memcpy(&a->pos[1], &yb, 4);
    memcpy(&a->pos[2], &pz, 4);
    memcpy(&a->last_pos[0], &px, 4);
    memcpy(&a->coll.at[0], &px, 4);
    memcpy(&a->last_pos[1], &yb, 4);
    memcpy(&a->coll.at[1], &yb, 4);
    memcpy(&a->last_pos[2], &pz, 4);
    memcpy(&a->coll.at[2], &pz, 4);
    float d[3];                                                       /* var_26C */
    d[0] = xf32((long double)px2 - a->pos[0]);
    d[1] = xf32((long double)gy5 - a->pos[1]);
    d[2] = xf32((long double)pz2 - a->pos[2]);
    ray_init(&r2, a->pos, d);
#ifdef DE_GAME_YSF
    const uint8_t wet = ray_cast_b(&r2);
    if (wet) {
#else
    if (ray_cast_b(&r2)) {
#endif
        a->wading = 1;
        a->water_y = xf32(r2.hit[1]);
    }
    float f[3], d2[3];                                                /* var_26C (again), var_250 */
    f[0] = xf32((long double)a->pos[0] + R->probe[0]);
    f[1] = xf32((long double)a->pos[1] + R->probe[1]);
    f[2] = xf32((long double)a->pos[2] + R->probe[2]);
    d2[0] = xf32((long double)px2 - f[0]);
    d2[1] = xf32((long double)gy5 - f[1]);
    d2[2] = xf32((long double)pz2 - f[2]);
    ray_init(&r3, f, d2);
#ifdef DE_GAME_YSF
    if (wet) {
        a->water_y = xf32(r3.hit[1]);
        ray_cast_b(&r3);
        a->under = 1;
    }
    return wet;
#else
    const uint8_t hit = ray_cast_b(&r3);
    if (hit) {
        a->under = 1;
        a->water_y = xf32(r3.hit[1]);
    }
    return hit;
#endif
}
#ifndef DE_GAME_YSF

/* the twins' routine (0x4563c0 / 0x456720, byte-alike but their globals, kind record, enemy record and other player):
 * nothing while unk_590; 0x577d05: stands (wait 1). State 0: stats (0x42f5e0, the kind record's +0x60 − 14), coll flags
 * 0x84, mask 0x3F, no footsteps, flags16c 0x110, init, record r's walk, HP the carried one when ≥ 1 (fcom 1: test 1 jnz;
 * NaN not), idle 2. 1: idles. 2, no sub: 0x400 for 1 (near 0) — within 1.5 (fcomp test 41h jnz; NaN not) 0x10, within
 * 1.2 sub 2 (near 1); past 15 (NaN stays) the AI reset. Then (every state but the stand) the target: with the other
 * player slot set, that one when it stands nearer to player 0 than the actor does (squared distances as floats, fcompp
 * test 1 jnz: equal → player 0, NaN → the other), else player 0; a target below 1 HP (fld1 fcomp: test 41h jnz; NaN not)
 * → player 0 (a NULL target with no other slot: retail's own fault); the HP carried */
static void twin(gplayer *a, int32_t *close, uint32_t kofs, int32_t rec, float *carry, int32_t oi)
{
    const genemy_c_refs *R = &g_genemy_c;
    if (a->unk_590) return;
    if (*R->no_exit) {
        ai_stop(a, 1);
        return;
    }
    switch (a->ai.state) {
    case 0: {
        g_genemy_c_calls.stats_twin(a, (uint32_t)(kind_dword(kofs) - 14), 0);
        a->coll.flags = 0x84;
        a->coll.mask = 0x3f;
        a->steps = 0;
        a->flags16c = 0x110;
        ai_init(a);
        ai_move_params(a, rec);
        const float v = *carry;
        if (v >= 1.0f) a->stats.hp = xf32(v);
        a->ai.idle = 2;
        break;
    }
    case 1:
        ai_idle(a);
        break;
    case 2:
        if (a->ai.unk_690 == 0) {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = 1;
            *close = 0;
            if (1.5f > a->ai.unk_6bc) {                               /* .rdata 0x52c0b8 */
                a->ai.unk_690 = 0x10;
                a->ai.unk_694 = 1;
                *close = 1;
            }
            if (1.2f > a->ai.unk_6bc) {                               /* 0x5312d8 */
                a->ai.unk_690 = 2;
                a->ai.unk_694 = 1;
                *close = 1;
            }
        }
        if (a->ai.unk_6bc > 15.0) ai_reset(a);                        /* 0x52bf50 */
        break;
    default:
        break;
    }
    gplayer *const other = R->players[oi];
    gplayer *p0 = R->players[0];
    if (other) {
        const float d1x = xf32((long double)p0->pos[0] - a->pos[0]);
        const float d1y = xf32((long double)p0->pos[1] - a->pos[1]);
        const float d1z = xf32((long double)p0->pos[2] - a->pos[2]);
        const float d2x = xf32((long double)p0->pos[0] - other->pos[0]);
        const float d2y = xf32((long double)p0->pos[1] - other->pos[1]);
        const float d2z = xf32((long double)p0->pos[2] - other->pos[2]);
        const float s1 = xf32(((long double)d1y * d1y + (long double)d1x * d1x) + (long double)d1z * d1z);
        const float s2 = xf32(((long double)d2y * d2y + (long double)d2x * d2x) + (long double)d2z * d2z);
        a->ai.target = s2 >= s1 ? p0 : other;
        p0 = R->players[0];
    }
    if (1.0f > a->ai.target->stats.hp) a->ai.target = p0;
    *carry = xf32(a->stats.hp);
}

/* FUN_004563c0 (thiscall): the first twin (kind record 0x2960, enemy record 0x44; 0x579c14, 0x57a120, player 2) */
void enemy_ai71(gplayer *a)
{
    const genemy_c_refs *R = &g_genemy_c;
    twin(a, R->near_a, 0x2960u, 0x44, R->carry_a, 2);
}

/* FUN_00456720 (thiscall): the second (kind record 0x29e0, enemy record 0x45; 0x579c18, 0x57a124, player 1) */
void enemy_ai72(gplayer *a)
{
    const genemy_c_refs *R = &g_genemy_c;
    twin(a, R->near_b, 0x29e0u, 0x45, R->carry_b, 1);
}

/* FUN_0045aca0 (thiscall): a boss (enemy record 0x3B). Hit: hits + 1 and, out of motions 7 / 8, random % 100 below 6 ×
 * hits (unsigned): the guard — hits, hits6 0, stance 6, motion 6, sub 2 for 60. Touch bit 2 (not hit) in motion 6: hits6
 * + 1, the sub's time + 5, random % 100 below 4 × hits6: out of it (stance 0, motion 3, sub 1 for 28). State 0: 0x579c68
 * and the boss fight on, stats (kind record 0x24e0), coll 0x88 / 0x2F, no footsteps, flags16c 0x1100100, init. 1:
 * alerted (0x453730). 2: no sub — the guard ended (motion 301, sub 2 for 11), then sub 0x400 for 30..59, 7 in 100 beyond 5
 * (fcomp test 5 jp; NaN not) sub 2 for 30..59, aim 2; within 0.75 out of motions 6..8 on the ground facing within π/4:
 * motion 3 (sub 1, 28); 1 in 100 within 5 (test 1 jnz: NaN not) the same; 7 in 100 within 4.5, not in 8 / 6, off cooldown:
 * motion 8 (sub 1, 50, cooldown 50); 6 in 100 beyond 4.5 and within 8.25, not in 7 / 6, off cooldown: motion 7 (alike).
 * Then hp changed (fucompp test 44h jnp; NaN changed): the boss bar (HUD objs[2]); in its arena (0x579bf4) z clamped to
 * −5.825..5.525 (NaN kept) */
void enemy_ai62(gplayer *a)
{
    const genemy_c_refs *R = &g_genemy_c;
    if (a->unk_590) return;
    if (a->touch & 2u) {
        a->ai.hits += 1;
        const int32_t m = a->spr.id;
        if (m != 7 && m != 8) {
            const int32_t r = rnd() % 100;
            if ((uint32_t)r < (uint32_t)a->ai.hits * 6u) {
                a->ai.hits6 = 0;
                a->ai.hits = 0;
                a->ai.stance = 6;
                chan_motion(&a->spr, 6, 0);
                a->ai.unk_690 = 2;
                a->ai.unk_694 = 60;
            }
        }
    }
    const uint32_t tc = a->touch;
    if (!(tc & 2u) && (tc & 4u) && a->spr.id == 6) {
        a->ai.hits6 += 1;
        a->ai.unk_694 += 5;
        const int32_t r = rnd() % 100;
        if ((uint32_t)r < (uint32_t)a->ai.hits6 * 4u) {
            a->ai.hits6 = 0;
            a->ai.stance = 0;
            chan_motion(&a->spr, 3, 0);
            a->ai.unk_690 = 1;
            a->ai.unk_694 = 28;
        }
    }
    switch (a->ai.state) {
    case 0:
        *R->c68 = 1;
        *R->boss_on = 1;
        g_genemy_c_calls.stats_62(a, (uint32_t)(kind_dword(0x24e0u) - 14), 0);
        a->coll.flags = 0x88;
        a->coll.mask = 0x2f;
        a->steps = 0;
        a->flags16c = 0x1100100u;
        ai_init(a);
        ai_move_params(a, 0x3b);
        break;
    case 1:
        ai_reset2(a);
        break;
    case 2: {
        if (a->ai.unk_690 == 0) {
            if (a->ai.stance == 6) {
                a->ai.stance = 0;
                chan_motion(&a->spr, 301, 0);
                a->ai.unk_690 = 2;
                a->ai.unk_694 = 11;
            }
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = rnd() % 30 + 30;
            if (rnd() % 100 < 7 && 5.0f < a->ai.unk_6bc) {           /* .rdata 0x5312dc */
                a->ai.unk_690 = 2;
                a->ai.unk_694 = rnd() % 30 + 30;
            }
            a->ai.aim = 2;
        }
        int32_t m = a->spr.id;
        if (0.75f > a->ai.unk_6bc && m != 6 && m != 7 && m != 8 && a->on_ground == 1 && aim_err(a) < PI4) {   /* 0x52dd54 */
            chan_motion(&a->spr, 3, 0);
            a->ai.unk_690 = 1;
            a->ai.unk_694 = 28;
        }
        if (rnd() % 1000 < 10 && 5.0f >= a->ai.unk_6bc) {
            m = a->spr.id;
            if (m != 6 && m != 7 && m != 8 && a->on_ground == 1 && aim_err(a) < PI4) {
                chan_motion(&a->spr, 3, 0);
                a->ai.unk_690 = 1;
                a->ai.unk_694 = 28;
            }
        }
        if (rnd() % 1000 < 70 && 4.5f >= a->ai.unk_6bc) {           /* 0x53132c */
            m = a->spr.id;
            if (m != 8 && m != 6 && a->ai.unk_680 == 0 && a->on_ground == 1 && aim_err(a) < PI4) {
                chan_motion(&a->spr, 8, 0);
                a->ai.unk_690 = 1;
                a->ai.unk_694 = 50;
                a->ai.unk_680 = 50;
            }
        }
        if (rnd() % 1000 < 60 && 4.5f < a->ai.unk_6bc && 8.25f >= a->ai.unk_6bc) {   /* 0x531384 */
            m = a->spr.id;
            if (m != 7 && m != 6 && a->ai.unk_680 == 0 && a->on_ground == 1 && aim_err(a) < PI4) {
                chan_motion(&a->spr, 7, 0);
                a->ai.unk_690 = 1;
                a->ai.unk_694 = 50;
                a->ai.unk_680 = 50;
            }
        }
        break;
    }
    default:
        break;
    }
    if (a->stats.hp != a->ai.bar_hp) {
        a->ai.bar_hp = xf32(a->stats.hp);
        hud_set(&g_hud.objs[2], a->id, 6, a->stats.hp, a->stats.max_hp);   /* retail 0x567788 */
    }
    if (!*R->bf4) return;
    if (5.525f < a->pos[2]) a->pos[2] = 5.525f;                       /* fcom 0x531380: test 5 jp */
    if (-5.825f > a->pos[2]) a->pos[2] = -5.825f;                     /* fcom 0x53137c: test 41h jnz */
}

/* FUN_0045b370 (thiscall): enemy record 0x3C. 0x577d05: stands (wait 1). Out of motion 1 hit_left 0; hit: hit_left 0, sub 2
 * for 30, cooldown 30. State 0: 0x579bfc + 1, stats (kind record 0x2560), coll 0x88 / 0x2F, no footsteps, flags16c
 * 0x100110, init. 1: idles (a tail call). 2: no sub — aim 0, turn 0.08, sub 0x20 for 30..59; within 10 (fcomp test 41h
 * jnz; NaN not), off cooldown, on the ground, facing within π/16 ((double)(float), .rdata 0x52c088): the charge — sub
 * 0x800 for 60..119, cooldown 60..119, turn 0.01 */
void enemy_ai63(gplayer *a)
{
    if (a->unk_590) return;
    if (*g_genemy_c.no_exit) {
        ai_stop(a, 1);
        return;
    }
    if (a->spr.id != 1) a->hit_left = 0;
    if (a->touch & 2u) {
        a->hit_left = 0;
        a->ai.unk_690 = 2;
        a->ai.unk_694 = 30;
        a->ai.unk_680 = 30;
    }
    switch (a->ai.state) {
    case 0:
        *g_gobj.counted += 1;
        g_genemy_c_calls.stats_63(a, (uint32_t)(kind_dword(0x2560u) - 14), 0);
        a->coll.flags = 0x88;
        a->coll.mask = 0x2f;
        a->steps = 0;
        a->flags16c = 0x100110u;
        ai_init(a);
        ai_move_params(a, 0x3c);
        return;
    case 1:
        ai_idle(a);                                                   /* jmp */
        return;
    case 2:
        break;
    default:
        return;
    }
    if (a->ai.unk_690 == 0) {
        a->ai.aim = 0;
        a->ai.mv.turn = 0.08f;                                        /* .rdata 0x531388 */
        a->ai.unk_690 = 0x20;
        a->ai.unk_694 = rnd() % 30 + 30;
    }
    if (!(10.0f > a->ai.unk_6bc) || a->ai.unk_680 != 0 || a->on_ground != 1) return;   /* 0x52ec60 */
    if (!(aim_err(a) < 0x1.921fb6p-3)) return;                        /* test 5 jp */
    a->ai.unk_690 = 0x800;
    a->ai.unk_680 = rnd() % 60 + 60;
    const int32_t r = rnd();
    a->ai.mv.turn = 0.01f;                                            /* 0x52fe50 */
    a->ai.unk_694 = r % 60 + 60;
}

/* FUN_00464360 (thiscall): a spawned child (enemy record 0x15). Every call its touch attack anew (0x453a50: 1 test, 45,
 * 0, 1.1, r 0.26, no orbit, side 1 — a new attack id each frame). State 0: init, state 4 phase 2. State 4 — phase 0: the
 * walk record, coll flags 8, phase 1, the hop (0x4539f0, 0.085), off the ground, the parent's heading ± random_range(0..2π
 * × 0.1), run ± 0.5; 1: wait 1 (so the turn 0x453770 below only counts it down), dir along the heading, the walk
 * (0x454830 0, 0); landed with a parent: phase 2, coll 0x88; 2: turns to vec (mv.turn), stops (wait 0); off cooldown on
 * the ground motion 7, cooldown random % 60 */
void enemy_ai24(gplayer *a)
{
    if (a->unk_590) return;
    ai_attack(a, 1, 45.0f, 0.0f, 1.1f, 0.26f, 0.0f, 0.0f, 0.0f, 0, 1);   /* .rdata 0x5314dc, 0x5314e0, 0x5314e4 */
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x15);
        a->ai.state = 4;
        a->ai.phase = 2;
        return;
    case 4:
        break;
    default:
        return;
    }
    switch (a->ai.phase) {
    case 0: {
        ai_move_params(a, 0x15);
        a->coll.flags = 8;
        a->ai.phase = 1;
        ai_take_off(a, 0.085f);                                       /* 0x5314d8 */
        a->on_ground = 0;
        a->heading = xf32(a->ai.parent->heading);
        const float t = xf32((long double)random_f() * 0x1.921fb6p+2);   /* .rdata 0x52c0a0: (double)(float)2π */
        const float s = xf32((long double)t * 0x1.99999ap-4);         /* 0x52fde0 */
        a->heading = xf32((long double)random_range(xf32(-(long double)s), s) + a->heading);
        a->ai.mv.run = xf32((long double)random_range(-0.5f, 0.5f) + a->ai.mv.run);   /* 0x52fe54, 0x52c64c */
        return;
    }
    case 1:
        a->ai.wait = 1;
        ai_aim(a, 1);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
        ai_walk(a, 0, 0);
        if (a->ai.parent && a->on_ground) {
            a->ai.phase = 2;
            a->coll.flags = 0x88;
        }
        return;
    case 2:
        ai_face(a, a->ai.vec, a->ai.mv.turn);
        ai_stop(a, 0);
        if (a->ai.unk_680 != 0 || a->on_ground != 1) return;
        chan_motion(&a->spr, 7, 0);
        a->ai.unk_680 = rnd() % 60;
        return;
    default:
        return;
    }
}

/* FUN_00468450 (thiscall): a hopping child (enemy record 0x25). Every call its touch attack anew (0x453a50: 1, 45, 0, 1,
 * r 0.3, no orbit, side by kind: 0x33 1, 0x40 8, 0x41 0x10, 0x43 0x20, 0x44 0x39, else 0). State 0: init; 1: idles; 2:
 * no sub — 0x800 for 30..59, 7 in 100 beyond 5 sub 2 for 30..59; past 15 the AI reset. State 4 — phase 0: landed, init,
 * the AI reset, timer 1; 1: coll 8, unk_46f 1; 2: with a parent, a random heading (−π..π), at the parent's point raised
 * 1.25..1.5, unk_46f 0, coll 0x88; 3: rebound 0, the hop (0.3475), yaw = heading, base speed 0.1..0.15; 4: cap 3, wait 1,
 * dir along the heading, the walk — landed with a parent: init, state 4 phase 5 (each phase but 0 / 4 steps on). Then
 * (state 4, 5) dir = vec, hover (0x4537e0), turn, walk; 10 above its ground (fcomp test 41h jnz; NaN not): killed. States
 * 2, 4, 5: 1 in 200 a hop (0.225) */
void enemy_ai40(gplayer *a)
{
    if (a->unk_590) return;
    const int32_t k = a->kind;
    int32_t c9 = k == 0x33;
    if (k == 0x40) c9 = 8;
    if (k == 0x41) c9 = 0x10;
    if (k == 0x43) c9 = 0x20;
    if (k == 0x44) c9 = 0x39;
    ai_attack(a, 1, 45.0f, 0.0f, 1.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0, c9);   /* .rdata 0x5314dc, 0x52be3c */
    switch ((uint32_t)a->ai.state) {                                  /* the table 0x4684e0 */
    case 0:
        ai_init(a);
        ai_move_params(a, 0x25);
        return;
    case 1:
        ai_idle(a);                                                   /* jmp */
        return;
    case 2:
        if (a->ai.unk_690 == 0) {
            a->ai.unk_690 = 0x800;
            a->ai.unk_694 = rnd() % 30 + 30;
            if (rnd() % 100 < 7 && 5.0f < a->ai.unk_6bc) {           /* .rdata 0x5312dc: test 5 jp */
                a->ai.unk_690 = 2;
                a->ai.unk_694 = rnd() % 30 + 30;
            }
        }
        if (a->ai.unk_6bc > 15.0) ai_reset(a);                        /* test 41h jnz */
        break;
    case 4:
        switch ((uint32_t)a->ai.phase) {                              /* the table 0x4685a7 (above 4: on to the flight) */
        case 0:
            if (a->on_ground) {
                ai_init(a);
                ai_move_params(a, 0x25);
                ai_reset(a);
                a->ai.timer = 1;
            }
            break;
        case 1:
            ai_move_params(a, 0x25);
            a->coll.flags = 8;
            a->unk_46f = 1;
            a->ai.phase += 1;
            break;
        case 2:
            if (a->ai.parent) {
                const float t = xf32((long double)random_f() * 0x1.921fb6p+2);   /* .rdata 0x52c0a0 */
                a->heading = xf32((long double)t - 0x1.921fb6p+1);    /* 0x5311f8 */
                const gplayer *p = a->ai.parent;
                uint32_t px, pz;
                float py;                                             /* var_8 */
                memcpy(&py, &p->pos[1], 4);
                memcpy(&px, &p->pos[0], 4);
                memcpy(&pz, &p->pos[2], 4);
                const float hgt = random_range(1.25f, 1.5f);          /* 0x531084, 0x52c0b8 */
                memcpy(&a->pos[0], &px, 4);
                a->pos[1] = xf32((long double)hgt + py);
                memcpy(&a->pos[2], &pz, 4);
                a->unk_46f = 0;
                a->coll.flags = 0x88;
                a->ai.phase += 1;
            }
            break;
        case 3:
            ai_move_params(a, 0x25);
            a->rebound = 0;
            a->on_ground = 1;
            ai_take_off(a, 0.3475f);                                  /* 0x531520 */
            a->yaw = xf32(a->heading);
            a->on_ground = 0;
            a->ai.mv.base = xf32(random_range(0.1f, 0.15f));          /* 0x530fa0, 0x531440 */
            a->ai.phase += 1;
            break;
        case 4:
            a->ai.cap = 3.0f;                                         /* 0x531298 */
            a->ai.wait = 1;
            ai_aim(a, 1);
            ai_walk(a, 0, 0);
            if (a->ai.parent && a->on_ground) {
                ai_init(a);
                ai_move_params(a, 0x25);
                a->ai.state = 4;
                a->ai.phase = 5;
            }
            break;
        default:
            break;
        }
        /* fall through */
    case 5:
        ai_aim(a, 2);
        ai_hover(a, a->ai.unk_6a0);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
        ai_walk(a, 0, 0);
        if ((long double)a->pos[1] - a->ground_y > 10.0) actor_kill((gobj *)a);   /* .rdata 0x52eb30 */
        break;
    default:
        return;
    }
    if (rnd() % 1000 < 5) ai_take_off(a, 0.225f);                     /* 0x5304d8 */
}

/* FUN_00464680 (thiscall): a flyer (enemy record 0x16; hovers, unk_46f). Touch bit 5: motion 5 and killed (and runs on).
 * A running timer counts up; past 600 it flies off (state 4 phase 2, flags16c bit 24). State 0: init, the walk and hover
 * records, the hover jittered, unk_46f 1, flags16c bit 24 cleared. 1: idles. 2, no sub: hover record 0x16 jittered; 3 in
 * 5 with no wait: aim 1, a random heading (0x446eb0 of random % 360), sub 0x20 for n = 10..69, wait n + 1 — else 2 in 5
 * sub 2 (wait 0), else 0x20, for 10..69. Past 20 (fcomp test 5 jp; NaN stays): the AI reset; within 12.5 (test 5 jp: NaN
 * not), off cooldown, 1 in 10, facing within π/3 (a float: .rdata 0x5313fc): the dive — aim 0, hover off 1, fall 0.01,
 * sub 0x800 for n = 70..79, wait n, cooldown 80..139, the attack (0x453a50: n − 5, 30, 0, 1, r 0.4, orbit 0, 0.25, 0, side
 * 1). In motion 1 at mark 1: wait 1. State 4 — phase 0: init and records, phase 1; 1: dir = vec, hover, turn, stop (wait
 * 0); within 1.5 of its ground (test 5 jp; NaN not): timer + 1, state 1. 2: the volume off (coll bit 7), hover off 15,
 * alike; 10 above its ground (test 41h jnz): killed */
void enemy_ai25(gplayer *a)
{
    if (a->unk_590) return;
    if (a->touch & 0x20u) {
        chan_motion(&a->spr, 5, 0);
        actor_kill((gobj *)a);
    }
    uint32_t t = (uint32_t)a->ai.timer;
    if (t) {
        a->ai.timer = (int32_t)++t;
        if (t > 600u) {
            a->ai.state = 4;
            a->ai.phase = 2;
            a->flags16c |= 0x1000000u;
        }
    }
    switch ((uint32_t)a->ai.state) {                                  /* the table 0x4646f6 */
    case 0:
        ai_init(a);
        ai_move_params(a, 0x16);
        ai_hover_params(a, 0x16);
        hover_jitter(a);
        a->unk_46f = 1;
        if (a->flags16c & 0x1000000u) a->flags16c ^= 0x1000000u;
        return;
    case 1:
        ai_idle(a);                                                   /* jmp */
        return;
    case 2:
        break;
    case 4:
        switch (a->ai.phase) {
        case 0:
            ai_init(a);
            ai_move_params(a, 0x16);
            ai_hover_params(a, 0x16);
            a->unk_46f = 1;
            a->ai.phase += 1;
            a->ai.state = 4;
            return;
        case 1:
            ai_aim(a, 2);
            ai_hover(a, a->ai.unk_6a0);
            ai_face(a, a->ai.dir, a->ai.mv.turn);
            ai_stop(a, 0);
            if ((long double)a->pos[1] - a->ground_y < 1.5) {         /* .rdata 0x52fde8 */
                a->ai.timer += 1;
                a->ai.state = 1;
            }
            return;
        case 2:
            if (a->coll.flags & 0x80u) a->coll.flags ^= 0x80u;
            a->ai.hv.off = 15.0f;                                     /* 0x52ff04 */
            ai_aim(a, 2);
            ai_hover(a, a->ai.unk_6a0);
            ai_face(a, a->ai.dir, a->ai.mv.turn);
            ai_stop(a, 0);
            if ((long double)a->pos[1] - a->ground_y > 10.0) actor_kill((gobj *)a);   /* jmp */
            return;
        default:
            return;
        }
    default:
        return;
    }
    if (a->ai.unk_690 == 0) {
        ai_hover_params(a, 0x16);
        hover_jitter(a);
        if (rnd() % 50 < 30 && a->ai.wait == 0) {
            a->ai.aim = 1;
            a->heading = ang_from_deg(rnd() % 360);
            a->unk_46f = 1;
            a->ai.unk_690 = 0x20;
            const int32_t n = rnd() % 60 + 10;
            a->ai.unk_694 = n;
            a->ai.wait = n + 1;
        } else {
            const int32_t r = rnd() % 50;
            a->unk_46f = 1;
            int32_t r2;
            if (r < 20) {
                a->ai.unk_690 = 2;
                r2 = rnd();
                a->ai.wait = 0;
            } else {
                a->ai.unk_690 = 0x20;
                r2 = rnd();
            }
            a->ai.unk_694 = r2 % 60 + 10;
        }
    }
    if (20.0f < a->ai.unk_6bc)                                        /* .rdata 0x52eccc */
        ai_reset(a);
    else if (a->ai.unk_6bc < 12.5 && a->ai.unk_680 == 0 && rnd() % 1000 < 100 && aim_err(a) < 0x1.0c1524p+0f) {   /* 0x5312b8 */
        a->ai.aim = 0;
        a->ai.hv.off = 1.0f;
        a->ai.hv.fall = 0.01f;                                        /* 0x52fe50 */
        a->unk_46f = 1;
        a->ai.unk_690 = 0x800;
        a->ai.unk_694 = rnd() % 10 + 70;
        const int32_t r = rnd() % 60;
        const int32_t n = a->ai.unk_694;
        a->ai.wait = n;
        a->ai.unk_680 = r + 80;
        ai_attack(a, n - 5, 30.0f, 0.0f, 1.0f, 0.4f, 0.0f, 0.25f, 0.0f, 0, 1);   /* 0x5313f8, 0x530f90, 0x52d66c */
    }
    if (a->spr.id == 1 && a->spr.mark == 1) a->ai.wait = 1;
}

/* FUN_00460e80 (thiscall): enemy record 9. State 2, no sub: 1 in 10 beyond 10 (fcomp test 5 jp; NaN not) sub 2 for 70,
 * else 0x400 for 60. Past 15 the AI reset; else within 2.5 (test 41h jnz; NaN not), not in motion 7, off cooldown, on the
 * ground, facing within π/4: motion 7, sub 1 for 90, cooldown 60..149. Then with flags16c bit 22 a step ahead to climb
 * (0x454570 0.25, 1) on the ground: the hop — vy 0.2, pos y + (double)0.2f (.rdata 0x52feb8), off the ground, the
 * channel's airborne flag */
void enemy_ai12(gplayer *a)
{
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 9);
        return;
    case 1:
        ai_idle(a);                                                   /* jmp */
        return;
    case 2:
        break;
    default:
        return;
    }
    if (a->ai.unk_690 == 0) {
        if (rnd() % 10 < 1 && 10.0f < a->ai.unk_6bc) {                /* .rdata 0x52ec60 */
            a->ai.unk_690 = 2;
            a->ai.unk_694 = 70;
        } else {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = 60;
        }
    }
    if (a->ai.unk_6bc > 15.0)
        ai_reset(a);
    else if (2.5f > a->ai.unk_6bc && a->spr.id != 7 && a->ai.unk_680 == 0 && a->on_ground == 1 && aim_err(a) < PI4) {   /* 0x530cb8 */
        chan_motion(&a->spr, 7, 0);
        const int32_t r = rnd() % 90;
        a->ai.unk_690 = 1;
        a->ai.unk_694 = 90;
        a->ai.unk_680 = r + 60;
    }
    if (!(a->flags16c & 0x400000u) || !ai_step_ahead(a, 0.25f, 1.0f) || !a->on_ground) return;
    a->vy = 0.2f;                                                     /* 0x531350 */
    a->pos[1] = xf32((long double)a->pos[1] + 0x1.99999ap-3);
    a->on_ground = 0;
    a->spr.unk_ba = 1;
}

/* FUN_00461160 (thiscall): enemy record 10. State 0: init, idle 1. 1: the heading turned by mv.turn × (double)0.1f
 * (.rdata 0x52fde0; a float), dir x, z its cos, sin, then idles (a tail call). 2: no sub — 0x10 beyond 7 (fcomp test 41h
 * jnz; NaN: 0x400), else 0x400, for 60. Past 15 the AI reset; within 2.25 (test 41h jnz; NaN not) and not in motion 7: off
 * cooldown on the ground facing within π/4 — motion 7, cooldown 45..89, sub 1, wait 30..74, for 30..59; else 1 in 500, not
 * in 0x800, off cooldown: sub 2 for t = 30..59, cooldown t, hit_left 0. In motion 1 the climbing hop as 0x460e80's */
void enemy_ai13(gplayer *a)
{
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 10);
        a->ai.idle = 1;
        return;
    case 1: {
        const float h = xf32((long double)a->ai.mv.turn * 0x1.99999ap-4 + a->heading);   /* var_4 */
        a->heading = h;
        a->ai.dir[0] = xf32(x87_fcos(h));
        a->ai.dir[2] = xf32(x87_fsin(a->heading));
        ai_idle(a);                                                   /* jmp */
        return;
    }
    case 2:
        break;
    default:
        return;
    }
    if (a->ai.unk_690 == 0) {
        a->ai.unk_694 = 60;
        a->ai.unk_690 = a->ai.unk_6bc > 7.0 ? 0x10 : 0x400;          /* .rdata 0x52d6b0 */
    }
    if (a->ai.unk_6bc > 15.0)
        ai_reset(a);
    else if (2.25f > a->ai.unk_6bc && a->spr.id != 7) {               /* 0x531318 */
        if (a->ai.unk_680 == 0 && a->on_ground == 1 && aim_err(a) < PI4) {
            chan_motion(&a->spr, 7, 0);
            a->ai.unk_680 = rnd() % 45 + 45;
            const int32_t r = rnd() % 45;
            a->ai.unk_690 = 1;
            a->ai.wait = r + 30;
            a->ai.unk_694 = rnd() % 30 + 30;
        }
    } else if (rnd() % 1000 < 2 && a->ai.unk_690 != 0x800 && a->ai.unk_680 == 0) {
        a->ai.unk_690 = 2;
        const int32_t t = rnd() % 30 + 30;
        a->ai.unk_694 = t;
        a->ai.unk_680 = t;
        a->hit_left = 0;
    }
    if (a->spr.id != 1 || !(a->flags16c & 0x400000u) || !ai_step_ahead(a, 0.25f, 1.0f) || !a->on_ground) return;
    a->on_ground = 0;
    a->vy = 0.2f;                                                     /* .rdata 0x531350 */
    a->pos[1] = xf32((long double)a->pos[1] + 0x1.99999ap-3);         /* 0x52feb8 */
    a->on_ground = 0;
    a->spr.unk_ba = 1;
}

/* FUN_00462cd0 (thiscall): enemy record 0x10. State 2, no sub: beyond 4 (fcomp test 5 jp; NaN: the next test) sub 0x400 for
 * 1..30; within 2.5 (test 41h jnz; NaN: the else) aim 3 (away), sub 0x400 for 30..89; else sub 2 for 1. Past 15 the AI
 * reset (and on). Not aiming away, not in motion 4 / 7, within 5.5 (test 41h jnz; NaN not), off cooldown, on the ground, 1
 * in 10: motion 7, sub 2 for 60, cooldown 70. In motion 1 with flags16c bit 22 a step ahead to climb (0x454570 0.25, 1):
 * motion 3 */
void enemy_ai19(gplayer *a)
{
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x10);
        return;
    case 1:
        ai_idle(a);                                                   /* jmp */
        return;
    case 2:
        break;
    default:
        return;
    }
    if (a->ai.unk_690 == 0) {
        if (4.0f < a->ai.unk_6bc) {                                   /* .rdata 0x52fbc8 */
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = rnd() % 30 + 1;
        } else if (2.5f > a->ai.unk_6bc) {                            /* 0x530cb8 */
            a->ai.aim = 3;
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = rnd() % 60 + 30;
        } else {
            a->ai.unk_690 = 2;
            a->ai.unk_694 = 1;
        }
    }
    if (a->ai.unk_6bc > 15.0) ai_reset(a);
    if (a->ai.aim != 3) {
        const int32_t m = a->spr.id;
        if (m != 4 && 5.5f > a->ai.unk_6bc && m != 7 && a->ai.unk_680 == 0 && a->on_ground == 1 && rnd() % 1000 < 100) {   /* 0x531328 */
            chan_motion(&a->spr, 7, 0);
            a->ai.unk_690 = 2;
            a->ai.unk_694 = 60;
            a->ai.unk_680 = 70;
        }
    }
    if (a->spr.id == 1 && (a->flags16c & 0x400000u) && ai_step_ahead(a, 0.25f, 1.0f)) chan_motion(&a->spr, 3, 0);
}
#endif
