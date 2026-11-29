/* rh_gb8u.inc — GoBoss8 (the Ark): the update 0x48ce10 and its helpers (src/gboss8.c): its retail call gates, the contexts
 * its ported callees with gates of their own need, its refs bound to retail, its hooks' bodies (rows: rh_gb8u_rows.h).
 * Included by rh_hooks.c after rh_gboss.inc (bs_site / bs_f / BS_FX / gate_call / gc_push); contexts GC_GB8U ..
 * GC_GB8U_END, bs_site counters 360..429. Depths: tools/ida/spdelta.py (no aligned frames):
 *   GC_B8UPD    0x48ce10: sub esp, 20h; 2 pushes (+ ebx, ebp later): the pose 0x48ce25 / the AI 0x48cfb7 (gates, 0x2c), the
 *               orb's death 0x48d145 and the core's 0x48d2fb (0x34, 1 argument), the beams / floor / beam (0x2c).
 *   GC_B8ORB    0x48a960: SEH, sub esp, 18h, 3 pushes, the cookie: effect 89 at 0x48aac0 (0x64).
 *   GC_B8CORE   0x48acc0: SEH, sub esp, 18h, 4 pushes, the cookie: effect 90 at 0x48adf5 (0x68).
 *   GC_B8BEAMS  0x48a1d0: boost 0x48a513 (0x84) / hurt 0x48a51f (0x90: boost's arguments still pushed).
 *   GC_B8FLOOR  0x48a570: number 0x48a6b4 (0x2c), boost 0x48a6c8 (0x24), stats 0x48a6dc (0x1c).
 *   GC_B8BEAM   0x48a720: boost 0x48a941 (0x70) / hurt 0x48a94d (0x7c). */
#include "gboss8.h"
enum { GC_B8UPD = GC_GB8U, GC_B8ORB, GC_B8CORE, GC_B8BEAMS, GC_B8FLOOR, GC_B8BEAM };

/* the update: the other sets' functions through gates (their rows land them on the ports) */
static void b_b8_pose(void *o) { gate_call(0x488b30u, bs_site(360, GC_B8UPD, 0, 0x2c, 0, "0x48ce25 → 0x488b30"), A(o), NULL, 0); }
static void b_b8_ai(void *o) { gate_call(0x48b190u, bs_site(361, GC_B8UPD, 0, 0x2c, 0, "0x48cfb7 → 0x48b190"), A(o), NULL, 0); }
/* its own helpers, under their entry contexts */
static void b_b8_orb_dead(void *o, uint32_t i)
{ gc_push(GC_B8ORB, bs_site(362, GC_B8UPD, 0, 0x34, 1, "0x48d145 → 0x48a960") - 4u - 4u); boss8_orb_dead(o, i); gc_pop(); }
static void b_b8_core_dead(void *o, uint32_t i)
{ gc_push(GC_B8CORE, bs_site(363, GC_B8UPD, 0, 0x34, 1, "0x48d2fb → 0x48acc0") - 4u - 4u); boss8_core_dead(o, i); gc_pop(); }
static void b_b8_beams(void *o) { gc_push(GC_B8BEAMS, bs_site(364, GC_B8UPD, 0, 0x2c, 0, "0x48d319 → 0x48a1d0") - 4u); boss8_beams(o); gc_pop(); }
static void b_b8_floor(void *o) { gc_push(GC_B8FLOOR, bs_site(365, GC_B8UPD, 0, 0x2c, 0, "0x48d331 → 0x48a570") - 4u); boss8_floor(o); gc_pop(); }
static void b_b8_beam(void *o) { gc_push(GC_B8BEAM, bs_site(366, GC_B8UPD, 0, 0x2c, 0, "0x48d344 → 0x48a720") - 4u); boss8_beam(o); gc_pop(); }
/* the effects */
BS_FX(b_b8_fx_orb, 367, GC_B8ORB, 0, 0x64, "0x48aac0 → 0x429a20")
BS_FX(b_b8_fx_core, 368, GC_B8CORE, 0, 0x68, "0x48adf5 → 0x429a20")
/* the ported damage calls with gates of their own */
#define B8_BOOST(name, k, kind, depth, what)                                                                            \
    static void name(float v, int32_t s) { gc_push(GC_BOOST, bs_site(k, kind, 0, depth, 2, what) - 8u - 4u); boost_add(v, s); gc_pop(); }
