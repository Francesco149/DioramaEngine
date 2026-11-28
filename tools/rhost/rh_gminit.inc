/* rh_gminit.inc — included by rh_hooks.c after rh_gpools.inc: src/gminit.c — the static channel objects' constructors the CRT's
 * dynamic initializers (0x529a00 … 0x529da0, run by _initterm before WinMain; rhost's hooks are in place by then) call: the
 * pause menu's panels, the shop's, the bitmap fonts, the archive VFS, the sound thread object, the EAX listener. Entry hooks
 * (thiscall, no arguments); the thunks themselves (their atexit registrations) stay retail. No retail gates. */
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
}
static void gminit_note(void)
{
    if (H[H_GM_FIRST].mode != 2) return;
    rh_log("hook-note static constructors:");
    for (int i = 0; i <= H_GM_LAST - H_GM_FIRST; i++) if (g_gmh[i]) rh_log(" %s %ld;", H[H_GM_FIRST + i].name, g_gmh[i]);
    rh_log("\n");
}
