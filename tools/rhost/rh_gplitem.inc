/* rh_gplitem.inc — included by rh_hooks.c after rh_gplstate.inc (it uses gate_call, gc_push, fx_spawn_at and the older gate
 * helpers gate_sp_pls / gate_sp_dg / gate_sp_pl / gate_sp_gs / gate_sp_xx2 / gate_sp_xx18 / gate_sp_psupd): the retail call
 * gates of src/gplitem.c and src/gwnddialognew.c, the contexts their ported callees with gates need, and the ported callers'
 * pointers into them (bind_gplitem runs last in bind_port: it overrides their old gates, keeping each one's counter and
 * context check). Contexts — the entry ESP of the function whose call sites run next; a call site's ESP = it − the frame
 * there (before the argument pushes), a callee's entry = that − 4 × its arguments − 4:
 *   GC_STADD     0x44f620: sub esp 24h, esi, ebx (0x2C: the four effects' sites).
 *   GC_REVIVE    0x44ef90: push −1 / handler / fs:0, sub esp 30h, esi, the cookie (0x44: the effect's site).
 *   GC_ITEM      0x446590: push −1 / handler / fs:0, sub esp 64h, ebx ebp esi edi, the cookie (0x84: the effect's site; the
 *                boost gauge's entry 0x90 (2 arguments), the numbers' 0x94 (3), the stats update's 0x88).
 *   GC_GAMEOVER  0x437790: push −1 / handler / fs:0, sub esp 64h, esi, the cookie (0x78): the banner's entry 0x80 (1 argument),
 *                the layout's 0x7C, the music's 0x84 (2). Entered from 0x44ecf0's site (its entry − 4 − 4) or from
 *                0x4556d0's tail jmp (its entry ESP: retail's [entry], the caller's return slot, is never written).
 *   GC_BANNER    0x4b7180: esi, edi (8: the texture load's gate, 6 arguments).
 *   GC_DLGLAYOUT 0x49a500: push ebp; and esp, ~7; sub esp 564h; ebx esi edi — its gate at ((entry − 4) & ~7) − 0x570.
 * The popups 0x490520 / 0x4901f0, the cure 0x44e990, the dialog's constructor / set-ups and the picks 0x437710 / 0x436480 have
 * no gates: their callers' pointers call them straight. */
#include "gplitem.h"
#include "gpopup.h"
#include "gwnddialognew.h"
static long g_pli[15];                    /* one counter per call pointer, in gplitem_calls' order, then the text object's */
static uint32_t gate_sp_pli(int k, int kind, uint32_t below)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != kind)
        rh_fatal("gates: a status / item / game-over call site outside its function (%d; context %d)", k,
                 g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_pli[k]++;
    return g_gc_esp[g_gc_n - 1] - below;
}
static uint32_t pli_f(float x) { uint32_t b; memcpy(&b, &x, 4); return b; }
static void *pli_fx_at(uint32_t sp, int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                       const void *stats, float h, float i, int32_t j, int32_t k, int32_t l)
{
    const uint32_t v[12] = { (uint32_t)id, A(pos), A(rot), A(scale), (uint32_t)under, (uint32_t)side, A(stats), pli_f(h), pli_f(i),
                             (uint32_t)j, (uint32_t)k, (uint32_t)l };
    return (void *)(uintptr_t)fx_spawn_at(sp, v);   /* the port spawner at its retail entry */
}
#define PLI_FX(name, n, kind, below)                                                                                         \
    static void *name(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,       \
                      const void *stats, float h, float i, int32_t j, int32_t k, int32_t l)                                  \
    { return pli_fx_at(gate_sp_pli(n, kind, below), id, pos, rot, scale, under, side, stats, h, i, j, k, l); }
