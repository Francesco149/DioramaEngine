/* gboss3.c — GoBoss3 (Ud-Meiyu). See gboss3.h. x87: each retail `fstp dword` forced (xf32); values kept on the x87 stack
 * long double; operand orders as retail's (sums not reassociated); every compare as retail orders it, its NaN case noted where
 * it decides (`fcom a; fnstsw; test ah, 41h; jne` = enter only when a > b; `test ah, 5; jp` = enter only when a < b; `test ah,
 * 44h; jnp` = skip only when equal); __ftol2_sse is crt_ftol, the inline `fldcw | 0C00h; fistp qword` truncation trunc64; the
 * qword constants are hex doubles (their .rdata VA beside). The inlined generator draw (index check → reload 0x40c550 → the
 * tempered top bits) is random_u15 (the same word, the same order). Compile-only draft: not run in rhost yet. */
#include "gboss3.h"
#include <math.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gactnew.h"
#include "gboss1.h"
#include "gboss2.h"
#include "gcache.h"
#include "gdamage.h"
#include "genemy_d.h"
#include "geffect.h"
#include "gmath.h"
#include "gmodel.h"
#include "gobj.h"
#include "gscr_env.h"
#include "gscr_scene.h"
#include "gshadow.h"
#include "gsound.h"
#include "gupdate.h"
#include "gwnddemo.h"
#include "gxxnew.h"
#include "pacer.h"
#include "ranim.h"
#include "rdevice.h"
#include "rflush.h"
#include "rfx.h"
#include "rgoxx.h"
#include "rhud.h"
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
#define F32(p, off) (*(float *)((uint8_t *)(p) + (off)))
#define U32(p, off) (*(uint32_t *)((uint8_t *)(p) + (off)))

#define PI_D 0x1.921fb6p+1                /* qword 0x5311f8: (double)(float)π */
#define C001 0x1.47ae14p-7                /* qword 0x531588: (double)0.01f */
#define C0005 0x1.47ae14p-8               /* qword 0x531470: (double)0.005f */

