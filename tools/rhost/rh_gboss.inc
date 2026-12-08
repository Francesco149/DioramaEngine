/* rh_gboss.inc — included by rh_hooks.c after rh_gshop.inc (it uses mn_entry / MN_PARENT, fx_spawn_at, gate_call): the
 * first two bosses' logic — src/gboss1.c (GoBoss1's update 0x4700a0, its AI 0x46fbc0, the stats by kind 0x446af0 with its
 * scale 0x42e7d0, GoXx sub 15's set-up 0x4b7460, the ribbons 0x4bb070 / 0x4bb120 / 0x4bb230, 0x46f4c0, 0x4e6850, 0x403a60)
 * and src/gboss2.c (GoBoss2's update 0x473600 — frame aligned to 16 —, its target pick 0x473240, its set-up 0x472c60 —
 * aligned to 8 —, the radial blur's centre 0x4dd8d0, the fsin / fcos thunks, the bosses' award 0x46c9e0, the mirror pass
 * 0x4ba010). Their ported callees with gates of their own get the context a retail call would give them (callee entry =
 * the caller's entry (or aligned base) − the depth at the call − 4: tools/ida/spdelta.py): the effects (fx_spawn_at), the
 * projectiles (GC_XN_PROJ), the decals (GC_DECAL), the Exp (GC_DMG), the stats update (GC_PSUPD). Retail gates: the
 * set-up's model load 0x4e7f80, its materials' flags 0x4e6870, the animation's set-up 0x4e8b10, the mirror's render
 * target 0x4b9e00 (5 scrub-before sites). The CRT's pow (0x42e7d0) is the port's crt_ci_pow. */
#include "gboss1.h"
#include "gboss2.h"
#include "gboss3.h"
#include "gboss4.h"
#include "gres.h"
#include "gwnddemo.h"
#include "gcache.h"

static const struct { int kind, parent; uint32_t depth, mask; } BS_PARENT[] = {
    { GC_B1THINK, GC_B1UPD, 0xcc, 0 },     /* 0x470115 */
    { GC_BAWARD, GC_B1THINK, 0x20, 0 },    /* 0x46fea0 */
    { GC_BAWARD, GC_B2UPD, 0x134, ~15u },  /* 0x473e61 */
    { GC_B3THINK, GC_B3UPD, 0x34, 0 },     /* 0x4779f2 */
    { GC_BAWARD, GC_B3THINK, 0x4c, 0 },    /* 0x4769d6 */
    { GC_B3CRACK, GC_B3THINK, 0x48, 0 },   /* 0x47772c */
    { GC_B3DTOR, GC_B3DEL, 0x4, 0 },       /* 0x476693 */
    { GC_B1DTOR, GC_B1DEL, 0x4, 0 },       /* 0x46fa93 */
    { GC_B2DTOR, GC_B2DEL, 0x4, 0 },       /* 0x473113 */
    { GC_B4THINK, GC_B4UPD, 0x284, ~0x3fu },   /* 0x47ad1a */
    { GC_B4ROCKS, GC_B4UPD, 0x288, ~0x3fu },   /* 0x47b5e2 */
    { GC_B4GUARD, GC_B4UPD, 0x294, ~0x3fu },   /* 0x47b6eb */
    { GC_B4SUM, GC_B4THINK, 0x60, 0 },     /* 0x479de4 */
    { GC_BAWARD, GC_B4THINK, 0x94, 0 },    /* 0x47a3c9 */
    { GC_B4DTOR, GC_B4DEL, 0x4, 0 },       /* 0x478f63 */
    { GC_B5THINK, GC_B5UPD, 0x80, ~15u },  /* 0x480b2d */
    { GC_BAWARD, GC_B5UPD, 0x84, ~15u },   /* 0x4819ba */
    { GC_B5SUM, GC_B5THINK, 0x130, 0 },    /* 0x48073c */
    { GC_B5GLOB, GC_B5THINK, 0x134, 0 },   /* 0x47f49a, 0x480870 */
    { GC_B5DTOR, GC_B5DEL, 0x4, 0 },       /* 0x47e7d3 */
};
static int bs_try(int kind, uint32_t *out, int depth)
{
    if (g_gc_n && (int)g_gc_kind[g_gc_n - 1] == kind) { *out = g_gc_esp[g_gc_n - 1]; return 1; }
    if (depth > 4) return 0;
    for (size_t i = 0; i < sizeof BS_PARENT / sizeof BS_PARENT[0]; i++) {
        uint32_t e;
        if (BS_PARENT[i].kind != kind || !bs_try(BS_PARENT[i].parent, &e, depth + 1)) continue;
        *out = (BS_PARENT[i].mask ? ((e - 4u) & BS_PARENT[i].mask) : e) - BS_PARENT[i].depth - 4u;
        return 1;
    }
    return 0;
}
static long g_bs[512];   /* 0..99 bosses 1–5; 100..499 the finale bosses (rh_gb*.inc) */
/* the ESP retail has at a call site of `kind`'s function (before its arguments are pushed: + 4 × n) */
static uint32_t bs_site(int k, int kind, uint32_t mask, uint32_t depth, uint32_t n, const char *what)
{
    uint32_t e;
    if (!bs_try(kind, &e, 0)) rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_bs[k]++;
    return (mask ? ((e - 4u) & mask) : e) - depth + 4u * n;
}
static uint32_t bs_f(float x) { uint32_t b; memcpy(&b, &x, 4); return b; }
static void *bs_fx(uint32_t sp, int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                   const void *stats, float h, float i, int32_t j, int32_t k, int32_t l)
{
    const uint32_t v[12] = { (uint32_t)id, A(pos), A(rot), A(scale), (uint32_t)under, (uint32_t)side, A(stats), bs_f(h), bs_f(i),
                             (uint32_t)j, (uint32_t)k, (uint32_t)l };
    return (void *)(uintptr_t)fx_spawn_at(sp, v);
}
#define BS_FX(name, k, kind, mask, depth, what)                                                                          \
    static void *name(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,   \
                      const void *stats, float h, float i, int32_t j, int32_t kk, int32_t l)                             \
    { return bs_fx(bs_site(k, kind, mask, depth, 12, what), id, pos, rot, scale, under, side, stats, h, i, j, kk, l); }
