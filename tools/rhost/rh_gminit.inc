/* rh_gminit.inc — included by rh_hooks.c after rh_gpools.inc: src/gminit.c — the static channel objects' constructors the CRT's
 * dynamic initializers (0x529a00 … 0x529da0, run by _initterm before WinMain; rhost's hooks are in place by then) call: the
 * pause menu's panels, the shop's, the bitmap fonts, the archive VFS, the sound thread object, the EAX listener. Entry hooks
 * (thiscall, no arguments); the five thunks that also register an atexit callback (0x529a00 0x529a20 0x529c30 0x529d60
 * 0x529da0) too — the callbacks handed over are retail's .text thunks (0x52a730 …: the CRT keeps the addresses), the CRT's
 * _atexit 0x4fa514 called directly. No retail gates. */
#include "gminit.h"
typedef void *(*gm_ctor_fn)(void *);
static const gm_ctor_fn GM_CTOR[] = {
    (gm_ctor_fn)rm_tabs_ctor,
    (gm_ctor_fn)rm_grid9_ctor,
    (gm_ctor_fn)rm_grid8_ctor,
    (gm_ctor_fn)rm_grid15_ctor,
    (gm_ctor_fn)rm_grid20_ctor,
    (gm_ctor_fn)rm_cgrid12_ctor,
    (gm_ctor_fn)rm_cgrid32_ctor,
    (gm_ctor_fn)rm_cgrid24_ctor,
    (gm_ctor_fn)rm_flags_ctor,
    (gm_ctor_fn)rm_saves_ctor,
    (gm_ctor_fn)rm_panel3a_ctor,
    (gm_ctor_fn)rm_panel3b_ctor,
    (gm_ctor_fn)rm_panel2_ctor,
    (gm_ctor_fn)rm_status_ctor,
    (gm_ctor_fn)rm_gauge_ctor,
    (gm_ctor_fn)rm_pair_ctor,
    (gm_ctor_fn)rm_infobar_ctor,
    (gm_ctor_fn)sh_upgrade_ctor,
    (gm_ctor_fn)sh_upanel_ctor,
    (gm_ctor_fn)sh_uresult_ctor,
    (gm_ctor_fn)sh_panel_ctor,
    (gm_ctor_fn)sh_cgrid12_ctor,
    (gm_ctor_fn)sh_cgrid4_ctor,
    (gm_ctor_fn)sh_panel2_ctor,
    (gm_ctor_fn)sh_list_ctor,
    (gm_ctor_fn)sh_qty_ctor,
    (gm_ctor_fn)rbmfont_ctor,
    (gm_ctor_fn)nnk_vfs_ctor,
    (gm_ctor_fn)gm_thread_ctor,
    (gm_ctor_fn)gm_eaxl_ctor,
};
static long g_gmh[sizeof GM_CTOR / sizeof GM_CTOR[0]];
static void rep_gm(hframe *f)
{
    const int k = (int)(f->h - &H[H_GM_FIRST]);
    g_gmh[k]++;
    f->r_eax = A(GM_CTOR[k]((void *)(uintptr_t)f->ecx));
}
static void gminit_bind(void)
{
    g_gminit.timer_font = (rbmfont *)(uintptr_t)0x57cba8u;
    g_gminit.menu_font = (rbmfont *)(uintptr_t)0x57d378u;
    g_gminit.vfs = (nnk_vfs *)(uintptr_t)0x5dac28u;
    g_gminit.thread = (gm_thread *)(uintptr_t)0x5dd6d8u;
    g_gminit.eaxl = (gm_eaxl *)(uintptr_t)0x5dd718u;
    g_gminit.vt_eaxl = (const void *)(uintptr_t)0x538c78u;
    g_gminit.exit_timer_font = (void (*)(void))(uintptr_t)0x52a730u;
    g_gminit.exit_menu_font = (void (*)(void))(uintptr_t)0x52a740u;
    g_gminit.exit_vfs = (void (*)(void))(uintptr_t)0x52a7a0u;
    g_gminit.exit_thread = (void (*)(void))(uintptr_t)0x52a830u;
    g_gminit.exit_eaxl = (void (*)(void))(uintptr_t)0x52a870u;
    int (*ax)(void (*)(void)) = (int (*)(void (*)(void)))(uintptr_t)0x4fa514u;
    g_gminit_calls.atexit_timer_font = g_gminit_calls.atexit_menu_font = g_gminit_calls.atexit_vfs = ax;
    g_gminit_calls.atexit_thread = g_gminit_calls.atexit_eaxl = ax;
    g_gminit_calls.atexit_only = ax;
    static const uint32_t fns[GM_ATEXIT_N] = {
        0x529ed0u,
        0x529f20u,
        0x529f70u,
        0x529fc0u,
        0x52a010u,
        0x52a060u,
        0x52a0b0u,
        0x52a100u,
        0x52a150u,
        0x52a1a0u,
        0x52a1f0u,
        0x52a240u,
        0x52a290u,
        0x52a2e0u,
        0x52a330u,
        0x52a380u,
        0x52a3d0u,
        0x52a420u,
        0x52a470u,
        0x52a4c0u,
        0x52a510u,
        0x52a560u,
        0x52a5b0u,
        0x52a600u,
        0x52a650u,
        0x52a6c0u,
        0x52a6d0u,
        0x52a6e0u,
        0x52a780u,
        0x52a8c0u,
        0x52a8d0u,
        0x52a8e0u,
        0x52a8f0u,
        0x52a900u,
        0x52a910u,
        0x52a920u,
        0x52a930u,
        0x52a940u,
        0x52a950u,
        0x52a880u,
        0x52a890u };
    for (int k = 0; k < GM_ATEXIT_N; k++) gm_atexit_fns[k] = (void (*)(void))(uintptr_t)fns[k];
    for (int k = 0; k < GM_CTOR_N; k++) gm_ctor_obj[k] = (void *)(uintptr_t)gm_ctor_thunks[k].obj;
}
static long g_gmsh[5];
static void rep_gms(hframe *f)
{
    switch (f->h->va) {
    case 0x529a00u: g_gmsh[0]++; f->r_eax = (uint32_t)timer_font_static_init(); break;
    case 0x529a20u: g_gmsh[1]++; f->r_eax = (uint32_t)menu_font_static_init(); break;
    case 0x529c30u: g_gmsh[2]++; f->r_eax = (uint32_t)vfs_static_init(); break;
    case 0x529d60u: g_gmsh[3]++; f->r_eax = (uint32_t)thread_static_init(); break;
    case 0x529da0u: g_gmsh[4]++; f->r_eax = (uint32_t)eaxl_static_init(); break;
    default: rh_fatal("rep_gms: no port for %08x", f->h->va);
    }
}
static void gminit_note(void)
{
    if (H[H_GM_FIRST].mode != 2) return;
    rh_log("hook-note static constructors:");
    for (int i = 0; i <= H_GM_LAST - H_GM_FIRST; i++) if (g_gmh[i]) rh_log(" %s %ld;", H[H_GM_FIRST + i].name, g_gmh[i]);
    rh_log(" thunks %ld %ld %ld %ld %ld;", g_gmsh[0], g_gmsh[1], g_gmsh[2], g_gmsh[3], g_gmsh[4]);
    rh_log("\n");
}

