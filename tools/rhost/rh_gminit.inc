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
        if (gm_atexit_thunk[k] == f->h->va) { g_gmax++; f->r_eax = (uint32_t)static_atexit_init(k); return; }
    rh_fatal("rep_gmax: %08x is no atexit thunk", f->h->va);
}
static void check_gmax(void)   /* each thunk's bytes: push fn; call 0x4fa514; pop ecx; retn */
{
    for (int k = 0; k < GM_ATEXIT_N; k++) {
        const uint32_t va = gm_atexit_thunk[k];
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
