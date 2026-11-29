/* gteardown.h — the CRT's atexit teardowns of the game's statics (0x529ec0 .. 0x52a950) and the element destructors they hand the eh vector iterator. */
#pragma once
#include <stdint.h>
#include <windows.h>
#include "gobj.h"
#include "rtext.h"
#include "ani.h"
#include "gdtor.h"
#include "d3dbuf.h"
#include "crt_core.h"   /* crt_member_fn, crt_vec_dtor */

/* the MSVC 2008 std::vector<T*> (_SECURE_SCL): +0 the container proxy (operator new'd; *proxy = the vector), +0xC first,
 * +0x10 last, +0x14 end */
typedef struct gt_vec {
    void **proxy;                         /* +0x00 */
    uint32_t unk_04[2];
    void **first;                         /* +0x0c */
    void **last;                          /* +0x10 */
    void **end;                           /* +0x14 */
} gt_vec;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(gt_vec, first) == 0xc && __builtin_offsetof(gt_vec, end) == 0x14, "gt_vec");
#endif

typedef struct gteardown_refs {           /* retail globals (addresses in the comments); the 24 pools: g_gobj.pool (0x559d38),
                                           * the hit pools: g_gpools.hits (0x573548 [2]) */
    gt_vec *listeners;                    /* 0x56eeb0 Galaxy's listener objects */
    const uint8_t *galaxy;                /* 0x557840 Galaxy is up */
    uint32_t *timer_id;                   /* 0x56ef1c the sound timer's event id */
    int32_t *timer_users;                 /* 0x56ef14 timeBeginPeriod's count */
    const uint32_t *period_min;           /* 0x56ef0c TIMECAPS.wPeriodMin */
    rtext *text_a;                        /* 0x573468 the screen channels' text object */
    rtext *text_b;                        /* 0x57db48 */
    void *cams, *fogs, *entries;          /* 0x579708 / 0x5797b8 / 0x57980c the region managers */
    uint8_t *anis;                        /* 0x57a1d8 [0xef] × 0x20 (ani_file) */
    uint8_t *aso;                         /* 0x57bfb8 [0xa5] × 0x10 */
    uint8_t *items52;                     /* 0x57ca08 [8] × 0x34 */
    void *timer_font, *menu_font;         /* 0x57cba8 / 0x57d378 */
    void **arr;                           /* 0x5b9120 a new[] block */
    void *vfs;                            /* 0x5dac28 the archive VFS */
    gt_vec *vec_a, *vec_b;                /* 0x5db0e0 / 0x5db0f8 */
    void *thread;                         /* 0x5dd6d8 the sound thread object */
    CRITICAL_SECTION *lock;               /* 0x5dd6ec the sound lock */
    int32_t *locked;                      /* 0x5dd704 */
    void *eaxl;                           /* 0x5dd718 the EAX listener */
    d3dibuf *ib[4];                       /* 0x5e28e4 0x5e2908 0x5e289c 0x5e28c0 (0x52a880 0x52a890 0x52a940 0x52a950) */
    d3dvbuf *vb[8];                       /* 0x569e98 0x569ec0 0x569ee8 0x569f10 0x569f38 0x569f60 0x569f88 0x569fb0 (0x52a8c0 …) */
    uint8_t *bufs;                        /* 0x5e6130 [0xa] × 0x14 */
} gteardown_refs;
extern gteardown_refs g_gteardown;

