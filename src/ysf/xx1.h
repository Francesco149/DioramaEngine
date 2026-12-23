/* ysf/xx1.h — GoXx's first half (Ys VI: gxxnew.c, gxx17.c, gscr_xx.c hold the shared bodies): Felghana's makers whose arguments are fewer. */
#pragma once
#include <stdint.h>

void yxx_blood(const float *at, int32_t n, uint32_t rgb, int32_t life, float lo, float hi, float r, int32_t keep, int32_t white);   /* YSF_004ea160 (ESI, s0 ..) */
void yxx_drip(const float *at, uint32_t rgb, float lo, float hi);   /* YSF_004ea390 (EDI, s0 ..) */
void yxx_scorch(const float *at, int32_t frames, float r);          /* YSF_004e9d40 (EDI, s0, s1) */
void yxx_burst(float width, const float *at, float lo, float hi, float vy0, float vy1, float a0, float a1);      /* YSF_004e8c30 */
void yxx_fan(const float *at, float yaw, float size, float speed, float drag);       /* YSF_004edd50 (ESI, s0 ..) */
void yxx_s36_setup(void *xx, const void *spec);                                      /* YSF_004f15f0 (EAX, ECX) */
void yxx_s37_setup(void *xx, int32_t id, float x, float y, float z);                 /* YSF_004f2180 (EAX, EDX, s0 ..; pops 12) */
