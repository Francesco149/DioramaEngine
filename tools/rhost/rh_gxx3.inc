/* rh_gxx3.inc — included by rh_hooks.c: src/gxx2.c's GoXx subs 2 7 9 10 12 24 25 27 28 29 32 (and subs 2 / 25's
 * record callbacks, GoEffect's owner setter): the entry contexts their ported callees need, the hook rows' replace /
 * shadow code (by retail VA). Contexts — the entry ESP of the update whose call sites run next; a site's ESP = its body
 * (before the site's argument pushes), a callee's entry = that − 4 × its arguments − 4:
 *   GC_XX2  0x4a90a0 (sub 2): sub esp, 100h; the cookie; ebx ebp esi edi — body entry − 0x110 at both sites: the player test
 *           0x46ee90 (ported, 3 arguments: GC_HITP at the body − 0x10) and the effect 0x429a20 (fx_spawn_at).
 *   GC_XX10 0x4af3e0 (sub 10): push −1 / handler / fs:0; sub esp, 2B4h; the cookie; ebx ebp esi edi; the EH cookie — body
 *           entry − 0x2D4 at both sites: the floor decal's set-up 0x4aa2c0 (ported, thiscall, 1 argument: GC_XN_FLOOR at the
 *           body − 8) and the effect 0x429a20 (fx_spawn_at).
 *   GC_XX27 0x4acbb0 (sub 27): sub esp, 0DCh; the cookie; edi esi — body entry − 0xE4: the blood decal 0x4aaa60 (ported, 10
 *           arguments: GC_XN_BLOOD at the body − 0x2C).
 * Subs 7 9 12 24 25 28 29 32 and the callbacks call only ported code with no gates (the casts 0x429160 / 0x437970 / 0x437aa0 /
 * 0x437bd0, the mesh / node lookups 0x43eba0 / 0x48eda0, the channel's 0x4023c0 / 0x4024a0 / 0x4025b0 / 0x403a70, 0x427720,
 * 0x403940, 0x449c30, the ripples 0x43bbc0 / 0x43bcf0, the pools and 0x4a12e0, 0x4a1390, 0x47e840, the generator, the
 * camera uploads 0x4a2990 / 0x43bb30, the pose 0x4e3b80, the draw 0x4e4ee0, D3DX, draw_alloc; sub 29's light 0x436240;
 * sub 2's draw's 0x4a2890 / 0x4e1880 / 0x4dad00 / 0x4e0ee0 / 0x4e0df0 / 0x4d99c0): no context. Every gated
 * callee is ported: no scrub-before site (rh_gxx3.sites). */
#include "gxx2.h"
static long g_x3[20];                     /* hooked: homing sprite glow blow wade shade shade-draw glob ripples owner-set;
                                           * gates: hit fx-hit floor fx-blow blood; hooked: line aura expire homing-draw */
static uint32_t gate_esp_x3(int k, int kind, const char *what)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != kind)
        rh_fatal("gates: %s outside its update (%d; context %d)", what, k, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_x3[k]++;
    return g_gc_esp[g_gc_n - 1];
}
static uint32_t x3_f(float x) { uint32_t b; memcpy(&b, &x, 4); return b; }
static uint32_t x3_fx(int k, int kind, uint32_t body, int32_t id, const float *at, const float *rot, const float *scale, int32_t b,
                      int32_t c, const void *stats, float d, float e, int32_t f, int32_t g, int32_t h)
{
    const uint32_t v[12] = { (uint32_t)id, A(at), A(rot), A(scale), (uint32_t)b, (uint32_t)c, A(stats), x3_f(d), x3_f(e), (uint32_t)f,
                             (uint32_t)g, (uint32_t)h };
    return fx_spawn_at(gate_esp_x3(k, kind, "a GoXx effect") - body, v);   /* the port spawner at its retail entry */
}
/* 0x4a94ff → 0x46ee90, ported: hit_player at the entry a retail call would give it */
static int32_t b_x3_hit(ghit_src *a, gplayer *t, int32_t exact)
{
    gc_push(GC_HITP, gate_esp_x3(10, GC_XX2, "sub 2's player test") - 0x110u - 0x10u);
    const int32_t r = hit_player(a, t, exact);
    gc_pop();
    return r;
}
static void *b_x3_fx_hit(int32_t id, const float *at, const float *rot, const float *scale, int32_t b, int32_t c, const void *stats,
                         float d, float e, int32_t f, int32_t g, int32_t h)   /* 0x4a95cc */
{
    return (void *)(uintptr_t)x3_fx(11, GC_XX2, 0x110u, id, at, rot, scale, b, c, stats, d, e, f, g, h);
}
/* 0x4af701 → 0x4aa2c0, ported: xx_floor_setup at its retail entry (thiscall, retn 4) */
static uint32_t b_x3_floor(gxx *x, const gxx_floor_spec *s)
{
    gc_push(GC_XN_FLOOR, gate_esp_x3(12, GC_XX10, "sub 10's floor decal") - 0x2d4u - 8u);
    const uint32_t r = xx_floor_setup(x, s);
    gc_pop();
    return r;
}
static void *b_x3_fx_blow(int32_t id, const float *at, const float *rot, const float *scale, int32_t b, int32_t c, const void *stats,
                          float d, float e, int32_t f, int32_t g, int32_t h)  /* 0x4af83d */
{
    return (void *)(uintptr_t)x3_fx(13, GC_XX10, 0x2d4u, id, at, rot, scale, b, c, stats, d, e, f, g, h);
}
/* 0x4acd2d → 0x4aaa60, ported: xx_blood at its retail entry (cdecl, 10 arguments) */
static uint8_t b_x3_blood(uint32_t n, uint32_t rgb, int32_t step, int32_t life, float lo, float hi, const float *at, float r,
                          int32_t keep, int32_t white)
{
    gc_push(GC_XN_BLOOD, gate_esp_x3(14, GC_XX27, "sub 27's blood") - 0xe4u - 0x2cu);
    const uint8_t res = xx_blood(n, rgb, step, life, lo, hi, at, r, keep, white);
    gc_pop();
    return res;
}

