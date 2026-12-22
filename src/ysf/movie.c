/* ysf/movie.c — see ysf/movie.h. */
#include "ysf/movie.h"
#include "rdevice.h"

/* YSF_0040bf90 (EDX n): the device's DrawPrimitive */
HRESULT rs_draw_primitive(uint32_t type, uint32_t start, uint32_t n)
{
    return IDirect3DDevice9_DrawPrimitive(g_rd->dev, (D3DPRIMITIVETYPE)type, start, n);
}
