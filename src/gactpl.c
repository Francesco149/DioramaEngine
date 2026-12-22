/* gactpl.c — GoActor's player-side callees of states 0 / 1. See gactpl.h. x87: each retail `fstp dword` forced (xf32);
 * compares decoded as retail branches (NaN noted). */
#include "gactpl.h"
#include <math.h>
#include <string.h>
#include "gactidle.h"
#include "geffect.h"
#include "gobj.h"
#include "gsound.h"
#include "gxxnew.h"
#include "gdamage.h"
#include "gmath.h"
#include "gmotion.h"
#include "gplitem.h"
#include "gplstate.h"
#include "pstats.h"
#include "rhud.h"
#include "rview.h"
#include "retail_data.h"
#ifdef DE_GAME_YSF
#include "ysf/actai.h"
#endif

#ifdef DE_GAME_YSF                        /* Felghana: the live steps; its death is ysf/actai.c's, the rest with its own area */
gactpl_refs g_gactpl;
gactpl_calls g_gactpl_calls;
#else
static int32_t s_flags[0x180];
static int32_t s_in_idx, s_busy_a, s_busy_b;
static ginput s_in[2];
static gplayer *s_player;
RETAIL_STATIC(0x531048, const int32_t, s_drops, [15]) = { 1, 2, 3, 4, 5, 6, 5, 8, 9, 12, 13, 14, 180, 181, 187 };   /* .rdata 0x531048 */
RETAIL_STATIC(0x53100c, const int32_t, s_drops_b, [15]) = { 1, 2, 3, 4, 5, 6, 5, 8, 9, 0, 13, 14, 180, 181, 187 };   /* .rdata 0x53100c */
gactpl_refs g_gactpl = { s_flags, &s_in_idx, s_in, &s_player, &s_busy_a, &s_busy_b, &rcursor_obj, s_drops, s_drops_b };

gactpl_calls g_gactpl_calls = { game_over, ps_update, mot_step, mot_step, pl_state, pl_state, fx_spawn, fx_spawn, xx_blood };

#endif
static inline float xf32(long double x) { volatile float v = (float)x; return v; }

enum { GF_BF4 = 75, GF_REVIVE = 78, GF_BOSS_ON = 101 };   /* 0x579bf4, 0x579c00, 0x579c5c (gaistep.h) */

#ifndef DE_GAME_YSF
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

#endif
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

/* FUN_00452550 / YSF_00438f00 (thiscall): state 0's live step — the input taken (take_input); another actor than the player or busy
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

/* FUN_00452680 / YSF_00439030 (thiscall): state 1's step for the first player — the input taken (take_input), none while busy_a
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
#ifdef DE_GAME_YSF
    if (a->unk_46f) g_yai_calls.hover(a);
#else
    if (a->unk_46f) act_hover(a);
#endif
    if (a->flags16c & 0x40000u) a->ai_flags |= 0x20u;
    g_gactpl_calls.state1(a, ang, 0, 0, 1);
}

#ifndef DE_GAME_YSF
/* FUN_0044d0e0 (thiscall): state 1's death. Its first frame: death_t 1, 0x5AC..0x5BC 0, the walk and vel x / z 0, unk_388
 * 1.65 (.rdata 0x530ff0: the added colour's flash), sound 0x40 at pos (0x4432f0), effects 154 then 151 at pos − the view's
 * dir × 0.2 (.rdata qword 0x52feb8; floats), rotation 0, scale 1, under their flag; kinds outside 0x92..0xA0 (unsigned)
 * bleed (0x4aaa60: 5 decals 0xff550a00, 1.3..1.8, r 1.25, kept) and drop 10 of 15 pickups (0x4a8850: drops, drops_b for
 * kinds 0xA1 / 0x8C). Then death_t + 1 and v = 255 − 6 · death_t: d0 = v << 24 | 0xFFFFFF, alpha v × 1/255 (.rdata qword
 * 0x52ff58); below 0: death_t 0x100 and the kill (0x448ed0, a tail jmp) */
void actor_die1(gplayer *a)
{
    const gactpl_calls *c = &g_gactpl_calls;
    const uint32_t t0 = a->death_t;
    if (t0 == 0) {
        static const float zero[3] = { 0.0f, 0.0f, 0.0f }, one[3] = { 1.0f, 1.0f, 1.0f };   /* .rdata 0x537390 / 0x537380 */
        a->death_t = 1;
        a->unk_5ac = 0.0f;                                            /* dword stores of 0 */
        a->ai_req = 0;
        a->ai_flags = 0;
        a->moving = 0;
        memset(a->unk_5b9, 0, sizeof a->unk_5b9);
        a->unk_5bc = 0;
        a->move_x = 0.0f;
        a->move_z = 0.0f;
        a->vel[0] = 0.0f;
        a->vel[2] = 0.0f;
        a->unk_388 = 0x1.a66666p+0f;                                   /* 1.65 */
        float p[3], d[3];
        memcpy(p, a->pos, sizeof p);                                  /* integer moves */
        const long double k = 0x1.99999ap-3;                          /* (double)0.2f */
        d[0] = xf32(g_view->dir[0] * k);
        d[1] = xf32(g_view->dir[1] * k);
        d[2] = xf32(k * g_view->dir[2]);
        for (int i = 0; i < 3; i++) p[i] = xf32((long double)p[i] - d[i]);
        gs_play_at(0x40, a->pos);
        c->fx_a(0x9a, p, zero, one, a->under, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
        c->fx_b(0x97, p, zero, one, a->under, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
        const uint32_t kind = (uint32_t)a->kind;
        if (kind < 0x92 || kind > 0xa0) {
            c->blood(5, 0xff550a00u, 2, 0x18, 0x1.4cccccp+0f, 0x1.ccccccp+0f, a->pos, 1.25f, 1, 0);   /* .rdata 0x52f81c 0x52f820 0x531084 */
            xx_pickups_rgb(kind == 0xa1 || kind == 0x8c ? g_gactpl.drops_b : g_gactpl.drops, 15, 10, a->pos, 1, 1, 0, 0xff550a00u);
        }
        return;
    }
    const uint32_t t = t0 + 1;
    a->death_t = t;
    const int32_t v = 255 - (int32_t)(6u * t);
    if (v < 0) {                                                      /* jns */
        a->death_t = 0x100;
        actor_kill((gobj *)a);
        return;
    }
    a->d0 = (uint32_t)v << 24 | 0xffffffu;
    a->alpha = xf32((long double)v * 0x1.010102p-8);
}
#endif
