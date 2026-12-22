/* crt_locale.h — the locale / ctype / mbcs / number-parsing part of retail's VC9 libcmt (see crt_core.h for the rules):
 * setlocale and its chain (expandlocale, the qualified-locale resolution over EnumSystemLocalesA, the per-category
 * __init_* builders), the reference counting of threadlocinfo, the multibyte code page (_setmbcp, __initmbctable), the
 * a_str / a_map / a_loc wrappers (__crtGetStringTypeA, __crtLCMapStringA, __crtGetLocaleInfoA), the ctype queries
 * (_isctype_l, _tolower_l), _stricmp, _mbschr / _mbsrchr / _ismbblead, strtol / atol.
 *
 * What retail does with it (WinMain 0x40ac10: setlocale(LC_ALL, "jpn")), see the finding at crt_locale.c's top:
 *  - the thread / global threadlocinfo becomes "Japanese_Japan.932": lc_codepage 932, mb_cur_max 2, pctype / pclmap /
 *    pcumap rebuilt from GetStringTypeW / LCMapStringW over cp932 (lead bytes 0x81..0x9F, 0xE0..0xFC = _LEADBYTE only);
 *    __locale_changed (0x5e6d4c) = 1 from then on, so _stricmp / strtol / atol take the locale paths;
 *  - the threadmbcinfo (_mbctype: _mbschr, _mbsrchr, _ismbblead, _mbsupr) is NOT touched: it stays what
 *    __initmbctable's _setmbcp(_MB_CP_ANSI) built from GetACP() (the box's ANSI code page; 1252 → SBCS).
 *
 * Layouts: VC9 threadlocinfo (0xd8), threadmbcinfo (0x220), _setloc_struct (the ptd at +0x9c), lconv (0x30), __lc_time_data
 * (0xb8). Every pointer field is a retail 32-bit address (the CRT runs in the 32-bit image only). */
#pragma once
#include <stdint.h>
#include <windows.h>
#include "crt_core.h"

/* ---- layouts ---- */
typedef struct crt_lc_id { uint16_t wLanguage, wCountry, wCodePage; } crt_lc_id;
typedef struct crt_lc_cat {
    char *locale;                         /* "C" = the shared literal (refs.clocale, 0x56cd38): never freed / refcounted */
    uint16_t *wlocale;
    int32_t *refcount;                    /* the malloc'ed block: refcount, then the name (locale = block + 4) */
    int32_t *wrefcount;
} crt_lc_cat;
typedef struct crt_locinfo {              /* threadlocinfo */
    int32_t refcount;                     /* +0x00 */
    uint32_t lc_codepage;                 /* +0x04 */
    uint32_t lc_collate_cp;               /* +0x08 */
    uint32_t lc_handle[6];                /* +0x0C LCIDs (MAKELCID(wLanguage, SORT_DEFAULT)) per category */
    crt_lc_id lc_id[6];                   /* +0x24 */
    crt_lc_cat lc_category[6];            /* +0x48 */
    int32_t lc_clike;                     /* +0xA8 */
    int32_t mb_cur_max;                   /* +0xAC */
    int32_t *lconv_intl_refcount;         /* +0xB0 */
    int32_t *lconv_num_refcount;          /* +0xB4 */
    int32_t *lconv_mon_refcount;          /* +0xB8 */
    char **lconv;                         /* +0xBC struct lconv (12 dwords: 10 char *, 8 chars) */
    int32_t *ctype1_refcount;             /* +0xC0 */
    uint16_t *ctype1;                     /* +0xC4 the 0x180-entry block + 127 (index −1 .. 255 = 0x17f entries used) */
    const uint16_t *pctype;               /* +0xC8 [c] for c = −1 .. 255 */
    const uint8_t *pclmap;                /* +0xCC tolower map */
    const uint8_t *pcumap;                /* +0xD0 toupper map */
    uint32_t *lc_time_curr;               /* +0xD4 __lc_time_data: 43 char *, ww_lcid +0xAC, ww_caltype +0xB0, refcount +0xB4 */
} crt_locinfo;
typedef struct crt_mbcinfo {              /* threadmbcinfo */
    int32_t refcount;                     /* +0x000 */
    uint32_t mbcodepage;                  /* +0x004 */
    int32_t ismbcodepage;                 /* +0x008 */
    uint32_t mblcid;                      /* +0x00C */
    uint16_t mbulinfo[6];                 /* +0x010 */
    uint8_t mbctype[257];                 /* +0x01C [c + 1]: _M1 4 lead, _M2 8 trail, _SBUP 0x10, _SBLOW 0x20 */
    uint8_t mbcasemap[256];               /* +0x11D */
    uint8_t pad[3];
} crt_mbcinfo;
typedef struct crt_localeinfo { crt_locinfo *locinfo; crt_mbcinfo *mbcinfo; } crt_localeinfo;   /* _locale_tstruct */
typedef struct crt_locupd {               /* _LocaleUpdate (its ctor FUN_004f6fcf; the dtor is inlined at every caller) */
    crt_localeinfo loc;
    uint8_t *ptd;
    char updated;
} crt_locupd;
typedef struct crt_setloc {               /* _setloc_struct, in the ptd at +0x9c (PTD_SETLOC_DATA) */
    const char *pchLanguage;              /* +0x00 */
    const char *pchCountry;               /* +0x04 */
    int32_t iLcidState;                   /* +0x08 bits: 1 / 2 partial, 4 full match, 0x100 country, 0x200 language */
    int32_t iPrimaryLen;                  /* +0x0C */
    int32_t bAbbrevLanguage;              /* +0x10 */
    int32_t bAbbrevCountry;               /* +0x14 */
    uint32_t lcidLanguage;                /* +0x18 */
    uint32_t lcidCountry;                 /* +0x1C */
    crt_lc_id cacheid;                    /* +0x20 */
    uint32_t cachecp;                     /* +0x28 */
    char cachein[131];                    /* +0x2C (ptd +0xc8: _initptd's 'C') */
    char cacheout[131];                   /* +0xAF (ptd +0x14b: _initptd's 'C') */
} crt_setloc;
typedef struct crt_loc_c { uint32_t id; int32_t is_clike; } crt_loc_c;   /* _is_ctype_compatible, ptd +0x1d0 [5] */
enum { PTD_SETLOC_DATA = 0x9c, PTD_LOC_C = 0x1d0 };
enum { CRT_LC_ALL = 0, CRT_LC_COLLATE, CRT_LC_CTYPE, CRT_LC_MONETARY, CRT_LC_NUMERIC, CRT_LC_TIME };
enum { CRT_MAX_LC_LEN = 0x83, CRT_LOCALE_ALL_LEN = 0x351 };   /* 131; _setlocale_get_all's string (block 0x355) */
enum { CRT_UPPER = 1, CRT_LOWER = 2, CRT_DIGIT = 4, CRT_SPACE = 8, CRT_ALPHA = 0x103, CRT_LEADBYTE = 0x8000 };
enum { CRT_EILSEQ = 42 };

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(crt_locinfo) == 0xd8 && __builtin_offsetof(crt_locinfo, lc_id) == 0x24 &&
               __builtin_offsetof(crt_locinfo, lc_category) == 0x48 && __builtin_offsetof(crt_locinfo, lc_clike) == 0xa8 &&
               __builtin_offsetof(crt_locinfo, pctype) == 0xc8 && __builtin_offsetof(crt_locinfo, lc_time_curr) == 0xd4,
               "crt_locinfo");
