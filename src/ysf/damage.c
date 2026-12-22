/* ysf/damage.c — see ysf/damage.h. x87 as gdamage.c: 24-bit, each retail `fstp dword` forced (xf32), compares as retail orders them. */
#include "ysf/damage.h"
#include <math.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "crtm.h"
#include "gai.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gmath.h"
#include "gmotion.h"
#include "gobj.h"
#include "gsound.h"
#include "pstats.h"
#include "rgoxx.h"
#include "rhud.h"
#include "rview.h"
#include "ysf/gdraw.h"
#include "ysf/gstats.h"
#include "ysf/rtext.h"
#include "ysf/sound.h"
#include "ysf/sysboot.h"

ydmg_refs g_ydmg;
ydmg_calls g_ydmg_calls;

#define K066 0x1.51eb86p-1                /* .rdata 0x563568 */
#define K098 0x1.f5c29p-1                 /* 0x563560 */
#define K2292 0x1.6eb852p+4               /* 0x563558 */
#define K003 0x1.eb851ep-6                /* 0x5630e0 */
#define K256 0x1.45f306p+5                /* 0x562e40 */
#define K01 0x1.99999ap-4                 /* 0x5632c8 */
#define KPI 0x1.921fb6p+1                 /* 0x562de0 */
#define KPI2 0x1.921fb6p+0                /* 0x563420, negated */

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline const pequip_fx *ps_fx(void) { return (const pequip_fx *)&g_ps->equip; }
static inline const pstats *st(const void *o) { return &((const gplayer *)o)->stats; }
static inline gplayer *pl0(void) { return g_ydmg.players[0]; }
static inline uint8_t cls(const void *o) { return ((const uint8_t *)o)[0x10]; }   /* the virtual [vt + 0] */
static inline uint16_t subof(const void *o) { return *(const uint16_t *)(const void *)((const uint8_t *)o + 0x12); }

/* __CIpow: st1 the base, st0 the exponent */
static long double ci_pow(long double x, long double y)
{
    long double r;
    __asm__ volatile("call *%1" : "=t"(r) : "r"(g_ygstats.ci_pow), "0"(y), "u"(x) : "st(1)", "eax", "ecx", "edx", "cc", "memory");
    return r;
}

/* YSF_00479ce0 (0x456380 with 0x456210 inlined): p within the camera's cone. Ys VI takes the root of |d| twice, Felghana once */
uint8_t view_sees(const float *p, float r)
{
    _Static_assert(sizeof(void *) != 4 || __builtin_offsetof(rview, dir) == 0x400, "ysf rview.dir");
    const rview *v = g_view;
    float d[3];
    for (int i = 0; i < 3; i++) d[i] = xf32((long double)p[i] - v->eye[i]);
    const float l = xf32(((long double)d[1] * d[1] + (long double)d[0] * d[0]) + (long double)d[2] * d[2]);
    if (!(l > (long double)r * r)) return 1;
    const float s = sqrt_tab(l);
    const float dot = xf32(((long double)v->dir[1] * d[1] + (long double)v->dir[0] * d[0]) + (long double)v->dir[2] * d[2]);
    const float c = xf32(dot / ((long double)g_lens->dist * s));
    const float w = xf32(g_lens->unk_668 - (long double)xf32(crt_ci_acos(c)));
    const float q = xf32((long double)r / s);
    return (long double)xf32(crt_ci_atan(q)) + w >= 0.0;               /* test ah, 1: NaN outside */
}

/* YSF_0047a290: the HUD's two bars of the player, HP and MP (none: off) */
void hp_hud(void)
{
    const gplayer *p = pl0();
    if (!p) {
        g_hud.objs[0].on = 0;
        g_hud.objs[1].on = 0;
        return;
    }
    const int32_t id = *(const int32_t *)(const void *)((const uint8_t *)p + 0x14);
    hud_set(&g_hud.objs[0], id, 6, g_ps->stats.hp, g_ps->stats.max_hp);
    hud_set(&g_hud.objs[1], id, 6, g_ps->stats.mp, g_ps->stats.max_mp);
}

/* YSF_0047a4c0: 0x46c8d0's: levels below by a static's factor of the difficulty (the curve's, 1.75, 2) */
float yexp_by_level(float exp, int32_t plv, int32_t tlv)
{
    const pcurve *cv = g_ps_update.curve;
    const int32_t d = (int32_t)((uint32_t)tlv - (uint32_t)plv);
    if (d < 0) {
        if (!(*g_ydmg.exp_once & 1)) {
            *g_ydmg.exp_once |= 1;
            g_ydmg.exp_dn[0] = cv->exp_dn;
            g_ydmg.exp_dn[1] = 1.75f;
            g_ydmg.exp_dn[2] = 2.0f;
        }
        const float p = xf32(ci_pow(g_ydmg.exp_dn[g_ps->difficulty], (int32_t)(0u - (uint32_t)d)));
        return xf32((long double)exp / p);
    }
    if (d > 0) {
        const float p = xf32(ci_pow(cv->exp_up, d > 3 ? 3 : d));
        return xf32((long double)p * exp);
    }
    return exp;
}

/* YSF_0047a5c0: gold by the equipment's factor, x 1.2 in the rush, x 2 in the easier mode; floored */
int32_t ygold_scaled(int32_t gold)
{
    volatile float k = 1.0f;
    if (g_ps->rush) k = 0x1.333334p+0f;
    if (g_ps->half) k = 2.0f;
    const float t = xf32(x87_rt(gold) * (long double)ps_fx()->mul[0] * k);
    return crt_ftol(xf32(floor((double)t)));
}

