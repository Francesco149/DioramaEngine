/* rh_gres.inc — included by rh_hooks.c after rh_gdtor.inc: src/gres.c — the motion controller's set-up / reset 0x4e8b10 /
 * 0x4e85a0, the mirror's render target / release 0x4b9e00 / 0x4b9cc0 (+ the format test 0x4b9d00), the ribbons' mesh / init
 * 0x4bae50 / 0x4bafc0, the collision parts' release chain 0x4ead20 / 0x4e9560 / 0x4e8c60 and the octree load 0x4eaef0, the
 * text object's set-up / clear 0x4df590 / 0x4df2a0. Entry hooks: the ported callers' existing retail gates land here with
 * retail's ESP. Contexts = entry ESPs; the direct calls inside through GR_PARENT, each recursion level through the
 * free_rec / load_rec pointers. Retail gates: _aligned_malloc / _aligned_free, operator new / delete; CreateCompatibleDC
 * through retail's import; D3D through the proxies. */
#include "gres.h"
static const struct { int kind, parent; uint32_t depth; } GR_PARENT[] = {
    { GC_GR_TREE, GC_GR_CPART, 0x8 },     /* 0x4ead44 */
    { GC_GR_NODE, GC_GR_TREE, 0x8 },      /* 0x4e956c */
};
static int gr_try(int kind, uint32_t *out, int depth)
{
    if (g_gc_n && (int)g_gc_kind[g_gc_n - 1] == kind) { *out = g_gc_esp[g_gc_n - 1]; return 1; }
    if (depth > 3) return 0;
    for (size_t i = 0; i < sizeof GR_PARENT / sizeof GR_PARENT[0]; i++) {
        uint32_t e;
        if (GR_PARENT[i].kind != kind || !gr_try(GR_PARENT[i].parent, &e, depth + 1)) continue;
        *out = e - GR_PARENT[i].depth - 4u;
        return 1;
    }
    return 0;
}
static long g_grg[8];
static uint32_t gr_site(int k, int kind, uint32_t depth, uint32_t n, const char *what)
{
    uint32_t e;
    if (!gr_try(kind, &e, 0)) rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_grg[k]++;
    return e - depth + 4u * n;
}
#define U(x) ((uint32_t)(uintptr_t)(x))
static void *b_gr_snap_alloc(uint32_t n, uint32_t al) { const uint32_t a[2] = { n, al }; return (void *)(uintptr_t)gate_call(0x4fad47u, gr_site(0, GC_GR_CTLINIT, 0x14, 2, "0x4e8b60 → 0x4fad47"), 0, a, 2); }
static void b_gr_snap_free(void *p) { const uint32_t a[1] = { U(p) }; gate_call(0x4fad2du, gr_site(1, GC_GR_CTLRESET, 0x8, 1, "0x4e85c2 → 0x4fad2d"), 0, a, 1); }
static void b_gr_tree_delete(void *p) { const uint32_t a[1] = { U(p) }; gate_call(0x4f5f4du, gr_site(2, GC_GR_CPART, 0xc, 1, "0x4ead4a → 0x4f5f4d"), 0, a, 1); }
static void b_gr_root_delete(void *p) { const uint32_t a[1] = { U(p) }; gate_call(0x4f5f4du, gr_site(3, GC_GR_TREE, 0xc, 1, "0x4e9572 → 0x4f5f4d"), 0, a, 1); }
static void b_gr_kid_delete(void *p) { const uint32_t a[1] = { U(p) }; gate_call(0x4f5f4du, gr_site(4, GC_GR_NODE, 0x10, 1, "0x4e8c92 → 0x4f5f4d"), 0, a, 1); }
static void *b_gr_node_new(uint32_t n) { const uint32_t a[1] = { n }; return (void *)(uintptr_t)gate_call(0x4f87fau, gr_site(5, GC_GR_LOAD, 0x14, 1, "0x4eaf7c → 0x4f87fa"), 0, a, 1); }
static void b_gr_free_rec(struct coct_node *n) { gc_push(GC_GR_NODE, gr_site(6, GC_GR_NODE, 0xc, 0, "0x4e8c8c → 0x4e8c60") - 4u); coct_free(n); gc_pop(); }
static int32_t b_gr_load_rec(struct coct_node *n, const uint8_t **src, uint8_t *tris)
{ gc_push(GC_GR_LOAD, gr_site(7, GC_GR_LOAD, 0x18, 2, "0x4eafa2 → 0x4eaef0") - 8u - 4u); const int32_t r = coct_load(n, src, tris); gc_pop(); return r; }
#undef U
static void gres_bind(void)
{
    g_gres = (gres_refs){ (__typeof__(g_gres.render_shadow))(uintptr_t)0x5676b0u, (__typeof__(g_gres.lowreso_shadow))(uintptr_t)0x5676afu,
                          (__typeof__(g_gres.rflags))(uintptr_t)0x5e6188u };
    g_gres_calls = (gres_calls){ b_gr_snap_alloc, b_gr_snap_free, b_gr_tree_delete, b_gr_root_delete, b_gr_kid_delete, b_gr_node_new,
                                 *(HDC (WINAPI *const *)(HDC))(uintptr_t)0x52b044u, b_gr_free_rec, b_gr_load_rec };
}
static long g_grh[H_GR_LAST - H_GR_FIRST + 1];
static float gr_f(uint32_t b) { float x; memcpy(&x, &b, 4); return x; }
static void rep_gr(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    g_grh[f->h - &H[H_GR_FIRST]]++;
    switch (f->h - H) {
    case H_GR_ANIM_CTL_INIT: gc_push(GC_GR_CTLINIT, f->esp); anim_ctl_init(o, (rmesh_ctx *)(uintptr_t)a[0], a[1]); gc_pop(); break;
    case H_GR_ANIM_CTL_RESET: gc_push(GC_GR_CTLRESET, f->esp); anim_ctl_reset(o); gc_pop(); f->r_eax = f->ecx; break;
    case H_GR_MIRROR_FMT_OK: f->r_eax = (uint32_t)mirror_fmt_ok((D3DFORMAT)a[0]); break;
    case H_GR_MIRROR_TARGET: f->r_eax = (uint32_t)mirror_target(o, (int32_t)a[0], (int32_t)a[1], gr_f(a[2]), gr_f(a[3]), gr_f(a[4]), gr_f(a[5])); break;
    case H_GR_MIRROR_RELEASE: mirror_release(o); break;
    case H_GR_RIBBON_MESH: ribbon_mesh((rvert24 *)(uintptr_t)a[0], (uint16_t *)(uintptr_t)a[1], a[2], a[3]); break;
    case H_GR_RIBBON_INIT: ribbon_init(o, a[0], a[1], (int32_t)a[2]); break;
    case H_GR_COCT_FREE: gc_push(GC_GR_NODE, f->esp); coct_free(o); gc_pop(); break;
    case H_GR_COCT_TREE_FREE: gc_push(GC_GR_TREE, f->esp); coct_tree_free(o); gc_pop(); break;
    case H_GR_CPART_FREE: gc_push(GC_GR_CPART, f->esp); cpart_free(o); gc_pop(); break;
    case H_GR_COCT_LOAD: gc_push(GC_GR_LOAD, f->esp); f->r_eax = (uint32_t)coct_load(o, (const uint8_t **)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1]); gc_pop(); break;
    case H_GR_RT_TEX_CLEAR: f->r_eax = (uint32_t)rt_tex_clear(o); break;
    default: f->r_eax = (uint32_t)rt_setup(o, (HFONT)(uintptr_t)a[0], a[1], a[2], (uint8_t)a[3]); break;
    }
}
static void gres_note(void)
{
    if (H[H_GR_FIRST].mode != 2) return;
    rh_log("hook-note gres: retail-entered:");
    for (int i = 0; i <= H_GR_LAST - H_GR_FIRST; i++) if (g_grh[i]) rh_log(" %s %ld;", H[H_GR_FIRST + i].name, g_grh[i]);
    rh_log("\nhook-note gres gated:");
    for (int i = 0; i < 8; i++) if (g_grg[i]) rh_log(" [%d] %ld;", i, g_grg[i]);
    rh_log("\n");
}
