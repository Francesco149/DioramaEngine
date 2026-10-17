/* rh_gparticle.inc — included by rh_hooks.c after rh_gshadow.inc (it uses gate_call's context stack, rh_fatal, A, GC_PARTICLE /
 * GC_SHADOW / GC_DECAL / GC_PSTEP / GC_FXCHILD): GoParticle's step (src/gparticle.c). No retail gate: every callee of 0x42a760
 * is the port's (D3DX imported); the ported callees with gates inside get their entry contexts:
 *   GC_PSTEP   0x42a760 — push ebp; and esp, −16; push −1 / SEH / fs:0; sub esp, 228h; push ebx, esi, edi; the cookie: body =
 *              ((entry − 4) & ~15) − 0x244; its 0x42a370 calls 0x42bd00 / 0x42bd27 after 4 pushes → 0x42a370's entry = body −
 *              0x14 (GC_FXCHILD: its child effects nest at that − 0x84, rh_geffect.inc fxn_child); 0x426b50 at 0x42c711 /
 *              0x42c748 after 8 → body − 0x24 (GC_SHADOW); 0x431990 at 0x42c787 / 0x42c7af after 6 → body − 0x1C (GC_DECAL).
 * The ported caller: GoParticle's update (0x48ff7e, its body GC_PARTICLE − 0xC, 1 argument → 0x42a760's entry GC_PARTICLE −
 * 0x14), replacing rh_hooks.c's gate b_pstep. rep_gparticle serves the hook rows by retail VA: 0x42a760 thiscall retn 4
 * (replace only); the leaves 0x426c50 / 0x427b90 (cdecl, st0: .fret) and 0x427540 (cdecl, EAX), pure — post_gparticle
 * shadows them. */
#include "gparticle.h"
static long g_gpt[16];   /* port calls: child-a child-b shadow-a shadow-b decal-a decal-b step; hooked: step scale curve alpha;
                          * shadows compared: scale curve alpha */
static uint32_t gpt_body(int k)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_PSTEP)
        rh_fatal("gates: a particle-step call outside 0x42a760 (%d, context %d)", k, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_gpt[k]++;
    return ((g_gc_esp[g_gc_n - 1] - 4u) & ~15u) - 0x244u;
}
static float gpt_f(uint32_t b) { float x; memcpy(&x, &b, 4); return x; }
/* the port's calls into its own gated functions: the callee's entry context pushed */
static void gpt_child(int k, geffect *fx, const gpsys *t, int32_t hold, const uint8_t *parent)
{
    gc_push(GC_FXCHILD, gpt_body(k) - 0x14u);
    fx_child(fx, t, hold, parent);
    gc_pop();
}
static void b_gpt_child_42bd00(geffect *fx, const gpsys *t, int32_t hold, const uint8_t *parent) { gpt_child(0, fx, t, hold, parent); }
static void b_gpt_child_42bd27(geffect *fx, const gpsys *t, int32_t hold, const uint8_t *parent) { gpt_child(1, fx, t, hold, parent); }
static int32_t gpt_shadow(int k, int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind, const float *n,
                          int32_t blob)
{
    gc_push(GC_SHADOW, gpt_body(k) - 0x24u);
    const int32_t r = shadow_put(list, rgba, at, size, ground, kind, n, blob);
    gc_pop();
    return r;
}
static int32_t b_gpt_shadow_42c711(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind,
                                   const float *n, int32_t blob)
{ return gpt_shadow(2, list, rgba, at, size, ground, kind, n, blob); }
static int32_t b_gpt_shadow_42c748(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind,
                                   const float *n, int32_t blob)
{ return gpt_shadow(3, list, rgba, at, size, ground, kind, n, blob); }
static int32_t gpt_decal(int k, int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind)
{
    gc_push(GC_DECAL, gpt_body(k) - 0x1cu);
    const int32_t r = shadow_decal(list, rgba, at, size, ground, kind);
    gc_pop();
    return r;
}
static int32_t b_gpt_decal_42c787(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind)
{ return gpt_decal(4, list, rgba, at, size, ground, kind); }
static int32_t b_gpt_decal_42c7af(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind)
{ return gpt_decal(5, list, rgba, at, size, ground, kind); }
/* the ported caller calling the port (replacing the retail gate b_pstep in rh_hooks.c) */
static void b_pstep_p(void *sys, void *p)                                                                       /* 0x48ff7e */
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_PARTICLE) rh_fatal("gates: the particles' step outside 0x48ff70");
    g_gpt[6]++;
    gc_push(GC_PSTEP, g_gc_esp[g_gc_n - 1] - 0x14u);
    particle_step(sys, p);
    gc_pop();
}
/* the hook rows (by retail VA): 0x42a760 thiscall (pops 4; replace only: pools, the generator, draw records, child effects);
 * 0x426c50 cdecl (fret) / 0x427b90 cdecl (fret) / 0x427540 cdecl (EAX) — pure */
