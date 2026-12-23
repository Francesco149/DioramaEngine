/* platform.h — Felghana's Steam / Galaxy side (0x500000 .. 0x508000) as it runs with neither DLL present: see platform.c */
#pragma once
#include <stdint.h>
typedef struct yplat_refs {
    const uint8_t *steam, *galaxy;            /* 0x5bdc90 / 0x5bdc91: steam_api.dll / Galaxy.dll found at the start-up */
    const uint8_t *galaxy_on;                 /* 0x57cb11 signed in */
} yplat_refs;
extern yplat_refs g_yplat;
void yach_unlock(int32_t k);                  /* YSF_00502900 */
void yach_kills(void);                        /* YSF_00502980 */
void yach_play_time(uint32_t ms);             /* YSF_00502d40 */
void yach_clear_time(uint32_t ms);            /* YSF_00502e30 */
void yach_chris(void);                        /* YSF_00502ea0 */
void yach_elena(void);                        /* YSF_00503050 */
void yach_36(void);                           /* YSF_00503200 */
void yach_kill(void);                         /* YSF_005032c0 */
void yach_3d(void);                           /* YSF_005033c0 */
void yach_34(void);                           /* YSF_005034e0 */
void yach_level(int32_t level);               /* YSF_00503600 */
void yach_death(void);                        /* YSF_005036c0 */
void yach_jewels(void);                       /* YSF_005037a0 */
void yach_forged(void);                       /* YSF_005038b0 */
void yach_clear(void);                        /* YSF_005039e0 */
void yach_spot(void);                         /* YSF_00503ad0 */
void yach_rush(void);                         /* YSF_00503af0 */
void ygalaxy_clear(void);                     /* YSF_00504870 */
