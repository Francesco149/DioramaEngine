/* mbcs.h — the MSVC 2008 CRT's multibyte string semantics retail relies on (_mbsupr,
 * _mbsrchr), rebuilt from the same OS data instead of whatever CRT the port links.
 *
 * Retail's static libcmt sets its multibyte code page from the system ANSI code page at
 * startup (_setmbcp(_MB_CP_ANSI)); WinMain's setlocale(LC_ALL, "jpn") does NOT change it.
 * Measured with a VC9 libcmt probe on the Windows box (en-US, ACP 1252): `_getmbcp()` = 0
 * (SBCS), `_mbsupr` maps 'n'→'N' and 0x9C→0x8C (œ→Œ), `_mbsrchr` sees an SJIS trail '\'.
 * On a DBCS code page (932) lead bytes pair with their trail and only DBCS letters change
 * case (via LCMapStringA). docs/findings/engine-quirks.md #1. */
#pragma once
#include <stdint.h>

/* rhost / the standalone point these at the ported CRT (crt_mbcs.c crt_mbschr / crt_mbsrchr: retail's own _mbctype at
 * 0x56ca30 and the thread's locale — one implementation for retail's state); NULL (the plain build, host tests): the
 * tables below */
extern unsigned char *(*g_mbcs_chr)(const unsigned char *s, unsigned c);
extern unsigned char *(*g_mbcs_rchr)(const unsigned char *s, unsigned c);
extern unsigned char *(*g_mbcs_tok)(unsigned char *s, const unsigned char *delim);   /* _mbstok: crt_mbstok; default the linked CRT's */
void mbcs_init(uint32_t codepage);                 /* 0 = the system ANSI code page */
uint32_t mbcs_codepage(void);
int mbcs_islead(uint8_t c);
unsigned char *mbcs_upr(unsigned char *s);         /* _mbsupr (FUN_004fcf08 wraps _mbsupr_s_l) */
unsigned char *mbcs_rchr(const unsigned char *s, unsigned c);   /* _mbsrchr */
unsigned char *mbcs_chr(const unsigned char *s, unsigned c);    /* _mbschr */
