/* gactor.c — GoActor's per-state updates. See gactor.h. */
#include "gactor.h"
#include "rhud.h"
#include "gregion.h"
#include "gactdraw.h"
#include "gactidle.h"
#include "gactmove.h"
#include "gactpush.h"
#include "gacttick.h"
#include "gactpl.h"
#include "gaistep.h"
#include "gcast.h"
#include "crandom.h"
#include "crt.h"
#include "geffect.h"
#include "genemy.h"
#include "ghit.h"
#include "gmath.h"
#include "gmotion.h"
#include "pstats.h"
#include "rscene.h"
#include "rview.h"
#include <string.h>

static uint8_t s_paused, s_paused2, s_whole, s_follow;
static gplayer *s_players[3], *s_subject;
static int32_t s_calm, s_bf4, s_c10, s_clamp_on;
static const float s_zero3[3];
static uint32_t s_fx_guard;
static float s_fx_scale[3], s_clamp[4];
static uint32_t s_light_once;
static float s_light_rgba[4];
static int32_t s_boss_on, s_busy_a, s_busy_b, s_face_on;
gactor_refs g_gactor = { &s_paused, &s_paused2, &s_whole, &s_follow, s_players, &s_subject, &s_calm, &s_bf4, &s_c10, s_zero3, &s_fx_guard,
                         s_fx_scale, &s_clamp_on, s_clamp, &s_light_once, s_light_rgba, 0, &s_boss_on, &s_busy_a, &s_busy_b,
                         &s_face_on };
static void *fx_spawn_v(int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, void *stats,
                        float d, float e, int32_t f, int32_t g, int32_t h)   /* fx_spawn for the pointer's non-const stats */
{ return fx_spawn(id, at, v, scale, b, c, stats, d, e, f, g, h); }
static void p_mot(void *o, gplayer *a) { mot_step(o, a); }                 /* EAX unread */
static int p_cone(const float *pos, float r) { return view_sees(pos, r); }
static void p_land(gplayer *a, int32_t k) { act_step_se(a, (uint32_t)k); }
gactor_calls g_gactor_calls = { ai_die, p_mot, p_cone, enemy_ai_at, ai_prestep, act_ai_move, act_idle, actor_move, act_push, hit_test,
                                act_tick, actor_draw_step, actor_state1, actor_die1, player_live1, player_die, player_live, p_land, fx_spawn_v,
                                genv_update, rs_light_set };
static inline float xf32(long double x) { volatile float v = (float)x; return v; }

/* the template states (generated from the IDA listing: each state's update byte-identical to its form's reference —
 * state 3 / 6 / 62 / 71 / 27 / 20 / 41 / 61 / 37 / 47 / 46 — but for its call targets; rhost checks the bytes at start-up) */
