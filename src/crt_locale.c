/* crt_locale.c — VC9 libcmt's setlocale chain, threadlocinfo refcounting and the per-category builders, as retail
 * ys6_win_dx9.exe links them (see crt_locale.h).  Ported from the IDA export (all_ida.c / show.py --raw), VAs per function.
 *
 * Finding — what WinMain's setlocale(LC_ALL, "jpn") (0x40ac10, the first thing WinMain does) runs, in order:
 *  setlocale 0x4fa27d: __updatetlocinfo; ptd->_ownlocale |= 0x10; calloc_crt(0xd8) the new threadlocinfo, a copy of the
 *  thread's (__initiallocinfo 0x56cd40, refcount 0 → addlocaleref → 1); _setlocale_nolock(LC_ALL):
 *   _expandlocale("jpn"): the ptd's cache (cachein / cacheout = "C" from _initptd) misses → __lc_strtolc → names
 *   {"jpn", "", ""}; __get_qualified_locale: no country → GetLcidFromLanguage: bAbbrevLanguage = 1 (3 letters),
 *   iPrimaryLen 2, EnumSystemLocalesA(LanguageEnumProc, LCID_INSTALLED): each LCID's LOCALE_SABBREVLANGNAME (3) compared
 *   with _stricmp (still __ascii_stricmp: __locale_changed is set only after) → "JPN" = 0x0411 → iLcidState |= 4, both
 *   lcids 0x411, the enumeration stops. Code page: no ".cp" → _ProcessCodePage(""): LOCALE_IDEFAULTANSICODEPAGE of 0x411 =
 *   "932" → atol (the "C"-locale strtol: __locale_changed 0) → 932; IsValidCodePage(932), IsValidLocale(0x411); names out
 *   = LOCALE_SENGLANGUAGE "Japanese", LOCALE_SENGCOUNTRY "Japan", _itoa_s "932" → cacheout "Japanese_Japan.932", cachein
 *   "jpn", cacheid {0x411, 0x411, 932}, cachecp 932.
 *   Then per category 1..5 (COLLATE, CTYPE, MONETARY, NUMERIC, TIME) _setlocale_set_cat (each _expandlocale now a cache
 *   hit): a "Japanese_Japan.932" block (malloc_crt(strlen + 5): refcount + the name), lc_handle = 0x411, lc_id; CTYPE:
 *   lc_codepage = 932, the ptd's _Loc_c cache (5 entries, move to front) misses → GetStringTypeW over 1..0x7f of cp932
 *   vs __ctype_loc_style → lc_clike (1 on any NT: ASCII is ASCII); COLLATE: lc_collate_cp = 932. Builders:
 *   __init_ctype: malloc_crt(4) + calloc_crt(0x180, 2) + calloc_crt(0x180, 1) ×2 + calloc_crt(0x101, 1); GetCPInfo(932)
 *   (MaxCharSize 2, lead ranges 81-9F E0-FC → those bytes as ' ' for GetStringTypeA, then pctype[lead] = _LEADBYTE
 *   0x8000 only), LCMapStringA LOWER / UPPER over bytes 1..255 → pclmap / pcumap (cp932: only A..Z / a..z change: single
 *   bytes have no other case), mb_cur_max = 2. __init_monetary / __init_numeric: calloc_crt(0x30) lconv + refcounts,
 *   the strings via __getlocaleinfo (each a calloc_crt'ed copy). __init_time: calloc_crt(0xb8) + 43 strings.
 *   _setlocale_get_all: malloc_crt(0x355), all six equal → freed again, returns lc_category[LC_CTYPE].locale.
 *  Back in setlocale: "jpn" ≠ "C" → __locale_changed = 1; the thread's and (not _PER_TLOC, __globallocalestatus bit 0
 *  clear) the global __ptlocinfo become the new info; __lc_handle / __lc_codepage / _pctype / __mb_cur_max ... synced.
 *  What it does NOT do: touch __ptmbcinfo / _mbctype — the multibyte functions keep __initmbctable's _setmbcp(-3) =
 *  GetACP() table (src/mbcs.h, engine-quirks #1: confirmed by the code — no path from setlocale to _setmbcp).
 *  Every allocation above comes from the CRT heap in this order (the state hash sees the blocks): the port keeps it.
 *  After it: _stricmp → _stricmp_l (lc_handle[CTYPE] ≠ 0) → _tolower_l per byte: mb_cur_max 2 → _isctype_l(c, _UPPER) =
 *  pctype[c] & 1 → pclmap[c]: A..Z → a..z only (= __ascii_stricmp's result); strtol / atol → strtoxl(NULL) with the 932
 *  pctype (isspace via _isctype_l: lead bytes are 0x8000 only, not space); _mbsrchr / _mbschr → ismbcodepage of the
 *  ACP's mbcinfo (SBCS on a 1252 box → strrchr / strchr). */
#include "crt_locale.h"

#include <stdarg.h>

#define LCK CRT_SETLOCALE_LOCK
#define V(p) ((LONG volatile *)(p))

/* ---- port-build defaults (the standalone binds retail's .data / .rdata: crt_bind_locale.inc) ----
 * PORT-DEBT(crt-locale-defaults, scaffold, 0x56cd40): the plain port build — the defaults only give the refs valid storage; the "C" tables
 * (ctype_c / clmap_c / cumap_c, lc_time_c strings, rg_language / rg_country) are retail data and stay empty here. */
static int32_t s_gls = (int32_t)0xfffffffe;
static crt_locinfo s_initloc;
static crt_locinfo *s_ptloc = &s_initloc;
static crt_mbcinfo s_initmbc;
static crt_mbcinfo *s_ptmbc = &s_initmbc;
static crt_localeinfo s_initlis = { &s_initloc, &s_initmbc };
static int32_t s_changed, s_clike, s_mbcurmax = 1, s_fsys, s_ismbcp, s_gst, s_lcm, s_gli;
static uint32_t s_lccp, s_lccoll, s_lchandle[6], *s_lctime, s_mbcp, s_mblcid, s_lctime_c[46];
static char **s_lconv, *s_lconv_c[12];
static const uint16_t *s_pctype;
static uint16_t s_mbul[5], s_lcdata[4], s_ctype_c[257], s_clike_style[127], s_wtest[1];
static const uint16_t *s_clike_ref = s_clike_style;
static uint8_t s_mbctype[257], s_mbcasemap[256], s_clmap[256], s_cumap[256];
static const uint8_t s_ctflag[4] = { 1, 2, 4, 8 };
static crt_cpinfo_rg s_rgcp[5];
static const char *s_catname[18];
static crt_rg_name s_rg_lang[65], s_rg_ctry[23];
static uint16_t s_defctry[10];
static char s_first127[127];

crt_locale_refs g_crtloc = {
    &s_gls, "C", &s_ptloc, &s_initloc, &s_initlis, &s_ptmbc, &s_initmbc, &s_changed,
    &s_lccp, &s_lccoll, s_lchandle, &s_clike, &s_lctime, &s_lconv, &s_pctype, &s_mbcurmax,
    &s_mbcp, &s_ismbcp, &s_mblcid, s_mbul, s_mbctype, s_mbcasemap, &s_fsys, s_ctflag, s_rgcp,
    s_lconv_c, s_lctime_c, s_ctype_c + 1, s_clmap, s_cumap, &s_clike_ref, s_first127, s_catname,
    s_rg_lang, s_rg_ctry, s_defctry, s_wtest, s_lcdata, &s_gst, &s_lcm, &s_gli,
    crt_language_enum_proc, crt_country_enum_proc, crt_langcountry_enum_proc,
};

