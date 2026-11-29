/* rh_gb7u.inc — GoBoss7 (Galba-Roa): the update 0x4831c0 and its helpers (src/gboss7.c): its ported callees with gates of their
 * own under the context a retail call gives them (callee entry = the caller's entry (or aligned base) − the depth at the call −
 * 4: tools/ida/spdelta.py), its refs bound to retail, its hooks' bodies (rows: rh_gb7u_rows.h). Included by rh_hooks.c after
 * rh_gboss.inc (bs_site / BS_FX / BS_DECAL / gc_push); contexts GC_GB7U .. GC_GB7U_END, bs_site counters 100..199:
 *   GC_B7UPD   0x4831c0: push ebp; and esp, ~0Fh; SEH; sub esp, 258h; the cookie; 3 pushes; the cookie — depths below the
 *              aligned base ((entry − 4) & ~15).
 *   GC_B7SHOT  0x481f50: sub esp, 24h; push esi (the update's 0x48447c / 0x48543e: depth 0x274 below its base).
 * The draw record's callback 0x482930 (gboss7s.c) and the ribbons' 0x4bb280 are stored as retail's VAs. */
#include "gboss7.h"
enum { GC_B7UPD = GC_GB7U, GC_B7SHOT };

BS_FX(b_b7_fx_death, 100, GC_B7UPD, ~15u, 0x2a4, "0x483ddc → 0x429a20")
BS_FX(b_b7_fx_fire, 101, GC_B7UPD, ~15u, 0x2a4, "0x4852d5 → 0x429a20")
BS_FX(b_b7_fx_burst, 102, GC_B7UPD, ~15u, 0x2a4, "0x485f7e → 0x429a20")
BS_FX(b_b7_fx_melt0, 103, GC_B7UPD, ~15u, 0x2a4, "0x4863e7 → 0x429a20")
BS_FX(b_b7_fx_melt1, 104, GC_B7UPD, ~15u, 0x2a4, "0x4864eb → 0x429a20")
BS_FX(b_b7_fx_melt2, 105, GC_B7UPD, ~15u, 0x2a4, "0x486558 → 0x429a20")
BS_FX(b_b7_fx_core, 106, GC_B7UPD, ~15u, 0x2a4, "0x486e5c → 0x429a20")
BS_DECAL(b_b7_decal, 107, GC_B7UPD, ~15u, 0x28c, "0x4879da → 0x431990")
static void b_b7_award(const pstats *s)
{ gc_push(GC_BAWARD, bs_site(108, GC_B7UPD, ~15u, 0x2a8, 1, "0x483dec → 0x46c9e0") - 4u - 4u); boss_award(s); gc_pop(); }
#define B7SHOT(name, k, kind, mask, depth, what)                                                                         \
    static void *name(struct gplayer *o, int32_t b, int32_t kd, float x, float y, float z, float dx, float dy, float dz,  \
                      float f10, float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17,       \
                      float f18, float f19, float f20, float f21, float f22)                                             \
    {                                                                                                                    \
        gc_push(GC_XN_PROJ, bs_site(k, kind, mask, depth, 22, what) - 88u - 4u);                                        \
        void *r = xx_projectile(o, b, kd, x, y, z, dx, dy, dz, f10, f11, f12, f13, f14, i15, i16, i17, f18, f19, f20, f21, f22); \
        gc_pop();                                                                                                        \
        return r;                                                                                                        \
    }
B7SHOT(b_b7_shot_breath, 109, GC_B7UPD, ~15u, 0x2cc, "0x484d53 → 0x4b1fd0")
B7SHOT(b_b7_shot_fire, 110, GC_B7UPD, ~15u, 0x2cc, "0x48523b → 0x4b1fd0")
B7SHOT(b_b7_shot_spit, 111, GC_B7SHOT, 0, 0x80, "0x482077 → 0x4b1fd0")
#undef B7SHOT
/* 0x48447c / 0x48543e → 0x481f50: the ported shot under its entry (thiscall, no arguments) */
static void b_b7_shot(bs7_boss *o, int k)
{
    gc_push(GC_B7SHOT, bs_site(112 + k, GC_B7UPD, ~15u, 0x274, 0, k ? "0x48543e → 0x481f50" : "0x48447c → 0x481f50") - 4u);
    boss7_shot(o);
    gc_pop();
}

#define B7P(f, va) g_bs7.f = (__typeof__(g_bs7.f))(uintptr_t)(va)
static void gb7u_bind(void)
{
    B7P(paused, 0x577d07u);
    B7P(whole, 0x578c01u);
    B7P(follow, 0x578c00u);
    B7P(players, 0x578a80u);
    B7P(hud, 0x567788u);
    B7P(ta_run, 0x579cf4u);
    B7P(won, 0x579ebcu);
    B7P(boss_on, 0x579c5cu);
    B7P(shake_amp, 0x579960u);
    B7P(shake_n, 0x579978u);
    B7P(sc_death, 0x5a1310u);
    B7P(sc_fire, 0x5a1304u);
    B7P(sc_guard, 0x5a131cu);
    B7P(eye, 0x5daa98u);
    B7P(draw_seq, 0x5e27b4u);
    B7P(up, 0x569a88u);
    B7P(fwd, 0x569aacu);
    B7P(identity, 0x569ae0u);
    B7P(draw_cb, 0x482930u);
    B7P(ribbon_cb, 0x4bb280u);
    g_bs7_calls = (bs7_calls){ b_b7_fx_death, b_b7_award, b_b7_shot_breath, b_b7_shot_fire, b_b7_fx_fire, b_b7_fx_burst,
                               { b_b7_fx_melt0, b_b7_fx_melt1, b_b7_fx_melt2, b_b7_fx_core }, b_b7_shot, b_b7_decal, b_b7_shot_spit };
}
#undef B7P

static float gb7_af(uint32_t b) { float x; memcpy(&x, &b, 4); return x; }
static void rep_gb7u(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
#define P(i) ((void *)(uintptr_t)a[i])
    switch (f->h->va) {
    case 0x4831c0u: gc_push(GC_B7UPD, f->esp); boss7_update(o); gc_pop(); break;
    case 0x482e50u: boss7_think(o); break;
    case 0x482c80u: boss7_leap(o); break;
    case 0x481f50u: gc_push(GC_B7SHOT, f->esp); boss7_shot(o); gc_pop(); break;
    case 0x482ab0u: boss7_near(o); break;
    case 0x481e50u: f->r_eax = A(boss7_melt(P(0), P(1), gb7_af(a[2]), gb7_af(a[3]), P(4), P(5))); break;
    case 0x481de0u: f->r_eax = A(boss7_hier(P(0), P(1), P(2))); break;
    case 0x481db0u: f->r_st0 = (double)boss7_fsin(gb7_af(a[0])); f->r_eax = f->eax; break;   /* EAX kept (a leaf: quirk) */
    case 0x481dc0u: f->r_st0 = (double)boss7_fcos(gb7_af(a[0])); f->r_eax = f->eax; break;
    case 0x4200d0u: f->r_eax = A(mat_rot_axis(P(0), P(1), gb7_af(a[2]))); break;
    default: rh_fatal("rep_gb7u: no row %08x", f->h->va);
    }
#undef P
}
