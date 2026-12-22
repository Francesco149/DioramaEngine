/* ini.c — retail's ini reader. See ini.h. */
#include "ini.h"
#include "mbcs.h"
#include "strutil.h"
#include "win32.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* the game's fixed SJIS lead-byte table (DAT_00569930) */
static int lead(uint8_t c) { return (c >= 0x81 && c <= 0x9f) || (c >= 0xe0 && c <= 0xfb); }

static int ascii_stricmp(const char *a, const char *b)   /* _stricmp on ASCII section names */
{
    for (;; a++, b++) {
        int x = tolower((unsigned char)*a), y = tolower((unsigned char)*b);
        if (x != y || !x) return x - y;
    }
}

static char *dup(const char *s) { size_t n = strlen(s) + 1; char *d = malloc(n); memcpy(d, s, n); return d; }

static int add_section(ini *f, const char *name)
{
    if (f->n == f->cap) { f->cap = f->cap ? f->cap * 2 : 8; f->secs = realloc(f->secs, (size_t)f->cap * sizeof *f->secs); }
    ini_section *s = &f->secs[f->n];
    s->name = dup(name); s->items = NULL; s->n = s->cap = 0;
    return f->n++;
}

/* FUN_004cbfe0: the path, and the unnamed section "" as the current one */
void ini_init(ini *f, const char *path)
{
    memset(f, 0, sizeof *f);
    f->path = dup(path);
    add_section(f, "");
    f->cur = 0;
}

void ini_free(ini *f)
{
    for (int i = 0; i < f->n; i++) {
        for (int k = 0; k < f->secs[i].n; k++) { free(f->secs[i].items[k].key); free(f->secs[i].items[k].value); }
        free(f->secs[i].items);
        free(f->secs[i].name);
    }
    free(f->secs);
    free(f->path);
    memset(f, 0, sizeof *f);
}

/* FUN_004c34c0 / YSF_00508410: copy at most n-1 bytes, never splitting an SJIS pair; a lead byte followed by the
 * CHARACTER '0' ends the copy (retail compares the trail with 48, not 0) */
char *ini_strncpy_mb(char *dst, const char *src, int n)
{
#ifndef DE_GAME_YSF   /* Felghana: n 0 writes the terminator */
    if (!n) return NULL;
#endif
    uint8_t *o = (uint8_t *)dst;
    const uint8_t *p = (const uint8_t *)src;
    int left = n - 1;
    uint8_t c = *p++;
    while (c) {
        if (lead(c)) {
            if (left < 2) break;
            uint8_t t = *p++;
            if (t == '0') break;
            *o++ = c; *o++ = t;
            left -= 2;
        } else {
            if (left < 1) break;
            left--;
            *o++ = c;
        }
        c = *p++;
    }
    *o = 0;
    return (char *)o;
}

/* FUN_004c7a00: split into lines; per line: ';' at column 0 starts a comment (kept verbatim minus
 * CR), "…" and '…' runs and everything after '[' are copied verbatim, CR/TAB become spaces, runs
 * of spaces collapse, trailing spaces go. Every line (empty ones too) reaches the handler. */
void ini_tokenize(const uint8_t *text, int (*line)(uint8_t *buf, void *ctx), void *ctx)
{
    uint8_t buf[1024];
    int c;
    do {
        memset(buf, 0, sizeof buf);
        c = *text++;
        int pos = 0, prev = 0, comment = 0, dq = 0, sq = 0, br = 0;
        for (; c != 0; c = *text++) {
            if (c == '\n') break;
            if (comment) {
                if (c != '\r') buf[pos++] = (uint8_t)c;
            } else if (dq) {
                buf[pos++] = (uint8_t)c;
                if (c == '"') dq = 0;
            } else if (sq) {
                buf[pos++] = (uint8_t)c;
                if (c == '\'') sq = 0;
            } else if (br) {
                buf[pos++] = (uint8_t)c;
            } else if (c == '"') {
                dq = 1; buf[pos++] = '"';
            } else if (c == '\'') {
                sq = 1; buf[pos++] = '\'';
            } else if (c == '[') {
                br = 1; buf[pos++] = '[';
            } else if (pos == 0 && c == ';') {
                comment = 1; buf[0] = ';'; pos = 1;
            } else if (c == ' ') {
                if (prev != ' ') buf[pos++] = ' ';
            } else {
                if (c == '\r' || c == '\t') c = ' ';
                buf[pos++] = (uint8_t)c;
            }
            prev = c;
            if (pos >= (int)sizeof buf) pos = (int)sizeof buf - 1;   /* retail: 1 KB stack buffer, unchecked */
        }
        buf[pos] = 0;
        if (!comment)
            while (pos > 0 && buf[pos - 1] == ' ') buf[--pos] = 0;
        line(buf, ctx);
    } while (c != 0);
}