static uint8_t s_paused, s_whole, s_follow;
static struct gplayer *s_players[3];
static int32_t s_ta_run, s_won, s_boss_on, s_shake_n, s_load_code;
static float s_shake[3], s_att_idle[3], s_att_act2[3], s_att_act3[3];
static uint32_t s_seq, s_guard, s_mirror_tex;
static bs3_tile s_tiles[238];
static void *s_env_tex, *s_env_def;
static const float s_up[3] = { 0.0f, 1.0f, 0.0f }, s_fwd[3] = { 0.0f, 0.0f, -1.0f };
/* .rdata 0x531ad0 (rhost checks it): a tile's model by index (row-major, 14 a row), −1 none */
RETAIL_STATIC(0x531ad0, const int32_t, s_kinds, [238]) = {
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, 1, 1, 1, 1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, 1, 1, -1, -1, -1, 1, 1, -1, -1, -1,
    -1, -1, 1, 1, -1, -1, 1, 1, -1, -1, 1, 1, -1, -1,
    -1, -1, 1, -1, -1, 1, 1, 1, 1, 1, -1, -1, 1, -1,
    -1, 1, -1, 1, 1, 2, 2, 2, 2, 1, 1, -1, 1, -1,
    -1, -1, 1, -1, 1, 2, 1, 1, 1, 2, 1, -1, 1, -1,
    -1, 1, -1, 1, 2, 1, 2, 2, 1, 2, 1, -1, 1, -1,
    -1, -1, 1, 1, 2, 1, 2, 0, 2, 1, 2, 1, 1, -1,
    -1, 1, -1, 1, 2, 1, 2, 2, 1, 2, 1, -1, 1, -1,
    -1, -1, 1, -1, 1, 2, 1, 1, 1, 2, 1, -1, 1, -1,
    -1, 1, -1, 1, 1, 2, 2, 2, 2, 1, 1, -1, 1, -1,
    -1, -1, 1, -1, -1, 1, 1, 1, 1, 1, -1, -1, 1, -1,
    -1, -1, 1, 1, -1, -1, 1, 1, -1, -1, 1, 1, -1, -1,
    -1, -1, -1, -1, 1, 1, -1, -1, -1, 1, 1, -1, -1, -1,
    -1, -1, -1, -1, -1, 1, 1, 1, 1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
/* .rdata 0x531e88 (rhost checks it): the leap's nudge by the player's tile — off the floor's edge back onto it */
RETAIL_STATIC(0x531e88, const int32_t, s_aim, [238]) = {
    58, 43, 43, 29, 29, 14, 14, 14, 13, 13, 27, 27, 40, 40,
    44, 29, 29, 15, 15, 0, 0, 0, 0, 14, 14, 27, 27, 41,
    43, 29, 14, 14, 0, 0, 0, 0, 0, 0, 0, 13, 13, 27,
    29, 15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 14, 27,
    15, 14, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 13,
    1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1,
    2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1,
    1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1,
    2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1,
    1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1,
    2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1,
    1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1,
    -13, -14, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -15,
    -27, -13, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -14, -29,
    -41, -27, -14, -14, 0, 0, 0, 0, 0, 0, 0, -15, -15, -29,
    -40, -27, -27, -13, -13, 0, 0, 0, 0, -14, -14, -29, -29, -43,
    -54, -41, -41, -27, -27, -14, -14, -14, -15, -15, -29, -29, -54, -54 };
/* .rdata 0x53231c [2][19] (even rows, odd rows) and 0x532308 [19] */
RETAIL_STATIC(0x53231c, const int8_t, s_ring, [38]) = { -29, -28, -27, -16, -15, -14, -13, -2, -1, 0, 1, 2, 12, 13, 14, 15, 27, 28, 29,
                                   -29, -28, -27, -15, -14, -13, -12, -2, -1, 0, 1, 2, 13, 14, 15, 16, 27, 28, 29 };
RETAIL_STATIC(0x532308, const int8_t, s_ring_dmg, [19]) = { 1, 1, 1, 1, 2, 2, 1, 1, 2, 3, 2, 1, 1, 2, 2, 1, 1, 1, 1 };
/* .rdata 0x532364 [29] / 0x532384 [5] */
RETAIL_STATIC(0x532364, const int8_t, s_spot_vol, [29]) = { 0, 3, 4, 5, 6, 7, 8, 9, 11, 12, 13, 14, 15, 16, 17, 19, 20, 21, 22, 23, 24, 25,
                                       27, 28, 29, 30, 31, 32, 33 };
static const int8_t s_spot_of[5] = { 0, 1, 2, 3, 4 };
static const char *const s_tile_models[3] = { "data\\map\\mapobj\\koware_00\\koware_00.ymo",
                                              "data\\map\\mapobj\\koware_01\\koware_01.ymo",
                                              "data\\map\\mapobj\\koware_02\\koware_02.ymo" };   /* .rdata 0x531aa4 0x531a7c
                                                                                             * 0x531a54 */
RETAIL_STATIC(0x532278, const uint16_t, s_sounds, [7]) = { 114, 101, 102, 106, 107, 265, 271 };
static void draw_cb(drawrec *r, uint32_t arg) { boss3_draw(r, (bs3_boss *)(uintptr_t)arg); }
bs3_refs g_bs3 = { &s_paused, &s_whole, &s_follow, s_players, 0, &s_ta_run, &s_won, &s_boss_on, s_shake, &s_shake_n, &s_seq,
                 &s_guard, s_att_idle, s_att_act2, s_att_act3, s_tiles, &s_env_tex, &s_env_def, &s_mirror_tex, &s_load_code,
                 s_up, s_fwd, 0, s_kinds, s_aim, s_ring, s_ring_dmg, s_spot_vol, s_spot_of, s_tile_models, s_sounds, draw_cb };

/* PORT-DEBT-candidate (reviewer): the unported callees' defaults (the set-up fails as without a device; the rest nothing) */
static void no_anim(ranim_ctl *c, rmesh_ctx *x, uint32_t f) { (void)c; (void)x; (void)f; }
static int32_t no_target(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d)
{
    (void)m; (void)w; (void)h; (void)a; (void)b; (void)c; (void)d;
    return (int32_t)0x80004005;
}
static void no_mirror_free(gxx_mirror *m) { (void)m; }
static void no_ctl_free(ranim_ctl *c) { (void)c; }
static void no_queue(void *q, const int32_t *d, uint32_t n, void *b) { (void)q; (void)d; (void)n; (void)b; }
static void mesh_setup_c(void *mesh, const char *model, const float *pos, const float *scale, const float *rot, uint32_t flags,
                         int32_t type, int32_t a, const uint8_t *b, const uint8_t *c, const uint8_t *d)
{
    mesh_setup(mesh, model, pos, scale, rot, flags, type, a, b, c, d);
}
bs3_calls g_bs3_calls = { fx_spawn, fx_spawn, shadow_decal, shadow_decal, fx_spawn, fx_spawn, fx_spawn,
                        { fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn,
                          fx_spawn, fx_spawn },
                        fx_spawn, xx_projectile, fx_spawn, no_anim, no_target, mesh_setup_c, no_mirror_free, no_mirror_free,
                        no_ctl_free, no_queue, rc_release };

static const float s_zero3[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537390 */
static const float s_ones3[3] = { 1.0f, 1.0f, 1.0f };   /* .rdata 0x537380 */
static const char s_node[] = "f_0052";                  /* .rdata 0x531738 */

static struct gplayer *player(void) { return g_bs3.players[0]; }
static float dt(void) { return g_pacer_cfg->step; }    /* 0x56a030 */

/* FUN_004754d0: tile i's x — 3 (i mod 14) − 22.5 (qword 0x532240), + 1.5 (.rdata 0x52c0b8, a float) on odd rows (i / 14
 * odd: signed), stored as a float and reloaded */
float boss3_tile_x(int32_t i)
{
    const int32_t q = i / 14;
    const int32_t r = i - q * 14;
    const float off = q % 2 == 0 ? 0.0f : 1.5f;
    return xf32(((long double)(3 * r) - 22.5) + off);
}

/* FUN_00475540: tile i's z — 33.75 − (i / 14) × 2.25 (qwords 0x532248 / 0x532250; signed), stored as a float */
float boss3_tile_z(int32_t i)
{
    return xf32(33.75L - (long double)(i / 14) * 2.25);
}

/* FUN_00475580: sound 106; the leap's tile — the player's row (36.375 − z) / 2.25 (qwords 0x532260 / 0x532250; truncated,
 * into [0, 16]) and column (x + 22.5, − 1.5 on odd rows, / 3: 0x532258 / 0x52fde8 / 0x52ddc0; into [0, 13]) + its nudge
 * (.rdata 0x531e88); where it is now kept (from_x / from_z), the slam not yet made */
int32_t boss3_aim(bs3_boss *o)
{
    gs_play(106, 0x400);
    const struct gplayer *pl = player();
    int32_t row = crt_ftol((36.375L - pl->pos[2]) / 2.25);
    if (row < 0) row = 0;
    else if (row >= 17) row = 16;
    long double x = (long double)pl->pos[0] - -22.5;
    if (row % 2 != 0) x -= 1.5;
    int32_t col = crt_ftol(x / 3.0);
    if (col < 0) col = 0;
    else if (col >= 14) col = 13;
    const int32_t k = 14 * row;
    o->from_x = o->pos[0];
    o->from_z = o->pos[2];
    o->tile = g_bs3.aim[k + col] + k + col;
    o->slammed = 0;
    return col;
}

/* FUN_004767c0: the next attack — within 5 of the player (retail's squared distance is dz·dx + dx²: fld st(0); fmulp st(2)
 * multiplies dz by dx; NaN / 5 or more: the leap) a draw: even the sweep (act 6, its effects to make, sound 114), odd the
 * leap (act 1, 0x475580: a tail jump) */
void boss3_next(bs3_boss *o)
{
    const struct gplayer *pl = player();
    const float dx = xf32((long double)o->pos[0] - pl->pos[0]);
    const float dz = xf32((long double)o->pos[2] - pl->pos[2]);
    const long double s = (long double)dz * dx + (long double)dx * dx;
    if (s < 25.0) {                                                   /* qword 0x52dd18; test ah, 5; jp */
        if ((int32_t)random_u15() % 2 == 0) {
            o->act = 6;
            o->fx_bits = 0;
            gs_play(114, 0x400);
            return;
        }
    }
    o->act = 1;
    boss3_aim(o);
}

/* FUN_00475f30: the slam — sound 107, effect 54 at pos; the 19 tiles about the target (.rdata 0x53231c by the row's parity,
 * 0x532308 their HP lost): each in the grid (unsigned ≤ 237) with a mesh loses it; at 0 or below the tile is 0 and its mesh
 * dies (dead bit, not live, the slot cleared), else its material 0 c2 / c2 wave = (3 − hp) / 4 (qword 0x52ec78) */
void boss3_crack(bs3_boss *o)
{
    gs_play(107, 0x400);
    const float pos[3] = { o->pos[0], o->pos[1], o->pos[2] };
    g_bs3_calls.fx_crack(54, pos, s_zero3, s_ones3, 0, 1, &o->stats, 0.0f, 1.0f, -1, 0, -1);
    for (int32_t i = 0; i < 19; i++) {                               /* (retail: 0..11 unrolled by 8 within, then 16..18) */
        const int32_t t = o->tile;
        const uint32_t k = (uint32_t)(t + g_bs3.ring[19 * (t / 14 % 2) + i]);
        if (k > 237) continue;
        bs3_tile *e = &g_bs3.tiles[k];
        if (!e->mesh) continue;
        e->hp -= g_bs3.ring_dmg[i];
        if (e->hp > 0) {
            uint8_t *mat = *(uint8_t **)((uint8_t *)e->mesh + 0x338); /* its controller's working materials (+0x2E0 + 0x58) */
            const float v = xf32((long double)(3 - e->hp) * 0.25);
            F32(mat, 0x28) = v;                                       /* c2_wave[0].val */
            F32(mat, 0x18) = v;                                       /* c2[0] */
        } else {
            e->hp = 0;
            gobj *m = e->mesh;
            m->state |= 2;
            m->flags &= ~0x80u;
            e->mesh = 0;
        }
    }
}

/* FUN_00475dc0 (SEH: the GoMesh's new): the arena's floor — each of the 238 grid cells with a model (.rdata 0x531ad0) a
 * GoMesh (pool 12, 0x450: 0x43d750 + 0x48f090) at (0x4754d0(i), 0, 33.75 − (i / 14) × 2.25 (unsigned)) set up as type 1
 * "LABEL" (0x48f1c0) with 3 HP, its material 0 coloured (flags bit 1) at c2 / c2 wave 0; the others {0, 0} */
void boss3_floor(void)
{
    for (int32_t i = 0; i < 238; i++) {
        bs3_tile *e = &g_bs3.tiles[i];
        if (g_bs3.kinds[i] == -1) {
            e->hp = 0;
            e->mesh = 0;
            continue;
        }
        e->hp = 3;
        void *slot = pool_alloc(&g_gobj.pool[GP_MESH], 0x450);       /* (retail's catch cannot run: the constructor cannot
                                                                       * throw) */
        void *m = slot ? mesh_new(slot) : 0;
        e->mesh = m;
        const float rot[3] = { s_zero3[0], s_zero3[1], s_zero3[2] };
        const float scale[3] = { s_ones3[0], s_ones3[1], s_ones3[2] };
        float pos[3];
        pos[0] = boss3_tile_x(i);
        pos[1] = 0.0f;
        pos[2] = xf32(33.75L - (long double)((uint32_t)i / 14u) * 2.25);   /* qwords 0x532248 / 0x532250 */
        g_bs3_calls.mesh_setup(m, g_bs3.tile_models[g_bs3.kinds[i]], pos, scale, rot, 0, 1, 0, (const uint8_t *)"LABEL", 0, 0);
        uint8_t *mat = *(uint8_t **)((uint8_t *)e->mesh + 0x338);    /* (re-read from the tile; no NULL test) */
        U32(mat, 0) |= 2;
        F32(mat, 0x28) = 0.0f;
        F32(mat, 0x18) = 0.0f;
    }
}

/* the effect on node f_0052 (0x4e6850 of ctx[0]) at its origin, attached by `at` (a function static, set once by its guard
 * bit) as `mode` — retail does not test the effect for NULL */
static void node_fx(bs3_boss *o, bs3_fx_fn *fn, int32_t id, uint32_t bit, float *at, float y)
{
    const D3DMATRIX *n = model_node_world(o->ctx[0], s_node);
    if (!n) return;
    struct geffect *fx = fn(id, s_zero3, s_zero3, s_ones3, 0, 1, &o->stats, 0.0f, 1.0f, -1, 0, -1);
    if (!(*g_bs3.guard & bit)) {
        *g_bs3.guard |= bit;
        at[0] = 0.0f;
        at[1] = y;
        at[2] = 0.0f;
    }
    fx_attach(fx, n, at, 0, 0, 1);
}

/* act 6 at key 97: twelve 50s about it — (±2, ±3.5, ±5 on x) × (+, − on z), x first (qwords 0x52e900 / 0x52ff20 / 0x52ebe8) */
static void ring(bs3_boss *o)
{
    static const double d[3] = { 2.0, 3.5, 5.0 };
    int32_t n = 0;
    for (int sx = 0; sx < 2; sx++)
        for (int sz = 0; sz < 2; sz++)
            for (int j = 0; j < 3; j++, n++) {
                float p[3];
                p[0] = sx ? xf32((long double)o->pos[0] - d[j]) : xf32((long double)o->pos[0] + d[j]);
                p[1] = o->pos[1];
                p[2] = sz ? xf32((long double)o->pos[2] - d[j]) : xf32(d[j] + (long double)o->pos[2]);
                g_bs3_calls.fx_ring[n](50, p, s_zero3, s_ones3, 0, 1, &o->stats, 0.0f, 1.0f, -1, 0, -1);
            }
}

/* the AI's whole sub-step past the death check: idle or the act's effects, its motion's end */
static void think_step(bs3_boss *o, int32_t t)
{
    if (o->act == 0) {
        if (t < 14) o->fx_bits &= ~1u;
        else if (!(o->fx_bits & 1)) {
            o->fx_bits |= 1;
            node_fx(o, g_bs3_calls.fx_idle, 53, 1, g_bs3.att_idle, -0.5f);   /* .rdata 0x52fe54 */
        }
        if (t < 15) o->fx_bits &= ~2u;
        else if (!(o->fx_bits & 2)) {
            o->fx_bits |= 2;
            if (--o->left == 0) {
                if (!((long double)o->stats.max_hp * 0.5 >= o->stats.hp)) o->left = 1;   /* qword 0x52dab8; fcompp: test ah, 1;
                                                                       * jne (NaN: 1) */
                else o->left = (int32_t)random_u15() % 3 + 2;
                boss3_next(o);
            }
        }
        if (o->act) anim_set(&o->ctl, o->act, 1, 0, (uint32_t)-1);
        return;
    }
    if (o->act == 2 && !(o->fx_bits & 1)) {
        o->fx_bits |= 1;
        node_fx(o, g_bs3_calls.fx_act2, 52, 2, g_bs3.att_act2, -0.5f);
    }
    if (o->act == 3 && !(o->fx_bits & 2)) {
        o->fx_bits |= 2;
        node_fx(o, g_bs3_calls.fx_act3, 51, 4, g_bs3.att_act3, -2.0f);  /* .rdata 0x532360 */
    }
    if (o->act == 6) {
        if (t >= 97 && !(o->fx_bits & 1)) {
            o->fx_bits |= 1;
            ring(o);
        }
        if (o->act == 6 && t >= 100 && !(o->fx_bits & 2)) {
            o->fx_bits |= 2;
            const float sc[3] = { 0x1.4cccccp-1f, 0x1.4cccccp-1f, 0x1.4cccccp-1f };   /* .rdata 0x52f824: 0.65 */
            o->fx55 = g_bs3_calls.fx_pool(55, o->pos, s_zero3, sc, 0, 1, &o->stats, 0.0f, 1.0f, -1, 0, -1);
        }
    }
    if (!(o->ctl.flags & 1)) return;
    switch (o->act) {                                                 /* jump table .text 0x477988 (act − 1, 0..7) */
    case 1: o->act = 2; break;
    case 2: o->act = 3; break;
    case 3: {
        const int32_t k = o->tile;
        o->act = 4;
        o->pos[0] = xf32((long double)boss3_tile_x(k) + 1.5);        /* qword 0x52fde8 */
        o->pos[2] = xf32(((long double)boss3_tile_z(k) + 0.75) + 0.75);   /* qword 0x52f928 */
        break;
    }
    case 4: o->act = 5; break;
    case 6: o->act = 7; break;
    case 7: o->act = 8; break;
    case 8: o->act = 9; break;
    default:                                                          /* 5, 9 (others) */
        if (--o->left == 0) {
            o->act = 0;
            o->left = (int32_t)random_u15() % 3 + 1;
        } else boss3_next(o);
        break;
    }
    anim_set(&o->ctl, o->act, 0, 0, (uint32_t)-1);
    o->atk_id = ((++*g_bs3.seq) & 0xffffffu) | 0x4000000u;
}

/* FUN_00476860 (SEH: the statics' guard): the key k = floor(t). On a whole sub-step: the HUD on an HP change; under 1 HP the
 * clock stopped, idle at key 15 the motion stops, acts 1 / 6 cut off (6 with its pool: closed (+0x194), sound 114 faded over
 * 800 ms) to idle (blended) — idle: the kill once with the player alive (0x579e18 1, the fight off, the award 0x46c9e0, the
 * player untouchable 120) and nothing more this call; else one attack left. Then idle / the acts (think_step). Every call:
 * acts 2 / 3 fly from from_x / from_z to the tile by s = (t − 21) / 31 (the slam at s ≥ 1, once); act 6 from key 85 sinks
 * (y 0.75 − 0.75 s, s = (t − 85) / 15 to 1), 8 / 9 from 153 rise (y 0.75 s); 7 / 8 drift toward the player 0.11 × dt (the
 * pool too, no NULL test) unless within 0.05 */
void boss3_think(bs3_boss *o)
{
    const float tf = o->ctl.t;
    const int32_t t = crt_ftol(xf32(floor((double)tf)));
    if (*g_bs3.whole) {
        if (o->hud_hp != o->stats.hp) {                               /* fucompp 44h; jnp (NaN: differs) */
            o->hud_hp = o->stats.hp;
            hud_set(g_bs3.hud, o->hud_id, 6, o->stats.hp, o->stats.max_hp);
        }
        if (1.0f > o->stats.hp) {                                     /* fcomp 41h; jne (NaN: alive) */
            *g_bs3.ta_run = 0;
            const int32_t a = o->act;
            if (a == 0 && t == 15) o->anim_on = 0;
            if (a == 1 || a == 6) {
                if (a == 6 && (o->fx_bits & 2)) {
                    ((uint8_t *)o->fx55)[0x194] = 1;                  /* geffect.check */
                    gs_fade_out(114, 800);
                }
                o->act = 0;
                anim_set(&o->ctl, 0, 1, 0, (uint32_t)-1);
            }
            if (o->act == 0) {
                if (g_ps->stats.hp >= 1.0f && !o->dead) {             /* 0x579a6c; fcomp 41h; jp (NaN: no) */
                    o->dead = 1;
                    *g_bs3.won = 1;
                    *g_bs3.boss_on = 0;
                    boss_award(&o->stats);
                    player()->no_hit = 120;
                }
                return;
            }
            o->left = 1;
        }
        think_step(o, t);
    }
    const int32_t a = o->act;
    if (a == 2 || a == 3) {
        float s = xf32(((long double)tf - 21.0) / 31.0);              /* qwords 0x52db28 / 0x532358 */
        if (1.0f <= s) {                                              /* fcom 41h; jp (NaN: not clamped) */
            s = 1.0f;
            if (!o->slammed) {
                pad_cue(3);
                g_bs3.shake_amp[0] = 0.25f;                            /* .rdata 0x52d66c */
                *g_bs3.shake_n = 20;
                g_bs3.shake_amp[1] = 0.25f;
                g_bs3.shake_amp[2] = 0.0f;
                const float *f = g_bs3.fwd;
                g_bs3_calls.shot((struct gplayer *)(void *)o, 14, 65, o->pos[0], 1.0f, o->pos[2], f[0], f[1], f[2], 0.0f, 0.0f, 0.0f,
                                0.0f, 1.0f, 0, 0, 0, 0.0f, 184.0f, 0.0f, 0.0f, 0.0f);   /* .rdata 0x532354 */
                boss3_crack(o);
                o->slammed = 1;
            }
        }
        const int32_t k = o->tile;
        o->pos[0] = xf32(((long double)boss3_tile_x(k) + 1.5 - o->from_x) * s + o->from_x);
        const float c = xf32(33.75L - (long double)(k / 14) * 2.25);
        o->pos[2] = xf32(((((long double)c + 0.75) + 0.75) - o->from_z) * s + o->from_z);
    }
    if (a == 6 && tf >= 85.0f) {                                      /* .rdata 0x532350; fcom: test ah, 1; jne (NaN: no) */
        float u = xf32(((long double)tf - 85.0) / 15.0);              /* qwords 0x532348 / 0x52bf50 */
        if (1.0f <= u) u = 1.0f;
        o->pos[1] = xf32(0.75L - (long double)u * 0.75);
    }
    if ((a == 8 || a == 9) && 153.0f <= tf) {                         /* .rdata 0x532344; fcomp 41h; jp (NaN: no) */
        float w = xf32(((long double)tf - 153.0) / 15.0);             /* qword 0x52ebd0 */
        if (1.0f <= w) w = 1.0f;
        o->pos[1] = xf32(0.75L * w);
    }
    if (a == 7 || a == 8) {
        const struct gplayer *pl = player();
        const float dx = xf32((long double)pl->pos[0] - o->pos[0]);
        const float dz = xf32((long double)pl->pos[2] - o->pos[2]);
        const float d = sqrt_tab(xf32((long double)dz * dz + (long double)dx * dx));
        if (!((long double)d > 0x1.99999ap-5)) return;                /* qword 0x52fea0; fcom 41h; jne (NaN: stays) */
        const float k = xf32((long double)dt() * 0x1.c28f5cp-4);      /* qword 0x531308: 0.11 */
        const float m = xf32((long double)k / d);
        const float vx = xf32((long double)dx * m);
        const float vz = xf32((long double)dz * m);
        o->pos[0] = xf32((long double)vx + o->pos[0]);
        o->pos[2] = xf32((long double)vz + o->pos[2]);
        struct geffect *g = o->fx55;
        g->xform._41 = xf32((long double)vx + g->xform._41);
        g->xform._43 = xf32((long double)vz + g->xform._43);
    }
}

/* the spots onto the body (a whole sub-step): spot i at volume {1, 2, 10, 18, 26} (vols[0, 1, 9, 17, 25]) — pos, its volume
 * and its hit sphere — its damage dealt summed and cleared (NaN taken); their chained volumes from .rdata 0x532364 (one index
 * running across the five chains); the weak spot's radius + 0.5. Returns the damage taken */
static float spots_place(bs3_boss *o)
{
    static const uint8_t vol[5] = { 0, 1, 9, 17, 25 };
    float taken = 0.0f;
    for (int i = 0; i < 5; i++) {
        const gcoll *v = &o->vols[vol[i]];
        gxx *x = o->spots[i];
        memcpy(x->pos, v->at, 12);
        memcpy(x->coll.at, v->at, 12);
        x->coll.r = v->r;
        memcpy(x->hit_at, v->at, 12);
        x->hit_r = v->r;
        if (!(0.0f == x->u.attack.dealt)) {                           /* fcom 44h; jnp */
            taken = i == 0 ? xf32((long double)x->u.attack.dealt + 0.0)   /* qword 0x52d028 */
                           : xf32((long double)x->u.attack.dealt + taken);
            x->u.attack.dealt = 0.0f;
        }
    }
    int32_t k = 0;
    for (uint32_t i = 0; i < 5; i++) {
        for (gcoll *c = o->spots[g_bs3.spot_of[i]]->coll.next; c; c = c->next, k++) {
            const int32_t s = g_bs3.spot_vol[k];
            const gcoll *src = s ? &o->vols[s - 1] : &o->coll;
            memcpy(c->at, src->at, 12);
            c->r = src->r;
        }
    }
    o->spots[0]->coll.r = xf32((long double)o->spots[0]->coll.r + 0.5);   /* qword 0x52dab8 */
    return taken;
}

/* dying, from die_t 201: each volume a draw (inlined); 1 in 64 with its wait out a burst — rot (0, (k mod 360)° (π / 180:
 * qwords 0x5311f8 / 0x52ec48), 0), scale 0.01 + 0.01 (k mod 150) each axis (three draws), then 1 in 10 (k mod 100 < 10) dust (7,
 * tex 402, 0xA0FFFFFF, size 0.01 + 0.005 (k mod 400)) else effect 64 at its centre — then 32 sub-steps' wait; each wait counts
 * down */
static void debris(bs3_boss *o)
{
    uint8_t *w = o->debris;
    for (gcoll *c = &o->coll; c; c = c->next, w++) {                 /* (retail tests &coll for NULL first) */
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
                xx_dust(7, 402, 0xa0ffffffu, 0, 2, 1, c->at, size, 0x1.47ae14p-2f, 0x1.89374cp-7f, 0.0f, 0);   /* .rdata
                                                                                                    * 0x530fa8, 0x530fac */
            } else {
                g_bs3_calls.fx_burst(64, c->at, rot, sc, 0, 1, &o->stats, 0.0f, 1.0f, -1, 0, -1);
            }
            *w = 32;
        }
        if (*w) (*w)--;
    }
}

