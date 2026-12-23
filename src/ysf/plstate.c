/* ysf/plstate.c — see ysf/plstate.h. x87: each retail `fstp dword` forced (xf32); compares as retail orders them (NaN noted where it is
 * not the plain C one). */
#include "ysf/plstate.h"
#include "crt.h"
#include "fild.h"
#include "gactdraw.h"
#include "gactidle.h"
#include "gactmove.h"
#include "gactnew.h"
#include "gactpl.h"
#include "gactpush.h"
#include "gai.h"
#include "gacttick.h"
#include "gdamage.h"
#include "geax.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gmath.h"
#include "gmotobj.h"
#include "gobj.h"
#include "gplstate.h"
#include "gscr_actor.h"
#include "gsound.h"
#include "gxxnew.h"
#include "pstats.h"
#include "rview.h"
#include "ysf/actai.h"
#include "ysf/effect.h"
#include "ysf/gdraw.h"
#include "ysf/sysboot.h"
#include <string.h>
#include "../retail_data.h"

ypl_refs g_ypl;
ypl_calls g_ypl_calls;
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static const float s_zero[3], s_one[3] = { 1.0f, 1.0f, 1.0f }, s_white[3] = { 255.0f, 255.0f, 255.0f };
#define PI_F 0x1.921fb6p+1
#define HALF_PI_F 0x1.921fb6p+0
enum { ACC_REVIVE = 23, SWORD0 = 0x48, NO_SWORD = 0xff };

static int32_t *acc2(void) { return &g_ps->equip.acc[2]; }            /* 0x5c4330 the bracelet: items 0x48 .. 0x4a, −1 / 0xff none */
static uint32_t *eq_flags(void) { return &((pequip_fx *)&g_ps->equip)->flags; }   /* 0x5c4324 */
static int32_t busy(void) { return *g_ypl.busy_a + *g_ypl.busy_b; }
static int32_t no_boost(void) { return *(const int32_t *)(const void *)((const uint8_t *)g_ps + 0x13a8); }   /* 0x5c568c */
static int32_t *ch_i(gplayer *a, uint32_t off) { return (int32_t *)(void *)((uint8_t *)&a->spr + off); }
static uint8_t ch_b(const gplayer *a, uint32_t off) { return ((const uint8_t *)&a->spr)[off]; }
static void at_static(uint32_t *guard, uint32_t bit, float *at, float y, float z)   /* a function static made at its first use */
{
    if (*guard & bit) return;
    *guard |= bit;
    at[0] = 0.0f;
    at[1] = y;
    at[2] = z;
}
static void *fx_held(gplayer *p, int32_t id, const float *at, int32_t under, const void *stats)   /* an effect held on the player's matrix */
{
    void *fx = fx_spawn(id, at, s_zero, s_one, under, 0, stats, 0.0f, 1.0f, 0, 0, -1);
    if (fx) yfx_attach(fx, p->rot, at, s_zero, s_one, 2);
    return fx;
}
static void aura_end(void **slot)
{
    if (!*slot) return;
    ((uint8_t *)*slot)[0x194] = 1;
    *slot = 0;
}

/* inlined at 0x432830's head: an achievement's two spots (kind 0x56 on the maps 0x24, 0x2e) by the last place on the ground */
void ypl_ach_spot(const gplayer *a)
{
    if (a->kind != 0x56) return;
    const float x = a->safe[0], z = a->safe[2];
    if (*g_ypl.map == 0x24) {
        if (!(0x1.0a6666p+5f < x) || !(34.0f > x) || !(-22.0f < z) || !(-21.0f > z)) return;
    } else if (*g_ypl.map == 0x2e) {
        if (!(x > -14.0f) || !(x < -13.0f) || !(z > 28.0f) || !(z < 29.0f)) return;
    } else return;
    g_ypl_calls.ach_spot();
}

/* YSF_00432220 (Ys VI 0x44d0e0 actor_die1): state 1's death: the pickups thrown otherwise, another sound */
void yactor_die1(gplayer *a)
{
    YSF_TABLE(0x55bde8, const int32_t, drops, [15]) = { 1, 2, 3, 4, 5, 6, 5, 8, 9, 12, 13, 14, 1, 2, 3 };
    YSF_TABLE(0x55bdac, const int32_t, drops_b, [15]) = { 1, 2, 3, 4, 5, 6, 5, 8, 9, 0, 13, 14, 1, 2, 3 };
    if (a->death_t == 0) {
        a->death_t = 1;
        a->unk_5ac = 0.0f;
        a->ai_req = 0;
        a->ai_flags = 0;
        a->moving = 0;
        memset(a->unk_5b9, 0, sizeof a->unk_5b9);
        a->unk_5bc = 0;
        a->move_x = 0.0f;
        a->move_z = 0.0f;
        a->vel[0] = 0.0f;
        a->vel[2] = 0.0f;
        a->unk_388 = 0x1.a66666p+0f;
        float p[3], d[3];
        memcpy(p, a->pos, 12);
        for (int i = 0; i < 3; i++) d[i] = xf32(g_view->dir[i] * (long double)0x1.99999ap-3);
        for (int i = 0; i < 3; i++) p[i] = xf32((long double)p[i] - d[i]);
        gs_play_at(0x48, a->pos);
        fx_spawn(0x9a, p, s_zero, s_one, a->under, 0, 0, 0.0f, 1.0f, 0, 0, -1);
        fx_spawn(0x97, p, s_zero, s_one, a->under, 0, 0, 0.0f, 1.0f, 0, 0, -1);
        const uint32_t kind = (uint32_t)a->kind;
        if (kind >= 0x92 && kind <= 0xa0) return;
        g_ypl_calls.blood(a->pos, 5, 0xff550a00u, 0x18, 0x1.4cccccp+0f, 0x1.ccccccp+0f, 1.25f, 1, 0);
        g_ypl_calls.items(a->kind == 0x75 ? drops_b : drops, 15, 0x31, 10, 2, 1, 8, a->pos, 1.0f, 0x1.ccccccp-2f, 0x1.47ae14p-6f, 0x1.70a3d8p-4f,
                          0x1.47ae14p-5f, 0x1.70a3d8p-4f, -0x1.921fb6p+1f, 0x1.921fb6p+1f, 0xff550a00u);
        return;
    }
    const uint32_t t = ++a->death_t;
    const int32_t v = 255 - (int32_t)(6u * t);
    if (v < 0) {
        a->death_t = 0x100;
        actor_kill((gobj *)a);
        return;
    }
    a->d0 = (uint32_t)v << 24 | 0xffffffu;
    a->alpha = xf32((long double)v * 0x1.010102p-8);
}

/* YSF_00432630 (Ys VI 0x44e870 actor_state1): state 1, a townsperson's update */
void yactor_state1(gplayer *a)
{
    const yai_refs *g = &g_yai;
    if (!*g->paused) {
        if (*g->whole) {
            if (1.0f > a->stats.hp) {                                 /* fcomp: test 41h jnz (NaN alive) */
                yactor_die1(a);
                mot_step(&a->spr, a);
            } else if (a == *g_ypl.player) player_live1(a);
            else act_idle(a);
            actor_move(a);
            act_push(a);
            act_tick(a);
        } else actor_move(a);
    }
    if (a == *g->subject && !*g->paused) {
        if (*g->whole) {
            gentries_update(g_genv.entries);
            fog_blend(g_genv.fog);
        }
        gcams_update(g_genv.cams);
    }
    if (*g->follow) g_yai_calls.draw(a);
}

