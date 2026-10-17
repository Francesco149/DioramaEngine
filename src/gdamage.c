/* gdamage.c — what a landed hit does. See gdamage.h. x87: each retail `fstp dword` forced (xf32), long double between;
 * compares as retail orders them (each one's NaN case noted where it decides); constants the doubles of float values (hex
 * literals, .rdata VAs in the comments). The class reads are retail's virtual `call [vt]` (slot 0, 0x426bf0 for every
 * class: `mov al, [ecx+10h]`), read directly as ghit.c does. Retail keeps temporaries in its own argument slots (the
 * rolls, 0x46c8d0, 0x46c7a0) — the port in locals. */
#define DIRECTINPUT_VERSION 0x0800
#include "gdamage.h"
#include <dinput.h>
#include <math.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gai.h"
#include "genemy_c.h"
#include "genemy_d.h"
#include "gmath.h"
#include "gmotion.h"
#include "gobj.h"
#include "gsound.h"
#include "gxx.h"
#include "pstats.h"
#include "rgoxx.h"
#include "rhud.h"
#include "rtext.h"

static gplayer *s_players[3];
static const int32_t s_crit_tab[4] = { 0, 2, 5, 0 };              /* .data 0x567ebc */
static int32_t s_no_crit, s_hurt, s_hits, s_boss_on, s_full[4], s_cue = -1;
static float s_dmg_mul, s_crit_rgb[3], s_gauge[4], s_at[3];
static uint8_t s_kind_rec[0x108 * 70];
static uint8_t *s_kinds = s_kind_rec;
static uint8_t s_blood, s_pad_on, s_fx_on;
static uint32_t s_crit_once, s_at_once;
static const int32_t s_boost_fx[4] = { 16, 26, 37, 0 };          /* .rdata 0x531174 */
static gpad_fx s_pad_fx[8];
gdamage_refs g_gdamage = { s_players, s_crit_tab, &s_no_crit, &s_hurt, &s_dmg_mul, &s_hits, &s_boss_on, &s_kinds, &s_blood,
                           &s_crit_once, s_crit_rgb, "CRITICAL", s_gauge, s_full, s_boost_fx, &s_at_once, s_at, &s_cue,
                           &s_pad_on, &s_fx_on, s_pad_fx };

/* PORT-DEBT(ci-pow, simplified, 0x4fa9e0): MSVC's __CIpow (under rhost its SSE2 branch) is not ported — the C library's pow
 * at 53-bit precision, its double then rounded to a float as retail's is (genemy_c.c's) */
static double ci_pow(double x, double y)
{
    uint16_t cw, cw53;
    __asm__ volatile("fnstcw %0" : "=m"(cw));
    cw53 = (uint16_t)((cw & ~0x300u) | 0x200u);
    __asm__ volatile("fldcw %0" : : "m"(cw53));
    volatile double r = pow(x, y);
    __asm__ volatile("fldcw %0" : : "m"(cw));
    return r;
}
/* PORT-DEBT(gdamage-calls, stub, 0x429a20): the effects (0x429a20), bursts (0x4a9f90, 0x4a7dd0), blood (0x4aaa60), statuses
 * (0x44f620), the revival (0x44ef90), GoPopup (0x490520, 0x4901f0) and a particle's hit start (0x42a260) are not ported —
 * the port's own build spawns none of them (a popup's pool slot is taken, never built: as pstats.c's) */
static void *no_fx(int32_t id, const float *at, const float *rot, const float *scale, int32_t a5, int32_t a6, const void *a7,
                   float a8, float a9, int32_t a10, int32_t a11, int32_t a12) { return 0; }
static void *no_burst(uint32_t a1, int32_t a2, int32_t a3, int32_t a4, float a5, const float *at, float a7, float a8, float a9,
                      float a10, float a11, float a12) { return 0; }
static void no_status(int32_t bit) {}
static uint8_t no_revive(void) { return 0; }
static uint8_t no_blood(uint32_t kind, uint32_t rgb, int32_t a3, int32_t a4, float a5, float a6, const float *at, float a8,
                        int32_t a9, int32_t a10) { return 0; }
static void *no_new(void *o) { return 0; }
static void no_set(void *o, int32_t a, const char *s, uint32_t rgb, float scale) {}
static void *no_sweat(uint32_t a1, int32_t a2, uint32_t rgb, int32_t a4, int32_t a5, int32_t a6, const float *at, float a8,
                      float a9, float a10, float a11, int32_t a12) { return 0; }
static int32_t no_phit(void *self, void *o, int32_t a, const void *b, const void *c) { return 0; }
gdamage_calls g_gdamage_calls = {
    ci_pow, ci_pow, ci_pow, ci_pow, ci_pow,
    dmg_player, dmg_ally, dmg_text, no_status, no_revive, boost_add, sweat, no_blood, dmg_number, particle_hit,
    dmg_roll, no_fx, no_burst, no_fx, no_fx, no_fx, no_fx, dmg_text, exp_award, ps_update, boost_add, sweat, no_burst,
    dmg_number, particle_hit,
    no_fx,
    no_new, no_set, no_new, no_set, no_sweat, no_phit,
};

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

#define C066 0x1.51eb86p-1                /* .rdata 0x531650 (double)0.66f */
#define C098 0x1.f5c29p-1                 /* .rdata 0x531648 (double)0.98f */
#define C2292 0x1.6eb852p+4               /* .rdata 0x531640 (double)22.92f */
#define K256 0x1.45f306p+5                /* .rdata 0x52f8c0 (double)(float)(256 / 2π) */

static inline const pequip_fx *ps_fx(void) { return (const pequip_fx *)&g_ps->equip; }   /* the equip block's first 0x40
                                                                                          * bytes (0x5799d0) */

/* the rolls' shared tail: the damage floored, its fraction (as a percentage, floored) against rand × 100 / 32767 (signed;
 * the fraction 0 — ordered — draws nothing, NaN draws) adding 1 */
