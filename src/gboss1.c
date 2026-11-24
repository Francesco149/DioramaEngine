/* gboss1.c — GoBoss1's update and its callees. See gboss1.h. x87: each retail `fstp dword` forced (xf32); values kept on
 * the x87 stack long double; operand orders as retail's (sums not reassociated); compares as retail orders them, the NaN
 * case noted where it decides; __ftol2_sse is crt_ftol, the inline `fldcw | 0C00h; fistp dword` trunc32; the qword
 * constants are the doubles of floats (hex, .rdata VA beside). The inlined generator draws (index check → reload 0x40c550
 * → the top 15 tempered bits) are random_u15 (the same words, the same order). Every `new` is the pool's alloc (0x403680)
 * + the constructor (0x4a12e0); retail's catch (the pool's free 0x403a60) cannot run: the constructor cannot throw. */
#include "gboss1.h"
#include <math.h>
#include <string.h>
#include <d3dx9math.h>
#include "crandom.h"
#include "crt.h"
#include "crtm.h"
#include "gdamage.h"
#include "geffect.h"
#include "ghit.h"
#include "gmath.h"
#include "gobj.h"
#include "gscr_actor.h"
#include "gscr_xx.h"
#include "gshadow.h"
#include "gsound.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "pacer.h"
#include "ractor.h"
#include "ranim.h"
#include "rflush.h"
#include "rhud.h"
#include "rscene.h"
#include "rview.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
/* `fistp dword` under the truncating word */
static inline int32_t trunc32(long double x) { return (int32_t)x; }
/* fild of a dword read unsigned (+ 2^32 below 0: .rdata 0x52dd58) */
static inline long double u2ld(uint32_t u)
{
    long double v = (long double)(int32_t)u;
    if ((int32_t)u < 0) v += 0x1p32L;
    return v;
}
#define F32(p, off) (*(float *)((uint8_t *)(p) + (off)))
#define U32(p, off) (*(uint32_t *)((uint8_t *)(p) + (off)))

#define PI_D 0x1.921fb6p+1                /* qword 0x5311f8: (double)(float)π */
#define HALF_PI_D 0x1.921fb6p+0           /* qword 0x52c0a8 */
#define TWO_PI_D 0x1.921fb6p+2            /* qword 0x52c0a0 */
#define C001 0x1.47ae14p-7                /* qword 0x531588: (double)0.01f */
#define C02 0x1.99999ap-3                 /* qword 0x52feb8: (double)0.2f */
#define THIRD_UP 0x1.555556p-2            /* qword 0x52f920: (double)(1 / 3.0f) */
#define THIRD_DN 0x1.555554p-2            /* qword 0x5316f0: the float below 1/3 */

/* .rdata 0x530c34..0x530c8c (rhost checks it): five-plus overlapping float tables by difficulty — read [base + d], d ≥ 1;
 * [0] is the tail of the string before it */
const uint32_t g_bs1_diff_tab[23] = {
    0x00737574u, 0x3fd9999au, 0x4019999au, 0x3fa00000u, 0x3fc00000u, 0x3fc00000u, 0x40000000u, 0x42980000u,
    0x42ac0000u, 0x40000000u, 0x40400000u, 0x00000000u, 0x403b0000u, 0x40000000u, 0x40400000u, 0x00000000u,
    0x40260000u, 0x3fa00000u, 0x3fc00000u, 0x3fa00000u, 0x3fb00000u, 0x3fd9999au, 0x4019999au };
/* .rdata 0x5317c8 (rhost checks it) */
const int8_t g_bs1_vol_tab[32] = {
    3, 4, 1, 18, 30, 9, 10, 11, 12, 13, 14, 15,           /* 0x5317c8 the chains' volumes, in chain order */
    1, 2, 3, 12,                                          /* 0x5317d4 the parts whose volume chains */
    0, 6, 19, 31, 17, 29, 21, 24, 27, 33, 36, 39, 8,      /* 0x5317d8 each part's volume */
    0, 0, 0 };
/* .rdata 0x531814 (rhost checks it) */
const uint8_t g_bs1_face_tab[16] = { 1, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0x69, 0, 0x65, 0 };

static uint8_t s_paused, s_whole, s_follow;
static gplayer *s_players[3];
static int32_t s_alt_on, s_boss_on, s_ta_on, s_ta_run, s_ta_done, s_shake_n;
static float s_shake_y;
static uint32_t s_atk_seq, s_xx_live[33];
static const uint8_t *s_stat_recs;
static const gestat_curve s_curve;
static const float s_up[3] = { 0.0f, 1.0f, 0.0f };
static void body_cb(drawrec *r, uint32_t arg) { boss1_draw(r, (rboss1 *)(uintptr_t)arg); }
static void part_cb(drawrec *r, uint32_t arg) { boss1_part_draw(r, (rboss1 *)(uintptr_t)arg); }
static void ribbon_cb(drawrec *r, uint32_t arg) { fx_ribbon_draw(r, (rfx_ribbon *)(uintptr_t)arg); }
bs1_refs g_bs1 = { &s_paused, &s_whole, &s_follow, s_players, &s_alt_on, &s_boss_on, &s_ta_on, &s_ta_run, &s_ta_done,
                 &s_shake_y, &s_shake_n, &s_atk_seq, s_xx_live, &s_stat_recs, &s_curve, s_up, body_cb, part_cb, ribbon_cb };
bs1_calls g_bs1_calls = { crt_ci_pow, fx_spawn, fx_spawn, shadow_decal, shadow_decal, shadow_decal };

static float diff_f(uint32_t va, int32_t d)
{
    float f;
    memcpy(&f, &g_bs1_diff_tab[(va - 0x530c34u) / 4u + (uint32_t)d], 4);
    return f;
}

/* FUN_0042e7d0: v × 2^((k − 50) / 20) — the exponent a float, the power (__CIpow) a float, the product a float */
float stat_k_scale(float v, float k)
{
    const float e = xf32(((long double)k - 50.0) / 20.0);              /* .rdata 0x52fbe0, 0x52fbd8 */
    const float p = xf32(g_bs1_calls.pow(2.0, (double)e));              /* .rdata 0x52e900 */
    return xf32((long double)p * v);
}

/* FUN_00446af0: stats from record k (64 bytes: max HP, STR, DEF, +0x0C, gold, the Exp's k, the level) — Exp = floor(
 * stat_k_scale(the curve's Exp lerped by (level − 1) / 59, k)); with a difficulty, by kind: max HP × a factor, STR raised
 * (kinds 1 2 5 and those above 12 the default factor); HP = max HP */
