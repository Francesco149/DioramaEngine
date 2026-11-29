/* rh_gcache.inc — included by rh_hooks.c after rh_gtables.inc: the resource cache and texture loader (src/gcache.c) and the
 * model (.ymo) loader + DDS decoder (src/gmodel.c). Entry hooks on the roots retail calls — rc_load 0x4dccd0, rc_release
 * 0x4dc450, rc_find 0x4dc000, rc_res 0x4dc0c0, rc_tex_free 0x4de620, rc_tex_load 0x4de640, mdl_get 0x4e7f80, mdl_entry_free
 * 0x4e7fc0, mdl_mats_flag 0x4e6870; everything below them runs as port code (the vector template instances 0x4db*.. stay
 * retail for their other callers: the same element type). Contexts: the roots push their entry ESP; a ported callee's
 * entry is resolved through the call graph (CC_PARENT: callee entry = caller entry − the call's depth − 4; depths:
 * tools/ida/spdelta.py). Retail gates: operator new / delete, the path helper 0x4c3c90, _mbsrchr, the unpack 0x4c1f00 /
 * 0x4c1de0, _aligned_malloc / _aligned_free, the CRT's eh vector destructor iterator 0x4fb2c2 (the model / track
 * destructors 0x4e62a0 / 0x4e6170), the File class. D3DX's texture creation through retail's imports (rhost wraps the
 * textures into fixed-address proxies there). */
#include "gcache.h"
#include "gmodel.h"

