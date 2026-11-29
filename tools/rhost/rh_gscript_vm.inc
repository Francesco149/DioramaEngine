/* rh_gscript_vm.inc — included by rh_hooks.c after rh_gscra.inc (it uses gate_call, gc_push, gate_sp_sstart, gate_sp_disp,
 * the GC_SC_* / GC_SA_* / GC_SO_* / GC_SB_* / GC_SS_* / GC_SW_* kinds): src/gscript_vm.c's (GoScript's interpreter
 * FUN_00491660) callees under rhost — the ported ones at their entry contexts, the two unported behind retail call gates.
 * Context GC_SVM: 0x491660's entry ESP. Its frame: push ebp; mov ebp,esp; and esp,~7; push −1 / SEH 0x5263d2 / fs:0; push
 * ecx; __alloca_probe 0x404C; the cookie; ebx esi edi; the EH cookie (fs:0 → it) — the body ESP ((entry − 4) & ~7) − 0x406C,
 * where every call site runs after its own argument pushes, but those under an outer call's pushes (the string lookup
 * 0x490a80 at body − 4 … − 0x10, the variable lookup 0x490af0 at − 4 / − 8, 0x42f3e0's 2nd / 3rd calls − 8 / − 0x10: their
 * cleanup deferred). The callees' ports (gscr_*.c: half B 67, half A 66) are called instead of gated — straight (the counter
 * and the context check kept), or at their entry context (the site − 4 × arguments − 4: half B's GC_SC_* (rh_gscrb.inc),
 * half A's GC_SA_* / GC_SO_* / GC_SB_* / GC_SS_* / GC_SW_* (rh_gscra.inc)). Still gated: 0x4c03c0 (Steam / Galaxy's stats,
 * 6 sites): rh_gscript_vm.sites (its 0x42e600 site's scrub kept: gscrini.c's ini_sukumizu runs at that context, GC_DM_BASE). A gate: gate_call(va, body − base, ECX, the stack arguments), ECX 0 (both
 * cdecl). Ported callees with gates of their own from before (entry = the call's ESP − 4 × arguments − 4): script_start
 * (funcid 55: body − 0x18, GC_SSTART), bgm_play (60: − 0xC, GC_BGM), map_place (45: − 8, GC_MAPPLACE), ps_update / ps_auras
 * (232 / 233: − 4, GC_PSUPD / GC_AURA), xx_blood (248: − 0x2C, GC_XN_BLOOD); the rest (mot_entry, mot_shift, mot_cmp,
 * ps_equipped, pool_alloc, xx_new, xx_light_init, xx_items, xx_pickups_rgb, gs_play, gs_play_at, fx_preload, status_cure,
 * hp_add, hp_hud, gold_add, gload_ckpt, ps_item_cap, random_u15, pad_cue, pacer_stamp, pacer_elapsed_ms, actors_fell,
 * crt_stricmp, rt_format) have no gates: direct. Entered from the script start's port (its call 0x43eb25 at its body: entry
 * = gate_sp_sstart − 4), the dispatcher's port (its tail jmp 0x494712: the dispatcher's entry ESP) or its own hook row
 * (rep_gscript_vm, replace: f->esp). */
