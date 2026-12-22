/* fild.h — retail's unsigned dword → x87: `fild` as signed, `fadd` 2^32 (flt_52DD58) when the sign bit is set. The sum rounds at the
 * control word's precision (24 bits in game), so a C cast, exact, differs in a product or quotient from 2^31 on (rh_perturb.c found it). */
#pragma once
#include <stdint.h>
static inline long double fild_u32(uint32_t x)
{
    long double v = (int32_t)x;
    if ((int32_t)x < 0) v += 4294967296.0f;
    return v;
}
