/* rh_gboot.inc — included by rh_hooks.c after rh_gaudio.inc: src/gboot.c — the boot path's pieces retail's app_init 0x40a320
 * and engine start-up 0x4cff00 call (the command line, the IME, the cursor's scale, the exe directory, the profile
 * directories, the aspect, the window origin, DirectInput's devices, the input config, the resource cache's lists, the
 * frame quantum, the renderer's layers / quads / viewports, the view defaults, the glyph cache, the working-set trim) —
 * entry hooks, once a boot. Imports through retail's IAT; DirectInput through the objects (rhost's scripted devices); gates
 * for the retail callees (Steam's connection state, _mbschr / _mbsrchr, the triangle lists'
 * blocks, the force feedback, operator new / delete, the heap touch). The game config 0x407c70 is hooked by rh_ginifile.inc
 * (its getters one field per callee: a call-order table gives each call its site). */
#include "gboot.h"
#include "crt_locale.h"
static const struct { int kind, parent; uint32_t depth; } GB_PARENT[] = {
    { GC_GB_RCR, GC_GB_RCINIT, 0x20 },        /* 0x4dcc9d */
    { GC_GB_RCINIT, GC_GE_SUB, 0x1c },        /* 0x4d01f7 (gengine.c subsys_startup calls the ported callees directly) */
    { GC_GB_REND, GC_GE_SUB, 0x1c },          /* 0x4d024f */
    { GC_GB_VIEW, GC_GE_SUB, 0x18 },          /* 0x4d0272 */
    { GC_GB_PAD, GC_GE_SUB, 0x24 + 4 + 0x10 },   /* 0x4d00f7 → 0x4d0670, its 0x4d06cd → 0x4d0500 */
    { GC_GB_RCL, GC_GB_RCINIT, 0x30 + 4 + 0x30 },   /* 0x4dcc75 → the CRT's vector constructor iterator (its __SEH_prolog4
                                               * frame, 0x30) → 0x4dcb10: inlined by the port */
};
static int gb_try(int kind, uint32_t *out, int depth)
{
    if (g_gc_n && (int)g_gc_kind[g_gc_n - 1] == kind) { *out = g_gc_esp[g_gc_n - 1]; return 1; }
    if (depth > 3) return 0;
    for (size_t i = 0; i < sizeof GB_PARENT / sizeof GB_PARENT[0]; i++) {
        uint32_t e;
        if (GB_PARENT[i].kind != kind || !gb_try(GB_PARENT[i].parent, &e, depth + 1)) continue;
        *out = e - GB_PARENT[i].depth - 4u;
        return 1;
    }
    return 0;
}
static long g_gbg[16];
static uint32_t gb_site(int k, int kind, int aligned, uint32_t depth, uint32_t n, const char *what)
{
    uint32_t e;
    if (!gb_try(kind, &e, 0)) rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_gbg[k]++;
    return (aligned ? ((e - 4u) & ~7u) : e) - depth + 4u * n;
}
#define U(x) ((uint32_t)(uintptr_t)(x))
/* 0x406210 (Steam's connection state, a "-R<state>" argument): the port, its Steam calls through retail's import (rhost /
 * the product: Steam whited out / hidden, never reached) */
