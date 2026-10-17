/* rh_gdamage.inc — included by rh_hooks.c after gate_pow (genemy_c's helpers; it uses gate_call, gate_pow, gc_push): the
 * retail call gates of src/gdamage.c. Contexts: GC_PLHURT / GC_ACTHURT / GC_BOOST — the entry
 * ESP of 0x46e930 / 0x46db80 / 0x44fea0 (their entry hooks; the ports' own calls through the wrappers below); GC_DMG — the
 * entry ESP of the gdamage.c function whose gates run next: 0x46ce00 (its entry hook, or 0x46db80's port), 0x46cfd0 /
 * 0x46d1e0 (0x46e930's), 0x46c980 (0x46db80's; its callee 0x46c8d0's __CIpow sites), the leaves 0x46cc50 / 0x46cd10 /
 * 0x46cb00 / 0x48fb20 (both hurts'). A gate's ESP = its context − the site's frame (before its argument pushes):
 * 0x46ce00 / 0x46cfd0 / 0x46d1e0 two pushes (8); 0x46c980 push ecx, two arguments, the call, 0x46c8d0's sub esp 8 (0x18);
 * 0x46e930 sub 20h, esi, edi, ebx, ebp (0x30); 0x46db80 push −1 / SEH / fs:0, sub 50h, 4 pushes, the cookie (0x70);
 * 0x44fea0 SEH, sub 34h, 4 pushes, the cookie (0x54); 0x46cc50 SEH, sub 10h, the cookie (0x20); 0x46cd10 SEH, sub 34h, esi,
 * edi, the cookie (0x4c); 0x46cb00 sub 0Ch (0xc: its 12th argument is the first push); 0x48fb20 push esi (4). The callees'
 * entries from their callers' (see gdamage.h): 0x46e930's body − 4 × arguments − 4 (its particle call after two pops). */
#include "gdamage.h"
static long g_dmg[40];                     /* one counter per call pointer, in the struct's order */
static uint32_t gate_sp_dg(int k, int kind, uint32_t below)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != (uint32_t)kind)
        rh_fatal("gates: a damage call site outside its function (%d; context %d)", k, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_dmg[k]++;
    return g_gc_esp[g_gc_n - 1] - below;
}
static uint32_t dg_f(float x) { uint32_t b; memcpy(&b, &x, 4); return b; }
/* __CIpow 0x4fa9e0: the port's (crtm.c), the gate's counter and context check kept */
static double b_dg_pow_roll(double x, double y) { (void)gate_sp_dg(0, GC_DMG, 8); return crt_ci_pow(x, y); }     /* 0x46ce60 */
static double b_dg_pow_pl(double x, double y) { (void)gate_sp_dg(1, GC_DMG, 8); return crt_ci_pow(x, y); }       /* 0x46d03a */
static double b_dg_pow_ally(double x, double y) { (void)gate_sp_dg(2, GC_DMG, 8); return crt_ci_pow(x, y); }     /* 0x46d23e */
static double b_dg_pow_dn(double x, double y) { (void)gate_sp_dg(3, GC_DMG, 0x18); return crt_ci_pow(x, y); }    /* 0x46c8f8 */
static double b_dg_pow_up(double x, double y) { (void)gate_sp_dg(4, GC_DMG, 0x18); return crt_ci_pow(x, y); }    /* 0x46c92f */
/* 0x429a20 (cdecl, 12 arguments; EAX the effect) */
static void *dg_fx(int k, int kind, uint32_t below, int32_t id, const float *at, const float *rot, const float *scale, int32_t a5,
                   int32_t a6, const void *a7, float a8, float a9, int32_t a10, int32_t a11, int32_t a12)
{
    const uint32_t v[12] = { (uint32_t)id, A(at), A(rot), A(scale), (uint32_t)a5, (uint32_t)a6, A(a7), dg_f(a8), dg_f(a9),
                             (uint32_t)a10, (uint32_t)a11, (uint32_t)a12 };
    return (void *)(uintptr_t)fx_spawn_at(gate_sp_dg(k, kind, below), v);   /* the port spawner at its retail entry */
}
#define DG_FX(name, k, kind, below)                                                                                              \
    static void *name(int32_t id, const float *at, const float *rot, const float *scale, int32_t a5, int32_t a6, const void *a7, \
                      float a8, float a9, int32_t a10, int32_t a11, int32_t a12)                                               \
    { return dg_fx(k, kind, below, id, at, rot, scale, a5, a6, a7, a8, a9, a10, a11, a12); }
