/* pstats.c — the player's stats from the equipment. See pstats.h. x87: retail's operand order. */
#include <string.h>
#include "pstats.h"
#include "gregion.h"
#include "gobj.h"
#include "crt.h"
#include <math.h>

static pstate s_ps;
static pitem s_items[90];
static int32_t s_catastrophe;
pstate *g_ps = &s_ps;
pitem *g_ps_items = s_items;
int32_t *g_ps_catastrophe = &s_catastrophe;

/* FUN_0042e870: the effects of the worn sword (its level's attack from `e`), armor, shield and
 * accessories (`e`'s, the first pstate.nacc) into fx; then s: max HP × the multiplier (at most 999),
 * STR / DEF / +0x10 plus the added effects */
void ps_equip_fx(pstats *s, const pequip *e, pequip_fx *fx)
{
    memset(fx, 0, sizeof *fx);
    fx->hp_mul = fx->mul[0] = fx->mul[1] = fx->mul[2] = fx->mul[3] = 1.0f;
    int32_t armor = g_ps->armor, shield = g_ps->shield;
    if (g_ps->sword != -1) fx->str = e->sword[g_ps->sword].atk + fx->str;
    if (armor != -1) {
        const pitem *it = &g_ps_items[armor];
        fx->def = (float)it->power + fx->def;
        if (armor == 12) fx->mul[0] = it->param + 1.0;
        else if (armor == 14) fx->flags |= 1;
        else if (armor == 15) { fx->flags |= 0x200; fx->hp_mul = it->param + 1.0; }
    }
    if (shield != -1) {
        const pitem *it = &g_ps_items[shield];
        fx->def = (float)it->power + fx->def;
        if (shield == 6) fx->unk3 = it->param + fx->unk3;
        else if (shield == 8) fx->str = it->param + fx->str;
        else if (shield == 9) fx->mul[3] = 1.0 + it->param;
    }
    const int32_t *acc = (const int32_t *)((const uint8_t *)e + __builtin_offsetof(pequip, acc));   /* nacc read on, unchecked */
    for (uint32_t i = 0; i < (uint32_t)g_ps->nacc; i++) {
        int32_t id = acc[i];
        if (id == -1) continue;
        const pitem *it = &g_ps_items[id];
        float p = (float)it->power;
        switch (id) {
        case 28: case 38: fx->str = fx->str + p; fx->def = p + fx->def; break;
        case 29: fx->mul[2] = it->param + fx->mul[2]; break;
        case 30: fx->unk14 = it->param + fx->unk14; break;
        case 31: fx->unk3 = p + fx->unk3; break;
        case 32: fx->flags |= 0x800; break;
        case 33: fx->mul[0] = it->param + fx->mul[0]; break;
        case 34: fx->flags |= 0x100; break;
        case 35: fx->mul[3] = it->param + fx->mul[3]; break;
        case 36: fx->mul[1] = it->param + fx->mul[1]; break;
        case 37: fx->flags |= 4; break;
        case 39: fx->flags |= 0x400; fx->def = fx->def + p; break;
        case 40: fx->hp_mul = it->param + fx->hp_mul; fx->unk3 = p + fx->unk3; break;
        case 41: fx->str = fx->str + p; fx->def = fx->def - p; break;
        case 42: fx->flags |= 0x10; break;
        case 43: fx->flags |= 8; break;
        case 44: fx->flags |= 2; fx->def = fx->def + p; break;
        case 45: fx->flags |= 0x1000; break;
        case 46: fx->flags |= 0x20; break;
        case 47: fx->flags |= 0x40; break;
        default: break;
        }
    }
    float hp = s->max_hp * fx->hp_mul;
    s->max_hp = hp;
    if (hp > 999.0) s->max_hp = 999.0f;
    s->str = fx->str + s->str;
    s->def = fx->def + s->def;
    s->unk_10 = fx->unk3 + s->unk_10;
}

/* FUN_0042eca0: s = the base stats (everything else 0) with `e`'s effects */
void ps_stats_with(pstats *s, const pequip *e, pequip_fx *fx)
{
    memset(s, 0, sizeof *s);
    s->max_hp = g_ps->base_max_hp;
    s->str = g_ps->base_str;
    s->def = g_ps->base_def;
    s->unk_10 = g_ps->base_unk;
    ps_equip_fx(s, e, fx);
}

/* FUN_00445960: an item's price — item 22 costs 80,000 on Hard and 200,000 on Nightmare (the table
 * 0x530b3c, by difficulty − 1), else the item record's */
const int32_t ps_price_hard[2] = { 80000, 200000 };
int32_t ps_item_price(int32_t id)
{
    int32_t d = g_ps->difficulty;
    if (d > 0 && id == 22) {
        /* PORT-DEBT(price-difficulty-range, simplified, 0x445973): a difficulty past 2 makes retail read the
         * price from unrelated .rdata after the table; the port uses the item record's */
        if (d <= 2) return ps_price_hard[d - 1];
    }
    return g_ps_items[id].price;
}

