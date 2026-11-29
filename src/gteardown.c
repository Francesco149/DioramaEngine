/* gteardown.c — see gteardown.h. The CRT's doexit runs these last-registered-first (rhost: each by its retail VA, an entry
 * hook). Tail calls (`mov ecx, obj; jmp f`) are calls here. The _SECURE_SCL checks (_invalid_parameter_noinfo 0x4fbf0e)
 * never fire on a well-formed vector: not ported (as gcache.h). */
#include "gteardown.h"
#include "gquit.h"
#include "gquitdev.h"
#include <stdlib.h>
#include <string.h>
#include <malloc.h>

/* ---- port defaults: private statics; the pools are the port's own (g_gobj.pool / g_gpools.hits) */
static gt_vec s_listeners, s_vec_a, s_vec_b;
static uint8_t s_galaxy;
static uint32_t s_timer_id, s_period_min;
static int32_t s_timer_users, s_locked;
static rtext s_text_a, s_text_b;
static uint8_t s_anis[0xef * 0x20], s_aso[0xa5 * 0x10], s_items52[8 * 0x34], s_bufs[0xa * 0x14];
static void *s_arr;
static CRITICAL_SECTION s_lock;
static d3dibuf s_ib[4];
static d3dvbuf s_vb[8];
gteardown_refs g_gteardown = {
    &s_listeners, &s_galaxy, &s_timer_id, &s_timer_users, &s_period_min, &s_text_a, &s_text_b, NULL, NULL, NULL,
    s_anis, s_aso, s_items52, NULL, NULL, &s_arr, NULL, &s_vec_a, &s_vec_b, NULL, &s_lock, &s_locked, NULL,
    { &s_ib[0], &s_ib[1], &s_ib[2], &s_ib[3] },
    { &s_vb[0], &s_vb[1], &s_vb[2], &s_vb[3], &s_vb[4], &s_vb[5], &s_vb[6], &s_vb[7] },
    s_bufs };

static void vdelete_port(void *o)
{
    typedef void *(__attribute__((thiscall)) *sdd_fn)(void *self, uint32_t flags);
    (*(sdd_fn *)*(void **)o)(o, 1);       /* vt[0]: the scalar deleting destructor */
}
static void op_delete(void *p) { free(p); }     /* 0x4f5f4d: the port's blocks are malloc's */
static void op_delete_arr(void *p) { free(p); } /* 0x4f5e66 */
static void rt_rel(rtext *t) { rt_release(t); }
static void ani_rel(ani_file *f) { ani_free(f); }
/* the callees the quit packages port (src/gquit.c, src/gquitdev.c): the region managers' frees 0x43a220 / 0x43b1f0 / 0x43a9e0,
 * 0x4ba630, the VFS's 0x4d3440, the sound thread's stop 0x4eddd0, the EAX listener's 0x4d6480, the stream buffers' 0x4d8ee0 */
static void cams_free(void *m) { gq_cams_free(m); }
static void fogs_free(void *m) { gq_cut_free((gq_cut *)m); }
static void entries_free(void *m) { gq_zones_free((void **)m); }
static void item52_free(void *p) { gq_sword_free((gq_sword *)p); }
static void vfs_release(void *v) { gqd_vfs_release((nnk_vfs *)v); }
static void thread_stop(void *t) { gqd_thread_stop_inf((gm_thread *)t); }
static void eaxl_dtor(void *l) { gqd_eaxl_dtor((gm_eaxl *)l); }
static void __attribute__((thiscall)) el_buf(void *p) { gqd_tl_free_thunk((gqd_tl *)p); }
static void __attribute__((thiscall)) el_pool(void *p) { gt_pool_free((gpool *)p); }
static void __attribute__((thiscall)) el_ani(void *p) { gt_ani_fwd((ani_file *)p); }
static void __attribute__((thiscall)) el_item52(void *p) { gt_item52_fwd(p); }
static void __attribute__((thiscall)) el_aso(void *p) { gt_arr_free(p); }
static void lclear(gt_vec *v) { gt_listeners_clear(v); }
static void ib_rel(d3dibuf *b) { d3dibuf_release(b); }
static void vb_rel(d3dvbuf *b) { d3dvbuf_release(b); }
gteardown_calls g_gteardown_calls = {
    gt_listeners_dtor, lclear, gt_vec_free, vdelete_port,
    timeKillEvent, timeEndPeriod, rt_rel, free, _aligned_free, crt_vec_dtor,
    el_pool, el_ani, el_item52, el_aso, el_buf,
    cams_free, fogs_free, entries_free, ani_rel, item52_free, gt_empty, op_delete_arr, op_delete,
    vfs_release, thread_stop, LeaveCriticalSection, DeleteCriticalSection, eaxl_dtor, ib_rel, vb_rel };