_Static_assert(sizeof(crt_mbcinfo) == 0x220 && __builtin_offsetof(crt_mbcinfo, mbctype) == 0x1c &&
               __builtin_offsetof(crt_mbcinfo, mbcasemap) == 0x11d, "crt_mbcinfo");
_Static_assert(sizeof(crt_setloc) == 0x134 && __builtin_offsetof(crt_setloc, cacheid) == 0x20 &&
               __builtin_offsetof(crt_setloc, cachecp) == 0x28 && __builtin_offsetof(crt_setloc, cachein) == 0x2c &&
               __builtin_offsetof(crt_setloc, cacheout) == 0xaf, "crt_setloc");
_Static_assert(sizeof(crt_locupd) == 16, "crt_locupd");
#endif

/* ---- retail's locale globals (retail VA; crt_bind_locale.inc binds them) ---- */
typedef struct crt_rg_name { const char *name; char abbrev[4]; } crt_rg_name;   /* __rg_language / __rg_country */
typedef struct crt_cpinfo_rg {            /* __rgcode_page_info[5] */
    int32_t code_page;
    uint16_t mbulinfo[6];
    uint8_t rgrange[4][8];
} crt_cpinfo_rg;
typedef struct crt_locale_refs {
    int32_t *globallocalestatus;          /* 0x56cd30 __globallocalestatus (0xfffffffe) */
    const char *clocale;                  /* 0x56cd38 "C" (__clocalestr) */
    crt_locinfo **ptlocinfo;              /* 0x56ce18 __ptlocinfo (crt_core.c uses this one too) */
    crt_locinfo *initiallocinfo;          /* 0x56cd40 __initiallocinfo */
    crt_localeinfo *initiallocalestructinfo;   /* 0x56ce20 {__initiallocinfo, __initialmbcinfo} (atol / strtol before setlocale) */
    crt_mbcinfo **ptmbcinfo;              /* 0x56cc38 __ptmbcinfo */
    crt_mbcinfo *initialmbcinfo;          /* 0x56c810 __initialmbcinfo */
    int32_t *locale_changed;              /* 0x5e6d4c __locale_changed */
    /* the legacy globals _sync_legacy_variables_lk / _setmbcp keep in step */
    uint32_t *lc_codepage;                /* 0x5e7570 __lc_codepage */
    uint32_t *lc_collate_cp;              /* 0x5e7574 __lc_collate_cp */
    uint32_t *lc_handle;                  /* 0x5e7558 __lc_handle[6] */
    int32_t *lc_clike;                    /* 0x56ce1c */
    uint32_t **lc_time_curr;              /* 0x56cf50 __lc_time_curr */
    char ***lconv;                        /* 0x56cf88 __lconv */
    const uint16_t **pctype;              /* 0x56ce90 _pctype */
    int32_t *mb_cur_max;                  /* 0x56cf8c __mb_cur_max */
    uint32_t *mbcodepage;                 /* 0x5e754c __mbcodepage */
    int32_t *ismbcodepage;                /* 0x5e7550 __ismbcodepage */
    uint32_t *mblcid;                     /* 0x5e7554 __mblcid */
    uint16_t *mbulinfo;                   /* 0x5e7540 __mbulinfo[5] (_setmbcp copies 5) */
    uint8_t *mbctype;                     /* 0x56ca30 _mbctype[257] */
    uint8_t *mbcasemap;                   /* 0x56cb38 _mbcasemap[256] */
    int32_t *fsystemset;                  /* 0x5e753c fSystemSet (getSystemCP) */
    const uint8_t *rgctypeflag;           /* 0x56cc3c __rgctypeflag[4] = 1 2 4 8 */
    const crt_cpinfo_rg *rgcode_page_info;   /* 0x56cc40 [5]: 932 936 949 950 1361 */
    /* "C" tables and objects */
    char **lconv_c;                       /* 0x56cf58 __lconv_c (decimal_point 0x56cf54 ".", the rest 0x5e7584 "") */
    uint32_t *lc_time_c;                  /* 0x56ce98 __lc_time_c */
    const uint16_t *ctype_c;              /* .rdata 0x53cac0 the C pctype (index −1 at 0x53cabe) */
    const uint8_t *clmap_c;               /* .rdata 0x53cf48 */
    const uint8_t *cumap_c;               /* .rdata 0x53d0c8 */
    const uint16_t **ctype_loc_style;     /* 0x56c370 → .rdata 0x53ccc4 (set_cat: the C locale's ctype1 for 1..0x7f) */
    const char *first_127char;            /* .rdata 0x53c0d0 bytes 1..0x7f */
    const char *const *catname;           /* .rdata 0x53c088 __lc_category[6]: { catname, "C", init } (stride 12 bytes) */
    const crt_rg_name *rg_language;       /* .rdata 0x53d808 [65] */
    const crt_rg_name *rg_country;        /* .rdata 0x53da10 [23] */
    const uint16_t *default_country;      /* .rdata 0x53dac8 [10] (TestDefaultCountry) */
    const uint16_t *wtest;                /* .rdata 0x53daf8 L"" (the W-API probes) */
    uint16_t *lcdata_w;                   /* 0x5e7094 __getlocaleinfo's 4-wchar buffer (LCData, to 0x5e709c) */
    int32_t *gst_mode;                    /* 0x5e7588 __crtGetStringTypeA's f_use (1 W, 2 A) */
    int32_t *lcmap_mode;                  /* 0x5e76b4 __crtLCMapStringA's f_use */
    int32_t *gli_mode;                    /* 0x5e773c __crtGetLocaleInfoA's f_use */
    /* the EnumSystemLocalesA callbacks handed to the OS (port defaults: the ports; retail 0x507dc6 / 0x507ae8 / 0x507bf4) */
    LOCALE_ENUMPROCA enum_language;
    LOCALE_ENUMPROCA enum_country;
    LOCALE_ENUMPROCA enum_langcountry;
} crt_locale_refs;
extern crt_locale_refs g_crtloc;

