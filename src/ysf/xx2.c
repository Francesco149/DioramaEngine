/* ysf/xx2.c — see ysf/xx2.h. */
#include "ysf/xx2.h"
#include "gobj.h"
#include <string.h>

yxx_calls g_yxx_calls;
static inline float xf32(long double x) { volatile float v = (float)x; return v; }

/* FUN_004b1fd0 / YSF_004f5ee0: the projectile, a GoXx set up from the 22 arguments; the spec is 5 dwords longer than Ys VI's, zero; no result */
void *xx_projectile(gplayer *owner, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz, float f10,
                    float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19, float f20,
                    float f21, float f22)
{
    struct { gxx_proj_spec s; uint8_t more[0x14]; } sp;
    _Static_assert(sizeof sp == 0x7c, "31 dwords");
    void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    gxx *o = slot ? xx_new(slot) : 0;
    if (!o) return 0;
    memset(&sp, 0, sizeof sp);
    sp.s.owner = owner;
    sp.s.b = b;
    sp.s.kind = kind;
    memcpy(&sp.s.pos[0], &x, 4);
    memcpy(&sp.s.pos[1], &y, 4);
    memcpy(&sp.s.pos[2], &z, 4);
    memcpy(&sp.s.d[0], &dx, 4);
    memcpy(&sp.s.d[1], &dy, 4);
    memcpy(&sp.s.d[2], &dz, 4);
    sp.s.f10 = xf32(f10);
    sp.s.f11 = xf32(f11);
    sp.s.f12 = xf32(f12);
    sp.s.f13 = xf32(f13);
    sp.s.f14 = xf32(f14);
    sp.s.i15 = i15;
    sp.s.i16 = i16;
    sp.s.i17 = i17;
    sp.s.f18 = xf32(f18);
    sp.s.f19 = xf32(f19);
    sp.s.f20 = xf32(f20);
    sp.s.f21 = xf32(f21);
    sp.s.f22 = xf32(f22);
    g_yxx_calls.proj_setup(o, &sp);
    return 0;
}
