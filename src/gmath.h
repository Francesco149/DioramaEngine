/* gmath.h — small game math helpers. */
#pragma once
#include <stdint.h>

uint8_t approach(float *v, float target, float step);   /* FUN_004c6460 (cdecl; AL) */
float inv_sqrt(float x);                                 /* FUN_004e2e10 (cdecl; st0) */

/* retail's x87 sine / cosine wrappers (FUN_004b73b0 / FUN_004b73c0, twins FUN_004901a0 / FUN_004901b0, FUN_00439140: fld the
 * float, fsin / fcos, st0 back at full precision — the precision control does not round transcendentals) */
static inline long double x87_fsin(float x) { long double r = x; __asm__("fsin" : "+t"(r)); return r; }
static inline long double x87_fcos(float x) { long double r = x; __asm__("fcos" : "+t"(r)); return r; }
