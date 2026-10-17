/* rh_glocus.inc — included by rh_hooks.c before rh_gmotobj.inc (whose sub-11 call site enters the port here: GC_GL_AIM,
 * xx_aim_setup): the retail call gates of src/glocus.c (GoLocusSword's update, GoXx sub 11's set-up), the context its ported
 * hit test needs, and the hook rows' replace / shadow code (by retail VA). Contexts — the entry ESP of the function whose
 * call sites run next; a call site's ESP = its body (before the site's argument pushes), a callee's entry = that − 4 × its
 * arguments − 4:
 *   GC_GL_UPDATE 0x48dfd0: push ebp; and esp, ~0Fh; push −1 / handler / fs:0, sub esp 218h, ebx esi edi, the cookie — its
 *                body ((entry − 4) & ~0xF) − 0x234: the hit test 0x46f0a0 (ported, 4 arguments) enters at the body − 0x14
 *                (GC_HIT). Reached only through the vtable (slot 2): an entry row.
 *   GC_GL_AIM    0x4b0680: push ebp; push −1 / handler / fs:0, sub esp 78h, ebx esi edi, the cookie (entry − 0x98), then
 *                __alloca_probe_16(0x230) — its body (entry − 0x2C8) & ~0xF, where both 0x4afb30 gates run (one push; the
 *                memset's / 0x449bb0's / the pool's arguments popped by then). Entered from a replaced 0x4b0680 or from
 *                gmotobj.c's 0x4044c0 (rh_gmotobj.inc b_mob_aim: that one's entry − 0x50 − 8).
 * Everything else the two call is ported without gates (0x4ba760, 0x4aa130 → 0x4def10 / 0x4a1540, the pools, 0x4a12e0,
 * 0x4a1390, 0x47e840, 0x429160 → 0x437bd0 / 0x437970, 0x449bb0, the generator, the CRT's floor / ftol / qsort / atan2 / new[],
 * D3DX, draw_alloc). Gated retail call sites (scrub-before) and the retired one: rh_glocus.sites. */
#include "glocus.h"
static long g_glc[12];                    /* gates hit bolt-ahead bolt-chain; hooked update key burst chord aim ground rank */
static uint32_t gate_esp_gl(int k, int kind, const char *what)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != kind)
        rh_fatal("gates: %s outside its function (%d; context %d)", what, k, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_glc[k]++;
    return g_gc_esp[g_gc_n - 1];
}
static uint32_t gl_update_body(uint32_t e) { return ((e - 4u) & ~0xfu) - 0x234u; }
static uint32_t gl_aim_body(uint32_t e) { return (e - 0x2c8u) & ~0xfu; }
static float gl_f(uint32_t v) { float x; memcpy(&x, &v, 4); return x; }
/* 0x48e462 → 0x46f0a0, ported: hit_test at the entry a retail call would give it */
static int32_t b_gl_hit(int32_t pl, void *o, const float *at, float r)
{
    gc_push(GC_HIT, gl_update_body(gate_esp_gl(0, GC_GL_UPDATE, "the locus's hit test")) - 0x14u);
    const int32_t res = hit_test(pl, o, at, r);
    gc_pop();
    return res;
}
/* 0x4b0fd7 / 0x4b1312 → 0x4afb30 (thiscall on the bolt, retn 4: sub 13's set-up from the 17-dword spec; EAX unread) */
static void gl_bolt(int k, gxx *x, const gxx_bolt_spec *s)
{
    const uint32_t v[1] = { A(s) };
    gate_call(0x4afb30u, gl_aim_body(gate_esp_gl(k, GC_GL_AIM, "sub 11's bolt")), A(x), v, 1);
}
static void b_gl_bolt_ahead(gxx *x, const gxx_bolt_spec *s) { gl_bolt(1, x, s); }
static void b_gl_bolt_chain(gxx *x, const gxx_bolt_spec *s) { gl_bolt(2, x, s); }

/* ---- hook rows (by VA; rows to add to rh_hooks.c's table, H_GL_* after H_LISTENER):
 *   { "locus_update", 0x48dfd0u, 0,   NULL,        NULL,         rep_glocus, .entry = 1 }   thiscall; GoLocusSword's slot 2
 *                                                                                           (replace only: allocations, the
 *                                                                                           hit test, draw records)
 *   { "locus_key",    0x4ba760u, 0xc, pre_glocus,  post_glocus,  rep_glocus }               thiscall, 3 arguments; EAX out
 *   { "spark_burst",  0x4aa130u, 0,   NULL,        NULL,         rep_glocus }               cdecl, 10; replace only (pools)
 *   { "rand_chord",   0x4def10u, 0,   pre_glocus,  post_glocus,  rep_glocus }               cdecl, 3 (the generator's state)
 *   { "xx_aim_setup", 0x4b0680u, 4,   NULL,        NULL,         rep_glocus }               thiscall, 1; replace only (pools,
 *                                                                                           new[], gates)
 *   { "aim_ground",   0x4afa30u, 0,   pre_glocus,  post_glocus,  rep_glocus }               cdecl, 1; AL (its static, the
 *                                                                                           pair list's count)
 *   { "aim_rank",     0x4ae7f0u, 0,   NULL,        NULL,         rep_glocus, .entry = 1 }   cdecl, 2; qsort's comparator
 *                                                                                           (reached by pointer) ---- */