#include "gscr_act.h"
#include "gscr_actor.h"
#include "gscr_env.h"
#include "gscr_flow.h"
#include "gscr_mesh.h"
#include "gscr_obj.h"
#include "gscr_scene.h"
#include "gscr_sys.h"
#include "gscr_win.h"
#include "gscr_wnd.h"
#include "gscr_xx.h"
#include "gscript_vm.h"
static long g_svm[160];                   /* per pointer in the struct's order; 143..148 the ported callees, 149..151 entries */
static uint32_t svm_body(void)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_SVM)
        rh_fatal("gates: an interpreter call site outside 0x491660 (%d)", g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    return ((g_gc_esp[g_gc_n - 1] - 4u) & ~7u) - 0x406cu;
}
static uint32_t svm_sp(int k, uint32_t base) { g_svm[k]++; return svm_body() - base; }
static uint32_t svm_f(float x) { uint32_t b; memcpy(&b, &x, 4); return b; }
static float svm_bf(int32_t b) { float x; memcpy(&x, &b, 4); return x; }
static const char *b_svm_490a80_0(const gscr_file *f, const gmot_ent *e, int32_t i)   /* → xso_ptr (gscr_flow.c) */
{
    (void)svm_sp(0, 0x0);
    return (const char *)xso_ptr(f, (const uint32_t *)(const void *)e, i);
}
static const char *b_svm_490a80_4(const gscr_file *f, const gmot_ent *e, int32_t i)   /* → xso_ptr (gscr_flow.c) */
{
    (void)svm_sp(1, 0x4);
    return (const char *)xso_ptr(f, (const uint32_t *)(const void *)e, i);
}
static const char *b_svm_490a80_8(const gscr_file *f, const gmot_ent *e, int32_t i)   /* → xso_ptr (gscr_flow.c) */
{
    (void)svm_sp(2, 0x8);
    return (const char *)xso_ptr(f, (const uint32_t *)(const void *)e, i);
}
static const char *b_svm_490a80_c(const gscr_file *f, const gmot_ent *e, int32_t i)   /* → xso_ptr (gscr_flow.c) */
{
    (void)svm_sp(3, 0xc);
    return (const char *)xso_ptr(f, (const uint32_t *)(const void *)e, i);
}
static const char *b_svm_490a80_10(const gscr_file *f, const gmot_ent *e, int32_t i)   /* → xso_ptr (gscr_flow.c) */
{
    (void)svm_sp(4, 0x10);
    return (const char *)xso_ptr(f, (const uint32_t *)(const void *)e, i);
}
static int32_t *b_svm_490af0_0(gscript *s, int32_t *flags, uint32_t i)   /* → scr_var (gscr_flow.c) */
{
    (void)svm_sp(5, 0x0);
    return (int32_t *)scr_var(s, (uint32_t *)flags, i);
}
static int32_t *b_svm_490af0_4(gscript *s, int32_t *flags, uint32_t i)   /* → scr_var (gscr_flow.c) */
{
    (void)svm_sp(6, 0x4);
    return (int32_t *)scr_var(s, (uint32_t *)flags, i);
}
static int32_t *b_svm_490af0_8(gscript *s, int32_t *flags, uint32_t i)   /* → scr_var (gscr_flow.c) */
{
    (void)svm_sp(7, 0x8);
    return (int32_t *)scr_var(s, (uint32_t *)flags, i);
}
static void b_svm_4c01c0(void) { gc_push(GC_SC_ACH, svm_sp(8, 0x0) - 0x4u); ach_hp(); gc_pop(); }
static void b_svm_4c0220(void) { gc_push(GC_SS_ACHV, svm_sp(9, 0x0) - 0x4u); achv_0(); gc_pop(); }
static void b_svm_4c0250(void) { gc_push(GC_SC_ACH, svm_sp(10, 0x0) - 0x4u); ach_1(); gc_pop(); }
static void b_svm_4c0280(void) { gc_push(GC_SS_ACHV, svm_sp(11, 0x0) - 0x4u); achv_2(); gc_pop(); }
static void b_svm_4c02b0(void) { gc_push(GC_SC_ACH, svm_sp(12, 0x0) - 0x4u); ach_3(); gc_pop(); }
static void b_svm_4c02e0(void) { gc_push(GC_SS_ACHV, svm_sp(13, 0x0) - 0x4u); achv_4(); gc_pop(); }
static void b_svm_4c0310(void) { gc_push(GC_SC_ACH, svm_sp(14, 0x0) - 0x4u); ach_5(); gc_pop(); }
static void b_svm_4c0340(void) { gc_push(GC_SS_ACHV, svm_sp(15, 0x0) - 0x4u); achv_6(); gc_pop(); }
static void b_svm_4c0390(void) { gc_push(GC_SS_ACHV, svm_sp(16, 0x0) - 0x4u); achv_7(); gc_pop(); }
static void b_svm_43ecd0(const char *name) { gc_push(GC_SC_SOB, svm_sp(17, 0x0) - 0x8u); (void)map_objs_load(name); gc_pop(); }
static void b_svm_43f110(const char *name) { gc_push(GC_SC_SEF, svm_sp(18, 0x0) - 0x8u); (void)map_fx_load(name); gc_pop(); }
static void b_svm_43f2e0(const char *name) { gc_push(GC_SS_SFO, svm_sp(19, 0x0) - 0x8u); (void)map_sfo(name); gc_pop(); }
static void b_svm_440940(const char *name) { gc_push(GC_SS_SCM, svm_sp(20, 0x0) - 0x8u); (void)map_scm(name); gc_pop(); }
static void b_svm_4402c0(const char *name) { gc_push(GC_SC_SEN, svm_sp(21, 0x0) - 0x8u); (void)map_exits_load(name); gc_pop(); }
static void b_svm_43f980(const char *name) { gc_push(GC_SS_SBE, svm_sp(22, 0x0) - 0x8u); (void)map_sbe(name); gc_pop(); }
static void b_svm_43d560(float znear, float zfar) { (void)svm_sp(23, 0x0); clip_set(znear, zfar); }
static void b_svm_43d540(int32_t a, float b) { (void)svm_sp(24, 0x0); lantern_set(a); }   /* → lantern_set (gscr_env.c) */
static void b_svm_43d460(const char *name) { (void)svm_sp(25, 0x0); (void)scene_chain(name); }   /* → scene_chain (gscr_sys.c) */
static void b_svm_43d410(int32_t a) { (void)svm_sp(26, 0x0); (void)set_57a118(a); }   /* → set_57a118 (gscr_sys.c) */
static void b_svm_446d10(int32_t a, const int32_t *d)   /* → light_dir_set (gscr_env.c) */
{
    (void)svm_sp(27, 0x0);
    light_dir_set((uint32_t)a, (const float *)(const void *)d);
}
static void b_svm_4458a0(int32_t a, int32_t b, const int32_t *d)   /* → light_amb_set (gscr_env.c) */
{
    (void)svm_sp(28, 0x0);
    light_amb_set((uint32_t)a, (uint32_t)b, (const float *)(const void *)d);
}
static void b_svm_490df0(gscript *s, const char *name, int32_t a)   /* → map_goto (gscr_sys.c): its entry the site − 0xc */
{
    gc_push(GC_SS_GOTO, svm_sp(29, 0x0) - 0xcu);
    map_goto(name, a);
    gc_pop();
}
static void b_svm_491020(gscript *s, int32_t k) { (void)svm_sp(30, 0x0); scr_lock(s, k); }   /* → scr_lock (gscr_wnd.c) */
static void b_svm_490db0(gscript *s) { (void)svm_sp(31, 0x0); (void)scr_unlock(s); }   /* → scr_unlock (gscr_flow.c) */
static void b_svm_43d430(int32_t a) { (void)svm_sp(32, 0x0); bgm_stop(a); }   /* → bgm_stop (gscr_sys.c) */
static void b_svm_443e10(int32_t a, int32_t b, float x, float y, float z)   /* → sa_se (gscr_act.c) */
{
    (void)svm_sp(33, 0x0);
    sa_se(a, b, (int32_t)svm_f(x), y);
}
static void b_svm_443340(int32_t a, int32_t b) { (void)svm_sp(34, 0x0); gs_fade_out(a, b); }   /* → gs_fade_out (gscr_env.c) */
static void b_svm_43d450(int32_t a, int32_t b) { (void)svm_sp(35, 0x0); music_cmd(a, b); }   /* → music_cmd (gscr_sys.c) */
static void b_svm_443350(int32_t a, int32_t b, int32_t c) { (void)svm_sp(36, 0x0); se_cmd7(a, b, c); }
static void b_svm_490e20(gscript *s, const int32_t *d, int32_t a, int32_t b)   /* → cam_lerp_to (gscr_env.c) */
{
    (void)svm_sp(37, 0x0);
    cam_lerp_to((const float *)(const void *)d, a, b);
}
static void b_svm_490e60(gscript *s, int32_t a, int32_t b) { (void)svm_sp(38, 0x0); cam_lerp_back(a, b); }
static void b_svm_4914a0(gscript *s, const char *name)   /* → xx_banner_by_name (gscr_xx.c): its entry the site − 0x8 */
{
    gc_push(GC_SC_BANNER, svm_sp(39, 0x0) - 0x8u);
    xx_banner_by_name(name);
    gc_pop();
}
static void b_svm_496d90(gscript *s) { (void)svm_sp(40, 0x0); wnd_drop(s); }   /* → wnd_drop (gscr_wnd.c) */
static void b_svm_497190(gscript *s, int32_t a, int32_t b, const char *s1, const char *s2)
{
    gc_push(GC_SW_TEXT, svm_sp(41, 0x0) - 0x14u);
    wnd_text(s, a, b, s1, s2);
    gc_pop();
}
static void b_svm_497590(gscript *s, const int32_t *d, uint32_t n, const gmot_ent *e)
{
    gc_push(GC_SW_DIALOG, svm_sp(42, 0x0) - 0x10u);
    wnd_dialog(s, (const uint32_t *)(const void *)d, n, e);
    gc_pop();
}
static void b_svm_497490(gscript *s, const int32_t *d, int32_t a, const char *name)
{
    gc_push(GC_SC_MSG, svm_sp(43, 0x0) - 0x10u);
    scr_msg(s, (const float *)(const void *)d, a, name);
    gc_pop();
}
static void b_svm_497770(gscript *s) { gc_push(GC_SC_ASK, svm_sp(44, 0x0) - 0x4u); scr_ask(s); gc_pop(); }
static void b_svm_496eb0(gscript *s, const char *s1, const char *s2) { (void)svm_sp(45, 0x0); wnd_choice(s, s1, s2); }
static void b_svm_496ee0(gscript *s, const char *name)   /* → wnd_msg (gscr_wnd.c): its entry the site − 0x8 */
{
    gc_push(GC_SW_MSG, svm_sp(46, 0x0) - 0x8u);
    wnd_msg(s, name);
    gc_pop();
}
static void b_svm_496f90(gscript *s, const char *name) { (void)svm_sp(47, 0x0); scr_wnd_cancel(s, name); }
static void b_svm_496fc0(gscript *s, int32_t a) { gc_push(GC_SC_SHOP, svm_sp(48, 0x0) - 0x8u); scr_shop(a); gc_pop(); }
static void b_svm_496fd0(gscript *s) { gc_push(GC_SC_MENU, svm_sp(49, 0x0) - 0x4u); scr_menu(); gc_pop(); }
static void b_svm_496fe0(gscript *s, const char *name)   /* → menu_open (gscr_wnd.c): its entry the site − 0x8 */
{
    gc_push(GC_SW_MENU, svm_sp(50, 0x0) - 0x8u);
    menu_open(name);
    gc_pop();
}
static void b_svm_4979e0(gscript *s, const char *name, const int32_t *d)
{
    gc_push(GC_SO_PICTURE, svm_sp(51, 0x0) - 0xcu);
    sx_picture(name, (const float *)(const void *)d);
    gc_pop();
}
static void b_svm_4978c0(gscript *s, const char *name) { (void)svm_sp(52, 0x0); sx_fade_out(name); }
static void b_svm_4978e0(gscript *s, const char *name, const int32_t *d, int32_t a, int32_t b, int32_t c)
{
    (void)svm_sp(53, 0x0);
    pic_move(name, (const float *)(const void *)d, a, b, (uint32_t)c);
}
static void b_svm_497960(gscript *s, const char *name, const int32_t *d)   /* → sx_colors (gscr_obj.c) */
{
    (void)svm_sp(54, 0x0);
    sx_colors(name, (const uint32_t *)(const void *)d);
}
static void b_svm_4979a0(gscript *s, const char *name, int32_t a) { (void)svm_sp(55, 0x0); pic_order(name, (uint32_t)a); }
static uint8_t b_svm_490a50(const float *fl) { (void)svm_sp(56, 0x0); return (uint8_t)flash_at_target(fl); }
static uint8_t b_svm_4973c0(gscript *s) { (void)svm_sp(57, 0x0); return wnd_wait(s); }   /* → wnd_wait (gscr_wnd.c) */
static uint8_t b_svm_496de0(gscript *s) { (void)svm_sp(58, 0x0); return scr_wnd_opening((const gscr *)(const void *)s); }
static uint8_t b_svm_497470(gscript *s) { (void)svm_sp(59, 0x0); return no_window(); }   /* → no_window (gscr_flow.c) */
static uint8_t b_svm_495400(gscript *s, int32_t a, const int32_t *at, float r)   /* → sa_near (gscr_act.c) */
{
    (void)svm_sp(60, 0x0);
    return sa_near(a, (const float *)(const void *)at, r);
}
static uint8_t b_svm_495470(gscript *s, int32_t a, const int32_t *at, float r, float h)   /* → sa_near_cyl (gscr_act.c) */
{
    (void)svm_sp(61, 0x0);
    return sa_near_cyl(a, (const float *)(const void *)at, r, h);
}
static uint8_t b_svm_495500(gscript *s, int32_t a, const int32_t *lo, const int32_t *hi)   /* → scr_actor_in_box (gscr_actor.c) */
{
    (void)svm_sp(62, 0x0);
    return scr_actor_in_box(a, (const float *)(const void *)lo, (const float *)(const void *)hi);
}
static uint8_t b_svm_496e80(gscript *s, int32_t a, int32_t b) { (void)svm_sp(63, 0x0); return se_done(a, b); }
static uint8_t b_svm_491140(gscript *s, const char *name) { (void)svm_sp(64, 0x0); return scr_name_free(name); }
static uint8_t b_svm_494b90(gscript *s, int32_t id) { (void)svm_sp(65, 0x0); return (uint8_t)scr_actor_walking(id); }
static uint8_t b_svm_496660(gscript *s) { (void)svm_sp(66, 0x0); return boss_idle(); }   /* → boss_idle (gscr_flow.c) */
static uint8_t b_svm_496700(gscript *s) { (void)svm_sp(67, 0x0); return sb_idle(); }   /* → sb_idle (gscr_obj.c) */
static void b_svm_4952a0(gscript *s, int32_t a, int32_t b, const int32_t *at, float r)
{
    gc_push(GC_SC_ANEW, svm_sp(68, 0x0) - 0x14u);
    scr_actor_new(a, b, (const float *)(const void *)at, r);
    gc_pop();
}
static void b_svm_4947d0(gscript *s, int32_t id) { (void)svm_sp(69, 0x0); scr_actor_kill(id); }
static void b_svm_494900(gscript *s, int32_t id, float yaw) { (void)svm_sp(70, 0x0); sa_heading(id, yaw); }
static void b_svm_494940(gscript *s, int32_t id, int32_t to) { (void)svm_sp(71, 0x0); sa_head_to(id, to); }
static void b_svm_494820(gscript *s, int32_t id, int32_t to) { (void)svm_sp(72, 0x0); sa_look_obj(id, to); }
static void b_svm_494870(gscript *s, int32_t id, const int32_t *at)   /* → sa_look_at (gscr_act.c) */
{
    (void)svm_sp(73, 0x0);
    sa_look_at(id, (const float *)(const void *)at);
}
static void b_svm_4948b0(gscript *s, int32_t id, float yaw) { (void)svm_sp(74, 0x0); sa_look_yaw(id, yaw); }
static void b_svm_494a70(gscript *s, int32_t id, const int32_t *at, float r, float speed)   /* → sa_walk_to (gscr_act.c) */
{
    (void)svm_sp(75, 0x0);
    sa_walk_to(id, (const float *)(const void *)at, r, speed);
}
static void b_svm_494c10(gscript *s, int32_t id, int32_t on) { (void)svm_sp(76, 0x0); sa_exits(id, on); }
static void b_svm_4947f0(gscript *s, int32_t id, const char *name) { (void)svm_sp(77, 0x0); scr_actor_talk(id, name); }
static void b_svm_494bd0(gscript *s, int32_t id, int32_t on) { (void)svm_sp(78, 0x0); scr_actor_flag10(id, on); }
static void b_svm_494c50(gscript *s, int32_t id, int32_t a)   /* → sa_motion (gscr_act.c): its entry the site − 0xc */
{
    gc_push(GC_SA_MOTION, svm_sp(79, 0x0) - 0xcu);
    sa_motion(id, a);
    gc_pop();
}
static void b_svm_494cd0(gscript *s, int32_t id, int32_t a, float b) { (void)svm_sp(80, 0x0); sa_emotion(id, a, b); }
static void b_svm_494d00(gscript *s, int32_t id, int32_t a) { (void)svm_sp(81, 0x0); scr_actor_flag40(id, a); }
static void b_svm_494d40(gscript *s, int32_t id, int32_t a, int32_t b)   /* → scr_actor_pose (gscr_actor.c) */
{
    (void)svm_sp(82, 0x0);
    scr_actor_pose(id, a, (uint32_t)b);
}
static void b_svm_4949a0(gscript *s, int32_t id, float v) { (void)svm_sp(83, 0x0); scr_actor_jump(id, v); }
static void b_svm_494a00(gscript *s, int32_t id, const int32_t *v)   /* → sa_place (gscr_act.c) */
{
    (void)svm_sp(84, 0x0);
    (void)sa_place(id, (const float *)(const void *)v);
}
static void b_svm_494a30(gscript *s, int32_t id, int32_t on) { (void)svm_sp(85, 0x0); sa_shadow(id, on); }
static void b_svm_494d70(gscript *s, int32_t id, int32_t a) { (void)svm_sp(86, 0x0); sa_steps(id, a); }
static void b_svm_494da0(gscript *s, int32_t id, int32_t a) { (void)svm_sp(87, 0x0); scr_actor_attack(id, a); }
static void b_svm_494dd0(gscript *s, int32_t id, int32_t a) { (void)svm_sp(88, 0x0); sa_no_hit(id, a); }
static void b_svm_491190(gscript *s, int32_t a, float b, int32_t c, const int32_t *d)
{
    gc_push(GC_SC_FXMV, svm_sp(89, 0x0) - 0x14u);
    (void)fx_moving(a, b, (uint32_t)c, (const float *)(const void *)d);
    gc_pop();
}
static void b_svm_491240(gscript *s, int32_t a, const int32_t *d, float b)   /* → fx_at (gscr_xx.c): its entry the site − 0x10 */
{
    gc_push(GC_SC_FXAT, svm_sp(90, 0x0) - 0x10u);
    (void)fx_at(a, (const float *)(const void *)d, b);
    gc_pop();
}
static void b_svm_4912b0(gscript *s, int32_t a, int32_t b, float c, float d, float e, float g, int32_t h)
{
    gc_push(GC_SA_FX, svm_sp(91, 0x0) - 0x20u);
    sa_effect(a, b, c, d, e, g, h);
    gc_pop();
}
static void b_svm_490ed0(gscript *s, int32_t a, int32_t b) { (void)svm_sp(92, 0x0); (void)set_5797b0(a, b); }
static void b_svm_490f00(gscript *s, int32_t a) { (void)svm_sp(93, 0x0); cam_force_blend(a); }
static void b_svm_495b50(gscript *s, const char *name) { (void)svm_sp(94, 0x0); scr_mesh_kill(name); }
static void b_svm_495bb0(gscript *s, const char *name, float a, int32_t b) { (void)svm_sp(95, 0x0); scr_mesh_fade(name, a, b); }
static void b_svm_495c00(gscript *s, const char *name, float a) { (void)svm_sp(96, 0x0); scr_mesh_alpha(name, a); }
static void b_svm_495c20(gscript *s, const char *name, int32_t a, int32_t b, int32_t c)   /* → sm_anim (gscr_obj.c) */
{
    (void)svm_sp(97, 0x0);
    sm_anim(name, (uint32_t)a, b, c);
}
static void b_svm_494e70(gscript *s, int32_t a, int32_t b) { (void)svm_sp(98, 0x0); sa_solid(a, b); }
static void b_svm_495d70(gscript *s, const char *name, int32_t a) { (void)svm_sp(99, 0x0); scr_mesh_coll(name, a); }
static void b_svm_496590(gscript *s, const char *s1, const char *s2, int32_t a)
{
    gc_push(GC_SO_NODEFX, svm_sp(100, 0x0) - 0x10u);
    (void)sm_node_fx(s1, s2, a);
    gc_pop();
}
static void b_svm_495cb0(gscript *s, const char *name, const int32_t *d, float a, float b)   /* → scr_mesh_home (gscr_mesh.c) */
{
    (void)svm_sp(101, 0x0);
    scr_mesh_home(name, (const float *)(const void *)d, a, b);
}
static void b_svm_4967a0(gscript *s, uint32_t n, const int32_t *d)   /* → sb_cmd (gscr_obj.c): its entry the site − 0xc */
{
    gc_push(GC_SB_CMD, svm_sp(102, 0x0) - 0xcu);
    sb_cmd(n, d);
    gc_pop();
}
static void b_svm_4c03c0(void) { gate_call(0x4c03c0u, svm_sp(103, 0x0), 0, NULL, 0); }
static void b_svm_496f60(gscript *s) { (void)svm_sp(104, 0x0); scr_wnd_pick(s); }   /* → scr_wnd_pick (gscr_win.c) */
static void b_svm_43d000(const char *name) { (void)svm_sp(105, 0x0); label_set(name); }   /* → label_set (gscr_sys.c) */
static void b_svm_4951d0(gscript *s, int32_t a, const int32_t *d)   /* → sa_new (gscr_act.c): its entry the site − 0xc */
{
    gc_push(GC_SA_NEW, svm_sp(106, 0x0) - 0xcu);
    (void)sa_new(a, (const float *)(const void *)d);
    gc_pop();
}
static uint8_t b_svm_495da0(gscript *s, const char *name) { (void)svm_sp(107, 0x0); return scr_mesh_still(name); }
static void b_svm_495b80(gscript *s, const char *name, int32_t a) { (void)svm_sp(108, 0x0); sm_collides(name, a); }
static void b_svm_494fb0(gscript *s, int32_t a, float b, float c, int32_t d)   /* → sa_fade (gscr_act.c) */
{
    (void)svm_sp(109, 0x0);
    sa_fade(a, b, c, (uint32_t)d);
}
static const void *b_svm_440b30(const char *name, int32_t slash) { (void)svm_sp(110, 0x0); return map_find(name, slash); }
static void b_svm_4a4070(gxx *x, const void *rec) { (void)svm_sp(111, 0x0); xx_climb_setup(x, (const float *)rec); }
static void b_svm_4a1f30(gxx *x) { (void)svm_sp(112, 0x0); (void)xx_wakes_setup(x); }   /* → xx_wakes_setup (gscr_obj.c) */
static void b_svm_4a1f90(gxx *x, const void *rec) { (void)svm_sp(113, 0x0); xx_s24_setup(x, (const float *)rec); }
static void b_svm_4a1ff0(gxx *x, const char *name)   /* → xx_shade_setup (gscr_xx.c): its entry the site − 0x8 */
{
    gc_push(GC_SC_SHADE, svm_sp(114, 0x0) - 0x8u);
    xx_shade_setup(x, name);
    gc_pop();
}
static void b_svm_4a7a30(gxx *x) { gc_push(GC_SC_MIRROR, svm_sp(115, 0x0) - 0x4u); (void)xx_mirror_setup(x); gc_pop(); }
static void b_svm_4a1730(gxx *x, const void *rec) { (void)svm_sp(116, 0x0); xx_flare_setup(x, (const gxx_flare_spec *)rec); }
static void b_svm_495d40(gscript *s, int32_t a, int32_t b, const char *name)   /* → scr_mesh_drop (gscr_mesh.c) */
{
    (void)svm_sp(117, 0x0);
    scr_mesh_drop(a, b, name);
}
static void b_svm_494e00(gscript *s, int32_t a, const int32_t *p, const int32_t *q, float b)   /* → sa_wander (gscr_act.c) */
{
    (void)svm_sp(118, 0x0);
    sa_wander(a, (const float *)(const void *)p, (const float *)(const void *)q, b);
}
static void b_svm_4504c0(gplayer *p, int32_t place) { (void)svm_sp(119, 0x0); (void)pl_reset(p, (uint8_t)place); }
static void b_svm_44e9c0(void) { (void)svm_sp(120, 0x0); pl_auras_off(); }   /* → pl_auras_off (gscr_act.c) */
static void b_svm_494ed0(gscript *s, int32_t a, float b) { (void)svm_sp(121, 0x0); scr_actor_turn(a, b); }
static void b_svm_494ad0(gscript *s, int32_t id, const int32_t *at, float r, float speed)   /* → sa_walk3_to (gscr_act.c) */
{
    (void)svm_sp(122, 0x0);
    sa_walk3_to(id, (const float *)(const void *)at, r, speed);
}
static void b_svm_494ef0(gscript *s, int32_t d0, int32_t d1, int32_t d2, int32_t d3, int32_t d4, int32_t d5, int32_t d6,
                         int32_t d7, int32_t d8, float d9, float d10, float d11, float d12, float d13, int32_t d14, int32_t d15,
                         int32_t d16, float d17, float d18, float d19, float d20, float d21)
{
    gc_push(GC_SA_SHOT, svm_sp(123, 0x0) - 0x5cu);
    (void)sa_shot(d0, d1, d2, svm_bf(d3), svm_bf(d4), svm_bf(d5), svm_bf(d6), svm_bf(d7), svm_bf(d8), d9, d10, d11, d12, d13, d14,
                  d15, d16, d17, d18, d19, d20, d21);
    gc_pop();
}
static void b_svm_4979c0(gscript *s, const char *name, float a) { (void)svm_sp(124, 0x0); sx_fade_speed(name, a); }
static void b_svm_495730(gscript *s, int32_t a, const char *s1, const char *s2)
{
    gc_push(GC_SC_NODE, svm_sp(125, 0x0) - 0x10u);
    xx_node_sprite(a, s1, s2);
    gc_pop();
}
static void b_svm_42f310(int32_t a) { gc_push(GC_SC_LEVEL, svm_sp(126, 0x0) - 0x8u); pl_level_set((uint32_t)a); gc_pop(); }
static void b_svm_42f3e0_0(int32_t k, int32_t a) { gc_push(GC_SS_SWORD, svm_sp(127, 0x0) - 0xcu); sword_level(k, a); gc_pop(); }
static void b_svm_42f3e0_8(int32_t k, int32_t a) { gc_push(GC_SS_SWORD, svm_sp(128, 0x8) - 0xcu); sword_level(k, a); gc_pop(); }
static void b_svm_42f3e0_10(int32_t k, int32_t a)   /* → sword_level (gscr_sys.c): its entry the site − 0xc */
{
    gc_push(GC_SS_SWORD, svm_sp(129, 0x10) - 0xcu);
    sword_level(k, a);
    gc_pop();
}
static void b_svm_495d10(gscript *s, const char *name, const int32_t *d)   /* → scr_mesh_move (gscr_mesh.c) */
{
    (void)svm_sp(130, 0x0);
    scr_mesh_move(name, (const float *)(const void *)d);
}
static void b_svm_40c2b0(void) { gc_push(GC_SS_CLEAR, svm_sp(131, 0x0) - 0x4u); (void)game_cleared(); gc_pop(); }
static void b_svm_495020(gscript *s, int32_t a, int32_t b) { (void)svm_sp(132, 0x0); scr_actor_mode400(a, b); }
static void b_svm_495060(gscript *s, int32_t a, float b) { (void)svm_sp(133, 0x0); sa_unk394(a, b); }
static void b_svm_4950e0(int32_t kind) { gc_push(GC_SC_PRELOAD, svm_sp(134, 0x0) - 0x8u); scr_kind_preload(kind); gc_pop(); }
static void b_svm_495650(gscript *s, const char *name)   /* → img_bind (gscr_obj.c): its entry the site − 0x8 */
{
    gc_push(GC_SO_IMG, svm_sp(135, 0x0) - 0x8u);
    img_bind(name);
    gc_pop();
}
static void b_svm_4958c0(int32_t a, const int32_t *d) { (void)svm_sp(136, 0x0); sx_sub9(a, (const float *)(const void *)d); }
static void b_svm_495080(gscript *s, int32_t a) { (void)svm_sp(137, 0x0); scr_actor_plain(a); }
static uint8_t b_svm_494b50(gscript *s, int32_t id) { (void)svm_sp(138, 0x0); return sa_alive(id); }
static void b_svm_4950b0(gscript *s, int32_t a, int32_t b) { (void)svm_sp(139, 0x0); sa_tint(a, b); }
static void b_svm_495580(gscript *s, int32_t a, int32_t b, const char *name)   /* → scr_actor_popup (gscr_actor.c) */
{
    (void)svm_sp(140, 0x0);
    scr_actor_popup(a, (uint32_t)b, name);
}
static void b_svm_42e4f0(void) { gc_push(GC_SC_WARP, svm_sp(141, 0x0) - 0x4u); scr_warp(); gc_pop(); }
static void b_svm_42e600(void) { gc_push((int)(GC_DM_BASE + GSI_K_SUKU), svm_sp(142, 0x0) - 0x4u); ini_sukumizu(); gc_pop(); }   /* → gscrini.c */
/* the ported callees with gates of their own: their entry contexts (the call's ESP − the arguments − the return) */
static void *b_svm_script_start(const char *n, int32_t quiet, int32_t a, int32_t b, int32_t raw)   /* 0x4918d5 → 0x43e070 */
{
    g_svm[143]++;
    gc_push(GC_SSTART, svm_body() - 0x14u - 4u);
    void *r = script_start(n, quiet, a, b, raw);
    gc_pop();
    return r;
}
static void b_svm_bgm(int32_t id, int32_t a)                     /* 0x491926 → 0x43df10 */
{ g_svm[144]++; gc_push(GC_BGM, svm_body() - 8u - 4u); bgm_play(id, a); gc_pop(); }
static int32_t b_svm_place(const char *n)                        /* 0x49181a → 0x43f670 */
{ g_svm[145]++; gc_push(GC_MAPPLACE, svm_body() - 4u - 4u); const int32_t r = map_place(n); gc_pop(); return r; }
static void b_svm_stats(void) { g_svm[146]++; gc_push(GC_PSUPD, svm_body() - 4u); ps_update(); gc_pop(); }   /* 0x49368c */
static void b_svm_auras(void) { g_svm[147]++; gc_push(GC_AURA, svm_body() - 4u); ps_auras(); gc_pop(); }     /* 0x4936b0 */
static uint8_t b_svm_blood(uint32_t n, uint32_t rgb, int32_t step, int32_t life, float lo, float hi, const float *at, float r,
                           int32_t keep, int32_t white)          /* 0x493b6d → 0x4aaa60 */
{
    g_svm[148]++;
    gc_push(GC_XN_BLOOD, svm_body() - 0x28u - 4u);
    const uint8_t res = xx_blood(n, rgb, step, life, lo, hi, at, r, keep, white);
    gc_pop();
    return res;
}
/* the interpreter's entries: the script start's call 0x43eb25 (at 0x43e070's body), the dispatcher's tail jmp 0x494712 (at
 * 0x494700's entry ESP: gate_sp_disp is it + 4) — the retired gates b_ss_run / b_script_run rebound to the port. Retail's
 * dead stack below the call zeroed first as the retired gates did (the sites' scrub-before rows do it in every run); the tail
 * call's return slot [entry] (the hook stub's) kept */
