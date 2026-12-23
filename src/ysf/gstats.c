/* ysf/gstats.c — see ysf/gstats.h. x87: every retail `fstp dword` forced (f32). */
#include "ysf/gstats.h"
#include "fild.h"
#include <math.h>
#include <string.h>
#include "crt.h"
#include "gai.h"
#include "genemy_c.h"
#include "gobj.h"
#include "gscr_actor.h"
#include "gsound.h"
#include "gwnddemo.h"
#include "nnk.h"
#include "gmath.h"

ygstats_refs g_ygstats;
ygstats_calls g_ygstats_calls;
pstate *g_ps;
pitem *g_ps_items;
ps_update_refs g_ps_update;

static inline float f32(long double x) { volatile float v = (float)x; return v; }
static inline long double u2ld(uint32_t v) { return fild_u32(v); }

/* YSF_00413e70: the new game's state — the game block zeroed, then its fields; the player at the curve's level (0x4140a0), every item's
 * level 0 (the stats rebuilt after each), HP and MP full; the checkpoint = the block, its next map the title's, enciphered */
void ygame_reset(void)
{
    const ygstats_refs *g = &g_ygstats;
    pstate *ps = g_ps;
    memset(g->block, 0, YG_BLOCK);
    ps->unk_f4 = 1;
    ps->difficulty = g->clear_rank[3];
    ps->cleared = g->clear_rank[0];
    *g->unk_57d4d2 = 0;
    if (g->modes[0] == 1) ps->rush = 1;
    if (g->modes[1] == 1) ps->half = 1;
    if (g->modes[2] == 1) ps->unk_144c = 1;
    memset(ps->count, 0xff, sizeof ps->count);
    ps->nacc = 1;
    ps->unk_288 = 1;
    ps->unk_137c = 0;
    ps->count[0] = 1;
    ps->count[12] = 1;
    ps->count[6] = 1;
    ps->sword = 0;
    ps->armor = 12;
    ps->shield = 6;
    ps->count[77] = 1;
    if (g->modes[3] == 1) {
        ps->ta_on = 1;
        ps->stage_n = (int8_t)g->modes[5];
        if (ps->stage_n == 0) ps->stage_n = 1;
        memcpy(g->block + 0xd0, "timeattack_init", 16);                /* .rdata 0x55aa1c */
    }
    const int32_t level = (int8_t)g_ps_update.curve->unk_00[0];        /* movsx */
    *g->hud_alpha = 0.0f;
    *g->ta_now = 0;
    *g->ta_split = 0;
    ps->stats.hp = 1.0f;
    for (int i = 0; i < 3; i++) ps->equip.acc[i] = -1;
    *g->hud_color = 0xffffff;
    ps->unk_1358 = 0;
    ps->unk_13f8 = 0;
    ps->unk_13b0 = 0;
    ps->unk_13b4 = 3;
    ps->unk_116c[0] = ps->unk_116c[1] = ps->unk_116c[2] = 1;
    pl_level_set((uint32_t)level);
    for (int i = 0; i < 18; i++) {
        ps->equip.lv[i] = 0;
        ps->dirty |= 0x10;
        ps_update();
    }
    ps->dirty = 0x75;
    ps_update();
    ps->stats.hp = ps->stats.max_hp;
    ps->stats.mp = ps->stats.max_mp;
    ((uint8_t *)&ps->stats)[0x39] = 0xff;
    memcpy(g->ckpt, g->block, YG_BLOCK);
    memcpy(g->ckpt + 0x124, g->title_map, 4);
    nnk_encrypt(0xfd39af0au, g->ckpt, g->ckpt + YG_BLOCK);
}

/* YSF_00414170 (Ys VI 0x42e760): the time attack unlocked — a difficulty cleared, one of three more marks, or any of six achievements got */
uint8_t ta_unlocked(void)
{
    const ygstats_refs *g = &g_ygstats;
    if (g->clear_rank[0] >= 1 || g->clear_rank[2] >= 1 || g->clear_rank[1] >= 1 || *(const uint32_t *)g->ach_any >= 1) return 1;
    uint8_t got;
    for (int i = 0; i < 6; i++) {
        got = 0;
        g_ygstats_calls.ach_get(g->ach[i], &got);
        if (got) return 1;
    }
    return 0;
}

