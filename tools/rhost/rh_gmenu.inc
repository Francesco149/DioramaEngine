/* rh_gmenu.inc — included by rh_hooks.c: the pause menu's panels that call retail code (src/gmpanel.c the save list, the
 * status panel, its sliders, the info bar; src/gmlist.c the action dispatcher, the three small panels, the flags panel, the
 * counted grids; src/gmitem.c the status panel's pickers / reset, the info bar's item). Their retail callees — the save
 * files, the cursor warp, the volumes, the texture cache — run through retail call gates at the ESP retail's own call has
 * there: entry − depth + 4 × arguments (depths at each call site: `python3 tools/ida/spdelta.py <fn>`; the info bar's item
 * 0x416f50 aligns its frame: from ((entry − 4) & ~7)). Each hooked function pushes its entry ESP as a context; a ported
 * caller calling a gated callee directly (no context of its own) is resolved through the parent's context: the callee's
 * entry = the caller's entry − the depth at that call − 4 (the depths agree at every such site: spdelta). 25 scrub-before
 * sites (rh_scrub.c). The pickers' End Game (PostMessage WM_CLOSE) and the failed picture loads' throws are fatal. */
#include "gmlist.h"
#include "gmitem.h"
#include "gmenu.h"

static const struct { int kind, parent; uint32_t depth, mask; } MN_PARENT[] = {   /* mask: the caller aligns its frame (0: no) */
    { GC_MSRESET, GC_MSAVES, 0x140 },     /* 0x41dc20 → 0x41d300 (0x41dddb, 0x41e469) */
    { GC_MSRESET, GC_WGOPEN, 0x8 },       /* 0x49bb60 → 0x41d300 (0x49bc4b; gmisc.c main2_open) */
    { GC_MSLIDER, GC_MSTATUS, 0x58 },     /* 0x41b940 → 0x41f340 (0x41b96a, 0x41b98c, 0x41b9ae) */
    { GC_MSLDEF, GC_MSTATUS, 0x20 },      /* 0x41b940 → 0x41f5e0 (0x41bce6, 0x41bcef, 0x41bcf8) */
    { GC_MIITEM, GC_MINFO, 0x14 },        /* 0x417570 → 0x416f50 (0x4175d8, 0x417601, 0x417769) */
    { GC_MFREL, GC_MFLAGS, 0x12c },       /* 0x411910 → 0x4118e0 (0x412004, 0x412073, 0x412a02) */
    { GC_MFWARP, GC_MFLAGS, 0x12c },      /* 0x411910 → 0x410760 (0x4129fb) */
    /* the step 0x49bd50 (gmenu.c) calling the panels: its call sites' depths */
    { GC_MSAVES, GC_MNSTEP, 0x298 },       /* 0x49bf2d */
    { GC_MSTATUS, GC_MNSTEP, 0x298 },      /* 0x49c033 */
    { GC_MINFO, GC_MNSTEP, 0x27c },        /* 0x49c0e2, 0x49c2a6 */
    { GC_MFRAME, GC_MNSTEP, 0x2a8 },       /* 0x49c3fd */
    { GC_MP3A, GC_MNSTEP, 0x2a4 },         /* 0x49bf97 */
    { GC_MP3B, GC_MNSTEP, 0x2a4 },         /* 0x49bfe5 */
    { GC_MP2, GC_MNSTEP, 0x2a0 },          /* 0x49c018 */
    { GC_MFLAGS, GC_MNSTEP, 0x2a0 },       /* 0x49bf12 */
    { GC_MCG32, GC_MNSTEP, 0x298 },        /* 0x49bed7 */
    { GC_MCG24, GC_MNSTEP, 0x298 },        /* 0x49beac */
    /* the shop (rh_gshop.inc): GoWndShop2's step 0x49d0a0, the toggle 0x446490, the upgrade result 0x40cff0, the info bar */
    { GC_SHTOGGLE, GC_SHSTEP, 0x9c },     /* 0x49d4e8 */
    { GC_SHOPEN, GC_SHTOGGLE, 0x18 },     /* 0x446539 */
    { GC_SHLIST, GC_SHSTEP, 0xd0 },       /* 0x49d224 */
    { GC_SHURU, GC_SHSTEP, 0xd8 },        /* 0x49d2fb */
    { GC_SHTOP, GC_SHSTEP, 0xb8 },        /* 0x49d4c2 */
    { GC_SHINFO, GC_SHSTEP, 0xb0 },       /* 0x49d36d, 0x49d446 */
    { GC_MIITEM, GC_SHINFO, 0x14 },       /* 0x41785f 0x4178be 0x417929 0x41794c 0x417969 */
    { GC_SHURF, GC_SHURU, 0x550, ~7u },   /* 0x40d34e, 0x40d3fa (0x40cff0 aligns: from ((entry − 4) & ~7)) */
    { GC_SHUFREE, GC_SHURU, 0x550, ~7u }, /* 0x40d07b, 0x40d46d */
    { GC_SHUFREE, GC_SHURES, 0x8 },       /* 0x40cb18 */
    { GC_SHURES, GC_SHOPEN, 0x57c, ~0x3fu },   /* 0x49d057 (0x49ca70 aligns to 64) */
};
static int mn_try(int kind, uint32_t *out, int depth)
{
    if (g_gc_n && (int)g_gc_kind[g_gc_n - 1] == kind) { *out = g_gc_esp[g_gc_n - 1]; return 1; }
    if (depth > 6) return 0;
    for (size_t i = 0; i < sizeof MN_PARENT / sizeof MN_PARENT[0]; i++) {
        uint32_t e;
        if (MN_PARENT[i].kind != kind || !mn_try(MN_PARENT[i].parent, &e, depth + 1)) continue;
        *out = (MN_PARENT[i].mask ? ((e - 4u) & MN_PARENT[i].mask) : e) - MN_PARENT[i].depth - 4u;
        return 1;
    }
    return 0;
}
static uint32_t mn_entry(int kind, const char *what)
{
    uint32_t e;
    if (!mn_try(kind, &e, 0)) rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    return e;
}
static long g_mn[32];                     /* gated calls by site (the order of MN_SITE) */
enum { MS_WARP_SAVES, MS_INFO_PAGE, MS_SAVE, MS_INFO_RESET, MS_VOL_M, MS_VOL_S, MS_DFLT_M, MS_DFLT_S, MS_PIC_FREE, MS_PIC_LOAD,
       MS_WARP_FRAME, MS_P3A, MS_P3B, MS_P2, MS_FREL, MS_C32_RELM, MS_C32_LOADM, MS_C32_RELP, MS_C32_LOADP, MS_C32_CLOSE,
       MS_C24_RELM, MS_C24_LOADM, MS_C24_RELP, MS_C24_LOADP, MS_C24_CLOSE, MS_N };
