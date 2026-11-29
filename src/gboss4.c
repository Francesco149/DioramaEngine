/* gboss4.c — GoBoss4 (Orjugan). See gboss4.h. x87: each retail `fstp dword` forced (xf32); values kept on the x87 stack
 * long double; sums not reassociated (operands of one + or × may swap: exact either way); every compare as retail orders it,
 * its NaN case noted where it decides (`fcom a; fnstsw; test ah, 41h; jne` = enter only when a > b; `test ah, 5; jp` = enter
 * only when a < b; `test ah, 44h; jnp` = skip only when equal; `test ah, 1; jne` = skip when a < b or unordered); __ftol2_sse is
 * crt_ftol, the inline `fldcw | 0C00h; fistp qword` truncation trunc64; the qword constants are hex doubles (their .rdata VA
 * beside). The inlined generator draws (index check → reload 0x40c550 → the tempered top bits, in either of retail's two
 * spellings) are random_u15 (the same word, the same order). Compile-only draft: not run in rhost yet. */
#include "gboss4.h"
#include "gxx2.h"
#include <math.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gactmove.h"
#include "gactnew.h"
#include "gaistep.h"
#include "gboss1.h"
#include "gboss2.h"
#include "gcache.h"
#include "gcast.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "genemy_d.h"
#include "gmodel.h"
#include "gmotion.h"
#include "gobj.h"
#include "gres.h"
#include "gscr_actor.h"
#include "gscr_scene.h"
#include "gshadow.h"
#include "gsound.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "pacer.h"
#include "ranim.h"
#include "rflush.h"
#include "rfx.h"
#include "rgoxx.h"
#include "rhud.h"
#include "rlocus.h"
#include "rscene.h"
#include "rstate.h"
#include "rterror.h"
#include "rview.h"
#include "rxform.h"
#include "sysapi.h"
#include "retail_data.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
/* `fldcw | 0C00h; fistp qword`: truncated toward 0, the low dword */
static inline uint32_t trunc64(long double x) { return (uint32_t)(int64_t)x; }
static inline float ctx_f(const rmesh_ctx *c, uint32_t off) { float v; memcpy(&v, (const uint8_t *)c + off, 4); return v; }
static inline uint32_t fbits(float f) { uint32_t b; memcpy(&b, &f, 4); return b; }
#define I32(p, off) (*(int32_t *)((uint8_t *)(p) + (off)))

#define PI_D 0x1.921fb6p+1                /* qword 0x5311f8: (double)(float)π */
#define C001 0x1.47ae14p-7                /* qword 0x531588: (double)0.01f */
#define C0005 0x1.47ae14p-8               /* qword 0x531470: (double)0.005f */
#define C002 0x1.47ae14p-6                /* qword 0x52ff80: (double)0.02f */

static uint8_t s_paused, s_whole, s_follow, s_no_exit;
static struct gplayer *s_players[3];
static int32_t s_ta_run, s_ta_on, s_boss_on, s_won, s_shake_n, s_cam_mode, s_load_code;
static float s_shake[3], s_cam_rate, s_blur, s_blur_rate, s_light[4];
static rflash s_flash;
static uint32_t s_seq, s_guard_ai, s_guard, s_mirror_tex;
static float s_fist_at[3], s_die_sc[3], s_joint_sc[3], s_joint_sc2[3], s_fade_at[3], s_fade_sc[3], s_down[3];
static const float s_up[3] = { 0.0f, 1.0f, 0.0f };                    /* .data 0x569a88 */
static const float s_probe_dn[3] = { 0.0f, -50.0f, 0.0f };            /* .data 0x5677cc */
static const float s_probe_up[3] = { 0.0f, 50.0f, 0.0f };             /* .data 0x5677d8 */
static const float s_sweep_sc[3] = { 4.5f, 4.5f, 4.5f };              /* .data 0x567f48 */
RETAIL_STATIC(0x567f58, const float, s_sum_at, [8][3]) = {                                 /* .data 0x567f58 (rhost checks it) */
    { -6.0f, 0x1.133334p+2f, 99.0f }, { -0x1.666666p+2f, 0x1.b33334p+2f, 99.0f }, { -0x1.0cccccp+2f, 0x1.166666p+3f, 99.0f },
    { -0x1.59999ap+0f, 0x1.363d70p+3f, 99.0f }, { 0x1.59999ap+0f, 0x1.363d70p+3f, 99.0f }, { 0x1.0cccccp+2f, 0x1.166666p+3f, 99.0f },
    { 0x1.666666p+2f, 0x1.b33334p+2f, 99.0f }, { 6.0f, 0x1.133334p+2f, 99.0f } };
static const char *const s_models[3] = { "data\\enemy\\boss4\\boss4.ymo", "data\\enemy\\boss4\\boss4r.ymo",
                                         "data\\enemy\\boss4\\boss4l.ymo" };   /* .rdata 0x5323d8 0x5323f4 0x532410 */
RETAIL_STATIC(0x53239c, const uint16_t, s_sounds, [12]) = { 120, 119, 117, 116, 115, 118, 104, 166, 164, 265, 271, 263 };
RETAIL_STATIC(0x5324fc, const int8_t, s_spot_vol, [25]) = { 0, 0, 12, 13, 14, 15, 16, 17, 18, 19, 20, 10, 11, 0, 12, 13, 14, 15, 16, 17, 18, 19, 20,
                                       10, 11 };
RETAIL_STATIC(0x5324e0, const int32_t, s_keys_r, [4]) = { 9, 25, 42, 59 };
RETAIL_STATIC(0x5324cc, const int32_t, s_keys_l, [5]) = { 3, 17, 34, 51, 69 };
static const char *const s_nodes[16] = { "f_0005", "f_0006", "f_0007", "f_0008", "f_0009", "f_0010", "f_0011", "f_0012",
                                         "f_0013", "f_0014", "f_0015", "f_0016", "f_0017", "f_0018", "f_0019", "f_0020" };
static void draw_cb(drawrec *r, uint32_t arg) { boss4_draw(r, (bs4_boss *)(uintptr_t)arg); }
bs4_refs g_bs4 = { &s_paused, &s_whole, &s_follow, &s_no_exit, s_players, 0, &s_ta_run, &s_ta_on, &s_boss_on, &s_won, s_shake,
                 &s_shake_n, &s_cam_mode, &s_cam_rate, &s_blur, &s_blur_rate, &s_flash, s_light, &s_seq, &s_guard_ai,
                 s_fist_at, s_die_sc, &s_guard, s_joint_sc, s_joint_sc2, s_fade_at, s_fade_sc, s_down, &s_mirror_tex,
                 &s_load_code, s_up, s_probe_dn, s_probe_up, s_sweep_sc, &s_sum_at[0][0], 0, s_models, s_sounds, s_spot_vol,
                 s_keys_r, s_keys_l, s_nodes, draw_cb };

static void xx28(gxx *x, const bs4_xx28 *r) { xx_ripples_setup(x, (const uint32_t *)(const void *)r); }   /* 0x4a2600 (gxx2.c) */
/* the CRT's `eh vector destructor iterator' (0x4fb2c2) over the controllers: the last first */
static void ctls_free_c(ranim_ctl *first, uint32_t stride, int32_t n)
{
    for (int32_t i = n - 1; i >= 0; i--) anim_ctl_reset((ranim_ctl *)(void *)((uint8_t *)first + stride * (uint32_t)i));
}
static void queue_c(void *q, const int32_t *d, uint32_t n, void *boss) { boss_script_cmd(q, d, n, boss); }
bs4_calls g_bs4_calls = {
    { fx_spawn, fx_spawn, fx_spawn }, { fx_spawn, fx_spawn }, { fx_spawn, fx_spawn }, { fx_spawn, fx_spawn },
    { fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn }, { fx_spawn, fx_spawn }, { fx_spawn, fx_spawn },
    { xx28, xx28, xx28 },
    fx_spawn, fx_spawn, fx_spawn, fx_spawn,
    actor_spawn, { actor_spawn, actor_spawn }, { actor_spawn, actor_spawn }, actor_spawn, actor_spawn,
    xx_projectile, anim_ctl_init, mirror_target, mirror_target, mirror_release, rc_release, mirror_release, mirror_release,
    ctls_free_c, ctls_free_c, queue_c, { boost_add, boost_add } };

