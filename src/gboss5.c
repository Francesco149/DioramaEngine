/* gboss5.c — GoBoss5 (Lanaluna). See gboss5.h. x87: each retail `fstp dword` forced (xf32); values kept on the x87 stack
 * long double; sums not reassociated (operands of one + or × may swap: exact either way); every compare as retail orders it,
 * its NaN case noted where it decides (`fcom a; fnstsw; test ah, 41h; jne` = enter only when a > b; `test ah, 5; jp` = enter
 * only when a < b; `test ah, 44h; jnp` = skip only when equal; `test ah, 41h; jp` = enter when a ≤ b); __ftol2_sse is
 * crt_ftol; the qword constants are hex doubles (their .rdata VA beside), dword ones floats. The inlined generator draws are
 * random_u15 (the top bits: `shr 11 … shr 17` then `>> 17`) or random_u32 (the whole tempered word), in retail's order. The
 * zero retail keeps on the x87 stack through the update / the AI (`fldz` once, `fst` into each field) is a plain 0. The /GS
 * cookie checks are not ported. Hybrid 2026-11-29: leg-12a = pure (the fight: set-up → kill → delete). */
#include "gboss5.h"
#include <math.h>
#include <string.h>
#include <d3dx9math.h>
#include "crandom.h"
#include "crt.h"
#include "gactmove.h"
#include "gai.h"
#include "gactnew.h"
#include "gboss1.h"
#include "gboss2.h"
#include "gcache.h"
#include "gcast.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "genemy_d.h"
#include "gmath.h"
#include "gmodel.h"
#include "gobj.h"
#include "gres.h"
#include "gscr_act.h"
#include "gscr_actor.h"
#include "gscr_scene.h"
#include "gscr_xx.h"
#include "gshadow.h"
#include "gsound.h"
#include "gupdate.h"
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
static inline float ctx_f(const rmesh_ctx *c, uint32_t off) { float v; memcpy(&v, (const uint8_t *)c + off, 4); return v; }
static inline uint32_t fbits(float f) { uint32_t b; memcpy(&b, &f, 4); return b; }
#define F32(p, off) (*(float *)(void *)((uint8_t *)(p) + (off)))
#define U8(p, off) (*(uint8_t *)((uint8_t *)(p) + (off)))

#define PI_D 0x1.921fb6p+1                /* qword 0x5311f8: (double)(float)π */
#define PI2_D 0x1.921fb6p+0               /* qword 0x52c0a8: (double)(float)(π / 2) */
#define C004 0x1.47ae14p-5                /* qword 0x532688: (double)0.04f */
#define C001 0x1.47ae14p-7                /* qword 0x531588: (double)0.01f */
#define C02 0x1.99999ap-3                 /* qword 0x52feb8: (double)0.2f */
#define C04 0x1.99999ap-2                 /* qword 0x52fee0: (double)0.4f */
#define C05 0x1.99999ap-5                 /* qword 0x52fea0: (double)0.05f */
#define C002 0x1.47ae14p-6                /* qword 0x52ff80: (double)0.02f */

static uint8_t s_paused, s_whole, s_follow, s_shell_on;
static struct gplayer *s_players[3];
static int32_t s_ta_run, s_boss_on, s_done, s_shake_n, s_load_code, s_globs;
static float s_shake[3], s_carry[2], s_light[4];
static uint32_t s_seq, s_mirror_tex;
static const float s_up[3] = { 0.0f, 1.0f, 0.0f };                    /* .data 0x569a88 */
RETAIL_STATIC(0x567fd0, const uint8_t, s_head_acts, [13]) = { 1, 0, 1, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0 };   /* .data 0x567fd0 */
RETAIL_STATIC(0x532610, const uint16_t, s_sounds, [9]) = { 150, 151, 155, 156, 152, 149, 153, 101, 154 };
static const char *const s_models[2] = { "data\\enemy\\boss5\\boss5.ymo", "data\\enemy\\boss5\\boss5_l.ymo" };   /* .rdata
                                                                       * 0x532644 0x532660 */
RETAIL_STATIC(0x532570, const float, s_spot_k, [9][4]) = { { 0.5f, 0.75f, 0.0f, 0.0f }, { 0.5f, 0.75f, 0.0f, 0.0f }, { 0.5f, 0.75f, 0.0f, 0.0f },
                                      { 0.5f, 0.75f, 0.0f, 0.0f }, { 0.5f, 0.75f, 0.0f, 0.0f }, { 0.5f, 0.75f, 0.0f, 0.0f },
                                      { 0.5f, 0.75f, 0.0f, 0.0f }, { 0.5f, 0.75f, 0.0f, 0.0f }, { 0.5f, 0.75f, 0.0f, 0.0f } };
RETAIL_STATIC(0x5326a8, const int32_t, s_item_kinds, [25]) = { 125, 126, 127, 128, 129, 50, 51, 52, 53, 54, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
                                          13, 14 };
static const char *const s_fade_nodes[2] = { "f_0012", "f_0022" };   /* .rdata 0x531808 0x5327cc */
RETAIL_STATIC(0x5327c0, const float, s_shell_hp0, [3]) = { 13.0f, 19.0f, 25.0f };
RETAIL_STATIC(0x5327dc, const uint8_t, s_croak_acts, [13]) = { 1, 0, 1, 2, 1, 1, 1, 2, 2, 0, 0, 0, 0 };
RETAIL_STATIC(0x5327f8, const int8_t, s_vol_of, [67]) = { 0, 1, 3, 4, 59, 60, 61, 68, 69, 70, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20,
                                     21, 22, 24, 25, 26, 27, 28, 30, 31, 32, 33, 36, 37, 38, 39, 40, 41, 43, 44, 45, 35, 46, 47,
                                     49, 50, 51, 52, 53, 55, 56, 57, 58, 72, 73, 74, 75, 76, 63, 64, 65, 66, 67 };
static const int8_t s_spot_ord[9] = { 0, 1, 2, 3, 4, 5, 6, 7, 8 };
RETAIL_STATIC(0x532848, const int8_t, s_spot_vol, [9]) = { 2, 9, 23, 29, 42, 34, 54, 71, 62 };
static const char *const s_head_nodes[2] = { "f_0022", "f_0023" };   /* .rdata 0x5327cc 0x5327d4 */
static void draw_cb(drawrec *r, uint32_t arg) { boss5_draw(r, (bs5_boss *)(uintptr_t)arg); }
bs5_refs g_bs5 = { &s_paused, &s_whole, &s_follow, s_players, 0, &s_ta_run, &s_boss_on, &s_done, s_shake, &s_shake_n,
                 &s_shell_on, s_carry, s_light, &s_seq, &s_globs, &s_mirror_tex, &s_load_code, s_up, s_head_acts,
                 0, s_sounds, s_models, &s_spot_k[0][0], s_item_kinds, s_fade_nodes, s_shell_hp0, s_croak_acts, s_vol_of,
                 s_spot_ord, s_spot_vol, s_head_nodes, draw_cb };

static void queue_c(wg_bqueue *q, const int32_t *d, uint32_t n, gobj *boss) { boss_script_cmd(q, d, n, boss); }
bs5_calls g_bs5_calls = { xx_blood, boss5_shell_burst, boss5_shell_burst, fx_spawn, { xx_blood, xx_blood }, fx_spawn, fx_spawn, actor_init, enemy_stats, anim_ctl_init,
                          mirror_target, mirror_target, rc_release, mirror_release, mirror_release, anim_ctl_reset,
                          anim_ctl_reset, queue_c };