const gactor_shell g_actor_shells[AS_N] = {
    {  3, AS_STD, 0x45ed60u, 0x45e990u }, /* FUN_0045ed60 */
    {  4, AS_STD, 0x45f170u, 0x45ee60u }, /* FUN_0045f170 */
    {  5, AS_STD, 0x45f560u, 0x45f270u }, /* FUN_0045f560 */
    {  6, AS_NOAI, 0x456a80u, 0 },         /* FUN_00456a80 */
    {  7, AS_STD, 0x45f920u, 0x45f660u }, /* FUN_0045f920 */
    {  8, AS_STD, 0x460160u, 0x45fa20u }, /* FUN_00460160 */
    {  9, AS_STD, 0x4604f0u, 0x460260u }, /* FUN_004604f0 */
    { 10, AS_STD, 0x460930u, 0x4605f0u }, /* FUN_00460930 */
    { 11, AS_STD, 0x460d80u, 0x460a30u }, /* FUN_00460d80 */
    { 12, AS_STD, 0x461060u, 0x460e80u }, /* FUN_00461060 */
    { 13, AS_STD, 0x461420u, 0x461160u }, /* FUN_00461420 */
    { 14, AS_STD, 0x461750u, 0x461520u }, /* FUN_00461750 */
    { 15, AS_STD, 0x461a30u, 0x461850u }, /* FUN_00461a30 */
    { 16, AS_STD, 0x461c80u, 0x461b30u }, /* FUN_00461c80 */
    { 17, AS_STD, 0x462150u, 0x461d80u }, /* FUN_00462150 */
    { 18, AS_STD, 0x462bd0u, 0x462250u }, /* FUN_00462bd0 */
    { 19, AS_STD, 0x462e90u, 0x462cd0u }, /* FUN_00462e90 */
    { 20, AS_TURN0, 0x4631c0u, 0x462f90u }, /* FUN_004631c0 */
    { 21, AS_STD, 0x463670u, 0x4632e0u }, /* FUN_00463670 */
    { 22, AS_STD, 0x463b50u, 0x463770u }, /* FUN_00463b50 */
    { 23, AS_STD, 0x464260u, 0x463c50u }, /* FUN_00464260 */
    { 24, AS_STD, 0x464580u, 0x464360u }, /* FUN_00464580 */
    { 25, AS_STD, 0x464b50u, 0x464680u }, /* FUN_00464b50 */
    { 26, AS_STD, 0x465060u, 0x464c50u }, /* FUN_00465060 */
    { 27, AS_DIE1, 0x4656f0u, 0x465160u }, /* FUN_004656f0 */
    { 28, AS_STD, 0x465db0u, 0x4657f0u }, /* FUN_00465db0 */
    { 29, AS_STD, 0x4662c0u, 0x465eb0u }, /* FUN_004662c0 */
    { 30, AS_STD, 0x466790u, 0x4663c0u }, /* FUN_00466790 */
    { 31, AS_STD, 0x466c70u, 0x466890u }, /* FUN_00466c70 */
    { 32, AS_STD, 0x467150u, 0x466d70u }, /* FUN_00467150 */
    { 33, AS_STD, 0x456b70u, 0x455d20u }, /* FUN_00456b70 */
    { 34, AS_NOAI, 0x456c70u, 0 },         /* FUN_00456c70 */
    { 35, AS_STD, 0x4674c0u, 0x467250u }, /* FUN_004674c0 */
    { 36, AS_STD, 0x4677b0u, 0x4675c0u }, /* FUN_004677b0 */
    { 37, AS_CLAMPZ, 0x467be0u, 0x4678b0u }, /* FUN_00467be0 */
    { 38, AS_STD, 0x467fe0u, 0x467d10u }, /* FUN_00467fe0 */
    { 39, AS_STD, 0x468350u, 0x4680e0u }, /* FUN_00468350 */
    { 40, AS_STD, 0x468810u, 0x468450u }, /* FUN_00468810 */
    { 41, AS_LIGHT, 0x469070u, 0x468910u }, /* FUN_00469070 */
    { 42, AS_STD, 0x469380u, 0x469210u }, /* FUN_00469380 */
    { 43, AS_NOAI, 0x456d60u, 0 },         /* FUN_00456d60 */
    { 44, AS_STD, 0x4695d0u, 0x469480u }, /* FUN_004695d0 */
    { 45, AS_STD, 0x469ab0u, 0x4696d0u }, /* FUN_00469ab0 */
    { 46, AS_ZMIN, 0x46adf0u, 0x469bb0u }, /* FUN_0046adf0 */
    { 47, AS_SNAP8, 0x46b650u, 0x46af10u }, /* FUN_0046b650 */
    { 48, AS_STD, 0x456e50u, 0x455f70u }, /* FUN_00456e50 */
    { 49, AS_STD, 0x46c1f0u, 0x46b910u }, /* FUN_0046c1f0 */
    { 50, AS_STD, 0x4577f0u, 0x457400u }, /* FUN_004577f0 */
    { 51, AS_STD, 0x457a00u, 0x4578f0u }, /* FUN_00457a00 */
    { 52, AS_STD, 0x457d70u, 0x457b00u }, /* FUN_00457d70 */
    { 53, AS_NOAI, 0x456f50u, 0 },         /* FUN_00456f50 */
    { 54, AS_NOAI, 0x457040u, 0 },         /* FUN_00457040 */
    { 55, AS_STD, 0x458070u, 0x457e70u }, /* FUN_00458070 */
    { 56, AS_NOAI, 0x457130u, 0 },         /* FUN_00457130 */
    { 57, AS_NOAI, 0x457220u, 0 },         /* FUN_00457220 */
    { 58, AS_NOAI, 0x457310u, 0 },         /* FUN_00457310 */
    { 59, AS_STD, 0x4586d0u, 0x458170u }, /* FUN_004586d0 */
    { 60, AS_STD, 0x4589b0u, 0x4587d0u }, /* FUN_004589b0 */
    { 61, AS_HUD, 0x45ab10u, 0x458ab0u }, /* FUN_0045ab10 */
    { 62, AS_BF4, 0x45b260u, 0x45aca0u }, /* FUN_0045b260 */
    { 63, AS_BF4, 0x45b560u, 0x45b370u }, /* FUN_0045b560 */
    { 64, AS_STD, 0x45bdb0u, 0x45b670u }, /* FUN_0045bdb0 */
    { 65, AS_BF4, 0x45c450u, 0x45beb0u }, /* FUN_0045c450 */
    { 66, AS_BF4, 0x45cb50u, 0x45c560u }, /* FUN_0045cb50 */
    { 67, AS_BF4, 0x45d2c0u, 0x45cc60u }, /* FUN_0045d2c0 */
    { 68, AS_STD, 0x45db50u, 0x45d3d0u }, /* FUN_0045db50 */
    { 69, AS_STD, 0x45e210u, 0x45dc50u }, /* FUN_0045e210 */
    { 70, AS_STD, 0x45e890u, 0x45e310u }, /* FUN_0045e890 */
    { 71, AS_C10, 0x456610u, 0x4563c0u }, /* FUN_00456610 */
    { 72, AS_C10, 0x456970u, 0x456720u }, /* FUN_00456970 */
};