/* the port build's Interlocked* (mingw makes them intrinsics: no address) */
static LONG WINAPI il_inc(LONG volatile *p) { return InterlockedIncrement(p); }
static LONG WINAPI il_dec(LONG volatile *p) { return InterlockedDecrement(p); }
#undef InterlockedIncrement
#undef InterlockedDecrement
#define InterlockedIncrement il_inc
#define InterlockedDecrement il_dec
crt_locale_calls g_crtloc_calls = {
    InterlockedIncrement, InterlockedDecrement, InterlockedDecrement, InterlockedDecrement, InterlockedDecrement,
    GetLastError, GetCPInfo, InterlockedDecrement, InterlockedIncrement, GetOEMCP, GetACP, IsValidCodePage, GetCPInfo,
    InterlockedDecrement, InterlockedIncrement, InterlockedDecrement, InterlockedDecrement, InterlockedDecrement,
    InterlockedDecrement, InterlockedDecrement, GetCPInfo, InterlockedDecrement, InterlockedDecrement,
    GetLocaleInfoA, GetLocaleInfoA, GetACP, GetLocaleInfoA, GetLocaleInfoA, GetLocaleInfoA, GetLocaleInfoA,
    EnumSystemLocalesA, EnumSystemLocalesA, EnumSystemLocalesA, GetUserDefaultLCID, IsValidCodePage, IsValidLocale,
    GetLocaleInfoA, GetStringTypeW, GetLastError, MultiByteToWideChar, GetStringTypeW, GetStringTypeA,
    LCMapStringW, GetLastError, MultiByteToWideChar, LCMapStringW, LCMapStringW, WideCharToMultiByte, LCMapStringA,
    LCMapStringA, GetLocaleInfoW, GetLocaleInfoW, GetLastError, WideCharToMultiByte, GetLocaleInfoA, GetLocaleInfoA,
    GetCPInfo, MultiByteToWideChar, WideCharToMultiByte, WideCharToMultiByte,
};
#undef InterlockedIncrement
#undef InterlockedDecrement
#define C g_crtloc_calls
#define R g_crtloc

static crt_setloc *setloc(void) { return (crt_setloc *)(crt_getptd() + PTD_SETLOC_DATA); }

/* FUN_004f6fcf / YSF_0052facf (_LocaleUpdate::_LocaleUpdate, thiscall): an explicit locale is copied; NULL = the thread's, brought up to
 * date with the global one unless the thread owns its locale; the ptd's _PER_TLOC bit 2 is set for the scope (updated) */
crt_locupd *crt_locale_update(crt_locupd *u, const crt_localeinfo *loc)
{
    u->updated = 0;
    if (loc) {
        u->loc = *loc;
        return u;
    }
    uint8_t *ptd = crt_getptd();
    u->ptd = ptd;
    u->loc.locinfo = (crt_locinfo *)CRT_P(PTD32(ptd, PTD_LOCINFO));
    u->loc.mbcinfo = (crt_mbcinfo *)CRT_P(PTD32(ptd, PTD_MBCINFO));
    if (u->loc.locinfo != *R.ptlocinfo && !((uint32_t)*R.globallocalestatus & PTD32(ptd, PTD_OWNLOCALE)))
        u->loc.locinfo = crt_updatetlocinfo();
    if (u->loc.mbcinfo != *R.ptmbcinfo && !((uint32_t)*R.globallocalestatus & PTD32(u->ptd, PTD_OWNLOCALE)))
        u->loc.mbcinfo = crt_updatetmbcinfo();
    if (!(PTD32(u->ptd, PTD_OWNLOCALE) & 2)) {
        PTD32(u->ptd, PTD_OWNLOCALE) |= 2;
        u->updated = 1;
    }
    return u;
}

/* FUN_004f9299 (___addlocaleref): the info, its lconv / ctype refcounts, each non-"C" category's name refcounts, the
 * lc_time refcount (the last one's value returned) */
int32_t crt_addlocaleref(crt_locinfo *l)
{
    C.alr_inc(V(&l->refcount));
    if (l->lconv_intl_refcount) C.alr_inc(V(l->lconv_intl_refcount));
    if (l->lconv_mon_refcount) C.alr_inc(V(l->lconv_mon_refcount));
    if (l->lconv_num_refcount) C.alr_inc(V(l->lconv_num_refcount));
    if (l->ctype1_refcount) C.alr_inc(V(l->ctype1_refcount));
    for (int i = 0; i < 6; i++) {
        crt_lc_cat *c = &l->lc_category[i];
        if (c->locale != R.clocale && c->refcount) C.alr_inc(V(c->refcount));
        if (c->wlocale && c->wrefcount) C.alr_inc(V(c->wrefcount));
    }
    return C.alr_inc(V((uint8_t *)l->lc_time_curr + 0xb4));
}

/* FUN_004f9328 (___removelocaleref): the same decrements; NULL passes through */
crt_locinfo *crt_removelocaleref(crt_locinfo *l)
{
    if (l) {
        C.rlr_dec(V(&l->refcount));
        if (l->lconv_intl_refcount) C.rlr_dec(V(l->lconv_intl_refcount));
        if (l->lconv_mon_refcount) C.rlr_dec(V(l->lconv_mon_refcount));
        if (l->lconv_num_refcount) C.rlr_dec(V(l->lconv_num_refcount));
        if (l->ctype1_refcount) C.rlr_dec(V(l->ctype1_refcount));
        for (int i = 0; i < 6; i++) {
            crt_lc_cat *c = &l->lc_category[i];
            if (c->locale != R.clocale && c->refcount) C.rlr_dec(V(c->refcount));
            if (c->wlocale && c->wrefcount) C.rlr_dec(V(c->wrefcount));
        }
        C.rlr_dec(V((uint8_t *)l->lc_time_curr + 0xb4));
    }
    return l;
}

/* FUN_004f9150 (___freetlocinfo): every sub-block whose refcount reached 0, then the info */
void crt_freetlocinfo(crt_locinfo *l)
{
    if (l->lconv && l->lconv != R.lconv_c && l->lconv_intl_refcount && *l->lconv_intl_refcount == 0) {
        if (l->lconv_mon_refcount && *l->lconv_mon_refcount == 0) {
            crt_free(l->lconv_mon_refcount);
            crt_free_lconv_mon(l->lconv);
        }
        if (l->lconv_num_refcount && *l->lconv_num_refcount == 0) {
            crt_free(l->lconv_num_refcount);
            crt_free_lconv_num(l->lconv);
        }
        crt_free(l->lconv_intl_refcount);
        crt_free(l->lconv);
    }
    if (l->ctype1_refcount && *l->ctype1_refcount == 0) {
        crt_free((uint8_t *)l->ctype1 - 254);
        crt_free((uint8_t *)l->pclmap - 128);
        crt_free((uint8_t *)l->pcumap - 128);
        crt_free(l->ctype1_refcount);
    }
    if (l->lc_time_curr != R.lc_time_c && l->lc_time_curr[0xb4 / 4] == 0) {
        crt_free_lc_time(l->lc_time_curr);
        crt_free(l->lc_time_curr);
    }
    for (int i = 0; i < 6; i++) {
        crt_lc_cat *c = &l->lc_category[i];
        if (c->locale != R.clocale && c->refcount && *c->refcount == 0) crt_free(c->refcount);
        if (c->wlocale && c->wrefcount && *c->wrefcount == 0) crt_free(c->wrefcount);
    }
    crt_free(l);
}

/* FUN_004f93c1 (__copytlocinfo_nolock, EAX to / ECX from): 0xd8 bytes, refcount 0, then addlocaleref */
crt_locinfo *crt_copytlocinfo_nolock(crt_locinfo *to, crt_locinfo *from)
{
    if (from && to && to != from) {
        crt_memcpy(to, from, sizeof *to);
        to->refcount = 0;
        crt_addlocaleref(to);
    }
    return to;
}

/* FUN_004f93e7 (__updatetlocinfoEx_nolock, EAX pp / EDI l): *pp = l (ref'd), the old one released (freed at 0 unless
 * __initiallocinfo) */
crt_locinfo *crt_updatetlocinfoEx_nolock(crt_locinfo **pp, crt_locinfo *l)
{
    if (!l || !pp) return 0;
    crt_locinfo *old = *pp;
    if (old != l) {
        *pp = l;
        crt_addlocaleref(l);
        if (old) {
            crt_removelocaleref(old);
            if (old->refcount == 0 && old != R.initiallocinfo) crt_freetlocinfo(old);
        }
    }
    return l;
}