void stats_by_kind(int32_t k, pstats *s)
{
    const uint8_t *r = *g_bs1.stat_recs + 64 * k;
    const float *f = (const float *)r;
    const uint32_t level = U32(r, 0x18);
    s->max_hp = f[0];
    s->str = f[1];
    s->def = f[2];
    s->unk_10 = f[3];
    const float t = xf32(u2ld(level - 1u) / 59.0);                    /* .rdata 0x52fc08 */
    const float lo = g_bs1.curve->exp[0], hi = g_bs1.curve->exp[1];
    const float x = xf32((long double)lo + ((long double)hi - lo) * t);
    s->exp = xf32(__builtin_floor((double)stat_k_scale(x, f[5])));    /* _floor 0x4fa5a0 (exact) */
    s->gold = crt_ftol(f[4]);
    s->level = (int32_t)level;
    const int32_t d = g_ps->difficulty;
    if (d > 0) {
        switch ((uint32_t)k) {                                         /* the jump table 0x446cd0 (k above 12: the default) */
        case 0:
            s->str = xf32((long double)s->str + 5.0);
            s->max_hp = xf32((long double)diff_f(0x530c84u, d) * s->max_hp);
            break;
        case 3:
            s->max_hp = xf32((long double)diff_f(0x530c7cu, d) * s->max_hp);
            break;
        case 4:
            s->max_hp = xf32((long double)diff_f(0x530c74u, d) * s->max_hp);
            s->str = xf32((long double)s->str + 3.0);
            s->def = xf32((long double)s->def - 1.0);
            break;
        case 6:
            s->max_hp = xf32((long double)diff_f(0x530c64u, d) * s->max_hp);
            s->str = xf32((long double)s->str + 27.0);                  /* qword 0x530c60 (inside the tables) */
            break;
        case 7:
            s->str = xf32((long double)s->str + 3.0);
            break;
        case 8:
            s->max_hp = xf32((long double)diff_f(0x530c44u, d) * s->max_hp);
            break;
        case 9:
            s->max_hp = xf32((long double)diff_f(0x530c54u, d) * s->max_hp);
            s->str = xf32((long double)diff_f(0x530c4cu, d) + s->str);
            break;
        case 10:
            s->str = xf32((long double)s->str + 7.0);
            break;
        case 11:
            s->str = xf32((long double)s->str + 11.0);                  /* qword 0x530c70 (inside the tables) */
            break;
        case 12:
            s->max_hp = xf32((long double)diff_f(0x530c3cu, d) * s->max_hp);
            s->str = xf32((long double)s->str + 3.0);
            break;
        default:
            s->max_hp = xf32((long double)diff_f(0x530c34u, d) * s->max_hp);
            break;
        }
    }
    s->hp = s->max_hp;
}

/* FUN_004b7460: GoXx sub 15 (a spinning shot) from the spec — 69 whole sub-steps, its point, angle / spin / scale, its
 * velocity (cos, sin of the heading (fcos / fsin 0x4b73c0 / 0x4b73b0) × speed in x / z, vy), the first or seventh boss's
 * stats (kinds 7 / 10, each while that boss lives), its hit (0x44c3c0: side 1, 0x36, 7, radius its scale, the spec's id),
 * the hit sphere at its point 1.5 lower, the rest of its terms 0 / 1 */
void xx_spin_setup(gxx *x, const bs1_spin_spec *s)
{
    x->sub = 15;
    g_bs1.xx_live[15]++;
    memcpy(x->pos, s->at, 12);
    x->u.spin.frames = 69;
    x->u.spin.angle = s->rot;
    x->u.spin.spin = s->spin;
    U32(x, 0x164) = s->id;
    x->u.spin.scale = s->scale;
    x->vel[0] = xf32(x87_fcos(s->ang) * s->speed);
    x->vel[2] = xf32(x87_fsin(s->ang) * s->speed);
    x->vel[1] = s->vy;
    pstats *st = (pstats *)((uint8_t *)x + 0xd4);
    if (g_gobj.pool[GP_BOSS1].live[0]) stats_by_kind(7, st);          /* [0x559d88] → live[0] */
    if (g_gobj.pool[GP_BOSS7].live[0]) stats_by_kind(10, st);         /* [0x559e3c] → live[0] */
    hit_start(x, 1, 0x36, 7, 0.0f, 1.0f, x->u.spin.scale, (int32_t)s->id, 0, 0, -1);
    const long double r = x->hit_r;
    memcpy(x->hit_at, x->pos, 12);
    x->hit_d = xf32(r + r);
    U32(x, 0x124) = 1;
    x->hit_at[1] = xf32((long double)x->hit_at[1] - 1.5);             /* .rdata 0x52fde8 */
    F32(x, 0x138) = 1.0f;
    F32(x, 0x180) = 0.0f;
    F32(x, 0x188) = 0.0f;
    F32(x, 0x18c) = 0.0f;
    F32(x, 0x198) = 0.0f;
    F32(x, 0x1a0) = 0.0f;
    F32(x, 0x1b0) = 0.0f;
    F32(x, 0x1bc) = 0.0f;
    F32(x, 0x1c8) = 0.0f;
    F32(x, 0x1a4) = 1.0f;
    F32(x, 0x1b8) = 1.0f;
    F32(x, 0x1d0) = 1.0f;
    F32(x, 0x1d4) = 1.0f;
}

/* FUN_004bb070: the ribbon's trail shifted one segment (3 vertices) back — for i = n − 1 .. 1: segment i + 1's first two
 * points from segment i's, segment i's third from segment i − 1's; then segment 1's first two from segment 0's (the xyz
 * dwords) */
void ribbon_shift(rfx_ribbon *e)
{
    for (int32_t i = (int32_t)e->n - 1; i >= 1; i--) {
        rvert24 *v = (rvert24 *)e->verts;
        memcpy(&v[3 * i + 3].x, &v[3 * i].x, 12);
        memcpy(&v[3 * i + 4].x, &v[3 * i + 1].x, 12);
        memcpy(&v[3 * i + 2].x, &v[3 * i - 1].x, 12);
    }
    rvert24 *v = (rvert24 *)e->verts;
    memcpy(&v[3].x, &v[0].x, 12);
    memcpy(&v[4].x, &v[1].x, 12);
}

