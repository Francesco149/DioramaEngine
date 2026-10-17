/* rh_gxxnew.inc — included by rh_hooks.c: the retail call gates of src/gxxnew.c (GoXx creation) and its port calls that need
 * a context. Contexts (entry ESPs): GC_XN_PROJ (0x4b1fd0), GC_XN_PSET (0x4b1a10), GC_XN_FLOOR (0x4aa2c0), and the decal's
 * three makers, whose 0x4aa2c0 calls (ported) push GC_XN_FLOOR at the nested entry: GC_XN_BLOOD (0x4aaa60), GC_XN_DRIP
 * (0x4aace0), GC_XN_PRINT (0x4aae70). Frames before the site's argument pushes: 0x4b1fd0 push −1 / SEH / fs:0, sub 6Ch, esi,
 * cookie (0x80; the memset's arguments popped: 0x4b1a10's entry = − 0x88); 0x4b1a10 push ebp; and esp, ~0Fh; push −1 / SEH /
 * fs:0, sub 0D8h, ebx, esi, edi, cookie: its body ((entry − 4) & ~0xF) − 0xF4 at both effect calls (0x4b1d46 / 0x4b1d8d:
 * the port spawner at its retail entry, fx_spawn_at; the pool's alloc, 0x4b75f0 and 0x4283c0 are retn-balanced, ftol and
 * the rest run in the port); 0x4aa2c0 push ebp; and esp, ~0Fh; push −1 / SEH / fs:0, sub 188h, ebx, esi, edi, cookie: its
 * body ((entry − 4) & ~0xF) − 0x1A4 (0x42fff0's five arguments popped by its retn 14h), the mesh query 0x48ece0 (ported:
 * gshadow.c mesh_decal) pushing one argument → GC_MDECAL = the body − 8, whose leaf gate (rh_gshadow.inc b_gsh_leaves) runs
 * the query's callback — retail 0x4a2dd0 (g_gxxnew.floor_tris bound to the address), its entry hook the port; 0x4aaa60 push
 * −1 / SEH / fs:0, sub 34h, 4 pushes, cookie (0x54: 0x4aa2c0's entry − 0x5C); 0x4aace0 sub 30h (0x50: − 0x58); 0x4aae70
 * sub 2Ch, cookie only (0x3C: − 0x44). No retail call is left gated in gxxnew.c. rep_gxxnew serves the new hook rows by
 * retail VA (replace only). */
#include "gxxnew.h"
#include "gshadow.h"
static long g_xn[12];                      /* the struct's pointers in order (proj query blood drip print proj-fx proj-fx14); hooked:
                                            * tris aim attack proj wade */
static uint32_t gate_esp_xn(int k, int kind, const char *what)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != (uint32_t)kind) rh_fatal("gates: %s outside its function (%d)", what, k);
    g_xn[k]++;
    return g_gc_esp[g_gc_n - 1];
}
static uint32_t xn_f(float x) { uint32_t b; memcpy(&b, &x, 4); return b; }
/* 0x4b213a → 0x4b1a10, ported: xx_proj_setup at the entry a retail call would give it (0x4b1fd0's frame, the spec pointer,
 * the return address) */