/* FUN_004f9425 (___updatetlocinfo): the thread's own info when it owns its locale, else it is pointed at __ptlocinfo;
 * NULL = _amsg_exit(_RT_LOCALE 32) */
crt_locinfo *crt_updatetlocinfo(void)
{
    uint8_t *ptd = crt_getptd();
    crt_locinfo *l;
    if (((uint32_t)*R.globallocalestatus & PTD32(ptd, PTD_OWNLOCALE)) && PTD32(ptd, PTD_LOCINFO)) {
        l = (crt_locinfo *)CRT_P(PTD32(crt_getptd(), PTD_LOCINFO));
    } else {
        crt_lock(LCK);
        l = crt_updatetlocinfoEx_nolock((crt_locinfo **)(ptd + PTD_LOCINFO), *R.ptlocinfo);
        crt_unlock(LCK);
    }
    if (!l) crt_amsg_exit(32);
    return l;
}

/* FUN_004f9505 (_sync_legacy_variables_lk): __lc_codepage, __lc_collate_cp, the clike flag, __lc_time_curr, __lconv,
 * _pctype, __mb_cur_max from __ptlocinfo */
void crt_sync_legacy_variables_lk(void)
{
    crt_locinfo *g = *R.ptlocinfo;
    *R.lc_codepage = g->lc_codepage;
    *R.lc_collate_cp = g->lc_collate_cp;
    *R.lc_clike = g->lc_clike;
    *R.lc_time_curr = g->lc_time_curr;
    *R.lconv = g->lconv;
    *R.pctype = g->pctype;
    *R.mb_cur_max = g->mb_cur_max;
}

/* FUN_004f96dc (__strcats): count strings strcat_s'ed in turn (a failure = _invoke_watson) */
void crt_strcats(char *d, uint32_t n, int32_t count, ...)
{
    va_list ap;
    va_start(ap, count);
    for (; count > 0; count--)
        if (crt_strcat_s(d, n, va_arg(ap, const char *))) crt_invoke_watson();
    va_end(ap);
}

/* FUN_004f971c (___lc_strtolc): "language[_country][.codepage]" (',' also ends) → names (0x90 zeroed: language 64,
 * country 64, codepage 16); a lone ".cp" = codepage only; 0 ok, −1 malformed */
int32_t crt_lc_strtolc(char *names, const char *s)
{
    crt_memset(names, 0, 0x90);
    if (!*s) return 0;
    if (s[0] == '.' && s[1]) {
        if (crt_strncpy_s(names + 128, 16, s + 1, 15)) crt_invoke_watson();
        names[143] = 0;
        return 0;
    }
    int32_t field = 0;
    for (uint32_t len = crt_strcspn(s, "_.,"); len; ) {
        const char *e = s + len;
        char c = *e;
        int32_t r;
        if (field == 0) {
            if (len >= 64 || c == '.') return -1;
            r = crt_strncpy_s(names, 64, s, len);
        } else if (field == 1) {
            if (len >= 64 || c == '_') return -1;
            r = crt_strncpy_s(names + 64, 64, s, len);
        } else {
            if (field != 2 || len >= 16 || (c && c != ',')) return -1;
            r = crt_strncpy_s(names + 128, 16, s, len);
        }
        if (r) crt_invoke_watson();
        if (c == ',' || !c) return 0;
        field++;
        s = e + 1;
        len = crt_strcspn(s, "_.,");
    }
    return -1;
}

/* FUN_004f9845 (__lc_lctostr): language, "_" country, "." codepage */
void crt_lc_lctostr(char *d, uint32_t n, const char *names)
{
    if (crt_strcpy_s(d, n, names)) crt_invoke_watson();
    if (names[64]) crt_strcats(d, n, 2, "_", names + 64);
    if (names[128]) crt_strcats(d, n, 2, ".", names + 128);
}

/* FUN_004f98b2 (__setlocale_get_all, ESI l): "LC_COLLATE=..;LC_CTYPE=..;.." in a malloc_crt(0x355) block (refcount 1 +
 * the string); all five equal → the block freed and lc_category[LC_CTYPE].locale returned; either way LC_ALL's old
 * name blocks are released */
char *crt_setlocale_get_all(crt_locinfo *l)
{
    int32_t same = 1;
    int32_t *blk = crt_malloc_crt(0x355);
    if (!blk) return 0;
    char *s = (char *)(blk + 1);
    *s = 0;
    *blk = 1;
    crt_strcats(s, CRT_LOCALE_ALL_LEN, 3, R.catname[3 * 1], "=", l->lc_category[1].locale);
    for (int i = 2; i <= 5; i++) {
        if (crt_strcat_s(s, CRT_LOCALE_ALL_LEN, ";")) crt_invoke_watson();
        if (crt_strcmp(l->lc_category[i - 1].locale, l->lc_category[i].locale)) same = 0;
        crt_strcats(s, CRT_LOCALE_ALL_LEN, 3, R.catname[3 * i], "=", l->lc_category[i].locale);
    }
    crt_lc_cat *all = &l->lc_category[0];
    if (same) {
        crt_free(blk);
        if (all->refcount && C.ga_dec1(V(all->refcount)) == 0) crt_free(all->refcount);
        if (all->wrefcount && C.ga_dec1(V(all->wrefcount)) == 0) crt_free(all->wrefcount);
        all->wrefcount = 0;
        all->wlocale = 0;
        all->refcount = 0;
        all->locale = 0;
        return l->lc_category[CRT_LC_CTYPE].locale;
    }
    if (all->refcount && C.ga_dec2(V(all->refcount)) == 0) crt_free(all->refcount);
    if (all->wrefcount && C.ga_dec2(V(all->wrefcount)) == 0) crt_free(all->wrefcount);
    all->wrefcount = 0;
    all->wlocale = 0;
    all->refcount = blk;
    all->locale = s;
    return s;
}

/* FUN_004f9a2f (__expandlocale): "C" as is; else through the ptd's one-entry cache (cachein → cacheout / cacheid /
 * cachecp), resolving a miss with __lc_strtolc + __get_qualified_locale; the full name copied to out */
/* retail's frames of the setlocale chain, when the caller knows retail's ESP (rhost / the standalone: setlocale's entry
 * ESP from its row, g_crt_setlocale_esp): __get_qualified_locale leaves pointers into _expandlocale's LC_STRINGS
 * (ebp − 0x94: entry ESP − 0x98) in the ptd's _setloc_struct (pchLanguage / pchCountry, +0x9c / +0xa0), so the port keeps
 * that buffer at retail's address (dead retail stack below the gate) and the ptd holds retail's values. Entry ESPs:
 * setlocale E → __setlocale_nolock E − 0x40 (__SEH_prolog4(0x14) + the call at depth 0xc) → its _expandlocale (0x4fa108,
 * depth 0xc0) − 0xc4, its _setlocale_set_cat (depth 0xac) − 0xb0 → that one's _expandlocale (0x4f9ca4, depth 0x1e8) − 0x1ec.
 * 0: no retail frame (the plain build, a direct port caller): a local buffer. */
uint32_t g_crt_setlocale_esp;
static uint32_t s_nl_esp, s_sc_esp, s_exp_esp;
char *crt_expandlocale(const char *s, char *out, uint32_t n, crt_lc_id *id, uint32_t *cp)
{
    crt_setloc *sl = setloc();
    char names_local[0x90];
    char *names = s_exp_esp ? (char *)CRT_P(s_exp_esp - 0x98u) : names_local;
    s_exp_esp = 0;
    if (!s || !out || !n) return 0;
    if (s[0] == 'C' && !s[1]) {
        if (crt_strcpy_s(out, n, "C")) crt_invoke_watson();
        if (id) id->wLanguage = id->wCountry = id->wCodePage = 0;
        if (cp) *cp = 0;
        return out;
    }
    uint32_t len = crt_strlen(s);
    if (len >= CRT_MAX_LC_LEN || (crt_strcmp(sl->cacheout, s) && crt_strcmp(sl->cachein, s))) {
        if (crt_lc_strtolc(names, s) || !crt_get_qualified_locale(names, &sl->cacheid, names)) return 0;
        sl->cachecp = sl->cacheid.wCodePage;
        crt_lc_lctostr(sl->cacheout, CRT_MAX_LC_LEN, names);
        const char *in = s;
        uint32_t m = len;
        if (!*s || len >= CRT_MAX_LC_LEN) {
            m = 0;
            in = "";                      /* .rdata 0x52c549 */
        }
        if (crt_strncpy_s(sl->cachein, CRT_MAX_LC_LEN, in, m + 1)) crt_invoke_watson();
    }
    if (id) crt_memcpy(id, &sl->cacheid, 6);
    if (cp) *cp = sl->cachecp;
    if (crt_strcpy_s(out, n, sl->cacheout)) crt_invoke_watson();
    return sl->cacheout;
}

