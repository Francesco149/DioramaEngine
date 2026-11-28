/* rh_gpools.inc — included by rh_hooks.c after rh_gdata.inc: src/gobj.c's pools' build 0x4347d0 (app_init's, once a boot) and
 * its 25 mempool builds (one C body). Entry hook on 0x4347d0 (context GC_POOLS = its entry ESP); each build's CRT calls run
 * on retail's CRT through gates at the ESP retail's call has there: the build's entry = 0x4347d0's entry − 0x10 (every call
 * site's depth) − 4; rand 0x4fb13d at depth 0xc, the mallocs 0x4fb061 at 0x10 / 0x14 (1 argument), _aligned_malloc 0x4fad47
 * at 0x1c (2) — the same in all 25 copies (spdelta). 100 scrub-before sites (rh_scrub.c). The pools 0x559d38 / 0x573548 and
 * the built flag 0x56ed8f bound. */
static long g_gp[4];
static uint32_t gp_build_entry(const char *what)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != GC_POOLS) rh_fatal("gates: %s outside 0x4347d0 (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    return g_gc_esp[g_gc_n - 1] - 0x10u - 4u;
}
static int32_t b_gp_rand(uint32_t va) { g_gp[0]++; return (int32_t)gate_call(0x4fb13du, gp_build_entry("a build's rand") - 0xcu, 0, NULL, 0); }
static void *b_gp_malloc(uint32_t va, int which, uint32_t n)
{
    const uint32_t a[1] = { n };
    g_gp[1 + (which != 0)]++;
    return (void *)(uintptr_t)gate_call(0x4fb061u, gp_build_entry("a build's malloc") - (which ? 0x14u : 0x10u) + 4u, 0, a, 1);
}
static void *b_gp_aligned(uint32_t va, uint32_t n, uint32_t align)
{
    const uint32_t a[2] = { n, align };
    g_gp[3]++;
    return (void *)(uintptr_t)gate_call(0x4fad47u, gp_build_entry("a build's _aligned_malloc") - 0x1cu + 8u, 0, a, 2);
}
static void gpools_bind(void)
{
    g_gpool_calls = (gpool_calls){ b_gp_rand, b_gp_malloc, b_gp_aligned };
    g_gpools = (gpools_refs){ (gpool *)(uintptr_t)0x573548u, (uint8_t *)(uintptr_t)0x56ed8fu };
}
static long g_gph;
static void rep_gp(hframe *f)
{
    g_gph++;
    gc_push(GC_POOLS, f->esp);
    f->r_eax = (uint32_t)pools_build();
    gc_pop();
}
static void gpools_note(void)
{
    if (H[H_GP_BUILD].mode == 2)
        rh_log("hook-note pools_build: %ld builds; gated rand %ld, malloc %ld + %ld, _aligned_malloc %ld\n",
               g_gph, g_gp[0], g_gp[1], g_gp[2], g_gp[3]);
}
