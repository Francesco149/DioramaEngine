/* crt_mem.c — the mem / str primitives retail's code and the CRT reach (see crt_core.h): results exactly retail's
 * (return values, the *_s error paths with errno + _invalid_parameter); the SSE2 / dword fast paths of memcpy / memset
 * (__VEC_memcpy 0x50188f, _fastcopy_I 0x501808, __VEC_memzero 0x502673, _fastzero_I 0x50261c, chosen by
 * __sse2_available 0x5e7940 and the operands' alignment) only change how the same bytes get written: folded into the
 * plain loops (the compiler's own memcpy / memset are fine bodies for them). */
#include "crt_core.h"

/* FUN_004f6600 / YSF_00537c10 (memcpy: VC9's memcpy.asm is memmove — it copies backwards when dst overlaps the source's tail) +
 * FUN_0050188f (__VEC_memcpy) / FUN_00501808 (_fastcopy_I): its SSE2 path for ≥ 256 bytes with equal 16-alignment */
void *crt_memcpy(void *d, const void *s, uint32_t n)
{
    return __builtin_memmove(d, s, n);
}

/* FUN_004f6a50 / YSF_00537b90 (memset) + FUN_00502673 (__VEC_memzero) / FUN_0050261c (_fastzero_I): its SSE2 path for c == 0, ≥ 128 */
void *crt_memset(void *d, int32_t c, uint32_t n)
{
    return __builtin_memset(d, c, n);
}

/* FUN_005096bd / YSF_0053982f (memcmp: the unrolled jump-table version): −1 / 0 / +1 by the first differing byte (unsigned) — not the
 * difference of the bytes */
int32_t crt_memcmp(const void *a, const void *b, uint32_t n)
{
    const uint8_t *x = a, *y = b;
    for (uint32_t i = 0; i < n; i++)
        if (x[i] != y[i]) return x[i] > y[i] ? 1 : -1;
    return 0;
}

/* FUN_004fdfc0 / YSF_00533750 (strlen) */
uint32_t crt_strlen(const char *s)
{
    const char *p = s;
    while (*p) p++;
    return (uint32_t)(p - s);
}

/* FUN_004fe4c0 / YSF_00533df0 (strcmp): −1 / 0 / +1 (sbb / shl / add: unsigned bytes) */
int32_t crt_strcmp(const char *a, const char *b)
{
    for (;; a++, b++) {
        uint8_t x = (uint8_t)*a, y = (uint8_t)*b;
        if (x != y) return x < y ? -1 : 1;
        if (!x) return 0;
    }
}

/* FUN_004fb9b0 / YSF_00531b80 (strchr): c's low byte; c == 0 finds the terminator */
char *crt_strchr(const char *s, int32_t c)
{
    const char ch = (char)c;
    for (;; s++) {
        if (*s == ch) return (char *)s;
        if (!*s) return NULL;
    }
}

/* FUN_004fa970 / YSF_00531620 (strrchr): the last c (the terminator for c == 0) */
char *crt_strrchr(const char *s, int32_t c)
{
    const char ch = (char)c, *last = NULL;
    for (;; s++) {
        if (*s == ch) last = s;
        if (!*s) return (char *)last;
    }
}

/* FUN_00507860 / YSF_00538f20 (strcspn): a 256-bit set of the control bytes */
uint32_t crt_strcspn(const char *s, const char *set)
{
    uint32_t bits[8] = { 0 };
    for (; *set; set++) bits[(uint8_t)*set >> 5] |= 1u << ((uint8_t)*set & 31);
    uint32_t n = 0;
    for (; s[n]; n++)
        if (bits[(uint8_t)s[n] >> 5] & (1u << ((uint8_t)s[n] & 31))) break;
    return n;
}

static int32_t s_fail(int32_t e)
{
    *crt_errno() = e;
    crt_invalid_parameter();
    return e;
}