/* ---- hook rows (by VA; rows to add to rh_hooks.c's table — H_X3_* after H_GL_RANK — and rep_gxx3's report line,
 * note_gxx3, to rh_hooks_report):
 *   { "xx_homing_update",  0x4a90a0u, 0, NULL, NULL, rep_gxx3, .entry = 1 }   thiscall; GoXx sub 2 (GC_XX2; replace only:
 *                                                                              draw records, effects, the hit)
 *   { "xx_sprite_update",  0x4a3980u, 0, NULL, NULL, rep_gxx3, .entry = 1 }   sub 7 (replace only: the record, the channel's
 *                                                                              upload, the sequence)
 *   { "xx_glow_update",    0x4ab420u, 0, NULL, NULL, rep_gxx3, .entry = 1 }   sub 9 (replace only: the record)
 *   { "xx_blow_update",    0x4af3e0u, 0, NULL, NULL, rep_gxx3, .entry = 1 }   sub 10 (GC_XX10; replace only: pools, effects,
 *                                                                              ripples, the generator)
 *   { "xx_wade_update",    0x4af1c0u, 0, NULL, NULL, rep_gxx3, .entry = 1 }   sub 12 (replace only: ripples, the generator)
 *   { "xx_shade_update",   0x4a7980u, 0, NULL, NULL, rep_gxx3, .entry = 1 }   sub 25 (replace only: the record)
 *   { "xx_shade_draw",     0x4a44e0u, 0, NULL, NULL, rep_gxx3, .entry = 1 }   cdecl, 2; sub 25's record callback (the flush
 *                                                                              calls it by register; replace only: D3D)
 *   { "xx_glob_update",    0x4acbb0u, 0, NULL, NULL, rep_gxx3, .entry = 1 }   sub 27 (GC_XX27; replace only: the decal)
 *   { "xx_ripples_update", 0x4acd60u, 0, NULL, NULL, rep_gxx3, .entry = 1 }   sub 28 (replace only: pools, ripples, the
 *                                                                              generator)
 *   { "fx_owner_set",      0x426eb0u, 8, pre_gxx3, post_gxx3, rep_gxx3 }       thiscall, 2 (its one caller: sub 10's
 *                                                                              0x4af859); shadow (the effect's +0x168 /
 *                                                                              +0x17C) + replace
 *   { "xx_line_update",    0x4aca30u, 0, NULL, NULL, rep_gxx3, .entry = 1 }   sub 24 (replace only: ripples, the generator)
 *   { "xx_aura_update",    0x4a45a0u, 0, NULL, NULL, rep_gxx3, .entry = 1 }   sub 29 (replace only: the light)
 *   { "xx_expire_update",  0x4a26e0u, 0, NULL, NULL, rep_gxx3, .entry = 1 }   sub 32 (replace only)
 *   { "xx_homing_draw",    0x4a4dd0u, 0, NULL, NULL, rep_gxx3, .entry = 1 }   cdecl, 2; sub 2's record callback (the flush
 *                                                                              calls it by register; replace only: D3D) ---- */
