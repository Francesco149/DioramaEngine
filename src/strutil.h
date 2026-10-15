/* strutil.h — retail's string toolkit (0x4c3xxx): case-insensitive prefix test, blank skipping,
 * and the multibyte value-list parser the text markup (0x4dfcd0) reads its tag arguments with.
 * Characters are read MBCS-style through the game's fixed SJIS lead-byte table (0x569930): a lead
 * byte with a non-NUL successor makes one 16-bit character (lead << 8 | trail). */
#pragma once
#include <stdint.h>

/* DAT_00569930: the game's own SJIS lead-byte table (0x81-0x9F, 0xE0-0xFB) */
static inline int str_sjis_lead(uint8_t c) { return (c >= 0x81 && c <= 0x9f) || (c >= 0xe0 && c <= 0xfb); }
/* DAT_00535920: the characters of a number token ('.', digits, ASCII letters, '_') */
static inline int str_numchar(uint32_t c) { return c == '.' || (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || c == '_' || (c >= 'a' && c <= 'z'); }
/* DAT_005358b4: hex digit values by (c − '0'), 0..0x36; −1 = not a digit */
static inline int str_hexval(uint32_t d) { return d <= 9 ? (int)d : d >= 17 && d <= 22 ? (int)d - 7 : d >= 49 && d <= 54 ? (int)d - 39 : -1; }

int str_hexdigit(uint32_t c);                                /* FUN_004c35b0: the low byte as a hex digit, −1 none */
int str_prefix_nocase(const char *s, const char *prefix);   /* FUN_004c3560: 0 = prefix matches, -1 s ends first, 1 differs */
int str_skip_blanks(const char **p);                         /* FUN_004c35d0: spaces and tabs; returns how many */
int str_parse_ints(const char *s, int32_t *out, uint32_t n, uint32_t prefix, uint32_t term, uint32_t sep);   /* FUN_004c37a0 */
