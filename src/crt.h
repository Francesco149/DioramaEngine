/* crt.h — C runtime functions whose exact behaviour retail's state depends on, rebuilt from
 * retail's statically linked MSVC 2008 libcmt (the asm), not taken from whatever CRT the port
 * links: an unstable sort leaves equal keys in an order only the same algorithm reproduces. */
#pragma once
#include <stdint.h>

typedef int (*crt_cmp)(const void *a, const void *b);

void crt_qsort(void *base, uint32_t num, uint32_t width, crt_cmp cmp);   /* FUN_004fbff0 */
int crt_stricmp(const char *a, const char *b);                           /* FUN_004f8ded */
long double crt_atan2(long double y, long double x);                     /* FUN_004fb33a (_CIatan2; st0) */