/* FUN_004779b0 (GoBoss3::vf8): scripted (+0x23C non-zero) nothing at all. Unpaused: the motion stepped (anim_on), the AI
 * (0x476860), shade + dt / 60 to 1, alpha toward s_alpha, the flash's decay, the pose (0x4e8a00); on a whole sub-step: the key,
 * 0x448da0, the points (0x4e3c30) onto the volumes, the spots (spots_place) and the damage off the HP (under 1: 0), the spots
 * armed (0: acts 3 / 4; 1..4: act 6 from key 95, 7, 8, 9 to key 140) with the attack id, dying (sound 101 + effect 208 on
 * f_0052 at once, 102 at 200, pad cues 5 at 200 / 260 / 320 / 380, 4 at 440, the debris past 200). Drawing (its model's sphere
 * in view): the type-0 record (layer 11) while alpha > 0; the shadow at (x, 0.35, z − 0.5): the mirror's pass (36 below, up
 * (−1, 0, 0)) then a decal of 7 (z + 1, alpha shade × 128), else one of 2.5 (alpha shade's bits) — each a blob when the decal
 * fails */
void boss3_update(bs3_boss *o)
{
    if (o->scripted) return;
    if (!*g_bs3.paused) {
        if (o->anim_on) anim_step(&o->ctl, dt());
        boss3_think(o);
        const float sh = xf32((long double)dt() * 0x1.111112p-6 + o->shade);   /* qword 0x531590: 1/60 */
        o->shade = sh;
        if (1.0f < sh) o->shade = 1.0f;                               /* fcom st(1): test ah, 5; jp (NaN: kept) */
        if (o->s_alpha != o->alpha) {                                 /* fucompp 44h; jnp (NaN: differs) */
            if (1.0f <= o->s_alpha_rate) o->alpha = o->s_alpha;       /* (the 1.0 left on the stack) fcomp 41h; jp (NaN:
                                                                       * approach) */
            else approach(&o->alpha, o->s_alpha, xf32((long double)dt() * o->s_alpha_rate));
        }
        if (!(0.0f == o->flash)) {                                    /* fcom 44h; jnp (NaN: decays) */
            const float k = xf32((long double)dt() * 0x1.333334p-4);  /* qword 0x530f78: 0.075 */
            o->flash = xf32((long double)o->flash - k);
            if (o->flash < 0.0f) o->flash = 0.0f;                     /* test ah, 5; jp */
        }
        anim_ctl_pose(&o->ctl, &o->xform, (const D3DMATRIX *)g_identity);
        if (*g_bs3.whole) {
            const int32_t t = crt_ftol(xf32(floor((double)o->ctl.t)));
            obj_dec_counts(o);
            anim_points(o->ctx[0]);
            const ranim_pt *pts = o->ctx[0]->pts;
            uint32_t k = 0;
            for (gcoll *c = &o->coll; c; c = c->next, k++) memcpy(c->at, pts[k].pos, 12);   /* (retail tests &coll first) */
            const float taken = spots_place(o);
            if (taken > 0.0f) {                                       /* fcom st(1) (0): 41h; jne */
                o->stats.hp = xf32((long double)o->stats.hp - taken);
                if (1.0f > o->stats.hp) o->stats.hp = 0.0f;           /* fcompp 41h; jne */
            }
            gxx *s0 = o->spots[0];
            if (o->act == 3 || o->act == 4) {
                s0->u.attack.arg = (int32_t)o->atk_id;
                s0->u.attack.kind = 1;
            } else s0->u.attack.kind = 0;
            const int32_t a = o->act;
            if ((a == 6 && t >= 95) || a == 7 || a == 8 || (a == 9 && t <= 140)) {
                for (int i = 4; i >= 1; i--) o->spots[i]->u.attack.arg = (int32_t)o->atk_id;
                for (int i = 4; i >= 1; i--) o->spots[i]->u.attack.kind = 1;
            } else {
                for (int i = 4; i >= 1; i--) o->spots[i]->u.attack.kind = 0;
            }
            if (1.0f > o->stats.hp) {                                 /* fcomp 41h; jne */
                o->die_t++;
                if (o->die_t == 1) {
                    gs_play(101, 0x400);
                    const D3DMATRIX *n = model_node_world(o->ctx[0], s_node);
                    if (n) {
                        struct geffect *fx = g_bs3_calls.fx_die(208, o->pos, s_zero3, s_ones3, 0, 1, &o->stats, 0.0f, 1.0f, -1, 0,
                                                               -1);
                        fx_attach(fx, n, s_zero3, 0, 0, 2);           /* (no NULL test) */
                    }
                }
                if (o->die_t == 200) gs_play(102, 0x400);
                if (o->die_t == 200 || o->die_t == 260 || o->die_t == 320 || o->die_t == 380) pad_cue(5);
                if (o->die_t == 440) pad_cue(4);
                if (o->die_t > 200) debris(o);
            }
        }
    }
    if (!*g_bs3.follow) return;
    const rmesh_ctx *cx = o->ctx[0];
    const float c[3] = { xf32((long double)ctx_f(cx, 0x94) + o->pos[0]), xf32((long double)ctx_f(cx, 0x98) + o->pos[1]),
                         xf32((long double)ctx_f(cx, 0x9c) + o->pos[2]) };   /* the model's bounding sphere (+0x94, r +0xA0) */
    if (!rs_frustum_sphere(c, ctx_f(cx, 0xa0))) return;
    if (0.0f < o->alpha) {                                            /* fcomp: test ah, 5; jp */
        drawrec_cb *r = draw_alloc(11, 0, 36);
        if (r) {
            r->h.key0 = (int32_t)(g_rspecial->seq & 0xffffff);
            const float *eye = g_view->eye;
            const float d0 = xf32((long double)eye[0] - o->pos[0]);
            const float d1 = xf32((long double)eye[1] - o->pos[1]);
            const float d2 = xf32((long double)eye[2] - o->pos[2]);
            g_rspecial->seq++;
            r->h.key1 = crt_ftol((((long double)d1 * d1 + (long double)d0 * d0) + (long double)d2 * d2) * 10000.0);   /* qword
                                                                                                         * 0x531250 */
            r->fn = g_bs3.draw_cb;
            r->arg = (uint32_t)(uintptr_t)o;
        }
    }
    float at[3] = { o->pos[0], o->pos[1], xf32((long double)o->pos[2] - 0.5) };   /* qword 0x52dab8 */
    if (mirror_rt_begin(&o->mirror) < 0) {
        const float f = xf32((long double)o->shade + 1.0);            /* qword 0x52c080 */
        uint32_t b;
        memcpy(&b, &f, 4);
        const uint32_t rgba = ((b << 9) | (uint32_t)-(int32_t)(b >> 30)) & 0xff000000u;   /* the mantissa's top byte (2.0
                                                                       * and up: 0xFF) */
        at[1] = 0x1.666666p-2f;                                       /* .rdata 0x52c658: 0.35 */
        if (g_bs3_calls.decal(3, rgba, at, 2.5f, 0x1.666666p-2f, 2))   /* .rdata 0x530cb8 */
            shadow_blob(3, rgba, at, 2.5f, 0x1.666666p-2f, 2, g_bs3.up);
        return;
    }
    anim_pose(o->ctx[1], &o->xform, &o->local, o->ctl.t, 0, 0x7fffffff, 0.0f);
    mirror_pass((const D3DMATRIX *)(const void *)&o->mirror, o->ctx[1], o->pos, 36.0f, 1, 0);   /* .rdata 0x5319dc */
    mirror_rt_end();
    at[2] = xf32((long double)at[2] + 1.0);
    at[1] = 0x1.666666p-2f;
    const uint32_t rgba = trunc64((long double)o->shade * 128.0) << 24;   /* qword 0x52ecc0 */
    if (g_bs3_calls.decal_rt(4, rgba, at, 7.0f, 0x1.666666p-2f, 2))     /* .rdata 0x52fd58 */
        shadow_blob(4, rgba, at, 7.0f, 0x1.666666p-2f, 2, g_bs3.up);
}