static void add_item(ini_section *s, const char *key, const char *value)
{
    if (s->n == s->cap) { s->cap = s->cap ? s->cap * 2 : 16; s->items = realloc(s->items, (size_t)s->cap * sizeof *s->items); }
    s->items[s->n].key = dup(key);
    s->items[s->n].value = dup(value);
    s->n++;
}

/* FUN_004cc180: "[name]" selects/creates a section; ";…" is kept as an unnamed item;
 * "key=value" appends an item (value: blanks after '=' skipped); anything else is ignored */
int ini_line(uint8_t *buf, void *ctx)
{
    ini *f = ctx;
    if (buf[0] == '[') {
        char name[1024];
        strcpy(name, (char *)buf + 1);
        unsigned char *e = mbcs_chr((unsigned char *)name, ']');
        if (e) *e = 0;
        ini_select(f, name);
        return 1;
    }
    ini_section *s = &f->secs[f->cur];
    if (buf[0] == ';') { add_item(s, "", (char *)buf); return 1; }
    char *eq = (char *)mbcs_chr(buf, '=');
    if (!eq) return 0;
    char key[1024];
    int n = (int)(eq - (char *)buf) + 1;
    if (n > 1024) n = 1024;
    ini_strncpy_mb(key, (char *)buf, n);
    char c;
    do { do c = *++eq; while (c == ' '); } while (c == '\t');
    add_item(s, key, eq);
    return 1;
}

void ini_parse(ini *f, const char *text)
{
    ini_tokenize((const uint8_t *)text, ini_line, f);
    f->cur = 0;
}