/* YSF_00433a90 (AL; Ys VI 0x44ef90 pl_revive): the accessory 23, a sound */
uint8_t ypl_revive_item(void)
{
    gplayer *p = *g_ypl.player;
    if (!p || !(*eq_flags() & 0x1000u)) return 0;
    act_blend(p, s_white, s_zero, 0x1.99999ap-5f, 10);
    *eq_flags() ^= 0x1000u;
    g_ps->count[ACC_REVIVE]--;
    at_static(g_ypl.rv_guard, 1, g_ypl.rv_at, 0.0f, -0.5f);
    fx_held(p, 0x162, g_ypl.rv_at, 0, 0);
    p->no_hit = 16;
    int32_t *acc = g_ps->equip.acc;
    for (int32_t i = 0; i < g_ps->nacc; i++)
        if (acc[i] == ACC_REVIVE) acc[i] = -1;
    hp_add(p->stats.max_hp);
    hp_hud();
    g_ps->dirty |= 4u;
    gs_play_at(0x6c, p->pos);
    return 1;
}

/* YSF_00433d20: the boosts' times and the gauge zeroed */
void ypl_boosts_end(void)
{
    *g_ypl.gauge = 0.0f;
    g_ypl.boost_t[0] = g_ypl.boost_t[1] = g_ypl.boost_t[2] = 0;
    *g_ypl.mirror = 0;
}

static const uint32_t s_bit[4] = { 1, 8, 0x10, 0x20 };
static const int32_t s_aura[4] = { 0x89, 0x8c, 0x8a, 0x8b }, s_aura2[4] = { 0, 0x109, 0x10a, 0x10b };

/* YSF_00433d40 (Ys VI 0x44e9c0), YSF_00433dd0: the statuses' / the boosts' effects let go */
void ypl_auras_off(void)
{
    gplayer *p = *g_ypl.player;
    for (int i = 0; p && i < 4; i++)
        if (*g_ypl.status & s_bit[i]) aura_end(&p->aura[i]);
}
void ypl_auras2_off(void)
{
    gplayer *p = *g_ypl.player;
    for (int i = 0; p && i < 4; i++)
        if (*g_ypl.boosts & s_bit[i]) aura_end(&p->aura2[i]);
}

/* YSF_00433e60 (Ys VI 0x44f1b0 ps_auras), YSF_00434440: the effects of what is on made again (the STR boost has none) */
void ypl_auras(void)
{
    gplayer *p = *g_ypl.player;
    for (int i = 0; p && i < 4; i++)
        if ((*g_ypl.status & s_bit[i]) && !p->aura[i]) p->aura[i] = fx_held(p, s_aura[i], s_zero, p->under, &p->stats);
}
void ypl_auras2(void)
{
    gplayer *p = *g_ypl.player;
    for (int i = 1; p && i < 4; i++)
        if ((*g_ypl.boosts & s_bit[i]) && !p->aura2[i]) p->aura2[i] = fx_held(p, s_aura2[i], s_zero, p->under, &p->stats);
}

/* YSF_004348c0 (Ys VI 0x4506b0 pl_status): the statuses' beat; a damage floor is the ground kind 14 (every 10th call 3 / 6 / 9 by
 * difficulty, 1 in the boss rush; the effect every 30th), under water too */
void ypl_status(void)
{
    static const float floor_dmg[4] = { 3.0f, 6.0f, 9.0f, 0.0f };     /* 0x55be24 */
    uint32_t *st = g_ypl.status;
    int32_t *t = g_ypl.status_t;
    if (busy()) return;
    gplayer *p = *g_ypl.player;
    if (!p) return;
    uint8_t se = 1, hit = 0;
    if (*eq_flags() & 0x44) {
        t[0] = 0;
        se = 0;
    } else if ((*eq_flags() & 1) && !(*st & 1)) ypl_status_add(1);
    if (*eq_flags() & 0x60) t[1] = 0;
    else if ((*eq_flags() & 2) && !(*st & 8)) ypl_status_add(8);
    if (*eq_flags() & 0x50) t[2] = 0;
    if (*eq_flags() & 0x48) t[3] = 0;
    if (*st & 1) {
        if (t[0]) {
            t[0]--;
            if ((uint32_t)t[0] % 120u == 0) {
                hit = 1;
                const float v = xf32((long double)g_ps->stats.max_hp * 0x1.b4e82ap-8);
                int32_t n = crt_ftol(yfloor(v));
                if (n < 1) n = 1;
                if ((long double)g_ps->stats.hp - n >= 1.0L) {        /* test 1 jne (below / NaN: none) */
                    if (se) gs_play_at(0x61, p->pos);
                    hp_add((float)-n);
                    dmg_number(n, p->pos, (int32_t)0xffff00ffu);
                }
            }
        } else {
            *st ^= 1u;
            aura_end(&p->aura[0]);
        }
    }
    for (int i = 1; i < 4; i++) {
        if (!(*st & s_bit[i])) continue;
        if (t[i]) {
            if (i < 3) t[i]--;                                        /* 0x20's is counted elsewhere */
        } else {
            *st ^= s_bit[i];
            aura_end(&p->aura[i]);
        }
    }
    if (p->ground_kind == 14 && !p->no_hit) {
        if ((p->on_ground && !(*eq_flags() & 0x2000)) || p->under) {
            p->regen_t = 0;
            if (p->floor_t % 10 == 0) {
                const float v = g_ps->rush ? 1.0f : floor_dmg[g_ps->difficulty];
                gs_play_at(0xe5, p->pos);
                hit = 1;
                hp_add(-v);
                dmg_number(crt_ftol(v), p->pos, (int32_t)0xffa000a0u);
            }
            if (p->floor_t % 30 == 0) {
                static const float at[3] = { 0.0f, -0x1.b33334p-1f, 0.0f };
                void *fx = fx_spawn(0xaa, p->pos, s_zero, s_one, 0, 1, &p->stats, 0.0f, 1.0f, -1, 0, -1);
                if (fx) yfx_attach(fx, p->rot, at, s_zero, s_one, 2);
            }
        }
        p->floor_t++;
    }
    if (hit) {
        hp_hud();
        g_ps->dirty |= 0x75u;
        ps_update();
        if (1.0f > p->stats.hp && !ypl_revive_item()) chan_motion(&p->spr, 5, 0);   /* test 41h jne (NaN: none) */
    }
}

/* YSF_00434d70 (and inlined in the controller): the boosts' beat; one that ends takes its factor along, the boost's gauge runs out by 100 a
 * call (80 with item 65) */