#define BS_DECAL(name, k, kind, mask, depth, what)                                                                       \
    static int32_t name(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind_)          \
    {                                                                                                                    \
        gc_push(GC_DECAL, bs_site(k, kind, mask, depth, 6, what) - 24u - 4u);                                            \
        const int32_t r = shadow_decal(list, rgba, at, size, ground, kind_);                                             \
        gc_pop();                                                                                                        \
        return r;                                                                                                        \
    }
#define BS_SHOT(name, k, depth, what)                                                                                    \
    static void *name(struct gplayer *o, int32_t b, int32_t kd, float x, float y, float z, float dx, float dy, float dz,  \
                      float f10, float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17,       \
                      float f18, float f19, float f20, float f21, float f22)                                             \
    {                                                                                                                    \
        gc_push(GC_XN_PROJ, bs_site(k, GC_B2UPD, ~15u, depth, 22, what) - 88u - 4u);                                    \
        void *r = xx_projectile(o, b, kd, x, y, z, dx, dy, dz, f10, f11, f12, f13, f14, i15, i16, i17, f18, f19, f20, f21, f22); \
        gc_pop();                                                                                                        \
        return r;                                                                                                        \
    }
/* GoBoss1 (no aligned frame) */
BS_FX(b_bs1_debris, 0, GC_B1UPD, 0, 0xfc, "0x471a04 → 0x429a20")
BS_FX(b_bs1_dust, 1, GC_B1UPD, 0, 0xfc, "0x471b57 → 0x429a20")
BS_DECAL(b_bs1_decal_refl, 2, GC_B1UPD, 0, 0xe4, "0x471f7b → 0x431990")
BS_DECAL(b_bs1_decal_l, 3, GC_B1UPD, 0, 0xe4, "0x4720ab → 0x431990")
BS_DECAL(b_bs1_decal_r, 4, GC_B1UPD, 0, 0xe4, "0x47211a → 0x431990")
/* GoBoss2 (aligned to 16) */
BS_FX(b_bs2_fx_script, 5, GC_B2UPD, ~15u, 0x160, "0x473889 → 0x429a20")
BS_FX(b_bs2_fx_land, 6, GC_B2UPD, ~15u, 0x160, "0x473a2b → 0x429a20")
BS_FX(b_bs2_fx_land78, 7, GC_B2UPD, ~15u, 0x160, "0x473aa9 → 0x429a20")
BS_FX(b_bs2_fx_spray, 8, GC_B2UPD, ~15u, 0x160, "0x47478c → 0x429a20")
BS_FX(b_bs2_fx_burst, 9, GC_B2UPD, ~15u, 0x160, "0x47502e → 0x429a20")
BS_SHOT(b_bs2_shot_slam, 10, 0x188, "0x474353 → 0x4b1fd0")
BS_SHOT(b_bs2_shot_slam78, 11, 0x188, "0x474456 → 0x4b1fd0")
BS_SHOT(b_bs2_shot_fan, 12, 0x188, "0x4746ec → 0x4b1fd0")
BS_SHOT(b_bs2_shot_spray, 13, 0x188, "0x474a91 → 0x4b1fd0")
BS_DECAL(b_bs2_decal, 14, GC_B2UPD, ~15u, 0x148, "0x4753e8 → 0x431990")
/* the award 0x46c9e0 (no frame of its own beyond its pushes) */
static float b_bs_exp(float exp, int32_t plv, int32_t tlv)
{
    gc_push(GC_DMG, bs_site(15, GC_BAWARD, 0, 0x14, 3, "0x46ca11 → 0x46c980") - 12u - 4u);
    const float r = exp_award(exp, plv, tlv);
    gc_pop();
    return r;
}
static void b_bs_stats(void) { gc_push(GC_PSUPD, bs_site(16, GC_BAWARD, 0, 0x8, 0, "0x46ca2c → 0x42ecf0") - 4u); ps_update(); gc_pop(); }
/* GoBoss2's set-up (aligned to 8): retail gates */
static rmesh_ctx *b_bs2_model(const char *path, int32_t a, int32_t b)
{ const uint32_t v[3] = { A(path), (uint32_t)a, (uint32_t)b }; return (rmesh_ctx *)(uintptr_t)gate_call(0x4e7f80u, bs_site(17, GC_B2SETUP, ~7u, 0x590, 3, "0x472cbc → 0x4e7f80"), 0, v, 3); }
static void b_bs2_model_flags(rmesh_ctx *c) { gate_call(0x4e6870u, bs_site(18, GC_B2SETUP, ~7u, 0x584, 0, "0x472cdd → 0x4e6870"), A(c), NULL, 0); }
static void b_bs2_stats_init(int32_t a, pstats *s) { stats_by_kind(a, s); }   /* 0x472cf9 → 0x446af0: ported, no gates */
static void b_bs2_anim_init(ranim_ctl *c, rmesh_ctx *ctx, uint32_t flags)
{ const uint32_t v[2] = { A(ctx), flags }; gate_call(0x4e8b10u, bs_site(19, GC_B2SETUP, ~7u, 0x58c, 2, "0x472d81 → 0x4e8b10"), A(c), v, 2); }
static int32_t b_bs2_target(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d)
{
    const uint32_t v[6] = { (uint32_t)w, (uint32_t)h, bs_f(a), bs_f(b), bs_f(c), bs_f(d) };
    return (int32_t)gate_call(0x4b9e00u, bs_site(20, GC_B2SETUP, ~7u, 0x59c, 6, "0x472fe1 → 0x4b9e00"), A(m), v, 6);
}

