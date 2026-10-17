/* rh_gxxnew.inc — included by rh_hooks.c: the retail call gates of src/gxxnew.c (GoXx creation). The ported functions that
 * keep a gate run under a context of their own, its entry ESP: GC_XN_PROJ (0x4b1fd0), GC_XN_FLOOR (0x4aa2c0), and the
 * decal's three makers, whose 0x4aa2c0 calls (ported) push GC_XN_FLOOR at the nested entry: GC_XN_BLOOD (0x4aaa60),
 * GC_XN_DRIP (0x4aace0), GC_XN_PRINT (0x4aae70). Frames before the site's argument pushes: 0x4b1fd0 push −1 / SEH / fs:0,
 * sub 6Ch, esi, cookie (0x80; the memset's arguments popped); 0x4aa2c0 push ebp; and esp, ~0Fh; push −1 / SEH / fs:0,
 * sub 188h, ebx, esi, edi, cookie: its body ((entry − 4) & ~0xF) − 0x1A4 (0x42fff0's five arguments popped by its retn
 * 14h); 0x4aaa60 push −1 / SEH / fs:0, sub 34h, 4 pushes, cookie (0x54: 0x4aa2c0's entry − 0x5C); 0x4aace0 sub 30h (0x50:
 * − 0x58); 0x4aae70 sub 2Ch, cookie only (0x3C: − 0x44). The rest of gxxnew.c makes no retail call. */
#include "gxxnew.h"
static long g_xn[5];                       /* one counter per pointer, in the struct's order */
static uint32_t gate_esp_xn(int k, int kind, const char *what)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != (uint32_t)kind) rh_fatal("gates: %s outside its function (%d)", what, k);
    g_xn[k]++;
    return g_gc_esp[g_gc_n - 1];
}
/* 0x4b1a10 (thiscall on the GoXx, retn 4: the projectile from its 26-dword spec; EAX returned) */
static uint32_t b_xn_proj_4b213a(gxx *x, const gxx_proj_spec *s)
{
    const uint32_t a[1] = { A(s) };
    return gate_call(0x4b1a10u, gate_esp_xn(0, GC_XN_PROJ, "0x4b1fd0's set-up") - 0x80u, A(x), a, 1);
}
/* 0x48ece0 (thiscall on the first live GoMesh, retn 4: its col_c octree's leaves, then the query's callback 0x4a2dd0) */
static void b_xn_floor_query_4aa5ba(void *mesh, void *q)
{
    const uint32_t a[1] = { A(q) };
    gate_call(0x48ece0u, ((gate_esp_xn(1, GC_XN_FLOOR, "the decal's mesh query") - 4u) & ~0xfu) - 0x1a4u, A(mesh), a, 1);
}
/* the ported 0x4aa2c0 from a decal maker: its context at the entry a retail call would have (the maker's frame + the spec
 * pointer + the return address below the maker's entry) */
static uint32_t xn_floor(int k, int kind, uint32_t below, gxx *x, const gxx_floor_spec *s)
{
    gc_push(GC_XN_FLOOR, gate_esp_xn(k, kind, "a decal maker's 0x4aa2c0 call") - below);
    const uint32_t r = xx_floor_setup(x, s);
    gc_pop();
    return r;
}
static uint32_t b_xn_blood_floor_4aac9e(gxx *x, const gxx_floor_spec *s) { return xn_floor(2, GC_XN_BLOOD, 0x5cu, x, s); }
static uint32_t b_xn_drip_floor_4aae55(gxx *x, const gxx_floor_spec *s) { return xn_floor(3, GC_XN_DRIP, 0x58u, x, s); }
static uint32_t b_xn_print_floor_4aaf4d(gxx *x, const gxx_floor_spec *s) { return xn_floor(4, GC_XN_PRINT, 0x44u, x, s); }
static void bind_gxxnew(void)
{
    g_gxxnew = (gxxnew_refs){ (uint32_t *)(uintptr_t)0x5b902cu, (const gobj_vt *)(uintptr_t)0x534584u, (const float *)(uintptr_t)0x569ab8u,
                              (const uint8_t *)(uintptr_t)0x5676b3u, (uint32_t *)(uintptr_t)0x5b904cu, (float *)(uintptr_t)0x5b9040u,
                              (uint32_t (*)(const void *, uint32_t, void *))(uintptr_t)0x4a2dd0u, (uint32_t *)(uintptr_t)0x5b905cu,
                              (gxx_lightrec *)(uintptr_t)0x568d60u, (int32_t *)(uintptr_t)0x5b9054u, (int32_t *)(uintptr_t)0x5b9050u,
                              (const uint16_t *)(uintptr_t)0x568cd4u };
    g_gxxnew_calls = (gxxnew_calls){ b_xn_proj_4b213a, b_xn_floor_query_4aa5ba, b_xn_blood_floor_4aac9e, b_xn_drip_floor_4aae55,
                                     b_xn_print_floor_4aaf4d };
}
