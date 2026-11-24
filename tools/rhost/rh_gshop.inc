/* rh_gshop.inc — included by rh_hooks.c after rh_gmenu.inc (it uses mn_entry and MN_PARENT): the shop window's logic —
 * src/gshop.c (GoWndShop2's toggle 0x446490, constructor 0x49c8d0, open 0x49ca70, step 0x49d0a0, the info bar's shop entry
 * 0x4177e0 and resets), src/gshopp.c (the quantity box, the sell panel, the item list, the held grid), src/gshopu.c (the held
 * grid of Catastrophe, the yes / no panel, the cSprite loaders 0x424500 / 0x424af0, the top frame 0x40b910, the sword-upgrade
 * window and its result animation). Their retail callees — Steam / Galaxy's items stat 0x4c03c0, the texture cache 0x4de640
 * / 0x4dc450, the Image blits 0x4c2520 / 0x4c4660 and destructor 0x4c2270, the texture create 0x401230, the text object's
 * set-up 0x4df590, the cursor warp 0x434c00 — through 23 retail call gates (depths: tools/ida/spdelta.py; 0x49ca70 aligns
 * its frame to 64, 0x40cff0 / 0x424500 / 0x424af0 to 8); 0x49ca70's calls into 0x424500 / 0x424af0 gate into their (hooked)
 * retail VAs: the port runs there with its context. The stats panel's input callback 0x41c320 is `ret 34h`: nothing. */
#include "gshop.h"

enum { SS_STAT, SS_FONT, SS_SPR0, SS_SPR3, SS_TEXB, SS_TEXP, SS_LISTWARP, SS_TOPWARP, SS_BLIT32, SS_FREE32, SS_BLIT16, SS_FREE16,
       SS_FREESRC, SS_FREETEX, SS_FREESHEET, SS_URCREATE, SS_URLOAD, SS_TEXTINIT, SS_LOAD0, SS_LOAD1, SS_LOAD2, SS_LOAD4, SS_LOAD3,
       SS_N };