#define R (&g_gteardown)
#define K (&g_gteardown_calls)

/* ================================================================ the element destructors / callees */

/* FUN_00434550 (thiscall): a mempool's teardown — with slot pointers: _free(slots), _free(live − 1: the block's sentinel
 * dword), _aligned_free(block); then slots, live, base = 0 */
static void pl_teardown(gpool *p)
{
    if (!p->slots) return;
    K->free(p->slots);                                       /* 0x43455b */
    K->free((uint8_t *)p->live - 4);                         /* 0x434567 */
    K->aligned_free(p->block);                               /* 0x434570 */
    p->slots = 0;
    p->live = 0;
    p->base = 0;
}
void gt_pool_free(gpool *p) { pl_teardown(p); }

/* FUN_00445d40 (thiscall): delete[] +4 (with one), +4 = 0 */
void gt_arr_free(void *p)
{
    void **a = (void **)((uint8_t *)p + 4);
    if (!*a) return;
    K->delete_arr(*a);                                       /* 0x445d4b */
    *a = 0;
}

/* FUN_00445630 (thiscall): jmp ani_free 0x4010c0 */
void gt_ani_fwd(ani_file *f) { K->ani_free(f); }

/* FUN_00445670 (thiscall): jmp 0x4ba630 */
void gt_item52_fwd(void *p) { K->item52_free(p); }

/* FUN_0042d000: `ret` */
void gt_empty(void *p) { (void)p; }

/* FUN_00409860 (thiscall; an SEH frame): the vector's destructor — delete first (with one); first, last, end = 0; delete the
 * proxy */
static void vec_free(gt_vec *v)
{
    if (v->first) K->delete(v->first);                       /* 0x409897 */
    v->first = 0;
    v->last = 0;
    v->end = 0;
    K->delete(v->proxy);                                     /* 0x4098b3 */
}
void gt_vec_free(gt_vec *v) { vec_free(v); }

/* FUN_004bef20 (thiscall): with Galaxy up, erase the listeners from the front until empty — each element (non-null) gets its
 * scalar deleting destructor (vt[0], 1), the rest moved down one (memmove_s 0x4f728a: sizes equal), last −= 4 */
void gt_listeners_clear(void *self)
{
    gt_vec *v = (gt_vec *)self;
    if (!*R->galaxy) return;
    void **it = v->first;
    while (it != v->last) {
        if (*it) K->vdelete(*it);                            /* 0x4bef81 */
        const int32_t n = (int32_t)(v->last - (it + 1));
        if (n > 0) memmove(it, it + 1, 4u * (uint32_t)n);    /* 0x4bef9a */
        v->last--;
    }
}

/* FUN_004bff70 (thiscall; an SEH frame): the listeners' vector destructor — cleared (0x4bef20) when Galaxy is up, then freed
 * (0x409860) */
void gt_listeners_dtor(gt_vec *v)
{
    if (*R->galaxy) K->listeners_clear(v);                   /* 0x4bffa9 */
    K->vec_free(v);                                          /* 0x4bffb8 */
}

/* ================================================================ the atexit callbacks */

/* FUN_00529ec0: the listeners' vector 0x56eeb0 (0x4bff70) */
void gt_listeners_exit(void) { K->listeners_dtor(R->listeners); }

/* FUN_00529ed0: the sound timer — a live event killed (timeKillEvent) and its id 0; the period's users (> 0) down one, at 0
 * timeEndPeriod(wPeriodMin) */
void gt_timer_exit(void)
{
    if (*R->timer_id) {
        K->kill_event(*R->timer_id);                         /* 0x529eda */
        *R->timer_id = 0;
    }
    if (*R->timer_users > 0 && --*R->timer_users == 0) K->end_period(*R->period_min);   /* 0x529f02 */
}

/* FUN_00529f10: the text object 0x573468 (0x4df270) */
void gt_text_a_exit(void) { K->rt_release(R->text_a); }

