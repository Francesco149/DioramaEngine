/* ysf/model.h — what Felghana's model area has besides Ys VI's files (gmodel.c, gres.c, ranimstep.c, gcast.c …): the ray's direction, a global
 * there; the model array's element (con / de)structors. */
#pragma once
#include "gmodel.h"

extern const float (*g_ray_dir)[3];                         /* 0x58eea0 the direction of the rays ray_tri (0x525a30) tests */

mdl_model *mdl_model_ctor(mdl_model *m);                    /* FUN_004e68c0 / YSF_00523dc0 (thiscall) */
void mdl_model_dtor_ecx(mdl_model *m);                      /* FUN_004e68e0 / YSF_00523de0 (thiscall) */