DG_FX(b_dg_guard_fx, 16, GC_ACTHURT, 0x70)       /* 0x46e0c4 → 0x429a20 */
DG_FX(b_dg_guard_fx72, 18, GC_ACTHURT, 0x70)     /* 0x46e195 → 0x429a20 */
DG_FX(b_dg_lift_fx, 19, GC_ACTHURT, 0x70)        /* 0x46e2b0 → 0x429a20 */
DG_FX(b_dg_float_fx, 20, GC_ACTHURT, 0x70)       /* 0x46e35a → 0x429a20 */
DG_FX(b_dg_crit_fx, 21, GC_ACTHURT, 0x70)        /* 0x46e580 → 0x429a20 */
DG_FX(b_dg_boost_fx, 30, GC_BOOST, 0x54)         /* 0x45004c → 0x429a20 */
#undef DG_FX
/* 0x4a9f90 (cdecl, 12 arguments) */
static void *dg_burst(int k, uint32_t a1, int32_t a2, int32_t a3, int32_t a4, float a5, const float *at, float a7, float a8,
                      float a9, float a10, float a11, float a12)
{
    const uint32_t v[12] = { a1, (uint32_t)a2, (uint32_t)a3, (uint32_t)a4, dg_f(a5), A(at), dg_f(a7), dg_f(a8), dg_f(a9),
                             dg_f(a10), dg_f(a11), dg_f(a12) };
    return (void *)(uintptr_t)gate_call(0x4a9f90u, gate_sp_dg(k, GC_ACTHURT, 0x70), 0, v, 12);
}
static void *b_dg_guard_burst(uint32_t a1, int32_t a2, int32_t a3, int32_t a4, float a5, const float *at, float a7, float a8,
                              float a9, float a10, float a11, float a12)
{ return dg_burst(17, a1, a2, a3, a4, a5, at, a7, a8, a9, a10, a11, a12); }   /* 0x46e110 */
static void *b_dg_block_burst(uint32_t a1, int32_t a2, int32_t a3, int32_t a4, float a5, const float *at, float a7, float a8,
                              float a9, float a10, float a11, float a12)
{ return dg_burst(27, a1, a2, a3, a4, a5, at, a7, a8, a9, a10, a11, a12); }   /* 0x46e86c */
/* 0x46e930's unported callees */
static void b_dg_status(int32_t bit)                                         /* 0x46eb96 → 0x44f620 (cdecl) */
{
    const uint32_t v[1] = { (uint32_t)bit };
    gate_call(0x44f620u, gate_sp_dg(8, GC_PLHURT, 0x30), 0, v, 1);
}
static uint8_t b_dg_revive(void) { return (uint8_t)gate_call(0x44ef90u, gate_sp_dg(9, GC_PLHURT, 0x30), 0, NULL, 0); }   /* 0x46ec20 */
static uint8_t b_dg_blood(uint32_t kind, uint32_t rgb, int32_t a3, int32_t a4, float a5, float a6, const float *at, float a8,
                          int32_t a9, int32_t a10)                           /* 0x46ed88 → 0x4aaa60 (cdecl, 10) */
{
    const uint32_t v[10] = { kind, rgb, (uint32_t)a3, (uint32_t)a4, dg_f(a5), dg_f(a6), A(at), dg_f(a8), (uint32_t)a9, (uint32_t)a10 };
    return (uint8_t)gate_call(0x4aaa60u, gate_sp_dg(12, GC_PLHURT, 0x30), 0, v, 10);
}
/* the leaves' unported callees (context GC_DMG: the leaf's entry) */
static void *b_dg_text_new(void *o) { return (void *)(uintptr_t)gate_call(0x490520u, gate_sp_dg(31, GC_DMG, 0x20), A(o), NULL, 0); }   /* 0x46cc94 */
static void b_dg_text_set(void *o, int32_t a, const char *s, uint32_t rgb, float scale)   /* 0x46ccf1 → 0x4901f0 (thiscall) */
{
    const uint32_t v[4] = { (uint32_t)a, A(s), rgb, dg_f(scale) };
    gate_call(0x4901f0u, gate_sp_dg(32, GC_DMG, 0x20), A(o), v, 4);
}
static void *b_dg_num_new(void *o) { return (void *)(uintptr_t)gate_call(0x490520u, gate_sp_dg(33, GC_DMG, 0x4c), A(o), NULL, 0); }    /* 0x46cd65 */
static void b_dg_num_set(void *o, int32_t a, const char *s, uint32_t rgb, float scale)    /* 0x46cdd8 → 0x4901f0 */
{
    const uint32_t v[4] = { (uint32_t)a, A(s), rgb, dg_f(scale) };
    gate_call(0x4901f0u, gate_sp_dg(34, GC_DMG, 0x4c), A(o), v, 4);
}
static void *b_dg_sweat_burst(uint32_t a1, int32_t a2, uint32_t rgb, int32_t a4, int32_t a5, int32_t a6, const float *at, float a8,
                              float a9, float a10, float a11, int32_t a12)   /* 0x46cba8 → 0x4a7dd0 (cdecl, 12) */
{
    const uint32_t v[12] = { a1, (uint32_t)a2, rgb, (uint32_t)a4, (uint32_t)a5, (uint32_t)a6, A(at), dg_f(a8), dg_f(a9), dg_f(a10),
                             dg_f(a11), (uint32_t)a12 };
    return (void *)(uintptr_t)gate_call(0x4a7dd0u, gate_sp_dg(35, GC_DMG, 0xc), 0, v, 12);
}
static int32_t b_dg_phit_start(void *self, void *o, int32_t a, const void *b, const void *c)   /* 0x48fb39 → 0x42a260 (thiscall) */
{
    const uint32_t v[4] = { A(o), (uint32_t)a, A(b), A(c) };
    return (int32_t)gate_call(0x42a260u, gate_sp_dg(36, GC_DMG, 4), A(self), v, 4);
}
/* the ports' calls into their own gated functions: the callee's entry context pushed */
static void dg_enter(int k, int kind, uint32_t below, int to) { gc_push(to, gate_sp_dg(k, kind, below)); }
static int32_t b_dg_pl_roll(ghit_src *a, float atk, float mn, int32_t crit)                  /* 0x46e9e6 → 0x46cfd0 */
{ dg_enter(5, GC_PLHURT, 0x44, GC_DMG); const int32_t r = dmg_player(a, atk, mn, crit); gc_pop(); return r; }
static int32_t b_dg_ally_roll(ghit_src *a, ghit_tgt *t, float atk, float mn, int32_t crit)   /* 0x46ea09 → 0x46d1e0 */
{ dg_enter(6, GC_PLHURT, 0x48, GC_DMG); const int32_t r = dmg_ally(a, t, atk, mn, crit); gc_pop(); return r; }
static void b_dg_pl_text(ghit_tgt *t, const char *s, int32_t rgb) { dg_enter(7, GC_PLHURT, 0x3c, GC_DMG); dmg_text(t, s, rgb); gc_pop(); }   /* 0x46eac1 */
static void b_dg_pl_boost(float v, int32_t s) { dg_enter(10, GC_PLHURT, 0x3c, GC_BOOST); boost_add(v, s); gc_pop(); }         /* 0x46ec7f */
static void b_dg_pl_sweat(gplayer *t, float ang, uint32_t rgb) { dg_enter(11, GC_PLHURT, 0x3c, GC_DMG); sweat(t, ang, rgb); gc_pop(); }   /* 0x46ed3b */
static void b_dg_pl_number(int32_t v, const float *at, int32_t rgb) { dg_enter(13, GC_PLHURT, 0x40, GC_DMG); dmg_number(v, at, rgb); gc_pop(); }   /* 0x46ee32 */
static int32_t b_dg_pl_phit(void *o, int32_t a, const void *b, const void *c)                /* 0x46ee79 → 0x48fb20 (two pops before) */
{ dg_enter(14, GC_PLHURT, 0x38, GC_DMG); const int32_t r = particle_hit(o, a, b, c); gc_pop(); return r; }
static int32_t b_dg_act_roll(ghit_src *a, ghit_tgt *t, float atk, float mn, int32_t el, int32_t crit)   /* 0x46dc38 → 0x46ce00 */
{ dg_enter(15, GC_ACTHURT, 0x8c, GC_DMG); const int32_t r = dmg_roll(a, t, atk, mn, el, crit); gc_pop(); return r; }
static void b_dg_act_text(ghit_tgt *t, const char *s, int32_t rgb)                          /* 0x46e59a → 0x46cc50 (the critical's
                                                                                              * effect and sound arguments still pushed) */
{ dg_enter(22, GC_ACTHURT, 0xb4, GC_DMG); dmg_text(t, s, rgb); gc_pop(); }
static float b_dg_act_exp(float exp, int32_t plv, int32_t tlv)                               /* 0x46e63d → 0x46c980 */
{ dg_enter(23, GC_ACTHURT, 0x80, GC_DMG); const float r = exp_award(exp, plv, tlv); gc_pop(); return r; }
static void b_dg_act_stats(void) { dg_enter(24, GC_ACTHURT, 0x74, GC_PSUPD); ps_update(); gc_pop(); }                        /* 0x46e698 → 0x42ecf0 */
static void b_dg_act_boost(float v, int32_t s) { dg_enter(25, GC_ACTHURT, 0x7c, GC_BOOST); boost_add(v, s); gc_pop(); }       /* 0x46e73d */
static void b_dg_act_sweat(gplayer *t, float ang, uint32_t rgb) { dg_enter(26, GC_ACTHURT, 0x7c, GC_DMG); sweat(t, ang, rgb); gc_pop(); }   /* 0x46e7b9 */
static void b_dg_act_number(int32_t v, const float *at, int32_t rgb) { dg_enter(28, GC_ACTHURT, 0x80, GC_DMG); dmg_number(v, at, rgb); gc_pop(); }   /* 0x46e8da */
static int32_t b_dg_act_phit(void *o, int32_t a, const void *b, const void *c)               /* 0x46e908 → 0x48fb20 */
{ dg_enter(29, GC_ACTHURT, 0x80, GC_DMG); const int32_t r = particle_hit(o, a, b, c); gc_pop(); return r; }
static void bind_gdamage(void)
{
    g_gdamage = (gdamage_refs){ (gplayer *const *)(uintptr_t)0x578a80u, (const int32_t *)(uintptr_t)0x567ebcu,
                                (const int32_t *)(uintptr_t)0x579cf0u, (int32_t *)(uintptr_t)0x57a01cu, (const float *)(uintptr_t)0x57a144u,
                                (int32_t *)(uintptr_t)0x579d10u, (const int32_t *)(uintptr_t)0x579bf4u, (uint8_t *const *)(uintptr_t)0x578a9cu,
                                (const uint8_t *)(uintptr_t)0x5676b3u, (uint32_t *)(uintptr_t)0x5a0ae0u, (float *)(uintptr_t)0x5a0ad4u,
                                (const char *)(uintptr_t)0x531660u, (float *)(uintptr_t)0x57a0c8u, (int32_t *)(uintptr_t)0x57a0d8u,
                                (const int32_t *)(uintptr_t)0x531174u, (uint32_t *)(uintptr_t)0x5a09c0u, (float *)(uintptr_t)0x5a09b4u,
                                (int32_t *)(uintptr_t)0x569dc4u, (const uint8_t *)(uintptr_t)0x569dc0u, (const uint8_t *)(uintptr_t)0x569dc1u,
                                (gpad_fx *)(uintptr_t)0x5dae28u };
    g_gdamage_calls = (gdamage_calls){
        b_dg_pow_roll, b_dg_pow_pl, b_dg_pow_ally, b_dg_pow_dn, b_dg_pow_up,
        b_dg_pl_roll, b_dg_ally_roll, b_dg_pl_text, b_dg_status, b_dg_revive, b_dg_pl_boost, b_dg_pl_sweat, b_dg_blood,
        b_dg_pl_number, b_dg_pl_phit,
        b_dg_act_roll, b_dg_guard_fx, b_dg_guard_burst, b_dg_guard_fx72, b_dg_lift_fx, b_dg_float_fx, b_dg_crit_fx, b_dg_act_text,
        b_dg_act_exp, b_dg_act_stats, b_dg_act_boost, b_dg_act_sweat, b_dg_block_burst, b_dg_act_number, b_dg_act_phit,
        b_dg_boost_fx,
        b_dg_text_new, b_dg_text_set, b_dg_num_new, b_dg_num_set, b_dg_sweat_burst, b_dg_phit_start,
    };
}
