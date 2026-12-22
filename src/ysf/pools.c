/* ysf/pools.c — see ysf/pools.h. */
#include "ysf/pools.h"
#include <string.h>

ypool_crt g_ypool_crt;

/* YSF_004187b0 (thiscall): a pool's static constructor (its flags left) */
gpool *ypool_init(gpool *p)
{
    p->base = NULL;
    p->slots = NULL;
    p->live = NULL;
    p->n = 0;
    p->low = 0;
    p->cap = 0;
    p->align = 16;
    p->block = NULL;
    return p;
}

/* YSF_004175e0 YSF_00417720 YSF_00417860 YSF_004179a0 YSF_00417ae0 YSF_00417c20 YSF_00417d60 YSF_00417ea0 YSF_00417fe0 YSF_00418120
 * YSF_00418260 YSF_004183a0 YSF_004184e0 YSF_00418620 YSF_00418760 YSF_004189b0 YSF_00418af0 YSF_00418c30 YSF_00418d70 YSF_00418eb0
 * YSF_00418ff0 YSF_00419130 YSF_00419270 YSF_004193b0
 * YSF_004187d0 (thiscall; Ys VI 0x432c90; the others one per class, the pool's address folded in): a built pool's memory freed */
void ypool_quit(gpool *p)
{
    if (!p->slots) return;
    g_ypool_crt.free(p->slots);
    g_ypool_crt.free(p->live - 1);
    g_ypool_crt.aligned_free(p->block);
    p->slots = NULL;
    p->live = NULL;
    p->base = NULL;
}

/* YSF_004173f0: the 24 pools and the two hit-record pools freed, the built flag down */
void ypools_quit(void)
{
    for (int k = 0; k < GP_N; k++) ypool_quit(&g_gobj.pool[k]);
    for (int k = 0; k < 2; k++) ypool_quit(&g_gpools.hits[k]);
    *g_gpools.built = 0;
}
