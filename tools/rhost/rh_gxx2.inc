/* rh_gxx2.inc — included by rh_hooks.c: the retail call gates of src/gxx.c's GoXx subs 1, 23 and 26. Each sub's entry hook
 * pushes its context (GC_XX1 / GC_XX23 / GC_XX26) with its entry ESP; a gate's ESP = that − the site's frame (before its
 * argument pushes). Frames: sub 1 FUN_004ad530 sub esp, 268h (the cookie at entry − 4), esi, ebx, ebp, edi — 0x278 at every
 * site; sub 26 FUN_004a20d0 sub esp, 14h, ebx, ebp, edi, esi — 0x24 at every site. Sub 23 FUN_004ac700 has no gate (its
 * callees are ported; `and esp, ~7`: its body ((entry − 4) & ~7) − 0x48). The ported leaves (0x43bbc0 / 0x43bcf0 ripples,
 * 0x427500, 0x43eba0, 0x4b9f70, 0x4b9ff0 and its tail jump 0x4dd840) run in the port: no gate. */
#include "gxx.h"
static long g_xx2[11];                     /* one counter per gate, in the struct's order */
static uint32_t gate_sp_xx2(int k, int kind, uint32_t below)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != kind) rh_fatal("gates: a GoXx sub-%d call site outside its update (%d)", kind == GC_XX1 ? 1 : 26, k);
    g_xx2[k]++;
    return g_gc_esp[g_gc_n - 1] - below;
}
static uint32_t xx2_f(float x) { uint32_t b; memcpy(&b, &x, 4); return b; }
/* 0x4a80b0 (cdecl, 4 arguments: a sparkle GoXx; EAX unread) */
static void xx2_spark(int k, const float *at, float ang, float speed, int32_t water)
{
    const uint32_t v[4] = { A(at), xx2_f(ang), xx2_f(speed), (uint32_t)water };
    gate_call(0x4a80b0u, gate_sp_xx2(k, GC_XX1, 0x278), 0, v, 4);
}
static void b_xx2_spark_rise(const float *at, float ang, float speed, int32_t water) { xx2_spark(0, at, ang, speed, water); }   /* 0x4ad88e */
static uint8_t b_xx2_drop(uint32_t a, int32_t b, float c, float d, const float *at)   /* 0x4add87 → 0x4aace0 (cdecl, 5; AL) */
{
    const uint32_t v[5] = { a, (uint32_t)b, xx2_f(c), xx2_f(d), A(at) };
    return (uint8_t)gate_call(0x4aace0u, gate_sp_xx2(1, GC_XX1, 0x278), 0, v, 5);
}
static void b_xx2_spark(const float *at, float ang, float speed, int32_t water) { xx2_spark(2, at, ang, speed, water); }   /* 0x4ade0d */
static void b_xx2_use(int32_t id, int32_t b)   /* 0x4ae061 → 0x446590 (cdecl, 2) */
{
    const uint32_t v[2] = { (uint32_t)id, (uint32_t)b };
    gate_call(0x446590u, gate_sp_xx2(3, GC_XX1, 0x278), 0, v, 2);
}
static void xx2_stats(int k) { gate_call(0x4c03c0u, gate_sp_xx2(k, GC_XX1, 0x278), 0, NULL, 0); }   /* 0x4c03c0 (no arguments) */
static void b_xx2_stats_emel(void) { xx2_stats(4); }   /* 0x4ae0f5 */
static void *b_xx2_fx(int32_t id, const float *at, const float *rot, const float *scale, int32_t e, int32_t f, void *g, float h,
                      float i, int32_t j, int32_t kk, int32_t l)   /* 0x4ae183 → 0x429a20 (cdecl, 12; EAX unread) */
{
    const uint32_t v[12] = { (uint32_t)id, A(at), A(rot), A(scale), (uint32_t)e, (uint32_t)f, A(g), xx2_f(h), xx2_f(i), (uint32_t)j,
                             (uint32_t)kk, (uint32_t)l };
    return (void *)(uintptr_t)fx_spawn_at(gate_sp_xx2(5, GC_XX1, 0x278), v);   /* the port spawner at its retail entry */
}
static void b_xx2_stats_take(void) { xx2_stats(6); }   /* 0x4ae192 */
static void b_xx2_stats_item(void) { xx2_stats(7); }   /* 0x4ae1d2 */
static void b_xx2_mirror(gxx_mirror *t, gxx_model *m, const float *at, float s, int32_t a, const void *b)   /* 0x4a236a → 0x4ba010
                                                                                   * (thiscall on t, retn 14h) */
{
    const uint32_t v[5] = { A(m), A(at), xx2_f(s), (uint32_t)a, A(b) };
    gate_call(0x4ba010u, gate_sp_xx2(8, GC_XX26, 0x24), A(t), v, 5);
}
static int32_t b_xx2_table(int32_t a, uint32_t color, const float *at, float b, float c, int32_t d)   /* 0x4a241e → 0x431990 (cdecl, 6) */
{
    const uint32_t v[6] = { (uint32_t)a, color, A(at), xx2_f(b), xx2_f(c), (uint32_t)d };
    return (int32_t)gate_call(0x431990u, gate_sp_xx2(9, GC_XX26, 0x24), 0, v, 6);
}
static int32_t b_xx2_setup(int32_t a, uint32_t color, const float *at, float b, float c, int32_t d, const float *e)   /* 0x4a2449 →
                                                                                   * 0x4307e0 (cdecl, 7) */
{
    const uint32_t v[7] = { (uint32_t)a, color, A(at), xx2_f(b), xx2_f(c), (uint32_t)d, A(e) };
    return (int32_t)gate_call(0x4307e0u, gate_sp_xx2(10, GC_XX26, 0x24), 0, v, 7);
}
/* after the g_gxx / g_gxx_calls compound-literal bindings: only the members subs 1 / 23 / 26 added */
static void bind_gxx2(void)
{
    g_gxx.down = (const float *)(uintptr_t)0x5677ccu;
    g_gxx.probe_up = (const float *)(uintptr_t)0x5677d8u;
    g_gxx.airborne = (int32_t *)(uintptr_t)0x5b8fa0u;
    g_gxx.wakes = (gxx_wake *)(uintptr_t)0x5688e8u;
    g_gxx.cb_bill = (void (*)(drawrec *, uint32_t))(uintptr_t)0x4a4a00u;
    g_gxx.cb_bill_shadow = (void (*)(drawrec *, uint32_t))(uintptr_t)0x4a4c20u;
    g_gxx_calls.spark_rise = b_xx2_spark_rise;
    g_gxx_calls.drop = b_xx2_drop;
    g_gxx_calls.spark = b_xx2_spark;
    g_gxx_calls.use_item = b_xx2_use;
    g_gxx_calls.stats_emel = b_xx2_stats_emel;
    g_gxx_calls.effect_take = b_xx2_fx;
    g_gxx_calls.stats_take = b_xx2_stats_take;
    g_gxx_calls.stats_item = b_xx2_stats_item;
    g_gxx_calls.mirror_draw = b_xx2_mirror;
    g_gxx_calls.act_table = b_xx2_table;
    g_gxx_calls.act_setup = b_xx2_setup;
}
