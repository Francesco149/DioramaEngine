/* genemy_g.c — per-enemy AI routines of GoActor, group G. See genemy_g.h. x87: each retail `fstp dword` forced (xf32),
 * compares as retail orders them (each one's NaN case noted); the random draws (random_u15: `cdq; idiv` signed) in
 * retail's order and count. */
#include "genemy_g.h"
#include "crandom.h"
#include "crt.h"
#include "gai.h"
#include "gmath.h"
#include <string.h>

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

#define PI4 0x1.921fb6p-1                 /* .rdata 0x52fda8: (double)(float)(π/4) */

static inline int32_t rnd(void) { return (int32_t)random_u15(); }

/* |the heading's turn to the target| (0x4e5b90 = ang_delta(heading, atan2(vec z, vec x) as a float)), a float (the
 * spills between round nothing more) */
static float aim_err(const gplayer *a)
{
    const float t = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
    return xf32(__builtin_fabsl(ang_delta(a->heading, t)));
}

/* FUN_00462f90 (thiscall; state 20's AI, record 0x11). Lifted (unk_590): nothing. By ai.state: 0 — ai_init, record 0x11,
 * turn0 = mv.turn (fld; fstp), fx_on 1; 1 — ai_idle (a tail jmp); 2 — no sub (unk_690 0): sub 0x10 (motion 7: 0x400) for
 * 1, and not in motion 7, 1 in 1000 under 7 with 5 < unk_6bc (.rdata 0x5312dc: test 5 jp, NaN no): sub 2 for 30..89.
 * Past 15 (qword 0x52bf50: test 41h jnz, NaN no) the AI reset (0x453700, a tail jmp). Within 0.75 (0x52dd54: test 41h
 * jnz, NaN no), not in motion 7, off cooldown (unk_680), on the ground: facing the target (below π/4) motion 7. Else
 * within 3.25 (qword 0x531418: test 5 jp, NaN no), not in motion 7, off cooldown, on the ground, 90 in 1000: the same. */
void enemy_ai20(gplayer *a)
{
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x11);
        memcpy(&a->ai.turn0, &a->ai.mv.turn, 4);                      /* fld; fstp: the float's bits through x87 */
        a->ai.fx_on = 1;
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
        a->ai.unk_690 = a->spr.id != 7 ? 0x10 : 0x400;                /* neg; sbb; and 0xfffffc10; add 0x400 */
        a->ai.unk_694 = 1;
        if (a->spr.id != 7 && rnd() % 1000 < 7 && 5.0f < a->ai.unk_6bc) {   /* .rdata 0x5312dc */
            a->ai.unk_690 = 2;
            a->ai.unk_694 = rnd() % 60 + 30;
        }
    }
    if (a->ai.unk_6bc > 15.0) {                                       /* qword 0x52bf50 */
        ai_reset(a);                                                  /* jmp */
        return;
    }
    if (0.75f > a->ai.unk_6bc && a->spr.id != 7) {                    /* .rdata 0x52dd54 */
        if (a->ai.unk_680 != 0 || a->on_ground != 1) return;
    } else if (!(a->ai.unk_6bc < 3.25) || a->spr.id == 7 || a->ai.unk_680 != 0 || a->on_ground != 1 || rnd() % 1000 >= 90)   /* qword 0x531418 */
        return;
    if (aim_err(a) < PI4) chan_motion(&a->spr, 7, 0);                 /* fcomp qword 0x52fda8: test 5 jp, NaN no */
}
