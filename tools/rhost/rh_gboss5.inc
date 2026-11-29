/* rh_gboss5.inc — GoBoss5 (Lanaluna; src/gboss5.c): its retail call gates and the contexts its ported callees with gates of
 * their own need (callee entry = the caller's entry (or aligned base) − the depth at the call − 4: tools/ida/spdelta.py), its
 * refs bound to retail, its hooks' bodies. Included by rh_gboss.inc after the GoBoss4 glue (it uses bs_site, bs_f,
 * BS_FX, gate_call, gc_push; its parent edges are BS_PARENT's GoBoss5 rows); gboss_bind() calls gboss5_bind(); rep_bs
 * calls rep_bs5(f) first. Contexts (rh_hooks.c's enum):
 *   GC_B5UPD    0x480af0: push ebp; and esp, ~0Fh; sub esp, 74h; 3 pushes — depths below the aligned base ((entry − 4) & ~15).
 *   GC_B5THINK  0x47f040: SEH, sub esp, 110h, 4 pushes, the cookie (the update's 0x480b2d: depth 0x80 below its base).
 *   GC_B5SHELL  0x47d960: sub esp, 48h (pushed by its two call sites' wrappers: 0x48196a in the update, 0x47f0e8 in the AI).
 *   GC_B5GLOB   0x4a2460: sub esp, 24h; 2 pushes (the AI's 0x47f49a / 0x480870: depth 0x134).
 *   GC_B5SUM    0x47e960: push ebp; SEH; sub esp, 78h; 3 pushes; the cookie (the AI's 0x48073c: depth 0x130).
 *   GC_B5SETUP  0x47dd80: push ebp; and esp, ~7; SEH; sub esp, 568h; 3 pushes; the cookie — below ((entry − 4) & ~7).
 *   GC_B5TEXR   0x47da60, GC_B5DTOR 0x47db00, GC_B5DEL 0x47e7d0 (its 0x47e7d3: depth 4), GC_B5CMD 0x495ab0.
 * The award (0x46c9e0, GC_BAWARD) is the update's (0x4819ba, depth 0x84 below the aligned base). */
#include "gboss5.h"
#include "gactnew.h"
#include "gcache.h"
#include "genemy_c.h"
#include "gxxnew.h"

