/* crt_mbcs.c — VC9 libcmt's multibyte code page (mbctype.c: _setmbcp, __initmbctable, setSBUpLow, getSystemCP) and the
 * mbcs functions retail calls (_mbschr, _mbsrchr, _ismbblead), see crt_locale.h.  Only __initmbctable (from _setargv /
 * _setenvp / _wincmdln at startup: _setmbcp(_MB_CP_ANSI −3) = GetACP()) ever sets the code page; setlocale never
 * touches it. On a 1252 box: GetCPInfo path, MaxCharSize 1 → ismbcodepage 0, _mbctype only _SBUP / _SBLOW → _mbschr /
 * _mbsrchr = strchr / strrchr, _ismbblead 0. On a 932 box: the table path (__rgcode_page_info[0]) → lead 81-9F E0-FC. */
#include "crt_locale.h"

#define C g_crtloc_calls
#define R g_crtloc
#define V(p) ((LONG volatile *)(p))

/* FUN_005037e4 (CPtoLCID, EAX cp) */
uint32_t crt_cp_to_lcid(uint32_t cp)
{
    switch (cp) {
    case 932: return 0x411;
    case 936: return 0x804;
    case 949: return 0x412;
    case 950: return 0x404;
    default: return 0;
    }
}

/* FUN_00503813 (setSBCS, EAX m): no code page; ctype / case map from __initialmbcinfo */
void crt_set_sbcs(crt_mbcinfo *m)
{
    crt_memset(m->mbctype, 0, 0x101);
    m->mbcodepage = 0;
    m->ismbcodepage = 0;
    m->mblcid = 0;
    for (int i = 0; i < 6; i++) m->mbulinfo[i] = 0;
    for (int i = 0; i < 257; i++) m->mbctype[i] = R.initialmbcinfo->mbctype[i];
    for (int i = 0; i < 256; i++) m->mbcasemap[i] = R.initialmbcinfo->mbcasemap[i];
}

/* FUN_00503877 (setSBUpLow, ESI m): the single-byte case bits / map — GetStringTypeA CT_CTYPE1 and LCMapStringA
 * lower / upper of bytes 0..255 (lead bytes and 0 as ' ') in mbcodepage / mblcid; no CPINFO: ASCII only */
void crt_set_sb_up_low(crt_mbcinfo *m)
{
    CPINFO ci;
    WORD ct[256];
    uint8_t lower[256], upper[256];
    char s[256];
    if (C.sul_cpinfo(m->mbcodepage, &ci)) {
        for (int i = 0; i < 256; i++) s[i] = (char)i;
        s[0] = ' ';
        if (ci.LeadByte[0])
            for (const BYTE *p = &ci.LeadByte[0]; p[0]; p += 2)
                if (p[0] <= p[1]) crt_memset(&s[p[0]], ' ', (uint32_t)(p[1] - p[0] + 1));
        crt_crtGetStringTypeA(0, CT_CTYPE1, s, 0x100, ct, m->mbcodepage, m->mblcid, 0);
        crt_crtLCMapStringA(0, m->mblcid, LCMAP_LOWERCASE, s, 0x100, lower, 0x100, m->mbcodepage, 0);
        crt_crtLCMapStringA(0, m->mblcid, LCMAP_UPPERCASE, s, 0x100, upper, 0x100, m->mbcodepage, 0);
        for (int i = 0; i < 256; i++) {
            if (ct[i] & C1_UPPER) {
                m->mbctype[i + 1] |= 0x10;
                m->mbcasemap[i] = lower[i];
            } else if (ct[i] & C1_LOWER) {
                m->mbctype[i + 1] |= 0x20;
                m->mbcasemap[i] = upper[i];
            } else {
                m->mbcasemap[i] = 0;
            }
        }
        return;
    }
    for (uint32_t i = 0; i < 256; i++) {
        if (i - 'A' <= 25) {
            m->mbctype[i + 1] |= 0x10;
            m->mbcasemap[i] = (uint8_t)(i + 32);
        } else if (i - 'a' <= 25) {
            m->mbctype[i + 1] |= 0x20;
            m->mbcasemap[i] = (uint8_t)(i - 32);
        } else {
            m->mbcasemap[i] = 0;
        }
    }
}