const uint16_t g_actor_sites[AS_FORMS][16] = {
    { 0x2c, 0x38, 0x64, 0x81, 0x88, 0x8f, 0x98, 0xa0, 0xa7, 0xbd, 0xc7, 0xce, 0xdb, 0xec },         /* AS_STD (state 3) */
    { 0x2c, 0x38, 0x64, 0x81, 0x88, 0x91, 0x99, 0xa0, 0xb6, 0xc0, 0xc7, 0xd4, 0xe5 },               /* AS_NOAI (state 6) */
    { 0x0d, 0x3b, 0x47, 0x73, 0x90, 0x97, 0x9e, 0xa7, 0xaf, 0xb6, 0xcc, 0xd6, 0xdd, 0xea, 0xfb },   /* AS_BF4 (state 62) */
    { 0x0d, 0x3b, 0x47, 0x73, 0x90, 0x97, 0x9e, 0xa7, 0xaf, 0xb6, 0xcc, 0xd6, 0xdd, 0xea, 0xfb },   /* AS_C10 (state 71) */
    { 0x33, 0x3f, 0x6b, 0x88, 0x8f, 0x96, 0x9f, 0xa7, 0xae, 0xc4, 0xce, 0xd5, 0xe2, 0xf3 },         /* AS_DIE1 (state 27) */
    { 0x2c, 0x38, 0x64, 0x81, 0x88, 0x8f, 0x98, 0xa0, 0xa7, 0xbd, 0xc7, 0xce, 0xfe, 0x10f },        /* AS_TURN0 (state 20) */
    { 0x4d, 0x59, 0x84, 0xa1, 0xa8, 0xaf, 0xb8, 0xbf, 0xc6, 0xdc, 0xe6, 0xed, 0x162, 0x172, 0x182 },     /* AS_LIGHT (state 41) */
    { 0x0d, 0x3b, 0x47, 0x73, 0x90, 0x97, 0x9e, 0xa7, 0xaf, 0xb6, 0xcc, 0x11f, 0x126, 0x12d, 0x173, 0x184 },   /* AS_HUD (61) */
    { 0x2c, 0x38, 0x64, 0x81, 0x88, 0x8f, 0x98, 0xa0, 0xa7, 0xbd, 0xc7, 0xce, 0x114, 0x125 },       /* AS_CLAMPZ (37) */
    { 0x2c, 0x38, 0x64, 0x81, 0x88, 0x8f, 0x98, 0xa0, 0xa7, 0xbd, 0xc7, 0xce, 0x29c, 0x2ac },       /* AS_SNAP8 (47) */
    { 0x2c, 0x38, 0x64, 0x81, 0x88, 0x8f, 0x98, 0xa0, 0xa7, 0xbd, 0xc7, 0xce, 0xfb, 0x10c } };      /* AS_ZMIN (46) */
