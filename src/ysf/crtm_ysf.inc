/* crtm_ysf.inc — included at the end of crtm.c in Felghana's build: __CIlog10 / __CIsin / __CIcos as the exe runs them on a CPU with
 * SSE2 (0x606bd0): the Intel bodies *_pentium4, instruction by instruction, their constants read at retail's own .rdata. */
#include "ysf/crtx.h"
#define YT(va) ((const void *)(uintptr_t)(va))

/* YSF_00545090 (__CIlog10) → 0x545d20 (__CIlog10_pentium4) → 0x545d3e */
double crt_ci_log10(double x)
{
    X x0 = ldq(&x), x1 = ZERO, x2 = ZERO, x3, x4, x5, x6, x7;
    uint32_t eax, ecx, edx = 0;
    int e = 33;
again:                                                                   /* 0x545d43 */
    x5 = x0; x0 = _mm_unpacklo_pd(x0, x0); x5 = PSRLQ(x5, 52); ecx = PEXTRW(x5, 0); x1 = ldo(YT(0x564890)); x2 = ldo(YT(0x5648a0));
    x3 = ldo(YT(0x564900)); x4 = ldo(YT(0x5648b0)); x6 = ldo(YT(0x5648c0)); x0 = AND(x0, x1); x0 = OR(x0, x3); x4 = ADDP(x4, x0); eax = PEXTRW(x4, 0);
    eax &= 0x7f0u; x4 = ldo(YT(eax + 0x564da0u)); x7 = ldo(YT(eax + 0x564990u)); x6 = AND(x6, x0); x0 = SUBP(x0, x6); x6 = MULP(x6, x4);
    x6 = SUBP(x6, x2); x7 = ADD(x7, x6); x0 = MULP(x0, x4); x4 = x0; x0 = ADDP(x0, x6); ecx &= 0xfffu; ecx -= 0x1u;
    if (ecx > 0x7fdu) goto special;
    ecx -= 0x3feu; ecx += edx; x6 = _mm_cvtsi32_sd(x6, (int32_t)ecx); x6 = _mm_unpacklo_pd(x6, x6); ecx <<= 0xau; eax += ecx; ecx = 0x10u; edx = 0x0u;
    if (!eax) edx = ecx; x1 = ldo(YT(0x564950)); x3 = x0; x2 = ldo(YT(0x564960)); x1 = MULP(x1, x0); x3 = MULP(x3, x3);
    x1 = ADDP(x1, x2); x2 = ldo(YT(0x564970)); x3 = MUL(x3, x3); x5 = ldo(YT(0x5648d0)); x6 = MULP(x6, x5); x5 = ldo(YT(edx + 0x5648e0u));
    x4 = AND(x4, x5); x7 = ADDP(x7, x6); x7 = ADDP(x7, x4); x1 = MULP(x1, x0); x3 = MUL(x3, x0); x1 = ADDP(x1, x2); x2 = ldo(YT(0x564980));
    x2 = MULP(x2, x0); x6 = x7; x6 = _mm_unpackhi_pd(x6, x6); x1 = MULP(x1, x3);
    x0 = x1; x1 = ADDP(x1, x2); x0 = _mm_unpackhi_pd(x0, x0); x0 = ADD(x0, x1); x0 = ADD(x0, x6); x0 = ADD(x0, x7);
    return lo(x0);
special:                                                                 /* 0x545e96 */
    x0 = ldl(x0, &x);
    if (lo(x0) == 0.0) {                                                 /* ±0: −inf */
        x2 = ldl(x2, YT(0x564900)); x2 = DIV(x2, x0); x1 = ldl(x1, YT(0x564930));
        e = 34;
        goto err;
    }
    if (ecx == 0xffffffffu) {                                            /* a positive denormal */
        x1 = ldl(x1, YT(0x564920)); x0 = MUL(x0, x1);
        edx = 0xffffffccu;
        goto again;
    }
    if (ecx > 0x7feu) {                                                  /* negative */
        if (((ecx + 1u) & 0x7ffu) >= 0x7ffu && (bits(x) & 0xfffffffffffffu)) return x87_rt(x);   /* a NaN (code 1001: no errno) */
        x1 = ZERO; x1 = DIV(x1, x1);
        goto err;
    }
    if (!(bits(x) & 0xfffffffffffffu)) return dbl(*(const uint64_t *)YT(0x564938));   /* +inf */
    return x87_rt(x);
err:
    if (g_crtm_errno) *g_crtm_errno() = e;
    return x87_rt(lo(x1));
}

