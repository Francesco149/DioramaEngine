/* rh_gteardown.inc — the CRT's atexit teardowns of the game's statics (src/gteardown.c): retail's globals / imports bound into the port's refs, and the rows' dispatch (rh_gteardown_rows.h).
 * Every row an entry hook (doexit / the eh vector iterator call them by VA); a row's context (GC_GT) = its entry ESP e. Calls
 * into retail (the other packages' callees — integration: → port — and this set's own rows, entered by VA so each row runs
 * where retail's call would) through gt_call: a retail call gate at e + off when e is on retail's stack (the tail calls
 * `mov ecx, o; jmp f`: e + 4; 0x4bff70's body: e − 0x18; 0x4bef20's: e − 0x10), a plain call otherwise (the ported doexit /
 * iterator call from the hook stack). The CRT's callees: the ports (crt_*.c); the ported rt_release / ani_free /
 * d3d*buf_release: direct; the imports: retail's IAT. */
#include "gteardown.h"
enum { GC_GT = 0x4754 };                  /* this row set's context kind (beside rh_hooks.c's enum) */
static long g_gtdh[GTEARDOWN_N], g_gtdg[12];
static uint32_t gt_call(int k, uint32_t va, int32_t off, const void *o, int n, uint32_t arg)
{
    uint32_t e = (g_gc_n && g_gc_kind[g_gc_n - 1] == GC_GT) ? g_gc_esp[g_gc_n - 1] : 0;
    g_gtdg[k]++;
    if (e >= RETAIL_STACK_LO) return gate_call(va, e + (uint32_t)off, A(o), &arg, n);
    if (n) return ((uint32_t (__attribute__((thiscall)) *)(const void *, uint32_t))(uintptr_t)va)(o, arg);
    return ((uint32_t (__attribute__((thiscall)) *)(const void *))(uintptr_t)va)(o);
}
static void b_gtd_ldtor(gt_vec *v) { gt_call(0, 0x4bff70u, 4, v, 0, 0); }            /* 0x529ec5 (tail) */
static void b_gtd_lclear(gt_vec *v) { gt_call(1, 0x4bef20u, -0x18, v, 0, 0); }       /* 0x4bffa9 */
static void b_gtd_vfree(gt_vec *v) { gt_call(1, 0x409860u, -0x18, v, 0, 0); }        /* 0x4bffb8 */
static void b_gtd_vdel(void *o) { gt_call(2, **(uint32_t **)o, -0x10, o, 1, 1); }    /* 0x4bef81 `push 1; call [vt]` */
static void b_gtd_cams(void *m) { gt_call(3, 0x43a220u, 4, m, 0, 0); }               /* integration: → port (0x52a6c5) */
static void b_gtd_fogs(void *m) { gt_call(3, 0x43b1f0u, 4, m, 0, 0); }               /* integration: → port (0x52a6d5) */
static void b_gtd_entries(void *m) { gt_call(3, 0x43a9e0u, 4, m, 0, 0); }            /* integration: → port (0x52a6e5) */
static void b_gtd_item52(void *p) { gt_call(4, 0x4ba630u, 4, p, 0, 0); }             /* integration: → port (0x445670) */
static void b_gtd_empty(void *p) { gt_call(5, 0x42d000u, 4, p, 0, 0); }              /* 0x52a735 / 0x52a745 (tail) */
static void b_gtd_vfs(void *v) { gt_call(6, 0x4d3440u, 4, v, 0, 0); }                /* integration: → port (0x52a7a5) */
static void b_gtd_thread(void *t) { gt_call(7, 0x4eddd0u, 4, t, 0, 0); }             /* integration: → port (0x52a835) */
static void b_gtd_eaxl(void *l) { gt_call(8, 0x4d6480u, 4, l, 0, 0); }               /* integration: → port (0x52a875) */
static void gteardown_bind(void)
{
    gteardown_refs *r = &g_gteardown;
#define V(T, va) ((T)(uintptr_t)(va))
    r->listeners = V(gt_vec *, 0x56eeb0u); r->galaxy = V(const uint8_t *, 0x557840u);
    r->timer_id = V(uint32_t *, 0x56ef1cu); r->timer_users = V(int32_t *, 0x56ef14u); r->period_min = V(const uint32_t *, 0x56ef0cu);
    r->text_a = V(rtext *, 0x573468u); r->text_b = V(rtext *, 0x57db48u);
    r->cams = V(void *, 0x579708u); r->fogs = V(void *, 0x5797b8u); r->entries = V(void *, 0x57980cu);
    r->anis = V(uint8_t *, 0x57a1d8u); r->aso = V(uint8_t *, 0x57bfb8u); r->items52 = V(uint8_t *, 0x57ca08u);
    r->timer_font = V(void *, 0x57cba8u); r->menu_font = V(void *, 0x57d378u); r->arr = V(void **, 0x5b9120u);
    r->vfs = V(void *, 0x5dac28u); r->vec_a = V(gt_vec *, 0x5db0e0u); r->vec_b = V(gt_vec *, 0x5db0f8u);
    r->thread = V(void *, 0x5dd6d8u); r->lock = V(CRITICAL_SECTION *, 0x5dd6ecu); r->locked = V(int32_t *, 0x5dd704u);
    r->eaxl = V(void *, 0x5dd718u);
    static const uint32_t ib[4] = { 0x5e28e4u, 0x5e2908u, 0x5e289cu, 0x5e28c0u };
    static const uint32_t vb[8] = { 0x569e98u, 0x569ec0u, 0x569ee8u, 0x569f10u, 0x569f38u, 0x569f60u, 0x569f88u, 0x569fb0u };
    for (int i = 0; i < 4; i++) r->ib[i] = V(d3dibuf *, ib[i]);
    for (int i = 0; i < 8; i++) r->vb[i] = V(d3dvbuf *, vb[i]);
    r->bufs = V(uint8_t *, 0x5e6130u);
    gteardown_calls *c = &g_gteardown_calls;
    c->listeners_dtor = b_gtd_ldtor; c->listeners_clear = b_gtd_lclear; c->vec_free = b_gtd_vfree; c->vdelete = b_gtd_vdel;
    c->kill_event = *(UINT (WINAPI *const *)(UINT))(uintptr_t)0x52b3a0u;
    c->end_period = *(UINT (WINAPI *const *)(UINT))(uintptr_t)0x52b3b4u;
    c->free = crt_free; c->aligned_free = crt_aligned_free; c->vec_dtor = crt_vec_dtor;
    c->delete = crt_delete; c->delete_arr = crt_delete_arr;
    /* the iterator's element callbacks: retail's VAs (what retail passes; this set's rows land on the ports, 0x4d8ee0 —
     * integration: → port — stays retail) */
    c->el_pool = V(crt_member_fn, 0x434550u); c->el_ani = V(crt_member_fn, 0x445630u); c->el_item52 = V(crt_member_fn, 0x445670u);
    c->el_aso = V(crt_member_fn, 0x445d40u); c->el_buf = V(crt_member_fn, 0x4d8ee0u);
    c->cams_free = b_gtd_cams; c->fogs_free = b_gtd_fogs; c->entries_free = b_gtd_entries; c->item52_free = b_gtd_item52;
    c->empty = b_gtd_empty; c->vfs_release = b_gtd_vfs; c->thread_stop = b_gtd_thread; c->eaxl_dtor = b_gtd_eaxl;
    c->leave = *(void (WINAPI *const *)(CRITICAL_SECTION *))(uintptr_t)0x52b0fcu;
    c->delete_cs = *(void (WINAPI *const *)(CRITICAL_SECTION *))(uintptr_t)0x52b100u;
    /* rt_release, ani_free, d3dibuf_release, d3dvbuf_release: the port's defaults */
#undef V
}
static void rep_gteardown(hframe *f)
{
    const uint32_t va = f->h->va;
    void *o = (void *)(uintptr_t)f->ecx;
    g_gtdh[f->h - &H[H_GTEARDOWN_FIRST]]++;
    gc_push(GC_GT, f->esp);
    if (va >= 0x529f20u && va <= 0x52a650u && (va - 0x529f20u) % 0x50u == 0) gt_pool_exit((int)((va - 0x529f20u) / 0x50u));
    else if (va >= 0x52a8c0u && va <= 0x52a930u && (va & 0xfu) == 0) gt_vb_exit((int)((va - 0x52a8c0u) >> 4));
    else switch (va) {
    case 0x529ec0u: gt_listeners_exit(); break;
    case 0x529ed0u: gt_timer_exit(); break;
    case 0x529f10u: gt_text_a_exit(); break;
    case 0x52a6a0u: gt_hits_exit(); break;
    case 0x52a6c0u: gt_cams_exit(); break;
    case 0x52a6d0u: gt_fogs_exit(); break;
    case 0x52a6e0u: gt_entries_exit(); break;
    case 0x52a6f0u: gt_anis_exit(); break;
    case 0x52a710u: gt_items52_exit(); break;
    case 0x52a730u: gt_timer_font_exit(); break;
    case 0x52a740u: gt_menu_font_exit(); break;
    case 0x52a750u: gt_aso_exit(); break;
    case 0x52a770u: gt_text_b_exit(); break;
    case 0x52a780u: gt_arr_exit(); break;
    case 0x52a7a0u: gt_vfs_exit(); break;
    case 0x52a7b0u: gt_vec_a_exit(); break;
    case 0x52a7f0u: gt_vec_b_exit(); break;
    case 0x52a830u: gt_thread_exit(); break;
    case 0x52a840u: gt_sound_lock_exit(); break;
    case 0x52a870u: gt_eaxl_exit(); break;
    case 0x52a880u: gt_ib_exit(0); break;
    case 0x52a890u: gt_ib_exit(1); break;
    case 0x52a940u: gt_ib_exit(2); break;
    case 0x52a950u: gt_ib_exit(3); break;
    case 0x52a8a0u: gt_bufs_exit(); break;
    case 0x434550u: gt_pool_free((gpool *)o); break;
    case 0x445d40u: gt_arr_free(o); break;
    case 0x445630u: gt_ani_fwd((ani_file *)o); break;
    case 0x445670u: gt_item52_fwd(o); break;
    case 0x42d000u: gt_empty(o); break;
    case 0x4bff70u: gt_listeners_dtor((gt_vec *)o); break;
    case 0x409860u: gt_vec_free((gt_vec *)o); break;
    case 0x4bef20u: gt_listeners_clear(o); break;
    default: rh_fatal("rep_gteardown: no row %08x", va);
    }
    gc_pop();
}
