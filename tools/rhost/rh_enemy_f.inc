/* rh_enemy_f.inc — included by rh_hooks.c: the retail call gates of src/genemy_f.c's AI routines. Each routine's entry
 * hook pushes GC_EN with its entry ESP; a gate's ESP = that − the site's frame (before its argument pushes). The frames
 * (genemy_f.h): 0x458170 / 0x45e310 sub 28h, ebx, ebp, esi, edi (0x38; the shot's arguments over the turn's); 0x45d3d0
 * push −1 / SEH / fs:0, sub 1Ch, ebx, ebp, esi, edi, cookie (0x3c); 0x45dc50 / 0x4657f0 sub 1Ch, ebx, esi, edi (0x28; the
 * shot's arguments over the sound's); 0x462250 sub 120h (cookie inside), esi, edi, ebx, ebp (0x130); 0x465eb0 push −1 /
 * SEH / fs:0, push ecx, ebx, ebp, esi, edi, cookie (0x24); 0x467d10 sub 10h, esi (0x14); 0x4696d0 sub 0E8h (cookie
 * inside), esi, edi (0xf0); 0x46b910 sub 1Ch, ebx, ebp, esi, edi (0x2c). The fsin / fcos wrappers' and 0x446eb0's
 * pushed slots are popped or overlaid by then. 0x4696d0's two motion starts (0x405d30, ported) are not gates: their
 * pointers push the start's entry context (GC_MSTART) at the routine's entry − 0xfc (body − 8 − the return address). */
#include "genemy_f.h"
static long g_enfg[28];                     /* one counter per pointer, in the struct's order */
static uint32_t gate_sp_ef(int k, uint32_t below)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_EN) rh_fatal("gates: an enemy AI call site outside its routine (f %d)", k);
    g_enfg[k]++;
    return g_gc_esp[g_gc_n - 1] - below;
}
static uint32_t ef_f(float x) { uint32_t b; memcpy(&b, &x, 4); return b; }
/* 0x41f8a0 (cdecl, 5 arguments) */
static void ef_turn(int k, uint32_t below, float *out, const float *from, const float *v, const float *to, float max)
{
    const uint32_t a[5] = { A(out), A(from), A(v), A(to), ef_f(max) };
    gate_call(0x41f8a0u, gate_sp_ef(k, below), 0, a, 5);
}
/* 0x41fdc0 (cdecl, 6 arguments; AL) */
static uint8_t ef_aim(int k, uint32_t below, float *out, float speed, float g, const float *from, const float *to, uint8_t high)
{
    const uint32_t a[6] = { A(out), ef_f(speed), ef_f(g), A(from), A(to), (uint32_t)high };
    return (uint8_t)gate_call(0x41fdc0u, gate_sp_ef(k, below), 0, a, 6);
}
/* 0x453e80 (thiscall on the parent, 5 arguments, retn 14h; EAX the child) */
static gplayer *ef_spawn(int k, uint32_t below, gplayer *o, int32_t kind, float x, float y, float z, uint32_t level)
{
    const uint32_t a[5] = { (uint32_t)kind, ef_f(x), ef_f(y), ef_f(z), level };
    return (gplayer *)(uintptr_t)gate_call(0x453e80u, gate_sp_ef(k, below), A(o), a, 5);
}
/* 0x4a7dd0 (cdecl, 12 arguments; EAX unread) */
static void *ef_pt(int k, uint32_t below, uint32_t n, int32_t tex, uint32_t rgba, int32_t add, int32_t e, int32_t f, const float *pos,
                   float size, float g, float h, float i, int32_t j)
{
    const uint32_t a[12] = { n, (uint32_t)tex, rgba, (uint32_t)add, (uint32_t)e, (uint32_t)f, A(pos), ef_f(size), ef_f(g), ef_f(h),
                             ef_f(i), (uint32_t)j };
    return (void *)(uintptr_t)gate_call(0x4a7dd0u, gate_sp_ef(k, below), 0, a, 12);
}
/* 0x429a20 (cdecl, 12 arguments; EAX the effect, unread here) */
static void *ef_fx(int k, uint32_t below, int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f,
                   const void *g, float h, float i, int32_t j, int32_t kk, int32_t l)
{
    const uint32_t v[12] = { (uint32_t)id, A(pos), A(rot), A(scale), (uint32_t)e, (uint32_t)f, A(g), ef_f(h), ef_f(i), (uint32_t)j,
                             (uint32_t)kk, (uint32_t)l };
    return (void *)(uintptr_t)gate_call(0x429a20u, gate_sp_ef(k, below), 0, v, 12);
}
/* 0x4b1fd0 (cdecl, 22 arguments; EAX the GoXx, unread) */
static void *ef_xx(int k, uint32_t below, gplayer *o, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz,
                   float f10, float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19,
                   float f20, float f21, float f22)
{
    const uint32_t v[22] = { A(o), (uint32_t)b, (uint32_t)kind, ef_f(x), ef_f(y), ef_f(z), ef_f(dx), ef_f(dy), ef_f(dz), ef_f(f10),
                             ef_f(f11), ef_f(f12), ef_f(f13), ef_f(f14), (uint32_t)i15, (uint32_t)i16, (uint32_t)i17, ef_f(f18),
                             ef_f(f19), ef_f(f20), ef_f(f21), ef_f(f22) };
    return (void *)(uintptr_t)gate_call(0x4b1fd0u, gate_sp_ef(k, below), 0, v, 22);
}
/* 0x4432f0 (cdecl: a sound at a point) */
static void ef_se(int k, uint32_t below, int32_t id, const float *at)
{
    const uint32_t v[2] = { (uint32_t)id, A(at) };
    gate_call(0x4432f0u, gate_sp_ef(k, below), 0, v, 2);
}
/* the ported motion start 0x405d30 from a routine (its entry context: the routine's entry ESP − depth) */
static int32_t ef_start(int k, uint32_t depth, gchan *c, gplayer *a, int32_t n)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_EN) rh_fatal("gates: an enemy AI's motion start outside its routine (f %d)", k);
    g_enfg[k]++;
    gc_push(GC_MSTART, g_gc_esp[g_gc_n - 1] - depth);
    const int32_t r = mot_start(c, a, n);
    gc_pop();
    return r;
}
#define EF_TURN(name, k, below)                                                                                                  \
    static void name(float *out, const float *from, const float *v, const float *to, float max) { ef_turn(k, below, out, from, v, to, max); }