static uint32_t b_xn_proj_4b213a(gxx *x, const gxx_proj_spec *s)
{
    gc_push(GC_XN_PSET, gate_esp_xn(0, GC_XN_PROJ, "0x4b1fd0's set-up") - 0x88u);
    const uint32_t r = xx_proj_setup(x, s);
    gc_pop();
    return r;
}
/* 0x4aa5ba → 0x48ece0, ported: mesh_decal at the entry a retail call would give it (its leaf gate reads GC_MDECAL) */
static void b_xn_floor_query_4aa5ba(gmeshobj *m, gdecal_q *q)
{
    const uint32_t e = gate_esp_xn(1, GC_XN_FLOOR, "the decal's mesh query");
    gc_push(GC_MDECAL, ((e - 4u) & ~0xfu) - 0x1a4u - 8u);
    mesh_decal(m, q);
    gc_pop();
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
/* 0x4b1d46 / 0x4b1d8d → 0x429a20, ported: the port spawner at its retail entry (0x4b1a10's body, 12 arguments) */
static void *xn_pfx(int k, int32_t id, const float *at, const float *rot, const float *scale, int32_t e, int32_t f, const void *g,
                    float h, float i, int32_t j, int32_t kk, int32_t l)
{
    const uint32_t v[12] = { (uint32_t)id, A(at), A(rot), A(scale), (uint32_t)e, (uint32_t)f, A(g), xn_f(h), xn_f(i), (uint32_t)j,
                             (uint32_t)kk, (uint32_t)l };
    const uint32_t sp = ((gate_esp_xn(k, GC_XN_PSET, "the projectile's effect") - 4u) & ~0xfu) - 0xf4u;
    return (void *)(uintptr_t)fx_spawn_at(sp, v);
}
static void *b_xn_pfx_4b1d46(int32_t id, const float *at, const float *rot, const float *scale, int32_t e, int32_t f, const void *g,
                             float h, float i, int32_t j, int32_t kk, int32_t l)
{ return xn_pfx(5, id, at, rot, scale, e, f, g, h, i, j, kk, l); }
static void *b_xn_pfx14_4b1d8d(int32_t id, const float *at, const float *rot, const float *scale, int32_t e, int32_t f, const void *g,
                               float h, float i, int32_t j, int32_t kk, int32_t l)
{ return xn_pfx(6, id, at, rot, scale, e, f, g, h, i, j, kk, l); }
/* the hook rows (replace only; by retail VA): 0x4a2dd0 cdecl (pops 0; reached only through the query's pointer: .entry = 1),
 * 0x41fad0 cdecl (0), 0x4b75f0 thiscall (4), 0x4b1a10 thiscall (4; its context GC_XN_PSET), 0x4ae810 thiscall (4) */
static void rep_gxxnew(hframe *f)
{
    const uint32_t *a = f->a;
    gxx *o = (gxx *)(uintptr_t)f->ecx;
#define P(i) ((void *)(uintptr_t)a[i])
    switch (f->h->va) {
    case 0x4a2dd0u: g_xn[7]++; xx_decal_tris(P(0), a[1], P(2)); break;   /* EAX dropped (0x4aa2c0 ignores it) */
    case 0x41fad0u: g_xn[8]++; f->r_eax = A(mat_aim(P(0), P(1), P(2), P(3))); break;
    case 0x4b75f0u: g_xn[9]++; f->r_eax = xx_attack_setup(o, P(0)); break;
    case 0x4b1a10u:
        g_xn[10]++;
        gc_push(GC_XN_PSET, f->esp);
        f->r_eax = xx_proj_setup(o, P(0));
        gc_pop();
        break;
    case 0x4ae810u: g_xn[11]++; f->r_eax = A(xx_wade_setup(o, P(0))); break;
    default: rh_fatal("rep_gxxnew: no port for %08x", f->h->va);
    }
#undef P
}
static void note_gxxnew(void)
{
    long any = 0;
    for (int i = 5; i < 12; i++) any |= g_xn[i];
    if (any)
        rh_log("hook-note goxx creation: port calls proj-fx %ld %ld; hooked tris %ld aim %ld attack %ld proj %ld wade %ld\n", g_xn[5], g_xn[6],
               g_xn[7], g_xn[8], g_xn[9], g_xn[10], g_xn[11]);
}
static void bind_gxxnew(void)
{
    g_gxxnew = (gxxnew_refs){ (uint32_t *)(uintptr_t)0x5b902cu, (const gobj_vt *)(uintptr_t)0x534584u, (const float *)(uintptr_t)0x569ab8u,
                              (const uint8_t *)(uintptr_t)0x5676b3u, (uint32_t *)(uintptr_t)0x5b904cu, (float *)(uintptr_t)0x5b9040u,
                              (void (*)(const gcpair *, uint32_t, void *))(uintptr_t)0x4a2dd0u, (uint32_t *)(uintptr_t)0x5b905cu,
                              (gxx_lightrec *)(uintptr_t)0x568d60u, (int32_t *)(uintptr_t)0x5b9054u, (int32_t *)(uintptr_t)0x5b9050u,
                              (const uint16_t *)(uintptr_t)0x568cd4u, (gxx **)(uintptr_t)0x5b9094u, (const float *)(uintptr_t)0x569aacu,
                              (uint32_t *)(uintptr_t)0x5b9058u, (gxx_lightrec *)(uintptr_t)0x568d10u };
    g_gxxnew_calls = (gxxnew_calls){ b_xn_proj_4b213a, b_xn_floor_query_4aa5ba, b_xn_blood_floor_4aac9e, b_xn_drip_floor_4aae55,
                                     b_xn_print_floor_4aaf4d, b_xn_pfx_4b1d46, b_xn_pfx14_4b1d8d };
}
