/* crtm.c — MSVC 2008 libcmt's SSE2 math bodies (Intel's `*_pentium4`: what __CIacos / __CIasin / __CIatan / __CIpow /
 * __CIlog run in-game, src/crtm.h), transcribed from the asm instruction by instruction: every xmm operation is the
 * same SSE2 instruction through its intrinsic (packed lanes included: lane 1 carries a second term), so the results
 * are retail's to the bit; atan's tails are x87 asm at the caller's control word. Verified: rhost.py crtcheck
 * (tools/rhost/rh_crt.c; 2026-10-17, 238.6M inputs under CW 0x007F / 0x027F / 0x037F, 0 mismatches, errno included).
 *
 * The dispatch stubs (FUN_004fa710, FUN_004fa860, FUN_004fc280 (the __CIatan stub at 0x4fc2c0), FUN_004fa9e0,
 * FUN_004fcf70) take the SSE2 body when __use_sse2_mathfcns 0x5e782c (FUN_0050b3c1 ← FUN_005019c2: CPUID.1 EDX bit 26
 * and an SSE2 instruction that does not fault) is set, (MXCSR & 0x1F80) == 0x1F80 and (x87 CW & 0x7F) == 0x7F.
 * PORT-DEBT(crtm-x87, simplified, 0x4fa9e0): the stubs' x87 branch is not ported (never taken in-game)
 * — start_0 0x4fa768 / start_1 0x4fa8b8 / start_2 0x4faa3d (+ __powhlp 0x50d13d) / start_4 0x4fcfc8 / 0x4fc2fb: the
 * game's words (0x027F, 0x037F, 0x007F) mask every exception, MXCSR stays 0x1FA1, and the port needs SSE2 anyway.
 *
 * Retail's bodies read the caller's xmm high lanes in places (movlpd keeps them); every such lane is dropped before it
 * reaches the result (rhost crtcheck runs retail with garbage in all eight registers). Registers start at zero here. */
#pragma GCC target("sse2")
#pragma GCC optimize("fp-contract=off")
#include <emmintrin.h>
#include <stdint.h>
#include <string.h>
#include "crtm.h"
#include "retail_data.h"

/* the .rdata blocks the bodies read, at their retail VAs (retail_data.h) */
RETAIL_STATIC_DECL(0x53dbd0, const uint64_t, crtm_acos_rd, [764]);
RETAIL_STATIC_DECL(0x53f440, const uint64_t, crtm_asin_rd, [757]);
RETAIL_STATIC_DECL(0x540c10, const uint64_t, crtm_pow_rd, [1831]);
RETAIL_STATIC_DECL(0x544640, const uint64_t, crtm_atan_rd, [42]);
RETAIL_STATIC_DECL(0x544790, const uint64_t, crtm_log_rd, [288]);
RETAIL_STATIC_DECL(0x545c18, const uint64_t, crtm_atan_tab, [770]);

const crtm_block g_crtm_blocks[] = {
    { 0x53dbd0u, crtm_acos_rd, sizeof crtm_acos_rd },   { 0x53f440u, crtm_asin_rd, sizeof crtm_asin_rd },
    { 0x540c10u, crtm_pow_rd, sizeof crtm_pow_rd },     { 0x544640u, crtm_atan_rd, sizeof crtm_atan_rd },
    { 0x544790u, crtm_log_rd, sizeof crtm_log_rd },     { 0x545c18u, crtm_atan_tab, sizeof crtm_atan_tab },
};
const int g_crtm_nblocks = (int)(sizeof g_crtm_blocks / sizeof g_crtm_blocks[0]);

/* retail .rdata VA → the transcribed block */
#define RDP(tab, base, va) ((const void *)((const char *)(tab) + ((uint32_t)(va) - (base))))
#define AC(va) RDP(crtm_acos_rd, 0x53dbd0u, va)
#define AS(va) RDP(crtm_asin_rd, 0x53f440u, va)
#define PW(va) RDP(crtm_pow_rd, 0x540c10u, va)
#define AT(va) RDP(crtm_atan_rd, 0x544640u, va)
#define AT2(va) RDP(crtm_atan_tab, 0x545c18u, va)
#define LG(va) RDP(crtm_log_rd, 0x544790u, va)

typedef __m128d X;
#define XI(a) _mm_castpd_si128(a)
#define IX(a) _mm_castsi128_pd(a)
static inline X ldq(const void *p) { return IX(_mm_loadl_epi64((const __m128i *)p)); }   /* movq / movsd xmm, m64 */
static inline X ldl(X a, const void *p) { return _mm_move_sd(a, ldq(p)); }               /* movlpd xmm, m64 */
static inline X ldo(const void *p) { return IX(_mm_loadu_si128((const __m128i *)p)); }   /* movapd xmm, m128 */
static inline double lo(X a) { return _mm_cvtsd_f64(a); }
#define PSRLQ(a, n) IX(_mm_srli_epi64(XI(a), n))
#define PSLLQ(a, n) IX(_mm_slli_epi64(XI(a), n))
#define PSLLQX(a, c) IX(_mm_sll_epi64(XI(a), XI(c)))
#define PEXTRW(a, n) ((uint32_t)_mm_extract_epi16(XI(a), n))
#define PINSRW(a, v, n) IX(_mm_insert_epi16(XI(a), (int)(v), n))
#define PSHUFD(a, n) IX(_mm_shuffle_epi32(XI(a), n))
#define MOVQ(a) IX(_mm_move_epi64(XI(a)))                                    /* movq xmm, xmm: the high lane zeroed */
#define MOVD_R(a) ((uint32_t)_mm_cvtsi128_si32(XI(a)))
#define MOVD_X(r) IX(_mm_cvtsi32_si128((int)(r)))
#define PMOVMSKB(a) ((uint32_t)_mm_movemask_epi8(XI(a)))
#define PCMPEQD(a, b) IX(_mm_cmpeq_epi32(XI(a), XI(b)))
#define PSUBQ(a, b) IX(_mm_sub_epi64(XI(a), XI(b)))
#define PSUBD(a, b) IX(_mm_sub_epi32(XI(a), XI(b)))
#define PMAXSW(a, b) IX(_mm_max_epi16(XI(a), XI(b)))
#define CVTDQ2PD(a) _mm_cvtepi32_pd(XI(a))
#define ADD _mm_add_sd
#define SUB _mm_sub_sd
#define MUL _mm_mul_sd
#define DIV _mm_div_sd
#define ADDP _mm_add_pd
#define SUBP _mm_sub_pd
#define MULP _mm_mul_pd
#define AND _mm_and_pd
#define OR _mm_or_pd
#define XOR _mm_xor_pd
#define MOVSD _mm_move_sd
#define ZERO _mm_setzero_pd()
/* comisd / ucomisd a, b then jp / jae / jne (an unordered compare sets ZF = PF = CF = 1) */
static inline int c_un(X a, X b) { return MOVD_R(_mm_cmpunord_sd(a, b)) != 0; }
static inline int c_ae(X a, X b) { return !c_un(a, b) && !MOVD_R(_mm_cmplt_sd(a, b)); }
static inline int c_ne(X a, X b) { return !c_un(a, b) && !MOVD_R(_mm_cmpeq_sd(a, b)); }

static inline uint64_t bits(double d) { uint64_t b; memcpy(&b, &d, 8); return b; }
static inline double dbl(uint64_t b) { double d; memcpy(&d, &b, 8); return d; }
/* a double through the x87 (fld / fstp qword): exact, an SNaN comes back quiet */
static inline double x87_rt(double v)
{
    uint64_t b = bits(v);
    if ((b & 0x7ff0000000000000u) == 0x7ff0000000000000u && (b & 0x000fffffffffffffu)) b |= 0x0008000000000000u;
    return dbl(b);
}

/* FUN_0050b111 (___libm_error_support(arg1, arg2, &retval, code)) as the bodies reach it: an _exception {type, name,
 * arg1, arg2, retval} for the matherr handler — the CRT default 0x51e768 (returns 0; ___libm_setusermatherr 0x50b0e3
 * is never called) — then errno (EDOM 33 for _DOMAIN, ERANGE 34 for _SING / _OVERFLOW, untouched for _UNDERFLOW) and
 * retval back through the x87. The codes the five bodies pass: 2 log(±0) _SING · 3 log(x < 0) · 1000 log(NaN) ·
 * 58 acos(|x| > 1) · 1008 acos(NaN) · 61 asin(|x| > 1) · 1009 asin(NaN) · 1003 atan(NaN) · 24 pow overflow _OVERFLOW ·
 * 25 pow underflow _UNDERFLOW · 26 pow(±0, ±0) · 27 pow(±0, y < 0) _SING · 28 pow(x < 0, y not integral) and
 * pow(±1, ±inf) · 29 pow(NaN, ±0) · 1006 pow with another NaN operand. 26 stores 1.0 without calling the handler (no
 * errno); 29 and 1000..1005 / 1007 store arg1; the rest keep retval. arg1 is x for every one of them (pow: arg2 = y). */
int *(*g_crtm_errno)(void);

static double libm_err(uint32_t code, double a1, double rv)
{
    int e = code == 25 || code == 26 ? 0 : code == 2 || code == 24 || code == 27 ? 34 : 33;
    if (e && g_crtm_errno) *g_crtm_errno() = e;
    switch (code) {
    case 26: return 1.0;
    case 29: case 1000: case 1001: case 1002: case 1003: case 1004: case 1005: case 1007: return x87_rt(a1);
    default: return x87_rt(rv);
    }
}

/* ---- log ---- */
/* FUN_0051226e (log's SSE2 body; FUN_00512250 __CIlog_pentium4 enters it with xmm0 = movq x): x = 2^k·m; r = the table's
 * reciprocal by m's top bits; log x = k·ln2 + log(1/r) (hi, lo) + p(m·r − 1). A denormal is scaled by 2^52 first. */
static double log_p4(double x)
{
    X x0 = ldq(&x), x1 = ZERO, x2 = ZERO, x3, x4, x5, x6, x7;
    uint32_t eax, ecx, edx = 0;
again:                                                                   /* 0x512273 */
    x5 = x0;
    x0 = _mm_unpacklo_pd(x0, x0);
    x5 = PSRLQ(x5, 52);
    ecx = PEXTRW(x5, 0);
    x1 = ldo(LG(0x544790));
    x3 = ldo(LG(0x5447f0));
    x4 = ldo(LG(0x5447a0));
    x6 = ldo(LG(0x5447b0));
    x0 = AND(x0, x1);
    x0 = OR(x0, x3);
    x4 = ADDP(x4, x0);
    eax = PEXTRW(x4, 0) & 0x7f0u;
    x4 = ldo(LG(0x544870 + eax));
    x7 = ldo(LG(0x544c80 + eax));
    x6 = AND(x6, x0);
    x0 = SUBP(x0, x6);
    x6 = MULP(x6, x4);
    x6 = SUBP(x6, x3);
    x7 = ADD(x7, x6);
    x0 = MULP(x0, x4);
    x4 = x0;
    x0 = ADDP(x0, x6);
    ecx = (ecx & 0xfffu) - 1u;
    if (ecx > 0x7fdu) goto special;
    ecx = ecx - 0x3feu + edx;
    x6 = _mm_cvtsi32_sd(x6, (int32_t)ecx);
    x6 = _mm_unpacklo_pd(x6, x6);
    eax += ecx << 10;
    edx = eax == 0 ? 0x10u : 0u;
    x1 = ldo(LG(0x544840));
    x3 = x0;
    x2 = ldo(LG(0x544850));
    x1 = MULP(x1, x0);
    x3 = MULP(x3, x3);
    x1 = ADDP(x1, x2);
    x2 = ldo(LG(0x544860));
    x3 = MUL(x3, x3);
    x5 = ldo(LG(0x5447c0));
    x6 = MULP(x6, x5);
    x5 = ldo(LG(0x5447d0 + edx));
    x4 = AND(x4, x5);
    x7 = ADDP(x7, x6);
    x7 = ADDP(x7, x4);
    x1 = MULP(x1, x0);
    x3 = MUL(x3, x0);
    x1 = ADDP(x1, x2);
    x6 = x7;
    x6 = _mm_unpackhi_pd(x6, x6);
    x1 = MULP(x1, x3);
    x0 = x1;
    x1 = _mm_unpackhi_pd(x1, x1);
    x0 = ADD(x0, x1);
    x0 = ADD(x0, x6);
    x0 = ADD(x0, x7);
    return lo(x0);
special:                                                                 /* 0x5123ae */
    x0 = ldl(x0, &x);
    x1 = ldo(LG(0x544800));
    x1 = _mm_cmpeq_sd(x1, x0);
    if (PEXTRW(x1, 0) > 0) {                                             /* ±0: −inf, divide-by-zero raised */
        x2 = ldl(x2, LG(0x5447f0));
        x2 = DIV(x2, x0);
        x1 = ldl(x1, LG(0x544820));
        edx = 2;
        goto err;
    }
    if (ecx == 0xffffffffu) {                                            /* a positive denormal */
        x1 = ldl(x1, LG(0x544810));
        x0 = MUL(x0, x1);
        edx = 0xffffffccu;
        goto again;
    }
    if (ecx > 0x7feu) {                                                  /* negative */
        ecx = (ecx + 1u) & 0x7ffu;
        if (ecx >= 0x7ffu) {                                             /* −inf or a NaN */
            if (((uint32_t)bits(x) | ((uint32_t)(bits(x) >> 32) & 0xfffffu)) != 0) { edx = 1000; goto err; }
        }
        x1 = ZERO;
        x1 = DIV(x1, x1);                                                /* the default NaN, invalid raised */
        edx = 3;
        goto err;
    }
    x0 = ldl(x0, &x);                                                    /* +inf or a NaN */
    x1 = ldo(LG(0x544790));
    x2 = ldo(LG(0x5447f0));
    x0 = AND(x0, x1);
    x0 = OR(x0, x2);
    x2 = _mm_cmpeq_sd(x2, x0);
    if (PEXTRW(x2, 0) != 0) return dbl(*(const uint64_t *)LG(0x544828));   /* +inf */
    edx = 1000;
err:                                                                     /* 0x512462 */
    return libm_err(edx, x, lo(x1));
}

/* ---- acos ---- */
/* FUN_0050b4ee (acos's SSE2 body; FUN_0050b4d0 __CIacos_pentium4 enters it with xmm0 = movq x), by |x|'s exponent and
 * top mantissa bits: a table-driven step around b (|x| < 0.5ish), the reflected one through √((1 − |x|)/2), a
 * polynomial near 0, the |x| → 1 tail; ±1, tiny |x| (π/2) and the errors apart */
static double acos_p4(double x)
{
    X x0 = ldq(&x), x1 = ZERO, x2 = ZERO, x3 = ZERO, x4 = ZERO, x5, x6 = ZERO, x7 = ZERO;
    uint32_t eax, ecx, edx;
    x4 = ldl(x4, AC(0x53f390));
    x3 = ldl(x3, AC(0x53f3a0));
    x5 = ZERO;
    x2 = ldl(x2, AC(0x53f398));
    x1 = MOVSD(x1, x0);
    x0 = PSRLQ(x0, 44);
    edx = MOVD_R(x0);
    x7 = MOVSD(x7, x1);
    ecx = 0x2000u;
    x5 = PINSRW(x5, ecx, 2);
    x0 = MOVSD(x0, x1);
    eax = (0x7ffffu & edx) - 0x3fb00u;
    if (eax < 0x3bbu) {
        x1 = MUL(x1, x1);
        edx &= 0xffffu;
        x3 = SUB(x3, x1);
        x3 = _mm_sqrt_sd(x3, x3);
        x2 = AND(x2, x7);
        edx = (edx & 0xfffffffcu) - 0xfb00u;
        x1 = ldl(x1, AC(0x53ead0 + edx * 2));
        x2 = OR(x2, x5);
        x4 = ldo(AC(0x53dbd0 + edx * 4));
        x6 = MOVSD(x6, x7);
        x7 = ADD(x7, x2);
        x0 = SUB(x0, x2);
        x7 = MUL(x7, x0);
        x6 = MUL(x6, x1);
        x3 = MUL(x3, x2);
        x1 = MOVSD(x1, x6);
        x6 = ADD(x6, x3);
        x7 = DIV(x7, x6);
        x0 = ldl(x0, AC(0x53f348));
        x5 = ldl(x5, AC(0x53f338));
        x1 = SUB(x1, x3);
        x2 = PSRLQ(x2, 63);
        x3 = MOVSD(x3, x1);
        x2 = PSLLQ(x2, 63);
        x1 = MUL(x1, x1);
        x2 = PSHUFD(x2, 0x44);
        x6 = ldl(x6, AC(0x53f340));
        x3 = MUL(x3, x1);
        x0 = MUL(x0, x1);
        x4 = XOR(x4, x2);
        x5 = MUL(x5, x3);
        x4 = SUBP(x4, ldo(AC(0x53f2d0)));
        x3 = MUL(x3, x1);
        x0 = ADD(x0, x6);
        x0 = MUL(x0, x3);
        x5 = SUB(x5, x4);
        x4 = PSHUFD(x4, 0xee);
        x0 = ADD(x0, x5);
        x0 = SUB(x0, x7);
        x0 = SUB(x0, x4);
        return lo(x0);
    }
    eax -= 0x3bbu;                                                       /* 0x50b616 */
    if (eax < 0x41u) {
        x7 = PSRLQ(x7, 38);
        x7 = PSLLQ(x7, 38);
        eax = PMOVMSKB(x0);
        x4 = _mm_andnot_pd(x4, x0);
        x1 = SUB(x1, x7);
        x6 = MOVSD(x6, x7);
        x7 = MUL(x7, x7);
        x0 = ADD(x0, x6);
        x5 = OR(x5, x4);
        x3 = SUB(x3, x7);
        x0 = MUL(x0, x1);
        x4 = MOVSD(x4, x3);
        x3 = SUB(x3, x0);
        x3 = _mm_sqrt_sd(x3, x3);
        eax = 0u - ((eax & 0x80u) >> 7);
        x7 = MOVSD(x7, x3);
        x2 = AND(x2, x3);
        x3 = PSLLQ(x3, 2);
        edx = PEXTRW(x3, 3);
        x2 = OR(x2, x5);
        x3 = MOVD_X(eax);
        x3 = PSHUFD(x3, 0x00);
        edx -= 0xfec0u;
        edx += edx;
        x7 = MUL(x7, ldq(AC(0x53ead0 + edx * 4)));
        x6 = MUL(x6, x2);
        x1 = MUL(x1, x2);
        x2 = MUL(x2, x2);
        x6 = SUB(x6, x7);
        x3 = AND(x3, ldo(AC(0x53f2e0)));
        x6 = ADD(x6, x1);
        x4 = SUB(x4, x2);
        x7 = ADD(x7, x7);
        x5 = ldl(x5, AC(0x53f338));
        x4 = SUB(x4, x0);
        x7 = ADD(x7, x6);
        x0 = ldl(x0, AC(0x53f348));
        x4 = DIV(x4, x7);
        x2 = ldl(x2, AC(0x53f340));
        x3 = ADDP(x3, ldo(AC(0x53dbd0 + edx * 8)));
        x1 = MOVSD(x1, x6);
        x6 = MUL(x6, x6);
        x0 = MUL(x0, x6);
        x1 = MUL(x1, x6);
        x5 = MUL(x5, x1);
        x1 = MUL(x1, x6);
        x0 = ADD(x0, x2);
        x6 = ZERO;
        x0 = MUL(x0, x1);
        x5 = ADD(x5, x3);
        x0 = ADD(x0, x5);
        eax &= 0x8000u;
        x6 = PINSRW(x6, eax, 3);
        x5 = MOVSD(x5, x4);
        x3 = PSHUFD(x3, 0xee);
        x4 = ADD(x4, x3);
        x3 = SUB(x3, x4);
        x5 = ADD(x5, x3);
        x0 = ADD(x0, x5);
        x0 = ADD(x0, x4);
        x0 = XOR(x0, x6);
        return lo(x0);
    }
    eax += 0x3bbbu;                                                      /* 0x50b751 */
    if (eax < 0x3800u) {
        x0 = _mm_unpacklo_pd(x0, x0);
        x6 = ldo(AC(0x53f350));
        x1 = _mm_unpacklo_pd(x1, x0);
        x2 = ldo(AC(0x53f360));
        x4 = ldo(AC(0x53f370));
        x0 = MULP(x0, x0);
        x5 = ldo(AC(0x53f2d0));
        x1 = MULP(x1, x0);
        x6 = MULP(x6, x0);
        x0 = MULP(x0, x0);
        x3 = MOVSD(x3, x1);
        x1 = MUL(x1, x1);
        x6 = ADDP(x6, x2);
        x4 = MULP(x4, x0);
        x1 = MUL(x1, x3);
        x6 = ADDP(x6, x4);
        x0 = PSHUFD(x5, 0xee);
        x1 = MULP(x1, x6);
        x6 = PSHUFD(x5, 0xee);
        x0 = SUB(x0, x7);
        x2 = PSHUFD(x1, 0xee);
        x5 = SUB(x5, x1);
        x6 = SUB(x6, x0);
        x5 = SUB(x5, x2);
        x7 = SUB(x7, x6);
        x5 = SUB(x5, x7);
        x0 = ADD(x0, x5);
        return lo(x0);
    }
    eax -= 0x3bfcu;                                                      /* 0x50b7f1 */
    if (eax < 4u) {
        x6 = ZERO;
        x7 = AND(x7, ldo(AC(0x53f390)));
        x4 = ldl(x4, AC(0x53f3a8));
        x1 = ldo(AC(0x53f350));
        x7 = MUL(x7, x4);
        x2 = ldo(AC(0x53f360));
        x4 = SUB(x4, x7);
        x3 = ldo(AC(0x53f370));
        x7 = PSHUFD(x4, 0x44);
        x4 = _mm_sqrt_sd(x4, x4);
        x1 = MULP(x1, x7);
        x5 = PSHUFD(x7, 0x44);
        eax = PEXTRW(x0, 3);
        x7 = MULP(x7, x7);
        x2 = ADDP(x2, x1);
        x1 = ldl(x1, AC(0x53f310));
        x3 = MULP(x3, x7);
        x0 = _mm_cmplt_sd(x0, x6);
        x7 = MUL(x7, x5);
        x2 = ADDP(x2, x3);
        x0 = PSHUFD(x0, 0x44);
        x2 = MUL(x2, x7);
        x0 = AND(x0, ldo(AC(0x53f2e0)));
        x2 = MULP(x2, x5);
        x1 = AND(x1, x4);
        x3 = PSHUFD(x4, 0x44);
        x4 = SUB(x4, x1);
        x3 = ADD(x3, x3);
        x1 = MUL(x1, x1);
        x3 = SUB(x3, x4);
        x5 = SUB(x5, x1);
        x4 = MUL(x4, x3);
        x3 = PSHUFD(x3, 0xee);
        x5 = SUB(x5, x4);
        x5 = DIV(x5, x3);
        x3 = ADDP(x3, x3);
        x2 = MULP(x2, x3);
        x4 = PSHUFD(x2, 0xee);
        x2 = ADD(x2, x0);
        eax &= 0x8000u;
        x6 = PINSRW(x6, eax, 3);
        x0 = PSHUFD(x0, 0xee);
        x2 = ADD(x2, x4);
        x2 = ADD(x2, x5);
        x2 = ADD(x2, x3);
        x0 = ADD(x0, x2);
        x0 = XOR(x0, x6);
        return lo(x0);
    }
    eax += 0x3fefcu;                                                     /* 0x50b8f3 */
    if (eax < 0x3ff00u) {                                                /* tiny |x|: π/2 (lo + hi) */
        x2 = ldl(x2, AC(0x53f2d0));
        x0 = ldl(x0, AC(0x53f2d8));
        x0 = ADD(x0, x2);
        return lo(x0);
    }
    ecx = MOVD_R(x7);
    x7 = PSRLQ(x7, 32);
    edx = MOVD_R(x7) & 0x7fffffffu;
    if (((0x3ff00000u - edx) | ecx) == 0) {                              /* ±1: 0 or π (hi + lo) */
        edx = 0u - (PEXTRW(x7, 1) >> 15);
        x7 = MOVD_X(edx);
        x7 = PSHUFD(x7, 0x00);
        x2 = ldl(x2, AC(0x53f2f0));
        x0 = ldl(x0, AC(0x53f2f8));
        x2 = AND(x2, x7);
        x0 = AND(x0, x7);
        x0 = ADD(x0, x2);
        return lo(x0);
    }
    if ((bits(x) & 0x7fffffffffffffffu) > 0x7ff0000000000000u) {        /* NaN (sub 1 / sbb 0x7ff00000 / jge) */
        x6 = ZERO;
        x0 = ADD(x0, x6);
        edx = 0x3f0u;
    } else {                                                             /* |x| > 1: 0·inf, invalid */
        x1 = ZERO;
        x0 = ZERO;
        x1 = PINSRW(x1, 0x7ff0u, 3);
        x0 = MUL(x0, x1);
        edx = 0x3au;
    }
    return libm_err(edx, x, lo(x0));
}

/* ---- asin ---- */
/* FUN_0050be0e (asin's SSE2 body; FUN_0050bdf0 __CIasin_pentium4 enters it with xmm0 = movq x): acos's structure, the
 * result signed by x */
