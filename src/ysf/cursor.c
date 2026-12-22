/* ysf/cursor.c — see cursor.h. */
#include "ysf/cursor.h"
#include "crt.h"
#include "gmath.h"
#include "rinput.h"
#include "ysf/sysboot.h"

ycursor_refs g_ycursor;
ycursor_calls g_ycursor_calls;
static inline float f32(long double x) { volatile float v = (float)x; return v; }

/* FUN_00434c40 / YSF_00419c90: the cursor's angles the yaw, the mouse put 96 pixels from (320, 216) along -yaw (truncated) */
void ycursor_turn(rcursor *o, float yaw)
{
    o->angle = yaw;
    o->angle_scr = yaw;
    const float na = f32(-(long double)yaw);
    const int32_t y = crt_ftol(x87_fsin(na) * 96.0 + 216.0);
    const int32_t x = crt_ftol(x87_fcos(na) * 96.0 + 320.0);
    cursor_put(x, y, 0);
    o->m[0] = f32((long double)x);
    o->m[1] = f32((long double)y);
}

/* YSF_00419d80 (Ys VI: in 0x434e80): the mouse's limits, the clip over the scale */
void ycursor_limits(rcursor *o)
{
    o->lo[0] = f32((long double)o->clip[0] / o->scale[0]);
    o->hi[0] = f32(((long double)o->clip[2] + o->clip[0]) / o->scale[0]);
    o->lo[1] = f32((long double)o->clip[1] / o->scale[1]);
    o->hi[1] = f32(((long double)o->clip[3] + o->clip[1]) / o->scale[1]);
}

/* YSF_0041a0c0: atan2 as a float */
float yatan2(float y, float x) { return f32(crt_atan2(y, x)); }

/* YSF_0041a0e0: the flash's two colours, their alpha dropped */
void yflash_colors(uint32_t a, uint32_t b)
{
    *g_ycursor.flash_a = a & 0xffffffu;
    *g_ycursor.flash_b = b & 0xffffffu;
}