/* a stat from its curve (genemy_c.c stat_curve) with retail's __CIpow */
static long double ci_pow(long double x, long double y)
{
    long double r;
    __asm__ volatile("call *%1" : "=t"(r) : "r"(g_ygstats.ci_pow), "0"(y), "u"(x) : "st(1)", "eax", "ecx", "edx", "cc", "memory");
    return r;
}
static float scale20(float k)
{
    const float e = f32(((long double)k - 50.0) / 20.0);
    return f32(ci_pow(2.0L, e));
}
static float stat_curve(float k, const float *c, float t)
{
    const float p = scale20(k);
    const float m = f32(((long double)c[1] - c[0]) * t + c[0]);
    const float q = f32((long double)p * m);
    return f32(floor(q));
}

/* the same five from the curves alone (inlined in 0x4d6690 only): max HP, STR, DEF, Exp, gold */
void enemy_sheet(const void *rec, float *out)
{
    const gestat_rec *r = (const gestat_rec *)rec;
    const gestat_curve *cv = (const gestat_curve *)(const void *)((const uint8_t *)g_ps_update.curve + 0x20);
    const uint32_t lv = r->level;
    const float t = f32(x87_rt(u2ld(lv - 1)) / 59.0);
    out[0] = stat_curve(r->hp_k, cv->hp, t);
    out[1] = stat_curve(r->str_k, cv->str, t);
    out[2] = stat_curve(r->def_k, cv->def, t);
    out[3] = stat_curve(r->exp_k, cv->exp, t);
    volatile double g;                                                 /* fstp qword */
    if (lv > 30u) g = (double)u2ld(lv * 10u - 200u);
    else g = (double)((long double)f32(ci_pow(5.0L, u2ld(lv / 15u))) * 4.0);
    const float pg = scale20(r->gold_k), gf = f32(g), q = f32((long double)pg * gf);
    out[4] = f32(floor(q));
}

/* YSF_004142e0 (ESI a, EAX rec, stack level; Ys VI 0x42f5e0): an enemy's stats from record rec (above 83: rec − 82) and level (0: the record's),
 * unless flags170 has bit 2 — Ys VI's curves, resistances and gold; then by k = rec + 14: records 57..59, 64, 65, 66 (by unk_1398), 68 moved
 * (65, 66, 68: a fixed max HP); a difficulty: max HP × its factor (record 48 STR, DEF + 5 with unk_1394); in a rush the common ones STR, DEF
 * − 10, the bosses (57..68) by kind and, outside a time attack, by the tries; `half` max HP × 0.75. HP = max HP */