const uint8_t g_actor_ai_site[AS_FORMS] = { 0x81, 0, 0x90, 0x90, 0x88, 0x81, 0xa1, 0x90, 0x81, 0x81, 0x81 };

/* FUN_0045ed60 and the other g_actor_shells entries: the template (see gactor.h); AS_BF4 / AS_C10: while 0x579bf4 /
 * 0x579c10 is 0, state 1's update instead (a tail call). The view-cone test: +0x3AC set and +0x16C bit 24 clear, outside
 * a cone of 5 (0x456380 false). Dying: hp below 1 (fcomp 1.0, hp: jnz — NaN lives). AS_LIGHT (FUN_00469070, state 41:
 * Noodollon, kind 52): unfrozen and drawing, after the body, point light 1 at its position (0x436240), the colour a
 * function static (0.25, 0.75, 0.25, 0: set once, under an SEH frame), terms 8 and 3 (.rdata 0x52d628, 0x531298). AS_HUD
 * (FUN_0045ab10, state 61): AS_BF4 + the boss bar after the hit test and the y clamp after the body (0x579bf4 re-read).
 * AS_CLAMPZ (FUN_00467be0, state 37, enemy record 0x22): after the body, in a boss fight (0x579c5c), z above 7.325 (fcomp
 * qword .rdata 0x531518, test 41h jnz) set to 7.325f (0x531514), below −4 (0x52fd64; fcom, test 41h jnz) −4 — NaN kept.
 * AS_SNAP8 (FUN_0046b650, state 47 = Kishcarin, enemy record 0x2c): after the body ai.turn0 = yaw; then (frozen too) the
 * yaw snapped (snap8), the environment, the draw (a call), the yaw = ai.turn0 again (fld; fstp: the bits).
 * AS_ZMIN (FUN_0046adf0, state 46 = Majunun, kind 57, enemy record 0x2b): after the body, in a boss fight (0x579c5c), z
 * below −2.75 (.rdata 0x531578; fld, fcom, test 41h jnz: NaN kept) set to −2.75. */

static const volatile double s_k25 = 25.0, s_k0 = 0.0, s_k180 = 180.0;   /* .rdata 0x52dd18, 0x52d028, 0x52ec48: loaded, so
                                                                           * gcc keeps retail's arithmetic */
/* state 47's yaw snap: the first interval [lo, hi) that holds the yaw (y ≥ lo: fcompp test 1 jnz; y < hi: test 5 jp — NaN
 * in none) sets it, none leaves it. The intervals (doubles of floats, .rdata 0x52c0a8 0x5311f8 0x531620 … 0x5315e8) by 45°
 * from −180° (−155° … −5°), but [0, 90°) → 270°, [90°, 180°) → 0 and [−180°, −155°) → 0; [−5°, 0), ≥ 180° and < −180°
 * kept (quirk #79). −180° is computed: (25 × 0 − 180) × π/180 on the x87 under the control word — at the in-game 24-bit
 * precision −3.14159274f (= the float −π), at 53 bits −3.1415926292538 (a yaw of exactly −π then kept). */