static const struct { int kind; uint32_t depth, fn, mask; uint8_t n; const char *what; } SH_SITE[SS_N] = {
    [SS_STAT]      = { GC_SHOPEN, 0x580, 0x4c03c0u, ~0x3fu, 0, "0x49ca8f → 0x4c03c0" },
    [SS_FONT]      = { GC_SHOPEN, 0x588, 0x424500u, ~0x3fu, 0, "0x49cac4 → 0x424500" },
    [SS_SPR0]      = { GC_SHOPEN, 0x58c, 0x424af0u, ~0x3fu, 1, "0x49cacb → 0x424af0" },
    [SS_SPR3]      = { GC_SHOPEN, 0x590, 0x424af0u, ~0x3fu, 1, "0x49cad2 → 0x424af0" },
    [SS_TEXB]      = { GC_SHOPEN, 0x5a8, 0x4de640u, ~0x3fu, 6, "0x49caef → 0x4de640" },
    [SS_TEXP]      = { GC_SHOPEN, 0x598, 0x4de640u, ~0x3fu, 6, "0x49cb80 → 0x4de640" },
    [SS_LISTWARP]  = { GC_SHLIST, 0x2c, 0x434c00u, 0, 4, "0x4224d2 → 0x434c00" },
    [SS_TOPWARP]   = { GC_SHTOP, 0xbc, 0x434c00u, 0, 4, "0x40bbfd → 0x434c00" },
    [SS_BLIT32]    = { GC_SHURF, 0xa8, 0x4c2520u, 0, 5, "0x40c95d → 0x4c2520" },
    [SS_FREE32]    = { GC_SHURF, 0x94, 0x4c2270u, 0, 0, "0x40c96f → 0x4c2270" },
    [SS_BLIT16]    = { GC_SHURF, 0xa8, 0x4c4660u, 0, 5, "0x40ca2b → 0x4c4660" },
    [SS_FREE16]    = { GC_SHURF, 0x94, 0x4c2270u, 0, 0, "0x40ca3d → 0x4c2270" },
    [SS_FREESRC]   = { GC_SHURF, 0x94, 0x4c2270u, 0, 0, "0x40ca52 → 0x4c2270" },
    [SS_FREETEX]   = { GC_SHUFREE, 0x10, 0x4dc450u, 0, 2, "0x40caae → 0x4dc450" },
    [SS_FREESHEET] = { GC_SHUFREE, 0x10, 0x4dc450u, 0, 2, "0x40cace → 0x4dc450" },
    [SS_URCREATE]  = { GC_SHURU, 0x56c, 0x401230u, ~7u, 7, "0x40d0a7 → 0x401230" },
    [SS_URLOAD]    = { GC_SHURU, 0x568, 0x4de640u, ~7u, 6, "0x40d0e0 → 0x4de640" },
    [SS_TEXTINIT]  = { GC_SHTEXT, 0x550, 0x4df590u, ~7u, 4, "0x424537 → 0x4df590" },
    [SS_LOAD0]     = { GC_SHSPR, 0xd58, 0x4de640u, ~7u, 6, "0x424b45 → 0x4de640" },
    [SS_LOAD1]     = { GC_SHSPR, 0xd58, 0x4de640u, ~7u, 6, "0x424c07 → 0x4de640" },
    [SS_LOAD2]     = { GC_SHSPR, 0xd58, 0x4de640u, ~7u, 6, "0x424cad → 0x4de640" },
    [SS_LOAD4]     = { GC_SHSPR, 0xd58, 0x4de640u, ~7u, 6, "0x424d59 → 0x4de640" },
    [SS_LOAD3]     = { GC_SHSPR, 0xd58, 0x4de640u, ~7u, 6, "0x424dff → 0x4de640" },
};
static long g_ss[SS_N];
static uint32_t ss_gate(int site, uint32_t ecx, const uint32_t *a)
{
    const uint32_t e = mn_entry(SH_SITE[site].kind, SH_SITE[site].what);
    const uint32_t base = SH_SITE[site].mask ? ((e - 4u) & SH_SITE[site].mask) : e;
    g_ss[site]++;
    return gate_call(SH_SITE[site].fn, base - SH_SITE[site].depth + 4u * SH_SITE[site].n, ecx, a, SH_SITE[site].n);
}
#define SS_TEX(name, site) \
    static IDirect3DBaseTexture9 *name(const char *p, int32_t f, int32_t x, int32_t y, void *i, int32_t c) \
    { const uint32_t a[6] = { A(p), mn_u(f), mn_u(x), mn_u(y), A(i), mn_u(c) }; return (IDirect3DBaseTexture9 *)(uintptr_t)ss_gate(site, 0, a); }