/* FUN_00504275 / YSF_0053901b (strcpy_s): NULL / 0 → EINVAL (a NULL source empties d); too small → d emptied, ERANGE */
int32_t crt_strcpy_s(char *d, uint32_t n, const char *s)
{
    if (!d || !n) return s_fail(CRT_EINVAL);
    if (!s) {
        *d = 0;
        return s_fail(CRT_EINVAL);
    }
    char *p = d;
    uint32_t left = n;
    while ((*p++ = *s++) && --left) {}
    if (!left) {
        *d = 0;
        return s_fail(CRT_ERANGE);
    }
    return 0;
}

/* FUN_005077dd / YSF_00538ea3 (strcat_s): an unterminated d / NULL source → d emptied, EINVAL; too small → d emptied, ERANGE */
int32_t crt_strcat_s(char *d, uint32_t n, const char *s)
{
    if (!d || !n) return s_fail(CRT_EINVAL);
    if (s) {
        char *p = d;
        uint32_t left = n;
        while (left && *p) {
            p++;
            left--;
        }
        if (left) {
            while ((*p++ = *s++) && --left) {}
            if (!left) {
                *d = 0;
                return s_fail(CRT_ERANGE);
            }
            return 0;
        }
    }
    *d = 0;
    return s_fail(CRT_EINVAL);
}

/* FUN_005078a6 / YSF_00538f66 (strncpy_s): cnt == _TRUNCATE (−1) truncates (STRUNCATE 80, d[n − 1] = 0); otherwise at most cnt bytes,
 * terminated; d too small → d emptied, ERANGE */
int32_t crt_strncpy_s(char *d, uint32_t n, const char *s, uint32_t cnt)
{
    if (cnt) {
        if (!d) return s_fail(CRT_EINVAL);
    } else if (!d) {
        if (!n) return 0;
        return s_fail(CRT_EINVAL);
    }
    if (!n) return s_fail(CRT_EINVAL);
    if (!cnt) {
        *d = 0;
        return 0;
    }
    if (!s) {
        *d = 0;
        return s_fail(CRT_EINVAL);
    }
    char *p = d;
    uint32_t left = n;
    if (cnt == 0xffffffffu) {
        while ((*p++ = *s++) && --left) {}
    } else {
        while ((*p++ = *s++) && --left && --cnt) {}
        if (!cnt) *p = 0;
    }
    if (left) return 0;
    if (cnt != 0xffffffffu) {
        *d = 0;
        return s_fail(CRT_ERANGE);
    }
    d[n - 1] = 0;
    return CRT_STRUNCATE;
}

/* FUN_004f720d / YSF_0053037b (memcpy_s): n == 0 → 0; a NULL source or dn < n → d zeroed (dn bytes) first; EINVAL / ERANGE */
int32_t crt_memcpy_s(void *d, uint32_t dn, const void *s, uint32_t n)
{
    if (!n) return 0;
    if (!d) return s_fail(CRT_EINVAL);
    if (s && dn >= n) {
        crt_memcpy(d, s, n);
        return 0;
    }
    crt_memset(d, 0, dn);
    if (!s) return s_fail(CRT_EINVAL);
    if (dn < n) return s_fail(CRT_ERANGE);
    return CRT_EINVAL;   /* unreachable (retail's own dead branch) */
}

/* FUN_004fb1ed / YSF_0053164d (`eh vector constructor iterator`, stdcall): ctor on each of n elements, front to back.
 * PORT-DEBT(crt-seh-vec, simplified, 0x4fb264): the __finally — a ctor that throws makes retail destroy the built ones (__ArrayUnwind 0x4fb264);
 * the corpus never throws there) */
void crt_vec_ctor(uint8_t *p, uint32_t size, int32_t n, crt_member_fn ctor, crt_member_fn dtor)
{
    for (int32_t i = 0; i < n; i++) {
        ctor(p);
        p += size;
    }
}

/* FUN_004fb2c2 / YSF_00531710 (`eh vector destructor iterator`, stdcall): dtor on each element, back to front (the same debt:
 * the unwind of the rest on a throwing dtor) */
void crt_vec_dtor(uint8_t *p, uint32_t size, int32_t n, crt_member_fn dtor)
{
    p += size * (uint32_t)n;
    while (--n >= 0) {
        p -= size;
        dtor(p);
    }
}