static double gpt_leaf(hframe *f)
{
    const uint32_t *a = f->a;
    switch (f->h->va) {
    case 0x426c50u: return curve_scale(gpt_f(a[0]), gpt_f(a[1]), gpt_f(a[2]));
    case 0x427b90u: return ptcurve_at((const ptcurve *)(uintptr_t)a[0], gpt_f(a[1]));
    default: rh_fatal("gpt_leaf: no port for %08x", f->h->va);
    }
    return 0.0;
}
static void rep_gparticle(hframe *f)
{
    const uint32_t *a = f->a;
    switch (f->h->va) {
    case 0x42a760u:
        g_gpt[7]++;
        gc_push(GC_PSTEP, f->esp);
        particle_step((gpsys *)(uintptr_t)f->ecx, (void *)(uintptr_t)a[0]);
        gc_pop();
        break;
    case 0x426c50u: g_gpt[8]++; f->r_st0 = gpt_leaf(f); break;
    case 0x427b90u: g_gpt[9]++; f->r_st0 = gpt_leaf(f); break;
    case 0x427540u: g_gpt[10]++; f->r_eax = rgba_alpha_mul(a[0], a[1]); break;
    default: rh_fatal("rep_gparticle: no port for %08x", f->h->va);
    }
}
/* shadow: the leaves on retail's arguments (the curve read in place: retail's definition record, unchanged by the call) */
static void post_gparticle(hframe *f)
{
    f->h->compared++;
    if (f->h->va == 0x427540u) {
        g_gpt[13]++;
        const uint32_t r = rgba_alpha_mul(f->a[0], f->a[1]);
        if (r != f->r_eax) diverged(f->h, "%08x * %08x: retail %08x port %08x", f->a[0], f->a[1], f->r_eax, r);
        return;
    }
    g_gpt[f->h->va == 0x426c50u ? 11 : 12]++;
    const double p = gpt_leaf(f);
    if (memcmp(&p, &f->r_st0, 8))
        diverged(f->h, "args %08x %08x %08x: retail %.9g port %.9g", f->a[0], f->a[1], f->a[2], f->r_st0, p);
}
static void note_gparticle(void)
{
    long any = 0;
    for (int i = 0; i < 16; i++) any |= g_gpt[i];
    if (any)
        rh_log("hook-note particle_step port calls child %ld / %ld shadow %ld / %ld decal %ld / %ld step %ld; hooked step %ld scale %ld "
               "curve %ld alpha %ld; compared scale %ld curve %ld alpha %ld\n", g_gpt[0], g_gpt[1], g_gpt[2], g_gpt[3], g_gpt[4], g_gpt[5],
               g_gpt[6], g_gpt[7], g_gpt[8], g_gpt[9], g_gpt[10], g_gpt[11], g_gpt[12], g_gpt[13]);
}
/* after rh_hooks.c binds g_gparticle_calls (its step: the port now) */
static void bind_gparticle(void)
{
    g_gpstep = (gpstep_refs){ (const uint8_t *)(uintptr_t)0x577d07u, (const uint8_t *)(uintptr_t)0x578c01u, (const uint8_t *)(uintptr_t)0x578c00u,
                              (gplayer *const *)(uintptr_t)0x578a7cu, (uint32_t *)(uintptr_t)0x573540u, (float *)(uintptr_t)0x573534u,
                              (float *)(uintptr_t)0x573528u, (void (*)(drawrec *, uint32_t))(uintptr_t)0x429a00u };
    g_gpstep_calls = (gpstep_calls){ b_gpt_child_42bd00, b_gpt_child_42bd27, b_gpt_shadow_42c711, b_gpt_shadow_42c748,
                                     b_gpt_decal_42c787, b_gpt_decal_42c7af };
    g_gparticle_calls.step = b_pstep_p;
}