static const float s_zero3[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537390 */
static const float s_ones3[3] = { 1.0f, 1.0f, 1.0f };   /* .rdata 0x537380 */
static const char s_f17[] = "f_0017";                   /* .rdata 0x5324f4 */

static struct gplayer *player(void) { return g_bs4.players[0]; }
static float dt(void) { return g_pacer_cfg->step; }    /* 0x56a030 */
/* the body's materials' alpha: ctx[0] +0x1B8 [ctx +0x5C] (0x80 bytes each), +0x5C */
static float *mat_alpha(rmesh_ctx *c, uint32_t i) { return (float *)(void *)(*(uint8_t **)((uint8_t *)c + 0x1b8) + 0x80u * i + 0x5c); }
static pstats *xstats(gxx *x) { return (pstats *)(void *)((uint8_t *)x + 0xd4); }   /* a spot's stats copy */
static float *node_at(D3DMATRIX *n) { return (float *)(void *)((uint8_t *)n + 0x30); }   /* (+0x30: retail adds it without
                                                                       * a NULL test) */

/* FUN_00478770: a summons — unless exits are off (0x577d05), one runs, or its wait (sum_t below 0) lasts: kind k from point 0 */
int32_t boss4_summon(bs4_boss *o, int32_t kind)
{
    if (!*g_bs4.no_exit && !o->sum_on && o->sum_t >= 0) {
        o->sum_on = 1;
        o->sum_kind = kind;
        o->sum_i = 0;
        o->sum_t = 0;
    }
    return 0;
}

/* one actor 29 at a summons point (deg 180, level 0x28), its sprite's diffuse 0xFFFFFF (alpha 0: it fades in) — no NULL test */
static void summon_one(bs4_spawn_fn *fn, const float *p)
{
    struct gplayer *a = fn(29, fbits(p[0]), fbits(p[1]), fbits(p[2]), 180, 0x28);
    a->d0 = 0xffffffu;
}

/* FUN_00479090: the summons' step — every 25th sub-step (signed) by its kind (jump table .text 0x479340, kind − 1): 1 / 3 the
 * points from the last (0x567fac − 12 i), 2 / 4 from the first, 5 / 6 both ends (i + 2), 7 / 8 both ends (i + 1; from 4: i × 2,
 * done); others all 8 at once. Done (i ≥ 8): off, a wait of 60 + 0..179. A wait counts up to 0 */
void boss4_summons(bs4_boss *o)
{
    if (o->sum_on) {
        const float *f = g_bs4.sum_at;
        switch (o->sum_kind) {
        case 1: case 3:
            if (o->sum_t % 25 == 0) {
                summon_one(g_bs4_calls.spawn_one, f + 3 * (7 - o->sum_i));
                o->sum_i += 1;
            }
            break;
        case 2: case 4:
            if (o->sum_t % 25 == 0) {
                summon_one(g_bs4_calls.spawn_one, f + 3 * o->sum_i);
                o->sum_i += 1;
            }
            break;
        case 5: case 6:
            if (o->sum_t % 25 == 0) {
                summon_one(g_bs4_calls.spawn_two[0], f + 3 * (7 - o->sum_i));
                summon_one(g_bs4_calls.spawn_two[1], f + 3 * o->sum_i);
                o->sum_i += 2;
            }
            break;
        case 7: case 8:
            if (o->sum_t % 25 == 0) {
                summon_one(g_bs4_calls.spawn_pair[0], f + 3 * (7 - o->sum_i));
                summon_one(g_bs4_calls.spawn_pair[1], f + 3 * o->sum_i);
                const int32_t i = ++o->sum_i;
                if (i >= 4) o->sum_i = 2 * i;
            }
            break;
        default:
            for (int32_t k = 0; k < 8; k++) summon_one(g_bs4_calls.spawn_all, f + 3 * k);
            o->sum_i = 8;
            break;
        }
        o->sum_t += 1;
        if (o->sum_i >= 8) {
            o->sum_on = 0;
            o->sum_t = -60 - (int32_t)random_u15() % 180;
        }
    }
    if (o->sum_t < 0) o->sum_t++;
}

/* FUN_00479360: sound 119 at the player; n rocks (GoXx sub 17, kind 60) from (x + −7.5..7.5, y + 15..25, z + −6..6) about
 * the player (read once), falling: speed 1/60 + 0..1/30 (qwords 0x531598 − 0x52d028 once, 0x531590), the direction (az, −1,
 * ax) normalised (ax, az in −0.01..0.01: qwords 0x52ff80 / 0x531588; the table root; 0: all 0); the projectile's spec (0,
 * 0.0040833335 (.rdata 0x53157c), 0, 1 | 0 0 0 | 0, 1, 61 (.rdata 0x53242c), 0, 0) */
void boss4_rocks(bs4_boss *o, uint32_t n)
{
    gs_play_at(119, player()->pos);
    const struct gplayer *pl = player();
    if (n == 0) return;
    const float k = xf32(0x1.111112p-5 - 0.0);                       /* qwords 0x531598, 0x52d028 */
    for (; n; n--) {
        const float dz = xf32(xf32((long double)random_f() * 12.0) - 6.0);   /* qwords 0x52daf0 / 0x52dd80 */
        const float dy = xf32(xf32((long double)random_f() * 10.0) + 15.0);  /* 0x52eb30 / 0x52bf50 */
        const float dx = xf32(xf32((long double)random_f() * 15.0) - 7.5);   /* 0x52bf50 / 0x5312e0 */
        const float x = xf32((long double)dx + pl->pos[0]);
        const float y = xf32((long double)pl->pos[1] + dy);
        const float z = xf32((long double)pl->pos[2] + dz);
        const float sp = xf32(xf32(xf32((long double)random_f() * k) + 0.0) + 0x1.111112p-6);
        const float ax = xf32(xf32((long double)random_f() * C002) - C001);
        const float az = xf32(xf32((long double)random_f() * C002) - C001);
        const float s = xf32((long double)ax * ax + ((long double)az * az + 1.0));
        const float d = sqrt_tab(s);
        float vx, vy, vz;
        if (d == 0.0f) {                                              /* fucom 44h; jp (NaN: divides) */
            vx = vy = vz = 0.0f;
        } else {
            const float inv = xf32(1.0L / d);
            vx = xf32((long double)az * inv);
            vy = xf32((long double)inv * -1.0);                         /* qword 0x52ff68 */
            vz = xf32((long double)ax * inv);
        }
        g_bs4_calls.rock((struct gplayer *)(void *)o, 17, 60, x, y, z, vx, vy, vz, sp, 0.0f, 0x1.0b9af8p-8f, 0.0f, 1.0f, 0, 0, 0,
                         0.0f, 1.0f, 61.0f, 0.0f, 0.0f);
    }
}

/* FUN_004786f0: the heal-guard — actor 56 with equipment 0x22 worn (0x445750), else 49, at (x, 20, z) (.rdata 0x52eccc: retail
 * stores it over the y argument), deg 180, level 0x22; its defence × 0.95 (qword 0x531098), +0x168 the script id */
struct gplayer *boss4_guard(uint32_t x, uint32_t y, uint32_t z, int32_t sid)
{
    (void)y;
    const uint8_t worn = ps_equipped(0x22);
    struct gplayer *a = g_bs4_calls.spawn_guard(worn ? 56 : 49, x, fbits(20.0f), z, 180, 0x22);
    if (a) {
        I32(a, 0x168) = sid;
        a->stats.def = xf32((long double)a->stats.def * 0x1.e66666p-1);
    }
    return a;
}

/* dying, from die_t 360: the 32 bursts about it (+0x990 …): each a place (x + −4..4, y + 2 + −4..4, z − 3 + −1..3.5: three
 * draws first), then 1 in 64 with its wait out a burst — rot (0, (k mod 360)°, 0) (qwords 0x5311f8 / 0x52ec48), scale 0.01 +
 * 0.01 (k mod 150) (x, y, z drawn in turn), then 1 in 10 dust (7, tex 402, 0xA0FFFFFF, size 0.01 + 0.005 (k mod 400)) else
 * effect 64 — then 32 sub-steps' wait; each wait counts down. Then each arm chain's volumes, their waits from +0x990 again
 * (the scale drawn z, y, x) */
static void debris(bs4_boss *o)
{
    uint8_t *w = o->debris;
    for (int i = 0; i < 32; i++, w++) {
        float p[3] = { o->pos[0], xf32((long double)o->pos[1] + 2.0), xf32((long double)o->pos[2] - 3.0) };   /* 0x52e900,
                                                                       * 0x52ddc0 */
        const float a = xf32(xf32((long double)random_f() * 4.5) - 1.0);   /* 0x531408, 0x52c080 */
        const float b = xf32(xf32((long double)random_f() * 8.0) - 4.0);   /* 0x52dad0, 0x52e8e8 */
        const float c = xf32(xf32((long double)random_f() * 8.0) - 4.0);
        p[0] = xf32((long double)c + p[0]);
        p[1] = xf32((long double)b + p[1]);
        p[2] = xf32((long double)a + p[2]);
        if ((int32_t)random_u15() % 64 == 0 && !*w) {
            float rot[3], sc[3];
            rot[0] = 0.0f;
            rot[1] = xf32((long double)((int32_t)random_u15() % 360) * PI_D / 180.0);
            rot[2] = 0.0f;
            sc[0] = xf32((long double)((int32_t)random_u15() % 150) * C001 + C001);
            sc[1] = xf32((long double)((int32_t)random_u15() % 150) * C001 + C001);
            sc[2] = xf32((long double)((int32_t)random_u15() % 150) * C001 + C001);
            if ((int32_t)random_u15() % 100 < 10) {
                const float size = xf32((long double)((int32_t)random_u15() % 400) * C0005 + C001);
                xx_dust(7, 402, 0xa0ffffffu, 0, 2, 1, p, size, 0x1.47ae14p-2f, 0x1.89374cp-7f, 0.0f, 0);   /* .rdata 0x530fa8,
                                                                                               * 0x530fac */
            } else {
                g_bs4_calls.fx_burst(64, p, rot, sc, 0, 1, &o->stats, 0.0f, 1.0f, -1, 0, -1);
            }
            *w = 32;
        }
        if (*w) (*w)--;
    }
    for (int j = 0; j < 2; j++) {
        w = o->debris;
        for (gcoll *c = &o->part[j]; c; c = c->next, w++) {          /* (retail tests &part for NULL first) */
            if ((int32_t)random_u15() % 64 == 0 && !*w) {
                float rot[3], sc[3];
                rot[0] = 0.0f;
                rot[1] = xf32((long double)((int32_t)random_u15() % 360) * PI_D / 180.0);
                rot[2] = 0.0f;
                const int32_t rz = (int32_t)random_u15();
                const int32_t ry = (int32_t)random_u15();
                sc[0] = xf32((long double)((int32_t)random_u15() % 150) * C001 + C001);
                sc[1] = xf32((long double)(ry % 150) * C001 + C001);
                sc[2] = xf32((long double)(rz % 150) * C001 + C001);
                if ((int32_t)random_u15() % 100 < 10) {
                    const float size = xf32((long double)((int32_t)random_u15() % 400) * C0005 + C001);
                    xx_dust(7, 402, 0xa0ffffffu, 0, 2, 1, c->at, size, 0x1.47ae14p-2f, 0x1.89374cp-7f, 0.0f, 0);
                } else {
                    g_bs4_calls.fx_burst2(64, c->at, rot, sc, 0, 1, &o->stats, 0.0f, 1.0f, -1, 0, -1);
                }
                *w = 32;
            }
            if (*w) (*w)--;
        }
    }
}

/* the AI's dying branch (hp under 1 or NaN): the clock stopped; die_t 0: sound 166, the body's motion 1 (blended), the arms
 * idle, the camera (9, 0.1: .rdata 0x530fa0), the blur (1, −0.02: 0x532454), the flash (1, 0.0666667: 0x532450; not in a time
 * attack: black → white), the actors' fall (0x42e590), effect 205 at (x, y + 2, z − 4) (qwords 0x52e900 / 0x52e8e8) scale 2
 * (.rdata 0x52eb18), the award, the player untouchable 666, the fist's effect stopped (+0x194); 30: the camera (1, 0.005:
 * 0x5310bc); 300: the flash (not in a time attack: black → white; in one, the player alive: 0x579e4c 1) toward 1 from 0 by
 * 0.004 (0x5319e8), the camera (8, 0.0015: 0x531444), sound 164; 540: the player alive — 0x579e4c 1, the fight off, the arms'
 * HP 0. Every 18th from 180 sound 176; from 360 the debris */
static void think_dying(bs4_boss *o)
{
    *g_bs4.ta_run = 0;
    const uint32_t d = o->die_t;
    if (d == 0) {
        gs_play_at(166, player()->pos);
        o->hold = 0;
        o->act[0] = 1;
        anim_snap_blend(o->ctx[0]);
        anim_set(&o->ctl[0], o->act[0], 1, 0, (uint32_t)-1);
        o->act[1] = 0;
        o->act[2] = 0;
        *g_bs4.cam_rate = 0x1.99999ap-4f;
        *g_bs4.cam_mode = 9;
        *g_bs4.blur = 1.0f;
        *g_bs4.blur_rate = -0x1.47ae14p-6f;
        g_bs4.flash->alpha = 1.0f;
        g_bs4.flash->speed = 0x1.111112p-4f;
        if (*g_bs4.ta_on == 0) {
            g_bs4.flash->rgb = 0;
            g_bs4.flash->rgb2 = 0xffffffu;
        }
        actors_fell();
        const float p[3] = { o->pos[0], xf32((long double)o->pos[1] + 2.0), xf32((long double)o->pos[2] - 4.0) };
        if (!(*g_bs4.guard_ai & 2)) {
            *g_bs4.guard_ai |= 2;
            g_bs4.die_sc[0] = 2.0f;
            g_bs4.die_sc[1] = 2.0f;
            g_bs4.die_sc[2] = 2.0f;
        }
        g_bs4_calls.fx_die(205, p, s_zero3, g_bs4.die_sc, 0, 1, &o->stats, 0.0f, 1.0f, -1, 0, -1);
        boss_award(&o->stats);
        player()->no_hit = 666;
        if (o->fist_fx) ((uint8_t *)o->fist_fx)[0x194] = 1;          /* geffect.check (the pointer kept) */
    } else if (d == 30) {
        *g_bs4.cam_mode = 1;
        *g_bs4.cam_rate = 0x1.47ae14p-8f;
    } else if (d == 300) {
        if (*g_bs4.ta_on == 0) {
            g_bs4.flash->rgb = 0;
            g_bs4.flash->rgb2 = 0xffffffu;
        } else if (1.0f <= g_ps->stats.hp) {                          /* 0x579a6c; fcom 41h; jp (NaN: no) */
            *g_bs4.won = 1;
        }
        g_bs4.flash->speed = 0x1.0624dep-8f;
        g_bs4.flash->target = 1.0f;
        *g_bs4.cam_mode = 8;
        g_bs4.flash->alpha = 0.0f;
        *g_bs4.cam_rate = 0x1.89374cp-10f;
        gs_play_at(164, player()->pos);
    } else if (d == 540) {
        if (1.0f <= g_ps->stats.hp) {                                 /* fcomp 41h; jp */
            *g_bs4.won = 1;
            *g_bs4.boss_on = 0;
            xstats(o->spots[13])->hp = 0.0f;
            xstats(o->spots[1])->hp = 0.0f;
        }
    }
    if (o->die_t % 18u == 0 && o->die_t >= 180) gs_play_at(176, player()->pos);
    if (o->die_t >= 360) debris(o);
    o->die_t++;
}

/* FUN_004795c0 (SEH: the statics' guards): its calls counted. Dying (1 > hp or NaN): think_dying. Else: until the fight is on,
 * nothing before the player is at z 68 or more (.rdata 0x532468) — then the body's materials' alpha 1, the fight on, the
 * summons' wait −300. k = 10 × (max − hp) / max (truncated); with the player's max HP 1 or more (or NaN): at full HP 1 in 1000
 * (k + 10) a summons (kind 0..8); else f5 = 5 (max − hp) / max: f5 > 0..2999 the fist (idle, not blending, none pending), f5
 * > 0..2499 a summons, both arms broken: 1 in 1000 (k + 5) each; then the arms' attack picks (below, by the player's x: |x| < 3
 * centre, < −7.5 / > 7.5 the sides, else a draw of 4); then the summons' step, the body's motion (the fist: 1 → 2 (pad cue 4)
 * → 2 ×8 → 3 → 0), the arms' (a request starts 1 / 2 / 5: 1 → idle, 2 → 3 → 4 → idle), and always: the fight on — the player
 * kept in x ±12.852, z 74..83.4 (its spawn point with it); the HUD on an HP change */
void boss4_think(bs4_boss *o)
{
    o->frame++;
    if (!(1.0f <= o->stats.hp)) {                                     /* fld1; fcom: test ah, 41h; jp (NaN: dying) */
        think_dying(o);
        goto out;
    }
    if (*g_bs4.boss_on == 0) {
        if (!(68.0f <= player()->pos[2])) return;                     /* fcomp 41h; jp (NaN: waits) — no HUD */
        const uint32_t n = (uint32_t)I32(o->ctx[0], 0x5c);
        for (uint32_t i = 0; i < n; i++) *mat_alpha(o->ctx[0], i) = 1.0f;   /* (retail: by 4, then the rest) */
        *g_bs4.boss_on = 1;
        o->sum_t = -300;
        if (*g_bs4.boss_on == 0) return;
    }
    {
        const long double frac = ((long double)o->stats.max_hp - o->stats.hp) / o->stats.max_hp;
        const int32_t k = (int32_t)trunc64(10.0 * frac);              /* qword 0x52eb30 */
        if (1.0f > g_ps->stats.max_hp) goto step;                     /* 0x579a68; fcomp 41h; je (NaN: on) */
        if (o->stats.max_hp == o->stats.hp) {                         /* fucompp 44h; jp (NaN: differs) */
            if ((uint32_t)((int32_t)random_u15() % 1000) < (uint32_t)(k + 10)) boss4_summon(o, (int32_t)random_u15() % 9);
            goto step;
        }
        const float f5 = xf32(frac * 5.0);                            /* qword 0x52ebe8 */
        if ((long double)f5 > (long double)((int32_t)random_u15() % 3000) && o->act[0] == 0 && !(o->ctl[0].flags & 2) &&
            !(o->pend & 1))
            o->pend |= 1;
        if ((long double)f5 > (long double)((int32_t)random_u15() % 2500)) boss4_summon(o, (int32_t)random_u15() % 9);
        if (o->broken[0]) {
            if (o->broken[1]) {
                if ((uint32_t)((int32_t)random_u15() % 1000) < (uint32_t)(k + 5) && o->act[0] == 0 && !(o->ctl[0].flags & 2) &&
                    !(o->pend & 1))
                    o->pend |= 1;
                if ((uint32_t)((int32_t)random_u15() % 1000) < (uint32_t)(k + 5)) boss4_summon(o, (int32_t)random_u15() % 9);
            }
            if (o->broken[0]) goto l86;
        }
        if (o->broken[1]) goto l77;
        if ((uint32_t)((int32_t)random_u15() % 1000) >= (uint32_t)(k + 15)) goto l77;
        if (o->req) goto l77;
        {
            const uint32_t r = (uint32_t)((int32_t)random_u15() % 100);
            if (-3.0f < player()->pos[0] && 3.0f > player()->pos[0]) {   /* test 5 jp / test 41h jne (NaN: the sides) */
                if (r < 30) goto l103;
                if (r < 60) goto l67;
                if (0.0f > player()->pos[0]) goto l58;                /* fcomp 41h; jne (NaN: the left) */
                goto l95;
            }
            if ((long double)player()->pos[0] < -7.5) {               /* qword 0x532460; test 5 jp (NaN: below) */
                if (r < 30) goto l58;
                if (r < 55) goto l103;
                if (r >= 85) goto l95;
                goto l67;
            }
            if (!((long double)player()->pos[0] > 7.5)) {             /* qword 0x5312e0; test 41h jne (NaN: the draw) */
                switch ((int32_t)random_u15() % 4) {                  /* jump table .text 0x47ac40 */
                case 0: goto l58;
                case 1: goto l95;
                case 2: goto l103;
                default: goto l67;
                }
            }
            if (r < 30) goto l95;
            if (r < 55) goto l103;
            if (r >= 85) goto l58;
            goto l67;
        }
    l58:                                                              /* the right arm's sweep */
        if (o->act[1] || (o->ctl[1].flags & 2)) goto l77;
        if (o->broken[0]) goto l86;
        o->key_r = -1;
        *g_bs4.cam_rate = 0x1.47ae14p-6f;                             /* .rdata 0x52fec8 */
        *g_bs4.cam_mode = 1;
        o->req |= 2;
        if ((int32_t)random_u15() % 5 == 0) goto l77;
        boss4_summon(o, 1);
        goto l77;
    l95:                                                              /* the left arm's sweep */
        if (o->act[2] || (o->ctl[2].flags & 2) || o->broken[1]) goto l77;
        o->key_l = -1;
        *g_bs4.cam_rate = 0x1.47ae14p-6f;
        *g_bs4.cam_mode = 1;
        o->req |= 4;
        goto l75;
    l67:                                                              /* the joint slam */
        if (o->act[1] || (o->ctl[1].flags & 2)) goto l77;
        if (o->broken[0]) goto l86;
        if (o->act[2] || (o->ctl[2].flags & 2) || o->broken[1]) goto l77;
        *g_bs4.cam_mode = 4;
        *g_bs4.cam_rate = 0x1.47ae14p-6f;
        o->req |= 0x20000;
        o->key_joint = -1;
    l75:
        if ((int32_t)random_u15() % 5 != 0) boss4_summon(o, 2);
        goto l77;
    l103:                                                             /* both arms' triple slam (1 in 4 with the fist) */
        if (o->act[1] || (o->ctl[1].flags & 2)) goto l77;
        if (o->broken[0]) goto l86;
        if (o->act[2] || (o->ctl[2].flags & 2) || o->broken[1]) goto l77;
        *g_bs4.cam_mode = 3;
        *g_bs4.cam_rate = 0x1.47ae14p-6f;
        o->req |= 0x10000;
        o->key_r = -1;
        o->key_l = -1;
        if ((int32_t)random_u15() % 4 == 0) goto l77;
        if (o->act[0] || (o->ctl[0].flags & 2) || (o->pend & 1)) goto l77;
        o->pend |= 1;
    l77:                                                              /* the left arm broken: the right sweeps 1 in 1000 (k + 10) */
        if (o->broken[0]) goto l86;
        if (o->broken[1] && (uint32_t)((int32_t)random_u15() % 1000) < (uint32_t)(k + 10) && !o->act[1] &&
            !(o->ctl[1].flags & 2)) {
            if (o->broken[0]) goto l86;
            o->key_r = -1;
            *g_bs4.cam_rate = 0x1.47ae14p-6f;
            *g_bs4.cam_mode = 1;
            o->req |= 2;
            if ((int32_t)random_u15() % 5 != 0) boss4_summon(o, 1);
        }
        if (!o->broken[0]) goto step;
    l86:                                                              /* the right arm broken: the left sweeps 1 in 1000 (k + 10) */
        if (o->broken[1]) goto step;
        if ((uint32_t)((int32_t)random_u15() % 1000) >= (uint32_t)(k + 10)) goto step;
        if (o->act[2] || (o->ctl[2].flags & 2) || o->broken[1]) goto step;
        o->key_l = -1;
        *g_bs4.cam_rate = 0x1.47ae14p-6f;
        *g_bs4.cam_mode = 1;
        o->req |= 4;
        if ((int32_t)random_u15() % 5 != 0) boss4_summon(o, 2);
    }
step:
    boss4_summons(o);
    if (o->act[0] == 0 && !(o->ctl[0].flags & 2)) {
        if (o->pend & 1) {                                            /* the fist: effect 59 on its frame */
            o->hold = 0;
            o->act[0] = 1;
            if (!(*g_bs4.guard_ai & 1)) {
                *g_bs4.guard_ai |= 1;
                g_bs4.fist_at[0] = 0.0f;
                g_bs4.fist_at[1] = 0x1.066666p+0f;                    /* .rdata 0x532458 */
                g_bs4.fist_at[2] = 0.0f;
            }
            const float rot[3] = { 0.0f, xf32(-0x1.921fb6p+0 - (long double)ang_from_deg(180)), 0.0f };   /* qword 0x52ff08 */
            void *fx = g_bs4_calls.fx_fist(59, g_bs4.fist_at, rot, s_ones3, 0, 1, &o->stats, 10.0f, 1.0f, 0, 0, -1);   /* .rdata
                                                                       * 0x52ec60 */
            if (fx) {
                o->fist_fx = fx;
                fx_attach(fx, &o->xform, g_bs4.fist_at, rot, s_ones3, 1);
            }
            o->pend ^= 1;
            gs_play_at(117, player()->pos);
        }
        if (o->act[0]) {
            anim_snap_blend(o->ctx[0]);
            anim_set(&o->ctl[0], o->act[0], 1, 0, (uint32_t)-1);
        }
    } else if (o->ctl[0].flags & 1) {
        const int32_t a = o->act[0];
        if (a == 1) {
            o->act[0] = 2;
            pad_cue(4);
        } else if (a == 2) {
            if (++o->fist_n > 7) {
                o->fist_fx = 0;
                o->fist_n = 0;
                o->act[0] = 3;
            }
        } else {
            o->act[0] = 0;
        }
        anim_set(&o->ctl[0], o->act[0], 0, 0, (uint32_t)-1);
    }
    for (int j = 0; j < 2; j++) {                                     /* the right arm (req bit 1), the left (bit 2) */
        const uint32_t bit = j ? 4u : 2u;
        ranim_ctl *c = &o->ctl[1 + j];
        const int32_t a = o->act[1 + j];
        if (a == 0 && !(c->flags & 2) && o->broken[j] == 0) {
            if ((o->req & bit) && o->act[2 - j] != 1) {
                o->act[1 + j] = 1;
                o->req ^= bit;
            }
            if (o->act[1 + j]) {
                anim_snap_blend(o->ctx[1 + j]);
                anim_set(c, o->act[1 + j], 1, 0, (uint32_t)-1);
            }
        } else if (c->flags & 1) {
            if (a == 2) {
                o->act[1 + j] = 3;
                anim_set(c, 3, 0, 0, (uint32_t)-1);
            } else if (a == 3) {
                o->act[1 + j] = 4;
                anim_set(c, 4, 0, 0, (uint32_t)-1);
            } else {
                anim_snap_blend(o->ctx[1 + j]);
                o->act[1 + j] = 0;
                anim_set(c, 0, 1, 0, (uint32_t)-1);
            }
        }
    }
    if (o->act[1] == 0 && !(o->ctl[1].flags & 2) && o->broken[0] == 0 && o->act[2] == 0 && !(o->ctl[2].flags & 2) &&
        o->broken[1] == 0) {
        const uint32_t r = o->req;
        if (r & 0x10000u || r & 0x20000u) {
            const int32_t m = (r & 0x10000u) ? 2 : 5;
            o->act[1] = m;
            o->act[2] = m;
            anim_snap_blend(o->ctx[1]);
            anim_set(&o->ctl[1], o->act[1], 1, 0, (uint32_t)-1);
            anim_snap_blend(o->ctx[2]);
            anim_set(&o->ctl[2], o->act[2], 1, 0, (uint32_t)-1);
            o->req ^= (r & 0x10000u) ? 0x10000u : 0x20000u;
        }
    }
out:
    if (*g_bs4.boss_on) {
        float *p = player()->pos;
        if (p[0] < -0x1.9b4396p+3f) p[0] = -0x1.9b4396p+3f;           /* qword 0x532448 = (double)−12.852f; test 5 jp; .rdata
                                                                       * 0x532440 */
        if (p[0] > 0x1.9b4396p+3f) p[0] = 0x1.9b4396p+3f;             /* qword 0x532438; test 41h jne; .rdata 0x532434 */
        if (74.0f > p[2]) p[2] = 74.0f;                               /* .rdata 0x52e7f0; fcom 41h; jne */
        if (0x1.4d999ap+6f < p[2]) p[2] = 0x1.4d999ap+6f;             /* .rdata 0x532430 (83.4); fcom 5; jp */
        memcpy(player()->spawn, p, 12);
    }
    if (o->hud_hp != o->stats.hp) {                                   /* fucompp 44h; jnp (NaN: differs) */
        o->hud_hp = o->stats.hp;
        hud_set(g_bs4.hud, o->hud_id, 6, o->stats.hp, o->stats.max_hp);
    }
}

/* a GoXx (pool 16, 0x260: 0x403680 + 0x4a12e0; retail's catch cannot run) set up as sub 28 at p with (a, b, c) — when made */
static void xx28_spawn(bs4_xx28_fn *fn, const float *p, int32_t a, int32_t b, int32_t c)
{
    void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    gxx *x = slot ? xx_new(slot) : 0;
    if (!x) return;
    bs4_xx28 r;
    memcpy(r.at, p, 12);
    r.a = a;
    r.b = b;
    r.c = c;
    fn(x, &r);
}

/* effect 62 at the arm's node f_0017 (scale 4.5) */
static void arm_fx62(bs4_boss *o, bs4_fx_fn *fn, int j)
{
    D3DMATRIX *n = model_node_world(o->ctx[1 + j], s_f17);
    fn(62, node_at(n), s_zero3, g_bs4.sweep_sc, 0, 1, &o->stats, 0.0f, 1.0f, 2, 0, -1);
}

/* a slam's blow (key v): the shake (0.125: .rdata 0x52d670; 8 frames right, 6 left), effect 57 at the hand (y − 0.5: qword
 * 0x52dab8), sound 115, pad cue 1, a GoXx sub 28 (35, 40, 2) */
static void arm_blow(bs4_boss *o, int j, int32_t v)
{
    if (j) o->key_l = v;
    else o->key_r = v;
    g_bs4.shake_amp[0] = 0.125f;
    g_bs4.shake_amp[1] = 0.125f;
    *g_bs4.shake_n = j ? 6 : 8;
    g_bs4.shake_amp[2] = 0.0f;
    const D3DMATRIX *n = model_node_world(o->ctx[1 + j], s_f17);
    const float p[3] = { n->_41, xf32((long double)n->_42 - 0.5), n->_43 };
    g_bs4_calls.fx_blow[j](57, p, s_zero3, s_ones3, 0, 1, &o->stats, 0.0f, 1.0f, 2, 0, -1);
    gs_play_at(115, p);
    pad_cue(1);
    xx28_spawn(g_bs4_calls.xx28[1 + j], p, 35, 40, 2);
}

/* the joint slam's blow (key 257 of the right arm, both acting 5 and whole, once): the shake (0.25: .rdata 0x52d66c; 60), the
 * point between the hands (x the body's, y − 1.5: qword 0x52fde8), effects 161 / 156 (scale 10.5: .rdata 0x5324f0) and 57
 * (scale 5: 0x5312dc), sound 116, 12 rocks, pad cue 5, a GoXx sub 28 (55, 86, 2); on Normal or up with its countdown out and
 * no actor 186: a heal-guard (2100 sub-steps) */
static void joint_blow(bs4_boss *o)
{
    o->key_joint = 1;
    g_bs4.shake_amp[0] = 0.25f;
    *g_bs4.shake_n = 60;
    g_bs4.shake_amp[1] = 0.25f;
    g_bs4.shake_amp[2] = 0.0f;
    const D3DMATRIX *a = model_node_world(o->ctx[1], s_f17);
    const D3DMATRIX *b = model_node_world(o->ctx[2], s_f17);
    float m[3];
    m[0] = xf32(((long double)b->_41 - a->_41) * 0.5 + a->_41);      /* qword 0x52dab8 */
    m[1] = xf32(((long double)b->_42 - a->_42) * 0.5 + a->_42);
    m[2] = xf32(((long double)b->_43 - a->_43) * 0.5 + a->_43);
    m[0] = o->pos[0];
    m[1] = xf32((long double)m[1] - 1.5);
    if (!(*g_bs4.guard & 1)) {
        *g_bs4.guard |= 1;
        g_bs4.joint_sc[0] = 10.5f;
        g_bs4.joint_sc[1] = 10.5f;
        g_bs4.joint_sc[2] = 10.5f;
    }
    g_bs4_calls.fx_joint[0](161, m, s_zero3, g_bs4.joint_sc, 0, 1, &o->stats, 0.0f, 1.0f, 2, 0, -1);
    g_bs4_calls.fx_joint[1](156, m, s_zero3, g_bs4.joint_sc, 0, 1, &o->stats, 0.0f, 1.0f, 2, 0, -1);
    if (!(*g_bs4.guard & 2)) {
        *g_bs4.guard |= 2;
        g_bs4.joint_sc2[0] = 5.0f;
        g_bs4.joint_sc2[1] = 5.0f;
        g_bs4.joint_sc2[2] = 5.0f;
    }
    g_bs4_calls.fx_joint[2](57, m, s_zero3, g_bs4.joint_sc2, 0, 1, &o->stats, 0.0f, 1.0f, 2, 0, -1);
    gs_play_at(116, m);
    boss4_rocks(o, 12);
    pad_cue(5);
    xx28_spawn(g_bs4_calls.xx28[0], m, 55, 86, 2);
    if (g_ps->difficulty > 0 && o->cd[0] == 0 && !actor_by_sid(186)) {   /* 0x579c2c */
        o->cd[0] = 2100;
        boss4_guard(fbits(m[0]), fbits(m[1]), fbits(m[2]), 186);
    }
}

/* the whole sub-step's part of the update (0x47ad18 .. 0x47bc8b) */
static void update_whole(bs4_boss *o)
{
    boss4_think(o);
    for (int i = 0; i < 3; i++)
        if (o->cd[i]) o->cd[i]--;
    int32_t key[3];
    for (int i = 0; i < 3; i++) key[i] = crt_ftol(xf32(floor((double)o->ctl[i].t)));
    if (o->ncontact)
        for (uint32_t i = 0; i < o->ncontact; i++)
            if (o->contacts[i].tag) o->contacts[i].tag--;
    for (int i = 0; i < 3; i++) anim_points(o->ctx[i]);
    for (int j = 0; j < 2; j++) {
        const ranim_pt *pt = o->ctx[1 + j]->pts;
        for (gcoll *c = &o->part[j]; c; c = c->next, pt++) memcpy(c->at, pt->pos, 12);   /* (retail tests &part first) */
    }
    /* the spots: 0 the body's (r 3 at (x, y + 2.5, 96): qword 0x530cb0, .rdata 0x52ddd4 / 0x531298), its damage dealt summed
     * and cleared (NaN taken); 1..12 / 13..24 the arms' (attacking while the arm acts; at their chain's volume .rdata
     * 0x5324fc; the arm's own spot r 0 while broken) */
    float sum = 0.0f;
    for (uint32_t i = 0; i < 25; i++) {
        gxx *x = o->spots[i];
        if (i == 0) {
            const float y = xf32((long double)o->pos[1] + 2.5);
            x->pos[0] = o->pos[0];
            x->pos[1] = y;
            x->pos[2] = 96.0f;
            x->coll.at[0] = o->pos[0];
            x->coll.at[1] = y;
            x->coll.at[2] = 96.0f;
            x->coll.r = 3.0f;
            x->hit_at[0] = o->pos[0];
            x->hit_at[1] = y;
            x->hit_at[2] = 96.0f;
            x->hit_r = 3.0f;
            if (!(0.0f == x->u.attack.dealt)) {                       /* fcomp 44h; jnp */
                sum = xf32((long double)sum + x->u.attack.dealt);
                x->u.attack.dealt = 0.0f;
            }
            continue;
        }
        int chain = 0;
        x->u.attack.kind = o->act[1] != 0;                            /* (retail: … || &+0x694 == 0) */
        if (i >= 13) {
            chain = 1;
            x->u.attack.kind = o->act[2] != 0;                        /* (… || &+0x8D4 == 0) */
        }
        const int32_t b = g_bs4.spot_vol[i];
        const gcoll *s = b == 0 ? &o->part[chain] : &o->vols[chain][b - 1];
        memcpy(x->pos, s->at, 12);
        memcpy(x->coll.at, s->at, 12);
        x->coll.r = s->r;
        memcpy(x->hit_at, s->at, 12);
        x->hit_r = s->r;
        if (b == 0 && o->broken[chain]) {
            x->coll.r = 0.0f;
            x->hit_r = 0.0f;
        }
    }
    if (sum > 0.0f) {                                                 /* fcom st(1) (0): 41h; jne */
        o->stats.hp = xf32((long double)o->stats.hp - sum);
        gs_play_at(166, player()->pos);
        if (1.0f > o->stats.hp) o->stats.hp = 0.0f;                   /* fcomp 41h; jne */
    }
    if (o->act[0] == 0 && key[0] == 10 && o->hold == 0) o->hold = (int32_t)random_u15() % 60 + 4;
    if (o->hold) o->hold--;
    /* the joint slam (act 5) before key 257: effect 62 every 3rd call; the other arm broken: this one idles; the other not
     * in 5 either: idle once not blending (the right with the left's motion number: retail's) */
    if (o->act[1] == 5 && key[1] < 257) {
        if (!o->broken[0] && o->frame % 3u == 0) arm_fx62(o, g_bs4_calls.fx_swing[0], 0);
        if (o->broken[1] && !o->broken[0]) {
            anim_snap_blend(o->ctx[1]);
            o->act[1] = 0;
            anim_set(&o->ctl[1], 0, 1, 0, (uint32_t)-1);
        }
        if (o->act[2] == 5) goto left5;
        if (!(o->ctl[1].flags & 2)) {
            anim_snap_blend(o->ctx[1]);
            o->act[1] = 0;
            anim_set(&o->ctl[1], o->act[2], 1, 0, (uint32_t)-1);
        }
    }
    if (o->act[2] != 5) goto joint;
left5:
    if (key[2] < 257) {
        if (!o->broken[1] && o->frame % 3u == 0) arm_fx62(o, g_bs4_calls.fx_swing[1], 1);
        if (o->broken[0] && !o->broken[1]) {
            anim_snap_blend(o->ctx[2]);
            o->act[2] = 0;
            anim_set(&o->ctl[2], 0, 1, 0, (uint32_t)-1);
        }
        if (o->act[1] == 5) goto joint2;
        if (!(o->ctl[2].flags & 2)) {
            anim_snap_blend(o->ctx[2]);
            o->act[2] = 0;
            anim_set(&o->ctl[2], 0, 1, 0, (uint32_t)-1);
        }
    }
joint:
    if (o->act[1] != 5) goto blows;
joint2:
    if (o->act[2] == 5 && !o->broken[0] && !o->broken[1] && key[1] == 257 && o->key_joint == -1) joint_blow(o);
blows:
    /* the triple slam's blows (acts 2..4, unsigned): the first key of .rdata 0x5324e0 / 0x5324cc (+ 131) the motion is at that
     * is not the last blow */
    if ((uint32_t)o->act[1] >= 2 && (uint32_t)o->act[1] <= 4 && !o->broken[0]) {
        for (int k = 0; k < 4; k++) {
            const int32_t v = g_bs4.keys_r[k] + 131;
            if (key[1] == v && o->key_r != v) {
                arm_blow(o, 0, v);
                break;
            }
        }
    }
    if ((uint32_t)o->act[2] >= 2 && (uint32_t)o->act[2] <= 4 && !o->broken[1]) {
        for (int k = 0; k < 5; k++) {
            const int32_t v = g_bs4.keys_l[k] + 131;
            if (key[2] == v && o->key_l != v) {
                arm_blow(o, 1, v);
                break;
            }
        }
    }
    /* the sweep (act 1): effect 62 every 3rd call; at key 58 once pad cue 0 and sound 104 */
    if (o->act[1] == 1 && !o->broken[0]) {
        if (o->frame % 3u == 0) arm_fx62(o, g_bs4_calls.fx_sweep[0], 0);
        if (key[1] == 58 && o->key_r != 58) {
            pad_cue(0);
            o->key_r = 58;
            gs_play_at(104, player()->pos);
        }
    }
    if (o->act[2] == 1 && !o->broken[1]) {
        if (o->frame % 3u == 0) arm_fx62(o, g_bs4_calls.fx_sweep[1], 1);
        if (key[2] == 58 && o->key_l != 58) {
            pad_cue(0);
            o->key_l = 58;
            gs_play_at(104, player()->pos);
        }
    }
}

/* a piece's splash (in or out of the water): at the probe's hit (y + 0.15: qword 0x52fe98) ripples (1.5: .rdata 0x52c0b8,
 * 256), effect 166 turned 180° (no side, no stats), sound 48 */
static void piece_splash(bs4_fx_fn *fn, const gray *r)
{
    const float at[3] = { r->hit[0], xf32((long double)r->hit[1] + 0x1.333334p-3), r->hit[2] };
    ripple_spawn(at, 1.5f, 256);
    const float rot[3] = { 0.0f, ang_from_deg(180), 0.0f };
    fn(166, at, rot, s_ones3, 0, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
    gs_play_at(48, at);
}

/* the arm breaks: pad cue 2, a boost of 9999 (.rdata 0x52fbf8), sound 118; its 16 pieces at their nodes, each a velocity
 * (−15..14, 15 (.rdata 0x52ff04), −15..14) (x then z drawn) normalised by the table root (0: all 0), × 1/16 (qword 0x52fed0) */
static void arm_break(bs4_boss *o, int j)
{
    bs4_arm *A = &o->arm[j];
    pad_cue(2);
    g_bs4_calls.boost[j](9999.0f, 0);
    gs_play_at(118, player()->pos);
    for (int k = 0; k < 16; k++) {
        float *v = A->vel[k];
        A->off[k][0] = 0.0f;
        A->off[k][1] = 0.0f;
        A->off[k][2] = 0.0f;
        A->bounce[k] = 0;
        A->wet[k] = 0;
        v[0] = (float)((int32_t)random_u15() % 30 - 15);
        v[2] = (float)((int32_t)random_u15() % 30 - 15);
        v[1] = 15.0f;
        const float s = xf32(((long double)v[1] * v[1] + (long double)v[0] * v[0]) + (long double)v[2] * v[2]);
        const float d = sqrt_tab(s);
        if (d == 0.0f) {                                              /* fucom 44h; jp */
            v[0] = 0.0f;
            v[1] = 0.0f;
            v[2] = 0.0f;
        } else {
            const float inv = xf32(1.0L / d);
            v[0] = xf32((long double)v[0] * inv);
            v[1] = xf32((long double)v[1] * inv);
            v[2] = xf32((long double)inv * v[2]);
        }
        v[0] = xf32((long double)v[0] * 0.0625);
        v[1] = xf32((long double)v[1] * 0.0625);
        v[2] = xf32((long double)v[2] * 0.0625);
    }
}

/* the arm's pieces fly (broken under 900): gravity 0.00245 (qword 0x532478; stopped pieces still), each piece's ray from its
 * place (node + off, y − 0.75: qword 0x52f928) along its velocity at the meshes (0x437bd0): a hit bounces it (3 times: v −
 * 2 (v·n) n (qword 0x531488), × 0.3 (qword 0x5311d8), moved; the 4th stops it) — else it moves (half speed in the water);
 * the node moved with it; flying, a probe up (0, 50, 0) from y − 0.05 (qword 0x52fea0) at the water (0x437970: the map's .z
 * loaded) — the splash going in */
static void arm_fly(bs4_boss *o, int j)
{
    bs4_arm *A = &o->arm[j];
    for (int k = 0; k < 16; k++) {
        float *v = A->vel[k], *f = A->off[k];
        v[1] = xf32((long double)v[1] - 0x1.41205ep-9);
        if (A->bounce[k] == -1) {
            v[0] = 0.0f;
            v[1] = 0.0f;
            v[2] = 0.0f;
        }
        D3DMATRIX *n = model_node_world(o->ctx[1 + j], g_bs4.nodes[k]);   /* (no NULL test) */
        float p[3];
        p[0] = xf32((long double)f[0] + n->_41);
        p[1] = xf32((long double)f[1] + n->_42);
        p[2] = xf32((long double)f[2] + n->_43);
        p[1] = xf32((long double)p[1] - 0.75);
        gray ray;
        ray_init(&ray, p, v);
        if (ray_cast_c(&ray)) {
            if ((uint32_t)++A->bounce[k] <= 3u) {
                /* (retail also moves p 99.5% of the way to the hit (qword 0x532470): unread) */
                const float dot = xf32(((long double)v[1] * ray.n[1] + (long double)ray.n[0] * v[0]) + (long double)ray.n[2] * v[2]);
                const float m = xf32((long double)dot * -2.0);
                const float rx = xf32((long double)ray.n[0] * m);
                const float ry = xf32((long double)ray.n[1] * m);
                const float rz = xf32((long double)ray.n[2] * m);
                v[0] = xf32((long double)rx + v[0]);
                v[1] = xf32((long double)v[1] + ry);
                v[2] = xf32((long double)v[2] + rz);
                v[0] = xf32((long double)v[0] * 0x1.333334p-2);
                v[1] = xf32((long double)v[1] * 0x1.333334p-2);
                v[2] = xf32((long double)v[2] * 0x1.333334p-2);
                f[0] = xf32((long double)f[0] + v[0]);
                f[1] = xf32((long double)f[1] + v[1]);
                f[2] = xf32((long double)f[2] + v[2]);
            } else {
                A->bounce[k] = -1;
            }
            n->_41 = xf32((long double)f[0] + n->_41);
            n->_42 = xf32((long double)f[1] + n->_42);
            n->_43 = xf32((long double)f[2] + n->_43);
            continue;
        }
        const float s = A->wet[k] ? 0.5f : 1.0f;                      /* .rdata 0x52c64c */
        const float a = xf32((long double)s * v[0]);
        const float b = xf32((long double)v[1] * s);
        const float c = xf32((long double)s * v[2]);
        f[0] = xf32((long double)f[0] + a);
        f[1] = xf32((long double)f[1] + b);
        f[2] = xf32((long double)f[2] + c);
        n->_41 = xf32((long double)f[0] + n->_41);
        n->_42 = xf32((long double)f[1] + n->_42);
        n->_43 = xf32((long double)f[2] + n->_43);
        const float q[3] = { n->_41, xf32((long double)n->_42 - 0x1.99999ap-5), n->_43 };
        gray r2;
        ray_init(&r2, q, g_bs4.probe_up);
        if (*g_map_z == 1 && !A->wet[k] && ray_cast_b(&r2)) {
            A->wet[k] = 1;
            piece_splash(g_bs4_calls.fx_splash[j], &r2);
        }
    }
}

/* the arm's pieces fly back (900 on): at 900 each start (node + off) kept in vel, t 0; the node at start + (node − start) t;
 * a probe down (0, −50, 0: the right arm's a static, the left's .data) from y + 0.05 — in the water: the splash going out;
 * t + 0.005 (qword 0x531470): at 1 the arm heals (its spot 400 HP: .rdata 0x5313b4), whole again, idle */
static void arm_back(bs4_boss *o, int j)
{
    bs4_arm *A = &o->arm[j];
    gxx *spot = o->spots[j ? 13 : 1];
    for (int k = 0; k < 16; k++) {
        D3DMATRIX *n = model_node_world(o->ctx[1 + j], g_bs4.nodes[k]);
        float *s = A->vel[k];
        const float *f = A->off[k];
        if (o->broken[j] == 900) {
            s[0] = xf32((long double)n->_41 + f[0]);
            s[1] = xf32((long double)n->_42 + f[1]);
            s[2] = xf32((long double)n->_43 + f[2]);
            A->t[k] = 0.0f;
        }
        const float tt = A->t[k];
        n->_41 = xf32((long double)s[0] + ((long double)n->_41 - s[0]) * tt);
        n->_42 = xf32(((long double)n->_42 - s[1]) * tt + s[1]);
        n->_43 = xf32((long double)tt * ((long double)n->_43 - s[2]) + s[2]);
        const float *dir = g_bs4.probe_dn;
        if (j == 0) {
            if (!(*g_bs4.guard & 0x10)) {
                *g_bs4.guard |= 0x10;
                g_bs4.down[0] = 0.0f;
                g_bs4.down[1] = -50.0f;                               /* .rdata 0x532480 */
                g_bs4.down[2] = 0.0f;
            }
            dir = g_bs4.down;
        }
        const float q[3] = { n->_41, xf32((long double)n->_42 + 0x1.99999ap-5), n->_43 };
        gray r;
        ray_init(&r, q, dir);
        if (*g_map_z == 1 && A->wet[k] && ray_cast_b(&r)) {
            A->wet[k] = 0;
            piece_splash(g_bs4_calls.fx_splash_back[j], &r);
        }
        const float nt = xf32((long double)A->t[k] + C0005);
        A->t[k] = nt;
        if (1.0f <= nt) {                                             /* fcompp 41h; jp (NaN: no) */
            xstats(spot)->hp = 400.0f;
            o->broken[j] = 0;
            if (o->act[1 + j] && !(o->ctl[1 + j].flags & 2)) {
                anim_snap_blend(o->ctx[1 + j]);
                o->act[1 + j] = 0;
                anim_set(&o->ctl[1 + j], 0, 1, 0, (uint32_t)-1);
            }
        }
    }
}

/* FUN_0047ac50 (GoBoss4::vf8; SEH: the GoXx news): unpaused — the motions stepped (the body's unless held; the arms' while
 * alive and whole); on a whole sub-step update_whole; the flash's decay (0.075 × dt: qword 0x530f78), the three poses
 * (0x4e8a00); the body's materials 3..7 fade by 0.02 (qword 0x52ff80) once HP is at most 25 / 40 / 55 / 70 / 85 % of max
 * (qwords 0x52ec78 0x52fee0 0x531530 0x530fe8 0x5311c8; NaN: no) — effect 61 at (0, 6, 97) scale 3 and sound 118 while one
 * is still 1; each arm: its spot alive (1 or more, NaN: alive): whole, else broken — the break, the flight, the flight back.
 * Drawing (its body's sphere in view): the type-0 record (layer 6); the mirror's pass (the arms from 40 above at z − 10, all
 * three materials off) and a blob (19.5, 0x50000000, ground 0.2 (.rdata 0x531350) at z − 12: qword 0x52daf0) */
void boss4_update(bs4_boss *o)
{
    if (!*g_bs4.paused) {
        for (uint32_t i = 0; i < 3; i++) {
            if (i == 0 && o->hold == 0) anim_step(&o->ctl[0], dt());
            if (o->die_t == 0) {
                if (i == 1) {
                    if (!o->broken[0]) anim_step(&o->ctl[1], dt());
                } else if (i == 2 && !o->broken[1]) {
                    anim_step(&o->ctl[2], dt());
                }
            }
        }
        if (*g_bs4.whole) update_whole(o);
        if (!(0.0f == o->flash)) {                                    /* fcom 44h; jnp (NaN: decays) */
            const float k = xf32((long double)dt() * 0x1.333334p-4);
            const float v = xf32((long double)o->flash - k);
            o->flash = v;
            if (v < 0.0f) o->flash = 0.0f;                            /* test ah, 5; jp */
        }
        for (int i = 0; i < 3; i++) anim_ctl_pose(&o->ctl[i], &o->xform, (const D3DMATRIX *)g_identity);
        if (!(*g_bs4.guard & 4)) {
            *g_bs4.guard |= 4;
            g_bs4.fade_at[0] = 0.0f;
            g_bs4.fade_at[1] = 6.0f;                                  /* .rdata 0x53116c */
            g_bs4.fade_at[2] = 97.0f;                                 /* .rdata 0x5324c8 */
        }
        if (!(*g_bs4.guard & 8)) {
            *g_bs4.guard |= 8;
            g_bs4.fade_sc[0] = 3.0f;
            g_bs4.fade_sc[1] = 3.0f;
            g_bs4.fade_sc[2] = 3.0f;
        }
        static const double frac[5] = { 0.25, 0x1.99999ap-2, 0x1.19999ap-1, 0x1.666666p-1, 0x1.b33334p-1 };
        for (uint32_t m = 0; m < 5; m++) {
            if (!((long double)o->stats.max_hp * frac[m] >= o->stats.hp)) continue;   /* fcompp: test ah, 1; jne */
            if (1.0f == *mat_alpha(o->ctx[0], 3 + m)) {               /* fcomp 44h; jp */
                gs_play_at(118, player()->pos);
                g_bs4_calls.fx_fade[m](61, g_bs4.fade_at, s_zero3, g_bs4.fade_sc, 0, 1, &o->stats, 0.0f, 1.0f, 2, 0, -1);
            }
            float *a = mat_alpha(o->ctx[0], 3 + m);
            if (!(0.0f == *a)) {                                      /* fcom 44h; jnp */
                *a = xf32((long double)*a - C002);
                a = mat_alpha(o->ctx[0], 3 + m);
                if (0.0f > *a) *a = 0.0f;                             /* fcom 41h; jne */
            }
        }
        for (int j = 0; j < 2; j++) {
            if (!(1.0f > xstats(o->spots[j ? 13 : 1])->hp)) {         /* fcomp 41h; jne (NaN: whole) */
                o->broken[j] = 0;
                continue;
            }
            if (o->broken[j] == 0) arm_break(o, j);
            if (++o->broken[j] < 900u) arm_fly(o, j);
            else arm_back(o, j);
        }
    }
    if (!*g_bs4.follow) return;
    const rmesh_ctx *cx = o->ctx[0];
    const float c[3] = { xf32((long double)o->pos[0] + ctx_f(cx, 0x94)), xf32((long double)o->pos[1] + ctx_f(cx, 0x98)),
                         xf32((long double)o->pos[2] + ctx_f(cx, 0x9c)) };   /* the model's bounding sphere (+0x94, r +0xA0) */
    if (!rs_frustum_sphere(c, ctx_f(cx, 0xa0))) return;
    drawrec_cb *r = draw_alloc(6, 0, 36);
    if (r) {
        r->h.key0 = (int32_t)(g_rspecial->seq & 0xffffff);
        const float *eye = g_view->eye;
        const float d0 = xf32((long double)eye[0] - o->pos[0]);
        const float d1 = xf32((long double)eye[1] - o->pos[1]);
        const float d2 = xf32((long double)eye[2] - o->pos[2]);
        g_rspecial->seq++;
        r->h.key1 = crt_ftol((((long double)d1 * d1 + (long double)d0 * d0) + (long double)d2 * d2) * 10000.0);   /* qword
                                                                                                     * 0x531250 */
        r->fn = g_bs4.draw_cb;
        r->arg = (uint32_t)(uintptr_t)o;
    }
    if (mirror_rt_begin(&o->mirror) < 0) return;
    const float at[3] = { o->pos[0], o->pos[1], xf32((long double)o->pos[2] - 10.0) };   /* qword 0x52eb30 */
    rmaterial *m0 = o->ctx[0]->materials, *m1 = o->ctx[1]->materials, *m2 = o->ctx[2]->materials;
    o->ctx[0]->materials = 0;
    o->ctx[1]->materials = 0;
    o->ctx[2]->materials = 0;
    mirror_pass((const D3DMATRIX *)(const void *)&o->mirror, o->ctx[1], at, 40.0f, 1, NULL);   /* .rdata 0x52ddbc */
    mirror_pass((const D3DMATRIX *)(const void *)&o->mirror, o->ctx[2], at, 40.0f, 1, NULL);
    mirror_rt_end();
    o->ctx[0]->materials = m0;
    o->ctx[1]->materials = m1;
    o->ctx[2]->materials = m2;
    const float at2[3] = { o->pos[0], o->pos[1], xf32((long double)o->pos[2] - 12.0) };
    shadow_blob(4, 0x50000000u, at2, 19.5f, 0x1.99999ap-3f, 2, g_bs4.up);   /* .rdata 0x53246c, 0x531350 */
}

/* FUN_00478ee0: its three models (tree flags 0x200 with DP3Bump 0x5676ad, else 0) each at alpha 1, with c23 = the flash
 * (0x4d8fc0) while that is non-zero (NaN counts), reset to 0 afterwards */
void boss4_draw(drawrec *r, bs4_boss *o)
{
    (void)r;
    uint8_t glow = 0;
    if (!(0.0f == o->flash)) {                                        /* fcomp 44h; jnp */
        glow = 1;
        rs_upload_glow(o->flash);
    }
    const uint32_t flags = *g_dp3bump ? 0x200u : 0u;
    for (int i = 0; i < 3; i++) {
        o->ctx[i]->alpha = 1.0f;
        rs_draw_tree_morphed(o->ctx[i], flags, NULL);
    }
    if (glow) rs_upload_glow(0.0f);
}

/* FUN_00478a70 (SEH, /GS; the script layer's 0x4967a0 after the constructor 0x478fe0): its three models (0x4e7f80(path, 1,
 * 2), each's materials flagged (0x4e6870) before the next; none: RuntimeError at line 90 of ".\object\go_boss4.cpp", the
 * status 0x5e64cc and the path); +0x350 1; its stats (0x446af0(3)); the three controllers (0x4e8b10(ctx[i], 13)) at motion
 * 0; its contacts; each arm's volumes: part[j] (0x88, mask 3) and ctx[1 + j]'s points − 1 more (new[] zeroed, chained), each
 * with the part's flags and mask, a sphere, the point's +0x20 its radius; the 25 spots (GoXx sub 16 boss 3, one k, r 0.5, one
 * volume) with its stats — 1 and 13 (the arms) 400 HP and attack + 10 (qword 0x52eb30), the others but 0 no HP and defence
 * 999 —, atk_add 1; the mirror's 512 × 512 target (its texture → 0x5e6190); with DP3Bump the light (0.27450982: .rdata
 * 0x53183c); its 12 sounds preloaded */
void boss4_setup(bs4_boss *o)
{
    char msg[300];
    for (uint32_t i = 0; i < 3; i++) {
        rmesh_ctx *c = (rmesh_ctx *)(void *)mdl_get(g_bs4.models[i], 1, 2);
        o->ctx[i] = c;
        if (!c) {
            rt_format(msg, 300, *g_bs4.load_code, g_bs4.models[i], 0);
            rt_throw(90, ".\\object\\go_boss4.cpp", msg);             /* (0x4c4420 + _CxxThrowException) */
        }
        mdl_mats_flag((mdl_ctx *)(void *)c);
    }
    o->f_350 = 1.0f;
    stats_by_kind(3, &o->stats);
    for (uint32_t i = 0; i < 3; i++) {
        o->act[i] = 0;
        g_bs4_calls.anim_init(&o->ctl[i], o->ctx[i], 13);
        anim_set(&o->ctl[i], o->act[i], 0, 0, (uint32_t)-1);
    }
    o->ncontact = 10;
    o->contacts = o->contact;
    for (uint32_t j = 0; j < 2; j++) {
        gcoll *p = &o->part[j];
        p->flags = 0x88;
        p->mask = 3;
        const uint32_t n = o->ctx[1 + j]->npts;
        o->nvol[j] = n;
        if (n <= 1) continue;
        const uint64_t bytes = (uint64_t)(n - 1) * 44u;
        gcoll *v = g_sys.new_arr(bytes >> 32 ? 0xffffffffu : (uint32_t)bytes);   /* (mul; seto: −1 on overflow) 0x4f5c68 */
        o->vols[j] = v;
        memset(v, 0, (o->nvol[j] - 1) * 44u);
        p->next = o->vols[j];
        for (uint32_t i = 0; i < o->nvol[j] - 2; i++) o->vols[j][i].next = &o->vols[j][i + 1];
        const ranim_pt *pt = o->ctx[1 + j]->pts;
        for (gcoll *c = p; c; c = c->next, pt++) {                    /* (retail tests &part for NULL first) */
            c->flags = p->flags;
            c->mask = p->mask;
            c->cyl = 0;
            c->r = pt->on;                                            /* the point's +0x20 */
        }
    }
    gxx_atk_spec s = { 3, 0, 0.5f, 0, 0 };                            /* .rdata 0x52c64c */
    for (uint32_t k = 0; k < 25; k++) {
        s.one = (int32_t)k;
        s.nvol = 1;
        s.quiet = 0;
        void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);          /* 0x403680 (retail's catch, 0x403a60, cannot run) */
        gxx *x = slot ? xx_new(slot) : 0;
        o->spots[k] = x;
        xx_attack_setup(x, &s);                                       /* (retail: no NULL test — a full pool crashes) */
        memcpy((uint8_t *)o->spots[k] + 0xd4, &o->stats, 0x34);
        if (k == 1 || k == 13) {
            xstats(o->spots[k])->hp = 400.0f;                         /* .rdata 0x5313b4 */
            xstats(o->spots[k])->str = xf32((long double)xstats(o->spots[k])->str + 10.0);
        } else if (k != 0) {
            xstats(o->spots[k])->hp = 0.0f;
            o->spots[k]->def = 999.0f;                                /* .rdata 0x52fbec */
        }
        o->spots[k]->atk_add = 1.0f;
    }
    if (g_bs4_calls.target(&o->mirror, 512, 512, 16.0f, 16.0f, 0x1.47ae14p-7f, 128.0f) >= 0)   /* .rdata 0x52ce58, 0x52fe50,
                                                                                             * 0x52da70 */
        *g_bs4.mirror_tex = (uint32_t)(uintptr_t)o->mirror.tex;
    if (*g_dp3bump) {
        g_bs4.light[0] = 0x1.19191ap-2f;
        g_bs4.light[1] = 0x1.19191ap-2f;
        g_bs4.light[2] = 0x1.19191ap-2f;
        g_bs4.light[3] = 1.0f;
    }
    for (uint32_t j = 0; j < 12; j++) fx_preload(g_bs4.sounds[j]);
}

/* FUN_00478f80 (SEH: the CRT's `eh vector constructor iterator' 0x4fb1ed): the members' three controllers (+0x10: the boss's
 * +0x170, 0xA0 apart: 0x4e8ae0) */
void *boss4_parts_new(void *m)
{
    for (int i = 0; i < 3; i++) anim_ctl_new((struct ranim_ctl *)(void *)((uint8_t *)m + 0x10 + 0xa0 * i));
    return m;
}

/* FUN_00478810 (SEH): the members' destructor — their controllers' (0x4e85a0, the last first). Only the constructor's
 * unwinding reaches it; the destructor 0x478870 inlines it */
void boss4_parts_dtor(void *m)
{
    g_bs4_calls.parts_ctls_free((ranim_ctl *)(void *)((uint8_t *)m + 0x10), 0xa0, 3);
}

/* FUN_00478fe0 (SEH: the members' unwinding): GoBase class 5, id (++0x5a129c & 0xFFFFFF) | 0x05000000; GoBoss4's vtable; the
 * members (+0x160: 0x478f80); the mirror's texture and surfaces (+0xB10..+0xB1C) 0; then +0x160..+0xACF zeroed (the
 * controllers included) */
bs4_boss *boss4_new(void *o)
{
    uint8_t *b = o;
    const uint32_t id = ++*g_bs4.seq;
    gobase_init(o, 5, (id & 0xffffffu) | 0x5000000u);
    ((gobj *)o)->vt = g_bs4.vt;
    boss4_parts_new(b + 0x160);
    memset(b + 0xb10, 0, 16);
    memset(b + 0x160, 0, 0x970);
    return o;
}

/* FUN_00478870 (SEH): GoBoss4's vtable; the volumes freed (delete[]); its three models dropped (0x4dc450(ctx[i], 1): no test,
 * rc_release skips 0); each spot let go (its hold − 1, dead, not live); the mirror released twice (0x4b9cc0: the call and the
 * member's destructor); the controllers' destructors (0x4e85a0, the last first); GoBase's vtable */
void boss4_dtor(bs4_boss *o)
{
    ((gobj *)o)->vt = g_bs4.vt;
    for (int j = 0; j < 2; j++) {
        if (o->vols[j]) {
            g_sys.delete_arr(o->vols[j]);                             /* 0x4788bc → 0x4f5e66 (depth 0x2c) */
            o->vols[j] = 0;
        }
    }
    for (int i = 0; i < 3; i++) g_bs4_calls.release(o->ctx[i], 1);  /* (retail tests &ctx for NULL first) */
    for (int k = 0; k < 25; k++) {
        gobj *x = (gobj *)(void *)o->spots[k];
        if (!x) continue;
        x->hold--;
        x->state |= 2;
        x->flags &= ~0x80u;
    }
    g_bs4_calls.mirror_free(&o->mirror);
    g_bs4_calls.mirror_free2(&o->mirror);
    g_bs4_calls.ctls_free(&o->ctl[0], 0xa0, 3);
    ((gobj *)o)->vt = g_fxnew.vt_base;                                /* .rdata 0x52f810 */
}

/* FUN_00478f60: the destructor 0x478870; flags bit 0: freed to its pool (0x559dec, the free 0x4789f0) */
gobj *boss4_delete(gobj *o, int32_t flags)
{
    boss4_dtor((bs4_boss *)(void *)o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_BOSS4], o);
    return o;
}

/* FUN_00478760: the device lost (0x430370) — the mirror's target released (0x4b9cc0, a tail jump) */
void boss4_tex_lost(bs4_boss *o)
{
    g_bs4_calls.mirror_lost(&o->mirror);
}

/* FUN_004787c0: the device reset (0x430270) — the mirror's 512 × 512 target again (16, 16, 0.01, 128); made: its texture →
 * 0x5e6190 (EAX the texture, else the HRESULT) */
int32_t boss4_tex_reset(bs4_boss *o)
{
    int32_t r = g_bs4_calls.target2(&o->mirror, 512, 512, 16.0f, 16.0f, 0x1.47ae14p-7f, 128.0f);
    if (r >= 0) {
        r = (int32_t)(uintptr_t)o->mirror.tex;
        *g_bs4.mirror_tex = (uint32_t)r;
    }
    return r;
}

/* FUN_00495a90: a script command for it — its queue at +0x370 (0x48d520(d, n, the boss)) */
void boss4_cmd(bs4_boss *o, const int32_t *d, uint32_t n)
{
    g_bs4_calls.queue(&o->queue, d, n, o);
}
