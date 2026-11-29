/* rh_gbolt.inc — included by rh_hooks.c after rh_gxx21.inc: src/gbolt.c's GoXx sub 11's update (the Lightning's chain,
 * 0x4b1350) with its fixed aim 0x4aec40, ray-sphere test 0x4c6fd0 and the trail's push 0x4b0510; GoXx sub 13 (a bolt): its
 * set-up 0x4afb30, drift 0x4af9b0, update 0x4b00e0 and record callback 0x4aed90. No retail gate, no scrub-before site (the
 * glocus.c sites 0x4b0fd7 / 0x4b1312 into 0x4afb30 retired: the set-up runs the port). The ported callees with gates run
 * at the entry a retail call gives them (contexts — the entry ESP of the function whose call sites run next):
 *   GC_BL_AIM   0x4b1350 (sub 11): push −1 / handler / fs:0, sub esp, 18h, ebx ebp esi edi, the cookie — its body entry −
 *               0x38; the hit calls 0x4b17f8 (0x46efb0, GC_HITP) / 0x4b1806 (0x46d370, GC_HITO) after 3 pushes: entry −
 *               0x48; 0x4aec40 called at the body (0x4b13ed): its entry − 0x3C.
 *   GC_BL_SWEEP 0x4aec40 (a replaced call from retail's sub 11): sub esp, 30h, ebx esi edi ebp — its body entry − 0x40; the
 *               hurt 0x4aed70 (0x46db80, GC_ACTHURT) after 3 pushes: entry − 0x50 (from sub 11's: − 0x3C − 0x50).
 * The rest run without a context (0x46ca80, 0x4afa30, 0x449bb0, 0x436240, the generator, the pool, the GoXx constructor,
 * new[], draw_alloc, the camera upload, rs_select, the VB / IB binds, the ring lock / unlock). Reached by address: sub 11 /
 * 13 through xx_update's jump table (b_xx_state's tail gate to XX_SUB_VA), the callback through the flush (entry rows). */
#include "gbolt.h"
static long g_blc[12];                    /* hooked: aim, sweep, push, drift, setup, update, draw, ray (shadowed 8, replaced 3);
                                           * contexts: hits 9, hurts 10 */
static uint32_t bl_sweep_entry(const char *what)
{
    if (g_gc_n && g_gc_kind[g_gc_n - 1] == GC_BL_AIM) return g_gc_esp[g_gc_n - 1] - 0x3cu;
    if (g_gc_n && g_gc_kind[g_gc_n - 1] == GC_BL_SWEEP) return g_gc_esp[g_gc_n - 1];
    rh_fatal("gates: %s outside sub 11's aim (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    return 0;
}
static uint32_t bl_aim_entry(const char *what)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_BL_AIM)
        rh_fatal("gates: %s outside sub 11's update (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    return g_gc_esp[g_gc_n - 1];
}
static int32_t b_bl_hit_actor(ghit_src *a, gplayer *t, int32_t exact)   /* 0x4b17f8 → 0x46efb0 */
{
    g_blc[9]++;
    gc_push(GC_HITP, bl_aim_entry("sub 11's actor hit") - 0x48u);
    const int32_t r = hit_actor(a, t, exact);
    gc_pop();
    return r;
}
static int32_t b_bl_hit_object(ghit_src *a, ghit_tgt *t, int32_t exact)   /* 0x4b1806 → 0x46d370 */
{
    g_blc[9]++;
    gc_push(GC_HITO, bl_aim_entry("sub 11's part hit") - 0x48u);
    const int32_t r = hit_object(a, t, exact);
    gc_pop();
    return r;
}
static int32_t b_bl_hurt(ghit_src *a, gplayer *t, gcoll_hit *h)        /* 0x4aed70 → 0x46db80 */
{
    g_blc[10]++;
    gc_push(GC_ACTHURT, bl_sweep_entry("sub 11's aim hurt") - 0x50u);
    const int32_t r = hurt_actor(a, t, h);
    gc_pop();
    return r;
}

