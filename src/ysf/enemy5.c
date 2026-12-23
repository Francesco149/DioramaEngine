/* ysf/enemy5.c — the AIs of the states 65, 66 (0x464fa0, 0x465340): the two parts of state 64's (kinds 0x4c, 0x4d). Left here: 64, 67 .. 70. See ysf/enemy.h. */
#include "ysf/enemy.h"
#include "gai.h"
#include "ysf/damage.h"
#include "ysf/effect.h"
#include <string.h>

/* while its owner's cnt3 runs it hits what it touches, every 21st call by the dice an effect (142) under it */
static void part_ai(gplayer *a, int32_t rec)
{
    gai *x = &a->ai;
    if (a->unk_590) return;
    if (x->parent && x->parent->ai.cnt3) {
        static const float zero[3], one[3] = { 1.0f, 1.0f, 1.0f }, at[3] = { 0.0f, -0.75f, 0.0f };
        ai_attack(a, 2, 1.0f, g_yen.part_reach[*g_yen.difficulty], 2.5f, 0.5f, 0.0f, 0.1f, 0.0f, 2, 0);
        uint8_t *fx = x->clock % 21 == 0 && !yen_rnd(2) ? yen_fx(a, 142) : NULL;
        if (fx) {
            yfx_attach(fx, a->rot, at, zero, one, 1);
            x->fx_on = 1;
        }
    }
    if (x->phase) return;
    const uint8_t *r = *g_ydmg.kinds + rec * 0x108;
    memcpy(&x->mv, r + 0x90, 32);
    memcpy(&x->hv, r + 0xb0, 32);
    x->state = 0;
    a->coll.flags = 0x88;
    a->coll.mask = 0x27;
    if (rec == 63) a->stats.def = 998.0f;
    x->phase++;
}
/* YSF_00464fa0: state 65 */
void yen_ai65(gplayer *a) { part_ai(a, 62); }
/* YSF_00465340: state 66 */
void yen_ai66(gplayer *a) { part_ai(a, 63); }
