/* rh_gscra.inc — included by rh_hooks.c after rh_gscrb.inc (it uses gate_call, gate_call_cd and an_init from rh_gactnew.inc,
 * fx_spawn_at, gc_push, gate_sp_bgm / gate_sp_exit, gate_sp_fxn from rh_geffect.inc, scb_ctx from rh_gscrb.inc; bind_gscra runs
 * last: it rebinds the ported callers' retired gates into half A's ports — the music fade, the exit's and the windows' script
 * lock, the effect spawner's GoXx): the retail call gates of the script interpreter's callees, half A (src/gscr_act.c, gscr_obj.c,
 * gscr_sys.c, gscr_wnd.c and rterror.c's message format / RuntimeError text), the contexts their ported callees with gates
 * need, and the hook rows' replace / shadow code (rep_gscra, pre_gscra / post_gscra, by retail VA). Contexts — the entry ESP
 * of the function whose call sites run next; a call site's ESP = it − the frame there (before the argument pushes), a
 * callee's entry = that − 4 × its arguments − 4:
 *   GC_SA_FX      0x4912b0: sub esp 3Ch; ebx esi edi (0x48) — both effects' 0x429a20 calls at − 0x48 (fx_spawn_at).
 *   GC_SA_NEW     0x4951d0: push −1 / handler / fs:0; esi edi; the cookie (0x18) — 0x449d20's entry − 0x30 (5 arguments).
 *   GC_SA_SHOT    0x494ef0: no frame — 0x4b1fd0's entry − 0x5C (22 arguments: GC_XN_PROJ).
 *   GC_SA_MOTION  0x494c50: esi edi (8) — 0x44eb00's entry − 0xC (GC_PLSKIN).
 *   GC_SO_NODEFX  0x496590: sub esp 24h; esi (0x28) — 0x429a20 at − 0x28.
 *   GC_SO_IMG     0x495650: sub esp 108h (the cookie); esi edi (0x110) — the gates 0x4956ab / 0x4956ca (→ 0x4de640) at − 0x110.
 *   GC_SO_PICTURE 0x4979e0: push −1 / handler / fs:0; sub esp 60h (a cookie); ebx esi edi; the cookie (0x7C) — 0x4a3bf0's
 *                 entry − 0x84 (1 argument).
 *   GC_SO_PIC     0x4a3bf0: sub esp 124h (the cookie); ebx esi (0x12C) — the gate 0x4a3d4f (→ 0x4de640) at − 0x134 (edi and
 *                 0x4a1870's argument still pushed); or GC_SO_PICTURE's − 0x84 − 0x134.
 *   GC_SB_CMD     0x4967a0: push −1 / handler / fs:0; esi edi; the cookie (0x18) — every boss gate at − 0x18.
 *   GC_SS_GOTO    0x490df0: no frame — the gate 0x490e09 (→ 0x43dcb0) at − 0.
 *   GC_SS_SFO     0x43f2e0: push −1 / handler / fs:0; sub esp 130h (a cookie); 4 pushes; the cookie (0x150) — 0x43f374 (→ 0x43d210,
 *                 ECX the handle, EDX the header) at − 0x164 (sprintf's 5 arguments still pushed), 0x43f3cc / 0x43f471 (→ 0x4c1de0)
 *                 at − 0x150.
 *   GC_SS_SCM     0x440940 and GC_SS_SBE 0x43f980: the same with sub esp 124h (0x144) — the loads at − 0x158, the releases − 0x144.
 *   GC_SS_ACHV    0x4c0150 / 0x4c0220 / 0x4c0280 / 0x4c02e0 / 0x4c0340 / 0x4c0390: no frame — their 0x4c00d0 gates at − 0.
 *   GC_SS_CLEAR   0x40c2b0: no frame — 0x4c0150's entry − 4 (GC_SS_ACHV); its tail jmps to 0x40c0c0 keep its entry ESP: the gates
 *                 call at + 4.
 *   GC_SS_SWORD   0x42f3e0: no frame — its tail jmp to 0x42ecf0 keeps its entry ESP (GC_PSUPD there).
 *   GC_SW_MSG     0x496ee0: esi (4) — 0x49a500's entry − 8 (GC_DLGLAYOUT).
 *   GC_SW_DIALOG  0x497590: push −1 / handler / fs:0; sub esp 10h; 4 pushes; the cookie (0x30) — 0x49a500's entry − 0x34.
 *   GC_SW_MENU    0x496fe0: no frame — 0x446380's entry − 8 (1 argument: GC_PAUSE).
 *   GC_SW_TEXT    0x497190: push −1 / handler / fs:0; ecx ebp esi edi; the cookie (0x20) — 0x49d700's entry − 0x24 (thiscall).
 *   GC_SW_WTINIT  0x49d700: push ebp; and esp, ~7; sub esp 538h; esi edi — the gate 0x49d738 (→ 0x4df590) at ((entry − 4) & ~7)
 *                 − 0x540; or GC_SW_TEXT's − 0x24 first.
 * The rest call only ported code without gates (actor_place, chan_set, anim_set, the pools, the dialog's set-up / input,
 * half B's lookups (actor_by_sid, map_find, mesh_node, pic_find, region_bounds, box_order, path_dir) and player reset (pl_reset),
 * gs_play, the sound queue (its lock: retail's critical section, the sound thread a fiber), act_se (its sound bound
 * straight), rt_measure, the string helpers). Scrub-before sites: rh_gscra.sites. */
#include "gscr_act.h"
#include "gscr_obj.h"
#include "gscr_sys.h"
#include "gscr_wnd.h"
#include "rterror.h"
static long g_scg[48];                    /* gates and wrappers (see each) */
static uint32_t scg_ctx(int k, int kind, const char *what)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != kind)
        rh_fatal("gates: %s outside its function (%d; context %d)", what, k, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_scg[k]++;
    return g_gc_esp[g_gc_n - 1];
}
static float scg_f(uint32_t v) { float x; memcpy(&x, &v, 4); return x; }
static uint32_t scg_b(float x) { uint32_t b; memcpy(&b, &x, 4); return b; }
static void *scg_fx(uint32_t sp, int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                    const void *stats, float h, float i, int32_t j, int32_t k, int32_t l)
{
    const uint32_t v[12] = { (uint32_t)id, A(pos), A(rot), A(scale), (uint32_t)under, (uint32_t)side, A(stats), scg_b(h), scg_b(i),
                             (uint32_t)j, (uint32_t)k, (uint32_t)l };
    return (void *)(uintptr_t)fx_spawn_at(sp, v);   /* the port spawner at its retail entry */
}

/* ---- gscr_act.c ---- */
static void *b_sa_fx_free(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                          const void *stats, float h, float i, int32_t j, int32_t k, int32_t l)              /* 0x4913c5 → 0x429a20 */
{ return scg_fx(scg_ctx(0, GC_SA_FX, "0x4912b0's effect") - 0x48u, id, pos, rot, scale, under, side, stats, h, i, j, k, l); }
static void *b_sa_fx_held(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                          const void *stats, float h, float i, int32_t j, int32_t k, int32_t l)              /* 0x491440 → 0x429a20 */
{ return scg_fx(scg_ctx(1, GC_SA_FX, "0x4912b0's attached effect") - 0x48u, id, pos, rot, scale, under, side, stats, h, i, j, k, l); }
static int32_t b_sa_init(gplayer *a, int32_t id, int32_t st, int32_t kind, int32_t aso, int32_t side)      /* 0x49526d → 0x449d20 */
{ return an_init(scg_ctx(2, GC_SA_NEW, "0x4951d0's actor init") - 0x30u, a, id, st, kind, aso, side); }
static void *b_sa_shot(gplayer *o, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz, float f10,
                       float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19,
                       float f20, float f21, float f22)                                                     /* 0x494fa3 → 0x4b1fd0 */
{
    gc_push(GC_XN_PROJ, scg_ctx(3, GC_SA_SHOT, "0x494ef0's projectile") - 0x5cu);
    void *r = xx_projectile(o, b, kind, x, y, z, dx, dy, dz, f10, f11, f12, f13, f14, i15, i16, i17, f18, f19, f20, f21, f22);
    gc_pop();
    return r;
}
static aso_file *b_sa_skin(gplayer *a)                                                                       /* 0x494c6c → 0x44eb00 */
{ gc_push(GC_PLSKIN, scg_ctx(6, GC_SA_MOTION, "0x494c50's sword sprite") - 0xcu); aso_file *r = pl_skin(a); gc_pop(); return r; }