static float round_up_by_chance(float v)
{
    float fl = xf32(floor((double)v));                                /* fstp qword; _floor; fstp dword */
    const float frac = xf32((long double)v - fl);
    if (!(frac == 0.0f)) {                                            /* fldz; fcomp: test ah, 44h; jnp (NaN: the roll) */
        const uint32_t r = random_u15();
        const float f100 = xf32((long double)frac * 100.0L);         /* .rdata 0x52ff48 */
        const int32_t q = (int32_t)(r * 100u) / 0x7fff;               /* imul 0x80010003: signed ÷ 32767 */
        const float ff = xf32(floor((double)f100));
        if (crt_ftol(ff) > q) fl = xf32((long double)fl + 1.0L);      /* jle; .rdata 0x52c080 */
    }
    return fl;
}

/* FUN_0046ce00: the damage against a target — the attacker's STR (a critical + 10; status bit 5: − 5, at least 0); pow(STR,
 * 0.66) × (STR − DEF × 0.98 + 10 + atk_add) / 22.92, at least 0 (NaN kept); × (1 − the target's resistance by element; 255:
 * none); at least dmg_min (NaN kept); floored, its fraction a chance of + 1; below 1 on Hard / Nightmare against a DEF
 * under 999: 1; a critical doubles it; truncated */
int32_t dmg_roll(ghit_src *a, ghit_tgt *t, float atk_add, float dmg_min, int32_t element, int32_t crit)
{
    float s = a->str;
    if (crit) s = xf32((long double)s + 10.0L);                       /* .rdata 0x52eb30 */
    if (*g_ps_status & 0x20) {
        s = xf32((long double)s - 5.0L);                              /* .rdata 0x52ebe8 */
        if (0.0f > s) s = 0.0f;                                       /* fcom: test ah, 41h; jnz (NaN: kept) */
    }
    const float pw = xf32(g_gdamage_calls.pow_roll((double)s, C066));
    float v = xf32((long double)pw * ((((long double)s - (long double)t->def * C098) + 10.0L) + atk_add) / C2292);
    if (0.0f > v) v = 0.0f;                                           /* NaN: kept */
    float res = 1.0f;
    if (element != 0xff) res = xf32(1.0L - ((const float *)((const uint8_t *)t + 0xec))[element]);   /* fsubrp */
    v = xf32((long double)res * v);
    if (dmg_min > v) v = dmg_min;                                     /* fcom st1: test ah, 41h; jnz (NaN: kept) */
    float fl = round_up_by_chance(v);
    /* fcomp qword 999 (.rdata 0x52fbf0): test ah, 5; jp (above, equal or NaN: none) */
    if (t->def < 999.0f && g_ps->difficulty > 0 && 1.0f > fl) fl = 1.0f;
    if (crit) fl = xf32((long double)fl + fl);
    return crt_ftol(fl);
}

/* FUN_0046cfd0: the damage against the player — the attacker's STR against pstate's DEF (status bit 5: − 5); a critical:
 * both + 5, the DEF at least 0; v = pow(STR, 0.66) × (STR − DEF × 0.98 + 10 + atk_add) / 22.92, pulled halfway up to STR ×
 * 0.03 when below it, then halfway up to half that; the player's tint byte (+0x105) not 0xFF, or v below 0.5: 0.5; floored
 * with the fraction's chance; Hard / Nightmare: × 0x57a144 + 1; a critical doubles it; truncated (dmg_min unread) */
int32_t dmg_player(ghit_src *a, float atk_add, float dmg_min, int32_t crit)
{
    float s = a->str;
    float d = (*g_ps_status & 0x20) ? xf32((long double)g_ps->stats.def - 5.0L) : g_ps->stats.def;   /* .rdata 0x52ebe8 */
    if (crit) {
        s = xf32((long double)s + 5.0L);
        d = xf32(5.0L + d);
        if (0.0f > d) d = 0.0f;                                       /* NaN: kept */
    }
    const float pw = xf32(g_gdamage_calls.pow_pl((double)s, C066));
    float v = xf32((long double)pw * ((((long double)s - (long double)d * C098) + 10.0L) + atk_add) / C2292);
    const float s3 = xf32((long double)s * 0x1.eb851ep-6);           /* .rdata 0x531658 (double)0.03f */
    if (s3 > v) v = xf32(((long double)v - s3) * 0.5L + s3);         /* fcom st1: jnz (NaN: kept); .rdata 0x52dab8 */
    const float h = xf32((long double)s3 * 0.5L);
    if (h > v) v = xf32((long double)h + ((long double)v - h) * 0.5L);   /* NaN: kept */
    const gplayer *p0 = g_gdamage.players[0];
    /* the tint byte, then fldz; fcomp (0 > v: je) and fcom 0.5f (.rdata 0x52c64c; 0.5 > v): NaN kept */
    if ((p0 && ((const uint8_t *)&p0->stats)[0x31] != 0xff) || 0.0f > v || 0.5f > v) v = 0.5f;
    float fl = round_up_by_chance(v);
    if (g_ps->difficulty > 0) fl = xf32((long double)*g_gdamage.dmg_mul * fl + 1.0L);
    if (crit) fl = xf32((long double)fl + fl);
    return crt_ftol(fl);
}

/* FUN_0046d1e0: the damage against a player-side ally — the attacker's STR against the ally's DEF (a critical: both + 5,
 * the DEF at least 0); v as 0x46ce00's, at least 0, at least dmg_min; floored with the fraction's chance; Hard / Nightmare:
 * × 0x57a144 + 1; a critical doubles it; truncated */
int32_t dmg_ally(ghit_src *a, ghit_tgt *t, float atk_add, float dmg_min, int32_t crit)
{
    float s = a->str;
    float d = t->def;
    if (crit) {
        s = xf32((long double)s + 5.0L);
        d = xf32(5.0L + d);
        if (0.0f > d) d = 0.0f;                                       /* NaN: kept */
    }
    const float pw = xf32(g_gdamage_calls.pow_ally((double)s, C066));
    float v = xf32((long double)pw * ((((long double)s - (long double)d * C098) + 10.0L) + atk_add) / C2292);
    if (0.0f > v) v = 0.0f;
    if (dmg_min > v) v = dmg_min;
    float fl = round_up_by_chance(v);
    if (g_ps->difficulty > 0) fl = xf32((long double)*g_gdamage.dmg_mul * fl + 1.0L);
    if (crit) fl = xf32((long double)fl + fl);
    return crt_ftol(fl);
}

