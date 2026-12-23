/* crt_ctype.c — VC9 libcmt's a_str / a_map / a_loc wrappers (the W API when it works, the A API + code page conversion
 * otherwise), the ctype queries, _tolower_l, the _stricmp / _strnicmp family, strtol / atol, strncmp / strpbrk; see
 * crt_locale.h.  The three f_use probes (0x5e7588 / 0x5e76b4 / 0x5e773c) pick the W path on every NT system (the A
 * fallback = Windows 9x: ported for completeness, never taken under rhost). */
#include "crt_locale.h"
#include "crt_fltin.h"

#define C g_crtloc_calls
#define R g_crtloc

/* FUN_0050ad3d (__crtGetStringTypeA_stat, ECX loc): W: MultiByteToWideChar (MB_PRECOMPOSED, | MB_ERR_INVALID_CHARS when
 * err) into a _malloca'd buffer, GetStringTypeW; A: the locale's ANSI code page, converted if it differs */
int32_t crt_crtGetStringTypeA_stat(crt_localeinfo *loc, DWORD type, const char *s, int32_t n, uint16_t *out, uint32_t cp,
                                   LCID lcid, int32_t err)
{
    int32_t mode = *R.gst_mode;
    if (!mode) {
        WORD t[2];
        if (C.gst_w1(CT_CTYPE1, R.wtest, 1, t)) {
            *R.gst_mode = 1;
            goto wide;
        }
        if (C.gst_err() == ERROR_CALL_NOT_IMPLEMENTED) mode = *R.gst_mode = 2;
        else mode = *R.gst_mode;
    }
    if (mode != 2 && mode != 0) {
        if (mode != 1) return 0;
    wide:;
        BOOL r = 0;
        WCHAR *w = 0;
        if (!cp) cp = loc->locinfo->lc_codepage;
        int32_t wn = C.gst_mb2w(cp, err ? MB_PRECOMPOSED | MB_ERR_INVALID_CHARS : MB_PRECOMPOSED, s, n, 0, 0);
        if (!wn) return 0;
        if (wn > 0 && (uint32_t)wn <= 0x7ffffff0u) w = CRT_MALLOCA(2 * wn + 8);
        if (!w) return 0;
        crt_memset(w, 0, 2u * (uint32_t)wn);
        int32_t k = C.gst_mb2w(cp, MB_PRECOMPOSED, s, n, w, wn);
        if (k) r = C.gst_w2(type, w, k, out);
        crt_freea(w);
        return r;
    }
    char *conv = 0;
    if (!lcid) lcid = loc->locinfo->lc_handle[CRT_LC_CTYPE];
    if (!cp) cp = loc->locinfo->lc_codepage;
    int32_t acp = crt_get_locale_ansi_cp(lcid);
    if (acp == -1) return 0;
    if ((uint32_t)acp != cp) {
        conv = crt_convert_codepage(cp, (uint32_t)acp, s, &n, 0, 0);
        if (!conv) return 0;
        s = conv;
    }
    BOOL r = C.gst_a(lcid, type, s, n, out);
    if (conv) crt_free(conv);
    return r;
}

/* FUN_0050aef7 (__crtGetStringTypeA) */
int32_t crt_crtGetStringTypeA(const crt_localeinfo *loc, DWORD type, const char *s, int32_t n, uint16_t *out, uint32_t cp,
                              LCID lcid, int32_t err)
{
    crt_locupd u;
    crt_locale_update(&u, loc);
    int32_t r = crt_crtGetStringTypeA_stat(&u.loc, type, s, n, out, cp, lcid, err);
    crt_locale_update_end(&u);
    return r;
}

/* FUN_00511e43 (__crtLCMapStringA_stat, ECX loc): n > 0 trimmed to the string (+ its NUL when inside n); W path:
 * MultiByteToWideChar → LCMapStringW (size, then into a second _malloca'd buffer; LCMAP_SORTKEY straight into d) →
 * WideCharToMultiByte. Returns the last size computed (retail returns LCMapStringW's size when the second buffer or the
 * mapping fails) */