static void snap8(gplayer *a)
{
    const long double y = a->yaw;
    const long double lo180 = ((long double)s_k25 * s_k0 - s_k180) * 0x1.1df46ap-6;   /* .rdata 0x52c010 (double)(float)(π/180) */
    float v;
    if (y >= 0.0L && y < 0x1.921fb6p+0) v = 0x1.2d97c8p+2f;                  /* 0x5315e0 4.712389f */
    else if (y >= 0x1.921fb6p+0 && y < 0x1.921fb6p+1) v = 0.0f;               /* fldz */
    else if (y >= lo180 && y < -0x1.5a45f85cp+1) v = 0.0f;
    else if (y >= -0x1.5a45f85cp+1 && y < -0x1.226c3ba8p+1) v = 0x1.921fb6p-1f;   /* 0x5312b0 π/4 */
    else if (y >= -0x1.226c3ba8p+1 && y < -0x1.d524fde8p+0) v = 0x1.921fb6p+0f;   /* 0x531608 π/2 */
    else if (y >= -0x1.d524fde8p+0 && y < -0x1.6571848p+0) v = 0x1.2d97c8p+1f;    /* 0x53155c 3π/4 */
    else if (y >= -0x1.6571848p+0 && y < -0x1.eb7c163p-1) v = 0x1.921fb6p+1f;     /* 0x5312b4 π */
    else if (y >= -0x1.eb7c163p-1 && y < -0x1.0c15236p-1) v = 0x1.f6a7a2p+1f;     /* 0x531558 5π/4 */
    else if (y >= -0x1.0c15236p-1 && y < -0x1.6571848p-4) v = 0x1.2d97c8p+2f;     /* 0x5315e0 3π/2 */
    else return;
    a->yaw = v;
}

void actor_shell(gplayer *a, uint32_t k)
{
    const gactor_shell *s = &g_actor_shells[k];
    const gactor_refs *g = &g_gactor;
    const gactor_calls *c = &g_gactor_calls;
    if (((s->kind == AS_BF4 || s->kind == AS_HUD) && !*g->bf4) || (s->kind == AS_C10 && !*g->c10)) { c->state1(a); return; }
    if (!*g->paused2) {
        if (*g->whole) {
            if (1.0f > a->stats.hp) {
                if (s->kind == AS_DIE1) a->flags16c |= 1u;              /* state 27 (0x46571c): no shadow first */
                c->dying(a);
                c->sub870((uint8_t *)a + 0x870, a);
            } else {
                uint8_t out = 0;
                if (a->culled && !(a->flags16c & 0x1000000u) && !c->in_cone(a->pos, 5.0f)) out = 1;   /* .rdata 0x5312dc */
                if (!*g->calm && !out) {
                    if (s->kind != AS_NOAI) c->ai(a, s->ai);
                    c->u454f10(a);
                    c->u453b60(a);
                } else c->idle(a);
            }
            c->move(a);
            c->push(a);
            c->hit(1, a, a->pos, a->yaw);
            if (s->kind == AS_HUD && !a->ai.unk_784 && a->stats.hp != a->ai.bar_hp) {   /* state 61 (0x45abe4): fucompp, test ah 44h
                                                                                 * jnp — NaN enters */
                a->ai.bar_hp = a->stats.hp;
                hud_set(g->hud, a->id, 6, a->stats.hp, a->stats.max_hp);
            }
            c->u44b810(a);
        } else c->move(a);
        if (s->kind == AS_HUD && *g->bf4) {                              /* state 61 (0x45ac42): z kept in −13.5 .. 5.75 ([esi+58h]) */
            if (a->pos[2] > 5.75f) a->pos[2] = 5.75f;                    /* .rdata 0x531378: fcom, test ah 5, jp (NaN kept) */
            if ((long double)a->pos[2] < -13.5) a->pos[2] = -13.5f;      /* qword 0x531370, .rdata 0x53136c */
        }
        if (s->kind == AS_CLAMPZ && *g->boss_on) {                       /* state 37 (0x467cb3) */
            if (a->pos[2] > 0x1.d4ccccp+2) a->pos[2] = 0x1.d4ccccp+2f;
            if (-4.0f > a->pos[2]) a->pos[2] = -4.0f;
        }
        if (s->kind == AS_ZMIN && *g->boss_on && -2.75f > a->pos[2]) a->pos[2] = -2.75f;   /* state 46 (0x46aec3) */
        if (s->kind == AS_SNAP8) memcpy(&a->ai.turn0, &a->yaw, 4);      /* state 47 (0x46b723) */
        if (s->kind == AS_TURN0) {                                      /* state 20 (0x463293): motion 7 keeps the yaw */
            if (a->spr.id == 7) memcpy(&a->yaw, &a->ai.turn0, 4);       /* fld; fstp: the floats' bits through x87 */
            else memcpy(&a->ai.turn0, &a->yaw, 4);
        }
        if (s->kind == AS_LIGHT && *g->follow) {                         /* state 41 (0x469162) */
            if (!(*g->light_once & 1u)) {
                *g->light_once |= 1u;
                g->light_rgba[0] = 0.25f;                               /* .rdata 0x52d66c (fst) */
                g->light_rgba[1] = 0.75f;                               /* 0x52dd54 */
                g->light_rgba[2] = 0.25f;                               /* the first's fstp */
                g->light_rgba[3] = 0.0f;                                /* fldz */
            }
            c->light(1, a->pos, g->light_rgba, 8.0f, 3.0f);             /* .rdata 0x52d628, 0x531298 */
        }
    }
    if (s->kind == AS_SNAP8) snap8(a);                                  /* 0x46b72f */
    if (a == *g->subject) c->env();
    if (*g->follow) c->draw(a);
    if (s->kind == AS_SNAP8) memcpy(&a->yaw, &a->ai.turn0, 4);          /* 0x46b901 */
}

