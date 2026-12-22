/* gmath.c — small game math helpers. See gmath.h. x87: retail's comparisons (NaN paths included). */
#include "gmath.h"
#include "crt.h"
#include "crtm.h"
#include "rtext.h"

/* FUN_004c6460 / YSF_00509ec0: move *v toward target by step (up while below it, else down), stopping on it; 1 when *v
 * is (now) the target. NaN anywhere: down, and not reached. */
uint8_t approach(float *v, float target, float step)
{
    if (target == *v) return 1;
    if (*v < target) {
        float n = *v + step;
        *v = n;
        if (!(n >= target)) return 0;
    } else {
        float n = *v - step;
        *v = n;
        if (!(n <= target)) return 0;
    }
    *v = target;
    return 1;
}

/* FUN_004e2e10 / YSF_0051f650: 1 / sqrt(x) (the CRT's fsqrt at the caller's precision, stored; the quotient stored), 0 when the root
 * is 0 (NaN: NaN). __CIsqrt 0x4fd1d0 (start_5 0x4fd1ed) reports two inputs through _startOneArgErrorHandling 0x50bc17 →
 * _87except 0x51e77f → errno EDOM 33 (0x50f0a7): below 0 (a negative finite or −inf; not −0: type 1, the indefinite
 * tbyte 0x56cfb0 = what fsqrt makes) and a NaN (the float load quiets it: 0x50bc8c type 7, which _87except turns into
 * _DOMAIN). The result is fsqrt's either way (galba-roa-hard f3553: a NaN in) */
float inv_sqrt(float x)
{
    if ((x < 0.0f || x != x) && g_crtm_errno) *g_crtm_errno() = 33;
    volatile float s = (float)__builtin_sqrtl(x);
    if (s == 0.0f) return 0.0f;
    volatile float r = (float)(1.0L / s);
    return r;
}

static inline float f32(long double x) { volatile float v = (float)x; return v; }

/* FUN_004e5650 / YSF_00523740: with a = 1 / (1 − t), b = 1 / t (stored), t², t³ (stored): t·a + (t²·((3 − 2a) − b) + ((a − 2) + b)·t³) */
float ease(float t)
{
    const long double T = t;
    const float t2 = f32(T * T);
    const float a = f32(1.0L / (1.0L - T));
    const float b = f32(1.0L / T);
    const float t3 = f32((long double)t2 * T);
    const long double A = ((long double)a - 2.0) + b;            /* .rdata 0x52e900 */
    const long double B = (3.0 - 2.0 * (long double)a) - b;      /* 0x52ddc0 */
    return f32(T * a + ((long double)t2 * B + A * t3));
}

/* FUN_004393e0 / YSF_0041f430: 0 at or below 0, 1 at or above 1, else ease(t) (NaN: ease) */
float ease01(float t)
{
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    return ease(t);
}

/* FUN_00495150 / YSF_004bc1c0: inside the box (each bound ± 0.0; NaN: outside) */
int box_test(const float *p, const float *box)
{
    return p[0] >= box[0] && box[1] <= p[1] && box[2] <= p[2] && box[3] >= p[0] && box[4] >= p[1] && p[2] <= box[5];
}

/* the point turned about y by the table angle i (256 a turn): x c − z s, c z + s x */
static void turn(float *q, const float *p, int32_t i)
{
    const float s = g_cos256[(uint32_t)(i - 64) & 0xff], c = g_cos256[(uint32_t)i & 0xff];
    const float x = p[0], z = p[2];
    q[0] = f32(x * c - z * s);
    q[2] = f32(c * z + s * x);
}

/* FUN_004c6d50 / YSF_00509f20: an angle of 0: the box test; else the point turned by ang · 256/2π (truncated) first */
int box_test_rot(const float *p, const float *box, float ang)
{
    if (ang == 0.0f) return box_test(p, box);
    const int32_t i = crt_ftol((long double)ang * 0x1.45f306p+5);   /* .rdata 0x52f8c0 (double)40.743664f */
    float q[3];
    turn(q, p, i);
    q[1] = p[1];
    return box_test(q, box);
}