int32_t crt_crtLCMapStringA_stat(crt_localeinfo *loc, LCID lcid, DWORD flags, const char *s, int32_t n, void *d,
                                 int32_t dn, uint32_t cp, int32_t err)
{
    if (!*R.lcmap_mode) {
        if (C.lm_w1(0, LCMAP_LOWERCASE, R.wtest, 1, 0, 0)) *R.lcmap_mode = 1;
        else if (C.lm_err() == ERROR_CALL_NOT_IMPLEMENTED) *R.lcmap_mode = 2;
    }
    if (n > 0) {
        int32_t k = n;
        const char *p = s;
        for (;;) {
            --k;
            if (!*p) break;
            ++p;
            if (!k) {
                k = -1;
                break;
            }
        }
        int32_t m = n - k - 1;
        if (m < n) m = n - k;
        n = m;
    }
    int32_t mode = *R.lcmap_mode;
    if (mode != 2 && mode != 0) {
        if (mode != 1) return 0;
        int32_t ret = 0;
        if (!cp) cp = loc->locinfo->lc_codepage;
        int32_t wn = C.lm_mb2w(cp, err ? MB_PRECOMPOSED | MB_ERR_INVALID_CHARS : MB_PRECOMPOSED, s, n, 0, 0);
        if (!wn) return 0;
        WCHAR *in = 0;
        if (wn > 0 && 0xffffffe0u / (uint32_t)wn >= 2) in = CRT_MALLOCA(2 * wn + 8);
        if (!in) return 0;
        if (C.lm_mb2w(cp, MB_PRECOMPOSED, s, n, in, wn)) {
            int32_t bn = C.lm_w2(lcid, flags, in, wn, 0, 0);
            ret = bn;
            if (bn) {
                if (flags & LCMAP_SORTKEY) {
                    if (dn && bn <= dn) C.lm_w2(lcid, flags, in, wn, d, dn);
                } else {
                    WCHAR *o = 0;
                    if (bn > 0 && 0xffffffe0u / (uint32_t)bn >= 2) o = CRT_MALLOCA(2 * bn + 8);
                    if (o) {
                        if (C.lm_w3(lcid, flags, in, wn, o, ret))
                            ret = dn ? C.lm_wc2mb(cp, 0, o, ret, d, dn, 0, 0) : C.lm_wc2mb(cp, 0, o, ret, 0, 0, 0, 0);
                        crt_freea(o);
                    }
                }
            }
        }
        crt_freea(in);
        return ret;
    }
    char *in = 0, *blk = 0;
    int32_t ret;
    if (!lcid) lcid = loc->locinfo->lc_handle[CRT_LC_CTYPE];
    if (!cp) cp = loc->locinfo->lc_codepage;
    int32_t acp = crt_get_locale_ansi_cp(lcid);
    if (acp == -1) return 0;
    if ((uint32_t)acp == cp) {
        ret = C.lm_a2(lcid, flags, s, n, d, dn);
        goto end;
    }
    in = crt_convert_codepage(cp, (uint32_t)acp, s, &n, 0, 0);
    if (!in) return 0;
    int32_t on = C.lm_a1(lcid, flags, in, n, 0, 0);
    ret = 0;
    if (on) {
        char *o = 0;
        if (on > 0) o = CRT_MALLOCA(on + 8);
        if (o) {
            crt_memset(o, 0, (uint32_t)on);
            on = C.lm_a1(lcid, flags, in, n, o, on);
            if (on) {
                blk = crt_convert_codepage((uint32_t)acp, cp, o, &on, d, dn);
                ret = blk ? on : 0;
            }
            crt_freea(o);
        }
    }
end:
    if (in) crt_free(in);
    if (blk && blk != (char *)d) crt_free(blk);
    return ret;
}

/* FUN_005121e8 (__crtLCMapStringA) */
int32_t crt_crtLCMapStringA(const crt_localeinfo *loc, LCID lcid, DWORD flags, const char *s, int32_t n, void *d,
                            int32_t dn, uint32_t cp, int32_t err)
{
    crt_locupd u;
    crt_locale_update(&u, loc);
    int32_t r = crt_crtLCMapStringA_stat(&u.loc, lcid, flags, s, n, d, dn, cp, err);
    crt_locale_update_end(&u);
    return r;
}