/* FUN_0046c8d0 (usercall: EAX tlv, the stack exp and plv; st0): the Exp by d = tlv − plv (wrapping): below 0 exp ÷ pow(exp_dn,
 * −d) (exp as a double), above 0 pow(exp_up, min(d, 3)) × exp, else exp */
static float exp_by_level(int32_t tlv, float exp, int32_t plv)
{
    const pcurve *cv = g_ps_update.curve;
    const int32_t d = (int32_t)((uint32_t)tlv - (uint32_t)plv);
    if (d < 0) {                                                      /* jns */
        const int32_t n = (int32_t)(0u - (uint32_t)d);
        const float p = xf32(g_gdamage_calls.pow_dn((double)cv->exp_dn, (double)n));
        return xf32((long double)(double)exp / p);                    /* fdivr qword */
    }
    if (d > 0) {
        const int32_t n = d > 3 ? 3 : d;
        const float p = xf32(g_gdamage_calls.pow_up((double)cv->exp_up, (double)n));
        return xf32((long double)p * exp);
    }
    return exp;
}

/* FUN_0046c980: a kill's Exp — by the level difference (0x46c8d0) × the equipment's Exp multiplier (0x5799e4), floored, at
 * least 1 (fcom: test ah, 5; jp — NaN kept) */
float exp_award(float exp, int32_t plv, int32_t tlv)
{
    const float r = xf32((long double)exp_by_level(tlv, exp, plv) * ps_fx()->mul[1]);
    const float f = xf32(floor((double)r));
    if (f < 1.0f) return 1.0f;
    return f;
}

/* FUN_0046c7a0: pstate's HP += d (d below 0: the hurt flag), at most the max (NaN kept), else at least 0; unchanged (fucompp,
 * ordered): AL 0; else the player's copy (stats.hp) gets the MAX HP (retail stores the max it loaded, not the new HP) and
 * AL 1 */
uint8_t hp_add(float d)
{
    pstate *ps = g_ps;
    if (d < 0.0f) *g_gdamage.hurt = 1;                                /* fcom 0: test ah, 5; jp */
    const float old = ps->stats.hp;
    ps->stats.hp = xf32((long double)d + old);
    const float hp = ps->stats.hp, mx = ps->stats.max_hp;
    if (mx < hp) ps->stats.hp = mx;                                   /* test ah, 5; jp (NaN: kept) */
    else if (hp < 0.0f) ps->stats.hp = 0.0f;
    if (ps->stats.hp == old) return 0;                                /* test ah, 44h; jnp (NaN: changed) */
    gplayer *p = g_gdamage.players[0];
    if (p) p->stats.hp = mx;
    return 1;
}

/* FUN_0046c760: the HUD's main object owned by the player with pstate's HP and max (flags 6); no player: off */
void hp_hud(void)
{
    const gplayer *p = g_gdamage.players[0];
    if (p) hud_set(&g_hud.objs[0], p->id, 6, g_ps->stats.hp, g_ps->stats.max_hp);   /* retail 0x567700 */
    else g_hud.objs[0].on = 0;
}

/* FUN_0046cbc0 (usercall: EAX the attacker, EDI the bits): the bits into the hitter's touch (+0x490) — an actor's own, a
 * sword trail's owner's, a particle's owner's (+0x160) +0x168 */
static void hit_flag(void *a, uint32_t bits)
{
    uint8_t *o = a;
    switch (o[0x10]) {
    case 1: ((gplayer *)o)->touch |= bits; break;
    case 11: {
        gplayer *w = *(gplayer *const *)(o + 0x160);
        if (w) w->touch |= bits;
        break;
    }
    case 14: {
        const uint8_t *w = *(uint8_t *const *)(o + 0x160);
        if (w && *(gplayer *const *)(w + 0x168)) (*(gplayer *const *)(w + 0x168))->touch |= bits;
        break;
    }
    }
}

/* FUN_00449ac0: the hit-stop — its attack's tests left (non-zero) and its motion's wait up by d; the first live sword trail
 * (GP_LOCUS, its count and list read once) it owns (+0x160): its +0x1C0 up by d */
void hit_stop(gplayer *a, int32_t d)
{
    if (a->hit_left) a->hit_left = (int32_t)((uint32_t)a->hit_left + (uint32_t)d);
    a->spr.wait = (int32_t)((uint32_t)a->spr.wait + (uint32_t)d);
    const gpool *P = &g_gobj.pool[GP_LOCUS];
    const uint32_t n = P->n;
    void *const *live = P->live;
    for (uint32_t k = 0; k < n; k++) {
        uint8_t *s = live[k];
        if (*(gplayer *const *)(s + 0x160) == a) {
            *(int32_t *)(s + 0x1c0) = (int32_t)(*(uint32_t *)(s + 0x1c0) + (uint32_t)d);
            break;
        }
    }
}

/* FUN_004ae7a0 (thiscall; st0): GoXx sub 11's aim — its fixed angle (+0x184) when +0x17D, else atan2 toward its current
 * point (+0x168 [+0x164], 28-byte records: x +4, z +0xC), each difference a float */
static float xx_aim(const gxx *o)
{
    if (o->u.raw[0x1d]) return *(const float *)&o->u.raw[0x24];
    const uint8_t *rec = *(const uint8_t *const *)&o->u.raw[8] + 28 * *(const int32_t *)&o->u.raw[4];
    const float dz = xf32((long double)*(const float *)(rec + 0xc) - o->pos[2]);
    const float dx = xf32((long double)*(const float *)(rec + 4) - o->pos[0]);
    return xf32(crt_atan2(dz, dx));
}

