/* crt_fltin.h — the MSVC 2008 CRT's string → double core under atof (docs/findings/msvc-crt.md "atof"): _fltin2,
 * __strgtold12_l (the parse into an 80-bit _LDBL12, __multtenpow12 / __ld12mul inlined), __mtold12 (the digit string →
 * _LDBL12) and _ld12tod (_ld12cvt on the double format, inlined). Integer arithmetic only, no x87: the double is built bit
 * by bit (VC9's rounding: round half DOWN on the 53rd bit's tail, quirk #85). Pure C: atof / _atof_l (the locale part)
 * live in crt_ctype.c. The tables are retail's .data (g_crtfltin; rhost binds them, host tests read them from the exe). */
#pragma once
#include <stdint.h>

typedef struct crt_localeinfo crt_localeinfo;   /* crt_locale.h (_locale_tstruct) */

typedef struct crt_fltin_refs {
    const uint8_t *pow10pos;              /* .data 0x56d508 _pow10pos (also g_crtflt's) */
    const uint8_t *pow10neg;              /* .data 0x56d668 _pow10neg */
    const int32_t *dblfmt;                /* .data 0x56d4d4 _ld12tod's FpFormatDescriptor {max 1024, min −1023, precision 53,
                                           * exp_width 11, format_width 64, bias 1023} */
} crt_fltin_refs;
extern crt_fltin_refs g_crtfltin;

typedef struct crt_flt {                  /* _flt / FLT (_fltin2's result, 24 bytes) */
    int32_t flags;                        /* 0x80 overflow, 0x100 underflow, 0x200 no digits */
    int32_t nbytes;                       /* characters consumed */
    int32_t lval;                         /* never written by _fltin2 */
    int32_t pad;
    double dval;                          /* +0x10 */
} crt_flt;

/* the decimal point __strgtold12_l compares with: loc->locinfo->lconv->decimal_point[0] (crt_ctype.c; host tests their
 * own) */
char crt_fltin_decpt(const crt_localeinfo *loc);

void crt_mtold12(const char *man, uint32_t manlen, uint8_t *ld12);   /* FUN_0051fc33 */
int32_t crt_ld12tod(const uint8_t *ld12, uint32_t *d);               /* FUN_0051f078: 0 ok, 1 overflow, 2 underflow */
int32_t crt_strgtold12_l(uint8_t *ld12, const char **end, const char *s, int32_t mult12, int32_t scale, int32_t decpt,
                         int32_t implicit_e, const crt_localeinfo *loc);   /* FUN_0050fbbf: flags 1 under, 2 over, 4 none */
crt_flt *crt_fltin2(crt_flt *flt, const char *s, int32_t len, int32_t scale, int32_t decpt,
                    const crt_localeinfo *loc);                      /* FUN_0050f425 */
