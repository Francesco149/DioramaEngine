/* ysf/gdraw.h — the small helpers of Felghana's gdraw area. */
#pragma once
#include <stdint.h>
void ybillboard_at(const float *pos);                   /* YSF_004120b0 (EAX) */
void yvsc_set1(uint32_t reg, const float *v);           /* FUN_00427600 / YSF_00412110 (reg on the stack, v EDX) */
float yfloor(float v);                                  /* YSF_00412130 */
