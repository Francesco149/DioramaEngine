/* rh_gapp.inc — included by rh_hooks.c after rh_gwndproc.inc: src/gapp.c — the message pump 0x40b0a0 (retail's app_main
 * calls it once: the whole run then plays inside its port) and the engine ini 0x4068e0 — entry hooks. Win32 through retail's
 * IAT. Gates (the callees with gates of their own entered through their hooks):
 *   GC_APUMP 0x40b0a0 (sub esp 1Ch, 4 pushes): 0x40b118 → 0x40ae30, 0x40b11f → 0x40ae90 at − 0x2c.
 *   GC_EINI  0x4068e0 (push ecx, 1 push): 0x4068ed → 0x4cc2f0 at − 0xc (1), 0x406903 → 0x4c91d0 − 0x14 (2), 0x40690f →
 *            0x4ba200 − 0xc, 0x40691d → 0x406150 − 0x10, 0x406931 → 0x4c91d0 − 0x14 (2), 0x40693d → 0x4cc2f0 − 0x10 (1),
 *            0x40694e → 0x4c91d0 − 0x18 (2).
 *   GC_AWIN  0x408f40 (sub esp 68h, 4 pushes): 0x409098 → 0x4cc2f0 − 0x7c (1), 0x4090a9 / 0x4090ba → 0x4c8f10 − 0x84 (2),
 *            0x4090c6 → 0x4cc2f0 − 0x80 (1), 0x4090d7 / 0x4090e8 → 0x4c8f10 − 0x88 (2). The window's messages during
 *            CreateWindowExA reach the procedure's port nested (rh_gwndproc.inc: off retail's stack). */
#include "gapp.h"
#include "rterror.h"
static long g_apg[16];
static uint32_t ap_sp(int k, int kind, uint32_t depth, uint32_t n, const char *what)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != kind)
        rh_fatal("gates: %s outside its function (context %d, want %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1, kind);
    g_apg[k]++;
    return g_gc_esp[g_gc_n - 1] - depth + 4u * n;
}
static void b_ap_reset(void) { gate_call(0x40ae30u, ap_sp(0, GC_APUMP, 0x2c, 0, "0x40b118 → 0x40ae30"), 0, NULL, 0); }
static int32_t b_ap_frame(void) { return (int32_t)gate_call(0x40ae90u, ap_sp(1, GC_APUMP, 0x2c, 0, "0x40b11f → 0x40ae90"), 0, NULL, 0); }
#define EI_SEL(name, k, depth, what) static gi_section *name(cini *f, const char *s) \
    { const uint32_t a[1] = { A(s) }; return (gi_section *)(uintptr_t)gate_call(0x4cc2f0u, ap_sp(k, GC_EINI, depth, 1, what), A(f), a, 1); }
#define EI_BYTE(name, k, depth, what) static int32_t name(cini *f, const char *key, uint8_t *o) \
    { const uint32_t a[2] = { A(key), A(o) }; return (int32_t)gate_call(0x4c91d0u, ap_sp(k, GC_EINI, depth, 2, what), A(f), a, 2); }
EI_SEL(b_ei_sel_kernel, 2, 0xc, "0x4068ed → 0x4cc2f0")
EI_BYTE(b_ei_get_sstp, 3, 0x10, "0x406903 → 0x4c91d0")
EI_BYTE(b_ei_get_hires, 6, 0x10, "0x406931 → 0x4c91d0")
EI_SEL(b_ei_sel_renderer, 7, 0xc, "0x40693d → 0x4cc2f0")
EI_BYTE(b_ei_get_windowed, 8, 0x10, "0x40694e → 0x4c91d0")
#undef EI_SEL
#undef EI_BYTE
#define AW_SEL(name, k, depth, what) static gi_section *name(cini *f, const char *s) \
    { const uint32_t a[1] = { A(s) }; return (gi_section *)(uintptr_t)gate_call(0x4cc2f0u, ap_sp(k, GC_AWIN, depth, 1, what), A(f), a, 1); }
#define AW_INT(name, k, depth, what) static int32_t name(cini *f, const char *key, int32_t *o) \
    { const uint32_t a[2] = { A(key), A(o) }; return (int32_t)gate_call(0x4c8f10u, ap_sp(k, GC_AWIN, depth, 2, what), A(f), a, 2); }