static double asin_p4(double x)
{
    X x0 = ldq(&x), x1 = ZERO, x2 = ZERO, x3 = ZERO, x4 = ZERO, x5, x6 = ZERO, x7 = ZERO;
    uint32_t eax, ecx, edx;
    x4 = ldl(x4, AS(0x540bd0));
    x3 = ldl(x3, AS(0x540be0));
    x5 = ZERO;
    x2 = ldl(x2, AS(0x540bd8));
    x1 = MOVSD(x1, x0);
    x0 = PSRLQ(x0, 44);
    edx = MOVD_R(x0);
    x7 = MOVSD(x7, x1);
    ecx = 0x2000u;
    x5 = PINSRW(x5, ecx, 2);
    x0 = MOVSD(x0, x1);
    eax = (0x7ffffu & edx) - 0x3fb00u;
    if (eax < 0x3bbu) {
        x1 = MUL(x1, x1);
        edx &= 0xffffu;
        x3 = SUB(x3, x1);
        x3 = _mm_sqrt_sd(x3, x3);
        x2 = AND(x2, x7);
        edx = (edx & 0xfffffffcu) - 0xfb00u;
        x1 = ldl(x1, AS(0x540340 + edx * 2));
        x2 = OR(x2, x5);
        x4 = ldo(AS(0x53f440 + edx * 4));
        x6 = MOVSD(x6, x7);
        x7 = ADD(x7, x2);
        x0 = SUB(x0, x2);
        x0 = MUL(x0, x7);
        x6 = MUL(x6, x1);
        x3 = MUL(x3, x2);
        x1 = MOVSD(x1, x6);
        x6 = ADD(x6, x3);
        x0 = DIV(x0, x6);
        x7 = ldl(x7, AS(0x540b88));
        x5 = ldl(x5, AS(0x540b78));
        x1 = SUB(x1, x3);
        x2 = PSRLQ(x2, 63);
        x3 = MOVSD(x3, x1);
        x2 = PSLLQ(x2, 63);
        x1 = MUL(x1, x1);
        x2 = PSHUFD(x2, 0x44);
        x6 = ldl(x6, AS(0x540b80));
        x3 = MUL(x3, x1);
        x7 = MUL(x7, x1);
        x4 = XOR(x4, x2);
        x5 = MUL(x5, x3);
        x3 = MUL(x3, x1);
        x6 = ADD(x6, x7);
        x6 = MUL(x6, x3);
        x5 = ADD(x5, x4);
        x4 = PSHUFD(x4, 0xee);
        x6 = ADD(x6, x5);
        x0 = ADD(x0, x6);
        x0 = ADD(x0, x4);
        return lo(x0);
    }
    eax -= 0x3bbu;                                                       /* 0x50bf2e */
    if (eax < 0x43u) {
        x1 = MUL(x1, x1);
        x3 = SUB(x3, x1);
        x3 = _mm_sqrt_sd(x3, x3);
        eax = PMOVMSKB(x7);
        x0 = PSLLQ(x0, 1);
        x7 = AND(x7, ldo(AS(0x540b70)));
        x0 = PSRLQ(x0, 1);
        x1 = MOVSD(x1, x0);
        x4 = ldl(x4, AS(0x540be0));
        x6 = MOVSD(x6, x7);
        x1 = SUB(x1, x7);
        x7 = MUL(x7, x7);
        x0 = ADD(x0, x6);
        x4 = SUB(x4, x7);
        x0 = MUL(x0, x1);
        x7 = MOVSD(x7, x3);
        x2 = AND(x2, x3);
        x3 = PSLLQ(x3, 2);
        edx = PEXTRW(x3, 3);
        x2 = OR(x2, x5);
        edx -= 0xfec0u;
        edx += edx;
        x7 = MUL(x7, ldq(AS(0x540340 + edx * 4)));
        x6 = MUL(x6, x2);
        x3 = ldo(AS(0x540b40));
        x1 = MUL(x1, x2);
        x2 = MUL(x2, x2);
        x6 = SUB(x6, x7);
        x6 = ADD(x6, x1);
        x4 = SUB(x4, x2);
        x7 = ADD(x7, x7);
        x5 = ldl(x5, AS(0x540b78));
        x4 = SUB(x4, x0);
        x7 = ADD(x7, x6);
        x0 = ldl(x0, AS(0x540b88));
        x4 = DIV(x4, x7);
        x2 = ldl(x2, AS(0x540b80));
        x3 = SUBP(x3, ldo(AS(0x53f440 + edx * 8)));
        x1 = MOVSD(x1, x6);
        x6 = MUL(x6, x6);
        eax = (eax & 0x80u) << 8;
        x0 = MUL(x0, x6);
        x1 = MUL(x1, x6);
        x5 = MUL(x5, x1);
        x1 = MUL(x1, x6);
        x0 = ADD(x0, x2);
        x6 = ZERO;
        x0 = MUL(x0, x1);
        x5 = ADD(x5, x3);
        x6 = PINSRW(x6, eax, 3);
        x0 = ADD(x0, x5);
        x3 = PSHUFD(x3, 0xee);
        x0 = SUB(x0, x4);
        x0 = ADD(x0, x3);
        x0 = OR(x0, x6);
        return lo(x0);
    }
    eax += 0x3bbbu;                                                      /* 0x50c055 */
    if (eax < 0x3800u) {
        x7 = _mm_unpacklo_pd(x7, x7);
        x6 = ldo(AS(0x540b90));
        x1 = _mm_unpacklo_pd(x1, x7);
        x2 = ldo(AS(0x540ba0));
        x4 = ldo(AS(0x540bb0));
        x7 = MULP(x7, x7);
        x1 = MULP(x1, x7);
        x6 = MULP(x6, x7);
        x7 = MULP(x7, x7);
        x3 = MOVSD(x3, x1);
        x1 = MUL(x1, x1);
        x6 = ADDP(x6, x2);
        x4 = MULP(x4, x7);
        x1 = MUL(x1, x3);
        x6 = ADDP(x6, x4);
        x1 = MULP(x1, x6);
        x2 = PSHUFD(x1, 0xee);
        x1 = ADD(x1, x2);
        x0 = ADD(x0, x1);
        return lo(x0);
    }
    eax -= 0x3bfeu;                                                      /* 0x50c0cb */
    if (eax < 2u) {
        x1 = MUL(x1, x1);
        x3 = SUB(x3, x1);
        x3 = _mm_sqrt_sd(x3, x3);
        eax = PEXTRW(x7, 3);
        x7 = AND(x7, ldo(AS(0x540b60)));
        x5 = PSHUFD(x3, 0x44);
        x3 = AND(x3, ldo(AS(0x540b60)));
        x1 = MOVSD(x1, x7);
        x4 = ldl(x4, AS(0x540be0));
        x6 = MOVSD(x6, x7);
        x0 = SUB(x0, x7);
        x7 = MUL(x7, x7);
        x1 = ADD(x1, x1);
        x1 = MUL(x1, x0);
        x4 = SUB(x4, x7);
        x6 = MOVSD(x6, x3);
        x3 = MUL(x3, x3);
        x0 = MUL(x0, x0);
        x4 = SUB(x4, x1);
        x6 = SUB(x6, x5);
        x5 = ADD(x5, x5);
        x4 = SUB(x4, x3);
        x2 = ldo(AS(0x540b90));
        x3 = PSHUFD(x5, 0xee);
        x4 = SUB(x4, x0);
        x5 = ADD(x5, x6);
        x7 = PSHUFD(x3, 0xee);
        x3 = ADD(x3, x3);
        x5 = MUL(x5, x6);
        x4 = ADD(x4, x5);
        x6 = PSHUFD(x7, 0xee);
        x4 = DIV(x4, x3);
        x1 = ldo(AS(0x540bc0));
        x5 = ldo(AS(0x540ba0));
        x0 = ldo(AS(0x540bb0));
        x7 = MULP(x7, x7);
        x3 = MOVSD(x3, x6);
        x2 = MULP(x2, x7);
        x6 = MULP(x6, x7);
        eax &= 0x8000u;
        x1 = MUL(x1, x7);
        x7 = MULP(x7, x7);
        x5 = ADDP(x5, x2);
        x2 = x6;
        x6 = MUL(x6, x6);
        x7 = MULP(x7, x0);
        x0 = ldo(AS(0x540b40));
        x2 = MUL(x2, x6);
        x7 = ADDP(x7, x5);
        x5 = PSHUFD(x1, 0xee);
        x6 = MUL(x6, x2);
        x7 = MULP(x7, x2);
        x1 = ADD(x1, x5);
        x5 = ZERO;
        x2 = PSHUFD(x7, 0xee);
        x1 = MUL(x1, x6);
        x6 = PSHUFD(x0, 0xee);
        x7 = ADD(x7, x2);
        x2 = MOVSD(x2, x3);
        x5 = PINSRW(x5, eax, 3);
        x3 = SUB(x3, x6);
        x0 = ADD(x0, x1);
        x6 = ADD(x6, x3);
        x7 = ADD(x7, x4);
        x2 = SUB(x2, x6);
        x0 = SUB(x0, x7);
        x0 = SUB(x0, x2);
        x0 = SUB(x0, x3);
        x0 = OR(x0, x5);
        return lo(x0);
    }
    eax += 0x3fefeu;                                                     /* 0x50c228 */
    if (eax < 0x3ff00u) {                                                /* tiny or denormal |x|: x (x·(1 + x) when the
                                                                            exponent is 0: raises underflow / inexact) */
        x0 = ldl(x0, &x);
        x6 = ZERO;
        x7 = MOVSD(x7, x0);
        edx = (PEXTRW(x0, 3) & 0x7ff0u) - 0x10u;
        if (edx >= 0x7fe0u) {
            x6 = ADD(x6, x0);
            x0 = OR(x0, x6);
            x7 = MUL(x7, x0);
        }
        return lo(x0);
    }
    ecx = MOVD_R(x0);
    x0 = PSRLQ(x0, 32);
    edx = MOVD_R(x0) & 0x7fffffffu;
    if (((0x3ff00000u - edx) | ecx) == 0) {                              /* ±1: ±π/2 (hi + lo, x's sign) */
        x1 = ldl(x1, AS(0x540bd0));
        x2 = ldl(x2, AS(0x540b40));
        x0 = ldl(x0, AS(0x540b48));
        x0 = ADD(x0, x2);
        x1 = _mm_andnot_pd(x1, x7);
        x0 = OR(x0, x1);
        return lo(x0);
    }
    if ((bits(x) & 0x7fffffffffffffffu) > 0x7ff0000000000000u) {        /* NaN */
        x0 = ldl(x0, &x);
        x6 = ZERO;
        x0 = ADD(x0, x6);
        edx = 0x3f1u;
    } else {                                                             /* |x| > 1 */
        x1 = ZERO;
        x0 = ZERO;
        x1 = PINSRW(x1, 0x7ff0u, 3);
        x0 = MUL(x0, x1);
        edx = 0x3du;
    }
    return libm_err(edx, x, lo(x0));
}

/* ---- atan ---- */
/* atan's x87 tails (0x511509 / 0x511526 / 0x511554): c = 2^-991 (.rdata 0x544788), c·c underflows a double but not
 * the x87 (the denormal-|x| tail stores it as a double first: 0); the sums round to the caller's precision control —
 * in-game 24 bits: atan(x) = x rounded to 24 bits for 0 < |x| < 2^-27, ±(float)π/2 for |x| >= 1.6e16 */
static long double atan_tail_denormal(const double *c, const double *x)
{
    long double r; double t;
    __asm__ volatile("fldl %2\n\tfmull %2\n\tfstpl %1\n\tfldl %1\n\tfaddl %3" : "=&t"(r), "=m"(t) : "m"(*c), "m"(*x));
    return r;
}
static long double atan_tail_tiny(const double *c, const double *x)
{
    long double r;
    __asm__ volatile("fldl %1\n\tfmull %1\n\tfaddl %2" : "=&t"(r) : "m"(*c), "m"(*x));
    return r;
}
static long double atan_tail_huge(const double *c, const double *hpi)
{
    long double r;
    __asm__ volatile("fldl %1\n\tfaddl %2" : "=&t"(r) : "m"(*c), "m"(*hpi));
    return r;
}

/* FUN_005112be (atan's SSE2 body; FUN_005112a0 __CIatan_pentium4 enters it with xmm7 = movq x): by |x| — a short
 * polynomial below 1/32, a longer one below 0.375, atan(b) + atan((|x| − b)/(1 + |x|·b)) on the table below 8,
 * π/2 + atan(−1/|x|) above, the x87 tails at the ends */
static long double atan_p4(double x)
{
    X x0, x1, x2, x3, x4, x5, x6, x7 = ldq(&x);
    uint32_t eax;
    x7 = _mm_unpacklo_pd(x7, x7);
    x2 = x7;
    x2 = AND(x2, ldo(AT(0x544650)));
    if (c_un(x2, ldq(AT(0x544778)))) goto nan;
    if (c_ae(x2, ldq(AT(0x544778)))) {                                   /* |x| >= 1.6e16 or ±inf */
        x0 = MOVQ(x2);
        x3 = ldq(AT(0x544640));
        x0 = AND(x0, x3);
        if (c_un(x0, x3)) goto nan;
        eax = (uint32_t)(bits(x) >> 63);
        return atan_tail_huge(AT(0x544788), AT(0x544660 + eax * 8));
    }
    if (!c_ae(x2, ldq(AT(0x544768)))) {                                  /* |x| < 1/32 */
        if (!c_ae(x2, ldq(AT(0x544770)))) {                              /* |x| < 2^-27 */
            if (!c_ne(x2, ldq(AT(0x544738)))) return x;                   /* ±0 */
            if (c_ae(x2, ldq(AT(0x544780)))) return atan_tail_tiny(AT(0x544788), &x);
            return atan_tail_denormal(AT(0x544788), &x);
        }
        x1 = x2;
        x1 = MULP(x1, x2);
        x3 = x1;
        x3 = MULP(x3, x1);
        x5 = ldo(AT(0x544720));
        x5 = MULP(x5, x3);
        x5 = ADDP(x5, ldo(AT(0x544710)));
        x5 = MULP(x5, x3);
        x5 = ADDP(x5, ldo(AT(0x544700)));
        x5 = MULP(x5, x3);
        x5 = ADDP(x5, ldo(AT(0x5446f0)));
        x5 = MUL(x5, x1);
        x3 = x5;
        x3 = _mm_shuffle_pd(x3, x3, 1);
        x5 = ADD(x5, x3);
        x5 = MUL(x5, x7);
        x7 = SUB(x7, x5);
        return lo(x7);
    }
    if (!c_ae(x2, ldq(AT(0x544760)))) {                                  /* |x| < 0.375 */
        x1 = x2;
        x1 = MULP(x1, x2);
        x3 = x1;
        x3 = MULP(x3, x1);
        x5 = ldo(AT(0x5446e0));
        x5 = MULP(x5, x3);
        x5 = ADDP(x5, ldo(AT(0x5446d0)));
        x5 = MULP(x5, x3);
        x5 = ADDP(x5, ldo(AT(0x5446c0)));
        x5 = MULP(x5, x3);
        x5 = ADDP(x5, ldo(AT(0x5446b0)));
        x5 = MULP(x5, x3);
        x5 = ADDP(x5, ldo(AT(0x5446a0)));
        x5 = MULP(x5, x3);
        x5 = ADDP(x5, ldo(AT(0x544690)));
        x5 = MULP(x5, x3);
        x5 = ADDP(x5, ldo(AT(0x544680)));
        x5 = MULP(x5, x3);
        x5 = ADDP(x5, ldo(AT(0x544670)));
        x5 = MUL(x5, x1);
        x3 = x5;
        x3 = _mm_shuffle_pd(x3, x3, 1);
        x5 = ADD(x5, x3);
        x5 = MUL(x5, x7);
        x7 = SUB(x7, x5);
        return lo(x7);
    }
    x6 = MOVQ(x7);                                                       /* 0x5113f8: the sign, put back at the end */
    x6 = XOR(x6, x2);
    if (!c_ae(x2, ldq(AT(0x544758)))) {                                  /* |x| < 8: b from the table */
        x0 = ldq(AT(0x544750));
        x5 = ldq(AT(0x544730));
        x3 = MOVQ(x2);
        x3 = ADD(x3, x0);
        x3 = PSRLQ(x3, 44);
        x3 = PSUBD(x3, x5);
        eax = MOVD_R(x3) * 3u;
        x5 = ldq(AT2(0x545c28 + eax * 8));
        x3 = MOVQ(x2);
        x2 = SUB(x2, x5);
        x3 = MUL(x3, x5);
        x3 = ADD(x3, ldq(AT(0x544748)));
        x2 = DIV(x2, x3);
        x2 = _mm_unpacklo_pd(x2, x2);
    } else {                                                             /* |x| >= 8: π/2 − atan(1/|x|) */
        eax = 0x300u;
        x0 = MOVQ(x2);
        x2 = ldq(AT(0x544740));
        x2 = DIV(x2, x0);
        x2 = _mm_unpacklo_pd(x2, x2);
    }
    x0 = ldq(AT2(0x545c18 + eax * 8));                                   /* 0x511472 */
    x4 = ldq(AT2(0x545c20 + eax * 8));
    x1 = x2;
    x1 = MULP(x1, x2);
    x3 = x1;
    x3 = MULP(x3, x1);
    x5 = ldo(AT(0x544720));
    x5 = MULP(x5, x3);
    x5 = ADDP(x5, ldo(AT(0x544710)));
    x5 = MULP(x5, x3);
    x5 = ADDP(x5, ldo(AT(0x544700)));
    x5 = MULP(x5, x3);
    x5 = ADDP(x5, ldo(AT(0x5446f0)));
    x5 = MUL(x5, x1);
    x3 = x5;
    x3 = _mm_shuffle_pd(x3, x3, 1);
    x5 = ADD(x5, x3);
    x5 = MUL(x5, x2);
    x5 = SUB(x5, x4);
    x5 = SUB(x5, x2);
    x0 = SUB(x0, x5);
    x0 = OR(x0, x6);
    return lo(x0);
nan:                                                                     /* 0x511562 */
    return libm_err(0x3ebu, x, x);
}

/* ---- pow ---- */
/* FUN_0050c389 (__pow_pentium4; FUN_0050c370 __CIpow_pentium4 stores st1 → x, st0 → y and calls it): log2|x| in
 * extra precision (three reciprocal-table steps on the mantissa: 0x540c10 / 0x541830 / 0x542450 with their logs), times
 * y split hi/lo, then 2^(n/128) from the table times a polynomial; the scale built into the exponent, or (near over- /
 * underflow) applied in two steps. Special operands (x <= 0, denormal, inf / NaN, y inf / NaN / 0, y integral for
 * x < 0) go through their own paths. */
static double pow_p4(double x, double y)
{
    X x0 = ldq(&x), x1 = ZERO, x2 = ZERO, x3 = ZERO, x4 = ZERO, x5 = ZERO, x6, x7 = ZERO;
    uint32_t eax, ecx, edx, esi, edi;
    x7 = ldl(x7, PW(0x5444a0));
    x2 = ldl(x2, PW(0x5444b0));
    x7 = AND(x7, x0);
    x4 = MOVSD(x4, x0);
    x0 = PSRLQ(x0, 44);
    eax = PEXTRW(x0, 0);
    x7 = OR(x7, x2);
    ecx = PEXTRW(x4, 3);
    eax = ((eax & 0xffu) + 1u) & 0x1feu;
    x7 = MUL(x7, ldq(PW(0x540c10 + eax * 4)));
    x5 = ldl(x5, PW(0x540c10 + eax * 4));
    eax += eax;
    x6 = ldo(PW(0x541020 + eax * 4));
    edx = 0x7fefu - ecx;
    ecx -= 0x10u;
    ecx |= edx;
    if (ecx >= 0x80000000u) goto x_special;                              /* x <= 0, denormal, inf or NaN */
    ecx = 0;
    edx = 0x3fe7fu;
log2x:                                                                   /* 0x50c406 */
    x1 = MOVD_X(edx);
    x0 = PSUBQ(x0, x1);
    x0 = PSRLQ(x0, 8);
    x0 = CVTDQ2PD(x0);
    x1 = ldl(x1, PW(0x5444f8));
    x3 = MOVSD(x3, x7);
    x7 = PSRLQ(x7, 38);
    eax = PEXTRW(x7, 0);
    x4 = AND(x4, ldo(PW(0x5444a0)));
    eax = ((eax & 0xffu) + 1u) & 0x1feu;
    x3 = MUL(x3, ldq(PW(0x541830 + eax * 4)));
    x5 = MUL(x5, ldq(PW(0x541830 + eax * 4)));
    eax += eax;
    x6 = ADDP(x6, ldo(PW(0x541c40 + eax * 4)));
    x4 = OR(x4, ldo(PW(0x5444b0)));
    x6 = ADD(x6, x0);
    x1 = AND(x1, x4);
    x2 = MOVSD(x2, x3);
    x3 = PSRLQ(x3, 31);
    eax = PEXTRW(x3, 0);
    x0 = ldl(x0, PW(0x5444f8));
    x4 = SUB(x4, x1);
    x7 = ldl(x7, PW(0x544500));
    eax = ((eax & 0x1ffu) + 1u) & 0x3feu;
    x5 = MUL(x5, ldq(PW(0x542450 + eax * 4)));
    x2 = MUL(x2, ldq(PW(0x542450 + eax * 4)));
    x6 = ADDP(x6, ldo(PW(0x542c60 + eax * 8)));
    x0 = AND(x0, x5);
    x5 = SUB(x5, x0);
    x7 = ADD(x7, x2);
    x3 = MOVSD(x3, x0);
    x0 = MUL(x0, x1);
    x1 = MUL(x1, x5);
    x3 = MUL(x3, x4);
    x2 = SUB(x2, x0);
    x4 = MUL(x4, x5);
    x0 = MOVSD(x0, x6);
    x2 = SUB(x2, x1);
    x6 = ADD(x6, x7);
    x1 = ldl(x1, &y);
    eax = PEXTRW(x1, 3);
    x2 = SUB(x2, x3);
    x0 = SUB(x0, x6);
    x3 = ldl(x3, PW(0x5444f8));
    edx = PEXTRW(x6, 3);
    x2 = SUB(x2, x4);
    x4 = MOVSD(x4, x6);
    x0 = ADD(x0, x7);
    x7 = SUB(x7, x2);
    x6 = SUB(x6, x2);
    x7 = _mm_unpacklo_pd(x7, x7);
    eax &= 0x7ff0u;
    if (eax >= 0x7ff0u) goto y_special;                                  /* y inf or NaN */
    edx &= 0x7ff0u;
    eax = eax - 0x3ff0u + edx;
    edx = 0x40a0u - eax;
    eax -= 0x3c70u;
    edx |= eax;
    if (edx >= 0x80000000u) goto range;                                  /* y·log2|x| near the ends */
scale:                                                                   /* 0x50c558 */
    x4 = SUB(x4, x6);
    x2 = SUB(x2, x4);
    x4 = ldl(x4, PW(0x5444f8));
    x3 = AND(x3, x1);
    x4 = AND(x4, x6);
    x0 = SUB(x0, x2);
    x2 = ZERO;
    edx = 0x4060u;
    x2 = PINSRW(x2, edx, 3);
    x5 = MOVSD(x5, x3);
    x3 = MUL(x3, x4);
    x6 = SUB(x6, x4);
    x1 = SUB(x1, x5);
    x3 = MUL(x3, x2);
    x5 = MUL(x5, x6);
    x2 = ldo(PW(0x543c70));
    x4 = MUL(x4, x1);
    eax = (uint32_t)_mm_cvtsd_si32(x3);
    x6 = MUL(x6, x1);
    x1 = ldo(PW(0x543c80));
    x5 = ADD(x5, x4);
    x4 = PSHUFD(x6, 0xee);
    x5 = ADD(x5, x6);
    edx = 0x1ff7fu - eax;
    eax += 0x1e1ffu;
    edx |= eax;
    eax -= 0x1e1ffu;
    if ((int32_t)edx <= 0) goto two_step;
    ecx += eax;
    eax &= 0x7fu;
    ecx = (ecx & 0xffffff80u) + 0x1ff80u;
    x4 = ADD(x4, x0);
    x0 = MOVSD(x0, x3);
    x3 = ADD(x3, ldq(PW(0x544490)));
    x2 = MULP(x2, x7);
    x3 = SUB(x3, ldq(PW(0x544490)));
    x7 = MULP(x7, x7);
    x0 = SUB(x0, x3);
    eax <<= 4;
    x3 = ldo(PW(0x543c90 + eax));
    x6 = ldo(PW(0x5444d0));
    x1 = MULP(x1, x7);
    x2 = ADDP(x2, x1);
    x1 = PSHUFD(x2, 0xee);
    x2 = MUL(x2, x7);
    x7 = ZERO;
    edx = 0x3f80u;
    x2 = ADD(x2, x1);
    x7 = PINSRW(x7, edx, 3);
    x2 = ADD(x2, x4);
    x4 = ldl(x4, PW(0x5444f0));
    x1 = MOVD_X(ecx);
    x2 = MUL(x2, ldq(&y));
    x0 = MUL(x0, x7);
    x1 = PSLLQ(x1, 45);
    x1 = PSHUFD(x1, 0x44);
    x7 = ldo(PW(0x5444e0));
    x5 = ADD(x5, x2);
    x3 = MULP(x3, x1);
    x0 = ADD(x0, x5);
    x0 = _mm_unpacklo_pd(x0, x0);
    x6 = MULP(x6, x0);
    x4 = MUL(x4, x0);
    x0 = MULP(x0, x0);
    x7 = ADDP(x7, x6);
    x7 = MULP(x7, x0);
    x0 = MUL(x0, x3);
    x6 = PSHUFD(x7, 0xee);
    x0 = MUL(x0, x7);
    x5 = PSHUFD(x3, 0xee);
    x6 = MUL(x6, x3);
    x4 = MUL(x4, x3);
    x0 = ADD(x0, x5);
    x0 = ADD(x0, x6);
    x0 = ADD(x0, x4);
    x0 = ADD(x0, x3);
    return lo(x0);

two_step:                                                                /* 0x50cbc0: the scale out of one exponent */
    if ((int32_t)eax <= 0) {
        if ((int32_t)eax <= (int32_t)0xfffc0200u) goto underflow;
        edx = eax;
        eax &= 0x7fu;
        ecx += 0x80u;
        edx = (edx & 0xffffff80u) + 0x3fe80u;
        edi = 0;
    } else {
        if (eax >= 0x40000u) goto overflow;
        edx = eax;
        eax &= 0x7fu;
        ecx += 0x3ff00u;
        edx = (edx - 0x80u) & 0xffffff80u;
        edi = 0x3ff0u;
    }
    x4 = ADD(x4, x0);                                                    /* 0x50cc13 */
    x0 = MOVSD(x0, x3);
    x3 = ADD(x3, ldq(PW(0x544490)));
    esi = edx - 0x1ff80u;
    x2 = MULP(x2, x7);
    x3 = SUB(x3, ldq(PW(0x544490)));
    x7 = MULP(x7, x7);
    x0 = SUB(x0, x3);
    eax <<= 4;
    x3 = ldo(PW(0x543c90 + eax));
    x6 = ldo(PW(0x5444d0));
    x1 = MULP(x1, x7);
    x2 = ADDP(x2, x1);
    x1 = PSHUFD(x2, 0xee);
    x2 = MUL(x2, x7);
    x2 = ADD(x2, x1);
    x2 = ADD(x2, x4);
    x4 = ldl(x4, PW(0x5444f0));
    x1 = MOVD_X(edx);
    edx = (uint32_t)((int32_t)(0u - (edx - 0x1ff80u)) >> 7) + 2u;
    edx += edx & 0x20u;
    x7 = ZERO;
    x7 = PINSRW(x7, 0x3f80u, 3);
    x2 = MUL(x2, ldq(&y));
    x0 = MUL(x0, x7);
    x1 = PSLLQ(x1, 45);
    x1 = PSHUFD(x1, 0x44);
    x7 = ldo(PW(0x5444e0));
    x5 = ADD(x5, x2);
    x3 = MULP(x3, x1);
    x0 = ADD(x0, x5);
    x0 = _mm_unpacklo_pd(x0, x0);
    x6 = MULP(x6, x0);
    x4 = MUL(x4, x0);
    x0 = MULP(x0, x0);
    x7 = ADDP(x7, x6);
    x7 = MULP(x7, x0);
    x0 = MUL(x0, x3);
    x6 = PSHUFD(x7, 0xee);
    x0 = MUL(x0, x7);
    x5 = PSHUFD(x3, 0xee);
    x6 = MUL(x6, x3);
    x4 = MUL(x4, x3);
    x7 = MOVD_X(ecx);
    x7 = PSLLQ(x7, 45);
    x2 = MOVD_X(edx);
    x1 = PCMPEQD(x1, x1);
    x1 = PSLLQX(x1, x2);
    x0 = ADD(x0, x5);
    x0 = ADD(x0, x6);
    x1 = AND(x1, x3);
    x0 = ADD(x0, x4);
    x6 = ZERO;
    x4 = PCMPEQD(x4, x4);
    x4 = PSLLQX(x4, x2);
    x3 = SUB(x3, x1);
    x2 = MOVSD(x2, x1);
    x1 = ADD(x1, x0);
    x1 = AND(x1, x4);
    x6 = PINSRW(x6, edi, 3);
    x2 = SUB(x2, x1);
    x0 = ADD(x0, x2);
    x0 = ADD(x0, x3);
    if ((int32_t)esi > 0) {
        x0 = ADD(x0, x1);
        x0 = MUL(x0, x7);
    } else {
        x0 = MUL(x0, x7);
        x1 = MUL(x1, x7);
        x0 = ADD(x0, x1);
    }
    x6 = MUL(x6, x0);
    x0 = ADD(x0, x6);
    eax = PEXTRW(x0, 3) & 0x7ff0u;
    edx = 0x18u;
    if (eax == 0x7ff0u) goto err;                                        /* overflowed after all */
    edx = 0x19u;
    if (eax == 0) goto err;                                              /* underflowed to a denormal / 0 */
    return lo(x0);

underflow:                                                               /* 0x50cde9: 2^-1022², signed */
    x0 = ldl(x0, PW(0x544538));
    x1 = MOVD_X(ecx);
    x0 = MUL(x0, x0);
    x1 = PSLLQ(x1, 45);
    x0 = OR(x0, x1);
    edx = 0x19u;
    goto err;
overflow:                                                                /* 0x50ce0c: ±2^1023·2^1023 = ±inf */
    edx = 0x18u;
    if (ecx != 0) {
        x0 = ldl(x0, PW(0x544528));
        x0 = MUL(x0, ldq(PW(0x544530)));
    } else {
        x0 = ldl(x0, PW(0x544530));
        x0 = MUL(x0, x0);
    }
    goto err;
range:                                                                   /* 0x50ce3c */
    x4 = PSHUFD(x1, 0x44);
    x4 = MULP(x4, x6);
    eax = PEXTRW(x4, 3) & 0x7ff0u;
    edx = 0x40a0u - eax;
    eax -= 0x3c70u;
    edx |= eax;
    if (edx < 0x80000000u) goto scale;
    if (eax >= 0x80000000u) {                                            /* |y·log2 x| tiny: ±1 (the sign from ecx) */
        ecx |= 0x1ff80u;
        x0 = MOVD_X(ecx);
        x0 = PSLLQ(x0, 45);
        return lo(x0);
    }
    x4 = ldl(x4, &x);                                                    /* 0x50ce90: huge — which end by the signs */
    edx = (PEXTRW(x4, 3) & 0x7ff0u) - 0x3ff0u;
    eax = (PEXTRW(x1, 3) ^ edx) & 0x8000u;
    if (eax != 0) goto underflow;
    goto overflow;

x_special:                                                               /* 0x50c6d7 */
    x1 = ldl(x1, &y);
    x3 = ldl(x3, PW(0x5444c0));
    eax = MOVD_R(x1);
    x2 = MOVSD(x2, x1);
    x1 = AND(x1, x3);
    x1 = PSRLQ(x1, 32);
    ecx = MOVD_R(x1);
    if (ecx >= 0x7ff00000u) goto y_infnan_x_special;
    if ((eax | ecx) == 0) goto y_zero;
    if ((int32_t)edx >= 0) { ecx = 0; goto x_denormal; }                 /* x positive denormal (or +0) */
    edx = (0u - edx) + 0x7fefu;                                          /* x negative: is y an integer, odd? */
    x3 = PSLLQ(x3, 52);
    x2 = OR(x2, x3);
    x3 = MOVD_X(0x3f3u);
    x1 = PSRLQ(x1, 20);
    x1 = PSUBD(x1, x3);
    x3 = ZERO;
    x1 = PMAXSW(x1, x3);
    x2 = PSLLQX(x2, x1);
    x2 = PCMPEQD(x2, x3);
    eax = PMOVMSKB(x2);
    ecx = edx;
    edx &= 0x7fffu;
    if (edx >= 0x7ff0u) goto x_neg_inf_nan;
    if ((eax & 0xffu) != 0xffu) goto y_not_int;
    x1 = ldl(x1, &y);
    x2 = ldl(x2, &y);
    x3 = MOVD_X(0x3f4u);
    x1 = AND(x1, ldo(PW(0x5444c0)));
    x1 = PSRLQ(x1, 52);
    x1 = PSUBD(x1, x3);
    x3 = ldl(x3, PW(0x544520));
    x2 = PSLLQX(x2, x1);
    x2 = PCMPEQD(x2, x3);
    eax = PMOVMSKB(x2) & 0xffu;
    ecx = (0x3ff01u + eax) & 0x40000u;                                   /* the result's sign: y odd */
    if (edx < 0x10u) goto x_denormal;
    edx = 0xbfe7fu;
    x3 = ldl(x3, PW(0x5444a0));
    x2 = ldl(x2, PW(0x5444b0));
    goto log2x;
x_denormal:                                                              /* 0x50c824: |x|·2^64 */
    x0 = ZERO;
    x0 = PINSRW(x0, 0x43f0u, 3);
    x7 = ldl(x7, PW(0x5444a0));
    x2 = ldl(x2, PW(0x5444b0));
    x0 = MUL(x0, x4);
    edx = MOVD_R(x4);
    x4 = PSRLQ(x4, 32);
    eax = MOVD_R(x4);
    if (edx == 0) goto x_lo_zero;
x_scaled:                                                                /* 0x50c858 */
    x7 = AND(x7, x0);
    x4 = MOVSD(x4, x0);
    x0 = AND(x0, ldo(PW(0x5444c0)));
    x0 = PSRLQ(x0, 44);
    eax = PEXTRW(x0, 0);
    x7 = OR(x7, x2);
    eax = ((eax & 0xffu) + 1u) & 0x1feu;
    x7 = MUL(x7, ldq(PW(0x540c10 + eax * 4)));
    x5 = ldl(x5, PW(0x540c10 + eax * 4));
    eax += eax;
    x6 = ldo(PW(0x541020 + eax * 4));
    edx = 0x43e7fu;
    goto log2x;
x_lo_zero:                                                               /* 0x50c8aa */
    if ((eax & 0x7fffffffu) != 0) goto x_scaled;
    if ((uint32_t)(bits(y) >> 32) & 0x80000000u) {                       /* ±0 ^ y < 0: ±inf, divide by zero */
        eax &= ecx << 13;
        x0 = MOVD_X(0x7ff00000u | eax);
        x0 = PSLLQ(x0, 32);
        x1 = ldl(x1, PW(0x5444b0));
        x2 = ldl(x2, &x);
        x1 = DIV(x1, x2);
        edx = 0x1bu;
        goto err;
    }
    eax &= ecx << 13;                                                    /* ±0 ^ y > 0 */
    if (eax != 0) return dbl(*(const uint64_t *)PW(0x544520));          /* −0 (y odd) */
    return 0.0;
x_neg_inf_nan:                                                           /* 0x50c908 */
    x3 = ldl(x3, PW(0x5444a0));
    x1 = ZERO;
    x3 = AND(x3, x4);
    x1 = PCMPEQD(x1, x3);
    if ((PMOVMSKB(x1) & 0xffu) != 0xffu) goto nan_x;                     /* x NaN */
    if ((PEXTRW(x4, 3) & 0x8000u) == 0) goto y_sign_inf0;
    if ((eax & 0xffu) != 0xffu) goto y_sign_0inf;
    x1 = ldl(x1, &y);
    x2 = ldl(x2, &y);
    x3 = MOVD_X(0x3f4u);
    x1 = AND(x1, ldo(PW(0x5444c0)));
    x1 = PSRLQ(x1, 52);
    x1 = PSUBD(x1, x3);
    x3 = ZERO;
    x2 = PSLLQX(x2, x1);
    x2 = PCMPEQD(x2, x3);
    if ((PMOVMSKB(x2) & 0xffu) == 0xffu) goto y_sign_0inf;               /* y even */
    if ((PEXTRW(ldl(x1, &y), 3) & 0x8000u) == 0) return dbl(*(const uint64_t *)PW(0x544518));   /* −inf ^ odd > 0 */
    return dbl(*(const uint64_t *)PW(0x544520));                         /* −inf ^ odd < 0: −0 */
y_sign_0inf:                                                             /* 0x50c9b7: y > 0 → +inf, else +0 */
    if ((PEXTRW(ldl(x1, &y), 3) & 0x8000u) == 0) goto pos_inf;
    return 0.0;
y_sign_inf0:                                                             /* 0x50c9d3 */
    if ((PEXTRW(ldl(x1, &y), 3) & 0x8000u) == 0) goto pos_inf;
    return 0.0;
nan_x:                                                                   /* 0x50c9ef */
    x4 = ADD(x4, x4);
    x0 = MOVSD(x0, x4);
    edx = 0x3eeu;
    goto err;
y_not_int:                                                               /* 0x50ca01: x < 0, y not an integer */
    x2 = ldl(x2, &x);
    eax = MOVD_R(x2);
    x2 = PSRLQ(x2, 32);
    edx = MOVD_R(x2) & 0x7fffffffu;
    ecx = 0;
    if ((eax | edx) == 0) goto x_lo_zero;                                /* −0 */
    x1 = ldl(x1, PW(0x544508));
    x0 = ldl(x0, PW(0x544540));
    x1 = MUL(x1, x1);                                                    /* SNaN·SNaN: invalid */
    edx = 0x1cu;
    goto err;
y_special:                                                               /* 0x50ca48: y inf or NaN, x finite > 0 */
    x4 = ldl(x4, &x);
    x2 = ldl(x2, &y);
    x3 = ldl(x3, PW(0x5444a0));
    x1 = ZERO;
    x3 = AND(x3, x2);
    x1 = PCMPEQD(x1, x3);
    if ((PMOVMSKB(x1) & 0xffu) != 0xffu) goto nan_y;
    if (MOVD_R(x4) == 0) {
        x4 = PSRLQ(x4, 32);
        edx = MOVD_R(x4);
        if (edx == 0x3ff00000u) goto one;                                /* 1 ^ ±inf */
        if (edx == 0xbff00000u) return 1.0;                              /* −1 ^ ±inf */
    }
    goto y_inf;
y_infnan_x_special:                                                      /* 0x50c7e0: y inf / NaN, x special */
    x7 = ldl(x7, &x);
    x4 = ldl(x4, &x);
    edx = MOVD_R(x7);
    x7 = PSRLQ(x7, 32);
    eax = MOVD_R(x7);
    ecx = eax;
    eax &= 0x7fffffffu;
    if (eax > 0x7ff00000u || (eax == 0x7ff00000u && edx > 0)) goto nan_x;
y_inf:                                                                   /* 0x50caa5 */
    x3 = ldl(x3, PW(0x5444a0));
    x1 = ZERO;
    x3 = AND(x3, x2);
    x1 = PCMPEQD(x1, x3);
    if ((PMOVMSKB(x1) & 0xffu) != 0xffu) goto nan_y;
    eax = PEXTRW(x2, 3) & 0x8000u;
    x4 = ldl(x4, &x);
    ecx ^= 0xbff00000u;
    if ((edx | ecx) == 0) goto one;                                      /* −1 ^ ±inf */
    if (eax != 0) {                                                      /* y = −inf */
        if ((PEXTRW(x4, 3) & 0x7ff0u) < 0x3ff0u) goto pos_inf;
        return 0.0;
    }
    if ((PEXTRW(x4, 3) & 0x7ff0u) >= 0x3ff0u) goto pos_inf;              /* y = +inf */
    return 0.0;
pos_inf:                                                                 /* 0x50cb17 */
    return dbl(*(const uint64_t *)PW(0x544510));
nan_y:                                                                   /* 0x50cb1e */
    x2 = ADD(x2, x2);
    x0 = MOVSD(x0, x2);
    edx = 0x3eeu;
    goto err;
y_zero:                                                                  /* 0x50cb2d: x ^ ±0 = 1 */
    eax = MOVD_R(x4);
    x4 = PSRLQ(x4, 32);
    edx = MOVD_R(x4) & 0x7fffffffu;
    ecx = eax;
    eax |= edx;
    x0 = ldl(x0, PW(0x5444b0));
    edx = 0x1au;
    if (eax == 0) goto err;                                              /* ±0 ^ ±0 */
    eax = MOVD_R(x4) & 0x7fffffffu;
    edx = 0x1du;
    if (eax > 0x7ff00000u || (eax == 0x7ff00000u && ecx > 0)) goto err;  /* NaN ^ ±0 */
    return lo(x0);
one:                                                                     /* 0x50cb83 */
    x0 = ldl(x0, PW(0x540c10));
    edx = 0x1cu;
err:                                                                     /* 0x50cb90 */
    return libm_err(edx, x, lo(x0));
}

