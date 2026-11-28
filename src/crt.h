/* crt.h — C runtime functions whose exact behaviour retail's state depends on, rebuilt from
 * retail's statically linked MSVC 2008 libcmt (the asm), not taken from whatever CRT the port
 * links: an unstable sort leaves equal keys in an order only the same algorithm reproduces. */
#pragma once
#include <stdint.h>

typedef int (*crt_cmp)(const void *a, const void *b);

void crt_qsort(void *base, uint32_t num, uint32_t width, crt_cmp cmp);   /* FUN_004fbff0 */
int crt_stricmp(const char *a, const char *b);   /* 0x4f8ded _stricmp for non-NULL strings (the port: crt_locale.h crt_stricmp_x) */
long double crt_atan2(long double y, long double x);
long double crt_fmod(long double x, long double y);                       /* FUN_004fbd4a (_CIfmod; st0) */                     /* FUN_004fb33a (_CIatan2; st0) */
/* __ftol2_sse (FUN_004f6ad0, SSE2 present): st0 stored as a double, then cvttsd2si — truncation toward zero (0x80000000 out
 * of range, as the x87 store) */
static inline int32_t crt_ftol(long double x) { volatile double d = (double)x; return (int32_t)d; }