static const float s_zero3[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537390 */
static const float s_ones3[3] = { 1.0f, 1.0f, 1.0f };   /* .rdata 0x537380 */

static struct gplayer *player(void) { return g_bs5.players[0]; }
static float dt(void) { return g_pacer_cfg->step; }    /* 0x56a030 */
static pstats *xstats(gxx *x) { return (pstats *)(void *)((uint8_t *)x + 0xd4); }   /* a GoXx's stats */
static rnode *node(rmesh_ctx *c, const char *name) { return (rnode *)model_node(c, name); }   /* 0x4e67d0 (no NULL test) */
static gakind *kind_rec(int32_t k) { return (gakind *)(void *)(*g_gobj.actor_kinds + ((uint32_t)k << 7)); }   /* 0x578bf0 */
/* a volume by a table's byte: 0 the first (+0xA0), k vols[k − 1] */
static const gcoll *vol(const bs5_boss *o, int8_t b) { return b ? &o->vols[b - 1] : &o->coll; }
/* a GoXx (pool 16, 0x260: 0x403680 + 0x4a12e0; retail's catch, 0x403a60, cannot run) */
static gxx *xx_make(void)
{
    void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    return slot ? xx_new(slot) : 0;
}
/* the motion k (blended unless the last one ended: snapshots of both models first) */
static void set_motion(bs5_boss *o, int32_t k)
{
    if (o->ctl.flags & 1) {
        anim_set(&o->ctl, k, 0, 0, (uint32_t)-1);
    } else {
        anim_snap_blend(o->ctx[0]);
        anim_snap_blend(o->ctx[1]);
        anim_set(&o->ctl, o->act, 1, 0, (uint32_t)-1);
    }
}
static uint32_t new_atk_id(void) { return (++*g_bs5.seq & 0xffffffu) | 0x6000000u; }

/* FUN_0047d920: fld the float, fsin */
long double boss5_fsin(float x) { return x87_fsin(x); }
/* FUN_0047d930: fld the float, fcos */
long double boss5_fcos(float x) { return x87_fcos(x); }

/* FUN_0047d960: the shell's burst — effect 40 (no stats; scale 1) attached to the frame (2), sound 154 */
void boss5_shell_burst(const void *parent)
{
    void *fx = g_bs5_calls.fx_shell(40, s_zero3, s_zero3, s_ones3, 0, 1, NULL, 0.0f, 1.0f, -1, 0, -1);
    if (fx) fx_attach(fx, parent, s_zero3, s_zero3, s_ones3, 2);
    gs_play(154, 0x400);
}

/* FUN_004a2460: GoXx sub 27 (0x5b9014 counts them) — the glob at (x, y, z) (its last point too), the velocity (fcos (0x4a12d0)
 * × speed, vy, fsin × speed), the stats by kind 11 (0x446af0), effect 71 (its stats, k 1) attached to its frame (2): none —
 * it dies (+0x11 bit 1, +0xA0 bit 7 off) */
uint8_t boss5_glob(gxx *x, const float *rec)
{
    x->sub = 27;
    (*g_bs5.globs)++;
    memcpy(x->pos, rec, 12);
    memcpy(x->u.glob.prev, x->pos, 12);
    x->vel[0] = xf32(x87_fcos(rec[3]) * rec[4]);
    x->vel[2] = xf32(x87_fsin(rec[3]) * rec[4]);
    x->vel[1] = rec[5];
    stats_by_kind(11, xstats(x));
    void *fx = g_bs5_calls.fx_glob(71, s_zero3, s_zero3, s_ones3, 0, 1, xstats(x), 0.0f, 1.0f, 0, 1, -1);
    x->u.glob.fx = fx;
    if (fx) return fx_attach(fx, (uint8_t *)x + 0x20, s_zero3, s_zero3, s_ones3, 2);
    x->state |= 2;
    x->flags &= ~0x80u;
    return 0;
}

/* FUN_0047efa0: the attack — 1 the leap unless 0..99 < 50 (Easy) / 60: 7 the slam; three in a row of either: the other */
void boss5_pick(bs5_boss *o)
{
    const int32_t r = (int32_t)random_u15() % 100;
    const int32_t lim = g_ps->difficulty <= 0 ? 50 : 60;             /* 0x579c2c */
    o->phase = r >= lim ? 1 : 7;
    if (o->phase == 7) {
        o->run[1]++;
        o->run[0] = 0;
        if (o->run[1] > 2) {
            o->run[1] = 0;
            o->phase = 1;
        }
    } else {
        o->run[0]++;
        o->run[1] = 0;
        if (o->run[0] > 2) {
            o->run[0] = 0;
            o->phase = 7;
        }
    }
}

/* FUN_0047e960 (SEH, /GS; an `_alloca_probe_16` of 100 bytes): from the mouth (vols[4]), facing −yaw − π/2 (qword 0x52c0a8);
 * a draw (discarded). On Hard or under half HP: actors — a kind other than the last (0..99: < 35 kind 36, 3 / 5 of them; < 70
 * kind 26, 1 / 3; else kind 71, 4 / 7 — the more with item 1 held, 0x579acc), none while more than 2n + 1 of the kind live;
 * each (0x43ec30, the pool's 0x980, 0x449c80, 0x449d20) placed 0.75 about the mouth (0x449bb0) at y + 0, the enemy stats (kind
 * − 14, level 0), the wander box ±3, the AI cleared, airborne, +0x92A 1, facing the mouth's way ± 0.25, speed 0.25, the
 * velocity (fcos / fsin × 0.25, −0.05), motion 3 (0x403b10), the tint (0x42e810, −1); a full pool: the end. Then always 10
 * drops (sub 1, 0x4a8250): the 25 kinds of .rdata 0x5326a8 shuffled (25 swaps of [w % 25] with [0]: retail's second index
 * (w % 25) >> 16 is 0), each its texture (0x578134: image slot 53 + kind), mode 0x14641, white, slot −1, delay 0, 1, …, 0.25 about the mouth, the
 * angle ± 0.25, speed 0.08..0.24, vy 0.04..0.09, spin 0.45, size 1, life 240 / 255 (blood ≥ 2) + a bit; a full pool: the
 * end */
void boss5_summons(bs5_boss *o)
{
    const float *at = o->vols[4].at;                                  /* (+0x2C0) + 0xB0 + 0xC */
    const float yaw = xf32(-(long double)o->yaw - PI2_D);
    (void)random_f();
    if (g_ps->difficulty == 2 || (long double)o->stats.max_hp > (long double)o->stats.hp + o->stats.hp) {   /* fcompp 41h;
                                                                       * jne (NaN: the drops) */
        int32_t pick;
        do {
            const int32_t r = (int32_t)random_u15() % 100;
            pick = r < 35 ? 0 : (r >= 70) + 1;
        } while (o->last == pick);
        o->last = pick;
        const int32_t held = g_ps->count[1] != 0;                     /* 0x579acc */
        int32_t kind, n;
        if (pick == 0) {
            kind = 36;
            n = 2 * held + 3;
        } else if (pick == 1) {
            kind = 26;
            n = 2 * held + 1;
        } else {
            kind = 71;
            n = held ? 7 : 4;
        }
        if ((int32_t)kind_rec(kind)->live > 2 * n + 1) n = 0;
        for (int32_t i = 0; i < n; i++) {
            const gakind *k = kind_rec(kind);
            const int32_t state = k->state, aso = k->aso;
            const int32_t id = actor_id(kind);
            void *slot = pool_alloc(&g_gobj.pool[GP_ACTOR], 0x980);
            gplayer *a = slot ? actor_new(slot) : 0;
            if (!a) return;
            g_bs5_calls.sum_init(a, id, state, k->kind, aso, k->side);
            float p[3];
            rand_dir_xz(&p[0], &p[2], 0.75f);                         /* .rdata 0x52dd54 */
            p[0] = xf32((long double)at[0] + p[0]);
            p[1] = xf32((long double)at[1] + 0.0);                    /* qword 0x52d028 */
            p[2] = xf32((long double)at[2] + p[2]);
            actor_place(a, p, yaw);
            g_bs5_calls.sum_stats(a, (uint32_t)(k->kind - 14), 0);
            a->wander.box[2] = -3.0f;                                 /* .rdata 0x53129c */
            a->wander.box[0] = 3.0f;                                  /* 0x531298 */
            a->wander.box[5] = 3.0f;
            a->wander.stand = 0;
            a->wander.box[3] = -3.0f;
            a->ai.parent = 0;
            memset(&a->ai, 0, sizeof a->ai);
            a->ai.unk_79c = 1;
            a->ai.state = 0;
            a->on_ground = 0;
            U8(a, 0x92a) = 1;
            const float r = xf32((long double)random_f() * 0.5);      /* qword 0x52dab8 */
            const float d = xf32((long double)r - 0.25);              /* qword 0x52ec78 */
            const float h = xf32((long double)d + yaw);
            a->heading = h;
            a->yaw = h;
            a->speed = 0.25f;                                         /* .rdata 0x52d66c */
            a->vel[1] = -0x1.99999ap-5f;                              /* .rdata 0x52fbe8: −0.05 */
            a->vel[0] = xf32(boss5_fcos(yaw) * 0.25);                 /* qword 0x52ec78 */
            a->vel[2] = xf32(boss5_fsin(yaw) * 0.25);
            a->move_x = a->vel[0];
            a->vy = a->vel[1];
            a->move_z = a->vel[2];
            chan_motion(&a->spr, 3, 0);
            stats_tint(&a->stats, -1);
        }
    }
    gxx_item_spec s;
    memset(&s, 0, sizeof s);
    s.spin = 0x1.ccccccp-2f;                                          /* .rdata 0x52c0bc: 0.45 */
    s.size = 1.0f;
    s.mode = 0x14641u;
    s.color = 0xffffffffu;
    s.bits = 0;
    s.drop_arg = 0;
    s.slot = -1;
    const float life = *g_gxxnew.blood >= 2 ? 255.0f : 240.0f;       /* 0x5676b3; .rdata 0x531168 / 0x52da90 */
    int32_t kinds[25];
    uint32_t idx = 0;
    for (uint32_t m = 0; m < 10; m++) {
        gxx *x = xx_make();
        if (!x) return;
        if (idx == 0) {
            memcpy(kinds, g_bs5.item_kinds, sizeof kinds);
            for (int k = 0; k < 25; k++) {
                const uint32_t w = random_u32();
                const uint32_t i = w % 25u;
                const uint32_t j = (i >> 16) % 25u;                   /* (retail's: always 0) */
                const int32_t v = kinds[i];
                kinds[i] = kinds[j];
                kinds[j] = v;
            }
        }
        const int32_t kind = kinds[idx++];
        s.tex = g_imgtex[53 + kind];                                  /* .data 0x578134 [kind]: image slot 53 + kind */
        s.id = (uint32_t)kind;
        s.kind = 0;
        const int32_t bit = (int32_t)((random_u32() >> 1) & 1u);
        s.end = xf32((long double)bit + life);
        rand_dir_xz(&s.pos[0], &s.pos[2], 0.25f);                     /* .rdata 0x52d66c */
        s.pos[1] = 0.0f;
        s.pos[0] = xf32((long double)s.pos[0] + at[0]);
        s.pos[1] = xf32((long double)at[1] + 0.0);
        s.pos[2] = xf32((long double)at[2] + s.pos[2]);
        const float a0 = xf32((long double)random_f() * 0.5);
        const float a1 = xf32((long double)a0 - 0.25);
        s.angle = xf32((long double)a1 + yaw);
        const float s0 = xf32((long double)random_f() * 0x1.47ae14p-3);   /* qword 0x5326a0: (double)0.16f */
        s.speed = xf32((long double)s0 + 0x1.47ae14p-4);              /* qword 0x532698: (double)0.08f */
        const float v0 = xf32((long double)random_f() * 0x1.99999cp-5);   /* qword 0x532690: (double)0.050000004f */
        s.vy = xf32((long double)v0 + C004);
        xx_item_setup(x, &s);
        s.delay++;
        if (idx >= 25) idx = 0;
    }
}

/* ---- the AI ---- */

/* the walk's velocity toward / away along (dx, dz) at k / |d| (inv_sqrt), r 1 */
static void walk_vel(bs5_boss *o, float d2, long double k, float dx, float dz)
{
    const float v = xf32((long double)inv_sqrt(d2) * k);
    o->queue.vel[0] = xf32((long double)v * dx);
    o->queue.vel[2] = xf32((long double)v * dz);
    o->queue.r = 1.0f;
}

/* the spots' attack off while airborne (STR, atk_add 0, +0x138 1) */
static void spots_harmless(bs5_boss *o)
{
    for (int k = 0; k < 9; k++) {
        gxx *x = o->spots[k];
        xstats(x)->str = 0.0f;
        x->atk_add = 0.0f;
        F32(x, 0x138) = 1.0f;
    }
}

/* the leap (phase 2): every 30th call a pad cue (0 / 2 by a draw's parity); at its start the tumble's frame (yaw), a new
 * attack id, r 0, no landings, motion 10 (and the frame again), to.y 100. To the deck (jump 0): z under −35.85 (.rdata
 * 0x532768): up — vz 0.2, the fall's speed 0.2, y + 0.2 (qword 0x52feb8), sound 156; else back (vz −0.2, its tumble's rate
 * −0.2; r 0: r 0.1 and sound 156). Rising (1): past z −26.85 (qword 0x532760) — phase 3 at z −26.85 (the spots' attack
 * back), else on at vz 0.2. Bouncing (−1): off the hold's walls (z −38 / −25.425, x 37.975 / 20.525: the speed turned
 * back), inside them a ray 2.5 ahead flat at the meshes ("kagoatari" masked off: 0x437aa0) — a wall faced (n·v < 0): v
 * reflected (− 2 (n·v) n), vy 0, r 0; r 0 (landed): r 0.5, sound 156, the next hop — the first along the facing, the later
 * ones turned 7° (.rdata 0x532738) from their heading toward the player (0x4e5c00), the tumble's rates their mean with the
 * new speed, the fall's speed 0.2, y + 0.2; 600 sub-steps: phase 3. Returns whether t is still to count */
static int leap(bs5_boss *o)
{
    if (o->cue_t % 30u == 0) pad_cue(((int32_t)random_u15() % 2) ? 0 : 2);
    o->cue_t++;
    if (o->t == 0) {
        D3DXMatrixRotationY((D3DXMATRIX *)&o->spin, ang_norm(o->yaw));
        o->atk_id = new_atk_id();
        o->queue.r = 0.0f;
        o->hops = 0;
        if (o->act != 10) {
            o->act = 10;
            anim_set(&o->ctl, 10, 0, 0, (uint32_t)-1);
            D3DXMatrixRotationY((D3DXMATRIX *)&o->spin, ang_norm(o->yaw));
        }
        o->queue.to[1] = 100.0f;                                      /* .rdata 0x52f934 */
    }
    if (o->jump != -1) {
        spots_harmless(o);
        if (o->jump == 0) {
            if (-0x1.1eccccp+5f > o->pos[2]) {                        /* fcomp 41h; jne (NaN: back) */
                o->queue.vel[2] = 0x1.99999ap-3f;                     /* .rdata 0x531350 */
                o->jump = 1;
                gs_play(156, 0x400);
                o->vy = 0x1.99999ap-3f;
                o->t++;
                o->pos[1] = xf32((long double)o->pos[1] + C02);
                return 0;
            }
            if (0.0f == o->queue.r) {                                 /* fcom 44h; jp (NaN: not) */
                o->queue.r = 0x1.99999ap-4f;                          /* .rdata 0x530fa0 */
                gs_play(156, 0x400);
            }
            o->t++;
            o->queue.vel[0] = 0.0f;
            o->queue.vel[2] = -0x1.99999ap-3f;                        /* .rdata 0x530fb8 */
            o->spin_v[1] = -0x1.99999ap-3f;
            o->spin_v[0] = 0.0f;
            return 0;
        }
        if ((long double)o->pos[2] > -0x1.ad999ap+4) {               /* qword 0x532760; fcomp 41h; jne (NaN: rises) */
            o->phase = 3;
            o->pos[2] = -0x1.ad999ap+4f;                              /* .rdata 0x53275c */
            o->t = -1;
            o->jump = -1;
            o->queue.vel[0] = 0.0f;
            o->queue.vel[2] = 0.0f;
            o->queue.r = 0.0f;
            for (int k = 0; k < 9; k++) {
                gxx *x = o->spots[k];
                xstats(x)->str = o->stats.str;
                x->atk_add = o->atk_add;
                F32(x, 0x138) = o->f_138;
            }
            o->t++;
            return 0;
        }
        o->t++;
        o->queue.vel[0] = 0.0f;
        o->queue.vel[2] = 0x1.99999ap-3f;
        return 0;
    }
    float *v = o->queue.vel;
    if (-38.0f > o->pos[2]) {                                         /* .rdata 0x532758 */
        if (0.0f > v[2]) v[2] = xf32((long double)v[2] * -1.0);       /* qword 0x52ff68 */
        o->queue.r = 0.0f;
    } else if ((long double)o->pos[2] > -0x1.96ccccp+4) {             /* qword 0x532750: −25.425 */
        if (0.0f < v[2]) v[2] = xf32((long double)v[2] * -1.0);
        o->queue.r = 0.0f;
    } else if (0x1.2fccccp+5f < o->pos[0]) {                          /* .rdata 0x53274c: 37.975 */
        if (0.0f < v[0]) v[0] = xf32((long double)v[0] * -1.0);
        o->queue.r = 0.0f;
    } else if (0x1.486666p+4f > o->pos[0]) {                          /* .rdata 0x532748: 20.525 */
        if (0.0f > v[0]) v[0] = xf32((long double)v[0] * -1.0);
        o->queue.r = 0.0f;
    } else {
        float d[3] = { v[0], v[1], v[2] };
        (void)vec3_normalize(d, d);
        d[0] = xf32((long double)d[0] * 2.5);                         /* qword 0x530cb0 */
        d[2] = xf32(2.5L * d[2]);
        d[1] = 0.0f;
        gray ray;
        ray_init(&ray, o->pos, d);
        gxx_mesh *m = mesh_find("kagoatari");                         /* .rdata 0x53273c */
        uint8_t keep = 0;
        if (m) {
            keep = m->collides;
            m->collides = 0;
        }
        const uint8_t hit = ray_cast_a(&ray);
        if (m) m->collides = keep;
        if (hit && ray.rec) {
            const float *n = ray.n;
            const float dot = xf32(((long double)v[1] * n[1] + (long double)n[0] * v[0]) + (long double)v[2] * n[2]);
            if (dot < 0.0f) {                                         /* fcom 0: test 5; jp */
                const float k = xf32((long double)dot * -2.0);        /* qword 0x531488 */
                const float a = xf32((long double)n[0] * k);
                const float b = xf32((long double)n[1] * k);
                const float c = xf32((long double)n[2] * k);
                v[0] = xf32((long double)v[0] + a);
                v[1] = xf32((long double)v[1] + b);
                v[2] = xf32((long double)v[2] + c);
                v[1] = 0.0f;
                o->queue.r = 0.0f;
            }
        }
    }
    if (0.0f == o->queue.r) {                                         /* fcom 44h; jp (NaN: no) */
        o->queue.r = 0.5f;                                            /* .rdata 0x52c64c */
        gs_play(156, 0x400);
        if (o->hops == 0) {
            const float a = xf32(-(long double)o->yaw - PI2_D);
            v[0] = xf32(boss5_fcos(a) * C02);
            v[2] = xf32(boss5_fsin(a) * C02);
            o->spin_v[0] = v[0];
            o->spin_v[1] = v[2];
        } else {
            const float ovz = v[2], ovx = v[0];
            const float dz = xf32((long double)player()->pos[2] - o->pos[2]);
            const float dx = xf32((long double)player()->pos[0] - o->pos[0]);
            const float to = xf32(crt_atan2(dz, dx));                 /* _CIatan2 0x4fb33a (st1 dz, st0 dx) */
            const float from = xf32(crt_atan2(ovz, ovx));
            const float h = ang_turn(0x1.f46bbap-4f, from, to);       /* .rdata 0x532738 */
            v[0] = xf32(boss5_fcos(h) * C02);
            const float vz = xf32(boss5_fsin(h) * C02);
            v[2] = vz;
            o->spin_v[0] = xf32(((long double)o->spin_v[0] + v[0]) * 0.5);   /* qword 0x52dab8 */
            o->spin_v[1] = xf32(((long double)vz + o->spin_v[1]) * 0.5);
            o->vy = 0x1.99999ap-3f;                                   /* .rdata 0x531350 */
            o->pos[1] = xf32(C02 + (long double)o->pos[1]);
        }
        o->hops++;
    }
    if (o->t < 600) return 1;
    o->queue.r = 0.0f;
    o->t = -1;
    o->t++;
    v[0] = 0.0f;
    v[2] = 0.0f;
    o->phase = 3;
    v[1] = 0.0f;
    return 0;
}

/* the spit (phases 4 / 5): at its start a new attack id, motion 2 / 7; at 59 pad cue 1 and sound 150; at 69 effect 70 at
 * f_0032 and, on Normal and up, 5 / 7 (Hard) globs from f_0031 (y + 0.5): speed 0.04..0.25 (.rdata 0x5313b0 / 0x52d66c),
 * the first three ± 2π/3 about the facing (.rdata 0x5327a4 / 0x5327a8), the rest toward the boss; a full pool stops them.
 * The motion's end: phase 6 after the second spit (motion 7), else 0 */
static int spit(bs5_boss *o)
{
    if (o->t == 0) {
        o->atk_id = new_atk_id();
        o->act = o->phase != 5 ? 2 : 7;
        set_motion(o, o->act);
    }
    if (o->t == 59) {
        pad_cue(1);
        gs_play(150, 0x400);
    }
    if (o->t == 69) {
        rnode *n = node(o->ctx[0], "f_0032");                         /* .rdata 0x5327b4 */
        g_bs5_calls.fx_spit(70, &n->world._41, s_zero3, s_ones3, 0, 1, &o->stats, 0.0f, 1.0f, 0, 0, -1);
        if (g_ps->difficulty > 0) {
            rnode *m = node(o->ctx[0], "f_0031");                     /* .rdata 0x5327ac */
            const int32_t cnt = 2 * (g_ps->difficulty > 1) + 5;
            for (int32_t i = 0; i < cnt; i++) {
                gxx *x = xx_make();
                if (!x) break;
                float rec[6] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
                rec[4] = random_range(0x1.47ae14p-5f, 0.25f);
                rec[0] = m->world._41;
                rec[1] = xf32((long double)m->world._42 + 0.5);       /* qword 0x52dab8 */
                rec[2] = m->world._43;
                if (i < 3) {
                    rec[3] = xf32((long double)random_range(-0x1.0c1524p+1f, 0x1.0c1524p+1f) - ((long double)o->yaw + PI2_D));
                } else {
                    const float dz = xf32((long double)o->pos[2] - rec[2]);
                    const float dx = xf32((long double)o->pos[0] - rec[0]);
                    rec[3] = xf32(crt_atan2(dz, dx));
                }
                boss5_glob(x, rec);
            }
        }
    }
    if (!(o->ctl.flags & 1)) return 1;
    o->t = -1;
    o->t++;
    o->phase = o->act != 7 ? 0 : 6;
    return 0;
}

/* the walk (phases 6 / 8: 8 a random point x 23..35, z −27..−35 (.rdata 0x5327a0 0x52ff88, 0x532798 0x53279c) drawn at its
 * start): motion 4 (blended unless the last one ended, motion 7 too; then set again unblended); each motion's end stops
 * it — after 6: the pick (swell 0.4 or more) or phase 0; after 4: 5; else by the outcome: 2 (facing) the pick or phase 5,
 * 3 (out of the box) phase 8, 1 (time) motion 6. The heading toward the point (atan2(−dz, dx) − π/2, rate 0.03: .rdata
 * 0x5314d4): within 3.5 (qword 0x532790: 12.25) arrived (outcome 1), else 0.08 (qword 0x532698) along; past 95: outcome 1.
 * Toward the player: beyond 9 (81) 0.06 (qword 0x5319f0) on, under 5 (qword 0x52dd18: 25) 0.06 back (qword 0x532788), else
 * still; past 135 outcome 1; facing within π/16 (qword 0x52c088) 2; out of x 23..35, z −35.5..−27.5 (.rdata 0x532778, qword
 * 0x532780) 3 */
static int walk(bs5_boss *o)
{
    if (o->phase == 8 && o->t == 0) {
        o->dest[0] = random_range(23.0f, 35.0f);
        o->dest[1] = random_range(-27.0f, -35.0f);
        o->sub = 0;
    }
    if (o->t == 0 && o->act != 4) {
        if (!(o->ctl.flags & 1) || o->act == 7) {
            o->act = 4;
            anim_snap_blend(o->ctx[0]);
            anim_snap_blend(o->ctx[1]);
            anim_set(&o->ctl, o->act, 1, 0, (uint32_t)-1);
        } else {
            o->act = 4;
            anim_set(&o->ctl, 4, 0, 0, (uint32_t)-1);
        }
        o->act = 4;
        anim_set(&o->ctl, 4, 0, 0, (uint32_t)-1);
        o->sub = 0;
    }
    if (o->ctl.flags & 1) {
        o->queue.vel[0] = 0.0f;
        o->queue.vel[2] = 0.0f;
        o->queue.r = 0.0f;
        if (o->act == 6) {
            if ((long double)o->swell_to >= C04) {                    /* fcomp; test 1; jne (NaN: phase 0) */
                boss5_pick(o);
                o->t = -1;
                o->t++;
                return 0;
            }
            o->t = -1;
            o->t++;
            o->phase = 0;
            return 0;
        }
        const int32_t s = o->sub;
        if (s != 0) {
            if (s == 2) {
                if ((long double)o->swell_to >= C04) boss5_pick(o);   /* (NaN: phase 5) */
                else o->phase = 5;
                o->t = -1;
                o->t++;
                return 0;
            }
            if (s == 3) {
                o->t = -1;
                o->t++;
                o->phase = 8;
                return 0;
            }
            o->act = 6;
        } else if (o->act == 4) {
            o->act = 5;
        }
        anim_set(&o->ctl, o->act, 0, 0, (uint32_t)-1);
    }
    if (o->phase == 8) {
        const float dx = xf32((long double)o->dest[0] - o->pos[0]);
        const float dz = xf32((long double)o->dest[1] - o->pos[2]);
        const float a = xf32(crt_atan2(-(long double)dz, dx));        /* _CIatan2 (st1 −dz, st0 dx) */
        o->queue.yaw = xf32((long double)a - PI2_D);
        o->queue.f_3c = 0x1.eb851ep-6f;                               /* .rdata 0x5314d4: 0.03 */
        const long double d2 = (long double)dz * dz + (long double)dx * dx;
        if (12.25L > d2) {                                            /* fcomp st(1) 41h; jne (NaN: on) */
            o->sub = 1;
            o->queue.vel[0] = 0.0f;
            o->queue.vel[2] = 0.0f;
            o->queue.r = 0.0f;
        } else {
            walk_vel(o, xf32(d2), 0x1.47ae14p-4, dx, dz);             /* qword 0x532698 */
        }
        if (o->t <= 95) return 1;
        o->t++;
        o->sub = 1;
        return 0;
    }
    const float dx = xf32((long double)player()->pos[0] - o->pos[0]);
    const float dz = xf32((long double)player()->pos[2] - o->pos[2]);
    const float a = xf32(crt_atan2(-(long double)dz, dx));
    o->queue.yaw = xf32((long double)a - PI2_D);
    o->queue.f_3c = 0x1.eb851ep-6f;
    const float d2 = xf32((long double)dz * dz + (long double)dx * dx);
    if (d2 > 81.0f) {                                                 /* .rdata 0x52ff18; fcom 41h; jne */
        walk_vel(o, d2, 0x1.eb851ep-5, dx, dz);                       /* qword 0x5319f0 */
    } else if ((long double)d2 < 25.0L) {                             /* qword 0x52dd18; test 5; jp */
        walk_vel(o, d2, -0x1.eb851ep-5, dx, dz);                      /* qword 0x532788 */
    } else {
        o->queue.vel[0] = 0.0f;
        o->queue.vel[2] = 0.0f;
        o->queue.r = 0.0f;
    }
    if (o->t > 135) o->sub = 1;
    const float da = xf32(fabsl((long double)ang_delta(o->yaw, o->queue.yaw)));
    if ((long double)da < 0x1.921fb6p-3) o->sub = 2;                  /* qword 0x52c088; test 5; jp */
    if (!(23.0f > o->pos[0]) && !(35.0f < o->pos[0]) && !((long double)o->pos[2] > -27.5L) && !(-35.5f > o->pos[2]))
        return 1;                                                     /* (each: fcomp; NaN in) */
    o->t++;
    o->sub = 3;
    return 0;
}

/* the slam (phase 7): at its start a new attack id, motion 3 (then 1 at its end; 1's end: phase 0); sounds 151 at 35, 155 at
 * 180, after 180 swelling 0.0115 (qword 0x532730), after 364 deflating 0.05; from 389 to 433: sound 153 at 390, at 409 2
 * blood (3..3.5, r 3) and on Normal and up the summons (0x47e960), at 416 2 blood (3.5..4.5, r 5) at the mouth (vols[4]);
 * every even sub-step a glob from the mouth (± 2π/3 about the facing, 0.04..0.25) */
static int slam(bs5_boss *o)
{
    if (o->t == 0) {
        o->atk_id = new_atk_id();
        if (o->act == 3) return 1;
        o->act = 3;
        set_motion(o, 3);
        o->t++;
        return 0;
    }
    if (o->act == 3) {
        if (o->t == 35) gs_play(151, 0x400);
        if (o->t == 180) gs_play(155, 0x400);
        if (o->t > 180) {
            o->swell_to = xf32((long double)o->swell_to + 0x1.78d4fep-7);   /* qword 0x532730 */
            if (1.0f < o->swell_to) o->swell_to = 1.0f;               /* fcom 5; jp */
        }
    }
    if (o->ctl.flags & 1) {
        if (o->act == 3) {
            o->act = 1;
            anim_set(&o->ctl, 1, 0, 0, (uint32_t)-1);
        } else if (o->act == 1) {
            o->phase = 0;
            o->t = -1;
        }
    }
    const int32_t t = o->t;
    if (t > 364) {
        o->swell_to = xf32((long double)o->swell_to - C05);
        if (0.0f > o->swell_to) o->swell_to = 0.0f;                   /* fcom 41h; jne */
    }
    if (t < 389 || t >= 434) return 1;
    if (t == 390) gs_play(153, 0x400);
    const float *mouth = o->vols[4].at;
    if (o->t == 409) {
        g_bs5_calls.blood_slam[0](2, 0x8040ff00u, 2, 150, 3.0f, 3.5f, mouth, 3.0f, 0, 1);   /* .rdata 0x531298, 0x532728 */
        if (g_ps->difficulty > 0) boss5_summons(o);
    } else if (o->t == 416) {
        g_bs5_calls.blood_slam[1](2, 0x8040ff00u, 2, 150, 3.5f, 4.5f, mouth, 5.0f, 0, 1);   /* 0x532728, 0x53132c, 0x5312dc */
    }
    if (o->t & 1) return 1;
    gxx *x = xx_make();
    if (!x) return 1;
    float rec[6] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    rec[3] = xf32((long double)random_range(-0x1.0c1524p+1f, 0x1.0c1524p+1f) - ((long double)o->yaw + PI2_D));
    rec[4] = random_range(0x1.47ae14p-5f, 0.25f);
    memcpy(rec, o->vols[4].at, 12);
    boss5_glob(x, rec);
    o->t++;
    return 0;
}

/* the crouch and take-off (phase 1): motion 3 (sounds 151 at 55, 155 at 160, then swelling 0.0085: qword 0x532770), its end
 * motion 9, 9's end motion 10 — the tumble's frame (yaw), phase 2 */
static int crouch(bs5_boss *o)
{
    if (o->t == 0) {
        if (o->act == 3) return 1;
        o->act = 3;
        set_motion(o, 3);
        o->t++;
        return 0;
    }
    if (o->act == 3) {
        if (o->t == 55) gs_play(151, 0x400);
        if (o->t == 160) gs_play(155, 0x400);
        if (o->t > 160) {
            o->swell_to = xf32((long double)o->swell_to + 0x1.16872cp-7);
            if (1.0f < o->swell_to) o->swell_to = 1.0f;
        }
    }
    if (!(o->ctl.flags & 1)) return 1;
    if (o->act == 3) {
        o->cue_t = 0;
        o->act = 9;
        anim_set(&o->ctl, 9, 0, 0, (uint32_t)-1);
        o->t++;
        return 0;
    }
    if (o->act != 9) return 1;
    o->act = 10;
    anim_set(&o->ctl, 10, 0, 0, (uint32_t)-1);
    D3DXMatrixRotationY((D3DXMATRIX *)&o->spin, ang_norm(o->yaw));
    o->t = -1;
    o->t++;
    o->phase = 2;
    return 0;
}

/* the landing (phase 3): still, motion 11; sounds 152 at 125, 149 at 165; deflating 0.01; its end: phase 0 */
static int land(bs5_boss *o)
{
    if (o->t == 0) {
        o->queue.r = 0.0f;
        o->queue.vel[0] = 0.0f;
        o->queue.vel[2] = 0.0f;
        o->queue.vel[1] = 0.0f;
        if (o->act == 11) return 1;
        o->act = 11;
        anim_set(&o->ctl, 11, 0, 0, (uint32_t)-1);
        o->t++;
        return 0;
    }
    if (o->t == 125) gs_play(152, 0x400);
    if (o->t == 165) gs_play(149, 0x400);
    o->swell_to = xf32((long double)o->swell_to - C001);
    if (0.0f > o->swell_to) o->swell_to = 0.0f;
    if (!(o->ctl.flags & 1)) return 1;
    o->t = -1;
    o->t++;
    o->phase = 0;
    return 0;
}

/* dying (HP under 1 or NaN): the clock stopped, still, motion 12 (blended); at 50 calls the shake (0.25, 20) and pad cue 1;
 * the motion's end: 0x57a120 / 0x57a124 0, the player alive — beaten (0x579e9c) and the fight off; the shell fades; the
 * f_0012 / f_0022 nodes' extra rotations fade (0.05 × dt) */
static void dying(bs5_boss *o)
{
    *g_bs5.ta_run = 0;
    o->queue.vel[0] = 0.0f;
    o->queue.vel[2] = 0.0f;
    o->queue.r = 0.0f;
    if (o->act != 12) {
        o->act = 12;
        anim_set(&o->ctl, 12, 1, 0, (uint32_t)-1);
    }
    if (++o->die_t == 50) {
        g_bs5.shake_amp[0] = 0.25f;                                   /* .rdata 0x52d66c */
        *g_bs5.shake_n = 20;
        g_bs5.shake_amp[1] = 0.25f;
        g_bs5.shake_amp[2] = 0.0f;
        pad_cue(1);
    }
    if (o->ctl.flags & 1) {
        g_bs5.carry[0] = 0.0f;
        g_bs5.carry[1] = 0.0f;
        if (1.0f <= g_ps->stats.hp) {                                 /* 0x579a6c; fcomp 41h; jp */
            *g_bs5.done = 1;
            *g_bs5.boss_on = 0;
        }
    }
    if (o->shell_st == 1 || o->shell_st == 2) o->shell_st = 3;
    for (int k = 0; k < 2; k++) {
        for (int i = 0; i < 2; i++) {
            rnode *n = node(o->ctx[i], g_bs5.fade_nodes[k]);
            if (0.0f < n->rot_ex_w) {                                 /* fcom; test 5; jp */
                const float s = xf32((long double)dt() * C05);
                const float w = xf32((long double)n->rot_ex_w - s);
                n->rot_ex_w = w;
                if (w < 0.0f) n->rot_ex_w = 0.0f;
            }
        }
    }
}

/* FUN_0047f040 (SEH, /GS: the GoXx news): on a whole sub-step — alive (HP 1 or more): the fight on; the shell (none: after
 * 1140 calls it comes, its HP by difficulty, effect 40); phase 0: idle (motion 0 when another ended; blended unless it
 * ended) and at a motion's end the next (the swell under 0.4 (qword 0x52fee0; NaN too): 12 in 16 a turn (phase 4 within
 * 10° of the player: .rdata 0x5327bc, else 6), else the pick); then the phase. Dying: dying(). Then the HUD on an HP change.
 * Always: the player kept in x 18.525..39.725, z −39.863..−23.425 (.rdata 0x532718 0x532714 0x53270c 0x532710), its spawn
 * point with it */
void boss5_think(bs5_boss *o)
{
    if (!*g_bs5.whole) goto clamp;
    if (!(1.0f <= o->stats.hp)) {                                     /* fld1; fcomp: test 41h; jp (NaN: dying) */
        dying(o);
        goto hud;
    }
    *g_bs5.boss_on = 1;
    if (o->shell_st == 0 && ++o->shell_n > 1140) {
        o->shell_st = 1;
        o->shell_n = 0;
        o->shell_hp = g_bs5.shell_hp0[g_ps->difficulty];
        g_bs5_calls.shell_in(&o->xform);
    }
    if (o->phase == 0) {
        if (o->t == 0 && o->act != 0) {
            const int ended = o->ctl.flags & 1;
            o->act = 0;
            if (ended) {
                anim_set(&o->ctl, 0, 0, 0, (uint32_t)-1);
            } else {
                anim_snap_blend(o->ctx[0]);
                anim_snap_blend(o->ctx[1]);
                anim_set(&o->ctl, o->act, 1, 0, (uint32_t)-1);
            }
        }
        if (o->ctl.flags & 1) {
            o->t = 0;
            if ((long double)o->swell_to >= C04) {                    /* fcomp; test 1; jne (NaN: the turn) */
                boss5_pick(o);
            } else if ((random_u15() & 0xfu) < 12u) {
                const float dx = xf32((long double)player()->pos[0] - o->pos[0]);
                const float dz = xf32((long double)player()->pos[2] - o->pos[2]);
                const float a = xf32(crt_atan2(dz, dx));              /* _CIatan2 (st1 dz, st0 dx) */
                const float d = ang_delta(o->yaw, a);
                const float ad = xf32(fabsl((long double)d));
                o->phase = ad < 0x1.657184p-3f ? 4 : 6;               /* test 5; jp (NaN: 6) */
            }
        }
    }
    int inc = 1;
    switch (o->phase) {
    case 1: inc = crouch(o); break;
    case 2: inc = leap(o); break;
    case 3: inc = land(o); break;
    case 4: case 5: inc = spit(o); break;
    case 6: case 8: inc = walk(o); break;
    case 7: inc = slam(o); break;
    default: break;
    }
    if (inc) o->t++;
hud:
    if (o->hud_hp != o->stats.hp) {                                   /* fucompp 44h; jnp (NaN: differs) */
        o->hud_hp = o->stats.hp;
        hud_set(g_bs5.hud, o->hud_id, 6, o->stats.hp, o->stats.max_hp);
    }
clamp:;
    float *p = player()->pos;
    if (0x1.286666p+4f > p[0]) p[0] = 0x1.286666p+4f;                 /* fcom 41h; jne */
    else if (0x1.3dccccp+5f < p[0]) p[0] = 0x1.3dccccp+5f;            /* test 5; jp */
    if (-0x1.76ccccp+4f < p[2]) p[2] = -0x1.76ccccp+4f;               /* test 5; jp */
    if (-0x1.3ee76cp+5f > p[2]) p[2] = -0x1.3ee76cp+5f;               /* test 41h; jne */
    memcpy(player()->spawn, p, 12);
}

/* ---- the update ---- */

/* the whole sub-step's part (0x48126c .. 0x48170e): motions 1, 3, 9..11 (the crouches, the leap) don't swell; the volumes
 * onto ctx[0]'s points; the spots onto their volumes (pos, sphere, hit sphere), their damage dealt summed and cleared (NaN
 * taken; the last's volume the blood's point); each spot's further volumes in turn (.rdata 0x5327f8). Damage (sum above 0):
 * with HP 1 or more it comes off (under 1: 0), the swell + 0.005 (qword 0x531470) unless crouching, the flash 1.65 (.rdata
 * 0x530ff0), blood (1 at the volume, 2.5..3.5, r 3) at once or 1 in blood_n — then 6 sub-steps sure; the shell's HP less
 * sum / 4 + 1 (qwords 0x52ec78 0x52c080) while non-zero. The swell + 0.0005 (qword 0x5327f0) unscripted, kept at most 0.4
 * (.rdata 0x530f90; 1 crouching) */
static void update_whole(bs5_boss *o)
{
    const uint32_t a = (uint32_t)o->act;
    const int crouch = a == 1 || a == 3 || (a >= 9 && a <= 11);
    obj_dec_counts(o);
    anim_points(o->ctx[0]);
    const ranim_pt *pt = o->ctx[0]->pts;
    for (gcoll *c = &o->coll; c; c = c->next, pt++) memcpy(c->at, pt->pos, 12);   /* (retail tests &coll for NULL first) */
    float sum = 0.0f;
    float at[3] = { 0.0f, 0.0f, 0.0f };                               /* (retail's: unset until a spot dealt) */
    for (uint32_t k = 0; k < 9; k++) {
        const gcoll *s = vol(o, g_bs5.spot_vol[k]);
        gxx *x = o->spots[k];
        memcpy(x->pos, s->at, 12);
        memcpy(x->coll.at, s->at, 12);
        x->coll.r = s->r;
        memcpy(x->hit_at, s->at, 12);
        x->hit_r = s->r;
        if (!(0.0f == x->u.attack.dealt)) {                           /* fcom 44h; jnp */
            sum = xf32((long double)x->u.attack.dealt + sum);
            x->u.attack.dealt = 0.0f;
            memcpy(at, s->at, 12);
        }
    }
    uint32_t j = 0;
    for (uint32_t i = 0; i < 9; i++) {
        for (gcoll *c = o->spots[g_bs5.spot_ord[i]]->coll.next; c; c = c->next, j++) {
            const gcoll *s = vol(o, g_bs5.vol_of[j]);
            memcpy(c->at, s->at, 12);
            c->r = s->r;
        }
    }
    if (sum > 0.0f) {                                                 /* fcom st(1) (0): 41h; jne */
        if (1.0f <= o->stats.hp) {                                    /* fcom 41h; jp (NaN: no) */
            const float hp = xf32((long double)o->stats.hp - sum);
            o->stats.hp = hp;
            if (hp < 1.0f) o->stats.hp = 0.0f;                        /* fcompp 5; jp */
            if (!crouch) o->swell_to = xf32((long double)o->swell_to + 0x1.47ae14p-8);   /* qword 0x531470 */
            o->flash = 0x1.a66666p+0f;
            if (o->blood_n == 0 || (int32_t)random_u15() % (int32_t)o->blood_n == 0) {
                g_bs5_calls.blood_hit(1, 0x8040ff00u, 2, 150, 2.5f, 3.5f, at, 3.0f, 0, 1);   /* .rdata 0x530cb8 0x532728
                                                                       * 0x531298 */
                o->blood_n = 6;
            }
        }
        if (!(0.0f == o->shell_hp))                                   /* fcom 44h; jnp */
            o->shell_hp = xf32((long double)o->shell_hp - ((long double)sum * 0.25 + 1.0));
    }
    if (o->blood_n) o->blood_n--;
    float cap;
    if (crouch) {
        cap = 1.0f;
    } else {
        if (o->queue.on == 0) o->swell_to = xf32((long double)o->swell_to + 0x1.0624dep-11);   /* qword 0x5327f0 */
        cap = 0x1.99999ap-2f;
    }
    if (cap < o->swell_to) o->swell_to = cap;                         /* fcom st(1) 5; jp */
}

/* FUN_00480af0 (GoBoss5::vf8; `and esp, ~0Fh`): unpaused — the motion stepped (dt); unscripted the AI, else the script's
 * motion and swell; motion 10: the swell, its draw's and the script's at 1; alpha toward the script's (rate × dt; 1 or more,
 * NaN not: at once); moved by the script's velocity × dt while r (within r of its point: r 0); above y 5.5 (.rdata 0x531328)
 * falling (0.04 × dt²: qword 0x532688; at the floor the bounce × 0.45 (qword 0x532878), within 5.55 (.rdata 0x532870) at
 * rest at 5.5), else the tumble's rates the velocity's; turned toward the script's yaw (its rate × dt: 0x4e5c00) — the local
 * matrix (D3DXMatrixRotationY); the flash's decay (0.075 × dt: qword 0x530f78); motion 10: tumbling (the spin's rates × dt ×
 * ∓0.5 as roll / pitch onto +0x160) — f_0002's extra rotation that, weight 1, the pose's local the identity; else the weight
 * − 0.04 to 0 — the nodes' weight its ease; the head (f_0012: π − head + π/2 + yaw; f_0022 / f_0023: × −0.65 / −0.75) turned
 * 0.1 × dt (qword 0x52fde0) toward the player (motions of .data 0x567fd0: within ±15°, .rdata 0x531358) or ahead; the pose.
 * A whole sub-step: update_whole. The spots attack while airborne (all), in the spits and the walk's end (2, 7, 8: spot 3
 * only) — never dying (12); the rest, spot 3. The shell: 1 growing (0.02 × dt to 1: 2), 3 fading (to 0: 0), its clock;
 * up and its HP out: fading, effect 40. Under 1 HP once: sound 101, the player alive — the award, the player untouchable
 * 480. A whole sub-step: sound 149 every 32 in .rdata 0x5327dc's motions (2: before t 45). The draw's morph toward the swell
 * (0.01 × dt). Drawing (its sphere in view; dying only beaten): the type-0 record (alpha above 0: layer 6, 11 when not 1 or
 * with the scene's +0x2A8); the mirror pass (boss5_l posed at ctx t, from 40 below at z − 2) and the blob (z − 1.5; mirrored:
 * list 4, size 8, alpha 0.6 + 0.45 k; else list 3, size 2, 1 + 0.85 k, dying the blob raised 2.75 (1 − blend) — k with the
 * shell 1 − (1 − 0.35 flash) t; the alpha the float's mantissa) */
void boss5_update(bs5_boss *o)
{
    if (!*g_bs5.paused) {
        anim_step(&o->ctl, dt());
        if (o->queue.on == 0) {
            boss5_think(o);
        } else {
            if (o->act != o->queue.act) {
                anim_set(&o->ctl, o->queue.act, o->queue.blend, o->queue.ofs, o->queue.stop);
                o->act = o->queue.act;
            }
            o->swell_to = o->queue.f_40;
        }
        if (o->act == 10) {
            o->swell_to = 1.0f;
            o->morph.t = 1.0f;
            o->queue.f_40 = 1.0f;
        }
        if (o->queue.alpha != o->alpha) {                             /* fucompp 44h; jnp (NaN: differs) */
            if (!(1.0f <= o->queue.alpha_rate))                       /* fcomp 41h; jp (NaN: steps) */
                approach(&o->alpha, o->queue.alpha, xf32((long double)o->queue.alpha_rate * dt()));
            else
                o->alpha = o->queue.alpha;
        }
        if (!(0.0f == o->queue.r)) {                                  /* fcom 44h; jnp */
            const float sx = xf32((long double)dt() * o->queue.vel[0]);
            const float sy = xf32((long double)o->queue.vel[1] * dt());
            const float sz = xf32((long double)dt() * o->queue.vel[2]);
            o->pos[0] = xf32((long double)sx + o->pos[0]);
            o->pos[1] = xf32((long double)sy + o->pos[1]);
            o->pos[2] = xf32((long double)sz + o->pos[2]);
            const float e0 = xf32((long double)o->queue.to[0] - o->pos[0]);
            const float e1 = xf32((long double)o->queue.to[1] - o->pos[1]);
            const float e2 = xf32((long double)o->queue.to[2] - o->pos[2]);
            const float d2 = xf32(((long double)e1 * e1 + (long double)e0 * e0) + (long double)e2 * e2);
            if ((long double)d2 <= (long double)o->queue.r * o->queue.r) o->queue.r = 0.0f;   /* fcompp 41h; jp */
        }
        if (5.5f < o->pos[1]) {                                       /* test 5; jp */
            const float k = xf32((long double)dt() * C004);
            const float v = xf32((long double)o->vy - k);
            o->vy = v;
            const float s = xf32((long double)v * dt());
            const float y = xf32((long double)s + o->pos[1]);
            o->pos[1] = y;
            if (y <= 5.5f) {                                          /* fcomp 41h; jp (NaN: no) */
                const float v2 = xf32((long double)o->vy * 0x1.ccccccp-2);   /* qword 0x532878 */
                o->vy = v2;
                const float y2 = xf32((long double)v2 + o->pos[1]);
                o->pos[1] = y2;
                if (y2 <= 0x1.633334p+2f) {                           /* .rdata 0x532870 */
                    o->pos[1] = 5.5f;
                    o->vy = 0.0f;
                }
            }
        } else {
            o->spin_v[0] = o->queue.vel[0];
            o->spin_v[1] = o->queue.vel[2];
        }
        if (o->queue.yaw != o->yaw) {                                 /* fucompp 44h; jnp */
            const float rate = xf32((long double)o->queue.f_3c * dt());
            const float y = ang_turn(rate, o->yaw, o->queue.yaw);
            o->yaw = y;
            D3DXMatrixRotationY((D3DXMATRIX *)&o->local, y);
        }
        if (!(0.0f == o->flash)) {                                    /* fcom 44h; jnp */
            const float k = xf32((long double)dt() * 0x1.333334p-4);
            const float v = xf32((long double)o->flash - k);
            o->flash = v;
            if (v < 0.0f) o->flash = 0.0f;                            /* test 5; jp */
        }
        const D3DMATRIX *local = &o->local;
        rnode *n0 = node(o->ctx[0], "f_0002"), *n1 = node(o->ctx[1], "f_0002");   /* .rdata 0x532868 */
        if (o->act == 10) {
            o->spin_w = 1.0f;
            const float roll = xf32((long double)o->spin_v[0] * dt() * -0.5);   /* qword 0x532860 */
            const float pitch = xf32((long double)dt() * o->spin_v[1] * 0.5);   /* qword 0x52dab8 */
            D3DXMATRIX m;
            D3DXMatrixRotationYawPitchRoll(&m, 0.0f, pitch, roll);
            D3DXMatrixMultiply((D3DXMATRIX *)&o->spin, (const D3DXMATRIX *)&o->spin, &m);
            local = (const D3DMATRIX *)(const void *)g_identity;
            D3DXQuaternionRotationMatrix((D3DXQUATERNION *)n0->rot_ex, (const D3DXMATRIX *)&o->spin);
            memcpy(n1->rot_ex, n0->rot_ex, 16);
        } else if (0.0f < o->spin_w) {                                /* test 5; jp */
            const float w = xf32((long double)o->spin_w - C004);
            o->spin_w = w;
            if (w < 0.0f) o->spin_w = 0.0f;
        }
        const float w = o->spin_w;
        float e;
        if (w <= 0.0f) e = 0.0f;                                      /* test 41h; jp (NaN: on) */
        else if (1.0f <= w) e = 1.0f;                                 /* test 41h; jp (NaN: ease) */
        else e = ease(w);
        n0->rot_ex_w = e;
        n1->rot_ex_w = e;
        if (g_bs5.head_acts[o->act] == 1) {
            const float dz = xf32((long double)player()->pos[2] - o->pos[2]);
            const float dx = xf32((long double)player()->pos[0] - o->pos[0]);
            const float a = xf32(crt_atan2(dz, dx));                  /* _CIatan2 (st1 dz, st0 dx) */
            o->head_to = a;
            const float d = ang_delta(xf32((long double)o->yaw - PI2_D), a);
            float c;
            if (d > 0x1.0c1524p-2f) c = 0x1.0c1524p-2f;               /* .rdata 0x531358; fcom 41h; jne */
            else if (-0x1.0c1524p-2f > d) c = -0x1.0c1524p-2f;        /* .rdata 0x53285c; fcom 41h; jne */
            else c = d;
            o->head_to = xf32(((long double)o->yaw - PI2_D) + c);
        } else {
            o->head_to = xf32((long double)o->yaw - PI2_D);
        }
        const float hr = xf32((long double)dt() * 0x1.99999ap-4);     /* qword 0x52fde0 */
        o->head = ang_turn(hr, o->head, o->head_to);
        rnode *h0 = node(o->ctx[0], "f_0012"), *h1 = node(o->ctx[1], "f_0012");   /* .rdata 0x531808 */
        h0->rot_ex_w = 1.0f;
        h1->rot_ex_w = 1.0f;
        const float hy = ang_norm(xf32(((PI_D - (long double)o->head) + PI2_D) + o->yaw));
        D3DXQuaternionRotationYawPitchRoll((D3DXQUATERNION *)h0->rot_ex, hy, 0.0f, 0.0f);
        memcpy(h1->rot_ex, h0->rot_ex, 16);
        const float hd = ang_delta(o->head, xf32((long double)o->yaw - PI2_D));
        const float k = hd < 0.0f ? -0.75f : -0x1.4cccccp-1f;          /* .rdata 0x52fd60 / 0x530fa4; test 5; jp (NaN: −0.65) */
        const float tw = xf32((long double)hd * k);
        for (int i = 0; i < 2; i++) {
            rnode *a0 = node(o->ctx[0], g_bs5.head_nodes[i]), *a1 = node(o->ctx[1], g_bs5.head_nodes[i]);
            a0->rot_ex_w = 1.0f;
            a1->rot_ex_w = 1.0f;
            D3DXQuaternionRotationYawPitchRoll((D3DXQUATERNION *)a0->rot_ex, tw, 0.0f, 0.0f);
            memcpy(a1->rot_ex, a0->rot_ex, 16);
        }
        anim_ctl_pose(&o->ctl, &o->xform, local);
        if (*g_bs5.whole) update_whole(o);
        const int32_t m = o->act;
        if (m == 2 || m == 7 || m == 8) {
            for (int i = 0; i < 9; i++) o->spots[i]->u.attack.kind = i == 3;
        } else if (m == 10) {
            for (int i = 0; i < 9; i++) o->spots[i]->u.attack.kind = 1;
        } else {
            for (int i = 0; i < 9; i++) o->spots[i]->u.attack.kind = i == 3 && m != 12;
        }
        switch (o->shell_st) {                                        /* jump table .text 0x481d40 */
        case 0:
            *g_bs5.shell_on = 0;
            break;
        case 1: {
            *g_bs5.shell_on = 1;
            const float s = xf32((long double)dt() * C002);
            const float t = xf32((long double)s + o->shell_t);
            o->shell_t = t;
            if (1.0f <= t) {                                          /* fcom 41h; jp */
                o->shell_t = 1.0f;
                o->shell_st = 2;
            }
            break;
        }
        case 2:
            *g_bs5.shell_on = 1;
            break;
        case 3: {
            *g_bs5.shell_on = 1;
            const float s = xf32((long double)dt() * C002);
            const float t = xf32((long double)o->shell_t - s);
            o->shell_t = t;
            if (t <= 0.0f) {                                          /* fcomp 41h; jp */
                o->shell_t = 0.0f;
                o->shell_st = 0;
            }
            break;
        }
        default:
            break;
        }
        if (o->shell_st == 0) {
            o->shell_clock = 0.0f;
        } else {
            o->shell_clock = xf32((long double)o->shell_clock + dt());
            if (o->shell_st == 2 && 0.0f >= o->shell_hp) {          /* fcom; test 1; jne (NaN: no) */
                o->shell_hp = 0.0f;
                o->shell_st = 3;
                g_bs5_calls.shell_out(&o->xform);
            }
        }
        if (1.0f > o->stats.hp && !o->dead) {                         /* fcomp 41h; jne */
            o->dead = 1;
            gs_play(101, 0x400);
            if (1.0f <= g_ps->stats.hp) {                             /* 0x579a6c; fcomp 41h; jp */
                boss_award(&o->stats);
                player()->no_hit = 480;
            }
        }
        if (*g_bs5.whole) {
            if (o->croak_t != 0) {
                o->croak_t--;
            } else {
                const uint8_t c = g_bs5.croak_acts[o->act];
                if (c == 1 || (c == 2 && o->t < 45)) {
                    gs_play(149, 0x400);
                    o->croak_t = 32;
                }
            }
        }
        approach(&o->morph.t, o->swell_to, xf32((long double)dt() * C001));
    }
    if (!*g_bs5.follow) return;
    const rmesh_ctx *cx = o->ctx[0];
    float c[3] = { xf32((long double)o->pos[0] + ctx_f(cx, 0x94)), xf32((long double)ctx_f(cx, 0x98) + o->pos[1]),
                   xf32((long double)ctx_f(cx, 0x9c) + o->pos[2]) };   /* the model's bounding sphere (+0x94, r +0xA0) */
    if (!rs_frustum_sphere(c, ctx_f(cx, 0xa0))) return;
    if (o->act == 12 && *g_bs5.done == 0) return;
    if (0.0f < o->alpha) {                                            /* test 5; jp */
        const uint32_t layer = (1.0f != o->alpha || g_scene->unk_2a8) ? 11u : 6u;   /* test 44h; jp (NaN: 11) */
        const float *eye = g_view->eye;
        c[0] = xf32((long double)eye[0] - o->pos[0]);
        c[1] = xf32((long double)eye[1] - o->pos[1]);
        c[2] = xf32((long double)eye[2] - o->pos[2]);
        drawrec_cb *r = draw_alloc(layer, 0, 36);
        if (r) {
            r->h.key0 = (int32_t)(g_rspecial->seq & 0xffffff);
            g_rspecial->seq++;
            r->h.key1 = crt_ftol((((long double)c[1] * c[1] + (long double)c[0] * c[0]) + (long double)c[2] * c[2]) * 10000.0);   /* qword
                                                                                                         * 0x531250 */
            r->fn = g_bs5.draw_cb;
            r->arg = (uint32_t)(uintptr_t)o;
        }
    }
    float a77 = 0x1.333334p-1f;                                       /* .rdata 0x5313f4: 0.6 */
    float a73 = 0x1.ccccccp-2f;                                       /* .rdata 0x52c0bc: 0.45 */
    float at[3] = { o->pos[0], o->pos[1], xf32((long double)o->pos[2] - 1.5) };   /* qword 0x52fde8 */
    float size;
    int32_t list;
    if (mirror_rt_begin(&o->mirror) < 0) {
        size = 2.0f;                                                  /* .rdata 0x52eb18 */
        list = 3;
        a77 = 1.0f;
        a73 = 0x1.b33334p-1f;                                         /* .rdata 0x53166c: 0.85 */
        if (o->act == 12) {
            float b = xf32(1.0L - o->ctl.blend);
            if (o->queue.on) b = 1.0f;
            at[2] = xf32((long double)b * 2.75 + at[2]);              /* qword 0x531248 */
        }
    } else {
        anim_pose(o->ctx[1], &o->xform, &o->local, o->ctl.t, 0, 0x7fffffff, 0.0f);
        const float at2[3] = { o->pos[0], o->pos[1], xf32((long double)o->pos[2] - 2.0) };   /* qword 0x52e900 */
        mirror_pass((const D3DMATRIX *)(const void *)&o->mirror, o->ctx[1], at2, 40.0f, 1, NULL);   /* .rdata 0x52ddbc */
        mirror_rt_end();
        size = 8.0f;                                                  /* .rdata 0x52d628 */
        list = 4;
    }
    if (!(0.0f == o->shell_t))                                        /* fcomp 44h; jnp */
        a77 = xf32((1.0L - (1.0L - (long double)o->flash * 0x1.666666p-2) * o->shell_t) * a73 + 0x1.333334p-3);   /* qwords
                                                                       * 0x52f938, 0x52fe98 */
    const uint32_t b = fbits(xf32(1.0L + a77));
    const uint32_t rgba = ((b << 9) | (uint32_t)-(int32_t)(b >> 30)) & 0xff000000u;
    shadow_blob(list, rgba, at, size, 1.5f, 2, g_bs5.up);              /* .rdata 0x52c0b8 */
}

/* FUN_0047e2e0 (`and esp, ~0Fh`): a pending resolve (the scene's +0x34C): cleared, nothing drawn. Else, without DP3Bump and
 * not bouncing: the light terms (c18 / c20 / c21 = light[3] / [0] / [1], and the material colours 0x5dd770..) × (−21 − z) / 3
 * (qwords 0x532680 0x52f920) clamped 0..1, uploaded; airborne, light[4] / [2] through the tumble (D3DXVec3TransformCoord) —
 * all put back and uploaded again after. The flash as c23 (0x4d8fc0) while non-zero (NaN counts). ctx[0] at alpha with the
 * morph (tree flags 0x100, 0x300 with DP3Bump); with the shell: first the shell pass (0x400, 0x500 flashing), then the body at
 * 1 − t while the shell grows, else flashing (0..1) once more at t (0x500). c23 0 at the end (twice when flashing) */
void boss5_draw(drawrec *r, bs5_boss *o)
{
    (void)r;
    if (g_scene->resolve) {
        g_scene->resolve = 0;
        return;
    }
    float (*L)[4] = g_scene->light;
    float *mfx = (float *)(void *)g_rmatfx;
    float s3[3], s0[3], s1[3], sm[3], s4[3], s2[3];
    if (!*g_dp3bump && o->jump != -1) {
        memcpy(s3, L[3], 12);
        memcpy(s0, L[0], 12);
        memcpy(s1, L[1], 12);
        memcpy(sm, mfx, 12);
        memcpy(s4, L[4], 12);
        memcpy(s2, L[2], 12);
        const float v = xf32((-21.0L - o->pos[2]) * 0x1.555556p-2);
        float k;
        if (v > 1.0f) k = 1.0f;                                       /* fcom 41h; jne */
        else if (0.0f > v) k = 0.0f;                                  /* fcom 41h; jne (NaN: v) */
        else k = v;
        for (int i = 0; i < 3; i++) L[3][i] = xf32((long double)L[3][i] * k);
        for (int i = 0; i < 3; i++) L[0][i] = xf32((long double)L[0][i] * k);
        for (int i = 0; i < 3; i++) L[1][i] = xf32((long double)L[1][i] * k);
        for (int i = 0; i < 3; i++) mfx[i] = xf32((long double)mfx[i] * k);
        IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, 18, L[3], 1);
        IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, 20, L[0], 1);
        IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, 21, L[1], 1);
        if (o->act == 10) {
            D3DXMATRIX m;
            memcpy(&m, &o->spin, 64);
            D3DXVec3TransformCoord((D3DXVECTOR3 *)L[4], (const D3DXVECTOR3 *)L[4], &m);
            D3DXVec3TransformCoord((D3DXVECTOR3 *)L[2], (const D3DXVECTOR3 *)L[2], &m);
        }
    }
    uint8_t glow = 0;
    if (!(0.0f == o->flash)) {                                        /* fcom 44h; jnp */
        glow = 1;
        rs_upload_glow(o->flash);
    }
    const uint32_t fl = *g_dp3bump ? 0x300u : 0x100u;
    if (0.0f == o->shell_t) {                                         /* fcom 44h; jp (NaN: the shell) */
        o->ctx[0]->alpha = o->alpha;
        rs_draw_tree_morphed(o->ctx[0], fl, &o->morph);
    } else {
        const uint32_t f2 = 0.0f < o->flash ? 0x500u : 0x400u;        /* fcomp 5; jp */
        o->ctx[0]->alpha = o->alpha;
        rs_draw_tree_morphed(o->ctx[0], f2, &o->morph);
        if (1.0f > o->shell_t) {                                      /* fcom 41h; jne */
            o->ctx[0]->alpha = xf32(1.0L - o->shell_t);
            rs_draw_tree_morphed(o->ctx[0], fl, &o->morph);
        } else if (0.0f < o->flash && 1.0f > o->flash) {              /* fcomp 5; jp / fcomp 41h; jne */
            o->ctx[0]->alpha = o->shell_t;
            rs_draw_tree_morphed(o->ctx[0], 0x500, &o->morph);
        }
    }
    if (!*g_dp3bump && o->jump != -1) {
        memcpy(L[3], s3, 12);
        memcpy(L[0], s0, 12);
        memcpy(L[1], s1, 12);
        memcpy(mfx, sm, 12);
        memcpy(L[4], s4, 12);
        memcpy(L[2], s2, 12);
        IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, 18, L[3], 1);
        IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, 20, L[0], 1);
        IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, 21, L[1], 1);
    }
    if (glow) rs_upload_glow(0.0f);
    rs_upload_glow(0.0f);
}

