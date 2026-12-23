/* ysf/xx1.c — see ysf/xx1.h. */
#include "ysf/xx1.h"
#include "gxx17.h"
#include "gxxnew.h"

/* the drops two sub-steps apart */
void yxx_blood(const float *at, int32_t n, uint32_t rgb, int32_t life, float lo, float hi, float r, int32_t keep, int32_t white)
{
    xx_blood((uint32_t)n, rgb, 2, life, lo, hi, at, r, keep, white);
}
void yxx_drip(const float *at, uint32_t rgb, float lo, float hi) { xx_drip(rgb, 36, lo, hi, at); }
void yxx_scorch(const float *at, int32_t frames, float r) { xx_scorch(0xffff7f3fu, (uint32_t)frames, r, at, 0); }