/* FUN_00503a0a (___updatetmbcinfo): the thread's mbcinfo, pointed at __ptmbcinfo unless the thread owns its locale (retail
 * tests the ptd's locinfo there, not its mbcinfo); NULL = _amsg_exit(32) */
crt_mbcinfo *crt_updatetmbcinfo(void)
{
    uint8_t *ptd = crt_getptd();
    crt_mbcinfo *m;
    if (((uint32_t)*R.globallocalestatus & PTD32(ptd, PTD_OWNLOCALE)) && PTD32(ptd, PTD_LOCINFO)) {
        m = (crt_mbcinfo *)CRT_P(PTD32(ptd, PTD_MBCINFO));
    } else {
        crt_lock(CRT_MB_CP_LOCK);
        m = (crt_mbcinfo *)CRT_P(PTD32(ptd, PTD_MBCINFO));
        if (m != *R.ptmbcinfo) {
            if (m && C.um_dec(V(&m->refcount)) == 0 && m != R.initialmbcinfo) crt_free(m);
            PTD32(ptd, PTD_MBCINFO) = CRT_A(*R.ptmbcinfo);
            m = *R.ptmbcinfo;
            C.um_inc(V(&m->refcount));
        }
        crt_unlock(CRT_MB_CP_LOCK);
    }
    if (!m) crt_amsg_exit(32);
    return m;
}

/* FUN_00503aae (getSystemCP, ESI cp): −2 OEM, −3 ANSI, −4 the locale's code page (fSystemSet = 1 for those), else cp */
uint32_t crt_get_system_cp(int32_t cp)
{
    crt_locupd u;
    uint32_t r;
    crt_locale_update(&u, 0);
    *R.fsystemset = 0;
    switch (cp) {
    case -2: *R.fsystemset = 1; r = C.gs_oemcp(); break;
    case -3: *R.fsystemset = 1; r = C.gs_acp(); break;
    case -4: r = u.loc.locinfo->lc_codepage; *R.fsystemset = 1; break;
    default: r = (uint32_t)cp; break;
    }
    crt_locale_update_end(&u);
    return r;
}

/* FUN_00503b2a (__setmbcp_nolock): the five DBCS code pages from __rgcode_page_info, any other valid one from GetCPInfo
 * (lead ranges → _M1, 1..254 → _M2 when MaxCharSize > 1), 0 / an unknown system one → SBCS; −1 invalid */
int32_t crt_setmbcp_nolock(int32_t cpin, crt_mbcinfo *m)
{
    uint32_t cp = crt_get_system_cp(cpin);
    CPINFO ci;
    if (cp) {
        for (int e = 0; e < 5; e++) {
            const crt_cpinfo_rg *t = &R.rgcode_page_info[e];
            if ((uint32_t)t->code_page != cp) continue;
            crt_memset(m->mbctype, 0, 0x101);
            for (int k = 0; k < 4; k++)
                for (const uint8_t *r = t->rgrange[k]; r[0] && r[1]; r += 2)
                    for (uint32_t c = r[0]; c <= r[1]; c++) m->mbctype[c + 1] |= R.rgctypeflag[k];
            m->mbcodepage = cp;
            m->ismbcodepage = 1;
            m->mblcid = crt_cp_to_lcid(cp);
            for (int i = 0; i < 6; i++) m->mbulinfo[i] = t->mbulinfo[i];
            crt_set_sb_up_low(m);
            return 0;
        }
        if (cp == 65000 || cp == 65001 || !C.sm_valid((uint16_t)cp)) return -1;
        if (C.sm_cpinfo(cp, &ci)) {
            crt_memset(m->mbctype, 0, 0x101);
            m->mbcodepage = cp;
            m->mblcid = 0;
            if (ci.MaxCharSize <= 1) {
                m->ismbcodepage = 0;
            } else {
                if (ci.LeadByte[0])
                    for (const BYTE *p = &ci.LeadByte[1]; *p; p += 2) {
                        for (uint32_t c = p[-1]; c <= *p; c++) m->mbctype[c + 1] |= 4;
                        if (!p[1]) break;
                    }
                for (int c = 1; c <= 254; c++) m->mbctype[c + 1] |= 8;
                m->mblcid = crt_cp_to_lcid(m->mbcodepage);
                m->ismbcodepage = 1;
            }
            for (int i = 0; i < 6; i++) m->mbulinfo[i] = 0;
            crt_set_sb_up_low(m);
            return 0;
        }
        if (!*R.fsystemset) return -1;
    }
    crt_set_sbcs(m);
    return 0;
}

