/* ysf/cache.h — the resource cache where Felghana's code differs from Ys VI's (gcache.h): the record's release and the walks that inline
 * it, the lists' end; the triangle lists' and the global buffers' (de)structors. */
#pragma once
#include "gcache.h"

typedef struct rcy_calls {
    int32_t (*load_tex)(rc_rec *r, const rc_texparam *p);   /* 0x5194e3 → 0x51eea0 (ECX p, the record on the stack) */
    int32_t (*restore_tex)(rc_rec *r, const rc_texparam *p);   /* 0x519114 → 0x51eea0 */
    void (*mdl_free)(void *m);                              /* 0x5196e8 → 0x523f90 (ECX the model) */
    void (*mdl_free_empty)(void *m);                        /* 0x518e6b */
    void (*mdl_free_purge)(void *m);                        /* 0x518fc0 */
    void (*aligned_free)(void *p);                          /* 0x53196e */
} rcy_calls;
extern rcy_calls g_rcy_calls;

void rc_rec_free(rc_rec *r);                                /* YSF_005196d0 */
void rc_quit(void);                                         /* YSF_00518d90 */
void rc_empty(int32_t list);                                /* YSF_00518df0 */
void rc_purge_resident(void);                               /* YSF_00518ef0 */
void rc_restore_all(void);                                  /* YSF_00519080 */
void rc_lose_all(void);                                     /* YSF_00519180 */
void rc_list_dtor(rc_list *l);                              /* YSF_00519790 */
rc_iter *rc_begin(rc_iter *out, const rc_list *l);          /* YSF_00519930 */
rc_iter *rc_end(rc_iter *out, const rc_list *l);            /* YSF_00519950 */
void rc_tl_ctor(uint32_t *t);                               /* YSF_0051a160 */
void rc_tl_free(uint32_t *t);                               /* YSF_0051a180 */
