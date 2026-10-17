/* crtm.h — the C runtime's math intrinsics as retail runs them: MSVC 2008 libcmt's __CIacos / __CIasin / __CIatan /
 * __CIpow / __CIlog dispatch to Intel's SSE2 bodies (`*_pentium4`) whenever __use_sse2_mathfcns is set (CPUID SSE2 +
 * an OS that runs it: always, on any machine that runs the game), MXCSR masks every exception and the x87 control
 * word's low 7 bits are 0x7F — true under every word the game sets (0x027F / 0x037F / 0x007F: the precision bits are
 * not checked). The bodies compute in SSE2 doubles, so the result does not depend on the x87 precision — except
 * atan's tails, which finish in the x87 at the caller's word (crt_ci_atan returns long double for them).
 * Retail's interface is st0 in, st0 out (pow: st1 = x, st0 = y); these take doubles (the bodies' first act is fstp
 * qword, round to nearest) and return the exact st0. Transcribed from the asm (src/crtm.c). */
#pragma once
#include <stdint.h>

double crt_ci_acos(double x);          /* FUN_004fa710 (__CIacos) → FUN_0050b4d0 → FUN_0050b4ee */
double crt_ci_asin(double x);          /* FUN_004fa860 (__CIasin) → FUN_0050bdf0 → FUN_0050be0e */
long double crt_ci_atan(double x);     /* __CIatan 0x4fc2c0 (inside FUN_004fc280) → FUN_005112a0 → FUN_005112be */
double crt_ci_pow(double x, double y); /* FUN_004fa9e0 (__CIpow) → FUN_0050c370 → FUN_0050c389 */
double crt_ci_log(double x);           /* FUN_004fcf70 (__CIlog) → FUN_00512250 → FUN_0051226e */

/* retail's errno: the error paths set it (EDOM 33 / ERANGE 34, src/crtm.c libm_err). NULL (the default) = not kept —
 * no game code reads errno; rhost can bind retail's _errno 0x501280 so the CRT's per-thread data (in the hashed heap)
 * matches a pure run's */
extern int *(*g_crtm_errno)(void);

/* the transcribed .rdata blocks the bodies read: rhost compares each with retail's bytes at startup */
typedef struct { uint32_t va; const void *p; uint32_t n; } crtm_block;
extern const crtm_block g_crtm_blocks[];
extern const int g_crtm_nblocks;