/* FUN_00503d4d / YSF_00536d59 (_setmbcp): a malloc_crt(0x220) copy of the thread's mbcinfo set to the code page; installed for the
 * thread and (not _PER_TLOC, __globallocalestatus bit 0 clear) globally with the legacy _mbctype / _mbcasemap copies */
int32_t crt_setmbcp(int32_t cpin)
{
    int32_t r = -1;
    uint8_t *ptd = crt_getptd();
    crt_updatetmbcinfo();
    crt_mbcinfo *cur = (crt_mbcinfo *)CRT_P(PTD32(ptd, PTD_MBCINFO));
    uint32_t cp = crt_get_system_cp(cpin);
    if (cp == cur->mbcodepage) return 0;
    crt_mbcinfo *m = crt_malloc_crt(0x220);
    if (!m) return r;
    crt_memcpy(m, (void *)CRT_P(PTD32(ptd, PTD_MBCINFO)), 0x220);
    m->refcount = 0;
    r = crt_setmbcp_nolock((int32_t)cp, m);
    if (r) {
        if (r == -1) {
            if (m != R.initialmbcinfo) crt_free(m);
            *crt_errno() = CRT_EINVAL;
        }
        return r;
    }
    crt_mbcinfo *old = (crt_mbcinfo *)CRT_P(PTD32(ptd, PTD_MBCINFO));
    if (C.sp_dec1(V(&old->refcount)) == 0 && old != R.initialmbcinfo) crt_free(old);
    PTD32(ptd, PTD_MBCINFO) = CRT_A(m);
    C.sp_inc(V(&m->refcount));
    if (!(PTD32(ptd, PTD_OWNLOCALE) & 2) && !(*R.globallocalestatus & 1)) {
        crt_lock(CRT_MB_CP_LOCK);
        *R.mbcodepage = m->mbcodepage;
        *R.ismbcodepage = m->ismbcodepage;
        *R.mblcid = m->mblcid;
        for (int i = 0; i < 5; i++) R.mbulinfo[i] = m->mbulinfo[i];
        for (int i = 0; i < 257; i++) R.mbctype[i] = m->mbctype[i];
        for (int i = 0; i < 256; i++) R.mbcasemap[i] = m->mbcasemap[i];
        if (C.sp_dec2(V(&(*R.ptmbcinfo)->refcount)) == 0 && *R.ptmbcinfo != R.initialmbcinfo) crt_free(*R.ptmbcinfo);
        *R.ptmbcinfo = m;
        C.sp_inc(V(&m->refcount));
        crt_unlock(CRT_MB_CP_LOCK);
    }
    return r;
}

/* FUN_00503ee7 / YSF_00536ef3 (__initmbctable): once, _setmbcp(_MB_CP_ANSI) */
int32_t crt_initmbctable(void)
{
    if (!*g_crt.mbctype_initialized) {
        crt_setmbcp(-3);
        *g_crt.mbctype_initialized = 1;
    }
    return 0;
}

