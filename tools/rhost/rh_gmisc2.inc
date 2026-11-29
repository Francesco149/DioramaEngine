/* rh_gmisc2.inc — included by rh_hooks.c after rh_gres.inc: src/gmisc2.c — the title's picks (New Game / Load / Time Attack /
 * Options, the difficulty picks, the second mode picker 0x4992a0, Standard Mode 0x499200, the time attack's begin 0x4989e0),
 * the demo window's map 0x498440, the dialog's pick / message set-up 0x49a750 / 0x49a0f0, the sword .sl2 loads 0x42fe00 /
 * 0x4ba650, the device reset's texture re-hook 0x430270, the cache purge 0x4dc250, a particle's hit start 0x42a260, GoBoss2's
 * draw 0x473090, GoWndMain2's flag clears, the sky box's set-up 0x497bd0 (its unpack through retail's: the port's scratch
 * block is not retail's under rhost) — entry hooks.
 * Ported callees with contexts of their own get the one a retail call gives them; retail gates: the bosses' / GoXx's
 * texture inits (device reset only), Steam's stats request, the dialog lines' callbacks. */
#include "gmisc2.h"
static long g_g2g[26];
static uint32_t g2_e(int k, int kind, const char *what)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != kind) rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_g2g[k]++;
    return g_gc_esp[g_gc_n - 1];
}
static uint32_t g2_al(int k, int kind, const char *what) { return (g2_e(k, kind, what) - 4u) & ~7u; }
#define U(x) ((uint32_t)(uintptr_t)(x))
static void *b_g2_m2_new(void *o) { return main2_new(o); }
static void b_g2_open_load(wg_main2 *w, int32_t t) { gc_push(GC_WGOPEN, g2_e(0, GC_G2_LOAD, "0x498844 → 0x49bb60") - 0x18u - 4u); main2_open(w, t); gc_pop(); }
static void b_g2_open_opt(wg_main2 *w, int32_t t) { gc_push(GC_WGOPEN, g2_e(1, GC_G2_OPT, "0x498908 → 0x49bb60") - 0x18u - 4u); main2_open(w, t); gc_pop(); }
static void *b_g2_steam_ctx(const void *key) { g_g2g[2]++; return (*(void *(__cdecl *volatile *)(const void *))(uintptr_t)0x56ec48u)(key); }
static void b_g2_stats_req(void *ctx)
{
    const uint32_t itf = G32(U(ctx) + 0xcu);
    gate_call(G32(G32(itf) + 0x44u), g2_e(3, GC_G2_OPT, "0x4988a9 → [[ctx+0xC]+0x44]") - 0x14u, itf, NULL, 0);
}
static uint8_t b_g2_ta_unl(void) { gc_push(GC_DWTAUNL, g2_e(4, GC_G2_OPT, "0x4988ab → 0x42e760") - 0x14u - 4u); const uint8_t r = ta_unlocked(); gc_pop(); return r; }
static void b_g2_pick(void) { gc_push(GC_TPICK, g2_e(5, GC_G2_DIFF, "0x4993c0.. → 0x499bb0 (jmp)")); title_mode_pick(); gc_pop(); }
/* 0x4992a0 is entered by a call (its hook: GC_G2_MP2) or by the difficulty picks' tail jumps (the port calls it from a pick:
 * GC_G2_DIFF — a jmp keeps the entry ESP) */