static void rep_glocus(hframe *f)
{
    const uint32_t *a = f->a;
    void *o = (void *)(uintptr_t)f->ecx;
#define P(i) ((void *)(uintptr_t)a[i])
    switch (f->h->va) {
    case 0x48dfd0u: g_glc[3]++; gc_push(GC_GL_UPDATE, f->esp); locus_update(o); gc_pop(); break;
    case 0x4ba760u: g_glc[4]++; f->r_eax = A(locus_key(o, P(0), gl_f(a[1]), gl_f(a[2]))); break;
    case 0x4aa130u:
        g_glc[5]++;
        spark_burst(a[0], (int32_t)a[1], (int32_t)a[2], (int32_t)a[3], gl_f(a[4]), P(5), P(6), gl_f(a[7]), gl_f(a[8]), gl_f(a[9]));
        break;                                                          /* EAX unread (its one caller) */
    case 0x4def10u: g_glc[6]++; rand_chord(P(0), P(1), gl_f(a[2])); break;   /* EAX unread */
    case 0x4b0680u: g_glc[7]++; gc_push(GC_GL_AIM, f->esp); xx_aim_setup(o, P(0)); gc_pop(); break;   /* EAX unread */
    case 0x4afa30u: g_glc[8]++; f->r_eax = (f->r_eax & ~0xffu) | aim_ground(P(0)); break;
    case 0x4ae7f0u: g_glc[9]++; f->r_eax = (uint32_t)aim_rank(P(0), P(1)); break;
    default: rh_fatal("rep_glocus: no port for %08x", f->h->va);
    }
#undef P
}
/* the shadowed rows' writes from the state at their entry: the key point; the chord and the generator's state; the ground
 * probe's static and the pair list's count (the casts' own shadows' extra) */
typedef struct { uint8_t *p[4]; size_t n[4]; int k; } gl_regs;
static void gl_add(gl_regs *r, const void *p, size_t n) { if (p && n) { r->p[r->k] = (uint8_t *)(uintptr_t)p; r->n[r->k++] = n; } }
static size_t gl_size(const gl_regs *r) { size_t m = 0; for (int i = 0; i < r->k; i++) m += r->n[i]; return m; }
static void gl_get(uint8_t *b, const gl_regs *r) { for (int i = 0; i < r->k; i++) { memcpy(b, r->p[i], r->n[i]); b += r->n[i]; } }
static void gl_put(const uint8_t *b, const gl_regs *r) { for (int i = 0; i < r->k; i++) { memcpy(r->p[i], b, r->n[i]); b += r->n[i]; } }
static void gl_regions(hframe *f, gl_regs *r)
{
    memset(r, 0, sizeof *r);
    switch (f->h->va) {
    case 0x4ba760u: gl_add(r, (void *)(uintptr_t)f->a[0], 12); break;
    case 0x4def10u: gl_add(r, (void *)(uintptr_t)f->a[0], 12); gl_add(r, g_crandom, sizeof *g_crandom); break;
    case 0x4afa30u: gl_add(r, g_glocus.ground_guard, 4); gl_add(r, g_glocus.ground_down, 12); gl_add(r, g_gcast.n, 4); break;
    }
}
static void pre_glocus(hframe *f)
{
    gl_regs r;
    gl_regions(f, &r);
    const size_t m = gl_size(&r);
    if ((f->buf = malloc(3 * m + 1))) { f->n = m; gl_get(f->buf, &r); }
}
static void post_glocus(hframe *f)
{
    gl_regs r;
    gl_regions(f, &r);
    const size_t m = gl_size(&r);
    if (!f->buf || m != f->n) { f->h->skipped++; return; }
    uint8_t *pre = f->buf, *ret = pre + m, *port = ret + m;
    gl_get(ret, &r);
    gl_put(pre, &r);
    const uint32_t eax = f->r_eax;
    rep_glocus(f);
    const uint32_t peax = f->r_eax;
    f->r_eax = eax;
    gl_get(port, &r);
    gl_put(ret, &r);
    f->h->compared++;
    if (f->h->va == 0x4ba760u && eax != peax) { diverged(f->h, "EAX: retail %08x port %08x", eax, peax); return; }
    if (f->h->va == 0x4afa30u && (uint8_t)eax != (uint8_t)peax) { diverged(f->h, "AL: retail %02x port %02x", eax & 0xff, peax & 0xff); return; }
    if (memcmp(port, ret, m)) {
        size_t i = 0;
        while (port[i] == ret[i]) i++;
        int k = 0;
        size_t o = i;
        while (o >= r.n[k]) { o -= r.n[k]; k++; }
        diverged(f->h, "%08x (region %d +%x): retail %02x port %02x", A(r.p[k]) + (uint32_t)o, k, (unsigned)o, ret[i], port[i]);
    }
}
/* the report's line (rh_hooks_report: call it once the rows land) */
static void note_glocus(void)
{
    long any = 0;
    for (int i = 0; i < 10; i++) any |= g_glc[i];
    if (any)
        rh_log("hook-note glocus: gates hit %ld bolt-ahead %ld bolt-chain %ld; hooked update %ld key %ld burst %ld chord %ld aim %ld "
               "ground %ld rank %ld\n", g_glc[0], g_glc[1], g_glc[2], g_glc[3], g_glc[4], g_glc[5], g_glc[6], g_glc[7], g_glc[8],
               g_glc[9]);
}
static void bind_glocus(void)
{
    g_glocus = (glocus_refs){ (const uint8_t *)(uintptr_t)0x577d07u, (const uint8_t *)(uintptr_t)0x578c01u,
                              (const uint8_t *)(uintptr_t)0x578c00u, (void (*)(drawrec *, uint32_t))(uintptr_t)0x48de70u,
                              (const int32_t *)(uintptr_t)0x534d3cu, (uint32_t *)(uintptr_t)0x5b907cu, (float *)(uintptr_t)0x5b9070u };
    g_glocus_calls = (glocus_calls){ b_gl_hit, b_gl_bolt_ahead, b_gl_bolt_chain };
}