static const struct { int kind, parent; uint32_t depth, mask; } CC_PARENT[] = {   /* mask: the caller aligns its frame */
    { GC_RCLOAD, GC_RCTEXLOAD, 0x30 },     /* 0x4de692 */
    { GC_RCTEXLOAD, GC_GD_TEXRES, 0xc },   /* 0x4ded76 (gdevice.c: the post-init / reset's default-pool textures) */
    { GC_GD_TEXRES, GC_GD_TEXALL, 0x14 },  /* 0x4dbddd */
    { GC_GD_TEXALL, GC_GD_POST, 0x0 },     /* 0x40ad10 */
    { GC_GD_TEXALL, GC_GD_RESET, 0x0 },    /* 0x40ae5f */
    { GC_GB_RCINIT, GC_GE_SUB, 0x1c },     /* 0x4d01f7 (gengine.c subsys_startup → the ported rc_init) */
    { GC_RCLOAD, GC_MDLGET, 0x10 },        /* 0x4e7f99 */
    { GC_RCTEX, GC_RCLOAD, 0xac },         /* 0x4dce5d */
    { GC_MDLENTRY, GC_RCLOAD, 0xac },      /* 0x4dce4a */
    { GC_RCPUSH, GC_RCLOAD, 0xac },        /* 0x4dce8b */
    { GC_RCINS, GC_RCPUSH, 0x24 },         /* 0x4dcc03 */
    { GC_RCINSN, GC_RCINS, 0x28 },         /* 0x4dca60 */
    { GC_RCALLOC, GC_RCINSN, 0xc4 },       /* 0x4dc671 */
    { GC_MDLFILE, GC_MDLENTRY, 0x138 },    /* 0x4e80be */
    { GC_MDLPARSE, GC_MDLFILE, 0x154 },    /* 0x4e7d89, 0x4e7e46 */
    { GC_MDLFREE, GC_MDLENTRY, 0x12c },    /* 0x4e80d2 (via the jmp 0x4e7900: the same entry) */
    { GC_MDLFREE, GC_MDLENTFREE, 0x8 },    /* 0x4e7fcd (via 0x4e7900) */
    { GC_MDLFREE, GC_MDLPARSE, 0x20 },     /* 0x4e7936 */
    { GC_MDLTRACK, GC_MDLPARSE, 0x28 },    /* 0x4e7ba4 */
    { GC_RCREL, GC_MDLFREE, 0x24 },        /* 0x4e76d6 */
    { GC_MDLENTFREE, GC_RCREL, 0x18 },     /* 0x4dc50a */
    { GC_MDLMATTEX, GC_MDLFILE, 0x150 },   /* 0x4e7ec0 */
    { GC_RCTEXLOAD, GC_MDLMATTEX, 0x13c }, /* 0x4e64e0 */
    /* ported callers outside the cache (gboss3.c's set-up 0x475930: aligned to 8) */
    { GC_MDLGET, GC_B3SETUP, 0x580, ~7u },     /* 0x47597b, 0x4759fa */
    { GC_RCTEXLOAD, GC_B3SETUP, 0x590, ~7u },  /* 0x475d2a */
    { GC_MDLGET, GC_B1SETUP, 0x9f0, ~7u },     /* 0x4721cc */
    { GC_MDLGET, GC_B4SETUP, 0x598, ~7u },     /* 0x478acc (GoBoss4 = Orjugan's set-up: first run by leg-10) */
    { GC_MDLGET, GC_B5SETUP, 0x590, ~7u },     /* 0x47dde0 (GoBoss5 = Lanaluna's set-up: leg-12a) */
    { GC_RCALLOC, GC_GB_RCR, 0x34 },           /* 0x4dc935 (gboot.c rc_list_reserve) */
    { GC_GB_RCR, GC_GB_RCINIT, 0x20 },         /* 0x4dcc9d (gboot.c rc_init → rc_list_reserve) */
    { GC_RCTEXLOAD, GC_B1SETUP, 0xa08, ~7u },  /* 0x4728c5 */
};
static int cc_try(int kind, uint32_t *out, int depth)
{
    if (g_gc_n && (int)g_gc_kind[g_gc_n - 1] == kind) { *out = g_gc_esp[g_gc_n - 1]; return 1; }
    if (depth > 10) return 0;
    for (size_t i = 0; i < sizeof CC_PARENT / sizeof CC_PARENT[0]; i++) {
        uint32_t e;
        if (CC_PARENT[i].kind != kind || !cc_try(CC_PARENT[i].parent, &e, depth + 1)) continue;
        *out = (CC_PARENT[i].mask ? ((e - 4u) & CC_PARENT[i].mask) : e) - CC_PARENT[i].depth - 4u;
        return 1;
    }
    return 0;
}
static long g_ccg[64];
static uint32_t cc_sp(int k, int kind, uint32_t depth, uint32_t n, const char *what)
{
    uint32_t e;
    if (!cc_try(kind, &e, 0)) rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_ccg[k]++;
    return e - depth + 4u * n;
}
#define U(x) ((uint32_t)(uintptr_t)(x))
/* gcache.c */
static void *b_cc_new(uint32_t n) { const uint32_t a[1] = { n }; return (void *)(uintptr_t)gate_call(0x4f87fau, cc_sp(0, GC_RCALLOC, 0x10, 1, "0x4db524 → 0x4f87fa"), 0, a, 1); }
static void b_cc_delete(void *p) { const uint32_t a[1] = { U(p) }; gate_call(0x4f5f4du, cc_sp(1, GC_RCINSN, 0xc0, 1, "0x4dc733 → 0x4f5f4d"), 0, a, 1); }
static void b_cc_too_long(void) { rh_fatal("gcache: vector<T> too long (0x4dc530)"); }
#define CC_PATH(name, k, what) static void name(char *b, const char *f, const char *e, const char *d) \
    { const uint32_t a[4] = { U(b), U(f), U(e), U(d) }; gate_call(0x4c3c90u, cc_sp(k, GC_RCTEX, 0x314, 4, what), 0, a, 4); }