/* FUN_004f7067 / YSF_0052fb56 (_mbschr_l): SBCS → strchr; DBCS: a lead byte pairs with its trail (c compared as lead << 8 | trail), a
 * lead before NUL ends the search (NULL); c = 0 finds the terminator */
unsigned char *crt_mbschr_l(const unsigned char *s, uint32_t c, const crt_localeinfo *loc)
{
    crt_locupd u;
    unsigned char *r = 0;
    crt_locale_update(&u, loc);
    if (!s) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        crt_locale_update_end(&u);
        return 0;
    }
    if (!u.loc.mbcinfo->ismbcodepage) {
        r = (unsigned char *)crt_strchr((const char *)s, (int32_t)c);
        crt_locale_update_end(&u);
        return r;
    }
    const unsigned char *p = s;
    for (;;) {
        uint32_t b = *p;
        if (!b) break;
        if (u.loc.mbcinfo->mbctype[b + 1] & 4) {
            if (!*++p) goto none;
            if (c == (*p | (b << 8))) {
                r = (unsigned char *)(p - 1);
                goto out;
            }
        } else if (c == *p) {
            break;
        }
        p++;
    }
    if (c == *p) {
        r = (unsigned char *)p;
        goto out;
    }
none:
    crt_locale_update_end(&u);
    return 0;
out:
    crt_locale_update_end(&u);
    return r;
}

/* FUN_004f7123 / YSF_0052fc12 (_mbschr) */
unsigned char *crt_mbschr(const unsigned char *s, uint32_t c) { return crt_mbschr_l(s, c, 0); }

/* FUN_004f713a / YSF_0052fc29 (_mbsrchr_l): SBCS → strrchr; DBCS: the last match (pairs as above); a lead before NUL: the NUL itself
 * when nothing matched yet (c = 0 likewise matches the terminator) */
unsigned char *crt_mbsrchr_l(const unsigned char *s, uint32_t c, const crt_localeinfo *loc)
{
    crt_locupd u;
    unsigned char *r = 0;
    crt_locale_update(&u, loc);
    if (!s) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        crt_locale_update_end(&u);
        return 0;
    }
    if (!u.loc.mbcinfo->ismbcodepage) {
        r = (unsigned char *)crt_strrchr((const char *)s, (int32_t)c);
        crt_locale_update_end(&u);
        return r;
    }
    const unsigned char *p = s;
    uint32_t b;
    do {
        b = *p;
        uint32_t lead = *p;
        int hit;
        if (u.loc.mbcinfo->mbctype[lead + 1] & 4) {
            b = *++p;
            if (*p) {
                if (c == (b | (lead << 8))) r = (unsigned char *)(p - 1);
                p++;
                continue;
            }
            hit = r == 0;
        } else {
            hit = c == lead;
        }
        if (hit) r = (unsigned char *)p;
        p++;
    } while (b);
    crt_locale_update_end(&u);
    return r;
}

/* FUN_004f71f6 / YSF_0052fce5 (_mbsrchr) */
unsigned char *crt_mbsrchr(const unsigned char *s, uint32_t c) { return crt_mbsrchr_l(s, c, 0); }

/* FUN_0051fe01 (x_ismbbtype_l): kmask on _mbctype[c + 1], or cmask on the locale's pctype[c] (low byte of c) */
int32_t crt_x_ismbbtype_l(const crt_localeinfo *loc, uint32_t c, int32_t cmask, int32_t kmask)
{
    crt_locupd u;
    int32_t r;
    crt_locale_update(&u, loc);
    uint8_t b = (uint8_t)c;
    if ((uint8_t)kmask & u.loc.mbcinfo->mbctype[b + 1]) r = 1;
    else r = (cmask ? (uint16_t)(cmask & u.loc.locinfo->pctype[b]) : 0) != 0;
    crt_locale_update_end(&u);
    return r;
}