static const struct { int kind; uint32_t depth, fn; uint8_t n, aligned; const char *what; } MN_SITE[MS_N] = {
    [MS_WARP_SAVES] = { GC_MSAVES, 0x14c, 0x434c00u, 4, 0, "0x41df21 → 0x434c00" },
    [MS_INFO_PAGE]  = { GC_MSAVES, 0x150, 0x43c740u, 2, 0, "0x41df72 → 0x43c740" },
    [MS_SAVE]       = { GC_MSAVES, 0x14c, 0x43c3d0u, 1, 0, "0x41e329 → 0x43c3d0" },
    [MS_INFO_RESET] = { GC_MSRESET, 0x140, 0x43c740u, 2, 0, "0x41d62f → 0x43c740" },
    [MS_VOL_M]      = { GC_MSLIDER, 0x14, 0x4d56f0u, 1, 0, "0x41f560 → 0x4d56f0" },
    [MS_VOL_S]      = { GC_MSLIDER, 0x14, 0x4d5720u, 1, 0, "0x41f572 → 0x4d5720" },
    [MS_DFLT_M]     = { GC_MSLDEF, 0xc, 0x4d56f0u, 1, 0, "0x41f5f1 → 0x4d56f0" },
    [MS_DFLT_S]     = { GC_MSLDEF, 0xc, 0x4d5720u, 1, 0, "0x41f606 → 0x4d5720" },
    [MS_PIC_FREE]   = { GC_MIITEM, 0x550, 0x4dc450u, 2, 1, "0x41711b → 0x4dc450" },
    [MS_PIC_LOAD]   = { GC_MIITEM, 0x568, 0x4de640u, 6, 1, "0x41713c → 0x4de640" },
    [MS_WARP_FRAME] = { GC_MFRAME, 0x220, 0x434c00u, 4, 0, "0x40b8f3 → 0x434c00" },
    [MS_P3A]        = { GC_MP3A, 0x24, 0x43ca80u, 1, 0, "0x40fd08 → 0x43ca80" },
    [MS_P3B]        = { GC_MP3B, 0x24, 0x43c3d0u, 1, 0, "0x4105c1 → 0x43c3d0" },
    [MS_P2]         = { GC_MP2, 0x24, 0x43c2c0u, 1, 0, "0x40f47e → 0x43c2c0" },
    [MS_FREL]       = { GC_MFREL, 0xc, 0x4dc450u, 2, 0, "0x4118f0 → 0x4dc450" },
    [MS_C32_RELM]   = { GC_MCG32, 0x760, 0x4dc450u, 2, 0, "0x4186cf → 0x4dc450" },
    [MS_C32_LOADM]  = { GC_MCG32, 0x770, 0x4de640u, 6, 0, "0x4186e6 → 0x4de640" },
    [MS_C32_RELP]   = { GC_MCG32, 0x760, 0x4dc450u, 2, 0, "0x4188bb → 0x4dc450" },
    [MS_C32_LOADP]  = { GC_MCG32, 0x770, 0x4de640u, 6, 0, "0x4188e2 → 0x4de640" },
    [MS_C32_CLOSE]  = { GC_MCG32, 0x760, 0x4dc450u, 2, 0, "0x418de0 → 0x4dc450" },
    [MS_C24_RELM]   = { GC_MCG24, 0x768, 0x4dc450u, 2, 0, "0x419f1f → 0x4dc450" },
    [MS_C24_LOADM]  = { GC_MCG24, 0x778, 0x4de640u, 6, 0, "0x419f36 → 0x4de640" },
    [MS_C24_RELP]   = { GC_MCG24, 0x768, 0x4dc450u, 2, 0, "0x41a208 → 0x4dc450" },
    [MS_C24_LOADP]  = { GC_MCG24, 0x778, 0x4de640u, 6, 0, "0x41a22f → 0x4de640" },
    [MS_C24_CLOSE]  = { GC_MCG24, 0x768, 0x4dc450u, 2, 0, "0x41a642 → 0x4dc450" },
};
static uint32_t mn_gate(int site, uint32_t ecx, const uint32_t *a)
{
    const uint32_t e = mn_entry(MN_SITE[site].kind, MN_SITE[site].what);
    const uint32_t base = MN_SITE[site].aligned ? ((e - 4u) & ~7u) : e;
    g_mn[site]++;
    return gate_call(MN_SITE[site].fn, base - MN_SITE[site].depth + 4u * MN_SITE[site].n, ecx, a, MN_SITE[site].n);
}
static uint32_t mn_u(int32_t v) { return (uint32_t)v; }
/* gmpanel.c */
static void b_mn_warp_saves(void *c, int32_t x, int32_t y, int32_t p, int32_t q)
{ const uint32_t a[4] = { mn_u(x), mn_u(y), mn_u(p), mn_u(q) }; mn_gate(MS_WARP_SAVES, A(c), a); }
static int32_t b_mn_info_page(const char *name, rm_saveinfo *s) { const uint32_t a[2] = { A(name), A(s) }; return (int32_t)mn_gate(MS_INFO_PAGE, 0, a); }
static int32_t b_mn_save(const char *name) { const uint32_t a[1] = { A(name) }; return (int32_t)mn_gate(MS_SAVE, 0, a); }
static int32_t b_mn_info_reset(const char *name, rm_saveinfo *s) { const uint32_t a[2] = { A(name), A(s) }; return (int32_t)mn_gate(MS_INFO_RESET, 0, a); }
static void b_mn_vol_m(int32_t v) { const uint32_t a[1] = { mn_u(v) }; mn_gate(MS_VOL_M, 0, a); }
static void b_mn_vol_s(int32_t v) { const uint32_t a[1] = { mn_u(v) }; mn_gate(MS_VOL_S, 0, a); }
static void b_mn_dflt_m(int32_t v) { const uint32_t a[1] = { mn_u(v) }; mn_gate(MS_DFLT_M, 0, a); }
static void b_mn_dflt_s(int32_t v) { const uint32_t a[1] = { mn_u(v) }; mn_gate(MS_DFLT_S, 0, a); }
static void b_mn_pick(void *self, ginput in, int32_t *st) { rm_pick_update(self, in, st); }
/* gmitem.c */
static BOOL WINAPI b_mn_close(HWND w, UINT m, WPARAM wp, LPARAM lp)
{ g_mn[31]++; return (*(BOOL (WINAPI *volatile *)(HWND, UINT, WPARAM, LPARAM))(uintptr_t)0x52b358u)(w, m, wp, lp); }   /* [0x52b358] PostMessageA */
static void b_mn_pic_free(void *t, int32_t list) { const uint32_t a[2] = { A(t), mn_u(list) }; mn_gate(MS_PIC_FREE, 0, a); }
static IDirect3DBaseTexture9 *b_mn_pic_load(const char *path, int32_t fmt, int32_t x, int32_t y, void *info, int32_t c)
{
    const uint32_t a[6] = { A(path), mn_u(fmt), mn_u(x), mn_u(y), A(info), mn_u(c) };
    return (IDirect3DBaseTexture9 *)(uintptr_t)mn_gate(MS_PIC_LOAD, 0, a);
}
/* gmlist.c */
static int32_t b_mn_warp_frame(void *c, int32_t x, int32_t y, int32_t p, int32_t q)
{ const uint32_t a[4] = { mn_u(x), mn_u(y), mn_u(p), mn_u(q) }; return (int32_t)mn_gate(MS_WARP_FRAME, A(c), a); }
static int32_t b_mn_p3a(const char *n) { const uint32_t a[1] = { A(n) }; return (int32_t)mn_gate(MS_P3A, 0, a); }
static int32_t b_mn_p3b(const char *n) { const uint32_t a[1] = { A(n) }; return (int32_t)mn_gate(MS_P3B, 0, a); }
static int32_t b_mn_p2(const char *n) { const uint32_t a[1] = { A(n) }; return (int32_t)mn_gate(MS_P2, 0, a); }
static void b_mn_frel(void *h, int32_t b) { const uint32_t a[2] = { A(h), mn_u(b) }; mn_gate(MS_FREL, 0, a); }
#define MN_REL(name, site) static void name(void *h, int32_t b) { const uint32_t a[2] = { A(h), mn_u(b) }; mn_gate(site, 0, a); }
#define MN_LOAD(name, site) static void *name(const char *s, int32_t p, int32_t q, int32_t r, void *d, int32_t e) \
    { const uint32_t a[6] = { A(s), mn_u(p), mn_u(q), mn_u(r), A(d), mn_u(e) }; return (void *)(uintptr_t)mn_gate(site, 0, a); }
