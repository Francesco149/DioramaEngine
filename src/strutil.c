/* strutil.c — see strutil.h. */
#include <stdlib.h>
#include <string.h>
#include "strutil.h"
#include <stdio.h>
#include "mbcs.h"

double (*g_str_atof)(const char *s) = atof;

/* FUN_004c35b0 / YSF_005084c0 */
int str_hexdigit(uint32_t c)
{
    uint32_t d = (c - '0') & 0xff;
    return d <= 0x36 ? str_hexval(d) : -1;
}

/* FUN_004c3560 / YSF_00508470: ASCII letters fold to lower case; an empty prefix matches */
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

/* FUN_004c37a0 / YSF_005084e0: up to n integers, `sep`-separated and ended by `term`, after an optional `prefix`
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
                float f = (float)g_str_atof((const char *)tok);   /* 0x4fbc08 (st0 → fstp dword) */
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

static str_substs s_str_substs;
str_substs *g_str_substs = &s_str_substs;
#ifdef DE_GAME_YSF
static uint8_t s_subst_on;
const uint8_t *g_str_substs_on = &s_subst_on;
#endif

/* FUN_00446f50 / YSF_0042c400: the first substitution whose source is a prefix of `s` (`n` bytes left), or NULL */
const str_subst *str_subst_find(const char *s, int32_t n)
{
    for (int32_t i = 0; i < g_str_substs->n; i++) {
        const str_subst *r = &g_str_substs->rec[i];
        if (r->from_len <= n && r->from_len >= 0 && !memcmp(r->from, s, (size_t)r->from_len)) return r;
    }
    return NULL;
}

/* FUN_00447270 / YSF_0042cab0: rewrite `s` in place through the substitutions — at each SJIS lead byte the first
 * matching source becomes its replacement (else the two bytes stay), other bytes stay; the output
 * takes at most `cap` − 1 bytes (cap 0: Ys VI leaves `s`, Felghana empties it): a piece that does not fit is dropped, later smaller ones still go in.
 * 0 when the table is not loaded (s untouched). */
int str_subst_apply(char *s, uint32_t cap)
{
#ifdef DE_GAME_YSF
    if (!*g_str_substs_on) return 0;
#else
    if (!g_str_substs->on) return 0;
    if (!cap) return 1;                                               /* 0x4472a2; Felghana's copy has no such test */
#endif
    uint32_t len = (uint32_t)strlen(s), left = len;
    char *copy = malloc(len + 1), *o = s;
    const uint8_t *p = (const uint8_t *)copy;
    memcpy(copy, s, len + 1);
    memset(s, 0, len + 1);
    while (left) {
        if (!str_sjis_lead(*p)) {
            if (cap > 1) { *o++ = (char)*p; cap--; }
            p++;
            left--;
            continue;
        }
        const str_subst *r = str_subst_find((const char *)p, (int32_t)left);
        if (r) {
            if (cap > (uint32_t)r->to_len) {
                memcpy(o, r->to, (size_t)r->to_len);
                o += r->to_len;
                cap -= (uint32_t)r->to_len;
            }
            p += r->from_len;
            left -= (uint32_t)r->from_len;
            continue;
        }
        if (cap > 2) { o[0] = (char)p[0]; o[1] = (char)p[1]; o += 2; cap -= 2; }
        p += 2;
        /* PORT-DEBT(subst-lone-lead, simplified, 0x447270): a lead byte last in the string makes retail
         * step past the terminator (left wraps) and read on up its stack; the port stops there */
        if (left < 2) break;
        left -= 2;
    }
    *o = 0;
    free(copy);
    return 1;
}

/* FUN_004c3de0: with an extension — from the last '.' (_mbsrchr; none: the end) the path ends in ext, a '.' put first
 * unless ext starts with one */
void path_set_ext(char *path, const char *ext)
{
    if (!ext) return;
    char *p = (char *)mbcs_rchr((unsigned char *)path, '.');
    if (!p) p = path + strlen(path);
    if (*ext != '.') *p++ = '.';
    while ((*p++ = *ext++)) {}
}

/* FUN_004c3c90 / YSF_00508960: buf ← sprintf(buf, fmt) (the name itself the format); with `prefix`: inserted after the last '\\' (_mbsrchr;
 * none: nothing); with `ext`: inserted before the last '.' (none: appended) */
uint32_t path_compose(char *buf, const char *fmt, const char *ext, const char *prefix)
{
    char tail[260];
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-security"
    uint32_t r = (uint32_t)sprintf(buf, fmt);
#pragma GCC diagnostic pop
    if (prefix) {
        char *s = (char *)mbcs_rchr((unsigned char *)buf, '\\');
        if (s) {
            strcpy(tail, s + 1);
            strcpy(s + 1, prefix);
            strcat(s + 1, tail);
            r = (uint32_t)strlen(tail) + 1;
        }
    }
    if (ext) {
        char *d = (char *)mbcs_rchr((unsigned char *)buf, '.');
        if (d) {
            strcpy(tail, d);
            strcpy(d, ext);
            strcat(d, tail);
            r = (uint32_t)(uintptr_t)d;
        } else {
            strcat(buf, ext);
            r = (uint32_t)strlen(ext) + 1;
        }
    }
    return r;
}