/* FUN_0052000d / YSF_00543a8b (_ismbblead) */
int32_t crt_ismbblead(uint32_t c) { return crt_x_ismbbtype_l(0, c, 0, 4); }

/* FUN_0051fff4 (_ismbblead_l) */
int32_t crt_ismbblead_l(uint32_t c, const crt_localeinfo *loc) { return crt_x_ismbbtype_l(loc, c, 0, 4); }

/* FUN_005200be (strtok_s): the delimiters (and NUL) as a 256-bit map */
char *crt_strtok_s(char *s, const char *delim, char **ctx)
{
    if (!ctx || !delim || (!s && !*ctx)) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return 0;
    }
    uint8_t map[32] = { 0 };
    const uint8_t *d = (const uint8_t *)delim;
    do map[*d >> 3] |= (uint8_t)(1u << (*d & 7)); while (*d++);
    uint8_t *p = (uint8_t *)(s ? s : *ctx);
    while ((map[*p >> 3] & (1u << (*p & 7))) && *p) p++;
    uint8_t *const tok = p;
    for (; *p; p++)
        if (map[*p >> 3] & (1u << (*p & 7))) { *p++ = 0; break; }
    *ctx = (char *)p;
    return p != tok ? (char *)tok : 0;
}

/* FUN_005110b3 (_mbstok_s_l): SBCS → strtok_s; DBCS: pairs as in _mbschr_l; a lead byte before NUL sets errno EILSEQ (42) in
 * the skip over leading delimiters, and is cut off as part of a token */
unsigned char *crt_mbstok_s_l(unsigned char *s, const unsigned char *delim, unsigned char **ctx, const crt_localeinfo *loc)
{
    if (!ctx || !delim || (!s && !*ctx)) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return 0;
    }
    crt_locupd u;
    crt_locale_update(&u, loc);
    if (!u.loc.mbcinfo->ismbcodepage) {
        unsigned char *r = (unsigned char *)crt_strtok_s((char *)s, (const char *)delim, (char **)ctx);
        crt_locale_update_end(&u);
        return r;
    }
    if (!s) s = *ctx;
    const unsigned char *d;
    for (; *s; s++) {                                                     /* the leading delimiters */
        for (d = delim; *d; d++) {
            if (crt_ismbblead_l(*d, &u.loc)) {
                if (!d[1]) { d++; *crt_errno() = 42; break; }
                if (*d == *s && d[1] == s[1]) break;
                d++;
            } else if (*d == *s) {
                break;
            }
        }
        if (!*d) break;
        if (crt_ismbblead_l(*s, &u.loc) && !*++s) { *crt_errno() = 42; break; }
    }
    unsigned char *const tok = s;
    for (; *s; s++) {
        int pair = 0;
        for (d = delim; *d; d++) {
            if (crt_ismbblead_l(*d, &u.loc)) {
                if (!d[1]) { d++; break; }
                if (*d == *s && d[1] == s[1]) { pair = 1; break; }
                d++;
            } else if (*d == *s) {
                break;
            }
        }
        if (*d) {
            *s++ = 0;
            if (pair) *s++ = 0;
            break;
        }
        if (crt_ismbblead_l(*s, &u.loc)) {
            if (!s[1]) { *s = 0; break; }
            s++;
        }
    }
    *ctx = s;
    crt_locale_update_end(&u);
    return tok != s ? tok : 0;
}

/* FUN_004fc23d (_mbstok_l): the place kept in the ptd (+0x20) */
unsigned char *crt_mbstok_l(unsigned char *s, const unsigned char *delim, const crt_localeinfo *loc)
{
    return crt_mbstok_s_l(s, delim, (unsigned char **)(crt_getptd() + PTD_MTOKEN), loc);
}

/* FUN_004fc25e / YSF_00531dde (_mbstok) */
unsigned char *crt_mbstok(unsigned char *s, const unsigned char *delim) { return crt_mbstok_l(s, delim, 0); }
