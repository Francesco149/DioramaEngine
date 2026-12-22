/* ysf/scndata.c — see ysf/scndata.h. */
#include "ysf/scndata.h"
#include "gobj.h"

/* YSF_004255a0 (ESI id): the live actor whose script id (+0x168) is id, or NULL */
gplayer *yactor_by_id(int32_t id)
{
    const uint32_t n = g_gobj.pool[GP_ACTOR].n;
    void *const *live = g_gobj.pool[GP_ACTOR].live;
    for (uint32_t i = 0; i < n; i++)
        if (*(const int32_t *)((const uint8_t *)live[i] + 0x168) == id) return (gplayer *)live[i];
    return 0;
}