/* FUN_004bb120: the ribbon's head — point 0 = a + (b − a) × 2, point 1 = c raised 0.5, point 2 the middle of the two
 * midpoints (0 → 3, 1 → 4); each a float */
void ribbon_head(rfx_ribbon *e, const float *a, const float *b, const float *c)
{
    rvert24 *v = (rvert24 *)e->verts;
    v[0].x = xf32(((long double)b[0] - a[0]) * 2.0 + a[0]);           /* .rdata 0x52e900 */
    v[0].y = xf32(((long double)b[1] - a[1]) * 2.0 + a[1]);
    v[0].z = xf32(2.0 * ((long double)b[2] - a[2]) + a[2]);
    memcpy(&v[1].x, c, 12);
    v = (rvert24 *)e->verts;
    v[1].y = xf32((long double)v[1].y + 0.5);                          /* .rdata 0x52dab8 */
    const float m0 = xf32(((long double)v[3].x - v[0].x) * 0.5 + v[0].x);
    const float m1 = xf32(((long double)v[3].y - v[0].y) * 0.5 + v[0].y);
    const float m2 = xf32(((long double)v[3].z - v[0].z) * 0.5 + v[0].z);
    const float n0 = xf32(((long double)v[4].x - v[1].x) * 0.5 + v[1].x);
    const float n1 = xf32(((long double)v[4].y - v[1].y) * 0.5 + v[1].y);
    const float n2 = xf32(((long double)v[4].z - v[1].z) * 0.5 + v[1].z);
    v[2].x = xf32((long double)m0 + ((long double)n0 - m0) * 0.5);
    v[2].y = xf32((long double)m1 + ((long double)n1 - m1) * 0.5);
    v[2].z = xf32(0.5 * ((long double)n2 - m2) + m2);
}

/* FUN_004bb230: retail's "centre": 1 / (4n × 3) (a float) × 0 in all three — 0 (NaN when n is 0): the ribbons' depth keys
 * are the eye's distance to the origin */
float *ribbon_center(const rfx_ribbon *e, float *out)
{
    const float inv = xf32(1.0L / (u2ld(e->n * 4u) * 3.0));            /* .rdata 0x52ddc0 */
    const float z = xf32((long double)inv * 0.0);                      /* .rdata 0x52d028 */
    out[0] = z;
    out[1] = z;
    out[2] = z;
    return out;
}

/* FUN_004e6850: the named node's world matrix (node + 0x40), NULL when there is none */
D3DMATRIX *model_node_world(void *model, const char *name)
{
    uint8_t *n = model_node(model, name);
    return n ? (D3DMATRIX *)(n + 0x40) : NULL;
}

/* FUN_0046f4c0: volume i — 0 its own, else nodes[i − 1] */
gcoll *boss1_coll(bs1_boss *b, int32_t i)
{
    return i ? &b->nodes[i - 1] : &b->coll;
}

/* FUN_00403a60: a GoXx's slot back to its pool (0x403770 on 0x559f78) */
void xx_pool_free(void *o)
{
    pool_free(&g_gobj.pool[GP_XX], o);
}

/* FUN_0046fbc0: the AI. On a whole sub-step: alive (HP ≥ 1; NaN: dying) — the fight latches once the player is inside
 * x −8 .. 16, z −4 .. 12 (each bound ordered: NaN outside); then, each time the motion reaches its stop: 4 → 5 (sound 0x69),
 * 5 → 5 while repeats are left, else 6; any other → a pick (0 when the player's max HP < 1 (NaN): idle; 4 before any shot
 * was thrown): one draw r; near (distance² < 56.25, a float): the sweep (2 − bit 0x4000) unless after a 1 with bits 0x3000
 * a throw (3 / 4 by bit 0x300, the order flipped when |dx| ≥ 2); mid (< 182.25): 3 / 4 by r ≥ 13500; far: 4. The new
 * motion set twice around the attack id (0x2000000 | ++seq), 4 sets two repeats, the sounds' latches cleared. Dying: the
 * clock stops; once: motion 7 (blended), the reward (0x46c9e0), only part 1 armed; then by its frame the sounds / cues
 * (367 the crash: sound 0x109, shake 0.25 × 35, cue 3; 381 cue 0; 317 sound 0x65), the time attack cleared from frame 354
 * (HP ≥ 1), and at its stop every part disarmed. The HUD bar on a change (NaN: always). Every sub-step while latched:
 * the player clamped to x −8 .. 16, z −4 .. 7.75 (its spawn point the same) */