/* FUN_00476610: its model (tree flags 0x100, 0x300 with DP3Bump 0x5676ad) at its alpha, with c23 = the flash (0x4d8fc0) while
 * that is non-zero (NaN counts), reset to 0 afterwards */
void boss3_draw(drawrec *r, bs3_boss *o)
{
    (void)r;
    uint8_t glow = 0;
    if (!(0.0f == o->flash)) {                                        /* fcomp 44h; jnp */
        glow = 1;
        rs_upload_glow(o->flash);
    }
    const uint32_t flags = *g_dp3bump ? 0x300 : 0x100;
    o->ctx[0]->alpha = o->alpha;
    rs_draw_tree_morphed(o->ctx[0], flags, NULL);
    if (glow) rs_upload_glow(0.0f);
}

/* FUN_00475930 (SEH, /GS; the script layer's 0x4967a0 after the constructor 0x476700): its two models (0x4e7f80(path, 1, 2);
 * none: RuntimeError at lines 127 / 134 of ".\object\go_boss3.cpp", the status 0x5e64cc and the path), the first's materials
 * flagged (0x4e6870, before the second's load); shade 0, alpha 1, its stats (0x446af0(2)); act 3 — the motion controller
 * (0x4e8b10(ctx[0], 13)) at it; its volumes: coll (0x88, mask 3) and the model's points − 1 more (new[] zeroed, chained), each
 * with coll's flags and mask, a sphere, the point's +0x20 its radius; the five spots (GoXx sub 16 boss 2, one i, r 0.5, 2 / 8
 * volumes) with its stats, atk_add 1, the arms def 999; left 1, tile 119, from (0x4754d0(119) + 1.5, 17.25), anim_on 1;
 * the sphere map spheremap_udo.dds (0x4de640(…, 23, 1, 2, 0, 1)) at +0x3A0 and 0x5e2788; the mirror's 512 × 512 target (its
 * texture → 0x5e6190); its 7 sounds preloaded */