PLI_FX(b_pli_st_fx1, 0, GC_STADD, 0x2c)         /* 0x44f723 → 0x429a20 */
PLI_FX(b_pli_st_fx8, 1, GC_STADD, 0x2c)         /* 0x44f853 */
PLI_FX(b_pli_st_fx10, 2, GC_STADD, 0x2c)        /* 0x44f983 */
PLI_FX(b_pli_st_fx20, 3, GC_STADD, 0x2c)        /* 0x44fab3 */
PLI_FX(b_pli_rv_fx, 4, GC_REVIVE, 0x44)         /* 0x44f0d1 */
PLI_FX(b_pli_it_fx, 5, GC_ITEM, 0x84)           /* 0x4466b2 */
#undef PLI_FX
/* 0x446590's ported callees: their entry contexts */
static void b_pli_it_boost(float v, int32_t s) { gc_push(GC_BOOST, gate_sp_pli(6, GC_ITEM, 0x90)); boost_add(v, s); gc_pop(); }   /* 0x44677d */
static void pli_it_num(int k, int32_t v, const float *at, int32_t rgb) { gc_push(GC_DMG, gate_sp_pli(k, GC_ITEM, 0x94)); dmg_number(v, at, rgb); gc_pop(); }
static void b_pli_it_num1(int32_t v, const float *at, int32_t rgb) { pli_it_num(7, v, at, rgb); }                    /* 0x446817 */
static void b_pli_it_num2(int32_t v, const float *at, int32_t rgb) { pli_it_num(8, v, at, rgb); }                    /* 0x4468a5 */
static void b_pli_it_stats(void) { gc_push(GC_PSUPD, gate_sp_pli(9, GC_ITEM, 0x88)); ps_update(); gc_pop(); }        /* 0x446a6e */
/* 0x437790's */
static void b_pli_go_banner(gxx *x, const gxx_banner_spec *s)                                                         /* 0x4378a6 */
{ gc_push(GC_BANNER, gate_sp_pli(10, GC_GAMEOVER, 0x80)); banner_setup(x, s); gc_pop(); }
static void b_pli_go_layout(rdialog *w) { gc_push(GC_DLGLAYOUT, gate_sp_pli(11, GC_GAMEOVER, 0x7c)); dialog_layout(w); gc_pop(); }   /* 0x43792e */
static void b_pli_go_bgm(int32_t id, int32_t a) { gc_push(GC_BGM, gate_sp_pli(12, GC_GAMEOVER, 0x84)); bgm_play(id, a); gc_pop(); }   /* 0x437949 */
/* 0x4b7180, 0x49a500: the retail gates */
static uint32_t b_pli_banner_tex(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c)          /* 0x4b7396 → 0x4de640 */
{
    const uint32_t v[6] = { A(path), (uint32_t)fmt, (uint32_t)a, (uint32_t)b, A(info), (uint32_t)c };
    return gate_call(0x4de640u, gate_sp_pli(13, GC_BANNER, 8), 0, v, 6);
}
static int32_t b_pli_text_init(rtext *t, HFONT font, uint32_t w, uint32_t h, uint8_t hires)                           /* 0x49a597 → 0x4df590 */
{
    const uint32_t e = gate_sp_pli(14, GC_DLGLAYOUT, 0), v[4] = { A(font), w, h, (uint32_t)hires };   /* (movzx; push) */
    return (int32_t)gate_call(0x4df590u, ((e - 4u) & ~7u) - 0x570u, A(t), v, 4);
}
/* the ported callers' pointers (their gates retired: the same counters and context checks, the port at the entry a retail
 * call gives it) — gplstate.c 0x450ad0 / 0x4506b0 */