/* FUN_004edb50 / FUN_004edb70 (thiscall on a cue's record): its effect's Start(1, 0) / Stop(), when it has one */
static void pad_fx_start(gpad_fx *f) { if (f->fx) IDirectInputEffect_Start(f->fx, 1, 0); }
static void pad_fx_stop(gpad_fx *f) { if (f->fx) IDirectInputEffect_Stop(f->fx); }

/* FUN_004d3dc0: the pad's rumble cue k — one playing stops (the pad off: just k kept), the pad and rumble on start k (twice
 * when one was playing: retail falls through into the second start); k kept */
void pad_cue(int32_t k)
{
    const int32_t cur = *g_gdamage.cue;
    if (cur != -1) {
        pad_fx_stop(&g_gdamage.pad_fx[cur]);
        if (!*g_gdamage.pad_on) {
            *g_gdamage.cue = k;
            return;
        }
        if (*g_gdamage.fx_on) pad_fx_start(&g_gdamage.pad_fx[k]);
    }
    if (*g_gdamage.pad_on && *g_gdamage.fx_on) pad_fx_start(&g_gdamage.pad_fx[k]);
    *g_gdamage.cue = k;
}

/* FUN_0046cc50: a popup text s in rgb over t (its position, 0.75 up: .rdata 0x52f928), scale 0.75 (.rdata 0x52dd54) */
void dmg_text(ghit_tgt *t, const char *s, int32_t rgb)
{
    void *o = pool_alloc(&g_gobj.pool[GP_POPUP], 0x2a0);              /* 0x42eb20 */
    /* (retail's EH frame frees the slot (0x42ec90) if the constructor throws: as the map load's, PORT-DEBT ctor-unwind) */
    if (o) o = g_gdamage_calls.text_new(o);
    if (!o) return;
    const float x = t->pos[0];
    const float y = xf32((long double)t->pos[1] + 0.75L);
    const float z = t->pos[2];
    float *at = (float *)((uint8_t *)o + 0x50);
    at[0] = x;
    at[1] = y;
    at[2] = z;
    g_gdamage_calls.text_set(o, 0, s, (uint32_t)rgb, 0.75f);
}

/* FUN_0046cd10: the damage number v (below 1: 0; _itoa base 10) in rgb at `at` 0.5 up (.rdata 0x52dab8), scale 1 */
void dmg_number(int32_t v, const float *at, int32_t rgb)
{
    void *o = pool_alloc(&g_gobj.pool[GP_POPUP], 0x2a0);              /* 0x42eb20 */
    /* (PORT-DEBT ctor-unwind, as 0x46cc50's) */
    if (o) o = g_gdamage_calls.num_new(o);
    if (!o) return;
    char buf[32] = { 0 };                                             /* retail's: uninitialized past the digits */
    uint32_t n = (uint32_t)(v > 0 ? v : 0), k = 0;
    char rev[12];
    do rev[k++] = (char)('0' + n % 10u); while ((n /= 10u));
    for (uint32_t i = 0; i < k; i++) buf[i] = rev[k - 1 - i];
    const float x = at[0];
    const float y = xf32((long double)at[1] + 0.5L);
    const float z = at[2];
    float *p = (float *)((uint8_t *)o + 0x50);
    p[0] = x;
    p[1] = y;
    p[2] = z;
    g_gdamage_calls.num_set(o, 0, buf, (uint32_t)rgb, 1.0f);
}

/* FUN_0048fb20: a particle's own hit (0x42a260 on its +0x160 with it, a, b, c): started — +0x250 0, its hit tests (+0x150)
 * 0, 1; else 0 */
int32_t particle_hit(void *o, int32_t a, const void *b, const void *c)
{
    uint8_t *p = o;
    if (!g_gdamage_calls.phit_start(p + 0x160, p, a, b, c)) return 0;
    p[0x250] = 0;
    *(int32_t *)(p + 0x150) = 0;
    return 1;
}

/* FUN_0046cb00: sweat (0x4a7dd0: 5, 402, rgb …) at t's position less its radius along ang (the cosine table by
 * ftol(ang × 256/2π), sine 64 back), each axis a float */
void sweat(gplayer *t, float ang, uint32_t rgb)
{
    float p[3];
    memcpy(p, t->pos, 12);                                            /* dwords */
    const int32_t i = crt_ftol((long double)ang * K256);
    p[0] = xf32((long double)p[0] - (long double)g_cos256[(uint32_t)i & 0xff] * t->coll.r);
    p[2] = xf32((long double)p[2] - (long double)g_cos256[((uint32_t)i - 64u) & 0xff] * t->coll.r);
    g_gdamage_calls.sweat_burst(5, 402, rgb, 0, 2, 1, p, 0.3f, 0.45f, 0.025f, 0.0f, t->under);   /* .rdata 0x52be3c,
                                                                                                   * 0x52c0bc, 0x52fee8 */
}

/* FUN_0044fea0: the worn sword's boost gauge += v (scaled: × the equipment's 0x5799ec) — none without a sword, with
 * no_boost, while busy (0x5a1d38 + 0x5a1d3c), the fourth sword, the sword not held (count −1) or below level 2; v below 0
 * clears its full flag (NaN: kept); below 0: 0; at or past its max (the level table's [n] + 1 — one past the sword's row,
 * the next row's first: 3000; the HUD shows [n − 1] + 1) held there — the first time (full 0) flagged, its effect on the
 * player (under it: the static 0, −1, −0) and sound 11 */