void boss1_think(bs1_boss *b)
{
    if (*g_bs1.whole) {
        if (b->stats.hp >= 1.0f) {                                     /* fld1; fcom: test ah, 41h; jp (1 > hp / NaN: dying) */
            const float *p = g_bs1.players[0]->pos;
            int go = 1;
            if (!*g_bs1.boss_on) {
                if (-8.0f <= p[0] && 16.0f >= p[0] && -4.0f <= p[2] && 12.0f >= p[2]) *g_bs1.boss_on = 1;   /* .rdata 0x5316d0,
                                                                        * 0x52ce58, 0x52fd64, 0x52faa8 */
                else go = 0;
            }
            if (go && (b->ctl.flags & 1u)) {
                const int32_t s = b->state;
                if (s == 4) {
                    b->state = 5;
                    gs_play(0x69, 0x400);
                } else if (s == 5) {
                    if (b->repeat5) {
                        b->repeat5--;
                        b->state = 5;
                    } else b->state = 6;
                } else {
                    b->state = 0;
                    if (g_ps->stats.max_hp >= 1.0f) {                  /* 0x579a68: fcomp (st0 1): jp (1 > it / NaN: idle) */
                        if (!b->nspin) b->state = 4;
                        else {
                            const int32_t r = (int32_t)random_u15();
                            const float dx = xf32((long double)b->pos[0] - p[0]);
                            const float dy = xf32((long double)b->pos[1] - p[1]);
                            const float dz = xf32((long double)b->pos[2] - p[2]);
                            const float d2 = xf32(((long double)dy * dy + (long double)dx * dx) + (long double)dz * dz);
                            if (d2 < 56.25) {                          /* .rdata 0x5316c8: test ah, 5; jp (≥ / NaN: farther) */
                                const int after1 = b->prev_state == 1;
                                const float ax = xf32(fabsl((long double)dx));
                                if (ax < 2.0f) {                       /* .rdata 0x52eb18 (≥ / NaN: the other order) */
                                    if (after1 && (r & 0x3000)) b->state = ((r & 0x300) != 0) + 3;
                                    else b->state = 2 - ((r & 0x4000) != 0);
                                } else {
                                    if (after1 && (r & 0x3000)) b->state = 4 - ((r & 0x300) != 0);
                                    else b->state = 2 - ((r & 0x4000) != 0);
                                }
                            } else if (d2 < 182.25f) b->state = (r >= 13500) + 3;   /* .rdata 0x5316c0 (≥ / NaN: 4) */
                            else b->state = 4;
                        }
                    }
                }
                b->se105 = 0;
                b->se104 = 0;
                b->rib_on = 0;
                anim_set(&b->ctl, b->state, 0, 0, 0xffffffffu);
                if (b->state == 4) b->repeat5 = 2;
                const uint32_t seq = *g_bs1.atk_seq + 1u;
                *g_bs1.atk_seq = seq;
                b->atk_id = (seq & 0xffffffu) | 0x2000000u;
                anim_set(&b->ctl, b->state, 0, 0, 0xffffffffu);
                b->prev_state = b->state;
            }
        } else {
            *g_bs1.ta_run = 0;
            if (b->state != 7) {
                b->state = 7;
                anim_set(&b->ctl, 7, 1, 0, 0xffffffffu);
                boss_award(&b->stats);
                for (uint32_t i = 0; i < 13; i++) b->parts[i]->u.attack.kind = i == 1;
            }
            if (b->state == 7) {                                       /* (re-read after the reward) */
                const int32_t f = crt_ftol(b->ctl.t);
                if (f == 367) {
                    if (!b->death_se) {
                        b->death_se = 1;
                        gs_play(0x109, 0x400);
                        *g_bs1.shake_y = 0.25f;                         /* .rdata 0x52d66c */
                        *g_bs1.shake_n = 35;
                        pad_cue(3);
                    }
                } else if (f == 381) pad_cue(0);
                else if (f == 317) gs_play(0x65, 0x400);
                if (*g_bs1.ta_on && f >= 354 && g_ps->stats.hp >= 1.0f) *g_bs1.ta_done = 1;   /* fld1; fcomp hp (NaN: none) */
                if (b->ctl.flags & 1u) {
                    for (uint32_t i = 0; i < 13; i++) b->parts[i]->u.attack.kind = 0;
                    if (g_ps->stats.hp >= 1.0f) *g_bs1.ta_done = 1;
                }
            }
        }
        if (b->hp_shown != b->stats.hp) {                              /* fucompp: NaN counts as a change */
            b->hp_shown = b->stats.hp;
            hud_set(&g_hud.objs[2], b->id, 6, b->stats.hp, b->stats.max_hp);   /* retail 0x567788 */
        }
    }
    if (*g_bs1.boss_on) {
        float *q = g_bs1.players[0]->pos;
        if (-8.0f > q[0]) q[0] = -8.0f;                                /* NaN: neither bound */
        else if (16.0f < q[0]) q[0] = 16.0f;
        if (-4.0f > q[2]) q[2] = -4.0f;
        if (q[2] > 7.75) q[2] = 7.75f;                                 /* qword .rdata 0x5316b8, the float 0x5316b0 */
        memcpy(g_bs1.players[0]->spawn, q, 12);
    }
}

/* 10000 × |eye − p|² (each difference a float; (dy² + dx²) + dz²), truncated (__ftol2_sse) */
static int32_t eye_key(const float *p)
{
    const float *e = g_view->eye;
    const float dx = xf32((long double)e[0] - p[0]);
    const float dy = xf32((long double)e[1] - p[1]);
    const float dz = xf32((long double)e[2] - p[2]);
    return crt_ftol((((long double)dy * dy + (long double)dx * dx) + (long double)dz * dz) * 10000.0);   /* .rdata 0x531250 */
}

static drawrec_cb *queue(uint32_t layer, int32_t key1, void (*fn)(drawrec *, uint32_t), const void *arg)
{
    drawrec_cb *r = draw_alloc(layer, 0, 36);
    if (!r) return NULL;
    const uint32_t seq = g_rspecial->seq;
    g_rspecial->seq = seq + 1u;
    r->h.key0 = (int32_t)(seq & 0xffffffu);
    r->h.key1 = key1;
    r->fn = fn;
    r->arg = (uint32_t)(uintptr_t)arg;
    return r;
}

/* the weight of a node run's lift: (t − t0) × 0.25 before lo, (t1 − t) × 0.2 from hi, else 1 (a float) */
static float lift_weight(int32_t f, float t, int32_t lo, int32_t hi, double t0, double t1)
{
    if (f < lo) return xf32(((long double)t - t0) * 0.25);             /* .rdata 0x52ec78 */
    if (f >= hi) return xf32((t1 - (long double)t) * C02);
    return 1.0f;
}

/* volumes first .. last pulled toward height 2.5 by w; volume `top`'s height pulled toward 2.75 returned (not stored) */
static float lift_run(bs1_boss *b, int32_t first, int32_t last, int32_t top, float w)
{
    for (int32_t i = first; i <= last; i++) {
        gcoll *c = boss1_coll(b, i);
        const float y = c->at[1];
        c->at[1] = xf32((long double)y + (2.5 - (long double)y) * w);    /* .rdata 0x530cb0 */
    }
    const float y = boss1_coll(b, top)->at[1];
    return xf32((long double)y + (2.75 - (long double)y) * w);         /* .rdata 0x531248 */
}

/* a spinning shot (0x47105e..0x471252): its point between the hands' midpoint (f_0018, f_0020) and f_0016 (0.2 of the way
 * before frame 250, else 0.3); motion 3: heading r / 65534 − 0.25 + ((t − 200) × 3π/4 / 25 + (face − π/2)), speed 0.14,
 * scale 0.75; motion 5: heading (r × 0.35) / 32768 − 0.175 + face, speed 0.23, scale 1; vy −0.06, its angle random_f × 2π,
 * spin ±0.03 by the count's bit 0 (set: +), id the attack's */