static long b_gb_atol(const char *s) { return crt_atol(s); }   /* 0x4f6bda → atol 0x4f6bab (crt_ctype.c) */
static void *b_gb_steam_ctx(const void *key) { return (*(void *(__cdecl *volatile *)(const void *))(uintptr_t)0x56ec48u)(key); }
static void b_gb_conn_set(void *iface, int32_t on) { (void)iface, (void)on; rh_fatal("gboot: Steam's connection state under rhost"); }
static unsigned char *gb_mbs(uint32_t fn, uint32_t sp, const unsigned char *s, unsigned c) { const uint32_t a[2] = { U(s), c }; return (unsigned char *)(uintptr_t)gate_call(fn, sp, 0, a, 2); }
static unsigned char *b_gb_exe_cut(const unsigned char *s, unsigned c) { return gb_mbs(0x4f71f6u, gb_site(1, GC_GB_EXE, 0, 0x110, 2, "0x4c7710 → 0x4f71f6"), s, c); }
static unsigned char *b_gb_dirs_first(const unsigned char *s, unsigned c) { return gb_mbs(0x4f7123u, gb_site(2, GC_GB_DIRS, 0, 0x11c, 2, "0x4d8c91 → 0x4f7123"), s, c); }
static unsigned char *b_gb_dirs_next(const unsigned char *s, unsigned c) { return gb_mbs(0x4f7123u, gb_site(3, GC_GB_DIRS, 0, 0x120, 2, "0x4d8cb2 → 0x4f7123"), s, c); }
static void b_gb_tri_alloc(rtrilist *l, uint32_t n) { const uint32_t a[1] = { n }; gate_call(0x4f12e0u, gb_site(7, GC_GB_REND, 0, 0x4c, 1, "0x4da46d → 0x4f12e0"), U(l), a, 1); }
static void *b_gb_rc_new(uint32_t n) { const uint32_t a[1] = { n }; return (void *)(uintptr_t)gate_call(0x4f87fau, gb_site(8, GC_GB_RCL, 0, 0x1c, 1, "0x4dcb36 → 0x4f87fa"), 0, a, 1); }
static void b_gb_rc_too_long(void) { gate_call(0x4dc530u, gb_site(9, GC_GB_RCR, 0, 0x2c, 0, "0x4dc908 → 0x4dc530"), 0, NULL, 0); }
static void b_gb_rc_delete(void *p) { const uint32_t a[1] = { U(p) }; gate_call(0x4f5f4du, gb_site(10, GC_GB_RCR, 0, 0x30, 1, "0x4dc99d → 0x4f5f4d"), 0, a, 1); }
static void b_gb_mem_touch(uint32_t pages) { const uint32_t a[1] = { pages }; gate_call(0x4cfc20u, gb_site(12, GC_GB_MEM, 0, 0x24, 1, "0x4cfcd6 → 0x4cfc20"), 0, a, 1); }
static void gboot_bind_refs(void)
{
    g_gboot.argc = (__typeof__(g_gboot.argc))(uintptr_t)0x5e6d04u;
    g_gboot.argv = (__typeof__(g_gboot.argv))(uintptr_t)0x5e6d08u;
    g_gboot.pgmptr = (__typeof__(g_gboot.pgmptr))(uintptr_t)0x5e6d20u;
    g_gboot.os_index = (__typeof__(g_gboot.os_index))(uintptr_t)0x5dac1cu;
    g_gboot.himc = (__typeof__(g_gboot.himc))(uintptr_t)0x56eec8u;
    g_gboot.blood = (__typeof__(g_gboot.blood))(uintptr_t)0x5676b3u;
    g_gboot.save_slot = (__typeof__(g_gboot.save_slot))(uintptr_t)0x577d03u;
    g_gboot.title_row = (__typeof__(g_gboot.title_row))(uintptr_t)0x578c11u;
    g_gboot.title_diff = (__typeof__(g_gboot.title_diff))(uintptr_t)0x578c0fu;
    g_gboot.title_ta = (__typeof__(g_gboot.title_ta))(uintptr_t)0x578c12u;
    g_gboot.first_play = (__typeof__(g_gboot.first_play))(uintptr_t)0x578c0du;
    g_gboot.clear_flag = (__typeof__(g_gboot.clear_flag))(uintptr_t)0x578c0eu;
    g_gboot.old_wing = (__typeof__(g_gboot.old_wing))(uintptr_t)0x578c0cu;
    g_gboot.names = (__typeof__(g_gboot.names))(uintptr_t)0x5676b4u;
    g_gboot.dict = (__typeof__(g_gboot.dict))(uintptr_t)0x5a08a0u;
    g_gboot.delim = (__typeof__(g_gboot.delim))(uintptr_t)0x5677e4u;
    g_gboot.ff = (__typeof__(g_gboot.ff))(uintptr_t)0x5676a8u;
    g_gboot.gamepad = (__typeof__(g_gboot.gamepad))(uintptr_t)0x5676a9u;
    g_gboot.pad_analog = (__typeof__(g_gboot.pad_analog))(uintptr_t)0x5676b2u;
    g_gboot.pad_on = (__typeof__(g_gboot.pad_on))(uintptr_t)0x569dc0u;
    g_gboot.ff_on = (__typeof__(g_gboot.ff_on))(uintptr_t)0x569dc1u;
    g_gboot.play_bgm = (__typeof__(g_gboot.play_bgm))(uintptr_t)0x5676aau;
    g_gboot.play_effect = (__typeof__(g_gboot.play_effect))(uintptr_t)0x5676abu;
    g_gboot.reverb = (__typeof__(g_gboot.reverb))(uintptr_t)0x5676acu;
    g_gboot.dp3bump = (__typeof__(g_gboot.dp3bump))(uintptr_t)0x5676adu;
    g_gboot.show_fps = (__typeof__(g_gboot.show_fps))(uintptr_t)0x5676aeu;
    g_gboot.lowreso_shadow = (__typeof__(g_gboot.lowreso_shadow))(uintptr_t)0x5676afu;
    g_gboot.render_shadow = (__typeof__(g_gboot.render_shadow))(uintptr_t)0x5676b0u;
    g_gboot.ach_nightmare = (__typeof__(g_gboot.ach_nightmare))(uintptr_t)0x55779cu;
    g_gboot.ach_napishtim = (__typeof__(g_gboot.ach_napishtim))(uintptr_t)0x557788u;
    g_gboot.ach_catastrophe = (__typeof__(g_gboot.ach_catastrophe))(uintptr_t)0x5577a0u;
    g_gboot.eng_hwnd = (__typeof__(g_gboot.eng_hwnd))(uintptr_t)0x5daba4u;
    g_gboot.eng_windowed = (__typeof__(g_gboot.eng_windowed))(uintptr_t)0x5daba0u;
    g_gboot.win_pos = (__typeof__(g_gboot.win_pos))(uintptr_t)0x569b90u;
    g_gboot.half_h = (__typeof__(g_gboot.half_h))(uintptr_t)0x5dabb4u;
    g_gboot.in_hwnd = (__typeof__(g_gboot.in_hwnd))(uintptr_t)0x5db134u;
    g_gboot.unk_5db124 = (__typeof__(g_gboot.unk_5db124))(uintptr_t)0x5db124u;
    g_gboot.unk_5db21c = (__typeof__(g_gboot.unk_5db21c))(uintptr_t)0x5db21cu;
    g_gboot.di = (__typeof__(g_gboot.di))(uintptr_t)0x5dae1cu;
    g_gboot.iid_di8 = (__typeof__(g_gboot.iid_di8))(uintptr_t)0x547fb8u;
    g_gboot.guid_mouse = (__typeof__(g_gboot.guid_mouse))(uintptr_t)0x548118u;
    g_gboot.guid_kbd = (__typeof__(g_gboot.guid_kbd))(uintptr_t)0x548128u;
    g_gboot.df_mouse = (__typeof__(g_gboot.df_mouse))(uintptr_t)0x548824u;
    g_gboot.df_kbd = (__typeof__(g_gboot.df_kbd))(uintptr_t)0x548a2cu;
    g_gboot.df_joy = (__typeof__(g_gboot.df_joy))(uintptr_t)0x548c34u;
    g_gboot.pad_enum_flags = (__typeof__(g_gboot.pad_enum_flags))(uintptr_t)0x537f90u;
    g_gboot.pad_found = (__typeof__(g_gboot.pad_found))(uintptr_t)0x5dadd8u;
    g_gboot.pad_want = (__typeof__(g_gboot.pad_want))(uintptr_t)0x5daddcu;
    g_gboot.pad_hwnd = (__typeof__(g_gboot.pad_hwnd))(uintptr_t)0x5dade4u;
    g_gboot.pad_caps = (__typeof__(g_gboot.pad_caps))(uintptr_t)0x5dade8u;
    g_gboot.pad_ff_axes = (__typeof__(g_gboot.pad_ff_axes))(uintptr_t)0x5dade0u;
    g_gboot.pad_first = (__typeof__(g_gboot.pad_first))(uintptr_t)0x5dae20u;
    g_gboot.overlay_vp = (__typeof__(g_gboot.overlay_vp))(uintptr_t)0x569e68u;
    g_gboot.half_vp = (__typeof__(g_gboot.half_vp))(uintptr_t)0x569e80u;
    g_gboot.pad_enum_cb = (__typeof__(g_gboot.pad_enum_cb))(uintptr_t)0x4d0420u;
    g_gboot.pad_axis_cb = (__typeof__(g_gboot.pad_axis_cb))(uintptr_t)0x4d0490u;
}
#define IAT(T, va) (*(T *const *)(uintptr_t)(va))
static void gboot_bind(void)
{
    gboot_calls *c = &g_gboot_calls;
    c->net_state = net_state;             /* 0x406210: the port (the gate retired) */
    g_gb_net = (gb_net){ (const uint8_t *)(uintptr_t)0x56eeacu, (const uint8_t *)(uintptr_t)0x56eeaeu,
                         (const void *)(uintptr_t)0x557710u, b_gb_atol, b_gb_steam_ctx, b_gb_conn_set };
    c->ver_ime_off = c->ver_ime_ctx = IAT(__typeof__(*c->ver_ime_off), 0x52b2a0u);
    c->ime_disable = IAT(__typeof__(*c->ime_disable), 0x52b074u);
    c->ime_restore = c->ime_detach = IAT(__typeof__(*c->ime_restore), 0x52b070u);
    c->cursor_client = IAT(__typeof__(*c->cursor_client), 0x52b354u);
    c->exe_dir_cut = b_gb_exe_cut; c->exe_dir_set = IAT(__typeof__(*c->exe_dir_set), 0x52b214u);
    c->dirs_first = b_gb_dirs_first; c->dirs_next = b_gb_dirs_next; c->dirs_create = IAT(__typeof__(*c->dirs_create), 0x52b0b0u);
    c->tri_alloc = b_gb_tri_alloc;   /* view_vp / scr_scale / scr_vp: the ported 0x4c5140 / 0x4d9210 (gdevice.c) */
    c->rc_aux_new = b_gb_rc_new; c->rc_too_long = b_gb_rc_too_long; c->rc_delete = b_gb_rc_delete;
    c->swap_buttons = IAT(__typeof__(*c->swap_buttons), 0x52b2e0u);
    c->di_create = IAT(__typeof__(*c->di_create), 0x52b028u);
    c->pad_ff = pad_fx_create;            /* 0x4edbe0: the port (its leaves: 0x4eda50, the pad's CreateEffect); b_gb_pad_ff retired */
    c->origin = IAT(__typeof__(*c->origin), 0x52b35cu);
    c->mem_status = IAT(__typeof__(*c->mem_status), 0x52b0d0u); c->mem_heap = IAT(__typeof__(*c->mem_heap), 0x52b0ccu);
    c->mem_compact = IAT(__typeof__(*c->mem_compact), 0x52b0c8u); c->mem_touch = b_gb_mem_touch;
    gboot_bind_refs();
}
#undef IAT
#undef U
static long g_gbh[H_GB_LAST - H_GB_FIRST + 1];
static void rep_gb(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    g_gbh[f->h - &H[H_GB_FIRST]]++;
    switch (f->h - H) {
    case H_GB_CMDLINE_PARSE: gc_push(GC_GB_CMD, f->esp); f->r_eax = (uint32_t)cmdline_parse(); gc_pop(); break;
    case H_GB_IME_DISABLE: ime_disable(); break;
    case H_GB_IME_ATTACH: ime_attach((HWND)(uintptr_t)a[0], (uint8_t)a[1]); break;
    case H_GB_CURSOR_SCALE: cursor_scale(o, (HWND)(uintptr_t)a[0]); break;
    case H_GB_PAD_FX_CREATE: f->r_eax = (uint32_t)pad_fx_create(); break;
    case H_GB_PAD_FX_DESC: pad_fx_desc(o, a[0]); break;
    case H_GB_EXE_DIR_CWD: gc_push(GC_GB_EXE, f->esp); exe_dir_cwd(); gc_pop(); break;
    case H_GB_RD_ASPECT: rd_aspect(); break;
    case H_GB_MAKE_DIRS: gc_push(GC_GB_DIRS, f->esp); f->r_eax = (uint32_t)make_dirs((const char *)(uintptr_t)a[0]); gc_pop(); break;
    case H_GB_SCENE_FLAG_SET: scene_flag_set(); break;
    case H_GB_WINDOW_ORIGIN: window_origin((HWND)(uintptr_t)a[0]); break;
    case H_GB_DINPUT_INIT: f->r_eax = (uint32_t)dinput_init((HINSTANCE)(uintptr_t)a[0], (HWND)(uintptr_t)a[1], a[2]); break;
    case H_GB_PAD_OPEN: gc_push(GC_GB_PAD, f->esp); f->r_eax = (uint32_t)pad_open((HWND)(uintptr_t)a[0]); gc_pop(); break;
    case H_GB_MOUSE_OPEN: f->r_eax = (uint32_t)mouse_open((HWND)(uintptr_t)a[0], (uint8_t)a[1]); break;
    case H_GB_KBD_OPEN: f->r_eax = (uint32_t)kbd_open((HWND)(uintptr_t)a[0], (uint8_t)a[1]); break;
    case H_GB_PAD_ENUM_DEV: f->r_eax = (uint32_t)pad_enum_dev((LPCDIDEVICEINSTANCEA)(uintptr_t)a[0], (LPVOID)(uintptr_t)a[1]); break;
    case H_GB_PAD_ENUM_AXIS: f->r_eax = (uint32_t)pad_enum_axis((LPCDIDEVICEOBJECTINSTANCEA)(uintptr_t)a[0], (LPVOID)(uintptr_t)a[1]); break;
    case H_GB_INPUT_CONFIG: f->r_eax = (uint32_t)input_config((const gb_incfg *)(uintptr_t)a[0], (uint8_t)a[1], (HWND)(uintptr_t)a[2]); break;
    case H_GB_STICK_DEADZONE: { float z; memcpy(&z, &a[0], 4); stick_deadzone(z); } break;
    case H_GB_RC_INIT: gc_push(GC_GB_RCINIT, f->esp); f->r_eax = (uint32_t)rc_init((const uint32_t *)(uintptr_t)a[0]); gc_pop(); break;
    case H_GB_RC_LIST_INIT: gc_push(GC_GB_RCL, f->esp); rc_list_init(o); gc_pop(); f->r_eax = f->ecx; break;
    case H_GB_RC_LIST_RESERVE: gc_push(GC_GB_RCR, f->esp); rc_list_reserve(o, a[0]); gc_pop(); break;
    case H_GB_FRAME_QUANTUM: frame_quantum((uint8_t)a[0]); break;
    case H_GB_PACER_QUANTUM: pacer_quantum(a[0], (uint8_t)a[1]); break;
    case H_GB_RENDERER_INIT: gc_push(GC_GB_REND, f->esp); f->r_eax = (uint32_t)renderer_init((const uint32_t *)(uintptr_t)a[0]); gc_pop(); break;
    case H_GB_VIEW_DEFAULTS: gc_push(GC_GB_VIEW, f->esp); f->r_eax = (uint32_t)view_defaults(); gc_pop(); break;
    case H_GB_RD_STRETCH_OFF: f->r_eax = (f->r_eax & ~0xffu) | rd_stretch_off(); break;
    case H_GB_GLYPH_INIT: f->r_eax = (uint32_t)glyph_init((int32_t)a[0], (int32_t)a[1], (int32_t)a[2]); break;
    case H_GB_MEM_TRIM: gc_push(GC_GB_MEM, f->esp); mem_trim(); gc_pop(); break;
    default: break;
    }
}
static void gboot_note(void)
{
    if (H[H_GB_FIRST].mode != 2) return;
    rh_log("hook-note gboot: retail-entered:");
    for (int i = 0; i <= H_GB_LAST - H_GB_FIRST; i++) if (g_gbh[i]) rh_log(" %s %ld;", H[H_GB_FIRST + i].name, g_gbh[i]);
    rh_log("\nhook-note gboot gated:");
    for (int i = 0; i < 16; i++) if (g_gbg[i]) rh_log(" [%d] %ld;", i, g_gbg[i]);
    rh_log("\n");
}