/* YSF_0047a630 */
float exp_award(float exp, int32_t plv, int32_t tlv)
{
    const float r = yexp_by_level(exp, plv, tlv);
    volatile float k = 1.0f;
    if (g_ps->rush) k = 0x1.19999ap+0f;
    if (g_ps->half) k = 2.0f;
    const float t = xf32((long double)ps_fx()->mul[1] * r * k);
    const float f = xf32(floor((double)t));
    return f < 1.0f ? 1.0f : f;                                        /* NaN: kept */
}

/* YSF_0047a6d0: a boss's Exp and gold; none in the time attack */
void yboss_award(const pstats *s)
{
    if (g_ps->ta_on) return;
    if (!(0.0f == s->exp)) {
        const float e = exp_award(s->exp, g_ps->stats.level, s->level);
        g_ps->dirty |= 1;
        g_ps->stats.exp = xf32((long double)e + g_ps->stats.exp);
        ps_update();
    }
    if (s->gold) gold_add(ygold_scaled(s->gold));
}

/* the rolls' tail: gdamage.c round_up_by_chance */
static float round_up_by_chance(float v)
{
    float fl = xf32(floor((double)v));
    const float frac = xf32((long double)v - fl);
    if (!(frac == 0.0f)) {
        const float f100 = xf32((long double)frac * 100.0L);
        const int32_t w = crt_ftol(yfloor(f100));
        const int32_t q = (int32_t)(random_u15() * 100u) / 0x7fff;
        if (w > q) fl = xf32((long double)fl + 1.0L);
    }
    return fl;
}

/* YSF_0047a740 (0x46ce00): against an actor or a volume's owner. Elements 4.. count as 0..; stats +0x3A: no minimum. Element 255 (none) still reads
 * the resistance 255 places on for the least 1 (retail's) */
int32_t ydmg_roll(const void *a, const void *t, float atk_add, float dmg_min, uint32_t element)
{
    const uint8_t *tb = t;
    const float def = st(t)->def;
    float s = st(a)->str;
    if (*g_ydmg.status & 0x20) {
        s = xf32((long double)s - 5.0L);
        if (0.0f > s) s = 0.0f;
    }
    const float pw = xf32(ci_pow(s, K066));
    float v = xf32((long double)pw * ((((long double)s - (long double)def * K098) + 10.0L) + atk_add) / K2292);
    if (0.0f > v) v = 0.0f;
    float res = 1.0f;
    if (element != 0xff) {
        if (element >= 4) element -= 4;
        res = xf32(1.0L - ((const float *)(const void *)(tb + 0xf4))[element]);
    }
    v = xf32((long double)res * v);
    if (dmg_min > v && !tb[0x10e]) v = dmg_min;
    float fl = round_up_by_chance(v);
    if (st(t)->def < 999.0f && 1.0f > ((const float *)(const void *)(tb + 0xf4))[element] && 1.0f > fl && !tb[0x10e]) fl = 1.0f;
    return crt_ftol(fl);
}

/* YSF_0047a920 (0x46cfd0): against the player */
int32_t ydmg_player(const void *a, float atk_add)
{
    const float s = st(a)->str;
    const float d = (*g_ydmg.status & 0x20) ? xf32((long double)g_ps->stats.def - 5.0L) : g_ps->stats.def;
    const float pw = xf32(ci_pow(s, K066));
    float v = xf32((long double)pw * ((((long double)s - (long double)d * K098) + 10.0L) + atk_add) / K2292);
    const float s3 = xf32((long double)s * K003);
    if (s3 > v) v = xf32(((long double)v - s3) * 0.5L + s3);
    const float h = xf32((long double)s3 * 0.5L);
    if (h > v) v = xf32(((long double)v - h) * 0.5L + h);
    const gplayer *p0 = pl0();
    if ((p0 && ((const uint8_t *)p0)[0x10d] != 0xff) || 0.0f > v || 0.5f > v) v = 0.5f;
    float fl = round_up_by_chance(v);
    if (g_ps->difficulty > 0) fl = xf32((long double)*g_ydmg.dmg_mul * fl + 1.0L);
    if (g_ps->rush) fl = xf32((long double)fl * 0.5L);
    if (g_ps->unk_144c) fl = xf32((long double)fl * 1.5L);
    return crt_ftol(fl);
}

/* YSF_0047ab20 (0x46d1e0): against a player-side ally */
int32_t ydmg_ally(const void *a, const void *t, float atk_add, float dmg_min)
{
    const float s = st(a)->str, d = st(t)->def;
    const float pw = xf32(ci_pow(s, K066));
    float v = xf32((long double)pw * ((((long double)s - (long double)d * K098) + 10.0L) + atk_add) / K2292);
    if (0.0f > v) v = 0.0f;
    if (dmg_min > v) v = dmg_min;
    float fl = round_up_by_chance(v);
    if (g_ps->difficulty > 0) fl = xf32((long double)*g_ydmg.dmg_mul * fl + 1.0L);
    return crt_ftol(fl);
}

/* YSF_0047ace0 (0x46cb00) */
void sweat(gplayer *t, float ang, uint32_t rgb)
{
    float p[3];
    memcpy(p, t->pos, 12);
    const int32_t i = crt_ftol((long double)ang * K256);
    p[0] = xf32((long double)p[0] - (long double)g_cos256[(uint32_t)i & 0xff] * t->coll.r);
    p[2] = xf32((long double)p[2] - (long double)g_cos256[((uint32_t)i - 64u) & 0xff] * t->coll.r);
    g_ydmg_calls.sweat(5, rgb, 0, p, 0x1.333334p-2f, 0x1.ccccccp-2f, 0x1.99999ap-6f, 0.0f, t->under);
}

