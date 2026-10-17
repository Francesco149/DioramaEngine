/* rh_geffect.inc — included by rh_hooks.c: the retail call gates of src/geffect.c (the effect spawner 0x429a20 and its
 * setup). 0x429a20's entry hook pushes GC_FXNEW with its entry ESP; a gate's ESP = that − the site's frame (before its
 * argument pushes). Every gated site is in 0x429a20's body: push −1 / SEH / fs:0, sub 2Ch, ebx, ebp, esi, edi, cookie
 * (0x4c; the pool allocs' size pushes popped by the thiscall callee, 0x48fd50's argument and the memset's by add esp). The
 * child effects (0x42a370's 0x429a20 calls, ported) are not gates: their pointers push GC_FXNEW at the nested entry, the
 * outer entry − 0x108 (0x429a20's body 0x4c + 0x42a680's 4 arguments + return → its entry − 0x60; push ecx, ebx, ebp, esi
 * + 0x42a370's 4 arguments + return → − 0x24; 0x42a370's frame 0x50 (push −1 / SEH / fs:0, sub 30h, 4 pushes, cookie) +
 * 12 arguments + return → − 0x84). (A replaced 0x42a370 entered from retail 0x42a760 would put its children at its own
 * entry − 0x84.) */
#include "geffect.h"
static long g_fxn[8];                      /* one counter per pointer, in the struct's order */
static uint32_t gate_sp_fxn(int k, uint32_t below)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_FXNEW) rh_fatal("gates: an effect-spawn call site outside 0x429a20 (%d)", k);
    g_fxn[k]++;
    return g_gc_esp[g_gc_n - 1] - below;
}
/* 0x4958c0 (cdecl, 2 arguments: a GoXx for ids 110 / 200) */
static void b_fxn_xx_spawn_429d95(int32_t id, const float *pos)
{
    const uint32_t a[2] = { (uint32_t)id, A(pos) };
    gate_call(0x4958c0u, gate_sp_fxn(0, 0x4c), 0, a, 2);
}
/* 0x4a12e0, ported: xx_new (no gates; EAX o) */
static gxx *fxn_xx_new(int k, void *o) { (void)gate_sp_fxn(k, 0x4c); return xx_new(o); }
static gxx *b_fxn_xx_new_429b5e(void *o) { return fxn_xx_new(1, o); }
static gxx *b_fxn_xx_new_429bab(void *o) { return fxn_xx_new(2, o); }
static gxx *b_fxn_xx_new_429c5d(void *o) { return fxn_xx_new(3, o); }
static gxx *b_fxn_xx_new_429cd9(void *o) { return fxn_xx_new(4, o); }
/* 0x4aa2c0, ported: xx_floor_setup (the attack area from its 11-dword spec) at a retail call's entry context (thiscall, 1
 * argument: the gate's ESP − 8; EAX unread) */
static void b_fxn_xx_setup_429d74(gxx *x, const void *spec)
{
    gc_push(GC_XN_FLOOR, gate_sp_fxn(5, 0x4c) - 8u);
    xx_floor_setup(x, spec);
    gc_pop();
}
/* the ported spawner as a child effect (its entry context: the outer spawner's entry ESP − 0x108; or, under GoParticle's
 * step (rh_gparticle.inc: `GC_FXCHILD`, 0x42a370's own entry ESP), that − 0x84) */
static void *fxn_child(int k, int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                       const void *stats, float h, float i, int32_t j, int32_t kk, int32_t l)
{
    const uint32_t top = g_gc_n ? g_gc_kind[g_gc_n - 1] : 0;
    if (top != GC_FXNEW && top != GC_FXCHILD) rh_fatal("gates: a child effect outside 0x429a20 / 0x42a370 (%d)", k);
    g_fxn[k]++;
    gc_push(GC_FXNEW, g_gc_esp[g_gc_n - 1] - (top == GC_FXCHILD ? 0x84u : 0x108u));
    void *r = fx_spawn(id, pos, rot, scale, under, side, stats, h, i, j, kk, l);
    gc_pop();
    return r;
}
#define FXN_CHILD(name, k)                                                                                                       \
    static void *name(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,          \
                      const void *stats, float h, float i, int32_t j, int32_t kk, int32_t l)                                      \
    { return fxn_child(k, id, pos, rot, scale, under, side, stats, h, i, j, kk, l); }
FXN_CHILD(b_fxn_child_42a40c, 6)          /* 0x42a40c → 0x429a20 */
FXN_CHILD(b_fxn_child_42a4a4, 7)          /* 0x42a4a4 → 0x429a20 */
#undef FXN_CHILD
static void bind_geffect(void)
{
    g_fxnew = (fxnew_refs){ (uint8_t *const *)(uintptr_t)0x578a70u, (uint32_t *)(uintptr_t)0x573524u, (uint32_t *)(uintptr_t)0x5a1d30u,
                            (gpool *)(uintptr_t)0x573548u, (uint32_t *)(uintptr_t)0x5b8fa8u, (const float *)(uintptr_t)0x569aa0u,
                            (const void *)(uintptr_t)0x559bc8u, (const gobj_vt *)(uintptr_t)0x52f810u,
                            (const gobj_vt *)(uintptr_t)0x52f8b0u, (const gobj_vt *)(uintptr_t)0x5334f8u };
    g_fxnew_calls = (fxnew_calls){ b_fxn_xx_spawn_429d95, b_fxn_xx_new_429b5e, b_fxn_xx_new_429bab, b_fxn_xx_new_429c5d,
                                   b_fxn_xx_new_429cd9, b_fxn_xx_setup_429d74, b_fxn_child_42a40c, b_fxn_child_42a4a4 };
}
