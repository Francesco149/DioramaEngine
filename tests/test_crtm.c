/* test_crtm.c — src/crtm.c (the CRT's SSE2 math bodies) on special and ordinary operands. Every expected value is
 * retail's own __CIacos / __CIasin / __CIatan / __CIpow / __CIlog result (80 bits as it leaves st0) and errno, under
 * the control word given (it only matters for atan's x87 tails), captured on the retail code and cross-checked by
 * `rhost.py crtcheck` (2026-10-17: 238.6M inputs, 0 mismatches, errno included). Retail quirks pinned here: atan's
 * tails round to the caller's precision (in-game 24 bits: atan(±1e20) = ±(float)π/2, atan(tiny) = x to 24 bits);
 * NaN operands set EDOM; pow(NaN, ±0) and pow(1, NaN) are NaN (EDOM); pow(±1, ±inf) = 1 with EDOM; underflow sets
 * no errno. */
#include "t.h"
#include "crtm.h"

enum { F_ACOS, F_ASIN, F_ATAN, F_POW, F_LOG };
typedef struct { int fn; uint64_t x, y; uint16_t cw, se; uint64_t mant; int err; } crtm_case;
static const crtm_case k_cases[] = {
    { F_ACOS, 0x3ff0000000000000u, 0x0000000000000000u, 0x027f, 0x0000, 0x0000000000000000u, 0 },   /* acos(1) = +0 */
    { F_ACOS, 0xbff0000000000000u, 0x0000000000000000u, 0x027f, 0x4000, 0xc90fdaa22168c000u, 0 },   /* acos(-1) = pi */
    { F_ACOS, 0x0000000000000000u, 0x0000000000000000u, 0x027f, 0x3fff, 0xc90fdaa22168c000u, 0 },   /* acos(0) = pi/2 */
    { F_ACOS, 0x8000000000000000u, 0x0000000000000000u, 0x027f, 0x3fff, 0xc90fdaa22168c000u, 0 },   /* acos(-0) = pi/2 */
    { F_ACOS, 0x3fe0000000000000u, 0x0000000000000000u, 0x027f, 0x3fff, 0x860a91c16b9b3000u, 0 },   /* acos(0.5) */
    { F_ACOS, 0xbfe0000000000000u, 0x0000000000000000u, 0x027f, 0x4000, 0x860a91c16b9b3000u, 0 },   /* acos(-0.5) */
    { F_ACOS, 0x3fd3333340000000u, 0x0000000000000000u, 0x007f, 0x3fff, 0xa20faf4b2170a800u, 0 },   /* acos(0.3f) */
    { F_ACOS, 0x3fefffffffffffffu, 0x0000000000000000u, 0x027f, 0x3fe5, 0x8000000000000000u, 0 },   /* acos(1-ulp) */
    { F_ACOS, 0x4000000000000000u, 0x0000000000000000u, 0x027f, 0xffff, 0xc000000000000000u, 33 },   /* acos(2): EDOM */
    { F_ACOS, 0x7ff0000000000000u, 0x0000000000000000u, 0x027f, 0xffff, 0xc000000000000000u, 33 },   /* acos(inf): EDOM */
    { F_ACOS, 0xfff0000000000000u, 0x0000000000000000u, 0x027f, 0xffff, 0xc000000000000000u, 33 },   /* acos(-inf) */
    { F_ACOS, 0x7ff8000000000001u, 0x0000000000000000u, 0x027f, 0x7fff, 0xc000000000000800u, 33 },   /* acos(qnan) */
    { F_ACOS, 0x7ff0000000000001u, 0x0000000000000000u, 0x027f, 0x7fff, 0xc000000000000800u, 33 },   /* acos(snan) quiet */
    { F_ACOS, 0x0000000000000001u, 0x0000000000000000u, 0x027f, 0x3fff, 0xc90fdaa22168c000u, 0 },   /* acos(denormal) */
    { F_ASIN, 0x3ff0000000000000u, 0x0000000000000000u, 0x027f, 0x3fff, 0xc90fdaa22168c000u, 0 },   /* asin(1) = pi/2 */
    { F_ASIN, 0xbff0000000000000u, 0x0000000000000000u, 0x027f, 0xbfff, 0xc90fdaa22168c000u, 0 },   /* asin(-1) */
    { F_ASIN, 0x8000000000000000u, 0x0000000000000000u, 0x027f, 0x8000, 0x0000000000000000u, 0 },   /* asin(-0) = -0 */
    { F_ASIN, 0x3fe6666666666666u, 0x0000000000000000u, 0x027f, 0x3ffe, 0xc680734957eca800u, 0 },   /* asin(0.7) */
    { F_ASIN, 0xbfd0000000000000u, 0x0000000000000000u, 0x007f, 0xbffd, 0x815f4e705c3e6800u, 0 },   /* asin(-0.25f) */
    { F_ASIN, 0x0000000000000003u, 0x0000000000000000u, 0x027f, 0x3bce, 0xc000000000000000u, 0 },   /* asin(denormal) = x */
    { F_ASIN, 0x3e40000000000000u, 0x0000000000000000u, 0x027f, 0x3fe4, 0x8000000000000000u, 0 },   /* asin(2^-27) */
    { F_ASIN, 0xc000000000000000u, 0x0000000000000000u, 0x027f, 0xffff, 0xc000000000000000u, 33 },   /* asin(-2): EDOM */
    { F_ASIN, 0x7ff0000000000001u, 0x0000000000000000u, 0x027f, 0x7fff, 0xc000000000000800u, 33 },   /* asin(snan) quiet */
    { F_ASIN, 0xbfefffffffffffffu, 0x0000000000000000u, 0x027f, 0xbfff, 0xc90fda822168c000u, 0 },   /* asin(-1+ulp) */
    { F_ATAN, 0x0000000000000000u, 0x0000000000000000u, 0x027f, 0x0000, 0x0000000000000000u, 0 },   /* atan(0) */
    { F_ATAN, 0x8000000000000000u, 0x0000000000000000u, 0x007f, 0x8000, 0x0000000000000000u, 0 },   /* atan(-0) */
    { F_ATAN, 0x3ff0000000000000u, 0x0000000000000000u, 0x027f, 0x3ffe, 0xc90fdaa22168c000u, 0 },   /* atan(1) */
    { F_ATAN, 0x3fe0000000000000u, 0x0000000000000000u, 0x007f, 0x3ffd, 0xed63382b0dda7800u, 0 },   /* atan(0.5) */
    { F_ATAN, 0xc008000000000000u, 0x0000000000000000u, 0x027f, 0xbfff, 0x9fe0bb5bd42b0000u, 0 },   /* atan(-3) */
    { F_ATAN, 0x4059000000000000u, 0x0000000000000000u, 0x027f, 0x3fff, 0xc7c82f596f791000u, 0 },   /* atan(100) */
    { F_ATAN, 0x3f847ae147ae147bu, 0x0000000000000000u, 0x027f, 0x3ff8, 0xa3d5a458f7dae800u, 0 },   /* atan(0.01) */
    { F_ATAN, 0x3fc999999999999au, 0x0000000000000000u, 0x027f, 0x3ffc, 0xca220fc7b9306000u, 0 },   /* atan(0.2) */
    { F_ATAN, 0x4415af1d78b58c40u, 0x0000000000000000u, 0x027f, 0x3fff, 0xc90fdaa22168c000u, 0 },   /* atan(1e20) = pi/2 (53-bit) */
    { F_ATAN, 0x4415af1d78b58c40u, 0x0000000000000000u, 0x007f, 0x3fff, 0xc90fdb0000000000u, 0 },   /* atan(1e20) = (float)pi/2 (24-bit) */
    { F_ATAN, 0x4415af1d78b58c40u, 0x0000000000000000u, 0x037f, 0x3fff, 0xc90fdaa22168c000u, 0 },   /* atan(1e20) (64-bit) */
    { F_ATAN, 0xfff0000000000000u, 0x0000000000000000u, 0x007f, 0xbfff, 0xc90fdb0000000000u, 0 },   /* atan(-inf) (24-bit) */
    { F_ATAN, 0x7ff0000000000000u, 0x0000000000000000u, 0x027f, 0x3fff, 0xc90fdaa22168c000u, 0 },   /* atan(inf) */
    { F_ATAN, 0x3ddb7cdfd9d7bdc4u, 0x0000000000000000u, 0x027f, 0x3fdd, 0xdbe6fecebdee2000u, 0 },   /* atan(1e-10+) = x (53-bit) */
    { F_ATAN, 0x3ddb7cdfd9d7bdc4u, 0x0000000000000000u, 0x007f, 0x3fdd, 0xdbe6ff0000000000u, 0 },   /* atan(1e-10+) = x to 24 bits */
    { F_ATAN, 0x00000000deadbeefu, 0x0000000000000000u, 0x007f, 0x3bec, 0xdeadbf0000000000u, 0 },   /* atan(denormal) 24-bit */
    { F_ATAN, 0x00000000deadbeefu, 0x0000000000000000u, 0x027f, 0x3bec, 0xdeadbeef00000000u, 0 },   /* atan(denormal) 53-bit */
    { F_ATAN, 0x7ff0000000000001u, 0x0000000000000000u, 0x027f, 0x7fff, 0xc000000000000800u, 33 },   /* atan(snan): EDOM */
    { F_ATAN, 0xfff8000000000000u, 0x0000000000000000u, 0x007f, 0xffff, 0xc000000000000000u, 33 },   /* atan(-nan) */
    { F_LOG, 0x3ff0000000000000u, 0x0000000000000000u, 0x027f, 0x0000, 0x0000000000000000u, 0 },   /* log(1) = 0 */
    { F_LOG, 0x4000000000000000u, 0x0000000000000000u, 0x027f, 0x3ffe, 0xb17217f7d1cf7800u, 0 },   /* log(2) */
    { F_LOG, 0x4024000000000000u, 0x0000000000000000u, 0x027f, 0x4000, 0x935d8dddaaa8b000u, 0 },   /* log(10) */
    { F_LOG, 0x3fe0000000000000u, 0x0000000000000000u, 0x027f, 0xbffe, 0xb17217f7d1cf7800u, 0 },   /* log(0.5) */
    { F_LOG, 0x400d9999a0000000u, 0x0000000000000000u, 0x007f, 0x3fff, 0xa777734404239000u, 0 },   /* log(3.7f) */
    { F_LOG, 0x0000000000000001u, 0x0000000000000000u, 0x027f, 0xc008, 0xba1c2a236b8e1800u, 0 },   /* log(denorm min) */
    { F_LOG, 0x0000000000000000u, 0x0000000000000000u, 0x027f, 0xffff, 0x8000000000000000u, 34 },   /* log(0) = -inf ERANGE */
    { F_LOG, 0x8000000000000000u, 0x0000000000000000u, 0x027f, 0xffff, 0x8000000000000000u, 34 },   /* log(-0) */
    { F_LOG, 0xbff0000000000000u, 0x0000000000000000u, 0x027f, 0xffff, 0xc000000000000000u, 33 },   /* log(-1): EDOM */
    { F_LOG, 0x7ff0000000000000u, 0x0000000000000000u, 0x027f, 0x7fff, 0x8000000000000000u, 0 },   /* log(inf) = inf */
    { F_LOG, 0xfff0000000000000u, 0x0000000000000000u, 0x027f, 0xffff, 0xc000000000000000u, 33 },   /* log(-inf) */
    { F_LOG, 0x7ff0000000000001u, 0x0000000000000000u, 0x027f, 0x7fff, 0xc000000000000800u, 33 },   /* log(snan): EDOM */
    { F_LOG, 0xfff8000000000005u, 0x0000000000000000u, 0x027f, 0xffff, 0xc000000000002800u, 33 },   /* log(-nan) */
    { F_POW, 0x4000000000000000u, 0x3fe0000000000000u, 0x027f, 0x3fff, 0xb504f333f9de6800u, 0 },   /* pow(2, .5) */
    { F_POW, 0x4000000000000000u, 0x4024000000000000u, 0x027f, 0x4009, 0x8000000000000000u, 0 },   /* pow(2, 10) */
    { F_POW, 0x3ff199999999999au, 0x401d333333333333u, 0x007f, 0x4000, 0x8055ded915def800u, 0 },   /* pow(1.1, 7.3) */
    { F_POW, 0x3ff0ccccc0000000u, 0x4004000000000000u, 0x007f, 0x3fff, 0x909ade2fa88f5000u, 0 },   /* pow(1.05f, 2.5f) */
    { F_POW, 0x4024000000000000u, 0xc000000000000000u, 0x027f, 0x3ff8, 0xa3d70a3d70a3d800u, 0 },   /* pow(10, -2) */
    { F_POW, 0x4000000000000000u, 0x4090000000000000u, 0x027f, 0x7fff, 0x8000000000000000u, 34 },   /* pow(2, 1024): inf ERANGE */
    { F_POW, 0x4024000000000000u, 0x4079000000000000u, 0x027f, 0x7fff, 0x8000000000000000u, 34 },   /* pow(10, 400) */
    { F_POW, 0x4000000000000000u, 0xc090c80000000000u, 0x027f, 0x3bcd, 0x8000000000000000u, 0 },   /* pow(2, -1074) = denorm min */
    { F_POW, 0x4000000000000000u, 0xc090cc0000000000u, 0x027f, 0x0000, 0x0000000000000000u, 0 },   /* pow(2, -1075): underflow */
    { F_POW, 0xc000000000000000u, 0x4008000000000000u, 0x027f, 0xc002, 0x8000000000000000u, 0 },   /* pow(-2, 3) = -8 */
    { F_POW, 0xc000000000000000u, 0x4000000000000000u, 0x027f, 0x4001, 0x8000000000000000u, 0 },   /* pow(-2, 2) = 4 */
    { F_POW, 0xc000000000000000u, 0x3fe0000000000000u, 0x027f, 0xffff, 0xc000000000000000u, 33 },   /* pow(-2, .5): EDOM */
    { F_POW, 0xc020000000000000u, 0x3fd5555555555555u, 0x027f, 0xffff, 0xc000000000000000u, 33 },   /* pow(-8, 1/3) */
    { F_POW, 0x8000000000000000u, 0xbff0000000000000u, 0x027f, 0xffff, 0x8000000000000000u, 34 },   /* pow(-0, -1) = -inf */
    { F_POW, 0x0000000000000000u, 0xbff0000000000000u, 0x027f, 0x7fff, 0x8000000000000000u, 34 },   /* pow(0, -1) = inf */
    { F_POW, 0x8000000000000000u, 0xc000000000000000u, 0x027f, 0x7fff, 0x8000000000000000u, 34 },   /* pow(-0, -2) */
    { F_POW, 0x8000000000000000u, 0x4008000000000000u, 0x027f, 0x8000, 0x0000000000000000u, 0 },   /* pow(-0, 3) = -0 */
    { F_POW, 0x0000000000000000u, 0x4008000000000000u, 0x027f, 0x0000, 0x0000000000000000u, 0 },   /* pow(0, 3) */
    { F_POW, 0x4008000000000000u, 0x0000000000000000u, 0x027f, 0x3fff, 0x8000000000000000u, 0 },   /* pow(3, 0) = 1 */
    { F_POW, 0x0000000000000000u, 0x0000000000000000u, 0x027f, 0x3fff, 0x8000000000000000u, 0 },   /* pow(0, 0) = 1 */
    { F_POW, 0x7ff0000000000000u, 0x8000000000000000u, 0x027f, 0x3fff, 0x8000000000000000u, 0 },   /* pow(inf, -0) */
    { F_POW, 0x7ff8000000000001u, 0x0000000000000000u, 0x027f, 0x7fff, 0xc000000000000800u, 33 },   /* pow(nan, 0) = nan */
    { F_POW, 0x3ff0000000000000u, 0x7ff8000000000001u, 0x027f, 0x7fff, 0xc000000000000800u, 33 },   /* pow(1, nan) = nan */
    { F_POW, 0x3ff0000000000000u, 0x7ff0000000000000u, 0x027f, 0x3fff, 0x8000000000000000u, 33 },   /* pow(1, inf) = 1 EDOM */
    { F_POW, 0xbff0000000000000u, 0x7ff0000000000000u, 0x027f, 0x3fff, 0x8000000000000000u, 33 },   /* pow(-1, inf) */
    { F_POW, 0xbff0000000000000u, 0xfff0000000000000u, 0x027f, 0x3fff, 0x8000000000000000u, 33 },   /* pow(-1, -inf) */
    { F_POW, 0x3fe0000000000000u, 0x7ff0000000000000u, 0x027f, 0x0000, 0x0000000000000000u, 0 },   /* pow(.5, inf) */
    { F_POW, 0x3fe0000000000000u, 0xfff0000000000000u, 0x027f, 0x7fff, 0x8000000000000000u, 0 },   /* pow(.5, -inf) */
    { F_POW, 0x4000000000000000u, 0x7ff0000000000000u, 0x027f, 0x7fff, 0x8000000000000000u, 0 },   /* pow(2, inf) */
    { F_POW, 0x4000000000000000u, 0xfff0000000000000u, 0x027f, 0x0000, 0x0000000000000000u, 0 },   /* pow(2, -inf) */
    { F_POW, 0xc000000000000000u, 0x7ff0000000000000u, 0x027f, 0x7fff, 0x8000000000000000u, 0 },   /* pow(-2, inf) */
    { F_POW, 0x7ff0000000000000u, 0x4000000000000000u, 0x027f, 0x7fff, 0x8000000000000000u, 0 },   /* pow(inf, 2) */
    { F_POW, 0x7ff0000000000000u, 0xc000000000000000u, 0x027f, 0x0000, 0x0000000000000000u, 0 },   /* pow(inf, -2) */
    { F_POW, 0xfff0000000000000u, 0x4008000000000000u, 0x027f, 0xffff, 0x8000000000000000u, 0 },   /* pow(-inf, 3) */
    { F_POW, 0xfff0000000000000u, 0xc008000000000000u, 0x027f, 0x8000, 0x0000000000000000u, 0 },   /* pow(-inf, -3) */
    { F_POW, 0xfff0000000000000u, 0x4000000000000000u, 0x027f, 0x7fff, 0x8000000000000000u, 0 },   /* pow(-inf, 2) */
    { F_POW, 0xfff0000000000000u, 0x3fe0000000000000u, 0x027f, 0x7fff, 0x8000000000000000u, 0 },   /* pow(-inf, .5) */
    { F_POW, 0x7ff0000000000001u, 0x4000000000000000u, 0x027f, 0x7fff, 0xc000000000000800u, 33 },   /* pow(snan, 2) */
    { F_POW, 0x4000000000000000u, 0x7ff0000000000001u, 0x027f, 0x7fff, 0xc000000000000800u, 33 },   /* pow(2, snan) */
    { F_POW, 0x0000000000000001u, 0x3fe0000000000000u, 0x027f, 0x3de6, 0x8000000000000000u, 0 },   /* pow(denorm, .5) */
    { F_POW, 0xc008000000000000u, 0x7e37e43c8800759cu, 0x027f, 0x7fff, 0x8000000000000000u, 34 },   /* pow(-3, 1e300) */
};

