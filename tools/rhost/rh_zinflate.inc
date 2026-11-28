/* rh_zinflate.inc — included by rh_hooks.c after rh_gmovie.inc: src/zinflate.c (retail's zlib 1.1.4 inflate,
 * 0x4f2900..0x4f5260) and src/unpack.c's 0x4c1df0 — entry hooks (retail's only caller: the unpack 0x4c1f00, itself
 * retail / gated; the alloc gates land in the hooked zcalloc / zcfree). Gates: every z->zalloc / z->zfree call
 * site (→ zcalloc 0x4f3f10 / zcfree 0x4f3f30 at the site's ESP), zcalloc's calloc 0x4fdf74 and zcfree's _free
 * 0x4fb15f. The checkfn sites call the port's adler32 directly (pure; s->checkfn must be retail's 0x4f3dc0).
 * Port → port calls toward a gate site go through g_zinf_edges / g_unpack_calls: each wrapper pushes the callee's
 * context at the caller's − depth − 4 (blocks_reset has four callers, codes_new two sites at different depths: no
 * unique parent edge). huft_build's stale r (zinflate.h huft_r0): ZI_PAD below. */
#include "zinflate.h"
#include "unpack.h"
#define U(x) ((uint32_t)(uintptr_t)(x))
static long g_zig[40];
static uint32_t zi_ctx(int kind, const char *what)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != kind)
        rh_fatal("gates: %s outside its function (context %d, want %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1, kind);
    return g_gc_esp[g_gc_n - 1];
}
/* a zlib context on top: the port runs for a hooked retail entry (else: the ani_load shadow's private unpack —
 * the host heap, no gates) */
static int zi_live(void) { return g_gc_n && (int)g_gc_kind[g_gc_n - 1] >= GC_ZI_FIRST && (int)g_gc_kind[g_gc_n - 1] <= GC_ZI_LAST; }
static uint32_t zi_site(int k, int kind, uint32_t depth, uint32_t n, const char *what)
{
    g_zig[k]++;
    return zi_ctx(kind, what) - depth + 4u * n;
}
/* the alloc / free sites: gate into the pointer retail calls through (zcalloc / zcfree, or the hooks on them) */
#define ZA(name, k, kind, depth, what) \
    static void *name(zi_alloc_fn fn, void *o, uint32_t n, uint32_t s) \
    { if (!zi_live()) return calloc(n, s); \
      const uint32_t a[3] = { U(o), n, s }; return (void *)(uintptr_t)gate_call(U(fn), zi_site(k, kind, depth, 3, what), 0, a, 3); }
#define ZF(name, k, kind, depth, what) \
    static void name(zi_free_fn fn, void *o, void *p) \
    { if (!zi_live()) { free(p); return; } \
      const uint32_t a[2] = { U(o), U(p) }; gate_call(U(fn), zi_site(k, kind, depth, 2, what), 0, a, 2); }
