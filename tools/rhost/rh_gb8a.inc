/* rh_gb8a.inc — GoBoss8 (the Ark): the parts' AI 0x48b190 (src/gboss8a.c): its refs bound to retail, the contexts its ported
 * callees with retail call gates of their own need, its hooks' bodies (rows: rh_gb8a_rows.h). Included by rh_hooks.c after
 * rh_gboss.inc (bs_site / bs_f / BS_FX / gc_push); contexts GC_GB8A .. GC_GB8A_END, bs_site counters 250..319.
 *   GC_B8AI 0x48b190: push −1; push SEH; push fs:0; sub esp, 160h; 4 pushes; the cookie — the body at entry − 0x180.
 * Its callees with gates (callee entry = the AI's entry − the depth at the call − 4: tools/ida/spdelta.py): the effect
 * spawner 0x429a20 (fx_spawn_at; depth 0x1b0, 7 sites), the projectile 0x4b1fd0 (GC_XN_PROJ; 0x1d8, 2), the music 0x43df10
 * (GC_BGM; 0x190), the script start 0x43e070 (GC_SSTART; 0x1a4). The rest (0x446af0, 0x4432a0 / 0x4432f0, 0x4283c0,
 * 0x41f810, 0x4039a0, 0x403680 + 0x4a12e0, 0x4a1ec0, 0x4d3dc0, 0x429050) ported without gates: called directly. */
#include "gboss8a.h"
enum { GC_B8AI = GC_GB8A };
BS_FX(b_b8a_fx94, 250, GC_B8AI, 0, 0x1b0, "0x48b417 → 0x429a20")
BS_FX(b_b8a_fx102, 251, GC_B8AI, 0, 0x1b0, "0x48b5fd → 0x429a20")
BS_FX(b_b8a_fx181, 252, GC_B8AI, 0, 0x1b0, "0x48b751 → 0x429a20")
BS_FX(b_b8a_fx202, 253, GC_B8AI, 0, 0x1b0, "0x48bed5 → 0x429a20")
BS_FX(b_b8a_fx203, 254, GC_B8AI, 0, 0x1b0, "0x48c59c → 0x429a20")
BS_FX(b_b8a_fx93, 255, GC_B8AI, 0, 0x1b0, "0x48c9c2 → 0x429a20")
BS_FX(b_b8a_fx_ring, 256, GC_B8AI, 0, 0x1b0, "0x48cb3f → 0x429a20")
#define B8A_SHOT(name, k, what)                                                                                          \
    static void *name(struct gplayer *o, int32_t b, int32_t kd, float x, float y, float z, float dx, float dy, float dz,  \
                      float f10, float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17,       \
                      float f18, float f19, float f20, float f21, float f22)                                             \
    {                                                                                                                    \
        gc_push(GC_XN_PROJ, bs_site(k, GC_B8AI, 0, 0x1d8, 22, what) - 88u - 4u);                                         \
        void *r = xx_projectile(o, b, kd, x, y, z, dx, dy, dz, f10, f11, f12, f13, f14, i15, i16, i17, f18, f19, f20, f21, f22); \
        gc_pop();                                                                                                        \
        return r;                                                                                                        \
    }
B8A_SHOT(b_b8a_shot7, 257, "0x48c048 → 0x4b1fd0")
B8A_SHOT(b_b8a_shot11, 258, "0x48c6e3 → 0x4b1fd0")
#undef B8A_SHOT
static void b_b8a_bgm(int32_t id, int32_t a)
{ gc_push(GC_BGM, bs_site(259, GC_B8AI, 0, 0x190, 2, "0x48ccd6 → 0x43df10") - 8u - 4u); bgm_play(id, a); gc_pop(); }
static void *b_b8a_script(const char *n, int32_t q, int32_t a, int32_t b, int32_t r)
{
    gc_push(GC_SSTART, bs_site(260, GC_B8AI, 0, 0x1a4, 5, "0x48cce8 → 0x43e070") - 20u - 4u);
    void *v = script_start(n, q, a, b, r);
    gc_pop();
    return v;
}

#define B8AP(f, va) g_bs8a.f = (__typeof__(g_bs8a.f))(uintptr_t)(va)
static void gb8a_bind(void)
{
    B8AP(players, 0x578a80u);
    B8AP(difficulty, 0x579c2cu);
    B8AP(flag256, 0x579ec8u);
    B8AP(ta_on, 0x579cf0u);
    B8AP(ta_run, 0x579cf4u);
    B8AP(frame, 0x5a1be0u);
    B8AP(fx102, 0x5a1340u);
    B8AP(fx181, 0x5a133cu);
    B8AP(light_fx, 0x5a1348u);
    B8AP(ring_fx, 0x5a13c0u);
    B8AP(light_frames, 0x5a1460u);
    B8AP(guard, 0x5a1d20u);
    B8AP(at181, 0x5a1d14u);
    B8AP(light_rec, 0x568060u);
    g_bs8a_calls = (bs8a_calls){ b_b8a_fx94, b_b8a_fx102, b_b8a_fx181, b_b8a_fx202, b_b8a_fx203, b_b8a_fx93, b_b8a_fx_ring,
                                 b_b8a_shot7, b_b8a_shot11, b_b8a_bgm, b_b8a_script };
}
#undef B8AP

static float b8a_af(uint32_t b) { float x; memcpy(&x, &b, 4); return x; }
static void rep_gb8a(hframe *f)
{
    switch (f->h->va) {
    case 0x48b190u: gc_push(GC_B8AI, f->esp); boss8a_ai((void *)(uintptr_t)f->ecx); gc_pop(); break;
    case 0x429240u: {   /* EAX: the drawn difference, as retail leaves it */
        int32_t v;
        f->r_st0 = (double)boss8a_rand_sym_v(b8a_af(f->a[0]), &v);
        f->r_eax = (uint32_t)v;
        break;
    }
    /* the thunks touch no register: EAX stays the caller's (0x488b30 keeps a part's pointer in it across 0x489c2d) */
    case 0x487aa0u: f->r_st0 = (double)boss8a_fsin(b8a_af(f->a[0])); f->r_eax = f->eax; break;
    case 0x487ab0u: f->r_st0 = (double)boss8a_fcos(b8a_af(f->a[0])); f->r_eax = f->eax; break;
    default: rh_fatal("rep_gb8a: no row %08x", f->h->va);
    }
}
