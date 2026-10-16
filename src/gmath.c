/* gmath.c — small game math helpers. See gmath.h. x87: retail's comparisons (NaN paths included). */
#include "gmath.h"

/* FUN_004c6460: move *v toward target by step (up while below it, else down), stopping on it; 1 when *v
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

/* FUN_004e2e10: 1 / sqrt(x) (the CRT's fsqrt at the caller's precision, stored; the quotient stored), 0 when the root
 * is 0 (NaN: NaN) */
float inv_sqrt(float x)
{
    volatile float s = (float)__builtin_sqrtl(x);
    if (s == 0.0f) return 0.0f;
    volatile float r = (float)(1.0L / s);
    return r;
}