ZA(b_zi_a_state, 0, GC_ZI_INIT2, 0x14, "0x4f29ef")
ZF(b_zi_f_state, 1, GC_ZI_END, 0xc, "0x4f2970")
ZF(b_zi_f_reset_blens, 2, GC_ZI_BRESET, 0x14, "0x4f300c")
ZA(b_zi_a_blocks, 3, GC_ZI_BNEW, 0x1c, "0x4f3073")
ZA(b_zi_a_hufts, 4, GC_ZI_BNEW, 0x1c, "0x4f308b")
ZF(b_zi_f_new_blocks0, 5, GC_ZI_BNEW, 0x18, "0x4f309d")
ZA(b_zi_a_window, 6, GC_ZI_BNEW, 0x1c, "0x4f30b2")
ZF(b_zi_f_new_hufts, 7, GC_ZI_BNEW, 0x18, "0x4f30c7")
ZF(b_zi_f_new_blocks1, 8, GC_ZI_BNEW, 0x20, "0x4f30cb")
ZA(b_zi_a_blens, 9, GC_ZI_BLOCKS, 0x58, "0x4f3455")
ZF(b_zi_f_blens_done, 10, GC_ZI_BLOCKS, 0x54, "0x4f37b8")
ZF(b_zi_f_blens_bits, 11, GC_ZI_BLOCKS, 0x54, "0x4f3a71")
ZF(b_zi_f_blens_repeat, 12, GC_ZI_BLOCKS, 0x54, "0x4f3b03")
ZF(b_zi_f_blens_dyn, 13, GC_ZI_BLOCKS, 0x54, "0x4f3b5e")
ZF(b_zi_f_free_window, 14, GC_ZI_BFREE, 0x20, "0x4f3d4f")
ZF(b_zi_f_free_hufts, 15, GC_ZI_BFREE, 0x28, "0x4f3d56")
ZF(b_zi_f_free_blocks, 16, GC_ZI_BFREE, 0x30, "0x4f3d5a")
ZA(b_zi_a_codes, 17, GC_ZI_CNEW, 0xc, "0x4f3f4c")
ZF(b_zi_f_codes, 18, GC_ZI_CFREE, 0x8, "0x4f465d")
ZA(b_zi_a_bits_v, 19, GC_ZI_TBITS, 0x18, "0x4f4687")
ZF(b_zi_f_bits_v_over, 20, GC_ZI_TBITS, 0x1c, "0x4f46db")
ZF(b_zi_f_bits_v, 21, GC_ZI_TBITS, 0x1c, "0x4f4705")
ZA(b_zi_a_dyn_v, 22, GC_ZI_TDYN, 0x20, "0x4f4bec")
ZF(b_zi_f_dyn_v_ok, 23, GC_ZI_TDYN, 0x1c, "0x4f4ca0")
ZF(b_zi_f_dyn_v, 24, GC_ZI_TDYN, 0x1c, "0x4f4d14")
#undef ZA
#undef ZF
static void *b_zi_crt_calloc(uint32_t n, uint32_t s)   /* 0x4f3f1a → 0x4fdf74 (cdecl, 2; depth 0x8) */
{ if (!zi_live()) return calloc(n, s); const uint32_t a[2] = { n, s }; return (void *)(uintptr_t)gate_call(0x4fdf74u, zi_site(25, GC_ZI_ZCALLOC, 0x8, 2, "0x4f3f1a"), 0, a, 2); }
static void b_zi_crt_free(void *p)                       /* 0x4f3f35 → 0x4fb15f (cdecl, 1; depth 0x4) */
{ if (!zi_live()) { free(p); return; } const uint32_t a[1] = { U(p) }; gate_call(0x4fb15fu, zi_site(26, GC_ZI_ZCFREE, 0x4, 1, "0x4f3f35"), 0, a, 1); }
static long g_zic;
static uint32_t b_zi_check(zi_check_fn fn, uint32_t adler, const uint8_t *buf, uint32_t len)
{
    if (U(fn) != 0x4f3dc0u) rh_fatal("zinflate: checkfn %08x is not adler32 0x4f3dc0", U(fn));
    g_zic++;
    return zi_adler32(adler, buf, len);
}
/* the port → port edges: the callee's context at the caller's entry − depth − 4 */
static long g_zie[32];
#define EDGE_SP(k, ck, kind, depth, what) (g_zie[k]++, zi_ctx(ck, what) - (depth) - 4u)
#define EDGE(name, k, ck, kind, depth, what, R, fn, P, A) \
    static R name P { if (!zi_live()) return fn A; gc_push(kind, EDGE_SP(k, ck, kind, depth, what)); R r_ = fn A; gc_pop(); return r_; }
#define EDGEV(name, k, ck, kind, depth, what, fn, P, A) \
    static void name P { if (!zi_live()) { fn A; return; } gc_push(kind, EDGE_SP(k, ck, kind, depth, what)); fn A; gc_pop(); }
#define HB_P (const uint32_t *b, uint32_t n, uint32_t s, const uint32_t *d, const uint32_t *e, zi_huft **t, uint32_t *m, \
              zi_huft *hp, uint32_t *hn, uint32_t *v)
