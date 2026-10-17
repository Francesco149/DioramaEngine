/* gactor.c — GoActor's per-state updates. See gactor.h. */
#include "gactor.h"
#include "gregion.h"

static uint8_t s_paused, s_paused2, s_whole, s_follow;
static gplayer *s_players[3], *s_subject;
static int32_t s_calm, s_bf4, s_c10;
gactor_refs g_gactor = { &s_paused, &s_paused2, &s_whole, &s_follow, s_players, &s_subject, &s_calm, &s_bf4, &s_c10 };
/* PORT-DEBT(actor-calls, stub, 0x44a810): the template's callees (the death, the AI routines, the motion, the push-apart,
 * the hit test, the draw step, …) are not ported — the port's own build runs none of them */
static void no_a(gplayer *a) {}
static void no_o(void *o, gplayer *a) {}
static int no_cone(const float *pos, float r) { return 1; }
static void no_ai(gplayer *a, uint32_t va) {}
static int32_t no_hit(int32_t players, void *o, const float *at, float r) { return 0; }
gactor_calls g_gactor_calls = { no_a, no_o, no_cone, no_ai, no_a, no_a, no_a, no_a, no_a, no_hit, no_a, no_a, no_a, no_a, no_a };

/* the template states (generated from the IDA listing: each state's update byte-identical to its form's reference —
 * state 3 / 6 / 62 / 71 — but for its call targets; rhost checks the bytes at start-up) */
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
    { 21, AS_STD, 0x463670u, 0x4632e0u }, /* FUN_00463670 */
    { 22, AS_STD, 0x463b50u, 0x463770u }, /* FUN_00463b50 */
    { 23, AS_STD, 0x464260u, 0x463c50u }, /* FUN_00464260 */
    { 24, AS_STD, 0x464580u, 0x464360u }, /* FUN_00464580 */
    { 25, AS_STD, 0x464b50u, 0x464680u }, /* FUN_00464b50 */
    { 26, AS_STD, 0x465060u, 0x464c50u }, /* FUN_00465060 */
    { 28, AS_STD, 0x465db0u, 0x4657f0u }, /* FUN_00465db0 */
    { 29, AS_STD, 0x4662c0u, 0x465eb0u }, /* FUN_004662c0 */
    { 30, AS_STD, 0x466790u, 0x4663c0u }, /* FUN_00466790 */
    { 31, AS_STD, 0x466c70u, 0x466890u }, /* FUN_00466c70 */
    { 32, AS_STD, 0x467150u, 0x466d70u }, /* FUN_00467150 */
    { 33, AS_STD, 0x456b70u, 0x455d20u }, /* FUN_00456b70 */
    { 34, AS_NOAI, 0x456c70u, 0 },         /* FUN_00456c70 */
    { 35, AS_STD, 0x4674c0u, 0x467250u }, /* FUN_004674c0 */
    { 36, AS_STD, 0x4677b0u, 0x4675c0u }, /* FUN_004677b0 */
    { 38, AS_STD, 0x467fe0u, 0x467d10u }, /* FUN_00467fe0 */
    { 39, AS_STD, 0x468350u, 0x4680e0u }, /* FUN_00468350 */
    { 40, AS_STD, 0x468810u, 0x468450u }, /* FUN_00468810 */
    { 42, AS_STD, 0x469380u, 0x469210u }, /* FUN_00469380 */
    { 43, AS_NOAI, 0x456d60u, 0 },         /* FUN_00456d60 */
    { 44, AS_STD, 0x4695d0u, 0x469480u }, /* FUN_004695d0 */
    { 45, AS_STD, 0x469ab0u, 0x4696d0u }, /* FUN_00469ab0 */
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

const uint8_t g_actor_sites[4][16] = {
    { 0x2c, 0x38, 0x64, 0x81, 0x88, 0x8f, 0x98, 0xa0, 0xa7, 0xbd, 0xc7, 0xce, 0xdb, 0xec },         /* AS_STD (state 3) */
    { 0x2c, 0x38, 0x64, 0x81, 0x88, 0x91, 0x99, 0xa0, 0xb6, 0xc0, 0xc7, 0xd4, 0xe5 },               /* AS_NOAI (state 6) */
    { 0x0d, 0x3b, 0x47, 0x73, 0x90, 0x97, 0x9e, 0xa7, 0xaf, 0xb6, 0xcc, 0xd6, 0xdd, 0xea, 0xfb },   /* AS_BF4 (state 62) */
    { 0x0d, 0x3b, 0x47, 0x73, 0x90, 0x97, 0x9e, 0xa7, 0xaf, 0xb6, 0xcc, 0xd6, 0xdd, 0xea, 0xfb } }; /* AS_C10 (state 71) */
const uint8_t g_actor_ai_site[4] = { 0x81, 0, 0x90, 0x90 };

/* FUN_0045ed60 and the other g_actor_shells entries: the template (see gactor.h); AS_BF4 / AS_C10: while 0x579bf4 /
 * 0x579c10 is 0, state 1's update instead (a tail call). The view-cone test: +0x3AC set and +0x16C bit 24 clear, outside
 * a cone of 5 (0x456380 false). Dying: hp below 1 (fcomp 1.0, hp: jnz — NaN lives). */
void actor_shell(gplayer *a, uint32_t k)
{
    const gactor_shell *s = &g_actor_shells[k];
    const gactor_refs *g = &g_gactor;
    const gactor_calls *c = &g_gactor_calls;
    if ((s->kind == AS_BF4 && !*g->bf4) || (s->kind == AS_C10 && !*g->c10)) { c->state1(a); return; }
    if (!*g->paused2) {
        if (*g->whole) {
            if (1.0f > a->stats.hp) {
                c->dying(a);
                c->sub870((uint8_t *)a + 0x870, a);
            } else {
                uint8_t out = 0;
                if (a->unk_3ac && !(a->flags16c & 0x1000000u) && !c->in_cone(a->pos, 5.0f)) out = 1;   /* .rdata 0x5312dc */
                if (!*g->calm && !out) {
                    if (s->kind != AS_NOAI) c->ai(a, s->ai);
                    c->u454f10(a);
                    c->u453b60(a);
                } else c->idle(a);
            }
            c->move(a);
            c->push(a);
            c->hit(1, a, a->pos, a->yaw);
            c->u44b810(a);
        } else c->move(a);
    }
    if (a == *g->subject) genv_update();
    if (*g->follow) c->draw(a);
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
    if (a == *g->subject) genv_update();
    if (*g->follow) c->draw(a);
}