/* FUN_0044e870 (state 1): the template's NPC / player form — frozen by 0x577d07; dying, 0x44d0e0 and 0x404790; alive, the
 * first player 0x452680, the others 0x44e4c0; then the motion, the push-apart, 0x44b810 (no AI, no hit test) */
void actor_state1(gplayer *a)
{
    const gactor_refs *g = &g_gactor;
    const gactor_calls *c = &g_gactor_calls;
    if (!*g->paused) {
        if (*g->whole) {
            if (1.0f > a->stats.hp) {
                c->dying1(a);
                c->sub870((uint8_t *)a + 0x870, a);
            } else if (a == g->players[0]) c->player1(a);
            else c->idle(a);
            c->move(a);
            c->push(a);
            c->u44b810(a);
        } else c->move(a);
    }
    if (a == *g->subject) c->env();
    if (*g->follow) c->draw(a);
}

/* FUN_00452730 (state 0: the player's update; a C++ EH frame for its function-static, a /GS cookie): frozen by 0x577d07;
 * on a whole sub-step, alive (hp ≥ 1: fcomp 1.0, hp: jnz — NaN alive) 0x452550, else 0x44ecf0; the motion, the push-apart,
 * the hit test (attacks the enemies: 0), in mode 5 (+0x4C8) push_v zeroed (from .rdata 0x537390 [3], zeros), 0x44b810; not
 * whole, the motion only. Landed since the last whole sub-step (touch bit 0): touch cleared; unless +0x46D / +0x46E the
 * landing's 0x44b710 (+0x584); +0x968 = 0; with +0x677 a weapon-change effect by the motion id (0x107 / 0x10E / 0x115:
 * 4 / 2 / 3 below 6 of 0x579a34 / 0x579a44 / 0x579a54, else 84 / 82 / 83; 0x11C: 85), +0x677 cleared — an effect (0x429a20
 * at 0.6 ahead along the yaw, 0.2 above the ground, its static scale 0.75 set once) or +0x494's bit 0 toggled. While
 * 0x579ce4 the position is clamped to the box 0x5799bc..0x5799c8 (x, z). Then as the template: the environment, the draw. */