void ypl_boost_tick(int32_t force)
{
    static const int k[3] = { 2, 3, 1 };                              /* pstate.bonus: STR, DEF, MP */
    if (busy() && !(uint8_t)force) return;
    gplayer *p = *g_ypl.player;
    if (!p) return;
    uint8_t end = 0;
    for (int i = 0; i < 3; i++) {
        if (!(*g_ypl.boosts & s_bit[i])) continue;
        if (g_ypl.boost_t[i]) {
            g_ypl.boost_t[i]--;
            continue;
        }
        *g_ypl.boosts ^= s_bit[i];
        aura_end(&p->aura2[i]);
        g_ps->bonus[k[i]] = 0.0f;
        end = 1;
    }
    if (*g_ypl.boosts & 0x20) {
        const float g = *g_ypl.gauge;
        if (g > 0.0f) {                                               /* test 41h jne */
            const float d = xf32(x87_rt(g_ps->count[65] == 1 ? 0x1.99999ap-1f : 1.0f) * 100.0);
            *g_ypl.gauge = xf32((long double)g - d);
            if (0.0f >= *g_ypl.gauge) *g_ypl.gauge = 0.0f;            /* test 1 jne (NaN: kept) */
        } else {
            *g_ypl.boosts ^= 0x20u;
            *g_ypl.gauge = 0.0f;
            aura_end(&p->aura2[3]);
            g_ps->unk_1358 = 0;
            end = 1;
        }
    }
    if (!end) return;
    hp_hud();
    g_ps->dirty |= 0x75u;
    ps_update();
}

/* YSF_00434f10 (Ys VI 0x44f620 status_add) */
void ypl_status_add(int32_t bits)
{
    static const int32_t t[4] = { 2400, 300, 600, 9999 };
    if (*g_ypl.spring) return;
    gplayer *p = *g_ypl.player;
    if (!p) return;
    uint32_t m = (uint32_t)bits;
    const uint32_t f = *eq_flags();
    if (f & 0x44) m &= ~1u;
    if (f & 0x60) m &= ~8u;
    if (f & 0x50) m &= ~0x10u;
    if (f & 0x48) m &= ~0x20u;
    for (int i = 0; i < 4; i++) {
        if (!(m & s_bit[i])) continue;
        g_ypl.status_t[i] = t[i];
        if ((*g_ypl.status & m) || p->aura[i]) continue;              /* the whole mask, not the bit */
        p->aura[i] = fx_held(p, s_aura[i], s_zero, p->under, 0);
        gs_play_at(0x61 + i, p->pos);
    }
    *g_ypl.status |= m;
}

/* YSF_004355e0: boosts by v — STR + v / 2 (at most 5), DEF + 0.3 v (3), MP + 0.2 v from 1 (3), 1800 calls each; 0x20 the boost itself */
void ypl_boost_add(int32_t bits, float v)
{
    gplayer *p = *g_ypl.player;
    if (!p) return;
    const uint32_t m = (uint32_t)bits;
    float *b = g_ps->bonus;
    if (m & 1) {
        g_ypl.boost_t[0] = 1800;
        if (b[2] < 5.0f) {
            b[2] = xf32((long double)v * 0.5 + b[2]);
            if (5.0f < b[2]) b[2] = 5.0f;
        }
    }
    if (m & 8) {
        g_ypl.boost_t[1] = 1800;
        if (b[3] < 3.0f) {
            b[3] = xf32((long double)v * 0x1.333334p-2 + b[3]);
            if (3.0f < b[3]) b[3] = 3.0f;
        }
        if (!(*g_ypl.boosts & m) && !p->aura2[1]) p->aura2[1] = fx_held(p, s_aura2[1], s_zero, p->under, 0);
    }
    if (m & 0x10) {
        g_ypl.boost_t[2] = 1800;
        if (b[1] == 0.0f) b[1] = 1.0f;                                /* then on (test 44h jp: unequal, NaN compared) */
        if (b[1] < 3.0f) {
            b[1] = xf32((long double)v * 0x1.99999ap-3 + b[1]);
            if (3.0f < b[1]) b[1] = 3.0f;
        }
        if (!(*g_ypl.boosts & m) && !p->aura2[2]) p->aura2[2] = fx_held(p, s_aura2[2], s_zero, p->under, 0);
    }
    if (m & 0x20) {
        g_ps->unk_1358 = 1;
        if (!(*g_ypl.boosts & m) && !p->aura2[3]) {
            p->aura2[3] = fx_held(p, s_aura2[3], s_zero, p->under, 0);
            gs_play_at(0x6d, p->pos);
            p->no_hit = 60;
        }
    }
    *g_ypl.boosts |= m;
    hp_hud();
    g_ps->dirty |= 0x75u;
    ps_update();
}

/* YSF_00435be0 (Ys VI 0x44fb50 mot_locus; funcid 26): fewer kinds, the texture 23 for the motions 0x10d / 0x10e */
void ymot_locus(gchan *c, gplayer *a, const int32_t *d)
{
    void *o = pool_alloc(&g_gobj.pool[GP_LOCUS], 0);
    glocus *l = o ? locus_new(o) : 0;
    if (!l) return;
    int32_t item = 0, tex = 17, seq = d[0] - 0x100;
    if (a->kind == 13) {
        if (d[0] == 0x10d || d[0] == 0x10e) tex = 23;
    } else if (a->kind == 0x50) {
        seq = d[0] - 0x12c;
        item = 1;
        tex = 18;
    }
    float b, t;
    memcpy(&b, d + 6, 4);
    memcpy(&t, d + 7, 4);
    const int32_t elem = a->kind == 13 ? ypl_mot_elem() : -1;
    locus_setup(l, a, item, seq, tex, a->atk_id, b, t, 0, d[4], d[5], d[8], d[9], elem);
    l->d1 = (uint32_t)d[1];
    l->d2 = fild_u32((uint32_t)d[2]);
    l->d3 = fild_u32((uint32_t)d[3]);
}

/* YSF_00435e20 (Ys VI 0x44eb00 pl_skin) */
void ypl_skin(gplayer *a)
{
    static const uint16_t skin[6] = { 14, 15, 16, 17, 11, 12 }, skin_locked[6] = { 13, 6, 7, 8, 9, 10 };   /* 0x55be3c, 0x55be30 */
    const int32_t v = (no_boost() ? skin_locked : skin)[g_ps->unk_137c];
    aso_file *f = aso_get(12);
    *(int32_t *)(void *)(f->data + 0xc) = v;
    if (a->spr.ani != v && (uint32_t)a->spr.id < 0x100) a->spr.ani = v;
}

/* YSF_00437c40 (Ys VI 0x44eb70 pl_sword_pick): a bracelet. A step that lands on one not held starts over (÷ 120 again: 0, so the buttons are
 * asked, from where it is) */
void ypl_sword_pick(gplayer *a, int32_t wheel)
{
    const int32_t *own = g_ps->count;
    int32_t s = *acc2(), d = wheel;
    if (s == -1) {
        if (own[SWORD0] > 0) a->unk_5bc = SWORD0;
        return;
    }
    for (;;) {
        if (d) {
            d /= 120;
            if (d == 0) continue;
            d = d > 0 ? 1 : -1;
            a->sw_dir = d;
            a->sw_wait = 15;
        } else if (a->ai_req & 0x40) a->sw_dir = d = 1;
        else if (a->ai_req & 0x80) a->sw_dir = d = -1;
        else {
            s = a->ai_req & 0x200 ? SWORD0 + 1 : a->ai_req & 0x400 ? SWORD0 + 2 : SWORD0;
            if (own[s] <= 0) s = -1;
            break;
        }
        if (s == NO_SWORD) s = d <= 0 ? SWORD0 + 2 : SWORD0;
        else {
            s += d;
            if (s < SWORD0) s = SWORD0 + 2;
            else if (s >= SWORD0 + 3) s = SWORD0;
        }
        if (own[s] > 0) break;
    }
    if (s != *acc2()) a->unk_5bc = s;
}

