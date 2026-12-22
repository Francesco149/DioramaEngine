/* rh_mark.c — compiled twice (-DMK=0 / 1): linked before rh_hooks and after the port's objects, so that rh_perturb.c finds the glue's
 * and the port's statics between the two (.data and .bss each) */
#include <stdint.h>
#define N2(n, s) rh_mk##n##s
#define N(n, s) N2(n, s)
uint8_t N(MK, _d)[16] __attribute__((aligned(16))) = { 1 }, N(MK, _b)[16] __attribute__((aligned(16)));
void N(MK, _t)(void) { __asm__ volatile("nop"); }
