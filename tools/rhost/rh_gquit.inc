/* rh_gquit.inc — the game's shutdown 0x40a820 (src/gquit.c): retail's globals / imports bound into the port's refs, and the rows' dispatch (rh_gquit_rows.h).
 * Entry hooks on all 21 (the CRT's doexit / eh vector destructor and the title's menu reach some by VA; 0x4099b0, std::string
 * assign(ptr, n), lands on ginifile.c's ms_assign under GI_ASSIGN's context from every retail caller). Contexts: each row with
 * ported callees pushes GC_GQ_BASE + its GQ_K_* (its entry ESP); the port's GQ_E edges push the callee's (the caller's −
 * depth − 4; a tail jump: the caller's) as the kind its own hook pushes (GC_USP, GC_GI_FIRST + GI_*, GC_OBJRESET, GC_GCAMS,
 * GC_RCREL, GC_G2_PURGE). Retail gates (not yet integrated, sibling packages): the platform teardown 0x4cfa60 and Galaxy's
 * listeners 0x4bef20 at 0x40a820's depth 0x158. Imports through retail's IAT (PostMessageA read at each call: rhost's
 * override), Steam / Galaxy through their delay-load slots, the CRT's free / _aligned_free / sprintf: the ports. */
#include "gquit.h"
#include "gsstp.h"
#include "crt_core.h"
#include "crt_stdio.h"
#define GC_GQ_BASE 0x51000u               /* the package's own context kinds (outside rh_hooks.c's GC_ enum) */
static const uint32_t GQ_GC[GQ_K_N - GQ_K_OWN_N] = {
    [GQ_K_USP - GQ_K_OWN_N] = GC_USP,
    [GQ_K_GI_INIT - GQ_K_OWN_N] = GC_GI_FIRST + GI_INIT, [GQ_K_GI_LOAD - GQ_K_OWN_N] = GC_GI_FIRST + GI_LOAD,
    [GQ_K_GI_SAVE - GQ_K_OWN_N] = GC_GI_FIRST + GI_SAVE, [GQ_K_GI_FREE - GQ_K_OWN_N] = GC_GI_FIRST + GI_FREE,
    [GQ_K_GI_SELECT - GQ_K_OWN_N] = GC_GI_FIRST + GI_SELECT, [GQ_K_GI_SINT - GQ_K_OWN_N] = GC_GI_FIRST + GI_SINT,
    [GQ_K_GI_SSTR - GQ_K_OWN_N] = GC_GI_FIRST + GI_SSTR, [GQ_K_GI_FIND - GQ_K_OWN_N] = GC_GI_FIRST + GI_FIND,
    [GQ_K_GI_ITEM - GQ_K_OWN_N] = GC_GI_FIRST + GI_ITEM, [GQ_K_GI_ASSIGN - GQ_K_OWN_N] = GC_GI_FIRST + GI_ASSIGN,
    [GQ_K_OBJRESET - GQ_K_OWN_N] = GC_OBJRESET, [GQ_K_GCAMS - GQ_K_OWN_N] = GC_GCAMS, [GQ_K_RCREL - GQ_K_OWN_N] = GC_RCREL,
    [GQ_K_PURGE - GQ_K_OWN_N] = GC_G2_PURGE,
};
static long g_gqh[24], g_gqe[GQ_K_N], g_gqg[4];   /* rows / edges / gates (a debugger's counters) */
static int gq_own_top(void)
{
    if (!g_gc_n) return -1;
    const uint32_t k = g_gc_kind[g_gc_n - 1];
    return k >= GC_GQ_BASE && k < GC_GQ_BASE + GQ_K_OWN_N ? (int)(k - GC_GQ_BASE) : -1;
}
static void b_gq_enter(int k, uint32_t depth)
{
    if (gq_own_top() < 0) rh_fatal("gquit: an edge to %d outside the package (context %d)", k, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_gqe[k]++;
    gc_push(k < GQ_K_OWN_N ? GC_GQ_BASE + (uint32_t)k : GQ_GC[k - GQ_K_OWN_N], g_gc_esp[g_gc_n - 1] - depth - 4u);
    g_gi_ax[g_gc_n - 1] = 0;
}
static void b_gq_leave(void) { gc_pop(); }
static uint32_t gq_e(int k, const char *what)
{
    if (gq_own_top() != k) rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    return g_gc_esp[g_gc_n - 1];
}
static void b_gq_platform(void) { g_gqg[0]++; gate_call(0x4cfa60u, gq_e(GQ_K_SHUT, "0x40a93e → 0x4cfa60") - 0x158u, 0, NULL, 0); }   /* integration: → gq_platform_teardown */
static void b_gq_listeners(void *self) { g_gqg[1]++; gate_call(0x4bef20u, gq_e(GQ_K_SHUT, "0x40a9f3 → 0x4bef20") - 0x158u, A(self), NULL, 0); }   /* integration: → gt_listeners_clear */
#define SLOT(T, va) (*(T const volatile *)(uintptr_t)(va))
typedef void (*gq_v_fn)(void);
typedef void *(*gq_p_fn)(void);
static void b_gq_steam_shutdown(void) { g_gqg[2]++; SLOT(gq_v_fn, 0x56ec58u)(); }
static void *b_gq_galaxy_get(void) { g_gqg[3]++; return SLOT(gq_p_fn, 0x56ec38u)(); }
static void b_gq_galaxy_reset(void) { SLOT(gq_v_fn, 0x56ec40u)(); }
static BOOL WINAPI b_gq_post(HWND w, UINT m, WPARAM wp, LPARAM lp) { return SLOT(__typeof__(g_gquit_calls.post), 0x52b358u)(w, m, wp, lp); }   /* [0x52b358] PostMessageA */
static void gsstp_bind(void)
{
#define GS_IAT(f, va) g_gsstp_calls.f = *(__typeof__(g_gsstp_calls.f) *)(uintptr_t)(va)
    g_gsstp.port = (uint32_t *)(uintptr_t)0x56ec88u;
    g_gsstp.addr = (char *)(uintptr_t)0x56ec8cu;
    GS_IAT(open_mutex, 0x52b154u); GS_IAT(close, 0x52b240u); GS_IAT(find, 0x52b304u); GS_IAT(create, 0x52b23cu);
    GS_IAT(atom_add, 0x52b244u); GS_IAT(send, 0x52b300u); GS_IAT(atom_del, 0x52b298u); GS_IAT(fg_get, 0x52b374u);
    GS_IAT(thread_of, 0x52b370u); GS_IAT(attach, 0x52b36cu); GS_IAT(spi, 0x52b368u); GS_IAT(fg_set, 0x52b360u);
    GS_IAT(ws_startup, 0x52b3d4u); GS_IAT(ws_cleanup, 0x52b3d8u); GS_IAT(ws_socket, 0x52b3dcu); GS_IAT(ws_inet_addr, 0x52b3e0u);
    GS_IAT(ws_gethost, 0x52b3bcu); GS_IAT(ws_htons, 0x52b3d0u); GS_IAT(ws_connect, 0x52b3ccu); GS_IAT(ws_send, 0x52b3e4u);
    GS_IAT(ws_recv, 0x52b3c4u); GS_IAT(ws_shutdown, 0x52b3c0u); GS_IAT(ws_close, 0x52b3c8u);
#undef GS_IAT
}
static void gquit_bind(void)
{
    gsstp_bind();
    gquit_calls *c = &g_gquit_calls;
#define IAT(T, va) (*(T *const *)(uintptr_t)(va))
    c->enter = b_gq_enter; c->leave = b_gq_leave;
    c->version = IAT(__typeof__(*c->version), 0x52b2a0u);
    c->ime_assoc = IAT(__typeof__(*c->ime_assoc), 0x52b070u);
    c->platform = b_gq_platform;
    c->is_window = IAT(__typeof__(*c->is_window), 0x52b2ecu);
    c->show = IAT(__typeof__(*c->show), 0x52b338u);
    c->cursor = IAT(__typeof__(*c->cursor), 0x52b34cu);
    c->module = IAT(__typeof__(*c->module), 0x52b274u);
    c->unregister = IAT(__typeof__(*c->unregister), 0x52b2e8u);
    c->mutex_release = IAT(__typeof__(*c->mutex_release), 0x52b210u);
    c->close = IAT(__typeof__(*c->close), 0x52b240u);
    c->co_uninit = IAT(__typeof__(*c->co_uninit), 0x52b470u);
    c->steam_shutdown = b_gq_steam_shutdown; c->listeners_clear = b_gq_listeners;
    c->galaxy_get = b_gq_galaxy_get; c->galaxy_reset = b_gq_galaxy_reset;
    c->sprintf_ = crt_sprintf;
    c->delete_object = IAT(__typeof__(*c->delete_object), 0x52b054u);
    c->free_ = crt_free; c->aligned_free = crt_aligned_free;
    c->post = b_gq_post;
#undef IAT
#define GV(T, va) ((T)(uintptr_t)(va))
    gquit_refs *r = &g_gquit;
    r->eng_blocks[0] = GV(void **, 0x5dab50u); r->eng_blocks[1] = GV(void **, 0x5dab5cu);
    r->eng_blocks[2] = GV(void **, 0x5dab64u); r->eng_blocks[3] = GV(void **, 0x5dab74u);
    r->blk_577cf0 = GV(void **, 0x577cf0u);
    r->menu_text = GV(struct rtext *, 0x57db48u);
    r->cams = GV(void *, 0x579708u);
    r->cut = GV(gq_cut *, 0x5797b8u);
    r->zones = GV(void **, 0x57980cu);
    static const uint32_t b6[6] = { 0x578a90u, 0x578a94u, 0x578a98u, 0x578a9cu, 0x578bf0u, 0x578bfcu };
    for (int i = 0; i < 6; i++) r->blocks6[i] = GV(void **, b6[i]);
    r->items20 = GV(gq_item20 **, 0x578a70u);
    r->subst[0] = GV(void **, 0x5a0894u); r->subst[1] = GV(void **, 0x5a0890u);
    r->swords = GV(gq_sword *, 0x57ca08u);
    r->recs16 = GV(uint8_t *, 0x57bfbcu);
    r->anis = GV(uint8_t *, 0x57a1d8u);
    r->res_tex = GV(void **, 0x578064u);
    r->res_mdl = GV(void **, 0x577d34u);
    r->font = GV(HFONT *, 0x577790u);
    r->osaka_en = GV(const char *, 0x52cc48u); r->osaka_ja = GV(const char *, 0x52cc28u);
#undef GV
}
#undef SLOT
/* app_main's port (rh_gapp.inc b_am_shutdown, 0x40ab20): the shutdown's entry ESP */
static void gq_rh_shutdown(uint32_t entry) { gc_push(GC_GQ_BASE + GQ_K_SHUT, entry); gq_shutdown(); gc_pop(); }
static void rep_gquit(hframe *f)
{
    const uint32_t *a = f->a; (void)a;
    void *o = (void *)(uintptr_t)f->ecx;
#define P(i) ((void *)(uintptr_t)a[i])
#define U(x) ((uint32_t)(uintptr_t)(x))
#define CTX(k, expr) do { gc_push(GC_GQ_BASE + (k), f->esp); g_gi_ax[g_gc_n - 1] = 0; expr; gc_pop(); } while (0)
    g_gqh[f->h - &H[H_GQUIT_FIRST]]++;
    switch (f->h->va) {
    case 0x40a820u: CTX(GQ_K_SHUT, gq_shutdown()); break;
    case 0x4086c0u: CTX(GQ_K_KCFG, gq_cfg_kernel((cini *)P(0))); break;
    case 0x4084c0u: CTX(GQ_K_GCFG, gq_cfg_game((cini *)P(0))); break;
    case 0x4c9040u: CTX(GQ_K_HAS, f->r_eax = gq_ini_has((cini *)o, (const char *)P(0))); break;
    case 0x4cb410u: { float v; memcpy(&v, &a[1], 4); CTX(GQ_K_SFLT, f->r_eax = U(gq_ini_set_float((cini *)o, (const char *)P(0), v))); break; }
    case 0x4099b0u: gc_push(GC_GI_FIRST + GI_ASSIGN, f->esp); g_gi_ax[g_gc_n - 1] = 0;
                    f->r_eax = U(ms_assign((ms_string *)o, (const char *)P(0), a[1])); gc_pop(); break;
    case 0x4cb8a0u: CTX(GQ_K_SBYTE, f->r_eax = U(gq_ini_set_byte((cini *)o, (const char *)P(0), (uint8_t)a[1], (int32_t)a[2]))); break;
    case 0x40ad20u: gq_dev_lose(); break;
    case 0x4cc4d0u: gq_eng_free(); break;
    case 0x446080u: CTX(GQ_K_TABLES, gq_tables_free()); break;
    case 0x426d20u: gq_items20_free(); break;
    case 0x42fed0u: gq_swords_free(); break;
    case 0x4ba630u: gq_sword_free((gq_sword *)o); break;
    case 0x43a220u: CTX(GQ_K_CAMS, gq_cams_free(o)); break;
    case 0x43a9e0u: gq_zones_free((void **)o); break;
    case 0x43b1f0u: gq_cut_free((gq_cut *)o); break;
    case 0x443fd0u: CTX(GQ_K_RTAB, gq_res_tex_free()); break;
    case 0x444000u: CTX(GQ_K_MTAB, gq_res_mdl_free()); break;
    case 0x446fd0u: gq_subst_free(); break;
    case 0x433810u: gq_pools_free(); break;
    case 0x4984d0u: f->r_eax = (uint32_t)gq_title_exit(); break;
    case 0x4ba200u: f->r_eax = (uint32_t)sstp_running(); break;
    case 0x406150u: f->r_eax = sstp_addr(); break;
    case 0x407310u: f->r_eax = (f->r_eax & ~0xffu) | crash_report((const char *)P(0)); break;
    case 0x4c7370u: window_force_front((HWND)P(0)); break;
    case 0x4ba4f0u: f->r_eax = U(sstp_send((const char *)P(0))); break;
    case 0x4ba240u: f->r_eax = U(sstp_post((const char *)P(0), (uint16_t)a[1], (const char *)P(2), (const char *)P(3), (const char *)P(4))); break;
    default: rh_fatal("rep_gquit: no row %08x", f->h->va);
    }
#undef CTX
#undef P
#undef U
}
