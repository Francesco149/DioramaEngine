/* rh_dmisc.inc — included by rh_hooks.c after rh_gquit.inc (before rh_gscript_vm.inc): the "draws-misc" ports — entry hooks
 * (replace only) for
 *   - the mirror re-hooks 0x46f650 / 0x472a40 / 0x475650 / 0x482090 / 0x4a4550 (src/gdevice.c; 0x430270's gates land on them:
 *     rh_gmisc2.inc b_g2_tex*), their mirror_target 0x4b9e00 the port's own (hooked: rep_gr) — no gates;
 *   - the map transition's tint 0x442af0 (src/rfx.c transition_draw) and the FPS readout 0x437440 (src/rhud.c fps_draw): draw
 *     records whose callback stays retail's VA (gfade / gupdate refs) — no gates;
 *   - ys6_win.ini's path 0x406890 (0x40bda0, unported, calls it) and GoScript funcid 278's ini mark 0x42e600 (src/gscrini.c;
 *     the interpreter's call b_svm_42e600 pushes its context). Their port → port edges (0x4c72b0 GC_USP, the CIniFile members
 *     GC_GI_FIRST + GI_*) through g_gscrini_calls.enter / leave, as rh_gquit.inc's; GetUserNameA through retail's IAT. */
#include "gscrini.h"
#define GC_DM_BASE 0x52000u               /* this package's own context kinds (outside rh_hooks.c's GC_ enum) */
static const uint32_t DM_GC[GSI_K_N - GSI_K_OWN_N] = {
    [GSI_K_USP - GSI_K_OWN_N] = GC_USP,
    [GSI_K_GI_INIT - GSI_K_OWN_N] = GC_GI_FIRST + GI_INIT, [GSI_K_GI_LOAD - GSI_K_OWN_N] = GC_GI_FIRST + GI_LOAD,
    [GSI_K_GI_SELECT - GSI_K_OWN_N] = GC_GI_FIRST + GI_SELECT, [GSI_K_GI_SINT - GSI_K_OWN_N] = GC_GI_FIRST + GI_SINT,
    [GSI_K_GI_SAVE - GSI_K_OWN_N] = GC_GI_FIRST + GI_SAVE, [GSI_K_GI_FREE - GSI_K_OWN_N] = GC_GI_FIRST + GI_FREE,
};
static long g_dmh[H_DM_SUKUMIZU - H_DM_B1_RESET + 1], g_dme[GSI_K_N];
static void b_dm_enter(int k, uint32_t depth)
{
    const uint32_t t = g_gc_n ? g_gc_kind[g_gc_n - 1] : 0;
    if (t < GC_DM_BASE || t >= GC_DM_BASE + GSI_K_OWN_N)
        rh_fatal("gscrini: an edge to %d outside the package (context %d)", k, g_gc_n ? (int)t : -1);
    g_dme[k]++;
    gc_push(k < GSI_K_OWN_N ? (int)(GC_DM_BASE + (uint32_t)k) : (int)DM_GC[k - GSI_K_OWN_N], g_gc_esp[g_gc_n - 1] - depth - 4u);
    g_gi_ax[g_gc_n - 1] = 0;
}
static void b_dm_leave(void) { gc_pop(); }
static void dmisc_bind(void)
{
    g_gscrini_calls.enter = b_dm_enter;
    g_gscrini_calls.leave = b_dm_leave;
    g_gscrini_calls.user = *(__typeof__(g_gscrini_calls.user) const *)(uintptr_t)0x52b020u;   /* [0x52b020] GetUserNameA */
}
static void rep_dm(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    g_dmh[f->h - &H[H_DM_B1_RESET]]++;
    switch (f->h - H) {
    case H_DM_B1_RESET: f->r_eax = (uint32_t)boss1_tex_reset(o); break;
    case H_DM_B2_RESET: f->r_eax = (uint32_t)boss2_tex_reset(o); break;
    case H_DM_B3_RESET: f->r_eax = (uint32_t)boss3_tex_reset(o); break;
    case H_DM_B8_RESET: f->r_eax = (uint32_t)boss8_tex_reset(o); break;
    case H_DM_XX_RESET: f->r_eax = (uint32_t)xx_tex_reset(o); break;
    case H_DM_TRANS_DRAW: transition_draw((drawrec *)(uintptr_t)a[0], (rflash *)(uintptr_t)a[1]); break;
    case H_DM_FPS_DRAW: fps_draw((void *)(uintptr_t)a[0], a[1]); break;
    case H_DM_INI_PATH:
        gc_push((int)(GC_DM_BASE + GSI_K_PATH), f->esp);
        f->r_eax = (uint32_t)(uintptr_t)ini_user_path((char *)(uintptr_t)a[0]);
        gc_pop();
        break;
    case H_DM_SUKUMIZU: gc_push((int)(GC_DM_BASE + GSI_K_SUKU), f->esp); ini_sukumizu(); gc_pop(); break;
    default: break;
    }
}
static void dmisc_note(void)
{
    int on = 0;
    for (int i = H_DM_B1_RESET; i <= H_DM_SUKUMIZU; i++) on |= H[i].mode == 2;
    if (!on) return;
    rh_log("hook-note dmisc: retail-entered:");
    for (int i = 0; i <= H_DM_SUKUMIZU - H_DM_B1_RESET; i++) if (g_dmh[i]) rh_log(" %s %ld;", H[H_DM_B1_RESET + i].name, g_dmh[i]);
    rh_log(" edges:");
    for (int i = 0; i < GSI_K_N; i++) if (g_dme[i]) rh_log(" [%d] %ld;", i, g_dme[i]);
    rh_log("\n");
}
