/* rh_enemy_e.inc — included by rh_hooks.c: the retail call gates of src/genemy_e.c's AI routines. Each routine's entry
 * hook pushes GC_EN with its entry ESP; a gate's ESP = that − the site's frame (before its argument pushes). The frames
 * (genemy_e.h): 0x455d20 push −1 / SEH / fs:0, sub 0Ch, ebx, esi, edi, cookie (0x28); 0x455f70 … sub 34h, ebx, esi, edi,
 * cookie (0x50); 0x45fa20 / 0x45b670 sub 28h, esi, edi, ebp (0x34); 0x45beb0 SEH, sub 28h, ebx, ebp, esi, edi, cookie
 * (0x48; its sound 0x78: the effect's 12 arguments still pushed); 0x45c560 SEH, sub 50h, 4 pushes, cookie (0x70);
 * 0x45cc60 SEH, sub 1Ch, ebp, esi, edi, cookie (0x38; the projectile's 22 arguments overlay the sound's slot and
 * 0x4039a0's two); 0x45ee60 SEH, sub 18h, ebx, esi, cookie (0x30); 0x463770 sub E4h, esi (0xe8; the fsin / fcos
 * wrappers' push ecx slots popped by their retn 4); 0x463c50 sub 1Ch, ebx, esi (0x24). The enemy stats' pointers push
 * GC_ESTAT at the routine's entry ESP − its call's depth (the frame + 3 arguments + the return address) and run the port's
 * 0x42f5e0 (its own __CIpow gates, rh_hooks.c) */
#include "genemy_e.h"
static long g_eeg[32];                     /* one counter per pointer, in the struct's order */
static uint32_t gate_sp_ee(int k, uint32_t below)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_EN) rh_fatal("gates: an enemy AI call site outside its routine (%d)", k);
    g_eeg[k]++;
    return g_gc_esp[g_gc_n - 1] - below;
}
static uint32_t ee_f(float x) { uint32_t b; memcpy(&b, &x, 4); return b; }
/* 0x429a20 (cdecl, 12 arguments; EAX the effect) */
static void *ee_fx(int k, uint32_t below, int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f,
                   const void *g, float h, float i, int32_t j, int32_t kk, int32_t l)
{
    const uint32_t v[12] = { (uint32_t)id, A(pos), A(rot), A(scale), (uint32_t)e, (uint32_t)f, A(g), ee_f(h), ee_f(i), (uint32_t)j,
                             (uint32_t)kk, (uint32_t)l };
    return (void *)(uintptr_t)gate_call(0x429a20u, gate_sp_ee(k, below), 0, v, 12);
}
/* 0x4432f0 (cdecl: a sound at a point) */
static void ee_se(int k, uint32_t below, int32_t id, const float *at)
{
    const uint32_t v[2] = { (uint32_t)id, A(at) };
    gate_call(0x4432f0u, gate_sp_ee(k, below), 0, v, 2);
}
/* 0x4432a0 (cdecl: a sound effect) */
static void ee_se2(int k, uint32_t below, int32_t id, int32_t b)
{
    const uint32_t v[2] = { (uint32_t)id, (uint32_t)b };
    gate_call(0x4432a0u, gate_sp_ee(k, below), 0, v, 2);
}
/* 0x4aaa60 (cdecl, 10 arguments; AL) */
static uint8_t ee_blood(int k, uint32_t below, uint32_t kind, uint32_t rgb, int32_t a3, int32_t a4, float a5, float a6, const float *at,
                        float a8, int32_t a9, int32_t a10)
{
    const uint32_t v[10] = { kind, rgb, (uint32_t)a3, (uint32_t)a4, ee_f(a5), ee_f(a6), A(at), ee_f(a8), (uint32_t)a9, (uint32_t)a10 };
    return (uint8_t)gate_call(0x4aaa60u, gate_sp_ee(k, below), 0, v, 10);
}
/* 0x453e80 (thiscall on the parent, retn 14h; EAX the child) */
static gplayer *ee_spawn(int k, uint32_t below, gplayer *a, int32_t kind, float dx, float dy, float dz, uint32_t level)
{
    const uint32_t v[5] = { (uint32_t)kind, ee_f(dx), ee_f(dy), ee_f(dz), level };
    return (gplayer *)(uintptr_t)gate_call(0x453e80u, gate_sp_ee(k, below), A(a), v, 5);
}
/* 0x4a12e0 (thiscall: GoXx's constructor; EAX the object) */
static void *ee_xxnew(int k, uint32_t below, void *o) { return (void *)(uintptr_t)gate_call(0x4a12e0u, gate_sp_ee(k, below), A(o), NULL, 0); }
/* 0x4ae9d0 (thiscall on the GoXx, retn 4: its spec) */
static void *ee_xxset(int k, uint32_t below, void *xx, const gee_xspec *s)
{
    const uint32_t v[1] = { A(s) };
    return (void *)(uintptr_t)gate_call(0x4ae9d0u, gate_sp_ee(k, below), A(xx), v, 1);
}
/* 0x4b1fd0 (cdecl, 22 arguments; EAX the GoXx, unread) */
static void *ee_xx(int k, uint32_t below, gplayer *o, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz,
                   float f10, float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19,
                   float f20, float f21, float f22)
{
    const uint32_t v[22] = { A(o), (uint32_t)b, (uint32_t)kind, ee_f(x), ee_f(y), ee_f(z), ee_f(dx), ee_f(dy), ee_f(dz), ee_f(f10),
                             ee_f(f11), ee_f(f12), ee_f(f13), ee_f(f14), (uint32_t)i15, (uint32_t)i16, (uint32_t)i17, ee_f(f18),
                             ee_f(f19), ee_f(f20), ee_f(f21), ee_f(f22) };
    return (void *)(uintptr_t)gate_call(0x4b1fd0u, gate_sp_ee(k, below), 0, v, 22);
}
/* the enemy stats 0x42f5e0 (cdecl), the port's run: its entry context at the routine's entry ESP − depth */
static void ee_stats(int k, uint32_t depth, gplayer *a, uint32_t rec, uint32_t lv)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_EN) rh_fatal("gates: the enemy stats called outside an enemy routine (e%d)", k);
    g_eeg[k]++;
    gc_push(GC_ESTAT, g_gc_esp[g_gc_n - 1] - depth);
    enemy_stats(a, rec, lv);
    gc_pop();
}
#define EE_FX(name, k, below)                                                                                                    \
    static void *name(int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f, const void *g,  \
                      float h, float i, int32_t j, int32_t kk, int32_t l)                                                          \
    { return ee_fx(k, below, id, pos, rot, scale, e, f, g, h, i, j, kk, l); }