typedef struct crt_locale_calls {         /* one per retail call site (or per register load of an IAT slot: retail reads
                                           * the slot once and calls the register at every site listed) — rhost: the IAT */
    /* ___addlocaleref 0x4f9299 */
    LONG (WINAPI *alr_inc)(LONG volatile *);         /* 0x4f92a0 esi = [0x52b278] InterlockedIncrement; sites 0x4f92ab
                                                      * (depth 0x14), 0x4f92b8 .. 0x4f9321 (0x10) */
    /* ___removelocaleref 0x4f9328 */
    LONG (WINAPI *rlr_dec)(LONG volatile *);         /* 0x4f933b esi = [0x52b268] InterlockedDecrement; 0x4f9342 .. 0x4f93b8
                                                      * (0x14) */
    /* __setlocale_get_all 0x4f98b2 */
    LONG (WINAPI *ga_dec1)(LONG volatile *);         /* 0x4f9997 ebx = [0x52b268]; 0x4f99a2, 0x4f99b9 (0x24) */
    LONG (WINAPI *ga_dec2)(LONG volatile *);         /* 0x4f99e8 edi = [0x52b268]; 0x4f99f6, 0x4f9a0d (0x24) */
    /* __setlocale_set_cat 0x4f9c60 */
    LONG (WINAPI *sc_dec)(LONG volatile *);          /* 0x4f9f1a → [0x52b268]; 0x1d0 */
    /* ___getlocaleinfo 0x4feef8 */
    DWORD (WINAPI *gli_err)(void);                   /* 0x4fef58 → [0x52b234] GetLastError; 0xa4 */
    /* setSBUpLow 0x503877 */
    BOOL (WINAPI *sul_cpinfo)(UINT, LPCPINFO);       /* 0x503898 → [0x52b1bc] GetCPInfo; 0x530 */
    /* ___updatetmbcinfo 0x503a0a */
    LONG (WINAPI *um_dec)(LONG volatile *);          /* 0x503a63 → [0x52b268]; 0xc */
    LONG (WINAPI *um_inc)(LONG volatile *);          /* 0x503a8e → [0x52b278]; 0xc */
    /* getSystemCP 0x503aae */
    UINT (WINAPI *gs_oemcp)(void);                   /* 0x503ad7 → [0x52b1b4] GetOEMCP; 0x18 */
    UINT (WINAPI *gs_acp)(void);                     /* 0x503afa → [0x52b1b8] GetACP; 0x18 */
    /* __setmbcp_nolock 0x503b2a */
    BOOL (WINAPI *sm_valid)(UINT);                   /* 0x503b9d → [0x52b1b0] IsValidCodePage; 0x34 */
    BOOL (WINAPI *sm_cpinfo)(UINT, LPCPINFO);        /* 0x503bb0 → [0x52b1bc] GetCPInfo; 0x38 */
    /* _setmbcp 0x503d4d */
    LONG (WINAPI *sp_dec1)(LONG volatile *);         /* 0x503dc3 → [0x52b268]; 0xc */
    LONG (WINAPI *sp_inc)(LONG volatile *);          /* 0x503de2 edi = [0x52b278]; 0x503de8, 0x503e9e (0xc) */
    LONG (WINAPI *sp_dec2)(LONG volatile *);         /* 0x503e7a → [0x52b268]; 0xc */
    /* ___init_time 0x505c8a */
    LONG (WINAPI *it_dec)(LONG volatile *);          /* 0x505cf4 → [0x52b268]; 0x14 */
    /* ___init_numeric 0x505d7b */
    LONG (WINAPI *in_dec)(LONG volatile *);          /* 0x505eed esi = [0x52b268]; 0x505ef8, 0x505f05 (0x2c) */
    /* ___init_monetary 0x506006 */
    LONG (WINAPI *im_dec1)(LONG volatile *);         /* 0x50627a → [0x52b268]; 0x24 */
    LONG (WINAPI *im_dec2)(LONG volatile *);         /* 0x50628b → [0x52b268]; 0x24 */
    /* ___init_ctype 0x5062cc */
    BOOL (WINAPI *ic_cpinfo)(UINT, LPCPINFO);        /* 0x5063b5 → [0x52b1bc] GetCPInfo; 0x64 */
    LONG (WINAPI *ic_dec1)(LONG volatile *);         /* 0x50655f → [0x52b268]; 0x60 */
    LONG (WINAPI *ic_dec2)(LONG volatile *);         /* 0x506627 → [0x52b268]; 0x60 */
    /* _ProcessCodePage 0x5079d1 */
    int (WINAPI *pc_gli1)(LCID, LCTYPE, LPSTR, int); /* 0x507a1c → [0x52b198] GetLocaleInfoA (LOCALE_IDEFAULTCODEPAGE); 0x24 */
    int (WINAPI *pc_gli2)(LCID, LCTYPE, LPSTR, int); /* 0x507a4b → [0x52b198] (LOCALE_IDEFAULTANSICODEPAGE); 0x24 */
    UINT (WINAPI *pc_acp)(void);                     /* 0x507a6d → [0x52b1b8] GetACP; 0x14 */
    /* CountryEnumProc 0x507ae8 */
    int (WINAPI *ce_gli)(LCID, LCTYPE, LPSTR, int);  /* 0x507b2e → [0x52b198]; 0x98 */
    /* TestDefaultLanguage 0x507b80 */
    int (WINAPI *td_gli)(LCID, LCTYPE, LPSTR, int);  /* 0x507bab → [0x52b198]; 0x94 */
    /* LangCountryEnumProc 0x507bf4 */
    int (WINAPI *lc_gli)(LCID, LCTYPE, LPSTR, int);  /* 0x507c20 ebx = [0x52b198]; 0x507c41, 0x507c82, 0x507d25 (0x9c) */
    /* LanguageEnumProc 0x507dc6 */
    int (WINAPI *le_gli)(LCID, LCTYPE, LPSTR, int);  /* 0x507e0c → [0x52b198]; 0x98 */
    /* GetLcidFromLangCountry 0x507eb3 / GetLcidFromLanguage 0x507f1a */
    BOOL (WINAPI *glc_enum)(LOCALE_ENUMPROCA, DWORD);   /* 0x507efa → [0x52b194] EnumSystemLocalesA; 8 */
    BOOL (WINAPI *gl_enum)(LOCALE_ENUMPROCA, DWORD);    /* 0x507f45 → [0x52b194]; 8 */
    /* ___get_qualified_locale 0x507f56 */
    BOOL (WINAPI *gq_enum)(LOCALE_ENUMPROCA, DWORD);    /* 0x508022 → [0x52b194] (CountryEnumProc); 0x18 */
    LCID (WINAPI *gq_udlcid)(void);                  /* 0x50803b → [0x52b19c] GetUserDefaultLCID; 0x10 */
    BOOL (WINAPI *gq_validcp)(UINT);                 /* 0x50808c → [0x52b1b0] IsValidCodePage; 0x14 */
    BOOL (WINAPI *gq_validloc)(LCID, DWORD);         /* 0x50809f → [0x52b190] IsValidLocale; 0x18 */
    int (WINAPI *gq_gli)(LCID, LCTYPE, LPSTR, int);  /* 0x5080ce edi = [0x52b198]; 0x50810e, 0x508122 (0x20) */
    /* __crtGetStringTypeA_stat 0x50ad3d */
    BOOL (WINAPI *gst_w1)(DWORD, LPCWSTR, int, LPWORD);   /* 0x50ad6c → [0x52b188] GetStringTypeW (the probe); 0x28 */
    DWORD (WINAPI *gst_err)(void);                   /* 0x50ad7e → [0x52b234] GetLastError; 0x18 */
    int (WINAPI *gst_mb2w)(UINT, DWORD, LPCSTR, int, LPWSTR, int);   /* 0x50adc2 esi = [0x52b200] MultiByteToWideChar;
                                                      * 0x50ade3, 0x50ae4d (0x30) */
    BOOL (WINAPI *gst_w2)(DWORD, LPCWSTR, int, LPWORD);   /* 0x50ae5b → [0x52b188]; 0x28 */
    BOOL (WINAPI *gst_a)(LCID, DWORD, LPCSTR, int, LPWORD);   /* 0x50aed0 → [0x52b18c] GetStringTypeA; 0x2c */
    /* __crtLCMapStringA_stat 0x511e43 */
    int (WINAPI *lm_w1)(LCID, DWORD, LPCWSTR, int, LPWSTR, int);   /* 0x511e75 → [0x52b160] LCMapStringW (probe); 0x3c */
    DWORD (WINAPI *lm_err)(void);                    /* 0x511e87 → [0x52b234]; 0x24 */
    int (WINAPI *lm_mb2w)(UINT, DWORD, LPCSTR, int, LPWSTR, int);   /* 0x511ef2 esi = [0x52b200]; 0x511f13, 0x511f7f (0x3c) */
    int (WINAPI *lm_w2)(LCID, DWORD, LPCWSTR, int, LPWSTR, int);    /* 0x511f89 esi = [0x52b160]; 0x511f9b, 0x511fd5 (0x3c) */
    int (WINAPI *lm_w3)(LCID, DWORD, LPCWSTR, int, LPWSTR, int);    /* 0x512039 → [0x52b160]; 0x3c */
    int (WINAPI *lm_wc2mb)(UINT, DWORD, LPCWSTR, int, LPSTR, int, LPCSTR, LPBOOL);   /* 0x51205c → [0x52b128]
                                                      * WideCharToMultiByte; 0x44 */
    int (WINAPI *lm_a1)(LCID, DWORD, LPCSTR, int, LPSTR, int);   /* 0x5120da esi = [0x52b164] LCMapStringA; 0x5120ec,
                                                      * 0x51215e (0x3c) */
    int (WINAPI *lm_a2)(LCID, DWORD, LPCSTR, int, LPSTR, int);   /* 0x5121ab → [0x52b164]; 0x3c */
    /* LocaleInfoQuery 0x518e00 */
    int (WINAPI *liq_w)(LCID, LCTYPE, LPWSTR, int);  /* 0x518e1f → [0x52b15c] GetLocaleInfoW; 0x24 */
    /* __crtGetLocaleInfoA_stat 0x518e34 */
    int (WINAPI *gla_w)(LCID, LCTYPE, LPWSTR, int);  /* 0x518e4b ebx = [0x52b15c]; 0x518e60, 0x518eb5, 0x518f1e (0x28) */
    DWORD (WINAPI *gla_err)(void);                   /* 0x518e6e → [0x52b234]; 0x18 */
    int (WINAPI *gla_wc2mb)(UINT, DWORD, LPCWSTR, int, LPSTR, int, LPCSTR, LPBOOL);   /* 0x518f3c → [0x52b128]; 0x38 */
    int (WINAPI *gla_a)(LCID, LCTYPE, LPSTR, int);   /* 0x518f5b → [0x52b198] GetLocaleInfoA; 0x28 */
    /* GetLocaleAnsiCodePage 0x51e56b */
    int (WINAPI *gac_gli)(LCID, LCTYPE, LPSTR, int); /* 0x51e58f → [0x52b198]; 0x20 */
    /* ConvertCodePage 0x51e5b4 */
    BOOL (WINAPI *cc_cpinfo)(UINT, LPCPINFO);        /* 0x51e5f4 esi = [0x52b1bc]; 0x51e5ff, 0x51e618 (0x4c) */
    int (WINAPI *cc_mb2w)(UINT, DWORD, LPCSTR, int, LPWSTR, int);   /* 0x51e601 ebx = [0x52b200]; 0x51e676, 0x51e6c5 (0x5c) */
    int (WINAPI *cc_wc2mb1)(UINT, DWORD, LPCWSTR, int, LPSTR, int, LPCSTR, LPBOOL);   /* 0x51e6e0 → [0x52b128]; 0x64 */
    int (WINAPI *cc_wc2mb2)(UINT, DWORD, LPCWSTR, int, LPSTR, int, LPCSTR, LPBOOL);   /* 0x51e6ef ebx = [0x52b128];
                                                      * 0x51e706, 0x51e72b (0x64) */
    /* __initptd's InterlockedIncrement of the mbcinfo (0x4feacd) is the core's (crt_core.c) */
} crt_locale_calls;
extern crt_locale_calls g_crtloc_calls;