void enemy_stats(gplayer *a, uint32_t rec, uint32_t level)
{
    if (a->flags170 & 4) return;
    const pstate *ps = g_ps;
    const uint32_t ri = rec > 0x53 ? rec - 0x52 : rec;
    const gestat_rec *r = (const gestat_rec *)(const void *)((const uint8_t *)*g_gai.recs + ri * 0x108u);
    const gestat_curve *cv = (const gestat_curve *)(const void *)((const uint8_t *)g_ps_update.curve + 0x20);
    pstats *s = &a->stats;
    const uint32_t lv = level ? level : r->level;
    const int32_t k = (int32_t)(rec + 14);
    s->level = (int32_t)lv;
    s->unk_10 = f32((long double)r->atk_mul * u2ld(lv) + r->atk_add);
    const float t = f32(x87_rt(u2ld(lv - 1)) / 59.0);
    s->max_hp = stat_curve(r->hp_k, cv->hp, t);
    s->str = stat_curve(r->str_k, cv->str, t);
    s->def = stat_curve(r->def_k, cv->def, t);
    s->exp = stat_curve(r->exp_k, cv->exp, t);
    volatile double g;                                                 /* fstp qword */
    if (lv > 30u) g = (double)u2ld(lv * 10u - 200u);
    else {
        const float p5 = f32(ci_pow(5.0L, u2ld(lv / 15u)));
        g = (double)((long double)p5 * 4.0);
    }
    const float pg = scale20(r->gold_k);
    const float gf = f32(g);
    const float q = f32((long double)pg * gf);
    s->gold = crt_ftol(f32(floor(q)));
    memcpy(s->unk_18, r->res, 16);
    ((uint8_t *)&s->unk_30)[0] = r->b4f;
    switch (k) {
    case 71: case 72: case 73:
        s->def = f32((long double)s->def - 3.0);
        break;
    case 78:
        s->str = f32((long double)s->str - 1.0);
        break;
    case 79:
        s->max_hp = 3300.0f;
        s->def = f32((long double)s->def - 5.0);
        break;
    case 80:
        if (ps->unk_1398 <= 1) {
            s->max_hp = 700.0f;
            s->str = f32((long double)s->str + 3.0);
            s->def = f32((long double)s->def + 4.0);
        } else {
            s->max_hp = 3500.0f;
            s->def = f32((long double)s->def - 5.0);
        }
        break;
    case 82:
        s->max_hp = 4000.0f;
        s->str = f32((long double)s->str - 2.0);
        s->def = f32((long double)s->def - 5.0);
        break;
    default:
        break;
    }
    if (ps->difficulty > 0) {
        if (ps->unk_1394 != 0 && k == 62) {
            s->def = f32((long double)s->def + 5.0);
            s->str = f32((long double)s->str + 5.0);
        }
        s->max_hp = f32((long double)g_ygstats.diff_k[ps->difficulty] * s->max_hp);
    }
    if (k < 71 || k > 82) {
        if (ps->rush != 0) {
            s->def = f32((long double)s->def - 10.0);
            s->str = f32((long double)s->str - 10.0);
        }
    } else if (ps->rush != 0) {
        switch (k) {
        case 75:
            s->def = f32((long double)s->def - 13.0);
            s->unk_18[0] = 0xbf000000u;                               /* −0.5 */
            break;
        case 76: case 77:
            s->def = f32((long double)s->def - 12.5);
            s->unk_18[0] = 0xbf000000u;                               /* 0x414842 joins 75's store */
            break;
        case 78:
            s->def = f32((long double)s->def - 9.0);
            break;
        case 80:
            if (ps->unk_1398 > 0) {
                s->str = f32((long double)s->str - 5.0);
                s->def = f32((long double)s->def - 5.0);
            }
            break;
        default:
            break;
        }
        if (ps->ta_on == 0) {
            if (ps->tries >= 50) {
                s->str = f32((long double)s->str - 10.0);
                s->def = f32((long double)s->def - 10.0);
            } else if (ps->tries >= 20) {
                s->str = f32((long double)s->str - 5.0);
                s->def = f32((long double)s->def - 5.0);
            }
        }
    }
    if (ps->half != 0) s->max_hp = f32((long double)s->max_hp * 0.75);
    s->hp = s->max_hp;
}

/* YSF_0042ba40 (stack k, ESI s; Ys VI 0x446af0): stats from record k (0x5945f8, 64 bytes: max HP, STR, DEF, unk_10, gold, the Exp's k, the
 * level); with a difficulty max HP × a factor, kinds 0, 4, 6 STR / DEF moved; `half` × 0.75; HP = max HP; the rest of s untouched */
void ystats_by_kind(int32_t k, pstats *s)
{
    const pstate *ps = g_ps;
    const float *r = (const float *)(const void *)(*g_ygstats.kind_recs + 64 * k);
    s->max_hp = r[0];
    s->str = r[1];
    s->def = r[2];
    s->unk_10 = r[3];
    const float p = scale20(r[5]);
    uint32_t level;
    memcpy(&level, &r[6], 4);
    const float t = f32(x87_rt(u2ld(level - 1u)) / 59.0);
    const float *e = (const float *)(const void *)((const uint8_t *)g_ps_update.curve + 0x40);
    const float m = f32(((long double)e[1] - e[0]) * t + e[0]);
    s->exp = f32(floor(f32((long double)p * m)));
    s->gold = crt_ftol(r[4]);
    s->level = (int32_t)level;
    const int32_t d = ps->difficulty;
    if (d > 0) {
        const float *f = g_ygstats.diff_k;
        if (k == 0) {
            s->str = f32((long double)s->str + 5.0);
            f = g_ygstats.diff_k0;
        }
        s->max_hp = f32((long double)f[d] * s->max_hp);
        if (k == 4) {
            s->str = f32((long double)s->str + 3.0);
            s->def = f32((long double)s->def - 1.0);
        } else if (k == 6)
            s->str = f32((long double)s->str + 5.0);
    }
    if (ps->half != 0) s->max_hp = f32((long double)s->max_hp * 0.75);
    s->hp = s->max_hp;
}