/* ---- gscr_obj.c ---- */
static void *b_so_node_fx(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                          const void *stats, float h, float i, int32_t j, int32_t k, int32_t l)              /* 0x496637 → 0x429a20 */
{ return scg_fx(scg_ctx(7, GC_SO_NODEFX, "0x496590's effect") - 0x28u, id, pos, rot, scale, under, side, stats, h, i, j, k, l); }
static IDirect3DBaseTexture9 *so_tex(uint32_t sp, const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c)
{
    const uint32_t v[6] = { A(path), (uint32_t)fmt, (uint32_t)a, (uint32_t)b, A(info), (uint32_t)c };
    return (IDirect3DBaseTexture9 *)(uintptr_t)gate_call(0x4de640u, sp, 0, v, 6);
}
static IDirect3DBaseTexture9 *b_so_img_tex(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c)   /* 0x4956ab */
{ return so_tex(scg_ctx(8, GC_SO_IMG, "0x495650's image") - 0x110u, path, fmt, a, b, info, c); }
static IDirect3DBaseTexture9 *b_so_img_tex_v2(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c)   /* 0x4956ca */
{ return so_tex(scg_ctx(9, GC_SO_IMG, "0x495650's picture") - 0x110u, path, fmt, a, b, info, c); }
static IDirect3DBaseTexture9 *b_so_pic_tex(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c)   /* 0x4a3d4f */
{
    if (!g_gc_n) rh_fatal("gates: 0x4a3bf0's texture outside its function");
    uint32_t e = g_gc_esp[g_gc_n - 1];
    switch (g_gc_kind[g_gc_n - 1]) {
    case GC_SO_PIC: break;
    case GC_SO_PICTURE: e -= 0x84u; break;                            /* 0x4979e0's port calling it */
    default: rh_fatal("gates: 0x4a3bf0's texture outside its function (%d)", (int)g_gc_kind[g_gc_n - 1]);
    }
    g_scg[10]++;
    return so_tex(e - 0x134u, path, fmt, a, b, info, c);
}
static const uint32_t SB_NEW[7] = { 0x46fb10u, 0x473180u, 0x476700u, 0x478fe0u, 0x47e8a0u, 0x482bd0u, 0x48b0f0u };
static const uint32_t SB_SETUP[7] = { 0x472170u, 0x472c60u, 0x475930u, 0x478a70u, 0x47dd80u, 0x482310u, 0x487e70u };
static const uint32_t SB_CMD2[5] = { 0x495a50u, 0x495a90u, 0x495ab0u, 0x495af0u, 0x495b30u };
static uint32_t sb_sp(int k) { return scg_ctx(11 + k, GC_SB_CMD, "0x4967a0's boss call") - 0x18u; }
#define SB_OBJ(n, i)                                                                                                       \
    static void *b_sb_new##i(void *o) { return (void *)(uintptr_t)gate_call(SB_NEW[i], sb_sp(0), A(o), NULL, 0); }       \
    static void *b_sb_setup##i(void *o) { return (void *)(uintptr_t)gate_call(SB_SETUP[i], sb_sp(1), A(o), NULL, 0); }
SB_OBJ(0, 0) SB_OBJ(1, 1) SB_OBJ(2, 2) SB_OBJ(3, 3) SB_OBJ(4, 4) SB_OBJ(5, 5) SB_OBJ(6, 6)
#undef SB_OBJ
static void b_sb_boss3_8(void) { gate_call(0x475dc0u, sb_sp(2), 0, NULL, 0); }                               /* 0x4968aa */
static void sb_cmd_q(int k, void *o, const int32_t *d, uint32_t n, void *boss)                               /* 0x496c5e → 0x48d520 */
{
    const uint32_t v[3] = { A(d), n, A(boss) };
    gate_call(0x48d520u, sb_sp(k), A(o), v, 3);
}
static void b_sb_boss1_cmd(void *o, const int32_t *d, uint32_t n, void *boss) { sb_cmd_q(3, o, d, n, boss); }
static void b_sb_boss2_cmd(void *o, const int32_t *d, uint32_t n, void *boss) { sb_cmd_q(4, o, d, n, boss); }
#define SB_CMD(i)                                                                                                          \
    static void b_sb_cmd##i(void *boss, const int32_t *d, uint32_t n)                                                      \
    { const uint32_t v[2] = { A(d), n }; gate_call(SB_CMD2[i], sb_sp(5), A(boss), v, 2); }
SB_CMD(0) SB_CMD(1) SB_CMD(2) SB_CMD(3) SB_CMD(4)
#undef SB_CMD

/* ---- gscr_sys.c ---- */
static void b_ss_map_go(int32_t map, int32_t a)                                                              /* 0x490e09 → 0x43dcb0 */
{
    const uint32_t v[2] = { (uint32_t)map, (uint32_t)a };
    gate_call(0x43dcb0u, scg_ctx(17, GC_SS_GOTO, "0x490df0's map change"), 0, v, 2);
}
static void *ss_load(int k, int kind, uint32_t below, unpack_buf *u, uint32_t *hdr, const char *name, uint32_t magic, uint32_t ver,
                     uint32_t size, int32_t missing_ok)
{
    const uint32_t v[5] = { A(name), magic, ver, size, (uint32_t)missing_ok };
    return (void *)(uintptr_t)gate_call_cd(0x43d210u, scg_ctx(k, kind, "a map file's load") - below, A(u), A(hdr), v, 5);
}
static void ss_free(int k, int kind, uint32_t below, unpack_buf *u)
{ gate_call(0x4c1de0u, scg_ctx(k, kind, "a map file's release") - below, A(u), NULL, 0); }
static void *b_ss_sfo_load(unpack_buf *u, uint32_t *hdr, const char *name, uint32_t magic, uint32_t ver, uint32_t size, int32_t m)
{ return ss_load(18, GC_SS_SFO, 0x164u, u, hdr, name, magic, ver, size, m); }                                /* 0x43f374 */
static void b_ss_sfo_free(unpack_buf *u) { ss_free(19, GC_SS_SFO, 0x150u, u); }                               /* 0x43f3cc */
static void b_ss_sfo_free2(unpack_buf *u) { ss_free(20, GC_SS_SFO, 0x150u, u); }                              /* 0x43f471 */
static void *b_ss_scm_load(unpack_buf *u, uint32_t *hdr, const char *name, uint32_t magic, uint32_t ver, uint32_t size, int32_t m)
{ return ss_load(21, GC_SS_SCM, 0x158u, u, hdr, name, magic, ver, size, m); }                                /* 0x4409d6 */
static void b_ss_scm_free(unpack_buf *u) { ss_free(22, GC_SS_SCM, 0x144u, u); }                               /* 0x440a25 */
static void b_ss_scm_free2(unpack_buf *u) { ss_free(23, GC_SS_SCM, 0x144u, u); }                              /* 0x440a62 */
static void *b_ss_sbe_load(unpack_buf *u, uint32_t *hdr, const char *name, uint32_t magic, uint32_t ver, uint32_t size, int32_t m)
{ return ss_load(24, GC_SS_SBE, 0x158u, u, hdr, name, magic, ver, size, m); }                                /* 0x43fa17 */
static void b_ss_sbe_free(unpack_buf *u) { ss_free(25, GC_SS_SBE, 0x144u, u); }                               /* 0x43fa6b */
static void b_ss_sbe_free2(unpack_buf *u) { ss_free(26, GC_SS_SBE, 0x144u, u); }                              /* 0x43fa8c */
static void ss_achv(int k, int32_t a)
{
    const uint32_t v[1] = { (uint32_t)a };
    gate_call(0x4c00d0u, scg_ctx(k, GC_SS_ACHV, "an achievement's unlock"), 0, v, 1);
}
static void b_ss_achv0(int32_t a) { ss_achv(27, a); }                                                        /* 0x4c023d */
static void b_ss_achv2(int32_t a) { ss_achv(28, a); }                                                        /* 0x4c029d */
static void b_ss_achv4(int32_t a) { ss_achv(29, a); }                                                        /* 0x4c02fd */
static void b_ss_achv6(int32_t a) { ss_achv(30, a); }                                                        /* 0x4c035e */
static void b_ss_achv13(int32_t a) { ss_achv(31, a); }                                                       /* 0x4c037a */
static void b_ss_achv7(int32_t a) { ss_achv(32, a); }                                                        /* 0x4c03ad */
static void b_ss_achv11(int32_t a) { ss_achv(33, a); }                                                       /* 0x4c016d */
static void b_ss_achv12(int32_t a) { ss_achv(34, a); }                                                       /* 0x4c0180 */
/* retired: rh_gcredits.inc rebinds clear_save[] to the port (0x40c0c0 gcredits.c) */
static uint32_t ss_clear_save(void) { return gate_call(0x40c0c0u, scg_ctx(35, GC_SS_CLEAR, "0x40c2b0's save") + 4u, 0, NULL, 0); }
static uint32_t b_ss_clear_save0(void) { return ss_clear_save(); }                                           /* 0x40c2e4 (jmp) */
static uint32_t b_ss_clear_save1(void) { return ss_clear_save(); }                                           /* 0x40c2fa (jmp) */
static uint32_t b_ss_clear_save2(void) { return ss_clear_save(); }                                           /* 0x40c30e (jmp) */
static uint32_t b_ss_clear_save3(void) { return ss_clear_save(); }                                           /* 0x40c324 (jmp) */
static void b_ss_clear_achv(void)                                                                            /* 0x40c2df … → 0x4c0150 */
{ gc_push(GC_SS_ACHV, scg_ctx(36, GC_SS_CLEAR, "0x40c2b0's achievements") - 4u); achv_rank(); gc_pop(); }
static void b_ss_stats(void)                                                                                 /* 0x42f3f8 (jmp) → 0x42ecf0 */
{ gc_push(GC_PSUPD, scg_ctx(37, GC_SS_SWORD, "0x42f3e0's stats update")); ps_update(); gc_pop(); }