typedef struct gteardown_calls {          /* one per retail call site, or a group of same-depth sites (rhost: gates / the ports) */
    void (*listeners_dtor)(gt_vec *v);    /* 0x529ec5 → 0x4bff70 (tail) */
    void (*listeners_clear)(gt_vec *v);   /* 0x4bffa9 → 0x4bef20 (depth 0x18) */
    void (*vec_free)(gt_vec *v);          /* 0x4bffb8 → 0x409860 (depth 0x18) */
    void (*vdelete)(void *o);             /* 0x4bef81 `push 1; call [vt]` (depth 0x10): the element's scalar deleting dtor */
    UINT (WINAPI *kill_event)(UINT id);   /* 0x529eda timeKillEvent */
    UINT (WINAPI *end_period)(UINT p);    /* 0x529f02 timeEndPeriod */
    void (*rt_release)(rtext *t);         /* 0x529f15 / 0x52a775 → 0x4df270 (tail) */
    void (*free)(void *p);                /* the pools' 0x4fb15f (_free), 2 per pool; 0x43455b 0x434567 */
    void (*aligned_free)(void *p);        /* the pools' 0x4fad2d (_aligned_free); 0x434570 */
    void (*vec_dtor)(uint8_t *p, uint32_t size, int32_t n, crt_member_fn dtor);   /* 0x52a6ae … → 0x4fb2c2 */
    crt_member_fn el_pool;                /* 0x52a6a0's element: 0x434550 */
    crt_member_fn el_ani;                 /* 0x52a6f0's: 0x445630 */
    crt_member_fn el_item52;              /* 0x52a710's: 0x445670 */
    crt_member_fn el_aso;                 /* 0x52a750's: 0x445d40 */
    crt_member_fn el_buf;                 /* 0x52a8a0's: 0x4d8ee0 */
    void (*cams_free)(void *m);           /* 0x52a6c5 → 0x43a220 (tail) */
    void (*fogs_free)(void *m);           /* 0x52a6d5 → 0x43b1f0 (tail) */
    void (*entries_free)(void *m);        /* 0x52a6e5 → 0x43a9e0 (tail) */
    void (*ani_free)(ani_file *f);        /* 0x445630 → 0x4010c0 (tail) */
    void (*item52_free)(void *p);         /* 0x445670 → 0x4ba630 (tail) */
    void (*empty)(void *p);               /* 0x52a735 / 0x52a745 → 0x42d000 (tail) */
    void (*delete_arr)(void *p);          /* 0x52a78a, 0x445d4b → 0x4f5e66 */
    void (*delete)(void *p);              /* 0x52a7ba 0x52a7e6 0x52a7fa 0x52a826, 0x409897 0x4098b3 → 0x4f5f4d */
    void (*vfs_release)(void *v);         /* 0x52a7a5 → 0x4d3440 (tail) */
    void (*thread_stop)(void *t);         /* 0x52a835 → 0x4eddd0 (tail) */
    void (WINAPI *leave)(CRITICAL_SECTION *cs);    /* 0x52a84e LeaveCriticalSection */
    void (WINAPI *delete_cs)(CRITICAL_SECTION *cs);   /* 0x52a863 DeleteCriticalSection */
    void (*eaxl_dtor)(void *l);           /* 0x52a875 → 0x4d6480 (tail) */
    void (*ib_release)(d3dibuf *b);       /* 0x52a885 … → 0x4e10e0 (tail) */
    void (*vb_release)(d3dvbuf *b);       /* 0x52a8c5 … → 0x4e10a0 (tail) */
} gteardown_calls;
extern gteardown_calls g_gteardown_calls;

/* ---- the atexit callbacks (cdecl, no arguments) */
void gt_listeners_exit(void);             /* FUN_00529ec0 */
void gt_timer_exit(void);                 /* FUN_00529ed0 */
void gt_text_a_exit(void);                /* FUN_00529f10 */
void gt_pool_exit(int k);                 /* FUN_00529f20 + 0x50·k, k < GP_N (24 copies) */
void gt_hits_exit(void);                  /* FUN_0052a6a0 */
void gt_cams_exit(void);                  /* FUN_0052a6c0 */
void gt_fogs_exit(void);                  /* FUN_0052a6d0 */
void gt_entries_exit(void);               /* FUN_0052a6e0 */
void gt_anis_exit(void);                  /* FUN_0052a6f0 */
void gt_items52_exit(void);               /* FUN_0052a710 */
void gt_timer_font_exit(void);            /* FUN_0052a730 */
void gt_menu_font_exit(void);             /* FUN_0052a740 */
void gt_aso_exit(void);                   /* FUN_0052a750 */
void gt_text_b_exit(void);                /* FUN_0052a770 */
void gt_arr_exit(void);                   /* FUN_0052a780 */
void gt_vfs_exit(void);                   /* FUN_0052a7a0 */
void gt_vec_a_exit(void);                 /* FUN_0052a7b0 */
void gt_vec_b_exit(void);                 /* FUN_0052a7f0 */
void gt_thread_exit(void);                /* FUN_0052a830 */
void gt_sound_lock_exit(void);            /* FUN_0052a840 */
void gt_eaxl_exit(void);                  /* FUN_0052a870 */
void gt_ib_exit(int k);                   /* FUN_0052a880 FUN_0052a890 FUN_0052a940 FUN_0052a950 (k: g_gteardown.ib's) */
void gt_bufs_exit(void);                  /* FUN_0052a8a0 */
void gt_vb_exit(int k);                   /* FUN_0052a8c0 … FUN_0052a930 (k = (va − 0x52a8c0) / 0x10) */

/* ---- the elements' destructors and the callees (thiscall in retail) */
void gt_pool_free(gpool *p);              /* FUN_00434550 */
void gt_arr_free(void *p);                /* FUN_00445d40 */
void gt_ani_fwd(ani_file *f);             /* FUN_00445630 */
void gt_item52_fwd(void *p);              /* FUN_00445670 */
void gt_empty(void *p);                   /* FUN_0042d000 */
void gt_listeners_dtor(gt_vec *v);        /* FUN_004bff70 */
void gt_vec_free(gt_vec *v);              /* FUN_00409860 */
void gt_listeners_clear(void *self);   /* FUN_004bef20 (thiscall): the shutdown 0x40a820 (src/gquit.c) and 0x4bff70 call it */