#define U8(a) ((uint8_t *)(uintptr_t)(a))
#define I32P(a) ((int32_t *)(uintptr_t)(a))
#define F32P(a) ((float *)(uintptr_t)(a))
#define U32P(a) ((uint32_t *)(uintptr_t)(a))
/* GoBoss3 (no aligned frames but the set-up's: 8) */
BS_FX(b_bs3_fx_die, 21, GC_B3UPD, 0, 0x68, "0x47811a → 0x429a20")
BS_FX(b_bs3_fx_burst, 22, GC_B3UPD, 0, 0x68, "0x478390 → 0x429a20")
BS_DECAL(b_bs3_decal_rt, 23, GC_B3UPD, 0, 0x4c, "0x478593 → 0x431990")
BS_DECAL(b_bs3_decal, 24, GC_B3UPD, 0, 0x4c, "0x478621 → 0x431990")
BS_FX(b_bs3_fx_idle, 25, GC_B3THINK, 0, 0x78, "0x476acf → 0x429a20")
BS_FX(b_bs3_fx_act2, 25, GC_B3THINK, 0, 0x78, "0x476c63 → 0x429a20")
BS_FX(b_bs3_fx_act3, 25, GC_B3THINK, 0, 0x78, "0x476d6a → 0x429a20")
BS_FX(b_bs3_fx_ring, 26, GC_B3THINK, 0, 0x78, "0x476e76.. → 0x429a20")
BS_FX(b_bs3_fx_pool, 25, GC_B3THINK, 0, 0x78, "0x477507 → 0x429a20")
static void *b_bs3_shot(struct gplayer *o, int32_t b, int32_t kd, float x, float y, float z, float dx, float dy, float dz, float f10, float f11,
                        float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19, float f20, float f21, float f22)
{
    gc_push(GC_XN_PROJ, bs_site(27, GC_B3THINK, 0, 0xa0, 22, "0x477722 → 0x4b1fd0") - 88u - 4u);
    void *r = xx_projectile(o, b, kd, x, y, z, dx, dy, dz, f10, f11, f12, f13, f14, i15, i16, i17, f18, f19, f20, f21, f22);
    gc_pop();
    return r;
}
BS_FX(b_bs3_fx_crack, 28, GC_B3CRACK, 0, 0x68, "0x475fc9 → 0x429a20")
static void b_bs3_anim(ranim_ctl *c, rmesh_ctx *ctx, uint32_t fl)
{ const uint32_t v[2] = { A(ctx), fl }; gate_call(0x4e8b10u, bs_site(29, GC_B3SETUP, ~7u, 0x57c, 2, "0x475aaa → 0x4e8b10"), A(c), v, 2); }
static int32_t b_bs3_target(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d)
{
    const uint32_t v[6] = { (uint32_t)w, (uint32_t)h, bs_f(a), bs_f(b), bs_f(c), bs_f(d) };
    return (int32_t)gate_call(0x4b9e00u, bs_site(30, GC_B3SETUP, ~7u, 0x58c, 6, "0x475d6e → 0x4b9e00"), A(m), v, 6);
}
static void b_bs3_mesh(void *mesh, const char *model, const float *pos, const float *scale, const float *rot, uint32_t flags, int32_t type,
                       int32_t a, const uint8_t *b, const uint8_t *c, const uint8_t *d)
{
    gc_push(GC_DWMESH, bs_site(31, GC_B3FLOOR, 0, 0x70, 10, "0x475eee → 0x48f1c0") - 40u - 4u);
    mesh_setup(mesh, model, pos, scale, rot, flags, type, a, b, c, d);
    gc_pop();
}
static void b_bs3_mirror_free(gxx_mirror *m) { gate_call(0x4b9cc0u, bs_site(32, GC_B3DTOR, 0, 0x28, 0, "0x47585b → 0x4b9cc0"), A(m), NULL, 0); }
static void b_bs3_mirror_free2(gxx_mirror *m) { gate_call(0x4b9cc0u, bs_site(33, GC_B3DTOR, 0, 0x28, 0, "0x475867 → 0x4b9cc0"), A(m), NULL, 0); }
static void b_bs3_ctl_free(ranim_ctl *c) { gate_call(0x4e85a0u, bs_site(34, GC_B3DTOR, 0, 0x28, 0, "0x475883 → 0x4e85a0"), A(c), NULL, 0); }
static void b_bs3_release(void *res, int32_t list) { gc_push(GC_RCREL, bs_site(35, GC_B3DTOR, 0, 0x30, 2, "0x475739.. → 0x4dc450") - 8u - 4u); rc_release(res, list); gc_pop(); }
/* GoBoss1's set-up (aligned to 8) and destructor, GoBoss2's destructor: retail gates */
static void b_bs1_anim_init(ranim_ctl *c, rmesh_ctx *ctx, uint32_t fl)
{ const uint32_t v[2] = { A(ctx), fl }; gate_call(0x4e8b10u, bs_site(37, GC_B1SETUP, ~7u, 0x9ec, 2, "0x472239 → 0x4e8b10"), A(c), v, 2); }
static void b_bs1_anim_init2(ranim_ctl *c, rmesh_ctx *ctx, uint32_t fl)
{ const uint32_t v[2] = { A(ctx), fl }; gate_call(0x4e8b10u, bs_site(38, GC_B1SETUP, ~7u, 0x9ec, 2, "0x472280 → 0x4e8b10"), A(c), v, 2); }
static void b_bs1_rib_init(rfx_ribbon *e, uint32_t n, uint32_t tex, int32_t c)
{ const uint32_t v[3] = { n, tex, (uint32_t)c }; gate_call(0x4bafc0u, bs_site(39, GC_B1SETUP, ~7u, 0x9f0, 3, "0x472880 → 0x4bafc0"), A(e), v, 3); }
static int32_t b_bs1_target(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d)
{
    const uint32_t v[6] = { (uint32_t)w, (uint32_t)h, bs_f(a), bs_f(b), bs_f(c), bs_f(d) };
    return (int32_t)gate_call(0x4b9e00u, bs_site(40, GC_B1SETUP, ~7u, 0x9fc, 6, "0x47290c → 0x4b9e00"), A(m), v, 6);
}
static void b_bs1_release(void *res, int32_t list) { gc_push(GC_RCREL, bs_site(41, GC_B1DTOR, 0, 0x30, 2, "0x46f7a9 / 0x46f7cd → 0x4dc450") - 8u - 4u); rc_release(res, list); gc_pop(); }
static void b_bs1_mirror_free(gxx_mirror *m) { gate_call(0x4b9cc0u, bs_site(42, GC_B1DTOR, 0, 0x28, 0, "0x46f816 → 0x4b9cc0"), A(m), NULL, 0); }
static void b_bs1_mirror_free2(gxx_mirror *m) { gate_call(0x4b9cc0u, bs_site(43, GC_B1DTOR, 0, 0x28, 0, "0x46f822 → 0x4b9cc0"), A(m), NULL, 0); }
static void b_bs1_ctls_free(ranim_ctl *first, uint32_t stride, int32_t n)
{ const uint32_t v[4] = { A(first), stride, (uint32_t)n, 0x46f600u }; gate_call(0x4fb2c2u, bs_site(44, GC_B1DTOR, 0, 0x38, 4, "0x46f847 → 0x4fb2c2"), 0, v, 4); }
static void b_bs2_release(void *res, int32_t list) { gc_push(GC_RCREL, bs_site(45, GC_B2DTOR, 0, 0x30, 2, "0x472b55 → 0x4dc450") - 8u - 4u); rc_release(res, list); gc_pop(); }
static void b_bs2_mirror_free(gxx_mirror *m) { gate_call(0x4b9cc0u, bs_site(46, GC_B2DTOR, 0, 0x28, 0, "0x472b96 → 0x4b9cc0"), A(m), NULL, 0); }
static void b_bs2_mirror_free2(gxx_mirror *m) { gate_call(0x4b9cc0u, bs_site(47, GC_B2DTOR, 0, 0x28, 0, "0x472ba2 → 0x4b9cc0"), A(m), NULL, 0); }
static void b_bs2_ctl_free(ranim_ctl *c) { gate_call(0x4e85a0u, bs_site(48, GC_B2DTOR, 0, 0x28, 0, "0x472bba → 0x4e85a0"), A(c), NULL, 0); }
static void b_bs2_parts_ctl_free(ranim_ctl *c) { rh_fatal("gboss: GoBoss2's member destructor 0x472a90 (its constructor's unwinding) under rhost"); }
static void b_bs3_queue(void *q, const int32_t *d, uint32_t n, void *boss)
{ const uint32_t v[3] = { A(d), n, A(boss) }; gate_call(0x48d520u, bs_site(36, GC_B3CMD, 0, 0xc, 3, "0x495a61 → 0x48d520"), A(q), v, 3); }

