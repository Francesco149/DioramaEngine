/* strutil.c — see strutil.h. */
#include <stdlib.h>
#include "strutil.h"
#include "mbcs.h"

/* FUN_004c35b0 */
int str_hexdigit(uint32_t c)
{
    uint32_t d = (c - '0') & 0xff;
    return d <= 0x36 ? str_hexval(d) : -1;
}

/* FUN_004c3560: ASCII letters fold to lower case; an empty prefix matches */
int str_prefix_nocase(const char *s, const char *prefix)
{
    int p = (signed char)*prefix++;
    if (!p) return 0;
    for (;;) {
        int c = (signed char)*s++;
        if (!c) return -1;
        if ((unsigned)(p - 'A') <= 25) p += 32;
        if ((unsigned)(c - 'A') <= 25) c += 32;
        if (p != c) return 1;
        p = (signed char)*prefix++;
        if (!p) return 0;
    }
}

/* FUN_004c35d0 */
int str_skip_blanks(const char **p)
{
    const char *s = *p;
    int n = 0;
    while (*s == ' ' || *s == '\t') s++, n++;
    *p = s;
    return n;
}

/* the next character: a lead byte with a non-NUL trail reads both; NUL stays put */
static uint32_t getc_mb(const uint8_t **p)
{
    const uint8_t *s = *p;
    uint32_t c = *s;
    if (c) {
        s++;
        if (str_sjis_lead((uint8_t)c) && *s) c = c << 8 | *s++;
    }
    *p = s;
    return c;
}
static int blank(uint32_t c) { return c == ' ' || c == 0x8140 || c == '\t'; }   /* 0x8140: the SJIS full-width space */

/* FUN_004c37a0: up to n integers, `sep`-separated and ended by `term`, after an optional `prefix`
 * character (0: none). A token (str_numchar, at most 39 kept) is decimal, 0x… hex, 0b… binary, or —
 * with a '.' — a 16.16 fixed-point number (atof, through a float, × 65536, truncated); a sign may
 * precede it, blanks surround it, an empty token stores nothing. Returns how many were stored, −1
 * on a wrong prefix or an unexpected character. Retail zero-fills the unstored tail with a stride of
 * 2 (out[count], out[count + 2], …): with n = 2 and nothing parsed, out[1] keeps what it held. */
int str_parse_ints(const char *str, int32_t *out, uint32_t n, uint32_t prefix, uint32_t term, uint32_t sep)
{
    const uint8_t *s = (const uint8_t *)str;
    if (prefix && getc_mb(&s) != prefix) return -1;
    int32_t count = 0;
    uint32_t fields = 0;
    if (n) for (;;) {
        uint32_t c = getc_mb(&s);
        while (blank(c)) c = getc_mb(&s);
        int sign = 1;
        if (c == '+') c = getc_mb(&s);
        else if (c == '-') { sign = -1; c = getc_mb(&s); }
        while (blank(c)) c = getc_mb(&s);
        uint8_t tok[40];
        int len = 0;
        while (c <= 0xff && str_numchar(c)) {
            if (len < 39) tok[len++] = (uint8_t)c;
            c = getc_mb(&s);
        }
        tok[len] = 0;
        int32_t v = 0;
        if (len > 0) {
            const uint8_t *t = tok;
            uint32_t c0 = getc_mb(&t);
            if (mbcs_chr(tok, '.')) {
                /* PORT-DEBT(crt-atof, simplified, 0x4fbc08): the linked CRT's atof, not VC9's (differs only where the two
                 * round a decimal differently; tokens are short) */
                float f = atof((const char *)tok);
                v = (int32_t)(f * 65536.0);
            } else if (c0 == '0') {
                uint32_t c1 = getc_mb(&t);
                if (c1 == 'x' || c1 == 'X') {
                    for (;;) {
                        uint32_t d = (getc_mb(&t) - '0') & 0xff;
                        if (d > 0x36 || str_hexval(d) < 0) break;
                        v = (int32_t)((uint32_t)v << 4) + str_hexval(d);
                    }
                } else if (c1 == 'b' || c1 == 'B') {
                    for (;;) {
                        uint32_t d = getc_mb(&t);
                        if (d == '0') v = (int32_t)((uint32_t)v * 2);
                        else if (d == '1') v = (int32_t)((uint32_t)v * 2 + 1);
                        else break;
                    }
                }
            } else {
                while (c0 >= '0' && c0 <= '9') {
                    v = (int32_t)(c0 + (uint32_t)v * 10 - '0');
                    c0 = getc_mb(&t);
                }
            }
            if (sign == -1) v = (int32_t)(0u - (uint32_t)v);
        }
        while (blank(c)) c = getc_mb(&s);
        if (c == term) {
            if (len > 0 && count < (int32_t)n) out[count++] = v;
            break;
        }
        if (c != sep) return -1;
        if (len > 0 && count < (int32_t)n) out[count++] = v;
        if (++fields >= n) break;
    }
    for (int32_t i = count; i < (int32_t)n; i += 2) out[i] = 0;
    return count;
}