AW_SEL(b_aw_sel_kernel, 9, 0x7c, "0x409098 → 0x4cc2f0")
AW_INT(b_aw_pos_x, 9, 0x80, "0x4090a9 → 0x4c8f10")
AW_INT(b_aw_pos_y, 9, 0x80, "0x4090ba → 0x4c8f10")
AW_SEL(b_aw_sel_renderer, 9, 0x7c, "0x4090c6 → 0x4cc2f0")
AW_INT(b_aw_bb_w, 9, 0x80, "0x4090d7 → 0x4c8f10")
AW_INT(b_aw_bb_h, 9, 0x80, "0x4090e8 → 0x4c8f10")
#undef AW_SEL
#undef AW_INT
static int32_t b_ei_sstp_ok(void) { return (int32_t)gate_call(0x4ba200u, ap_sp(4, GC_EINI, 0x8, 0, "0x40690f → 0x4ba200"), 0, NULL, 0); }
static void b_ei_sstp_init(void) { gate_call(0x406150u, ap_sp(5, GC_EINI, 0xc, 0, "0x40691d → 0x406150"), 0, NULL, 0); }
#define IAT(T, va) (*(T *const *)(uintptr_t)(va))
static void gapp_bind(void)
{
    gapp_calls *c = &g_gapp_calls;
    c->peek = IAT(__typeof__(*c->peek), 0x52b2f8u);
    c->translate = IAT(__typeof__(*c->translate), 0x52b2f4u);
    c->dispatch = IAT(__typeof__(*c->dispatch), 0x52b2fcu);
    c->wait = IAT(__typeof__(*c->wait), 0x52b2f0u);
    c->dev_reset = b_ap_reset; c->frame = b_ap_frame;
    c->sel_kernel = b_ei_sel_kernel; c->get_sstp = b_ei_get_sstp; c->sstp_ok = b_ei_sstp_ok; c->sstp_init = b_ei_sstp_init;   /* gates → the rows sstp_running / sstp_addr */
    c->get_hires = b_ei_get_hires; c->sel_renderer = b_ei_sel_renderer; c->get_windowed = b_ei_get_windowed;
    c->w_image = IAT(__typeof__(*c->w_image), 0x52b364u);
    c->w_stock = IAT(__typeof__(*c->w_stock), 0x52b060u);
    c->w_register = IAT(__typeof__(*c->w_register), 0x52b38cu);
    c->w_active = IAT(__typeof__(*c->w_active), 0x52b388u);
    c->w_dc = IAT(__typeof__(*c->w_dc), 0x52b384u);
    c->w_caps = IAT(__typeof__(*c->w_caps), 0x52b064u);
    c->w_release = IAT(__typeof__(*c->w_release), 0x52b380u);
    c->w_create = IAT(__typeof__(*c->w_create), 0x52b37cu);
    c->w_cursor = IAT(__typeof__(*c->w_cursor), 0x52b34cu);
    c->w_sel_kernel = b_aw_sel_kernel; c->w_pos_x = b_aw_pos_x; c->w_pos_y = b_aw_pos_y;
    c->w_sel_renderer = b_aw_sel_renderer; c->w_bb_w = b_aw_bb_w; c->w_bb_h = b_aw_bb_h;
    c->w_desktop = IAT(__typeof__(*c->w_desktop), 0x52b328u);
    c->w_rect = IAT(__typeof__(*c->w_rect), 0x52b324u);
    c->w_adjust = IAT(__typeof__(*c->w_adjust), 0x52b378u);
    c->w_client = IAT(__typeof__(*c->w_client), 0x52b354u);
    c->w_brush = IAT(__typeof__(*c->w_brush), 0x52b068u);
    c->w_select = IAT(__typeof__(*c->w_select), 0x52b040u);
    c->w_fill = IAT(__typeof__(*c->w_fill), 0x52b350u);
    c->w_delete = IAT(__typeof__(*c->w_delete), 0x52b054u);
    g_gapp = (gapp_refs){ (uint8_t *)(uintptr_t)0x557817u, (uint32_t *)(uintptr_t)0x56eea8u, (uint8_t *)(uintptr_t)0x5676b1u,
                          (uint8_t *)(uintptr_t)0x56ed8eu, (const HINSTANCE *)(uintptr_t)0x56eea0u, (HWND *)(uintptr_t)0x56eea4u,
                          (WNDPROC)(uintptr_t)0x408820u };
}
#undef IAT
static long g_aph[3];
static void rep_gapp(hframe *f)
{
    switch (f->h->va) {
    case 0x40b0a0u: g_aph[0]++; gc_push(GC_APUMP, f->esp); app_pump(); gc_pop(); f->r_eax = 0; break;
    case 0x408f40u: g_aph[2]++; gc_push(GC_AWIN, f->esp); f->r_eax = (uint32_t)app_window((cini *)(uintptr_t)f->a[0]); gc_pop(); break;
    case 0x4068e0u: g_aph[1]++; gc_push(GC_EINI, f->esp); f->r_eax = (uint32_t)engine_ini((cini *)(uintptr_t)f->a[0]); gc_pop(); break;
    default: rh_fatal("rep_gapp: no port for %08x", f->h->va);
    }
}
static void gapp_note(void)
{
    if (g_aph[0] | g_aph[1] | g_aph[2])
        rh_log("hook-note gapp: pump %ld engine_ini %ld window %ld (its ini %ld); gates reset %ld frame %ld ini %ld/%ld/%ld/%ld/%ld sstp %ld/%ld\n", g_aph[0], g_aph[1], g_aph[2], g_apg[9],
               g_apg[0], g_apg[1], g_apg[2], g_apg[3], g_apg[6], g_apg[7], g_apg[8], g_apg[4], g_apg[5]);
}
/* ---- the app init 0x40a320 (GC_AINIT) and app_main 0x40aa50 (GC_AMAIN): every callee with gates of its own (all of them
 * ported but the platform 0x408180, SSTP's report 0x4ba4f0, the crash reporter 0x407310, _mbsrchr) gated (the shutdown 0x40a820: its port, rh_gquit.inc)
 * at its call site (tools/ida/spdelta.py: the depth, the arguments in it); the clouds' virtuals: whited out (fatal). The device
 * wrappers 0x4078d0 / 0x4078f0 / 0x407910: the port's, direct (rhost's proxies). ---- */