/* past the bodies' range (|x| above ~2^17, inf, NaN): the x87 path, 0x5452e8 / 0x545418 — its control word 0x5651b8, fprem1 by the constant
 * 0x5651ba while the instruction refuses the argument */
static double trig_x87(double x, int cosine)
{
    if ((bits(x) >> 52 & 0x7ffu) == 0x7ffu) {
        if (bits(x) & 0xfffffffffffffu) return x87_rt(x);
        if (g_crtm_errno) *g_crtm_errno() = 33;
        return dbl(0xfff8000000000000u);
    }
    uint16_t cw, sw; long double v = x, m;
    memcpy(&m, YT(0x5651ba), 10);
    __asm__ volatile("fnstcw %0" : "=m"(cw));
    __asm__ volatile("fldcw %0" : : "m"(*(const uint16_t *)YT(0x5651b8)));
    for (int pass = 0; pass < 2; pass++) {
        if (cosine) __asm__ volatile("fcos\n fnstsw %1" : "+t"(v), "=a"(sw)); else __asm__ volatile("fsin\n fnstsw %1" : "+t"(v), "=a"(sw));
        if (!(sw & 0x400u)) break;
        do __asm__ volatile("fprem1\n fnstsw %1" : "+t"(v), "=a"(sw) : "u"(m)); while (sw & 0x400u);
    }
    __asm__ volatile("fldcw %0" : : "m"(cw));
    return (double)v;
}

/* YSF_00545290 (__CIsin) → 0x546580 (__CIsin_pentium4) → 0x54659e */
double crt_ci_sin(double x)
{
    X x0 = ldq(&x), x1 = ZERO, x2 = ZERO, x3 = ZERO, x4 = ZERO, x5, x6, x7 = ZERO;
    uint32_t eax = PEXTRW(x0, 3) & 0x7fffu, edx;
    if (eax > 0x3030u + 0x10c5u) return trig_x87(x, 0);
    if (eax < 0x3030u) {                                                 /* tiny: 0x5466f9 */
        if (eax >> 4 == 0) return lo(MUL(x0, ldq(YT(0x565a80))));
        return x;
    }
    x1 = ldl(x1, YT(0x565a40)); x1 = MUL(x1, x0); x2 = ldl(x2, YT(0x565a48)); edx = (uint32_t)_mm_cvtsd_si32(x1); x1 = ADD(x1, x2);
    x3 = ldl(x3, YT(0x565a60)); x1 = SUB(x1, x2); x2 = ldo(YT(0x565a50)); x3 = MUL(x3, x1); x1 = _mm_unpacklo_pd(x1, x1); edx += 0x1c7600u;
    x4 = MOVSD(x4, x0); edx &= 0x3fu; x5 = ldo(YT(0x565a30)); eax = 0x565200u; edx <<= 0x5u; eax += edx; x2 = MULP(x2, x1); x0 = SUB(x0, x3);
    x1 = MUL(x1, ldq(YT(0x565a68))); x4 = SUB(x4, x3); x7 = ldl(x7, YT(eax + 0x8u)); x0 = _mm_unpacklo_pd(x0, x0); x3 = MOVSD(x3, x4);
    x4 = SUB(x4, x2); x5 = MULP(x5, x0); x0 = SUBP(x0, x2); x6 = ldo(YT(0x565a10)); x7 = MUL(x7, x4); x3 = SUB(x3, x4); x5 = MULP(x5, x0);
    x0 = MULP(x0, x0); x3 = SUB(x3, x2); x2 = ldo(YT(eax + 0u)); x1 = SUB(x1, x3); x3 = ldl(x3, YT(eax + 0x18u)); x2 = ADD(x2, x3); x7 = SUB(x7, x2);
    x2 = MUL(x2, x4); x6 = MULP(x6, x0); x3 = MUL(x3, x4); x2 = MULP(x2, x0); x0 = MULP(x0, x0); x5 = ADDP(x5, ldo(YT(0x565a20)));
    x4 = MUL(x4, ldq(YT(eax + 0u))); x6 = ADDP(x6, ldo(YT(0x565a00))); x5 = MULP(x5, x0); x0 = MOVSD(x0, x3); x3 = ADD(x3, ldq(YT(eax + 0x8u)));
    x1 = MUL(x1, x7); x7 = MOVSD(x7, x4); x4 = ADD(x4, x3); x6 = ADDP(x6, x5); x5 = ldl(x5, YT(eax + 0x8u)); x5 = SUB(x5, x3); x3 = SUB(x3, x4);
    x1 = ADD(x1, ldq(YT(eax + 0x10u))); x6 = MULP(x6, x2); x5 = ADD(x5, x0); x3 = ADD(x3, x7); x1 = ADD(x1, x5); x1 = ADD(x1, x3); x1 = ADD(x1, x6);
    x6 = _mm_unpackhi_pd(x6, x6); x1 = ADD(x1, x6);
    return lo(ADD(x4, x1));
}