/* FUN_0047dd80 (SEH, /GS; the script layer's 0x4967a0 after the constructor 0x47e8a0): its two models (0x4e7f80(path, 1, 2);
 * none: RuntimeError at line 89 of ".\object\go_boss5.cpp", the status 0x5e64cc and the path), the first's materials flagged
 * (0x4e6870); alpha 1, the head −π/2 (.rdata 0x531810); its stats (0x446af0(4)); beaten before (0x579e9c): dead, HP 0; the
 * swell and its draw's 1, phase 2, motion 10 (0x4e8b10(ctx[0], 13)), morph b 1, the summons' last −1; the script's queue
 * cleared; its contacts; its volumes: coll (0x88, mask 3) and the model's points − 1 more (new[] zeroed, chained), each with
 * coll's flags and mask, a sphere, the point's +0x20 its radius; the 9 spots (GoXx sub 16, boss 4, r 0.5: nvol 11, 8, 14, 7,
 * 10, 2, 12, 6, 6; 1..3 quiet) with its stats, +0xEC.. from .rdata 0x532570, 1..5 DEF 999 (.rdata 0x52fbec); the mirror's
 * 512 × 512 target (its texture → 0x5e6190); with DP3Bump the light (0.27450982: .rdata 0x53183c); actor 88's DEF 999; its 9
 * sounds preloaded */