/* YSF_00437d50 (Ys VI 0x44fea0 boost_add): the boost's gauge up by v; full: an effect, a flash, a sound */
void ypl_gauge_add(float v)
{
    gplayer *p = *g_ypl.player;
    if (no_boost() || busy() || g_ps->unk_1358 || !p) return;
    if (!(30000.0f > *g_ypl.gauge)) return;
    *g_ypl.gauge = xf32((long double)*g_ypl.gauge + v);
    if (!(*g_ypl.gauge >= 30000.0f)) return;
    *g_ypl.gauge = 30000.0f;
    at_static(g_ypl.st_guard, 1, g_ypl.st_at, 0.0f, -0.5f);
    fx_held(p, 0x161, g_ypl.st_at, 0, 0);
    act_blend(p, s_white, s_zero, 0x1.333334p-4f, 1);
    gs_play(0x13, 0x400);
}

/* YSF_00437fb0: the magic's charge up by v (× the equipment's with `scaled`; below 0 let go), its two levels' thresholds by `held`; at each an
 * effect on the player, a flash, a sound; the glow every 8 up to 300, then every 30th tick */
void ypl_magic(float v, int32_t scaled, int32_t held)
{
    static const int16_t need[5] = { 300, 3000, 1, 3000, 270 };       /* 0x55a278, held 0x55a27c: at level 2 the next table's first */
    YSF_TABLE(0x55be64, const int32_t, fx1, [4]) = { 28, 29, 30, 0 };
    YSF_TABLE(0x55be74, const int32_t, fx2, [4]) = { 5, 7, 6, 0 };
    YSF_TABLE(0x55be84, const int32_t, glow1, [4]) = { 221, 222, 223, 0 };
    YSF_TABLE(0x55be94, const int32_t, glow2, [4]) = { 259, 258, 257, 0 };
    if (g_ps->sword == -1 || no_boost() || busy()) return;
    gplayer *p = *g_ypl.player;
    const int32_t k = ypl_magic_kind();
    if (k == 3) return;
    if (*g_ypl.charge_lv == 1 && g_ypl.elem[k] == 0) return;
    float w = v;
    if ((uint8_t)scaled) w = xf32((long double)((const pequip_fx *)&g_ps->equip)->mul[3] * v);
    *g_ypl.charge = xf32((long double)*g_ypl.charge + w);
    if (0.0f > v) *g_ypl.charge_lv = 0;                               /* test 41h jne */
    int32_t lv = *g_ypl.charge_lv;
    if (*g_ypl.charge < 0.0f) *g_ypl.charge = 0.0f;
    else {
        const float lim = (float)(need[(held == 1) * 2 + lv] + 1);
        if (lim <= *g_ypl.charge) {                                   /* test 41h jp */
            if (lv >= 2) *g_ypl.charge = lim;
            else {
                *g_ypl.charge_lv = ++lv;
                const int32_t id = lv == 1 ? fx1[k] : lv == 2 ? fx2[k] : 0;
                if (id) {
                    void *fx = fx_spawn(id, p->pos, s_zero, s_one, p->under, 0, &p->stats, 0.0f, 0.0f, 0, 0, -1);
                    float *at = lv == 1 ? g_ypl.mg_at1 : g_ypl.mg_at2;
                    if (lv == 1) at_static(g_ypl.mg_guard, 1, at, 0.0f, -0.5f);
                    else at_static(g_ypl.mg_guard, 2, at, -1.0f, -0.0f);
                    if (fx) yfx_attach(fx, p->rot, at, s_zero, s_one, 2);
                }
                act_blend(p, s_white, s_zero, 0x1.333334p-4f, 1);
                gs_play(0xb, 0x400);
                lv = *g_ypl.charge_lv;
            }
        }
    }
    int32_t id;
    if (lv < 2) {
        if (!(*g_ypl.charge >= 300.0f)) return;
        if ((int64_t)*g_ypl.charge & 7) return;                       /* fistp qword, truncating */
        id = glow1[ypl_magic_kind()];
    } else {
        if (p->ticks % 30u) return;
        id = glow2[ypl_magic_kind()];
    }
    const float rot[3] = { 0.0f, xf32(-HALF_PI_F - (long double)p->yaw), 0.0f };
    uint8_t *fx = fx_spawn(id, p->pos, rot, s_one, p->under, 0, &p->stats, 0.0f, 1.0f, 0, 0, -1);
    if (!fx) return;
    *(void **)(void *)(fx + 0x160) = p->rot;
    fx[0x195] = 1;
}

/* YSF_00438500, YSF_00438600, YSF_00438630 (EAX): the bracelet worn 0 .. 2 (3 none), its level, the element of the player's motion */
int32_t ypl_magic_kind(void)
{
    const uint32_t k = (uint32_t)*acc2() - SWORD0;
    return k < 6 ? (int32_t)(k % 3u) : 3;                             /* the bytes 0x438548: the items 0x4b .. 0x4d count as 0x48 .. 0x4a */
}
int32_t ypl_magic_lv(void)
{
    const int32_t k = ypl_magic_kind();
    return k < 3 ? g_ypl.elem[k] : 0;
}
int32_t ypl_mot_elem(void)
{
    static const int32_t e[6] = { 2, 0, 1, 6, 4, 5 };
    const gplayer *p = *g_ypl.player;
    if (!p) return -1;
    const uint32_t k = (uint32_t)p->spr.id - 0x10cu;
    return k < 6 ? e[k] : 3;
}

/* the queued attack cleared but for the chain */
static void req_clear(gplayer *a) { a->atk_req = 0; a->unk_675 = 0; }

/* YSF_004386a0 (Ys VI 0x4501a0 pl_attack): an attack: the chain's next, a dash's, one in the air, one down with a STR boost's follower; `magic`: the
 * bracelet's, by its charge */