static long g_aig[64];
#define AI_SP(k, kind, depth, n, what) ap_sp(k, kind, depth, n, what)
#define G0(name, k, fn, depth, what) static void name(void) { g_aig[k]++; gate_call(fn, AI_SP(10, GC_AINIT, depth, 0, what), 0, NULL, 0); }
#define G0R(name, k, fn, depth, what) static int32_t name(void) { g_aig[k]++; return (int32_t)gate_call(fn, AI_SP(10, GC_AINIT, depth, 0, what), 0, NULL, 0); }
G0(b_ai_platform, 0, 0x408180u, 0x2b0, "0x40a373 → 0x408180")
G0(b_ai_exe_cwd, 1, 0x4c76e0u, 0x2b0, "0x40a378 → 0x4c76e0")
static int32_t b_ai_save_path0(char *o, uint8_t h) { g_aig[2]++; const uint32_t a[2] = { A(o), h }; return (int32_t)gate_call(0x4c72b0u, AI_SP(10, GC_AINIT, 0x2b8, 2, "0x40a386 → 0x4c72b0"), 0, a, 2); }
static int32_t b_ai_mkdirs(const char *p) { g_aig[3]++; const uint32_t a[1] = { A(p) }; return (int32_t)gate_call(0x4d8c40u, AI_SP(10, GC_AINIT, 0x2bc, 1, "0x40a393 → 0x4d8c40"), 0, a, 1); }
static unsigned char *b_ai_rchr(const unsigned char *s, unsigned c) { g_aig[4]++; const uint32_t a[2] = { A(s), c }; return (unsigned char *)(uintptr_t)gate_call(0x4f71f6u, AI_SP(10, GC_AINIT, 0x2b8, 2, "0x40a3b9 → 0x4f71f6"), 0, a, 2); }
#define GI_INIT(name, k, depth, what) static cini *name(cini *f, const char *p) \
    { g_aig[k]++; const uint32_t a[1] = { A(p) }; return (cini *)(uintptr_t)gate_call(0x4cbfe0u, AI_SP(10, GC_AINIT, depth, 1, what), A(f), a, 1); }