const int32_t ps_cap_tab[3] = { 9, 5, 3 };

int32_t ps_item_cap(void)
{
    const int32_t d = g_ps->difficulty;
    /* PORT-DEBT(cap-difficulty-range, simplified, 0x445995): a difficulty outside 0..2 makes retail read unrelated .rdata
     * around the table; the port returns 0 */
    return d >= 0 && d <= 2 ? ps_cap_tab[d] : 0;
}

static pcurve s_curve;
static int32_t s_sword_lv[3], s_hp_at_level;
static float s_exp_base;
static gplayer *s_player;
ps_update_refs g_ps_update = { &s_curve, s_sword_lv, &s_hp_at_level, &s_exp_base, &s_player };
/* PORT-DEBT(psupdate-calls, stub, 0x490520): the level-up's popup (0x490520 0x4901f0), effect (0x429a20 0x4283c0) and sound
 * (0x4432a0), the heal (0x46c7a0) and 0x46c760 are not ported — the port's own build calls nothing there */
static void *no_new(void *o) { return 0; }
static void *no_fx(int32_t id, const float *a, const float *b, const float *c, int32_t e, int32_t f, int32_t g, float h, float i,
                   int32_t j, int32_t k, int32_t l) { return 0; }
static void no_xform(void *fx, const void *m, const float *a, const float *b, const float *c, int32_t d) {}
static void no_text(void *o, int32_t a, const char *s, uint32_t rgb, float scale) {}
static void no_se(int32_t a, int32_t b) {}
static void no_heal(gplayer *pl, float v) {}
static void no_call(void) {}
ps_update_calls g_ps_update_calls = { no_new, no_fx, no_xform, no_text, no_se, no_heal, no_call };

static inline float pf32(long double x) { volatile float v = (float)x; return v; }

