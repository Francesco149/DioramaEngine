/* crtx.h — the C runtime functions Felghana's exe calls and Ys VI's port does not have (libcmt, VC9) */
#pragma once
#include <stdint.h>
typedef struct yexception { const void *vt; char *what; int32_t own; } yexception;   /* std::exception */
typedef struct ycrtx_refs { const void *exc_vt; } ycrtx_refs;                          /* .rdata 0x5519f4 */
extern ycrtx_refs g_ycrtx;
char *ycrt_strstr(const char *s, const char *sub);                                   /* YSF_00533680 */
char *ycrt_strupr(char *s);                                                          /* YSF_00532e92 */
int64_t ycrt_atoi64(const char *s);                                                  /* YSF_0052f0de */
int32_t ycrt_memmove_s(void *d, uint32_t dn, const void *s, uint32_t n);             /* YSF_005315b5 */
yexception *ycrt_exc_init(yexception *e);                                            /* YSF_00531493 */
yexception *ycrt_exc_msg(yexception *e, const char *const *msg);                     /* YSF_005314a4 */
yexception *ycrt_exc_copy(yexception *e, const yexception *o);                       /* YSF_00531514 */
void ycrt_exc_free(yexception *e);                                                   /* YSF_00531571 */
double crt_ci_log10(double x);                                                       /* YSF_00545090 (crtm.c) */
double crt_ci_sin(double x);                                                         /* YSF_00545290 */
double crt_ci_cos(double x);                                                         /* YSF_005453c0 */