void ypl_attack(gplayer *a, int32_t magic)
{
    static const int16_t mag[2][3] = { { 270, 269, 268 }, { 273, 272, 271 } };   /* 0x55a280, 0x55a288 */
    static const uint16_t air_end[4] = { 267, 0, 265, 0 };            /* 0x55a294 */
    static const uint8_t chain_n[4] = { 3, 4, 5, 6 };                 /* 0x55a2cc */
    const ginput *in = &g_gactpl.in_slots[*g_gactpl.in_idx];
    gchan *ch = &a->spr;
    const uint32_t seq = ++*g_ypl.atk_seq;
    uint8_t chain = 1;
    a->unk_677 = 0;
    a->atk_id = (seq & 0xffffffu) | 0x1000000u;
    ((uint8_t *)a)[0x149] = 3;
    if (magic != 1 && *ch_i(a, 0xe0) == 0) {
        if (a->unk_744) goto drop;
        if (!a->combo && !a->unk_728) {
            if (a->on_ground) {
                if (a->dash && ch->id != 0x112) {
                    a->heading = a->dash_yaw;
                    chan_motion(ch, 0x112, 0);
                    a->walk_t = 60.0f;
                    a->nudge = 13;
                    const float t = xf32((long double)a->heading - *g_ypl.view_yaw);
                    a->move_v[0] = xf32(x87_fcos(t) * 0x1.99999ap-4 + a->move_v[0]);
                    chain = 0;
                    a->move_v[2] = xf32(x87_fsin(t) * 0x1.99999ap-4 + a->move_v[2]);
                    goto done;
                }
            } else if (!a->under) {
                if (!(-0x1.4f8b58p-17f >= a->vel[1]) || a->unk_738) { /* test 1 jne */
                    if (!in->dir) {
                        chan_motion(ch, 0x109, 0);
                        chain = 0;
                        goto done;
                    }
                    a->unk_724 = 1;
                } else if (ch->id == 3) {
                    chan_motion(ch, 0x10b, 0);
                    a->unk_677 = 1;
                    chain = 0;
                    if (*g_ypl.boosts & 1) {
                        void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
                        gxx *x = o ? xx_new(o) : 0;
                        if (x) {
                            x->sub = 35;
                            ++*g_ypl.xx35_n;
                            *(gplayer **)(void *)x->u.raw = a;
                        }
                    }
                    goto done;
                }
            }
        }
        {
            *g_ypl.combo_last = *g_ypl.combo;
            const uint32_t n = a->combo;
            const float f = fild_u32(n);
            a->lunge_t = 4;
            a->lunge = xf32(0x1.051eb8p-3 - (long double)f * 0x1.a36e2ep-14);
            const int32_t lv = g_ps->unk_13b4;
            if (a->unk_724) {
                if (n == 0) a->vy = xf32((long double)a->vy + 0x1.89374cp-9);
                else if (n == 1) a->vy = xf32((long double)f * 0x1.333334p-5 * f * f + a->vy);
                else if (n == 2) a->vy = xf32((long double)f * 0x1.c28f5cp-6 * f * f + a->vy);
                if (n && !in->dir) {
                    chan_motion(ch, air_end[lv], 0);
                    a->unk_677 = 1;
                    chain = 0;
                } else chan_motion(ch, g_ypl.combo_tab[4][n], 0);
            } else chan_motion(ch, g_ypl.combo_tab[lv][n], 0);
        }
    } else {
        if (!a->unk_744 && !g_ypl.cfg[1] && *ch_i(a, 0xe0)) goto drop;
        const uint8_t full = *g_ypl.charge_lv == 2;
        const uint32_t k = (uint32_t)*acc2() - SWORD0;
        int32_t i = 0;
        if (k <= 5) {
            static const uint8_t el[3] = { 1, 0, 2 };
            i = (int32_t)(k % 3);
            ((uint8_t *)a)[0x149] = el[i];
        }
        rumble_play(full ? 3 : 1);
        chan_motion(ch, mag[full][i], 0);
        *ch_i(a, 0xf0) = *g_ypl.charge_lv;
        *g_ypl.charge = 0.0f;
        *g_ypl.charge_lv = 0;
        const long double mp = g_ps->stats.mp;
        g_ps->stats.mp = xf32(mp - fild_u32((uint32_t)a->mp_cost));
        hp_hud();
        g_ps->dirty |= 4u;
        chain = 0;
    }
done:
    if (magic) chain = 0;
    a->atk_add = 0.0f;
    a->unk_13c = 1.0f;
    if (chain) {
        if (a->combo) mot_start(ch, a, 1);
        a->combo++;
        if (a->combo >= (a->unk_724 ? 3u : chain_n[g_ps->unk_13b4])) a->combo = 0;
        req_clear(a);
        return;
    }
drop:
    a->combo = 0;
    req_clear(a);
}

static uint8_t held_dir(const ginput *in) { return in->dir != 0 || 0.25f <= in->mag; }   /* the stick past a quarter (fcomp test 41h) */

/* the double tap of a direction that starts a run (0x4362dc's head; its table 0x437c1c) */
static void run_tap(gplayer *a, const ginput *in)
{
    int32_t *run = ch_i(a, 0xe4);
    if (*run) {
        if (in->dir && !(0.25f > in->mag)) return;
        a->run_t = 0;
        a->run_st = 0;
        if (a->ai_flags & 5) return;
        *run = 0;
        *g_ypl.auto_run = 0;
        return;
    }
    switch (a->run_st) {
    case 0:
        if (!in->dir || 0.25f > in->mag) a->run_st = 1;
        break;
    case 1:
        if (!held_dir(in)) break;
        a->run_st = 2;
        a->run_ang = in->angle;
        break;
    case 2:
        a->run_t++;
        if (!in->dir || 0.25f > in->mag) {
            a->run_t = 0;
            a->run_st = 3;
        } else if (a->run_t > 12) {
            a->run_t = 0;
            a->run_st = 0;
        }
        break;
    case 3:
        a->run_t++;
        if (held_dir(in)) {
            if (!(__builtin_fabsf(xf32(ang_delta(a->run_ang, in->angle))) < 0x1.1f3b3ap+1f)) break;
            a->run_t = 0;
            a->run_st = 4;
            *run = 1;
            *g_ypl.auto_run = 1;
        } else if (a->run_t > 12) {
            a->run_t = 0;
            a->run_st = 0;
        }
        break;
    }
}

/* the double tap of a direction, or the mouse's button, that arms the dash attack */
static void dash_tap(gplayer *a, const ginput *in, const ginput *prev)
{
    a->dash = 0;
    if (g_gactpl.cursor->mouse == 1) {
        if (a->dash_st == 4) {
            a->dash_t++;
            a->dash = 1;
            if (a->dash_t > 12) a->dash_st = 0;
        } else a->dash_t = 0;
        if (in->pressed & 0x800) {
            a->dash = 1;
            a->dash_yaw = g_gactpl.cursor->angle;
            a->dash_st = 4;
            a->dash_t = 0;
        }
        return;
    }
    float v = xf32((long double)a->yaw + *g_ypl.view_yaw);
    if (*g_ypl.status & 0x10) v = xf32((long double)v - HALF_PI_F);
    if (a->spr.id == 3) {
        a->dash_st = 0;
        a->dash_t = 0;
    } else if (a->dash_st == 0) {
        a->dash_t = 0;
        if (in->dir && !prev->dir && __builtin_fabsf(xf32(ang_delta(v, in->angle))) < 0x1.1f3b3ap+1f) {
            a->dash_st = 1;
            a->dash_yaw = in->angle;
        }
    } else if (a->dash_st == 1) {
        if (++a->dash_t > 10) {
            a->dash_t = 0;
            a->dash_st = 0;
        }
        if (!in->dir) {
            a->dash_st++;
            a->dash_t = 0;
        }
    } else if (a->dash_st == 2) {
        const uint32_t t = ++a->dash_t;
        a->dash = 1;
        if (in->dir || t > 12) {
            a->dash_st = 0;
            a->dash_t = 0;
        }
    }
}

static const int16_t s_cost[4] = { 300, 900, 600, 0 };                /* 0x55a270 a bracelet's MP */
YSF_TABLE(0x55a268, const int16_t, s_lv_mp, [8]) = { 2, 4, 6, 8, 300, 900, 600, 0 };   /* 0x55a268 by its level */
static uint8_t mp_left(int32_t cost) { return (long double)g_ps->stats.mp - cost >= 0.0L; }   /* fsubp; fcomp 0: test 1 jne */
static void heal_60th(const gplayer *a)
{
    hp_add(xf32((long double)a->stats.max_hp / 60.0));
    hp_hud();
    g_ps->dirty |= 4u;
}