static void rep_gxx3(hframe *f)
{
    gxx *o = (gxx *)(uintptr_t)f->ecx;
    switch (f->h->va) {
    case 0x4a90a0u: g_x3[0]++; gc_push(GC_XX2, f->esp); xx_homing_update(o); gc_pop(); break;
    case 0x4a3980u: g_x3[1]++; xx_sprite_update(o); break;
    case 0x4ab420u: g_x3[2]++; xx_glow_update(o); break;
    case 0x4af3e0u: g_x3[3]++; gc_push(GC_XX10, f->esp); xx_blow_update(o); gc_pop(); break;
    case 0x4af1c0u: g_x3[4]++; xx_wade_update(o); break;
    case 0x4a7980u: g_x3[5]++; xx_shade_update(o); break;
    case 0x4a44e0u: g_x3[6]++; xx_shade_draw((drawrec *)(uintptr_t)f->a[0], (gxx *)(uintptr_t)f->a[1]); break;   /* EAX unread */
    case 0x4acbb0u: g_x3[7]++; gc_push(GC_XX27, f->esp); xx_glob_update(o); gc_pop(); break;
    case 0x4acd60u: g_x3[8]++; xx_ripples_update(o); break;
    case 0x4aca30u: g_x3[15]++; xx_line_update(o); break;
    case 0x4a45a0u: g_x3[16]++; xx_aura_update(o); break;
    case 0x4a26e0u: g_x3[17]++; xx_expire_update(o); break;
    case 0x4a4dd0u: g_x3[18]++; xx_homing_draw((drawrec *)(uintptr_t)f->a[0], (gxx *)(uintptr_t)f->a[1]); break;   /* EAX unread */
    case 0x426eb0u: g_x3[9]++; fx_owner_set(o, (void *)(uintptr_t)f->a[0], f->a[1]); f->r_eax = f->a[0]; break;   /* EAX: a */
    default: rh_fatal("rep_gxx3: no port for %08x", f->h->va);
    }
}
/* 0x426eb0's shadow: the effect's two dwords (+0x168, +0x17C) from the state at its entry; EAX (its first argument) */
static void x3_owner_get(uint32_t fx, uint32_t *v) { v[0] = G32(fx + 0x168u); v[1] = G32(fx + 0x17cu); }
static void x3_owner_put(uint32_t fx, const uint32_t *v) { G32(fx + 0x168u) = v[0]; G32(fx + 0x17cu) = v[1]; }
static void pre_gxx3(hframe *f) { x3_owner_get(f->ecx, f->aux); }
static void post_gxx3(hframe *f)
{
    uint32_t ret[2], port[2];
    x3_owner_get(f->ecx, ret);
    x3_owner_put(f->ecx, f->aux);
    const uint32_t eax = f->r_eax;
    rep_gxx3(f);
    const uint32_t peax = f->r_eax;
    f->r_eax = eax;
    x3_owner_get(f->ecx, port);
    x3_owner_put(f->ecx, ret);
    f->h->compared++;
    if (eax != peax) { diverged(f->h, "EAX: retail %08x port %08x", eax, peax); return; }
    for (int i = 0; i < 2; i++)
        if (ret[i] != port[i]) { diverged(f->h, "+%x: retail %08x port %08x", i ? 0x17c : 0x168, ret[i], port[i]); return; }
}
/* the report's line (rh_hooks_report: call it once the rows land) */
static void note_gxx3(void)
{
    long any = 0;
    for (int i = 0; i < 19; i++) any |= g_x3[i];
    if (any)
        rh_log("hook-note gxx3: hooked homing %ld sprite %ld glow %ld blow %ld wade %ld shade %ld shade-draw %ld glob %ld ripples %ld "
               "owner-set %ld line %ld aura %ld expire %ld homing-draw %ld; gates hit %ld fx-hit %ld floor %ld fx-blow %ld blood %ld\n",
               g_x3[0], g_x3[1], g_x3[2], g_x3[3], g_x3[4], g_x3[5], g_x3[6], g_x3[7], g_x3[8], g_x3[9], g_x3[15], g_x3[16], g_x3[17],
               g_x3[18], g_x3[10], g_x3[11], g_x3[12], g_x3[13], g_x3[14]);
}
static void bind_gxx3(void)
{
    g_gxx2 = (gxx2_refs){ (void (*)(drawrec *, uint32_t))(uintptr_t)0x4a4dd0u, (void (*)(drawrec *, uint32_t))(uintptr_t)0x4a44e0u,
                          (uint32_t *)(uintptr_t)0x5b906cu, (float *)(uintptr_t)0x5b9060u,
                          (void (*)(drawrec *, uint32_t))(uintptr_t)0x4a4750u, (int32_t *)(uintptr_t)0x5b9018u };
    g_gxx2_calls = (gxx2_calls){ b_x3_hit, b_x3_fx_hit, b_x3_floor, b_x3_fx_blow, b_x3_blood };
}