/* the level-up: the popup "Level Up" over the player (its effect 99 on the player's transform), the sound */
static void level_up(void)
{
    const ps_update_calls *c = &g_ps_update_calls;
    void *o = pool_alloc(&g_gobj.pool[GP_POPUP], 0x2a0);              /* 0x42eb20 */
    /* (retail's EH frame frees the slot if the constructor throws: as the map load's, PORT-DEBT ctor-unwind) */
    if (o) o = c->popup_new(o);
    if (o) {
        char text[32] = "Level Up";                                  /* .rdata 0x52fbfc, the rest zeros */
        gplayer *p = *g_ps_update.player;
        if (p) {
            const float one[3] = { 1.0f, 1.0f, 1.0f }, zero[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537380 / 0x537390 */
            float a[3], b[3], d[3];
            memcpy(a, one, 12); memcpy(b, zero, 12); memcpy(d, zero, 12);
            void *fx = c->fx_spawn(99, d, b, a, p->unk_46e, 0, 0, 0.0f, 1.0f, 0, 0, -1);
            if (fx) {
                float e[3], f[3], g[3];
                memcpy(e, zero, 12); memcpy(f, zero, 12); memcpy(g, one, 12);
                c->fx_xform(fx, (const uint8_t *)p + 0x20, e, f, g, 2);
            }
            float *at = (float *)((uint8_t *)o + 0x50);              /* GoPopup's position */
            at[0] = p->pos[0];
            at[1] = pf32((long double)p->pos[1] + 0.5);              /* .rdata 0x52dab8 */
            at[2] = p->pos[2];
            c->popup_text(o, 0, text, 0xff00u, 0x1.4cccccp-1f);      /* .rdata 0x52f824 (0.65) */
        }
    }
    c->se_play(5, 0x400);
}

/* a level's lerp, floored, plus its bonus */
static float lerp_floor(const float *lh, float u) { return pf32(floor(pf32(((long double)lh[1] - lh[0]) * u + lh[0]))); }

/* FUN_0042ecf0: the swords' attack from their levels (0x10); the level from the Exp — while it reaches the next level's,
 * level up (to 60) with the popup —, the next level's Exp and the current one's start (1, while alive); the base stats
 * from the level (4: max HP keeps the HP's distance to it); the stats = the base + the equipment (0x20, the HP at most the
 * max; a level-up while alive heals); the player's copy (0x40, once it is the player) */
void ps_update(void)
{
    pstate *ps = g_ps;
    const pcurve *cv = g_ps_update.curve;
    const ps_update_calls *c = &g_ps_update_calls;
    if (!ps->dirty) return;
    int up = 0;
    if (ps->dirty & 0x10) {
        ps->dirty = (ps->dirty ^ 0x10) | 0x20;
        for (int k = 0; k < 3; k++) {
            ps->equip.sword[k].atk = cv->atk[k][ps->equip.sword[k].level];
            g_ps_update.sword_lv[k] = ps->equip.sword[k].level;
        }
        ps->equip.sword[3].atk = cv->atk3;
    }
    if (ps->dirty & 1) {
        ps->dirty = (ps->dirty ^ 1) | 0x40;
        if (ps->stats.hp >= 1.0f) {
            for (;;) {
                if ((uint32_t)ps->stats.level >= 60) { ps->next_exp = 0.0f; *g_ps_update.exp_base = 0.0f; break; }
                ps->next_exp = 0.0f;
                *g_ps_update.exp_base = 0.0f;
                const uint32_t n = (uint32_t)ps->stats.level;
                const float d = pf32((long double)cv->exp[1] - cv->exp[0]);
                for (uint32_t i = 0; i < n; i++)
                    ps->next_exp = pf32((long double)i / 59.0 * d + cv->exp[0] + ps->next_exp);   /* .rdata 0x52fc08 */
                for (uint32_t i = 0; i < n - 1; i++)
                    *g_ps_update.exp_base = pf32((long double)i / 59.0 * d + cv->exp[0] + *g_ps_update.exp_base);
                if (!(ps->stats.exp >= ps->next_exp)) break;
                *g_ps_update.hp_at_level = crt_ftol(ps->stats.hp);
                ps->dirty |= 4;
                ps->stats.level = (int32_t)(n + 1);
                up = 1;
                level_up();
            }
        }
    }
    if (ps->dirty & 4) {
        ps->dirty = (ps->dirty ^ 4) | 0x60;
        const float u = pf32(pf32((long double)(uint32_t)ps->stats.level - 1.0) / 59.0);   /* .rdata 0x52c080, 0x52fc08 */
        const float mh = pf32((long double)lerp_floor(cv->hp, u) + ps->bonus[0]);
        ps->stats.hp = pf32((long double)mh - ps->base_max_hp + ps->stats.hp);
        ps->base_max_hp = mh;
        ps->base_str = pf32((long double)lerp_floor(cv->str, u) + ps->bonus[1]);
        ps->base_def = pf32((long double)lerp_floor(cv->def, u) + ps->bonus[2]);
        ps->base_unk = pf32((long double)ps->unk_e8 * cv->unk_mul + cv->unk_add);
    }
    gplayer *pl;
    if (ps->dirty & 0x20) {
        ps->stats.max_hp = ps->base_max_hp;
        ps->stats.str = ps->base_str;
        ps->stats.def = ps->base_def;
        ps->stats.unk_10 = ps->base_unk;
        ps->dirty = (ps->dirty ^ 0x20) | 0x40;
        ps_equip_fx(&ps->stats, &ps->equip, (pequip_fx *)&ps->equip);   /* the effects: the equip block's first 0x40 bytes */
        if (ps->stats.max_hp < ps->stats.hp) ps->stats.hp = ps->stats.max_hp;
        pl = *g_ps_update.player;
        if (up && pl && pl->stats.hp >= 1.0f && pl->unk_8e8 != 5) c->heal(pl, 9999.0f);   /* .rdata 0x52fbf8 */
    }
    pl = *g_ps_update.player;
    if (ps->dirty & 0x40) {
        if (pl && pl->kind == 13) {
            memcpy(&pl->stats, &ps->stats, sizeof(pstats));
            ps->dirty ^= 0x40;
        }
        c->u46c760();
    }
}

static void *no_afx(int32_t id, const float *a, const float *b, const float *c, int32_t e, int32_t f, const void *g, float h,
                    float i, int32_t j, int32_t k, int32_t l) { return 0; }
/* PORT-DEBT(aura-calls, stub, 0x429a20): the auras' effect and its transform (0x4283c0) are not ported — the port's own build
 * spawns none */
ps_aura_calls g_ps_aura_calls = { no_afx, no_xform };
static uint32_t s_status;
const uint32_t *g_ps_status = &s_status;

/* FUN_0044f1b0: with a player, each status bit set whose aura slot is empty spawns its effect (on the player's stats,
 * its transform) into the slot — even a failed one (0) */
void ps_auras(void)
{
    static const struct { uint32_t bit; int32_t id; } k[4] = { { 1, 137 }, { 8, 140 }, { 0x10, 138 }, { 0x20, 139 } };
    static const float one[3] = { 1.0f, 1.0f, 1.0f }, zero[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537380 / 0x537390 */
    gplayer *p = *g_ps_update.player;
    if (!p) return;
    for (int i = 0; i < 4; i++) {
        if (!(*g_ps_status & k[i].bit) || p->aura[i]) continue;
        float a[3], b[3], c[3];
        memcpy(a, one, 12); memcpy(b, zero, 12); memcpy(c, zero, 12);
        void *fx = g_ps_aura_calls.fx_spawn(k[i].id, c, b, a, p->unk_46e, 0, &p->stats, 0.0f, 1.0f, 0, 0, -1);
        p->aura[i] = fx;
        if (fx) {
            float d[3], e[3], f[3];
            memcpy(d, zero, 12); memcpy(e, zero, 12); memcpy(f, one, 12);
            g_ps_aura_calls.fx_xform(fx, (const uint8_t *)p + 0x20, d, e, f, 2);
        }
    }
}