/* YSF_00414930 (EAX s, stack e, fx; Ys VI 0x42eca0): s = the base stats (everything else 0) with e's effects */
void ps_stats_with(pstats *s, const pequip *e, pequip_fx *fx)
{
    memset(s, 0, sizeof *s);
    s->max_hp = g_ps->base_max_hp;
    s->max_mp = g_ps->base_max_mp;
    s->str = g_ps->base_str;
    s->def = g_ps->base_def;
    s->unk_10 = g_ps->base_unk;
    ps_equip_fx(s, e, fx);
}

/* YSF_00414980 (stack s, EAX e, ESI fx; Ys VI 0x42e870): the worn sword's (twice its level), armor's and shield's (their level) power and the
 * accessories' flags into fx; then s: max HP at most 999, max MP at most 3000, STR / DEF / unk_10 plus the effects */
void ps_equip_fx(pstats *s, const pequip *e, pequip_fx *fx)
{
    memset(fx, 0, sizeof *fx);
    fx->unk0 = 1.0f;
    fx->mul[0] = fx->mul[1] = fx->mul[2] = fx->mul[3] = 1.0f;
    const int32_t sword = g_ps->sword, armor = g_ps->armor, shield = g_ps->shield;
    if (sword != -1) fx->str = f32(u2ld((uint32_t)e->lv[sword] * 2u) + g_ps_items[sword].power + fx->str);
    if (armor != -1) fx->def = f32(u2ld((uint32_t)e->lv[armor]) + g_ps_items[armor].power + fx->def);
    if (shield != -1) fx->def = f32(u2ld((uint32_t)e->lv[shield]) + g_ps_items[shield].power + fx->def);
    const int32_t *acc = (const int32_t *)(const void *)((const uint8_t *)e + __builtin_offsetof(pequip, acc));   /* nacc read on, unchecked */
    for (uint32_t i = 0; i < (uint32_t)g_ps->nacc; i++) {
        static const uint16_t bit[6] = { 0x100, 0x2000, 0x4000, 0x400, 0x8000, 0x1000 };
        const uint32_t id = (uint32_t)acc[i] - 18u;
        if (acc[i] != -1 && id <= 5u) fx->flags |= bit[id];
    }
    const float hp = f32(s->max_hp);
    s->max_hp = hp;
    if (hp > 999.0) s->max_hp = 999.0f;
    if (3000.0f < s->max_mp) s->max_mp = 3000.0f;
    s->str = f32((long double)fx->str + s->str);
    s->def = f32((long double)fx->def + s->def);
    s->unk_10 = f32((long double)fx->unk4 + s->unk_10);
}

