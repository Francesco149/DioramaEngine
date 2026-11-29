/* rh_gb7s.inc — GoBoss7 (Galba-Roa): set-up, constructor / destructors, draw, script command (src/gboss7s.c): its retail
 * call gates, the contexts its ported callees with gates of their own need (callee entry = the caller's entry (or aligned
 * base) − the depth at the call − 4: tools/ida/spdelta.py), its refs bound to retail, its hooks' bodies (rows:
 * rh_gb7s_rows.h). Included by rh_hooks.c after rh_gboss.inc (gate_call / gc_push / g_bs); contexts GC_GB7S .. GC_GB7S_END,
 * counters g_bs[200..249]. Contexts:
 *   GC_B7SETUP 0x482310: push ebp; and esp, ~7; SEH; sub esp, 5B8h; 3 pushes; the cookie — depths below ((entry − 4) & ~7).
 *   GC_B7DTOR  0x482130: SEH, sub esp, 8, 4 pushes, the cookie; entered from the deleting destructor 0x482b60 (GC_B7DEL: its
 *              0x482b63, push esi — the destructor's entry = 0x482b60's − 8).
 *   GC_B7CMD   0x495af0: 3 pushes (depth 0xc at its 0x495b01). */
#include "gboss7s.h"
enum { GC_B7SETUP = GC_GB7S, GC_B7DTOR, GC_B7DEL, GC_B7CMD };

/* the ESP retail has at a call site of `kind`'s function (before its arguments are pushed: + 4 × n) */
static uint32_t b7s_site(int k, int kind, uint32_t mask, uint32_t depth, uint32_t n, const char *what)
{
    uint32_t e = 0;
    const int top = g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1;
    if (top == kind) e = g_gc_esp[g_gc_n - 1];
    else if (kind == GC_B7DTOR && top == GC_B7DEL) e = g_gc_esp[g_gc_n - 1] - 8u;
    else rh_fatal("gates: %s outside its function (context %d)", what, top);
    g_bs[k]++;
    return (mask ? ((e - 4u) & mask) : e) - depth + 4u * n;
}
/* the set-up (aligned to 8) */
static mdl_ctx *b_b7s_model(const char *name, int32_t flags, int32_t life)
{
    gc_push(GC_MDLGET, b7s_site(200, GC_B7SETUP, ~7u, 0x5e0, 3, "0x48236c → 0x4e7f80") - 12u - 4u);
    mdl_ctx *r = mdl_get(name, flags, life);
    gc_pop();
    return r;
}
static IDirect3DTexture9 *b_b7s_tex(const char *name, uint32_t fmt, uint32_t mips, int32_t keep, rc_texinfo *info, uint32_t pool)
{
    gc_push(GC_RCTEXLOAD, b7s_site(201, GC_B7SETUP, ~7u, 0x5f8, 6, "0x482888 → 0x4de640") - 24u - 4u);
    IDirect3DTexture9 *r = rc_tex_load(name, fmt, mips, keep, info, pool);
    gc_pop();
    return r;
}
static void b_b7s_anim(ranim_ctl *c, rmesh_ctx *ctx, uint32_t fl)
{ const uint32_t v[2] = { A(ctx), fl }; gate_call(0x4e8b10u, b7s_site(202, GC_B7SETUP, ~7u, 0x5dc, 2, "0x4824c1 → 0x4e8b10"), A(c), v, 2); }
static void b_b7s_rib(rfx_ribbon *e, uint32_t n, uint32_t tex, int32_t c)
{ const uint32_t v[3] = { n, tex, (uint32_t)c }; gate_call(0x4bafc0u, b7s_site(203, GC_B7SETUP, ~7u, 0x5e0, 3, "0x48284e → 0x4bafc0"), A(e), v, 3); }
static int32_t b_b7s_target(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d)
{
    const uint32_t v[6] = { (uint32_t)w, (uint32_t)h, bs_f(a), bs_f(b), bs_f(c), bs_f(d) };
    return (int32_t)gate_call(0x4b9e00u, b7s_site(204, GC_B7SETUP, ~7u, 0x5ec, 6, "0x4828cf → 0x4b9e00"), A(m), v, 6);
}
/* the destructor */
static void b_b7s_dtor(bs7s_boss *o) { gc_push(GC_B7DTOR, b7s_site(205, GC_B7DEL, 0, 0x4, 0, "0x482b63 → 0x482130") - 4u); boss7s_dtor(o); gc_pop(); }
static void b_b7s_release(void *res, int32_t list)
{ gc_push(GC_RCREL, b7s_site(206, GC_B7DTOR, 0, 0x30, 2, "0x4821c7 / 0x4821ea → 0x4dc450") - 8u - 4u); rc_release(res, list); gc_pop(); }
static void b_b7s_mfree(gxx_mirror *m) { gate_call(0x4b9cc0u, b7s_site(207, GC_B7DTOR, 0, 0x28, 0, "0x482235 → 0x4b9cc0"), A(m), NULL, 0); }
static void b_b7s_mfree2(gxx_mirror *m) { gate_call(0x4b9cc0u, b7s_site(208, GC_B7DTOR, 0, 0x28, 0, "0x482241 → 0x4b9cc0"), A(m), NULL, 0); }
static void b_b7s_ctl_free(ranim_ctl *c) { gate_call(0x4e85a0u, b7s_site(209, GC_B7DTOR, 0, 0x28, 0, "0x48225e → 0x4e85a0"), A(c), NULL, 0); }
static void b_b7s_pctl_free(ranim_ctl *c) { (void)c; rh_fatal("gb7s: GoBoss7's members' destructor 0x4820e0 (the unwinding) under rhost"); }
/* the command entry */
static void b_b7s_queue(wg_bqueue *q, const int32_t *d, uint32_t n, gobj *boss)
{ const uint32_t v[3] = { A(d), n, A(boss) }; gate_call(0x48d520u, b7s_site(210, GC_B7CMD, 0, 0xc, 3, "0x495b01 → 0x48d520"), A(q), v, 3); }