void boss5_setup(bs5_boss *o)
{
    char msg[300];
    for (uint32_t i = 0; i < 2; i++) {
        rmesh_ctx *c = (rmesh_ctx *)(void *)mdl_get(g_bs5.models[i], 1, 2);
        o->ctx[i] = c;
        if (!c) {
            rt_format(msg, 300, *g_bs5.load_code, g_bs5.models[i], 0);
            rt_throw(89, ".\\object\\go_boss5.cpp", msg);             /* (0x4c4420 + _CxxThrowException) */
        }
        if (i == 0) mdl_mats_flag((mdl_ctx *)(void *)o->ctx[0]);
    }
    o->alpha = 1.0f;
    o->head = -0x1.921fb6p+0f;
    o->head_to = -0x1.921fb6p+0f;
    stats_by_kind(4, &o->stats);
    if (*g_bs5.done) {
        o->dead = 1;
        o->stats.hp = 0.0f;
    }
    o->swell_to = 1.0f;
    o->morph.t = 1.0f;
    o->phase = 2;
    o->act = 10;
    g_bs5_calls.anim_init(&o->ctl, o->ctx[0], 13);
    anim_set(&o->ctl, o->act, 0, 0, (uint32_t)-1);
    o->morph.b = 1;
    o->last = -1;
    memset(&o->queue, 0, sizeof o->queue);
    o->queue.act = 0;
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
    static const uint8_t nv[9] = { 11, 8, 14, 7, 10, 2, 12, 6, 6 };
    gxx_atk_spec s = { 4, 0, 0.5f, 0, 0 };                            /* .rdata 0x52c64c */
    for (uint32_t k = 0; k < 9; k++) {
        s.one = (int32_t)k;
        s.quiet = k >= 1 && k <= 3;
        s.nvol = nv[k];
        gxx *x = xx_make();
        o->spots[k] = x;
        xx_attack_setup(x, &s);                                       /* (retail: no NULL test — a full pool crashes) */
        memcpy(xstats(o->spots[k]), &o->stats, 0x34);
        for (int i = 0; i < 4; i++) F32(o->spots[k], 0xec + 4 * i) = g_bs5.spot_k[4 * k + (uint32_t)i];
        if (k - 1u <= 4u) o->spots[k]->def = 999.0f;
    }
    if (g_bs5_calls.target(&o->mirror, 512, 512, 16.0f, 16.0f, 0x1.47ae14p-7f, 128.0f) >= 0)   /* .rdata 0x52ce58, 0x52fe50,
                                                                                             * 0x52da70 */
        *g_bs5.mirror_tex = (uint32_t)(uintptr_t)o->mirror.tex;
    if (*g_dp3bump) {
        g_bs5.light[0] = 0x1.19191ap-2f;
        g_bs5.light[1] = 0x1.19191ap-2f;
        g_bs5.light[2] = 0x1.19191ap-2f;
        g_bs5.light[3] = 1.0f;
    }
    gplayer *a = actor_by_sid(88);
    if (a) a->stats.def = 999.0f;
    for (uint32_t j = 0; j < 9; j++) fx_preload(g_bs5.sounds[j]);
}