static int g_err;
static int *t_errno(void) { return &g_err; }

TEST(crtm_retail_values)
{
    uint16_t cw0;
    __asm__ volatile("fnstcw %0" : "=m"(cw0));
    int *(*keep)(void) = g_crtm_errno;
    g_crtm_errno = t_errno;
    for (size_t i = 0; i < sizeof k_cases / sizeof k_cases[0]; i++) {
        const crtm_case *c = &k_cases[i];
        double x, y;
        memcpy(&x, &c->x, 8); memcpy(&y, &c->y, 8);
        uint16_t cw = c->cw;
        g_err = 0;
        __asm__ volatile("fldcw %0" : : "m"(cw));
        long double r = c->fn == F_ACOS ? crt_ci_acos(x) : c->fn == F_ASIN ? crt_ci_asin(x) : c->fn == F_ATAN ? crt_ci_atan(x)
                      : c->fn == F_POW ? crt_ci_pow(x, y) : crt_ci_log(x);
        __asm__ volatile("fldcw %0" : : "m"(cw0));
        uint8_t b[10];
        memcpy(b, &r, 10);
        uint64_t mant; uint16_t se;
        memcpy(&mant, b, 8); memcpy(&se, b + 8, 2);
        if (mant != c->mant || se != c->se || g_err != c->err) {
            char d[160];
            snprintf(d, sizeof d, "case %zu (fn %d x=%016llx y=%016llx cw=%04x): %04x:%016llx errno %d, retail %04x:%016llx errno %d", i, c->fn,
                     (unsigned long long)c->x, (unsigned long long)c->y, c->cw, se, (unsigned long long)mant, g_err, c->se,
                     (unsigned long long)c->mant, c->err);
            g_crtm_errno = keep;
            t_fail(__FILE__, __LINE__, "crtm == retail", d);
            return;
        }
    }
    g_crtm_errno = keep;
}

TEST(crtm_errno_unbound)
{
    /* without a bound errno the error paths still return retail's value */
    int *(*keep)(void) = g_crtm_errno;
    g_crtm_errno = 0;
    uint64_t b;
    double r = crt_ci_log(-1.0);
    memcpy(&b, &r, 8);
    g_crtm_errno = keep;
    CHECK_EQ(b, 0xfff8000000000000ull);
}