void actor_state0(gplayer *a)
{
    const gactor_refs *g = &g_gactor;
    const gactor_calls *c = &g_gactor_calls;
    if (!*g->paused) {
        if (*g->whole) {
            if (1.0f > a->stats.hp) c->dying0(a);
            else c->alive0(a);
            c->move(a);
            c->push(a);
            c->hit(0, a, a->pos, a->yaw);
            if (a->mot_class == 5) memcpy(a->push_v, g->zero3, 12);         /* fld; fstp: the floats' bits through x87 */
            c->u44b810(a);
        } else c->move(a);
        if (a->touch & 1) {
            a->touch = 0;
            if (!a->wading && !a->under) c->land(a, a->unk_584);
            int32_t fx = 0;
            a->spr.unk_f8 = 0;                                                /* +0x968 */
            if (a->unk_677) {
                switch (a->spr.id) {
                case 0x107: fx = (uint32_t)g_ps->equip.sword[0].level < 6u ? 4 : 84; break;
                case 0x10e: fx = (uint32_t)g_ps->equip.sword[1].level < 6u ? 2 : 82; break;
                case 0x115: fx = (uint32_t)g_ps->equip.sword[2].level < 6u ? 3 : 83; break;
                case 0x11c: fx = 85; break;
                }
            }
            a->unk_677 = 0;
            if (fx) {
                float at[3], zero[3];
                at[0] = a->pos[0];
                at[2] = a->pos[2];
                at[1] = xf32((long double)a->ground_y + 0x1.99999ap-3);      /* .rdata 0x52feb8 (double)0.2f */
                at[0] = xf32(x87_fcos(a->yaw) * 0x1.333334p-1 + at[0]);      /* 0x44e910; .rdata 0x5311d0 (double)0.6f */
                at[2] = xf32(x87_fsin(a->yaw) * 0x1.333334p-1 + at[2]);      /* 0x44e900 */
                if (!(*g->fx_guard & 1)) {
                    *g->fx_guard |= 1;
                    g->fx_scale[0] = g->fx_scale[1] = g->fx_scale[2] = 0.75f; /* .rdata 0x52dd54 */
                }
                memcpy(zero, g->zero3, 12);
                c->effect(fx, at, zero, g->fx_scale, a->under, 0, &a->stats, 0.0f, 1.0f, 0, 0, -1);
            } else a->unk_494 ^= 1;
        }
        if (*g->clamp_on) {
            const float *b = g->clamp;                                        /* 0x5799bc: min x, min z, max x, max z */
            if (b[0] > a->pos[0]) a->pos[0] = b[0];                           /* fcom: test ah 41h (NaN: kept) */
            if (b[2] < a->pos[0]) a->pos[0] = b[2];                           /* test ah 5, jp (NaN: kept) */
            if (b[1] > a->pos[2]) a->pos[2] = b[1];
            if (b[3] < a->pos[2]) a->pos[2] = b[3];
        }
    }
    if (a == *g->subject) c->env();
    if (*g->follow) c->draw(a);
}

/* FUN_0044e520 (state 73: Olha on Moon Beach, kind 163 — 0x449d20 sets it; a /GS cookie): state 1's body (frozen by
 * 0x577d07), then on a whole sub-step her follow of the first player P. Busy (0x5a1d38 + 0x5a1d3c non-zero): with 0x579d14
 * she faces P (unk_448 0, the heading atan2(dz, dx) to P, a float; look 0), and the timer is 50. Else P's point (dwords)
 * becomes wander.to while P is north of z −17.5 (fld −17.5f fcomp, test 5 jp: NaN not), d = to − pos (floats). The timer
 * (+0x5A4) running: down by one; at 0 a ray from her along (walk_to x, her y, walk_to z) − pos — a hit (0x437aa0) stops the
 * walk (unk_448 0) — and random % 100 below 30 turns her to atan2(d z, d x) (look 0). Stopped (unk_448 == 0: fcomp test 44h
 * jp, NaN not): |d|² (d1² + d0², + d2², a float) above 17.639997 (.rdata 0x5310ec; test 41h jnz: NaN not) — a clear ray
 * along d (no hit) walks her to wander.to (walk_to x, z; unk_448 9, unk_44c 1); else random % 100: below 6 she faces P,
 * below 9 a random heading in [0, 2π) (0x429130; .rdata 0x5310e8), each look 0; then the timer 50. Then (every whole
 * sub-step, not frozen) z kept ≥ −17.5 (fcom test 41h jnz: NaN kept). The environment and the draw (a call) as state 1 */