/* the update (aligned to 16) */
static uint8_t b5_blood(uint32_t sp, uint32_t n, uint32_t rgb, int32_t step, int32_t life, float lo, float hi, const float *at,
                        float r, int32_t keep, int32_t white)
{
    gc_push(GC_XN_BLOOD, sp - 40u - 4u);
    const uint8_t al = xx_blood(n, rgb, step, life, lo, hi, at, r, keep, white);
    gc_pop();
    return al;
}
static uint8_t b_b5_blood_hit(uint32_t n, uint32_t rgb, int32_t step, int32_t life, float lo, float hi, const float *at, float r,
                              int32_t keep, int32_t white)
{ return b5_blood(bs_site(72, GC_B5UPD, ~15u, 0xa8, 10, "0x48166d → 0x4aaa60"), n, rgb, step, life, lo, hi, at, r, keep, white); }
static void b_b5_shell_out(const void *parent)
{ gc_push(GC_B5SHELL, bs_site(73, GC_B5UPD, ~15u, 0x84, 1, "0x48196a → 0x47d960") - 4u - 4u); boss5_shell_burst(parent); gc_pop(); }
/* the AI */
static void b_b5_shell_in(const void *parent)
{ gc_push(GC_B5SHELL, bs_site(74, GC_B5THINK, 0, 0x134, 1, "0x47f0e8 → 0x47d960") - 4u - 4u); boss5_shell_burst(parent); gc_pop(); }
BS_FX(b_b5_fx_spit, 75, GC_B5THINK, 0, 0x160, "0x47f346 → 0x429a20")
static uint8_t b_b5_blood_slam(uint32_t n, uint32_t rgb, int32_t step, int32_t life, float lo, float hi, const float *at, float r,
                               int32_t keep, int32_t white)
{ return b5_blood(bs_site(76, GC_B5THINK, 0, 0x158, 10, "0x480729 / 0x48078b → 0x4aaa60"), n, rgb, step, life, lo, hi, at, r, keep, white); }
/* the shell's burst, the glob's set-up */
BS_FX(b_b5_fx_shell, 77, GC_B5SHELL, 0, 0x78, "0x47d9d8 → 0x429a20")
BS_FX(b_b5_fx_glob, 78, GC_B5GLOB, 0, 0x5c, "0x4a255e → 0x429a20")
/* the summons: the ported actor_init / enemy_stats under their own contexts (their entries) */
static int32_t b_b5_sum_init(gplayer *a, int32_t id, int32_t st, int32_t kind, int32_t aso, int32_t side)
{
    gc_push(GC_ACTINIT, bs_site(79, GC_B5SUM, 0, 0xac, 5, "0x47eb51 → 0x449d20") - 20u - 4u);
    const int32_t r = actor_init(a, id, st, kind, aso, side);
    gc_pop();
    return r;
}
static void b_b5_sum_stats(gplayer *a, uint32_t rec, uint32_t lv)
{ gc_push(GC_ESTAT, bs_site(80, GC_B5SUM, 0, 0xa4, 3, "0x47eba9 → 0x42f5e0") - 12u - 4u); enemy_stats(a, rec, lv); gc_pop(); }
/* the set-up (aligned to 8): retail gates */
static void b_b5_anim(ranim_ctl *c, rmesh_ctx *ctx, uint32_t fl)
{ const uint32_t v[2] = { A(ctx), fl }; gate_call(0x4e8b10u, bs_site(81, GC_B5SETUP, ~7u, 0x58c, 2, "0x47de83 → 0x4e8b10"), A(c), v, 2); }
static int32_t b5_target(uint32_t sp, gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d)
{ const uint32_t v[6] = { (uint32_t)w, (uint32_t)h, bs_f(a), bs_f(b), bs_f(c), bs_f(d) }; return (int32_t)gate_call(0x4b9e00u, sp, A(m), v, 6); }
static int32_t b_b5_target(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d)
{ return b5_target(bs_site(82, GC_B5SETUP, ~7u, 0x59c, 6, "0x47e205 → 0x4b9e00"), m, w, h, a, b, c, d); }
static int32_t b_b5_target2(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d)
{ return b5_target(bs_site(83, GC_B5TEXR, 0, 0x1c, 6, "0x47da97 → 0x4b9e00"), m, w, h, a, b, c, d); }
/* the destructor */
static void b_b5_release(void *res, int32_t list) { gc_push(GC_RCREL, bs_site(84, GC_B5DTOR, 0, 0x30, 2, "0x47db6a → 0x4dc450") - 8u - 4u); rc_release(res, list); gc_pop(); }
static void b_b5_mfree(gxx_mirror *m) { gate_call(0x4b9cc0u, bs_site(85, GC_B5DTOR, 0, 0x28, 0, "0x47dcb1 → 0x4b9cc0"), A(m), NULL, 0); }
static void b_b5_mfree2(gxx_mirror *m) { gate_call(0x4b9cc0u, bs_site(86, GC_B5DTOR, 0, 0x28, 0, "0x47dcbd → 0x4b9cc0"), A(m), NULL, 0); }
static void b_b5_ctl_free(ranim_ctl *c) { gate_call(0x4e85a0u, bs_site(87, GC_B5DTOR, 0, 0x28, 0, "0x47dcd9 → 0x4e85a0"), A(c), NULL, 0); }
static void b_b5_pctl_free(ranim_ctl *c) { (void)c; rh_fatal("gboss: GoBoss5's members' destructor 0x47dab0 (its constructor's unwinding) under rhost"); }
/* the command entry */
static void b_b5_queue(wg_bqueue *q, const int32_t *d, uint32_t n, gobj *boss)
{ const uint32_t v[3] = { A(d), n, A(boss) }; gate_call(0x48d520u, bs_site(88, GC_B5CMD, 0, 0xc, 3, "0x495ac1 → 0x48d520"), A(q), v, 3); }