/* the tick's part while nobody is busy: the hits' chain, the healing, the invulnerability, the MP's return, the gauge, the cheats */
static void state_tick(gplayer *a, int32_t locked)
{
    if (*g_ypl.combo_t && --*g_ypl.combo_t == 0) *g_ypl.combo = 0;
    if (!g_ps->unk_1394 && (*eq_flags() & 0x400)) {
        if (a->moving || a->spr.id != 2) a->regen_t = 0;
        else {
            const uint32_t n = ++a->regen_t;
            if (n > 300 && n % 24u == 0 && 1.0f <= g_ps->stats.hp) heal_60th(a);
        }
    }
    if (locked && g_ps->stats.max_hp > g_ps->stats.hp && 1.0f <= g_ps->stats.hp) heal_60th(a);
    const int32_t m = a->spr.id;
    if (m != 4 && m != 11 && m != 9 && a->no_hit) a->no_hit--;
    const float tr = *g_ypl.mp_trail, mp = g_ps->stats.mp;
    if (mp == tr) {
        if (g_ps->stats.max_mp > tr) {                                /* test 41h jne */
            const int32_t k = s_lv_mp[ypl_magic_lv()];
            if (*g_ypl.boosts & 0x10) g_ps->stats.mp = xf32(((long double)x87_rt((float)k) + 5.0) * g_ps->bonus[1] + tr);
            else g_ps->stats.mp = xf32((long double)x87_rt((float)k) + 5.0 + tr);
            hp_hud();
            g_ps->dirty |= 4u;
        }
    } else if (mp > tr) *g_ypl.mp_trail = mp;
    else *g_ypl.mp_trail = xf32(tr - ((long double)x87_rt((float)s_lv_mp[ypl_magic_lv()]) + 8.0));
    a->unk_73c++;
    ypl_gauge_add(xf32((1.0L - (long double)a->stats.hp / a->stats.max_hp) * 50.0 + 1.0L));
    if (!g_ypl.cleared[1] || g_ypl.cleared[0] != 3 || g_ps->ta_on) return;
    uint8_t *ch = g_ypl.cheats;
    if (ch[0] == 1) {
        const uint32_t lv = (uint32_t)g_ps->stats.level;
        ch[0] = 0;
        if (lv < 60) {
            pl_level_set(lv + 1);
            g_ypl_calls.ach_level(g_ps->stats.level);
        }
        *g_ypl.cheated = 1;
    }
    if (ch[1] == 1) {
        ch[1] = 0;
        gold_add(10000);
        *g_ypl.cheated = 1;
    }
    if (ch[2] == 1) {
        ch[2] = 0;
        emel_add(1000);
        *g_ypl.cheated = 1;
    }
    if (ch[3] == 1) {
        ch[3] = 0;
        void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
        gxx *x = o ? xx_new(o) : 0;
        if (x) g_ypl_calls.pickup(x, 12, 0.0f, 0.0f, 0.0f);
        *g_ypl.cheated = 1;
    }
}

/* the queue takes an attack as the motion allows (unk_b8), or waits for its re-arm (unk_b9) */
static void req_queue(gplayer *a, int32_t magic)
{
    if (!a->atk_rearm && a->spr.unk_b8) {
        a->atk_req = 1;
        a->unk_744 = magic;
    } else if (a->spr.unk_b9) {
        a->atk_req = 0;
        a->atk_rearm = 1;
    }
    a->unk_675 = 0;
}

/* the motions that keep the run's full factor in the air */
static uint8_t run_full(int32_t m) { return m == 0x109 || (m >= 0x10c && m <= 0x111); }

/* YSF_00435e80 (Ys VI 0x450ad0 pl_state): the player's controller. Against Ys VI's: a bracelet instead of a sword, its magic charged and let go,
 * the double jump (pstate.unk_13b0: +0x734, +0x738), the run by a double tap (the channel's +0xE4), the boost, the MP's return, no lunge's hold,
 * no items */