void boss3_setup(bs3_boss *o)
{
    static const char *const path[2] = { "data\\enemy\\boss3\\boss3.ymo", "data\\enemy\\boss3\\boss3_l.ymo" };   /* .rdata
                                                                       * 0x5322e4, 0x5322ac */
    char msg[300];
    o->ctx[0] = (rmesh_ctx *)(void *)mdl_get(path[0], 1, 2);
    if (!o->ctx[0]) {
        rt_format(msg, 300, *g_bs3.load_code, path[0], 0);
        rt_throw(127, ".\\object\\go_boss3.cpp", msg);                /* (0x4c4420 + _CxxThrowException) */
    }
    mdl_mats_flag((mdl_ctx *)(void *)o->ctx[0]);
    o->ctx[1] = (rmesh_ctx *)(void *)mdl_get(path[1], 1, 2);
    if (!o->ctx[1]) {
        rt_format(msg, 300, *g_bs3.load_code, path[1], 0);
        rt_throw(134, ".\\object\\go_boss3.cpp", msg);
    }
    o->shade = 0.0f;
    o->alpha = 1.0f;
    stats_by_kind(2, &o->stats);
    o->act = 3;
    g_bs3_calls.anim_init(&o->ctl, o->ctx[0], 13);
    anim_set(&o->ctl, o->act, 0, 0, (uint32_t)-1);
    o->ncontact = 10;
    o->contacts = o->contact;
    o->coll.flags = 0x88;
    o->coll.mask = 3;
    const uint32_t n = o->ctx[0]->npts;
    o->nvol = n;
    if (n > 1) {
        const uint64_t bytes = (uint64_t)(n - 1) * 44u;
        gcoll *v = g_sys.new_arr(bytes >> 32 ? 0xffffffffu : (uint32_t)bytes);   /* (mul; seto: −1 on overflow) 0x4f5c68 */
        o->vols = v;
        memset(v, 0, (o->nvol - 1) * 44u);
        o->coll.next = o->vols;
        for (uint32_t i = 0; i < o->nvol - 2; i++) o->vols[i].next = &o->vols[i + 1];
        const ranim_pt *pt = o->ctx[0]->pts;
        for (gcoll *c = &o->coll; c; c = c->next, pt++) {            /* (retail tests &coll for NULL first) */
            c->flags = o->coll.flags;
            c->mask = o->coll.mask;
            c->cyl = 0;
            c->r = pt->on;                                            /* the point's +0x20 */
        }
    }
    gxx_atk_spec s = { 2, 0, 0.5f, 0, 0 };                            /* .rdata 0x52c64c */
    for (uint32_t i = 0; i < 5; i++) {
        s.one = (int32_t)i;
        s.quiet = 0;
        s.nvol = i == 0 ? 2 : 8;                                      /* (retail: 1, then 2 for 0, else (i ≥ 1) 8) */
        void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);          /* 0x403680 (retail's catch, 0x403a60, cannot run) */
        gxx *x = slot ? xx_new(slot) : 0;
        o->spots[i] = x;
        xx_attack_setup(x, &s);                                       /* (retail: no NULL test — a full pool crashes) */
        memcpy((uint8_t *)o->spots[i] + 0xd4, &o->stats, 0x34);
        o->spots[i]->atk_add = 1.0f;
        if (i >= 1) o->spots[i]->def = 999.0f;                        /* .rdata 0x52fbec */
    }
    o->fx_bits = 0;
    o->left = 1;
    o->tile = 119;
    o->from_x = xf32((long double)boss3_tile_x(119) + 1.5);          /* qword 0x52fde8 */
    o->from_z = 17.25f;                                               /* .rdata 0x5322a8 */
    o->slammed = 0;
    o->die_t = 0;
    o->anim_on = 1;
    IDirect3DTexture9 *tex = rc_tex_load("data\\image\\spheremap_udo.dds", 23, 1, 2, NULL, 1);   /* .rdata 0x532288 */
    o->tex[10] = tex;
    *g_bs3.env_tex = tex;
    if (g_bs3_calls.target(&o->mirror, 512, 512, 16.0f, 16.0f, 0x1.47ae14p-7f, 128.0f) >= 0)   /* .rdata 0x52ce58, 0x52fe50,
                                                                                             * 0x52da70 */
        *g_bs3.mirror_tex = (uint32_t)(uintptr_t)o->mirror.tex;
    for (uint32_t j = 0; j < 7; j++) fx_preload(g_bs3.sounds[j]);
}