MN_REL(b_mn_c32_relm, MS_C32_RELM) MN_LOAD(b_mn_c32_loadm, MS_C32_LOADM) MN_REL(b_mn_c32_relp, MS_C32_RELP)
MN_LOAD(b_mn_c32_loadp, MS_C32_LOADP) MN_REL(b_mn_c32_close, MS_C32_CLOSE)
MN_REL(b_mn_c24_relm, MS_C24_RELM) MN_LOAD(b_mn_c24_loadm, MS_C24_LOADM) MN_REL(b_mn_c24_relp, MS_C24_RELP)
MN_LOAD(b_mn_c24_loadp, MS_C24_LOADP) MN_REL(b_mn_c24_close, MS_C24_CLOSE)
/* ported callees with gates: their own contexts at the entry retail's call would have (caller's entry − depth − 4) */
static void *b_mn_ss_warp(const char *n, int32_t q, int32_t a, int32_t b, int32_t r)
{ gc_push(GC_SSTART, mn_entry(GC_MFWARP, "0x4107b8 → 0x43e070") - 0x128u - 4u); void *v = script_start(n, q, a, b, r); gc_pop(); return v; }
static void *b_mn_ss_flags(const char *n, int32_t q, int32_t a, int32_t b, int32_t r)
{ gc_push(GC_SSTART, mn_entry(GC_MFLAGS, "0x411e70 → 0x43e070") - 0x150u - 4u); void *v = script_start(n, q, a, b, r); gc_pop(); return v; }
static void b_mn_use_flags(int32_t id, int32_t q)
{ gc_push(GC_ITEM, mn_entry(GC_MFLAGS, "0x411e27 → 0x446590") - 0x134u - 4u); item_use(id, q); gc_pop(); }
static void b_mn_fmt(char *buf, int32_t n, uint32_t hr, const char *name, int32_t z) { rh_fatal("gmenu: a menu picture failed to load (%s)", name); }
static void *b_mn_make(void *exc, int32_t line, const char *file, const char *msg) { rh_fatal("gmenu: a menu picture's throw"); return exc; }
static void b_mn_throw(void *exc, const void *ti) { rh_fatal("gmenu: a menu picture's throw"); }

