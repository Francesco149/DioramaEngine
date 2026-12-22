/* mbcs.c — see mbcs.h. The table build follows VC9's mbctype.c (setSBUpLow): every single
 * byte classified with GetStringTypeA(CT_CTYPE1) and mapped with LCMapStringA in the code
 * page; lead-byte ranges from GetCPInfo. The host build (unit tests) carries fixed tables
 * for code pages 1252 and 932 instead. */
#include "mbcs.h"
#include "win32.h"
#include <string.h>

static uint32_t g_cp;
static uint8_t g_lead[256];       /* 1 = DBCS lead byte */
static uint8_t g_upper[256];      /* single-byte upper-case map (identity where no case) */

#ifdef _WIN32
static LCID g_lcid;               /* VC9 mbctype.c: the known DBCS pages carry an LCID, others 0 */
static LCID cp_lcid(uint32_t cp)
{
    switch (cp) {
    case 932: return 0x411;
    case 936: return 0x804;
    case 949: return 0x412;
    case 950: return 0x404;
    case 1361: return 0x812;
    default: return 0;
    }
}
#endif

#ifndef _WIN32
static unsigned up1252(unsigned c)
{
    if (c >= 'a' && c <= 'z') return c - 32;
    if (c == 0x9a || c == 0x9c || c == 0x9e) return c - 0x10;   /* š œ ž */
    if (c == 0xff) return 0x9f;                                 /* ÿ */
    if (c >= 0xe0 && c <= 0xfe && c != 0xf7) return c - 0x20;   /* à..þ except ÷ */
    return c;
}
#endif

void mbcs_init(uint32_t codepage)
{
    memset(g_lead, 0, sizeof g_lead);
    for (int i = 0; i < 256; i++) g_upper[i] = (uint8_t)i;
#ifdef _WIN32
    g_cp = codepage ? codepage : GetACP();
    g_lcid = cp_lcid(g_cp);
    CPINFO ci;
    if (!GetCPInfo(g_cp, &ci)) {
        for (int c = 'a'; c <= 'z'; c++) g_upper[c] = (uint8_t)(c - 32);   /* 'C' locale */
        return;
    }
    if (ci.MaxCharSize > 1)
        for (int k = 0; k < MAX_LEADBYTES && (ci.LeadByte[k] || ci.LeadByte[k + 1]); k += 2)
            for (int c = ci.LeadByte[k]; c <= ci.LeadByte[k + 1]; c++) g_lead[c] = 1;
    char sb[256], upper[256];
    WORD type[256];
    for (int i = 0; i < 256; i++) sb[i] = (char)(g_lead[i] ? ' ' : (i ? i : ' '));
    if (!GetStringTypeA(g_lcid, CT_CTYPE1, sb, 256, type)) memset(type, 0, sizeof type);
    if (LCMapStringA(g_lcid, LCMAP_UPPERCASE, sb, 256, upper, 256) != 256) memcpy(upper, sb, 256);
    for (int i = 1; i < 256; i++)
        if (!g_lead[i] && (type[i] & C1_LOWER)) g_upper[i] = (uint8_t)upper[i];
#else
    g_cp = codepage ? codepage : 1252;
    if (g_cp == 932) {
        for (int c = 0x81; c <= 0x9f; c++) g_lead[c] = 1;
        for (int c = 0xe0; c <= 0xfc; c++) g_lead[c] = 1;
        for (int c = 'a'; c <= 'z'; c++) g_upper[c] = (uint8_t)(c - 32);
    } else {
        for (int c = 0; c < 256; c++) g_upper[c] = (uint8_t)up1252((unsigned)c);
    }
#endif
}

uint32_t mbcs_codepage(void) { return g_cp; }
int mbcs_islead(uint8_t c) { return g_lead[c]; }

unsigned char *mbcs_upr(unsigned char *s)
{
    if (!g_cp) mbcs_init(0);
    for (unsigned char *p = s; *p; p++) {
        if (g_lead[*p]) {
            if (!p[1]) { *p = 0; break; }   /* VC9 _mbsupr_s_l: a lead byte at the end is cut */
#ifdef _WIN32
            char ret[2];
            if (LCMapStringA(g_lcid, LCMAP_UPPERCASE, (const char *)p, 2, ret, 2) == 2) {
                p[0] = (unsigned char)ret[0];
                p[1] = (unsigned char)ret[1];
            }
#else
            if (g_cp == 932 && p[0] == 0x82 && p[1] >= 0x81 && p[1] <= 0x9a) p[1] -= 0x21;   /* ａ..ｚ */
#endif
            p++;
        } else {
            *p = g_upper[*p];
        }
    }
    return s;
}

unsigned char *(*g_mbcs_chr)(const unsigned char *s, unsigned c);
unsigned char *(*g_mbcs_rchr)(const unsigned char *s, unsigned c);
unsigned char *(*g_mbcs_tok)(unsigned char *s, const unsigned char *delim);

unsigned char *mbcs_rchr(const unsigned char *s, unsigned c)
{
    if (g_mbcs_rchr) return g_mbcs_rchr(s, c);
    if (!g_cp) mbcs_init(0);
    const unsigned char *r = NULL;
    for (const unsigned char *p = s;; p++) {
        if (g_lead[*p]) {
            if (!p[1]) break;
            p++;
            continue;
        }
        if (*p == c) r = p;
        if (!*p) break;
    }
    return (unsigned char *)r;
}

unsigned char *mbcs_chr(const unsigned char *s, unsigned c)
{
    if (g_mbcs_chr) return g_mbcs_chr(s, c);
    if (!g_cp) mbcs_init(0);
    for (const unsigned char *p = s;; p++) {
        if (g_lead[*p]) {
            if (!p[1]) return NULL;
            p++;
            continue;
        }
        if (*p == c) return (unsigned char *)p;
        if (!*p) return NULL;
    }
}