/* ---- core functions this module needs beyond crt_core.h's list (the parent provides them) ---- */
__attribute__((noreturn)) void crt_invoke_watson(void);   /* FUN_004fbd81 _invoke_watson(NULL, NULL, NULL, 0, 0): the *_s
                                                            * failure retail's locale code treats as fatal */
/* the stdio fork's itoa (FUN_0051e3b4 _itoa_s → xtoa_s 0x51e2d7) */
int32_t crt_itoa_s(int32_t v, char *buf, uint32_t n, int32_t radix);

/* the _malloca emulation retail's a_str / a_map / a_loc / ConvertCodePage use: n = bytes incl. the 8-byte header; above
 * 0x400 crt_malloc (marker 0xDDDD: _freea frees it), else the stack (0xCCCC); the pointer returned is header + 8 */
static inline void *crt_malloca_mark(void *p, uint32_t m)
{
    if (!p) return 0;
    *(uint32_t *)p = m;
    return (uint8_t *)p + 8;
}
#define CRT_MALLOCA(n) ((uint32_t)(n) > 0x400u ? crt_malloca_mark(crt_malloc((uint32_t)(n)), 0xddddu) \
                                               : crt_malloca_mark(__builtin_alloca((uint32_t)(n)), 0xccccu))

/* ---- locale core (crt_locale.c) ---- */
crt_locupd *crt_locale_update(crt_locupd *u, const crt_localeinfo *loc);   /* FUN_004f6fcf */
static inline void crt_locale_update_end(crt_locupd *u)   /* the inlined ~_LocaleUpdate */
{
    if (u->updated) PTD32(u->ptd, PTD_OWNLOCALE) &= ~2u;
}
int32_t crt_addlocaleref(crt_locinfo *l);                 /* FUN_004f9299 */
crt_locinfo *crt_removelocaleref(crt_locinfo *l);         /* FUN_004f9328 */
void crt_freetlocinfo(crt_locinfo *l);                    /* FUN_004f9150 */
crt_locinfo *crt_copytlocinfo_nolock(crt_locinfo *to, crt_locinfo *from);   /* FUN_004f93c1 */
crt_locinfo *crt_updatetlocinfoEx_nolock(crt_locinfo **pp, crt_locinfo *l); /* FUN_004f93e7 */
crt_locinfo *crt_updatetlocinfo(void);                    /* FUN_004f9425 */
void crt_sync_legacy_variables_lk(void);                  /* FUN_004f9505 */
void crt_strcats(char *d, uint32_t n, int32_t count, ...);   /* FUN_004f96dc */
int32_t crt_lc_strtolc(char *names, const char *s);       /* FUN_004f971c (names: language[64] country[64] codepage[16]) */
void crt_lc_lctostr(char *d, uint32_t n, const char *names);   /* FUN_004f9845 */
char *crt_setlocale_get_all(crt_locinfo *l);              /* FUN_004f98b2 */
char *crt_expandlocale(const char *s, char *out, uint32_t n, crt_lc_id *id, uint32_t *cp);   /* FUN_004f9a2f */
char *crt_setlocale_set_cat(crt_locinfo *l, int32_t cat, const char *s);   /* FUN_004f9c60 */
char *crt_setlocale_nolock(crt_locinfo *l, int32_t cat, const char *s);    /* FUN_004f9f62 */
char *crt_setlocale(int32_t cat, const char *s);          /* FUN_004fa27d */
extern uint32_t g_crt_setlocale_esp;                      /* retail's ESP at setlocale's entry, 0 none (crt_locale.c) */
int32_t crt_init_dummy(crt_locinfo *l);                   /* FUN_004f96d9 (LC_ALL) / 0x506725 (LC_COLLATE): return 0 */
int32_t crt_get_lc_time(crt_locinfo *l, uint32_t *t);     /* FUN_005056da */
void crt_free_lc_time(uint32_t *t);                       /* FUN_00505af5 */
int32_t crt_init_time(crt_locinfo *l);                    /* FUN_00505c8a */
void crt_free_lconv_num(char **lc);                       /* FUN_00505d36 */
int32_t crt_init_numeric(crt_locinfo *l);                 /* FUN_00505d7b */
void crt_free_lconv_mon(char **lc);                       /* FUN_00505f78 */
int32_t crt_init_monetary(crt_locinfo *l);                /* FUN_00506006 */
int32_t crt_init_ctype(crt_locinfo *l);                   /* FUN_005062cc */
int32_t crt_getlocaleinfo(const crt_localeinfo *loc, int32_t type, LCID lcid, LCTYPE what, void *out);   /* FUN_004feef8 */
/* getqloc */
int32_t crt_get_qualified_locale(const char *names, crt_lc_id *id, char *out);   /* FUN_00507f56 */
uint32_t crt_process_codepage(const char *cp, crt_setloc *sl);   /* FUN_005079d1 */
int32_t crt_translate_name(const crt_rg_name *tab, int32_t high, const char **name);   /* FUN_0050795b */
uint32_t crt_lcid_from_hex(const char *s);                /* FUN_00507a99 */
int32_t crt_get_primary_len(const char *s);               /* FUN_00507acd */
int32_t crt_test_default_country(uint32_t lcid);          /* FUN_00507a75 */
int32_t crt_test_default_language(uint32_t lcid, int32_t primary, crt_setloc *sl);   /* FUN_00507b80 */
BOOL CALLBACK crt_country_enum_proc(LPSTR s);             /* FUN_00507ae8 */
BOOL CALLBACK crt_langcountry_enum_proc(LPSTR s);         /* FUN_00507bf4 */
BOOL CALLBACK crt_language_enum_proc(LPSTR s);            /* FUN_00507dc6 */
void crt_get_lcid_from_langcountry(crt_setloc *sl);       /* FUN_00507eb3 */
void crt_get_lcid_from_language(crt_setloc *sl);          /* FUN_00507f1a */

