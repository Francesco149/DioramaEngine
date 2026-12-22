/* gmath.h — small game math helpers. */
#pragma once
#include <stdint.h>

uint8_t approach(float *v, float target, float step);   /* FUN_004c6460 (cdecl; AL) */
float inv_sqrt(float x);                                 /* FUN_004e2e10 (cdecl; st0) */
float ease(float t);                                     /* FUN_004e5650 (cdecl; st0) */
float ang_wrap(float x);                                 /* FUN_004e5b30 (cdecl; st0): into [0, 2π] */
float ang_delta(float a, float b);                       /* FUN_004e5b90 (cdecl; st0): b − a into [−π, π] */
float ang_norm(float x);                                 /* FUN_0046f570 (cdecl; st0): into [−π, π) */
float ang_turn(float rate, float from, float to);        /* FUN_004e5c00 (cdecl; st0): from turned by rate toward to */
float ease01(float t);                                   /* FUN_004393e0 (cdecl; st0): 0 / 1 outside (0, 1) */
/* boxes: min x, y, z then max x, y, z; the rotated forms turn the point about y by the angle first (the cosine table) */
int box_test(const float *p, const float *box);                       /* FUN_00495150 (cdecl) */
int box_test_rot(const float *p, const float *box, float ang);        /* FUN_004c6d50 (cdecl) */
uint8_t box_clamp(float *out, const float *p, const float *box);      /* FUN_004c64d0 (cdecl; AL: clamped) */
uint8_t box_clamp_rot(float *out, const float *p, const float *box, float ang);   /* FUN_004c6e10 (cdecl; AL) */

/* retail's x87 sine / cosine wrappers (FUN_004b73b0 / FUN_004b73c0, twins FUN_004901a0 / FUN_004901b0, FUN_00439140: fld the
 * float, fsin / fcos, st0 back at full precision — the precision control does not round transcendentals) */
static inline long double x87_fsin(float x) { long double r = x; __asm__("fsin" : "+t"(r)); return r; }
static inline long double x87_fcos(float x) { long double r = x; __asm__("fcos" : "+t"(r)); return r; }

/* an operand gcc must not see the value of: a constant operation it could fold (n / 9 after a branch, 150 or 360 times pi / 180)
 * runs on the x87, as retail's does, and is rounded by the control word in force (007f: 24 bits), not in the type's precision.
 * tools/ci/x87_fold_check.py finds the places; docs/findings/constant-folding.md */
static inline long double x87_rt(long double x) { __asm__("" : "+t"(x)); return x; }