/* the 41 atexit-only thunks (one row each, one name: static_atexit) */
static long g_gmax;
static void rep_gmax(hframe *f)
{
    for (uint32_t k = 0; k < GM_ATEXIT_N; k++)
        if (gm_atexit_thunk_va(k) == f->h->va) { g_gmax++; f->r_eax = (uint32_t)static_atexit_init(k); return; }
    rh_fatal("rep_gmax: %08x is no atexit thunk", f->h->va);
}
static void check_gmax(void)   /* each thunk's bytes: push fn; call 0x4fa514; pop ecx; retn */
{
    for (int k = 0; k < GM_ATEXIT_N; k++) {
        const uint32_t va = gm_atexit_thunk_va(k);
        if (G8(va) != 0x68 || G32(va + 1) != (uint32_t)(uintptr_t)gm_atexit_fns[k] || G8(va + 5) != 0xE8 || va + 10u + G32(va + 6) != 0x4fa514u
            || G8(va + 10) != 0x59 || G8(va + 11) != 0xC3)
            rh_fatal("port table: the atexit thunk %08x is not `push %08x; call _atexit`", va, (uint32_t)(uintptr_t)gm_atexit_fns[k]);
    }
}

/* the 26 ctor-only thunks (`mov ecx, obj; jmp ctor`: one row each, one name: static_ctor) */
static const uint32_t GM_CTOR_VA[GM_CTOR_N] = { 0x41e5e0u, 0x4145f0u, 0x415260u, 0x4160b0u, 0x412d00u, 0x4138c0u, 0x417a90u, 0x419280u, 0x410be0u, 0x41d2a0u, 0x40f6d0u, 0x40ffb0u, 0x40eec0u, 0x41b430u, 0x416a50u, 0x4245d0u, 0x4245d0u, 0x40e1b0u, 0x40d5c0u, 0x40c3d0u, 0x424490u, 0x422880u, 0x423310u, 0x421130u, 0x421aa0u, 0x4202d0u };
static long g_gmct;
static void rep_gmct(hframe *f)
{
    for (uint32_t k = 0; k < GM_CTOR_N; k++)
        if (gm_ctor_thunks[k].va == f->h->va) { g_gmct++; f->r_eax = A(static_ctor_init(k)); return; }
    rh_fatal("rep_gmct: %08x is no ctor thunk", f->h->va);
}
static void check_gmct(void)   /* each thunk's bytes: mov ecx, obj; jmp ctor */
{
    for (int k = 0; k < GM_CTOR_N; k++) {
        const uint32_t va = gm_ctor_thunks[k].va;
        if (G8(va) != 0xB9 || G32(va + 1) != gm_ctor_thunks[k].obj || G8(va + 5) != 0xE9 || va + 10u + G32(va + 6) != GM_CTOR_VA[k])
            rh_fatal("port table: the ctor thunk %08x is not `mov ecx, %08x; jmp %08x`", va, gm_ctor_thunks[k].obj, GM_CTOR_VA[k]);
    }
}