/* FUN_00518e34 (__crtGetLocaleInfoA_stat): W: GetLocaleInfoW (size, then into a _malloca'd buffer) →
 * WideCharToMultiByte (−1: with the NUL); A: GetLocaleInfoA */
int32_t crt_crtGetLocaleInfoA_stat(crt_localeinfo *loc, LCID lcid, LCTYPE what, char *d, int32_t dn, uint32_t cp)
{
    int32_t mode = *R.gli_mode, r = 0;
    if (!mode) {
        if (C.gla_w(0, LOCALE_ILANGUAGE, 0, 0)) {
            *R.gli_mode = 1;
            goto wide;
        }
        if (C.gla_err() == ERROR_CALL_NOT_IMPLEMENTED) mode = *R.gli_mode = 2;
        else mode = *R.gli_mode;
    }
    if (mode == 2 || mode == 0) return C.gla_a(lcid, what, d, dn);
    if (mode != 1) return 0;
wide:
    if (!cp) cp = loc->locinfo->lc_codepage;
    int32_t wn = C.gla_w(lcid, what, 0, 0);
    if (!wn) return 0;
    WCHAR *w = 0;
    if (wn > 0 && 0xffffffe0u / (uint32_t)wn >= 2) {
        w = CRT_MALLOCA(2 * wn + 8);
    }
    if (!w) return 0;
    if (C.gla_w(lcid, what, w, wn))
        r = dn ? C.gla_wc2mb(cp, 0, w, -1, d, dn, 0, 0) : C.gla_wc2mb(cp, 0, w, -1, 0, 0, 0, 0);
    crt_freea(w);
    return r;
}

/* FUN_00518f73 (__crtGetLocaleInfoA): the stat function gets the updated pointers */
int32_t crt_crtGetLocaleInfoA(const crt_localeinfo *loc, LCID lcid, LCTYPE what, char *d, int32_t dn, uint32_t cp)
{
    crt_locupd u;
    crt_locale_update(&u, loc);
    int32_t r = crt_crtGetLocaleInfoA_stat(&u.loc, lcid, what, d, dn, cp);
    crt_locale_update_end(&u);
    return r;
}

/* FUN_00518e00 (__crtGetLocaleInfoW) */
int32_t crt_crtGetLocaleInfoW(const crt_localeinfo *loc, LCID lcid, LCTYPE what, uint16_t *d, int32_t dn)
{
    crt_locupd u;
    crt_locale_update(&u, loc);
    int32_t r = C.liq_w(lcid, what, d, dn);
    crt_locale_update_end(&u);
    return r;
}

/* FUN_0051e56b (GetLocaleAnsiCodePage): LOCALE_IDEFAULTANSICODEPAGE (6 chars) → atol; −1 failure */
int32_t crt_get_locale_ansi_cp(LCID lcid)
{
    char buf[8];
    buf[6] = 0;
    if (!C.gac_gli(lcid, LOCALE_IDEFAULTANSICODEPAGE, buf, 6)) return -1;
    return crt_atol(buf);
}

/* FUN_0051e5b4 (__convertcp): from → to through UTF-16 (a _malloca'd buffer); into d when given, else a calloc_crt'ed
 * result (*n updated unless −1); NULL when the pages are equal or on failure */
char *crt_convert_codepage(uint32_t from, uint32_t to, const char *s, int32_t *n, char *d, int32_t dn)
{
    CPINFO ci;
    int32_t cb = *n, wn, sbcs = 0;
    char *blk = 0;
    if (from == to) return 0;
    if (C.cc_cpinfo(from, &ci) && ci.MaxCharSize == 1 && C.cc_cpinfo(to, &ci) && ci.MaxCharSize == 1) {
        sbcs = 1;
        wn = cb == -1 ? (int32_t)crt_strlen(s) + 1 : cb;
    } else {
        wn = C.cc_mb2w(from, MB_PRECOMPOSED, s, cb, 0, 0);
        if (!wn) return 0;
    }
    WCHAR *w = 0;
    if (wn > 0 && (uint32_t)wn <= 0x7ffffff0u) w = CRT_MALLOCA(2 * wn + 8);
    if (!w) return 0;
    crt_memset(w, 0, 2u * (uint32_t)wn);
    if (C.cc_mb2w(from, MB_PRECOMPOSED, s, cb, w, wn)) {
        if (d) {
            if (C.cc_wc2mb1(to, 0, w, wn, d, dn, 0, 0)) blk = d;
        } else if (sbcs || (wn = C.cc_wc2mb2(to, 0, w, wn, 0, 0, 0, 0)) != 0) {
            blk = crt_calloc_crt(1, (uint32_t)wn);
            if (blk) {
                int32_t k = C.cc_wc2mb2(to, 0, w, wn, blk, wn, 0, 0);
                if (k) {
                    if (cb != -1) *n = k;
                } else {
                    crt_free(blk);
                    blk = 0;
                }
            }
        }
    }
    crt_freea(w);
    return blk;
}

