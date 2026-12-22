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
/* str_parse_ints' atof (0x4c38xx → 0x4fbc08): the libc one by default (host tests); rhost / the product bind VC9's port
 * (crt_ctype.c crt_atof) */
extern double (*g_str_atof)(const char *s);

/* the text substitutions (retail 0x5a0890, loaded by 0x4486f0): byte sequences starting at an SJIS
 * lead byte and what replaces them */
typedef struct str_subst { const char *from, *to; int32_t from_len, to_len; } str_subst;
typedef struct str_substs {
    str_subst *rec;
    uint32_t unk_4;
    int32_t n;                            /* +0x08 */
    uint8_t on;                           /* +0x0C the table is loaded */
} str_substs;
extern str_substs *g_str_substs;
#ifdef DE_GAME_YSF
extern const uint8_t *g_str_substs_on;    /* 0x594762: Felghana's `on`, in front of the table (0x59476c; behind it lies the dictionary's path) */
#endif
const str_subst *str_subst_find(const char *s, int32_t n);   /* FUN_00446f50 */
int str_subst_apply(char *s, uint32_t cap);                  /* FUN_00447270 */

void path_set_ext(char *path, const char *ext);   /* FUN_004c3de0 (cdecl): the extension replaced / appended */
uint32_t path_compose(char *buf, const char *fmt, const char *ext, const char *prefix);   /* FUN_004c3c90 (cdecl; EAX: the
                                           * last step's — callers read none) */
