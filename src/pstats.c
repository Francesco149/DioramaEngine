/* pstats.c — the player's stats from the equipment. See pstats.h. x87: retail's operand order. */
#include <string.h>
#include "pstats.h"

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