/* ---- mbcs (crt_mbcs.c) ---- */
uint32_t crt_cp_to_lcid(uint32_t cp);                     /* FUN_005037e4 */
void crt_set_sbcs(crt_mbcinfo *m);                        /* FUN_00503813 */
void crt_set_sb_up_low(crt_mbcinfo *m);                   /* FUN_00503877 */
crt_mbcinfo *crt_updatetmbcinfo(void);                    /* FUN_00503a0a */
uint32_t crt_get_system_cp(int32_t cp);                   /* FUN_00503aae */
int32_t crt_setmbcp_nolock(int32_t cp, crt_mbcinfo *m);   /* FUN_00503b2a */
int32_t crt_setmbcp(int32_t cp);                          /* FUN_00503d4d */
int32_t crt_initmbctable(void);                           /* FUN_00503ee7 __initmbctable */
unsigned char *crt_mbschr_l(const unsigned char *s, uint32_t c, const crt_localeinfo *loc);    /* FUN_004f7067 */
unsigned char *crt_mbschr(const unsigned char *s, uint32_t c);                                  /* FUN_004f7123 */
unsigned char *crt_mbsrchr_l(const unsigned char *s, uint32_t c, const crt_localeinfo *loc);   /* FUN_004f713a */
unsigned char *crt_mbsrchr(const unsigned char *s, uint32_t c);                                 /* FUN_004f71f6 */
int32_t crt_x_ismbbtype_l(const crt_localeinfo *loc, uint32_t c, int32_t cmask, int32_t kmask);  /* FUN_0051fe01 */
int32_t crt_ismbblead(uint32_t c);                        /* FUN_0052000d */
int32_t crt_ismbblead_l(uint32_t c, const crt_localeinfo *loc);                                 /* FUN_0051fff4 */
char *crt_strtok_s(char *s, const char *delim, char **ctx);                                     /* FUN_005200be */
unsigned char *crt_mbstok_s_l(unsigned char *s, const unsigned char *delim, unsigned char **ctx, const crt_localeinfo *loc);   /* FUN_005110b3 */
unsigned char *crt_mbstok_l(unsigned char *s, const unsigned char *delim, const crt_localeinfo *loc);   /* FUN_004fc23d */
unsigned char *crt_mbstok(unsigned char *s, const unsigned char *delim);                        /* FUN_004fc25e */