/* FUN_00476700 (SEH: the members' unwinding): GoBase class 4, id (++0x5a1270 & 0xFFFFFF) | 0x04000000; GoBoss3's vtable; the
 * controller (+0x170: 0x4e8ae0); the mirror's texture and surfaces (+0x3F0..+0x3FC) 0; then +0x160..+0x3AF zeroed (the
 * controller included) */
bs3_boss *boss3_new(void *o)
{
    uint8_t *b = o;
    const uint32_t id = ++*g_bs3.seq;
    gobase_init(o, 4, (id & 0xffffffu) | 0x4000000u);
    ((gobj *)o)->vt = g_bs3.vt;
    anim_ctl_new((struct ranim_ctl *)(void *)(b + 0x170));
    memset(b + 0x3f0, 0, 16);
    memset(b + 0x160, 0, 0x250);
    return o;
}

/* FUN_004756f0 (SEH): GoBoss3's vtable; its models dropped (0x4dc450(ctx, 1)); the volumes freed (delete[]); each spot let go
 * (its hold − 1, dead, not live); the 11 textures dropped (list 0); the sphere map back to its default (0x5780fc → 0x5e2788);
 * the mirror released twice (0x4b9cc0: the call and the member's destructor); the controller's destructor (0x4e85a0);
 * GoBase's vtable */