/* YSF_0047ae70 (0x46cbc0, the bits always 0x20) */
void yhit_flag(void *a)
{
    uint8_t *o = a;
    gplayer *w = NULL;
    switch (cls(a)) {
    case 1: w = a; break;
    case 11: w = *(gplayer **)(void *)(o + 0x160); break;
    case 14: {
        uint8_t *q = *(uint8_t **)(void *)(o + 0x160);
        if (q) w = *(gplayer **)(void *)(q + 0x168);
        break;
    }
    }
    if (w) w->touch |= 0x20;
}

typedef struct fx_site { void *(*alloc)(void); void *(*make)(void *); void (*place)(void *, const float *, const float *, const float *); void (*start)(void *, const void *, int32_t, int32_t, int32_t); } fx_site;

/* the spawner inlined (0x4107b0 without its lights): only while the pool beside the effects' own has room */
static void fx(int site, int32_t id, uint8_t mode, const float *pos, const float *rot, const float *scale, const void *stats, int32_t layer)
{
    const fx_site *c = (const fx_site *)(const void *)&g_ydmg_calls + site;
    if (!(*g_ygstats.fx_cap > *g_ygstats.fx_n)) return;
    uint8_t *o = c->alloc();
    if (o) o = c->make(o);
    if (!o) return;
    *(float *)(void *)(o + 0x184) = 0.0f;
    *(float *)(void *)(o + 0x188) = 1.0f;
    o[0x19b] = 0;
    *(uint32_t *)(void *)(o + 0x180) = 0;
    o[0x196] = mode;
    c->place(o, pos, rot, scale);
    c->start(o, stats, id, 0, layer);
}
enum { FX_OBJ, FX_GUARD = 6, FX_LIFT, FX_FLOAT, FX_STUN, FX_ACT, FX_LOCUS = 16 };

/* an element's bonus: the bracelet's level: x (0.1 level + 1), floored */
static const int8_t k_lv[3] = { 1, 0, 2 };
static const int16_t k_fx[3] = { 0x18, 0x1f, 0x0d };
static int32_t elem_bonus(int e, long double dmg)
{
    const float v = xf32((x87_rt(g_ydmg.elem[k_lv[e]]) * K01 + 1.0L) * dmg);
    return crt_ftol(yfloor(v));
}
static const float *elem_one(uint32_t *once, float *one, int bit)      /* six function-local statics, the last lowest */
{
    float *s = one + 3 * (5 - bit);
    if (!(*once & (1u << bit))) {
        *once |= 1u << bit;
        s[0] = s[1] = s[2] = 1.0f;
    }
    return s;
}

static gplayer *whose(ghit_src *a, uint8_t *own)
{
    *own = 1;
    if (a->cls == 1) return (gplayer *)a;
    if (a->cls == 11) return a->owner;
    *own = 0;
    return pl0();
}

