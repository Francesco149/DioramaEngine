/* rh_gplatform.inc — included by rh_hooks.c after rh_msvccrt.inc (standalone step 4): the Steam / Galaxy layer
 * (src/gplatform.c: the start-up 0x408180 — app_init's gate 0x40a373 lands on its row —, the version test 0x406670, the
 * stats 0x4c03c0, the achievement query 0x4bfc80), the model / track element destructors the eh vector destructor
 * iterator calls by VA (src/gmodel.c 0x4e62a0 / 0x4e6170) and the jmp 0x46f600 → anim_ctl_reset (the bosses' controller
 * arrays: the same port, the entry's ESP is 0x4e85a0's). Entry hooks, no gates: the CRT's ports, retail's IAT, the DLLs'
 * delay-load slots read at each call, the unported platform glue at its VAs (reached only with the DLLs). */
#include "gplatform.h"
#include "crt_stdio.h"
#include "crt_locale.h"
#include "gtarec.h"
static long g_plh[12];
#define PV(T, va) ((T)(uintptr_t)(va))
#define SLOT(T, va) (*(T const *)(uintptr_t)(va))
typedef uint8_t (*pl_u8_fn)(void);
typedef void *(*pl_p_fn)(void);
typedef void *(*pl_pp_fn)(void *);
static uint8_t b_pl_steam_init(void) { return SLOT(pl_u8_fn, 0x56ec6cu)(); }
static void *b_pl_steam_ctx(void *k) { return SLOT(pl_pp_fn, 0x56ec48u)(k); }
static void *b_pl_galaxy_create(void) { return SLOT(pl_p_fn, 0x56ec3cu)(); }
static void *b_pl_galaxy_get(void) { return SLOT(pl_p_fn, 0x56ec38u)(); }
static void *b_pl_fopen(const char *n, const char *m) { return crt_fopen(n, m); }
static int32_t b_pl_fclose(void *f) { return crt_fclose(f); }
static void *b_pl_new(uint32_t n) { return crt_new(n); }

/* the records file 0x441b40 / 0x441e10 (GC_TASAVE: their entry ESP E; push ebp; and esp, ~7; 3 pushes; sub 3D8h; 4 pushes:
 * the body ESP B = ((E − 4) & ~7) − 0x3F4 — every gated call pushes its arguments from B) */