/* gshop.c */
static void b_ss_stat(void) { ss_gate(SS_STAT, 0, NULL); }
static int32_t b_ss_font(void) { return (int32_t)ss_gate(SS_FONT, 0, NULL); }
static uint32_t b_ss_spr0(uint32_t set) { const uint32_t a[1] = { set }; return ss_gate(SS_SPR0, 0, a); }
static uint32_t b_ss_spr3(uint32_t set) { const uint32_t a[1] = { set }; return ss_gate(SS_SPR3, 0, a); }
SS_TEX(b_ss_texb, SS_TEXB)
SS_TEX(b_ss_texp, SS_TEXP)
static void b_ss_stats_input(void *p, ginput in) {}     /* 0x41c320: ret 34h */
static void b_ss_bgm(int32_t id, int32_t loop)
{ gc_push(GC_BGM, ((mn_entry(GC_SHOPEN, "0x49caa1 → 0x43df10") - 4u) & ~0x3fu) - 0x588u - 4u); bgm_play(id, loop); gc_pop(); }
/* gshopp.c */
static int32_t b_ss_listwarp(void *c, int32_t x, int32_t y, int32_t p, int32_t q)
{ const uint32_t a[4] = { mn_u(x), mn_u(y), mn_u(p), mn_u(q) }; return (int32_t)ss_gate(SS_LISTWARP, A(c), a); }
/* gshopu.c */
static void b_ss_topwarp(void *c, int32_t x, int32_t y, int32_t p, int32_t q)
{ const uint32_t a[4] = { mn_u(x), mn_u(y), mn_u(p), mn_u(q) }; ss_gate(SS_TOPWARP, A(c), a); }
static int32_t ss_blit(int site, rimage *d, const rimage *s, int32_t x, int32_t y, const int32_t *clip, const int32_t *r)
{ const uint32_t a[5] = { A(s), mn_u(x), mn_u(y), A(clip), A(r) }; return (int32_t)ss_gate(site, A(d), a); }
static int32_t b_ss_blit32(rimage *d, const rimage *s, int32_t x, int32_t y, const int32_t *c, const int32_t *r) { return ss_blit(SS_BLIT32, d, s, x, y, c, r); }
static void *b_ss_blit16(rimage *d, const rimage *s, int32_t x, int32_t y, const int32_t *c, const int32_t *r) { return (void *)(uintptr_t)ss_blit(SS_BLIT16, d, s, x, y, c, r); }
static void b_ss_free32(rimage *m) { ss_gate(SS_FREE32, A(m), NULL); }
static void b_ss_free16(rimage *m) { ss_gate(SS_FREE16, A(m), NULL); }
static void b_ss_freesrc(rimage *m) { ss_gate(SS_FREESRC, A(m), NULL); }
static void b_ss_freetex(void *h, int32_t l) { const uint32_t a[2] = { A(h), mn_u(l) }; ss_gate(SS_FREETEX, 0, a); }
static void b_ss_freesheet(void *h, int32_t l) { const uint32_t a[2] = { A(h), mn_u(l) }; ss_gate(SS_FREESHEET, 0, a); }
static HRESULT b_ss_urcreate(int32_t w, int32_t h, int32_t lv, int32_t us, int32_t fmt, int32_t pool, IDirect3DTexture9 **out)
{ const uint32_t a[7] = { mn_u(w), mn_u(h), mn_u(lv), mn_u(us), mn_u(fmt), mn_u(pool), A(out) }; return (HRESULT)ss_gate(SS_URCREATE, 0, a); }
static IDirect3DTexture9 *b_ss_urload(const char *p, int32_t f, int32_t x, int32_t y, void *i, int32_t c)
{ const uint32_t a[6] = { A(p), mn_u(f), mn_u(x), mn_u(y), A(i), mn_u(c) }; return (IDirect3DTexture9 *)(uintptr_t)ss_gate(SS_URLOAD, 0, a); }
static int32_t b_ss_textinit(rtext *t, HFONT font, uint32_t w, uint32_t h, uint8_t hires)
{ const uint32_t a[4] = { A(font), w, h, hires }; return (int32_t)ss_gate(SS_TEXTINIT, A(t), a); }
SS_TEX(b_ss_load0, SS_LOAD0)
SS_TEX(b_ss_load1, SS_LOAD1)
SS_TEX(b_ss_load2, SS_LOAD2)
SS_TEX(b_ss_load4, SS_LOAD4)
SS_TEX(b_ss_load3, SS_LOAD3)