/* YSF_005453c0 (__CIcos) → 0x546750 (__CIcos_pentium4) → 0x54676e */
double crt_ci_cos(double x)
{
    X x0 = ldq(&x), x1 = ZERO, x2 = ZERO, x3 = ZERO, x4 = ZERO, x5, x6, x7 = ZERO;
    uint32_t eax = PEXTRW(x0, 3) & 0x7fffu, edx;
    if (eax > 0x3030u + 0x10c5u) return trig_x87(x, 1);
    if (eax < 0x3030u) return lo(SUB(ldq(YT(0x566330)), PINSRW(x0, eax, 3)));   /* 1 − |x| */
    x1 = ldl(x1, YT(0x5662e0)); x1 = MUL(x1, x0); x2 = ldl(x2, YT(0x5662e8)); edx = (uint32_t)_mm_cvtsd_si32(x1); x1 = ADD(x1, x2);
    x3 = ldl(x3, YT(0x566300)); x1 = SUB(x1, x2); x2 = ldo(YT(0x5662f0)); x3 = MUL(x3, x1); x1 = _mm_unpacklo_pd(x1, x1); edx += 0x1c7610u;
    x4 = MOVSD(x4, x0); edx &= 0x3fu; x5 = ldo(YT(0x5662d0)); eax = 0x565aa0u; edx <<= 0x5u; eax += edx; x2 = MULP(x2, x1); x0 = SUB(x0, x3);
    x1 = MUL(x1, ldq(YT(0x566308))); x4 = SUB(x4, x3); x7 = ldl(x7, YT(eax + 0x8u)); x0 = _mm_unpacklo_pd(x0, x0); x3 = MOVSD(x3, x4);
    x4 = SUB(x4, x2); x5 = MULP(x5, x0); x0 = SUBP(x0, x2); x6 = ldo(YT(0x5662b0)); x7 = MUL(x7, x4); x3 = SUB(x3, x4); x5 = MULP(x5, x0);
    x0 = MULP(x0, x0); x3 = SUB(x3, x2); x2 = ldo(YT(eax + 0u)); x1 = SUB(x1, x3); x3 = ldl(x3, YT(eax + 0x18u)); x2 = ADD(x2, x3); x7 = SUB(x7, x2);
    x2 = MUL(x2, x4); x6 = MULP(x6, x0); x3 = MUL(x3, x4); x2 = MULP(x2, x0); x0 = MULP(x0, x0); x5 = ADDP(x5, ldo(YT(0x5662c0)));
    x4 = MUL(x4, ldq(YT(eax + 0u))); x6 = ADDP(x6, ldo(YT(0x5662a0))); x5 = MULP(x5, x0); x0 = MOVSD(x0, x3); x3 = ADD(x3, ldq(YT(eax + 0x8u)));
    x1 = MUL(x1, x7); x7 = MOVSD(x7, x4); x4 = ADD(x4, x3); x6 = ADDP(x6, x5); x5 = ldl(x5, YT(eax + 0x8u)); x5 = SUB(x5, x3); x3 = SUB(x3, x4);
    x1 = ADD(x1, ldq(YT(eax + 0x10u))); x6 = MULP(x6, x2); x5 = ADD(x5, x0); x3 = ADD(x3, x7); x1 = ADD(x1, x5); x1 = ADD(x1, x3); x1 = ADD(x1, x6);
    x6 = _mm_unpackhi_pd(x6, x6); x1 = ADD(x1, x6);
    return lo(ADD(x4, x1));
}