/* FUN_0050f4cc / YSF_0053ca1c (_isctype_l): c in −1..255 → pctype[c] & mask; else the (lead, trail) or single byte through
 * __crtGetStringTypeA (MB_ERR_INVALID_CHARS) */
int32_t crt_isctype_l(int32_t c, int32_t mask, const crt_localeinfo *loc)
{
    crt_locupd u;
    int32_t r;
    crt_locale_update(&u, loc);
    if ((uint32_t)(c + 1) <= 0x100) {
        r = mask & u.loc.locinfo->pctype[c];
        crt_locale_update_end(&u);
        return r;
    }
    char b[4];
    int32_t n;
    WORD t[2] = { 0, 0 };
    if (crt_isleadbyte_l((uint8_t)(c >> 8), &u.loc)) {
        b[0] = (char)(c >> 8);
        b[1] = (char)c;
        b[2] = 0;
        n = 2;
    } else {
        b[0] = (char)c;
        b[1] = 0;
        n = 1;
    }
    if (crt_crtGetStringTypeA(&u.loc, CT_CTYPE1, b, n, t, u.loc.locinfo->lc_codepage, u.loc.locinfo->lc_handle[CRT_LC_CTYPE],
                              1)) {
        r = mask & t[0];
        crt_locale_update_end(&u);
        return r;
    }
    crt_locale_update_end(&u);
    return 0;
}

/* FUN_005124c0 / YSF_0053e0f2 (_isleadbyte_l): pctype[(uint8_t)c] & _LEADBYTE */
int32_t crt_isleadbyte_l(int32_t c, const crt_localeinfo *loc)
{
    crt_locupd u;
    crt_locale_update(&u, loc);
    int32_t r = u.loc.locinfo->pctype[(uint8_t)c] & CRT_LEADBYTE;
    crt_locale_update_end(&u);
    return r;
}

/* FUN_0051892e (_isdigit_l) */
int32_t crt_isdigit_l(int32_t c, const crt_localeinfo *loc)
{
    crt_locupd u;
    int32_t r;
    crt_locale_update(&u, loc);
    if (u.loc.locinfo->mb_cur_max <= 1) r = u.loc.locinfo->pctype[c] & CRT_DIGIT;
    else r = crt_isctype_l(c, CRT_DIGIT, &u.loc);
    crt_locale_update_end(&u);
    return r;
}

/* FUN_0051897f / YSF_00540724 (isdigit): __locale_changed → the thread's locale, else __initiallocinfo's pctype (0x56ce08) */
int32_t crt_isdigit(int32_t c)
{
    if (*R.locale_changed) return crt_isdigit_l(c, 0);
    return R.initiallocinfo->pctype[c] & CRT_DIGIT;
}

/* FUN_004fd08d / YSF_00532a2e (_tolower_l): c < 0x100: pclmap[c] when _UPPER (via _isctype_l when mb_cur_max > 1); else a DBCS pair
 * (lead per _isleadbyte_l) or a single byte (errno EILSEQ) through __crtLCMapStringA LCMAP_LOWERCASE (1 byte out: it;
 * 2: lead << 8 | trail); the input when nothing maps */
