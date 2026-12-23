/* ysf/drawlist.c — see ysf/drawlist.h. */
#include "ysf/drawlist.h"
#include <string.h>

dly_refs g_dly;

/* the pacer fell behind (Ys VI's 0x4d3bf0; Felghana: inlined in YSF_00517530): the devices' state and the input slots zeroed, the key
 * repeat's count 0 */
void pacer_lag_reset(void)
{
    memset(g_dly.dev, 0, 0x2c0);
    memset(g_dly.slots, 0, 0x68);
    *g_dly.rep_n = 0;
}

/* YSF_004c3a50: n indices into the index ring: locked, copied, unlocked; 0: no memory */
uint8_t yibuf_put(struct d3dibuf *b, const uint16_t *src, uint32_t n, uint32_t *start)
{
    void *p = d3dibuf_lock_ring(b, n, start, 2 * b->pos, 2 * n);
    if (!p) return 0;
    memcpy(p, src, 2 * n);
    d3dibuf_unlock(b);
    return 1;
}