static void gshop_bind(void)
{
    g_sw = (sw_refs){ (const int32_t *)(uintptr_t)0x5db224u, (const ginput *)(uintptr_t)0x5db228u, (int32_t *)(uintptr_t)0x5b8e80u,
                      (uint32_t *)(uintptr_t)0x5b8e7cu, (const struct gobj_vt *)(uintptr_t)0x533b24u,
                      (IDirect3DBaseTexture9 **)(uintptr_t)0x5b530cu, (IDirect3DBaseTexture9 **)(uintptr_t)0x5b5308u,
                      (const char *const (*)[2])(uintptr_t)0x568550u, (const int32_t *)(uintptr_t)0x5685e4u,
                      (const int32_t *const *)(uintptr_t)0x5685f8u, (const int32_t *)(uintptr_t)0x568624u,
                      (const int32_t *const *)(uintptr_t)0x568638u, (const sh_swordrec *)(uintptr_t)0x558278u,
                      (const rm_cslot *)(uintptr_t)0x559958u, (const rm_cslot *)(uintptr_t)0x559b08u };
    g_sw_calls = (sw_calls){ b_ss_stat, b_ss_font, b_ss_spr0, b_ss_spr3, b_ss_texb, b_ss_texp, b_ss_stats_input, b_ss_bgm };
    g_sp = (sp_refs){ (const int32_t *)(uintptr_t)0x578c28u, (const int32_t *)(uintptr_t)0x578c24u, (void *)(uintptr_t)0x578c18u,
                      (IDirect3DBaseTexture9 *const *)(uintptr_t)0x578940u, (rm_cslot *)(uintptr_t)0x559958u, (void *const *const *)(uintptr_t)0x55a010u };
    g_sp_calls = (sp_calls){ b_ss_listwarp };
    g_su = (su_refs){ (const int32_t *)(uintptr_t)0x578c28u, (const int32_t *)(uintptr_t)0x578c24u, (void *)(uintptr_t)0x578c18u,
                      (IDirect3DBaseTexture9 *const *)(uintptr_t)0x578940u, (su_slot *)(uintptr_t)0x559b08u, (su_sword *)(uintptr_t)0x558278u,
                      (const int32_t *)(uintptr_t)0x52da34u, (const int32_t *)(uintptr_t)0x52da5cu, (const int32_t (*)[2])(uintptr_t)0x52d68cu,
                      (const int32_t (*)[2])(uintptr_t)0x52d6b8u, (const char *const (*)[4])(uintptr_t)0x52d540u,
                      (const su_sprite_def *)(uintptr_t)0x52f400u, (const su_sprite_def *)(uintptr_t)0x52f698u,
                      (const void *)(uintptr_t)0x52bde8u, (const void *)(uintptr_t)0x52bdf8u, (const void *)(uintptr_t)0x52be08u };
    g_su_calls = (su_calls){ b_ss_topwarp, b_ss_blit32, b_ss_free32, b_ss_blit16, b_ss_free16, b_ss_freesrc, b_ss_freetex, b_ss_freesheet,
                             b_ss_urcreate, b_ss_urload, b_ss_textinit, b_ss_load0, b_ss_load1, b_ss_load2, b_ss_load4, b_ss_load3 };
}