static int32_t init_cat(int32_t cat, crt_locinfo *l)   /* __lc_category[cat].init (.rdata 0x53c090 + 12 cat) */
{
    switch (cat) {
    case CRT_LC_CTYPE: return crt_init_ctype(l);
    case CRT_LC_MONETARY: return crt_init_monetary(l);
    case CRT_LC_NUMERIC: return crt_init_numeric(l);
    case CRT_LC_TIME: return crt_init_time(l);
    default: return crt_init_dummy(l);   /* LC_ALL 0x4f96d9, LC_COLLATE 0x506725 */
    }
}

/* FUN_004f96d9 / 0x506725 (__init_dummy / __init_collate): xor eax, eax; ret */
int32_t crt_init_dummy(crt_locinfo *l) { return 0; }

/* FUN_004f9c60 (__setlocale_set_cat, ESI l, ECX s, [cat]): a new name block for the category, its LCID / LC_ID (CTYPE:
 * the code page + the ptd's clike cache, COLLATE: the collate code page), then the category's builder; a builder failure
 * restores name / handle / code page (not lc_id) and fails; success releases the old name block */
char *crt_setlocale_set_cat(crt_locinfo *l, int32_t cat, const char *s)
{
    crt_loc_c *lc = (crt_loc_c *)(crt_getptd() + PTD_LOC_C);
    char name[CRT_MAX_LC_LEN + 1];
    crt_lc_id id;
    uint32_t cp;
    crt_lc_cat *c = &l->lc_category[cat];
    s_exp_esp = s_sc_esp ? s_sc_esp - 0x1ecu : 0;
    if (!crt_expandlocale(s, name, CRT_MAX_LC_LEN, &id, &cp)) return 0;
    if (crt_strcmp(name, c->locale)) {
        int32_t bn = (int32_t)crt_strlen(name) + 5;
        int32_t *blk = crt_malloc_crt((uint32_t)bn);
        if (!blk) return 0;
        char *oldname = c->locale;
        uint32_t oldhandle = l->lc_handle[cat];
        crt_lc_id oldid;
        crt_memcpy(&oldid, &l->lc_id[cat], 6);
        uint32_t oldcp = l->lc_codepage;
        if (crt_strcpy_s((char *)(blk + 1), (uint32_t)bn - 4, name)) crt_invoke_watson();
        c->locale = (char *)(blk + 1);
        l->lc_handle[cat] = id.wLanguage;
        crt_memcpy(&l->lc_id[cat], &id, 6);
        if (cat == CRT_LC_CTYPE) {
            l->lc_codepage = cp;
            /* the _Loc_c cache: rotate entries down until the code page is found (then moved to the front) */
            int32_t k = 0;
            crt_loc_c carry = lc[4], *e = lc;
            while (l->lc_codepage != e->id) {
                crt_loc_c t = *e;
                k++;
                *e = carry;
                carry = t;
                e++;
                if (k >= 5) break;
            }
            if (k < 5 && k) {
                lc[0] = lc[k];
                lc[k] = carry;
            }
            if (k == 5) {
                uint16_t t[128];
                if (crt_crtGetStringTypeA(0, CT_CTYPE1, R.first_127char, 0x7f, t, l->lc_codepage, l->lc_handle[CRT_LC_CTYPE],
                                          1)) {
                    for (int i = 0; i < 0x7f; i++) t[i] &= 0x1ff;
                    lc[0].is_clike = crt_memcmp(t, *R.ctype_loc_style, 0xfe) == 0;
                } else {
                    lc[0].is_clike = 0;
                }
                lc[0].id = l->lc_codepage;
            }
            l->lc_clike = lc[0].is_clike;
        }
        if (cat == CRT_LC_COLLATE) l->lc_collate_cp = cp;
        if (init_cat(cat, l)) {
            c->locale = oldname;
            crt_free(blk);
            l->lc_handle[cat] = oldhandle;
            l->lc_codepage = oldcp;
            (void)oldid;
            return 0;
        }
        if (oldname != R.clocale && C.sc_dec(V(c->refcount)) == 0) {
            crt_free(c->refcount);
            crt_free(c->wrefcount);
            c->wlocale = 0;
        }
        *blk = 1;
        c->refcount = blk;
    }
    return c->locale;
}

/* FUN_004f9f62 (__setlocale_nolock, fastcall ECX s / EDX l, [cat]) */
char *crt_setlocale_nolock(crt_locinfo *l, int32_t cat, const char *s)
{
    char name[CRT_MAX_LC_LEN + 1];
    s_sc_esp = s_nl_esp ? s_nl_esp - 0xb0u : 0;   /* every set_cat call site: depth 0xac */
    if (cat) return s ? crt_setlocale_set_cat(l, cat, s) : l->lc_category[cat].locale;
    int32_t all_ok = 1, nset = 0;
    if (!s) return crt_setlocale_get_all(l);
    if (s[0] == 'L' && s[1] == 'C' && s[2] == '_') {   /* "LC_x=name;LC_y=name..." */
        const char *p = s;
        do {
            const char *eq = crt_strpbrk(p, "=;");
            if (!eq) return 0;
            uint32_t len = (uint32_t)(eq - p);
            if (!len || *eq == ';') return 0;
            int32_t i = 1;
            const char *const *cn = &R.catname[3];
            while (crt_strncmp(*cn, p, len) || len != crt_strlen(*cn)) {
                i++;
                cn += 3;
                if (cn > &R.catname[15]) break;
            }
            const char *v = eq + 1;
            uint32_t vl = crt_strcspn(v, ";");
            if (!vl && *v != ';') return 0;
            if (i <= 5) {
                if (crt_strncpy_s(name, CRT_MAX_LC_LEN, v, vl)) crt_invoke_watson();
                name[vl] = 0;
                if (crt_setlocale_set_cat(l, i, name)) nset++;
            }
            const char *e = v + vl;
            if (!*e) break;
            p = e + 1;
        } while (*p);
        return nset ? crt_setlocale_get_all(l) : 0;
    }
    s_exp_esp = s_nl_esp ? s_nl_esp - 0xc4u : 0;
    if (!crt_expandlocale(s, name, CRT_MAX_LC_LEN, 0, 0)) return 0;
    for (int i = 1; i <= 5; i++) {
        if (!crt_strcmp(name, l->lc_category[i].locale) || crt_setlocale_set_cat(l, i, name)) nset++;
        else all_ok = 0;
    }
    return (all_ok || nset) ? crt_setlocale_get_all(l) : 0;
}