static void gb7s_bind(void)
{
    g_bs7s.seq = (uint32_t *)(uintptr_t)0x5a1300u;
    g_bs7s.mirror_tex = (uint32_t *)(uintptr_t)0x5e6190u;
    g_bs7s.load_code = (const int32_t *)(uintptr_t)0x5e64ccu;
    g_bs7s.difficulty = (const int32_t *)(uintptr_t)0x579c2cu;
    g_bs7s.vt = (const gobj_vt *)(uintptr_t)0x532950u;
    g_bs7s.models = (const char *const *)(uintptr_t)0x5329a8u;
    g_bs7s_calls = (bs7s_calls){ b_b7s_model, b_b7s_tex, b_b7s_anim, b_b7s_rib, b_b7s_target, b_b7s_dtor, b_b7s_release,
                                 b_b7s_mfree, b_b7s_mfree2, b_b7s_ctl_free, b_b7s_pctl_free, b_b7s_queue };
}

static void rep_gb7s(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    void *p0 = (void *)(uintptr_t)f->a[0], *p1 = (void *)(uintptr_t)f->a[1];
    switch (f->h->va) {
    case 0x482310u: gc_push(GC_B7SETUP, f->esp); boss7s_setup(o); gc_pop(); break;
    case 0x482130u: gc_push(GC_B7DTOR, f->esp); boss7s_dtor(o); gc_pop(); break;
    case 0x4820e0u: boss7s_parts_dtor(o); break;
    case 0x482bd0u: f->r_eax = A(boss7s_new(o)); break;
    case 0x482b80u: f->r_eax = A(boss7s_parts_new(o)); break;
    case 0x482b60u: gc_push(GC_B7DEL, f->esp); f->r_eax = A(boss7s_delete((gobj *)o, (int32_t)f->a[0])); gc_pop(); break;
    case 0x482930u: boss7s_draw(p0, p1); break;
    case 0x495af0u: gc_push(GC_B7CMD, f->esp); boss7s_cmd(o, (const int32_t *)p0, f->a[1]); gc_pop(); break;
    case 0x4baf60u: f->r_eax = A(ribbon_new(o)); break;
    case 0x4baf80u: ribbon_free(o); break;
    default: rh_fatal("rep_gb7s: no row %08x", f->h->va);
    }
}
