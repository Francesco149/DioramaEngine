/* gaim.c — the vector turn and the throw's aim (gaim.h), from the asm. x87: every intermediate stays in a register
 * (long double here, rounded by the thread's precision control — the same control word under rhost); `f32` marks each
 * float store; the doubles stored and reloaded (fst qword) are exact. */
#include "gaim.h"
#include <d3dx9math.h>
#include "crt.h"
#include "crtm.h"
#include "gmath.h"
#include "rgoxx.h"
#include "genemy_c.h"

static inline float f32(long double x) { volatile float v = (float)x; return v; }

/* FUN_0041f8a0 / YSF_0040a9b0 (push ebp; and esp,~0Fh; sub esp,8Ch): d = to − from (each a float); the axis c = d × v (c0 = d1·v2 − v1·d2,
 * c1 = d2·v0 − d0·v2, c2 = d0·v1 − d1·v0, floats), c and d made unit (0x4039a0, in place); the angle = acos(v1·d1 + v0·d0
 * + d2·v2) (__CIacos 0x4fa710; the dot a float, the angle a float); max > angle (fcomp: test 41h; unordered keeps max) →
 * max = angle; s = sin max, c = cos max (0x41f710 / 0x41f720: floats); k = 1 − c in a register; the rotation about c by max
 * (row-major, the products in retail's order), D3DXVec3Transform(v) → its xyz made unit into out */
void aim_turn(float *out, const float *from, const float *v, const float *to, float max)
{
    float d[3], C[3], M[16];
    d[0] = f32((long double)to[0] - from[0]);
    d[1] = f32((long double)to[1] - from[1]);
    d[2] = f32((long double)to[2] - from[2]);
    C[0] = f32((long double)d[1] * v[2] - (long double)v[1] * d[2]);
    C[1] = f32((long double)d[2] * v[0] - (long double)d[0] * v[2]);
    C[2] = f32((long double)d[0] * v[1] - (long double)d[1] * v[0]);
    vec3_normalize(C, C);
    vec3_normalize(d, d);
    const float dot = f32((long double)v[1] * d[1] + (long double)v[0] * d[0] + (long double)d[2] * v[2]);
    const float ang = f32(crt_ci_acos(dot));
    if (max > ang) max = ang;
    const float s = f32(x87_fsin(max)), c = f32(x87_fcos(max));
    const long double k = 1.0L - (long double)c;
    const long double t = (long double)C[1] * C[0] * k;               /* (C1·C0)·k */
    const long double c2s = (long double)C[2] * s;
    const long double u = (long double)C[2] * C[0] * k;               /* (C2·C0)·k (fstp qword: exact) */
    const long double c1s = (long double)C[1] * s;                    /* (fst qword: exact) */
    const long double w = (long double)C[1] * C[2] * k;               /* (C1·C2)·k */
    const long double c0s = (long double)C[0] * s;
    M[0] = f32((long double)C[0] * C[0] * k + c);
    M[1] = f32(t - c2s);
    M[2] = f32(c1s + u);
    M[3] = 0.0f;
    M[4] = f32(t + c2s);
    M[5] = f32((long double)C[1] * C[1] * k + c);
    M[6] = f32(w - c0s);
    M[7] = 0.0f;
    M[8] = f32(u - c1s);
    M[9] = f32(w + c0s);
    M[10] = f32((long double)C[2] * C[2] * k + c);
    M[11] = M[12] = M[13] = M[14] = 0.0f;
    M[15] = 1.0f;
    D3DXVECTOR4 r;
    D3DXVec3Transform(&r, (const D3DXVECTOR3 *)v, (const D3DXMATRIX *)M);
    vec3_normalize(out, &r.x);
}

#ifndef DE_GAME_YSF   /* Felghana: aim_turn */
/* FUN_0041fdc0 (sub esp,18h; the argument slots reused as temporaries): d = to − from (floats); h = d2² + d0² (a float), r =
 * its table root; q = r·r + d1² (a float); P = ((r·g)·r)·d1; b = −P − (d1·(d1 + d1))·a·a − ((a·a)·r)·r (a float); the
 * constant term cc = r·((((g·(0.25·g))·r)·r)·r) + (a·(P·a) + (((d1²·a)·a)·a)·a) (a float); the discriminant D = b² −
 * cc·(4·q) (a float); 0 > D → 0 (NaN goes on); k = 0.5 / q (a float), sD its table root; x1 = (sD − b)·k, x2 = k·(−b − sD)
 * (floats); the root t: not high → x2 > x1 ? x1 : x2, high → x2 < x1 ? x1 : x2 (unordered: x2), a float; 0 > t → 0; d's
 * (x, 0, z) made unit (0x41f810), the turn (0x41f8a0) of it from (0, 0, 0) toward (0, 1, 0) (.data 0x569a88) by
 * asin(root(t) / a) (__CIasin 0x4fa860; the quotient and the angle floats) into out; 1 */
uint8_t aim_throw(float *out, float speed, float g, const float *from, const float *to, uint8_t high)
{
    static const float up[3] = { 0.0f, 1.0f, 0.0f };                  /* .data 0x569a88 (read only) */
    float d[3];
    const long double a = speed;
    d[0] = f32((long double)to[0] - from[0]);
    d[1] = f32((long double)to[1] - from[1]);
    d[2] = f32((long double)to[2] - from[2]);
    const float h = f32((long double)d[2] * d[2] + (long double)d[0] * d[0]);
    const long double d1s = (long double)d[1] * d[1];
    const float r = sqrt_tab(h);
    const float q = f32((long double)r * r + d1s);
    const long double P = (long double)r * g * r * d[1];
    const long double Y = (long double)d[1] * ((long double)d[1] + d[1]) * a * a;
    const float b = f32(-P - Y - a * a * r * r);
    const long double E = d1s * a * a * a * a;
    const long double F = a * (P * a);
    const long double G = (long double)g * (0.25 * (long double)g);   /* qword .rdata 0x52ec78 */
    const float cc = f32((long double)r * (G * r * r * r) + (F + E));
    const float D = f32((long double)b * b - (long double)cc * (4.0 * (long double)q));   /* qword 0x52e8e8 */
    if (0.0f > D) return 0;
    const float k = f32(0.5 / (long double)q);                        /* qword 0x52dab8 */
    const float sD = sqrt_tab(D);
    const float x1 = f32(((long double)sD - b) * k);
    const float x2 = f32((long double)k * (-(long double)b - sD));
    float t;
    if (!high) t = x2 > x1 ? x1 : x2;
    else t = x2 < x1 ? x1 : x2;
    if (0.0f > t) return 0;
    const float st = sqrt_tab(t);
    vec_xz_unit(d, d);
    const float zero[3] = { 0.0f, 0.0f, 0.0f };                       /* .rdata 0x537390 */
    const float ratio = f32((long double)st / speed);
    const float ang = f32(crt_ci_asin(ratio));
    aim_turn(out, zero, d, up, ang);
    return 1;
}

/* FUN_00434ba0 (cdecl; st0): atan2(y, x) through the CRT (_CIatan2 0x4fb33a: st1 y, st0 x), stored as a float and reloaded */
float atan2_f(float y, float x)
{
    return f32(crt_atan2(y, x));
}
#endif