/* the level-up: the popup "Level Up" over the player (effect 99 on the player's transform), the sound */
static void level_up(void)
{
    const ygstats_calls *c = &g_ygstats_calls;
    void *o = pool_alloc((gpool *)(void *)&g_gobj.pool[GP_POPUP], 0x2a0);
    if (o) o = c->popup_new(o);
    gplayer *p = *g_ps_update.player;
    if (o && p) {
        char text[32] = "Level Up";                                    /* .rdata 0x55aa34, the rest zeros */
        const int32_t under = p->under;
        float a[3] = { 1.0f, 1.0f, 1.0f }, b[3] = { 0.0f, 0.0f, 0.0f }, d[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x5582d4 */
        if (*g_ygstats.fx_cap > *g_ygstats.fx_n) {                     /* the effect's inlined making */
            uint8_t *fx = c->fx_alloc();
            if (fx) fx = c->fx_new(fx);
            if (fx) {
                *(float *)(void *)(fx + 0x184) = 0.0f;
                *(float *)(void *)(fx + 0x188) = 1.0f;
                fx[0x19b] = 0;
                *(uint32_t *)(void *)(fx + 0x180) = 0;
                fx[0x196] = 0xff;
                c->fx_place(fx, d, b, a);
                c->fx_start(fx, 0, 99, 0, under == 0 ? 11 : 9);
                float g[3] = { 1.0f, 1.0f, 1.0f }, f[3] = { 0.0f, 0.0f, 0.0f }, e[3] = { 0.0f, 0.0f, 0.0f };
                c->fx_attach(fx, (const uint8_t *)p + 0x20, e, f, g, 2);
            }
        }
        float *at = (float *)(void *)((uint8_t *)o + 0x50);            /* GoPopup's position */
        const float y = f32((long double)p->pos[1] + 0.5);
        at[0] = p->pos[0];
        at[1] = y;
        at[2] = p->pos[2];
        c->popup_set(o, text, 0xff00u, 0x1.4cccccp-1f);                /* .rdata 0x563c48 */
    }
    gs_play(5, 0x400);
}

static float lerp_floor(const float *lh, float u) { return f32(floor(f32(((long double)lh[1] - lh[0]) * u + lh[0]))); }

/* YSF_00414b10 (Ys VI 0x42ecf0): the level from the Exp — while it reaches the next level's, level up (to 60) with the popup —, the next
 * level's Exp and the current one's start (1, while alive); the base stats from the level (4: max HP keeps the HP's distance to it); the
 * stats = the base + the equipment (0x20, HP and MP at most the base's; a level-up while alive heals); the player's copy (0x40) */
void ps_update(void)
{
    pstate *ps = g_ps;
    const pcurve *cv = g_ps_update.curve;
    if (!ps->dirty) return;
    int up = 0;
    if (ps->dirty & 1) {
        ps->dirty = (ps->dirty ^ 1) | 0x40;
        if (1.0f <= ps->stats.hp) {
            for (;;) {
                const uint32_t n = (uint32_t)ps->stats.level;
                ps->next_exp = 0.0f;
                *g_ps_update.exp_base = 0.0f;
                if (n >= 60) break;
                const float lo = cv->exp[0];
                const float d = f32((long double)cv->exp[1] - lo);
                for (uint32_t i = 0; i < n; i++)
                    ps->next_exp = f32(u2ld(i) / 59.0 * d + lo + ps->next_exp);
                for (uint32_t i = 0; i < n - 1; i++)
                    *g_ps_update.exp_base = f32(u2ld(i) / 59.0 * d + lo + *g_ps_update.exp_base);
                if (!(ps->stats.exp >= ps->next_exp)) break;
                ps->dirty |= 4;
                ps->stats.level = (int32_t)(n + 1);
                g_ygstats_calls.ach_level((int32_t)(n + 1));
                up = 1;
                level_up();
            }
        }
    }
    if (ps->dirty & 4) {
        ps->dirty = (ps->dirty ^ 4) | 0x60;
        const float u = f32(f32(u2ld((uint32_t)ps->stats.level) - 1.0) / 59.0);
        const float mh = f32((long double)lerp_floor(cv->hp, u) + ps->bonus[0]);
        ps->stats.hp = f32((long double)mh - ps->base_max_hp + ps->stats.hp);
        ps->base_max_hp = mh;
        ps->base_max_mp = 3000.0f;
        ps->base_str = f32((long double)lerp_floor(cv->str, u) + ps->bonus[2]);
        ps->base_def = f32((long double)lerp_floor(cv->def, u) + ps->bonus[3]);
        ps->base_unk = f32((long double)ps->unk_e8 * cv->unk_mul + cv->unk_add);
    }
    if (ps->dirty & 0x20) {
        ps->stats.max_hp = ps->base_max_hp;
        ps->stats.max_mp = ps->base_max_mp;
        ps->stats.str = ps->base_str;
        ps->stats.def = ps->base_def;
        ps->stats.unk_10 = ps->base_unk;
        ps->dirty = (ps->dirty ^ 0x20) | 0x40;
        if (ps->stats.hp > ps->base_max_hp) ps->stats.hp = ps->base_max_hp;
        if (ps->stats.mp > ps->base_max_mp) ps->stats.mp = ps->base_max_mp;
        ps_equip_fx(&ps->stats, &ps->equip, (pequip_fx *)(void *)&ps->equip);   /* the effects: the equip block's first 0x44 bytes */
        const gplayer *pl = *g_ps_update.player;
        if (up && pl && 1.0f <= pl->stats.hp && pl->spr.id != 5) g_ygstats_calls.heal(9999.0f);
    }
    if (ps->dirty & 0x40) {
        gplayer *pl = *g_ps_update.player;
        if (pl && pl->kind == 13) {
            memcpy(&pl->stats, &ps->stats, sizeof(pstats));
            ps->dirty ^= 0x40;
        }
        g_ygstats_calls.hp_hud();
    }
}
