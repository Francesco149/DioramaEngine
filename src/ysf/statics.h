/* ysf/statics.h — the static objects of Felghana's exe: what the CRT's initializers (.rdata 0x5513f4 .. 0x551534, 81 of them) and the atexit
 * teardowns do beyond the constructors and releases themselves. Ys VI: gminit.h, gteardown.h. */
#pragma once
#include <stdint.h>
#include <windows.h>

typedef struct ystat_refs {
    float *ring_a, *ring_b;               /* 0x5ec2b8, 0x5ec3d8 [24][3] */
    CRITICAL_SECTION *lock;               /* 0x601f6c the sound's */
    int32_t *locked;                      /* 0x601f84 */
} ystat_refs;
extern ystat_refs g_ystat;
typedef struct ystat_calls {
    void (WINAPI *init_cs)(CRITICAL_SECTION *cs);
    void (WINAPI *leave_cs)(CRITICAL_SECTION *cs);
    void (WINAPI *delete_cs)(CRITICAL_SECTION *cs);
} ystat_calls;
extern ystat_calls g_ystat_calls;

int32_t yst_atexit(uint32_t va);          /* YSF_0054eae0 .. (`push va; call _atexit`): the initializers' common end */
void yst_ani_vec(void *p);                /* YSF_0054ece0's elements [0xfc] */
void yst_aso_vec(void *p);                /* YSF_0054ed10's [0xb0] */
void yst_sword_vec(void *p);              /* YSF_0054ed40's [6] */
void yst_hit_vec(void *p);                /* YSF_0054ec70's [2] */
void yst_tri_vec(void *p);                /* YSF_00550280's [0xb] */
void yst_ani_end(void *p);                /* YSF_00550510 */
void yst_aso_end(void *p);                /* YSF_00550530 */
void yst_sword_end(void *p);              /* YSF_00550550 */
void yst_hit_end(void *p);                /* YSF_00550480 */
void yst_tri_end(void *p);                /* YSF_00550730 */
void yst_ring_a(void);                    /* YSF_0054eda0 */
void yst_ring_b(void);                    /* YSF_0054f5e0 */
void yst_zero6(uint32_t *p);              /* YSF_0054ffc0 */
void yst_thread_new(uint32_t *t);         /* YSF_00550010's object */
void yst_rng_seed(void);                  /* YSF_0050a4d0 */
void yst_lock_new(void);                  /* YSF_00550030's object */
void yst_lock_end(void);                  /* YSF_00550630 */
void yst_arr_end(void **p);               /* YSF_005504d0 .. : delete[] what is there, 0 */
void yst_listeners_end(void);             /* YSF_00504560 */
void yst_empty(void);                     /* YSF_00550570 / YSF_00550580 the two bitmap fonts' */