int32_t crt_tolower_l(int32_t c, const crt_localeinfo *loc)
{
    crt_locupd u;
    int32_t r;
    crt_locale_update(&u, loc);
    if ((uint32_t)c < 0x100) {
        int32_t up = u.loc.locinfo->mb_cur_max <= 1 ? u.loc.locinfo->pctype[c] & CRT_UPPER : crt_isctype_l(c, CRT_UPPER, &u.loc);
        if (up) {
            r = u.loc.locinfo->pclmap[c];
            crt_locale_update_end(&u);
            return r;
        }
    } else {
        char b[4];
        uint8_t o[4] = { 0, 0, 0, 0 };
        int32_t n;
        if (u.loc.locinfo->mb_cur_max > 1 && crt_isleadbyte_l((uint8_t)(c >> 8), &u.loc)) {
            b[0] = (char)(c >> 8);
            b[1] = (char)c;
            b[2] = 0;
            n = 2;
        } else {
            *crt_errno() = CRT_EILSEQ;
            b[0] = (char)c;
            b[1] = 0;
            n = 1;
        }
        int32_t k = crt_crtLCMapStringA(&u.loc, u.loc.locinfo->lc_handle[CRT_LC_CTYPE], LCMAP_LOWERCASE, b, n, o, 3,
                                        u.loc.locinfo->lc_codepage, 1);
        if (k) {
            r = k == 1 ? o[0] : (o[1] | (o[0] << 8));
            crt_locale_update_end(&u);
            return r;
        }
    }
    crt_locale_update_end(&u);
    return c;
}

/* FUN_004f8cdf / YSF_0052ff4a (__ascii_stricmp) */
int32_t crt_ascii_stricmp(const char *a, const char *b)
{
    int32_t f, l;
    do {
        f = (uint8_t)*a++;
        if ((uint32_t)(f - 'A') <= 25) f += 32;
        l = (uint8_t)*b++;
        if ((uint32_t)(l - 'A') <= 25) l += 32;
    } while (f && f == l);
    return f - l;
}

/* FUN_004f8d18 / YSF_0052ff83 (_stricmp_l): NULL → EINVAL, INT_MAX; the C ctype (lc_handle[CTYPE] 0) → __ascii_stricmp, else per byte
 * _tolower_l */
int32_t crt_stricmp_l(const char *a, const char *b, const crt_localeinfo *loc)
{
    crt_locupd u;
    int32_t r;
    crt_locale_update(&u, loc);
    if (!a || !b) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        crt_locale_update_end(&u);
        return 0x7fffffff;
    }
    if (u.loc.locinfo->lc_handle[CRT_LC_CTYPE]) {
        int32_t f, l;
        do {
            f = crt_tolower_l((uint8_t)*a++, &u.loc);
            l = crt_tolower_l((uint8_t)*b++, &u.loc);
        } while (f && f == l);
        r = f - l;
    } else {
        r = crt_ascii_stricmp(a, b);
    }
    crt_locale_update_end(&u);
    return r;
}

/* FUN_004f8ded / YSF_00530058 (_stricmp): __locale_changed → _stricmp_l(NULL); else __ascii_stricmp with the NULL checks.
 * src/crt.c crt_stricmp = this function's result for valid arguments under "jpn" / "C" (A..Z only fold either way); it
 * skips the NULL → EINVAL / INT_MAX path and the per-byte _tolower_l (its _LocaleUpdate / errno side effects: none for
 * bytes < 0x100) */
int32_t crt_stricmp_x(const char *a, const char *b)
{
    if (*R.locale_changed) return crt_stricmp_l(a, b, 0);
    if (a && b) return crt_ascii_stricmp(a, b);
    *crt_errno() = CRT_EINVAL;
    crt_invalid_parameter();
    return 0x7fffffff;
}

/* FUN_005130f0 (__ascii_strnicmp, hand asm): n 0 → 0; bytes taken while n lasts and neither is NUL, A..Z folded to a..z,
 * stopping at the first difference. The result is the sign only, −1 / 0 / +1 (unsigned bytes; at a NUL the two raw
 * bytes) — not the difference __ascii_stricmp and _strnicmp_l return */
int32_t crt_ascii_strnicmp(const char *a, const char *b, uint32_t n)
{
    uint8_t f, l;
    if (!n) return 0;
    do {
        f = (uint8_t)*a;
        l = (uint8_t)*b;
        if (!f || !l) break;
        a++, b++;
        if (f >= 'A' && f <= 'Z') f += 0x20;
        if (l >= 'A' && l <= 'Z') l += 0x20;
        if (f != l) return f < l ? -1 : 1;
    } while (--n);
    return f == l ? 0 : f < l ? -1 : 1;
}