/* GoBoss4 (Orjugan; gboss4.c): the update aligns to 64, the set-up to 8 */
#define B4U(name, k, what) BS_FX(name, k, GC_B4UPD, ~0x3fu, 0x2b4, what)
B4U(b_b4_fj0, 50, "0x47b4e6 → 0x429a20") B4U(b_b4_fj1, 50, "0x47b539 → 0x429a20") B4U(b_b4_fj2, 50, "0x47b5c7 → 0x429a20")
B4U(b_b4_fb0, 51, "0x47b82f → 0x429a20") B4U(b_b4_fb1, 51, "0x47ba30 → 0x429a20")
B4U(b_b4_fs0, 52, "0x47b1f6 → 0x429a20") B4U(b_b4_fs1, 52, "0x47b2fd → 0x429a20")
B4U(b_b4_fw0, 53, "0x47bb95 → 0x429a20") B4U(b_b4_fw1, 53, "0x47bc56 → 0x429a20")
B4U(b_b4_ff0, 54, "0x47be1a → 0x429a20") B4U(b_b4_ff1, 54, "0x47bf03 → 0x429a20") B4U(b_b4_ff2, 54, "0x47bfec → 0x429a20")
B4U(b_b4_ff3, 54, "0x47c0d5 → 0x429a20") B4U(b_b4_ff4, 54, "0x47c1be → 0x429a20")
B4U(b_b4_fk0, 55, "0x47c76e → 0x429a20") B4U(b_b4_fk1, 55, "0x47d147 → 0x429a20")
B4U(b_b4_fp0, 56, "0x47cc37 → 0x429a20") B4U(b_b4_fp1, 56, "0x47d60c → 0x429a20")
#undef B4U
BS_FX(b_b4_fist, 57, GC_B4THINK, 0, 0x90, "0x479eca → 0x429a20") BS_FX(b_b4_fdie, 57, GC_B4THINK, 0, 0x90, "0x47a3c3 → 0x429a20")
BS_FX(b_b4_fburst, 57, GC_B4THINK, 0, 0x90, "0x47a744 → 0x429a20") BS_FX(b_b4_fburst2, 57, GC_B4THINK, 0, 0x90, "0x47aaf2 → 0x429a20")
static void b_b4_xx28(gxx *x, const bs4_xx28 *r) { const uint32_t v[1] = { A(r) }; gate_call(0x4a2600u, bs_site(58, GC_B4UPD, ~0x3fu, 0x288, 1, "0x47b69b.. → 0x4a2600"), A(x), v, 1); }
static struct gplayer *b4_spawn(uint32_t sp, int32_t kind, uint32_t x, uint32_t y, uint32_t z, int32_t deg, uint32_t lv)
{ gc_push(GC_SPAWN, sp - 0x18u - 4u); gplayer *r = actor_spawn(kind, x, y, z, deg, lv); gc_pop(); return r; }
static struct gplayer *b_b4_sum(int32_t kind, uint32_t x, uint32_t y, uint32_t z, int32_t deg, uint32_t lv)
{ return b4_spawn(bs_site(59, GC_B4SUM, 0, 0x28, 6, "0x479107.. → 0x453bf0"), kind, x, y, z, deg, lv); }
static struct gplayer *b_b4_guard(int32_t kind, uint32_t x, uint32_t y, uint32_t z, int32_t deg, uint32_t lv)
{ return b4_spawn(bs_site(60, GC_B4GUARD, 0, 0x18, 6, "0x478732 → 0x453bf0"), kind, x, y, z, deg, lv); }
static void *b_b4_rock(struct gplayer *o, int32_t b, int32_t kd, float x, float y, float z, float dx, float dy, float dz, float f10, float f11,
                       float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19, float f20, float f21, float f22)
{
    gc_push(GC_XN_PROJ, bs_site(61, GC_B4ROCKS, 0, 0x8c, 22, "0x4795a3 → 0x4b1fd0") - 88u - 4u);
    void *r = xx_projectile(o, b, kd, x, y, z, dx, dy, dz, f10, f11, f12, f13, f14, i15, i16, i17, f18, f19, f20, f21, f22);
    gc_pop();
    return r;
}
static void b_b4_anim(ranim_ctl *c, rmesh_ctx *ctx, uint32_t fl)
{ const uint32_t v[2] = { A(ctx), fl }; gate_call(0x4e8b10u, bs_site(62, GC_B4SETUP, ~7u, 0x594, 2, "0x478b31 → 0x4e8b10"), A(c), v, 2); }
static int32_t b4_target(uint32_t sp, gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d)
{ const uint32_t v[6] = { (uint32_t)w, (uint32_t)h, bs_f(a), bs_f(b), bs_f(c), bs_f(d) }; return (int32_t)gate_call(0x4b9e00u, sp, A(m), v, 6); }
static int32_t b_b4_target(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d)
{ return b4_target(bs_site(63, GC_B4SETUP, ~7u, 0x5a4, 6, "0x478e31 → 0x4b9e00"), m, w, h, a, b, c, d); }
static int32_t b_b4_target2(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d)
{ return b4_target(bs_site(64, GC_B4TEXR, 0, 0x1c, 6, "0x4787f7 → 0x4b9e00"), m, w, h, a, b, c, d); }
/* 0x478766 → 0x4b9cc0 (a tail jump): the ported release itself (src/gres.c mirror_release), as the other bosses' lost hooks
 * (rh_gdevice.inc) — a gate here needs GC_B4LOST on top, which the port's own device-lost pass 0x430370 (gdevice.c tex_lost →
 * boss4_tex_lost, port to port) never pushes: boss-rush-lost f26001 (Orjugan's fight) "outside its function (context 422)" */