#define B5P(f, va) g_bs5.f = (__typeof__(g_bs5.f))(uintptr_t)(va)
static void gboss5_bind(void)
{
    B5P(paused, 0x577d07u);
    B5P(whole, 0x578c01u);
    B5P(follow, 0x578c00u);
    B5P(players, 0x578a80u);
    B5P(hud, 0x567788u);
    B5P(ta_run, 0x579cf4u);
    B5P(boss_on, 0x579c5cu);
    B5P(done, 0x579e9cu);
    B5P(shake_amp, 0x579960u);
    B5P(shake_n, 0x579978u);
    B5P(shell_on, 0x5799b8u);
    B5P(carry, 0x57a120u);
    B5P(light, 0x57a1a4u);
    B5P(seq, 0x5a12fcu);
    B5P(globs, 0x5b9014u);
    B5P(mirror_tex, 0x5e6190u);
    B5P(load_code, 0x5e64ccu);
    B5P(up, 0x569a88u);
    B5P(head_acts, 0x567fd0u);
    B5P(vt, 0x532604u);
    B5P(sounds, 0x532610u);
    B5P(models, 0x53263cu);
    B5P(spot_k, 0x532570u);
    B5P(item_kinds, 0x5326a8u);
    B5P(fade_nodes, 0x53271cu);
    B5P(shell_hp0, 0x5327c0u);
    B5P(croak_acts, 0x5327dcu);
    B5P(vol_of, 0x5327f8u);
    B5P(spot_ord, 0x53283cu);
    B5P(spot_vol, 0x532848u);
    B5P(head_nodes, 0x532854u);
    B5P(draw_cb, 0x47e2e0u);
    g_bs5_calls = (bs5_calls){ b_b5_blood_hit, b_b5_shell_out, b_b5_shell_in, b_b5_fx_spit, { b_b5_blood_slam, b_b5_blood_slam },
                               b_b5_fx_shell, b_b5_fx_glob, b_b5_sum_init, b_b5_sum_stats, b_b5_anim, b_b5_target, b_b5_target2,
                               b_b5_release, b_b5_mfree, b_b5_mfree2, b_b5_ctl_free, b_b5_pctl_free, b_b5_queue };
}
#undef B5P

/* the hooks' bodies (replace; entry hooks): 1 when f is one of GoBoss5's */
static float b5_af(uint32_t b) { float x; memcpy(&x, &b, 4); return x; }
static int rep_bs5(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    void *p0 = (void *)(uintptr_t)f->a[0], *p1 = (void *)(uintptr_t)f->a[1];
    switch (f->h - H) {
    case H_BS_B5UPD: gc_push(GC_B5UPD, f->esp); boss5_update(o); gc_pop(); return 1;
    case H_BS_B5THINK: gc_push(GC_B5THINK, f->esp); boss5_think(o); gc_pop(); return 1;
    case H_BS_B5PICK: boss5_pick(o); return 1;
    case H_BS_B5SUMS: gc_push(GC_B5SUM, f->esp); boss5_summons(o); gc_pop(); return 1;
    case H_BS_B5SHELL: gc_push(GC_B5SHELL, f->esp); boss5_shell_burst(p0); gc_pop(); return 1;
    case H_BS_B5GLOB: gc_push(GC_B5GLOB, f->esp); f->r_eax = boss5_glob(o, p0); gc_pop(); return 1;
    case H_BS_B5FSIN: f->r_st0 = (double)boss5_fsin(b5_af(f->a[0])); return 1;
    case H_BS_B5FCOS: f->r_st0 = (double)boss5_fcos(b5_af(f->a[0])); return 1;
    case H_BS_B5DRAW: boss5_draw(p0, p1); return 1;
    case H_BS_B5SETUP: gc_push(GC_B5SETUP, f->esp); boss5_setup(o); gc_pop(); return 1;
    case H_BS_B5NEW: f->r_eax = A(boss5_new(o)); return 1;
    case H_BS_B5DTOR: gc_push(GC_B5DTOR, f->esp); boss5_dtor(o); gc_pop(); return 1;
    case H_BS_B5DEL: gc_push(GC_B5DEL, f->esp); f->r_eax = A(boss5_delete((gobj *)o, (int32_t)f->a[0])); gc_pop(); return 1;
    case H_BS_B5TEXR: gc_push(GC_B5TEXR, f->esp); f->r_eax = (uint32_t)boss5_tex_reset(o); gc_pop(); return 1;
    case H_BS_B5CMD: gc_push(GC_B5CMD, f->esp); boss5_cmd(o, (const int32_t *)p0, f->a[1]); gc_pop(); return 1;
    default: return 0;
    }
}