void ypl_state(gplayer *a, float ang, int32_t wheel, int32_t mouse, int32_t k)
{
    static const uint16_t mode_mot[4] = { 2, 0, 1, 3 };               /* 0x55be5c */
    const uint8_t kb = (uint8_t)k;
    pstate *ps = g_ps;
    gchan *ch = &a->spr;
    int32_t *const run = ch_i(a, 0xe4);
    int32_t mode = 0, sel = 0;
    const int32_t locked = ps->sword == -1 ? 1 : no_boost();
    const uint8_t spd = ch->speed != 0.0f;                            /* test 44h jp (NaN: 1) */
    const uint8_t b7 = ch->unk_b7;
    uint8_t atk = 1, fell = 0;
    if (!ch->unk_b4) {
        atk = 0;
        a->walk_t = 0.0f;
    }
    uint8_t jump = ch->can_jump;
    if (a->look) {
        atk = 0;
        a->walk_t = 0.0f;
        jump = 0;
    }
    if (locked) {
        atk = 0;
        ypl_boosts_end();
        *g_ypl.charge = 0.0f;
        *g_ypl.charge_lv = 0;
    }

    if (a->kind == 13) {
        if (ps->unk_13f8 > 0) {
            const uint8_t au = *g_ypl.auto_run;
            if ((au && !*run) || g_ypl.cfg[2]) {
                if (au) *g_ypl.auto_run = 0;
                a->run_st = 4;
                *run = 1;
            }
        }
        const int32_t nx = a->unk_5bc;
        if (nx != -1 && (ch->unk_b4 || atk || (a->atk_req && ch->unk_b6))) {
            if ((nx >= SWORD0 && nx <= SWORD0 + 2) || nx == 0x4d) {
                *acc2() = nx == 0x4d ? NO_SWORD : nx;
                ps->dirty |= 0x20u;
                *g_ypl.charge = 0.0f;
                *g_ypl.charge_lv = 0;
                a->combo = 0;
                req_clear(a);
                gs_play(10, 0x400);
                a->unk_6c4 = 0.0f;
                a->unk_6b8 = 0;
            }
            a->unk_5bc = -1;
        }
        ypl_skin(a);
    }

    if (jump && (a->ai_req & 2) && (a->unk_478 == 3 || !a->on_ground)) {
        jump = 0;
        fell = 1;
        if (a->under) jump = a->vy <= 0x1.99999ap-5;                  /* test 41h jp (NaN: 0) */
        else if (a->mot_class != 2 && ps->unk_13b0 && !a->unk_734 && !a->unk_738 && !locked) {   /* the double jump */
            if (0x1.333334p-3f >= a->vy) {                            /* test 1 jne */
                fell = 0;
                a->unk_734 = 1;
                a->unk_738 = 6;
                jump = 1;
            }
        } else if (!a->on_ground && act_near_ground(a)) jump = 1;
    }

    if (!kb) {
        const int32_t idx = *g_gactpl.in_idx;
        const ginput *in = &g_gactpl.in_slots[idx];
        if (ps->unk_13f8 > 0 && g_ypl.cfg[0]) run_tap(a, in);
        dash_tap(a, in, g_gactpl.in_slots + (1 - idx));
    }

    float scale = 1.0f;                                               /* the walk to a point */
    if (a->unk_448 != 0.0f) {
        scale = a->unk_44c;
        const float dx = xf32((long double)a->walk_to[0] - a->pos[0]);
        const float dz = xf32((long double)a->walk_to[1] - a->pos[2]);
        if (!(a->unk_448 >= (long double)dz * dz + (long double)dx * dx)) a->heading = xf32(crt_atan2(dz, dx));
        else {
            a->heading = a->yaw;
            a->unk_448 = 0.0f;
        }
        a->ai_flags |= 0x20u;
        a->unk_5ac = 1.0f;
        ang = a->heading;
        a->moving = 1;
        if (a->flags16c & 0x20) a->ai_flags &= ~0x20u;
    }
    a->unk_58e = 0;
    if (a->moving) {
        a->unk_58e = *g_ypl.run_mag <= a->unk_5ac;                    /* test 41h jp */
        if (a->ai_flags & 0x20) a->unk_58e = 0;
        mode = sel = (a->unk_58e != 0) + 1;
    }
    if (!a->on_ground && !ch->unk_ba) sel = 3;
    if (b7 && (uint8_t)mouse) {
        a->heading = ang;
        if (__builtin_fabsf(xf32(ang_delta(xf32((long double)ang - *g_ypl.view_yaw), a->yaw))) > 0x1.921fb6p-2) sel = (a->unk_58e != 0) + 1;
    }
    a->mot_class = (uint32_t)ch->id < 0x100 ? 0 : g_ypl.mot_class[ch->id];
    if (kb) {
        if (a->ai_req & 1) chan_motion(ch, 7, 0);
        goto jump_part;
    }

    ypl_status();
    ypl_boost_tick(0);
    if (*g_ypl.env_on) {
        int32_t e = *g_ypl.env_map;
        if (a->under) e = 22;
        else if (busy() && (*g_ypl.status & 0x30)) e = 25;
        if (*g_ypl.env_cur != e) {
            *g_ypl.env_cur = e;
            const struct { int32_t set; float scale; } p = { e, 1.0f };
            if (*(const int32_t *)(const void *)(g_ypl.snd_dev + 4)) eaxl_env((void *)g_ypl.snd_dev, (const void *)&p);
        }
    }
    {
        int32_t wh = wheel;
        if (a->sw_wait) {
            wh = 0;
            a->sw_wait--;
        }
        if (*g_ypl.status & 8) a->unk_58e = 0;
        if ((*g_ypl.status & 0x10) && a->unk_448 == 0.0f) ang = xf32((long double)ang + PI_F);
        if (a->ai_req & 1) {
            const uint8_t t = pl_talk(a);
            if (busy()) ang = a->heading;
            if (t) {
                jump = 0;
                a->walk_t = 0.0f;
                atk = 0;
                a->combo = 0;
                req_clear(a);
                goto tick;
            }
        }
        if ((a->ai_req & 0x7c0) | (uint32_t)wh) ypl_sword_pick(a, wh);
    }
    if ((a->ai_req & 8) && !locked && !busy() && !ps->unk_1358 && *g_ypl.gauge == 30000.0f) {   /* the boost */
        at_static(g_ypl.bo_guard, 1, g_ypl.bo_at, 0.0f, -0.5f);
        fx_held(*g_ypl.player, 0x183, g_ypl.bo_at, 0, 0);
        ypl_boost_add(0x20, 1.0f);
    }
    if ((a->ai_req & 4) && ypl_magic_kind() != 3 && (long double)ps->stats.mp - fild_u32((uint32_t)a->mp_cost) >= 0.0L) req_queue(a, 1);
    if ((a->ai_req & 1) && !locked) {
        if (atk) {
            a->combo = 0;
            a->unk_675 = 0;
            a->atk_req = 1;
            a->unk_744 = 0;
            a->atk_rearm = 0;
        } else req_queue(a, 0);
    }
    if (!(a->ai_flags & 5)) {                                         /* the magic let go */
        if (ch->id != 9 && ch->id != 5 && *g_ypl.charge_lv > 0 && !locked && !busy()) {
            a->no_hit = 3;
            a->mp_cost = s_cost[ypl_magic_kind()];
            ypl_attack(a, 1);
            jump = 0;
            a->walk_t = 0.0f;
            atk = 0;
            if (b7 && mode) a->heading = ang;
            req_clear(a);
        }
        ypl_magic(-9999.0f, 0, 0);
        if (a->run_st != 4) {
            *run = 0;
            *g_ypl.auto_run = 0;
        }
    } else {
        if (mp_left(s_cost[ypl_magic_kind()]) && !locked) {
            const int32_t w = *acc2(), c = a->mot_class;
            if (busy()) ypl_magic(-9999.0f, 0, 0);
            else if (w != -1 && w != NO_SWORD && c != 5 && c != 3 && c != 2) {
                if (a->ai_flags & 4) ypl_magic(25.0f, 0, 1);
                else if (g_ypl.cfg[1]) ypl_magic(25.0f, 0, 0);
            }
        }
        if (ps->unk_13f8 > 0) *run = 1;
    }
tick:
    if (!busy()) state_tick(a, locked);
    if (a->lunge_t && --a->lunge_t == 0) {
        const float t = xf32((long double)a->heading - *g_ypl.view_yaw);
        a->move_v[0] = xf32(x87_fcos(t) * a->lunge);
        a->move_v[2] = xf32(x87_fsin(t) * a->lunge);
    }
    if (a->unk_738) a->unk_738--;
    *ch_i(a, 0xe8) = a->unk_734;
    if (ps->unk_13b4 > 3) ps->unk_13b4 = 3;
    *ch_i(a, 0xec) = mp_left(s_cost[ypl_magic_kind()]);
    a->mp_cost2 = s_cost[ypl_magic_kind()];
    if (a->atk_req && (atk || ch->unk_b6 || *ch_i(a, 0xe0))) {
        ypl_attack(a, 0);
        a->walk_t = 0.0f;
        atk = 0;
        if (mode) {
            a->heading = ang;
            a->yaw = xf32((long double)ang - *g_ypl.view_yaw);
        }
    }

jump_part:
    if (!a->dash && jump && (a->ai_req & 2)) {
        if (!fell) {
            a->jump_wait = (uint32_t)mot_frames(ch, 3, 0, 0) + 1u;
            a->unk_480 = 0;
        } else {
            a->jump_wait = 0;
            a->unk_480 = 1;
        }
        a->walk_t = 0.0f;
        atk = 0;
        sel = 3;
        if (!a->under && ps->unk_13b0 && a->unk_734 == 1 && !locked) a->unk_734++;
        a->unk_478 = 3;                                               /* (−1 first, under water or in the second jump) */
        chan_motion(ch, 3, 0);
        *ch_i(a, 0xf4) = 1;
        if (ch->id == 0x10a) ch->unk_f8 = 1;
    }
    int32_t m0 = mode_mot[sel];
    if (m0 == 1 && *run) m0 = 0x10a;
    ch->unk_7c = m0;
    ch->unk_80 = mode_mot[mode];
    if (spd && a->unk_478 != sel) a->unk_478 = sel;
    if (((uint32_t)ch->id <= 2 || ch->id == 0x10a) && m0 != ch->id) chan_motion(ch, m0, 0);
    if (a->jump_wait && --a->jump_wait == 0) {
        const float v = a->jump_v;
        a->vy = v;
        if (!kb && (*g_ypl.status & 8)) a->vy = xf32((long double)v * 0x1.555554p-1);
        a->vy_prev = a->vy;
        a->pos[1] = xf32((long double)a->vy + a->pos[1]);
        a->unk_480 = 1;
        if (!a->wading && !a->under && !a->unk_734) a->unk_494 |= 1u;
    }
    if (ch->id == 3 && a->unk_480 <= 3) {
        switch (a->unk_480) {
        case 1:
            mot_start(ch, a, 1);
            ch->unk_a4 = 2;
            if (0x1.47ae14p-7f < a->vy) break;                        /* test 5 jnp (NaN: falls) */
            a->unk_480 = 2;
            mot_start(ch, a, 2);
            /* fall through */
        case 2:
            ch->unk_a4 = 3;
            if (a->on_ground) {
                a->unk_480 = 3;
                mot_start(ch, a, 3);
                ch->unk_a4 = -1;
            }
            break;
        default:
            ch->unk_a4 = -1;
            break;
        }
    }
    mot_step(ch, a);

    const float ovx = a->vel[0], ovz = a->vel[2];
    a->vel[0] = 0.0f;
    a->vel[2] = 0.0f;
    float vscale = 1.0f, accel = 0x1.147ae2p-3f;
    if (a->nudge) {
        vscale = 0.75f;
        accel = 0x1.147ae2p-4f;
    }
    const uint8_t gnd = a->on_ground;
    if (!gnd) accel = xf32(x87_rt(accel) * 0x1.333334p-2);
    float blend = 1.0f, vx_t = 0.0f, vz_t = 0.0f;
    uint8_t wet = 0, walk = 1;
    if (*g_ypl.flash) a->ground_kind = 10;
    if (a->ground_kind == 10 && (!(*eq_flags() & 0x4000) || busy())) {
        blend = 0x1.666666p-2f;
        wet = 1;
        a->flash_in = 60;
    } else if (a->ground_kind != 10 && a->flash_in) {
        a->flash_in--;
        wet = 1;
    } else if (gnd && !spd) walk = 0;
    if (walk) {
        if (mode) {
            const float t = xf32((long double)ang - *g_ypl.view_yaw);
            const float sp = xf32((long double)a->speed * scale * ch->speed);
            a->push_k = sp;
            if (a->unk_58e) {
                if (*run && (ch->id == 0x10a || ch->id == 3)) a->push_k = xf32((long double)a->knock_k * 0x1.466666p+0 * sp);
                else if (atk || locked || gnd || run_full(ch->id)) a->push_k = xf32((long double)sp * a->knock_k);
                else a->push_k = xf32((long double)a->knock_k * 0x1.333334p-1 * sp);
            }
            vx_t = xf32(x87_fcos(t) * a->push_k);
            vz_t = xf32(x87_fsin(t) * a->push_k);
            if (!a->on_ground) blend = 0x1.eb851ep-4f;
            a->walk_t = xf32((long double)a->walk_t + 1.0L);
        } else {
            a->walk_t = 0.0f;
            if (!gnd) blend = 0x1.99999ap-5f;
        }
        if (blend == 1.0f) {
            a->move_x = vx_t;
            a->move_z = vz_t;
        } else {
            const float nb = xf32(1.0L - x87_rt(blend));
            const float x = xf32((long double)vx_t * blend + (long double)nb * a->move_x);
            a->move_x = x;
            const float z = xf32((long double)vz_t * blend + (long double)a->move_z * nb);
            a->move_z = z;
            if (0x1.47ae14p-8f > __builtin_fabsf(x) && __builtin_fabsf(z) < 0x1.47ae14p-8f) {
                a->move_x = 0.0f;
                a->move_z = 0.0f;
            }
        }
        a->vel[0] = xf32((long double)vscale * a->move_x);
        a->vel[2] = xf32((long double)vscale * a->move_z);
    }

    float p[3];
    for (int i = 0; i < 3; i++) p[i] = xf32((long double)a->push_v[i] + a->move_v[i]);
    const float l = xf32(((long double)p[0] * p[0] + (long double)p[1] * p[1]) + (long double)p[2] * p[2]);
    if (l > 0x1.096bbap-3f) {
        const float q = xf32((long double)inv_sqrt(l) * 0x1.70a3d8p-2);
        for (int i = 0; i < 3; i++) p[i] = xf32((long double)p[i] * q);
    }
    const uint8_t stop = !a->nudge && l < 0x1.d7dbf4p-13, land = a->on_ground;
    if (land && l >= 0x1.8c7e28p-7f) a->unk_494 |= 1u;
    float f, g;
    if (!land) {
        f = a->hurt_t ? xf32((1.0L - (long double)accel) * 0x1.e66666p-1) : xf32(1.0L - (long double)accel);
        g = xf32((1.0L - (long double)accel * 5.0) * 0x1.b33334p-1);
    } else {
        f = xf32(1.0L - (long double)accel);
        g = xf32(1.0L - (long double)accel * 5.0);
    }
    for (int i = 0; i < 3; i++) a->move_v[i] = xf32((long double)f * a->move_v[i]);
    for (int i = 0; i < 3; i++) a->push_v[i] = xf32((long double)g * a->push_v[i]);
    if (!(a->flags16c & 0x40))
        for (int i = 0; i < 3; i++) a->vel[i] = xf32((long double)p[i] + a->vel[i]);
    if (a->hurt_t) a->hurt_t--;
    if (wet) {
        const float x = xf32((long double)ovx * 0x1.e66666p-1 + (long double)a->vel[0] * 0x1.99999ap-5);
        a->move_x = x;
        const float z = xf32((long double)ovz * 0x1.e66666p-1 + (long double)a->vel[2] * 0x1.99999ap-5);
        a->move_z = z;
        a->vel[2] = z;
        a->vel[0] = x;
    }
    if (!a->on_ground && (ch->id == 0x10d || ch->id == 0x110) && a->vy <= 0x1.99999ap-5) {   /* an attack in the air falls slower */
        if (0.0f > a->vy) a->vy = xf32((long double)a->vy * 0x1.e66666p-1);
        a->vy = xf32((long double)a->vy + 0x1.eb851ep-7);
    }
    if (stop) {
        memset(a->move_v, 0, 12);
        memset(a->push_v, 0, 12);
    }

    if (b7 && mode) a->heading = ang;
    float tgt = a->heading;
    if (a->look == 0) {
        if (a == *g_ypl.player) tgt = xf32((long double)tgt - *g_ypl.view_yaw);
    } else if (a->look == 3) tgt = a->look_yaw;
    else {
        const gobj *o = a->look_obj;
        if (o) {
            a->look_at[0] = o->pos[0];
            a->look_at[1] = o->pos[2];
        }
        const float dz = xf32((long double)a->look_at[1] - a->pos[2]);
        const float dx = xf32((long double)a->look_at[0] - a->pos[0]);
        tgt = xf32(crt_atan2(dz, dx));
    }
    if (tgt != a->yaw) a->yaw = ang_toward(a->unk_58e ? 0x1.666666p-2f : 0x1.70a3d8p-3f, a->yaw, tgt, 1);
    act_rot_y(a, a->yaw);
}