static uint32_t g2_mp2(int k, const char *what)
{
    if (g_gc_n && (int)g_gc_kind[g_gc_n - 1] == GC_G2_DIFF) { g_g2g[k]++; return g_gc_esp[g_gc_n - 1]; }
    return g2_e(k, GC_G2_MP2, what);
}
static void b_g2_layout(rdialog *w) { gc_push(GC_DLGLAYOUT, g2_mp2(6, "0x49935f → 0x49a500") - 0x1cu - 4u); dialog_layout(w); gc_pop(); }
static void b_g2_reset_std(int32_t a, int32_t b) { gc_push(GC_SVRESET, g2_e(7, GC_G2_STD, "0x499217 → 0x42f400") - 0x8u - 4u); game_reset(a, b); gc_pop(); }
static void b_g2_reset_cata(int32_t a, int32_t b) { gc_push(GC_SVRESET, g2_e(24, GC_G2_CATA, "0x499267 → 0x42f400") - 0x8u - 4u); game_reset(a, b); gc_pop(); }
static void b_g2_layout_again(rdialog *w) { gc_push(GC_DLGLAYOUT, g2_e(25, GC_G2_AGAIN, "0x4994e9 → 0x49a500") - 0x1cu - 4u); dialog_layout(w); gc_pop(); }
static void b_g2_reset_ta(int32_t a, int32_t b) { gc_push(GC_SVRESET, g2_e(8, GC_G2_TA, "0x4989eb → 0x42f400") - 0xcu - 4u); game_reset(a, b); gc_pop(); }
static void b_g2_pick_fn(uint32_t fn, rdialog *w) { gate_call(fn, g2_e(9, GC_G2_DPICK, "0x49a768 → [line+0x100]") - 0x4u, U(w), NULL, 0); }
static void *b_g2_pick_script(const char *n, int32_t q, int32_t a, int32_t b, int32_t r)
{ gc_push(GC_SSTART, g2_e(10, GC_G2_DPICK, "0x49a783 → 0x43e070") - 0x14u - 4u); void *v = script_start(n, q, a, b, r); gc_pop(); return v; }
static int32_t b_g2_text_init(rtext *t, HFONT font, uint32_t w, uint32_t h, uint8_t hi)
{ const uint32_t v[4] = { U(font), w, h, hi }; return (int32_t)gate_call(0x4df590u, g2_al(11, GC_G2_MSG, "0x49a192 → 0x4df590") - 0x580u + 16u, U(t), v, 4); }
static uint32_t g2_rehook_sp(int k, uint32_t depth)
{   /* the port's post-init / reset (gdevice.c) call 0x430270 directly at depth 0 (0x40ad15 / 0x40ae64): its entry = theirs − 4 */
    if (g_gc_n && ((int)g_gc_kind[g_gc_n - 1] == GC_GD_POST || (int)g_gc_kind[g_gc_n - 1] == GC_GD_RESET)) {
        g_g2g[12 + k]++;
        return g_gc_esp[g_gc_n - 1] - 4u - depth;
    }
    return g2_e(12 + k, GC_G2_REHOOK, "0x430270's texture inits") - depth;
}
#define G2_TEX(name, k, va) static void name(void *o) { gate_call(va, g2_rehook_sp(k, 0), U(o), NULL, 0); }
G2_TEX(b_g2_tex1, 0, 0x46f650u) G2_TEX(b_g2_tex2, 1, 0x472a40u) G2_TEX(b_g2_tex3, 2, 0x475650u) G2_TEX(b_g2_tex4, 3, 0x4787c0u)
G2_TEX(b_g2_tex5, 4, 0x47da60u) G2_TEX(b_g2_tex8, 5, 0x482090u)
#undef G2_TEX
static void b_g2_tex_xx(void *o) { gate_call(0x4a4550u, g2_rehook_sp(6, 8), U(o), NULL, 0); }
static void b_g2_purge_model(rc_rec *r) { gate_call(0x4e7fc0u, g2_al(19, GC_G2_PURGE, "0x4dc30f → 0x4e7fc0") - 0x20u, U(r), NULL, 0); }
static void *b_g2_hit_fx(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                         const void *stats, float h, float i, int32_t j, int32_t k, int32_t l)
{
    uint32_t hb, ib; memcpy(&hb, &h, 4); memcpy(&ib, &i, 4);
    const uint32_t v[12] = { (uint32_t)id, U(pos), U(rot), U(scale), (uint32_t)under, (uint32_t)side, U(stats), hb, ib, (uint32_t)j, (uint32_t)k, (uint32_t)l };
    return (void *)(uintptr_t)fx_spawn_at(g2_e(20, GC_G2_PHIT, "0x42a354 → 0x429a20") - 0x48u + 0x30u, v);
}
static void b_g2_sky_ext(char *path, const char *ext) { const uint32_t a[2] = { U(path), U(ext) }; gate_call(0x4c3de0u, g2_al(21, GC_G2_SKY, "0x497c2d → 0x4c3de0") - 0x68cu + 8u, 0, a, 2); }
static void *b_g2_sky_unpack(unpack_buf *u, const char *n) { const uint32_t a[1] = { U(n) }; return (void *)(uintptr_t)gate_call(0x4c1f00u, g2_al(22, GC_G2_SKY, "0x497c66 → 0x4c1f00") - 0x688u + 4u, U(u), a, 1); }
static void b_g2_sky_free(unpack_buf *u) { gate_call(0x4c1de0u, g2_al(23, GC_G2_SKY, "0x497cf9 → 0x4c1de0") - 0x684u, U(u), NULL, 0); }
#undef U
static void gmisc2_bind(void)
{
    g_gmisc2.diff_pick = (uint8_t *)(uintptr_t)0x578c0fu;
    g_gmisc2.cb_standard = 0x499200u; g_gmisc2.cb_cata = 0x499250u; g_gmisc2.cb_cancel = 0x499410u;
    g_gmisc2.cb_diff[0] = 0x4993b0u; g_gmisc2.cb_diff[1] = 0x4993d0u; g_gmisc2.cb_diff[2] = 0x4993f0u; g_gmisc2.cb_back = 0x498470u;
    g_gmisc2.sky_box = (const float *)(uintptr_t)0x5682d8u;
    g_gmisc2.fx_names = (const char *const *)(uintptr_t)0x52fcd4u;
    gmisc2_calls *c = &g_gmisc2_calls;
    c->m2_new_load = b_g2_m2_new; c->m2_open_load = b_g2_open_load; c->steam_ctx = b_g2_steam_ctx; c->stats_req = b_g2_stats_req;
    c->ta_unlocked = b_g2_ta_unl; c->m2_new_opt = b_g2_m2_new; c->m2_open_opt = b_g2_open_opt;
    c->pick_ta0 = c->pick_ta1 = c->pick_ta2 = b_g2_pick; c->layout = b_g2_layout;
    c->reset_std = b_g2_reset_std; c->reset_ta = b_g2_reset_ta; c->reset_cata = b_g2_reset_cata; c->layout_cancel = b_g2_layout_again;      /* end / fade: the ports, no gates (demo_end, music_fade) */
    c->pick_fn = b_g2_pick_fn; c->pick_script = b_g2_pick_script; c->text_init = b_g2_text_init;
    c->tex_boss1 = b_g2_tex1; c->tex_boss2 = b_g2_tex2; c->tex_boss3 = b_g2_tex3; c->tex_boss4 = b_g2_tex4; c->tex_boss5 = b_g2_tex5;
    c->tex_boss7 = b_g2_tex8; c->tex_xx = b_g2_tex_xx; c->purge_model = b_g2_purge_model; c->hit_fx = b_g2_hit_fx;
    c->sky_ext = b_g2_sky_ext; c->sky_unpack = b_g2_sky_unpack; c->sky_free = c->sky_free2 = b_g2_sky_free;
}
static long g_g2h[H_G2_LAST - H_G2_FIRST + 1];
static void rep_g2(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    g_g2h[f->h - &H[H_G2_FIRST]]++;
    switch (f->h - H) {
    case H_G2_TITLE_PICK_NEW: title_pick_new(); break;
    case H_G2_TITLE_PICK_TA: title_pick_ta(); break;
    case H_G2_TITLE_PICK_LOAD: gc_push(GC_G2_LOAD, f->esp); title_pick_load(); gc_pop(); break;
    case H_G2_TITLE_PICK_OPT: gc_push(GC_G2_OPT, f->esp); title_pick_opt(); gc_pop(); break;
    case H_G2_TITLE_DIFF0: gc_push(GC_G2_DIFF, f->esp); title_diff0(); gc_pop(); break;
    case H_G2_TITLE_DIFF1: gc_push(GC_G2_DIFF, f->esp); title_diff1(); gc_pop(); break;
    case H_G2_TITLE_DIFF2: gc_push(GC_G2_DIFF, f->esp); title_diff2(); gc_pop(); break;
    case H_G2_TITLE_MODE_PICK2: gc_push(GC_G2_MP2, f->esp); title_mode_pick2(); gc_pop(); break;
    case H_G2_TITLE_PICK_STANDARD: gc_push(GC_G2_STD, f->esp); title_pick_standard(); gc_pop(); break;
    case H_G2_TITLE_PICK_CATA: gc_push(GC_G2_CATA, f->esp); title_pick_cata(); gc_pop(); break;
    case H_G2_TITLE_DIFF_AGAIN: gc_push(GC_G2_AGAIN, f->esp); title_diff_again(); gc_pop(); break;
    case H_G2_TITLE_BACK: f->r_eax = (f->r_eax & ~0xffu) | title_back(); break;
    case H_G2_TA_STAGE_BEGIN: gc_push(GC_G2_TA, f->esp); ta_stage_begin(); gc_pop(); break;
    case H_G2_DEMO_MAP_SET: demo_map_set(o, (const char *)(uintptr_t)a[0]); break;
    case H_G2_DIALOG_PICK: gc_push(GC_G2_DPICK, f->esp); dialog_pick(o, (int32_t)a[0]); gc_pop(); break;
    case H_G2_DIALOG_MSG: gc_push(GC_G2_MSG, f->esp); dialog_msg(o, (const float *)(uintptr_t)a[0], (int32_t)a[1], (const char *)(uintptr_t)a[2]); gc_pop(); break;
    case H_G2_EFFECTS_SL2_LOAD: f->r_eax = (uint32_t)effects_sl2_load(); break;
    case H_G2_SL2_LOAD: f->r_eax = (uint32_t)sl2_load(o, (const char *)(uintptr_t)a[0]); break;
    case H_G2_TEX_REHOOK: gc_push(GC_G2_REHOOK, f->esp); tex_rehook(); gc_pop(); break;
    case H_G2_RC_PURGE: gc_push(GC_G2_PURGE, f->esp); rc_purge(); gc_pop(); break;
    case H_G2_PARTICLE_HIT_START: gc_push(GC_G2_PHIT, f->esp); f->r_eax = (uint32_t)particle_hit_start(o, (void *)(uintptr_t)a[0], (int32_t)a[1], (const void *)(uintptr_t)a[2], (const void *)(uintptr_t)a[3]); gc_pop(); break;
    case H_G2_SKYBOX_SETUP: gc_push(GC_G2_SKY, f->esp); skybox_setup(o, (int32_t)a[0], (const uint8_t *)(uintptr_t)a[1], (const float *)(uintptr_t)a[2]); gc_pop(); break;
    case H_G2_BOSS2_DRAW: boss2_draw((drawrec *)(uintptr_t)a[0], (bs2_boss *)(uintptr_t)a[1]); break;
    case H_G2_MAIN2_CLEAR0_A: main2_clear0_a(o); break;
    default: main2_clear0_b(o); break;
    }
}
static void gmisc2_note(void)
{
    if (H[H_G2_FIRST].mode != 2) return;
    rh_log("hook-note gmisc2: retail-entered:");
    for (int i = 0; i <= H_G2_LAST - H_G2_FIRST; i++) if (g_g2h[i]) rh_log(" %s %ld;", H[H_G2_FIRST + i].name, g_g2h[i]);
    rh_log("\nhook-note gmisc2 gated:");
    for (int i = 0; i < 26; i++) if (g_g2g[i]) rh_log(" [%d] %ld;", i, g_g2g[i]);
    rh_log("\n");
}