#define HB_A (b, n, s, d, e, t, m, hp, hn, v)
EDGE(e_zi_init, 0, GC_ZI_UNPACK, GC_ZI_INIT, 0x4c, "0x4c1e16", int32_t, zi_inflateInit_, (zi_stream *z, const char *v, int32_t n), (z, v, n))
EDGE(e_zi_inflate, 1, GC_ZI_UNPACK, GC_ZI_INFLATE, 0x54, "0x4c1e78", int32_t, zi_inflate, (zi_stream *z, int32_t f), (z, f))
EDGE(e_zi_end_err, 2, GC_ZI_UNPACK, GC_ZI_END, 0x50, "0x4c1eb4", int32_t, zi_inflateEnd, (zi_stream *z), (z))
EDGE(e_zi_end, 3, GC_ZI_UNPACK, GC_ZI_END, 0x50, "0x4c1ee7", int32_t, zi_inflateEnd, (zi_stream *z), (z))
EDGE(e_zi_init2, 4, GC_ZI_INIT, GC_ZI_INIT2, 0x10, "0x4f2aa1", int32_t, zi_inflateInit2_, (zi_stream *z, int32_t w, const char *v, int32_t n), (z, w, v, n))
EDGE(e_zi_init2_bnew, 5, GC_ZI_INIT2, GC_ZI_BNEW, 0x14, "0x4f2a41", zi_blocks *, zi_blocks_new, (zi_stream *z, zi_check_fn c, uint32_t w), (z, c, w))
EDGE(e_zi_init2_end_mem, 6, GC_ZI_INIT2, GC_ZI_END, 0xc, "0x4f2a54", int32_t, zi_inflateEnd, (zi_stream *z), (z))
EDGE(e_zi_init2_reset, 7, GC_ZI_INIT2, GC_ZI_RESET, 0xc, "0x4f2a64", int32_t, zi_inflateReset, (zi_stream *z), (z))
EDGE(e_zi_init2_end_w, 8, GC_ZI_INIT2, GC_ZI_END, 0xc, "0x4f2a72", int32_t, zi_inflateEnd, (zi_stream *z), (z))
EDGEV(e_zi_reset_breset, 9, GC_ZI_RESET, GC_ZI_BRESET, 0x10, "0x4f292d", zi_blocks_reset, (zi_blocks *s, zi_stream *z, uint32_t *c), (s, z, c))
EDGE(e_zi_end_bfree, 10, GC_ZI_END, GC_ZI_BFREE, 0xc, "0x4f2960", int32_t, zi_blocks_free, (zi_blocks *s, zi_stream *z), (s, z))
EDGE(e_zi_inf_blocks, 11, GC_ZI_INFLATE, GC_ZI_BLOCKS, 0x1c, "0x4f2bd7", int32_t, zi_inflate_blocks, (zi_blocks *s, zi_stream *z, int32_t r), (s, z, r))
EDGEV(e_zi_inf_breset, 12, GC_ZI_INFLATE, GC_ZI_BRESET, 0x1c, "0x4f2c18", zi_blocks_reset, (zi_blocks *s, zi_stream *z, uint32_t *c), (s, z, c))
EDGEV(e_zi_breset_cfree, 13, GC_ZI_BRESET, GC_ZI_CFREE, 0x10, "0x4f301d", zi_codes_free, (zi_codes *c, zi_stream *z), (c, z))
EDGEV(e_zi_bnew_breset, 14, GC_ZI_BNEW, GC_ZI_BRESET, 0x1c, "0x4f30f1", zi_blocks_reset, (zi_blocks *s, zi_stream *z, uint32_t *c), (s, z, c))
EDGE(e_zi_blk_cnew_fixed, 15, GC_ZI_BLOCKS, GC_ZI_CNEW, 0x74, "0x4f3204", zi_codes *, zi_codes_new, (uint32_t bl, uint32_t bd, zi_huft *tl, zi_huft *td, zi_stream *z), (bl, bd, tl, td, z))
EDGE(e_zi_blk_tbits, 16, GC_ZI_BLOCKS, GC_ZI_TBITS, 0x60, "0x4f3548", int32_t, zi_trees_bits, (uint32_t *c, uint32_t *bb, zi_huft **tb, zi_huft *hp, zi_stream *z), (c, bb, tb, hp, z))
EDGE(e_zi_blk_tdyn, 17, GC_ZI_BLOCKS, GC_ZI_TDYN, 0x70, "0x4f3774", int32_t, zi_trees_dynamic,
     (uint32_t nl, uint32_t nd, uint32_t *c, uint32_t *bl, uint32_t *bd, zi_huft **tl, zi_huft **td, zi_huft *hp, zi_stream *z), (nl, nd, c, bl, bd, tl, td, hp, z))
