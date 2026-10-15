/* ini.h — retail's ini reader (`ys6_win.ini`, `common.ini`): tokenizer FUN_004c7a00, line handler
 * FUN_004cc180, sections FUN_004cc0b0 / FUN_004c8ac0, keys FUN_004c8b90, getters FUN_004c8f10 (int),
 * FUN_004c91d0 (byte), FUN_004c8f80 (float), FUN_004c8ca0 (quoted string).
 *
 * Behaviour, not layout: retail keeps MSVC std::string / std::vector objects (52-byte sections,
 * 56-byte items); the port keeps plain arrays. What retail would read from a file, the port reads.
 * Retail quirks kept (docs/findings/engine-quirks.md):
 *   - a key is everything before '=' — "Windowed = 1" defines the key "Windowed " (never found);
 *   - sections match case-insensitively, keys exactly (first match wins);
 *   - string values are read from their 2nd character to the last '"' (must be quoted);
 *   - the bounded copy stops at a lead byte followed by the character '0' (0x30). */
#pragma once
#include <stdint.h>

#define INI_E_NOKEY   ((int32_t)0x80FF0008)
#define INI_E_NOFLOAT ((int32_t)0x80FF000A)
#define INI_E_FAIL    ((int32_t)0x80004005)
#define INI_E_OPEN    ((int32_t)0x80FF0009)
#define INI_E_READ    ((int32_t)0x80FF000A)

typedef struct ini_item { char *key, *value; } ini_item;              /* key "" = a kept comment line */
typedef struct ini_section { char *name; ini_item *items; int n, cap; } ini_section;
typedef struct ini {
    char *path;
    ini_section *secs; int n, cap;
    int cur;                               /* the selected section (retail this+52) */
} ini;

void ini_init(ini *f, const char *path);                                   /* FUN_004cbfe0 */
void ini_free(ini *f);
int32_t ini_load(ini *f);                                                   /* FUN_004cc310 */
void ini_parse(ini *f, const char *text);       /* tokenize + line handler over a NUL-terminated text */
void ini_tokenize(const uint8_t *text, int (*line)(uint8_t *buf, void *ctx), void *ctx);   /* FUN_004c7a00 */
int ini_line(uint8_t *buf, void *f);                                        /* FUN_004cc180 */
void ini_select(ini *f, const char *name);                                 /* FUN_004cc2f0 → FUN_004cc0b0 */
ini_item *ini_find(ini *f, const char *key);                                /* FUN_004c8b90 */
int32_t ini_get_int(ini *f, const char *key, int32_t *out);                 /* FUN_004c8f10 */
int32_t ini_get_byte(ini *f, const char *key, uint8_t *out);                /* FUN_004c91d0 */
int32_t ini_get_float(ini *f, const char *key, float *out);                 /* FUN_004c8f80 */
int32_t ini_get_str(ini *f, const char *key, char *out, int n, int escapes); /* FUN_004c8ca0 */
int32_t ini_get_guid(ini *f, const char *key, uint8_t out[16]);           /* FUN_004c9060: "{8-4-4-4-12}" */
char *ini_strncpy_mb(char *dst, const char *src, int n);                   /* FUN_004c34c0 */
