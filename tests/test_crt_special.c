/* test_crt_special.c — src/crt.c's _CIatan2 / _CIfmod on their special classes. Every expected value (80 bits, errno, the
 * sticky status flags) is retail's own, captured with `crt_special_diff.exe <exe> show …` (tools/crtdiff; the full
 * differential run: docs/findings/msvc-crt.md "atan2 / fmod special classes"). Pinned retail quirks: atan2(±inf, ±inf)
 * and fmod(x, ±inf) are the indefinite with EDOM; an 80-bit denormal is a zero; a NaN result is rounded to double; a
 * result below the double range is TRUNCATED to its denormal (atan2(1.5·2^−1074, 1) = 2^−1074), with no errno. */
#include "t.h"
#include "crt.h"
#include "crtm.h"

typedef struct { int fm; uint16_t cw, se1; uint64_t m1; uint16_t se0; uint64_t m0, rm; uint16_t rse, sw; int err; } spc;
#define J 0x8000000000000000u
static const spc k_sp[] = {
    { 0, 0x7f, 0x0000, 0, 0x8000, 0, 0xc90fdaa22168c235u, 0x4000, 0x20, 0 },                   /* atan2(+0, −0) = π */
    { 0, 0x7f, 0x7fff, J, 0x7fff, J, 0xc000000000000000u, 0xffff, 0x01, 33 },                    /* atan2(inf, inf): indefinite */
    { 0, 0x7f, 0x3fff, J, 0x0000, 0, 0xc90fdaa22168c235u, 0x3fff, 0x20, 0 },                   /* atan2(1, 0) = π/2 */
    { 0, 0x7f, 0xbfff, J, 0x7fff, J, 0, 0x8000, 0x00, 0 },                                     /* atan2(−1, inf) = −0 */
    { 0, 0x7f, 0x3fff, J, 0xffff, J, 0xc90fdaa22168c235u, 0x4000, 0x20, 0 },                   /* atan2(1, −inf) = π */
    { 0, 0x7f, 0x3bcd, 0xc000000000000000u, 0x3fff, J, J, 0x3bcd, 0x32, 0 },                   /* 1.5·2^−1074 → 2^−1074 */
    { 0, 0x7f, 0x3bcc, 0xc000000000000000u, 0x3fff, J, 0, 0x0000, 0x30, 0 },                   /* 0.75·2^−1074 → +0 */
    { 0, 0x7f, 0x7fff, 0xc000000000000001u, 0x3fff, J, 0xc000000000000000u, 0x7fff, 0x00, 33 },  /* qNaN: the double's */
    { 0, 0x7f, 0x7fff, 0x8000000000000001u, 0x3fff, J, 0xc000000000000000u, 0x7fff, 0x01, 33 },  /* sNaN: quieted, invalid */
    { 0, 0x7f, 0x3fff, J, 0x0000, 1, 0xc90fdaa22168c235u, 0x3fff, 0x20, 0 },                   /* atan2(1, 80-bit denormal) */
    { 0, 0x7f, 0x3fff, J, 0x3fff, J, 0xc90fdaa22168c235u, 0x3ffe, 0x20, 0 },                   /* atan2(1, 1) = π/4 */
    { 1, 0x27f, 0x4001, 0xb000000000000000u, 0x4000, J, 0xc000000000000000u, 0x3fff, 0x00, 0 },  /* fmod(5.5, 2) = 1.5 */
    { 1, 0x27f, 0xc001, 0xb000000000000000u, 0x4000, J, 0xc000000000000000u, 0xbfff, 0x00, 0 },  /* fmod(−5.5, 2) = −1.5 */
    { 1, 0x27f, 0x8000, 0, 0x4000, J, 0, 0x0000, 0x00, 0 },                                    /* fmod(−0, 2) = +0 */
    { 1, 0x27f, 0x4000, J, 0x7fff, J, 0xc000000000000000u, 0xffff, 0x01, 33 },                   /* fmod(2, inf): indefinite */
    { 1, 0x27f, 0x4000, J, 0x0000, 0, 0xc000000000000000u, 0xffff, 0x01, 33 },                   /* fmod(2, 0): indefinite */
    { 1, 0x27f, 0x7fff, 0xc000000000001000u, 0x7fff, 0xc000000000002000u, 0xc000000000002000u, 0x7fff, 0x00, 33 },   /* NaNs */
};

static int g_err;
static int *t_errno(void) { return &g_err; }

TEST(crt_atan2_fmod_special_retail)
{
    uint16_t cw0;
    __asm__ volatile("fnstcw %0" : "=m"(cw0));
    int *(*keep)(void) = g_crtm_errno;
    g_crtm_errno = t_errno;
    for (size_t i = 0; i < sizeof k_sp / sizeof k_sp[0]; i++) {
        const spc *c = &k_sp[i];
        long double a1 = 0, a0 = 0, r;
        memcpy(&a1, &c->m1, 8), memcpy((uint8_t *)&a1 + 8, &c->se1, 2);
        memcpy(&a0, &c->m0, 8), memcpy((uint8_t *)&a0 + 8, &c->se0, 2);
        uint16_t cw = c->cw, sw, cwa;
        g_err = 0x5a5a;
        __asm__ volatile("fldcw %0\n\tfnclex" : : "m"(cw) : "memory");
        r = c->fm ? crt_fmod(a1, a0) : crt_atan2(a1, a0);
        __asm__ volatile("fnstsw %0\n\tfnstcw %1" : "=m"(sw), "=m"(cwa) : : "memory");
        __asm__ volatile("fldcw %0" : : "m"(cw0));
        uint64_t m;
        uint16_t se;
        memcpy(&m, &r, 8), memcpy(&se, (uint8_t *)&r + 8, 2);
        if (m != c->rm || se != c->rse || (sw & 0x3f) != c->sw || cwa != cw || g_err != (c->err ? c->err : 0x5a5a)) {
            char d[200];
            snprintf(d, sizeof d, "case %zu: %04x:%016llx sw %02x cw %04x errno %d, retail %04x:%016llx sw %02x errno %d", i, se,
                     (unsigned long long)m, sw & 0x3f, cwa, g_err, c->rse, (unsigned long long)c->rm, c->sw, c->err);
            g_crtm_errno = keep;
            t_fail(__FILE__, __LINE__, "crt_atan2 / crt_fmod == retail", d);
            return;
        }
    }
    g_crtm_errno = keep;
}