EDGE(e_zi_blk_cnew_dyn, 18, GC_ZI_BLOCKS, GC_ZI_CNEW, 0x60, "0x4f379d", zi_codes *, zi_codes_new, (uint32_t bl, uint32_t bd, zi_huft *tl, zi_huft *td, zi_stream *z), (bl, bd, tl, td, z))
EDGEV(e_zi_blk_cfree, 19, GC_ZI_BLOCKS, GC_ZI_CFREE, 0x54, "0x4f381b", zi_codes_free, (zi_codes *c, zi_stream *z), (c, z))
EDGEV(e_zi_bfree_breset, 20, GC_ZI_BFREE, GC_ZI_BRESET, 0x18, "0x4f3d3f", zi_blocks_reset, (zi_blocks *s, zi_stream *z, uint32_t *c), (s, z, c))
EDGE(e_zi_tbits_huft, 21, GC_ZI_TBITS, GC_ZI_HUFT, 0x3c, "0x4f46c0", int32_t, zi_huft_build, HB_P, HB_A)
EDGE(e_zi_tdyn_huft_l, 22, GC_ZI_TDYN, GC_ZI_HUFT, 0x3c, "0x4f4c31", int32_t, zi_huft_build, HB_P, HB_A)
EDGE(e_zi_tdyn_huft_d, 23, GC_ZI_TDYN, GC_ZI_HUFT, 0x3c, "0x4f4c79", int32_t, zi_huft_build, HB_P, HB_A)
#undef EDGE
#undef EDGEV
#undef EDGE_SP
#undef HB_P
#undef HB_A
/* huft_build's r: retail never sets r.word's upper half (and r.base before the first value) — they come from its
 * frame's stale stack, [entry − 0xD8] / [entry − 0xD4]. ZI_PAD 1: take them from retail's stack at huft_build's
 * would-be entry (only right when the dead stack there equals pure retail's); 0: the port's zeros. */