/* ---- gscr_wnd.c ---- */
static void b_sw_msg_layout(rdialog *w)                                                                      /* 0x496f1c → 0x49a500 */
{ gc_push(GC_DLGLAYOUT, scg_ctx(38, GC_SW_MSG, "0x496ee0's layout") - 8u); dialog_layout(w); gc_pop(); }
static void b_sw_dlg_layout(rdialog *w)                                                                      /* 0x497751 → 0x49a500 */
{ gc_push(GC_DLGLAYOUT, scg_ctx(39, GC_SW_DIALOG, "0x497590's layout") - 0x34u); dialog_layout(w); gc_pop(); }
static void b_sw_menu(int32_t a) { gc_push(GC_PAUSE, scg_ctx(40, GC_SW_MENU, "0x496fe0's menu") - 8u); pause_toggle(a); gc_pop(); }   /* 0x496ffc */
static int32_t b_sw_text_init(rtext *t, HFONT font, uint32_t w, uint32_t h, uint8_t hires)                  /* 0x49d738 → 0x4df590 */
{
    if (!g_gc_n) rh_fatal("gates: 0x49d700's text object outside its function");
    uint32_t e = g_gc_esp[g_gc_n - 1];
    switch (g_gc_kind[g_gc_n - 1]) {
    case GC_SW_WTINIT: break;
    case GC_SW_TEXT: e -= 0x24u; break;                               /* 0x497190's port calling it */
    default: rh_fatal("gates: 0x49d700's text object outside its function (%d)", (int)g_gc_kind[g_gc_n - 1]);
    }
    g_scg[41]++;
    const uint32_t v[4] = { A(font), w, h, (uint32_t)hires };         /* (movzx; push) */
    return (int32_t)gate_call(0x4df590u, ((e - 4u) & ~7u) - 0x540u, A(t), v, 4);
}

/* ---- the ported callers' gates into half A's functions, retired: the same counters and context checks, then the port (none
 * of the four has gates of its own) ---- */
static void b_sca_bgm_fade(int32_t ms) { (void)gate_sp_bgm(0); music_fade(ms); }                             /* 0x43df52 → 0x4d4e30 */
static void b_sca_script_lock(void *o, int32_t a) { (void)gate_sp_exit(2); scr_lock(o, a); }                 /* 0x43ad94 → 0x491020 */
static void b_sca_msg_lock(gscr *s, int32_t n) { (void)scb_ctx(40, GC_SC_MSG, "a window's busy lock"); scr_lock(s, n); }   /* 0x49754a */
static void b_sca_ask_lock(gscr *s, int32_t n) { (void)scb_ctx(42, GC_SC_ASK, "a window's busy lock"); scr_lock(s, n); }   /* 0x49782a */
static void b_sca_fx_xx(int32_t id, const float *pos) { (void)gate_sp_fxn(0, 0x4c); sx_sub9(id, pos); }       /* 0x429d95 → 0x4958c0 */

/* ---- hook rows (by retail VA; the rows to add: the table at the end of this file). Replace: the port, each function with
 * gates under its context; shadow: the regions each writes from its pre-state, its EAX / AL / st0 ---- */
