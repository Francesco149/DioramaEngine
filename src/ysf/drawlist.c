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