#define GI_LOAD(name, k, depth, what) static int32_t name(cini *f) { g_aig[k]++; return (int32_t)gate_call(0x4cc310u, AI_SP(10, GC_AINIT, depth, 0, what), A(f), NULL, 0); }
#define GI_FREE(name, k, depth, what) static void name(cini *f) { g_aig[k]++; gate_call(0x40a2a0u, AI_SP(10, GC_AINIT, depth, 0, what), A(f), NULL, 0); }
#define GI_INT(name, k, depth, what) static int32_t name(cini *f, const char *key, int32_t *o) \
    { g_aig[k]++; const uint32_t a[2] = { A(key), A(o) }; return (int32_t)gate_call(0x4c8f10u, AI_SP(10, GC_AINIT, depth, 2, what), A(f), a, 2); }
GI_INIT(b_ai_c_init, 5, 0x2b4, "0x40a3f4 → 0x4cbfe0")
GI_LOAD(b_ai_c_load, 6, 0x2b0, "0x40a404 → 0x4cc310")
static int32_t b_ai_c_basedir(cini *f, const char *k, char *o, int32_t n, int32_t e)
{ g_aig[7]++; const uint32_t a[4] = { A(k), A(o), (uint32_t)n, (uint32_t)e }; return (int32_t)gate_call(0x4c8ca0u, AI_SP(10, GC_AINIT, 0x2c0, 4, "0x40a41d → 0x4c8ca0"), A(f), a, 4); }
GI_INT(b_ai_c_here, 8, 0x2b8, "0x40a434 → 0x4c8f10")
#define GI_SETS(name, k, what) static ms_string *name(cini *f, const char *key, const char *v, int32_t e) \
    { g_aig[k]++; const uint32_t a[3] = { A(key), A(v), (uint32_t)e }; return (ms_string *)(uintptr_t)gate_call(0x4cb2f0u, AI_SP(10, GC_AINIT, 0x2bc, 3, what), A(f), a, 3); }