static long g_sch[128];                   /* calls by row (scra_ix order) */
static const uint32_t SCRA_VA[] = {
    0x494820u, 0x494870u, 0x4948b0u, 0x494900u, 0x494940u, 0x494a00u, 0x494a30u, 0x494a70u, 0x494ad0u, 0x494b50u, 0x494c10u,
    0x494c50u, 0x494cd0u, 0x494d70u, 0x494dd0u, 0x494e00u, 0x494e70u, 0x494ef0u, 0x494fb0u, 0x495060u, 0x4950b0u, 0x4951d0u, 0x495400u,
    0x495470u, 0x4912b0u, 0x443e10u, 0x44e9c0u, 0x446d90u, 0x42e810u, 0x449a00u, 0x48db50u, 0x48d730u, 0x48d750u, 0x48d780u,
    0x495b80u, 0x495c20u, 0x496590u, 0x4e8610u, 0x4978c0u, 0x497960u, 0x4979c0u, 0x4979e0u, 0x4a3bf0u,
    0x4a17e0u, 0x4a1870u, 0x495650u, 0x4958c0u, 0x4a18b0u, 0x4a1f30u, 0x4967a0u, 0x496700u, 0x495b10u,
    0x43d460u, 0x490df0u, 0x43d000u, 0x43d410u, 0x43d430u, 0x4d4e30u, 0x43d450u, 0x443350u, 0x496e80u,
    0x4d55e0u, 0x4d6000u, 0x43f2e0u, 0x43b370u, 0x440940u, 0x439200u, 0x4d7170u, 0x4d71d0u, 0x43f980u, 0x490ed0u,
    0x42f3e0u, 0x4c0220u, 0x4c0280u, 0x4c02e0u, 0x4c0340u, 0x4c0390u, 0x4c0150u, 0x40c2b0u,
    0x491020u, 0x496d90u, 0x496eb0u, 0x496ee0u, 0x4973c0u, 0x497190u, 0x497590u, 0x496fe0u, 0x49a3d0u, 0x49d960u, 0x49d800u, 0x49d700u,
    0x49dbc0u, 0x4c3f70u, 0x4c4420u, 0x4c42b0u,
};
#define SCRA_N (sizeof SCRA_VA / sizeof SCRA_VA[0])
static int scra_ix(uint32_t va)
{
    for (unsigned i = 0; i < SCRA_N; i++)
        if (SCRA_VA[i] == va) return (int)i;
    return -1;
}
static void rep_gscra(hframe *f)
{
    const uint32_t *a = f->a, e = f->esp;
    void *o = (void *)(uintptr_t)f->ecx;
#define P(i) ((void *)(uintptr_t)a[i])
#define F(i) scg_f(a[i])
#define AL(x) (f->r_eax = (f->r_eax & ~0xffu) | (uint8_t)(x))
    const int ix = scra_ix(f->h->va);
    if (ix < 0) rh_fatal("rep_gscra: no port for %08x", f->h->va);
    g_sch[ix]++;
    switch (f->h->va) {
    /* gscr_act.c */
    case 0x494820u: sa_look_obj((int32_t)a[0], (int32_t)a[1]); break;
    case 0x494870u: sa_look_at((int32_t)a[0], P(1)); break;
    case 0x4948b0u: sa_look_yaw((int32_t)a[0], F(1)); break;
    case 0x494900u: sa_heading((int32_t)a[0], F(1)); break;
    case 0x494940u: sa_head_to((int32_t)a[0], (int32_t)a[1]); break;
    case 0x494a00u: f->r_eax = sa_place((int32_t)a[0], P(1)); break;
    case 0x494a30u: sa_shadow((int32_t)a[0], (int32_t)a[1]); break;
    case 0x494a70u: sa_walk_to((int32_t)a[0], P(1), F(2), F(3)); break;
    case 0x494ad0u: sa_walk3_to((int32_t)a[0], P(1), F(2), F(3)); break;
    case 0x494b50u: AL(sa_alive((int32_t)a[0])); break;
    case 0x494c10u: sa_exits((int32_t)a[0], (int32_t)a[1]); break;
    case 0x494c50u: gc_push(GC_SA_MOTION, e); sa_motion((int32_t)a[0], (int32_t)a[1]); gc_pop(); break;
    case 0x494cd0u: sa_emotion((int32_t)a[0], (int32_t)a[1], F(2)); break;
    case 0x494d70u: sa_steps((int32_t)a[0], (int32_t)a[1]); break;
    case 0x494dd0u: sa_no_hit((int32_t)a[0], (int32_t)a[1]); break;
    case 0x494e00u: sa_wander((int32_t)a[0], P(1), P(2), F(3)); break;
    case 0x494e70u: sa_solid((int32_t)a[0], (int32_t)a[1]); break;
    case 0x494ef0u: {                                                 /* 22 arguments: past f->a's 16, read off the stack */
        uint32_t v[22];
        for (int i = 0; i < 22; i++) v[i] = G32(e + 4u + 4u * (uint32_t)i);
        gc_push(GC_SA_SHOT, e);
        f->r_eax = A(sa_shot((int32_t)v[0], (int32_t)v[1], (int32_t)v[2], scg_f(v[3]), scg_f(v[4]), scg_f(v[5]), scg_f(v[6]),
                             scg_f(v[7]), scg_f(v[8]), scg_f(v[9]), scg_f(v[10]), scg_f(v[11]), scg_f(v[12]), scg_f(v[13]),
                             (int32_t)v[14], (int32_t)v[15], (int32_t)v[16], scg_f(v[17]), scg_f(v[18]), scg_f(v[19]), scg_f(v[20]),
                             scg_f(v[21])));
        gc_pop();
        break;
    }
    case 0x494fb0u: sa_fade((int32_t)a[0], F(1), F(2), a[3]); break;
    case 0x495060u: sa_unk394((int32_t)a[0], F(1)); break;
    case 0x4950b0u: sa_tint((int32_t)a[0], (int32_t)a[1]); break;
    case 0x4951d0u: gc_push(GC_SA_NEW, e); f->r_eax = sa_new((int32_t)a[0], P(1)); gc_pop(); break;
    case 0x495400u: AL(sa_near((int32_t)a[0], P(1), F(2))); break;
    case 0x495470u: AL(sa_near_cyl((int32_t)a[0], P(1), F(2), F(3))); break;
    case 0x4912b0u:
        gc_push(GC_SA_FX, e);
        sa_effect((int32_t)a[0], (int32_t)a[1], F(2), F(3), F(4), F(5), (int32_t)a[6]);
        gc_pop();
        break;
    case 0x443e10u: sa_se((int32_t)a[0], (int32_t)a[1], (int32_t)a[2], F(3)); break;
    case 0x44e9c0u: pl_auras_off(); break;
    case 0x446d90u: pl_revive_all(); break;
    case 0x42e810u: stats_tint(P(0), (int32_t)a[1]); break;
    case 0x449a00u: f->r_eax = A(emotion_new(o, (int32_t)a[0], F(1))); break;
    case 0x48db50u: f->r_eax = A(emotion_ctor(o)); break;
    case 0x48d730u: emotion_expire(o); break;
    case 0x48d750u: emotion_set(o, P(0), a[1], F(2)); f->r_eax = a[0]; break;   /* retail's EAX: the owner */
    case 0x48d780u: f->r_eax = A(emotion_delete(o, (int32_t)a[0])); break;
    /* gscr_obj.c */
    case 0x495b80u: sm_collides(P(0), (int32_t)a[1]); break;
    case 0x495c20u: sm_anim(P(0), a[1], (int32_t)a[2], (int32_t)a[3]); break;
    case 0x496590u: gc_push(GC_SO_NODEFX, e); f->r_eax = A(sm_node_fx(P(0), P(1), (int32_t)a[2])); gc_pop(); break;
    case 0x4e8610u: anim_seek(o, F(0)); break;
    case 0x4978c0u: sx_fade_out(P(0)); break;
    case 0x497960u: sx_colors(P(0), P(1)); break;
    case 0x4979c0u: sx_fade_speed(P(0), F(1)); break;
    case 0x4979e0u: gc_push(GC_SO_PICTURE, e); sx_picture(P(0), P(1)); gc_pop(); break;
    case 0x4a3bf0u: gc_push(GC_SO_PIC, e); f->r_eax = (uint32_t)pic_setup(o, P(0)); gc_pop(); break;
    case 0x4a17e0u: f->r_eax = (uint32_t)img_kind(P(0)); break;
    case 0x4a1870u: f->r_eax = (uint32_t)img_v2(P(0)); break;
    case 0x495650u: gc_push(GC_SO_IMG, e); img_bind(P(0)); gc_pop(); break;
    case 0x4958c0u: sx_sub9((int32_t)a[0], P(1)); break;
    case 0x4a18b0u: f->r_eax = xx_sub9_setup(o, P(0)); break;
    case 0x4a1f30u: f->r_eax = A(xx_wakes_setup(o)); break;
    case 0x4967a0u: gc_push(GC_SB_CMD, e); sb_cmd(a[0], P(1)); gc_pop(); break;
    case 0x496700u: AL(sb_idle()); break;
    case 0x495b10u: f->r_eax = boss7_moving(o); break;
    /* gscr_sys.c */
    case 0x43d460u: f->r_eax = A(scene_chain(P(0))); break;
    case 0x490df0u: gc_push(GC_SS_GOTO, e); map_goto(P(0), (int32_t)a[1]); gc_pop(); break;
    case 0x43d000u: label_set(P(0)); break;
    case 0x43d410u: f->r_eax = (uint32_t)set_57a118((int32_t)a[0]); break;
    case 0x43d430u: bgm_stop((int32_t)a[0]); break;
    case 0x4d4e30u: music_fade((int32_t)a[0]); break;
    case 0x43d450u: music_cmd((int32_t)a[0], (int32_t)a[1]); break;
    case 0x443350u: se_cmd7((int32_t)a[0], (int32_t)a[1], (int32_t)a[2]); break;
    case 0x496e80u: AL(se_done((int32_t)a[0], (int32_t)a[1])); break;
    case 0x4d55e0u: f->r_eax = se_playing((int32_t)a[0], (int32_t)a[1]); break;
    case 0x4d6000u: f->r_eax = (uint32_t)bank_busy(o, a[0], (int32_t)a[1]); break;
    case 0x43f2e0u: gc_push(GC_SS_SFO, e); f->r_eax = (uint32_t)map_sfo(P(0)); gc_pop(); break;
    case 0x43b370u: f->r_eax = A(fog_zone_new(o, P(0), P(1), P(2), P(3), F(4), (uint8_t)a[5])); break;
    case 0x440940u: gc_push(GC_SS_SCM, e); f->r_eax = (uint32_t)map_scm(P(0)); gc_pop(); break;
    case 0x439200u: f->r_eax = A(gcam_spawn(o, P(0))); break;
    case 0x4d7170u: f->r_st0 = (double)rd_aspect_w(); break;
    case 0x4d71d0u: f->r_st0 = (double)rd_aspect0(); break;
    case 0x43f980u: gc_push(GC_SS_SBE, e); f->r_eax = (uint32_t)map_sbe(P(0)); gc_pop(); break;
    case 0x490ed0u: f->r_eax = (uint32_t)set_5797b0((int32_t)a[0], (int32_t)a[1]); break;
    case 0x42f3e0u: gc_push(GC_SS_SWORD, e); sword_level((int32_t)a[0], (int32_t)a[1]); gc_pop(); break;
    case 0x4c0220u: gc_push(GC_SS_ACHV, e); achv_0(); gc_pop(); break;
    case 0x4c0280u: gc_push(GC_SS_ACHV, e); achv_2(); gc_pop(); break;
    case 0x4c02e0u: gc_push(GC_SS_ACHV, e); achv_4(); gc_pop(); break;
    case 0x4c0340u: gc_push(GC_SS_ACHV, e); achv_6(); gc_pop(); break;
    case 0x4c0390u: gc_push(GC_SS_ACHV, e); achv_7(); gc_pop(); break;
    case 0x4c0150u: gc_push(GC_SS_ACHV, e); achv_rank(); gc_pop(); break;
    case 0x40c2b0u: gc_push(GC_SS_CLEAR, e); f->r_eax = game_cleared(); gc_pop(); break;
    /* gscr_wnd.c */
    case 0x491020u: scr_lock(o, (int32_t)a[0]); break;
    case 0x496d90u: wnd_drop(o); break;
    case 0x496eb0u: wnd_choice(o, P(0), P(1)); break;
    case 0x496ee0u: gc_push(GC_SW_MSG, e); wnd_msg(o, P(0)); gc_pop(); break;
    case 0x4973c0u: AL(wnd_wait(o)); break;
    case 0x497190u: gc_push(GC_SW_TEXT, e); wnd_text(o, (int32_t)a[0], (int32_t)a[1], P(2), P(3)); gc_pop(); break;
    case 0x497590u: gc_push(GC_SW_DIALOG, e); wnd_dialog(o, P(0), a[1], P(2)); gc_pop(); break;
    case 0x496fe0u: gc_push(GC_SW_MENU, e); menu_open(P(0)); gc_pop(); break;
    case 0x49a3d0u: dialog_entry(o, P(0), P(1)); break;
    case 0x49d960u: f->r_eax = A(str_escapes(P(0))); break;
    case 0x49d800u: f->r_eax = A(wndtext_new(o)); break;
    case 0x49d700u: gc_push(GC_SW_WTINIT, e); f->r_eax = (uint32_t)wndtext_init(o); gc_pop(); break;
    case 0x49dbc0u: f->r_eax = wndtext_set(o, P(0), P(1)); break;
    /* rterror.c */
    case 0x4c3f70u: f->r_eax = A(rt_format(P(0), a[1], (int32_t)a[2], P(3), (int32_t)a[4])); break;
    case 0x4c4420u: f->r_eax = A(rt_error(o, (int32_t)a[0], P(1), P(2))); break;
    case 0x4c42b0u: rt_error_text(o, P(0), a[1], P(2), P(3)); break;
    default: rh_fatal("rep_gscra: no port for %08x", f->h->va);
    }
#undef P
#undef F
#undef AL
}

