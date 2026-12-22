/* rh_mark.c — compiled twice (-DMK=0 / 1): linked before the glue (rh_hooks / ysf/hooks) and after the port's objects, so that rh_perturb.c finds
 * the glue's and the port's statics between the two (.data and .bss each); …s: the range the linker sorts -fdata-sections' .data$NAME into */
#include <stdint.h>
#define N2(n, s) rh_mk##n##s
#define N(n, s) N2(n, s)
#if MK
#define S "$zzzzzzzz"
#else
#define S "$0"
#endif
uint8_t N(MK, _d)[16] __attribute__((aligned(16))) = { 1 }, N(MK, _b)[16] __attribute__((aligned(16)));
uint8_t N(MK, _ds)[16] __attribute__((aligned(16), section(".data" S))) = { 1 };
void N(MK, _t)(void) { __asm__ volatile("nop"); }
__attribute__((section(".text" S))) void N(MK, _ts)(void) { __asm__ volatile("nop"); }
