/* rh_enemy_d.inc — included by rh_hooks.c: the retail call gates of src/genemy_d.c's AI routines. Each routine's entry
 * hook pushes GC_EN with its entry ESP; a gate's ESP = that − the site's frame (before its argument pushes). The frames
 * (genemy_d.h): 0x45e990 push −1 / SEH / fs:0, sub 14h, ebx, esi, cookie (0x2c); 0x45f660 sub 0Ch, ebx, esi (0x14);
 * 0x460260 sub 4Ch, esi, edi (0x54; its second sound 0x5c: the first's two arguments still pushed); 0x4605f0 sub 10h,
 * esi, edi (0x18: the spawn's arguments over the sound's); 0x4632e0 sub 10h, ebx, esi, edi (0x1c); 0x464c50 push −1 /
 * SEH / fs:0, sub 38h, ebx, esi, edi, cookie (0x54); 0x4663c0 sub 1Ch, ebx, ebp, esi, edi (0x2c); 0x467250 sub 1Ch, esi,
 * edi (0x24); 0x469210 sub 18h, esi, edi (0x20). The 0x4b1fd0 sites' earlier pushes (0x4039a0's arguments, the fsin /
 * fcos wrappers' push ecx slots) are popped or overlaid by then. */
#include "genemy_d.h"
static long g_edg[12];                     /* one counter per gate, in the struct's order */
static uint32_t gate_sp_ed(int k, uint32_t below)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_EN) rh_fatal("gates: an enemy AI call site outside its routine (%d)", k);
    g_edg[k]++;
    return g_gc_esp[g_gc_n - 1] - below;
}
static uint32_t ed_f(float x) { uint32_t b; memcpy(&b, &x, 4); return b; }
/* 0x429a20 (cdecl, 12 arguments; EAX the effect) */
static void *ed_fx(int k, uint32_t below, int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f,
                   const void *g, float h, float i, int32_t j, int32_t kk, int32_t l)
{
    const uint32_t v[12] = { (uint32_t)id, A(pos), A(rot), A(scale), (uint32_t)e, (uint32_t)f, A(g), ed_f(h), ed_f(i), (uint32_t)j,
                             (uint32_t)kk, (uint32_t)l };
    return (void *)(uintptr_t)gate_call(0x429a20u, gate_sp_ed(k, below), 0, v, 12);
}
/* 0x4b1fd0 (cdecl, 22 arguments; EAX the GoXx, unread) */
static void *ed_xx(int k, uint32_t below, gplayer *o, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz,
                   float f10, float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19,
                   float f20, float f21, float f22)
{
    const uint32_t v[22] = { A(o), (uint32_t)b, (uint32_t)kind, ed_f(x), ed_f(y), ed_f(z), ed_f(dx), ed_f(dy), ed_f(dz), ed_f(f10),
                             ed_f(f11), ed_f(f12), ed_f(f13), ed_f(f14), (uint32_t)i15, (uint32_t)i16, (uint32_t)i17, ed_f(f18),
                             ed_f(f19), ed_f(f20), ed_f(f21), ed_f(f22) };
    return (void *)(uintptr_t)gate_call(0x4b1fd0u, gate_sp_ed(k, below), 0, v, 22);
}
/* 0x4432f0 (cdecl: a sound at a point) */
static void ed_se(int k, uint32_t below, int32_t id, const float *at)
{
    const uint32_t v[2] = { (uint32_t)id, A(at) };
    gate_call(0x4432f0u, gate_sp_ed(k, below), 0, v, 2);
}
#define ED_FX(name, k, below)                                                                                                    \
    static void *name(int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f, const void *g,  \
                      float h, float i, int32_t j, int32_t kk, int32_t l)                                                          \
    { return ed_fx(k, below, id, pos, rot, scale, e, f, g, h, i, j, kk, l); }
#define ED_XX(name, k, below)                                                                                                    \
    static void *name(gplayer *o, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz, float f10,  \
                      float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19,   \
                      float f20, float f21, float f22)                                                                           \
    { return ed_xx(k, below, o, b, kind, x, y, z, dx, dy, dz, f10, f11, f12, f13, f14, i15, i16, i17, f18, f19, f20, f21, f22); }
#define ED_SE(name, k, below) static void name(int32_t id, const float *at) { ed_se(k, below, id, at); }
ED_FX(b_ed_fx_45ea63, 0, 0x2c)            /* 0x45ea63 → 0x429a20 */
ED_XX(b_ed_xx_45f887, 1, 0x14)            /* 0x45f887 → 0x4b1fd0 */
ED_SE(b_ed_se_4602af, 2, 0x54)            /* 0x4602af → 0x4432f0 */
ED_SE(b_ed_se_4602ba, 3, 0x5c)            /* 0x4602ba → 0x4432f0 */
ED_FX(b_ed_fx_460444, 4, 0x54)            /* 0x460444 → 0x429a20 */
ED_SE(b_ed_se_46089c, 5, 0x18)            /* 0x46089c → 0x4432f0 */
ED_XX(b_ed_xx_460913, 6, 0x18)            /* 0x460913 → 0x4b1fd0 */
ED_XX(b_ed_xx_46364a, 7, 0x1c)            /* 0x46364a → 0x4b1fd0 */
ED_FX(b_ed_fx_464f45, 8, 0x54)            /* 0x464f45 → 0x429a20 */
ED_XX(b_ed_xx_46675d, 9, 0x2c)            /* 0x46675d → 0x4b1fd0 */
ED_XX(b_ed_xx_467491, 10, 0x24)           /* 0x467491 → 0x4b1fd0 */
ED_XX(b_ed_xx_469365, 11, 0x20)           /* 0x469365 → 0x4b1fd0 */
#undef ED_FX
#undef ED_XX
#undef ED_SE
static void bind_enemy_d(void)
{
    g_genemy_d = (genemy_d_refs){ (uint32_t *)(uintptr_t)0x5a0a5cu, (float *)(uintptr_t)0x5a0a50u, (uint32_t *)(uintptr_t)0x5a0a7cu,
                                  (float *)(uintptr_t)0x5a0a70u };   /* the function statics */
    g_genemy_d_calls = (genemy_d_calls){ b_ed_fx_45ea63, b_ed_xx_45f887, b_ed_se_4602af, b_ed_se_4602ba, b_ed_fx_460444,
                                         b_ed_se_46089c, b_ed_xx_460913, b_ed_xx_46364a, b_ed_fx_464f45, b_ed_xx_46675d,
                                         b_ed_xx_467491, b_ed_xx_469365 };
}