/* FUN_00529f20 FUN_00529f70 FUN_00529fc0 FUN_0052a010 FUN_0052a060 FUN_0052a0b0 FUN_0052a100 FUN_0052a150 FUN_0052a1a0
 * FUN_0052a1f0 FUN_0052a240 FUN_0052a290 FUN_0052a2e0 FUN_0052a330 FUN_0052a380 FUN_0052a3d0 FUN_0052a420 FUN_0052a470
 * FUN_0052a4c0 FUN_0052a510 FUN_0052a560 FUN_0052a5b0 FUN_0052a600 FUN_0052a650: pool k (0x559d38 + 0x24·k) torn down —
 * 0x434550 inlined, byte for byte the same pattern in all 24 */
void gt_pool_exit(int k) { pl_teardown(&g_gobj.pool[k]); }

/* FUN_0052a6a0: the hit pools 0x573548 [2] × 0x24 (the iterator, 0x434550) */
void gt_hits_exit(void) { K->vec_dtor((uint8_t *)g_gpools.hits, 0x24, 2, K->el_pool); }

/* FUN_0052a6c0 / FUN_0052a6d0 / FUN_0052a6e0: the region managers (0x43a220 / 0x43b1f0 / 0x43a9e0) */
void gt_cams_exit(void) { K->cams_free(R->cams); }
void gt_fogs_exit(void) { K->fogs_free(R->fogs); }
void gt_entries_exit(void) { K->entries_free(R->entries); }

/* FUN_0052a6f0: the .ani files 0x57a1d8 [0xef] × 0x20 (0x445630) */
void gt_anis_exit(void) { K->vec_dtor(R->anis, 0x20, 0xef, K->el_ani); }

/* FUN_0052a710: 0x57ca08 [8] × 0x34 (0x445670) */
void gt_items52_exit(void) { K->vec_dtor(R->items52, 0x34, 8, K->el_item52); }

/* FUN_0052a730 / FUN_0052a740: the timer font 0x57cba8 / the menus' 0x57d378 (0x42d000: `ret`) */
void gt_timer_font_exit(void) { K->empty(R->timer_font); }
void gt_menu_font_exit(void) { K->empty(R->menu_font); }

/* FUN_0052a750: the .aso entries 0x57bfb8 [0xa5] × 0x10 (0x445d40) */
void gt_aso_exit(void) { K->vec_dtor(R->aso, 0x10, 0xa5, K->el_aso); }

/* FUN_0052a770: the text object 0x57db48 (0x4df270) */
void gt_text_b_exit(void) { K->rt_release(R->text_b); }

/* FUN_0052a780: 0x5b9120 delete[]d (with one) and 0 */
void gt_arr_exit(void)
{
    if (!*R->arr) return;
    K->delete_arr(*R->arr);                                  /* 0x52a78a */
    *R->arr = 0;
}

/* FUN_0052a7a0: the archive VFS 0x5dac28 (0x4d3440 → nnk_release 0x4d30f0) */
void gt_vfs_exit(void) { K->vfs_release(R->vfs); }

/* FUN_0052a7b0 / FUN_0052a7f0: the vectors 0x5db0e0 / 0x5db0f8 — 0x409860 inlined (no SEH frame) */
void gt_vec_a_exit(void) { vec_free(R->vec_a); }
void gt_vec_b_exit(void) { vec_free(R->vec_b); }

/* FUN_0052a830: the sound thread object 0x5dd6d8 (0x4eddd0: stop, wait forever) */
void gt_thread_exit(void) { K->thread_stop(R->thread); }

/* FUN_0052a840: the sound lock 0x5dd6ec — left when held (0x5dd704, then 0), deleted */
void gt_sound_lock_exit(void)
{
    if (*R->locked) {
        K->leave(R->lock);                                   /* 0x52a84e */
        *R->locked = 0;
    }
    K->delete_cs(R->lock);                                   /* 0x52a863 */
}

/* FUN_0052a870: the EAX listener 0x5dd718 (0x4d6480) */
void gt_eaxl_exit(void) { K->eaxl_dtor(R->eaxl); }

/* FUN_0052a880 FUN_0052a890 FUN_0052a940 FUN_0052a950: an index buffer (0x4e10e0) */
void gt_ib_exit(int k) { K->ib_release(R->ib[k]); }

/* FUN_0052a8a0: 0x5e6130 [0xa] × 0x14 (0x4d8ee0) */
void gt_bufs_exit(void) { K->vec_dtor(R->bufs, 0x14, 0xa, K->el_buf); }

/* FUN_0052a8c0 FUN_0052a8d0 FUN_0052a8e0 FUN_0052a8f0 FUN_0052a900 FUN_0052a910 FUN_0052a920 FUN_0052a930: a vertex buffer
 * (0x4e10a0) */
void gt_vb_exit(int k) { K->vb_release(R->vb[k]); }