/* FUN_004fa27d / YSF_005312ff (setlocale) */
char *crt_setlocale(int32_t cat, const char *s)
{
    char *r = 0;
    if ((uint32_t)cat > 5) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return 0;
    }
    uint8_t *ptd = crt_getptd();
    crt_updatetlocinfo();
    PTD32(ptd, PTD_OWNLOCALE) |= 0x10;
    crt_locinfo *l = crt_calloc_crt(sizeof(crt_locinfo), 1);
    if (l) {
        crt_lock(LCK);
        crt_copytlocinfo_nolock(l, (crt_locinfo *)CRT_P(PTD32(ptd, PTD_LOCINFO)));
        crt_unlock(LCK);
        s_nl_esp = g_crt_setlocale_esp ? g_crt_setlocale_esp - 0x40u : 0;
        r = crt_setlocale_nolock(l, cat, s);
        s_nl_esp = s_sc_esp = 0;
        if (r) {
            if (s && crt_strcmp(s, R.clocale)) *R.locale_changed = 1;
            crt_lock(LCK);
            crt_updatetlocinfoEx_nolock((crt_locinfo **)(ptd + PTD_LOCINFO), l);
            crt_removelocaleref(l);
            if (!(PTD32(ptd, PTD_OWNLOCALE) & 2) && !(*R.globallocalestatus & 1)) {
                crt_updatetlocinfoEx_nolock(R.ptlocinfo, (crt_locinfo *)CRT_P(PTD32(ptd, PTD_LOCINFO)));
                crt_memcpy(R.lc_handle, (*R.ptlocinfo)->lc_handle, 0x18);
                crt_sync_legacy_variables_lk();
            }
            crt_unlock(LCK);
        } else {
            crt_removelocaleref(l);
            crt_freetlocinfo(l);
        }
    }
    PTD32(ptd, PTD_OWNLOCALE) &= ~0x10u;
    return r;
}

/* FUN_004feef8 (___getlocaleinfo): type 1 = a string (a calloc_crt'ed copy into *(char **)out; 128-byte stack buffer
 * first, the exact size on ERROR_INSUFFICIENT_BUFFER), type 0 = a number (the wide digits of LCData 0x5e7094, at most
 * 4, into the byte *out); 0 ok, −1 failure */
int32_t crt_getlocaleinfo(const crt_localeinfo *loc, int32_t type, LCID lcid, LCTYPE what, void *out)
{
    if (type == 1) {
        char buf[128], *p = buf;
        int32_t heap = 0;
        int32_t n = crt_crtGetLocaleInfoA(loc, lcid, what, buf, 128, 0);
        if (!n) {
            if (C.gli_err() != ERROR_INSUFFICIENT_BUFFER) return -1;
            int32_t m = crt_crtGetLocaleInfoA(loc, lcid, what, 0, 0, 0);
            if (!m) return -1;
            p = crt_calloc_crt((uint32_t)m, 1);
            if (!p) return -1;
            heap = 1;
            n = crt_crtGetLocaleInfoA(loc, lcid, what, p, m, 0);
            if (!n) {
                crt_free(p);
                return -1;
            }
        }
        char *d = crt_calloc_crt((uint32_t)n, 1);
        *(char **)out = d;
        if (!d) {
            if (heap) crt_free(p);
            return -1;
        }
        if (crt_strncpy_s(d, (uint32_t)n, p, (uint32_t)n - 1)) crt_invoke_watson();
        if (heap) crt_free(p);
        return 0;
    }
    if (type) return -1;
    uint16_t *w = R.lcdata_w;
    if (!crt_crtGetLocaleInfoW(loc, lcid, what, w, 4)) return -1;
    *(uint8_t *)out = 0;
    for (; w < R.lcdata_w + 4; w++) {
        uint8_t c = (uint8_t)*w;
        if (!crt_isdigit(c)) break;
        *(uint8_t *)out = (uint8_t)(c + 10 * *(uint8_t *)out - '0');
    }
    return 0;
}

/* ---- the category builders ---- */

/* FUN_005056da (__get_lc_time, EAX l / ESI t): the 43 strings (days, months, am / pm, the three formats) + ww_lcid +
 * the calendar type; the results OR'ed (any failure = nonzero) */
int32_t crt_get_lc_time(crt_locinfo *l, uint32_t *t)
{
    static const struct { uint16_t lctype; uint8_t slot; uint8_t ctry; } k[] = {
        { 0x31, 1, 0 }, { 0x32, 2, 0 }, { 0x33, 3, 0 }, { 0x34, 4, 0 }, { 0x35, 5, 0 }, { 0x36, 6, 0 }, { 0x37, 0, 0 },
        { 0x2a, 8, 0 }, { 0x2b, 9, 0 }, { 0x2c, 10, 0 }, { 0x2d, 11, 0 }, { 0x2e, 12, 0 }, { 0x2f, 13, 0 }, { 0x30, 7, 0 },
        { 0x44, 14, 0 }, { 0x45, 15, 0 }, { 0x46, 16, 0 }, { 0x47, 17, 0 }, { 0x48, 18, 0 }, { 0x49, 19, 0 },
        { 0x4a, 20, 0 }, { 0x4b, 21, 0 }, { 0x4c, 22, 0 }, { 0x4d, 23, 0 }, { 0x4e, 24, 0 }, { 0x4f, 25, 0 },
        { 0x38, 26, 0 }, { 0x39, 27, 0 }, { 0x3a, 28, 0 }, { 0x3b, 29, 0 }, { 0x3c, 30, 0 }, { 0x3d, 31, 0 },
        { 0x3e, 32, 0 }, { 0x3f, 33, 0 }, { 0x40, 34, 0 }, { 0x41, 35, 0 }, { 0x42, 36, 0 }, { 0x43, 37, 0 },
        { 0x28, 38, 0 }, { 0x29, 39, 0 }, { 0x1f, 40, 1 }, { 0x20, 41, 1 }, { 0x1003, 42, 1 },
    };
    LCID lang = l->lc_id[CRT_LC_TIME].wLanguage, ctry = l->lc_id[CRT_LC_TIME].wCountry;
    if (!t) return -1;
    crt_localeinfo li = { l, 0 };
    int32_t r = 0;
    for (unsigned i = 0; i < sizeof k / sizeof k[0]; i++)
        r |= crt_getlocaleinfo(&li, 1, k[i].ctry ? ctry : lang, k[i].lctype, &t[k[i].slot]);
    r |= crt_getlocaleinfo(&li, 0, ctry, 0x1009, (uint8_t *)t + 0xb0);   /* LOCALE_ICALENDARTYPE */
    t[0xac / 4] = ctry;
    return r;
}

/* FUN_00505af5 (___free_lc_time): the 43 strings, in retail's order */
void crt_free_lc_time(uint32_t *t)
{
    static const uint8_t ord[43] = { 1, 2, 3, 4, 5, 6, 0, 8, 9, 10, 11, 12, 13, 7, 14, 15, 16, 17, 18, 19, 20, 21, 22,
                                     23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42 };
    if (!t) return;
    for (int i = 0; i < 43; i++) crt_free(CRT_P(t[ord[i]]));
}

/* FUN_00505c8a (___init_time): a calloc_crt(0xb8) __lc_time_data (refcount 1) for a non-C LC_TIME, else __lc_time_c;
 * the old one's refcount dropped (not freed here) */
int32_t crt_init_time(crt_locinfo *l)
{
    uint32_t *t;
    if (l->lc_handle[CRT_LC_TIME]) {
        t = crt_calloc_crt(1, 0xb8);
        if (!t) return 1;
        if (crt_get_lc_time(l, t)) {
            crt_free_lc_time(t);
            crt_free(t);
            return 1;
        }
        t[45] = 1;
    } else {
        t = R.lc_time_c;
    }
    if (l->lc_time_curr != R.lc_time_c) C.it_dec(V((uint8_t *)l->lc_time_curr + 0xb4));
    l->lc_time_curr = t;
    return 0;
}

/* FUN_00505d36 (___free_lconv_num) */
void crt_free_lconv_num(char **lc)
{
    if (!lc) return;
    if (lc[0] != R.lconv_c[0]) crt_free(lc[0]);
    if (lc[1] != R.lconv_c[1]) crt_free(lc[1]);
    if (lc[2] != R.lconv_c[2]) crt_free(lc[2]);
}

/* FUN_00505f78 (___free_lconv_mon): fields 3..9 (int_curr_symbol .. negative_sign) */
void crt_free_lconv_mon(char **lc)
{
    if (!lc) return;
    for (int i = 3; i <= 9; i++)
        if (lc[i] != R.lconv_c[i]) crt_free(lc[i]);
}

static void grouping_digits(char *p)   /* "3;0" → bytes 3, 0 (the ';' removed, digits made binary) */
{
    while (*p) {
        if (*p >= '0' && *p <= '9') {
            *p = (char)(*p - '0');
            p++;
        } else if (*p == ';') {
            char *q = p;
            do { q[0] = q[1]; q++; } while (*q);
        } else {
            p++;
        }
    }
}