GI_SETS(b_ai_set0, 9, "0x40a467 / 0x40a4b5 → 0x4cb2f0")
GI_SETS(b_ai_set1, 9, "0x40a477 / 0x40a4c5 → 0x4cb2f0")
GI_SETS(b_ai_set2, 9, "0x40a487 / 0x40a4d5 → 0x4cb2f0")
GI_SETS(b_ai_set3, 9, "0x40a4a8 / 0x40a4f6 → 0x4cb2f0")
GI_SETS(b_ai_set4, 9, "0x40a4b5 / 0x40a506 → 0x4cb2f0")
static ms_string *b_ai_set_here(cini *f, const char *key, int32_t v, int32_t radix)
{ g_aig[11]++; const uint32_t a[3] = { A(key), (uint32_t)v, (uint32_t)radix }; return (ms_string *)(uintptr_t)gate_call(0x4cb480u, AI_SP(10, GC_AINIT, 0x2bc, 3, "0x40a498 → 0x4cb480"), A(f), a, 3); }
static int32_t b_ai_c_save(cini *f) { g_aig[12]++; return (int32_t)gate_call(0x4c98e0u, AI_SP(10, GC_AINIT, 0x2b0, 0, "0x40a50f → 0x4c98e0"), A(f), NULL, 0); }
GI_FREE(b_ai_c_free, 13, 0x2b0, "0x40a536 → 0x40a2a0")
static int32_t b_ai_save_path(char *o, uint8_t h) { g_aig[14]++; const uint32_t a[2] = { A(o), h }; return (int32_t)gate_call(0x4c72b0u, AI_SP(10, GC_AINIT, 0x2b8, 2, "0x40a54b → 0x4c72b0"), 0, a, 2); }
GI_INIT(b_ai_y_init, 15, 0x2b4, "0x40a58e → 0x4cbfe0")
GI_LOAD(b_ai_y_load, 16, 0x2b0, "0x40a5a2 → 0x4cc310")
GI_INT(b_ai_y_ver, 17, 0x2b8, "0x40a5b9 → 0x4c8f10")
static int32_t b_ai_y_engine(cini *f) { g_aig[18]++; const uint32_t a[1] = { A(f) }; return (int32_t)gate_call(0x4068e0u, AI_SP(10, GC_AINIT, 0x2b4, 1, "0x40a5cd → 0x4068e0"), 0, a, 1); }
GI_FREE(b_ai_y_free_other, 19, 0x2b0, "0x40a60a → 0x40a2a0")
static gi_section *b_ai_y_kernel(cini *f, const char *s) { g_aig[20]++; const uint32_t a[1] = { A(s) }; return (gi_section *)(uintptr_t)gate_call(0x4cc2f0u, AI_SP(10, GC_AINIT, 0x2b4, 1, "0x40a623 → 0x4cc2f0"), A(f), a, 1); }
static int32_t b_ai_y_nomutex(cini *f, const char *k, uint8_t *o) { g_aig[21]++; const uint32_t a[2] = { A(k), A(o) }; return (int32_t)gate_call(0x4c91d0u, AI_SP(10, GC_AINIT, 0x2b8, 2, "0x40a636 → 0x4c91d0"), A(f), a, 2); }
G0R(b_ai_cmdline, 22, 0x406270u, 0x2b0, "0x40a665 → 0x406270")
G0R(b_ai_pools, 23, 0x4347d0u, 0x2b0, "0x40a674 → 0x4347d0")
G0(b_ai_ime_off, 24, 0x406840u, 0x2b0, "0x40a683 → 0x406840")
static uint8_t b_ai_cloud_has(void *o, uint32_t slot, const char *n) { rh_fatal("gapp: a cloud's config sync under rhost (whited out)"); return 0; }
static void b_ai_cloud_get(void *o, uint32_t slot, const char *n) { rh_fatal("gapp: a cloud's config sync under rhost (whited out)"); }
static int32_t b_ai_window(cini *f) { g_aig[25]++; const uint32_t a[1] = { A(f) }; return (int32_t)gate_call(0x408f40u, AI_SP(10, GC_AINIT, 0x2b4, 1, "0x40a73d → 0x408f40"), 0, a, 1); }
static int32_t b_ai_engine(void *f, char *err) { g_aig[26]++; const uint32_t a[2] = { A(f), A(err) }; return (int32_t)gate_call(0x406960u, AI_SP(10, GC_AINIT, 0x2b8, 2, "0x40a759 → 0x406960"), 0, a, 2); }
G0(b_ai_aspect, 27, 0x4d6ff0u, 0x2b0, "0x40a767 → 0x4d6ff0")
static int32_t b_ai_clear(uint32_t fl, uint32_t c, uint32_t st) { g_aig[28]++; const uint32_t a[3] = { fl, c, st }; return (int32_t)gate_call(0x4d7bc0u, AI_SP(10, GC_AINIT, 0x2bc, 3, "0x40a774 → 0x4d7bc0"), 0, a, 3); }
G0(b_ai_scene_on, 29, 0x4456f0u, 0x2b0, "0x40a791 → 0x4456f0")
static int32_t b_ai_game_cfg(void *f) { g_aig[30]++; const uint32_t a[1] = { A(f) }; return (int32_t)gate_call(0x407c70u, AI_SP(10, GC_AINIT, 0x2b4, 1, "0x40a7a5 → 0x407c70"), 0, a, 1); }
static void b_ai_ime_on(HWND h, uint8_t r) { g_aig[31]++; const uint32_t a[2] = { A(h), r }; gate_call(0x4067b0u, AI_SP(10, GC_AINIT, 0x2b8, 2, "0x40a7b5 → 0x4067b0"), 0, a, 2); }
static void b_ai_tables(void) { g_aig[32]++; const uint32_t a[2] = { 0x80004005u, 0 }; gate_call(0x445db0u, AI_SP(10, GC_AINIT, 0x2b0, 0, "0x40a7bd → 0x445db0"), 0, a, 0); }
static void b_ai_cursor(rcursor *o, HWND h) { g_aig[33]++; const uint32_t a[1] = { A(h) }; gate_call(0x434e80u, AI_SP(10, GC_AINIT, 0x2b4, 1, "0x40a7ce → 0x434e80"), A(o), a, 1); }
static void b_ai_flash(rflash *f) { g_aig[34]++; gate_call(0x442810u, AI_SP(10, GC_AINIT, 0x2b0, 0, "0x40a7d8 → 0x442810"), A(f), NULL, 0); }
GI_FREE(b_ai_y_free, 35, 0x2b0, "0x40a7ec → 0x40a2a0")
#undef G0
#undef G0R
#undef GI_INIT
#undef GI_LOAD
#undef GI_FREE
#undef GI_INT
#undef GI_SETS
/* app_main 0x40aa50 */
static void b_am_startup(uint32_t n) { g_aig[40]++; const uint32_t a[1] = { n }; gate_call(0x4cfcf0u, AI_SP(11, GC_AMAIN, 0x230, 1, "0x40aaae → 0x4cfcf0"), 0, a, 1); }
static int32_t b_am_init(char *e) { g_aig[41]++; const uint32_t a[1] = { A(e) }; return (int32_t)gate_call(0x40a320u, AI_SP(11, GC_AMAIN, 0x230, 1, "0x40aae3 → 0x40a320"), 0, a, 1); }
static int32_t b_am_post(void) { g_aig[42]++; return (int32_t)gate_call(0x40ad10u, AI_SP(11, GC_AMAIN, 0x22c, 0, "0x40aaeb → 0x40ad10"), 0, NULL, 0); }
static void b_am_pump(void) { g_aig[43]++; gate_call(0x40b0a0u, AI_SP(11, GC_AMAIN, 0x22c, 0, "0x40ab07 → 0x40b0a0"), 0, NULL, 0); }
static void gq_rh_shutdown(uint32_t entry);   /* rh_gquit.inc: the port's shutdown 0x40a820 under its context */
static void b_am_shutdown(void) { g_aig[44]++; gq_rh_shutdown(AI_SP(11, GC_AMAIN, 0x22c, 0, "0x40ab20 → 0x40a820") - 4u); }
static int32_t b_am_sstp(const char *t) { g_aig[45]++; const uint32_t a[1] = { A(t) }; return (int32_t)gate_call(0x4ba4f0u, AI_SP(11, GC_AMAIN, 0x230, 1, "0x40ab3e → 0x4ba4f0"), 0, a, 1); }
static uint8_t b_am_report(const char *t) { g_aig[46]++; const uint32_t a[1] = { A(t) }; return (uint8_t)gate_call(0x407310u, AI_SP(11, GC_AMAIN, 0x230, 1, "0x40ab51 → 0x407310"), 0, a, 1); }
/* WinMain 0x40abe0 (GC_WINMAIN) and its __try body 0x40abd0 (GC_WMTRY; from WinMain's port at 0x40ac66: its entry − 0x34 − 4) */
static uint32_t wm_try_e(const char *what)
{
    if (g_gc_n && g_gc_kind[g_gc_n - 1] == GC_WMTRY) return g_gc_esp[g_gc_n - 1];
    if (g_gc_n && g_gc_kind[g_gc_n - 1] == GC_WINMAIN) return g_gc_esp[g_gc_n - 1] - 0x34u - 4u;
    rh_fatal("gates: %s outside 0x40abd0 (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    return 0;
}
static char *b_wm_locale(int cat, const char *l) { g_aig[50]++; const uint32_t a[2] = { (uint32_t)cat, A(l) }; return (char *)(uintptr_t)gate_call(0x4fa27du, AI_SP(12, GC_WINMAIN, 0x2c, 2, "0x40ac10 → 0x4fa27d"), 0, a, 2); }
static int32_t b_wm_main_dbg(HINSTANCE h) { g_aig[51]++; const uint32_t a[1] = { A(h) }; return (int32_t)gate_call(0x40aa50u, AI_SP(12, GC_WINMAIN, 0x28, 1, "0x40ac26 → 0x40aa50"), 0, a, 1); }
static void *b_wm_se(void *fn) { g_aig[52]++; const uint32_t a[1] = { A(fn) }; return (void *)(uintptr_t)gate_call(0x4f90aeu, AI_SP(12, GC_WINMAIN, 0x28, 1, "0x40ac47 → 0x4f90ae"), 0, a, 1); }
static int32_t b_wm_main_try(HINSTANCE h) { g_aig[53]++; const uint32_t a[1] = { A(h) }; return (int32_t)gate_call(0x40aa50u, wm_try_e("0x40abd5 → 0x40aa50") - 4u + 4u, 0, a, 1); }
/* app_main's catch (rterror.h RT_TRY): its SEH registration where retail's own is — 0x40aa50's [ebp−0xc] = entry − 0x10, on
 * retail's stack above every gated callee (RtlUnwind refuses a target below the frames it unwinds; the hook stack is below
 * retail's) — and the hook / gate nesting a throw from below leaves behind: the hook frames, the hook stack's top, the
 * gate contexts, put back on the catch's longjmp (the gates' own stack switches end with the frames they were in) */
static void **rt_slot_amain(void)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_AMAIN) rh_fatal("rt catch: the try outside 0x40aa50 (context %d)", g_gc_n ? g_gc_kind[g_gc_n - 1] : -1);
    return (void **)(uintptr_t)(g_gc_esp[g_gc_n - 1] - 0x10u);
}
static long g_rt_caught;
static void rt_host_save(uint32_t *s) { s[0] = (uint32_t)g_hd; s[1] = g_hook_top; s[2] = (uint32_t)g_gc_n; }
static void rt_host_restore(const uint32_t *s)
{
    for (int i = (int)s[0]; i < g_hd; i++) { free(g_hf[i].buf); g_hf[i].buf = NULL; }
    g_hd = (int)s[0]; g_hook_top = s[1]; g_gc_n = (int)s[2];
}
static void rt_host_caught(int k, const char *text)
{
    g_rt_caught++;
    rh_log("rt catch: app_main caught a %s (frame %u)\n", k == 1 ? "RuntimeError" : "std::bad_alloc", g_frame);
    if (text) rh_log("rt catch: its text: %.511s\n", text);
}
static void gapp_init_bind(void)
{
    g_rt_catch_host.slot = rt_slot_amain; g_rt_catch_host.save = rt_host_save; g_rt_catch_host.restore = rt_host_restore;
    g_rt_catch_host.nlg = (uint32_t *)(uintptr_t)0x56d414u; g_rt_catch_host.caught = rt_host_caught;   /* __NLG_Destination + 4 */
    gapp_init_calls *c = &g_gapp_init_calls;
#define IAT(T, va) (*(T *const *)(uintptr_t)(va))
    c->co_init = IAT(__typeof__(*c->co_init), 0x52b474u);
    c->platform = b_ai_platform; c->exe_cwd = b_ai_exe_cwd; c->save_path0 = b_ai_save_path0; c->mkdirs = b_ai_mkdirs;
    c->module = IAT(__typeof__(*c->module), 0x52b270u);
    c->rchr = b_ai_rchr;
    c->c_init = b_ai_c_init; c->c_load = b_ai_c_load; c->c_basedir = b_ai_c_basedir; c->c_here = b_ai_c_here;
    c->c_set_str[0] = b_ai_set0; c->c_set_str[1] = b_ai_set1; c->c_set_str[2] = b_ai_set2; c->c_set_str[3] = b_ai_set3; c->c_set_str[4] = b_ai_set4;
    c->c_set_here = b_ai_set_here; c->c_save = b_ai_c_save;
    c->cwd = IAT(__typeof__(*c->cwd), 0x52b214u);
    c->c_free = b_ai_c_free; c->save_path = b_ai_save_path;
    c->y_init = b_ai_y_init; c->y_load = b_ai_y_load; c->y_ver = b_ai_y_ver; c->y_engine = b_ai_y_engine;
    c->find = IAT(__typeof__(*c->find), 0x52b304u);
    c->iconic = IAT(__typeof__(*c->iconic), 0x52b2e4u);
    c->show = IAT(__typeof__(*c->show), 0x52b338u);
    c->y_free_other = b_ai_y_free_other; c->y_kernel = b_ai_y_kernel; c->y_nomutex = b_ai_y_nomutex;
    c->mutex_new = IAT(__typeof__(*c->mutex_new), 0x52b218u);
    c->last_error = IAT(__typeof__(*c->last_error), 0x52b234u);
    c->cmdline = b_ai_cmdline; c->pools = b_ai_pools; c->ime_off = b_ai_ime_off;
    c->cloud_has = b_ai_cloud_has; c->cloud_get = b_ai_cloud_get;
    c->window = b_ai_window; c->engine = b_ai_engine; c->aspect = b_ai_aspect; c->clear = b_ai_clear; c->scene_on = b_ai_scene_on;
    c->game_cfg = b_ai_game_cfg; c->ime_on = b_ai_ime_on; c->tables = b_ai_tables; c->cursor = b_ai_cursor; c->flash = b_ai_flash;
    c->y_free = b_ai_y_free;
    c->startup = b_am_startup;
    c->process = IAT(__typeof__(*c->process), 0x52b230u);
    c->ws_set = IAT(__typeof__(*c->ws_set), 0x52b21cu);
    c->init = b_am_init; c->post_init = b_am_post;
    c->sleep = IAT(__typeof__(*c->sleep), 0x52b20cu);
    c->pump = b_am_pump; c->shutdown = b_am_shutdown; c->sstp_send = b_am_sstp; c->report = b_am_report;
    c->msgbox = IAT(__typeof__(*c->msgbox), 0x52b308u);
    c->locale = b_wm_locale;
    c->debugger = IAT(__typeof__(*c->debugger), 0x52b26cu);
    c->main_dbg = b_wm_main_dbg; c->se_translator = b_wm_se; c->se_fn = (void *)(uintptr_t)0x4074a0u; c->main_try = b_wm_main_try;
#undef IAT
    gapp_init_refs *r = &g_gapp_init;
    r->basedir = (char *)(uintptr_t)0x56ed90u; r->profile_here = (uint8_t *)(uintptr_t)0x56ed8cu; r->lang = (const int32_t *)(uintptr_t)0x55783cu;
    r->mutex = (HANDLE *)(uintptr_t)0x56ee9cu; r->steam_cfg = (void *const *)(uintptr_t)0x5b9558u; r->galaxy_cfg = (void *const *)(uintptr_t)0x5b9554u;
    r->cursor = (rcursor *)(uintptr_t)0x578c18u; r->flash = (rflash *)(uintptr_t)0x579628u; r->hinst = (HINSTANCE *)(uintptr_t)0x56eea0u;
    r->in_pump = (uint8_t *)(uintptr_t)0x5db114u; r->quitting = (uint8_t *)(uintptr_t)0x56ed8du; r->sstp = (const uint8_t *)(uintptr_t)0x56ec8cu;
}
static long g_aih[5];
static void rep_gapp_init(hframe *f)
{
    switch (f->h->va) {
    case 0x40a320u: g_aih[0]++; gc_push(GC_AINIT, f->esp); f->r_eax = (uint32_t)app_init((char *)(uintptr_t)f->a[0]); gc_pop(); break;
    case 0x40aa50u: g_aih[1]++; gc_push(GC_AMAIN, f->esp); f->r_eax = (uint32_t)app_main((HINSTANCE)(uintptr_t)f->a[0]); gc_pop(); break;
    case 0x40abe0u: gc_push(GC_WINMAIN, f->esp); f->r_eax = (uint32_t)app_winmain((HINSTANCE)(uintptr_t)f->a[0], (HINSTANCE)(uintptr_t)f->a[1],
                                                                (LPSTR)(uintptr_t)f->a[2], (int)f->a[3]); gc_pop(); break;
    case 0x40abd0u: gc_push(GC_WMTRY, f->esp); f->r_eax = (uint32_t)app_main_try((HINSTANCE)(uintptr_t)f->a[0], (HINSTANCE)(uintptr_t)f->a[1],
                                                                (LPSTR)(uintptr_t)f->a[2], (int)f->a[3]); gc_pop(); break;
    case 0x4078d0u: g_aih[2]++; d3d_begin(); break;
    case 0x4078f0u: g_aih[3]++; d3d_end(); break;
    case 0x407910u: g_aih[4]++; d3d_present(); break;
    default: rh_fatal("rep_gapp_init: no port for %08x", f->h->va);
    }
}
static void gapp_init_note(void)
{
    if (!(g_aih[0] | g_aih[1] | g_aih[2])) return;
    rh_log("hook-note gapp init: app_init %ld app_main %ld begin %ld end %ld present %ld; gates:", g_aih[0], g_aih[1], g_aih[2], g_aih[3], g_aih[4]);
    for (int i = 0; i < 64; i++) if (g_aig[i]) rh_log(" [%d] %ld;", i, g_aig[i]);
    rh_log("\n");
}