#ifndef ZI_PAD
#define ZI_PAD 0
#endif
static long g_zip[2];
static void b_zi_huft_r0(zi_huft *r)
{
    if (!zi_live()) { memset(r, 0, sizeof *r); return; }
    const uint32_t e = zi_ctx(GC_ZI_HUFT, "huft_build's r");
    const uint32_t w = G32(e - 0xD8u), b = G32(e - 0xD4u);
    g_zip[0]++; g_zip[1] += (w >> 16) != 0;
    r->exop = 0; r->bits = 0; r->pad = ZI_PAD ? (uint16_t)(w >> 16) : 0; r->base = ZI_PAD ? b : 0;
    if (ZI_PAD) { r->exop = (uint8_t)w; r->bits = (uint8_t)(w >> 8); }
}
static void zinflate_bind(void)
{
    zinf_calls *c = &g_zinf_calls;
    c->crt_calloc = b_zi_crt_calloc; c->crt_free = b_zi_crt_free;
    c->a_state = b_zi_a_state; c->f_state = b_zi_f_state;
    c->f_reset_blens = b_zi_f_reset_blens; c->c_reset = b_zi_check;
    c->a_blocks = b_zi_a_blocks; c->a_hufts = b_zi_a_hufts; c->f_new_blocks0 = b_zi_f_new_blocks0;
    c->a_window = b_zi_a_window; c->f_new_hufts = b_zi_f_new_hufts; c->f_new_blocks1 = b_zi_f_new_blocks1;
    c->a_blens = b_zi_a_blens; c->f_blens_done = b_zi_f_blens_done; c->f_blens_bits = b_zi_f_blens_bits;
    c->f_blens_repeat = b_zi_f_blens_repeat; c->f_blens_dyn = b_zi_f_blens_dyn;
    c->f_free_window = b_zi_f_free_window; c->f_free_hufts = b_zi_f_free_hufts; c->f_free_blocks = b_zi_f_free_blocks;
    c->a_codes = b_zi_a_codes; c->f_codes = b_zi_f_codes;
    c->a_bits_v = b_zi_a_bits_v; c->f_bits_v_over = b_zi_f_bits_v_over; c->f_bits_v = b_zi_f_bits_v;
    c->a_dyn_v = b_zi_a_dyn_v; c->f_dyn_v_ok = b_zi_f_dyn_v_ok; c->f_dyn_v = b_zi_f_dyn_v;
    c->c_flush0 = c->c_flush1 = b_zi_check;
    zinf_edges *e = &g_zinf_edges;
    e->init2 = e_zi_init2; e->init2_bnew = e_zi_init2_bnew; e->init2_end_mem = e_zi_init2_end_mem;
    e->init2_reset = e_zi_init2_reset; e->init2_end_w = e_zi_init2_end_w; e->reset_breset = e_zi_reset_breset;
    e->end_bfree = e_zi_end_bfree; e->inf_blocks = e_zi_inf_blocks; e->inf_breset = e_zi_inf_breset;
    e->breset_cfree = e_zi_breset_cfree; e->bnew_breset = e_zi_bnew_breset; e->blk_cnew_fixed = e_zi_blk_cnew_fixed;
    e->blk_tbits = e_zi_blk_tbits; e->blk_tdyn = e_zi_blk_tdyn; e->blk_cnew_dyn = e_zi_blk_cnew_dyn;
    e->blk_cfree = e_zi_blk_cfree; e->bfree_breset = e_zi_bfree_breset; e->tbits_huft = e_zi_tbits_huft;
    e->tdyn_huft_l = e_zi_tdyn_huft_l; e->tdyn_huft_d = e_zi_tdyn_huft_d; e->huft_r0 = b_zi_huft_r0;
    g_unpack_calls = (unpack_calls){ e_zi_init, e_zi_inflate, e_zi_end_err, e_zi_end };
    g_unpack = (unpack_refs){ (uint8_t *)(uintptr_t)0x5c9568u, (uint8_t *)(uintptr_t)0x5b9568u };
    zinf_refs *r = &g_zinf;
    r->zcalloc = (zi_alloc_fn)(uintptr_t)0x4f3f10u;
    r->zcfree = (zi_free_fn)(uintptr_t)0x4f3f30u;
    r->adler32 = (zi_check_fn)(uintptr_t)0x4f3dc0u;
    r->border = (const uint32_t *)(uintptr_t)0x53b160u;
    r->cplens = (const uint32_t *)(uintptr_t)0x53b1e0u;
    r->cplext = (const uint32_t *)(uintptr_t)0x53b260u;
    r->cpdist = (const uint32_t *)(uintptr_t)0x53b2e0u;
    r->cpdext = (const uint32_t *)(uintptr_t)0x53b358u;
    r->mask = (const uint32_t *)(uintptr_t)0x56bfb8u;
    r->fixed_bl = (const uint32_t *)(uintptr_t)0x56adc0u;
    r->fixed_bd = (const uint32_t *)(uintptr_t)0x56adc4u;
    r->fixed_tl = (zi_huft *)(uintptr_t)0x56adc8u;
    r->fixed_td = (zi_huft *)(uintptr_t)0x56bdc8u;
#define M(f, va) r->f = (const char *)(uintptr_t)(va)
    M(msg_need_dict, 0x56ac10u); M(msg_data_check, 0x56ac20u); M(msg_header_check, 0x56ac38u); M(msg_window_size, 0x56ac50u);
    M(msg_method, 0x56ac64u); M(msg_bl_repeat, 0x56ac80u); M(msg_too_many, 0x56ac9cu); M(msg_stored, 0x56acc0u);
    M(msg_block_type, 0x56ace0u); M(msg_lit_code, 0x56ad8cu); M(msg_dist_code, 0x56ada8u); M(msg_bl_incomplete, 0x56bec8u);
    M(msg_bl_over, 0x56beecu); M(msg_ll_incomplete, 0x56bf14u); M(msg_ll_over, 0x56bf34u); M(msg_d_empty, 0x56bf58u);
    M(msg_d_incomplete, 0x56bf7cu); M(msg_d_over, 0x56bf98u);
#undef M
}
static long g_zih[H_ZI_LAST - H_ZI_FIRST + 1];
#define P(i) ((void *)(uintptr_t)a[i])
static void rep_zi(hframe *f)
{
    const uint32_t *a = f->a;
    g_zih[f->h - &H[H_ZI_FIRST]]++;
#define CTX(kind, expr) do { gc_push(kind, f->esp); expr; gc_pop(); } while (0)
    switch (f->h - H) {
    case H_ZI_UNPACK: CTX(GC_ZI_UNPACK, f->r_eax = (uint32_t)unpack_inflate(P(0), (nnk_file *)P(1))); break;
    case H_ZI_RESET: CTX(GC_ZI_RESET, f->r_eax = (uint32_t)zi_inflateReset(P(0))); break;
    case H_ZI_END: CTX(GC_ZI_END, f->r_eax = (uint32_t)zi_inflateEnd(P(0))); break;
    case H_ZI_INIT2: CTX(GC_ZI_INIT2, f->r_eax = (uint32_t)zi_inflateInit2_(P(0), (int32_t)a[1], (const char *)P(2), (int32_t)a[3])); break;
    case H_ZI_INIT: CTX(GC_ZI_INIT, f->r_eax = (uint32_t)zi_inflateInit_(P(0), (const char *)P(1), (int32_t)a[2])); break;
    case H_ZI_INFLATE: CTX(GC_ZI_INFLATE, f->r_eax = (uint32_t)zi_inflate(P(0), (int32_t)a[1])); break;
    case H_ZI_BRESET: CTX(GC_ZI_BRESET, zi_blocks_reset(P(0), P(1), P(2))); break;
    case H_ZI_BNEW: CTX(GC_ZI_BNEW, f->r_eax = U(zi_blocks_new(P(0), (zi_check_fn)P(1), a[2]))); break;
    case H_ZI_BLOCKS: CTX(GC_ZI_BLOCKS, f->r_eax = (uint32_t)zi_inflate_blocks(P(0), P(1), (int32_t)a[2])); break;
    case H_ZI_BFREE: CTX(GC_ZI_BFREE, f->r_eax = (uint32_t)zi_blocks_free(P(0), P(1))); break;
    case H_ZI_ADLER: f->r_eax = zi_adler32(a[0], (const uint8_t *)P(1), a[2]); break;
    case H_ZI_ZCALLOC: CTX(GC_ZI_ZCALLOC, f->r_eax = U(zi_zcalloc(P(0), a[1], a[2]))); break;
    case H_ZI_ZCFREE: CTX(GC_ZI_ZCFREE, zi_zcfree(P(0), P(1))); break;
    case H_ZI_CNEW: CTX(GC_ZI_CNEW, f->r_eax = U(zi_codes_new((uint8_t)a[0], (uint8_t)a[1], P(2), P(3), P(4)))); break;
    case H_ZI_CODES: f->r_eax = (uint32_t)zi_inflate_codes(P(0), P(1), (int32_t)a[2]); break;
    case H_ZI_CFREE: CTX(GC_ZI_CFREE, zi_codes_free(P(0), P(1))); break;
    case H_ZI_TBITS: CTX(GC_ZI_TBITS, f->r_eax = (uint32_t)zi_trees_bits(P(0), P(1), P(2), P(3), P(4))); break;
    case H_ZI_HUFT: CTX(GC_ZI_HUFT, f->r_eax = (uint32_t)zi_huft_build(P(0), a[1], a[2], P(3), P(4), P(5), P(6), P(7), P(8), P(9))); break;
    case H_ZI_TDYN: CTX(GC_ZI_TDYN, f->r_eax = (uint32_t)zi_trees_dynamic(a[0], a[1], P(2), P(3), P(4), P(5), P(6), P(7), P(8))); break;
    case H_ZI_TFIXED: f->r_eax = (uint32_t)zi_trees_fixed(P(0), P(1), P(2), P(3)); break;
    case H_ZI_FLUSH: f->r_eax = (uint32_t)zi_flush(P(0), P(1), (int32_t)a[2]); break;
    case H_ZI_FAST: f->r_eax = (uint32_t)zi_fast(a[0], a[1], P(2), P(3), P(4), P(5)); break;
    default: break;
    }
#undef CTX
}
#undef P
#undef U
static void zinflate_note(void)
{
    if (H[H_ZI_FIRST].mode != 2) return;
    rh_log("hook-note zinflate: retail-entered:");
    for (int i = 0; i <= H_ZI_LAST - H_ZI_FIRST; i++) if (g_zih[i]) rh_log(" %s %ld;", H[H_ZI_FIRST + i].name, g_zih[i]);
    rh_log("\nhook-note zinflate gated:");
    for (int i = 0; i < 40; i++) if (g_zig[i]) rh_log(" [%d] %ld;", i, g_zig[i]);
    rh_log("\nhook-note zinflate edges:");
    for (int i = 0; i < 32; i++) if (g_zie[i]) rh_log(" [%d] %ld;", i, g_zie[i]);
    rh_log("\nhook-note zinflate: checkfn %ld; huft_build r0 %ld (stale word's upper half nonzero %ld, ZI_PAD %d)\n",
           g_zic, g_zip[0], g_zip[1], ZI_PAD);
}