/* FUN_00505d7b (___init_numeric): a new lconv (a copy of the current, refcount blocks) unless both MONETARY and NUMERIC
 * are "C"; NUMERIC non-C: decimal_point / thousands_sep / grouping from LOCALE_SDECIMAL / STHOUSAND / SGROUPING (of
 * lc_id[NUMERIC].wCountry) */
int32_t crt_init_numeric(crt_locinfo *l)
{
    crt_localeinfo li = { l, 0 };
    char **lc;
    int32_t *intl = 0, *num = 0;
    if (l->lc_handle[CRT_LC_NUMERIC] || l->lc_handle[CRT_LC_MONETARY]) {
        lc = crt_calloc_crt(1, 0x30);
        if (!lc) return 1;
        crt_memcpy(lc, l->lconv, 0x30);
        intl = crt_malloc_crt(4);
        if (!intl) {
            crt_free(lc);
            return 1;
        }
        *intl = 0;
        if (!l->lc_handle[CRT_LC_NUMERIC]) {
            lc[0] = R.lconv_c[0];
            lc[1] = R.lconv_c[1];
            lc[2] = R.lconv_c[2];
        } else {
            num = crt_malloc_crt(4);
            if (!num) {
                crt_free(lc);
                crt_free(intl);
                return 1;
            }
            *num = 0;
            LCID ctry = l->lc_id[CRT_LC_NUMERIC].wCountry;
            int32_t r = crt_getlocaleinfo(&li, 1, ctry, LOCALE_SDECIMAL, &lc[0]);
            r |= crt_getlocaleinfo(&li, 1, ctry, LOCALE_STHOUSAND, &lc[1]);
            if (r | crt_getlocaleinfo(&li, 1, ctry, LOCALE_SGROUPING, &lc[2])) {
                crt_free_lconv_num(lc);
                crt_free(lc);
                crt_free(intl);
                return -1;
            }
            grouping_digits(lc[2]);
        }
        *intl = 1;
        if (num) *num = 1;
    } else {
        lc = R.lconv_c;
    }
    if (l->lconv_num_refcount) C.in_dec(V(l->lconv_num_refcount));
    if (l->lconv_intl_refcount && C.in_dec(V(l->lconv_intl_refcount)) == 0) {
        crt_free(l->lconv_intl_refcount);
        crt_free(l->lconv);
    }
    l->lconv_num_refcount = num;
    l->lconv_intl_refcount = intl;
    l->lconv = lc;
    return 0;
}

/* FUN_00506006 (___init_monetary): MONETARY non-C: the 7 strings + 8 numbers of lc_id[MONETARY].wCountry; numeric fields
 * from the current lconv either way */
int32_t crt_init_monetary(crt_locinfo *l)
{
    crt_localeinfo li = { l, 0 };
    char **lc;
    int32_t *intl = 0, *mon = 0;
    if (l->lc_handle[CRT_LC_MONETARY] || l->lc_handle[CRT_LC_NUMERIC]) {
        lc = crt_calloc_crt(1, 0x30);
        if (!lc) return 1;
        intl = crt_malloc_crt(4);
        if (!intl) {
            crt_free(lc);
            return 1;
        }
        *intl = 0;
        if (!l->lc_handle[CRT_LC_MONETARY]) {
            crt_memcpy(lc, R.lconv_c, 48);
        } else {
            mon = crt_malloc_crt(4);
            if (!mon) {
                crt_free(lc);
                crt_free(intl);
                return 1;
            }
            *mon = 0;
            LCID ctry = l->lc_id[CRT_LC_MONETARY].wCountry;
            uint8_t *b = (uint8_t *)lc;
            int32_t r = crt_getlocaleinfo(&li, 1, ctry, 0x15, &lc[3]);   /* LOCALE_SINTLSYMBOL */
            r |= crt_getlocaleinfo(&li, 1, ctry, 0x14, &lc[4]);          /* LOCALE_SCURRENCY */
            r |= crt_getlocaleinfo(&li, 1, ctry, 0x16, &lc[5]);          /* LOCALE_SMONDECIMALSEP */
            r |= crt_getlocaleinfo(&li, 1, ctry, 0x17, &lc[6]);          /* LOCALE_SMONTHOUSANDSEP */
            r |= crt_getlocaleinfo(&li, 1, ctry, 0x18, &lc[7]);          /* LOCALE_SMONGROUPING */
            r |= crt_getlocaleinfo(&li, 1, ctry, 0x50, &lc[8]);          /* LOCALE_SPOSITIVESIGN */
            r |= crt_getlocaleinfo(&li, 1, ctry, 0x51, &lc[9]);          /* LOCALE_SNEGATIVESIGN */
            r |= crt_getlocaleinfo(&li, 0, ctry, 0x1a, b + 40);          /* LOCALE_IINTLCURRDIGITS */
            r |= crt_getlocaleinfo(&li, 0, ctry, 0x19, b + 41);          /* LOCALE_ICURRDIGITS */
            r |= crt_getlocaleinfo(&li, 0, ctry, 0x54, b + 42);          /* LOCALE_IPOSSYMPRECEDES */
            r |= crt_getlocaleinfo(&li, 0, ctry, 0x55, b + 43);          /* LOCALE_IPOSSEPBYSPACE */
            r |= crt_getlocaleinfo(&li, 0, ctry, 0x56, b + 44);          /* LOCALE_INEGSYMPRECEDES */
            r |= crt_getlocaleinfo(&li, 0, ctry, 0x57, b + 45);          /* LOCALE_INEGSEPBYSPACE */
            r |= crt_getlocaleinfo(&li, 0, ctry, 0x52, b + 46);          /* LOCALE_IPOSSIGNPOSN */
            if (r | crt_getlocaleinfo(&li, 0, ctry, 0x53, b + 47)) {     /* LOCALE_INEGSIGNPOSN */
                crt_free_lconv_mon(lc);
                crt_free(lc);
                crt_free(intl);
                crt_free(mon);
                return 1;
            }
            grouping_digits(lc[7]);
        }
        lc[0] = l->lconv[0];
        lc[1] = l->lconv[1];
        lc[2] = l->lconv[2];
        *intl = 1;
        if (mon) *mon = 1;
    } else {
        lc = R.lconv_c;
    }
    if (l->lconv_mon_refcount) C.im_dec1(V(l->lconv_mon_refcount));
    if (l->lconv_intl_refcount && C.im_dec2(V(l->lconv_intl_refcount)) == 0) {
        crt_free(l->lconv);
        crt_free(l->lconv_intl_refcount);
    }
    l->lconv_mon_refcount = mon;
    l->lconv_intl_refcount = intl;
    l->lconv = lc;
    return 0;
}

/* FUN_005062cc (___init_ctype): CTYPE non-C: the code page (LOCALE_IDEFAULTANSICODEPAGE when 0), five blocks (refcount 4,
 * ctype1 0x180 words, lower / upper maps 0x180 bytes, a 0x101 scratch of bytes 0..255 with lead bytes as ' '), GetCPInfo
 * (MaxCharSize ≤ 5), GetStringTypeA CT_CTYPE1 → ctype1[128..383], LCMapStringA LOWERCASE / UPPERCASE of bytes 1..255;
 * lead bytes then = 0x8000; [−128..−2] mirrors [128..254] (signed chars); C: the static tables */
