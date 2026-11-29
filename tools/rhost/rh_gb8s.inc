/* rh_gb8s.inc — GoBoss8 (the Ark): set-up, constructor / destructors, draw, script command (src/gboss8s.c): its retail call
 * gates, the contexts its ported callees with gates of their own need, its refs bound to retail, its hooks' bodies (rows:
 * rh_gb8s_rows.h). Included by rh_hooks.c after rh_gboss.inc (bs_site / bs_f / BS_FX / gate_call / gc_push); contexts
 * GC_GB8S .. GC_GB8S_END, bs_site counters 430..499. Contexts:
 *   GC_B8SETUP 0x487e70: push ebp; and esp, ~7; SEH; sub esp, 6A0h; 3 pushes; the cookie — depths below ((entry − 4) & ~7).
 *   GC_B8DTOR  0x487cf0: SEH, sub esp, 8; 4 pushes; the cookie. GC_B8DEL 0x48b070 (its 0x48b073: depth 4). GC_B8CMD 0x495b30. */
#include "gboss8s.h"
enum { GC_B8SETUP = GC_GB8S, GC_B8DTOR, GC_B8DEL, GC_B8CMD };

/* the set-up (aligned to 8) */
static struct mdl_ctx *b_b8_model(const char *name, int32_t fl, int32_t life)
{
    gc_push(GC_MDLGET, bs_site(436, GC_B8SETUP, ~7u, 0x6d4, 3, "0x487ee6 → 0x4e7f80") - 12u - 4u);
    struct mdl_ctx *r = mdl_get(name, fl, life);
    gc_pop();
    return r;
}
static void b_b8_anim(ranim_ctl *c, rmesh_ctx *ctx, uint32_t fl)
{ const uint32_t v[2] = { A(ctx), fl }; gate_call(0x4e8b10u, bs_site(430, GC_B8SETUP, ~7u, 0x6c4, 2, "0x488271 → 0x4e8b10"), A(c), v, 2); }
BS_FX(b_b8s_fx_orb, 431, GC_B8SETUP, ~7u, 0x6ec, "0x48892e → 0x429a20")
/* the destructor */
static void b_b8_release(void *res, int32_t list)
{ gc_push(GC_RCREL, bs_site(432, GC_B8DTOR, 0, 0x30, 2, "0x487d40 → 0x4dc450") - 8u - 4u); rc_release(res, list); gc_pop(); }
static void b_b8_ctls(ranim_ctl *first, uint32_t stride, int32_t n)
{ const uint32_t v[4] = { A(first), stride, (uint32_t)n, 0x46f600u }; gate_call(0x4fb2c2u, bs_site(433, GC_B8DTOR, 0, 0x38, 4, "0x487dbe → 0x4fb2c2"), 0, v, 4); }
static void b_b8_pctls(ranim_ctl *first, uint32_t stride, int32_t n)
{ (void)first; (void)stride; (void)n; rh_fatal("gboss: GoBoss8's members' destructor 0x487c90 (its constructor's unwinding) under rhost"); }
/* the deleting destructor → the destructor (its entry: 0x48b070's − 8) */
static void b_b8_dtor(bs8_boss *o)
{ gc_push(GC_B8DTOR, bs_site(434, GC_B8DEL, 0, 0x4, 0, "0x48b073 → 0x487cf0") - 4u); boss8s_dtor(o); gc_pop(); }
/* the command entry */
static void b_b8_queue(wg_bqueue *q, const int32_t *d, uint32_t n, gobj *boss)
{ const uint32_t v[3] = { A(d), n, A(boss) }; gate_call(0x48d520u, bs_site(435, GC_B8CMD, 0, 0xc, 3, "0x495b41 → 0x48d520"), A(q), v, 3); }

#define B8P(f, va) g_bs8s.f = (__typeof__(g_bs8s.f))(uintptr_t)(va)
static void gb8s_bind(void)
{
    B8P(seq, 0x5a1320u);
    B8P(fx_on, 0x5a1330u);
    B8P(g_5a133c, 0x5a133cu);
    B8P(g_5a1340, 0x5a1340u);
    B8P(g_5a1348, 0x5a1348u);
    B8P(fx_mtx, 0x5a1c20u);
    B8P(fx_s3, 0x5a1438u);
    B8P(diff, 0x579c2cu);
    B8P(load_code, 0x5e64ccu);
    B8P(vs23, 0x569918u);
    B8P(vt, 0x53308cu);
    g_bs8s_calls = (bs8s_calls){ b_b8_model, b_b8_anim, b_b8s_fx_orb, b_b8_release, b_b8_ctls, b_b8_pctls, b_b8_dtor, b_b8_queue };
}
#undef B8P

static void rep_gb8s(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    void *p0 = (void *)(uintptr_t)f->a[0], *p1 = (void *)(uintptr_t)f->a[1];
    switch (f->h->va) {
    case 0x487e70u: gc_push(GC_B8SETUP, f->esp); boss8s_setup(o); gc_pop(); break;
    case 0x48b090u: f->r_eax = A(boss8s_parts_new(o)); break;
    case 0x487c90u: boss8s_parts_dtor(o); break;
    case 0x48b0f0u: f->r_eax = A(boss8s_new(o)); break;
    case 0x487cf0u: gc_push(GC_B8DTOR, f->esp); boss8s_dtor(o); gc_pop(); break;
    case 0x48b070u: gc_push(GC_B8DEL, f->esp); f->r_eax = A(boss8s_delete((gobj *)o, (int32_t)f->a[0])); gc_pop(); break;
    case 0x48af40u: {                                                 /* the flag left in its second argument's low byte */
        const uint8_t fl = boss8s_draw(p0, p1);
        *(uint8_t *)(uintptr_t)(f->esp + 8u) = fl;
        break;
    }
    case 0x495b30u: gc_push(GC_B8CMD, f->esp); boss8s_cmd(o, (const int32_t *)p0, f->a[1]); gc_pop(); break;
    default: rh_fatal("rep_gb8s: no row %08x", f->h->va);
    }
}
