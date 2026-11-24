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

static const struct { int kind, parent; uint32_t depth, mask; } BS_PARENT[] = {
    { GC_B1THINK, GC_B1UPD, 0xcc, 0 },     /* 0x470115 */
    { GC_BAWARD, GC_B1THINK, 0x20, 0 },    /* 0x46fea0 */
    { GC_BAWARD, GC_B2UPD, 0x134, ~15u },  /* 0x473e61 */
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
static long g_bs[32];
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
static void gboss_bind(void)
{
    g_bs1 = (bs1_refs){ U8(0x577d07u), U8(0x578c01u), U8(0x578c00u), (gplayer *const *)(uintptr_t)0x578a80u, I32P(0x579cdcu), I32P(0x579c5cu),
                        I32P(0x579cf0u), I32P(0x579cf4u), I32P(0x579d60u), F32P(0x579964u), I32P(0x579978u), U32P(0x5a0ae8u), U32P(0x5b8fa8u),
                        (const uint8_t *const *)(uintptr_t)0x578a98u, (const gestat_curve *)(uintptr_t)0x578ac0u, F32P(0x569a88u),
                        (void (*)(drawrec *, uint32_t))(uintptr_t)0x46f900u, (void (*)(drawrec *, uint32_t))(uintptr_t)0x46fa20u,
                        (void (*)(drawrec *, uint32_t))(uintptr_t)0x4bb280u };
    g_bs2 = (bs2_refs){ U8(0x577d07u), U8(0x578c01u), U8(0x578c00u), (struct gplayer *const *)(uintptr_t)0x578a80u, (struct rhud *)(uintptr_t)0x567788u,
                        I32P(0x579cf4u), I32P(0x579dfcu), I32P(0x579c5cu), I32P(0x579cf0u), I32P(0x579c2cu), F32P(0x579960u), I32P(0x579978u),
                        F32P(0x579950u), F32P(0x579954u), U32P(0x5e6190u), I32P(0x5e64ccu), F32P(0x57a1a4u), U32P(0x5a0afcu), F32P(0x5a0af0u),
                        U32P(0x5b9148u), F32P(0x5b9130u), F32P(0x5b913cu), F32P(0x569a88u), F32P(0x569aacu), U32P(0x567ee0u),
                        (const uint16_t *)(uintptr_t)0x531a34u, (const char *const *)(uintptr_t)0x531994u, (const uint16_t *)(uintptr_t)0x531960u,
                        (void (*)(drawrec *, uint32_t))(uintptr_t)0x473090u };
    g_bs1_calls = (bs1_calls){ crt_ci_pow, b_bs1_debris, b_bs1_dust, b_bs1_decal_refl, b_bs1_decal_l, b_bs1_decal_r };
    g_bs2_calls = (bs2_calls){ b_bs2_fx_script, b_bs2_fx_land, b_bs2_fx_land78, b_bs2_fx_spray, b_bs2_fx_burst, b_bs2_shot_slam,
                               b_bs2_shot_slam78, b_bs2_shot_fan, b_bs2_shot_spray, b_bs2_decal, b_bs_exp, b_bs_stats, b_bs2_model,
                               b_bs2_model_flags, b_bs2_stats_init, b_bs2_anim_init, b_bs2_target };
}

/* the hooks (replace; entry hooks: the virtual updates' gates, the script's set-up call, other bosses' calls) */
static long g_bsh[24];
#define P(i) ((void *)(uintptr_t)f->a[i])
#define I(i) ((int32_t)f->a[i])
static float bs_af(uint32_t b) { float x; memcpy(&x, &b, 4); return x; }
static void rep_bs(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    g_bsh[f->h - &H[H_BS_FIRST]]++;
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
    case H_BS_AWARD: gc_push(GC_BAWARD, f->esp); boss_award(P(0)); gc_pop(); break;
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
    for (int i = 0; i < 21; i++) if (g_bs[i]) rh_log(" [%d] %ld;", i, g_bs[i]);
    rh_log("\n");
}