int32_t crt_init_ctype(crt_locinfo *l)
{
    crt_localeinfo li = { l, 0 };
    int32_t *rc = 0;
    uint16_t *ct = 0;
    uint8_t *lo = 0, *up = 0, *scr = 0;
    CPINFO ci;
    if (!l->lc_handle[CRT_LC_CTYPE]) {
        if (l->ctype1_refcount) C.ic_dec2(V(l->ctype1_refcount));
        l->ctype1_refcount = 0;
        l->ctype1 = 0;
        l->pctype = R.ctype_c;
        l->pclmap = R.clmap_c;
        l->pcumap = R.cumap_c;
        l->mb_cur_max = 1;
        return 0;
    }
    int32_t r = 0;
    if (!l->lc_codepage &&
        crt_getlocaleinfo(&li, 0, l->lc_id[CRT_LC_CTYPE].wLanguage, LOCALE_IDEFAULTANSICODEPAGE, &l->lc_codepage))
        goto fail;
    rc = crt_malloc_crt(4);
    ct = crt_calloc_crt(0x180, 2);
    lo = crt_calloc_crt(0x180, 1);
    up = crt_calloc_crt(0x180, 1);
    scr = crt_calloc_crt(0x101, 1);
    if (!rc || !ct || !scr || !lo || !up) goto fail;
    *rc = 0;
    for (int i = 0; i < 256; i++) scr[i] = (uint8_t)i;
    if (!C.ic_cpinfo(l->lc_codepage, &ci) || ci.MaxCharSize > 5) goto fail;
    uint16_t mcs = (uint16_t)ci.MaxCharSize;
    if (mcs > 1 && ci.LeadByte[0])
        for (const BYTE *p = &ci.LeadByte[1]; *p; p += 2) {
            for (int c = p[-1]; c <= *p; c++) scr[c] = ' ';
            if (!p[1]) break;
        }
    if (!crt_crtGetStringTypeA(0, CT_CTYPE1, (const char *)scr, 0x100, ct + 128, l->lc_codepage, 0, 0) ||
        !crt_crtLCMapStringA(0, l->lc_handle[CRT_LC_CTYPE], LCMAP_LOWERCASE, (const char *)scr + 1, 0xff, lo + 129, 0xff,
                             l->lc_codepage, 0) ||
        !crt_crtLCMapStringA(0, l->lc_handle[CRT_LC_CTYPE], LCMAP_UPPERCASE, (const char *)scr + 1, 0xff, up + 129, 0xff,
                             l->lc_codepage, 0))
        goto fail;
    ct[127] = 0;
    lo[127] = 0;
    up[127] = 0;
    lo[128] = 0;
    up[128] = 0;
    if (mcs > 1 && ci.LeadByte[0])
        for (const BYTE *p = &ci.LeadByte[1]; *p; p += 2) {
            for (int c = p[-1]; c <= *p; c++) ct[128 + c] = CRT_LEADBYTE;
            if (!p[1]) break;
        }
    crt_memcpy(ct, ct + 256, 0xfe);
    crt_memcpy(lo, lo + 256, 0x7f);
    crt_memcpy(up, up + 256, 0x7f);
    if (l->ctype1_refcount && C.ic_dec1(V(l->ctype1_refcount)) == 0) {
        crt_free((uint8_t *)l->ctype1 - 254);
        crt_free((uint8_t *)l->pclmap - 128);
        crt_free((uint8_t *)l->pcumap - 128);
        crt_free(l->ctype1_refcount);
    }
    *rc = 1;
    l->ctype1_refcount = rc;
    l->pctype = ct + 128;
    l->ctype1 = ct + 127;
    l->pclmap = lo + 128;
    l->pcumap = up + 128;
    l->mb_cur_max = mcs;
    crt_free(scr);
    return 0;
fail:
    crt_free(rc);
    crt_free(ct);
    crt_free(lo);
    crt_free(up);
    r = 1;
    crt_free(scr);
    return r;
}

/* ---- getqloc ---- */

/* FUN_00507f56 (___get_qualified_locale): names (language / country / codepage) → LC_ID + the full names (in place
 * allowed); 1 ok, 0 not found / invalid. The ptd's _setloc_struct carries the state the EnumSystemLocalesA callbacks
 * fill. */
int32_t crt_get_qualified_locale(const char *names, crt_lc_id *id, char *out)
{
    crt_setloc *sl = setloc();
    if (!names) {
        sl->iLcidState |= 0x104;
        goto user_default;
    }
    sl->pchLanguage = names;
    sl->pchCountry = names + 64;
    if ((uintptr_t)names + 64 != 0 && *sl->pchCountry) crt_translate_name(R.rg_country, 22, &sl->pchCountry);
    sl->iLcidState = 0;
    if (!sl->pchLanguage || !*sl->pchLanguage) {
        if (!sl->pchCountry || !*sl->pchCountry) {
            sl->iLcidState = 0x104;
            goto user_default;
        }
        sl->bAbbrevCountry = crt_strlen(sl->pchCountry) == 3;
        C.gq_enum(R.enum_country, LCID_INSTALLED);
        if (!(sl->iLcidState & 4)) sl->iLcidState = 0;
    } else {
        if (sl->pchCountry && *sl->pchCountry) crt_get_lcid_from_langcountry(sl);
        else crt_get_lcid_from_language(sl);
        if (!sl->iLcidState && crt_translate_name(R.rg_language, 64, &sl->pchLanguage)) {
            if (sl->pchCountry && *sl->pchCountry) crt_get_lcid_from_langcountry(sl);
            else crt_get_lcid_from_language(sl);
        }
    }
    goto check;
user_default:
    sl->lcidLanguage = sl->lcidCountry = C.gq_udlcid();
check:
    if (!sl->iLcidState) return 0;
    uint32_t cp = crt_process_codepage(names ? names + 128 : 0, sl);
    if (!cp || cp == 65000 || cp == 65001 || !C.gq_validcp((uint16_t)cp) || !C.gq_validloc(sl->lcidLanguage, LCID_INSTALLED))
        return 0;
    if (id) {
        id->wLanguage = (uint16_t)sl->lcidLanguage;
        id->wCountry = (uint16_t)sl->lcidCountry;
        id->wCodePage = (uint16_t)cp;
    }
    if (!out) return 1;
    if (id->wLanguage == 0x814) {         /* retail reads *id even when id is NULL */
        if (crt_strcpy_s(out, 64, "Norwegian-Nynorsk")) crt_invoke_watson();
    } else if (!C.gq_gli(sl->lcidLanguage, LOCALE_SENGLANGUAGE, out, 64)) {
        return 0;
    }
    if (!C.gq_gli(sl->lcidCountry, LOCALE_SENGCOUNTRY, out + 64, 64)) return 0;
    crt_itoa_s((int32_t)cp, out + 128, 16, 10);
    return 1;
}

/* FUN_005079d1 (_ProcessCodePage, ECX cp / EDI sl): "" / "ACP" → the country's ANSI code page ("0" → GetACP), "OCP" →
 * its OEM code page, else the number */
uint32_t crt_process_codepage(const char *cp, crt_setloc *sl)
{
    char buf[8];
    if (!cp || !*cp || !crt_strcmp(cp, "ACP")) {
        if (!C.pc_gli2(sl->lcidCountry, LOCALE_IDEFAULTANSICODEPAGE, buf, 8)) return 0;
        if (!crt_strcmp(buf, "0")) return C.pc_acp();
        cp = buf;
    } else if (!crt_strcmp(cp, "OCP")) {
        if (!C.pc_gli1(sl->lcidCountry, LOCALE_IDEFAULTCODEPAGE, buf, 8)) return 0;
        cp = buf;
    }
    return (uint32_t)crt_atol(cp);
}

/* FUN_0050795b (TranslateName): binary search of an alias table (high = last index) with _stricmp; a hit points *name
 * at the entry's abbreviation */
int32_t crt_translate_name(const crt_rg_name *tab, int32_t high, const char **name)
{
    int32_t low = 0, r = 1;
    while (low <= high && r) {
        int32_t i = (low + high) / 2;
        r = crt_stricmp_x(*name, tab[i].name);
        if (!r) *name = tab[i].abbrev;
        else if (r < 0) high = i - 1;
        else low = i + 1;
    }
    return !r;
}

/* FUN_00507a99 (LcidFromHexString): hex digits, either case (no validation) */
uint32_t crt_lcid_from_hex(const char *s)
{
    uint32_t v = 0;
    char c;
    while ((c = *s++)) {
        if ((uint8_t)(c - 'a') <= 5) c = (char)(c - 39);
        else if ((uint8_t)(c - 'A') <= 5) c = (char)(c - 7);
        v = 16 * v + (uint32_t)(c - '0');
    }
    return v;
}

