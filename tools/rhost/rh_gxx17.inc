/* rh_gxx17.inc — included by rh_hooks.c after rh_gxx3.inc: src/gxx17.c's GoXx sub 17 (the projectile, 0x4b2150) and its
 * helpers 0x4b1ea0 / 0x4aa610 / 0x4a2650 / 0x420050 (their only caller the port, or unrun callers: no hook rows). Every
 * callee is ported: no retail gates, no scrub-before sites. The context GC_XX17 is the update's entry ESP; its frame (push
 * ebp; and esp, ~0Fh; SEH (3 pushes); sub esp, 4D8h; ebx esi edi; the EH cookie) puts every call site at the body ESP
 * B = ((entry − 4) & ~0xF) − 0x4F4 (checked: no deferred argument pops at the gated sites) — a callee's entry is B − 4 ×
 * its arguments − 4:
 *   fx_spawn (12): fx_spawn_at(B) (GC_FXNEW at B − 0x34) — 0x4b2f18 0x4b33ea 0x4b54c9 0x4b6142 0x4b62b7 0x4b698e 0x4b6fb7;
 *   hit_object (3): GC_HITO at B − 0x10 — 0x4b3938 0x4b42ac;  actor_spawn (6): GC_SPAWN at B − 0x1C — 0x4b3867 0x4b4178;
 *   ps_update: GC_PSUPD at B − 4 — 0x4b5a04;  xx_projectile (22): GC_XN_PROJ at B − 0x5C — 0x4b5f18;
 *   dmg_number (3): GC_DMG at B − 0x10 — 0x4b588a 0x4b59db;  shadow_put (8): GC_SHADOW at B − 0x24 — 0x4b70f5;
 *   xx_floor_setup, inside 0x4aa610 (5 arguments: its entry B − 0x18; SEH, sub esp, 30h, esi, the cookie; its call site
 *   0x4aa6ef with the argument pushed: the callee's entry 0x4C below) — GC_XN_FLOOR at B − 0x64.
 * The rest (gs_play / gs_play_at, hp_add / hp_hud, xx_dust, the ripples, the casts, aim_turn / mat_aim, particle_find, the
 * pool, xx_new, rand_ring_xz, vec helpers, D3DX) run without a context. */
#include "gxx17.h"
static long g_x17[40];                    /* the gated callees' calls: [24] floor, [25] shadow, [26..32] the effects, [33] [34]
                                           * hits, [35] [36] spawns, [37] stats, [38] shots, [39] numbers */
static uint32_t x17_body(int k, const char *what)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_XX17)
        rh_fatal("gates: %s outside sub 17's update (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_x17[k]++;
    return ((g_gc_esp[g_gc_n - 1] - 4u) & ~15u) - 0x4f4u;
}
static uint32_t x17_f(float x) { uint32_t b; memcpy(&b, &x, 4); return b; }
static void *x17_fx(int k, int32_t id, const float *at, const float *rot, const float *scale, int32_t b, int32_t c, const void *stats,
                    float d, float e, int32_t f, int32_t g, int32_t h)
{
    const uint32_t v[12] = { (uint32_t)id, A(at), A(rot), A(scale), (uint32_t)b, (uint32_t)c, A(stats), x17_f(d), x17_f(e),
                             (uint32_t)f, (uint32_t)g, (uint32_t)h };
    return (void *)(uintptr_t)fx_spawn_at(x17_body(k, "a projectile effect"), v);
}
#define X17_FX(name, k) \
    static void *name(int32_t id, const float *at, const float *rot, const float *scale, int32_t b, int32_t c, const void *stats, \
                      float d, float e, int32_t f, int32_t g, int32_t h) \
    { return x17_fx(k, id, at, rot, scale, b, c, stats, d, e, f, g, h); }
