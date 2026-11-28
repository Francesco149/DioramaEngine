/* rh_gwndproc.inc — included by rh_hooks.c after rh_gpath.inc: src/gwndproc.c — the window procedure 0x408820 (the OS calls
 * it: rhost's filter_proc hands it what it does not answer itself), the activation 0x408720, the pause 0x4cfb70, the
 * numpad fix 0x407690, the reset request 0x40ae20, the input slot's cursor clear 0x407930 — entry hooks. Win32 through
 * retail's IAT, the device's ShowCursor through rhost's proxy. Gates (tools/ida/spdelta.py depths, the arguments in them):
 *   GC_WNDPROC 0x408820 (sub esp 44h, cookie, 3 pushes): 0x4089d0 → 0x430410 the screenshot at − 0x50 (1); its port
 *              calls 0x408720 directly at 0x40889a (depth 0x50, 1: GC_SETACT = its entry − 0x54).
 *   GC_SETACT  0x408720: 0x408742 → 0x4cfb70(0) at − 0x20 (1), 0x4087f4 → 0x4cfc60 / 0x4087f9 → 0x40ae30 at − 0x14,
 *              0x408805 → 0x4cfb70(1) at − 0x18 (1) — the ported callees through their entry hooks.
 *   GC_APAUSE  0x4cfb70 (no frame): 0x4cfb76 → 0x4d4a60 (unported) at − 8 (1).
 * A procedure entered off retail's stack (the OS calling it under a port frame on the hook stack): its gates run below the
 * live frames instead (no emulated ESP — nothing retail left there to read). */