static uint32_t tr_sp(const char *what)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_TASAVE) rh_fatal("gates: %s outside the records file's save", what);
    g_plh[10]++;
    return ((g_gc_esp[g_gc_n - 1] - 4u) & ~7u) - 0x3f4u;
}
static int32_t b_tr_path(char *o, uint8_t h) { const uint32_t a[2] = { A(o), h }; return (int32_t)gate_call(0x4c72b0u, tr_sp("→ 0x4c72b0"), 0, a, 2); }
static int32_t b_tr_create(gfile *f, const char *p, uint32_t at) { const uint32_t a[2] = { A(p), at }; return (int32_t)gate_call(0x4c1870u, tr_sp("→ 0x4c1870"), A(f), a, 2); }
static int32_t b_tr_write(gfile *f, const void *b, uint32_t n, uint32_t *d) { const uint32_t a[3] = { A(b), n, A(d) }; return (int32_t)gate_call(0x4c1ba0u, tr_sp("→ 0x4c1ba0"), A(f), a, 3); }
static uint32_t b_tr_dtor(gfile *f) { return gate_call(0x4c1da0u, tr_sp("→ 0x4c1da0"), A(f), NULL, 0); }
static void gplatform_bind(void)
{
    gplatform_refs *r = &g_gplatform;
    r->steam = PV(uint8_t *, 0x56eeacu);
    r->galaxy = PV(uint8_t *, 0x56eeadu);
    r->steam_off = PV(uint8_t *, 0x56eeaeu);
    r->galaxy_on = PV(uint8_t *, 0x557840u);
    r->cloud1 = PV(uint32_t *, 0x5b9558u);
    r->stats_obj = PV(uint32_t *, 0x5b955cu);
    r->cloud2 = PV(uint32_t *, 0x5b9554u);
    r->lang = PV(int32_t *, 0x55783cu);
    r->hwnd = PV(const HWND *, 0x56eea4u);
    r->steam_ctx_key = PV(void *, 0x557710u);
    r->galaxy_id = PV(char *const *, 0x55787cu);
    r->galaxy_secret = PV(char *const *, 0x557880u);
    r->ach_list = PV(void *, 0x56eeb0u);
    r->stat_items = PV(const char *const *, 0x568e50u);
    r->stat_emel = PV(const char *const *, 0x568e38u);
    r->items = PV(const int32_t *, 0x579ac8u);
    r->emel = PV(const int32_t *, 0x579b98u);
    r->stat_buf = PV(char *, 0x5b9150u);
    r->ach_time = PV(void *, 0x5b9550u);
    gplatform_calls *c = &g_gplatform_calls;
    c->fopen_ = b_pl_fopen;
    c->fclose_ = b_pl_fclose;
    c->sprintf_ = crt_sprintf;
    c->stricmp_ = crt_stricmp_x;
    c->new_ = b_pl_new;
    c->is_debugger = SLOT(__typeof__(c->is_debugger), 0x52b26cu);
    c->ver_mask = SLOT(__typeof__(c->ver_mask), 0x52b2a4u);
    c->ver_verify = SLOT(__typeof__(c->ver_verify), 0x52b238u);
    c->set_title = SLOT(__typeof__(c->set_title), 0x52b31cu);
    c->steam_init = b_pl_steam_init;
    c->steam_ctx = b_pl_steam_ctx;
    c->galaxy_create = b_pl_galaxy_create;
    c->galaxy_get = b_pl_galaxy_get;
    c->stats_ctor = PV(__typeof__(c->stats_ctor), 0x4c1510u);
    c->ach_list_init = PV(__typeof__(c->ach_list_init), 0x4c0920u);
    c->stat_get = PV(__typeof__(c->stat_get), 0x4bfdf0u);
    c->stat_set = PV(__typeof__(c->stat_set), 0x4bfa80u);
    c->stats_store = PV(__typeof__(c->stats_store), 0x4bc040u);
    c->ach_set = PV(__typeof__(c->ach_set), 0x4bfb80u);
    c->ach_flush = PV(__typeof__(c->ach_flush), 0x4bffd0u);
    c->galaxy_user = PV(__typeof__(c->galaxy_user), 0x4bb420u);
    c->galaxy_stats = PV(__typeof__(c->galaxy_stats), 0x4bb440u);
    c->str_ctor = PV(__typeof__(c->str_ctor), 0x4bf000u);
    c->str_tidy = PV(__typeof__(c->str_tidy), 0x409620u);
    g_mdl_dtor_calls.aligned_free = crt_aligned_free;
    g_gtarec = (gtarec_refs){ PV(void *const *, 0x5b9558u), PV(void *const *, 0x5b9554u), PV(const uint8_t *, 0x56ed8cu),
                              { PV(const uint32_t *, 0x530768u), PV(const uint32_t *, 0x530790u) },
                              { PV(const uint32_t *, 0x530728u), PV(const uint32_t *, 0x53077cu) },
                              { PV(const uint8_t *, 0x577a50u), PV(const uint8_t *, 0x5777c8u) } };
    g_gtarec_calls = (gtarec_calls){ b_tr_path, b_tr_create, b_tr_write, b_tr_dtor, SLOT(__typeof__(g_gtarec_calls.msgbox), 0x52b308u) };
}
#undef PV
#undef SLOT
static void rep_gplatform(hframe *f)
{
    const uint32_t *a = f->a;
    switch (f->h->va) {
    case 0x408180u: g_plh[0]++; f->r_eax = platform_startup(); break;
    case 0x406670u: g_plh[1]++; f->r_eax = os_at_least((uint16_t)a[0], (uint16_t)a[1], (uint16_t)a[2]); break;
    case 0x4c03c0u: g_plh[2]++; f->r_eax = platform_stats() ? 0 : f->eax; break;      /* none: EAX as it came */
    case 0x4bfc80u: g_plh[3]++;                                      /* AL; the rest: `lea eax, [ebp−0xC]` (no platform) */
        f->r_eax = ((f->esp - 0x10u) & ~0xffu) | platform_ach_get((const char *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1]); break;
    case 0x4e62a0u: g_plh[4]++; mdl_model_dtor((mdl_model *)(uintptr_t)f->ecx); break;
    case 0x4e6170u: g_plh[5]++; mdl_track_dtor((ranim_track *)(uintptr_t)f->ecx); break;
    case 0x46f600u: g_plh[6]++; gc_push(GC_GR_CTLRESET, f->esp); anim_ctl_reset((void *)(uintptr_t)f->ecx); gc_pop(); f->r_eax = f->ecx; break;
    case 0x441b40u: g_plh[7]++; gc_push(GC_TASAVE, f->esp); ta_records_save(); gc_pop(); break;
    case 0x441e10u: g_plh[8]++; gc_push(GC_TASAVE, f->esp); ta_records_cat_save(); gc_pop(); break;
    case 0x4c7520u: g_plh[9]++; ta_key_decode((uint8_t *)(uintptr_t)a[0], (const uint32_t *)(uintptr_t)a[1], (int32_t)a[2]); break;
    default: rh_fatal("rep_gplatform: no port for %08x", f->h->va);
    }
}
static void gplatform_note(void)
{
    long any = 0;
    for (int i = 0; i < 11; i++) any |= g_plh[i];
    if (!any) return;
    rh_log("hook-note platform: startup %ld os %ld stats %ld ach %ld; model dtor %ld track dtor %ld; ctl reset (0x46f600) %ld; records saved %ld / %ld (key %ld, gates %ld)\n",
           g_plh[0], g_plh[1], g_plh[2], g_plh[3], g_plh[4], g_plh[5], g_plh[6], g_plh[7], g_plh[8], g_plh[9], g_plh[10]);
}