CC_PATH(b_cc_path_l_c, 2, "0x4de79b → 0x4c3c90") CC_PATH(b_cc_path_l2, 3, "0x4de7fd → 0x4c3c90") CC_PATH(b_cc_path_l, 4, "0x4de88a → 0x4c3c90")
CC_PATH(b_cc_path_h_c, 5, "0x4de8fc → 0x4c3c90") CC_PATH(b_cc_path_h2, 6, "0x4de95e → 0x4c3c90") CC_PATH(b_cc_path_h, 7, "0x4dea07 → 0x4c3c90")
static unsigned char *b_cc_mbsrchr(const unsigned char *s, unsigned int c)
{ const uint32_t a[2] = { U(s), c }; return (unsigned char *)(uintptr_t)gate_call(0x4f71f6u, cc_sp(8, GC_RCTEX, 0x30c, 2, "0x4dead1 → 0x4f71f6"), 0, a, 2); }
static void *b_cc_unpack(void *u, const char *n) { const uint32_t a[1] = { U(n) }; return (void *)(uintptr_t)gate_call(0x4c1f00u, cc_sp(9, GC_RCTEX, 0x308, 1, "0x4deb13 → 0x4c1f00"), U(u), a, 1); }
static void b_cc_unpack_free0(void *u) { gate_call(0x4c1de0u, cc_sp(10, GC_RCTEX, 0x304, 0, "0x4deb33 → 0x4c1de0"), U(u), NULL, 0); }
static void b_cc_unpack_free(void *u) { gate_call(0x4c1de0u, cc_sp(11, GC_RCTEX, 0x304, 0, "0x4dec06 → 0x4c1de0"), U(u), NULL, 0); }
static HRESULT WINAPI b_cc_d3dx_mem(IDirect3DDevice9 *dev, const void *data, UINT size, UINT w, UINT h, UINT mips, DWORD usage, D3DFORMAT fmt,
                                    D3DPOOL pool, DWORD filter, DWORD mfilter, D3DCOLOR key, D3DXIMAGE_INFO *info, PALETTEENTRY *pal,
                                    IDirect3DTexture9 **out)
{
    g_ccg[12]++;
    return (*(HRESULT (WINAPI *volatile *)(IDirect3DDevice9 *, const void *, UINT, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, DWORD, DWORD,
                                           D3DCOLOR, D3DXIMAGE_INFO *, PALETTEENTRY *, IDirect3DTexture9 **))(uintptr_t)0x52b414u)(
        dev, data, size, w, h, mips, usage, fmt, pool, filter, mfilter, key, info, pal, out);
}
static HRESULT WINAPI b_cc_d3dx_file(IDirect3DDevice9 *dev, const char *path, UINT w, UINT h, UINT mips, DWORD usage, D3DFORMAT fmt,
                                     D3DPOOL pool, DWORD filter, DWORD mfilter, D3DCOLOR key, D3DXIMAGE_INFO *info, PALETTEENTRY *pal,
                                     IDirect3DTexture9 **out)
{
    g_ccg[13]++;
    return (*(HRESULT (WINAPI *volatile *)(IDirect3DDevice9 *, const char *, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, DWORD, DWORD,
                                           D3DCOLOR, D3DXIMAGE_INFO *, PALETTEENTRY *, IDirect3DTexture9 **))(uintptr_t)0x52b418u)(
        dev, path, w, h, mips, usage, fmt, pool, filter, mfilter, key, info, pal, out);
}
/* gmodel.c */
static void *cc_amalloc(int k, int kind, uint32_t depth, const char *what, uint32_t n, uint32_t al)
{ const uint32_t a[2] = { n, al }; return (void *)(uintptr_t)gate_call(0x4fad47u, cc_sp(k, kind, depth, 2, what), 0, a, 2); }
static void cc_afree(int k, int kind, uint32_t depth, const char *what, void *p)
{ const uint32_t a[1] = { U(p) }; gate_call(0x4fad2du, cc_sp(k, kind, depth, 1, what), 0, a, 1); }
static void *b_cc_ctx_alloc(uint32_t n, uint32_t al) { return cc_amalloc(14, GC_MDLENTRY, 0x134, "0x4e803e → 0x4fad47", n, al); }
static void b_cc_ctx_free_fail(void *p) { cc_afree(15, GC_MDLENTRY, 0x130, "0x4e80d8 → 0x4fad2d", p); }
static void b_cc_ctx_free_unwind(void *p) { rh_fatal("gmodel: the aligned new's unwind (0x4e7f50) under rhost"); }
static void b_cc_ctx_free_entry(void *p) { cc_afree(16, GC_MDLENTFREE, 0xc, "0x4e7fd3 → 0x4fad2d", p); }
static void *b_cc_nodes_alloc(uint32_t n, uint32_t al) { return cc_amalloc(17, GC_MDLPARSE, 0x28, "0x4e7a2b → 0x4fad47", n, al); }
static void b_cc_nodes_free(void *p) { cc_afree(18, GC_MDLFREE, 0x1c, "0x4e760a → 0x4fad2d", p); }
static void *b_cc_mkeys_alloc(uint32_t n, uint32_t al) { return cc_amalloc(19, GC_MDLTRACK, 0x18, "0x4e77bb → 0x4fad47", n, al); }
/* the eh vector destructor iterator (stdcall: the array, the element size, the count, the destructor) */
static void b_cc_model_dtor(mdl_model *m, uint32_t n)
{ const uint32_t a[4] = { U(m), 0x80u, n, 0x4e62a0u }; gate_call(0x4fb2c2u, cc_sp(20, GC_MDLFREE, 0x28, 4, "0x4e75ef → 0x4fb2c2"), 0, a, 4); }
static void b_cc_track_dtor(ranim_track *t, uint32_t n)
{ const uint32_t a[4] = { U(t), 0x34u, n, 0x4e6170u }; gate_call(0x4fb2c2u, cc_sp(21, GC_MDLFREE, 0x28, 4, "0x4e7631 → 0x4fb2c2"), 0, a, 4); }
static void *b_cc_m_unpack(unpack_buf *u, const char *n)
{ const uint32_t a[1] = { U(n) }; return (void *)(uintptr_t)gate_call(0x4c1f00u, cc_sp(22, GC_MDLFILE, 0x14c, 1, "0x4e7d4f → 0x4c1f00"), U(u), a, 1); }
#define CC_UF(name, k, what) static void name(unpack_buf *u) { gate_call(0x4c1de0u, cc_sp(k, GC_MDLFILE, 0x148, 0, what), U(u), NULL, 0); }
CC_UF(b_cc_m_ufree_fail, 23, "0x4e7d67 → 0x4c1de0") CC_UF(b_cc_m_ufree, 24, "0x4e7d96 → 0x4c1de0") CC_UF(b_cc_m_ufree2, 25, "0x4e7daa → 0x4c1de0")
static int32_t b_cc_fopen(mdl_file *f, const char *n, uint32_t fl)
{ const uint32_t a[2] = { U(n), fl }; return (int32_t)gate_call(0x4c18f0u, cc_sp(26, GC_MDLFILE, 0x150, 2, "0x4e7de5 → 0x4c18f0"), U(f), a, 2); }
#define CC_F0(name, k, fn, what) static void name(mdl_file *f) { gate_call(fn, cc_sp(k, GC_MDLFILE, 0x148, 0, what), U(f), NULL, 0); }
CC_F0(b_cc_fdtor_fail, 27, 0x4c1da0u, "0x4e7dff → 0x4c1da0") CC_F0(b_cc_fclose, 28, 0x4c19b0u, "0x4e7e2e → 0x4c19b0")
CC_F0(b_cc_fdtor, 29, 0x4c1da0u, "0x4e7e6b → 0x4c1da0")
static uint32_t b_cc_fsize(mdl_file *f) { return gate_call(0x4c1cc0u, cc_sp(30, GC_MDLFILE, 0x148, 0, "0x4e7e0b → 0x4c1cc0"), U(f), NULL, 0); }
static int32_t b_cc_fread(mdl_file *f, void *b, uint32_t n, uint32_t *g)
{ const uint32_t a[3] = { U(b), n, U(g) }; return (int32_t)gate_call(0x4c1aa0u, cc_sp(31, GC_MDLFILE, 0x154, 3, "0x4e7e25 → 0x4c1aa0"), U(f), a, 3); }
#undef U