/* the shadowed rows: what each writes (from its pre-state) and which result it hands back */
enum { SCR_NONE, SCR_EAX, SCR_AL, SCR_ST0 };
typedef struct { uint8_t *p[8]; size_t n[8]; int k; int res; } scr_regs;
static void sr_add(scr_regs *r, const void *p, size_t n) { if (p && n && r->k < 8) { r->p[r->k] = (uint8_t *)(uintptr_t)p; r->n[r->k++] = n; } }
static size_t sr_size(const scr_regs *r) { size_t m = 0; for (int i = 0; i < r->k; i++) m += r->n[i]; return m; }
static void sr_get(uint8_t *b, const scr_regs *r) { for (int i = 0; i < r->k; i++) { memcpy(b, r->p[i], r->n[i]); b += r->n[i]; } }
static void sr_put(const uint8_t *b, const scr_regs *r) { for (int i = 0; i < r->k; i++) { memcpy(r->p[i], b, r->n[i]); b += r->n[i]; } }
static void scr_regions(hframe *f, scr_regs *r)
{
    memset(r, 0, sizeof *r);
    const uint32_t *a = f->a;
    void *o = (void *)(uintptr_t)f->ecx;
    gplayer *act = 0;
    switch (f->h->va) {
    case 0x494820u: case 0x494870u: case 0x494940u: case 0x494a30u: case 0x494a70u: case 0x494ad0u: case 0x494c10u: case 0x494d70u:
    case 0x494e00u: case 0x494e70u: case 0x494fb0u: case 0x495060u: case 0x4950b0u:
        act = actor_by_sid((int32_t)a[0]);
        sr_add(r, act, 0x980);
        break;
    case 0x4948b0u: case 0x494900u:                                   /* 0x446eb0 may draw from the generator */
        act = actor_by_sid((int32_t)a[0]);
        sr_add(r, act, 0x980);
        if (act) sr_add(r, g_crandom, sizeof *g_crandom);
        break;
    case 0x494a00u: act = actor_by_sid((int32_t)a[0]); sr_add(r, act, 0x980); r->res = SCR_AL; break;
    case 0x4a17e0u: case 0x4a1870u: case 0x4d55e0u: case 0x4d6000u: case 0x495b10u:
        r->res = SCR_EAX;
        break;
    case 0x494b50u: case 0x495400u: case 0x495470u: case 0x496700u: case 0x496e80u: r->res = SCR_AL; break;
    case 0x42e810u: sr_add(r, (void *)(uintptr_t)a[0], 0x34); break;
    case 0x44e9c0u: {
        gplayer *p = *g_gactnew.player;
        sr_add(r, p, 0x980);
        if (p)
            for (int i = 0; i < 4; i++) sr_add(r, p->aura[i] ? (uint8_t *)p->aura[i] + 0x194 : 0, 1);
        break;
    }
    case 0x48d730u: sr_add(r, o, 0x1f0); break;
    case 0x48d750u: sr_add(r, o, 0x1f0); r->res = SCR_EAX; break;
    case 0x495b80u: { gxx_mesh *m = mesh_find((const char *)(uintptr_t)a[0]); sr_add(r, m ? &m->collides : 0, 1); break; }
    case 0x495c20u: {
        gxx_mesh *m = mesh_find((const char *)(uintptr_t)a[0]);
        if (!m) break;
        const ranim_ctl *c = (const ranim_ctl *)(const void *)((uint8_t *)m + 0x2e0);
        sr_add(r, (uint8_t *)m + 0x380, 4);
        sr_add(r, c, sizeof *c);
        if (a[3] && c->seqs && c->ctx) sr_add(r, c->ctx->root, 0x170u * c->ctx->nnodes);
        break;
    }
    case 0x4e8610u: sr_add(r, o, sizeof(ranim_ctl)); break;
    case 0x4978c0u: case 0x497960u: case 0x4979c0u: sr_add(r, pic_find((const char *)(uintptr_t)a[0]), 0x260); break;
    case 0x4a18b0u: sr_add(r, o, 0x260); sr_add(r, &g_fxnew.xx_live[9], 4); r->res = SCR_EAX; break;
    case 0x4a1f30u:
        sr_add(r, o, 0x260);
        sr_add(r, &g_fxnew.xx_live[23], 4);
        sr_add(r, g_gxx.wakes, 82 * sizeof(gxx_wake));
        r->res = SCR_EAX;
        break;
    case 0x43d460u: sr_add(r, g_gmapload.chain, 4); r->res = SCR_EAX; break;
    case 0x43d000u: sr_add(r, g_gload.label, 0x50); break;
    case 0x43d410u: sr_add(r, g_gscr_sys.unk_57a118, 4); r->res = SCR_EAX; break;
    case 0x43b370u: { gfog *m = o; sr_add(r, m, sizeof *m); sr_add(r, m->zone, 16 * sizeof(gzone)); r->res = SCR_EAX; break; }
    case 0x439200u: { gcams *m = o; sr_add(r, m, sizeof *m); sr_add(r, m->r, 64 * sizeof(gcam)); r->res = SCR_EAX; break; }
    case 0x4d7170u: case 0x4d71d0u: r->res = SCR_ST0; break;
    case 0x490ed0u: sr_add(r, g_gscr_sys.unk_5797b0, 8); r->res = SCR_EAX; break;
    case 0x491020u: {
        gscr *s = o;
        sr_add(r, g_gscr_flow.busy, 8);
        sr_add(r, g_gscr_flow.busy_on, 4);
        sr_add(r, &s->lock, 4);
        sr_add(r, *g_gactnew.player, 0x980);
        break;
    }
    case 0x496d90u: {
        gscr *s = o;
        sr_add(r, &s->wnd, 4);
        if (s->wnd) sr_add(r, s->wnd, ((const uint8_t *)s->wnd)[0x10] == 21 ? 0x18dc : 0x53c);
        break;
    }
    case 0x496eb0u: {
        const gscr *s = o;
        if (s->wnd && ((const uint8_t *)s->wnd)[0x10] == 21) sr_add(r, s->wnd, 0x18dc);
        break;
    }
    case 0x49a3d0u: sr_add(r, o, 0x18dc); break;
    case 0x49d960u: {                                                 /* the names grow it (at most 0x286: a GoWndText's text) */
        const size_t n = 4 * strlen((const char *)(uintptr_t)a[0]) + 16;
        sr_add(r, (void *)(uintptr_t)a[0], n < 0x286 ? n : 0x286);
        r->res = SCR_EAX;
        break;
    }
    case 0x4c3f70u: sr_add(r, (void *)(uintptr_t)a[0], a[1] > 0x400 ? 0x400 : a[1]); r->res = SCR_EAX; break;
    case 0x4c4420u: sr_add(r, o, 0x200); r->res = SCR_EAX; break;
    case 0x4c42b0u: sr_add(r, o, 0x200); break;
    }
}
/* the regions are found on the pre-state (a window dropped, a GoXx renamed … would move them) and kept at the buffer's head */
static void pre_gscra(hframe *f)
{
    scr_regs r;
    scr_regions(f, &r);
    const size_t m = sr_size(&r);
    if ((f->buf = malloc(sizeof r + 3 * m + 1))) {
        f->n = m;
        memcpy(f->buf, &r, sizeof r);
        sr_get((uint8_t *)f->buf + sizeof r, &r);
    }
}
static void post_gscra(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    scr_regs r;
    memcpy(&r, f->buf, sizeof r);
    const size_t m = f->n;
    uint8_t *pre = (uint8_t *)f->buf + sizeof r, *ret = pre + m, *port = ret + m;
    sr_get(ret, &r);
    sr_put(pre, &r);
    const uint32_t eax = f->r_eax;
    const double st0 = f->r_st0;
    rep_gscra(f);
    const uint32_t peax = f->r_eax;
    const double pst0 = f->r_st0;
    f->r_eax = eax;
    f->r_st0 = st0;
    sr_get(port, &r);
    sr_put(ret, &r);
    f->h->compared++;
    if (r.res == SCR_EAX && eax != peax) { diverged(f->h, "EAX: retail %08x port %08x", eax, peax); return; }
    if (r.res == SCR_AL && (uint8_t)eax != (uint8_t)peax) { diverged(f->h, "AL: retail %02x port %02x", eax & 0xffu, peax & 0xffu); return; }
    if (r.res == SCR_ST0 && memcmp(&st0, &pst0, 8)) { diverged(f->h, "st0: retail %a port %a", st0, pst0); return; }
    if (memcmp(port, ret, m)) {
        size_t i = 0;
        while (port[i] == ret[i]) i++;
        int k = 0;
        size_t q = i;
        while (q >= r.n[k]) { q -= r.n[k]; k++; }
        diverged(f->h, "%08x (region %d +%x): retail %02x port %02x", A(r.p[k]) + (uint32_t)q, k, (unsigned)q, ret[i], port[i]);
    }
}
static void note_gscra(void)
{
    long any = 0;
    for (unsigned i = 0; i < SCRA_N; i++) any |= g_sch[i];
    for (int i = 0; i < 48; i++) any |= g_scg[i];
    if (!any) return;
    rh_log("hook-note script callees A:");
    for (unsigned i = 0; i < SCRA_N; i++)
        if (g_sch[i]) rh_log(" %06x %ld", SCRA_VA[i], g_sch[i]);
    rh_log("; gates");
    for (int i = 0; i < 48; i++)
        if (g_scg[i]) rh_log(" %d:%ld", i, g_scg[i]);
    rh_log("\n");
}