#define EE_SE(name, k, below) static void name(int32_t id, const float *at) { ee_se(k, below, id, at); }
#define EE_SE2(name, k, below) static void name(int32_t id, int32_t b) { ee_se2(k, below, id, b); }
#define EE_SPAWN(name, k, below)                                                                                                 \
    static gplayer *name(gplayer *a, int32_t kind, float dx, float dy, float dz, uint32_t level)                                  \
    { return ee_spawn(k, below, a, kind, dx, dy, dz, level); }
#define EE_STATS(name, k, depth) static void name(gplayer *a, uint32_t rec, uint32_t lv) { ee_stats(k, depth, a, rec, lv); }
EE_SE(b_ee_se_455de9, 0, 0x28)            /* 0x455de9 → 0x4432f0 */
EE_FX(b_ee_fx_455e79, 1, 0x28)            /* 0x455e79 → 0x429a20 */
static uint8_t b_ee_blood_455eab(uint32_t kind, uint32_t rgb, int32_t a3, int32_t a4, float a5, float a6, const float *at, float a8,
                                 int32_t a9, int32_t a10)
{ return ee_blood(2, 0x28, kind, rgb, a3, a4, a5, a6, at, a8, a9, a10); }   /* 0x455eab → 0x4aaa60 */
EE_SE(b_ee_se_456095, 3, 0x50)            /* 0x456095 → 0x4432f0 */
EE_FX(b_ee_fx_456119, 4, 0x50)            /* 0x456119 → 0x429a20 */
EE_SE2(b_ee_se_45b6ac, 5, 0x34)           /* 0x45b6ac → 0x4432a0 */
EE_FX(b_ee_fx_45b795, 6, 0x34)            /* 0x45b795 → 0x429a20 */
EE_FX(b_ee_fx_45c1b9, 7, 0x48)            /* 0x45c1b9 → 0x429a20 */
EE_FX(b_ee_fx_45c2a5, 8, 0x48)            /* 0x45c2a5 → 0x429a20 */
EE_SE(b_ee_se_45c2ba, 9, 0x78)            /* 0x45c2ba → 0x4432f0 */
EE_FX(b_ee_fx_45c372, 10, 0x48)           /* 0x45c372 → 0x429a20 */
EE_FX(b_ee_fx_45c85e, 11, 0x70)           /* 0x45c85e → 0x429a20 */
static void *b_ee_xxnew_45c8fd(void *o) { return ee_xxnew(12, 0x70, o); }   /* 0x45c8fd → 0x4a12e0 */
static void *b_ee_xxset_45c9a3(void *xx, const gee_xspec *s) { return ee_xxset(13, 0x70, xx, s); }   /* 0x45c9a3 → 0x4ae9d0 */
EE_SE(b_ee_se_45c9b7, 14, 0x70)           /* 0x45c9b7 → 0x4432f0 */
EE_FX(b_ee_fx_45ca70, 15, 0x70)           /* 0x45ca70 → 0x429a20 */
EE_FX(b_ee_fx_45cf4b, 16, 0x38)           /* 0x45cf4b → 0x429a20 */
EE_SE(b_ee_se_45d04c, 17, 0x38)           /* 0x45d04c → 0x4432f0 */
static void *b_ee_xx_45d113(gplayer *o, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz, float f10,
                            float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19,
                            float f20, float f21, float f22)
{ return ee_xx(18, 0x38, o, b, kind, x, y, z, dx, dy, dz, f10, f11, f12, f13, f14, i15, i16, i17, f18, f19, f20, f21, f22); }   /* 0x45d113 → 0x4b1fd0 */
EE_FX(b_ee_fx_45d1dd, 19, 0x38)           /* 0x45d1dd → 0x429a20 */
EE_FX(b_ee_fx_45ef91, 20, 0x30)           /* 0x45ef91 → 0x429a20 */
EE_SE2(b_ee_se_45fa5c, 21, 0x34)          /* 0x45fa5c → 0x4432a0 */
EE_FX(b_ee_fx_45fb45, 22, 0x34)           /* 0x45fb45 → 0x429a20 */
EE_SPAWN(b_ee_spawn_463a82, 23, 0xe8)     /* 0x463a82 → 0x453e80 */
EE_SPAWN(b_ee_spawn_46410c, 24, 0x24)     /* 0x46410c → 0x453e80 */
EE_SPAWN(b_ee_spawn_46413b, 25, 0x24)     /* 0x46413b → 0x453e80 */
EE_SPAWN(b_ee_spawn_46416a, 26, 0x24)     /* 0x46416a → 0x453e80 */
EE_SPAWN(b_ee_spawn_464199, 27, 0x24)     /* 0x464199 → 0x453e80 */
EE_SPAWN(b_ee_spawn_4641cc, 28, 0x24)     /* 0x4641cc → 0x453e80 */
EE_STATS(b_ee_stats_45bf24, 29, 0x58)     /* 0x45bf24 → 0x42f5e0 (0x45beb0's entry − 0x58) */
EE_STATS(b_ee_stats_45c5c2, 30, 0x80)     /* 0x45c5c2 → 0x42f5e0 (0x45c560's entry − 0x80) */
EE_STATS(b_ee_stats_45ccc1, 31, 0x48)     /* 0x45ccc1 → 0x42f5e0 (0x45cc60's entry − 0x48) */
#undef EE_FX
#undef EE_SE
#undef EE_SE2
#undef EE_SPAWN
#undef EE_STATS
static void bind_enemy_e(void)
{
    g_genemy_e = (genemy_e_refs){ (uint32_t *)(uintptr_t)0x5a09ecu, (float *)(uintptr_t)0x5a09e0u, (uint32_t *)(uintptr_t)0x5a09fcu,
                                  (float *)(uintptr_t)0x5a09f0u, (uint32_t *)(uintptr_t)0x5a0a1cu, (float *)(uintptr_t)0x5a0a10u,
                                  (uint32_t *)(uintptr_t)0x5a0a2cu, (float *)(uintptr_t)0x5a0a20u, (uint32_t *)(uintptr_t)0x5a0a3cu,
                                  (float *)(uintptr_t)0x5a0a30u, (uint32_t *)(uintptr_t)0x5a0a6cu, (float *)(uintptr_t)0x5a0a60u,
                                  (const int32_t *)(uintptr_t)0x57a13cu, (const int32_t *)(uintptr_t)0x579c48u,
                                  (const int32_t *)(uintptr_t)0x579c0cu };   /* the function statics; the formation, the sword,
                                                                            * pstate.count[81] */
    g_genemy_e_calls = (genemy_e_calls){ b_ee_se_455de9, b_ee_fx_455e79, b_ee_blood_455eab, b_ee_se_456095, b_ee_fx_456119,
                                         b_ee_se_45b6ac, b_ee_fx_45b795, b_ee_fx_45c1b9, b_ee_fx_45c2a5, b_ee_se_45c2ba,
                                         b_ee_fx_45c372, b_ee_fx_45c85e, b_ee_xxnew_45c8fd, b_ee_xxset_45c9a3, b_ee_se_45c9b7,
                                         b_ee_fx_45ca70, b_ee_fx_45cf4b, b_ee_se_45d04c, b_ee_xx_45d113, b_ee_fx_45d1dd,
                                         b_ee_fx_45ef91, b_ee_se_45fa5c, b_ee_fx_45fb45, b_ee_spawn_463a82, b_ee_spawn_46410c,
                                         b_ee_spawn_46413b, b_ee_spawn_46416a, b_ee_spawn_464199, b_ee_spawn_4641cc,
                                         b_ee_stats_45bf24, b_ee_stats_45c5c2, b_ee_stats_45ccc1 };
}