static void gmenu_bind(void)
{
    g_mp_calls = (mp_calls){ b_mn_pick, b_mn_pick, rm_status_reset, rm_status_reset, b_mn_vol_m, b_mn_vol_s, b_mn_dflt_m, b_mn_dflt_s,
                             b_mn_warp_saves, b_mn_info_page, b_mn_save, b_mn_info_reset, rm_infobar_item, rm_infobar_item, rm_infobar_item };
    g_mi = (mi_refs){ (const int32_t *)(uintptr_t)0x578c28u, (const int32_t (*)[2])(uintptr_t)0x52ead0u, (const int32_t *)(uintptr_t)0x569dccu,
                      (const int32_t *)(uintptr_t)0x569e10u, (rflash *)(uintptr_t)0x579628u, (const int32_t *)(uintptr_t)0x577cdcu,
                      (const HWND *)(uintptr_t)0x56eea4u, (const char *const *)(uintptr_t)0x52e668u };
    g_mi_calls = (mi_calls){ b_mn_close, b_mn_pic_free, b_mn_pic_load };
    g_ml = (ml_refs){ (void *)(uintptr_t)0x578c18u, (const int32_t *)(uintptr_t)0x578c24u, (const int32_t *)(uintptr_t)0x578c28u,
                      (uint8_t *)(uintptr_t)0x577d03u, (const int32_t *)(uintptr_t)0x52db7cu, (const int32_t *)(uintptr_t)0x52db94u,
                      (const int32_t *)(uintptr_t)0x52dbacu, (const int32_t *)(uintptr_t)0x52dbc4u, (const int32_t *)(uintptr_t)0x52db58u,
                      (const int32_t *)(uintptr_t)0x52db6cu, (const ml_navrec *)(uintptr_t)0x558354u, (const ml_navrec *)(uintptr_t)0x55846cu,
                      (const float *)(uintptr_t)0x5586c0u, (const int32_t *)(uintptr_t)0x52dd68u, (const int32_t *)(uintptr_t)0x52dd88u,
                      (const uint32_t *)(uintptr_t)0x52dc6cu, (const uint8_t *)(uintptr_t)0x578c0cu, (const int32_t *)(uintptr_t)0x579930u,
                      (int32_t *)(uintptr_t)0x57a018u, (const uint32_t *)(uintptr_t)0x5da4e4u, (const int32_t *)(uintptr_t)0x579ac8u,
                      (IDirect3DBaseTexture9 *const *)(uintptr_t)0x578940u, (const int32_t *)(uintptr_t)0x579c10u,
                      (void *const *)(uintptr_t)0x578a84u, (void *const *)(uintptr_t)0x578a88u, (const int32_t *)(uintptr_t)0x57a0fcu,
                      (uint8_t *const *)(uintptr_t)0x578bfcu, (const int32_t *)(uintptr_t)0x579efcu, (const int32_t *)(uintptr_t)0x52e9e4u,
                      (const int32_t *)(uintptr_t)0x52ea60u, (const char *const *)(uintptr_t)0x52e8f8u, (const char *const *)(uintptr_t)0x52e964u,
                      (const void *)(uintptr_t)0x54dbc0u };
    g_gmenu = (gmenu_refs){ (const int32_t *)(uintptr_t)0x5db224u, (const ginput *)(uintptr_t)0x5db228u, (int32_t *)(uintptr_t)0x5a1da8u,
                            (uint32_t *)(uintptr_t)0x577cf8u, (uint32_t *)(uintptr_t)0x577cfcu };
    g_ml_calls = (ml_calls){ b_mn_warp_frame, b_mn_p3a, b_mn_p3b, b_mn_p2, b_mn_frel,
        { b_mn_c32_relm, b_mn_c32_loadm, b_mn_fmt, b_mn_make, b_mn_throw, b_mn_c32_relp, b_mn_c32_loadp, b_mn_fmt, b_mn_make, b_mn_throw, b_mn_c32_close },
        { b_mn_c24_relm, b_mn_c24_loadm, b_mn_fmt, b_mn_make, b_mn_throw, b_mn_c24_relp, b_mn_c24_loadp, b_mn_fmt, b_mn_make, b_mn_throw, b_mn_c24_close },
        b_mn_ss_warp, b_mn_ss_flags, b_mn_use_flags };
}