void boost_add(float v, int32_t scaled)
{
    const pstate *ps = g_ps;
    const int32_t s = ps->sword;
    if (s == -1 || ps->no_boost || (uint32_t)*g_gxx.busy_a + (uint32_t)*g_gxx.busy_b || s == 3) return;
    gplayer *p = g_gdamage.players[0];
    if (((const int32_t *)ps->count)[s] == -1) return;
    if (s == 0) {
        if (g_ps_update.sword_lv[0] < 2) return;
    } else if (s == 1) {
        if (g_ps_update.sword_lv[1] < 2) return;
    } else if (s == 2) {
        if (g_ps_update.sword_lv[2] < 2) return;
    }
    const int16_t n = g_hud_gauge.charge_n[s];
    const int16_t *tab = g_hud_gauge.charge_tab[s];
    float *gauge = &g_gdamage.gauge[s];
    int32_t *full = &g_gdamage.full[s];
    float add = v;
    if ((uint8_t)scaled) add = xf32((long double)ps_fx()->mul[3] * v);
    *gauge = xf32((long double)add + *gauge);
    if (0.0f > v) *full = 0;                                          /* fcom st1: test ah, 41h; jnz (NaN: kept) */
    if (0.0f > *gauge) {                                              /* fcom: test ah, 41h; jz */
        *gauge = 0.0f;
        return;
    }
    const int32_t mx = tab[n] + 1;
    if (!((long double)*gauge >= (long double)mx)) return;            /* fild; fcompp: test ah, 41h; jp (NaN: out) */
    if (*full >= 1) {
        *gauge = xf32((long double)mx);
        return;
    }
    *full = 1;
    const int32_t id = g_gdamage.boost_fx[s];
    if (id) {
        const float one[3] = { 1.0f, 1.0f, 1.0f }, zero[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537380 / 0x537390 */
        geffect *fx = g_gdamage_calls.boost_fx(id, p->pos, zero, one, p->under, 0, &p->stats, 0.0f, 0.0f, 0, 0, -1);
        if (!(*g_gdamage.at_once & 1)) {
            *g_gdamage.at_once |= 1;
            g_gdamage.at[0] = 0.0f;
            g_gdamage.at[1] = -1.0f;                                  /* .rdata 0x52f828 */
            g_gdamage.at[2] = -0.0f;                                  /* .rdata 0x531170 */
        }
        if (fx) {
            const float one2[3] = { 1.0f, 1.0f, 1.0f }, zero2[3] = { 0.0f, 0.0f, 0.0f };
            fx_attach(fx, p->rot, g_gdamage.at, zero2, one2, 2);
        }
    }
    gs_play(11, 0x400);
    *gauge = xf32((long double)mx);
}

/* FUN_0046e930: a player-side actor hurt — knock 0.1 (motion 9: 0); a 32-bit draw; on Hard / Nightmare (no 0x579cf0) a
 * critical by 0x567ebc; the damage (the player 0x46cfd0, an ally 0x46d1e0); the player with armor 15 (0x200) blocks
 * 1 in 5 (the draw's high word): hold 16, no damage, a white flash, sound 86 — else a critical's "CRITICAL". HP down (the
 * player: the hurt flag, pstate's HP); below 1 (NaN: alive): dead (touch 0x10, 0); alive: each status bit of the attacker
 * inflicted (0x44f620; Normal: a 50% draw each). The hit's weight (a critical: 2); touch 4. Damage: touch 2, the hitter's
 * 0x20; unless motion 5: dead — the player revived (0x44ef90: sound 279, touch 0x10 back) or cue 3 and motion 5; alive and
 * no spr.unk_bc — the player fills the gauge (50) and by weight or the share of the max HP: heavy (2, ≥ ½) hold 16, knock
 * + 1.2, cue 3, motion 9; medium (1, ≥ ⅕) hold 8, cue 1, motion 11; light hold 4, cue 0, motion 4; others motion 4. Sweat,
 * blood (BloodyEffectLevel > 1, not under water), the HUD (the player). Knocked along the hit's angle (the attacker, an
 * actor: + 0); hurt_t 120; the number; a particle's own hit. 1 */
int32_t hurt_player(ghit_src *a, gplayer *t, gcoll_hit *h)
{
    const gdamage_calls *C = &g_gdamage_calls;
    float knock = 0.1f;                                               /* .rdata 0x530fa0 */
    if (t->spr.id == 9) knock = 0.0f;
    const uint32_t r = random_u32();
    const int32_t diff = g_ps->difficulty;
    int32_t crit = 0;
    if (diff > 0 && !*g_gdamage.no_crit) {
        const float fl = xf32(floor((double)g_ps->stats.unk_10));    /* 0x579a78 */
        const int64_t q = (int64_t)(long double)fl;                   /* fistp qword under a truncating control word */
        crit = (uint32_t)g_gdamage.crit_tab[diff] >= (r & 0xffffu) % ((uint32_t)q + 100u);   /* div; cmp; sbb */
    }
    int32_t dmg = t->kind == 13 ? C->pl_roll(a, a->atk_add, a->dmg_min, crit)
                                : C->ally_roll(a, (ghit_tgt *)t, a->atk_add, a->dmg_min, crit);
    if (t->kind == 13 && (ps_fx()->flags & 0x200) && (r >> 16) % 5u == 0) {
        t->no_hit = 16;
        dmg = 0;
        const float rgb[3] = { 255.0f, 255.0f, 255.0f }, zero[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x531168, 0x537390 */
        act_blend(t, rgb, zero, 0.05f, 1);                            /* .rdata 0x5307f4 */
        gs_play_at(86, t->pos);
    } else if (dmg > 0 && crit)
        C->pl_text((ghit_tgt *)t, g_gdamage.critical, 0xffaa00);
    t->stats.hp = xf32((long double)t->stats.hp - dmg);               /* fisub */
    if (t->kind == 13 && dmg > 0) *g_gdamage.hurt = 1;
    uint8_t dead = 0;
    if (1.0f > t->stats.hp) {                                         /* fld1; fcomp: test ah, 41h; jnz (NaN: alive) */
        t->touch |= 0x10;
        t->stats.hp = 0.0f;
        dead = 1;
    } else {
        uint32_t bits = a->unk_143;
        for (uint32_t b = 1; bits; b += b) {
            if (!(bits & b)) continue;
            if (g_ps->difficulty > 0 || (int32_t)random_u15() % 100 < 50) C->status_add((int32_t)b);   /* the draw inlined */
            bits ^= b;
        }
    }
    if (t->kind == 13) g_ps->stats.hp = t->stats.hp;
    int32_t weight = a->unk_140;
    if (crit) weight = 2;
    t->touch |= 4;
    if (dmg > 0) {
        t->touch |= 2;
        hit_flag(a, 0x20);
        if (t->spr.id != 5) {
            if (dead) {
                if (t->kind == 13 && C->revive()) {
                    gs_play_at(279, t->pos);
                    t->touch ^= 0x10;
                } else {
                    pad_cue(3);
                    chan_motion(&t->spr, 5, 0);
                }
            } else if (!t->spr.unk_bc) {
                int32_t mot = 4;
                if (t->kind == 13) {
                    C->pl_boost(50.0f, 1);                            /* .rdata 0x531508 */
                    const int32_t mh = crt_ftol(t->stats.max_hp);
                    if (weight == 2 || dmg >= mh / 2) {
                        mot = 9;
                        t->no_hit = 16;
                        knock = xf32((long double)knock + 0x1.333334p+0);   /* .rdata 0x531690 (double)1.2f */
                        pad_cue(3);
                    } else if (weight == 1 || dmg >= mh / 5) {
                        mot = 11;
                        t->no_hit = 8;
                        pad_cue(1);
                    } else if (weight != 0 && dmg < 1) {
                        if (weight == 3) t->no_hit = 0;
                    } else {
                        t->no_hit = 4;
                        pad_cue(0);
                    }
                }
                chan_motion(&t->spr, mot, 0);
            }
        }
        C->pl_sweat(t, h->ang, 0xff550a00u);
        if (*g_gdamage.blood > 1 && !t->under)
            C->pl_blood(3, 0xff550a00u, 2, 24, 1.3f, 1.8f, t->pos, 0.65f, 0, 0);   /* .rdata 0x52f81c 0x52f820 0x52f824 */
        if (t->kind == 13) hp_hud();
    }
    const float kx = xf32(x87_fcos(h->ang) * knock);                  /* 0x46c3d0 */
    const float kz = xf32(x87_fsin(h->ang) * knock);                  /* FUN_0046c3c0: fld; fsin */
    t->move_v[0] = xf32((long double)t->move_v[0] + kx);
    t->move_v[2] = xf32((long double)t->move_v[2] + kz);
    if (a->cls == 1) {
        gplayer *w = (gplayer *)a;
        w->move_v[0] = xf32((long double)w->move_v[0] + 0.0L);
        w->move_v[2] = xf32(0.0L + w->move_v[2]);
    }
    t->hurt_t = 120;
    C->pl_number(dmg, t->pos, (int32_t)0xffff0000u);
    if (t->kind == 13 && dmg > 0) *g_gdamage.hurt = 1;
    if (a->unk_154 & 4) a->left = 0;
    if (a->cls == 14) C->pl_phit(a, 0, t, NULL);
    return 1;
}

/* FUN_0046db80: an actor hurt — none in a no-hit motion (0). Critical when rand % 100 ≤ floor(crit rate) + 1 (signed);
 * the damage 0x46ce00. Whose hit: an actor's own, a sword trail's owner's, else the player's (none: 0). The player's own
 * (or his trail's): the hit-stop (0x449ac0), the hit's angle from a point far behind him along his heading (65535 × the
 * distance) to the target, his heading (motion class 2: the hit's angle) toward it, knock = his speed × 1.7 (× knock_k
 * with unk_58e), he steps back by 0.225 of it (motion classes 2..4: not); a GoXx of sub 11's: its aim (0x4ae7a0); the
 * player's hits counted. The target guarding (unk_470 or motion 6; kind 63 not against motion class 2; weight ≤ 1) and
 * facing the hit within 150° (kinds 63, 72, 73: 360°): no damage, a white flash, effect 48, a burst, kind 72 effect 122;
 * weight 0 pushes the hitter back 2× the knock. The target knocked by the knock × the attacker's factor; the hitter's own
 * hit lifts (motion class 4; not 0x40 / 0x100 flagged, not unk_46f / unk_470: effect 1, + 0.175) and keeps lifting it
 * (effect 49, 0.15 − n/100, + 0.1 in class 3). Kinds 50 (no 0x800 accessory), 25 (but four motions), 32 (cue below 14),
 * 72..78 but 75 (without 0x579bf4): immune. HP down; a critical: cue 1, effect by sword, sound 80, "CRITICAL". Below 1 (NaN:
 * alive): dead — the 0x579a08 accessory heals the living hitter (not motion 5), the Exp (0x46c980; flags16c bit 26: × 0.1
 * with exp_cut, at least 1), the stats update, the gold × 0x5799e0 floored. Touch 4; damage: touch 2, the hitter's 0x20,
 * its gauge (its motion class not 0 / 5), motion 5 dead / 4 (no spr.unk_bc), sweat in the kind's colour, sub 11's sound
 * 76, a guarded actor hitter's touch 0x40; none: kind 32's motion 4, burst and flash, sound 65. The number; a particle's
 * own hit. 1 */
int32_t hurt_actor(ghit_src *a, gplayer *t, gcoll_hit *h)
{
    const gdamage_calls *C = &g_gdamage_calls;
    float knock = 0.1f;                                               /* .rdata 0x530fa0 */
    if (t->spr.nohit) return 0;
    const int32_t fl = crt_ftol(xf32(floor((double)g_ps->stats.unk_10)));   /* fstp qword; _floor; fstp dword; ftol */
    const int32_t roll = (int32_t)random_u15() % 100;
    const int32_t crit = roll <= (int32_t)((uint32_t)fl + 1u);
    int32_t dmg = C->act_roll(a, (ghit_tgt *)t, a->atk_add, a->dmg_min, a->element, crit);
    uint8_t own = 0;
    gplayer *who;
    if (a->cls == 1) {
        who = (gplayer *)a;
        own = 1;
    } else if (a->cls == 11) {
        who = a->owner;
        own = 1;
    } else
        who = g_gdamage.players[0];
    if (!who) return 0;
    if (who->kind == 13) {
        if (a->cls == 1 || a->cls == 11) {
            own = 1;
            hit_stop(who, 1);
            const int32_t i = crt_ftol((long double)who->heading * K256);
            const float sn = g_cos256[((uint32_t)i - 64u) & 0xff];
            const float cs = g_cos256[(uint32_t)i & 0xff];
            float v[3];
            v[0] = xf32((long double)t->pos[0] - who->pos[0]);
            v[1] = xf32((long double)t->pos[1] - who->pos[1]);
            v[2] = xf32((long double)t->pos[2] - who->pos[2]);
            const float L = xf32((long double)vec3_length(v) * 0x1.fffep+15);   /* .rdata 0x531688 */
            const float cL = xf32((long double)cs * L);
            const float sL = xf32((long double)L * sn);
            const float px = xf32((long double)who->pos[0] - cL);
            const float pz = xf32((long double)who->pos[2] - sL);
            const float dz = xf32((long double)t->pos[2] - pz);
            const float dx = xf32((long double)t->pos[0] - px);
            h->ang = xf32(crt_atan2(dz, dx));
            const float ex = xf32((long double)t->pos[0] - who->pos[0]);
            const float ez = xf32((long double)t->pos[2] - who->pos[2]);
            const float ang = xf32(crt_atan2(ez, ex));
            if (who->mot_class == 2) h->ang = ang;
            else who->heading = ang;
            knock = xf32((long double)who->speed * 0x1.b33334p+0);   /* .rdata 0x52f8f0 (double)1.7f */
            if (who->unk_58e) knock = xf32((long double)who->knock_k * knock);
            float k2 = xf32((long double)knock * 0x1.cccccc0000000p-3);   /* .rdata 0x531680 (double)0.225f */
            const int32_t m = who->mot_class;
            if (m == 3 || m == 2 || m == 4) k2 = 0.0f;
            const float bx = xf32(x87_fcos(h->ang) * k2);
            const float bz = xf32(x87_fsin(h->ang) * k2);
            who->move_v[0] = xf32((long double)who->move_v[0] - bx);
            who->move_v[2] = xf32((long double)who->move_v[2] - bz);
        } else if (a->cls == 19 && a->sub == 11)
            h->ang = xx_aim((const gxx *)a);
        (*g_gdamage.hits)++;
    }
    const float kx = xf32(x87_fcos(h->ang) * knock);
    const float kz = xf32(x87_fsin(h->ang) * knock);
    uint8_t guarded = 0;
    float pbx = 0.0f, pbz = 0.0f;
    float pos[3];
    if ((t->unk_470 || t->spr.id == 6) && !(t->kind == 63 && who->mot_class == 2) && a->unk_140 <= 1) {
        const float yaw = t->yaw;
        const float a1 = xf32((long double)h->ang + 0x1.921fb6p+1);  /* .rdata 0x5311f8 (double)(float)π */
        const float d = xf32(ang_delta(a1, yaw));
        const float ad = xf32(__builtin_fabsl(d));
        float arc = 150.0f;                                           /* .rdata 0x52f8e8 */
        if (t->kind == 63 || (uint32_t)t->kind - 72u <= 1u) arc = 360.0f;   /* .rdata 0x5308c0 */
        /* fmul 0.5, (double)(float)(π/180) (.rdata 0x52c010); fcompp: test ah, 41h; jnz (below, equal or NaN: no guard) */
        if ((long double)arc * 0.5L * 0x1.1df46ap-6 > ad) {
            dmg = 0;
            guarded = 1;
            if (!a->unk_140) {
                pbx = xf32((long double)kx * -2.0L);                  /* .rdata 0x531488 */
                pbz = xf32(-2.0L * kz);
            }
            const float rgb[3] = { 255.0f, 255.0f, 255.0f }, zero[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x531168, 0x537390 */
            act_blend(t, rgb, zero, 0.05f, 1);                        /* .rdata 0x5307f4 */
            memcpy(pos, t->pos, 12);
            const float one[3] = { 1.0f, 1.0f, 1.0f }, zero2[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537380 */
            C->guard_fx(48, pos, zero2, one, t->under, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
            C->guard_burst(3, 1, 20, 25, 0.11f, t->pos, 0.05f, 0.125f, 0.05f, 0.075f, 0.0f, 6.2831855f);   /* .rdata
                                                       * 0x5312ac 0x5307f4 0x52d670 0x531540 0x5310e8 */
            if (t->kind == 72) {
                const float y = xf32((long double)t->yaw + 0.0L);     /* .rdata 0x52d028 */
                const float rot[3] = { 0.0f, xf32(-0x1.921fb6p+0L - y), 0.0f };   /* fsubr .rdata 0x52ff08 */
                const float one2[3] = { 1.0f, 1.0f, 1.0f };
                C->guard_fx72(122, pos, rot, one2, 0, 1, &t->stats, 0.0f, 1.0f, 0, 0, -1);
            }
        }
    }
    memcpy(pos, t->pos, 12);
    t->move_v[0] = xf32((long double)kx * a->unk_13c + t->move_v[0]);
    t->move_v[2] = xf32((long double)kz * a->unk_13c + t->move_v[2]);
    int lift = 0;
    if (own && !t->unk_46f && !t->unk_470 && !t->unk_590) {
        if (!(t->flags16c & 0x40) && !(t->flags16c & 0x100) && who->mot_class == 4) {
            const int32_t under = t->under;
            t->unk_590 = 1;
            const float one[3] = { 1.0f, 1.0f, 1.0f }, zero[3] = { 0.0f, 0.0f, 0.0f };
            C->lift_fx(1, pos, zero, one, under, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
            t->vy = xf32((long double)t->vy + 0x1.666666p-3);         /* .rdata 0x52ff30 (double)0.175f */
            t->pos[1] = xf32(0x1.666666p-3L + t->pos[1]);
            t->on_ground = 0;
        }
    } else if (t->unk_590)
        lift = 1;
    if (lift) {
        const float one[3] = { 1.0f, 1.0f, 1.0f }, zero[3] = { 0.0f, 0.0f, 0.0f };
        C->float_fx(49, pos, zero, one, t->under, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
        const float u = xf32((long double)(uint32_t)t->unk_590 * 0x1.47ae14p-7);   /* fild (unsigned); .rdata 0x531588 */
        float y = xf32(0x1.333334p-3L - u);                           /* fsubr .rdata 0x52fe98 (double)0.15f */
        if (who->mot_class == 3) y = xf32((long double)y + 0x1.99999ap-4);   /* .rdata 0x52fde0 (double)0.1f */
        t->vy = y;
        t->pos[1] = xf32((long double)y + t->pos[1]);
        t->unk_590++;
        t->move_v[0] = xf32((long double)t->move_v[0] + 0.0L);
        t->move_v[2] = xf32(0.0L + t->move_v[2]);
    }
    if (own) {
        who->move_v[0] = xf32((long double)pbx + who->move_v[0]);
        who->move_v[2] = xf32((long double)who->move_v[2] + pbz);
    }
    const uint32_t kind = (uint32_t)t->kind;
    int hit = 1;
    if (kind == 50) {
        if (!(ps_fx()->flags & 0x800)) {
            dmg = 0;
            hit = 0;
        }
    } else if (kind == 25) {
        const int32_t m = who->spr.id;
        if (m != 263 && m != 270 && m != 277 && m != 284) {
            dmg = 0;
            hit = 0;
        }
    } else if (kind == 32) {
        if ((uint32_t)t->spr.cue < 14) {
            if (dmg > 0) dmg = 0;
            hit = 0;
        }
    } else if (kind >= 72 && kind <= 78 && kind != 75 && !*g_gdamage.boss_on)
        dmg = 0;
    if (hit) {
        t->stats.hp = xf32((long double)t->stats.hp - dmg);           /* fisub */
        if (dmg > 0 && crit) {
            pad_cue(1);
            const int32_t sw = g_ps->sword;
            const int32_t id = sw == 0 ? 248 : sw == 1 ? 247 : sw == 2 ? 249 : 250;
            if (!(*g_gdamage.crit_once & 1)) {
                *g_gdamage.crit_once |= 1;
                g_gdamage.crit_rgb[0] = 0.5f;                         /* .rdata 0x52c64c */
                g_gdamage.crit_rgb[1] = 0.5f;
                g_gdamage.crit_rgb[2] = 0.5f;
            }
            const float zero[3] = { 0.0f, 0.0f, 0.0f };
            C->crit_fx(id, t->pos, zero, g_gdamage.crit_rgb, 0, 1, &t->stats, 0.0f, 1.0f, 0, 0, -1);
            gs_play_at(80, who->pos);
            C->act_text((ghit_tgt *)t, g_gdamage.critical, 0xffaa);
        }
    }
    uint8_t dead = 0;
    if (1.0f > t->stats.hp) {                                         /* fld1; fcom: test ah, 41h; jnz (NaN: alive) */
        t->touch |= 0x10;
        t->stats.hp = 0.0f;
        dead = 1;
        const float k = ps_fx()->unk14;                               /* 0x579a08 */
        /* fucom 0: test ah, 44h; jnp (NaN: heals); fcomp the hitter's HP: test ah, 41h; jp (below 1 or NaN: none) */
        if (k != 0.0f && who->stats.hp >= 1.0f && who->spr.id != 5) {
            hp_add(k);
            hp_hud();
            g_ps->dirty |= 4;
        }
        const float gold = xf32((long double)t->stats.gold + 0.0L);   /* fild; fadd .rdata 0x52d028 */
        float xp = C->act_exp(t->stats.exp, g_ps->stats.level, t->stats.level);
        if (t->flags16c & 0x4000000u) {
            if (g_ps->exp_cut) xp = xf32((long double)xp * 0x1.99999ap-4);   /* .rdata 0x52fde0 */
            if (1.0f > xp) xp = 1.0f;                                 /* NaN: kept */
        }
        g_ps->dirty |= 1;
        g_ps->stats.exp = xf32((long double)g_ps->stats.exp + xp);
        C->act_stats();
        if (gold != 0.0f) {                                           /* fucom: test ah, 44h; jnp (NaN: paid) */
            const float g = xf32((long double)crt_ftol(gold) * ps_fx()->mul[0]);   /* fild; fmul 0x5799e0 */
            gold_add(crt_ftol(xf32(floor((double)g))));
        }
    }
    t->touch |= 4;
    if (dmg > 0) {
        t->touch |= 2;
        hit_flag(a, 0x20);
        if (own) {
            const int32_t m = who->mot_class;
            if (m != 5 && m != 0) C->act_boost(50.0f, 1);             /* .rdata 0x531508 */
        }
        if (t->spr.id != 5) {
            if (dead) chan_motion(&t->spr, 5, 0);
            else if (!t->spr.unk_bc) chan_motion(&t->spr, 4, 0);
        }
        const uint32_t k = (uint32_t)t->kind;
        uint32_t rgb = 0xff7c0000u;
        if (k >= 14 && k <= 83) {
            rgb = *(const uint32_t *)(*g_gdamage.kinds + k * 0x108u - 0xd90u);   /* the kind's record (from 14) + 0xE0 */
            if (rgb && !(rgb & 0xff000000u)) rgb |= 0xff000000u;
        }
        C->act_sweat(t, h->ang, rgb);
        if (a->cls == 19 && a->sub == 11) gs_play_at(76, t->pos);
        if (guarded && a->cls == 1) ((gplayer *)a)->touch |= 0x40;
    } else {
        if (t->kind == 32) {
            chan_motion(&t->spr, 4, 0);
            C->block_burst(3, 1, 20, 25, 0.11f, t->pos, 0.05f, 0.125f, 0.05f, 0.075f, 0.0f, 6.2831855f);
            const float rgb[3] = { 255.0f, 255.0f, 255.0f }, zero[3] = { 0.0f, 0.0f, 0.0f };
            act_blend(t, rgb, zero, 0.05f, 1);
        }
        gs_play_at(65, t->pos);
    }
    C->act_number(dmg, t->pos, -1);
    if (a->unk_154 & 4) a->left = 0;
    if (a->cls == 14) C->act_phit(a, 0, t, NULL);
    return 1;
}