/* FUN_004fde24 (_strnicmp_l): n 0 → 0 before anything (no _LocaleUpdate); a NULL string or n > INT_MAX → EINVAL, the
 * handler, INT_MAX; the C ctype (lc_handle[LC_CTYPE] 0) → __ascii_strnicmp (±1); else per byte _tolower_l until n runs
 * out, a NUL (folded: a byte _tolower_l maps to 0 ends it too) or a difference → the difference of the folded bytes */
int32_t crt_strnicmp_l(const char *a, const char *b, uint32_t n, const crt_localeinfo *loc)
{
    crt_locupd u;
    int32_t r;
    if (!n) return 0;
    crt_locale_update(&u, loc);
    if (!a || !b || n > 0x7fffffff) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        crt_locale_update_end(&u);
        return 0x7fffffff;
    }
    if (!u.loc.locinfo->lc_handle[CRT_LC_CTYPE]) {
        r = crt_ascii_strnicmp(a, b, n);
    } else {
        int32_t f, l;
        do {
            f = crt_tolower_l((uint8_t)*a++, &u.loc);
            l = crt_tolower_l((uint8_t)*b++, &u.loc);
        } while (--n && f && f == l);
        r = f - l;
    }
    crt_locale_update_end(&u);
    return r;
}

/* FUN_004fdf16 (_strnicmp) — unreached in the corpus (LangCountryEnumProc only): __locale_changed (WinMain's
 * setlocale(LC_ALL, "jpn")) → _strnicmp_l(NULL); else a NULL string or n > INT_MAX → EINVAL, the handler, INT_MAX (n 0
 * included), then __ascii_strnicmp */
int32_t crt_strnicmp_x(const char *a, const char *b, uint32_t n)
{
    if (*R.locale_changed) return crt_strnicmp_l(a, b, n, 0);
    if (!a || !b || n > 0x7fffffff) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return 0x7fffffff;
    }
    return crt_ascii_strnicmp(a, b, n);
}

/* FUN_004fca3e / YSF_005325fe (strtoxl): flags 1 unsigned, 2 negative, 4 overflow, 8 a digit read. Leading isspace (mb_cur_max > 1:
 * _isctype_l), a sign, base 0 → 8 / 10 / 16 by "0" / "0x"; digits / letters by pctype (_DIGIT, _ALPHA = 0x103; letters
 * folded with an ASCII toupper, as signed chars); overflow → ERANGE with ULONG_MAX / LONG_MAX / LONG_MIN; no digit → 0
 * and *end = s */
uint32_t crt_strtoxl(const crt_localeinfo *loc, const char *s, const char **end, int32_t base, int32_t flags)
{
    crt_locupd u;
    crt_locale_update(&u, loc);
    if (end) *end = s;
    if (!s || (base && (base < 2 || base > 36))) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        crt_locale_update_end(&u);
        return 0;
    }
    const crt_locinfo *li = u.loc.locinfo;
    uint32_t v = 0;
    uint8_t c = (uint8_t)*s;
    const char *p = s + 1;
    for (;; p++) {
        int32_t sp;
        if (li->mb_cur_max <= 1) {
            sp = li->pctype[c] & CRT_SPACE;
        } else {
            sp = crt_isctype_l(c, CRT_SPACE, &u.loc);
            li = u.loc.locinfo;
        }
        if (!sp) break;
        c = (uint8_t)*p;
    }
    if (c == '-') {
        flags |= 2;
        c = (uint8_t)*p++;
    } else if (c == '+') {
        c = (uint8_t)*p++;
    }
    if (base) {
        if (base == 16 && c == '0' && (*p == 'x' || *p == 'X')) {
            c = (uint8_t)p[1];
            p += 2;
        }
    } else if (c != '0') {
        base = 10;
    } else if (*p != 'x' && *p != 'X') {
        base = 8;
    } else {
        base = 16;
        c = (uint8_t)p[1];
        p += 2;
    }
    const uint16_t *ct = li->pctype;
    uint32_t maxv = 0xffffffffu / (uint32_t)base;
    for (;;) {
        uint32_t dig;
        if (ct[c] & CRT_DIGIT) {
            dig = (uint32_t)((int8_t)c - '0');
        } else {
            if (!(ct[c] & CRT_ALPHA)) break;
            int32_t k = (int8_t)c;
            if ((uint8_t)(c - 'a') <= 25) k = (int8_t)c - 32;
            dig = (uint32_t)(k - 55);
        }
        if (dig >= (uint32_t)base) break;
        flags |= 8;
        if (v < maxv || (v == maxv && dig <= 0xffffffffu % (uint32_t)base)) {
            v = dig + (uint32_t)base * v;
        } else {
            flags |= 4;
            if (!end) break;
        }
        c = (uint8_t)*p++;
    }
    const char *stop = p - 1;
    if (flags & 8) {
        if ((flags & 4) || (!(flags & 1) && (((flags & 2) && v > 0x80000000u) || (!(flags & 2) && v > 0x7fffffffu)))) {
            *crt_errno() = CRT_ERANGE;
            if (flags & 1) v = 0xffffffffu;
            else v = (flags & 2) ? 0x80000000u : 0x7fffffffu;
        }
    } else {
        if (end) stop = s;
        v = 0;
    }
    if (end) *end = stop;
    if (flags & 2) v = 0u - v;
    crt_locale_update_end(&u);
    return v;
}