/* the hooks: entry hooks for what 0x49bd50 / 0x49bb60 / other retail call (replace; contexts pushed where gates hang off) */
static long g_mnh[40];
static ginput mn_in(hframe *f) { ginput in; memcpy(&in, f->a, sizeof in); return in; }
static uint32_t mn_arg(hframe *f, int i) { return i < 16 ? f->a[i] : G32(f->esp + 4u + 4u * (uint32_t)i); }   /* a[16] holds 16 */
#define P(i) ((void *)(uintptr_t)mn_arg(f, i))
#define I(i) ((int32_t)mn_arg(f, i))
static void rep_mn(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const int k = (int)(f->h - &H[H_MN_FIRST]);
    g_mnh[k]++;
    switch (f->h - H) {
    case H_MN_STEP: gc_push(GC_MNSTEP, f->esp); f->r_eax = (uint32_t)rm_menu_step(o); gc_pop(); break;
    case H_MN_SAVES_U: gc_push(GC_MSAVES, f->esp); rm_saves_update(o, mn_in(f), P(13)); gc_pop(); break;
    case H_MN_SAVES_R: gc_push(GC_MSRESET, f->esp); f->r_eax = rm_saves_reset(o, (uint8_t)f->a[0]); gc_pop(); break;
    case H_MN_STATUS_U: gc_push(GC_MSTATUS, f->esp); rm_status_update(o, mn_in(f), P(13)); gc_pop(); break;
    case H_MN_SLIDER_U: gc_push(GC_MSLIDER, f->esp); rm_slider_update(o, mn_in(f), P(13)); gc_pop(); break;
    case H_MN_SLIDER_D: gc_push(GC_MSLDEF, f->esp); f->r_eax = (uint32_t)rm_slider_default(o); gc_pop(); break;
    case H_MN_INFO_U:
        gc_push(GC_MINFO, f->esp);
        f->r_eax = (uint32_t)rm_infobar_update(o, I(0), I(1), I(2), f->a[3], f->a[4], f->a[5], f->a[6]);
        gc_pop();
        break;
    case H_MN_INFO_ITEM: gc_push(GC_MIITEM, f->esp); f->r_eax = (uint32_t)rm_infobar_item(o, I(0)); gc_pop(); break;
    case H_MN_PICK_U: rm_pick_update(o, mn_in(f), P(13)); break;
    case H_MN_PICK_R: f->r_eax = rm_pick_reset(o, I(0), I(1), I(2)); break;
    case H_MN_STATUS_R: rm_status_reset(o); break;
    case H_MN_SLIDER_SET: f->r_eax = rm_slider_set(o, I(0), I(1), I(2), I(3), I(4)); break;
    case H_MN_FRAME:
        gc_push(GC_MFRAME, f->esp);
        rm_menu_frame(o, I(0), P(1), P(2), P(3), P(4), P(5), P(6), P(7), P(8), P(9), P(10), P(11), P(12), P(13), P(14), P(15), P(16), P(17));
        gc_pop();
        break;
    case H_MN_P3A_U: gc_push(GC_MP3A, f->esp); rm_panel3a_update(o, mn_in(f), P(13), P(14), P(15), I(16)); gc_pop(); break;
    case H_MN_P3B_U: gc_push(GC_MP3B, f->esp); rm_panel3b_update(o, mn_in(f), P(13), P(14), P(15), I(16)); gc_pop(); break;
    case H_MN_P2_U: gc_push(GC_MP2, f->esp); rm_panel2_update(o, mn_in(f), P(13), P(14), P(15)); gc_pop(); break;
    case H_MN_P3A_R: rm_panel3a_reset(o); break;
    case H_MN_P3B_R: rm_panel3b_reset(o); break;
    case H_MN_P2_R: rm_panel2_reset(o, I(0)); break;
    case H_MN_P3A_C: f->r_eax = A(rm_panel3a_rect(o, P(0))); break;
    case H_MN_P3B_C: f->r_eax = A(rm_panel3b_rect(o, P(0))); break;
    case H_MN_P2_C: f->r_eax = A(rm_panel2_rect(o, P(0))); break;
    case H_MN_FLAGS_U: gc_push(GC_MFLAGS, f->esp); rm_flags_update(o, mn_in(f), P(13), P(14), I(15)); gc_pop(); break;
    case H_MN_FLAGS_R: rm_flags_reset(o); break;
    case H_MN_FLAGS_W: gc_push(GC_MFWARP, f->esp); rm_flags_warp(); gc_pop(); break;
    case H_MN_FLAGS_REL: gc_push(GC_MFREL, f->esp); rm_flags_release(o); gc_pop(); break;
    case H_MN_FLAGS_C: f->r_eax = A(rm_flags_rect(o, P(0))); break;
    case H_MN_CG32_U: gc_push(GC_MCG32, f->esp); rm_cgrid32_update(o, mn_in(f), P(13)); gc_pop(); break;
    case H_MN_CG24_U: gc_push(GC_MCG24, f->esp); rm_cgrid24_update(o, mn_in(f), P(13)); gc_pop(); break;
    case H_MN_CG32_R: rm_cgrid32_reset(o); break;
    case H_MN_CG24_R: rm_cgrid24_reset(o); break;
    case H_MN_CG32_C: f->r_eax = A(rm_cgrid32_rect(o, P(0))); break;
    default: f->r_eax = A(rm_cgrid24_rect(o, P(0))); break;
    }
}
#undef P
#undef I
static void gmenu_note(void)
{
    if (H[H_MN_FIRST].mode != 2) return;
    rh_log("hook-note menu: steps %ld saves %ld/%ld status %ld sliders %ld/%ld info %ld/%ld picks %ld/%ld status-reset %ld slider-set %ld frame %ld "
           "panels %ld %ld %ld (resets %ld %ld %ld, rects %ld %ld %ld) flags %ld/%ld/%ld/%ld/%ld cgrids %ld %ld (resets %ld %ld, rects %ld %ld)\n",
           g_mnh[32], g_mnh[0], g_mnh[1], g_mnh[2], g_mnh[3], g_mnh[4], g_mnh[5], g_mnh[6], g_mnh[7], g_mnh[8], g_mnh[9], g_mnh[10], g_mnh[11],
           g_mnh[12], g_mnh[13], g_mnh[14], g_mnh[15], g_mnh[16], g_mnh[17], g_mnh[18], g_mnh[19], g_mnh[20], g_mnh[21], g_mnh[22],
           g_mnh[23], g_mnh[24], g_mnh[25], g_mnh[26], g_mnh[27], g_mnh[28], g_mnh[29], g_mnh[30], g_mnh[31]);
    rh_log("hook-note menu gates:");
    for (int i = 0; i < MS_N; i++) if (g_mn[i]) rh_log(" %s %ld;", MN_SITE[i].what, g_mn[i]);
    if (g_mn[31]) rh_log(" 0x41b23f → PostMessageA %ld;", g_mn[31]);
    rh_log("\n");
}