/* FUN_00507acd (GetPrimaryLen): the leading ASCII letters */
int32_t crt_get_primary_len(const char *s)
{
    int32_t n = 0;
    for (;; n++) {
        char c = *s++;
        if ((c < 'A' || c > 'Z') && (uint8_t)(c - 'a') > 25) break;
    }
    return n;
}

/* FUN_00507a75 (TestDefaultCountry): 0 for the 10 LCIDs that are not their country's default (.rdata 0x53dac8) */
int32_t crt_test_default_country(uint32_t lcid)
{
    for (int i = 0; i < 10; i++)
        if ((uint16_t)lcid == R.default_country[i]) return 0;
    return 1;
}

/* FUN_00507b80 (TestDefaultLanguage, ESI sl): the primary language's default sublanguage is this LCID, or (primary)
 * the language name was more than its primary part */
int32_t crt_test_default_language(uint32_t lcid, int32_t primary, crt_setloc *sl)
{
    char buf[120];
    if (!C.td_gli((lcid & 0x3ff) | 0x400, LOCALE_ILANGUAGE, buf, 120)) return 0;
    if (lcid == crt_lcid_from_hex(buf) || !primary) return 1;
    const char *s = sl->pchLanguage;
    return crt_get_primary_len(s) != (int32_t)crt_strlen(s);
}

/* FUN_00507ae8 / YSF_005391fc (CountryEnumProc, stdcall): the country (abbreviated or English name) matches and is its own default */
BOOL CALLBACK crt_country_enum_proc(LPSTR s)
{
    crt_setloc *sl = setloc();
    char buf[120];
    uint32_t lcid = crt_lcid_from_hex(s);
    if (!C.ce_gli(lcid, sl->bAbbrevCountry ? LOCALE_SABBREVCTRYNAME : LOCALE_SENGCOUNTRY, buf, 120)) {
        sl->iLcidState = 0;
        return TRUE;
    }
    if (!crt_stricmp_x(sl->pchCountry, buf) && crt_test_default_country(lcid)) {
        sl->iLcidState |= 4;
        sl->lcidCountry = lcid;
        sl->lcidLanguage = lcid;
    }
    return !(sl->iLcidState & 4);
}

/* FUN_00507bf4 / YSF_00539308 (LangCountryEnumProc, stdcall) */
BOOL CALLBACK crt_langcountry_enum_proc(LPSTR s)
{
    crt_setloc *sl = setloc();
    char buf[120];
    uint32_t lcid = crt_lcid_from_hex(s);
    if (!C.lc_gli(lcid, sl->bAbbrevCountry ? LOCALE_SABBREVCTRYNAME : LOCALE_SENGCOUNTRY, buf, 120)) goto fail;
    if (!crt_stricmp_x(sl->pchCountry, buf)) {
        if (!C.lc_gli(lcid, sl->bAbbrevLanguage ? LOCALE_SABBREVLANGNAME : LOCALE_SENGLANGUAGE, buf, 120)) goto fail;
        if (!crt_stricmp_x(sl->pchLanguage, buf)) {
            sl->iLcidState |= 0x304;
            sl->lcidLanguage = lcid;
            sl->lcidCountry = lcid;
        } else if (!(sl->iLcidState & 2)) {
            if (sl->iPrimaryLen && !crt_strnicmp_x(sl->pchLanguage, buf, (uint32_t)sl->iPrimaryLen)) {
                sl->iLcidState |= 2;
                sl->lcidCountry = lcid;
                if ((int32_t)crt_strlen(sl->pchLanguage) == sl->iPrimaryLen) sl->lcidLanguage = lcid;
            } else if (!(sl->iLcidState & 1) && crt_test_default_country(lcid)) {
                sl->iLcidState |= 1;
                sl->lcidCountry = lcid;
            }
        }
    }
    if ((sl->iLcidState & 0x300) == 0x300) return !(sl->iLcidState & 4);
    if (!C.lc_gli(lcid, sl->bAbbrevLanguage ? LOCALE_SABBREVLANGNAME : LOCALE_SENGLANGUAGE, buf, 120)) goto fail;
    {
        int32_t ok;
        if (!crt_stricmp_x(sl->pchLanguage, buf)) {
            sl->iLcidState |= 0x200;
            if (sl->bAbbrevLanguage) goto lang;
            if (!sl->iPrimaryLen || (int32_t)crt_strlen(sl->pchLanguage) != sl->iPrimaryLen) goto lang;
            ok = crt_test_default_language(lcid, 1, sl);
        } else {
            /* retail compares the whole name again here (0x507d81 → _stricmp, not a length-limited compare): it can
             * only fail after the full compare above did */
            if (sl->bAbbrevLanguage || !sl->iPrimaryLen || crt_stricmp_x(sl->pchLanguage, buf))
                return !(sl->iLcidState & 4);
            ok = crt_test_default_language(lcid, 0, sl);
        }
        if (!ok) return !(sl->iLcidState & 4);
    }
lang:
    sl->iLcidState |= 0x100;
    if (!sl->lcidLanguage) sl->lcidLanguage = lcid;
    return !(sl->iLcidState & 4);
fail:
    sl->iLcidState = 0;
    return TRUE;
}

/* FUN_00507dc6 / YSF_005394da (LanguageEnumProc, stdcall): the language (abbreviated: LOCALE_SABBREVLANGNAME, else the English name)
 * matches; an English-name match must be its language's default (TestDefaultLanguage); the primary-part match likewise */
BOOL CALLBACK crt_language_enum_proc(LPSTR s)
{
    crt_setloc *sl = setloc();
    char buf[120];
    uint32_t lcid = crt_lcid_from_hex(s);
    int32_t ok;
    if (!C.le_gli(lcid, sl->bAbbrevLanguage ? LOCALE_SABBREVLANGNAME : LOCALE_SENGLANGUAGE, buf, 120)) {
        sl->iLcidState = 0;
        return TRUE;
    }
    if (!crt_stricmp_x(sl->pchLanguage, buf)) {
        if (sl->bAbbrevLanguage) goto hit;
        ok = crt_test_default_language(lcid, 1, sl);
    } else {
        /* retail: the same full _stricmp again (0x507e48), not a primary-length compare — never 0 here */
        if (sl->bAbbrevLanguage || !sl->iPrimaryLen || crt_stricmp_x(sl->pchLanguage, buf)) return !(sl->iLcidState & 4);
        ok = crt_test_default_language(lcid, 0, sl);
    }
    if (!ok) return !(sl->iLcidState & 4);
hit:
    sl->iLcidState |= 4;
    sl->lcidLanguage = lcid;
    sl->lcidCountry = lcid;
    return !(sl->iLcidState & 4);
}

/* FUN_00507eb3 (GetLcidFromLangCountry, ESI sl) */
void crt_get_lcid_from_langcountry(crt_setloc *sl)
{
    sl->bAbbrevLanguage = crt_strlen(sl->pchLanguage) == 3;
    uint32_t cl = crt_strlen(sl->pchCountry);
    sl->lcidLanguage = 0;
    sl->bAbbrevCountry = cl == 3;
    sl->iPrimaryLen = sl->bAbbrevLanguage ? 2 : crt_get_primary_len(sl->pchLanguage);
    C.glc_enum(R.enum_langcountry, LCID_INSTALLED);
    int32_t st = sl->iLcidState;
    if (!(st & 0x100) || !(st & 0x200) || !(st & 7)) sl->iLcidState = 0;
}

/* FUN_00507f1a (GetLcidFromLanguage, ESI sl) */
void crt_get_lcid_from_language(crt_setloc *sl)
{
    sl->bAbbrevLanguage = crt_strlen(sl->pchLanguage) == 3;
    sl->iPrimaryLen = sl->bAbbrevLanguage ? 2 : crt_get_primary_len(sl->pchLanguage);
    C.gl_enum(R.enum_language, LCID_INSTALLED);
    if (!(sl->iLcidState & 4)) sl->iLcidState = 0;
}