static void gcache_bind(void)
{
    g_rc = (rc_refs){ (rc_list *const *)(uintptr_t)0x5e64c8u, (uint32_t *)(uintptr_t)0x5e64c0u, (int32_t *)(uintptr_t)0x5e64ccu };
    g_mdl = (mdl_refs){ (const void *)(uintptr_t)0x52bdc0u };
    g_rc_calls.model_load = (__typeof__(g_rc_calls.model_load))mdl_entry_load;
    g_rc_calls.model_free = (__typeof__(g_rc_calls.model_free))mdl_entry_free;
    g_rc_calls.too_long = b_cc_too_long;
    g_rc_calls.op_new = b_cc_new;
    g_rc_calls.op_delete = b_cc_delete;
    g_rc_calls.path_l_c = b_cc_path_l_c; g_rc_calls.path_l2 = b_cc_path_l2; g_rc_calls.path_l = b_cc_path_l;
    g_rc_calls.path_h_c = b_cc_path_h_c; g_rc_calls.path_h2 = b_cc_path_h2; g_rc_calls.path_h = b_cc_path_h;
    g_rc_calls.mbsrchr = b_cc_mbsrchr;
    g_rc_calls.unpack = b_cc_unpack;
    g_rc_calls.unpack_free0 = b_cc_unpack_free0;
    g_rc_calls.unpack_free = b_cc_unpack_free;
    g_rc_calls.img_mem = (__typeof__(g_rc_calls.img_mem))mdl_dds_parse;
    g_rc_calls.img_tex_mem = (__typeof__(g_rc_calls.img_tex_mem))mdl_dds_texture;
    g_rc_calls.img_free_mem = (__typeof__(g_rc_calls.img_free_mem))mdl_dds_free;
    g_rc_calls.img_file = (__typeof__(g_rc_calls.img_file))mdl_dds_load;
    g_rc_calls.img_tex_file = (__typeof__(g_rc_calls.img_tex_file))mdl_dds_texture;
    g_rc_calls.img_free_file = (__typeof__(g_rc_calls.img_free_file))mdl_dds_free;
    g_rc_calls.d3dx_mem = b_cc_d3dx_mem;
    g_rc_calls.d3dx_file = b_cc_d3dx_file;
    g_mdl_calls = (mdl_calls){ b_cc_ctx_alloc, b_cc_ctx_free_fail, b_cc_ctx_free_unwind, b_cc_ctx_free_entry, b_cc_nodes_alloc,
                               b_cc_nodes_free, b_cc_mkeys_alloc, b_cc_model_dtor, b_cc_track_dtor, b_cc_m_unpack, b_cc_m_ufree_fail,
                               b_cc_m_ufree, b_cc_m_ufree2, b_cc_fopen, b_cc_fdtor_fail, b_cc_fsize, b_cc_fread, b_cc_fclose, b_cc_fdtor };
}