/* FUN_004fa710 (__CIacos) → FUN_0050b4d0 (__CIacos_pentium4: fstp qword, movq xmm0) → FUN_0050b4ee */
double crt_ci_acos(double x) { return acos_p4(x); }
/* FUN_004fa860 (__CIasin) → FUN_0050bdf0 (__CIasin_pentium4) → FUN_0050be0e */
double crt_ci_asin(double x) { return asin_p4(x); }
/* __CIatan 0x4fc2c0 (IDA folds it into FUN_004fc280, _atan, whose own SSE2 entry 0x5112b8 reaches the same body) →
 * FUN_005112a0 (__CIatan_pentium4: movq xmm7) → FUN_005112be; long double: the x87 tails' st0 */
long double crt_ci_atan(double x) { return atan_p4(x); }
/* FUN_004fa9e0 (__CIpow: st1 = x, st0 = y) → FUN_0050c370 (__CIpow_pentium4: both fstp qword) → FUN_0050c389 */
double crt_ci_pow(double x, double y) { return pow_p4(x, y); }
/* FUN_004fcf70 (__CIlog) → FUN_00512250 (__CIlog_pentium4) → FUN_0051226e */
double crt_ci_log(double x) { return log_p4(x); }

/* ---- the transcribed .rdata (checked = retail at rhost startup) ---- */
/* .rdata 0x53dbd0..0x53f3b0 — acos: [0, 0xf00) the table by |x|'s top bits (16-byte entries), [0xf00, 0x1700) its 8-byte companion, then the constants */
RETAIL_STATIC(0x53dbd0, const uint64_t, crtm_acos_rd, [764]) = {
    0x3ce4facce3dda158u, 0x3fb022bc0ae53100u, 0x3cc53bfc86f52717u, 0x3fb062dd26afc300u,
    0x3ceefc676b1e2c99u, 0x3fb0a2ff4a182100u, 0x3ce1ee31546582c4u, 0x3fb0e32279319d00u,
    0x3ce717fc8c7a10fau, 0x3fb12346b8101d00u, 0x3cec61c29f168d56u, 0x3fb1636c0ac82400u,
    0x3ce0b278d493a30du, 0x3fb1a392756ed200u, 0x3ce019eb3576d563u, 0x3fb1e3b9fc19e500u,
    0x3ce01a4e19fd9730u, 0x3fb223e2a2dfbe00u, 0x3cd8240822c1c109u, 0x3fb2640c6dd76200u,
    0x3ce1c61651af678cu, 0x3fb2a43761187c00u, 0x3cdc1bbc8fbae9e8u, 0x3fb2e46380bb6100u,
    0x3ce9a05f480b300du, 0x3fb32490d0d91000u, 0x3cc80f3f201d555du, 0x3fb364bf558b3800u,
    0x3cd53fa3f37d7d7cu, 0x3fb3a4ef12ec3500u, 0x3ce1f2dc089b2b7eu, 0x3fb3e5200d171800u,
    0x3ccbad42af3e3029u, 0x3fb425524827a700u, 0x3cb3264981c019abu, 0x3fb46585c83a5e00u,
    0x3ce8ca128eca213eu, 0x3fb4a5ba916c7300u, 0x3ccf717e6263c365u, 0x3fb4e5f0a7dbdb00u,
    0x3cc280cadcaa9372u, 0x3fb526280fa74600u, 0x3cd2e1046e9af65au, 0x3fb56660ccee2700u,
    0x3cc0e26a3704d634u, 0x3fb5a69ae3d0b500u, 0x3cc35509ffb3692bu, 0x3fb5e6d6586fec00u,
    0x3cd73b4b2eef9f46u, 0x3fb627132eed9100u, 0x3ce81489c5fc6859u, 0x3fb667516b6c3400u,
    0x3ce7c2559e2b3bf6u, 0x3fb6a791120f3300u, 0x3ce5386d099cd0dcu, 0x3fb6e7d226fabb00u,
    0x3cccf9ab98f38eebu, 0x3fb72814ae53cc00u, 0x3c74df3dd959141au, 0x3fb76858ac403a00u,
    0x3ced6034406ee42cu, 0x3fb7a89e24e6b000u, 0x3ce705f1ef1cd1dbu, 0x3fb7e8e51c6eb600u,
    0x3cdfaedcf03994feu, 0x3fb8292d9700ad00u, 0x3cc4bfbb9daa5c07u, 0x3fb8697798c5d600u,
    0x3cef3d11e5e9a1e0u, 0x3fb8a9c325e85200u, 0x3ca5ff40d81f66fdu, 0x3fb8ea1042932a00u,
    0x3ceabc77d9c9ad61u, 0x3fb92a5ef2f24700u, 0x3ce6f73c93286dafu, 0x3fb96aaf3b328100u,
    0x3cde45a050f306a0u, 0x3fb9ab011f819800u, 0x3ceadca8832fd63cu, 0x3fb9eb54a40e3a00u,
    0x3ca9a717be8f7446u, 0x3fba2ba9cd080800u, 0x3cd8507a6269824eu, 0x3fba6c009e9f9200u,
    0x3ce658252020fcb0u, 0x3fbaac591d066100u, 0x3c9c7d5fbaec405du, 0x3fbaecb34c6ef600u,
    0x3cbc09479a9cbcfbu, 0x3fbb2d0f310cca00u, 0x3cef28a17fe9dc61u, 0x3fbb6d6ccf145500u,
    0x3ce0913fed095469u, 0x3fbbadcc2abb1100u, 0x3cb6fad72acfe356u, 0x3fbbee2d48377700u,
    0x3cb4465b588d16adu, 0x3fbc2e902bc10600u, 0x3ce06e6b15208e58u, 0x3fbc6ef4d9904500u,
    0x3ce52b8d28a954dbu, 0x3fbcaf5b55dec600u, 0x3ce49c06d41b89d6u, 0x3fbcefc3a4e72700u,
    0x3ca995b83421756au, 0x3fbd302dcae51600u, 0x3ce1efa2f7a817d6u, 0x3fbd7099cc155100u,
    0x3ce28abf86e5ba05u, 0x3fbdb107acb5ae00u, 0x3cebdc7b98b60287u, 0x3fbdf17771051800u,
    0x3cc9f098e4a8575fu, 0x3fbe31e91d439600u, 0x3c01d3fac6029027u, 0x3fbe725cb5b24900u,
    0x3c6304cc44aeedd1u, 0x3fbeb2d23e937300u, 0x3cedc1d2d6abe9c7u, 0x3fbef349bc2a7700u,
    0x3cc424276e93a5b2u, 0x3fbf33c332bbe000u, 0x3cd937fc12a2a77au, 0x3fbf743ea68d5b00u,
    0x3cd7d469412d5605u, 0x3fbfb4bc1be5c300u, 0x3ce1625444b26007u, 0x3fbff53b970d1e00u,
    0x3ce8892e889f1153u, 0x3fc02aff52065400u, 0x3cd399e6c452b129u, 0x3fc06b84f8e03200u,
    0x3ce48bd9d825ac2cu, 0x3fc0ac0ed1fe7200u, 0x3cdd0a3f14435314u, 0x3fc0ec9cee9e4800u,
    0x3cf6e566cc67785au, 0x3fc12d2f6006f000u, 0x3cea23f388f8f708u, 0x3fc16dc63789de00u,
    0x3cdf0dac810677c7u, 0x3fc1ae618682e600u, 0x3ce1fec043e0225fu, 0x3fc1ef015e586c00u,
    0x3cf9a905409caf8eu, 0x3fc22fa5d07b9000u, 0x3cf55ef21838a824u, 0x3fc2704eee685d00u,
    0x3cff8f2a58bc1c62u, 0x3fc2b0fcc9a5f300u, 0x3cbecf5f977d1ca9u, 0x3fc2f1af73c6ba00u,
    0x3cf474ca7008baf7u, 0x3fc33266fe688900u, 0x3cee5601b524a2b7u, 0x3fc373237b34de00u,
    0x3cd70a67f9c88f55u, 0x3fc3b3e4fbe10500u, 0x3ceab3b1771fb799u, 0x3fc3f4ab922e4a00u,
    0x3ce8f60c5a19a049u, 0x3fc435774fea2a00u, 0x3cf590402efd87edu, 0x3fc4764846ee8000u,
    0x3ce7f386e5db094eu, 0x3fc4b71e8921b800u, 0x3cf3f6b5bf6a05e3u, 0x3fc4f7fa2876fc00u,
    0x3ceb2216ee7a98afu, 0x3fc538db36ee6900u, 0x3cfabdbd213f8900u, 0x3fc579c1c6953c00u,
    0x3cf0e31e6fe1ac47u, 0x3fc5baade9860800u, 0x3cf5f7c8466578c3u, 0x3fc5fb9fb1e8e300u,
    0x3ce2da54fff947d4u, 0x3fc63c9731f39d00u, 0x3cf91980da09e656u, 0x3fc67d947be9ee00u,
    0x3cc2ac8330e59aa5u, 0x3fc6be97a21daf00u, 0x3cff834061fdcad9u, 0x3fc6ffa0b6ef0500u,
    0x3cc19692a5301ca6u, 0x3fc740afcccca000u, 0x3cfa1d31e70d14a1u, 0x3fc781c4f633e200u,
    0x3ce2551a612ea884u, 0x3fc7c2e045b12100u, 0x3cd2f488a895499du, 0x3fc80401cddfd100u,
    0x3cd1e3b709c7d6f9u, 0x3fc84529a16ac000u, 0x3cfec1acb4fe144fu, 0x3fc88657d30c4900u,
    0x3cf32965dd309857u, 0x3fc8c78c758e8e00u, 0x3cc8540ae794a2feu, 0x3fc908c79bcba900u,
    0x3cf8893fa4c1cfd5u, 0x3fc94a0958ade600u, 0x3cfc39374f500721u, 0x3fc98b51bf2ffe00u,
    0x3cf9a458e91d3bf5u, 0x3fc9cca0e25d4a00u, 0x3cf2f1d43a653a56u, 0x3fca0df6d551fe00u,
    0x3ccf60dca86d57efu, 0x3fca4f53ab3b6200u, 0x3cf4a62717645434u, 0x3fca90b777580a00u,
    0x3cfc0103de5980d0u, 0x3fcad2224cf81400u, 0x3cf253a9ddf4b964u, 0x3fcb13943f7d5f00u,
    0x3cf478069d1854b7u, 0x3fcb550d625bc600u, 0x3cf781237ae75ca3u, 0x3fcb968dc9195e00u,
    0x3ceabe97130ebc31u, 0x3fcbd815874eb100u, 0x3cfab817856177e3u, 0x3fcc19a4b0a6f900u,
    0x3cfe394e1bf1eafdu, 0x3fcc5b3b58e06100u, 0x3ce35d275990bd9au, 0x3fcc9cd993cc4000u,
    0x3cea45ee1cc8ad1au, 0x3fccde7f754f5600u, 0x3cf45880c3975321u, 0x3fcd202d11620f00u,
    0x3cf6e107923ab243u, 0x3fcd61e27c10c000u, 0x3cfb24b0af3cae42u, 0x3fcda39fc97be700u,
    0x3ce94755a9ea582bu, 0x3fcde5650dd86d00u, 0x3cd7078adb06553eu, 0x3fce27325d6fe500u,
    0x3cead949008ea106u, 0x3fce6907cca0d000u, 0x3ce1d6b310d6fd47u, 0x3fceaae56fdee000u,
    0x3cc16e99cedadb20u, 0x3fceeccb5bb33900u, 0x3cc75ee47c8b09e9u, 0x3fcf2eb9a4bcb600u,
    0x3cd3ac6a1a6f3e83u, 0x3fcf70b05fb02e00u, 0x3cf7c199b3f05331u, 0x3fcfb2afa158b800u,
    0x3cfc6cc3ea9e931cu, 0x3fcff4b77e97f300u, 0x3cf715dcb2782e6fu, 0x3fd01b6406332500u,
    0x3d007bbd13f8869du, 0x3fd04cf8ad203400u, 0x3d06c521567fcb11u, 0x3fd08f23ce016200u,
    0x3d0967401a01f08du, 0x3fd0d1610f0c1e00u, 0x3d097aa4020fe547u, 0x3fd113b0c65d8800u,
    0x3d0d87369da09601u, 0x3fd156134ada6f00u, 0x3d0562b220f38e4au, 0x3fd19888f4342700u,
    0x3ce13ede7490b52fu, 0x3fd1db121aed7700u, 0x3cf8d7d6cc60eb61u, 0x3fd21daf185fa300u,
    0x3d0765ae09dd611fu, 0x3fd2606046bf9500u, 0x3d09661619fa2f12u, 0x3fd2a32601231e00u,
    0x3cf834546d533595u, 0x3fd2e600a3865700u, 0x3cb9efaf1d7ab552u, 0x3fd328f08ad12000u,
    0x3cf35976b217dee2u, 0x3fd36bf614dcc000u, 0x3d0b2eeb0e59e070u, 0x3fd3af11a079a600u,
    0x3cf0819827b33885u, 0x3fd3f2438d754b00u, 0x3d0c7b3c9413fc6au, 0x3fd4358c3ca03200u,
    0x3d0964bdc3d70397u, 0x3fd478ec0fd41900u, 0x3d0cdb89176122e8u, 0x3fd4bc6369fa4000u,
    0x3d0839f45b8f25a7u, 0x3fd4fff2af11e200u, 0x3cc38d46d310526bu, 0x3fd5439a4436d000u,
    0x3cec5facdc0a9fc5u, 0x3fd5875a8fa83500u, 0x3d082a056b89a1c8u, 0x3fd5cb33f8cf8a00u,
    0x3ce62869782b2a8du, 0x3fd60f26e847b100u, 0x3d04796c0a72c7cau, 0x3fd65333c7e43a00u,
    0x3cfd6a870a03117au, 0x3fd6975b02b8e300u, 0x3ce3d9e5812799b1u, 0x3fd6db9d05213b00u,
    0x3d08c6939f846807u, 0x3fd71ffa3cc87f00u, 0x3ce39c133af39b89u, 0x3fd7647318b1ad00u,
    0x3d0db033ec17a30eu, 0x3fd7a908093fc100u, 0x3ce442bb6d219c7bu, 0x3fd7edb9803e3c00u,
    0x3d003298182a0b9au, 0x3fd83287f0e9cf00u, 0x3d0f476f79cd4d63u, 0x3fd87773cff95600u,
    0x3cf5248bb71e4b38u, 0x3fd8bc7d93a70400u, 0x3cf4ffa86c03e743u, 0x3fd901a5b3b9cf00u,
    0x3cdba4032d968ff1u, 0x3fd946eca98f2700u, 0x3cbe7be1ab8c95c9u, 0x3fd98c52f024e800u,
    0x3cfdcb4229a88adcu, 0x3fd9d1d904239800u, 0x3cd818c3c1ebfac7u, 0x3fda177f63e8ef00u,
    0x3cf7d17efea8203fu, 0x3fda5d468f92a500u, 0x3d0ee2b526a79dbcu, 0x3fdaa32f09099800u,
    0x3cc545c014943439u, 0x3fdae939540d3f00u, 0x3cfd298f0bcb2a39u, 0x3fdb2f65f63f6c00u,
    0x3d0f46219c3642fdu, 0x3fdb75b577307500u, 0x3d0b9096eb994d88u, 0x3fdbbc28606bab00u,
    0x3ce912ecb3ffdc91u, 0x3fdc02bf3d843400u, 0x3d03c102038b704bu, 0x3fdc497a9c224700u,
    0x3ce23577547dbe24u, 0x3fdc905b0c10d400u, 0x3cbf6217ae80aadfu, 0x3fdcd7611f4b8a00u,
    0x3d08b9370246611bu, 0x3fdd1e8d6a0d5600u, 0x3cfe799a1caf5494u, 0x3fdd65e082df5200u,
    0x3ce065d0ec2d5d4du, 0x3fddad5b02a82400u, 0x3cf9f7adea9ee333u, 0x3fddf4fd84bbe100u,
    0x3d0de46f5a51f49cu, 0x3fde3cc8a6ec6e00u, 0x3cdc78f6490a2d31u, 0x3fde84bd099a6600u,
    0x3d0ba75db6ad4905u, 0x3fdeccdb4fc68500u, 0x3d0e881e78dacbedu, 0x3fdf15241f23b300u,
    0x3d06d8897a7f6e8bu, 0x3fdf5d9820299400u, 0x3cf8c568e69982a7u, 0x3fdfa637fe27bf00u,
    0x3d010f1ac0685d79u, 0x3fdfef0467599500u, 0x3cf20e63d153de0bu, 0x3fe01bff067d6200u,
    0x3d01abda24b59907u, 0x3fe04092d1ae3b00u, 0x3d1b2991b98e444fu, 0x3fe0653df0fd9f00u,
    0x3cfb5c445db0513au, 0x3fe08a00c1cae300u, 0x3ced5941cd486e46u, 0x3fe0aedba3221c00u,
    0x3d19b6701042299bu, 0x3fe0e651e8522900u, 0x3cf1f1be7bb3f0ecu, 0x3fe1309cbf4cdb00u,
    0x3ce81dd055b792f1u, 0x3fe17b4ee1641300u, 0x3d0b31d463d6bbb9u, 0x3fe1c66b9ffd6600u,
    0x3d14290186b44f69u, 0x3fe211f66db3a500u, 0x3d0052f0c90a1e8du, 0x3fe25df2e05b6c00u,
    0x3d10699cc524cc1eu, 0x3fe2aa64b32f7700u, 0x3d1b8343b81df8beu, 0x3fe2f74fc9289a00u,
    0x3d1bdde431bc8275u, 0x3fe344b82f859a00u, 0x3d1d2619ba201205u, 0x3fe392a22087b700u,
    0x3cf15d0b3143fe69u, 0x3fe3e11206694500u, 0x3cf1d367143da658u, 0x3fe4300c7e945000u,
    0x3d0de5f1e93b0759u, 0x3fe47f965d201d00u, 0x3cfefd6da9a38a1eu, 0x3fe4cfb4b09d1a00u,
    0x3ce2798b38e54193u, 0x3fe5206cc637e000u, 0x3d1cebe5ce361653u, 0x3fe571c42e3d0b00u,
    0x3d06db04d58c602bu, 0x3fe5c3c0c108f900u, 0x3d10352125d3c782u, 0x3fe61668a46ffa00u,
    0x3d1ce7c4b779da7fu, 0x3fe669c251ad6900u, 0x3d19c6b29937c576u, 0x3fe6bdd49bea0500u,
    0x3d123bb8de524464u, 0x3fe712a6b76c6e00u, 0x3d14ed23742a1962u, 0x3fe7684041897800u,
    0x3d04ded0bb1b85f5u, 0x3fe7bea9496d5a00u, 0x3d1440eb506ff105u, 0x3fe815ea59dab000u,
    0x3d0903bfcfb17fe2u, 0x3fe86e0c84010700u, 0x3d1bb33f98d0cd75u, 0x3fe8c7196b922500u,
    0x3d105e272d4d455au, 0x3fe9211b54441000u, 0x3d1a3d6ecac25a3au, 0x3fe97c1d30f5b700u,
    0x3d1fa7fcde4fd007u, 0x3fe9d82ab4b5fd00u, 0x3d147bd207497d6du, 0x3fea355065f87f00u,
    0x3d140f495a7dfa2bu, 0x3fea939bb451e200u, 0x3cf73b63186f5ef5u, 0x3feaf31b11270200u,
    0x3cf1e1722fb4750au, 0x3feb53de0bcffc00u, 0x3d0c31ddd0ca6985u, 0x3febb5f571cb0500u,
    0x3d1e11d7b6ab862fu, 0x3fec197373bc7b00u, 0x3d0d7f17f5265656u, 0x3fec7e6bd023da00u,
    0x3cfd1a09a008995bu, 0x3fece4f404e29b00u, 0x3cd5a7fb0d1d4276u, 0x3fed4d2388f63600u,
    0x3cdbda21f01193f2u, 0x3fedb714101e0a00u, 0x3ce7231177f85f71u, 0x3fee22e1da97bb00u,
    0x3cf9e452a299b1d2u, 0x3fee90ac13b18200u, 0x3d1e431faf3d196bu, 0x3fef009542b71200u,
    0x3cf4ca9c5fe08810u, 0x3fef72c3d2c57500u, 0x3d1aa68f14d779f2u, 0x3fefe762b7774400u,
    0x3ced6e11782c28fcu, 0x3ff02f511b223c00u, 0x3d2971fc71c1ffc0u, 0x3ff06c5c6f8ce900u,
    0x3d2654e5a5fb29deu, 0x3ff0aaf261370000u, 0x3cf8054c158610deu, 0x3ff0eb367c3fd600u,
    0x3fefefbb9d85b0fdu, 0x3fefef395a448f23u, 0x3fefeeb513dad6c5u, 0x3fefee2eca2f8598u,
    0x3fefeda67d29363eu, 0x3fefed1c2cae202cu, 0x3fefec8fd8a41794u, 0x3fefec0180f08d4du,
    0x3fefeb7125788eb6u, 0x3fefeadec620c59fu, 0x3fefea4a62cd782fu, 0x3fefe9b3fb6288c8u,
    0x3fefe91b8fc375edu, 0x3fefe8811fd35a28u, 0x3fefe7e4ab74ebecu, 0x3fefe746328a7d7bu,
    0x3fefe6a5b4f5fcc9u, 0x3fefe6033298f35fu, 0x3fefe55eab54863eu, 0x3fefe4b81f0975c2u,
    0x3fefe40f8d981d81u, 0x3fefe364f6e07434u, 0x3fefe2b85ac20b8eu, 0x3fefe209b91c1028u,
    0x3fefe15911cd4957u, 0x3fefe0a664b41914u, 0x3fefdff1b1ae7bd8u, 0x3fefdf3af89a087cu,
    0x3fefde823953f017u, 0x3fefddc773b8fddeu, 0x3fefdd0aa7a59702u, 0x3fefdc4bd4f5ba8du,
    0x3fefdb8afb85013fu, 0x3fefdac81b2e9d6cu, 0x3fefda0333cd5ad7u, 0x3fefd93c453b9e8fu,
    0x3fefd8734f5366cau, 0x3fefd7a851ee4ac4u, 0x3fefd6db4ce57a92u, 0x3fefd60c4011bf04u,
    0x3fefd53b2b4b797bu, 0x3fefd4680e6aa3c3u, 0x3fefd392e946cfefu, 0x3fefd2bbbbb7282du,
    0x3fefd1e285926ea2u, 0x3fefd10746aefd40u, 0x3fefd029fee2c59fu, 0x3fefcf4aae0350d3u,
    0x3fefce6953e5bf43u, 0x3fefcd85f05ec87fu, 0x3fefcca08342bb15u, 0x3fefcbb90c657c69u,
    0x3fefcacf8b9a8886u, 0x3fefc9e400b4f1f7u, 0x3fefc8f66b876195u, 0x3fefc806cbe41663u,
    0x3fefc715219ce558u, 0x3fefc6216c833938u, 0x3fefc52bac681266u, 0x3fefc433e11c06b0u,
    0x3fefc33a0a6f4129u, 0x3fefc23e283181f3u, 0x3fefc1403a321e12u, 0x3fefc040403fff3eu,
    0x3fefbebc72814922u, 0x3fefbcb0348a8536u, 0x3fefba9bc34003f7u, 0x3fefb87f1d04d3a4u,
    0x3fefb65a40353637u, 0x3fefb42d2b269ae4u, 0x3fefb1f7dc279777u, 0x3fefafba517fe194u,
    0x3fefad74897047dcu, 0x3fefab268232aaf1u, 0x3fefa8d039f9f658u, 0x3fefa671aef21942u,
    0x3fefa40adf3fff2fu, 0x3fefa19bc9018876u, 0x3fef9f246a4d82acu, 0x3fef9ca4c133a0e7u,
    0x3fef9a1ccbbc73e4u, 0x3fef978c87e9620cu, 0x3fef94f3f3b49f56u, 0x3fef92530d112508u,
    0x3fef8fa9d1eaa956u, 0x3fef8cf8402596dfu, 0x3fef8a3e559f0408u, 0x3fef877c102caa32u,
    0x3fef84b16d9cdcd0u, 0x3fef81de6bb68056u, 0x3fef7f0308390106u, 0x3fef7c1f40dc4998u,
    0x3fef79331350b9c1u, 0x3fef763e7d3f1c8cu, 0x3fef73417c489e96u, 0x3fef703c0e06c423u,
    0x3fef6d2e300b5f08u, 0x3fef6a17dfe08474u, 0x3fef66f91b08828fu, 0x3fef63d1defdd5efu,
    0x3fef60a229331eedu, 0x3fef5d69f71316ccu, 0x3fef5a29460084b3u, 0x3fef56e01356328bu,
    0x3fef538e5c66e1a6u, 0x3fef50341e7d3f42u, 0x3fef4cd156dbd8e2u, 0x3fef496602bd107bu,
    0x3fef45f21f531075u, 0x3fef4275a9c7bf7cu, 0x3fef3ef09f3cb431u, 0x3fef3b62fccb289du,
    0x3fef37ccbf83ed86u, 0x3fef342de46f5d88u, 0x3fef3086688d500eu, 0x3fef2cd648d50c0cu,
    0x3fef291d82353a99u, 0x3fef255c1193d949u, 0x3fef2191f3ce2c66u, 0x3fef1dbf25b8b0eau,
    0x3fef19e3a41f0e4eu, 0x3fef15ff6bc40824u, 0x3fef121279616f80u, 0x3fef0e1cc9a8142au,
    0x3fef0a1e593fb59cu, 0x3fef061724c6f3cdu, 0x3fef020728d33fc2u, 0x3feefdee61f0cbeeu,
    0x3feef7b8b37939f8u, 0x3feeef52390d1539u, 0x3feee6c852e79225u, 0x3feede1ae3a3af46u,
    0x3feed549cd40b9fcu, 0x3feecc54f120186au, 0x3feec33c300303b3u, 0x3feeb9ff6a08321fu,
    0x3feeb09e7ea970c1u, 0x3feea7194cb92c17u, 0x3fee9d6fb25fe740u, 0x3fee93a18d19a137u,
    0x3fee89aeb9b3279fu, 0x3fee7f9714475693u, 0x3fee755a783c44e7u, 0x3fee6af8c0405c60u,
    0x3fee6071c6475d29u, 0x3fee55c563874c0bu, 0x3fee4af370754aaeu, 0x3fee3ffbc4c25943u,
    0x3fee34de375800ebu, 0x3fee299a9e54e61bu, 0x3fee1e30cf09424bu, 0x3fee12a09df34426u,
    0x3fee06e9debb556cu, 0x3fedfb0c643045b7u, 0x3fedef080043594bu, 0x3fede2dc84043af9u,
    0x3fedd689bf9cd040u, 0x3fedca0f824cee9fu, 0x3fedbd6d9a65f123u, 0x3fedb0a3d5462d1fu,
    0x3feda3b1ff5444f3u, 0x3fed9697e3fa57ceu, 0x3fed89554da10d2au, 0x3fed7bea05aa7accu,
    0x3fed6e55d46ce40fu, 0x3fed6098812d510au, 0x3fed52b1d219fc3eu, 0x3fed44a18c449556u,
    0x3fed3667739c576fu, 0x3fed28034ae7f155u, 0x3fed1974d3bf3e18u, 0x3fed0abbce84cc32u,
    0x3fecfbd7fa5f3181u, 0x3fececc915322a24u, 0x3fecdd8edb97805bu, 0x3fecce2908d7bb4eu,
    0x3fecbe9756e2929au, 0x3fecaed97e47246cu, 0x3fec9eef362bebd9u, 0x3fec8ed8344674f1u,
    0x3fec7e942cd2cc10u, 0x3fec6e22d28aa5b5u, 0x3fec5d83d69c3c15u, 0x3fec4cb6e8a0df7cu,
    0x3fec3bbbb693366cu, 0x3fec2a91ecc52a36u, 0x3fec193935d57cbdu, 0x3fec07b13aa503cau,
    0x3febf5f9a24b8648u, 0x3febe412120c3773u, 0x3febd1fa2d49cbf1u, 0x3febbfb1957a2482u,
    0x3feba3e88e5c39edu, 0x3feb7e2e7c3ed68eu, 0x3feb57aa912de205u, 0x3feb3059735c5e90u,
    0x3feb0837a370523au, 0x3feadf417a62a16du, 0x3feab5732734fa47u, 0x3fea8ac8ac79d249u,
    0x3fea5f3dddaa0225u, 0x3fea32ce5c4305efu, 0x3fea057594a84fc8u, 0x3fe9d72ebac16dd6u,
    0x3fe9a7f4c64dfe16u, 0x3fe977c26ee7878au, 0x3fe9469227a84b4bu, 0x3fe9145e1a6cf381u,
    0x3fe8e12022a5ab3au, 0x3fe8acd1c7a997f1u, 0x3fe8776c367dda86u, 0x3fe840e83aff1d1du,
    0x3fe8093e385a3700u, 0x3fe7d06620bd8524u, 0x3fe796576c292765u, 0x3fe75b090e40447au,
    0x3fe71e716af8a794u, 0x3fe6e0864a0050d6u, 0x3fe6a13cc8a9b946u, 0x3fe660894a2751ccu,
    0x3fe61e5f65d4d978u, 0x3fe5dab1d341202au, 0x3fe59572539c229bu, 0x3fe54e91981b7778u,
    0x3fe505ff24d0e46bu, 0x3fe4bba92f53830au, 0x3fe46f7c7879a3bdu, 0x3fe4216420369e50u,
    0x3fe3d14972795a11u, 0x3fe37f13aba2fbb6u, 0x3fe32aa7b2d3fd8fu, 0x3fe2d3e7c7da540au,
    0x3fe27ab321f3dcf1u, 0x3fe21ee57bd01fd8u, 0x3fe1c0568830ae9du, 0x3fe15ed9491d3888u,
    0x3fe0fa3b41afe8adu, 0x3fe0924377cc95c0u, 0x3fe026b137474acau, 0x3fdf6e75051127beu,
    0x3fde87142982b1b1u, 0x3fdd96799ba6f66du, 0x3fdc9bbc9bb903fau, 0x3fdb95c8d37c8daau,
    0x3fda8351e7be222cu, 0x3fd962c20e982febu, 0x3fd83220fb335650u, 0x3fd6eeee8953be07u,
    0x3fd595e8ede2700du, 0x3fd422aeba618156u, 0x3fd28f1c6c540fbau, 0x3fd0d21c6aeb7150u,
    0x3fcdba59d10bfe08u, 0x3fc92ca4f0107011u, 0x3fc389d6226c1299u, 0x3fb69af589b35963u,
    0x3c91a62633145c07u, 0x3ff921fb54442d18u, 0xbca1a62633145c07u, 0xc00921fb54442d18u,
    0x3ca1a62633145c07u, 0x400921fb54442d18u, 0x8000000000000000u, 0x0000000000000000u,
    0xfffffffff8000000u, 0xfffffffff8000000u, 0x7fffffc000000000u, 0x0000000000000000u,
    0x0000000000000000u, 0xbfc5555555555555u, 0xbfb3333333333333u, 0xbfa6db6db6db6db7u,
    0x3f96e8ba2e8ba2e9u, 0x3fb3333333333333u, 0x3f9f1c71c71c71c7u, 0x3fc5555555555555u,
    0x3f91c4ec4ec4ec4fu, 0x3fa6db6db6db6db7u, 0x3f87a87878787224u, 0x3f8c99999999999au,
    0x7fffffffffffffffu, 0xffffc00000000000u, 0x3ff0000000000000u, 0x3fe0000000000000u,
};
/* .rdata 0x53f440..0x540be8 — asin: same layout as acos's */
RETAIL_STATIC(0x53f440, const uint64_t, crtm_asin_rd, [757]) = {
    0x3ce4facce3dda158u, 0x3fb022bc0ae53100u, 0x3cc53bfc86f52717u, 0x3fb062dd26afc300u,
    0x3ceefc676b1e2c99u, 0x3fb0a2ff4a182100u, 0x3ce1ee31546582c4u, 0x3fb0e32279319d00u,
    0x3ce717fc8c7a10fau, 0x3fb12346b8101d00u, 0x3cec61c29f168d56u, 0x3fb1636c0ac82400u,
    0x3ce0b278d493a30du, 0x3fb1a392756ed200u, 0x3ce019eb3576d563u, 0x3fb1e3b9fc19e500u,
    0x3ce01a4e19fd9730u, 0x3fb223e2a2dfbe00u, 0x3cd8240822c1c109u, 0x3fb2640c6dd76200u,
    0x3ce1c61651af678cu, 0x3fb2a43761187c00u, 0x3cdc1bbc8fbae9e8u, 0x3fb2e46380bb6100u,
    0x3ce9a05f480b300du, 0x3fb32490d0d91000u, 0x3cc80f3f201d555du, 0x3fb364bf558b3800u,
    0x3cd53fa3f37d7d7cu, 0x3fb3a4ef12ec3500u, 0x3ce1f2dc089b2b7eu, 0x3fb3e5200d171800u,
    0x3ccbad42af3e3029u, 0x3fb425524827a700u, 0x3cb3264981c019abu, 0x3fb46585c83a5e00u,
    0x3ce8ca128eca213eu, 0x3fb4a5ba916c7300u, 0x3ccf717e6263c365u, 0x3fb4e5f0a7dbdb00u,
    0x3cc280cadcaa9372u, 0x3fb526280fa74600u, 0x3cd2e1046e9af65au, 0x3fb56660ccee2700u,
    0x3cc0e26a3704d634u, 0x3fb5a69ae3d0b500u, 0x3cc35509ffb3692bu, 0x3fb5e6d6586fec00u,
    0x3cd73b4b2eef9f46u, 0x3fb627132eed9100u, 0x3ce81489c5fc6859u, 0x3fb667516b6c3400u,
    0x3ce7c2559e2b3bf6u, 0x3fb6a791120f3300u, 0x3ce5386d099cd0dcu, 0x3fb6e7d226fabb00u,
    0x3cccf9ab98f38eebu, 0x3fb72814ae53cc00u, 0x3c74df3dd959141au, 0x3fb76858ac403a00u,
    0x3ced6034406ee42cu, 0x3fb7a89e24e6b000u, 0x3ce705f1ef1cd1dbu, 0x3fb7e8e51c6eb600u,
    0x3cdfaedcf03994feu, 0x3fb8292d9700ad00u, 0x3cc4bfbb9daa5c07u, 0x3fb8697798c5d600u,
    0x3cef3d11e5e9a1e0u, 0x3fb8a9c325e85200u, 0x3ca5ff40d81f66fdu, 0x3fb8ea1042932a00u,
    0x3ceabc77d9c9ad61u, 0x3fb92a5ef2f24700u, 0x3ce6f73c93286dafu, 0x3fb96aaf3b328100u,
    0x3cde45a050f306a0u, 0x3fb9ab011f819800u, 0x3ceadca8832fd63cu, 0x3fb9eb54a40e3a00u,
    0x3ca9a717be8f7446u, 0x3fba2ba9cd080800u, 0x3cd8507a6269824eu, 0x3fba6c009e9f9200u,
    0x3ce658252020fcb0u, 0x3fbaac591d066100u, 0x3c9c7d5fbaec405du, 0x3fbaecb34c6ef600u,
    0x3cbc09479a9cbcfbu, 0x3fbb2d0f310cca00u, 0x3cef28a17fe9dc61u, 0x3fbb6d6ccf145500u,
    0x3ce0913fed095469u, 0x3fbbadcc2abb1100u, 0x3cb6fad72acfe356u, 0x3fbbee2d48377700u,
    0x3cb4465b588d16adu, 0x3fbc2e902bc10600u, 0x3ce06e6b15208e58u, 0x3fbc6ef4d9904500u,
    0x3ce52b8d28a954dbu, 0x3fbcaf5b55dec600u, 0x3ce49c06d41b89d6u, 0x3fbcefc3a4e72700u,
    0x3ca995b83421756au, 0x3fbd302dcae51600u, 0x3ce1efa2f7a817d6u, 0x3fbd7099cc155100u,
    0x3ce28abf86e5ba05u, 0x3fbdb107acb5ae00u, 0x3cebdc7b98b60287u, 0x3fbdf17771051800u,
    0x3cc9f098e4a8575fu, 0x3fbe31e91d439600u, 0x3c01d3fac6029027u, 0x3fbe725cb5b24900u,
    0x3c6304cc44aeedd1u, 0x3fbeb2d23e937300u, 0x3cedc1d2d6abe9c7u, 0x3fbef349bc2a7700u,
    0x3cc424276e93a5b2u, 0x3fbf33c332bbe000u, 0x3cd937fc12a2a77au, 0x3fbf743ea68d5b00u,
    0x3cd7d469412d5605u, 0x3fbfb4bc1be5c300u, 0x3ce1625444b26007u, 0x3fbff53b970d1e00u,
    0x3ce8892e889f1153u, 0x3fc02aff52065400u, 0x3cd399e6c452b129u, 0x3fc06b84f8e03200u,
    0x3ce48bd9d825ac2cu, 0x3fc0ac0ed1fe7200u, 0x3cdd0a3f14435314u, 0x3fc0ec9cee9e4800u,
    0x3cf6e566cc67785au, 0x3fc12d2f6006f000u, 0x3cea23f388f8f708u, 0x3fc16dc63789de00u,
    0x3cdf0dac810677c7u, 0x3fc1ae618682e600u, 0x3ce1fec043e0225fu, 0x3fc1ef015e586c00u,
    0x3cf9a905409caf8eu, 0x3fc22fa5d07b9000u, 0x3cf55ef21838a824u, 0x3fc2704eee685d00u,
    0x3cff8f2a58bc1c62u, 0x3fc2b0fcc9a5f300u, 0x3cbecf5f977d1ca9u, 0x3fc2f1af73c6ba00u,
    0x3cf474ca7008baf7u, 0x3fc33266fe688900u, 0x3cee5601b524a2b7u, 0x3fc373237b34de00u,
    0x3cd70a67f9c88f55u, 0x3fc3b3e4fbe10500u, 0x3ceab3b1771fb799u, 0x3fc3f4ab922e4a00u,
    0x3ce8f60c5a19a049u, 0x3fc435774fea2a00u, 0x3cf590402efd87edu, 0x3fc4764846ee8000u,
    0x3ce7f386e5db094eu, 0x3fc4b71e8921b800u, 0x3cf3f6b5bf6a05e3u, 0x3fc4f7fa2876fc00u,
    0x3ceb2216ee7a98afu, 0x3fc538db36ee6900u, 0x3cfabdbd213f8900u, 0x3fc579c1c6953c00u,
    0x3cf0e31e6fe1ac47u, 0x3fc5baade9860800u, 0x3cf5f7c8466578c3u, 0x3fc5fb9fb1e8e300u,
    0x3ce2da54fff947d4u, 0x3fc63c9731f39d00u, 0x3cf91980da09e656u, 0x3fc67d947be9ee00u,
    0x3cc2ac8330e59aa5u, 0x3fc6be97a21daf00u, 0x3cff834061fdcad9u, 0x3fc6ffa0b6ef0500u,
    0x3cc19692a5301ca6u, 0x3fc740afcccca000u, 0x3cfa1d31e70d14a1u, 0x3fc781c4f633e200u,
    0x3ce2551a612ea884u, 0x3fc7c2e045b12100u, 0x3cd2f488a895499du, 0x3fc80401cddfd100u,
    0x3cd1e3b709c7d6f9u, 0x3fc84529a16ac000u, 0x3cfec1acb4fe144fu, 0x3fc88657d30c4900u,
    0x3cf32965dd309857u, 0x3fc8c78c758e8e00u, 0x3cc8540ae794a2feu, 0x3fc908c79bcba900u,
    0x3cf8893fa4c1cfd5u, 0x3fc94a0958ade600u, 0x3cfc39374f500721u, 0x3fc98b51bf2ffe00u,
    0x3cf9a458e91d3bf5u, 0x3fc9cca0e25d4a00u, 0x3cf2f1d43a653a56u, 0x3fca0df6d551fe00u,
    0x3ccf60dca86d57efu, 0x3fca4f53ab3b6200u, 0x3cf4a62717645434u, 0x3fca90b777580a00u,
    0x3cfc0103de5980d0u, 0x3fcad2224cf81400u, 0x3cf253a9ddf4b964u, 0x3fcb13943f7d5f00u,
    0x3cf478069d1854b7u, 0x3fcb550d625bc600u, 0x3cf781237ae75ca3u, 0x3fcb968dc9195e00u,
    0x3ceabe97130ebc31u, 0x3fcbd815874eb100u, 0x3cfab817856177e3u, 0x3fcc19a4b0a6f900u,
    0x3cfe394e1bf1eafdu, 0x3fcc5b3b58e06100u, 0x3ce35d275990bd9au, 0x3fcc9cd993cc4000u,
    0x3cea45ee1cc8ad1au, 0x3fccde7f754f5600u, 0x3cf45880c3975321u, 0x3fcd202d11620f00u,
    0x3cf6e107923ab243u, 0x3fcd61e27c10c000u, 0x3cfb24b0af3cae42u, 0x3fcda39fc97be700u,
    0x3ce94755a9ea582bu, 0x3fcde5650dd86d00u, 0x3cd7078adb06553eu, 0x3fce27325d6fe500u,
    0x3cead949008ea106u, 0x3fce6907cca0d000u, 0x3ce1d6b310d6fd47u, 0x3fceaae56fdee000u,
    0x3cc16e99cedadb20u, 0x3fceeccb5bb33900u, 0x3cc75ee47c8b09e9u, 0x3fcf2eb9a4bcb600u,
    0x3cd3ac6a1a6f3e83u, 0x3fcf70b05fb02e00u, 0x3cf7c199b3f05331u, 0x3fcfb2afa158b800u,
    0x3cfc6cc3ea9e931cu, 0x3fcff4b77e97f300u, 0x3cf715dcb2782e6fu, 0x3fd01b6406332500u,
    0x3d007bbd13f8869du, 0x3fd04cf8ad203400u, 0x3d06c521567fcb11u, 0x3fd08f23ce016200u,
    0x3d0967401a01f08du, 0x3fd0d1610f0c1e00u, 0x3d097aa4020fe547u, 0x3fd113b0c65d8800u,
    0x3d0d87369da09601u, 0x3fd156134ada6f00u, 0x3d0562b220f38e4au, 0x3fd19888f4342700u,
    0x3ce13ede7490b52fu, 0x3fd1db121aed7700u, 0x3cf8d7d6cc60eb61u, 0x3fd21daf185fa300u,
    0x3d0765ae09dd611fu, 0x3fd2606046bf9500u, 0x3d09661619fa2f12u, 0x3fd2a32601231e00u,
    0x3cf834546d533595u, 0x3fd2e600a3865700u, 0x3cb9efaf1d7ab552u, 0x3fd328f08ad12000u,
    0x3cf35976b217dee2u, 0x3fd36bf614dcc000u, 0x3d0b2eeb0e59e070u, 0x3fd3af11a079a600u,
    0x3cf0819827b33885u, 0x3fd3f2438d754b00u, 0x3d0c7b3c9413fc6au, 0x3fd4358c3ca03200u,
    0x3d0964bdc3d70397u, 0x3fd478ec0fd41900u, 0x3d0cdb89176122e8u, 0x3fd4bc6369fa4000u,
    0x3d0839f45b8f25a7u, 0x3fd4fff2af11e200u, 0x3cc38d46d310526bu, 0x3fd5439a4436d000u,
    0x3cec5facdc0a9fc5u, 0x3fd5875a8fa83500u, 0x3d082a056b89a1c8u, 0x3fd5cb33f8cf8a00u,
    0x3ce62869782b2a8du, 0x3fd60f26e847b100u, 0x3d04796c0a72c7cau, 0x3fd65333c7e43a00u,
    0x3cfd6a870a03117au, 0x3fd6975b02b8e300u, 0x3ce3d9e5812799b1u, 0x3fd6db9d05213b00u,
    0x3d08c6939f846807u, 0x3fd71ffa3cc87f00u, 0x3ce39c133af39b89u, 0x3fd7647318b1ad00u,
    0x3d0db033ec17a30eu, 0x3fd7a908093fc100u, 0x3ce442bb6d219c7bu, 0x3fd7edb9803e3c00u,
    0x3d003298182a0b9au, 0x3fd83287f0e9cf00u, 0x3d0f476f79cd4d63u, 0x3fd87773cff95600u,
    0x3cf5248bb71e4b38u, 0x3fd8bc7d93a70400u, 0x3cf4ffa86c03e743u, 0x3fd901a5b3b9cf00u,
    0x3cdba4032d968ff1u, 0x3fd946eca98f2700u, 0x3cbe7be1ab8c95c9u, 0x3fd98c52f024e800u,
    0x3cfdcb4229a88adcu, 0x3fd9d1d904239800u, 0x3cd818c3c1ebfac7u, 0x3fda177f63e8ef00u,
    0x3cf7d17efea8203fu, 0x3fda5d468f92a500u, 0x3d0ee2b526a79dbcu, 0x3fdaa32f09099800u,
    0x3cc545c014943439u, 0x3fdae939540d3f00u, 0x3cfd298f0bcb2a39u, 0x3fdb2f65f63f6c00u,
    0x3d0f46219c3642fdu, 0x3fdb75b577307500u, 0x3d0b9096eb994d88u, 0x3fdbbc28606bab00u,
    0x3ce912ecb3ffdc91u, 0x3fdc02bf3d843400u, 0x3d03c102038b704bu, 0x3fdc497a9c224700u,
    0x3ce23577547dbe24u, 0x3fdc905b0c10d400u, 0x3cbf6217ae80aadfu, 0x3fdcd7611f4b8a00u,
    0x3d08b9370246611bu, 0x3fdd1e8d6a0d5600u, 0x3cfe799a1caf5494u, 0x3fdd65e082df5200u,
    0x3ce065d0ec2d5d4du, 0x3fddad5b02a82400u, 0x3cf9f7adea9ee333u, 0x3fddf4fd84bbe100u,
    0x3d0de46f5a51f49cu, 0x3fde3cc8a6ec6e00u, 0x3cdc78f6490a2d31u, 0x3fde84bd099a6600u,
    0x3d0ba75db6ad4905u, 0x3fdeccdb4fc68500u, 0x3d0e881e78dacbedu, 0x3fdf15241f23b300u,
    0x3d06d8897a7f6e8bu, 0x3fdf5d9820299400u, 0x3cf8c568e69982a7u, 0x3fdfa637fe27bf00u,
    0x3d010f1ac0685d79u, 0x3fdfef0467599500u, 0x3cf20e63d153de0bu, 0x3fe01bff067d6200u,
    0x3d01abda24b59907u, 0x3fe04092d1ae3b00u, 0x3d1b2991b98e444fu, 0x3fe0653df0fd9f00u,
    0x3cfb5c445db0513au, 0x3fe08a00c1cae300u, 0x3ced5941cd486e46u, 0x3fe0aedba3221c00u,
    0x3d19b6701042299bu, 0x3fe0e651e8522900u, 0x3cf1f1be7bb3f0ecu, 0x3fe1309cbf4cdb00u,
    0x3ce81dd055b792f1u, 0x3fe17b4ee1641300u, 0x3d0b31d463d6bbb9u, 0x3fe1c66b9ffd6600u,
    0x3d14290186b44f69u, 0x3fe211f66db3a500u, 0x3d0052f0c90a1e8du, 0x3fe25df2e05b6c00u,
    0x3d10699cc524cc1eu, 0x3fe2aa64b32f7700u, 0x3d1b8343b81df8beu, 0x3fe2f74fc9289a00u,
    0x3d1bdde431bc8275u, 0x3fe344b82f859a00u, 0x3d1d2619ba201205u, 0x3fe392a22087b700u,
    0x3cf15d0b3143fe69u, 0x3fe3e11206694500u, 0x3cf1d367143da658u, 0x3fe4300c7e945000u,
    0x3d0de5f1e93b0759u, 0x3fe47f965d201d00u, 0x3cfefd6da9a38a1eu, 0x3fe4cfb4b09d1a00u,
    0x3ce2798b38e54193u, 0x3fe5206cc637e000u, 0x3d1cebe5ce361653u, 0x3fe571c42e3d0b00u,
    0x3d06db04d58c602bu, 0x3fe5c3c0c108f900u, 0x3d10352125d3c782u, 0x3fe61668a46ffa00u,
    0x3d1ce7c4b779da7fu, 0x3fe669c251ad6900u, 0x3d19c6b29937c576u, 0x3fe6bdd49bea0500u,
    0x3d123bb8de524464u, 0x3fe712a6b76c6e00u, 0x3d14ed23742a1962u, 0x3fe7684041897800u,
    0x3d04ded0bb1b85f5u, 0x3fe7bea9496d5a00u, 0x3d1440eb506ff105u, 0x3fe815ea59dab000u,
    0x3d0903bfcfb17fe2u, 0x3fe86e0c84010700u, 0x3d1bb33f98d0cd75u, 0x3fe8c7196b922500u,
    0x3d105e272d4d455au, 0x3fe9211b54441000u, 0x3d1a3d6ecac25a3au, 0x3fe97c1d30f5b700u,
    0x3d1fa7fcde4fd007u, 0x3fe9d82ab4b5fd00u, 0x3d147bd207497d6du, 0x3fea355065f87f00u,
    0x3d140f495a7dfa2bu, 0x3fea939bb451e200u, 0x3cf73b63186f5ef5u, 0x3feaf31b11270200u,
    0x3cf1e1722fb4750au, 0x3feb53de0bcffc00u, 0x3d0c31ddd0ca6985u, 0x3febb5f571cb0500u,
    0x3d1e11d7b6ab862fu, 0x3fec197373bc7b00u, 0x3d0d7f17f5265656u, 0x3fec7e6bd023da00u,
    0x3cfd1a09a008995bu, 0x3fece4f404e29b00u, 0x3cd5a7fb0d1d4276u, 0x3fed4d2388f63600u,
    0x3cdbda21f01193f2u, 0x3fedb714101e0a00u, 0x3ce7231177f85f71u, 0x3fee22e1da97bb00u,
    0x3cf9e452a299b1d2u, 0x3fee90ac13b18200u, 0x3d1e431faf3d196bu, 0x3fef009542b71200u,
    0x3cf4ca9c5fe08810u, 0x3fef72c3d2c57500u, 0x3d1aa68f14d779f2u, 0x3fefe762b7774400u,
    0x3ced6e11782c28fcu, 0x3ff02f511b223c00u, 0x3d2971fc71c1ffc0u, 0x3ff06c5c6f8ce900u,
    0x3d2654e5a5fb29deu, 0x3ff0aaf261370000u, 0x3cf8054c158610deu, 0x3ff0eb367c3fd600u,
    0x3fefefbb9d85b0fdu, 0x3fefef395a448f23u, 0x3fefeeb513dad6c5u, 0x3fefee2eca2f8598u,
    0x3fefeda67d29363eu, 0x3fefed1c2cae202cu, 0x3fefec8fd8a41794u, 0x3fefec0180f08d4du,
    0x3fefeb7125788eb6u, 0x3fefeadec620c59fu, 0x3fefea4a62cd782fu, 0x3fefe9b3fb6288c8u,
    0x3fefe91b8fc375edu, 0x3fefe8811fd35a28u, 0x3fefe7e4ab74ebecu, 0x3fefe746328a7d7bu,
    0x3fefe6a5b4f5fcc9u, 0x3fefe6033298f35fu, 0x3fefe55eab54863eu, 0x3fefe4b81f0975c2u,
    0x3fefe40f8d981d81u, 0x3fefe364f6e07434u, 0x3fefe2b85ac20b8eu, 0x3fefe209b91c1028u,
    0x3fefe15911cd4957u, 0x3fefe0a664b41914u, 0x3fefdff1b1ae7bd8u, 0x3fefdf3af89a087cu,
    0x3fefde823953f017u, 0x3fefddc773b8fddeu, 0x3fefdd0aa7a59702u, 0x3fefdc4bd4f5ba8du,
    0x3fefdb8afb85013fu, 0x3fefdac81b2e9d6cu, 0x3fefda0333cd5ad7u, 0x3fefd93c453b9e8fu,
    0x3fefd8734f5366cau, 0x3fefd7a851ee4ac4u, 0x3fefd6db4ce57a92u, 0x3fefd60c4011bf04u,
    0x3fefd53b2b4b797bu, 0x3fefd4680e6aa3c3u, 0x3fefd392e946cfefu, 0x3fefd2bbbbb7282du,
    0x3fefd1e285926ea2u, 0x3fefd10746aefd40u, 0x3fefd029fee2c59fu, 0x3fefcf4aae0350d3u,
    0x3fefce6953e5bf43u, 0x3fefcd85f05ec87fu, 0x3fefcca08342bb15u, 0x3fefcbb90c657c69u,
    0x3fefcacf8b9a8886u, 0x3fefc9e400b4f1f7u, 0x3fefc8f66b876195u, 0x3fefc806cbe41663u,
    0x3fefc715219ce558u, 0x3fefc6216c833938u, 0x3fefc52bac681266u, 0x3fefc433e11c06b0u,
    0x3fefc33a0a6f4129u, 0x3fefc23e283181f3u, 0x3fefc1403a321e12u, 0x3fefc040403fff3eu,
    0x3fefbebc72814922u, 0x3fefbcb0348a8536u, 0x3fefba9bc34003f7u, 0x3fefb87f1d04d3a4u,
    0x3fefb65a40353637u, 0x3fefb42d2b269ae4u, 0x3fefb1f7dc279777u, 0x3fefafba517fe194u,
    0x3fefad74897047dcu, 0x3fefab268232aaf1u, 0x3fefa8d039f9f658u, 0x3fefa671aef21942u,
    0x3fefa40adf3fff2fu, 0x3fefa19bc9018876u, 0x3fef9f246a4d82acu, 0x3fef9ca4c133a0e7u,
    0x3fef9a1ccbbc73e4u, 0x3fef978c87e9620cu, 0x3fef94f3f3b49f56u, 0x3fef92530d112508u,
    0x3fef8fa9d1eaa956u, 0x3fef8cf8402596dfu, 0x3fef8a3e559f0408u, 0x3fef877c102caa32u,
    0x3fef84b16d9cdcd0u, 0x3fef81de6bb68056u, 0x3fef7f0308390106u, 0x3fef7c1f40dc4998u,
    0x3fef79331350b9c1u, 0x3fef763e7d3f1c8cu, 0x3fef73417c489e96u, 0x3fef703c0e06c423u,
    0x3fef6d2e300b5f08u, 0x3fef6a17dfe08474u, 0x3fef66f91b08828fu, 0x3fef63d1defdd5efu,
    0x3fef60a229331eedu, 0x3fef5d69f71316ccu, 0x3fef5a29460084b3u, 0x3fef56e01356328bu,
    0x3fef538e5c66e1a6u, 0x3fef50341e7d3f42u, 0x3fef4cd156dbd8e2u, 0x3fef496602bd107bu,
    0x3fef45f21f531075u, 0x3fef4275a9c7bf7cu, 0x3fef3ef09f3cb431u, 0x3fef3b62fccb289du,
    0x3fef37ccbf83ed86u, 0x3fef342de46f5d88u, 0x3fef3086688d500eu, 0x3fef2cd648d50c0cu,
    0x3fef291d82353a99u, 0x3fef255c1193d949u, 0x3fef2191f3ce2c66u, 0x3fef1dbf25b8b0eau,
    0x3fef19e3a41f0e4eu, 0x3fef15ff6bc40824u, 0x3fef121279616f80u, 0x3fef0e1cc9a8142au,
    0x3fef0a1e593fb59cu, 0x3fef061724c6f3cdu, 0x3fef020728d33fc2u, 0x3feefdee61f0cbeeu,
    0x3feef7b8b37939f8u, 0x3feeef52390d1539u, 0x3feee6c852e79225u, 0x3feede1ae3a3af46u,
    0x3feed549cd40b9fcu, 0x3feecc54f120186au, 0x3feec33c300303b3u, 0x3feeb9ff6a08321fu,
    0x3feeb09e7ea970c1u, 0x3feea7194cb92c17u, 0x3fee9d6fb25fe740u, 0x3fee93a18d19a137u,
    0x3fee89aeb9b3279fu, 0x3fee7f9714475693u, 0x3fee755a783c44e7u, 0x3fee6af8c0405c60u,
    0x3fee6071c6475d29u, 0x3fee55c563874c0bu, 0x3fee4af370754aaeu, 0x3fee3ffbc4c25943u,
    0x3fee34de375800ebu, 0x3fee299a9e54e61bu, 0x3fee1e30cf09424bu, 0x3fee12a09df34426u,
    0x3fee06e9debb556cu, 0x3fedfb0c643045b7u, 0x3fedef080043594bu, 0x3fede2dc84043af9u,
    0x3fedd689bf9cd040u, 0x3fedca0f824cee9fu, 0x3fedbd6d9a65f123u, 0x3fedb0a3d5462d1fu,
    0x3feda3b1ff5444f3u, 0x3fed9697e3fa57ceu, 0x3fed89554da10d2au, 0x3fed7bea05aa7accu,
    0x3fed6e55d46ce40fu, 0x3fed6098812d510au, 0x3fed52b1d219fc3eu, 0x3fed44a18c449556u,
    0x3fed3667739c576fu, 0x3fed28034ae7f155u, 0x3fed1974d3bf3e18u, 0x3fed0abbce84cc32u,
    0x3fecfbd7fa5f3181u, 0x3fececc915322a24u, 0x3fecdd8edb97805bu, 0x3fecce2908d7bb4eu,
    0x3fecbe9756e2929au, 0x3fecaed97e47246cu, 0x3fec9eef362bebd9u, 0x3fec8ed8344674f1u,
    0x3fec7e942cd2cc10u, 0x3fec6e22d28aa5b5u, 0x3fec5d83d69c3c15u, 0x3fec4cb6e8a0df7cu,
    0x3fec3bbbb693366cu, 0x3fec2a91ecc52a36u, 0x3fec193935d57cbdu, 0x3fec07b13aa503cau,
    0x3febf5f9a24b8648u, 0x3febe412120c3773u, 0x3febd1fa2d49cbf1u, 0x3febbfb1957a2482u,
    0x3feba3e88e5c39edu, 0x3feb7e2e7c3ed68eu, 0x3feb57aa912de205u, 0x3feb3059735c5e90u,
    0x3feb0837a370523au, 0x3feadf417a62a16du, 0x3feab5732734fa47u, 0x3fea8ac8ac79d249u,
    0x3fea5f3dddaa0225u, 0x3fea32ce5c4305efu, 0x3fea057594a84fc8u, 0x3fe9d72ebac16dd6u,
    0x3fe9a7f4c64dfe16u, 0x3fe977c26ee7878au, 0x3fe9469227a84b4bu, 0x3fe9145e1a6cf381u,
    0x3fe8e12022a5ab3au, 0x3fe8acd1c7a997f1u, 0x3fe8776c367dda86u, 0x3fe840e83aff1d1du,
    0x3fe8093e385a3700u, 0x3fe7d06620bd8524u, 0x3fe796576c292765u, 0x3fe75b090e40447au,
    0x3fe71e716af8a794u, 0x3fe6e0864a0050d6u, 0x3fe6a13cc8a9b946u, 0x3fe660894a2751ccu,
    0x3fe61e5f65d4d978u, 0x3fe5dab1d341202au, 0x3fe59572539c229bu, 0x3fe54e91981b7778u,
    0x3fe505ff24d0e46bu, 0x3fe4bba92f53830au, 0x3fe46f7c7879a3bdu, 0x3fe4216420369e50u,
    0x3fe3d14972795a11u, 0x3fe37f13aba2fbb6u, 0x3fe32aa7b2d3fd8fu, 0x3fe2d3e7c7da540au,
    0x3fe27ab321f3dcf1u, 0x3fe21ee57bd01fd8u, 0x3fe1c0568830ae9du, 0x3fe15ed9491d3888u,
    0x3fe0fa3b41afe8adu, 0x3fe0924377cc95c0u, 0x3fe026b137474acau, 0x3fdf6e75051127beu,
    0x3fde87142982b1b1u, 0x3fdd96799ba6f66du, 0x3fdc9bbc9bb903fau, 0x3fdb95c8d37c8daau,
    0x3fda8351e7be222cu, 0x3fd962c20e982febu, 0x3fd83220fb335650u, 0x3fd6eeee8953be07u,
    0x3fd595e8ede2700du, 0x3fd422aeba618156u, 0x3fd28f1c6c540fbau, 0x3fd0d21c6aeb7150u,
    0x3fcdba59d10bfe08u, 0x3fc92ca4f0107011u, 0x3fc389d6226c1299u, 0x3fb69af589b35963u,
    0x3c91a62633145c07u, 0x3ff921fb54442d18u, 0x8000000000000000u, 0x0000000000000000u,
    0xfffffffff8000000u, 0xfffffffff8000000u, 0x7fffffc000000000u, 0x3fc5555555555555u,
    0x3fb3333333333333u, 0x3fa6db6db6db6db7u, 0x3f96e8ba2e8ba2e9u, 0x3fb3333333333333u,
    0x3f9f1c71c71c71c7u, 0x3fc5555555555555u, 0x3f91c4ec4ec4ec4fu, 0x3fa6db6db6db6db7u,
    0x3f87a87878787224u, 0x3f8c99999999999au, 0x7fffffffffffffffu, 0xffffc00000000000u,
    0x3ff0000000000000u,
};
/* .rdata 0x540c10..0x544548 — pow: the reciprocal / log tables by mantissa bits, 2^(j/128) (hi, lo), the polynomial and special constants */
RETAIL_STATIC(0x540c10, const uint64_t, crtm_pow_rd, [1831]) = {
    0x3ff0000000000000u, 0x3fefc08000000000u, 0x3fef820000000000u, 0x3fef448000000000u,
    0x3fef07c000000000u, 0x3feecc0000000000u, 0x3fee914000000000u, 0x3fee574000000000u,
    0x3fee1e0000000000u, 0x3fede5c000000000u, 0x3fedae8000000000u, 0x3fed77c000000000u,
    0x3fed41c000000000u, 0x3fed0cc000000000u, 0x3fecd84000000000u, 0x3feca4c000000000u,
    0x3fec71c000000000u, 0x3fec3f8000000000u, 0x3fec0e0000000000u, 0x3febdd4000000000u,
    0x3febad0000000000u, 0x3feb7d8000000000u, 0x3feb4e8000000000u, 0x3feb204000000000u,
    0x3feaf28000000000u, 0x3feac58000000000u, 0x3fea990000000000u, 0x3fea6d0000000000u,
    0x3fea41c000000000u, 0x3fea16c000000000u, 0x3fe9ec8000000000u, 0x3fe9c2c000000000u,
    0x3fe9998000000000u, 0x3fe9710000000000u, 0x3fe948c000000000u, 0x3fe9210000000000u,
    0x3fe8f9c000000000u, 0x3fe8d30000000000u, 0x3fe8acc000000000u, 0x3fe8870000000000u,
    0x3fe8618000000000u, 0x3fe83c8000000000u, 0x3fe8180000000000u, 0x3fe7f40000000000u,
    0x3fe7d04000000000u, 0x3fe7ad4000000000u, 0x3fe78a4000000000u, 0x3fe767c000000000u,
    0x3fe745c000000000u, 0x3fe7244000000000u, 0x3fe7030000000000u, 0x3fe6e20000000000u,
    0x3fe6c18000000000u, 0x3fe6a14000000000u, 0x3fe6818000000000u, 0x3fe6620000000000u,
    0x3fe642c000000000u, 0x3fe6240000000000u, 0x3fe6058000000000u, 0x3fe5e74000000000u,
    0x3fe5c98000000000u, 0x3fe5ac0000000000u, 0x3fe58ec000000000u, 0x3fe5720000000000u,
    0x3fe5554000000000u, 0x3fe5390000000000u, 0x3fe51d0000000000u, 0x3fe5014000000000u,
    0x3fe4e60000000000u, 0x3fe4cac000000000u, 0x3fe4afc000000000u, 0x3fe4954000000000u,
    0x3fe47b0000000000u, 0x3fe460c000000000u, 0x3fe4470000000000u, 0x3fe42d8000000000u,
    0x3fe4140000000000u, 0x3fe3fb0000000000u, 0x3fe3e24000000000u, 0x3fe3c98000000000u,
    0x3fe3b14000000000u, 0x3fe3990000000000u, 0x3fe3814000000000u, 0x3fe3698000000000u,
    0x3fe3520000000000u, 0x3fe33b0000000000u, 0x3fe3240000000000u, 0x3fe30d0000000000u,
    0x3fe2f68000000000u, 0x3fe2e04000000000u, 0x3fe2ca0000000000u, 0x3fe2b40000000000u,
    0x3fe29e4000000000u, 0x3fe288c000000000u, 0x3fe2734000000000u, 0x3fe25e4000000000u,
    0x3fe2494000000000u, 0x3fe2344000000000u, 0x3fe21fc000000000u, 0x3fe20b4000000000u,
    0x3fe1f70000000000u, 0x3fe1e30000000000u, 0x3fe1cf0000000000u, 0x3fe1bb4000000000u,
    0x3fe1a7c000000000u, 0x3fe1944000000000u, 0x3fe1810000000000u, 0x3fe16e0000000000u,
    0x3fe15b0000000000u, 0x3fe1484000000000u, 0x3fe135c000000000u, 0x3fe1234000000000u,
    0x3fe1110000000000u, 0x3fe0ff0000000000u, 0x3fe0ed0000000000u, 0x3fe0db4000000000u,
    0x3fe0c98000000000u, 0x3fe0b80000000000u, 0x3fe0a68000000000u, 0x3fe0954000000000u,
    0x3fe0844000000000u, 0x3fe0734000000000u, 0x3fe0624000000000u, 0x3fe0518000000000u,
    0x3fe0410000000000u, 0x3fe0308000000000u, 0x3fe0204000000000u, 0x3fe0100000000000u,
    0x3fe0000000000000u, 0x0000000000000000u, 0x0000000000000000u, 0x0000000000000000u,
    0x3f86fdf461d20000u, 0x3d3c9efc46d9f6f7u, 0x3f96e625317a0000u, 0x3d453f0e645614dbu,
    0x3fa11a6297920000u, 0x3d4d925cd7d436d6u, 0x3fa6bb01a01f0000u, 0x3d3c995e7439db70u,
    0x3fac4eb3635c8000u, 0x3d4a8192bdcad609u, 0x3fb0ea8b80338000u, 0x3d4e1797942f1be5u,
    0x3fb3a9f062a90000u, 0x3d3011ef2e155a44u, 0x3fb665684ff80000u, 0x3d3084f28da93fafu,
    0x3fb919bc335d0000u, 0x3d246082ed03fe7fu, 0x3fbbc6b9d7c04000u, 0x3d45b7e842652658u,
    0x3fbe7272e1dc8000u, 0x3d4a2ea92333a25cu, 0x3fc08cd7820ec000u, 0x3d3543c511b40206u,
    0x3fc1dc8f3a33c000u, 0x3d45598cab6d744cu, 0x3fc32b7a27af4000u, 0x3d07aba1fd6522b1u,
    0x3fc476564c740000u, 0x3d4dc39f249b8f70u, 0x3fc5c04864906000u, 0x3d28c5d47e5f3668u,
    0x3fc707a4ef786000u, 0x3d4f86ea591de6f8u, 0x3fc84c59fac38000u, 0x3d435cd351b14a77u,
    0x3fc98e556aacc000u, 0x3d341c88d156ee10u, 0x3fcacf30032be000u, 0x3d2e3733debf9165u,
    0x3fcc0d3213ae6000u, 0x3d4b15bcb18be2edu, 0x3fcd49f9d6d66000u, 0x3d30b557c2a12d29u,
    0x3fce83c98a2d0000u, 0x3d442af5d10d18f2u, 0x3fcfbc44e396e000u, 0x3d47b3f928665437u,
    0x3fd078d40936e000u, 0x3d38f1f608125902u, 0x3fd112ce25b29000u, 0x3d3c851c0f45bae5u,
    0x3fd1ac0b77e3f000u, 0x3d3f97100b047ea3u, 0x3fd243a590d2b000u, 0x3d3c9b75e8e9d45du,
    0x3fd2db57ad935000u, 0x3cf934f5238ac23eu, 0x3fd37158be940000u, 0x3d4a16d142e3f4deu,
    0x3fd40684445fb000u, 0x3d469ba14bfbfc6du, 0x3fd49ad4a118d000u, 0x3d45cd377302cca5u,
    0x3fd52d5be2114000u, 0x3d3a83640f883e4bu, 0x3fd5bfe367828000u, 0x3d49755c3dea7d5au,
    0x3fd6517e94738000u, 0x3d4e8a28223a67c4u, 0x3fd6e22792ef1000u, 0x3d314f240e7e9039u,
    0x3fd771d87fd10000u, 0x3d258aaf31d36edbu, 0x3fd8008b6b297000u, 0x3d1605b88ccad976u,
    0x3fd88e3a58a56000u, 0x3d2097ff572e71dfu, 0x3fd91bd19e695000u, 0x3d4dbb3ee4f6c667u,
    0x3fd9a85babbe1000u, 0x3d4d889a0a61b2d6u, 0x3fda33d25fcb1000u, 0x3d4f5875d92c8dd6u,
    0x3fdabe2f8ec96000u, 0x3d3c773190e2cc83u, 0x3fdb4865273ed000u, 0x3d4ab54a099e1f60u,
    0x3fdbd07e0e781000u, 0x3d268ac21c0dcf20u, 0x3fdc5960ba6e1000u, 0x3d43b4bd96cb81feu,
    0x3fdce1168b913000u, 0x3d2fada3055d19e2u, 0x3fdd679920231000u, 0x3d18ed5096e87504u,
    0x3fddece20dffc000u, 0x3d43e26c2ced8aaau, 0x3fde71ebad35f000u, 0x3d011609e08e95e1u,
    0x3fdef6b3d3444000u, 0x3d40b35b2d1614fau, 0x3fdf7a349e747000u, 0x3d4a6e7081d99120u,
    0x3fdffd6c9e8cc000u, 0x3cfa67452e86699du, 0x3fe03fa97e79f000u, 0x3d275e12e74f8beeu,
    0x3fe080748d542800u, 0x3d3b8c3b78ce0adbu, 0x3fe0c11650cf0000u, 0x3d461752eb1152a5u,
    0x3fe1010826b18000u, 0x3d4ea3c98a07d258u, 0x3fe140ccdd4ae800u, 0x3d1fcada197ed2c1u,
    0x3fe180633d744800u, 0x3d22551707e07a41u, 0x3fe1bf426e8e9800u, 0x3d376aff6c055f55u,
    0x3fe1fdef5db3a000u, 0x3d4442de8501d871u, 0x3fe23c68c8201000u, 0x3d270c749129a57au,
    0x3fe27a23a05a8000u, 0x3d4cb0ea30b214a6u, 0xbfda8f9d1c354000u, 0xbd4604f54f4f9853u,
    0xbfda1506aee3b000u, 0xbd44ff93dbb28c80u, 0xbfd99ae48aa53000u, 0xbd0e6ed7003dfdf5u,
    0xbfd9213957df2000u, 0xbd3e186ac01b3f7fu, 0xbfd8a9228a043000u, 0xbd49bc20cf8dd883u,
    0xbfd8306ebf51c000u, 0xbd45c8266e480596u, 0xbfd7b83a057f9000u, 0xbd35f4f79f443745u,
    0xbfd741a637fca000u, 0xbd4025f49ff0180du, 0xbfd6cb99e7aa4000u, 0xbd412b5ad5a7002au,
    0xbfd654f5e853d000u, 0xbd44c7008c4a72a7u, 0xbfd5dfff91d34000u, 0xbd3f544ed390ba95u,
    0xbfd56b9933779000u, 0xbd391dc031bae772u, 0xbfd4f69f5d830000u, 0xbd38f36dd24bae46u,
    0xbfd483602143d000u, 0xbce09c599a327931u, 0xbfd410b98a0d4000u, 0xbd156a3c28e8042au,
    0xbfd39d83e4060000u, 0xbd447f1643c10456u, 0xbfd32c15f8b57000u, 0xbd0d6ee2e01d9231u,
    0xbfd2ba1c0891f000u, 0xbd3795076c3da632u, 0xbfd249f2ada03000u, 0xbd2a7809feb5964fu,
    0xbfd1d9406c900000u, 0xbd4546d73ea7c032u, 0xbfd16935d34fb000u, 0xbd2151c6348d84a4u,
    0xbfd0fb093a3fd000u, 0xbd2bacac000943a5u, 0xbfd08c588cda7000u, 0xbd43c72c4f78dfa1u,
    0xbfd01d228cf40000u, 0xbd3c6972c813e541u, 0xbfcf5faa7e71a000u, 0xbd3d157620c552c1u,
    0xbfce867e093dc000u, 0xbd366fa6f3fffcc0u, 0xbfcdac50fe6d4000u, 0xbd2b6484bb8f2009u,
    0xbfccd398e83e8000u, 0xbd05f5cde492c839u, 0xbfcbfc5c1d5be000u, 0xbd2784900e42b538u,
    0xbfcb26a0fb83e000u, 0xbd4a5b99e91f69b7u, 0xbfca4fed5abba000u, 0xbd45976e8062c61fu,
    0xbfc97d45e2448000u, 0xbd401c636755cd02u, 0xbfc8a9ad0948a000u, 0xbd4c89ba64f25a55u,
    0xbfc7d520a4220000u, 0xbd216a44d008a53du, 0xbfc704b6c17f0000u, 0xbd413a806d56d6eeu,
    0xbfc633609cb64000u, 0xbd33f125177ec11cu, 0xbfc563adff6b0000u, 0xbd4d0837079422c3u,
    0xbfc495a582ff2000u, 0xbd3ebd9313709ef4u, 0xbfc3c6b62529a000u, 0xbd42d2b08296bf5cu,
    0xbfc2f9786ad2e000u, 0xbd3b5188c2483623u, 0xbfc22df302746000u, 0xbd3048e3c2505d3du,
    0xbfc1618c543b8000u, 0xbd45b8d6a3b61bd1u, 0xbfc096e5a2260000u, 0xbd4bde98232d61f6u,
    0xbfbf9c0b5c568000u, 0xbd4d3483b7a56256u, 0xbfbe089492ee4000u, 0xbd405589fcd57f86u,
    0xbfbc78bae5580000u, 0xbd35351d0387c197u, 0xbfbaec8bfaf64000u, 0xbd3d13cbabea0e44u,
    0xbfb95eb24969c000u, 0xbd3727fab299d747u, 0xbfb7d49341a08000u, 0xbd4eeef8bcf7aa55u,
    0xbfb64e3caa930000u, 0xbd31aad2031e3ecau, 0xbfb4c647d2ea8000u, 0xbceb43c4115c4fb7u,
    0xbfb3422b94a24000u, 0xbd421b493a67e318u, 0xbfb1bc75cf5a4000u, 0xbd4d7db2139e8397u,
    0xbfb03aa8f8dc8000u, 0xbd153121e9af5428u, 0xbfad6e8ef48f8000u, 0xbd38293c51765dbcu,
    0xbfaa6fbed7680000u, 0xbd2b1c66db7cd724u, 0xbfa778fdc1828000u, 0xbd34378af2af5332u,
    0xbfa47f2e22550000u, 0xbd2a424693c56dcdu, 0xbfa18249a5368000u, 0xbd441b0d5fdf534bu,
    0xbf9d1b35ee200000u, 0xbd431fb72db4f24du, 0xbf97427d317a0000u, 0xbd4700f14b03b093u,
    0xbf9163d20d100000u, 0xbd46e8b9664fe33fu, 0xbf872c1f4cf00000u, 0xbd2b4934580fe573u,
    0xbf7709c46d780000u, 0xbd4563ba56cde924u, 0x0000000000000000u, 0x0000000000000000u,
    0x3ff0000000000000u, 0x3fefff4000000000u, 0x3feffe4000000000u, 0x3feffd4000000000u,
    0x3feffc4000000000u, 0x3feffb4000000000u, 0x3feffa4000000000u, 0x3feff94000000000u,
    0x3feff84000000000u, 0x3feff74000000000u, 0x3feff64000000000u, 0x3feff54000000000u,
    0x3feff44000000000u, 0x3feff34000000000u, 0x3feff24000000000u, 0x3feff14000000000u,
    0x3feff04000000000u, 0x3fefef4000000000u, 0x3fefee4000000000u, 0x3fefed4000000000u,
    0x3fefec4000000000u, 0x3fefeb4000000000u, 0x3fefea4000000000u, 0x3fefe94000000000u,
    0x3fefe84000000000u, 0x3fefe74000000000u, 0x3fefe64000000000u, 0x3fefe54000000000u,
    0x3fefe44000000000u, 0x3fefe34000000000u, 0x3fefe24000000000u, 0x3fefe14000000000u,
    0x3fefe04000000000u, 0x3fefdf4000000000u, 0x3fefde4000000000u, 0x3fefdd4000000000u,
    0x3fefdc4000000000u, 0x3fefdb4000000000u, 0x3fefda4000000000u, 0x3fefd94000000000u,
    0x3fefd84000000000u, 0x3fefd74000000000u, 0x3fefd64000000000u, 0x3fefd54000000000u,
    0x3fefd44000000000u, 0x3fefd34000000000u, 0x3fefd28000000000u, 0x3fefd18000000000u,
    0x3fefd08000000000u, 0x3fefcf8000000000u, 0x3fefce8000000000u, 0x3fefcd8000000000u,
    0x3fefcc8000000000u, 0x3fefcb8000000000u, 0x3fefca8000000000u, 0x3fefc98000000000u,
    0x3fefc88000000000u, 0x3fefc78000000000u, 0x3fefc68000000000u, 0x3fefc58000000000u,
    0x3fefc48000000000u, 0x3fefc38000000000u, 0x3fefc28000000000u, 0x3fefc18000000000u,
    0x3ff0100000000000u, 0x3ff00fc000000000u, 0x3ff00f8000000000u, 0x3ff00f4000000000u,
    0x3ff00f0000000000u, 0x3ff00ec000000000u, 0x3ff00e8000000000u, 0x3ff00e4000000000u,
    0x3ff00e0000000000u, 0x3ff00dc000000000u, 0x3ff00d8000000000u, 0x3ff00d4000000000u,
    0x3ff00d0000000000u, 0x3ff00cc000000000u, 0x3ff00c8000000000u, 0x3ff00c4000000000u,
    0x3ff00c0000000000u, 0x3ff00bc000000000u, 0x3ff00b8000000000u, 0x3ff00b4000000000u,
    0x3ff00b0000000000u, 0x3ff00ac000000000u, 0x3ff00a8000000000u, 0x3ff00a4000000000u,
    0x3ff00a0000000000u, 0x3ff009c000000000u, 0x3ff0098000000000u, 0x3ff0094000000000u,
    0x3ff0090000000000u, 0x3ff008c000000000u, 0x3ff0088000000000u, 0x3ff0084000000000u,
    0x3ff0080000000000u, 0x3ff007c000000000u, 0x3ff0078000000000u, 0x3ff0074000000000u,
    0x3ff0070000000000u, 0x3ff006c000000000u, 0x3ff0068000000000u, 0x3ff0064000000000u,
    0x3ff0060000000000u, 0x3ff005c000000000u, 0x3ff0058000000000u, 0x3ff0054000000000u,
    0x3ff0050000000000u, 0x3ff004c000000000u, 0x3ff0048000000000u, 0x3ff0044000000000u,
    0x3ff0040000000000u, 0x3ff003c000000000u, 0x3ff0038000000000u, 0x3ff0034000000000u,
    0x3ff0030000000000u, 0x3ff002c000000000u, 0x3ff0028000000000u, 0x3ff0024000000000u,
    0x3ff0020000000000u, 0x3ff001c000000000u, 0x3ff0018000000000u, 0x3ff0014000000000u,
    0x3ff0010000000000u, 0x3ff000c000000000u, 0x3ff0008000000000u, 0x3ff0004000000000u,
    0x3ff0000000000000u, 0x0000000000000000u, 0x0000000000000000u, 0x0000000000000000u,
    0x3f2150297c800000u, 0x3d210909f6306155u, 0x3f34332be0000000u, 0x3d09518ce032f41du,
    0x3f3fbe9f60c00000u, 0x3d4ac9bc570c3b37u, 0x3f45a537a3600000u, 0x3d4325006127af86u,
    0x3f4b6b4dcbc00000u, 0x3d3c621fbc9e2ad6u, 0x3f5098c916300000u, 0x3d3f7aec2cad082au,
    0x3f537c0264100000u, 0x3d4bdf2754a94bbeu, 0x3f565f52d1000000u, 0x3d46f089976214ecu,
    0x3f5942ba5e700000u, 0x3d2645f4fefad48au, 0x3f5c26390dc00000u, 0x3d394ecb87dff47fu,
    0x3f5f09cee0700000u, 0x3d415d326245addfu, 0x3f60f6bdebf80000u, 0x3d492366d5b7121cu,
    0x3f62689ffae00000u, 0x3d3360481790324fu, 0x3f63da8d9da00000u, 0x3d31fe61b7973265u,
    0x3f654c86d4f00000u, 0x3d4d5202bf82be32u, 0x3f66be8ba1980000u, 0x3d3a5f8d1a33f641u,
    0x3f68309c04400000u, 0x3d4f65693283bc5bu, 0x3f69a2b7fdb00000u, 0x3d4b05a072311cdeu,
    0x3f6b14df8ea00000u, 0x3d2da3ce84a38084u, 0x3f6c8712b7c00000u, 0x3d385b88ccf9e4bcu,
    0x3f6df95179d00000u, 0x3d4138577c1eb13eu, 0x3f6f6b9bd5880000u, 0x3d4eb2dd71123ec2u,
    0x3f706ef8e5d40000u, 0x3d4d0d7b6d01207au, 0x3f712829ae740000u, 0x3d44fe53f52c6d10u,
    0x3f71e16045000000u, 0x3d3f031f657d9491u, 0x3f729a9ca9d40000u, 0x3d45d9663a7e7da0u,
    0x3f7353dedd500000u, 0x3d418e26d5dfd1bfu, 0x3f740d26dfd00000u, 0x3d38dc829af0262cu,
    0x3f74c674b1b00000u, 0x3d408e4eb4d165e5u, 0x3f757fc853500000u, 0x3d3092346f3f705eu,
    0x3f763921c5080000u, 0x3d4e3fa9e85711eeu, 0x3f76f281073c0000u, 0x3d4d59479023862bu,
    0x3f77abe61a480000u, 0x3d40c38980430771u, 0x3f786550fe880000u, 0x3d1f92db260b1230u,
    0x3f791ec1b4580000u, 0x3d150038c4b502c5u, 0x3f79d8383c140000u, 0x3d48cd3d7b281721u,
    0x3f7a91b496200000u, 0x3d42c11f472c64bau, 0x3f7b4b36c2d40000u, 0x3d4d0945eaf29dd2u,
    0x3f7c04bec2940000u, 0x3d21e7318833be77u, 0x3f7cbe4c95b40000u, 0x3d462d58105ef8bfu,
    0x3f7d77e03c980000u, 0x3d4f85219e901c30u, 0x3f7e3179b7a00000u, 0x3d3c51fbafc4227cu,
    0x3f7eeb1907240000u, 0x3d400766896bf3bau, 0x3f7fa4be2b840000u, 0x3d43558362ba179cu,
    0x3f802f3492900000u, 0x3d2a3ccb5f4b8d2au, 0x3f8074d69a3c0000u, 0x3d490b788dcc06d5u,
    0x3f80d1b1320e0000u, 0x3d2b412556cf5977u, 0x3f812e8eb4fc0000u, 0x3d45c237732b1f78u,
    0x3f818b6f23380000u, 0x3d45669defd365c1u, 0x3f81e8527cf00000u, 0x3d4589b8de73054bu,
    0x3f824538c2540000u, 0x3d28fab914103d9cu, 0x3f82a221f3900000u, 0x3d47df970829f58au,
    0x3f82ff0e10d60000u, 0x3d4b0d87d80e4623u, 0x3f835bfd1a560000u, 0x3cf61343d497e17fu,
    0x3f83b8ef103a0000u, 0x3d49f7f4ef56f96bu, 0x3f8415e3f2b60000u, 0x3d4859d5f817f2fau,
    0x3f8472dbc1f80000u, 0x3d3b2734e7bf7114u, 0x3f84cfd67e2e0000u, 0x3d3753903d1eeba1u,
    0x3f852cd427880000u, 0x3d23a058a8f8ba37u, 0x3f8589d4be340000u, 0x3d37c2ec6bdcca43u,
    0x3f85e6d842620000u, 0x3d43701d45acf2c4u, 0x3f8643deb4420000u, 0x3d3d6b197832ab27u,
    0x3f86a0e814020000u, 0x3d411a9b5557b8ccu, 0xbf7709c46d780000u, 0xbd4563ba56cde924u,
    0xbf76adca91cc0000u, 0xbd37a1a05bc6b74bu, 0xbf7651cf479c0000u, 0xbd461bfa6c8b2465u,
    0xbf75f5d28ee00000u, 0xbd48fc8fd49e79d0u, 0xbf7599d4678c0000u, 0xbd4925a3c7b88c7cu,
    0xbf753dd4d1940000u, 0xbd4b4606033fb2beu, 0xbf74e1d3ccf00000u, 0xbd20210971a52753u,
    0xbf7485d1598c0000u, 0xbd4812a07c384c12u, 0xbf7429cd77640000u, 0xbd4c07239b769baau,
    0xbf73cdc8266c0000u, 0xbd44838a3ea90181u, 0xbf7371c166980000u, 0xbd288537c7f77e67u,
    0xbf7315b937d80000u, 0xbd4575a30536968cu, 0xbf72b9af9a280000u, 0xbd2c45e11e2e7675u,
    0xbf725da48d740000u, 0xbd4f8176c38b4ce6u, 0xbf72019811bc0000u, 0xbd1a700bd79ac8a3u,
    0xbf71a58a26e80000u, 0xbd46fb3522850043u, 0xbf71497accf40000u, 0xbd4f08e7ddd3e76fu,
    0xbf70ed6a03d40000u, 0xbd4ff2a8fb0fa804u, 0xbf709157cb7c0000u, 0xbd4e2fc0aec80d04u,
    0xbf70354423e00000u, 0xbd4e332fcfabff4fu, 0xbf6fb25e19f00000u, 0xbd21aebe490c8214u,
    0xbf6efa310d600000u, 0xbd4543b144a21404u, 0xbf6e420122080000u, 0xbd45215e0a197589u,
    0xbf6d89ce57d00000u, 0xbd30cd2d2dbef9ddu, 0xbf6cd198ae980000u, 0xbd4370f2ebb44e84u,
    0xbf6c196026500000u, 0xbd4a99c21180f792u, 0xbf6b6124bee80000u, 0xbd11b04ea788b3a9u,
    0xbf6aa8e678380000u, 0xbd3d2d0d040e5bb2u, 0xbf69f0a552380000u, 0xbd201eaa7eae8a79u,
    0xbf6938614cc80000u, 0xbd2b467aacd98f5bu, 0xbf68801a67d00000u, 0xbd4b3840d3f33c6bu,
    0xbf67c7d0a3480000u, 0xbd25ec92da83377du, 0xbf670f83ff080000u, 0xbd33ab2631d4676du,
    0xbf6657347b000000u, 0xbd38fd1349b69dfeu, 0xbf659ee217180000u, 0xbd41a8baa44fb97du,
    0xbf64e68cd3380000u, 0xbd4d828cbc5c5ff3u, 0xbf642e34af500000u, 0xbd44361aa8b3c316u,
    0xbf6375d9ab400000u, 0xbd49e932f704de99u, 0xbf62bd7bc6f80000u, 0xbd42bd57c254b5e3u,
    0xbf62051b02600000u, 0xbd167df372942ee0u, 0xbf614cb75d580000u, 0xbd3c729ec54d36cdu,
    0xbf609450d7d00000u, 0xbd490ea5c63bcdf1u, 0xbf5fb7cee3700000u, 0xbd2d803cea0e76a9u,
    0xbf5e46f655d00000u, 0xbd4d398b96b4f4d5u, 0xbf5cd61806b00000u, 0xbd4ea2cca3058bbdu,
    0xbf5b6533f5e00000u, 0xbd3f3e6ba7bbdd88u, 0xbf59f44a23200000u, 0xbd442ddc05082614u,
    0xbf58835a8e500000u, 0xbd40498534d8fe6du, 0xbf57126537400000u, 0xbd2fa2a0fd4fca1cu,
    0xbf55a16a1db00000u, 0xbd4efd6c9949b49bu, 0xbf54306941900000u, 0xbd4975aa0b715781u,
    0xbf52bf62a2a00000u, 0xbd4b3ae86d7c16e7u, 0xbf514e5640c00000u, 0xbd3064bec2477c3fu,
    0xbf4fba8837600000u, 0xbd20f3d834ceb438u, 0xbf4cd85866800000u, 0xbd433742d88c7aa2u,
    0xbf49f61d0ea00000u, 0xbd48f98b25223470u, 0xbf4713d62f600000u, 0xbd4957c30af53ad3u,
    0xbf443183c8600000u, 0xbd48218d1305b92fu, 0xbf414f25d9400000u, 0xbd492239f241b9b9u,
    0xbf3cd978c3800000u, 0xbcd0642236ea2a75u, 0xbf37148ec2800000u, 0xbd40dfe447087803u,
    0xbf314f8daf400000u, 0xbd3e3bcf284f9cb2u, 0xbf2714eb11800000u, 0xbd4e94d8dd523885u,
    0xbf1715193b000000u, 0xbd17d35d328b2afeu, 0x0000000000000000u, 0x0000000000000000u,
    0x3ff7154740000000u, 0x3ff71545c0000000u, 0x3ff7154440000000u, 0x3ff7154300000000u,
    0x3ff7154180000000u, 0x3ff7154000000000u, 0x3ff7153e80000000u, 0x3ff7153d40000000u,
    0x3ff7153bc0000000u, 0x3ff7153a40000000u, 0x3ff71538c0000000u, 0x3ff7153780000000u,
    0x3ff7153600000000u, 0x3ff7153480000000u, 0x3ff7153300000000u, 0x3ff7153180000000u,
    0x3ff7153040000000u, 0x3ff7152ec0000000u, 0x3ff7152d40000000u, 0x3ff7152bc0000000u,
    0x3ff7152a80000000u, 0x3ff7152900000000u, 0x3ff7152780000000u, 0x3ff7152600000000u,
    0x3ff71524c0000000u, 0x3ff7152340000000u, 0x3ff71521c0000000u, 0x3ff7152040000000u,
    0x3ff7151ec0000000u, 0x3ff7151d80000000u, 0x3ff7151c00000000u, 0x3ff7151a80000000u,
    0x3ff7151900000000u, 0x3ff71517c0000000u, 0x3ff7151640000000u, 0x3ff71514c0000000u,
    0x3ff7151340000000u, 0x3ff71511c0000000u, 0x3ff7151080000000u, 0x3ff7150f00000000u,
    0x3ff7150d80000000u, 0x3ff7150c00000000u, 0x3ff7150ac0000000u, 0x3ff7150940000000u,
    0x3ff71507c0000000u, 0x3ff7150640000000u, 0x3ff7150500000000u, 0x3ff7150380000000u,
    0x3ff7150200000000u, 0x3ff7150080000000u, 0x3ff714ff00000000u, 0x3ff714fdc0000000u,
    0x3ff714fc40000000u, 0x3ff714fac0000000u, 0x3ff714f940000000u, 0x3ff714f800000000u,
    0x3ff714f680000000u, 0x3ff714f500000000u, 0x3ff714f380000000u, 0x3ff714f240000000u,
    0x3ff714f0c0000000u, 0x3ff714ef40000000u, 0x3ff714edc0000000u, 0x3ff714ec40000000u,
    0x3ff714eb00000000u, 0x3ff714e980000000u, 0x3ff714e800000000u, 0x3ff714e680000000u,
    0x3ff714e540000000u, 0x3ff714e3c0000000u, 0x3ff714e240000000u, 0x3ff714e0c0000000u,
    0x3ff714df80000000u, 0x3ff714de00000000u, 0x3ff714dc80000000u, 0x3ff714db00000000u,
    0x3ff714d980000000u, 0x3ff714d840000000u, 0x3ff714d6c0000000u, 0x3ff714d540000000u,
    0x3ff714d3c0000000u, 0x3ff714d280000000u, 0x3ff714d100000000u, 0x3ff714cf80000000u,
    0x3ff714ce00000000u, 0x3ff714ccc0000000u, 0x3ff714cb40000000u, 0x3ff714c9c0000000u,
    0x3ff714c840000000u, 0x3ff714c6c0000000u, 0x3ff714c580000000u, 0x3ff714c400000000u,
    0x3ff714c280000000u, 0x3ff714c100000000u, 0x3ff714bfc0000000u, 0x3ff714be40000000u,
    0x3ff714bcc0000000u, 0x3ff714bb40000000u, 0x3ff714ba00000000u, 0x3ff714b880000000u,
    0x3ff714b700000000u, 0x3ff714b580000000u, 0x3ff714b400000000u, 0x3ff714b2c0000000u,
    0x3ff714b140000000u, 0x3ff714afc0000000u, 0x3ff714ae40000000u, 0x3ff714ad00000000u,
    0x3ff714ab80000000u, 0x3ff714aa00000000u, 0x3ff714a880000000u, 0x3ff714a740000000u,
    0x3ff714a5c0000000u, 0x3ff714a440000000u, 0x3ff714a2c0000000u, 0x3ff714a140000000u,
    0x3ff714a000000000u, 0x3ff7149e80000000u, 0x3ff7149d00000000u, 0x3ff7149b80000000u,
    0x3ff7149a40000000u, 0x3ff71498c0000000u, 0x3ff7149740000000u, 0x3ff71495c0000000u,
    0x3ff7149480000000u, 0x3ff7149300000000u, 0x3ff7149180000000u, 0x3ff7149000000000u,
    0x3ff715a380000000u, 0x3ff715a2c0000000u, 0x3ff715a240000000u, 0x3ff715a180000000u,
    0x3ff715a0c0000000u, 0x3ff715a000000000u, 0x3ff7159f40000000u, 0x3ff7159e80000000u,
    0x3ff7159dc0000000u, 0x3ff7159d00000000u, 0x3ff7159c40000000u, 0x3ff7159bc0000000u,
    0x3ff7159b00000000u, 0x3ff7159a40000000u, 0x3ff7159980000000u, 0x3ff71598c0000000u,
    0x3ff7159800000000u, 0x3ff7159740000000u, 0x3ff7159680000000u, 0x3ff7159600000000u,
    0x3ff7159540000000u, 0x3ff7159480000000u, 0x3ff71593c0000000u, 0x3ff7159300000000u,
    0x3ff7159240000000u, 0x3ff7159180000000u, 0x3ff71590c0000000u, 0x3ff7159000000000u,
    0x3ff7158f80000000u, 0x3ff7158ec0000000u, 0x3ff7158e00000000u, 0x3ff7158d40000000u,
    0x3ff7158c80000000u, 0x3ff7158bc0000000u, 0x3ff7158b00000000u, 0x3ff7158a40000000u,
    0x3ff7158980000000u, 0x3ff7158900000000u, 0x3ff7158840000000u, 0x3ff7158780000000u,
    0x3ff71586c0000000u, 0x3ff7158600000000u, 0x3ff7158540000000u, 0x3ff7158480000000u,
    0x3ff71583c0000000u, 0x3ff7158300000000u, 0x3ff7158280000000u, 0x3ff71581c0000000u,
    0x3ff7158100000000u, 0x3ff7158040000000u, 0x3ff7157f80000000u, 0x3ff7157ec0000000u,
    0x3ff7157e00000000u, 0x3ff7157d40000000u, 0x3ff7157cc0000000u, 0x3ff7157c00000000u,
    0x3ff7157b40000000u, 0x3ff7157a80000000u, 0x3ff71579c0000000u, 0x3ff7157900000000u,
    0x3ff7157840000000u, 0x3ff7157780000000u, 0x3ff71576c0000000u, 0x3ff7157640000000u,
    0x3ff7157580000000u, 0x3ff71574c0000000u, 0x3ff7157400000000u, 0x3ff7157340000000u,
    0x3ff7157280000000u, 0x3ff71571c0000000u, 0x3ff7157100000000u, 0x3ff7157040000000u,
    0x3ff7156fc0000000u, 0x3ff7156f00000000u, 0x3ff7156e40000000u, 0x3ff7156d80000000u,
    0x3ff7156cc0000000u, 0x3ff7156c00000000u, 0x3ff7156b40000000u, 0x3ff7156a80000000u,
    0x3ff7156a00000000u, 0x3ff7156940000000u, 0x3ff7156880000000u, 0x3ff71567c0000000u,
    0x3ff7156700000000u, 0x3ff7156640000000u, 0x3ff7156580000000u, 0x3ff71564c0000000u,
    0x3ff7156400000000u, 0x3ff7156380000000u, 0x3ff71562c0000000u, 0x3ff7156200000000u,
    0x3ff7156140000000u, 0x3ff7156080000000u, 0x3ff7155fc0000000u, 0x3ff7155f00000000u,
    0x3ff7155e40000000u, 0x3ff7155d80000000u, 0x3ff7155d00000000u, 0x3ff7155c40000000u,
    0x3ff7155b80000000u, 0x3ff7155ac0000000u, 0x3ff7155a00000000u, 0x3ff7155940000000u,
    0x3ff7155880000000u, 0x3ff71557c0000000u, 0x3ff7155700000000u, 0x3ff7155680000000u,
    0x3ff71555c0000000u, 0x3ff7155500000000u, 0x3ff7155440000000u, 0x3ff7155380000000u,
    0x3ff71552c0000000u, 0x3ff7155200000000u, 0x3ff7155140000000u, 0x3ff71550c0000000u,
    0x3ff7155000000000u, 0x3ff7154f40000000u, 0x3ff7154e80000000u, 0x3ff7154dc0000000u,
    0x3ff7154d00000000u, 0x3ff7154c40000000u, 0x3ff7154b80000000u, 0x3ff7154ac0000000u,
    0x3ff7154a40000000u, 0x3ff7154980000000u, 0x3ff71548c0000000u, 0x3ff7154800000000u,
    0x3ff7154740000000u, 0x0000000000000000u, 0x0000000000000000u, 0x0000000000000000u,
    0x3eb80000c0000000u, 0x3d4722f0009be959u, 0x3ec80001a0000000u, 0x3d45e6576cb6dc2eu,
    0x3ed10001a0000000u, 0x3d480762a98bdb6au, 0x3ed7000300000000u, 0x3d231a4c495ec799u,
    0x3edd0004b0000000u, 0x3d4926846928cda3u, 0x3ee1800368000000u, 0x3d4527509fdde667u,
    0x3ee4000470000000u, 0x3d44fbd1292ae6dau, 0x3ee70005d8000000u, 0x3d4ef91cb226fd03u,
    0x3eea000778000000u, 0x3d40978c9dc43b2eu, 0x3eed000948000000u, 0x3d33ae75bbe97951u,
    0x3eef800af0000000u, 0x3d2d81b9a1639c05u, 0x3ef140068c000000u, 0x3d3d3aa4a1dd8452u,
    0x3ef2c007b8000000u, 0x3d4d7bbe110bfb09u, 0x3ef4400900000000u, 0x3d43fbcb9ab61086u,
    0x3ef5c00a60000000u, 0x3d421d94dff79062u, 0x3ef7000b98000000u, 0x3d43b8e9647408a2u,
    0x3ef8800d24000000u, 0x3d4fd8ce39e1fdd4u, 0x3efa000ecc000000u, 0x3d439ab84e20bc42u,
    0x3efb80108c000000u, 0x3d3dfd83269c6ac2u, 0x3efcc01214000000u, 0x3d3ca32ecd8004e0u,
    0x3efe401400000000u, 0x3d47b472936c6005u, 0x3effc01608000000u, 0x3d31736ce8ef8e21u,
    0x3f00a00c14000000u, 0x3d0617cfc138ccabu, 0x3f01400cfe000000u, 0x3d4e6d11d620108au,
    0x3f02000e26000000u, 0x3d2451827455b88du, 0x3f02c00f58000000u, 0x3d435e7b8e426950u,
    0x3f03801098000000u, 0x3d3296f937d77647u, 0x3f044011e4000000u, 0x3d2b6df6e16cae71u,
    0x3f04e01302000000u, 0x3d2ff9376a2ea421u, 0x3f05a01464000000u, 0x3d438ebd204c10d2u,
    0x3f066015d4000000u, 0x3d2b09d7e2fc6debu, 0x3f07201750000000u, 0x3d099925641f4f35u,
    0x3f07c01896000000u, 0x3cedfbf4f07288e3u, 0x3f08801a28000000u, 0x3d32a0616748ca2au,
    0x3f09401bc6000000u, 0x3d49cc1e9cba43abu, 0x3f0a001d72000000u, 0x3d41ebd38173f5dbu,
    0x3f0ac01f2a000000u, 0x3d41af6954471a92u, 0x3f0b6020a2000000u, 0x3d44a88bd59f4b89u,
    0x3f0c202272000000u, 0x3d137160b27044e6u, 0x3f0ce0244c000000u, 0x3d47d7f6c97ef2fcu,
    0x3f0da02634000000u, 0x3d44e605e1bb0db2u, 0x3f0e4027d4000000u, 0x3d459d8417d4ebcfu,
    0x3f0f0029d4000000u, 0x3cf5ca7f05f05027u, 0x3f0fc02bde000000u, 0x3d4363b1c234f566u,
    0x3f104016fb000000u, 0x3d3b7b6ed1035771u, 0x3f109017df000000u, 0x3d38699e204367efu,
    0x3f10f018f6000000u, 0x3d44924bd9581118u, 0x3f11501a14000000u, 0x3d2252e80eb13b47u,
    0x3f11b01b37000000u, 0x3d4c3c3381ce38a0u, 0x3f12101c61000000u, 0x3d4b88d24672a90du,
    0x3f12601d5e000000u, 0x3d4e1fc955055fefu, 0x3f12c01e94000000u, 0x3d36e18a547f3bc2u,
    0x3f13201fd0000000u, 0x3ce9cbf2c6119ad4u, 0x3f13802111000000u, 0x3d4d03232a579871u,
    0x3f13d02222000000u, 0x3d4d5c820ab96aa1u, 0x3f14302370000000u, 0x3d2ff6235a37497cu,
    0x3f149024c3000000u, 0x3d4a4461e61bb95eu, 0x3f14f0261d000000u, 0x3d4431272c3ec2f0u,
    0x3f15402742000000u, 0x3d424e2b9e3a8113u, 0x3f15a028a7000000u, 0x3d4a40baad7a3180u,
    0x3f16002a13000000u, 0x3d33b2fef1b1988bu, 0x3f16602b85000000u, 0x3d01893f34559377u,
    0x3f16c02cfc000000u, 0x3d4ffe120fb3ef44u, 0x3f17102e3b000000u, 0x3d120082c162d124u,
    0x3f17702fbe000000u, 0x3d3e587c5b282967u, 0x3f17d03148000000u, 0x3d1df8f956673eacu,
    0x3f183032d7000000u, 0x3d4ff8cd42de4f13u, 0x3f1880342a000000u, 0x3c83f84104915062u,
    0x3f18e035c5000000u, 0x3d3484a765ad0e81u, 0x3f19403766000000u, 0x3d4c2a7e827b5b7cu,
    0x3f19a0390e000000u, 0x3d45b9d9e619a5feu, 0x3f19f03a74000000u, 0x3d4389fde2d65d47u,
    0x3f1a503c27000000u, 0x3d4b2175bb6d7bccu, 0x3f1ab03de1000000u, 0x3d34c0cf5c760a80u,
    0x3f1b103fa1000000u, 0x3d046edae6d3e9a5u, 0x3f1b704166000000u, 0x3d4fd521af377bfcu,
    0x3f1bc042e6000000u, 0x3d0cf59fe6ab1bfdu, 0x3f1c2044b7000000u, 0x3d3ccd20cc753db5u,
    0x3f1c80468f000000u, 0x3d152df2a92669ccu, 0x3f1ce0486c000000u, 0x3d4e8cfdbe6ff5d7u,
    0x3f1d3049ff000000u, 0x3d4e51b637245449u, 0x3f1d904be9000000u, 0x3d30855ccdda9dd0u,
    0x3f1df04dd8000000u, 0x3d49dc0197d07430u, 0x3f1e504fce000000u, 0x3d431dc9bd27e20au,
    0x3f1ea05175000000u, 0x3d40ae402534fea4u, 0x3f1f005376000000u, 0x3d47fa77710aad2au,
    0x3f1f60557e000000u, 0x3d2bbdb4e113204bu, 0x3f1fc0578b000000u, 0x3d4d8d3b6e50d246u,
    0x3f20102ccf800000u, 0x3d4bd3fc06a15de9u, 0x3f20382daf800000u, 0x3d4d93a1498ec6c9u,
    0x3f20682ebf800000u, 0x3d33cb6df935a7f0u, 0x3f20982fd2000000u, 0x3d4de1089920cfdau,
    0x3f20c830e8000000u, 0x3d4985b012a6b1acu, 0x3f20f031d2000000u, 0x3d4913e1b9ba2290u,
    0x3f212032ee000000u, 0x3d1624a57980edbcu, 0x3f2150340c800000u, 0x3d441ee709125ff3u,
    0x3f2180352e800000u, 0x3d3a45e575f48b5du, 0x3f21a83622800000u, 0x3d3501dd1e238a6cu,
    0x3f21d8374a000000u, 0x3d4191bc1ea6aa2cu, 0x3f22083875000000u, 0x3ce323237921f7b0u,
    0x3f223839a2800000u, 0x3d46b179d0781ff4u, 0x3f22683ad3800000u, 0x3d44c09dda134362u,
    0x3f22903bd4000000u, 0x3d4652e31de50175u, 0x3f22c03d0b000000u, 0x3d137d77dcd68a32u,
    0x3f22f03e44800000u, 0x3d4636fb2840cc02u, 0x3f23203f81800000u, 0x3d41a8e1979c27f4u,
    0x3f2348408c000000u, 0x3d410dbf84163334u, 0x3f237841ce800000u, 0x3d4a8e042a7d4e75u,
    0x3f23a84314800000u, 0x3d3772593772be29u, 0x3f23d8445d800000u, 0x3d223d4b2e8c031du,
    0x3f24004572000000u, 0x3d0c8072ca9dad06u, 0x3f243046c0800000u, 0x3d315a83ee313d33u,
    0x3f24604812000000u, 0x3d473dc4088b7c68u, 0x3f24904967000000u, 0x3d3af34ea9dceae1u,
    0x3f24c04abf000000u, 0x3d36c20ba0653485u, 0x3f24e84be0000000u, 0x3d39a63c847be3ffu,
    0x3f25184d3d800000u, 0x3d48ca7750a55975u, 0x3f25484e9e800000u, 0x3d38db2a2d1381bbu,
    0x3f25785002800000u, 0x3d2ef2461fbe7983u, 0x3f25a0512d800000u, 0x3d2c153bc40c395cu,
    0x3f25d05297000000u, 0x3d4064fc5a39c232u, 0x3f26005404000000u, 0x3d070d1f7c4b597eu,
    0x3f26305573800000u, 0x3d4a28e9bdbbc457u, 0x3f265856a8800000u, 0x3d474989ecc252f3u,
    0x3f2688581e000000u, 0x3d4e13090fc01d57u, 0x3f26b85997000000u, 0x3d391227c8678403u,
    0x3f26e85b13000000u, 0x3d155e22f244140du, 0xbf170fd210000000u, 0xbd24caa429329aeeu,
    0xbf16dfd2ce000000u, 0xbd4cb96d8562dc37u, 0xbf16bfd34d000000u, 0xbd2813e19b9dbfb8u,
    0xbf168fd409000000u, 0xbd34c1a453011cc5u, 0xbf165fd4c3000000u, 0xbd4cd61ac43e09bcu,
    0xbf162fd57c000000u, 0xbd4d64cef90ca8bau, 0xbf15ffd634000000u, 0xbd3819d713b1c267u,
    0xbf15cfd6ea000000u, 0xbd319cda711db032u, 0xbf159fd79e000000u, 0xbd43a950c71a6171u,
    0xbf156fd851000000u, 0xbd393b25eece00b9u, 0xbf153fd902000000u, 0xbd43ab308b5fe712u,
    0xbf151fd977000000u, 0xbd4ca5e736256734u, 0xbf14efda26000000u, 0xbd40886b3b9c924du,
    0xbf14bfdad3000000u, 0xbd428441ff31aa38u, 0xbf148fdb7f000000u, 0xbd14cb421675c431u,
    0xbf145fdc29000000u, 0xbcf8fb590baebb8du, 0xbf142fdcd1000000u, 0xbd3a1f2ca38e93f3u,
    0xbf13ffdd78000000u, 0xbd2dc25e83d52ed1u, 0xbf13cfde1d000000u, 0xbd3fd5b6efa081f3u,
    0xbf13afde8a000000u, 0xbd49d89dd4f2bf07u, 0xbf137fdf2d000000u, 0xbd3e4f3d5d3a13b4u,
    0xbf134fdfce000000u, 0xbd428fd96a5f7723u, 0xbf131fe06e000000u, 0xbd20452b288690a5u,
    0xbf12efe10c000000u, 0xbd1d5f7c7e56ea2du, 0xbf12bfe1a8000000u, 0xbd415fc47d421debu,
    0xbf128fe243000000u, 0xbd3a598ca8dc214bu, 0xbf125fe2dc000000u, 0xbd4712f1d7350f14u,
    0xbf122fe374000000u, 0xbd3e24878efa43e1u, 0xbf120fe3d8000000u, 0xbd48adffee23f9f0u,
    0xbf11dfe46d000000u, 0xbd4d81e00aec2d96u, 0xbf11afe501000000u, 0xbd406eddef9956b1u,
    0xbf117fe593000000u, 0xbd4174f65e105551u, 0xbf114fe624000000u, 0xbcf284c306b71311u,
    0xbf111fe6b2000000u, 0xbd4dcc69dfedbec3u, 0xbf10efe740000000u, 0xbd323b7cee38aa4bu,
    0xbf10bfe7cc000000u, 0xbd144104fd28c140u, 0xbf108fe856000000u, 0xbd34171a36d6a695u,
    0xbf106fe8b1000000u, 0xbd4354a0acea06cdu, 0xbf103fe939000000u, 0xbd2eb1b1fae67526u,
    0xbf100fe9bf000000u, 0xbd343a73fc467e03u, 0xbf0fbfd486000000u, 0xbd4aa705ed090ecau,
    0xbf0f5fd58c000000u, 0xbd4949cd0d4cde8eu, 0xbf0effd690000000u, 0xbd2816308340bd3du,
    0xbf0e9fd790000000u, 0xbcfb47fd2e8624a6u, 0xbf0e3fd88c000000u, 0xbd338fca5233867du,
    0xbf0ddfd986000000u, 0xbcf9cf14342e7c21u, 0xbf0d9fda2a000000u, 0xbd3388827d84b6e0u,
    0xbf0d3fdb1e000000u, 0xbd3b3e0a6d6a2247u, 0xbf0cdfdc0e000000u, 0xbd4f92aec1df2a86u,
    0xbf0c7fdcfc000000u, 0xbd4f9f3aa2200d30u, 0xbf0c1fdde8000000u, 0xbd3b894b32ad9b9fu,
    0xbf0bbfded0000000u, 0xbd3405d8d2c46051u, 0xbf0b5fdfb4000000u, 0xbd445a0bd420a715u,
    0xbf0affe096000000u, 0xbd39940136e0a90fu, 0xbf0abfe12a000000u, 0xbd46b0a6f2af86bbu,
    0xbf0a5fe206000000u, 0xbd4bf4a2ca335408u, 0xbf09ffe2e0000000u, 0xbd3ea2d6b12e4d93u,
    0xbf099fe3b6000000u, 0xbd40c6fd5fb7f840u, 0xbf093fe48a000000u, 0xbce555685c9c3116u,
    0xbf08dfe558000000u, 0xbd4dfc70dfa2e7c3u, 0xbf087fe626000000u, 0xbd337897b84ac785u,
    0xbf081fe6f0000000u, 0xbd1ca71ac6acd2d7u, 0xbf07bfe7b6000000u, 0xbd370c682f1de078u,
    0xbf077fe838000000u, 0xbd45185d76c79d4cu, 0xbf071fe8fa000000u, 0xbd33bb0cdd985699u,
    0xbf06bfe9b8000000u, 0xbd3976c00642b301u, 0xbf065fea72000000u, 0xbd4db1e6f5a163e7u,
    0xbf05ffeb2a000000u, 0xbd4cc11808263596u, 0xbf059febe0000000u, 0xbd33d1dff912d171u,
    0xbf053fec92000000u, 0xbd24a5ae52911a3au, 0xbf04dfed40000000u, 0xbd3d050f249f8edcu,
    0xbf047fedec000000u, 0xbd27d102dd924b0eu, 0xbf043fee5c000000u, 0xbd3e62957baad081u,
    0xbf03dfef02000000u, 0xbd4376ad4524f2a0u, 0xbf037fefa6000000u, 0xbd2752913877e949u,
    0xbf031ff046000000u, 0xbd292cb26a5ff847u, 0xbf02bff0e2000000u, 0xbd44da42ec6a2baeu,
    0xbf025ff17c000000u, 0xbd4181e4056b600bu, 0xbf01fff212000000u, 0xbd4c420ca7722725u,
    0xbf019ff2a6000000u, 0xbd451ab99454bc09u, 0xbf015ff306000000u, 0xbd4f4702fac61211u,
    0xbf00fff396000000u, 0xbd23ccbf691e23e3u, 0xbf009ff420000000u, 0xbd48b7d85ede8a3bu,
    0xbf003ff4a8000000u, 0xbd4a94f94a602836u, 0xbeffbfea5c000000u, 0xbd35151ebd4248b6u,
    0xbefeffeb60000000u, 0xbd31312ebaebde60u, 0xbefe3fec5c000000u, 0xbd44bf0e08b2a851u,
    0xbefd7fed54000000u, 0xbd3dfbe044563cddu, 0xbefcbfee44000000u, 0xbd47553a6bb2cf4du,
    0xbefc3feee4000000u, 0xbd02b3272c9e1514u, 0xbefb7fefc8000000u, 0xbd4655cdd79568b8u,
    0xbefabff0a8000000u, 0xbd4998c8c6a29955u, 0xbef9fff184000000u, 0xbd35e84003879074u,
    0xbef93ff258000000u, 0xbd34cfa09595f318u, 0xbef87ff324000000u, 0xbd47f3d66389e086u,
    0xbef7bff3ec000000u, 0xbd43982f0dd1df79u, 0xbef6fff4ac000000u, 0xbd4d54d70b7407c7u,
    0xbef63ff568000000u, 0xbd4529cb1e4119e9u, 0xbef5bff5e0000000u, 0xbd4ea8cf63b0e57au,
    0xbef4fff694000000u, 0xbd1a872dd1f9867bu, 0xbef43ff73c000000u, 0xbd46113f80238647u,
    0xbef37ff7e0000000u, 0xbd46e9d9772d7da6u, 0xbef2bff880000000u, 0xbd276ac184b1770cu,
    0xbef1fff918000000u, 0xbd171e07ff78e451u, 0xbef13ff9a8000000u, 0xbd3c0a102a88bdf6u,
    0xbef07ffa34000000u, 0xbd2cfa098be9e4a8u, 0xbeef7ff570000000u, 0xbd3d205955bedc7eu,
    0xbeee7ff618000000u, 0xbd47b79acbd1c3d4u, 0xbeecfff710000000u, 0xbd37b870ff9b8582u,
    0xbeeb7ff7f8000000u, 0xbd3c31fb1038dd6du, 0xbee9fff8d0000000u, 0xbd4e6de6a68aa227u,
    0xbee87ff9a0000000u, 0xbd4cdaf09ce4e699u, 0xbee6fffa68000000u, 0xbd32c03059eee94bu,
    0xbee57ffb20000000u, 0xbd1fead0c4719fccu, 0xbee3fffbc8000000u, 0xbd39656642e976adu,
    0xbee2fffc30000000u, 0xbd46c7329db21925u, 0xbee17ffcc8000000u, 0xbd389eab4517a5ceu,
    0xbedffffaa0000000u, 0xbd3fdf0e3da560d7u, 0xbedcfffba0000000u, 0xbd0a7c3d4511fbcbu,
    0xbed9fffc80000000u, 0xbd0780884d13df75u, 0xbed6fffd40000000u, 0xbd3ec0a3e439ae99u,
    0xbed3fffdf0000000u, 0xbd36c139bbface01u, 0xbed0fffe80000000u, 0xbd4578e60a3c176bu,
    0xbecbfffe00000000u, 0xbd3b5254714383f2u, 0xbec7fffe80000000u, 0xbd4764e185e2f8bbu,
    0xbec1ffff20000000u, 0xbd4c67c0d84712a6u, 0xbeb7ffff40000000u, 0xbd3f05250dd0685fu,
    0xbea7ffff80000000u, 0xbd40b553538e0e0cu, 0x0000000000000000u, 0x0000000000000000u,
    0x3fc47fd462b3b816u, 0x3e79c3a6966457eeu, 0xbfb550472a8bb463u, 0xbfd62e4346694107u,
    0x3ff0000000000000u, 0x0000000000000000u, 0x3ff0163da9fb3335u, 0x3c9b61299ab8cdb7u,
    0x3ff02c9a3e778061u, 0xbc719083535b085du, 0x3ff04315e86e7f85u, 0xbc90a31c1977c96eu,
    0x3ff059b0d3158574u, 0x3c8d73e2a475b465u, 0x3ff0706b29ddf6deu, 0xbc8c91dfe2b13c26u,
    0x3ff0874518759bc8u, 0x3c6186be4bb284ffu, 0x3ff09e3ecac6f383u, 0x3c91487818316135u,
    0x3ff0b5586cf9890fu, 0x3c98a62e4adc610au, 0x3ff0cc922b7247f7u, 0x3c901edc16e24f71u,
    0x3ff0e3ec32d3d1a2u, 0x3c403a1727c57b52u, 0x3ff0fb66affed31bu, 0xbc6b9bedc44ebd7bu,
    0x3ff11301d0125b51u, 0xbc96c51039449b39u, 0x3ff12abdc06c31ccu, 0xbc51b514b36ca5c7u,
    0x3ff1429aaea92de0u, 0xbc932fbf9af1369eu, 0x3ff15a98c8a58e51u, 0x3c82406ab9eeab09u,
    0x3ff172b83c7d517bu, 0xbc819041b9d78a75u, 0x3ff18af9388c8deau, 0xbc911023d1970f6bu,
    0x3ff1a35beb6fcb75u, 0x3c8e5b4c7b4968e4u, 0x3ff1bbe084045cd4u, 0xbc995386352ef607u,
    0x3ff1d4873168b9aau, 0x3c9e016e00a2643cu, 0x3ff1ed5022fcd91du, 0xbc91df98027bb78bu,
    0x3ff2063b88628cd6u, 0x3c8dc775814a8494u, 0x3ff21f49917ddc96u, 0x3c82a97e9494a5edu,
    0x3ff2387a6e756238u, 0x3c99b07eb6c70572u, 0x3ff251ce4fb2a63fu, 0x3c8ac155bef4f4a4u,
    0x3ff26b4565e27cddu, 0x3c82bd339940e9d9u, 0x3ff284dfe1f56381u, 0xbc9a4c3a8c3f0d7du,
    0x3ff29e9df51fdee1u, 0x3c8612e8afad1255u, 0x3ff2b87fd0dad990u, 0xbc410adcd6381aa3u,
    0x3ff2d285a6e4030bu, 0x3c90024754db41d4u, 0x3ff2ecafa93e2f56u, 0x3c71ca0f45d52383u,
    0x3ff306fe0a31b715u, 0x3c86f46ad23182e4u, 0x3ff32170fc4cd831u, 0x3c8a9ce78e18047cu,
    0x3ff33c08b26416ffu, 0x3c932721843659a5u, 0x3ff356c55f929ff1u, 0xbc8b5cee5c4e4628u,
    0x3ff371a7373aa9cbu, 0xbc963aeabf42eae1u, 0x3ff38cae6d05d866u, 0xbc9e958d3c9904bcu,
    0x3ff3a7db34e59ff7u, 0xbc75e436d661f5e2u, 0x3ff3c32dc313a8e5u, 0xbc9efff8375d29c3u,
    0x3ff3dea64c123422u, 0x3c8ada0911f09ebbu, 0x3ff3fa4504ac801cu, 0xbc97d023f956f9f3u,
    0x3ff4160a21f72e2au, 0xbc5ef3691c309278u, 0x3ff431f5d950a897u, 0xbc81c7dde35f7998u,
    0x3ff44e086061892du, 0x3c489b7a04ef80cfu, 0x3ff46a41ed1d0057u, 0x3c9c944bd1648a76u,
    0x3ff486a2b5c13cd0u, 0x3c73c1a3b69062f0u, 0x3ff4a32af0d7d3deu, 0x3c99cb62f3d1be56u,
    0x3ff4bfdad5362a27u, 0x3c7d4397afec42e2u, 0x3ff4dcb299fddd0du, 0x3c98ecdbbc6a7833u,
    0x3ff4f9b2769d2ca7u, 0xbc94b309d25957e3u, 0x3ff516daa2cf6642u, 0xbc8f768569bd93eeu,
    0x3ff5342b569d4f82u, 0xbc807abe1db13cacu, 0x3ff551a4ca5d920fu, 0xbc8d689cefede59au,
    0x3ff56f4736b527dau, 0x3c99bb2c011d93acu, 0x3ff58d12d497c7fdu, 0x3c8295e15b9a1de7u,
    0x3ff5ab07dd485429u, 0x3c96324c054647acu, 0x3ff5c9268a5946b7u, 0x3c3c4b1b816986a2u,
    0x3ff5e76f15ad2148u, 0x3c9ba6f93080e65du, 0x3ff605e1b976dc09u, 0xbc93e2429b56de47u,
    0x3ff6247eb03a5585u, 0xbc9383c17e40b496u, 0x3ff6434634ccc320u, 0xbc8c483c759d8932u,
    0x3ff6623882552225u, 0xbc9bb60987591c33u, 0x3ff68155d44ca973u, 0x3c6038ae44f73e64u,
    0x3ff6a09e667f3bcdu, 0xbc9bdd3413b26455u, 0x3ff6c012750bdabfu, 0xbc72895667ff0b0cu,
    0x3ff6dfb23c651a2fu, 0xbc6bbe3a683c88aau, 0x3ff6ff7df9519484u, 0xbc883c0f25860ef6u,
    0x3ff71f75e8ec5f74u, 0xbc816e4786887a99u, 0x3ff73f9a48a58174u, 0xbc90a8d96c65d53bu,
    0x3ff75feb564267c9u, 0xbc90245957316dd3u, 0x3ff780694fde5d3fu, 0x3c9866b80a02162cu,
    0x3ff7a11473eb0187u, 0xbc841577ee04992fu, 0x3ff7c1ed0130c132u, 0x3c9f124cd1164dd5u,
    0x3ff7e2f336cf4e62u, 0x3c705d02ba15797eu, 0x3ff80427543e1a12u, 0xbc927c86626d972au,
    0x3ff82589994cce13u, 0xbc9d4c1dd41532d7u, 0x3ff8471a4623c7adu, 0xbc88d684a341cdfbu,
    0x3ff868d99b4492edu, 0xbc9fc6f89bd4f6bau, 0x3ff88ac7d98a6699u, 0x3c9994c2f37cb53au,
    0x3ff8ace5422aa0dbu, 0x3c96e9f156864b26u, 0x3ff8cf3216b5448cu, 0xbc70d55e32e9e3aau,
    0x3ff8f1ae99157736u, 0x3c85cc13a2e3976cu, 0x3ff9145b0b91ffc6u, 0xbc9dd6792e582523u,
    0x3ff93737b0cdc5e5u, 0xbc675fc781b57ebbu, 0x3ff95a44cbc8520fu, 0xbc764b7c96a5f039u,
    0x3ff97d829fde4e50u, 0xbc9d185b7c1b85d0u, 0x3ff9a0f170ca07bau, 0xbc9173bd91cee632u,
    0x3ff9c49182a3f090u, 0x3c7c7c46b071f2beu, 0x3ff9e86319e32323u, 0x3c7824ca78e64c6eu,
    0x3ffa0c667b5de565u, 0xbc9359495d1cd532u, 0x3ffa309bec4a2d33u, 0x3c96305c7ddc36abu,
    0x3ffa5503b23e255du, 0xbc9d2f6edb8d41e1u, 0x3ffa799e1330b358u, 0x3c9bcb7ecac563c6u,
    0x3ffa9e6b5579fdbfu, 0x3c90fac90ef7fd31u, 0x3ffac36bbfd3f37au, 0xbc8f9234cae76cd0u,
    0x3ffae89f995ad3adu, 0x3c97a1cd345dcc81u, 0x3ffb0e07298db666u, 0xbc9bdef54c80e424u,
    0x3ffb33a2b84f15fbu, 0xbc62805e3084d707u, 0x3ffb59728de5593au, 0xbc9c71dfbbba6de3u,
    0x3ffb7f76f2fb5e47u, 0xbc75584f7e54ac3au, 0x3ffba5b030a1064au, 0xbc9efcd30e54292eu,
    0x3ffbcc1e904bc1d2u, 0x3c823dd07a2d9e84u, 0x3ffbf2c25bd71e09u, 0xbc9efdca3f6b9c72u,
    0x3ffc199bdd85529cu, 0x3c811065895048ddu, 0x3ffc40ab5fffd07au, 0x3c9b4537e083c60au,
    0x3ffc67f12e57d14bu, 0x3c92884dff483cacu, 0x3ffc8f6d9406e7b5u, 0x3c71acbc48805c44u,
    0x3ffcb720dcef9069u, 0x3c7503cbd1e949dbu, 0x3ffcdf0b555dc3fau, 0xbc8dd83b53829d72u,
    0x3ffd072d4a07897cu, 0xbc9cbc3743797a9cu, 0x3ffd2f87080d89f2u, 0xbc9d487b719d8577u,
    0x3ffd5818dcfba487u, 0x3c82ed02d75b3706u, 0x3ffd80e316c98398u, 0xbc911ec18beddfe8u,
    0x3ffda9e603db3285u, 0x3c9c2300696db532u, 0x3ffdd321f301b460u, 0x3c92da5778f018c2u,
    0x3ffdfc97337b9b5fu, 0xbc91a5cd4f184b5bu, 0x3ffe264614f5a129u, 0xbc97b627817a1496u,
    0x3ffe502ee78b3ff6u, 0x3c839e8980a9cc8fu, 0x3ffe7a51fbc74c83u, 0x3c92d522ca0c8de1u,
    0x3ffea4afa2a490dau, 0xbc9e9c23179c2893u, 0x3ffecf482d8e67f1u, 0xbc9c93f3b411ad8cu,
    0x3ffefa1bee615a27u, 0x3c9dc7f486a4b6b0u, 0x3fff252b376bba97u, 0x3c93a1a5bf0d8e43u,
    0x3fff50765b6e4540u, 0x3c99d3e12dd8a18au, 0x3fff7bfdad9cbe14u, 0xbc9dbb12d0063509u,
    0x3fffa7c1819e90d8u, 0x3c874853f3a5931eu, 0x3fffd3c22b8f71f1u, 0x3c62eb74966579e7u,
    0x4338000000000000u, 0x4338000000000000u, 0x000fffffffffffffu, 0x000fffffffffffffu,
    0x3ff0000000000000u, 0x3ff0000000000000u, 0x7fffffffffffffffu, 0x7fffffffffffffffu,
    0x3f55d87fe78a6731u, 0x3fac6b08d704a0bfu, 0x3f83b2ab6fba4e77u, 0x3fcebfbdff82c58eu,
    0x3fe62e42fefa39efu, 0xfffffffff8000000u, 0xbff7154740000000u, 0x7ff0000000000001u,
    0x7ff0000000000000u, 0xfff0000000000000u, 0x8000000000000000u, 0xffe0000000000000u,
    0x7fe0000000000000u, 0x0010000000000000u, 0xfff8000000000000u,
};
/* .rdata 0x544640..0x544790 — atan: masks, ±π/2, the polynomials, the thresholds */
RETAIL_STATIC(0x544640, const uint64_t, crtm_atan_rd, [42]) = {
    0x7ff0000000000000u, 0x7ff0000000000000u, 0x7fffffffffffffffu, 0x7fffffffffffffffu,
    0x3ff921fb54442d18u, 0xbff921fb54442d18u, 0x3fd5555555555552u, 0x0000000000000000u,
    0x3fc249249246aa76u, 0xbfc99999999992acu, 0x3fb745d15933de8au, 0xbfbc71c71b835923u,
    0x3fb110f5eeb76ecau, 0xbfb3b1390a3b9899u, 0x3faae4492fe3a600u, 0xbfae1c1704144b68u,
    0x3fa51fa164891abeu, 0xbfa8171d55d53138u, 0x3f974721481ca2a2u, 0xbfa124ce2388f2cbu,
    0x3f66107c30e0b8a5u, 0xbf866e5652b14bbdu, 0x3fd55555555554ebu, 0x0000000000000000u,
    0x3fc249249014497eu, 0xbfc9999999976718u, 0x3fb7453ba342480fu, 0xbfbc71c4eebfb10eu,
    0x3fae9be97b0f8d08u, 0xbfb39ad683f878c6u, 0x0000000000040201u, 0x0000000000000000u,
    0xbff0000000000000u, 0x3ff0000000000000u, 0x4020000000000000u, 0x4020000000000000u,
    0x3fd8000000000000u, 0x3fa0000000000000u, 0x3e40000000000000u, 0x434d02967c31cdb5u,
    0x0010000000000000u, 0x0200000000000000u,
};
/* .rdata 0x544790..0x545090 — log: masks and constants, then the reciprocal table and log(1/r) (hi, lo) by the mantissa's top 6 bits */
RETAIL_STATIC(0x544790, const uint64_t, crtm_log_rd, [288]) = {
    0x000fffffffffffffu, 0x000fffffffffffffu, 0x428ffffffffff80fu, 0x428ffffffffff80fu,
    0x7fffffffffe00000u, 0x7fffffffffe00000u, 0x3fe62e42fefa3800u, 0x3d2ef35793c76730u,
    0x0000000000000000u, 0xffffffffffffffffu, 0xffffffffffffffffu, 0x0000000000000000u,
    0x3ff0000000000000u, 0x3ff0000000000000u, 0x0000000000000000u, 0x0000000000000000u,
    0x4330000000000000u, 0x4330000000000000u, 0xfff0000000000000u, 0x7ff0000000000000u,
    0x7ff0000000000001u, 0x7ff0000000000001u, 0x3fc24998090dc555u, 0xbfcfffffff201e13u,
    0xbfc555c54dd57d75u, 0x3fd55555555555a7u, 0x3fc9999998867a53u, 0xbfe000000000001cu,
    0x3ff0000000000000u, 0x3ff0000000000000u, 0x3fef820000000000u, 0x3fef820000000000u,
    0x3fef080000000000u, 0x3fef080000000000u, 0x3fee920000000000u, 0x3fee920000000000u,
    0x3fee1e0000000000u, 0x3fee1e0000000000u, 0x3fedae0000000000u, 0x3fedae0000000000u,
    0x3fed420000000000u, 0x3fed420000000000u, 0x3fecd80000000000u, 0x3fecd80000000000u,
    0x3fec720000000000u, 0x3fec720000000000u, 0x3fec0e0000000000u, 0x3fec0e0000000000u,
    0x3febac0000000000u, 0x3febac0000000000u, 0x3feb4e0000000000u, 0x3feb4e0000000000u,
    0x3feaf20000000000u, 0x3feaf20000000000u, 0x3fea980000000000u, 0x3fea980000000000u,
    0x3fea420000000000u, 0x3fea420000000000u, 0x3fe9ec0000000000u, 0x3fe9ec0000000000u,
    0x3fe99a0000000000u, 0x3fe99a0000000000u, 0x3fe9480000000000u, 0x3fe9480000000000u,
    0x3fe8fa0000000000u, 0x3fe8fa0000000000u, 0x3fe8ac0000000000u, 0x3fe8ac0000000000u,
    0x3fe8620000000000u, 0x3fe8620000000000u, 0x3fe8180000000000u, 0x3fe8180000000000u,
    0x3fe7d00000000000u, 0x3fe7d00000000000u, 0x3fe78a0000000000u, 0x3fe78a0000000000u,
    0x3fe7460000000000u, 0x3fe7460000000000u, 0x3fe7020000000000u, 0x3fe7020000000000u,
    0x3fe6c20000000000u, 0x3fe6c20000000000u, 0x3fe6820000000000u, 0x3fe6820000000000u,
    0x3fe6420000000000u, 0x3fe6420000000000u, 0x3fe6060000000000u, 0x3fe6060000000000u,
    0x3fe5ca0000000000u, 0x3fe5ca0000000000u, 0x3fe58e0000000000u, 0x3fe58e0000000000u,
    0x3fe5560000000000u, 0x3fe5560000000000u, 0x3fe51e0000000000u, 0x3fe51e0000000000u,
    0x3fe4e60000000000u, 0x3fe4e60000000000u, 0x3fe4b00000000000u, 0x3fe4b00000000000u,
    0x3fe47a0000000000u, 0x3fe47a0000000000u, 0x3fe4460000000000u, 0x3fe4460000000000u,
    0x3fe4140000000000u, 0x3fe4140000000000u, 0x3fe3e20000000000u, 0x3fe3e20000000000u,
    0x3fe3b20000000000u, 0x3fe3b20000000000u, 0x3fe3820000000000u, 0x3fe3820000000000u,
    0x3fe3520000000000u, 0x3fe3520000000000u, 0x3fe3240000000000u, 0x3fe3240000000000u,
    0x3fe2f60000000000u, 0x3fe2f60000000000u, 0x3fe2ca0000000000u, 0x3fe2ca0000000000u,
    0x3fe29e0000000000u, 0x3fe29e0000000000u, 0x3fe2740000000000u, 0x3fe2740000000000u,
    0x3fe24a0000000000u, 0x3fe24a0000000000u, 0x3fe2200000000000u, 0x3fe2200000000000u,
    0x3fe1f80000000000u, 0x3fe1f80000000000u, 0x3fe1d00000000000u, 0x3fe1d00000000000u,
    0x3fe1a80000000000u, 0x3fe1a80000000000u, 0x3fe1820000000000u, 0x3fe1820000000000u,
    0x3fe15c0000000000u, 0x3fe15c0000000000u, 0x3fe1360000000000u, 0x3fe1360000000000u,
    0x3fe1120000000000u, 0x3fe1120000000000u, 0x3fe0ec0000000000u, 0x3fe0ec0000000000u,
    0x3fe0ca0000000000u, 0x3fe0ca0000000000u, 0x3fe0a60000000000u, 0x3fe0a60000000000u,
    0x3fe0840000000000u, 0x3fe0840000000000u, 0x3fe0620000000000u, 0x3fe0620000000000u,
    0x3fe0420000000000u, 0x3fe0420000000000u, 0x3fe0200000000000u, 0x3fe0200000000000u,
    0x3fe0000000000000u, 0x3fe0000000000000u, 0x0000000000000000u, 0x0000000000000000u,
    0x3f8fbea8b13c0000u, 0x3cdec927b17e4e13u, 0x3f9f7a9b16780000u, 0x3d242ad9271be7d7u,
    0x3fa766d923c20000u, 0x3d1ff0a82f1c24c1u, 0x3faf0c30c1114000u, 0x3d31a88653ba4140u,
    0x3fb345179b63c000u, 0x3d3d4203d36150d0u, 0x3fb6ef528c056000u, 0x3d24573a51306a44u,
    0x3fba956d3ecac000u, 0x3d3e63794c02c4afu, 0x3fbe2507702ae000u, 0x3d303b433fd6eedcu,
    0x3fc0d79e7cd48000u, 0x3d3cb422847849e4u, 0x3fc299d30c606000u, 0x3d3d4d0079dc08d9u,
    0x3fc44f8b726f8000u, 0x3d3df6a4432b9bb4u, 0x3fc601b076e7a000u, 0x3d3152d7d4dfc8e5u,
    0x3fc7b00916515000u, 0x3d146280d3e606a3u, 0x3fc9509aa0044000u, 0x3d3f1e675b4d35c6u,
    0x3fcaf6895610d000u, 0x3d375bebba042b64u, 0x3fcc8df7cb9a8000u, 0x3d3eee42f58e1e6eu,
    0x3fce2a877a6b2000u, 0x3d3823817787081au, 0x3fcfb7d86eee3000u, 0x3d371fcf1923fb43u,
    0x3fd0a504e97bb000u, 0x3d303094e6690c44u, 0x3fd1661caecb9800u, 0x3d2d1c000c076a8bu,
    0x3fd22981fbef7800u, 0x3d17af7a7da9fc99u, 0x3fd2e9e2bce12000u, 0x3d24300c128d1dc2u,
    0x3fd3a71c56bb4800u, 0x3d08c46fb5a88483u, 0x3fd4610bc29c5800u, 0x3d385f4d833bcdc7u,
    0x3fd51d1d93104000u, 0x3d35b0faa20d9c8eu, 0x3fd5d01dc49ff000u, 0x3d2740ab8cfa5ed3u,
    0x3fd68518244cf800u, 0x3d28722ff88bf119u, 0x3fd73c1800dc0800u, 0x3d3320dbf75476c0u,
    0x3fd7e9883fa49800u, 0x3d3faff96743f289u, 0x3fd898d38a893000u, 0x3d31f666071e2f57u,
    0x3fd94a0428036000u, 0x3d30e7bcb08c6b44u, 0x3fd9f123f4bf6800u, 0x3d36892015f2401fu,
    0x3fda99fcabdb8000u, 0x3d11e89c5f87a311u, 0x3fdb44977c148800u, 0x3d3c6a343fb526dbu,
    0x3fdbeacd9e271800u, 0x3d268a6edb879b51u, 0x3fdc92b7d6bb0800u, 0x3d10fe9fff876cc2u,
    0x3fdd360e90c38000u, 0x3d342cdb58440fd6u, 0x3fddd4aa04e1c000u, 0x3d32d8512df01afdu,
    0x3fde74d262788800u, 0x3cfeb945ed9457bcu, 0x3fdf100f6c2eb000u, 0x3d2cce779d37f3d8u,
    0x3fdfacc89c9a9800u, 0x3d163e0d100ec76cu, 0x3fe02582a5c9d000u, 0x3d222c6c4e98e18cu,
    0x3fe0720e5c40dc00u, 0x3d38e27400b03fbeu, 0x3fe0bf52e7353800u, 0x3d19b5899cd387d3u,
    0x3fe109eb9e2e4c00u, 0x3d12da67293e0be7u, 0x3fe15533d3b8d400u, 0x3d3d981ca8b0d3c3u,
    0x3fe19db6ba0ba400u, 0x3d2b675885a4a268u, 0x3fe1e6df676ff800u, 0x3d1a58ba81b983aau,
    0x3fe230b0d8bebc00u, 0x3d12fc066e48667bu, 0x3fe2779e1ec93c00u, 0x3d36523373359b79u,
    0x3fe2bf29f9841c00u, 0x3cfd8a3861d3b7ecu, 0x3fe30757344f0c00u, 0x3d309be85662f034u,
    0x3fe34c80a8958000u, 0x3d1d4093fcac34bdu, 0x3fe39240dde5cc00u, 0x3d3493dbeab758b3u,
    0x3fe3d89a6b1a5400u, 0x3d28c7cd5fa81e3eu, 0x3fe41bcff4860000u, 0x3d076fd6b90e2a84u,
    0x3fe4635bcf40dc00u, 0x3d2ce8d5d412caadu, 0x3fe4a3e862342400u, 0x3d224fa993f78464u,
    0x3fe4e8d015786c00u, 0x3d38b1c0d0303623u, 0x3fe52a6d269bc400u, 0x3d30022268f689c9u,
    0x3fe56c91d71cf800u, 0x3ce07bafd1366e9eu, 0x3fe5ab505b390400u, 0x3cd5627af66563fau,
    0x3fe5ee82aa241800u, 0x3d2202380cda46beu, 0x3fe62e42fefa3800u, 0x3d2ef35793c76730u,
};
/* .rdata 0x545c18..0x547428 — atan: (atan(b) hi, lo, b) by |x|'s top bits for 0.375 <= |x| < 8; entry 256 = π/2 (|x| >= 8) */
RETAIL_STATIC(0x545c18, const uint64_t, crtm_atan_tab, [770]) = {
    0x3f9ffd55b8000000u, 0x3ded4bb12542779du, 0x3fa0000000000000u, 0x3faff55bb4000000u,
    0x3df967ef4e36cb28u, 0x3fb0000000000000u, 0x3fb7ee1824000000u, 0x3e00178874609356u,
    0x3fb8000000000000u, 0x3fbfd5ba98000000u, 0x3e05617b6e32c898u, 0x3fc0000000000000u,
    0x3fc3d6eee8000000u, 0x3df8cc4d8b0d1d86u, 0x3fc4000000000000u, 0x3fc7b97b48000000u,
    0x3e1e72d811347b0bu, 0x3fc8000000000000u, 0x3fcb90d750000000u, 0x3e1493051022f622u,
    0x3fcc000000000000u, 0x3fcf5b75f8000000u, 0x3e02c80dd62adb8fu, 0x3fd0000000000000u,
    0x3fd18bf5a0000000u, 0x3e285f8bc130ca47u, 0x3fd2000000000000u, 0x3fd3627734000000u,
    0x3e283f5e5e69c5acu, 0x3fd4000000000000u, 0x3fd530ad98000000u, 0x3e151cd49db53370u,
    0x3fd6000000000000u, 0x3fd6f61940000000u, 0x3e1e4def08e71546u, 0x3fd8000000000000u,
    0x3fd8b24d38000000u, 0x3e14a1b256db42e9u, 0x3fda000000000000u, 0x3fda64eec0000000u,
    0x3e2e611fe5b6427du, 0x3fdc000000000000u, 0x3fdc0db4c8000000u, 0x3e14ec9ef8cf8c64u,
    0x3fde000000000000u, 0x3fddac6704000000u, 0x3e161bb4f68adfc9u, 0x3fe0000000000000u,
    0x3fdf40dd08000000u, 0x3e2aa0a0be5c66d2u, 0x3fe1000000000000u, 0x3fe0657e94000000u,
    0x3e1b6619f8a92da8u, 0x3fe2000000000000u, 0x3fe1255d98000000u, 0x3e3fde9547b50944u,
    0x3fe3000000000000u, 0x3fe1e00ba8000000u, 0x3e3ef7f59f9b5c83u, 0x3fe4000000000000u,
    0x3fe2958e58000000u, 0x3e2308e30dec318au, 0x3fe5000000000000u, 0x3fe345f01c000000u,
    0x3e19c6f76881089cu, 0x3fe6000000000000u, 0x3fe3f13fb8000000u, 0x3e13d2de87b3e2d2u,
    0x3fe7000000000000u, 0x3fe4978fa0000000u, 0x3e3934f7092419a8u, 0x3fe8000000000000u,
    0x3fe538f578000000u, 0x3e3c4830f5c8916bu, 0x3fe9000000000000u, 0x3fe5d58984000000u,
    0x3e38b4d8c0801472u, 0x3fea000000000000u, 0x3fe66d6638000000u, 0x3e223e086d22b203u,
    0x3feb000000000000u, 0x3fe700a7c4000000u, 0x3e2784633ce7965bu, 0x3fec000000000000u,
    0x3fe78f6bbc000000u, 0x3e25d315e501a822u, 0x3fed000000000000u, 0x3fe819d0b4000000u,
    0x3e38ac52664089ddu, 0x3fee000000000000u, 0x3fe89ff5fc000000u, 0x3e3abf8fbd548cb4u,
    0x3fef000000000000u, 0x3fe921fb54000000u, 0x3e010b4611a62633u, 0x3ff0000000000000u,
    0x3fe9a000a8000000u, 0x3e235bd8e2b2823cu, 0x3ff0800000000000u, 0x3fea1a25f0000000u,
    0x3e3641282f3a59e5u, 0x3ff1000000000000u, 0x3fea908af8000000u, 0x3e32d8ea4ea2841au,
    0x3ff1800000000000u, 0x3feb034f38000000u, 0x3e092721e4177297u, 0x3ff2000000000000u,
    0x3feb7291b4000000u, 0x3e1c4b7b38ed8cf6u, 0x3ff2800000000000u, 0x3febde70ec000000u,
    0x3e2439fe6cba9539u, 0x3ff3000000000000u, 0x3fec470abc000000u, 0x3e3969e8096a61dcu,
    0x3ff3800000000000u, 0x3fecac7c54000000u, 0x3e3c237cf21b5c27u, 0x3ff4000000000000u,
    0x3fed0ee224000000u, 0x3e23886a64b27dceu, 0x3ff4800000000000u, 0x3fed6e57cc000000u,
    0x3e3a78564d1388d7u, 0x3ff5000000000000u, 0x3fedcaf82c000000u, 0x3e2c1a6f38198d31u,
    0x3ff5800000000000u, 0x3fee24dd44000000u, 0x3e190aba2fbd6309u, 0x3ff6000000000000u,
    0x3fee7c2040000000u, 0x3e31a87c3778f594u, 0x3ff6800000000000u, 0x3feed0d97c000000u,
    0x3e1208391ed9d61cu, 0x3ff7000000000000u, 0x3fef232070000000u, 0x3e3d758b8d41498cu,
    0x3ff7800000000000u, 0x3fef730bd0000000u, 0x3e340fb4d9007888u, 0x3ff8000000000000u,
    0x3fefc0b170000000u, 0x3e2ec926bf666465u, 0x3ff8800000000000u, 0x3ff006132c000000u,
    0x3e41a6b0bb6687bfu, 0x3ff9000000000000u, 0x3ff02abf68000000u, 0x3e32f6d0ba07f176u,
    0x3ff9800000000000u, 0x3ff04e6724000000u, 0x3e4bd00eb85c4552u, 0x3ffa000000000000u,
    0x3ff07113c4000000u, 0x3e4549d108e15e27u, 0x3ffa800000000000u, 0x3ff092ce44000000u,
    0x3e48c29e61269f9bu, 0x3ffb000000000000u, 0x3ff0b39f4c000000u, 0x3e46511d724b268bu,
    0x3ffb800000000000u, 0x3ff0d38f2c000000u, 0x3e16e827a42f23ddu, 0x3ffc000000000000u,
    0x3ff0f2a5d8000000u, 0x3e3fff0263cd585du, 0x3ffc800000000000u, 0x3ff110eb00000000u,
    0x3e1fce7daed4d008u, 0x3ffd000000000000u, 0x3ff12e65f8000000u, 0x3e419557641b49efu,
    0x3ffd800000000000u, 0x3ff14b1dd4000000u, 0x3e3f90ce0eded2a9u, 0x3ffe000000000000u,
    0x3ff1671958000000u, 0x3e4101932a34b594u, 0x3ffe800000000000u, 0x3ff1825f04000000u,
    0x3e4a0186c7cd5b82u, 0x3fff000000000000u, 0x3ff19cf518000000u, 0x3e48301ee6b48631u,
    0x3fff800000000000u, 0x3ff1b6e190000000u, 0x3e475df2236368cdu, 0x4000000000000000u,
    0x3ff1d02a2c000000u, 0x3e46e70a78e851d9u, 0x4000400000000000u, 0x3ff1e8d470000000u,
    0x3e4e2eae52816b65u, 0x4000800000000000u, 0x3ff200e5ac000000u, 0x3e406eb0e9bed3ceu,
    0x4000c00000000000u, 0x3ff21862f0000000u, 0x3e4fd6f1b2910ec5u, 0x4001000000000000u,
    0x3ff22f5124000000u, 0x3e4ffb85a94a430eu, 0x4001400000000000u, 0x3ff245b4f8000000u,
    0x3e4791888486a48cu, 0x4001800000000000u, 0x3ff25b92ec000000u, 0x3e417bd24514338eu,
    0x4001c00000000000u, 0x3ff270ef54000000u, 0x3e3a53a249665394u, 0x4002000000000000u,
    0x3ff285ce58000000u, 0x3e3c9731fa293642u, 0x4002400000000000u, 0x3ff29a33f8000000u,
    0x3e37bdbea481da3eu, 0x4002800000000000u, 0x3ff2ae2408000000u, 0x3e4e991ca4052873u,
    0x4002c00000000000u, 0x3ff2c1a240000000u, 0x3e3d66dc360acb56u, 0x4003000000000000u,
    0x3ff2d4b228000000u, 0x3e01d1ae0e7bd892u, 0x4003400000000000u, 0x3ff2e75728000000u,
    0x3e20674a822dc7dfu, 0x4003800000000000u, 0x3ff2f99488000000u, 0x3e4b50da6122febcu,
    0x4003c00000000000u, 0x3ff30b6d78000000u, 0x3e36a4da8589532cu, 0x4004000000000000u,
    0x3ff31ce4fc000000u, 0x3e226268e9cd3682u, 0x4004400000000000u, 0x3ff32dfe00000000u,
    0x3e3c11c2172c6bceu, 0x4004800000000000u, 0x3ff33ebb58000000u, 0x3e3df782abf530b1u,
    0x4004c00000000000u, 0x3ff34f1fb8000000u, 0x3e48cf584980d79bu, 0x4005000000000000u,
    0x3ff35f2dc0000000u, 0x3e400a0dd417c1d8u, 0x4005400000000000u, 0x3ff36ee7f0000000u,
    0x3e4512321da6fbedu, 0x4005800000000000u, 0x3ff37e50b8000000u, 0x3e38fe91c5f13d98u,
    0x4005c00000000000u, 0x3ff38d6a6c000000u, 0x3e2c266a5bb4e206u, 0x4006000000000000u,
    0x3ff39c374c000000u, 0x3e3238f7af78f7a2u, 0x4006400000000000u, 0x3ff3aab984000000u,
    0x3e420f935623cb63u, 0x4006800000000000u, 0x3ff3b8f330000000u, 0x3e1859ea2ea8da37u,
    0x4006c00000000000u, 0x3ff3c6e650000000u, 0x3e267008eb5b1d9bu, 0x4007000000000000u,
    0x3ff3d494d8000000u, 0x3e41f8ee4d8c3468u, 0x4007400000000000u, 0x3ff3e200ac000000u,
    0x3e45006cc570d645u, 0x4007800000000000u, 0x3ff3ef2b9c000000u, 0x3e45ef249a156fa4u,
    0x4007c00000000000u, 0x3ff3fc1768000000u, 0x3e4bd42affebbe5cu, 0x4008000000000000u,
    0x3ff408c5c4000000u, 0x3e42c5bb163f992du, 0x4008400000000000u, 0x3ff4153850000000u,
    0x3e40d97cc06c2894u, 0x4008800000000000u, 0x3ff42170a0000000u, 0x3e4ae340d1e5c775u,
    0x4008c00000000000u, 0x3ff42d7040000000u, 0x3e31f9ec125611b7u, 0x4009000000000000u,
    0x3ff43938a4000000u, 0x3e35b4f1d47fe5a1u, 0x4009400000000000u, 0x3ff444cb3c000000u,
    0x3e37d780c613b6f7u, 0x4009800000000000u, 0x3ff4502968000000u, 0x3e474fca44605208u,
    0x4009c00000000000u, 0x3ff45b5480000000u, 0x3e4b9a8d00cf2539u, 0x400a000000000000u,
    0x3ff4664dd0000000u, 0x3e3ce02f94e3b319u, 0x400a400000000000u, 0x3ff4711694000000u,
    0x3e3fedde1d92c3bcu, 0x400a800000000000u, 0x3ff47bb004000000u, 0x3e3c4732d68be634u,
    0x400ac00000000000u, 0x3ff4861b4c000000u, 0x3e2f7ce1fea982c3u, 0x400b000000000000u,
    0x3ff490598c000000u, 0x3e400af173c0fbdfu, 0x400b400000000000u, 0x3ff49a6be0000000u,
    0x3e4061d292c3f0d9u, 0x400b800000000000u, 0x3ff4a45358000000u, 0x3e38759bfd332878u,
    0x400bc00000000000u, 0x3ff4ae10fc000000u, 0x3e1962692c4fc176u, 0x400c000000000000u,
    0x3ff4b7a5c8000000u, 0x3e4392cd4c26fe1bu, 0x400c400000000000u, 0x3ff4c112b8000000u,
    0x3e4cfbe3187dd199u, 0x400c800000000000u, 0x3ff4ca58c0000000u, 0x3e13b78c88a26f4cu,
    0x400cc00000000000u, 0x3ff4d378c0000000u, 0x3e3999a0cf1bd42du, 0x400d000000000000u,
    0x3ff4dc73a0000000u, 0x3e393f1b44494636u, 0x400d400000000000u, 0x3ff4e54a38000000u,
    0x3e4c7367beab998cu, 0x400d800000000000u, 0x3ff4edfd64000000u, 0x3e151079a0981511u,
    0x400dc00000000000u, 0x3ff4f68de8000000u, 0x3e433930bb269f3eu, 0x400e000000000000u,
    0x3ff4fefc94000000u, 0x3e41c53cfb940a04u, 0x400e400000000000u, 0x3ff5074a28000000u,
    0x3e430956168f4910u, 0x400e800000000000u, 0x3ff50f7760000000u, 0x3e4ea540045e84bbu,
    0x400ec00000000000u, 0x3ff51784f8000000u, 0x3e40aa25cdb92387u, 0x400f000000000000u,
    0x3ff51f739c000000u, 0x3e4b1efb4d960003u, 0x400f400000000000u, 0x3ff5274400000000u,
    0x3e2dd4e551b9aeceu, 0x400f800000000000u, 0x3ff52ef6c4000000u, 0x3e47eea8b4210b39u,
    0x400fc00000000000u, 0x3ff5368c94000000u, 0x3e31e9cfc9a42e1bu, 0x4010000000000000u,
    0x3ff53e0608000000u, 0x3e42634e9107312eu, 0x4010200000000000u, 0x3ff54563c0000000u,
    0x3e318794c773e215u, 0x4010400000000000u, 0x3ff54ca64c000000u, 0x3e4e7f48e86e8702u,
    0x4010600000000000u, 0x3ff553ce48000000u, 0x3e2408ec981357a9u, 0x4010800000000000u,
    0x3ff55adc38000000u, 0x3e3bab71a782c80au, 0x4010a00000000000u, 0x3ff561d0ac000000u,
    0x3e375b852ff61d4eu, 0x4010c00000000000u, 0x3ff568ac28000000u, 0x3e436d1ca43d8916u,
    0x4010e00000000000u, 0x3ff56f6f30000000u, 0x3e4d1f3537104891u, 0x4011000000000000u,
    0x3ff5761a48000000u, 0x3e23a2142ec6b750u, 0x4011200000000000u, 0x3ff57cade4000000u,
    0x3e37dba50fe7479au, 0x4011400000000000u, 0x3ff5832a80000000u, 0x3e4932bb843423edu,
    0x4011600000000000u, 0x3ff5899094000000u, 0x3e4a6fe4d58f1b6fu, 0x4011800000000000u,
    0x3ff58fe094000000u, 0x3e2384a92ddbf7f0u, 0x4011a00000000000u, 0x3ff5961ae8000000u,
    0x3e460c2594a368d4u, 0x4011c00000000000u, 0x3ff59c4004000000u, 0x3e447f5e78ab521eu,
    0x4011e00000000000u, 0x3ff5a25050000000u, 0x3e408a7300c61686u, 0x4012000000000000u,
    0x3ff5a84c34000000u, 0x3e23be0a215f8f50u, 0x4012200000000000u, 0x3ff5ae3410000000u,
    0x3e478e233a83e4acu, 0x4012400000000000u, 0x3ff5b4084c000000u, 0x3e4a08263a8e6771u,
    0x4012600000000000u, 0x3ff5b9c948000000u, 0x3e34c0d72e244c35u, 0x4012800000000000u,
    0x3ff5bf775c000000u, 0x3e43940431bd210bu, 0x4012a00000000000u, 0x3ff5c512e8000000u,
    0x3e3c5bb9e8c1c10cu, 0x4012c00000000000u, 0x3ff5ca9c44000000u, 0x3dfaa57fd53cbaaeu,
    0x4012e00000000000u, 0x3ff5d013c4000000u, 0x3dfadabd7e0aee86u, 0x4013000000000000u,
    0x3ff5d579bc000000u, 0x3e42a9fee487fcabu, 0x4013200000000000u, 0x3ff5dace84000000u,
    0x3e34dff1c02e7eb5u, 0x4013400000000000u, 0x3ff5e01268000000u, 0x3e38df7c9a75fae2u,
    0x4013600000000000u, 0x3ff5e545b8000000u, 0x3e3b1a4c79381d41u, 0x4013800000000000u,
    0x3ff5ea68c0000000u, 0x3e43bbfd3134acc0u, 0x4013a00000000000u, 0x3ff5ef7bcc000000u,
    0x3e466f2bd383f92du, 0x4013c00000000000u, 0x3ff5f47f24000000u, 0x3e4f0412f8939478u,
    0x4013e00000000000u, 0x3ff5f97314000000u, 0x3e3254856d9dd5cbu, 0x4014000000000000u,
    0x3ff5fe57dc000000u, 0x3e1a3d8504f0de87u, 0x4014200000000000u, 0x3ff6032dc0000000u,
    0x3e3db31f5cdeaec3u, 0x4014400000000000u, 0x3ff607f508000000u, 0x3dfa3d5ccafdcb05u,
    0x4014600000000000u, 0x3ff60cadf0000000u, 0x3e0f22265c6a071cu, 0x4014800000000000u,
    0x3ff61158b8000000u, 0x3e3e44d231f90cbeu, 0x4014a00000000000u, 0x3ff615f5a0000000u,
    0x3e49c660234f23f5u, 0x4014c00000000000u, 0x3ff61a84e8000000u, 0x3e301dd7838c7d99u,
    0x4014e00000000000u, 0x3ff61f06c4000000u, 0x3e45495c46b782afu, 0x4015000000000000u,
    0x3ff6237b74000000u, 0x3e422c04afd7a5ffu, 0x4015200000000000u, 0x3ff627e330000000u,
    0x3e24815d20954589u, 0x4015400000000000u, 0x3ff62c3e2c000000u, 0x3e35153f86deec92u,
    0x4015600000000000u, 0x3ff6308ca0000000u, 0x3e450f714969afbbu, 0x4015800000000000u,
    0x3ff634cec4000000u, 0x3e3badbbf36168e6u, 0x4015a00000000000u, 0x3ff63904c8000000u,
    0x3e44cd8c90418df9u, 0x4015c00000000000u, 0x3ff63d2ee4000000u, 0x3dfc77ff464ba4ccu,
    0x4015e00000000000u, 0x3ff6414d44000000u, 0x3de298f71d04facdu, 0x4016000000000000u,
    0x3ff6456018000000u, 0x3e48ae3049917061u, 0x4016200000000000u, 0x3ff6496798000000u,
    0x3e2dc3d89d3a99a4u, 0x4016400000000000u, 0x3ff64d63ec000000u, 0x3e0e12511525f2a5u,
    0x4016600000000000u, 0x3ff6515540000000u, 0x3e456f9ada35794cu, 0x4016800000000000u,
    0x3ff6553bc8000000u, 0x3e2f8f30a067da76u, 0x4016a00000000000u, 0x3ff65917a8000000u,
    0x3e478e550cde766au, 0x4016c00000000000u, 0x3ff65ce910000000u, 0x3e4b79ffe3d2e7d0u,
    0x4016e00000000000u, 0x3ff660b02c000000u, 0x3e1cda81794d2541u, 0x4017000000000000u,
    0x3ff6646d1c000000u, 0x3e48fe9ea5eefbf0u, 0x4017200000000000u, 0x3ff6682010000000u,
    0x3e4df4d31fcd70c1u, 0x4017400000000000u, 0x3ff66bc930000000u, 0x3e3c7d911c0eee6bu,
    0x4017600000000000u, 0x3ff66f689c000000u, 0x3e4f3766b894b59du, 0x4017800000000000u,
    0x3ff672fe80000000u, 0x3e4ffc7d02f89b98u, 0x4017a00000000000u, 0x3ff6768b00000000u,
    0x3e4996690df5852bu, 0x4017c00000000000u, 0x3ff67a0e40000000u, 0x3e3e3d2742f162ebu,
    0x4017e00000000000u, 0x3ff67d8860000000u, 0x3e4de4cde4c9085au, 0x4018000000000000u,
    0x3ff680f988000000u, 0x3e4d939889f0ae31u, 0x4018200000000000u, 0x3ff68461dc000000u,
    0x3de4d78d157ee252u, 0x4018400000000000u, 0x3ff687c174000000u, 0x3e42ecaa09544e51u,
    0x4018600000000000u, 0x3ff68b1878000000u, 0x3e4ce963043357d6u, 0x4018800000000000u,
    0x3ff68e670c000000u, 0x3df6a28a9e282be5u, 0x4018a00000000000u, 0x3ff691ad44000000u,
    0x3e4bbc4ac2c88d71u, 0x4018c00000000000u, 0x3ff694eb4c000000u, 0x3e2a2c3b001d18c8u,
    0x4018e00000000000u, 0x3ff6982138000000u, 0x3e44ea82948cf8dfu, 0x4019000000000000u,
    0x3ff69b4f2c000000u, 0x3e45fdabbef520cbu, 0x4019200000000000u, 0x3ff69e7544000000u,
    0x3e445d6e69f296efu, 0x4019400000000000u, 0x3ff6a1939c000000u, 0x3e4633c1938e9425u,
    0x4019600000000000u, 0x3ff6a4aa50000000u, 0x3e4d562246bc8e5eu, 0x4019800000000000u,
    0x3ff6a7b980000000u, 0x3e2d7d30339b7d85u, 0x4019a00000000000u, 0x3ff6aac140000000u,
    0x3e3b907909467e87u, 0x4019c00000000000u, 0x3ff6adc1b0000000u, 0x3e28021f521e096cu,
    0x4019e00000000000u, 0x3ff6b0bae8000000u, 0x3e086037d05ca8fau, 0x401a000000000000u,
    0x3ff6b3ad00000000u, 0x3e3bf799b4676489u, 0x401a200000000000u, 0x3ff6b69814000000u,
    0x3e4540b076533be1u, 0x401a400000000000u, 0x3ff6b97c3c000000u, 0x3e4d84f71fc8ea98u,
    0x401a600000000000u, 0x3ff6bc5994000000u, 0x3e32bf3b11977d7cu, 0x401a800000000000u,
    0x3ff6bf302c000000u, 0x3e47e2fb0c763ca6u, 0x401aa00000000000u, 0x3ff6c20024000000u,
    0x3e22c3702f81afccu, 0x401ac00000000000u, 0x3ff6c4c98c000000u, 0x3e301c285cfffb93u,
    0x401ae00000000000u, 0x3ff6c78c7c000000u, 0x3e46f58cab24735bu, 0x401b000000000000u,
    0x3ff6ca4910000000u, 0x3e195694d38764abu, 0x401b200000000000u, 0x3ff6ccff54000000u,
    0x3e4b4c2930a4adbau, 0x401b400000000000u, 0x3ff6cfaf68000000u, 0x3e35c847358f29f7u,
    0x401b600000000000u, 0x3ff6d25958000000u, 0x3e4a7aca1ada7c8au, 0x401b800000000000u,
    0x3ff6d4fd40000000u, 0x3e3f4c9bbedeb557u, 0x401ba00000000000u, 0x3ff6d79b30000000u,
    0x3e3a369de9f9da8du, 0x401bc00000000000u, 0x3ff6da333c000000u, 0x3e42bcb7925188a0u,
    0x401be00000000000u, 0x3ff6dcc578000000u, 0x3e4dab2fe5ac6f37u, 0x401c000000000000u,
    0x3ff6df51fc000000u, 0x3e30a85ada634ba7u, 0x401c200000000000u, 0x3ff6e1d8d4000000u,
    0x3e350141972d7afbu, 0x401c400000000000u, 0x3ff6e45a14000000u, 0x3e496344f1054222u,
    0x401c600000000000u, 0x3ff6e6d5d4000000u, 0x3e2e9a4960de1ed7u, 0x401c800000000000u,
    0x3ff6e94c20000000u, 0x3e25e96402f41f4cu, 0x401ca00000000000u, 0x3ff6ebbd0c000000u,
    0x3df42077226cd722u, 0x401cc00000000000u, 0x3ff6ee28a8000000u, 0x3e21f21cd73fb01au,
    0x401ce00000000000u, 0x3ff6f08f04000000u, 0x3e4a1aff5e6a858fu, 0x401d000000000000u,
    0x3ff6f2f038000000u, 0x3e3085fa489ecf00u, 0x401d200000000000u, 0x3ff6f54c4c000000u,
    0x3e437f8725a7829au, 0x401d400000000000u, 0x3ff6f7a354000000u, 0x3e4e2bcf4ac31fa1u,
    0x401d600000000000u, 0x3ff6f9f564000000u, 0x3e30fd3ef66c1c3bu, 0x401d800000000000u,
    0x3ff6fc4284000000u, 0x3e40957f767b5ea8u, 0x401da00000000000u, 0x3ff6fe8ac8000000u,
    0x3e427f95cb5940fau, 0x401dc00000000000u, 0x3ff700ce40000000u, 0x3e30908bb26c8754u,
    0x401de00000000000u, 0x3ff7030cf8000000u, 0x3e3403196e341e77u, 0x401e000000000000u,
    0x3ff7054700000000u, 0x3e3b9c3d9a4e6f96u, 0x401e200000000000u, 0x3ff7077c68000000u,
    0x3e2fad1f7bd24cfeu, 0x401e400000000000u, 0x3ff709ad3c000000u, 0x3e35751e6e8b1342u,
    0x401e600000000000u, 0x3ff70bd98c000000u, 0x3e2b2c8660d4b2fdu, 0x401e800000000000u,
    0x3ff70e0164000000u, 0x3e35c6050be5b49au, 0x401ea00000000000u, 0x3ff71024d4000000u,
    0x3e202019d6b1016cu, 0x401ec00000000000u, 0x3ff71243e4000000u, 0x3e4d88975e2b7f7eu,
    0x401ee00000000000u, 0x3ff7145eac000000u, 0x3e004451c04b50d1u, 0x401f000000000000u,
    0x3ff716752c000000u, 0x3e4674230fe87b5eu, 0x401f200000000000u, 0x3ff718877c000000u,
    0x3e20cbd14b345ee3u, 0x401f400000000000u, 0x3ff71a95a0000000u, 0x3e3e0a4fa234ee85u,
    0x401f600000000000u, 0x3ff71c9fa8000000u, 0x3e4a20a593da4558u, 0x401f800000000000u,
    0x3ff71ea5a4000000u, 0x3e2cd1b9d467c728u, 0x401fa00000000000u, 0x3ff720a798000000u,
    0x3e46700f732d3334u, 0x401fc00000000000u, 0x3ff722a598000000u, 0x3e2a2ba735456050u,
    0x401fe00000000000u, 0x3ff7249fa8000000u, 0x3e44cb510b51983du, 0x4020000000000000u,
    0x3ff921fb54442d18u, 0x3c91a62633145c07u,
};
#ifdef DE_GAME_YSF
#include "ysf/crtm_ysf.inc"
#endif