/* FUN_004cc310 (File::OpenRead with FILE_FLAG_SEQUENTIAL_SCAN, whole file, NUL appended) */
int32_t ini_load(ini *f)
{
    HANDLE h = CreateFileA(f->path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (h == INVALID_HANDLE_VALUE) return INI_E_OPEN;
    DWORD size = GetFileSize(h, NULL), got = 0;
    char *b = malloc((size_t)size + 1);
    BOOL ok = ReadFile(h, b, size, &got, NULL);
    CloseHandle(h);
    if (!ok || got != size) { free(b); return INI_E_READ; }
    b[size] = 0;
    ini_parse(f, b);
    free(b);
    return 0;
}

/* FUN_004c8ac0 + FUN_004cc0b0: select a section by name (case-insensitive), creating it */
void ini_select(ini *f, const char *name)
{
    if (!name) name = "";
    for (int i = 0; i < f->n; i++)
        if (!ascii_stricmp(name, f->secs[i].name)) { f->cur = i; return; }
    f->cur = add_section(f, name);
}

/* FUN_004c8b90: the first item of the current section whose key equals `key` exactly */
ini_item *ini_find(ini *f, const char *key)
{
    ini_section *s = &f->secs[f->cur];
    for (int i = 0; i < s->n; i++) if (!strcmp(key, s->items[i].key)) return &s->items[i];
    return NULL;
}

/* FUN_004c8f10: "0x…"/"0X…" base 16, "0b…"/"0B…" base 2 (prefix skipped), else base 10; strtol */
int32_t ini_get_int(ini *f, const char *key, int32_t *out)
{
    ini_item *it = ini_find(f, key);
    if (!it) return INI_E_NOKEY;
    const char *v = it->value;
    int base = 10;
    if (v[0] == '0') {
        char c = v[1];
        if (c == 'x' || c == 'X') { base = 16; v += 2; }
        else if (c == 'b' || c == 'B') { base = 2; v += 2; }
    }
    *out = (int32_t)strtol(v, NULL, base);
    return 0;
}

/* FUN_004c91d0 */
int32_t ini_get_byte(ini *f, const char *key, uint8_t *out)
{
    int32_t v = 0;
    int32_t r = ini_get_int(f, key, &v);
    if (r >= 0) *out = (uint8_t)v;
    return r;
}

/* FUN_004c8f80: atof, stored as float */
int32_t ini_get_float(ini *f, const char *key, float *out)
{
    ini_item *it = ini_find(f, key);
    if (!it) return INI_E_NOFLOAT;
    *out = (float)atof(it->value);
    return 0;
}

/* FUN_004c8ca0: the value from its 2nd character, cut at the last '"', copied into out (n bytes)
 * with optional \t \r \n \\ escapes; SJIS pairs copied whole */
int32_t ini_get_str(ini *f, const char *key, char *out, int n, int escapes)
{
    ini_item *it = ini_find(f, key);
    if (!it) return INI_E_NOKEY;
    if (!n) return INI_E_FAIL;
    const char *v = it->value;
    size_t len = v[0] ? strlen(v + 1) : 0;
    char *t = malloc(len + 1);
    memcpy(t, v[0] ? v + 1 : "", len + 1);
    unsigned char *q = mbcs_rchr((unsigned char *)t, '"');
    if (q) *q = 0;
    uint8_t *o = (uint8_t *)out;
    const uint8_t *p = (const uint8_t *)t;
    int left = n;
    while (left > 1) {
        int c = (int8_t)*p++;
        if (c == 0 || left <= 0) break;
        if (c == '\\') {
            left--;
            if (!escapes) { *o++ = '\\'; continue; }
            int e = (int8_t)*p++;
            if (e == '\\') { *o++ = '\\'; continue; }
            if (e == 't') { *o++ = '\t'; continue; }
            if (e == 'r') { *o++ = '\r'; continue; }
            if (e == 'n') { *o++ = '\n'; continue; }
            continue;   /* any other escape: both characters dropped */
        }
        if (!lead((uint8_t)c)) { left--; *o++ = (uint8_t)c; continue; }
        if (left >= 3) { *o++ = (uint8_t)c; *o++ = *p++; left -= 2; continue; }
    }
    *o = 0;
    free(t);
    return 0;
}

/* FUN_004c9060: a GUID string read as a quoted value (40 bytes); 38 characters or more are parsed by position — Data1
 * from [1..8], Data2 [10..13], Data3 [15..18], Data4 [20..23] and [25..36] — each digit through 0x4c35b0 (−1 for a
 * non-digit, accumulated as is); shorter: 0x80004005 */
int32_t ini_get_guid(ini *f, const char *key, uint8_t out[16])
{
    char s[40];
    const int32_t r = ini_get_str(f, key, s, sizeof s, 0);
    if (r < 0) return r;
    if (strlen(s) < 0x26) return (int32_t)0x80004005u;
    uint32_t d1 = 0;
    for (int i = 0; i < 8; i++) d1 = (uint32_t)str_hexdigit((uint8_t)s[1 + i]) + 16u * d1;
    memcpy(out, &d1, 4);
    uint16_t w = 0;
    for (int i = 0; i < 4; i++) w = (uint16_t)(str_hexdigit((uint8_t)s[10 + i]) + 16 * w);
    memcpy(out + 4, &w, 2);
    w = 0;
    for (int i = 0; i < 4; i++) w = (uint16_t)(str_hexdigit((uint8_t)s[15 + i]) + 16 * w);
    memcpy(out + 6, &w, 2);
    for (int k = 0; k < 2; k++) {
        uint8_t b = 0;
        for (int i = 0; i < 2; i++) b = (uint8_t)(str_hexdigit((uint8_t)s[20 + 2 * k + i]) + 16 * b);
        out[8 + k] = b;
    }
    for (int k = 0; k < 6; k++) {
        uint8_t b = 0;
        for (int i = 0; i < 2; i++) b = (uint8_t)(str_hexdigit((uint8_t)s[25 + 2 * k + i]) + 16 * b);
        out[10 + k] = b;
    }
    return r;
}