static void spawn_spin(bs1_boss *b, float t, int32_t f)
{
    const D3DMATRIX *m18 = model_node_world(b->ctx[0], "f_0018");      /* .rdata 0x5317c0 */
    const D3DMATRIX *m20 = model_node_world(b->ctx[0], "f_0020");      /* 0x5317b8 */
    const D3DMATRIX *m16 = model_node_world(b->ctx[0], "f_0016");      /* 0x5317b0 */
    float w = 0.3f;                                                    /* .rdata 0x52be3c */
    if (f < 250) w = 0.2f;                                             /* .rdata 0x531350 */
    bs1_spin_spec s;
    const float mx = xf32(((long double)m20->_41 + m18->_41) * 0.5);
    s.at[0] = xf32((long double)mx + ((long double)m16->_41 - mx) * w);
    const float my = xf32(((long double)m20->_42 + m18->_42) * 0.5);
    s.at[1] = xf32(((long double)m16->_42 - my) * w + my);
    const float mz = xf32(0.5 * ((long double)m20->_43 + m18->_43));
    s.at[2] = xf32((long double)w * ((long double)m16->_43 - mz) + mz);
    void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    gxx *x = slot ? xx_new(slot) : NULL;
    if (!x) return;
    if (b->state == 3) {
        const int32_t r = (int32_t)random_u15();
        s.ang = xf32(((long double)r * 0x1.0002p-16 - 0.25)           /* .rdata 0x5317a8, 0x52ec78 */
                     + (((long double)t - 200.0) * 0x1.2d97c8p+1 / 25.0  /* 0x5317a0, 0x531798 (double)(float)(3π/4), 0x52dd18 */
                        + ((long double)b->face - HALF_PI_D)));
        s.speed = 0.14f;                                               /* .rdata 0x53144c */
        s.scale = 0.75f;                                               /* .rdata 0x52dd54 */
    } else {
        const int32_t r = (int32_t)random_u15();
        s.ang = xf32(((long double)r * 0x1.666666p-2 * 0x1p-15 - 0x1.666666p-3) + b->face);   /* .rdata 0x52f938, 0x531790,
                                                                        * 0x52ff30 */
        s.speed = 0.23f;                                               /* .rdata 0x531788 */
        s.scale = 1.0f;
    }
    s.vy = -0.06f;                                                     /* .rdata 0x531784 */
    s.rot = xf32((long double)random_f() * TWO_PI_D);
    s.spin = (b->nspin & 1u) ? 0.03f : -0.03f;                         /* .rdata 0x5314d4 / 0x531780 */
    s.id = b->atk_id;
    xx_spin_setup(x, &s);
    b->nspin++;
}

/* motions 1 / 2 (each sub-step): whole — the trails shifted every other one; the three ribbons' heads from the arm's nodes
 * (f_0034 the anchor; 1: f_0037..f_0042 from frame 20, 2: f_0052, f_0055..f_0060 from 100); the sound 0x68 from base + 24.75;
 * inside frames base + 20 .. base + 35 the alpha 1 (in by 4 from base + 20, out by 3 to base + 36); each ribbon half of it */
static void boss1_ribbons(bs1_boss *b)
{
    static const char *const names[2][7] = {
        { "f_0034", "f_0037", "f_0038", "f_0039", "f_0040", "f_0041", "f_0042" },   /* .rdata 0x531770 .. 0x531740 */
        { "f_0052", "f_0055", "f_0056", "f_0057", "f_0058", "f_0059", "f_0060" } }; /* .rdata 0x531738 .. 0x531708 */
    if (*g_bs1.whole) {
        if (b->shift_wait) b->shift_wait--;
        else {
            for (uint32_t k = 0; k < 3; k++) ribbon_shift(&b->ribbons[k]);
            b->shift_wait = 1;
        }
    }
    const int32_t base = b->state == 1 ? 20 : 100;
    const char *const *nm = names[b->state == 1 ? 0 : 1];
    const D3DMATRIX *n[7];
    for (uint32_t i = 0; i < 7; i++) n[i] = model_node_world(b->ctx[0], nm[i]);
    if (!b->rib_on && (long double)base + 14.75 <= b->ctl.t) b->rib_on = 1;   /* .rdata 0x531700 (NaN: none) */
    if (!b->se104 && b->ctl.t >= (long double)(base + 10) + 14.75) {   /* (NaN: none) */
        b->se104 = 1;
        gs_play(0x68, 0x400);
    }
    ribbon_head(&b->ribbons[0], &n[1]->_41, &n[2]->_41, &n[0]->_41);
    ribbon_head(&b->ribbons[1], &n[3]->_41, &n[4]->_41, &n[0]->_41);
    ribbon_head(&b->ribbons[2], &n[5]->_41, &n[6]->_41, &n[0]->_41);
    const float t = b->ctl.t;
    const int32_t f = crt_ftol(xf32(__builtin_floor((double)t)));
    if ((uint32_t)(f - base - 20) <= 15u) {
        b->rib_alpha = 1.0f;
        const float d = xf32((long double)t - base);                   /* fisub */
        if (d <= 24.0f) b->rib_alpha = xf32(((long double)d - 20.0) * 0.25);   /* .rdata 0x52dd24, 0x52fbd8 (> / NaN: none) */
        if (33.0f <= d) b->rib_alpha = xf32((36.0 - (long double)d) * THIRD_DN);   /* .rdata 0x5316f8, 0x52db08 */
    }
    b->ribbons[0].alpha = xf32((long double)b->rib_alpha * 0.5);
    b->ribbons[1].alpha = xf32((long double)b->rib_alpha * 0.5);
    b->ribbons[2].alpha = xf32(0.5 * (long double)b->rib_alpha);
}

/* fading (1 > alpha > 0.3): along the volume chain, each with its byte wait — one draw in 56 with the wait out: debris (one
 * draw for its turn about y (× π / 180), three for its scale (each (r % 150) × 0.01 + 0.01: z from the first, y the second,
 * x the third), one d100: < 10 particles (0x4a7dd0: 7 of 0x192, size (r % 400) × 0.005 + 0.01), < 70 effect 0x40, then the
 * wait 32); until the first such sub-step ends, two in three volumes also dust (effect 148 / 149 by a draw's bit 0, turned
 * π/4, scaled by the radius); the wait counts down */