/* FUN_0047e7f0 (SEH): the members' constructor — their controller (+0x50: the boss's +0x1B0: 0x4e8ae0). Nothing calls it:
 * the constructor 0x47e8a0 inlines it */
void *boss5_parts_new(void *m)
{
    anim_ctl_new((struct ranim_ctl *)(void *)((uint8_t *)m + 0x50));
    return m;
}

/* FUN_0047dab0 (SEH): the members' destructor — their controller's (0x4e85a0). Only the constructor's unwinding reaches it;
 * the destructor 0x47db00 inlines it */
void boss5_parts_dtor(void *m)
{
    g_bs5_calls.parts_ctl_free((ranim_ctl *)(void *)((uint8_t *)m + 0x50));
}

/* FUN_0047e8a0 (SEH: the members' unwinding): GoBase class 6, id (++0x5a12fc & 0xFFFFFF) | 0x06000000; GoBoss5's vtable; the
 * controller (+0x1B0: 0x4e8ae0); the mirror's texture and surfaces (+0x3E0..+0x3EC) 0; then +0x160..+0x39F zeroed (the
 * controller included) */
bs5_boss *boss5_new(void *o)
{
    uint8_t *b = o;
    const uint32_t id = ++*g_bs5.seq;
    gobase_init(o, 6, (id & 0xffffffu) | 0x6000000u);                 /* (0x47e8e4, depth 0x2c) */
    ((gobj *)o)->vt = g_bs5.vt;
    anim_ctl_new((struct ranim_ctl *)(void *)(b + 0x1b0));            /* (0x47e904, depth 0x24) */
    memset(b + 0x3e0, 0, 16);
    memset(b + 0x160, 0, 0x240);
    return o;
}