#include "gwndproc.h"
static long g_wpg[8];
static uint32_t wp_sp(int k, int kind, uint32_t depth, uint32_t n, const char *what)
{
    uint32_t e = 0;
    const int top = g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1;
    if (top == kind) e = g_gc_esp[g_gc_n - 1];
    else if (kind == GC_SETACT && top == GC_WNDPROC) e = g_gc_esp[g_gc_n - 1] - 0x50u - 4u;   /* 0x40889a */
    else rh_fatal("gates: %s outside its function (context %d, want %d)", what, top, kind);
    g_wpg[k]++;
    if (e < RETAIL_STACK_LO) { uint32_t here; __asm__ volatile("mov %%esp, %0" : "=r"(here)); return ((here - 0x1000u) & ~15u) + 4u * n; }
    return e - depth + 4u * n;
}
static int32_t b_wp_shot(HWND h) { const uint32_t a[1] = { A(h) }; return (int32_t)gate_call(0x430410u, wp_sp(0, GC_WNDPROC, 0x50, 1, "0x4089d0 → 0x430410"), 0, a, 1); }
static void b_wp_pause_off(uint8_t on) { const uint32_t a[1] = { on }; gate_call(0x4cfb70u, wp_sp(1, GC_SETACT, 0x20, 1, "0x408742 → 0x4cfb70"), 0, a, 1); }
static void b_wp_mem_trim(void) { gate_call(0x4cfc60u, wp_sp(2, GC_SETACT, 0x14, 0, "0x4087f4 → 0x4cfc60"), 0, NULL, 0); }
static void b_wp_dev_reset(void) { gate_call(0x40ae30u, wp_sp(3, GC_SETACT, 0x14, 0, "0x4087f9 → 0x40ae30"), 0, NULL, 0); }
static void b_wp_pause_on(uint8_t on) { const uint32_t a[1] = { on }; gate_call(0x4cfb70u, wp_sp(4, GC_SETACT, 0x18, 1, "0x408805 → 0x4cfb70"), 0, a, 1); }
static void b_wp_snd_pause(uint8_t on) { const uint32_t a[1] = { on }; gate_call(0x4d4a60u, wp_sp(5, GC_APAUSE, 0x8, 1, "0x4cfb76 → 0x4d4a60"), 0, a, 1); }
#define IAT(T, va) (*(T *const *)(uintptr_t)(va))
static void gwndproc_bind(void)
{
    gwndproc_calls *c = &g_gwndproc_calls;
    c->show = IAT(__typeof__(*c->show), 0x52b338u);
    c->quit = IAT(__typeof__(*c->quit), 0x52b334u);
    c->origin = window_origin;                            /* ported (hooked: no gates) */
    c->paint_begin = IAT(__typeof__(*c->paint_begin), 0x52b340u);
    c->paint_end = IAT(__typeof__(*c->paint_end), 0x52b33cu);
    c->cursor_set = IAT(__typeof__(*c->cursor_set), 0x52b348u);
    c->cursor_show = IAT(__typeof__(*c->cursor_show), 0x52b34cu);
    c->def = IAT(__typeof__(*c->def), 0x52b344u);
    c->msgbox = IAT(__typeof__(*c->msgbox), 0x52b308u);
    c->focus = IAT(__typeof__(*c->focus), 0x52b330u);
    c->shot = b_wp_shot;
    c->pause_off = b_wp_pause_off; c->pause_on = b_wp_pause_on; c->mem_trim = b_wp_mem_trim; c->dev_reset = b_wp_dev_reset;
    c->process = IAT(__typeof__(*c->process), 0x52b230u);
    c->ws_set = IAT(__typeof__(*c->ws_set), 0x52b21cu);
    c->style_get = IAT(__typeof__(*c->style_get), 0x52b32cu);
    c->desktop = IAT(__typeof__(*c->desktop), 0x52b328u);
    c->rect = IAT(__typeof__(*c->rect), 0x52b324u);
    c->style_set = IAT(__typeof__(*c->style_set), 0x52b320u);
    c->snd_pause = b_wp_snd_pause;
    c->key_async = IAT(__typeof__(*c->key_async), 0x52b30cu);
    c->key_state = IAT(__typeof__(*c->key_state), 0x52b318u);
    c->key_map = IAT(__typeof__(*c->key_map), 0x52b314u);
    c->key_event = IAT(__typeof__(*c->key_event), 0x52b310u);
    gwndproc_refs *r = &g_gwndproc;
    r->active = (uint8_t *)(uintptr_t)0x557817u; r->windowed = (uint8_t *)(uintptr_t)0x56ed8eu;
    r->pump_flags = (uint32_t *)(uintptr_t)0x56eea8u; r->wheel = (int32_t *)(uintptr_t)0x5db220u;
    r->lang = (const int32_t *)(uintptr_t)0x55783cu;
    r->exit_en = (const char *)(uintptr_t)0x52cc94u; r->exit_jp = (const char *)(uintptr_t)0x52cc84u; r->caption = (const char *)(uintptr_t)0x52c958u;
    r->dev = (IDirect3DDevice9 *const *)(uintptr_t)0x5da320u; r->os_index = (const uint32_t *)(uintptr_t)0x5dac1cu;
    r->ws = (const uint32_t *)(uintptr_t)0x52cc74u; r->iter = (uint32_t *)(uintptr_t)0x56ee98u; r->hwnd = (const HWND *)(uintptr_t)0x56eea4u;
    r->bb = (const uint32_t *)(uintptr_t)0x5da4e0u; r->numpad_f1 = (uint8_t *)(uintptr_t)0x5676aeu; r->reset_req = (uint32_t *)(uintptr_t)0x5e651cu;
    r->in_idx = (const int32_t *)(uintptr_t)0x5db224u; r->in_slots = (uint8_t *)(uintptr_t)0x5db228u;
}
#undef IAT
static long g_wph[6];
static void rep_gwndproc(hframe *f)
{
    const uint32_t *a = f->a;
    switch (f->h->va) {
    case 0x408820u: g_wph[0]++; gc_push(GC_WNDPROC, f->esp); f->r_eax = (uint32_t)wndproc((HWND)(uintptr_t)a[0], a[1], a[2], (LPARAM)a[3]); gc_pop(); break;
    case 0x408720u: g_wph[1]++; gc_push(GC_SETACT, f->esp); f->r_eax = (f->r_eax & ~0xffu) | app_set_active((uint8_t)a[0]); gc_pop(); break;
    case 0x4cfb70u: g_wph[2]++; gc_push(GC_APAUSE, f->esp); app_pause((uint8_t)a[0]); gc_pop(); break;
    case 0x407690u: g_wph[3]++; f->r_eax = (uint32_t)numpad_key((int32_t)a[0]); break;
    case 0x40ae20u: g_wph[4]++; reset_request(); break;
    case 0x407930u: g_wph[5]++; f->r_eax = input_cursor_clear(); break;
    default: rh_fatal("rep_gwndproc: no port for %08x", f->h->va);
    }
}
static void gwndproc_note(void)
{
    long any = 0;
    for (int i = 0; i < 6; i++) any |= g_wph[i];
    if (any)
        rh_log("hook-note gwndproc: wndproc %ld set_active %ld pause %ld numpad %ld reset_req %ld cursor_clear %ld; gates shot %ld "
               "pause %ld/%ld trim %ld reset %ld snd %ld\n", g_wph[0], g_wph[1], g_wph[2], g_wph[3], g_wph[4], g_wph[5], g_wpg[0], g_wpg[1],
               g_wpg[4], g_wpg[2], g_wpg[3], g_wpg[5]);
}