/* YSF_0047aed0 (0x46d370): a volume's owner hit */
int32_t hit_object(ghit_src *a, ghit_tgt *t, int32_t exact)
{
    if (!(t->coll.flags & 0x80) || 1.0f > t->hp) return 0;
    gcoll_hit h;
    if (exact) {
        h.a = &a->hit;
        h.b = &t->coll;
        const float dx = xf32((long double)t->coll.at[0] - a->hit.at[0]);
        const float dz = xf32((long double)t->coll.at[2] - a->hit.at[2]);
        h.ang = xf32(crt_atan2(dz, dx));
    } else if (!coll_test(&h, &a->hit, &t->coll)) return 0;
    if (contact_seen((gplayer *)t, a, &a->hit)) return 0;
    uint8_t own;
    gplayer *who = whose(a, &own);
    if (!who) return 0;
    int32_t dmg = ydmg_roll(a, t, a->atk_add, a->dmg_min, a->element);
    float knock = 0.0f;
    int32_t se = -1;
    uint8_t quiet = 0, sound = 1;
    if (t->cls == 19) {
        if (t->sub == 16) {
            if (own && who->mot_class != 5 && who->mot_class) g_ydmg_calls.spot_boost(300.0f);
            if (t->quiet) quiet = 1;
            knock = 0x1.1eb852p-3f;                                    /* 0.14 */
            uint32_t rgb = 0;
            se = 0x6f;
            float by = 0.0f;
            const uint32_t boss = (uint32_t)t->boss;
            if (boss <= 7 && boss != 5) {
                static const struct { uint16_t flash; uint32_t rgb; float by; } k_boss[7] = {
                    { 0x218, 0xff300038u, 2.5f }, { 0x218, 0xff481c28u, 0.5f }, { 0x2d8, 0, 0.0f }, { 0x218, 0, 0.0f },
                    { 0x218, 0xff2c0038u, 0.5f }, { 0x368, 0xff2c0038u, 0.5f }, { 0x218, 0, 0.0f },
                };
                const uint32_t k = boss > 5 ? boss - 1 : boss;
                uint8_t *b = g_gobj.pool[GP_BOSS1 + k].live[0];
                if (b && dmg > 0) {
                    if (k == 5) *(uint32_t *)(void *)(b + 0x464) |= 2;
                    *(float *)(void *)(b + k_boss[k].flash) = 1.65f;
                    rgb = k_boss[k].rgb;
                    by = k_boss[k].by;
                }
                knock = 0x1.c28f5cp-4f;                                /* 0.11 */
            } else if (boss == 8) sound = 0;
            t->dealt = xf32(x87_rt(dmg) + t->dealt);
            if (rgb && *g_ydmg.blood > 1) {
                float v[3];
                const float dx = xf32((long double)who->pos[0] - t->pos[0]);
                const float dy = xf32((long double)who->pos[1] - t->pos[1]);
                const float dz = xf32((long double)who->pos[2] - t->pos[2]);
                v[0] = dx, v[1] = dy, v[2] = dz;
                const float len = vec3_length(v);
                if (len != 0.0f) {
                    const float k = xf32(0.5L / len);
                    v[0] = xf32((long double)dx * k);
                    v[2] = xf32((long double)k * dz);
                }
                float p[3];
                p[0] = xf32((long double)t->pos[0] + v[0]);
                p[2] = xf32((long double)t->pos[2] + v[2]);
                p[1] = by;
                g_ydmg_calls.spot_blood(p, 5, rgb, 24, 0x1.b33334p-1f, 0x1.666666p+1f, 0x1.666666p+1f, 0, 0);
            }
        }
    } else if (t->cls == 13 && !dmg)
        quiet = 1;
    if (!dmg) se = 0x49;
    else if (dmg > 0) {
        const uint32_t e = a->element;
        if (!quiet && e <= 6 && e != 3) {
            const float rot[3] = { 0.0f, 0.0f, 0.0f };
            const int m = e & 3, bit = e >= 4 ? m : m + 3;
            const float *one = elem_one(g_ydmg.obj_once, g_ydmg.obj_one, bit);
            fx(FX_OBJ + bit, k_fx[m], (uint8_t)m, t->pos, rot, one, (const uint8_t *)a + 0xd4, 11);
            dmg = elem_bonus(m, x87_rt(dmg));                         /* fimul: the int, not a float */
        }
        t->hp = xf32((long double)t->hp - x87_rt(dmg));
    }
    if (1.0f > t->hp) t->hp = 0.0f;
    if (own) {
        const float kx = xf32(x87_fcos(h.ang) * knock);
        const float kz = xf32(x87_fsin(h.ang) * knock);
        who->move_v[0] = xf32((long double)who->move_v[0] - kx);
        who->move_v[2] = xf32((long double)who->move_v[2] - kz);
        if (t->cls != 13) {
            const float dz = xf32((long double)t->pos[2] - who->pos[2]);
            const float dx = xf32((long double)t->pos[0] - who->pos[0]);
            who->heading = xf32((long double)xf32(crt_atan2(dz, dx)) + g_lens->yaw);
        }
    }
    float p[3], n[3];
    memcpy(p, t->pos, 12);
    for (int i = 0; i < 3; i++) n[i] = xf32((long double)h.a->at[i] - h.b->at[i]);
    vec3_normalize(n, n);
    const float r = h.b->r;
    for (int i = 0; i < 3; i++) n[i] = xf32((long double)n[i] * r);
    for (int i = 0; i < 3; i++) p[i] = xf32((long double)n[i] + p[i]);
    const float one[3] = { 1.0f, 1.0f, 1.0f }, zero[3] = { 0.0f, 0.0f, 0.0f };
    g_ydmg_calls.spark(0x97, p, zero, one, 0, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
    if (se != -1 && sound) gs_play_at(se, p);
    if (!quiet) dmg_number(dmg, t->pos, -1);
    if (a->cls == 14) g_ydmg_calls.particle(a, 0);
    return 1;
}

/* YSF_0047bc00 (0x46efb0) */
int32_t hit_actor(ghit_src *a, gplayer *t, int32_t exact)
{
    (void)exact;
    if (!(t->coll.flags & 0x80) || 1.0f > t->stats.hp) return 0;
    gcoll_hit h;
    if (!coll_test(&h, &a->hit, &t->coll) || contact_seen(t, a, &a->hit)) return 0;
    return hurt_actor(a, t, &h);
}

static inline int32_t layer_of(int32_t under) { return under == 0 ? 11 : 9; }

static int32_t scaled_by_diff(int32_t dmg)
{
    static const float k[3] = { 0x1.333334p+0f, 0x1.266666p+0f, 0x1.19999ap+0f };   /* .rdata 0x55a220 */
    return crt_ftol(x87_rt(dmg) * k[g_ps->difficulty]);
}

/* YSF_0047bc80 (0x46db80): an actor hurt. The hit-stop (not flags16c bit 28), the knock-back as Ys VI's; a guard's arc by kind (74, 82: 360; 79: by
 * difficulty; 80: 160), those kinds guard heavy hits too; motion class 2 holds a target in the air, each hit x the difficulty's factor; the combo
 * counter; a kill's Exp x (1 + combo / 100); an element's effect and bonus — the bonus only in the number: the HP is down before it (retail's) */
int32_t hurt_actor(ghit_src *a, gplayer *t, gcoll_hit *h)
{
    const ydmg_calls *C = &g_ydmg_calls;
    float knock = 0x1.99999ap-4f;
    if (t->spr.nohit) return 0;
    int32_t dmg = ydmg_roll(a, t, a->atk_add, a->dmg_min, a->element);
    uint8_t own;
    gplayer *who = whose(a, &own);
    if (!who) return 0;
    if (who->kind == 13) {
        if (a->cls == 1 || a->cls == 11) {
            if (!(t->flags16c & 0x10000000u)) C->stop(who);
            own = 1;
            const int32_t i = crt_ftol((long double)who->heading * K256);
            const float sn = g_cos256[((uint32_t)i - 64u) & 0xff], cs = g_cos256[(uint32_t)i & 0xff];
            float v[3];
            for (int k = 0; k < 3; k++) v[k] = xf32((long double)t->pos[k] - who->pos[k]);
            const float L = xf32((long double)vec3_length(v) * 65535.0L);
            const float cL = xf32((long double)cs * L), sL = xf32((long double)L * sn);
            const float px = xf32((long double)who->pos[0] - cL), pz = xf32((long double)who->pos[2] - sL);
            const float dz = xf32((long double)t->pos[2] - pz), dx = xf32((long double)t->pos[0] - px);
            h->ang = xf32(crt_atan2(dz, dx));
            const float ex = xf32((long double)t->pos[0] - who->pos[0]), ez = xf32((long double)t->pos[2] - who->pos[2]);
            const float ang = xf32(crt_atan2(ez, ex));
            if (who->mot_class == 2) h->ang = ang;
            else who->heading = xf32((long double)ang + g_lens->yaw);
            knock = xf32((long double)who->speed * 0x1.b33334p+0);     /* .rdata 0x563de8 */
            if (who->unk_58e) knock = xf32((long double)who->knock_k * knock);
            float k2 = xf32((long double)knock * 0x1.ccccccp-3);       /* .rdata 0x5642f0 */
            const int32_t m = who->mot_class;
            if (m == 3 || m == 2 || m == 4) k2 = 0.0f;
            const float bx = xf32(x87_fcos(h->ang) * k2), bz = xf32(x87_fsin(h->ang) * k2);
            who->move_v[0] = xf32((long double)who->move_v[0] - bx);
            who->move_v[2] = xf32((long double)who->move_v[2] - bz);
        } else if (a->cls == 19 && a->sub == 11)
            h->ang = xf32(C->aim(a));
        (*g_ydmg.hits)++;
    }
    const float kx = xf32(x87_fcos(h->ang) * knock);
    const float kz = xf32(x87_fsin(h->ang) * knock);
    uint8_t all_round = 0, wide = 0, guarded = 0;
    float pbx = 0.0f, pbz = 0.0f, arc = 150.0f;
    switch (t->kind) {
    case 74: case 82: arc = 360.0f; wide = all_round = 1; break;
    case 79: {
        static const float k[3] = { 228.0f, 234.0f, 240.0f };          /* .rdata 0x55c388 */
        arc = k[g_ps->difficulty];
        wide = 1;
        break;
    }
    case 80: arc = 160.0f; wide = 1; break;
    }
    if ((t->unk_470 || t->spr.id == 6) && (a->unk_140 <= 1 || wide)) {
        const float a1 = xf32((long double)h->ang + KPI);
        const float d = xf32(ang_delta(a1, t->yaw));
        const float ad = xf32(__builtin_fabsl(d));
        if (x87_rt(arc) * 0.5L * 0x1.1df46ap-6 > ad) {
            dmg = 0;
            guarded = 1;
            if (!a->unk_140) {
                pbx = xf32((long double)kx * -2.0L);
                pbz = xf32(-2.0L * kz);
            }
            const float rgb[3] = { 255.0f, 255.0f, 0.0f }, zero[3] = { 0.0f, 0.0f, 0.0f };   /* yellow (the player's: white) */
            act_blend(t, rgb, zero, 0x1.99999ap-5f, 1);
            float pos[3];
            memcpy(pos, t->pos, 12);
            const float one[3] = { 1.0f, 1.0f, 1.0f }, zero2[3] = { 0.0f, 0.0f, 0.0f };
            fx(FX_GUARD, 0x30, 0xff, pos, zero2, one, NULL, layer_of(t->under));
            C->burst(0x1.c28f5cp-4f, t->pos, 0x1.99999ap-5f, 0.125f, 0x1.99999ap-5f, 0x1.333334p-4f, 0.0f, 0x1.921fb6p+2f);
        }
    }
    float pos[3];
    memcpy(pos, t->pos, 12);
    t->move_v[0] = xf32((long double)kx * a->unk_13c + t->move_v[0]);
    t->move_v[2] = xf32((long double)kz * a->unk_13c + t->move_v[2]);
    const float one[3] = { 1.0f, 1.0f, 1.0f }, zero[3] = { 0.0f, 0.0f, 0.0f };
    const int free_hit = own && !t->unk_46f && !t->unk_470;
    if (free_hit && !t->unk_590 && !(t->flags16c & 0x140)) {
        if (who->mot_class != 2 && t->unk_6e0 == 1) {
            dmg = scaled_by_diff(dmg);
            const int32_t under = t->under;
            t->unk_590 = 1;
            fx(FX_LIFT, 1, 0xff, pos, zero, one, NULL, layer_of(under));
            t->vy = xf32(0.0L + 0x1.666666p-3);
            t->pos[1] = xf32(0x1.666666p-3L + t->pos[1]);
            t->on_ground = 0;
        }
    } else if (t->unk_590) {
        dmg = scaled_by_diff(dmg);
        fx(FX_FLOAT, 1, 0xff, pos, zero, one, NULL, layer_of(t->under));
        const float u = xf32((long double)t->unk_590 * 0x1.99999ap-7);  /* fild (unsigned); .rdata 0x5642e8 */
        const float y = xf32(0x1.333334p-3L - u);
        t->vy = y;
        t->pos[1] = xf32((long double)y + t->pos[1]);
        t->unk_590++;
        t->move_v[0] = xf32((long double)t->move_v[0] * 0.875L);
        t->move_v[2] = xf32(0.875L * t->move_v[2]);
    } else if (t->unk_46f && t->unk_6e0) {
        dmg = scaled_by_diff(dmg);
        fx(FX_STUN, 1, 0xff, pos, zero, one, NULL, layer_of(t->under));
        const uint32_t n = (uint32_t)t->unk_6d0 + 12u;
        t->unk_6d0 = n >= 99u ? 99 : (int32_t)n;
    }
    if (own) {
        who->move_v[0] = xf32((long double)pbx + who->move_v[0]);
        who->move_v[2] = xf32((long double)who->move_v[2] + pbz);
    }
    if ((t->kind == 74 || t->kind == 82 || t->kind == 80) && !*g_ydmg.boss_on) dmg = 0;
    const float dmgf = xf32(x87_rt(dmg));
    t->stats.hp = xf32((long double)t->stats.hp - dmgf);
    if (dmg > 0 && who->kind == 13) {
        const uint32_t n = *g_ydmg.combo;
        *g_ydmg.combo_t += n ? 60 : 720;
        if (*g_ydmg.combo_t > 720) *g_ydmg.combo_t = 720;
        if (n < 99) *g_ydmg.combo = n + 1;
    }
    uint8_t dead = 0;
    if (1.0f > t->stats.hp) {
        t->touch |= 0x10;
        t->stats.hp = 0.0f;
        dead = 1;
        const float heal = ps_fx()->unk9[6];
        if (heal != 0.0f && who->stats.hp >= 1.0f && who->spr.id != 5) {
            hp_add(heal);
            hp_hud();
            g_ps->dirty |= 4;
        }
        const int32_t kind = t->kind;
        float gold = xf32(x87_rt(t->stats.gold) + 0.0L);
        if (kind >= 71 && kind <= 82) gold = 0.0f;
        float xp = exp_award(t->stats.exp, g_ps->stats.level, t->stats.level);
        if (t->flags16c & 0x4000000u) {
            if (g_ps->unk_1394) xp = xf32((long double)xp * K01);
            if (1.0f > xp) xp = 1.0f;
        }
        xp = xf32(((long double)*g_ydmg.combo * 0x1.47ae14p-7 + 1.0L) * xp);
        if ((kind == 54 || kind == 55) && !(ps_fx()->flags & 0x8000)) xp = gold = 0.0f;
        if (kind == 71 || kind == 72 || kind == 73 || kind == 76 || kind == 77 || kind == 62) xp = 0.0f;
        g_ps->dirty |= 1;
        g_ps->stats.exp = xf32((long double)xp + g_ps->stats.exp);
        ps_update();
        g_ydmg.killed[t->kind * 24] = 1;
        C->kill_mark();
        if (gold != 0.0f) gold_add(ygold_scaled(crt_ftol(gold)));
    }
    t->touch |= 4;
    if (dmg > 0) {
        t->touch |= 2;
        if (who->mot_class == 2) {
            t->touch |= 0x2000;
            if (who->unk_734) t->touch |= 0x4000;
        }
        const uint32_t e = a->element;
        if (e <= 6 && e != 3) {
            static const uint32_t k_touch[6] = { 0x480, 0x900, 0x1200, 0x80, 0x100, 0x200 };
            const int m = e & 3, bit = e >= 4 ? m : m + 3;
            t->touch |= k_touch[bit];
            const float rot[3] = { 0.0f, xf32(-KPI2 - (long double)t->yaw), 0.0f };
            const float *s = elem_one(g_ydmg.act_once, g_ydmg.act_one, bit);
            fx(FX_ACT + bit, k_fx[m], (uint8_t)m, t->pos, rot, s, &who->stats, layer_of(t->under));
            dmg = elem_bonus(m, dmgf);
        }
        yhit_flag(a);
        if (own && who->mot_class != 5 && who->mot_class) C->act_boost(300.0f);
        if (t->spr.id != 5) {
            if (dead) chan_motion(&t->spr, 5, 0);
            else if (!t->spr.unk_bc) chan_motion(&t->spr, 4, 0);
        }
        const uint32_t k = (uint32_t)t->kind;
        uint32_t rgb = 0xff7c0000u;
        if ((k >= 14 && k <= 83) || (k >= 166 && k <= 176)) {
            uint32_t i = k - 14;
            if (i > 83) i -= 82;
            rgb = *(const uint32_t *)(const void *)(*g_ydmg.kinds + i * 0x108u + 0xe0);
            if (rgb && !(rgb & 0xff000000u)) rgb |= 0xff000000u;
        }
        sweat(t, h->ang, rgb);
        if (a->cls == 19 && a->sub == 11) gs_play_at(0x5b, t->pos);
        if (guarded && a->cls == 1) ((gplayer *)a)->touch |= 0x40;
    } else
        gs_play_at(all_round ? 0xe9 : 0x49, t->pos);
    dmg_number(dmg, t->pos, -1);
    if (a->unk_154 & 4) a->left = 0;
    if (a->cls == 14 && C->act_phit((uint8_t *)a + 0x160, a, 0)) {
        ((uint8_t *)a)[0x250] = 0;
        a->left = 0;
    }
    return 1;
}

/* a hit that does nothing to the player: the white blend, the sound, the word */
static void warded(gplayer *t, const char *word)
{
    const float rgb[3] = { 255.0f, 255.0f, 255.0f }, zero[3] = { 0.0f, 0.0f, 0.0f };
    t->no_hit = 16;
    act_blend(t, rgb, zero, 0x1.99999ap-5f, 1);
    gs_play_at(0x65, t->pos);
    dmg_text((ghit_tgt *)t, word, 0xffaa00);
}

/* YSF_0047d350 (0x46e930): a player-side actor hurt. The mirror takes the hit; accessory bit 9 wards 1 in 5; the player's guarding motions (271, 268:
 * for 200 MP nothing, else a quarter; 273, 270 half; 272, 269 three quarters) */
int32_t hurt_player(ghit_src *a, gplayer *t, gcoll_hit *h)
{
    const ydmg_calls *C = &g_ydmg_calls;
    float knock = t->spr.id == 9 ? 0.0f : 0x1.99999ap-4f;
    const uint32_t r = random_u32();
    int32_t dmg = t->kind == 13 ? ydmg_player(a, a->atk_add) : ydmg_ally(a, t, a->atk_add, a->dmg_min);
    int ward = 0;
    if (t->kind == 13) {
        if (*g_ydmg.boost & 0x20) dmg = crt_ftol(x87_rt(dmg) * 0.5L);
        if (*g_ydmg.mirror) {
            (*g_ydmg.mirror)--;
            dmg = 0;
            ward = 1;
            warded(t, "MIRROR");
        } else if (ps_fx()->flags & 0x200) {
            if ((r >> 16) % 5u == 0) {
                dmg = 0;
                ward = 1;
                warded(t, "GUARD");
            }
        } else {
            const int32_t m = pl0()->spr.id;
            float k = 0.0f;
            if (m == 0x10f || m == 0x10c) {
                if (200.0f <= g_ps->stats.mp) {
                    g_ps->stats.mp = xf32((long double)g_ps->stats.mp - 200.0L);
                    dmg = 0;
                    ward = 1;
                    warded(t, "GUARD");
                } else k = 0.25f;
            } else if (m == 0x111 || m == 0x10e) k = 0.5f;
            else if (m == 0x110 || m == 0x10d) k = 0.75f;
            if (k != 0.0f) {
                t->no_hit = 16;
                dmg = crt_ftol(x87_rt(dmg) * k);
            }
        }
    }
    if (!ward && dmg > 0 && a->cls == 11) {
        const float one[3] = { 1.0f, 1.0f, 1.0f }, zero[3] = { 0.0f, 0.0f, 0.0f };
        fx(FX_LOCUS, 0x134, 0xff, t->pos, zero, one, NULL, layer_of(t->under));
    }
    const float dmgf = xf32(x87_rt(dmg));
    t->stats.hp = xf32((long double)t->stats.hp - dmgf);
    if (t->kind == 13 && dmg > 0) *g_ydmg.hurt = 1;
    uint8_t dead = 0;
    if (1.0f > t->stats.hp) {
        t->touch |= 0x10;
        t->stats.hp = 0.0f;
        dead = 1;
    } else {
        uint32_t bits = a->unk_143;
        for (uint32_t b = 1; bits; b += b) {
            if (!(bits & b)) continue;
            if (g_ps->difficulty > 0 || (int32_t)random_u15() % 100 < 50) C->status_add((int32_t)b);
            bits ^= b;
        }
    }
    if (t->kind == 13) g_ps->stats.hp = t->stats.hp;
    const int32_t weight = a->unk_140;
    t->touch |= 4;
    if (dmg > 0) {
        t->touch |= 2;
        yhit_flag(a);
        if (t->spr.id != 5) {
            if (dead) {
                if (t->kind == 13 && C->revive()) t->touch ^= 0x10;
                else {
                    rumble_play(3);
                    chan_motion(&t->spr, 5, 0);
                }
            } else if (!t->spr.unk_bc) {
                int32_t mot = 4;
                if (t->kind == 13) {
                    C->pl_boost(xf32((long double)dmgf * 100.0L));
                    const int32_t mh = crt_ftol(t->stats.max_hp);
                    if (weight == 2 || dmg >= mh / 2) {
                        mot = 9;
                        t->no_hit = 16;
                        knock = xf32((long double)knock + 0x1.333334p+0);
                        rumble_play(3);
                        t->heading = t->yaw = xf32((long double)h->ang + KPI);
                    } else if (weight == 1 || dmg >= mh / 5) {
                        mot = 11;
                        t->no_hit = 12;
                        rumble_play(1);
                    } else if (weight != 0 && dmg < 1) {
                        if (weight == 3) t->no_hit = 0;
                    } else {
                        t->no_hit = 8;
                        rumble_play(0);
                    }
                }
                chan_motion(&t->spr, mot, 0);
            } else if (t->kind == 13)
                t->no_hit = 16;
        }
        sweat(t, h->ang, 0xff550a00u);
        if (*g_ydmg.blood > 1 && !t->under)
            C->pl_blood(t->pos, 3, 0xff550a00u, 24, 0x1.4cccccp+0f, 0x1.ccccccp+0f, 0x1.4cccccp-1f, 0, 0);
        if (t->kind == 13) hp_hud();
    }
    const float kx = xf32(x87_fcos(h->ang) * knock);
    const float kz = xf32(x87_fsin(h->ang) * knock);
    t->move_v[0] = xf32((long double)kx + t->move_v[0]);
    t->move_v[2] = xf32((long double)t->move_v[2] + kz);
    if (a->cls == 1) {
        gplayer *w = (gplayer *)a;
        w->move_v[0] = xf32((long double)w->move_v[0] + 0.0L);
        w->move_v[2] = xf32(0.0L + w->move_v[2]);
    }
    t->hurt_t = 120;
    dmg_number(dmg, t->pos, (int32_t)0xffff0000u);
    if (t->kind == 13 && dmg > 0) *g_ydmg.hurt = 1;
    if (a->unk_154 & 4) a->left = 0;
    if (a->cls == 14 && C->pl_phit((uint8_t *)a + 0x160, a, 0)) {
        ((uint8_t *)a)[0x250] = 0;
        a->left = 0;
    }
    return 1;
}

/* YSF_0047db90 (0x46ee90): a player hit */
int32_t hit_player(ghit_src *a, gplayer *t, int32_t exact)
{
    if (!(t->coll.flags & 0x80) || 1.0f > t->stats.hp || t->spr.nohit) return 0;
    if (t->kind == 13 && t->no_hit) return 0;
    gcoll_hit h;
    if (exact) {
        const float dx = xf32((long double)t->coll.at[0] - a->hit.at[0]);
        h.a = &a->hit;
        h.b = &t->coll;
        const float dy = xf32((long double)t->coll.at[1] - a->hit.at[1]);
        const float dz = xf32((long double)t->coll.at[2] - a->hit.at[2]);
        h.ang = xf32(crt_atan2(dz, dx));
        h.depth = xf32(((long double)dz * dz + (long double)dx * dx) + (long double)dy * dy);
    } else if (!coll_test(&h, &a->hit, &t->coll)) return 0;
    if (contact_seen(t, a, &a->hit)) return 0;
    return hurt_player(a, t, &h);
}

/* YSF_0047dc90 (0x46f0a0): the attacker's hit test. Four player-side actors; an ally who is hit speaks (while the player lives) */
int32_t hit_test(int32_t players, void *src, const float *at, float r)
{
    static const struct { uint16_t off; uint8_t n; } k_spots[7] = { { 0x2d8, 6 }, { 0x31c, 2 }, { 0x554, 6 }, { 0x2d4, 9 }, { 0x360, 4 },
                                                                    { 0x830, 35 }, { 0x2d0, 1 } };
    static const char *const k_say[3][3] = { { "vo_04074", "vo_04132", "vo_04155" }, { "vo_02272", "vo_02273", "vo_02274" },
                                             { "vo_33019", "vo_33020", "vo_33021" } };   /* players[1..3] */
    ghit_src *s = src;
    const int32_t left = s->left;
    if (!left) return 0;
    if (left != -1) s->left = left - 1;
    if (at) {
        const float ang = xf32((long double)s->orbit_ang + r);
        const int32_t i = crt_ftol((long double)ang * K256);
        s->hit.at[0] = xf32((long double)g_cos256[(uint32_t)i & 0xff] * s->orbit_r + at[0]);
        s->hit.at[2] = xf32((long double)g_cos256[((uint32_t)i - 64u) & 0xff] * s->orbit_r + at[2]);
        s->hit.at[1] = xf32((long double)s->orbit_h + at[1]);
    }
    int32_t res = 0;
    if (players) {
        gplayer *pl[4] = { NULL, NULL, NULL, NULL };
        uint32_t n = 0;
        for (int k = 0; k < 4; k++)
            if (g_ydmg.players[k]) pl[n++] = g_ydmg.players[k];
        for (uint32_t k = 0; k < n; k++) {
            gplayer *p = pl[k];
            if (!hit_player(s, p, 0)) continue;
            if (0.0f < g_ps->stats.hp) {
                gplayer *const *q = g_ydmg.players;
                const int w = p == q[2] ? 1 : p == q[1] ? 0 : p == q[3] ? 2 : -1;
                if (w >= 0) g_ydmg_calls.voice(k_say[w][random_u15() % 3u], 0x400);
            }
            res = 1;
        }
        return res;
    }
    const gpool *P = &g_gobj.pool[GP_ACTOR];
    uint32_t n = P->n;
    const uint32_t mask = s->hit.mask;
    void *const *live = P->live;
    for (uint32_t k = 0; k < n; k++) {
        gplayer *t = live[k];
        if ((t->coll.flags & mask) && (void *)t != src && hit_actor(s, t, 0)) res = 1;
    }
    n = g_ydmg.recs->n;
    live = g_ydmg.recs->live;
    for (uint32_t k = 0; k < n; k++)
        if (hit_object(s, *(ghit_tgt *const *)live[k], 0)) res = 1;
    for (int j = 0; j < 7; j++) {
        uint8_t *b = g_gobj.pool[GP_BOSS1 + j].live[0];
        if (!b) continue;
        ghit_tgt *const *slot = (ghit_tgt *const *)(void *)(b + k_spots[j].off);
        for (uint32_t k = 0; k < k_spots[j].n; k++)
            if (slot[k] && hit_object(s, slot[k], 0)) res = 1;
    }
    P = &g_gobj.pool[GP_MESH];
    n = P->n;
    live = P->live;
    for (uint32_t k = 0; k < n; k++) {
        ghit_tgt *t = live[k];
        const uint32_t f = t->coll.flags;
        if ((f & 0x80) && (f & mask) && hit_object(s, t, 0)) res = 1;
    }
    return res;
}

/* YSF_0047e160: two COM objects released (+0x3C4, +0x3C0) */
void ycom_pair_free(void *o)
{
    typedef uint32_t(__attribute__((stdcall)) *release_fn)(void *);
    static const uint16_t k[2] = { 0x3c4, 0x3c0 };
    for (int i = 0; i < 2; i++) {
        void **p = (void **)(void *)((uint8_t *)o + k[i]);
        if (!*p) continue;
        (*(release_fn **)*p)[2](*p);
        *p = NULL;
    }
}

/* YSF_0047e1a0: the constructor of a GoBase of class 2 (its parts at +0x160, 0x4b1470; then zeros) */
void *yobj2_new(void *o)
{
    uint8_t *p = o;
    const uint32_t id = ++*g_ydmg.new_id;
    gobase_init(o, 2, (id & 0xffffffu) | 0x2000000u);
    *(void **)o = g_ydmg.vt2;
    g_ydmg_calls.parts(p + 0x160);
    memset(p + 0x3c0, 0, 16);
    memset(p + 0x160, 0, 0x220);
    return o;
}
