/* ysf/gdraw.c — see gdraw.h. pool_alloc / pool_free (gobj.c) serve this area's copies: YSF_00411ed0, YSF_00411fd0 (the pool 0x58ed14),
 * YSF_00412050 (any pool: ECX). */
#include "ysf/gdraw.h"
#include <math.h>
#include <string.h>
#include "rdevice.h"
#include "rview.h"
#include "rxform.h"

/* YSF_004120b0: the billboard matrix at pos (its translation row, the dwords as they are), and its shader constants */
void ybillboard_at(const float *pos)
{
    memcpy(&g_view->billboard._41, pos, 12);
    rs_upload_world(&g_view->billboard);
}

/* FUN_00427600 / YSF_00412110: one vertex-shader constant */
void yvsc_set1(uint32_t reg, const float *v) { IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, reg, v, 1); }

/* YSF_00412130: floor of a float, a float */
float yfloor(float v)
{
    volatile float r = (float)floor((double)v);
    return r;
}