/* ---- the CRT's other game initializers (src/gminit.c gi_*, standalone step 4: the `__xc` slots _initterm's gate
 * 0x4f6cdd enters) + the element constructors they hand the eh vector constructor iterator and the Item56 vector's chain.
 * Entry hooks; no gates: the CRT's _atexit / operator new / the iterator are the ports' (crt_*.c), the constructors
 * handed over retail's VAs (the iterator lands on their rows), InitializeCriticalSection retail's IAT slot. */
#include "crt_core.h"
static const struct { const char *name; uint32_t va; uint8_t pops; } GI2[] = {
    { "gi_item56", 0x5296d0u, 0 }, { "gi_credits", 0x529720u, 0 }, { "gi_chan_text", 0x529760u, 0 },
    { "gi_hit_pools", 0x529900u, 0 }, { "gi_cursor", 0x529930u, 0 }, { "gi_ani", 0x529970u, 0 }, { "gi_aso", 0x5299a0u, 0 },
    { "gi_items52", 0x5299d0u, 0 }, { "gi_menu_text", 0x529a40u, 0 }, { "gi_panel_5b4478", 0x529b40u, 0 },
    { "gi_top_chan", 0x529b60u, 0 }, { "gi_zero6", 0x529c50u, 0 }, { "gi_list_a", 0x529c80u, 0 }, { "gi_list_b", 0x529cf0u, 0 },
    { "gi_sound_lock", 0x529d80u, 0 }, { "gi_trilists", 0x529e80u, 0 }, { "gi_rng", 0x529eb0u, 0 },
    { "ani_file_ctor", 0x4010a0u, 0 }, { "hit_pool_ctor", 0x432cd0u, 0 }, { "aso_ent_ctor", 0x445610u, 0 },
    { "item52_ctor", 0x445650u, 0 }, { "trilist_ctor", 0x4d8ec0u, 0 },
    { "item56_aux_ctor", 0x409250u, 4 }, { "item56_vecval_ctor", 0x4095c0u, 4 }, { "item56_vec_ctor", 0x409f00u, 0 },
};
#define GI2_N ((int)(sizeof GI2 / sizeof GI2[0]))
static long g_gi2[32];
static void rep_gi2(hframe *f)
{
    void *t = (void *)(uintptr_t)f->ecx;
    int k = (int)(f->h - &H[H_GI2_FIRST]);
    g_gi2[k]++;
    switch (f->h->va) {
    case 0x5296d0u: f->r_eax = (uint32_t)gi_item56(); break;
    case 0x529720u: f->r_eax = A(gi_credits()); break;
    case 0x529760u: f->r_eax = (uint32_t)gi_chan_text(); break;
    case 0x529900u: f->r_eax = (uint32_t)gi_hit_pools(); break;
    case 0x529930u: f->r_eax = A(gi_cursor()); break;
    case 0x529970u: f->r_eax = (uint32_t)gi_ani(); break;
    case 0x5299a0u: f->r_eax = (uint32_t)gi_aso(); break;
    case 0x5299d0u: f->r_eax = (uint32_t)gi_items52(); break;
    case 0x529a40u: f->r_eax = (uint32_t)gi_menu_text(); break;
    case 0x529b40u: f->r_eax = A(gi_panel_5b4478()); break;
    case 0x529b60u: f->r_eax = A(gi_top_chan()); break;
    case 0x529c50u: f->r_eax = (uint32_t)gi_zero6(); break;
    case 0x529c80u: f->r_eax = (uint32_t)gi_list_a(); break;
    case 0x529cf0u: f->r_eax = (uint32_t)gi_list_b(); break;
    case 0x529d80u: f->r_eax = (uint32_t)gi_sound_lock(); break;
    case 0x529e80u: f->r_eax = (uint32_t)gi_trilists(); break;
    case 0x529eb0u: gi_rng(); f->r_eax = 0; break;
    case 0x4010a0u: f->r_eax = A(ani_file_ctor(t)); break;
    case 0x432cd0u: f->r_eax = A(hit_pool_ctor(t)); break;
    case 0x445610u: f->r_eax = A(aso_ent_ctor(t)); break;
    case 0x445650u: f->r_eax = A(item52_ctor(t)); break;
    case 0x4d8ec0u: f->r_eax = A(trilist_ctor(t)); break;
    case 0x409250u: f->r_eax = A(item56_aux_ctor(t, f->a[0])); break;
    case 0x4095c0u: f->r_eax = A(item56_vecval_ctor(t, f->a[0])); break;
    case 0x409f00u: f->r_eax = A(item56_vec_ctor(t)); break;
    default: rh_fatal("rep_gi2: no port for %08x", f->h->va);
    }
}
static int gi2_atexit(void (*fn)(void)) { return crt_atexit((uint32_t)(uintptr_t)fn); }
static void __attribute__((stdcall)) gi2_vec_ctor(void *p, uint32_t size, int32_t n, gm_member_fn ctor, gm_member_fn dtor)
{
    crt_vec_ctor((uint8_t *)p, size, n, (crt_member_fn)ctor, (crt_member_fn)dtor);
}
#define GV(T, va) ((T)(uintptr_t)(va))
static void gminit2_bind(void)
{
    gminit2_refs *r = &g_gminit2;
    r->item56_vec = GV(uint8_t *, 0x56eeb0u);
    r->credits = GV(uint8_t *, 0x56ef20u);
    r->chan_text = GV(struct rtext *, 0x573468u);
    r->hit_pools = GV(uint8_t *, 0x573548u);
    r->cursor = GV(struct rcursor *, 0x578c18u);
    r->ani_tab = GV(uint8_t *, 0x57a1d8u);
    r->aso_tab = GV(uint8_t *, 0x57bfb8u);
    r->items52 = GV(uint8_t *, 0x57ca08u);
    r->menu_text = GV(struct rtext *, 0x57db48u);
    r->panel_5b4478 = GV(uint8_t *, 0x5b4478u);
    r->top_chan = GV(uint8_t *, 0x5b51a0u);
    r->zero6 = GV(uint32_t *, 0x5dae98u);
    r->list_a = GV(uint32_t *, 0x5db0e0u);
    r->list_b = GV(uint32_t *, 0x5db0f8u);
    r->sound_lock = GV(void *, 0x5dd6ecu);
    r->trilists = GV(uint8_t *, 0x5e6130u);
    r->rng = GV(struct crandom *, 0x5e6520u);
    r->rng_seed = GV(const uint32_t *, 0x53538cu);
    r->hp_ctor = GV(gm_member_fn, 0x432cd0u); r->hp_dtor = GV(gm_member_fn, 0x434550u);
    r->ani_ctor = GV(gm_member_fn, 0x4010a0u); r->ani_dtor = GV(gm_member_fn, 0x445630u);
    r->aso_ctor = GV(gm_member_fn, 0x445610u); r->aso_dtor = GV(gm_member_fn, 0x445d40u);
    r->it52_ctor = GV(gm_member_fn, 0x445650u); r->it52_dtor = GV(gm_member_fn, 0x445670u);
    r->tl_ctor = GV(gm_member_fn, 0x4d8ec0u); r->tl_dtor = GV(gm_member_fn, 0x4f12b0u);
    typedef void (*xf)(void);
    r->exit_item56 = GV(xf, 0x529ec0u);
    r->exit_chan_text = GV(xf, 0x529f10u);
    r->exit_hit_pools = GV(xf, 0x52a6a0u);
    r->exit_ani = GV(xf, 0x52a6f0u);
    r->exit_aso = GV(xf, 0x52a750u);
    r->exit_items52 = GV(xf, 0x52a710u);
    r->exit_menu_text = GV(xf, 0x52a770u);
    r->exit_list_a = GV(xf, 0x52a7b0u);
    r->exit_list_b = GV(xf, 0x52a7f0u);
    r->exit_lock = GV(xf, 0x52a840u);
    r->exit_trilists = GV(xf, 0x52a8a0u);
    g_gminit2_calls = (gminit2_calls){ gi2_atexit, crt_new, gi2_vec_ctor,
                                       *(void (__attribute__((stdcall)) *const *)(void *))(uintptr_t)0x52b0f4u };
}
#undef GV
static void gminit2_note(void)
{
    if (H[H_GI2_FIRST].mode != 2) return;
    rh_log("hook-note static initializers 2:");
    for (int i = 0; i < GI2_N; i++) if (g_gi2[i]) rh_log(" %s %ld;", GI2[i].name, g_gi2[i]);
    rh_log("\n");
}
