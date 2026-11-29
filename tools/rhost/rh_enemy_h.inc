/* rh_enemy_h.inc — included by rh_hooks.c: src/genemy_h.c's binds and its call sites' contexts. 0x458ab0's frame: push
 * ebp; and esp, ~7; push −1 / SEH / fs:0; sub 64h; ebx, ebp, esi, edi; the cookie — every call site pushes its arguments
 * from the body B = ((entry − 4) & ~7) − 0x84 (the routine's entry hook pushes GC_EN with its entry ESP; the formation-6
 * shot's 22 arguments overlay 0x4039a0's two, the 302 / 303 shots' the fcos / fsin wrappers' slots their retn 4 popped).
 * The fx / shot / stats sites run the ported callee at the entry a retail call gives it (fx_spawn_at; GC_XN_PROJ at B −
 * 0x5c; GC_ESTAT at B − 0x10), the three dashes' ghost spawns gate 0x453e80 (its entry hook the port). Also gxxnew.c's
 * homing shots 0x4a96e0 (cdecl; an entry hook — retail 0x469bb0 calls it too; no gated callees): rep_eh */
#include "genemy_h.h"
static long g_ehg[9];                       /* one counter per pointer, in the struct's order */
static uint32_t eh_body(int k)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_EN) rh_fatal("gates: an enemy AI call site outside its routine (h %d)", k);
    g_ehg[k]++;
    return ((g_gc_esp[g_gc_n - 1] - 4u) & ~7u) - 0x84u;
}
static uint32_t eh_f(float x) { uint32_t b; memcpy(&b, &x, 4); return b; }
static void *eh_fx(int k, int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f, const void *g,
                   float h, float i, int32_t j, int32_t kk, int32_t l)
{
    const uint32_t v[12] = { (uint32_t)id, A(pos), A(rot), A(scale), (uint32_t)e, (uint32_t)f, A(g), eh_f(h), eh_f(i), (uint32_t)j,
                             (uint32_t)kk, (uint32_t)l };
    return (void *)(uintptr_t)fx_spawn_at(eh_body(k), v);
}
static void *eh_xx(int k, gplayer *o, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz, float f10,
                   float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19, float f20,
                   float f21, float f22)
{
    gc_push(GC_XN_PROJ, eh_body(k) - 0x5cu);
    void *r = xx_projectile(o, b, kind, x, y, z, dx, dy, dz, f10, f11, f12, f13, f14, i15, i16, i17, f18, f19, f20, f21, f22);
    gc_pop();
    return r;
}
static gplayer *eh_spawn(int k, gplayer *a, int32_t kind, float dx, float dy, float dz, uint32_t level)
{
    const uint32_t v[5] = { (uint32_t)kind, eh_f(dx), eh_f(dy), eh_f(dz), level };
    return (gplayer *)(uintptr_t)gate_call(0x453e80u, eh_body(k), A(a), v, 5);
}
#define EH_FX(name, k)                                                                                                           \
    static void *name(int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f, const void *g,  \
                      float h, float i, int32_t j, int32_t kk, int32_t l)                                                          \
    { return eh_fx(k, id, pos, rot, scale, e, f, g, h, i, j, kk, l); }
#define EH_XX(name, k)                                                                                                           \
    static void *name(gplayer *o, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz, float f10,  \
                      float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19,    \
                      float f20, float f21, float f22)                                                                            \
    { return eh_xx(k, o, b, kind, x, y, z, dx, dy, dz, f10, f11, f12, f13, f14, i15, i16, i17, f18, f19, f20, f21, f22); }
#define EH_SPAWN(name, k)                                                                                                        \
    static gplayer *name(gplayer *a, int32_t kind, float dx, float dy, float dz, uint32_t level)                                  \
    { return eh_spawn(k, a, kind, dx, dy, dz, level); }
EH_FX(b_eh_fx_458c17, 0)                    /* 0x458c17 → 0x429a20 */
EH_XX(b_eh_xx_458e09, 1)                    /* 0x458e09 → 0x4b1fd0 */
EH_SPAWN(b_eh_sp_458fc8, 2)                 /* 0x458fc8 → 0x453e80 */
static void b_eh_stats_45905a(gplayer *a, uint32_t rec, uint32_t lv)   /* 0x45905a → 0x42f5e0 (its entry B − 0x10) */
{
    gc_push(GC_ESTAT, eh_body(3) - 0x10u);
    enemy_stats(a, rec, lv);
    gc_pop();
}
EH_SPAWN(b_eh_sp_4592bd, 4)                 /* 0x4592bd → 0x453e80 */
EH_SPAWN(b_eh_sp_45942d, 5)                 /* 0x45942d → 0x453e80 */
EH_XX(b_eh_xx_45a22f, 6)                    /* 0x45a22f → 0x4b1fd0 */
EH_XX(b_eh_xx_45a3ec, 7)                    /* 0x45a3ec → 0x4b1fd0 */
EH_FX(b_eh_fx_45a7bc, 8)                    /* 0x45a7bc → 0x429a20 */
#undef EH_FX
#undef EH_XX
#undef EH_SPAWN
static void bind_enemy_h(void)
{
    g_genemy_h = (genemy_h_refs){ (int32_t *)(uintptr_t)0x57a140u, (int32_t *)(uintptr_t)0x579c5cu, (int32_t *)(uintptr_t)0x579c64u,
                                  (float *)(uintptr_t)0x579960u, (int32_t *)(uintptr_t)0x579978u, (uint32_t *)(uintptr_t)0x5a0a0cu,
                                  (float *)(uintptr_t)0x5a0a00u, (gxx_lightrec *)(uintptr_t)0x567de0u,
                                  (gxx_lightrec *)(uintptr_t)0x567d90u, (gxx_lightrec *)(uintptr_t)0x567d40u,
                                  (gxx_lightrec *)(uintptr_t)0x567cf0u, (gxx_lightrec *)(uintptr_t)0x567ca0u,
                                  (gxx_lightrec *)(uintptr_t)0x567c50u };
    g_genemy_h_calls = (genemy_h_calls){ b_eh_fx_458c17, b_eh_xx_458e09, b_eh_sp_458fc8, b_eh_stats_45905a, b_eh_sp_4592bd,
                                         b_eh_sp_45942d, b_eh_xx_45a22f, b_eh_xx_45a3ec, b_eh_fx_45a7bc };
}
/* the homing shots FUN_004a96e0 (cdecl: n, the shooter; a caller's third dword unread) */
static long g_eh_shots;
static void rep_eh(hframe *f)
{
    g_eh_shots++;
    xx_homing_shots(f->a[0], (gplayer *)(uintptr_t)f->a[1]);
}