static long g_cch[16];
#define P(i) ((void *)(uintptr_t)f->a[i])
static void rep_cc(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    g_cch[f->h - &H[H_CC_FIRST]]++;
    switch (f->h - H) {
    case H_CC_LOAD: gc_push(GC_RCLOAD, f->esp); f->r_eax = rc_load(P(0), P(1), (int32_t)f->a[2], (int32_t)f->a[3]); gc_pop(); break;
    case H_CC_REL: gc_push(GC_RCREL, f->esp); rc_release(P(0), (int32_t)f->a[1]); gc_pop(); break;
    case H_CC_FIND: f->r_eax = A(rc_find(f->a[0])); break;
    case H_CC_RES: f->r_eax = A(rc_res(f->a[0], (int32_t)f->a[1])); break;
    case H_CC_TEXFREE: rc_tex_free(o); break;
    case H_CC_TEXLOAD:
        gc_push(GC_RCTEXLOAD, f->esp);
        f->r_eax = A(rc_tex_load(P(0), f->a[1], f->a[2], (int32_t)f->a[3], P(4), f->a[5]));
        gc_pop();
        break;
    case H_CC_MDLGET: gc_push(GC_MDLGET, f->esp); f->r_eax = A(mdl_get(P(0), (int32_t)f->a[1], (int32_t)f->a[2])); gc_pop(); break;
    case H_CC_ENTFREE: gc_push(GC_MDLENTFREE, f->esp); mdl_entry_free(o); gc_pop(); break;
    default: mdl_mats_flag(o); break;
    }
}
#undef P
static void gcache_note(void)
{
    if (H[H_CC_FIRST].mode != 2) return;
    rh_log("hook-note cache / models: retail-entered:");
    for (int i = 0; i <= H_CC_LAST - H_CC_FIRST; i++) if (g_cch[i]) rh_log(" %s %ld;", H[H_CC_FIRST + i].name, g_cch[i]);
    rh_log("\nhook-note cache / models' gates:");
    for (int i = 0; i < 32; i++) if (g_ccg[i]) rh_log(" [%d] %ld;", i, g_ccg[i]);
    rh_log("\n");
}