/* FUN_004fcc6d / YSF_0053282d (strtol): before any setlocale __initiallocalestructinfo (0x56ce20), after it the thread's locale */
int32_t crt_strtol(const char *s, char **end, int32_t base)
{
    if (*R.locale_changed) return (int32_t)crt_strtoxl(0, s, (const char **)end, base, 0);
    return (int32_t)crt_strtoxl(R.initiallocalestructinfo, s, (const char **)end, base, 0);
}

/* FUN_004f6bab / YSF_0052f0bd (atol) */
int32_t crt_atol(const char *s) { return crt_strtol(s, 0, 10); }

/* the decimal point crt_fltin.c's __strgtold12_l compares with (retail reads it inline: locinfo → lconv → [0][0]) */
char crt_fltin_decpt(const crt_localeinfo *loc) { return loc->locinfo->lconv[0][0]; }

/* FUN_004fbb5d / YSF_00531cff (_atof_l): NULL → EINVAL, the invalid-parameter handler, 0.0; else isspace skipped (the table when
 * mb_cur_max ≤ 1, else _isctype_l: under retail's "jpn" locale mb_cur_max is 2), _fltin2 on the rest (its strlen passed,
 * unused), its dval — the flags ignored (no ERANGE) */
double crt_atof_l(const char *s, const crt_localeinfo *loc)
{
    crt_locupd u;
    crt_locale_update(&u, loc);
    if (s == NULL) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        crt_locale_update_end(&u);
        return 0.0;
    }
    for (;;) {
        const int32_t sp = u.loc.locinfo->mb_cur_max <= 1 ? u.loc.locinfo->pctype[(uint8_t)*s] & CRT_SPACE
                                                           : crt_isctype_l((uint8_t)*s, CRT_SPACE, &u.loc);
        if (!sp) break;
        s++;
    }
    crt_flt flt;
    const double d = crt_fltin2(&flt, s, (int32_t)crt_strlen(s), 0, 0, &u.loc)->dval;
    crt_locale_update_end(&u);
    return d;
}

/* FUN_004fbc08 / YSF_00531daa (atof) */
double crt_atof(const char *s) { return crt_atof_l(s, NULL); }

/* FUN_0050af39 (strncmp): unsigned byte difference at the first mismatch / NUL within n */
int32_t crt_strncmp(const char *a, const char *b, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++) {
        uint8_t x = (uint8_t)a[i], y = (uint8_t)b[i];
        if (!x || x != y) return (int32_t)x - (int32_t)y;
    }
    return 0;
}

/* FUN_0050b000 (strpbrk): a 256-bit set of the control bytes */
char *crt_strpbrk(const char *s, const char *set)
{
    uint32_t bits[8] = { 0 };
    for (; *set; set++) bits[(uint8_t)*set >> 5] |= 1u << ((uint8_t)*set & 31);
    for (; *s; s++)
        if (bits[(uint8_t)*s >> 5] & (1u << ((uint8_t)*s & 31))) return (char *)s;
    return 0;
}
