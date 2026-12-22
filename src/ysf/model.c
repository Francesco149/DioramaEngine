/* ysf/model.c — see model.h. */
#include "ysf/model.h"
#include <string.h>

const float (*g_ray_dir)[3];

/* FUN_004e68c0 / YSF_00523dc0 and FUN_004e68e0 / YSF_00523de0: the CRT's vector iterators' callees (mdl_parse and mdl_ctx_free loop in C) */
mdl_model *mdl_model_ctor(mdl_model *m) { return memset(m, 0, 0x80); }
void mdl_model_dtor_ecx(mdl_model *m) { mdl_model_dtor(m); }
