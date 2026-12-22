/* crandom.c — the engine's random generator. See crandom.h. */
#include "crandom.h"
static inline float cr_f32(long double x) { volatile float v = (float)x; return v; }
#include <string.h>

#define M 175
#define MATRIX 0xCCAB8EE7u
#define LOWER 0x7FFFFu                /* r = 19 */

static crandom s_rand;
crandom *g_crandom = &s_rand;

/* FUN_004dedf0: the MT init recurrence; idx is left at N (the first draw reloads) */
void crandom_init(crandom *r, const uint32_t *seed)
{
    r->mt[0] = *seed;
    for (r->idx = 1; r->idx < CRANDOM_N; r->idx++)
        r->mt[r->idx] = r->idx + 1812433253u * (r->mt[r->idx - 1] ^ (r->mt[r->idx - 1] >> 30));
}

static uint32_t twist(uint32_t hi, uint32_t lo, uint32_t far)
{
    uint32_t y = (hi & ~LOWER) | (lo & LOWER);
    return far ^ (y >> 1) ^ ((lo & 1u) ? MATRIX : 0u);
}

/* FUN_0040c550 / YSF_00405640 (unrolled ×6 in retail): regenerate all N words, idx = 0 */
void crandom_reload(crandom *r)
{
    uint32_t *mt = r->mt;
    int k = 0;
    for (; k < CRANDOM_N - M; k++) mt[k] = twist(mt[k], mt[k + 1], mt[k + M]);
    for (; k < CRANDOM_N - 1; k++) mt[k] = twist(mt[k], mt[k + 1], mt[k + M - CRANDOM_N]);
    mt[CRANDOM_N - 1] = twist(mt[CRANDOM_N - 1], mt[0], mt[M - 1]);
    r->idx = 0;
}

static uint32_t temper(uint32_t y)
{
    y ^= y >> 11;
    y ^= (y << 7) & 0x31B6AB00u;
    y ^= (y << 15) & 0xFFE50000u;
    return y ^ (y >> 17);
}

/* FUN_0040cf50 */
uint32_t crandom_next(crandom *r)
{
    if (r->idx == CRANDOM_N) crandom_reload(r);
    return temper(r->mt[r->idx++]);
}

/* FUN_00429050 / YSF_004058e0 */
uint32_t random_u32(void) { return crandom_next(g_crandom); }

/* FUN_0040cfa0: retail skips the last tempering step, which leaves the top 17 bits alone */
uint32_t random_u15(void) { return crandom_next(g_crandom) >> 17; }

/* FUN_004dee40 / YSF_0050a390: advance n & 0x3FF draws (retail passes timeGetTime(), truncated to 16 bits) */
void random_discard(uint32_t n)
{
    crandom *r = g_crandom;
    for (n &= 0x3FFu; n; n--) {
        if (r->idx == CRANDOM_N) crandom_reload(r);
        r->idx++;
    }
}

/* FUN_004290a0: the next word's low 23 bits as the mantissa of a float in [1, 2), less 1 (the double; stored) */
float random_f(void)
{
    const uint32_t b = 0x3f800000u | (crandom_next(g_crandom) & 0x7fffffu);
    float x;
    memcpy(&x, &b, 4);
    volatile float r = (float)((long double)x - 1.0);
    return r;
}

/* FUN_00429130 / YSF_00405960 (cdecl; st0, a float): a + random_f() × (b − a) — the difference and the product each a float */
float random_range(float a, float b)
{
    const long double r = random_f();
    const float d = cr_f32((long double)b - a);
    const float p = cr_f32(r * d);
    return cr_f32((long double)a + p);
}

#ifdef DE_GAME_YSF
/* YSF_00405930 */
float random_scaled(float a)
{
    const float r = random_f();
    return cr_f32((long double)r * a);
}
#endif
