/* rh_gplstate.inc — included by rh_hooks.c after rh_gdamage.inc (it uses gate_call, gc_push, fx_spawn_at, gate_sp_pl): the
 * retail call gates of src/gplstate.c and the contexts its ported callees with gates of their own need. Contexts — the entry
 * ESP of the function whose call sites run next (GC_PLTALK aside); a call site's ESP = it − the frame there (before the
 * argument pushes), a callee's entry = that − 4 × its arguments − 4:
 *   GC_PLSTATE  0x450ad0: push −1 / handler / fs:0, sub esp 6Ch, ebx ebp esi edi, the cookie (0x8C) — every call site runs
 *               there: the effects' (12 arguments) and the item's gates at − 0x8C; the entries of 0x44eb00 / 0x4506b0 /
 *               0x44dea0 − 0x90, of 0x4d5d90 / 0x4501a0 / 0x404790 − 0x94, of 0x44fea0 / 0x405d30 − 0x98. Entered from
 *               0x452550's call site (its entry − 0x18) or 0x452680's (− 8), 4 arguments: − 0x14 more.
 *   GC_PLSTATUS 0x4506b0: sub esp 44h, ebx ebp esi (0x50: the 0x44f620 / 0x44ef90 gates; the stats update's entry 0x54 after
 *               edi's pop); edi pushed 0x45074c..0x450a80 (0x54: the effect's gate); 0x46cd10's entries 0x68 (0x45080c: the
 *               heal's argument and 3 more pushed) / 0x64 (0x450991: one slot reused, 3 pushed).
 *   GC_PLATK    0x4501a0: push −1 / handler / fs:0, ebx ebp esi edi, the cookie (0x20: the constructor's gate); 0x405d30's
 *               entry 0x2C.
 *   GC_PLTALK   0x44dea0's candidate array, not its entry: push ebp, sub esp 44h, ebx esi edi, then __alloca_probe_16 of
 *               8 × (GP_ACTOR's n + GP_MESH's n) — ((entry − 0x54) − that) & ~0xF; 0x43e070's entry 0x18 below (5 arguments).
 *   GC_SNDENV   0x4d5d90: no frame (its gate at the entry ESP).
 *   GC_PLSKIN   0x44eb00: esi edi pushed, one argument — 0x4020a0's entry 0x10 below.
 *   GC_ASO      0x4020a0: push ebp; and esp, ~7; sub esp 538h; esi edi — its gate at ((entry − 4) & ~7) − 0x540. */
#include "gplstate.h"
static long g_pls[28];                    /* one counter per call pointer, in the struct's order */
static uint32_t gate_sp_pls(int k, int kind, uint32_t below)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != kind)
        rh_fatal("gates: a player-state call site outside its function (%d; context %d)", k, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_pls[k]++;
    return g_gc_esp[g_gc_n - 1] - below;
}
static uint32_t pls_f(float x) { uint32_t b; memcpy(&b, &x, 4); return b; }
static void *pls_fx_at(uint32_t sp, int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                       const void *stats, float h, float i, int32_t j, int32_t k, int32_t l)
{
    const uint32_t v[12] = { (uint32_t)id, A(pos), A(rot), A(scale), (uint32_t)under, (uint32_t)side, A(stats), pls_f(h), pls_f(i),
                             (uint32_t)j, (uint32_t)k, (uint32_t)l };
    return (void *)(uintptr_t)fx_spawn_at(sp, v);   /* the port spawner at its retail entry */
}
#define PLS_FX(name, n, kind, below)                                                                                         \
    static void *name(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,       \
                      const void *stats, float h, float i, int32_t j, int32_t k, int32_t l)                                  \
    { return pls_fx_at(gate_sp_pls(n, kind, below), id, pos, rot, scale, under, side, stats, h, i, j, k, l); }