static void b_svm_from_sstart(void *o)
{
    const uint32_t sp = gate_sp_sstart(2);
    g_svm[149]++;
    rh_scrub_gate(sp);
    gc_push(GC_SVM, sp - 4u);
    script_run(o);
    gc_pop();
}
static void b_svm_from_disp(void *o)
{
    const uint32_t sp = gate_sp_disp(0), ret = G32(sp - 4u);
    g_svm[150]++;
    rh_scrub_gate(sp);
    G32(sp - 4u) = ret;
    gc_push(GC_SVM, sp - 4u);
    script_run(o);
    gc_pop();
}
/* the hook row to add (replace only): { "script_run", 0x491660u, 0, NULL, NULL, rep_gscript_vm, .tail = 1 } (thiscall, plain
 * retn; 0x494712 reaches it by a tail jmp) */
static void __attribute__((unused)) rep_gscript_vm(hframe *f)
{
    g_svm[151]++;
    gc_push(GC_SVM, f->esp);
    script_run((gscript *)(uintptr_t)f->ecx);
    gc_pop();
}
/* the port's transcribed tables and strings must be retail's */
static void svm_check(void)
{
    static const struct { uint32_t va; const char *s; } k[] = {
        { 0x533730u, "ResetBossHurt" }, { 0x533724u, "BeatBoss" }, { 0x533714u, "BeatDemiGalba" }, { 0x533708u, "BeatGeis" },
        { 0x5336fcu, "BeatZonplas" }, { 0x5336f0u, "BeatUdMeiyu" }, { 0x5336e4u, "BeatOrjugan" }, { 0x5336d8u, "BeatErnst" },
        { 0x5336c8u, "BeatNapishtim" }, { 0x5336b8u, "BeatMajuunun" }, { 0x5336a4u, "s_06\\s_0699" },
        { 0x533630u, ".\\object\\go_script.cpp" }, { 0x53365cu, "Undefined instruction [%d]%s" },
        { 0x52c128u, "FUNCID_FLAG_DIVINT: divide by 0" }, { 0x52c104u, "FUNCID_FLAG_DIVFLAG: divide by 0" },
        { 0x52c0e4u, "FUNCID_FLAG_MODINT: divide by 0" }, { 0x52c0c0u, "FUNCID_FLAG_MODFLAG: divide by 0" },
        { 0x52bfecu, "FUNCID_REG_DIVINT: divide by 0" }, { 0x52bfb4u, "FUNCID_REG_DIVFLAG: divide by 0" },
        { 0x52bf94u, "FUNCID_REG_MODINT: divide by 0" }, { 0x52bf74u, "FUNCID_REG_MODFLAG: divide by 0" }, { 0x52c549u, "" } };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; i++)
        if (strcmp((const char *)(uintptr_t)k[i].va, k[i].s)) rh_fatal("port table: the string at 0x%x differs from retail", k[i].va);
    for (int i = 0; i < GSV_SCENES; i++)
        if (strcmp((const char *)(uintptr_t)G32(0x5335dcu + 4u * (uint32_t)i), gscript_vm_scenes[i]))
            rh_fatal("port table: the interpreter's scene %d differs from retail", i);
    if (memcmp(gscript_vm_gems, (const void *)(uintptr_t)0x53367cu, sizeof gscript_vm_gems))
        rh_fatal("port table: funcid 247's pickups differ from retail");
    static const struct { uint32_t va; float f; } c[] = {   /* the float constants gscript_vm.c spells as hex floats */
        { 0x52fe90u, 0x1.ccccccp-1f }, { 0x52fe50u, 0x1.47ae14p-7f }, { 0x53138cu, 0x1.70a3d8p-5f }, { 0x5313b0u, 0x1.47ae14p-5f },
        { 0x5336b0u, 0x1.0a3d70p-4f }, { 0x5336b4u, -0x1.921fb6p+1f }, { 0x5312b4u, 0x1.921fb6p+1f }, { 0x52f81cu, 0x1.4cccccp+0f },
        { 0x52f820u, 0x1.ccccccp+0f }, { 0x531084u, 1.25f }, { 0x52fbecu, 999.0f }, { 0x52dd58u, 0x1p32f } };
    for (size_t i = 0; i < sizeof c / sizeof c[0]; i++)
        if (memcmp(&c[i].f, (const void *)(uintptr_t)c[i].va, 4)) rh_fatal("port table: the float at 0x%x differs from retail", c[i].va);
    if (memcmp((const double[]){ 5.0 }, (const void *)(uintptr_t)0x52ebe8u, 8)) rh_fatal("port table: the qword at 0x52ebe8 differs");
}
/* after bind_gplitem (bind_port's last): the script start's and the dispatcher's gates into 0x491660 become the port */
static void bind_gscript_vm(void)
{
    svm_check();
    g_gscript_vm = (gscript_vm_refs){ (const uint8_t *)(uintptr_t)0x5a1d40u, (int32_t *)(uintptr_t)0x579ac8u, (int32_t *)(uintptr_t)0x5a1d38u,
                                      (int32_t *)(uintptr_t)0x579cd4u, (rflash *)(uintptr_t)0x579628u, (uint32_t *)(uintptr_t)0x573590u,
                                      (float *)(uintptr_t)0x579948u, (uint32_t *)(uintptr_t)0x5e62a4u, (uint8_t *)(uintptr_t)0x577cf4u,
                                      (uint32_t *)(uintptr_t)0x5799bcu, (const uint8_t *)(uintptr_t)0x578c12u,
                                      (const uint8_t *)(uintptr_t)0x578c0cu, (const int32_t *)(uintptr_t)0x57a018u,
                                      (const int32_t *)(uintptr_t)0x579d5cu, (int32_t *)(uintptr_t)0x57a01cu, (int32_t *)(uintptr_t)0x57a020u,
                                      (float *)(uintptr_t)0x57a144u, (uint8_t *)(uintptr_t)0x57a16cu, (gplayer *const *)(uintptr_t)0x578a80u,
                                      (const char *const *)(uintptr_t)0x5335dcu, (const char *)(uintptr_t)0x5336a4u,
                                      (const int32_t *)(uintptr_t)0x53367cu };
    g_gscript_vm_calls = (gscript_vm_calls){
        .u490a80_0 = b_svm_490a80_0, .u490a80_4 = b_svm_490a80_4, .u490a80_8 = b_svm_490a80_8, .u490a80_c = b_svm_490a80_c,
        .u490a80_10 = b_svm_490a80_10, .u490af0_0 = b_svm_490af0_0, .u490af0_4 = b_svm_490af0_4, .u490af0_8 = b_svm_490af0_8,
        .u4c01c0 = b_svm_4c01c0, .u4c0220 = b_svm_4c0220, .u4c0250 = b_svm_4c0250, .u4c0280 = b_svm_4c0280, .u4c02b0 = b_svm_4c02b0,
        .u4c02e0 = b_svm_4c02e0, .u4c0310 = b_svm_4c0310, .u4c0340 = b_svm_4c0340, .u4c0390 = b_svm_4c0390, .u43ecd0 = b_svm_43ecd0,
        .u43f110 = b_svm_43f110, .u43f2e0 = b_svm_43f2e0, .u440940 = b_svm_440940, .u4402c0 = b_svm_4402c0, .u43f980 = b_svm_43f980,
        .u43d560 = b_svm_43d560, .u43d540 = b_svm_43d540, .u43d460 = b_svm_43d460, .u43d410 = b_svm_43d410, .u446d10 = b_svm_446d10,
        .u4458a0 = b_svm_4458a0, .u490df0 = b_svm_490df0, .u491020 = b_svm_491020, .u490db0 = b_svm_490db0, .u43d430 = b_svm_43d430,
        .u443e10 = b_svm_443e10, .u443340 = b_svm_443340, .u43d450 = b_svm_43d450, .u443350 = b_svm_443350, .u490e20 = b_svm_490e20,
        .u490e60 = b_svm_490e60, .u4914a0 = b_svm_4914a0, .u496d90 = b_svm_496d90, .u497190 = b_svm_497190, .u497590 = b_svm_497590,
        .u497490 = b_svm_497490, .u497770 = b_svm_497770, .u496eb0 = b_svm_496eb0, .u496ee0 = b_svm_496ee0, .u496f90 = b_svm_496f90,
        .u496fc0 = b_svm_496fc0, .u496fd0 = b_svm_496fd0, .u496fe0 = b_svm_496fe0, .u4979e0 = b_svm_4979e0, .u4978c0 = b_svm_4978c0,
        .u4978e0 = b_svm_4978e0, .u497960 = b_svm_497960, .u4979a0 = b_svm_4979a0, .u490a50 = b_svm_490a50, .u4973c0 = b_svm_4973c0,
        .u496de0 = b_svm_496de0, .u497470 = b_svm_497470, .u495400 = b_svm_495400, .u495470 = b_svm_495470, .u495500 = b_svm_495500,
        .u496e80 = b_svm_496e80, .u491140 = b_svm_491140, .u494b90 = b_svm_494b90, .u496660 = b_svm_496660, .u496700 = b_svm_496700,
        .u4952a0 = b_svm_4952a0, .u4947d0 = b_svm_4947d0, .u494900 = b_svm_494900, .u494940 = b_svm_494940, .u494820 = b_svm_494820,
        .u494870 = b_svm_494870, .u4948b0 = b_svm_4948b0, .u494a70 = b_svm_494a70, .u494c10 = b_svm_494c10, .u4947f0 = b_svm_4947f0,
        .u494bd0 = b_svm_494bd0, .u494c50 = b_svm_494c50, .u494cd0 = b_svm_494cd0, .u494d00 = b_svm_494d00, .u494d40 = b_svm_494d40,
        .u4949a0 = b_svm_4949a0, .u494a00 = b_svm_494a00, .u494a30 = b_svm_494a30, .u494d70 = b_svm_494d70, .u494da0 = b_svm_494da0,
        .u494dd0 = b_svm_494dd0, .u491190 = b_svm_491190, .u491240 = b_svm_491240, .u4912b0 = b_svm_4912b0, .u490ed0 = b_svm_490ed0,
        .u490f00 = b_svm_490f00, .u495b50 = b_svm_495b50, .u495bb0 = b_svm_495bb0, .u495c00 = b_svm_495c00, .u495c20 = b_svm_495c20,
        .u494e70 = b_svm_494e70, .u495d70 = b_svm_495d70, .u496590 = b_svm_496590, .u495cb0 = b_svm_495cb0, .u4967a0 = b_svm_4967a0,
        .u4c03c0 = b_svm_4c03c0, .u496f60 = b_svm_496f60, .u43d000 = b_svm_43d000, .u4951d0 = b_svm_4951d0, .u495da0 = b_svm_495da0,
        .u495b80 = b_svm_495b80, .u494fb0 = b_svm_494fb0, .u440b30 = b_svm_440b30, .u4a4070 = b_svm_4a4070, .u4a1f30 = b_svm_4a1f30,
        .u4a1f90 = b_svm_4a1f90, .u4a1ff0 = b_svm_4a1ff0, .u4a7a30 = b_svm_4a7a30, .u4a1730 = b_svm_4a1730, .u495d40 = b_svm_495d40,
        .u494e00 = b_svm_494e00, .u4504c0 = b_svm_4504c0, .u44e9c0 = b_svm_44e9c0, .u494ed0 = b_svm_494ed0, .u494ad0 = b_svm_494ad0,
        .u494ef0 = b_svm_494ef0, .u4979c0 = b_svm_4979c0, .u495730 = b_svm_495730, .u42f310 = b_svm_42f310,
        .u42f3e0_0 = b_svm_42f3e0_0, .u42f3e0_8 = b_svm_42f3e0_8, .u42f3e0_10 = b_svm_42f3e0_10, .u495d10 = b_svm_495d10,
        .u40c2b0 = b_svm_40c2b0, .u495020 = b_svm_495020, .u495060 = b_svm_495060, .u4950e0 = b_svm_4950e0, .u495650 = b_svm_495650,
        .u4958c0 = b_svm_4958c0, .u495080 = b_svm_495080, .u494b50 = b_svm_494b50, .u4950b0 = b_svm_4950b0, .u495580 = b_svm_495580,
        .u42e4f0 = b_svm_42e4f0, .u42e600 = b_svm_42e600,
        .script_start = b_svm_script_start, .bgm_play = b_svm_bgm, .map_place = b_svm_place, .ps_update = b_svm_stats,
        .ps_auras = b_svm_auras, .xx_blood = b_svm_blood };
    g_gscript_calls.script_run = b_svm_from_sstart;
    g_gdisp_calls.script_run = b_svm_from_disp;
}