void boss3_dtor(bs3_boss *o)
{
    ((gobj *)o)->vt = g_bs3.vt;
    if (o->ctx[0]) g_bs3_calls.release(o->ctx[0], 1);                          /* REVIEW: rc_release (gcache.c) has a retail gate of
                                                                       * its own (model_free): direct as the loaders are */
    if (o->ctx[1]) g_bs3_calls.release(o->ctx[1], 1);
    if (o->vols) {
        g_sys.delete_arr(o->vols);                                    /* 0x4f5e66 */
        o->vols = 0;
    }
    for (int i = 0; i < 5; i++) {
        gobj *x = (gobj *)(void *)o->spots[i];
        if (!x) continue;
        x->hold--;
        x->state |= 2;
        x->flags &= ~0x80u;
    }
    for (int i = 0; i < 11; i++)
        if (o->tex[i]) g_bs3_calls.release(o->tex[i], 0);
    *g_bs3.env_tex = *g_bs3.env_def;
    g_bs3_calls.mirror_free(&o->mirror);
    g_bs3_calls.mirror_free2(&o->mirror);
    g_bs3_calls.ctl_free(&o->ctl);
    ((gobj *)o)->vt = g_fxnew.vt_base;                                /* .rdata 0x52f810 */
}

/* FUN_00476690: the destructor 0x4756f0; flags bit 0: freed to its pool (0x559dc8, the free 0x4758b0) */
gobj *boss3_delete(gobj *o, int32_t flags)
{
    boss3_dtor((bs3_boss *)(void *)o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_BOSS3], o);
    return o;
}

/* FUN_00495a50: a script command for it — its queue at +0x23C (0x48d520(d, n, the boss)) */
void boss3_cmd(bs3_boss *o, const int32_t *d, uint32_t n)
{
    g_bs3_calls.queue(&o->scripted, d, n, o);
}
