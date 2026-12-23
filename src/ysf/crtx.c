/* crtx.c — the C runtime functions Felghana's exe calls and Ys VI's port does not have (libcmt, VC9): crtx.h. The three
 * transcendentals: crtm_ysf.inc, in crtm.c beside their kin. */
#include <string.h>
#include "ysf/crtx.h"
#include "crt_core.h"
#include "crt_locale.h"
static const uint32_t s_vt;
/* rows on ports of Ys VI's files: YSF_00532c61 _strnicmp (crt_mbcs.c crt_strnicmp_x), YSF_0052f0d3 _atoi (strtol, base 10: crt_atol),
 * YSF_00545730 __CIpow (crtm.c crt_ci_pow); the decoder's jumps into stdio YSF_00529d60 fread, YSF_00529d90 fclose, YSF_00529da0 ftell */
ycrtx_refs g_ycrtx = { &s_vt };

/* YSF_00533680 */
char *ycrt_strstr(const char *s, const char *sub)
{
    if (!*sub) return (char *)s;
    for (; *s; s++) {
        uint32_t i = 0;
        while (sub[i] && s[i] == sub[i]) i++;
        if (!sub[i]) return (char *)s;
    }
    return 0;
}

static int32_t inval(int32_t e) { *crt_errno() = e; crt_invalid_parameter(); return e; }

static void upr_c(char *s) { for (; *s; s++) if (*s >= 'a' && *s <= 'z') *s -= 32; }
/* YSF_00532cdf: _strupr_s_l(s, −1, NULL) */
static void upr_l(char *s)
{
    if (!s) { inval(22); return; }
    crt_locupd u;
    crt_locale_update(&u, 0);
    const crt_localeinfo *l = &u.loc;
    const uint32_t lc = *(const uint32_t *)((const uint8_t *)l->locinfo + 0x14), cp = *(const uint32_t *)((const uint8_t *)l->locinfo + 4);
    if (!lc) upr_c(s);
    else {
        const int32_t n = crt_crtLCMapStringA(l, lc, LCMAP_UPPERCASE, s, -1, 0, 0, cp, 1);
        if (!n) *crt_errno() = 42;
        else {
            char near_[0x400];
            char *t = (uint32_t)n + 8u > 0x400u ? crt_malloc((uint32_t)n + 8u) : near_;   /* _malloca */
            if (!t) *crt_errno() = 12;
            else {
                if (crt_crtLCMapStringA(l, lc, LCMAP_UPPERCASE, s, -1, t, n, cp, 1)) crt_strcpy_s(s, 0xffffffffu, t);
                else *crt_errno() = 42;
                if (t != near_) crt_free(t);
            }
        }
    }
    crt_locale_update_end(&u);
}
/* YSF_00532e92 */
char *ycrt_strupr(char *s)
{
    if (*g_crtloc.locale_changed) upr_l(s);
    else if (!s) { inval(22); return 0; }
    else upr_c(s);
    return s;
}

/* YSF_0052f0de → 0x52f0f4 _strtoi64(s, NULL, 10): blanks, a sign, decimal digits; past the range: the limit and ERANGE */
int64_t ycrt_atoi64(const char *s)
{
    if (!s) { inval(22); return 0; }
    while (*s == ' ' || (*s >= 9 && *s <= 13)) s++;
    const int neg = *s == '-';
    if (*s == '-' || *s == '+') s++;
    uint64_t v = 0; int over = 0;
    for (; *s >= '0' && *s <= '9'; s++) {
        const uint32_t d = (uint32_t)(*s - '0');
        if (v > (0xffffffffffffffffull - d) / 10u) over = 1;
        else v = v * 10u + d;
    }
    if (over || v > 0x7fffffffffffffffull + (uint64_t)neg) {
        *crt_errno() = 34;
        return neg ? (int64_t)0x8000000000000000ull : 0x7fffffffffffffffll;
    }
    return neg ? (int64_t)(0u - v) : (int64_t)v;
}

/* YSF_005315b5 */
int32_t ycrt_memmove_s(void *d, uint32_t dn, const void *s, uint32_t n)
{
    if (!n) return 0;
    if (!d || !s) return inval(22);
    if (dn < n) return inval(34);
    memmove(d, s, n);
    return 0;
}

/* YSF_00531493 */
yexception *ycrt_exc_init(yexception *e) { e->what = 0; e->own = 0; e->vt = g_ycrtx.exc_vt; return e; }
static char *dup(const char *s)
{
    const uint32_t n = (uint32_t)strlen(s) + 1u;
    char *p = crt_malloc(n);
    if (p) crt_strcpy_s(p, n, s);
    return p;
}
/* YSF_005314a4 */
yexception *ycrt_exc_msg(yexception *e, const char *const *msg)
{
    e->vt = g_ycrtx.exc_vt;
    e->what = *msg ? dup(*msg) : 0;
    e->own = 1;
    return e;
}
/* YSF_00531514 */
yexception *ycrt_exc_copy(yexception *e, const yexception *o)
{
    e->vt = g_ycrtx.exc_vt;
    e->own = o->own;
    e->what = !o->own ? o->what : o->what ? dup(o->what) : 0;
    return e;
}
/* YSF_00531571 */
void ycrt_exc_free(yexception *e)
{
    e->vt = g_ycrtx.exc_vt;
    if (e->own) crt_free(e->what);
}