static void b_b4_lost(gxx_mirror *m) { g_bs[65]++; mirror_release(m); }
static void b_b4_release(void *res, int32_t list) { gc_push(GC_RCREL, bs_site(66, GC_B4DTOR, 0, 0x30, 2, "0x4788e6 → 0x4dc450") - 8u - 4u); rc_release(res, list); gc_pop(); }
static void b_b4_mfree(gxx_mirror *m) { gate_call(0x4b9cc0u, bs_site(67, GC_B4DTOR, 0, 0x28, 0, "0x47898c → 0x4b9cc0"), A(m), NULL, 0); }
static void b_b4_mfree2(gxx_mirror *m) { gate_call(0x4b9cc0u, bs_site(68, GC_B4DTOR, 0, 0x28, 0, "0x478998 → 0x4b9cc0"), A(m), NULL, 0); }
static void b_b4_ctls(ranim_ctl *first, uint32_t stride, int32_t n)
{ const uint32_t v[4] = { A(first), stride, (uint32_t)n, 0x46f600u }; gate_call(0x4fb2c2u, bs_site(69, GC_B4DTOR, 0, 0x38, 4, "0x4789c1 → 0x4fb2c2"), 0, v, 4); }
static void b_b4_pctls(ranim_ctl *first, uint32_t stride, int32_t n) { rh_fatal("gboss: GoBoss4's members' destructor 0x478810 (its constructor's unwinding) under rhost"); }
static void b_b4_queue(void *q, const int32_t *d, uint32_t n, void *boss)
{ const uint32_t v[3] = { A(d), n, A(boss) }; gate_call(0x48d520u, bs_site(70, GC_B4CMD, 0, 0xc, 3, "0x495aa1 → 0x48d520"), A(q), v, 3); }
/* 0x47c252 / 0x47ccb8 → 0x44fea0: the ported boost_add, its own gates (0x45004c) under GC_BOOST at its retail entry */
static void b_b4_boost(float v, int32_t sc) { gc_push(GC_BOOST, bs_site(71, GC_B4UPD, ~0x3fu, 0x28c, 0, "0x47c252 → 0x44fea0") - 4u); boost_add(v, sc); gc_pop(); }
static void gboss4_bind(void)
{
    g_bs4.paused = (__typeof__(g_bs4.paused))(uintptr_t)0x577d07u;
    g_bs4.whole = (__typeof__(g_bs4.whole))(uintptr_t)0x578c01u;
    g_bs4.follow = (__typeof__(g_bs4.follow))(uintptr_t)0x578c00u;
    g_bs4.no_exit = (__typeof__(g_bs4.no_exit))(uintptr_t)0x577d05u;
    g_bs4.players = (__typeof__(g_bs4.players))(uintptr_t)0x578a80u;
    g_bs4.hud = (__typeof__(g_bs4.hud))(uintptr_t)0x567788u;
    g_bs4.ta_run = (__typeof__(g_bs4.ta_run))(uintptr_t)0x579cf4u;
    g_bs4.ta_on = (__typeof__(g_bs4.ta_on))(uintptr_t)0x579cf0u;
    g_bs4.boss_on = (__typeof__(g_bs4.boss_on))(uintptr_t)0x579c5cu;
    g_bs4.won = (__typeof__(g_bs4.won))(uintptr_t)0x579e4cu;
    g_bs4.shake_amp = (__typeof__(g_bs4.shake_amp))(uintptr_t)0x579960u;
    g_bs4.shake_n = (__typeof__(g_bs4.shake_n))(uintptr_t)0x579978u;
    g_bs4.cam_mode = (__typeof__(g_bs4.cam_mode))(uintptr_t)0x5797b0u;
    g_bs4.cam_rate = (__typeof__(g_bs4.cam_rate))(uintptr_t)0x5797b4u;
    g_bs4.blur = (__typeof__(g_bs4.blur))(uintptr_t)0x579950u;
    g_bs4.blur_rate = (__typeof__(g_bs4.blur_rate))(uintptr_t)0x579954u;
    g_bs4.flash = (__typeof__(g_bs4.flash))(uintptr_t)0x579628u;
    g_bs4.light = (__typeof__(g_bs4.light))(uintptr_t)0x57a1a4u;
    g_bs4.seq = (__typeof__(g_bs4.seq))(uintptr_t)0x5a129cu;
    g_bs4.guard_ai = (__typeof__(g_bs4.guard_ai))(uintptr_t)0x5a12b8u;
    g_bs4.fist_at = (__typeof__(g_bs4.fist_at))(uintptr_t)0x5a12acu;
    g_bs4.die_sc = (__typeof__(g_bs4.die_sc))(uintptr_t)0x5a12a0u;
    g_bs4.guard = (__typeof__(g_bs4.guard))(uintptr_t)0x5a12f8u;
    g_bs4.joint_sc = (__typeof__(g_bs4.joint_sc))(uintptr_t)0x5a12ecu;
    g_bs4.joint_sc2 = (__typeof__(g_bs4.joint_sc2))(uintptr_t)0x5a12e0u;
    g_bs4.fade_at = (__typeof__(g_bs4.fade_at))(uintptr_t)0x5a12d4u;
    g_bs4.fade_sc = (__typeof__(g_bs4.fade_sc))(uintptr_t)0x5a12c8u;
    g_bs4.down = (__typeof__(g_bs4.down))(uintptr_t)0x5a12bcu;
    g_bs4.mirror_tex = (__typeof__(g_bs4.mirror_tex))(uintptr_t)0x5e6190u;
    g_bs4.load_code = (__typeof__(g_bs4.load_code))(uintptr_t)0x5e64ccu;
    g_bs4.up = (__typeof__(g_bs4.up))(uintptr_t)0x569a88u;
    g_bs4.probe_dn = (__typeof__(g_bs4.probe_dn))(uintptr_t)0x5677ccu;
    g_bs4.probe_up = (__typeof__(g_bs4.probe_up))(uintptr_t)0x5677d8u;
    g_bs4.sweep_sc = (__typeof__(g_bs4.sweep_sc))(uintptr_t)0x567f48u;
    g_bs4.sum_at = (__typeof__(g_bs4.sum_at))(uintptr_t)0x567f58u;
    g_bs4.vt = (__typeof__(g_bs4.vt))(uintptr_t)0x532390u;
    g_bs4.models = (__typeof__(g_bs4.models))(uintptr_t)0x5323ccu;
    g_bs4.sounds = (__typeof__(g_bs4.sounds))(uintptr_t)0x53239cu;
    g_bs4.spot_vol = (__typeof__(g_bs4.spot_vol))(uintptr_t)0x5324fcu;
    g_bs4.keys_r = (__typeof__(g_bs4.keys_r))(uintptr_t)0x5324e0u;
    g_bs4.keys_l = (__typeof__(g_bs4.keys_l))(uintptr_t)0x5324ccu;
    g_bs4.nodes = (__typeof__(g_bs4.nodes))(uintptr_t)0x532488u;    g_bs4.draw_cb = (__typeof__(g_bs4.draw_cb))(uintptr_t)0x478ee0u;

    g_bs4_calls = (bs4_calls){ { b_b4_fj0, b_b4_fj1, b_b4_fj2 }, { b_b4_fb0, b_b4_fb1 }, { b_b4_fs0, b_b4_fs1 }, { b_b4_fw0, b_b4_fw1 },
                               { b_b4_ff0, b_b4_ff1, b_b4_ff2, b_b4_ff3, b_b4_ff4 }, { b_b4_fk0, b_b4_fk1 }, { b_b4_fp0, b_b4_fp1 },
                               { b_b4_xx28, b_b4_xx28, b_b4_xx28 }, b_b4_fist, b_b4_fdie, b_b4_fburst, b_b4_fburst2,
                               b_b4_sum, { b_b4_sum, b_b4_sum }, { b_b4_sum, b_b4_sum }, b_b4_sum, b_b4_guard, b_b4_rock,
                               b_b4_anim, b_b4_target, b_b4_target2, b_b4_lost, b_b4_release, b_b4_mfree, b_b4_mfree2, b_b4_ctls,
                               b_b4_pctls, b_b4_queue, { b_b4_boost, b_b4_boost } };
}