/* FUN_0047db00 (SEH): GoBoss5's vtable; the volumes freed (delete[]); its two models dropped (0x4dc450(ctx[i], 1): no test,
 * rc_release skips 0); each spot let go (its hold − 1, dead, not live); the mirror released twice (0x4b9cc0: the call and
 * the member's destructor); the controller's destructor (0x4e85a0); GoBase's vtable */
void boss5_dtor(bs5_boss *o)
{
    ((gobj *)o)->vt = g_bs5.vt;
    if (o->vols) {
        g_sys.delete_arr(o->vols);                                    /* 0x47db47 → 0x4f5e66 (depth 0x2c) */
        o->vols = 0;
    }
    for (int i = 0; i < 2; i++) g_bs5_calls.release(o->ctx[i], 1);  /* (retail tests &ctx for NULL first) */
    for (int k = 0; k < 9; k++) {
        gobj *x = (gobj *)(void *)o->spots[k];
        if (!x) continue;
        x->hold--;
        x->state |= 2;
        x->flags &= ~0x80u;
    }
    g_bs5_calls.mirror_free(&o->mirror);
    g_bs5_calls.mirror_free2(&o->mirror);
    g_bs5_calls.ctl_free(&o->ctl);
    ((gobj *)o)->vt = g_fxnew.vt_base;                                /* .rdata 0x52f810 */
}

/* FUN_0047e7d0: the destructor 0x47db00; flags bit 0: freed to its pool (0x559e10, the free 0x47dd00) */
gobj *boss5_delete(gobj *o, int32_t flags)
{
    boss5_dtor((bs5_boss *)(void *)o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_BOSS5], o);
    return o;
}

/* FUN_0047da60: the device reset (0x430270) — the mirror's 512 × 512 target again (16, 16, 0.01, 128); made: its texture →
 * 0x5e6190 (EAX the texture, else the HRESULT) */
int32_t boss5_tex_reset(bs5_boss *o)
{
    int32_t r = g_bs5_calls.target2(&o->mirror, 512, 512, 16.0f, 16.0f, 0x1.47ae14p-7f, 128.0f);
    if (r >= 0) {
        r = (int32_t)(uintptr_t)o->mirror.tex;
        *g_bs5.mirror_tex = (uint32_t)r;
    }
    return r;
}

/* FUN_00495ab0: a script command for it — its queue at +0x268 (0x48d520(d, n, the boss)) */
void boss5_cmd(bs5_boss *o, const int32_t *d, uint32_t n)
{
    g_bs5_calls.queue(&o->queue, d, n, (gobj *)(void *)o);
}