#define B8_HURT(name, k, kind, depth, what)                                                                             \
    static int32_t name(ghit_src *a, struct gplayer *t, gcoll_hit *h)                                                    \
    { gc_push(GC_PLHURT, bs_site(k, kind, 0, depth, 3, what) - 12u - 4u); const int32_t r = hurt_player(a, t, h); gc_pop(); return r; }
B8_BOOST(b_b8_boost_beams, 369, GC_B8BEAMS, 0x84, "0x48a513 → 0x44fea0")
B8_HURT(b_b8_hurt_beams, 370, GC_B8BEAMS, 0x90, "0x48a51f → 0x46e930")
B8_BOOST(b_b8_boost_beam, 371, GC_B8BEAM, 0x70, "0x48a941 → 0x44fea0")
B8_HURT(b_b8_hurt_beam, 372, GC_B8BEAM, 0x7c, "0x48a94d → 0x46e930")
B8_BOOST(b_b8_boost_floor, 374, GC_B8FLOOR, 0x24, "0x48a6c8 → 0x44fea0")
#undef B8_BOOST
#undef B8_HURT
static void b_b8_number_floor(int32_t v, const float *at, int32_t rgb)
{ gc_push(GC_DMG, bs_site(373, GC_B8FLOOR, 0, 0x2c, 3, "0x48a6b4 → 0x46cd10") - 12u - 4u); dmg_number(v, at, rgb); gc_pop(); }
static void b_b8_stats_floor(void) { gc_push(GC_PSUPD, bs_site(375, GC_B8FLOOR, 0, 0x1c, 0, "0x48a6dc → 0x42ecf0") - 4u); ps_update(); gc_pop(); }

#define B8P(f, va) g_bs8u.f = (__typeof__(g_bs8u.f))(uintptr_t)(va)
static void gb8u_bind(void)
{
    B8P(paused, 0x577d07u);
    B8P(whole, 0x578c01u);
    B8P(follow, 0x578c00u);
    B8P(players, 0x578a80u);
    B8P(hud, 0x567788u);
    B8P(boss_on, 0x579c5cu);
    B8P(ta_run, 0x579cf4u);
    B8P(intro_t, 0x579d2cu);
    B8P(sword, 0x579c48u);
    B8P(pl_hp, 0x579a6cu);
    B8P(ark_dead, 0x579ec8u);
    B8P(ps_dirty, 0x579ac0u);
    B8P(orb_fx, 0x5a132cu);
    B8P(light_once, 0x5a1cfcu);
    B8P(light_rec, 0x568010u);
    B8P(core_once, 0x5a1d10u);
    B8P(core_light, 0x5a1d00u);
    B8P(beam_angles, 0x532bf0u);
    B8P(draw_cb, 0x48af40u);
    g_bs8u_calls = (bs8u_calls){ b_b8_pose, b_b8_ai, b_b8_orb_dead, b_b8_core_dead, b_b8_beams, b_b8_floor, b_b8_beam,
                                 b_b8_fx_orb, b_b8_fx_core, b_b8_boost_beams, b_b8_hurt_beams, b_b8_boost_beam, b_b8_hurt_beam,
                                 b_b8_number_floor, b_b8_boost_floor, b_b8_stats_floor };
}
#undef B8P

static float b8_af(uint32_t b) { float x; memcpy(&x, &b, 4); return x; }
static void rep_gb8u(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    switch (f->h->va) {
    case 0x48ce10u: gc_push(GC_B8UPD, f->esp); boss8_update(o); gc_pop(); break;
    case 0x48a960u: gc_push(GC_B8ORB, f->esp); boss8_orb_dead(o, f->a[0]); gc_pop(); break;
    case 0x48acc0u: gc_push(GC_B8CORE, f->esp); boss8_core_dead(o, f->a[0]); gc_pop(); break;
    case 0x48a1d0u: gc_push(GC_B8BEAMS, f->esp); boss8_beams(o); gc_pop(); break;
    case 0x48a570u: gc_push(GC_B8FLOOR, f->esp); boss8_floor(o); gc_pop(); break;
    case 0x48a720u: gc_push(GC_B8BEAM, f->esp); boss8_beam(o); gc_pop(); break;
    case 0x487b00u: f->r_eax = A(boss8_spark((struct gplayer *)(uintptr_t)f->eax, b8_af(f->a[0]), f->a[1])); break;
    case 0x487bb0u: boss8_part_off(o, f->a[0]); break;
    default: rh_fatal("rep_gb8u: no row %08x", f->h->va);
    }
}