#include "rh_gboss5.inc"

static void gboss_bind(void)
{
    g_bs3.paused = (__typeof__(g_bs3.paused))(uintptr_t)0x577d07u;
    g_bs3.whole = (__typeof__(g_bs3.whole))(uintptr_t)0x578c01u;
    g_bs3.follow = (__typeof__(g_bs3.follow))(uintptr_t)0x578c00u;
    g_bs3.players = (__typeof__(g_bs3.players))(uintptr_t)0x578a80u;
    g_bs3.hud = (__typeof__(g_bs3.hud))(uintptr_t)0x567788u;
    g_bs3.ta_run = (__typeof__(g_bs3.ta_run))(uintptr_t)0x579cf4u;
    g_bs3.won = (__typeof__(g_bs3.won))(uintptr_t)0x579e18u;
    g_bs3.boss_on = (__typeof__(g_bs3.boss_on))(uintptr_t)0x579c5cu;
    g_bs3.shake_amp = (__typeof__(g_bs3.shake_amp))(uintptr_t)0x579960u;
    g_bs3.shake_n = (__typeof__(g_bs3.shake_n))(uintptr_t)0x579978u;
    g_bs3.seq = (__typeof__(g_bs3.seq))(uintptr_t)0x5a1270u;
    g_bs3.guard = (__typeof__(g_bs3.guard))(uintptr_t)0x5a1298u;
    g_bs3.att_idle = (__typeof__(g_bs3.att_idle))(uintptr_t)0x5a128cu;
    g_bs3.att_act2 = (__typeof__(g_bs3.att_act2))(uintptr_t)0x5a1280u;
    g_bs3.att_act3 = (__typeof__(g_bs3.att_act3))(uintptr_t)0x5a1274u;
    g_bs3.tiles = (__typeof__(g_bs3.tiles))(uintptr_t)0x5a0b00u;
    g_bs3.env_tex = (__typeof__(g_bs3.env_tex))(uintptr_t)0x5e2788u;
    g_bs3.env_def = (__typeof__(g_bs3.env_def))(uintptr_t)0x5780fcu;
    g_bs3.mirror_tex = (__typeof__(g_bs3.mirror_tex))(uintptr_t)0x5e6190u;
    g_bs3.load_code = (__typeof__(g_bs3.load_code))(uintptr_t)0x5e64ccu;
    g_bs3.up = (__typeof__(g_bs3.up))(uintptr_t)0x569a88u;
    g_bs3.fwd = (__typeof__(g_bs3.fwd))(uintptr_t)0x569aacu;
    g_bs3.vt = (__typeof__(g_bs3.vt))(uintptr_t)0x53226cu;
    g_bs3.kinds = (__typeof__(g_bs3.kinds))(uintptr_t)0x531ad0u;
    g_bs3.aim = (__typeof__(g_bs3.aim))(uintptr_t)0x531e88u;
    g_bs3.ring = (__typeof__(g_bs3.ring))(uintptr_t)0x53231cu;
    g_bs3.ring_dmg = (__typeof__(g_bs3.ring_dmg))(uintptr_t)0x532308u;
    g_bs3.spot_vol = (__typeof__(g_bs3.spot_vol))(uintptr_t)0x532364u;
    g_bs3.spot_of = (__typeof__(g_bs3.spot_of))(uintptr_t)0x532384u;
    g_bs3.tile_models = (__typeof__(g_bs3.tile_models))(uintptr_t)0x567f0cu;
    g_bs3.sounds = (__typeof__(g_bs3.sounds))(uintptr_t)0x532278u;
    g_bs3.draw_cb = (__typeof__(g_bs3.draw_cb))(uintptr_t)0x476610u;
    gboss4_bind();
    gboss5_bind();
    g_bs3_calls = (bs3_calls){ b_bs3_fx_die, b_bs3_fx_burst, b_bs3_decal_rt, b_bs3_decal, b_bs3_fx_idle, b_bs3_fx_act2, b_bs3_fx_act3,
                               { b_bs3_fx_ring, b_bs3_fx_ring, b_bs3_fx_ring, b_bs3_fx_ring, b_bs3_fx_ring, b_bs3_fx_ring, b_bs3_fx_ring, b_bs3_fx_ring,
                                 b_bs3_fx_ring, b_bs3_fx_ring, b_bs3_fx_ring, b_bs3_fx_ring },
                               b_bs3_fx_pool, b_bs3_shot, b_bs3_fx_crack, b_bs3_anim, b_bs3_target, b_bs3_mesh, b_bs3_mirror_free,
                               b_bs3_mirror_free2, b_bs3_ctl_free, b_bs3_queue, b_bs3_release };
    g_bs1 = (bs1_refs){ U8(0x577d07u), U8(0x578c01u), U8(0x578c00u), (gplayer *const *)(uintptr_t)0x578a80u, I32P(0x579cdcu), I32P(0x579c5cu),
                        I32P(0x579cf0u), I32P(0x579cf4u), I32P(0x579d60u), F32P(0x579964u), I32P(0x579978u), U32P(0x5a0ae8u), U32P(0x5b8fa8u),
                        (const uint8_t *const *)(uintptr_t)0x578a98u, (const gestat_curve *)(uintptr_t)0x578ac0u, F32P(0x569a88u),
                        (void (*)(drawrec *, uint32_t))(uintptr_t)0x46f900u, (void (*)(drawrec *, uint32_t))(uintptr_t)0x46fa20u,
                        (void (*)(drawrec *, uint32_t))(uintptr_t)0x4bb280u,
                        (const gobj_vt *)(uintptr_t)0x5316a4u, U32P(0x5e6190u), (const int32_t *)(uintptr_t)0x5e64ccu, F32P(0x57a1a4u),
                        U32P(0x5a0ae4u), (const char *const *)(uintptr_t)0x5318a0u, (const uint16_t *)(uintptr_t)0x531820u };
    g_bs2 = (bs2_refs){ U8(0x577d07u), U8(0x578c01u), U8(0x578c00u), (struct gplayer *const *)(uintptr_t)0x578a80u, (struct rhud *)(uintptr_t)0x567788u,
                        I32P(0x579cf4u), I32P(0x579dfcu), I32P(0x579c5cu), I32P(0x579cf0u), I32P(0x579c2cu), F32P(0x579960u), I32P(0x579978u),
                        F32P(0x579950u), F32P(0x579954u), U32P(0x5e6190u), I32P(0x5e64ccu), F32P(0x57a1a4u), U32P(0x5a0afcu), F32P(0x5a0af0u),
                        U32P(0x5b9148u), F32P(0x5b9130u), F32P(0x5b913cu), F32P(0x569a88u), F32P(0x569aacu), U32P(0x567ee0u),
                        (const uint16_t *)(uintptr_t)0x531a34u, (const char *const *)(uintptr_t)0x531994u, (const uint16_t *)(uintptr_t)0x531960u,
                        (void (*)(drawrec *, uint32_t))(uintptr_t)0x473090u, U32P(0x5a0aecu), (const gobj_vt *)(uintptr_t)0x531954u };
    g_bs1_calls = (bs1_calls){ crt_ci_pow, b_bs1_debris, b_bs1_dust, b_bs1_decal_refl, b_bs1_decal_l, b_bs1_decal_r, b_bs1_anim_init,
                               b_bs1_anim_init2, b_bs1_rib_init, b_bs1_target, b_bs1_release, b_bs1_mirror_free, b_bs1_mirror_free2,
                               b_bs1_ctls_free };
    g_bs2_calls = (bs2_calls){ b_bs2_fx_script, b_bs2_fx_land, b_bs2_fx_land78, b_bs2_fx_spray, b_bs2_fx_burst, b_bs2_shot_slam,
                               b_bs2_shot_slam78, b_bs2_shot_fan, b_bs2_shot_spray, b_bs2_decal, b_bs_exp, b_bs_stats, b_bs2_model,
                               b_bs2_model_flags, b_bs2_stats_init, b_bs2_anim_init, b_bs2_target, b_bs2_release, b_bs2_mirror_free,
                               b_bs2_mirror_free2, b_bs2_ctl_free, b_bs2_parts_ctl_free };
}