static void boss1_debris(bs1_boss *b)
{
    uint8_t *w = b->debris_wait;
    gcoll *c = &b->coll;
    do {
        if (random_u15() % 56u == 0 && *w == 0) {
            float rot[3], scale[3];
            rot[0] = 0.0f;
            rot[1] = xf32((long double)(int32_t)(random_u15() % 360u) * PI_D / 180.0);   /* .rdata 0x52ec48 */
            rot[2] = 0.0f;
            const uint32_t r1 = random_u15(), r2 = random_u15(), r3 = random_u15();
            scale[0] = xf32((long double)(int32_t)(r3 % 150u) * C001 + C001);
            scale[1] = xf32((long double)(int32_t)(r2 % 150u) * C001 + C001);
            scale[2] = xf32((long double)(int32_t)(r1 % 150u) * C001 + C001);
            const int32_t r4 = (int32_t)(random_u15() % 100u);
            if (r4 < 10) {
                const int32_t r5 = (int32_t)(random_u15() % 400u);
                const float size = xf32((long double)r5 * 0x1.47ae14p-8 + C001);   /* .rdata 0x531470 */
                xx_dust(7, 0x192, 0xa0ffffffu, 0, 2, 1, c->at, size, 0.32f, 0.012f, 0.0f, 0);   /* .rdata 0x530fa8, 0x530fac */
            } else if (r4 < 70) {
                g_bs1_calls.fx_debris(0x40, c->at, rot, scale, 0, 1, &b->stats, 0.0f, 1.0f, -1, 0, -1);
            }
            *w = 32;
        }
        if (!b->debris_done && random_u15() % 3u < 2u) {
            const int32_t id = (random_u15() & 1u) ? 0x95 : 0x94;
            const float sc[3] = { c->r, c->r, c->r };
            const float rt[3] = { 0.0f, 0.785398185f, 0.0f };          /* .rdata 0x5312b0 */
            g_bs1_calls.fx_dust(id, c->at, rt, sc, 0, 1, &b->stats, 0.0f, 1.0f, -1, 0, -1);
        }
        if (*w) (*w)--;
        c = c->next;
        w++;
    } while (c);
}

/* FUN_004700a0 (GoBoss1's vf8; its SEH frame only guards the shot's `new`). Not paused: the motion stepped while alpha >
 * 0.8; the AI (unscripted) or the script's motion; the alpha toward its target (rate ≥ 1: at once, else approach by step ×
 * rate); the move by v × step until within move_r of its target (then move_r 0); the yaw turned toward its target (the
 * world its rotation); the glow down by step × 0.075 to 0; the face target by motion (the player, or actor sid 90 with
 * 0x579cdc; or −π/2) and the head turned toward it by step × 0.02 (node f_0012's extra rotation in both models: yaw
 * norm(π − face + π/2)); the pose. Whole: the frame (floor(t)), the contact counts, the attachment points → the volume
 * chain, motions 1 / 2's lifts (volumes 18..28 / 30..40 toward 2.5; 17 / 29 toward 2.75 for its part's hit height), the 13
 * parts on their volumes (the dealt damage summed and cleared), part 0's radius + 0.85, the four chained parts' chains on
 * their volumes, parts 4 / 5's second volumes halfway to point 1 (radius 1), the HP less the sum (below 1: 0), the arm
 * pair (2 / 4 in motion 1, 3 / 5 in 2) armed in their windows, and with HP ≥ 1 in motions 3 / 5 a shot every other whole
 * sub-step inside frames 204..227 / 276..289. Then the ribbons (1 / 2) or motion 3's sound from 205; fading: the flat
 * glow 1 − alpha, the pad cues, the debris. Drawn (and inside the view): the body (layer 6 opaque / 11), its part
 * (unscripted, motion 1 / 2 frames 35 / 115 + 0..22: alpha in by 3, out from 19), the ribbons, the reflection (with its
 * 12-wide shadow) or three small shadows */