static void b_pli_pls_item(int32_t id, int32_t a)                                                                    /* 0x4519ac */
{ gc_push(GC_ITEM, gate_sp_pls(7, GC_PLSTATE, 0x8c) - 8u - 4u); item_use(id, a); gc_pop(); }
static void pli_pls_st_add(int k, int32_t bit) { gc_push(GC_STADD, gate_sp_pls(k, GC_PLSTATUS, 0x50) - 4u - 4u); status_add(bit); gc_pop(); }
static void b_pli_pls_st_add1(int32_t bit) { pli_pls_st_add(14, bit); }                                              /* 0x4506f2 */
static void b_pli_pls_st_add8(int32_t bit) { pli_pls_st_add(15, bit); }                                              /* 0x45071c */
static uint8_t b_pli_pls_revive(void)                                                                               /* 0x450aa3 */
{ gc_push(GC_REVIVE, gate_sp_pls(20, GC_PLSTATUS, 0x50) - 4u); const uint8_t r = pl_revive(); gc_pop(); return r; }
/* gdamage.c 0x46e930 and the leaves 0x46cc50 / 0x46cd10 (the popups: no gates) */
static void b_pli_dg_status(int32_t bit) { gc_push(GC_STADD, gate_sp_dg(8, GC_PLHURT, 0x30) - 4u - 4u); status_add(bit); gc_pop(); }   /* 0x46eb96 */
static uint8_t b_pli_dg_revive(void)                                                                                /* 0x46ec20 */
{ gc_push(GC_REVIVE, gate_sp_dg(9, GC_PLHURT, 0x30) - 4u); const uint8_t r = pl_revive(); gc_pop(); return r; }
static void *b_pli_dg_text_new(void *o) { (void)gate_sp_dg(31, GC_DMG, 0x20); return popup_new(o); }                 /* 0x46cc94 */
static void b_pli_dg_text_set(void *o, int32_t a, const char *s, uint32_t rgb, float scale)                         /* 0x46ccf1 */
{ (void)gate_sp_dg(32, GC_DMG, 0x20); popup_set(o, a, s, rgb, scale); }
static void *b_pli_dg_num_new(void *o) { (void)gate_sp_dg(33, GC_DMG, 0x4c); return popup_new(o); }                  /* 0x46cd65 */
static void b_pli_dg_num_set(void *o, int32_t a, const char *s, uint32_t rgb, float scale)                          /* 0x46cdd8 */
{ (void)gate_sp_dg(34, GC_DMG, 0x4c); popup_set(o, a, s, rgb, scale); }
/* gactpl.c 0x44ecf0: the site at its entry − 4 (push esi); gaistep.c 0x4556d0's tail jmp: the game over's entry = 0x4556d0's */
static void b_pli_pl_game_over(void) { gc_push(GC_GAMEOVER, gate_sp_pl(3, GC_PDIE) - 4u - 4u); game_over(); gc_pop(); }   /* 0x44edbe */
static void b_pli_gs_end(void) { gc_push(GC_GAMEOVER, gate_sp_gs(15, GC_AIDIE, 0)); game_over(); gc_pop(); }           /* 0x455c0b (jmp) */
/* gxx.c sub 1 0x4ad530 (2 arguments), sub 18 0x4a19d0 (the cure: no gates) */
static void b_pli_xx2_use(int32_t id, int32_t b)                                                                     /* 0x4ae061 */
{ gc_push(GC_ITEM, gate_sp_xx2(3, GC_XX1, 0x278) - 8u - 4u); item_use(id, b); gc_pop(); }
static void b_pli_xs_cure(int32_t k) { (void)gate_sp_xx18(3); status_cure(k); }                                      /* 0x4a1b84 */
/* pstats.c 0x42ecf0: the level-up's popup (no gates) */
static void *b_pli_ps_popup_new(void *o) { (void)gate_sp_psupd(0); return popup_new(o); }                            /* 0x42eee3 */
static void b_pli_ps_popup_text(void *o, int32_t a, const char *s, uint32_t rgb, float scale)                       /* 0x42f088 */
{ (void)gate_sp_psupd(3); popup_set(o, a, s, rgb, scale); }
/* the strings the port spells out must be retail's */
static void pli_check(void)
{
    static const struct { uint32_t va; const char *s; } k[] = {
        { 0x52fe34u, "data\\image\\gameover.dds" }, { 0x52fe2cu, " " }, { 0x52fe20u, "Retry" }, { 0x52fe10u, "Return to Title" },
        { 0x52fe04u, "continue" }, { 0x530c04u, "now making" }, { 0x530c10u, "MAXHP +5" }, { 0x530c1cu, "STR +1" },
        { 0x530c24u, "DEF +1" }, { 0x530c2cu, "Cure Status" }, { 0x5339d4u, ".\\object\\go_wnddialog.cpp" } };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; i++)
        if (strcmp((const char *)(uintptr_t)k[i].va, k[i].s)) rh_fatal("port table: the string at 0x%x differs from retail", k[i].va);
    for (int i = 0; i < 22; i++) {                                    /* 0x4b7180's map names, 0x1C apart downwards */
        char n[32];
        snprintf(n, sizeof n, "data\\image\\map_name%02d.dds", i);
        if (strcmp((const char *)(uintptr_t)(0x535024u - 0x1cu * (uint32_t)i), n)) rh_fatal("port table: map name %d differs from retail", i);
    }
}
static void bind_gplitem(void)
{
    pli_check();
    g_gplitem = (gplitem_refs){ (gplayer *const *)(uintptr_t)0x578a80u, (uint32_t *)(uintptr_t)0x57a0f8u, (int32_t *)(uintptr_t)0x57a0fcu,
                                (const int32_t *)(uintptr_t)0x579ce8u, (float *)(uintptr_t)0x5a09a4u, (uint32_t *)(uintptr_t)0x5a09b0u,
                                (float *)(uintptr_t)0x5a0880u, (uint32_t *)(uintptr_t)0x5a088cu, (uint8_t *)(uintptr_t)0x577d05u,
                                (rflash *)(uintptr_t)0x579628u, (const int32_t *)(uintptr_t)0x579cf0u, (const int32_t *)(uintptr_t)0x579930u,
                                (const int32_t *)(uintptr_t)0x577cdcu, (uint32_t *)(uintptr_t)0x577cfcu, (uint32_t *)(uintptr_t)0x577cf8u,
                                (uint8_t *)(uintptr_t)0x577d04u, (uint32_t *)(uintptr_t)0x5b8fe0u, (void (*)(void))(uintptr_t)0x437710u,
                                (void (*)(void))(uintptr_t)0x436480u };
    g_gplitem_calls = (gplitem_calls){ b_pli_st_fx1, b_pli_st_fx8, b_pli_st_fx10, b_pli_st_fx20, b_pli_rv_fx, b_pli_it_fx, b_pli_it_boost,
                                       b_pli_it_num1, b_pli_it_num2, b_pli_it_stats, b_pli_go_banner, b_pli_go_layout, b_pli_go_bgm,
                                       b_pli_banner_tex };
    g_gpopup = (gpopup_refs){ (uint32_t *)(uintptr_t)0x5a1d34u, (const gobj_vt *)(uintptr_t)0x533508u, (const rbmfont *)(uintptr_t)0x57cba8u };
    g_gwnddialognew = (gwnddialognew_refs){ (uint32_t *)(uintptr_t)0x5a1da0u, (const gobj_vt *)(uintptr_t)0x5339f8u,
                                            (const uint8_t *)(uintptr_t)0x5676b1u };
    g_gwnddialognew_calls = (gwnddialognew_calls){ b_pli_text_init };
    /* the ported callers (bound earlier in bind_port to the retired gates) */
    g_gplstate_calls.item = b_pli_pls_item;
    g_gplstate_calls.st_add1 = b_pli_pls_st_add1;
    g_gplstate_calls.st_add8 = b_pli_pls_st_add8;
    g_gplstate_calls.st_revive = b_pli_pls_revive;
    g_gdamage_calls.status_add = b_pli_dg_status;
    g_gdamage_calls.revive = b_pli_dg_revive;
    g_gdamage_calls.text_new = b_pli_dg_text_new;
    g_gdamage_calls.text_set = b_pli_dg_text_set;
    g_gdamage_calls.num_new = b_pli_dg_num_new;
    g_gdamage_calls.num_set = b_pli_dg_num_set;
    g_gactpl_calls.game_over = b_pli_pl_game_over;
    g_gaistep_calls.end = b_pli_gs_end;
    g_gxx_calls.use_item = b_pli_xx2_use;
    g_gxx_calls.u44e990 = b_pli_xs_cure;
    g_ps_update_calls.popup_new = b_pli_ps_popup_new;
    g_ps_update_calls.popup_text = b_pli_ps_popup_text;
}
