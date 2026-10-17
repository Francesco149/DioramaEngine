/* gactpl.c — GoActor's player-side callees of states 0 / 1. See gactpl.h. x87: each retail `fstp dword` forced (xf32);
 * compares decoded as retail branches (NaN noted). */
#include "gactpl.h"
#include <math.h>
#include <string.h>
#include "gactidle.h"
#include "gdamage.h"
#include "gmath.h"
#include "gmotion.h"
#include "pstats.h"
#include "rhud.h"

static int32_t s_flags[0x180];
static int32_t s_in_idx, s_busy_a, s_busy_b;
static ginput s_in[2];
static gplayer *s_player;
gactpl_refs g_gactpl = { s_flags, &s_in_idx, s_in, &s_player, &s_busy_a, &s_busy_b, &rcursor_obj };

/* PORT-DEBT(actpl-calls, stub, 0x450ad0): the player state 0x450ad0 and the game over 0x437790 are not ported — the
 * port's own build's player neither moves nor dies */
static void no_v(void) {}
static void no_state(gplayer *a, float ang, int32_t wheel, int32_t mouse, int32_t k) {}
gactpl_calls g_gactpl_calls = { no_v, ps_update, mot_step, mot_step, no_state, no_state };

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

enum { GF_BF4 = 75, GF_REVIVE = 78, GF_BOSS_ON = 101 };   /* 0x579bf4, 0x579c00, 0x579c5c (gaistep.h) */

/* FUN_0044ecf0 (thiscall): the player's death (state 0 below 1 HP). Script flag 78 set: flags 101 (a boss fight) and 75
 * off, the boss's bar off (objs[2].on, 0x56778c), HP 1 (the actor's, then pstate's), the HUD's HP (0x46c760), pstate dirty
 * |= 0x75, the stats update, the walk and vel x / z 0. Else death_t 0: 1, 0x5AC..0x5BC 0, the walk / vel x, z 0, coll bit 7
 * off, the sprite's step; 1..100: + 1 (reaching 100: the game over 0x437790), the sprite's step; above: the step alone */
void player_die(gplayer *a)
{
    int32_t *const fl = g_gactpl.flags;
    if (fl[GF_REVIVE]) {
        fl[GF_BOSS_ON] = 0;
        fl[GF_BF4] = 0;
        g_hud.objs[2].on = 0;
        a->stats.hp = 1.0f;
        g_ps->stats.hp = 1.0f;
        hp_hud();
        g_ps->dirty |= 0x75u;
        g_gactpl_calls.stats();
        a->move_x = 0.0f;
        a->move_z = 0.0f;
        a->vel[0] = 0.0f;
        a->vel[2] = 0.0f;
        return;
    }
    const uint32_t t = a->death_t;
    if (t == 0) {
        a->death_t = 1;
        a->unk_5ac = 0.0f;                                            /* dword stores of 0 */
        a->ai_req = 0;
        a->ai_flags = 0;
        a->moving = 0;                                                /* the dword 0x5B8 */
        memset(a->unk_5b9, 0, sizeof a->unk_5b9);
        a->unk_5bc = 0;
        a->move_x = 0.0f;
        a->coll.flags &= ~0x80u;
        a->move_z = 0.0f;
        a->vel[0] = 0.0f;
        a->vel[2] = 0.0f;
        g_gactpl_calls.mot_first(&a->spr, a);
        return;
    }
    if (t <= 100) {                                                   /* cmp 64h: ja (unsigned) */
        a->death_t = t + 1;
        if (t + 1 == 100) g_gactpl_calls.game_over();
    }
    g_gactpl_calls.mot(&a->spr, a);
}

/* the input slot into the AI's request fields: moving the direction's low byte, ai_req the buttons pressed, ai_flags held,
 * unk_5ac the stick's magnitude (0x452550 / 0x452680's shared head) */
static const ginput *take_input(gplayer *a)
{
    const ginput *in = &g_gactpl.in_slots[*g_gactpl.in_idx];
    a->moving = (uint8_t)in->dir;
    a->ai_req = in->pressed;
    a->ai_flags = in->held;
    a->unk_5ac = in->mag;
    return in;
}

/* FUN_00452550 (thiscall): state 0's live step — the input taken (take_input); another actor than the player or busy
 * (0x5a1d38 + 0x5a1d3c): none (moving, unk_5ac, ai_req, ai_flags 0), its heading and wheel 0; else the slot's angle (the
 * cursor's with mouse 1, and mouse passed), moving dropped while unk_5b9 is set and the direction turns over 4π/7 from the
 * heading (|0x4e5b90(angle, heading)| a float, above .rdata 0x5304a8 or NaN; else unk_5b9 cleared, as with no direction),
 * flags16c bit 18: ai_flags | 0x20; then the player state 0x450ad0(angle, wheel, mouse, 0) */
void player_live(gplayer *a)
{
    const ginput *in = take_input(a);
    int32_t wheel = in->wheel;
    int32_t mouse = 0;
    float ang = in->angle;
    if (a != *g_gactpl.player || *g_gactpl.busy_a + *g_gactpl.busy_b) {
        a->moving = 0;
        a->unk_5ac = 0.0f;
        a->ai_req = 0;
        ang = a->heading;
        a->ai_flags = 0;
        wheel = 0;
    } else {
        if (g_gactpl.cursor->mouse == 1) {
            mouse = 1;
            ang = g_gactpl.cursor->angle;
        }
        if (a->unk_5b9[0]) {
            if (in->dir != 0 && !(xf32(fabsl(ang_delta(in->angle, a->heading))) <= 0x1.cb91f4p+0))   /* test ah,41h jnp */
                a->moving = 0;
            else
                a->unk_5b9[0] = 0;
        }
        if (a->flags16c & 0x40000u) a->ai_flags |= 0x20u;
    }
    g_gactpl_calls.state(a, ang, wheel, mouse, 0);
}

/* FUN_00452680 (thiscall): state 1's step for the first player — the input taken (take_input), none while busy_a
 * (0x5a1d38), the hover (0x44cfd0) while unk_46f, flags16c bit 18: ai_flags | 0x20; then 0x450ad0(the slot's angle, 0, 0,
 * 1) */
void player_live1(gplayer *a)
{
    const ginput *in = take_input(a);
    const float ang = in->angle;
    if (*g_gactpl.busy_a) {
        a->moving = 0;
        a->unk_5ac = 0.0f;
        a->ai_req = 0;
        a->ai_flags = 0;
    }
    if (a->unk_46f) act_hover(a);
    if (a->flags16c & 0x40000u) a->ai_flags |= 0x20u;
    g_gactpl_calls.state1(a, ang, 0, 0, 1);
}