/* ---- ctype / string / number (crt_ctype.c) ---- */
int32_t crt_crtGetStringTypeA_stat(crt_localeinfo *loc, DWORD type, const char *s, int32_t n, uint16_t *out, uint32_t cp,
                                   LCID lcid, int32_t err);                  /* FUN_0050ad3d (ECX loc) */
int32_t crt_crtGetStringTypeA(const crt_localeinfo *loc, DWORD type, const char *s, int32_t n, uint16_t *out, uint32_t cp,
                              LCID lcid, int32_t err);                       /* FUN_0050aef7 */
int32_t crt_crtLCMapStringA_stat(crt_localeinfo *loc, LCID lcid, DWORD flags, const char *s, int32_t n, void *d,
                                 int32_t dn, uint32_t cp, int32_t err);      /* FUN_00511e43 (ECX loc) */
int32_t crt_crtLCMapStringA(const crt_localeinfo *loc, LCID lcid, DWORD flags, const char *s, int32_t n, void *d,
                            int32_t dn, uint32_t cp, int32_t err);           /* FUN_005121e8 */
int32_t crt_crtGetLocaleInfoA_stat(crt_localeinfo *loc, LCID lcid, LCTYPE what, char *d, int32_t dn, uint32_t cp);   /* FUN_00518e34 */
int32_t crt_crtGetLocaleInfoA(const crt_localeinfo *loc, LCID lcid, LCTYPE what, char *d, int32_t dn, uint32_t cp);  /* FUN_00518f73 */
int32_t crt_crtGetLocaleInfoW(const crt_localeinfo *loc, LCID lcid, LCTYPE what, uint16_t *d, int32_t dn);          /* FUN_00518e00 */
int32_t crt_get_locale_ansi_cp(LCID lcid);                /* FUN_0051e56b (−1 failure) */
char *crt_convert_codepage(uint32_t from, uint32_t to, const char *s, int32_t *n, char *d, int32_t dn);   /* FUN_0051e5b4 */
int32_t crt_isctype_l(int32_t c, int32_t mask, const crt_localeinfo *loc);   /* FUN_0050f4cc */
int32_t crt_isleadbyte_l(int32_t c, const crt_localeinfo *loc);              /* FUN_005124c0 */
int32_t crt_isdigit_l(int32_t c, const crt_localeinfo *loc);                 /* FUN_0051892e */
int32_t crt_isdigit(int32_t c);                           /* FUN_0051897f */
int32_t crt_tolower_l(int32_t c, const crt_localeinfo *loc);                 /* FUN_004fd08d */
int32_t crt_ascii_stricmp(const char *a, const char *b);  /* FUN_004f8cdf */
int32_t crt_stricmp_l(const char *a, const char *b, const crt_localeinfo *loc);   /* FUN_004f8d18 */
int32_t crt_stricmp_x(const char *a, const char *b);      /* FUN_004f8ded _stricmp (src/crt.c crt_stricmp: its locale-free twin for non-NULL strings, host tests) */
uint32_t crt_strtoxl(const crt_localeinfo *loc, const char *s, const char **end, int32_t base, int32_t flags);   /* FUN_004fca3e */
int32_t crt_strtol(const char *s, char **end, int32_t base);   /* FUN_004fcc6d */
int32_t crt_atol(const char *s);                          /* FUN_004f6bab */
double crt_atof_l(const char *s, const crt_localeinfo *loc);   /* FUN_004fbb5d (the core: crt_fltin.c) */
double crt_atof(const char *s);                            /* FUN_004fbc08 */
int32_t crt_strncmp(const char *a, const char *b, uint32_t n);   /* FUN_0050af39 */
int32_t crt_strnicmp_x(const char *a, const char *b, uint32_t n);   /* FUN_004fdf16 _strnicmp (unreached) */
int32_t crt_strnicmp_l(const char *a, const char *b, uint32_t n, const crt_localeinfo *loc);   /* FUN_004fde24 */
int32_t crt_ascii_strnicmp(const char *a, const char *b, uint32_t n);   /* FUN_005130f0 (±1) */
char *crt_strpbrk(const char *s, const char *set);        /* FUN_0050b000 */