/* the strings and tables the port spells out must be retail's */
static void gscra_check(void)
{
    static const struct { uint32_t va; const char *s; } k[] = {
        { 0x530548u, "s_05\\s_0551\\" }, { 0x5337d0u, "s_06\\s_0699\\" }, { 0x5337c0u, "s_50\\s_5350\\" }, { 0x5337b0u, "s_50\\s_5399\\" },
        { 0x530f24u, "s_20\\s_2099\\" }, { 0x5337a0u, "s_55\\s_5599\\" }, { 0x533790u, "s_46\\s_4699\\" }, { 0x533780u, "s_46\\s_4611\\" },
        { 0x533770u, "s_70\\s_7199\\" }, { 0x533760u, "s_70\\s_7100\\" }, { 0x533750u, "s_75\\s_7599\\" }, { 0x533740u, "s_75\\s_7500\\" },
        { 0x533648u, "data\\image\\%s.dds" }, { 0x534ac0u, "v005" }, { 0x534ab8u, "v006" }, { 0x534ab0u, "v007" },
        { 0x530478u, "data\\map\\%s%s%s.z" }, { 0x53049cu, ".sfo" }, { 0x5305b4u, ".scm" }, { 0x5304c4u, ".sbe" },
        { 0x5300d8u, ".\\game\\g_scene.cpp" }, { 0x533b48u, ".\\object\\go_wndtext.cpp" }, { 0x533b70u, "scale:" },
        { 0x533b78u, "<nocount><scale:.8><y:-4><color:0xfff0e0c0>%s<count>\n<y:8><scale:1.0><y:0><color:0xffffffff>" },
        { 0x535b68u, "unknown code." }, { 0x535a38u, "(%08xh)" }, { 0x535a34u, "\r\n" }, { 0x535a30u, "->" },
        { 0x535f64u, "%s\n" }, { 0x535f5cu, "->%s\n" }, { 0x535f54u, "%s(%u)\n" } };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; i++)
        if (strcmp((const char *)(uintptr_t)k[i].va, k[i].s)) rh_fatal("port table: the string at 0x%x differs from retail", k[i].va);
    for (uint32_t i = 0; i < SCR_IMG_N; i++) {                        /* 0x534590: (name, format kind) */
        if (strcmp((const char *)(uintptr_t)G32(0x534590u + 8u * i), scr_img[i].name) || (int32_t)G32(0x534594u + 8u * i) != scr_img[i].fmt)
            rh_fatal("port table: the image table's entry %u differs from retail", i);
    }
    for (uint32_t i = 0; i < 8; i++)
        if (strcmp((const char *)(uintptr_t)G32(0x5340e0u + 4u * i), scr_img_v2[i])) rh_fatal("port table: picture %u differs from retail", i);
    for (uint32_t i = 0; i < RT_CODES; i++)                          /* 0x535a70: (code, name) */
        if (G32(0x535a70u + 8u * i) != rt_codes[i].code || strcmp((const char *)(uintptr_t)G32(0x535a74u + 8u * i), rt_codes[i].name))
            rh_fatal("port table: status name %u differs from retail", i);
    for (uint32_t i = 1; i < 17; i++)                                /* .data 0x569a2c */
        if (strcmp((const char *)(uintptr_t)G32(0x569a2cu + 4u * i), rt_own[i])) rh_fatal("port table: the 0x80FF text %u differs from retail", i);
    for (int i = 0; i < 4; i++)
        if ((uint32_t)emotion_life[i] != G32(0x5332c4u + 4u * (uint32_t)i)) rh_fatal("port table: an emotion's life differs from retail");
}
static void bind_gscra(void)
{
    gscra_check();
    g_gscr_act = (gscr_act_refs){ (uint32_t *)(uintptr_t)0x5a1d24u, (const gobj_vt *)(uintptr_t)0x5332d8u };
    g_gscr_act_calls = (gscr_act_calls){ b_sa_fx_free, b_sa_fx_held, b_sa_init, b_sa_shot, b_sa_skin };
    g_gscr_obj = (gscr_obj_refs){ (IDirect3DBaseTexture9 **)(uintptr_t)0x5b8f80u };
    g_gscr_obj_calls = (gscr_obj_calls){
        b_so_node_fx, b_so_img_tex, b_so_img_tex_v2, b_so_pic_tex,
        { b_sb_new0, b_sb_new1, b_sb_new2, b_sb_new3, b_sb_new4, b_sb_new5, b_sb_new6 },
        { b_sb_setup0, b_sb_setup1, b_sb_setup2, b_sb_setup3, b_sb_setup4, b_sb_setup5, b_sb_setup6 },
        b_sb_boss3_8, b_sb_boss1_cmd, b_sb_boss2_cmd, { b_sb_cmd0, b_sb_cmd1, b_sb_cmd2, b_sb_cmd3, b_sb_cmd4 } };
    g_gscr_sys = (gscr_sys_refs){ (int32_t *)(uintptr_t)0x57a118u, (int32_t *)(uintptr_t)0x5797b0u,
                                  (float *)(uintptr_t)0x5797b4u, (const int32_t *)(uintptr_t)0x5dd59cu, (const uint32_t *)(uintptr_t)0x5dd598u,
                                  (const uint8_t *)(uintptr_t)0x56eeacu, (const uint8_t *)(uintptr_t)0x56eeadu, (const uint8_t *)(uintptr_t)0x578c12u,
                                  (uint8_t *)(uintptr_t)0x578c0du, (uint8_t *)(uintptr_t)0x578c0eu };
    g_gscr_sys_calls = (gscr_sys_calls){
        b_ss_map_go, b_ss_sfo_load, b_ss_sfo_free, b_ss_sfo_free2, b_ss_scm_load, b_ss_scm_free, b_ss_scm_free2, b_ss_sbe_load,
        b_ss_sbe_free, b_ss_sbe_free2, b_ss_achv0, b_ss_achv2, b_ss_achv4, b_ss_achv6, b_ss_achv13, b_ss_achv7, b_ss_achv11, b_ss_achv12,
        { b_ss_clear_save0, b_ss_clear_save1, b_ss_clear_save2, b_ss_clear_save3 },
        { b_ss_clear_achv, b_ss_clear_achv, b_ss_clear_achv, b_ss_clear_achv }, b_ss_stats };
    g_gscr_wnd = (gscr_wnd_refs){ (char *)(uintptr_t)0x577d10u,
                                  (uint32_t *)(uintptr_t)0x5b8e84u, (const gobj_vt *)(uintptr_t)0x533b64u, (char *)(uintptr_t)0x5676b4u,
                                  (char *)(uintptr_t)0x5676d4u, (char *)(uintptr_t)0x5676e0u, (char *)(uintptr_t)0x5676f4u };
    g_gscr_wnd_calls = (gscr_wnd_calls){ b_sw_msg_layout, b_sw_dlg_layout, b_sw_menu, b_sw_text_init };
    /* the ported callers (bound earlier in bind_port to the retired gates) */
    g_gbgm_calls.fade = b_sca_bgm_fade;
    g_genv_calls.script_start = b_sca_script_lock;
    g_gscr_win_calls.msg_lock = b_sca_msg_lock;
    g_gscr_win_calls.ask_lock = b_sca_ask_lock;
    g_fxnew_calls.xx_spawn = b_sca_fx_xx;
}