/* ---- the hook rows (rh_hooks.c's table, H_BL_*):
 *   [H_BL_AIM]    = { "xx_aim_update",  0x4b1350u, 0, NULL, NULL,      rep_gbolt, .entry = 1 }  thiscall; the dispatcher's
 *                                                                          tail jump (replace only: hits, the RNG, the light)
 *   [H_BL_SWEEP]  = { "aim_sweep",      0x4aec40u, 0, NULL, NULL,      rep_gbolt }   thiscall; retail sub 11's call (hurts)
 *   [H_BL_PUSH]   = { "bolt_push",      0x4b0510u, 8, NULL, NULL,      rep_gbolt }   thiscall, 2 (the RNG)
 *   [H_BL_DRIFT]  = { "bolt_drift",     0x4af9b0u, 4, NULL, NULL,      rep_gbolt }   thiscall, 1 (the RNG)
 *   [H_BL_SETUP]  = { "xx_bolt_setup",  0x4afb30u, 4, NULL, NULL,      rep_gbolt }   thiscall, 1; retail 0x4b0680's two
 *                                                                          calls and sub 13's (new[], the RNG)
 *   [H_BL_UPDATE] = { "xx_bolt_update", 0x4b00e0u, 0, NULL, NULL,      rep_gbolt, .entry = 1 }  thiscall; the dispatcher's
 *                                                                          tail jump (the pool, draw records)
 *   [H_BL_DRAW]   = { "xx_bolt_draw",   0x4aed90u, 0, NULL, NULL,      rep_gbolt, .entry = 1 }  cdecl, 2; the flush calls
 *                                                                          it by register (D3D)
 *   [H_BL_RAY]    = { "ray_sphere",     0x4c6fd0u, 0, NULL, post_gbolt, rep_gbolt }  cdecl, 5; pure: shadow + replace
 *                                                                          (its other callers: the eighth boss's 0x48a1d0 /
 *                                                                          0x48a720) ---- */
static float bl_f(uint32_t u) { float x; memcpy(&x, &u, 4); return x; }
static void rep_gbolt(hframe *f)
{
    const uint32_t *a = f->a;
    gxx *o = (gxx *)(uintptr_t)f->ecx;
#define P(i) ((void *)(uintptr_t)a[i])
    switch (f->h->va) {
    case 0x4b1350u: g_blc[0]++; gc_push(GC_BL_AIM, f->esp); xx_aim_update(o); gc_pop(); break;
    case 0x4aec40u: g_blc[1]++; gc_push(GC_BL_SWEEP, f->esp); aim_sweep(o); gc_pop(); break;
    case 0x4b0510u: g_blc[2]++; bolt_push(o, P(0), (uint8_t)a[1]); f->r_eax = A(((gxx_bolt *)(void *)o->u.raw)->segs); break;
    case 0x4af9b0u: g_blc[3]++; bolt_drift(o, P(0)); break;            /* EAX unread (its callers: 0x4afb30, 0x4b0510) */
    case 0x4afb30u: g_blc[4]++; xx_bolt_setup(o, P(0)); break;         /* EAX unread */
    case 0x4b00e0u: g_blc[5]++; xx_bolt_update(o); break;
    case 0x4aed90u: g_blc[6]++; xx_bolt_draw(P(0), P(1)); break;      /* AL unread (the flush) */
    case 0x4c6fd0u:
        g_blc[7]++;
        f->r_eax = (f->r_eax & ~0xffu) | ray_sphere(P(0), P(1), P(2), P(3), bl_f(a[4]));
        break;
    default: rh_fatal("rep_gbolt: no port for %08x", f->h->va);
    }
#undef P
}
/* 0x4c6fd0's shadow: it reads its inputs only and writes out [3] (when AL is 1 and out is given) — the port into a private
 * vector; AL and the three floats (bits) compared */
static void post_gbolt(hframe *f)
{
    const uint32_t *a = f->a;
    float mine[3] = { 0, 0, 0 };
    const int has = a[0] != 0;
    const uint8_t al = ray_sphere(has ? mine : NULL, (const float *)(uintptr_t)a[1], (const float *)(uintptr_t)a[2],
                                  (const float *)(uintptr_t)a[3], bl_f(a[4]));
    f->h->compared++;
    g_blc[8]++;
    if ((uint8_t)f->r_eax != al) { diverged(f->h, "AL: retail %02x port %02x", (unsigned)(uint8_t)f->r_eax, al); return; }
    if (!al || !has) return;
    const uint32_t *ret = (const uint32_t *)(uintptr_t)a[0];
    for (int i = 0; i < 3; i++) {
        uint32_t p;
        memcpy(&p, &mine[i], 4);
        if (ret[i] != p) { diverged(f->h, "out[%d]: retail %08x port %08x", i, ret[i], p); return; }
    }
}
static void gbolt_note(void)
{
    long any = 0;
    for (int i = 0; i < 12; i++) any |= g_blc[i];
    if (any)
        rh_log("hook-note gbolt: hooked aim %ld sweep %ld push %ld drift %ld setup %ld update %ld draw %ld ray %ld (shadowed %ld); "
               "contexts hits %ld hurts %ld\n", g_blc[0], g_blc[1], g_blc[2], g_blc[3], g_blc[4], g_blc[5], g_blc[6], g_blc[7],
               g_blc[8], g_blc[9], g_blc[10]);
}
static void gbolt_bind(void)
{
    g_gbolt = (gbolt_refs){ (void (*)(drawrec *, uint32_t))(uintptr_t)0x4aed90u, (uint32_t *)(uintptr_t)0x5b9090u,
                            (float *)(uintptr_t)0x5b9080u };
    g_gbolt_calls = (gbolt_calls){ b_bl_hit_actor, b_bl_hit_object, b_bl_hurt };
}