/* FUN_004c64d0 / YSF_00509fd0: each axis to the box (above the max: the max; below the min: the min; NaN kept); 1 if any moved */
uint8_t box_clamp(float *out, const float *p, const float *box)
{
    uint8_t moved = 0;
    for (int k = 0; k < 3; k++) {
        if (box[3 + k] < p[k]) out[k] = box[3 + k], moved = 1;
        else if (box[k] > p[k]) out[k] = box[k], moved = 1;
        else out[k] = p[k];
    }
    return moved;
}

/* FUN_004c6e10 / YSF_0050a070: an angle of 0: the clamp; else the point turned by i, clamped, turned back by −i */
uint8_t box_clamp_rot(float *out, const float *p, const float *box, float ang)
{
    if (ang == 0.0f) return box_clamp(out, p, box);
    const int32_t i = crt_ftol((long double)ang * 0x1.45f306p+5);
    float q[3];
    turn(q, p, i);
    q[1] = p[1];
    const uint8_t r = box_clamp(out, q, box);
    float o[3] = { out[0], out[1], out[2] };
    turn(o, o, -i);
    out[0] = o[0];
    out[2] = o[2];
    return r;
}

#define PI_F 0x1.921fb6p+1                /* .rdata 0x5311f8: (double)(float)π (−: 0x531698) */
#define TWO_PI_F 0x1.921fb6p+2            /* .rdata 0x52c0a0: (double)(float)2π */

/* FUN_004e5b30 / YSF_00523c20: above 2π (ordered) fmod 2π, a float; below 0 the same plus 2π, a float; else (NaN too) unchanged */
float ang_wrap(float x)
{
    if (x > TWO_PI_F) return f32(crt_fmod(x, TWO_PI_F));               /* fcom 2π, x: test ah 5, jp */
    if (x < 0.0f) {                                                     /* fcomp 0, x: test ah 41h, jnz */
        const float r = f32(crt_fmod(x, TWO_PI_F));
        return f32((long double)r + TWO_PI_F);
    }
    return x;
}

/* FUN_004e5b90 / YSF_00523970: wrap(b) − wrap(a) (a float), then below −π + 2π, above π (or NaN) − 2π, a float */
float ang_delta(float a, float b)
{
    const float wb = ang_wrap(b);
    const float d = f32((long double)wb - ang_wrap(a));
    long double r = d;
    if (d < 0.0f) {                                                     /* fcom 0: test ah 5, jp */
        if (d < -PI_F) r += TWO_PI_F;                                   /* fcom −π: test ah 1, jz */
    } else if (!(d <= PI_F))                                            /* fcom π: test ah 41h, jnp (NaN: − 2π) */
        r -= TWO_PI_F;
    return f32(r);
}

/* FUN_0046f570 / YSF_00480900: from π up (ordered): fmod(x + π, 2π) − π; below −π: fmod(x − π, 2π) + π — each step a float; else (NaN
 * too) unchanged */
float ang_norm(float x)
{
    if (PI_F <= x) {                                                    /* fcom π, x: test ah 41h, jp (NaN: kept) */
        const float y = f32((long double)x + PI_F);
        const float m = f32(crt_fmod(y, TWO_PI_F));
        return f32((long double)m - PI_F);
    }
    if (x < -PI_F) {                                                    /* fcom x, −π: test ah 5, jp */
        const float y = f32((long double)x - PI_F);
        const float m = f32(crt_fmod(y, TWO_PI_F));
        return f32((long double)m + PI_F);
    }
    return x;
}

/* FUN_004e5c00 / YSF_005239e0: from π up (ordered) or to equal to from: normalized to (0x46f570). Else both steps a = from + rate and
 * b = from − rate (floats) measured from to (|0x4e5b90-alike delta|, its own inlined wraps); the nearer (b on a tie or NaN)
 * — normalized, unless rate reaches that distance (ordered): then normalized to */
float ang_turn(float rate, float from, float to)
{
    if (rate >= PI_F) return ang_norm(to);                              /* fcom π: test ah 1, jz */
    if (to == from) return ang_norm(to);                                /* fucomp: test ah 44h, jnp */
    const float a = f32((long double)from + rate);
    const float da = __builtin_fabsf(ang_delta(to, a));
    const float b = f32((long double)from - rate);
    const float db = __builtin_fabsf(ang_delta(to, b));
    if (db > da) return !(rate >= da) ? ang_norm(a) : ang_norm(to);     /* fcom: test ah 41h, jnz; fcompp: test ah 1, jz */
    return !(rate >= db) ? ang_norm(b) : ang_norm(to);
}