void actor_state73(gplayer *a)
{
    const gactor_refs *g = &g_gactor;
    const gactor_calls *c = &g_gactor_calls;
    if (!*g->paused) {
        if (*g->whole) {
            if (1.0f > a->stats.hp) {
                c->dying1(a);
                c->sub870((uint8_t *)a + 0x870, a);
            } else if (a == g->players[0]) c->player1(a);
            else c->idle(a);
            c->move(a);
            c->push(a);
            c->u44b810(a);
        } else c->move(a);
        if (*g->whole) {
            const float *P = g->players[0]->pos;
            int reset = 1;
            if ((uint32_t)*g->busy_b + (uint32_t)*g->busy_a) {        /* add ecx, eax: their sum */
                if (*g->face_on) {
                    a->unk_448 = 0.0f;
                    const float dz = xf32((long double)P[2] - a->pos[2]);
                    const float dx = xf32((long double)P[0] - a->pos[0]);
                    a->heading = xf32(crt_atan2(dz, dx));
                    a->look = 0;
                }
            } else {
                if (-17.5f < P[2]) memcpy(a->wander.to, P, 12);          /* .rdata 0x5310f0 */
                float d[3];
                d[0] = xf32((long double)a->wander.to[0] - a->pos[0]);
                d[1] = xf32((long double)a->wander.to[1] - a->pos[1]);
                d[2] = xf32((long double)a->wander.to[2] - a->pos[2]);
                gray ray;
                if (a->follow_t) {
                    reset = 0;
                    if (!--a->follow_t) {
                        float e[3], v[3];
                        e[0] = a->walk_to[0];
                        e[1] = a->pos[1];
                        e[2] = a->walk_to[1];
                        v[0] = xf32((long double)e[0] - a->pos[0]);
                        v[1] = xf32((long double)e[1] - a->pos[1]);
                        v[2] = xf32((long double)e[2] - a->pos[2]);
                        ray_init(&ray, a->pos, v);
                        if (ray_cast_a(&ray)) a->unk_448 = 0.0f;
                        if ((int32_t)random_u15() % 100 < 30) {
                            const float h = xf32(crt_atan2(d[2], d[0]));
                            a->look = 0;
                            a->heading = h;
                        }
                    }
                } else if (0.0f == a->unk_448) {
                    const float s = xf32(((long double)d[1] * d[1] + (long double)d[0] * d[0]) + (long double)d[2] * d[2]);
                    if (s > 0x1.1a3d6ep+4f) {
                        ray_init(&ray, a->pos, d);
                        if (!ray_cast_a(&ray)) {
                            a->walk_to[0] = a->wander.to[0];
                            a->walk_to[1] = a->wander.to[2];
                            a->unk_448 = 9.0f;                           /* .rdata 0x5308f0 */
                            a->unk_44c = 1.0f;
                        }
                    } else {
                        const int32_t r = (int32_t)random_u15() % 100;
                        if (r < 6) {
                            const float dz = xf32((long double)P[2] - a->pos[2]);
                            const float dx = xf32((long double)P[0] - a->pos[0]);
                            a->heading = xf32(crt_atan2(dz, dx));
                            a->look = 0;
                        } else if (r < 9) {
                            a->heading = random_range(0.0f, 0x1.921fb6p+2f);
                            a->look = 0;
                        }
                    }
                } else reset = 0;
            }
            if (reset) a->follow_t = 50;
        }
        if (-17.5f > a->pos[2]) a->pos[2] = -17.5f;
    }
    if (a == *g->subject) c->env();
    if (*g->follow) c->draw(a);
}