#define EF_AIM(name, k, below)                                                                                                   \
    static uint8_t name(float *out, float speed, float g, const float *from, const float *to, uint8_t high)                    \
    { return ef_aim(k, below, out, speed, g, from, to, high); }
#define EF_SPAWN(name, k, below)                                                                                                 \
    static gplayer *name(gplayer *o, int32_t kind, float x, float y, float z, uint32_t level)                                   \
    { return ef_spawn(k, below, o, kind, x, y, z, level); }
#define EF_PT(name, k, below)                                                                                                    \
    static void *name(uint32_t n, int32_t tex, uint32_t rgba, int32_t add, int32_t e, int32_t f, const float *pos, float size,  \
                      float g, float h, float i, int32_t j)                                                                       \
    { return ef_pt(k, below, n, tex, rgba, add, e, f, pos, size, g, h, i, j); }
#define EF_FX(name, k, below)                                                                                                    \
    static void *name(int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f, const void *g,  \
                      float h, float i, int32_t j, int32_t kk, int32_t l)                                                          \
    { return ef_fx(k, below, id, pos, rot, scale, e, f, g, h, i, j, kk, l); }
#define EF_XX(name, k, below)                                                                                                    \
    static void *name(gplayer *o, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz, float f10,  \
                      float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19,   \
                      float f20, float f21, float f22)                                                                           \
    { return ef_xx(k, below, o, b, kind, x, y, z, dx, dy, dz, f10, f11, f12, f13, f14, i15, i16, i17, f18, f19, f20, f21, f22); }