/* ---- the hook rows to add (rh_hooks.c: an enum name each, then the table; .fret for st0, .entry for a function reached only
 * through pointers). Shadowable rows take pre_gscra / post_gscra; the rest (gates, allocations, the sound queue, D3D, the
 * script's windows) replace only:
 *   [H_SA_LOOKOBJ]  = { "sa_look_obj",      0x494820u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_LOOKAT]   = { "sa_look_at",       0x494870u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_LOOKYAW]  = { "sa_look_yaw",      0x4948b0u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_HEADING]  = { "sa_heading",       0x494900u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_HEADTO]   = { "sa_head_to",       0x494940u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_PLACE]    = { "sa_place",         0x494a00u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_SHADOW]   = { "sa_shadow",        0x494a30u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_WALK]     = { "sa_walk_to",       0x494a70u, 0x10, pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_WALK3]    = { "sa_walk3_to",      0x494ad0u, 0x10, pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_ALIVE]    = { "sa_alive",         0x494b50u, 4,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_EXITS]    = { "sa_exits",         0x494c10u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_MOTION]   = { "sa_motion",        0x494c50u, 8,    NULL, NULL, rep_gscra },
 *   [H_SA_EMOTION]  = { "sa_emotion",       0x494cd0u, 0xc,  NULL, NULL, rep_gscra },
 *   [H_SA_STEPS]    = { "sa_steps",         0x494d70u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_NOHIT]    = { "sa_no_hit",        0x494dd0u, 8,    NULL, NULL, rep_gscra },
 *   [H_SA_WANDER]   = { "sa_wander",        0x494e00u, 0x10, pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_SOLID]    = { "sa_solid",         0x494e70u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_SHOT]     = { "sa_shot",          0x494ef0u, 0x58, NULL, NULL, rep_gscra },
 *   [H_SA_FADE]     = { "sa_fade",          0x494fb0u, 0x10, pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_U394]     = { "sa_unk394",        0x495060u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_TINT]     = { "sa_tint",          0x4950b0u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_NEW]      = { "sa_new",           0x4951d0u, 8,    NULL, NULL, rep_gscra },
 *   [H_SA_NEAR]     = { "sa_near",          0x495400u, 0xc,  pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_NEARCYL]  = { "sa_near_cyl",      0x495470u, 0x10, pre_gscra, post_gscra, rep_gscra },
 *   [H_SA_EFFECT]   = { "sa_effect",        0x4912b0u, 0x1c, NULL, NULL, rep_gscra },
 *   [H_SA_SE]       = { "sa_se",            0x443e10u, 0,    NULL, NULL, rep_gscra },
 *   [H_PL_AURASOFF] = { "pl_auras_off",     0x44e9c0u, 0,    pre_gscra, post_gscra, rep_gscra },
 *   [H_PL_REVIVEALL]= { "pl_revive_all",    0x446d90u, 0,    NULL, NULL, rep_gscra },
 *   [H_STATS_TINT]  = { "stats_tint",       0x42e810u, 0,    pre_gscra, post_gscra, rep_gscra },
 *   [H_EMO_NEW]     = { "emotion_new",      0x449a00u, 8,    NULL, NULL, rep_gscra },
 *   [H_EMO_CTOR]    = { "emotion_ctor",     0x48db50u, 0,    NULL, NULL, rep_gscra },
 *   [H_EMO_EXPIRE]  = { "emotion_expire",   0x48d730u, 0,    pre_gscra, post_gscra, rep_gscra },
 *   [H_EMO_SET]     = { "emotion_set",      0x48d750u, 0xc,  pre_gscra, post_gscra, rep_gscra },
 *   [H_EMO_DELETE]  = { "emotion_delete",   0x48d780u, 4,    NULL, NULL, rep_gscra, .entry = 1 },   (the sweeps' virtual delete)
 *   [H_SM_COLLIDES] = { "sm_collides",      0x495b80u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SM_ANIM]     = { "sm_anim",          0x495c20u, 0x10, pre_gscra, post_gscra, rep_gscra },
 *   [H_SM_NODEFX]   = { "sm_node_fx",       0x496590u, 0xc,  NULL, NULL, rep_gscra },
 *   [H_ANIM_SEEK]   = { "anim_seek",        0x4e8610u, 4,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SX_FADEOUT]  = { "sx_fade_out",      0x4978c0u, 4,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SX_COLORS]   = { "sx_colors",        0x497960u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SX_FADESPD]  = { "sx_fade_speed",    0x4979c0u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SX_PICTURE]  = { "sx_picture",       0x4979e0u, 8,    NULL, NULL, rep_gscra },
 *   [H_PIC_SETUP]   = { "pic_setup",        0x4a3bf0u, 4,    NULL, NULL, rep_gscra },
 *   [H_IMG_KIND]    = { "img_kind",         0x4a17e0u, 0,    pre_gscra, post_gscra, rep_gscra },
 *   [H_IMG_V2]      = { "img_v2",           0x4a1870u, 0,    pre_gscra, post_gscra, rep_gscra },
 *   [H_IMG_BIND]    = { "img_bind",         0x495650u, 4,    NULL, NULL, rep_gscra },
 *   [H_SX_SUB9]     = { "sx_sub9",          0x4958c0u, 0,    NULL, NULL, rep_gscra },
 *   [H_XX_SUB9]     = { "xx_sub9_setup",    0x4a18b0u, 4,    pre_gscra, post_gscra, rep_gscra },
 *   [H_XX_WAKESSET] = { "xx_wakes_setup",   0x4a1f30u, 0,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SB_CMD]      = { "sb_cmd",           0x4967a0u, 8,    NULL, NULL, rep_gscra },
 *   [H_SB_IDLE]     = { "sb_idle",          0x496700u, 0,    pre_gscra, post_gscra, rep_gscra },
 *   [H_BOSS7_MOVING]= { "boss7_moving",     0x495b10u, 0,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SCENE_CHAIN] = { "scene_chain",      0x43d460u, 0,    pre_gscra, post_gscra, rep_gscra },
 *   [H_MAP_GOTO]    = { "map_goto",         0x490df0u, 8,    NULL, NULL, rep_gscra },
 *   [H_LABEL_SET]   = { "label_set",        0x43d000u, 0,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SET_57A118]  = { "set_57a118",       0x43d410u, 0,    pre_gscra, post_gscra, rep_gscra },
 *   [H_BGM_STOP]    = { "bgm_stop",         0x43d430u, 0,    NULL, NULL, rep_gscra },
 *   [H_MUSIC_FADE]  = { "music_fade",       0x4d4e30u, 0,    NULL, NULL, rep_gscra, .tail = 1 },   (0x43d443: 0x43d430's jmp)
 *   [H_MUSIC_CMD]   = { "music_cmd",        0x43d450u, 0,    NULL, NULL, rep_gscra },
 *   [H_SE_CMD7]     = { "se_cmd7",          0x443350u, 0,    NULL, NULL, rep_gscra },
 *   [H_SE_DONE]     = { "se_done",          0x496e80u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SE_PLAYING]  = { "se_playing",       0x4d55e0u, 0,    pre_gscra, post_gscra, rep_gscra },
 *   [H_BANK_BUSY]   = { "bank_busy",        0x4d6000u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_MAP_SFO]     = { "map_sfo",          0x43f2e0u, 0,    NULL, NULL, rep_gscra },
 *   [H_FOG_ZONE]    = { "fog_zone_new",     0x43b370u, 0x18, pre_gscra, post_gscra, rep_gscra },
 *   [H_MAP_SCM]     = { "map_scm",          0x440940u, 0,    NULL, NULL, rep_gscra },
 *   [H_GCAM_SPAWN]  = { "gcam_spawn",       0x439200u, 4,    pre_gscra, post_gscra, rep_gscra },
 *   [H_RD_ASPECTW]  = { "rd_aspect_w",      0x4d7170u, 0,    pre_gscra, post_gscra, rep_gscra, .fret = 1 },
 *   [H_RD_ASPECT0]  = { "rd_aspect0",       0x4d71d0u, 0,    pre_gscra, post_gscra, rep_gscra, .fret = 1 },
 *   [H_MAP_SBE]     = { "map_sbe",          0x43f980u, 0,    NULL, NULL, rep_gscra },
 *   [H_SET_5797B0]  = { "set_5797b0",       0x490ed0u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_SWORD_LEVEL] = { "sword_level",      0x42f3e0u, 0,    NULL, NULL, rep_gscra },
 *   [H_ACHV_0]      = { "achv_0",           0x4c0220u, 0,    NULL, NULL, rep_gscra },
 *   [H_ACHV_2]      = { "achv_2",           0x4c0280u, 0,    NULL, NULL, rep_gscra },
 *   [H_ACHV_4]      = { "achv_4",           0x4c02e0u, 0,    NULL, NULL, rep_gscra },
 *   [H_ACHV_6]      = { "achv_6",           0x4c0340u, 0,    NULL, NULL, rep_gscra },
 *   [H_ACHV_7]      = { "achv_7",           0x4c0390u, 0,    NULL, NULL, rep_gscra },
 *   [H_ACHV_RANK]   = { "achv_rank",        0x4c0150u, 0,    NULL, NULL, rep_gscra },
 *   [H_GAME_CLEARED]= { "game_cleared",     0x40c2b0u, 0,    NULL, NULL, rep_gscra },
 *   [H_SCR_LOCK]    = { "scr_lock",         0x491020u, 4,    pre_gscra, post_gscra, rep_gscra },
 *   [H_WND_DROP]    = { "wnd_drop",         0x496d90u, 0,    pre_gscra, post_gscra, rep_gscra },
 *   [H_WND_CHOICE]  = { "wnd_choice",       0x496eb0u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_WND_MSG]     = { "wnd_msg",          0x496ee0u, 4,    NULL, NULL, rep_gscra },
 *   [H_WND_WAIT]    = { "wnd_wait",         0x4973c0u, 0,    NULL, NULL, rep_gscra },
 *   [H_WND_TEXT]    = { "wnd_text",         0x497190u, 0x10, NULL, NULL, rep_gscra },
 *   [H_WND_DIALOG]  = { "wnd_dialog",       0x497590u, 0xc,  NULL, NULL, rep_gscra },
 *   [H_MENU_OPEN]   = { "menu_open",        0x496fe0u, 4,    NULL, NULL, rep_gscra },
 *   [H_DLG_ENTRY]   = { "dialog_entry",     0x49a3d0u, 8,    pre_gscra, post_gscra, rep_gscra },
 *   [H_STR_ESCAPES] = { "str_escapes",      0x49d960u, 0,    pre_gscra, post_gscra, rep_gscra },
 *   [H_WT_NEW]      = { "wndtext_new",      0x49d800u, 0,    NULL, NULL, rep_gscra },
 *   [H_WT_INIT]     = { "wndtext_init",     0x49d700u, 0,    NULL, NULL, rep_gscra },
 *   [H_WT_SET]      = { "wndtext_set",      0x49dbc0u, 8,    NULL, NULL, rep_gscra },
 *   [H_RT_FORMAT]   = { "rt_format",        0x4c3f70u, 0,    pre_gscra, post_gscra, rep_gscra },
 *   [H_RT_ERROR]    = { "rt_error",         0x4c4420u, 0xc,  pre_gscra, post_gscra, rep_gscra },
 *   [H_RT_TEXT]     = { "rt_error_text",    0x4c42b0u, 0x10, pre_gscra, post_gscra, rep_gscra },
 */
