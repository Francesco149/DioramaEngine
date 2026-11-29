/* rh_gdevice.inc — included by rh_hooks.c after rh_gboot.inc: src/gdevice.c — the device's post-init 0x40ad10 and reset
 * 0x40ae30 with their callees (the renderer's buffers / targets, the cache's default-pool textures lost / restored, the
 * mirrors' targets lost, the mode switch + Reset, the screen scales, the swapped buttons, the viewport matrix) — entry hooks.
 * No retail call gates of its own: the OS calls through retail's IAT, D3D through rhost's proxies; the ported callees with
 * gates of their own (the texture loader 0x4de6e0, the re-hook 0x430270) find their context through CC_PARENT
 * (rh_gcache.inc) / g2_rehook_sp (rh_gmisc2.inc). Only 0x40ad10's half runs in the corpus (once a boot); the reset never. */
#include "gdevice.h"
#define IAT(T, va) (*(T *const *)(uintptr_t)(va))
static void gdevice_bind(void)
{
    gdevice_calls *c = &g_gdevice_calls;
    c->desktop = IAT(__typeof__(*c->desktop), 0x52b328u);
    c->desktop_rect = IAT(__typeof__(*c->desktop_rect), 0x52b324u);
    c->adjust = IAT(__typeof__(*c->adjust), 0x52b378u);
    c->style = IAT(__typeof__(*c->style), 0x52b320u);
    c->move = IAT(__typeof__(*c->move), 0x52b398u);
    c->swap_buttons = IAT(__typeof__(*c->swap_buttons), 0x52b2e0u);
    g_gdevice.windowed = (const uint8_t *)(uintptr_t)0x56ed8eu;
    g_gdevice.hwnd = (const HWND *)(uintptr_t)0x56eea4u;
    g_gdevice.cursor = (rcursor *)(uintptr_t)0x578c18u;
    g_gdevice.mirror_tex = (uint32_t *)(uintptr_t)0x5e6190u;   /* the reset hooks' (the rows: rh_dmisc.inc) */
}
#undef IAT
static long g_gdh[H_GD_LAST - H_GD_FIRST + 1];
static void rep_gd(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    g_gdh[f->h - &H[H_GD_FIRST]]++;
    switch (f->h - H) {
    case H_GD_POST_INIT: gc_push(GC_GD_POST, f->esp); f->r_eax = (uint32_t)gd_post_init(); gc_pop(); break;
    case H_GD_RESET: gc_push(GC_GD_RESET, f->esp); gd_reset(); gc_pop(); break;
    case H_GD_BUF_CREATE: f->r_eax = (uint32_t)rs_buffers_create(); break;
    case H_GD_BUF_RELEASE: rs_buffers_release(); break;
    case H_GD_TEX_RESTORE_ALL: gc_push(GC_GD_TEXALL, f->esp); rc_tex_restore_all(); gc_pop(); break;
    case H_GD_TEX_LOSE_ALL: rc_tex_lose_all(); break;
    case H_GD_TEX_RESTORE: gc_push(GC_GD_TEXRES, f->esp); f->r_eax = (uint32_t)rc_tex_restore(o); gc_pop(); break;
    case H_GD_TEX_LOSE: rc_tex_lose(o); break;
    case H_GD_TEX_LOST: tex_lost(); break;
    case H_GD_B1_LOST: boss1_tex_lost(o); break;
    case H_GD_B2_LOST: boss2_tex_lost(o); break;
    case H_GD_B3_LOST: boss3_tex_lost(o); break;
    case H_GD_B5_LOST: boss5_tex_lost(o); break;
    case H_GD_B7_LOST: boss7_tex_lost(o); break;
    case H_GD_XX_LOST: xx_tex_lost(o); break;
    case H_GD_MODE_SET: f->r_eax = (f->r_eax & ~0xffu) | eng_mode_set((uint8_t)a[0]); break;
    case H_GD_SWAP_BTN: f->r_eax = (f->r_eax & ~0xffu) | swap_btn_poll(); break;
    case H_GD_RD_RESET: f->r_eax = (uint32_t)rd_reset((uint8_t)a[0]); break;
    case H_GD_SCR_SCALES: rs_screen_scales(); break;
    case H_GD_VIEW_VP: f->r_eax = (uint32_t)view_vp_matrix(); break;
    default: break;
    }
}
static void gdevice_note(void)
{
    if (H[H_GD_FIRST].mode != 2) return;
    rh_log("hook-note gdevice: retail-entered:");
    for (int i = 0; i <= H_GD_LAST - H_GD_FIRST; i++) if (g_gdh[i]) rh_log(" %s %ld;", H[H_GD_FIRST + i].name, g_gdh[i]);
    rh_log("\n");
}
