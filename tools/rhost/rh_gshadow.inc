/* rh_gshadow.inc — included by rh_hooks.c after rh_gxx2.inc (it uses gate_call, gc_push, rh_fatal, A, GC_ADRAW / GC_XX26):
 * the ground shadows (src/gshadow.c). The subtree's only retail call is the decal query's leaf callback (0x4e9a7c `call eax`
 * → retail 0x430bc0: g_gshadow.cb_tris is bound to the retail address, so the gate runs retail's callback and an entry hook
 * on 0x430bc0 the port's); D3DX is imported, every other callee is the port's. Contexts (entry ESPs):
 *   GC_SHADOW  0x426b50 — push ebx, ebp, esi, edi: body = entry − 0x10; its decal call 0x426b81 after 6 argument pushes →
 *              0x431990's entry = entry − 0x2C (its blob call 0x426ba8, 7 pushes: 0x4307e0's entry − 0x30; no gate there);
 *   GC_DECAL   0x431990 — push ebp; and esp, −16; sub esp, 104h; push ebx, esi, edi: body = ((entry − 4) & ~15) − 0x110; its
 *              mesh call 0x431bd7 at the body (the D3DX call before it pops its own 16 bytes), 1 push → 0x48ece0's entry =
 *              body − 8;
 *   GC_MDECAL  0x48ece0 — no frame, a jmp into 0x4e9a50: push esi; the callback call 0x4e9a7c at entry − 4 before its 3
 *              pushes.
 * The ported callers call the port at the entry a retail call would give it (the call site's ESP − 4 × arguments − 4):
 * GoActor's draw step (0x45358a: ((GC_ADRAW − 4) & ~15) − 0x90, 8 arguments) and GoXx sub 26 (0x4a241e / 0x4a2449: GC_XX26 −
 * 0x24, 6 / 7 arguments). rep_gshadow serves the hook rows by retail VA (replace only). */
#include "gshadow.h"
static long g_gsh[16];   /* gates: leaves; the port's calls: decal mesh draw-shadow xx26-table xx26-setup; hooked: put decal blob
                          * mesh cnode cbox to-local set tris */
static uint32_t gate_sp_gsh(int k, int kind, uint32_t below, const char *what)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != (uint32_t)kind)
        rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_gsh[k]++;
    return g_gc_esp[g_gc_n - 1] - below;
}
static float gsh_a(uint32_t b) { float x; memcpy(&x, &b, 4); return x; }
/* 0x4e9a7c `call eax` → the query's callback (cdecl, 3: the leaf list, its count, the user pointer) */
static void b_gsh_leaves(gdecal_cb *fn, const gcpair *pairs, uint32_t n, void *user)
{
    const uint32_t v[3] = { A(pairs), n, A(user) };
    gate_call(A(fn), gate_sp_gsh(0, GC_MDECAL, 4, "the decal's leaf callback"), 0, v, 3);
}
/* the port's calls into its own gated functions: the callee's entry context pushed */
static int32_t b_gsh_decal(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind)   /* 0x426b81 */
{
    gc_push(GC_DECAL, gate_sp_gsh(1, GC_SHADOW, 0x2c, "the shadow's decal call"));
    const int32_t r = shadow_decal(list, rgba, at, size, ground, kind);
    gc_pop();
    return r;
}
static void b_gsh_mesh(gmeshobj *m, gdecal_q *q)                                                                 /* 0x431bd7 */
{
    const uint32_t e = gate_sp_gsh(2, GC_DECAL, 0, "the decal's mesh call");
    gc_push(GC_MDECAL, ((e - 4u) & ~15u) - 0x118u);
    mesh_decal(m, q);
    gc_pop();
}
/* the ported callers calling the port (replacing the retail gates b_ad_shadow in rh_hooks.c, b_xx2_table / b_xx2_setup in
 * rh_gxx2.inc) */
static int32_t b_ad_shadow_p(int32_t list, uint32_t rgba, float *at, float size, float ground, int32_t fade, float *n, int32_t blob)
{                                                                                                                /* 0x45358a */
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_ADRAW) rh_fatal("gates: the draw step's shadow outside 0x452c10");
    g_gsh[3]++;
    gc_push(GC_SHADOW, (((g_gc_esp[g_gc_n - 1] - 4u) & ~15u) - 0x90u) - 0x24u);
    const int32_t r = shadow_put(list, rgba, at, size, ground, fade, n, blob);
    gc_pop();
    return r;
}
static int32_t b_xx2_table_p(int32_t a, uint32_t color, const float *at, float b, float c, int32_t d)            /* 0x4a241e */
{
    gc_push(GC_DECAL, gate_sp_gsh(4, GC_XX26, 0x24, "GoXx sub 26's decal") - 0x1c);
    const int32_t r = shadow_decal(a, color, at, b, c, d);
    gc_pop();
    return r;
}
static int32_t b_xx2_setup_p(int32_t a, uint32_t color, const float *at, float b, float c, int32_t d, const float *e)   /* 0x4a2449 */
{
    (void)gate_sp_gsh(5, GC_XX26, 0x24, "GoXx sub 26's blob");   /* no gate inside: the context checked, none pushed */
    return shadow_blob(a, color, at, b, c, d, e);
}
/* the hook rows (replace only; by retail VA): 0x426b50 / 0x431990 / 0x4307e0 cdecl (pops 0), 0x48ece0 thiscall (4), 0x4e99f0
 * thiscall (4), 0x4e98b0 thiscall (0xC; AL), 0x4300a0 thiscall (0xC), 0x430130 thiscall (8), 0x430bc0 cdecl (0; reached only
 * through the query's pointer: .entry = 1) */