/* the hooks (replace; entry hooks: the virtual updates' gates, the script's set-up call, other bosses' calls) */
static long g_bsh[H_BS_LAST - H_BS_FIRST + 1];
#define P(i) ((void *)(uintptr_t)f->a[i])
#define I(i) ((int32_t)f->a[i])
static float bs_af(uint32_t b) { float x; memcpy(&x, &b, 4); return x; }
static void rep_bs(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    g_bsh[f->h - &H[H_BS_FIRST]]++;
    if (rep_bs5(f)) return;
    switch (f->h - H) {
    case H_BS_B1UPD: gc_push(GC_B1UPD, f->esp); boss1_update(o); gc_pop(); break;
    case H_BS_B1THINK: gc_push(GC_B1THINK, f->esp); boss1_think(o); gc_pop(); break;
    case H_BS_STATS: stats_by_kind(I(0), P(1)); break;
    case H_BS_KSCALE: f->r_st0 = stat_k_scale(bs_af(f->a[0]), bs_af(f->a[1])); break;
    case H_BS_SPIN: xx_spin_setup(o, P(0)); break;
    case H_BS_RSHIFT: ribbon_shift(o); break;
    case H_BS_RHEAD: ribbon_head(o, P(0), P(1), P(2)); break;
    case H_BS_RCENTER: f->r_eax = A(ribbon_center(o, P(0))); break;
    case H_BS_COLL: f->r_eax = A(boss1_coll(o, I(0))); break;
    case H_BS_NODE: f->r_eax = A(model_node_world(o, P(0))); break;
    case H_BS_B2UPD: gc_push(GC_B2UPD, f->esp); boss2_update(o); gc_pop(); break;
    case H_BS_B2PICK: boss2_pick_target(o); break;
    case H_BS_B2SETUP: gc_push(GC_B2SETUP, f->esp); boss2_setup(o); gc_pop(); break;
    case H_BS_BLUR: blur_centre_at(P(0)); break;
    case H_BS_FSIN: f->r_st0 = (double)boss2_fsin(bs_af(f->a[0])); break;
    case H_BS_FCOS: f->r_st0 = (double)boss2_fcos(bs_af(f->a[0])); break;
    case H_BS_B3TX: f->r_st0 = boss3_tile_x((int32_t)f->a[0]); break;
    case H_BS_B3TZ: f->r_st0 = boss3_tile_z((int32_t)f->a[0]); break;
    case H_BS_B3UPD: gc_push(GC_B3UPD, f->esp); boss3_update(o); gc_pop(); break;
    case H_BS_B3THINK: gc_push(GC_B3THINK, f->esp); boss3_think(o); gc_pop(); break;
    case H_BS_B3NEXT: boss3_next(o); break;
    case H_BS_B3AIM: f->r_eax = (uint32_t)boss3_aim(o); break;
    case H_BS_B3CRACK: gc_push(GC_B3CRACK, f->esp); boss3_crack(o); gc_pop(); break;
    case H_BS_B3FLOOR: gc_push(GC_B3FLOOR, f->esp); boss3_floor(); gc_pop(); break;
    case H_BS_B3SETUP: gc_push(GC_B3SETUP, f->esp); boss3_setup(o); gc_pop(); break;
    case H_BS_B3NEW: f->r_eax = A(boss3_new(o)); break;
    case H_BS_B3DTOR: gc_push(GC_B3DTOR, f->esp); boss3_dtor(o); gc_pop(); break;
    case H_BS_B3DEL: gc_push(GC_B3DEL, f->esp); f->r_eax = A(boss3_delete((gobj *)o, (int32_t)f->a[0])); gc_pop(); break;
    case H_BS_B3CMD: gc_push(GC_B3CMD, f->esp); boss3_cmd(o, (const int32_t *)(uintptr_t)f->a[0], f->a[1]); gc_pop(); break;
    case H_BS_B4UPD: gc_push(GC_B4UPD, f->esp); boss4_update(o); gc_pop(); break;
    case H_BS_B4THINK: gc_push(GC_B4THINK, f->esp); boss4_think(o); gc_pop(); break;
    case H_BS_B4SUMS: gc_push(GC_B4SUM, f->esp); boss4_summons(o); gc_pop(); break;
    case H_BS_B4SUM: f->r_eax = (uint32_t)boss4_summon(o, I(0)); break;
    case H_BS_B4ROCKS: gc_push(GC_B4ROCKS, f->esp); boss4_rocks(o, f->a[0]); gc_pop(); break;
    case H_BS_B4GUARD: gc_push(GC_B4GUARD, f->esp); f->r_eax = A(boss4_guard(f->a[0], f->a[1], f->a[2], I(3))); gc_pop(); break;
    case H_BS_B4DRAW: boss4_draw(P(0), P(1)); break;
    case H_BS_B3DRAW: boss3_draw(P(0), P(1)); break;
    case H_BS_B4SETUP: gc_push(GC_B4SETUP, f->esp); boss4_setup(o); gc_pop(); break;
    case H_BS_B4NEW: f->r_eax = A(boss4_new(o)); break;
    case H_BS_B4DTOR: gc_push(GC_B4DTOR, f->esp); boss4_dtor(o); gc_pop(); break;
    case H_BS_B4DEL: gc_push(GC_B4DEL, f->esp); f->r_eax = A(boss4_delete((gobj *)o, I(0))); gc_pop(); break;
    case H_BS_B4LOST: gc_push(GC_B4LOST, f->esp); boss4_tex_lost(o); gc_pop(); break;
    case H_BS_B4TEXR: gc_push(GC_B4TEXR, f->esp); f->r_eax = (uint32_t)boss4_tex_reset(o); gc_pop(); break;
    case H_BS_B4CMD: gc_push(GC_B4CMD, f->esp); boss4_cmd(o, (const int32_t *)(uintptr_t)f->a[0], f->a[1]); gc_pop(); break;
    case H_BS_AWARD: gc_push(GC_BAWARD, f->esp); boss_award(P(0)); gc_pop(); break;
    case H_BS_B1NEW: f->r_eax = A(boss1_new(o)); break;
    case H_BS_B1SETUP: gc_push(GC_B1SETUP, f->esp); boss1_setup(o); gc_pop(); break;
    case H_BS_B1DTOR: gc_push(GC_B1DTOR, f->esp); boss1_dtor(o); gc_pop(); break;
    case H_BS_B1DEL: gc_push(GC_B1DEL, f->esp); f->r_eax = A(boss1_delete((gobj *)o, (int32_t)f->a[0])); gc_pop(); break;
    case H_BS_B2NEW: f->r_eax = A(boss2_new(o)); break;
    case H_BS_B2DTOR: gc_push(GC_B2DTOR, f->esp); boss2_dtor(o); gc_pop(); break;
    case H_BS_B2DEL: gc_push(GC_B2DEL, f->esp); f->r_eax = A(boss2_delete((gobj *)o, (int32_t)f->a[0])); gc_pop(); break;
    default: mirror_pass(o, P(0), P(1), bs_af(f->a[2]), I(3), P(4)); break;
    }
}
#undef P
#undef I
static void gboss_note(void)
{
    if (H[H_BS_FIRST].mode != 2) return;
    rh_log("hook-note bosses: retail-entered:");
    for (int i = 0; i <= H_BS_LAST - H_BS_FIRST; i++) if (g_bsh[i]) rh_log(" %s %ld;", H[H_BS_FIRST + i].name, g_bsh[i]);
    rh_log("\nhook-note bosses' gated calls:");
    for (int i = 0; i < (int)(sizeof g_bs / sizeof g_bs[0]); i++) if (g_bs[i]) rh_log(" [%d] %ld;", i, g_bs[i]);
    rh_log("\n");
}
