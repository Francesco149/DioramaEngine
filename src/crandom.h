/* crandom.h — the engine's random generator (retail class CRandom): a Mersenne Twister with
 * the MT11213B parameters (N = 351, M = 175, 19-bit lower mask, matrix 0xCCAB8EE7, tempering
 * masks 0x31B6AB00 / 0xFFE50000, shifts 11/7/15/17). One global instance (dx9 0x5e6520),
 * seeded 0x1571 by a static initializer (0x529eb0), then advanced by (timeGetTime & 0x3FF)
 * draws at system startup (FUN_004cfcf0). Most game code inlines the draw (index check →
 * reload → temper); the out-of-line getters are FUN_00429050 (32 bits) and FUN_0040cfa0
 * (the top 15 bits).
 *
 * The state block has retail's exact layout and is reached through g_crandom, so tools/rhost
 * can bind the port to retail's own instance. */
#pragma once
#include <stdint.h>

#define CRANDOM_N 351
#define CRANDOM_SEED 0x1571u          /* dx9 0x53538c, the static initializer's seed */

typedef struct crandom {              /* retail 0x5e6520 */
    uint32_t mt[CRANDOM_N];           /* +0x000 */
    uint32_t idx;                     /* +0x57C next word; == N ⇒ reload first */
} crandom;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(crandom) == 0x580, "crandom");
#endif

extern crandom *g_crandom;

void crandom_init(crandom *r, const uint32_t *seed);   /* FUN_004dedf0 */
void crandom_reload(crandom *r);                       /* FUN_0040c550 */
uint32_t crandom_next(crandom *r);                     /* FUN_0040cf50 */
uint32_t random_u32(void);                             /* FUN_00429050: g_crandom's next */
uint32_t random_u15(void);                             /* FUN_0040cfa0: its top 15 bits */
void random_discard(uint32_t n);                       /* FUN_004dee40: skip n & 0x3FF draws */
float random_f(void);                                  /* FUN_004290a0: [0, 1) */
#ifdef DE_GAME_YSF
float random_scaled(float a);             /* YSF_00405930 (cdecl; st0): random_f() × a */
#endif
float random_range(float a, float b);                  /* FUN_00429130 (cdecl; st0): a + random_f() × (b − a) */