static void rep_gshadow(hframe *f)
{
    const uint32_t *a = f->a;
    void *o = (void *)(uintptr_t)f->ecx;
#define P(i) ((const float *)(uintptr_t)a[i])
    switch (f->h->va) {
    case 0x426b50u:
        g_gsh[6]++;
        gc_push(GC_SHADOW, f->esp);
        f->r_eax = (uint32_t)shadow_put((int32_t)a[0], a[1], P(2), gsh_a(a[3]), gsh_a(a[4]), (int32_t)a[5], P(6), (int32_t)a[7]);
        gc_pop();
        break;
    case 0x431990u:
        g_gsh[7]++;
        gc_push(GC_DECAL, f->esp);
        f->r_eax = (uint32_t)shadow_decal((int32_t)a[0], a[1], P(2), gsh_a(a[3]), gsh_a(a[4]), (int32_t)a[5]);
        gc_pop();
        break;
    case 0x4307e0u:
        g_gsh[8]++;
        f->r_eax = (uint32_t)shadow_blob((int32_t)a[0], a[1], P(2), gsh_a(a[3]), gsh_a(a[4]), (int32_t)a[5], P(6));
        break;
    case 0x48ece0u:   /* retail's 0x431990 / GoXx's attack area 0x4aa2c0 (its own retail callback through the gate) */
        g_gsh[9]++;
        gc_push(GC_MDECAL, f->esp);
        mesh_decal(o, (gdecal_q *)(uintptr_t)a[0]);
        gc_pop();
        break;
    case 0x4e99f0u: g_gsh[10]++; cnode_decal(o, (const gdecal_q *)(uintptr_t)a[0]); break;
    case 0x4e98b0u: g_gsh[11]++; f->r_eax = (f->r_eax & ~0xffu) | cbox_grown(o, P(0), P(1), gsh_a(a[2])); break;
    case 0x4300a0u: g_gsh[12]++; decal_to_local(o, P(0), P(1), (const D3DMATRIX *)(uintptr_t)a[2]); break;
    case 0x430130u: g_gsh[13]++; decal_set(o, P(0), P(1)); break;
    case 0x430bc0u: g_gsh[14]++; decal_tris((const gcpair *)(uintptr_t)a[0], a[1], (void *)(uintptr_t)a[2]); break;
    default: rh_fatal("rep_gshadow: no port for %08x", f->h->va);
    }
#undef P
}
static void note_gshadow(void)
{
    long any = 0;
    for (int i = 0; i < 16; i++) any |= g_gsh[i];
    if (any)
        rh_log("hook-note shadow gates leaves %ld; port calls decal %ld mesh %ld draw-shadow %ld xx26 decal %ld blob %ld; hooked put %ld decal %ld "
               "blob %ld mesh %ld cnode %ld cbox %ld to-local %ld set %ld tris %ld\n", g_gsh[0], g_gsh[1], g_gsh[2], g_gsh[3], g_gsh[4], g_gsh[5],
               g_gsh[6], g_gsh[7], g_gsh[8], g_gsh[9], g_gsh[10], g_gsh[11], g_gsh[12], g_gsh[13], g_gsh[14]);
}
/* after bind_gxx2 (rh_hooks.c binds the draw step's b_ad_shadow_p): GoXx sub 26 calls the port */
static void bind_gshadow(void)
{
    g_gshadow = (gshadow_refs){ (const float *)(uintptr_t)0x559cd8u, (const float *)(uintptr_t)0x559ce8u, (const float *)(uintptr_t)0x569aa0u,
                                (gdecal_cb *)(uintptr_t)0x430bc0u };
    g_gshadow_calls = (gshadow_calls){ b_gsh_decal, b_gsh_mesh, b_gsh_leaves };
    g_gxx_calls.act_table = b_xx2_table_p;
    g_gxx_calls.act_setup = b_xx2_setup_p;
}