X17_FX(b_x17_fx_land, 26)
X17_FX(b_x17_fx_bomb, 27)
X17_FX(b_x17_fx_crack, 28)
X17_FX(b_x17_fx_splash, 29)
X17_FX(b_x17_fx_burst, 30)
X17_FX(b_x17_fx_pop, 31)
X17_FX(b_x17_fx_trail, 32)
static int32_t x17_hit(int k, ghit_src *a, ghit_tgt *t, int32_t exact)
{
    gc_push(GC_HITO, x17_body(k, "the bomb's hit test") - 0x10u);
    const int32_t r = hit_object(a, t, exact);
    gc_pop();
    return r;
}
static int32_t b_x17_hit7(ghit_src *a, ghit_tgt *t, int32_t exact) { return x17_hit(33, a, t, exact); }   /* 0x4b3938 */
static int32_t b_x17_hit8(ghit_src *a, ghit_tgt *t, int32_t exact) { return x17_hit(34, a, t, exact); }   /* 0x4b42ac */
static gplayer *x17_spawn(int k, int32_t kind, uint32_t x, uint32_t y, uint32_t z, int32_t deg, uint32_t lv)
{
    gc_push(GC_SPAWN, x17_body(k, "the bomb's actor") - 0x1cu);
    gplayer *r = actor_spawn(kind, x, y, z, deg, lv);
    gc_pop();
    return r;
}
static gplayer *b_x17_spawn7(int32_t kind, uint32_t x, uint32_t y, uint32_t z, int32_t deg, uint32_t lv) { return x17_spawn(35, kind, x, y, z, deg, lv); }
static gplayer *b_x17_spawn8(int32_t kind, uint32_t x, uint32_t y, uint32_t z, int32_t deg, uint32_t lv) { return x17_spawn(36, kind, x, y, z, deg, lv); }
static void b_x17_stats(void) { gc_push(GC_PSUPD, x17_body(37, "the heal's stats update") - 4u); ps_update(); gc_pop(); }   /* 0x4b5a04 */
static void *b_x17_shot(gplayer *o, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz, float f10, float f11,
                        float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19, float f20, float f21,
                        float f22)                                                             /* 0x4b5f18 */
{
    gc_push(GC_XN_PROJ, x17_body(38, "b 16's shots") - 0x5cu);
    void *r = xx_projectile(o, b, kind, x, y, z, dx, dy, dz, f10, f11, f12, f13, f14, i15, i16, i17, f18, f19, f20, f21, f22);
    gc_pop();
    return r;
}
static void x17_num(int k, int32_t v, const float *at, int32_t rgb)
{
    gc_push(GC_DMG, x17_body(k, "the heal's number") - 0x10u);
    dmg_number(v, at, rgb);
    gc_pop();
}
static void b_x17_num_own(int32_t v, const float *at, int32_t rgb) { x17_num(39, v, at, rgb); }   /* 0x4b588a */
static void b_x17_num_pl(int32_t v, const float *at, int32_t rgb) { x17_num(39, v, at, rgb); }    /* 0x4b59db */
static int32_t b_x17_shadow(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t fade, const float *n,
                            int32_t blob)                                                          /* 0x4b70f5 */
{
    gc_push(GC_SHADOW, x17_body(25, "the bomb's shadow") - 0x24u);
    const int32_t r = shadow_put(list, rgba, at, size, ground, fade, n, blob);
    gc_pop();
    return r;
}
static uint32_t b_x17_floor(gxx *x, const gxx_floor_spec *s)                                     /* 0x4aa6ef (in 0x4aa610) */
{
    gc_push(GC_XN_FLOOR, x17_body(24, "the scorch's decal") - 0x64u);
    const uint32_t r = xx_floor_setup(x, s);
    gc_pop();
    return r;
}

/* ---- the hook row (rh_hooks.c's table, H_X17_PROJ): { "xx_proj_update", 0x4b2150u, 0, NULL, NULL, rep_gxx17, .entry = 1 }
 * (thiscall; the dispatcher's tail jump enters it; replace only: effects, decals, actors, the shadow, the RNG) ---- */
static long g_x17b[25];                   /* updates by behaviour (24: past 22) */
static void rep_gxx17(hframe *f)
{
    gxx *o = (gxx *)(uintptr_t)f->ecx;
    const uint32_t b = (uint32_t)o->u.proj.b;
    g_x17b[b < 24 ? b : 24]++;
    gc_push(GC_XX17, f->esp);
    xx_proj_update(o);
    gc_pop();
}
static void note_gxx17(void)
{
    long any = 0;
    char buf[400];
    int n = 0;
    for (int i = 0; i < 25; i++)
        if (g_x17b[i]) {
            any = 1;
            n += snprintf(buf + n, sizeof buf - (size_t)n, " %d:%ld", i, g_x17b[i]);
        }
    if (!any) return;
    rh_log("hook-note xx_proj_update by behaviour%s; gates (calls) floor %ld shadow %ld fx land %ld bomb %ld crack %ld splash %ld burst "
           "%ld pop %ld trail %ld hit %ld %ld spawn %ld %ld stats %ld shots %ld numbers %ld\n", buf, g_x17[24], g_x17[25], g_x17[26],
           g_x17[27], g_x17[28], g_x17[29], g_x17[30], g_x17[31], g_x17[32], g_x17[33], g_x17[34], g_x17[35], g_x17[36], g_x17[37],
           g_x17[38], g_x17[39]);
}
static void bind_gxx17(void)
{
    g_gxx17 = (gxx17_refs){ (const uint8_t *)(uintptr_t)0x577d07u, (const uint8_t *)(uintptr_t)0x578c01u,
                            (const uint8_t *)(uintptr_t)0x578c00u, (gplayer *const *)(uintptr_t)0x578a80u,
                            (int32_t *)(uintptr_t)0x579c20u, (uint32_t *)(uintptr_t)0x5b8fa8u, (uint32_t *)(uintptr_t)0x5b90bcu,
                            (float *)(uintptr_t)0x5b90b0u, (float *)(uintptr_t)0x5b90a4u, (float *)(uintptr_t)0x5b9098u,
                            (const float *)(uintptr_t)0x569a88u, (const float *)(uintptr_t)0x569aacu, (const float *)(uintptr_t)0x569b10u };
    g_gxx17_calls = (gxx17_calls){ b_x17_fx_land, b_x17_fx_bomb, b_x17_fx_crack, b_x17_fx_splash, b_x17_fx_burst, b_x17_fx_pop,
                                   b_x17_fx_trail, b_x17_hit7, b_x17_hit8, b_x17_spawn7, b_x17_spawn8, b_x17_stats, b_x17_shot,
                                   b_x17_num_own, b_x17_num_pl, b_x17_shadow, b_x17_floor };
    if (memcmp(g_gxx17_caps, (const void *)(uintptr_t)0x534d98u, sizeof g_gxx17_caps))
        rh_fatal("port table: sub 17's kind caps differ from retail");
}