void boss1_update(bs1_boss *b)
{
    if (*g_bs1.paused) goto draw;
    if (b->alpha > 0x1.99999ap-1) anim_step(&b->ctl, g_pacer_cfg->step);   /* .rdata 0x52f8c8 (≤ / NaN: none) */
    if (!b->scripted) boss1_think(b);
    else if (b->state != b->s_motion) {
        anim_set(&b->ctl, b->s_motion, b->s_blend, b->s_ofs, b->s_stop);
        b->state = b->s_motion;
    }
    if (b->alpha_to != b->alpha) {                                     /* fucompp: NaN counts */
        if (b->alpha_rate >= 1.0f) b->alpha = b->alpha_to;             /* fld1; fcomp: jp (1 > rate / NaN: approach) */
        else approach(&b->alpha, b->alpha_to, xf32((long double)g_pacer_cfg->step * b->alpha_rate));
    }
    if (0.0f != b->move_r) {                                           /* NaN counts */
        const long double st = g_pacer_cfg->step;
        const float vx = xf32((long double)b->move_v[0] * st);
        const float vy = xf32((long double)b->move_v[1] * st);
        const float vz = xf32(st * b->move_v[2]);
        b->pos[0] = xf32((long double)vx + b->pos[0]);
        b->pos[1] = xf32((long double)b->pos[1] + vy);
        b->pos[2] = xf32((long double)b->pos[2] + vz);
        const float dx = xf32((long double)b->move_to[0] - b->pos[0]);
        const float dy = xf32((long double)b->move_to[1] - b->pos[1]);
        const float dz = xf32((long double)b->move_to[2] - b->pos[2]);
        const float d2 = xf32(((long double)dy * dy + (long double)dx * dx) + (long double)dz * dz);
        const long double r = b->move_r;
        if (d2 <= r * r) b->move_r = 0.0f;                             /* fcompp: jp (> / NaN: kept) */
    }
    if (b->yaw_to != b->yaw) {                                         /* NaN counts */
        const float rate = xf32((long double)b->yaw_rate * g_pacer_cfg->step);
        const float y = ang_turn(rate, b->yaw, b->yaw_to);
        b->yaw = y;
        D3DXMatrixRotationY((D3DXMATRIX *)&b->world, y);
    }
    if (0.0f != b->glow) {                                             /* NaN counts */
        const float d = xf32((long double)g_pacer_cfg->step * 0x1.333334p-4);   /* .rdata 0x530f78 (double)0.075f */
        const float g = xf32((long double)b->glow - d);
        b->glow = g;
        if (g < 0.0f) b->glow = 0.0f;                                  /* test ah, 5; jp (NaN: kept) */
    }
    {
        const int32_t fr = crt_ftol(b->ctl.t);
        const int32_t s = b->state;
        const uint8_t how = g_bs1_face_tab[s];                          /* (retail reads past the table above motion 15) */
        const int32_t d = g_ps->difficulty;
        if (how == 1 || (s == 1 && (uint32_t)(fr - 31) > 34u) || (s == 2 && (uint32_t)(fr - 111) > 34u) ||
            (s == 4 && (d > 0 || fr < 270)) || (s == 5 && d > 0) || s == 6 || (s == 3 && fr > 240)) {
            gplayer *t = g_bs1.players[0];
            if (*g_bs1.alt_on) {
                gplayer *a = actor_by_sid(90);
                if (a) t = a;
            }
            const float dx = xf32((long double)t->pos[0] - b->pos[0]);
            const float dz = xf32((long double)t->pos[2] - b->pos[2]);
            b->face_to = xf32(crt_atan2(dz, dx));                      /* _CIatan2 0x4fb33a (st1 dz, st0 dx) */
        } else if (how == 2) b->face_to = -1.57079637f;                /* .rdata 0x531810 */
    }
    b->face = ang_turn(xf32((long double)g_pacer_cfg->step * 0x1.47ae14p-6), b->face, b->face_to);   /* .rdata 0x52ff80 */
    {
        rnode *n0 = model_node(b->ctx[0], "f_0012");                   /* .rdata 0x531808 */
        rnode *n1 = model_node(b->refl, "f_0012");
        n0->rot_ex_w = 1.0f;
        n1->rot_ex_w = 1.0f;
        const float yq = ang_norm(xf32((PI_D - (long double)b->face) + HALF_PI_D));
        D3DXQuaternionRotationYawPitchRoll((D3DXQUATERNION *)n0->rot_ex, yq, 0.0f, 0.0f);
        memcpy(n1->rot_ex, n0->rot_ex, 16);
    }
    anim_ctl_pose(&b->ctl, &b->xform, &b->world);

    if (*g_bs1.whole) {
        const float t = b->ctl.t;
        const int32_t f = crt_ftol(xf32(__builtin_floor((double)t)));  /* _floor 0x4fa5a0 */
        obj_dec_counts(b);
        anim_points(b->ctx[0]);
        const ranim_pt *pts = b->ctx[0]->pts;
        {
            const ranim_pt *pt = pts;
            gcoll *c = &b->coll;
            do {
                memcpy(c->at, pt->pos, 12);
                c = c->next;
                pt++;
            } while (c);
        }
        int32_t lift = -1;                                             /* the volume whose part's hit height is lifted */
        float lift_y = 0.0f;                                           /* (retail: a stack slot, read only with lift ≥ 0) */
        if (b->state == 1) {
            if ((uint32_t)(f - 42) <= 22u) {
                const float w = lift_weight(f, t, 45, 60, 41.0, 65.0);   /* .rdata 0x531800, 0x5317f8 */
                lift = 17;
                lift_y = lift_run(b, 18, 28, 17, w);
            }
        } else if (b->state == 2 && (uint32_t)(f - 121) <= 26u) {
            const float w = lift_weight(f, t, 125, 143, 121.0, 148.0);   /* .rdata 0x5317f0, 0x5317e8 */
            lift = 29;
            lift_y = lift_run(b, 30, 40, 29, w);
        }
        float dealt = 0.0f;                                            /* (the first add is + qword 0x52d028: 0.0) */
        for (uint32_t k = 0; k < 13; k++) {                            /* (retail: 0..7 unrolled, 8..12 by the table) */
            const int32_t vi = g_bs1_vol_tab[16 + k];
            const gcoll *src = boss1_coll(b, vi);
            gxx *p = b->parts[k];
            memcpy(p->pos, src->at, 12);
            memcpy(p->coll.at, src->at, 12);
            p->coll.r = src->r;
            memcpy(p->hit_at, src->at, 12);
            p->hit_r = src->r;
            if (vi == lift) p->hit_at[1] = lift_y;
            if (0.0f != p->u.attack.dealt) {                           /* NaN counts */
                dealt = xf32((long double)p->u.attack.dealt + dealt);
                p->u.attack.dealt = 0.0f;
            }
        }
        b->parts[0]->coll.r = xf32((long double)b->parts[0]->coll.r + 0x1.b33334p-1);   /* .rdata 0x5311c8 (double)0.85f */
        {
            uint32_t j = 0;                                            /* one index over the four chains */
            for (uint32_t i = 0; i < 4; i++)
                for (gcoll *c = b->parts[g_bs1_vol_tab[12 + i]]->coll.next; c; c = c->next, j++) {
                    const gcoll *src = boss1_coll(b, g_bs1_vol_tab[j]);
                    memcpy(c->at, src->at, 12);
                    c->r = src->r;
                }
        }
        for (uint32_t k = 4; k <= 5; k++) {                            /* the arms' second volumes: halfway to point 1 */
            gxx *p = b->parts[k];
            gcoll *h = p->hit_next;
            const float x0 = p->hit_at[0];
            h->at[0] = xf32((long double)x0 + ((long double)pts[1].pos[0] - x0) * 0.5);
            const float z0 = p->hit_at[2];
            h->at[2] = xf32((long double)z0 + ((long double)pts[1].pos[2] - z0) * 0.5);
            h->at[1] = p->hit_at[1];
            h->r = 1.0f;
        }
        if (dealt > 0.0f) {                                            /* fcom 0: test ah, 41h (≤ / NaN: none) */
            const float hp = xf32((long double)b->stats.hp - dealt);
            b->stats.hp = hp;
            if (hp < 1.0f) b->stats.hp = 0.0f;                         /* test ah, 5; jp (NaN: kept) */
        }
        {
            gxx *pa, *pb;
            int32_t on;
            if (b->state == 1) {
                pa = b->parts[2];
                pb = b->parts[4];
                on = (f >= 42 && f <= 53) || (uint32_t)(f - 61) <= 9u;
            } else if (b->state == 2) {
                pa = b->parts[3];
                pb = b->parts[5];
                on = (f >= 122 && f <= 133) || (uint32_t)(f - 141) <= 9u;
            } else {
                b->parts[2]->u.attack.kind = 0;
                b->parts[4]->u.attack.kind = 0;
                pa = b->parts[3];
                pb = b->parts[5];
                on = 0;
            }
            if (on) {
                pa->u.attack.arg = (int32_t)b->atk_id;
                pb->u.attack.arg = (int32_t)b->atk_id;
            }
            pa->u.attack.kind = on;
            pb->u.attack.kind = on;
        }
        if (b->stats.hp >= 1.0f && (b->state == 3 || b->state == 5)) {   /* fld1; fcomp hp: jp (1 > hp / NaN: none) */
            if (b->spawn_wait) b->spawn_wait--;
            else {
                b->spawn_wait = 1;
                if ((f > 203 && f < 228) || (uint32_t)(f - 276) <= 13u) spawn_spin(b, t, f);
            }
        }
    }
    b->rib_alpha = 0.0f;
    if (b->state == 1 || b->state == 2) boss1_ribbons(b);
    else if (b->state == 3 && !b->se105 && b->ctl.t >= 205.0) {        /* .rdata 0x531778 (NaN: none) */
        b->se105 = 1;
        gs_play(0x69, 0x400);
    }
    if (1.0f != b->alpha && 0.0f != b->alpha) b->glow_flat = xf32(1.0L - b->alpha);   /* NaN counts */
    if (1.0f != b->alpha) {
        const int32_t c = b->fade_n;
        if (c == 0 || c == 60 || c == 120 || c == 180 || c == 240) pad_cue(5);
        if (b->fade_n == 300) pad_cue(4);
        b->fade_n++;
    }
    if (1.0f > b->alpha && b->alpha > 0x1.333334p-2) {                 /* .rdata 0x5311d8 (double)0.3f (NaN: none) */
        boss1_debris(b);
        b->debris_done = 1;
    }

draw:
    if (!*g_bs1.follow) return;
    {
        const rmesh_ctx *m0 = b->ctx[0];
        float cen[3];
        cen[0] = xf32((long double)b->pos[0] + F32(m0, 0x94));
        cen[1] = xf32((long double)F32(m0, 0x98) + b->pos[1]);
        cen[2] = xf32((long double)F32(m0, 0x9c) + b->pos[2]);
        if (!rs_frustum_sphere(cen, F32(m0, 0xa0))) return;
    }
    if (0.0f < b->alpha) {                                             /* test ah, 5; jp (NaN: none) */
        const uint32_t layer = 1.0f != b->alpha ? 11u : 6u;            /* (NaN: 11) */
        const int32_t key = eye_key(b->pos);
        queue(layer, key, g_bs1.cb_body, b);
        if (!b->scripted) {
            const float t = b->ctl.t;
            float d = 0.0f;
            uint32_t part = 0;
            if (b->state == 1) {
                d = xf32((long double)t - 35.0);                       /* .rdata 0x5316e8 */
                part = 2;
            } else if (b->state == 2) {
                d = xf32((long double)t - 115.0);                      /* .rdata 0x5316e0 */
                part = 3;
            }
            if (part && d >= 0.0f && d < 22.0f) {                      /* .rdata 0x52d69c (NaN: none) */
                b->part_alpha = 1.0f;
                if (3.0f >= d) b->part_alpha = xf32(THIRD_UP * (long double)d);   /* .rdata 0x531298 */
                else if (19.0f <= d) b->part_alpha = xf32((22.0 - (long double)d) * THIRD_UP);   /* .rdata 0x5316d8, 0x52eab8 */
                b->part_t = d;
                b->part = part;
                queue(11, key, g_bs1.cb_part, b);
            }
        }
    }
    if (0.0f != b->rib_alpha)                                          /* NaN counts */
        for (uint32_t k = 0; k < 3; k++) {
            drawrec_cb *r = draw_alloc(11, 0, 36);
            if (!r) continue;
            float c[3];
            ribbon_center(&b->ribbons[k], c);
            const float dx = xf32((long double)g_view->eye[0] - c[0]);
            const uint32_t seq = g_rspecial->seq;
            g_rspecial->seq = seq + 1u;
            const float dy = xf32((long double)g_view->eye[1] - c[1]);
            const float dz = xf32((long double)g_view->eye[2] - c[2]);
            r->h.key0 = (int32_t)(seq & 0xffffffu);
            r->h.key1 = crt_ftol((((long double)dy * dy + (long double)dx * dx) + (long double)dz * dz) * 10000.0);
            r->fn = g_bs1.cb_ribbon;
            r->arg = (uint32_t)(uintptr_t)&b->ribbons[k];
        }
    float at[3];
    memcpy(at, b->pos, 12);
    if (mirror_rt_begin(&b->mirror) >= 0) {
        anim_pose(b->refl, &b->xform, &b->world, b->ctl.t, 0, 0x7fffffff, 0.0f);
        mirror_pass((const D3DMATRIX *)(const void *)&b->mirror, b->refl, b->pos, 60.0f, 0, NULL);      /* .rdata 0x5311a4 */
        mirror_rt_end();
        at[2] = xf32((long double)at[2] + 1.5);                        /* .rdata 0x52fde8 */
        const uint32_t rgba = (uint32_t)(uint8_t)trunc32((long double)b->alpha * 88.0f) << 24;   /* .rdata 0x52dcec */
        if (g_bs1_calls.decal_refl(4, rgba, at, 12.0f, 2.0f, 2)) shadow_blob(4, rgba, at, 12.0f, 2.0f, 2, g_bs1.up);
                                                                       /* .rdata 0x52faa8, 0x52eb18; the blob 0x47214b */
    } else {
        at[2] = xf32((long double)at[2] + 0.5);
        at[1] = xf32(0.5 + (long double)at[1]);
        const uint32_t rgba = (uint32_t)(uint8_t)trunc32((long double)b->alpha * 192.0f) << 24;  /* .rdata 0x52d5f4 */
        shadow_blob(3, rgba, at, 2.2f, 2.0f, 2, g_bs1.up);              /* 0x472026; .rdata 0x5316d4 */
        float l[3], r[3];
        memcpy(l, b->parts[2]->coll.at, 12);
        memcpy(r, b->parts[3]->coll.at, 12);
        l[2] = xf32((long double)l[2] + 1.0);
        l[1] = at[1];
        if (g_bs1_calls.decal_l(3, rgba, l, 2.2f, 2.0f, 2)) shadow_blob(3, rgba, l, 2.2f, 2.0f, 2, g_bs1.up);   /* 0x4720dc */
        r[2] = xf32((long double)r[2] + 1.0);
        r[1] = at[1];
        if (g_bs1_calls.decal_r(3, rgba, r, 2.2f, 2.0f, 2)) shadow_blob(3, rgba, r, 2.2f, 2.0f, 2, g_bs1.up);   /* 0x47214b */
    }
}