PLS_FX(b_pls_sw_fx, 0, GC_PLSTATE, 0x8c)        /* 0x450cee → 0x429a20 */
PLS_FX(b_pls_held_fx, 13, GC_PLSTATE, 0x8c)     /* 0x45207d */
PLS_FX(b_pls_st_fx, 18, GC_PLSTATUS, 0x54)      /* 0x450a02 */
#undef PLS_FX
/* 0x450ad0's ported callees: their entry contexts */
static void b_pls_skin(gplayer *a) { gc_push(GC_PLSKIN, gate_sp_pls(1, GC_PLSTATE, 0x90)); pl_skin(a); gc_pop(); }     /* 0x450d72 */
static void b_pls_status(void) { gc_push(GC_PLSTATUS, gate_sp_pls(2, GC_PLSTATE, 0x90)); pl_status(); gc_pop(); }      /* 0x4511d9 */
static void b_pls_env(const void *p) { gc_push(GC_SNDENV, gate_sp_pls(3, GC_PLSTATE, 0x94)); snd_env_set(p); gc_pop(); } /* 0x451236 */
static uint8_t b_pls_talk(gplayer *a)                                                                                    /* 0x4512ae */
{
    const uint32_t e = gate_sp_pls(4, GC_PLSTATE, 0x90);
    const uint32_t n = g_gobj.pool[GP_ACTOR].n + g_gobj.pool[GP_MESH].n;    /* 0x44dea0 reads them before its alloca */
    gc_push(GC_PLTALK, (e - 0x54u - 8u * n) & ~0xfu);
    const uint8_t r = pl_talk(a);
    gc_pop();
    return r;
}
static void pls_atk(int k, gplayer *a, int32_t boost) { gc_push(GC_PLATK, gate_sp_pls(k, GC_PLSTATE, 0x94)); pl_attack(a, boost); gc_pop(); }
static void b_pls_atk_boost(gplayer *a, int32_t boost) { pls_atk(5, a, boost); }                                     /* 0x451368 */
static void b_pls_atk(gplayer *a, int32_t boost) { pls_atk(6, a, boost); }                                           /* 0x45185a */
static void b_pls_item(int32_t id, int32_t x)                                                                        /* 0x4519ac → 0x446590 */
{
    const uint32_t v[2] = { (uint32_t)id, (uint32_t)x };
    gate_call(0x446590u, gate_sp_pls(7, GC_PLSTATE, 0x8c), 0, v, 2);
}
static void b_pls_boost(float v, int32_t s) { gc_push(GC_BOOST, gate_sp_pls(8, GC_PLSTATE, 0x98)); boost_add(v, s); gc_pop(); }   /* 0x451a34 */
static void pls_mstart(int k, int kind, uint32_t below, gchan *c, gplayer *a, int32_t n)
{ gc_push(GC_MSTART, gate_sp_pls(k, kind, below)); mot_start(c, a, n); gc_pop(); }
static void b_pls_jump_rise(gchan *c, gplayer *a, int32_t n) { pls_mstart(9, GC_PLSTATE, 0x98, c, a, n); }           /* 0x451c5b */
static void b_pls_jump_fall(gchan *c, gplayer *a, int32_t n) { pls_mstart(10, GC_PLSTATE, 0x98, c, a, n); }          /* 0x451c8c */
static void b_pls_jump_land(gchan *c, gplayer *a, int32_t n) { pls_mstart(11, GC_PLSTATE, 0x98, c, a, n); }          /* 0x451cae */
static int32_t b_pls_mot(gchan *c, gplayer *a)                                                                       /* 0x451cc4 */
{ gc_push(GC_MSTEP, gate_sp_pls(12, GC_PLSTATE, 0x94)); const int32_t r = mot_step(c, a); gc_pop(); return r; }
/* 0x4506b0 */
static void pls_st_add(int k, int32_t bit) { const uint32_t v[1] = { (uint32_t)bit }; gate_call(0x44f620u, gate_sp_pls(k, GC_PLSTATUS, 0x50), 0, v, 1); }
static void b_pls_st_add1(int32_t bit) { pls_st_add(14, bit); }                                                      /* 0x4506f2 */
static void b_pls_st_add8(int32_t bit) { pls_st_add(15, bit); }                                                      /* 0x45071c */
static void b_pls_st_num1(int32_t v, const float *at, int32_t rgb)                                                   /* 0x45080c */
{ gc_push(GC_DMG, gate_sp_pls(16, GC_PLSTATUS, 0x68)); dmg_number(v, at, rgb); gc_pop(); }
static void b_pls_st_num2(int32_t v, const float *at, int32_t rgb)                                                   /* 0x450991 */
{ gc_push(GC_DMG, gate_sp_pls(17, GC_PLSTATUS, 0x64)); dmg_number(v, at, rgb); gc_pop(); }
static void b_pls_st_stats(void) { gc_push(GC_PSUPD, gate_sp_pls(19, GC_PLSTATUS, 0x54)); ps_update(); gc_pop(); }   /* 0x450a8f */
static uint8_t b_pls_st_revive(void) { return (uint8_t)gate_call(0x44ef90u, gate_sp_pls(20, GC_PLSTATUS, 0x50), 0, NULL, 0); }   /* 0x450aa3 */
/* 0x4501a0 */
static void b_pls_atk_chain(gchan *c, gplayer *a, int32_t n) { pls_mstart(21, GC_PLATK, 0x2c, c, a, n); }            /* 0x450268 */
static void *b_pls_xx_new(void *o) { (void)gate_sp_pls(22, GC_PLATK, 0x20); return xx_new(o); }   /* gxxnew.c's (no gates) */   /* 0x4503e8 */
/* 0x44dea0 */
static void *pls_script(int k, const char *name, int32_t quiet, int32_t a, int32_t b, int32_t raw)
{ gc_push(GC_SSTART, gate_sp_pls(k, GC_PLTALK, 0x18)); void *r = script_start(name, quiet, a, b, raw); gc_pop(); return r; }
static void *b_pls_talk_npc(const char *n, int32_t q, int32_t a, int32_t b, int32_t r) { return pls_script(23, n, q, a, b, r); }   /* 0x44e213 */
static void *b_pls_talk_obj(const char *n, int32_t q, int32_t a, int32_t b, int32_t r) { return pls_script(24, n, q, a, b, r); }   /* 0x44e29c */
/* 0x4d5d90, 0x44eb00, 0x4020a0 */
static void b_pls_env_set(void *dev, const void *p)                                                                  /* 0x4d5da3 → 0x4eee90 */
{
    const uint32_t v[1] = { A(p) };
    gate_call(0x4eee90u, gate_sp_pls(25, GC_SNDENV, 0), A(dev), v, 1);
}
static aso_file *b_pls_aso(int32_t k) { gc_push(GC_ASO, gate_sp_pls(26, GC_PLSKIN, 0x10)); aso_file *r = aso_get(k); gc_pop(); return r; }   /* 0x44eb23 */
static int32_t b_pls_aso_load(aso_file *f, int32_t k)                                                                /* 0x4020d4 → 0x401e90 */
{
    const uint32_t e = gate_sp_pls(27, GC_ASO, 0), v[1] = { (uint32_t)k };
    return (int32_t)gate_call(0x401e90u, ((e - 4u) & ~7u) - 0x540u, A(f), v, 1);
}
/* gactpl.c's player_live / player_live1 into the port: 0x450ad0's entry = the call site's ESP − 4 arguments − the return */
static void b_pls_state(gplayer *a, float ang, int32_t wheel, int32_t mouse, int32_t k)                              /* 0x452669 */
{ gc_push(GC_PLSTATE, gate_sp_pl(7, GC_PLIVE) - 0x18 - 16 - 4); pl_state(a, ang, wheel, mouse, k); gc_pop(); }
static void b_pls_state1(gplayer *a, float ang, int32_t wheel, int32_t mouse, int32_t k)                             /* 0x45271b */
{ gc_push(GC_PLSTATE, gate_sp_pl(7, GC_PLIVE1) - 8 - 16 - 4); pl_state(a, ang, wheel, mouse, k); gc_pop(); }
static void pls_check(const void *port, uint32_t va, size_t n, const char *what)
{
    if (memcmp(port, (const void *)(uintptr_t)va, n)) rh_fatal("port table: the player's %s differ from retail", what);
}
static void bind_gplstate(void)
{
    pls_check(pls_boost_mot, 0x53110cu, sizeof pls_boost_mot, "boost motions");
    pls_check(pls_dash_mot, 0x531114u, sizeof pls_dash_mot, "dash motions");
    pls_check(pls_plunge_mot, 0x53111cu, sizeof pls_plunge_mot, "plunge motions");
    pls_check(pls_combo_mot, 0x531124u, sizeof pls_combo_mot, "combo motions");
    pls_check(pls_combo_n, 0x53114cu, sizeof pls_combo_n, "combo lengths");
    pls_check(pls_skin, 0x531150u, sizeof pls_skin, "archives");
    pls_check(pls_air_mot, 0x531198u, sizeof pls_air_mot, "air attack motions");
    pls_check(pls_floor_dmg, 0x5311acu, sizeof pls_floor_dmg, "floor damages");
    pls_check(pls_mode_mot, 0x5311e8u, sizeof pls_mode_mot, "mode motions");
    pls_check(pls_sw_fx, 0x53122cu, sizeof pls_sw_fx, "switch effects");
    g_gplstate = (gplstate_refs){ (const int32_t *)(uintptr_t)0x5db224u, (const ginput *)(uintptr_t)0x5db228u, (const rcursor *)(uintptr_t)0x578c18u,
                                  (gplayer *const *)(uintptr_t)0x578a80u, (const int32_t *)(uintptr_t)0x5a1d38u, (const int32_t *)(uintptr_t)0x5a1d3cu,
                                  (uint32_t *)(uintptr_t)0x57a0f8u, (int32_t *)(uintptr_t)0x57a0fcu, (float *)(uintptr_t)0x57a0c8u,
                                  (int32_t *)(uintptr_t)0x57a0d8u, (const float *)(uintptr_t)0x5db21cu, (const uint8_t *)(uintptr_t)0x5676acu,
                                  (const int32_t *)(uintptr_t)0x57a110u, (int32_t *)(uintptr_t)0x5799ccu, (int32_t *)(uintptr_t)0x567748u,
                                  (const uint8_t *)(uintptr_t)0x578c01u, (const uint8_t *)(uintptr_t)0x579984u, (int32_t *)(uintptr_t)0x5a09c4u,
                                  (uint32_t *)(uintptr_t)0x5a09ccu, (int32_t *)(uintptr_t)0x5a09c8u, (const int8_t *)(uintptr_t)0x531100u,
                                  (const uint16_t *const *)(uintptr_t)0x567a80u, (int32_t *)(uintptr_t)0x5b9024u,
                                  (const void *const *)(uintptr_t)0x5dd71cu, (void *)(uintptr_t)0x5dd718u };
    g_gplstate_calls = (gplstate_calls){
        b_pls_sw_fx, b_pls_skin, b_pls_status, b_pls_env, b_pls_talk, b_pls_atk_boost, b_pls_atk, b_pls_item, b_pls_boost,
        b_pls_jump_rise, b_pls_jump_fall, b_pls_jump_land, b_pls_mot, b_pls_held_fx,
        b_pls_st_add1, b_pls_st_add8, b_pls_st_num1, b_pls_st_num2, b_pls_st_fx, b_pls_st_stats, b_pls_st_revive,
        b_pls_atk_chain, b_pls_xx_new,
        b_pls_talk_npc, b_pls_talk_obj,
        b_pls_env_set, b_pls_aso, b_pls_aso_load,
    };
}