#define EF_SE(name, k, below) static void name(int32_t id, const float *at) { ef_se(k, below, id, at); }
#define EF_START(name, k, depth) static int32_t name(gchan *c, gplayer *a, int32_t n) { return ef_start(k, depth, c, a, n); }
EF_TURN(b_ef_turn_458560, 0, 0x38)        /* 0x458560 → 0x41f8a0 */
EF_XX(b_ef_xx_458638, 1, 0x38)            /* 0x458638 → 0x4b1fd0 */
EF_FX(b_ef_fx_45d50a, 2, 0x3c)            /* 0x45d50a → 0x429a20 */
EF_FX(b_ef_fx_45d55c, 3, 0x3c)            /* 0x45d55c → 0x429a20 */
EF_SPAWN(b_ef_sp_45d659, 4, 0x3c)         /* 0x45d659 → 0x453e80 */
EF_SPAWN(b_ef_sp_45d822, 5, 0x3c)         /* 0x45d822 → 0x453e80 */
EF_SPAWN(b_ef_sp_45d86f, 6, 0x3c)         /* 0x45d86f → 0x453e80 */
EF_XX(b_ef_xx_45d975, 7, 0x3c)            /* 0x45d975 → 0x4b1fd0 */
EF_XX(b_ef_xx_45da9e, 8, 0x3c)            /* 0x45da9e → 0x4b1fd0 */
EF_SPAWN(b_ef_sp_45dd77, 9, 0x28)         /* 0x45dd77 → 0x453e80 */
EF_SE(b_ef_se_45e0ae, 10, 0x28)           /* 0x45e0ae → 0x4432f0 */
EF_XX(b_ef_xx_45e136, 11, 0x28)           /* 0x45e136 → 0x4b1fd0 */
EF_TURN(b_ef_turn_45e700, 12, 0x38)       /* 0x45e700 → 0x41f8a0 */
EF_XX(b_ef_xx_45e7d8, 13, 0x38)           /* 0x45e7d8 → 0x4b1fd0 */
EF_AIM(b_ef_aim_462476, 14, 0x130)        /* 0x462476 → 0x41fdc0 */
EF_PT(b_ef_pt_462662, 15, 0x130)          /* 0x462662 → 0x4a7dd0 */
EF_PT(b_ef_pt_462a15, 16, 0x130)          /* 0x462a15 → 0x4a7dd0 */
EF_FX(b_ef_fx_462add, 17, 0x130)          /* 0x462add → 0x429a20 */
EF_SPAWN(b_ef_sp_465917, 18, 0x28)        /* 0x465917 → 0x453e80 */
EF_SE(b_ef_se_465c4e, 19, 0x28)           /* 0x465c4e → 0x4432f0 */
EF_XX(b_ef_xx_465cd6, 20, 0x28)           /* 0x465cd6 → 0x4b1fd0 */
EF_SPAWN(b_ef_sp_465f8d, 21, 0x24)        /* 0x465f8d → 0x453e80 */
EF_AIM(b_ef_aim_466113, 22, 0x24)         /* 0x466113 → 0x41fdc0 */
EF_SPAWN(b_ef_sp_467d75, 23, 0x14)        /* 0x467d75 → 0x453e80 */
EF_SPAWN(b_ef_sp_469757, 24, 0xf0)        /* 0x469757 → 0x453e80 */
EF_XX(b_ef_xx_46c16c, 25, 0x2c)           /* 0x46c16c → 0x4b1fd0 */
EF_START(b_ef_start_469890, 26, 0xfc)     /* 0x469890 → 0x405d30 (the port) */
EF_START(b_ef_start_4698b3, 27, 0xfc)     /* 0x4698b3 → 0x405d30 (the port) */
#undef EF_TURN
#undef EF_AIM
#undef EF_SPAWN
#undef EF_PT
#undef EF_FX
#undef EF_XX
#undef EF_SE
#undef EF_START
static void bind_enemy_f(void)
{
    g_genemy_f = (genemy_f_refs){ (const uint32_t *)(uintptr_t)0x579a0cu, (int32_t *)(uintptr_t)0x579c5cu,
                                  (const int32_t *)(uintptr_t)0x579c2cu, (const float *)(uintptr_t)0x569a88u,
                                  (uint32_t *)(uintptr_t)0x5a0a4cu, (float *)(uintptr_t)0x5a0a40u,   /* the function statics */
                                  (uint32_t *)(uintptr_t)0x5a0a8cu, (float *)(uintptr_t)0x5a0a80u,
                                  (float *)(uintptr_t)0x579960u, (int32_t *)(uintptr_t)0x579978u };
    g_genemy_f_calls = (genemy_f_calls){ b_ef_turn_458560, b_ef_xx_458638, b_ef_fx_45d50a, b_ef_fx_45d55c, b_ef_sp_45d659,
                                         b_ef_sp_45d822, b_ef_sp_45d86f, b_ef_xx_45d975, b_ef_xx_45da9e, b_ef_sp_45dd77,
                                         b_ef_se_45e0ae, b_ef_xx_45e136, b_ef_turn_45e700, b_ef_xx_45e7d8, b_ef_aim_462476,
                                         b_ef_pt_462662, b_ef_pt_462a15, b_ef_fx_462add, b_ef_sp_465917, b_ef_se_465c4e,
                                         b_ef_xx_465cd6, b_ef_sp_465f8d, b_ef_aim_466113, b_ef_sp_467d75, b_ef_sp_469757,
                                         b_ef_xx_46c16c, b_ef_start_469890, b_ef_start_4698b3 };
}