/* the hooks (replace; entry hooks; contexts where gates hang off) */
static long g_shh[48];
#define P(i) ((void *)(uintptr_t)mn_arg(f, i))
#define I(i) ((int32_t)mn_arg(f, i))
static void rep_gsh(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    g_shh[f->h - &H[H_SH_FIRST]]++;
    switch (f->h - H) {
    case H_SH_TOGGLE: gc_push(GC_SHTOGGLE, f->esp); shop_toggle(I(0)); gc_pop(); break;
    case H_SH_NEW: f->r_eax = A(sh_wnd_new(o)); break;
    case H_SH_OPEN: gc_push(GC_SHOPEN, f->esp); f->r_eax = (uint32_t)sh_open(o, I(0)); gc_pop(); break;
    case H_SH_STEP: gc_push(GC_SHSTEP, f->esp); f->r_eax = (uint32_t)sh_step(o); gc_pop(); break;
    case H_SH_INFO:
        gc_push(GC_SHINFO, f->esp);
        f->r_eax = (uint32_t)sh_infobar(o, I(0), I(1), I(2), I(3), (uint8_t)f->a[4], I(5));
        gc_pop();
        break;
    case H_SH_INFO_R: f->r_eax = sh_infobar_reset(o); break;
    case H_SH_STATS_R: sh_stats_reset(o, I(0), I(1), f->a[2]); break;
    case H_SH_QTY_T: sh_qty_tint(o, I(0), (uint8_t)f->a[1], (uint8_t)f->a[2]); break;
    case H_SH_QTY_R: sh_qty_reset(o); break;
    case H_SH_QTY_U: sh_qty_update(o, mn_in(f), P(13), P(14), I(15), P(16)); break;
    case H_SH_P2_C: f->r_eax = A(sh_panel2_cursor(o, P(0))); break;
    case H_SH_P2_R: sh_panel2_reset(o); break;
    case H_SH_P2_U: sh_panel2_update(o, mn_in(f), P(13), P(14), I(15), (uint8_t)mn_arg(f, 16)); break;
    case H_SH_LIST_T: sh_list_tint(o, (uint8_t)f->a[0], (uint8_t)f->a[1]); break;
    case H_SH_LIST_R: sh_list_reset(o, I(0), P(1)); break;
    case H_SH_LIST_U: gc_push(GC_SHLIST, f->esp); sh_list_update(o, mn_in(f), P(13)); gc_pop(); break;
    case H_SH_C12_C: f->r_eax = A(sh_cgrid12_cursor(o, P(0))); break;
    case H_SH_C12_R: sh_cgrid12_reset(o); break;
    case H_SH_C12_U: sh_cgrid12_update(o, mn_in(f), P(13), I(14)); break;
    case H_SH_C4_C: f->r_eax = A(sh_cgrid4_rect(o, P(0))); break;
    case H_SH_C4_R: sh_cgrid4_reset(o); break;
    case H_SH_C4_U: sh_cgrid4_update(o, mn_in(f), P(13), I(14)); break;
    case H_SH_PN_R: f->r_eax = sh_panel_reset(o, P(0)); break;
    case H_SH_PN_U: sh_panel_update(o, mn_in(f), P(13)); break;
    case H_SH_PN_C: f->r_eax = A(sh_panel_rect(o, P(0))); break;
    case H_SH_TEXT: gc_push(GC_SHTEXT, f->esp); f->r_eax = (uint32_t)sh_chantext_init(); gc_pop(); break;
    case H_SH_SPR: gc_push(GC_SHSPR, f->esp); f->r_eax = (uint32_t)sh_sprite_load(f->a[0]); gc_pop(); break;
    case H_SH_TOP_S: f->r_eax = sh_top_set(o, I(0)); break;
    case H_SH_TOP_U: gc_push(GC_SHTOP, f->esp); sh_top_update(o, I(0), P(1), P(2), P(3), P(4), P(5), P(6), P(7)); gc_pop(); break;
    case H_SH_URF: gc_push(GC_SHURF, f->esp); sh_ures_frame(o); gc_pop(); break;
    case H_SH_UFREE: gc_push(GC_SHUFREE, f->esp); sh_ures_free(o); gc_pop(); break;
    case H_SH_URES_R: gc_push(GC_SHURES, f->esp); sh_uresult_reset(o); gc_pop(); break;
    case H_SH_URES_U: gc_push(GC_SHURU, f->esp); sh_uresult_update(o, mn_in(f), P(13), I(14), I(15)); gc_pop(); break;
    case H_SH_UP_U: sh_upanel_update(o, mn_in(f), P(13), P(14)); break;
    case H_SH_UP_C: f->r_eax = A(sh_upanel_rect(o, P(0))); break;
    case H_SH_UG_R: sh_upgrade_reset(o, P(0)); break;
    case H_SH_UG_U: sh_upgrade_update(o, mn_in(f), P(13)); break;
    default: f->r_eax = A(sh_upgrade_rect(o, P(0))); break;
    }
}
#undef P
#undef I
static void gshop_note(void)
{
    if (H[H_SH_FIRST].mode != 2) return;
    rh_log("hook-note shop: toggles %ld new %ld opens %ld steps %ld info %ld/%ld; retail-entered:", g_shh[0], g_shh[1], g_shh[2], g_shh[3],
           g_shh[4], g_shh[5]);
    for (int i = 6; i < H_SH_LAST - H_SH_FIRST + 1; i++) if (g_shh[i]) rh_log(" %s %ld;", H[H_SH_FIRST + i].name, g_shh[i]);
    rh_log("\nhook-note shop gates:");
    for (int i = 0; i < SS_N; i++) if (g_ss[i]) rh_log(" %s %ld;", SH_SITE[i].what, g_ss[i]);
    rh_log("\n");
}
