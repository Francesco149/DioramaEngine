/* rh_gdtor.inc — included by rh_hooks.c after rh_gminit.inc: src/gdtor.c — the GoBase classes' destructors and scalar deleting
 * destructors (vtable slot 1: the sweeps' gated `push 1; call [vt+4]` and retail's own deletes land here) and their shared
 * callees. Entry hooks; a body's context = its entry ESP (a deleting destructor's hook pushes its body's: entry − 0x4 − 4, the
 * call's depth in every one of them); the shared callees through DT_PARENT (callee entry = caller entry − depth − 4). Retail
 * gates: the mesh parts' destructor 0x4ead20, the controllers' 0x4e85a0, operator delete 0x4f5f4d, the movie's release
 * 0x425d70, the cursor warp 0x434c00, Steam's items stat 0x4c03c0; the ported rc_release / bgm_play / xx_blood entered with the
 * context a retail call gives them; DeleteDC through retail's import. 14 scrub-before sites. */
#include "gdtor.h"
static const struct { int kind, parent; uint32_t depth; } DT_PARENT[] = {
    { GC_DT_EFFCHK, GC_DT_EFF, 0x18 },    /* 0x428146 */
    { GC_DT_BAR, GC_DT_MAIN2, 0x18 },     /* 0x49bb01 */
    { GC_DT_SPR, GC_DT_MAIN2, 0x18 },     /* 0x49baf2 */
    { GC_DT_BAR, GC_DT_SHOP2, 0x18 },     /* 0x49ca2f */
    { GC_DT_SPR, GC_DT_SHOP2, 0x18 },     /* 0x49c9ee */
};
static int dt_try(int kind, uint32_t *out, int depth)
{
    if (g_gc_n && (int)g_gc_kind[g_gc_n - 1] == kind) { *out = g_gc_esp[g_gc_n - 1]; return 1; }
    if (depth > 3) return 0;
    for (size_t i = 0; i < sizeof DT_PARENT / sizeof DT_PARENT[0]; i++) {
        uint32_t e;
        if (DT_PARENT[i].kind != kind || !dt_try(DT_PARENT[i].parent, &e, depth + 1)) continue;
        *out = e - DT_PARENT[i].depth - 4u;
        return 1;
    }
    return 0;
}
static long g_dtg[24];
/* the ESP at a call site of `kind`'s function at `depth` (before its n arguments) */
static uint32_t dt_site(int k, int kind, uint32_t depth, uint32_t n, const char *what)
{
    uint32_t e;
    if (!dt_try(kind, &e, 0)) rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_dtg[k]++;
    return e - depth + 4u * n;
}
static void dt_rel(uint32_t sp, void *res, int32_t list) { gc_push(GC_RCREL, sp - 8u - 4u); rc_release(res, list); gc_pop(); }
static uint8_t b_dt_blood(uint32_t n, uint32_t rgb, int32_t step, int32_t life, float lo, float hi, const float *at, float r, int32_t keep, int32_t white)
{
    gc_push(GC_XN_BLOOD, dt_site(0, GC_DT_EFFCHK, 0x28, 10, "0x426e5c → 0x4aaa60") - 0x28u - 4u);
    const uint8_t res = xx_blood(n, rgb, step, life, lo, hi, at, r, keep, white);
    gc_pop();
    return res;
}
static void b_dt_mesh_release(void *res, int32_t list) { dt_rel(dt_site(1, GC_DT_MESH, 0x30, 2, "0x48ef28 → 0x4dc450"), res, list); }
#define DT_PART(name, k, what) static void name(void *p) { gate_call(0x4ead20u, dt_site(k, GC_DT_MESH, 0x28, 0, what), A(p), NULL, 0); }
DT_PART(b_dt_part_410a, 2, "0x48ef42 → 0x4ead20")
DT_PART(b_dt_part_424a, 2, "0x48ef4f → 0x4ead20")
DT_PART(b_dt_part_438a, 2, "0x48ef5c → 0x4ead20")
DT_PART(b_dt_part_438b, 2, "0x48ef68 → 0x4ead20")
DT_PART(b_dt_part_424b, 2, "0x48ef74 → 0x4ead20")
DT_PART(b_dt_part_410b, 2, "0x48ef80 → 0x4ead20")
#undef DT_PART
static void b_dt_mesh_ctl(struct ranim_ctl *c) { gate_call(0x4e85a0u, dt_site(3, GC_DT_MESH, 0x28, 0, "0x48ef9f → 0x4e85a0"), A(c), NULL, 0); }
static void b_dt_script_file_delete(void *p) { const uint32_t a[1] = { A(p) }; gate_call(0x4f5f4du, dt_site(4, GC_DT_SCRIPT, 0x20, 1, "0x491607 → 0x4f5f4d"), 0, a, 1); }
static void b_dt_movie_free(void *m) { gate_call(0x425d70u, dt_site(5, GC_DT_DEMO, 0x1c, 0, "0x498703 → 0x425d70"), A(m), NULL, 0); }
static void b_dt_movie_delete(void *p) { const uint32_t a[1] = { A(p) }; gate_call(0x4f5f4du, dt_site(6, GC_DT_DEMO, 0x20, 1, "0x498709 → 0x4f5f4d"), 0, a, 1); }
static void b_dt_demo_release(void *res, int32_t list) { dt_rel(dt_site(7, GC_DT_DEMO, 0x24, 2, "0x498726 → 0x4dc450"), res, list); }
static int32_t dt_warp(uint32_t sp, void *cur, int32_t x, int32_t y, int32_t a, int32_t b)
{ const uint32_t v[4] = { (uint32_t)x, (uint32_t)y, (uint32_t)a, (uint32_t)b }; return (int32_t)gate_call(0x434c00u, sp, A(cur), v, 4); }
static int32_t b_dt_main2_warp(void *c, int32_t x, int32_t y, int32_t a, int32_t b) { return dt_warp(dt_site(8, GC_DT_MAIN2, 0x28, 4, "0x49baed → 0x434c00"), c, x, y, a, b); }
static void b_dt_main2_stat(void) { gate_call(0x4c03c0u, dt_site(9, GC_DT_MAIN2, 0x18, 0, "0x49bb06 → 0x4c03c0"), 0, NULL, 0); }
static void b_dt_shop2_bgm(int32_t id, int32_t a) { gc_push(GC_BGM, dt_site(10, GC_DT_SHOP2, 0x20, 2, "0x49c9ca → 0x43df10") - 8u - 4u); bgm_play(id, a); gc_pop(); }
static int32_t b_dt_shop2_warp(void *c, int32_t x, int32_t y, int32_t a, int32_t b) { return dt_warp(dt_site(11, GC_DT_SHOP2, 0x28, 4, "0x49c9e9 → 0x434c00"), c, x, y, a, b); }
static void b_dt_shop2_rel_back(void *res, int32_t list) { dt_rel(dt_site(12, GC_DT_SHOP2, 0x20, 2, "0x49ca01 → 0x4dc450"), res, list); }
static void b_dt_shop2_rel_panel(void *res, int32_t list) { dt_rel(dt_site(13, GC_DT_SHOP2, 0x28, 2, "0x49ca18 → 0x4dc450"), res, list); }
static void b_dt_shop2_stat(void) { gate_call(0x4c03c0u, dt_site(14, GC_DT_SHOP2, 0x18, 0, "0x49ca34 → 0x4c03c0"), 0, NULL, 0); }
static void b_dt_bar_release(void *res, int32_t list) { dt_rel(dt_site(15, GC_DT_BAR, 0xc, 2, "0x416f3c → 0x4dc450"), res, list); }
static void b_dt_sprite_release(void *res, int32_t list) { dt_rel(dt_site(16, GC_DT_SPR, 0xc, 2, "0x424ebb → 0x4dc450"), res, list); }
static void gdtor_bind(void)
{
    g_gdtor.cursor = (struct rcursor *)(uintptr_t)0x578c18u;
    g_gdtor_calls = (gdtor_calls){ b_dt_blood, b_dt_mesh_release, b_dt_part_410a, b_dt_part_424a, b_dt_part_438a, b_dt_part_438b,
                                   b_dt_part_424b, b_dt_part_410b, b_dt_mesh_ctl, b_dt_script_file_delete, b_dt_movie_free,
                                   b_dt_movie_delete, b_dt_demo_release, b_dt_main2_warp, b_dt_main2_stat, b_dt_shop2_bgm,
                                   b_dt_shop2_warp, b_dt_shop2_rel_back, b_dt_shop2_rel_panel, b_dt_shop2_stat, b_dt_bar_release,
                                   b_dt_sprite_release, *(BOOL (WINAPI *const *)(HDC))(uintptr_t)0x52b04cu };
}
static long g_dth[H_DT_LAST - H_DT_FIRST + 1];
#define DT_DEL(fn, kind) do { gc_push(kind, f->esp - 0x4u - 4u); f->r_eax = A(fn((gobj *)o, (int32_t)f->a[0])); gc_pop(); } while (0)
static void rep_dt(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    g_dth[f->h - &H[H_DT_FIRST]]++;
    switch (f->h - H) {
    case H_DT_RT_RELEASE: rt_release(o); break;
    case H_DT_CHAN_TEXT_FREE: chan_text_free(); break;
    case H_DT_SPRITE_TEX_FREE: gc_push(GC_DT_SPR, f->esp); sprite_tex_free(); gc_pop(); break;
    case H_DT_INFOBAR_TEX_FREE: gc_push(GC_DT_BAR, f->esp); infobar_tex_free(o); gc_pop(); break;
    case H_DT_EFFECT_CHECK: gc_push(GC_DT_EFFCHK, f->esp); f->r_eax = (f->r_eax & ~0xffu) | effect_check(o); gc_pop(); break;
    case H_DT_EFFECT_DTOR: gc_push(GC_DT_EFF, f->esp); effect_dtor(o); gc_pop(); break;
    case H_DT_EFFECT_DELETE: DT_DEL(effect_delete, GC_DT_EFF); break;
    case H_DT_LOCUS_DTOR: locus_dtor(o); break;
    case H_DT_LOCUS_DELETE: f->r_eax = A(locus_delete((gobj *)o, (int32_t)f->a[0])); break;
    case H_DT_MESH_DTOR: gc_push(GC_DT_MESH, f->esp); mesh_dtor(o); gc_pop(); break;
    case H_DT_MESH_DELETE: DT_DEL(mesh_delete, GC_DT_MESH); break;
    case H_DT_PARTICLE_DTOR: particle_dtor(o); break;
    case H_DT_PARTICLE_DELETE: f->r_eax = A(particle_delete((gobj *)o, (int32_t)f->a[0])); break;
    case H_DT_POPUP_DTOR: popup_dtor(o); break;
    case H_DT_POPUP_DELETE: f->r_eax = A(popup_delete((gobj *)o, (int32_t)f->a[0])); break;
    case H_DT_SCRIPT_DTOR: gc_push(GC_DT_SCRIPT, f->esp); script_dtor(o); gc_pop(); break;
    case H_DT_SCRIPT_DELETE: DT_DEL(script_delete, GC_DT_SCRIPT); break;
    case H_DT_SKY_DELETE: f->r_eax = A(sky_delete((gobj *)o, (int32_t)f->a[0])); break;
    case H_DT_DEMO_DTOR: gc_push(GC_DT_DEMO, f->esp); demo_dtor(o); gc_pop(); break;
    case H_DT_DEMO_DELETE: DT_DEL(demo_delete, GC_DT_DEMO); break;
    case H_DT_DIALOG_DTOR: dialog_dtor(o); break;
    case H_DT_DIALOG_DELETE: f->r_eax = A(dialog_delete((gobj *)o, (int32_t)f->a[0])); break;
    case H_DT_MAIN2_DTOR: gc_push(GC_DT_MAIN2, f->esp); main2_dtor(o); gc_pop(); break;
    case H_DT_MAIN2_DELETE: DT_DEL(main2_delete, GC_DT_MAIN2); break;
    case H_DT_SHOP2_DTOR: gc_push(GC_DT_SHOP2, f->esp); shop2_dtor(o); gc_pop(); break;
    case H_DT_SHOP2_DELETE: DT_DEL(shop2_delete, GC_DT_SHOP2); break;
    case H_DT_WNDTEXT_DTOR: wndtext_dtor(o); break;
    case H_DT_WNDTEXT_DELETE: f->r_eax = A(wndtext_delete((gobj *)o, (int32_t)f->a[0])); break;
    default: gc_push(GC_WGXXDTOR, f->esp - 0x4u - 4u); f->r_eax = A(xx_delete((gobj *)o, (int32_t)f->a[0])); gc_pop(); break;
    }
}
#undef DT_DEL
static void gdtor_note(void)
{
    if (H[H_DT_FIRST].mode != 2) return;
    rh_log("hook-note destructors: retail-entered:");
    for (int i = 0; i <= H_DT_LAST - H_DT_FIRST; i++) if (g_dth[i]) rh_log(" %s %ld;", H[H_DT_FIRST + i].name, g_dth[i]);
    rh_log("\nhook-note destructors' gated calls:");
    for (int i = 0; i < (int)(sizeof g_dtg / sizeof g_dtg[0]); i++) if (g_dtg[i]) rh_log(" [%d] %ld;", i, g_dtg[i]);
    rh_log("\n");
}
