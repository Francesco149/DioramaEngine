/* nnk.c — the archive VFS (retail `.\core\nnk_file.cpp`). See nnk.h, docs/formats/archive.md.
 * Mirrors retail's Win32 calls one-for-one (same APIs, flags and order). */
#include "nnk.h"
#include "crt.h"
#include "mbcs.h"
#include "rterror.h"
#include "system.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static nnk_vfs *s_nnk;
static uint32_t s_read_since_yield;
nnk_vfs **g_nnk = &s_nnk;
uint32_t *g_nnk_read_since_yield = &s_read_since_yield;

/* DAT_00569930: the game's own SJIS lead-byte table (0x81-0x9F, 0xE0-0xFB), independent of
 * the system code page — used by the path collapse below and other string code */
static int sjis_lead(uint8_t c) { return (c >= 0x81 && c <= 0x9f) || (c >= 0xe0 && c <= 0xfb); }

/* FUN_004e5b00: in-place index cipher; seed 0 leaves the bytes alone */
void nnk_decrypt(uint32_t seed, uint8_t *p, uint8_t *end)
{
    if (!seed) return;
    for (; p < end; p++) {
        seed *= 15625u;
        *p = (uint8_t)(*p - (uint8_t)(seed >> 16));
    }
}

/* FUN_004e5070: its inverse (the checkpoint's cipher) */
void nnk_encrypt(uint32_t seed, uint8_t *p, uint8_t *end)
{
    if (!seed) return;
    for (; p < end; p++) {
        seed *= 15625u;
        *p = (uint8_t)(*p + (uint8_t)(seed >> 16));
    }
}

/* FUN_004d2d30: name hash — 5-bit-staggered sum of (byte - 32), mod 0xFFF1 */
uint32_t nnk_hash(const char *s)
{
    uint32_t h = 0;
    int sh = 0;
    for (const uint8_t *p = (const uint8_t *)s; *p; p++) {
        h += (uint32_t)(uint8_t)(*p - 32) << sh;
        sh += 5;
        if (sh >= 25) sh = 0;
    }
    return h % 0xFFF1u;
}

/* FUN_004d3660: copy src to dst collapsing "\.\" → "\" and "\..\" → up one level (truncate the
 * output at its last '\'; with none the output restarts as ".."). SJIS pairs copy through.
 * Returns the end of dst (its terminating NUL). */
char *nnk_collapse(const char *src, char *dst)
{
    const uint8_t *p = (const uint8_t *)src;
    uint8_t *out = (uint8_t *)dst, c = *p++;
    while (c) {
        if (sjis_lead(c)) {
            uint8_t t = *p++;
            if (!t) break;              /* a lead byte at the end is dropped */
            *out++ = c;
            *out++ = t;
        } else if (c == '\\' && p[0] == '.' && p[1] == '.' && p[2] == '\\') {
            *out = 0;
            out = mbcs_rchr((uint8_t *)dst, '\\');    /* CRT _mbsrchr, code-page aware */
            if (!out) {
                dst[0] = '.'; dst[1] = '.';
                out = (uint8_t *)dst + 2;
            }
            p += 2;                     /* the next char read is the second '\' */
        } else if (c == '\\' && p[0] == '.' && p[1] == '\\') {
            p++;                        /* drop "\." — the second '\' is copied next */
        } else {
            *out++ = c;
        }
        c = *p++;
    }
    *out = 0;
    return (char *)out;
}

/* FUN_004d2d80 (LoadNNKFile): read the whole .ni, check the flags, decrypt the record table
 * and the name pool (each from NNK_SEED) into new[] blocks */
int32_t nnk_load_index(const char *path, nnk_rec **tab, char **names, uint32_t *count, uint32_t *names_size)
{
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (h == INVALID_HANDLE_VALUE) return NNK_E_NOTFOUND;
    DWORD size = GetFileSize(h, NULL), got = 0;
    uint8_t *buf = malloc(size ? size : 1);
    ReadFile(h, buf, size, &got, NULL);
    CloseHandle(h);
    uint32_t hdr[4] = { 0, 0, 0, 0 };
    memcpy(hdr, buf, got < 16 ? got : 16);
    uint32_t n = hdr[1], nsz = hdr[2];
    if (hdr[3] & 1) {
        free(buf);
        rt_throw(59, ".\\core\\nnk_file.cpp", "vfs::Startup: No incremental linking support.");
    }
    /* retail reads past a short file (undefined); the port refuses it instead */
    if (got < 16 || (uint64_t)16 + (uint64_t)n * 16 + nsz > got) { free(buf); return NNK_E_READ; }
    *tab = malloc(n ? (size_t)n * 16 : 1);
    *names = malloc(nsz ? nsz : 1);
    memcpy(*tab, buf + 16, (size_t)n * 16);
    nnk_decrypt(NNK_SEED, (uint8_t *)*tab, (uint8_t *)*tab + (size_t)n * 16);
    memcpy(*names, buf + 16 + (size_t)n * 16, nsz);
    nnk_decrypt(NNK_SEED, (uint8_t *)*names, (uint8_t *)*names + nsz);
    *count = n;
    *names_size = nsz;
    free(buf);
    return 0;
}

/* FUN_004d3020: open one .na; FILE_FLAG_OVERLAPPED joins RANDOM_ACCESS on OS index >= 0xB;
 * map != 0 also maps the whole file */
int32_t nnk_slot_open(nnk_slot *s, const char *path, uint32_t map)
{
    s->flags = FILE_FLAG_RANDOM_ACCESS;
    if (g_os_index >= 0xB) s->flags = FILE_FLAG_RANDOM_ACCESS | FILE_FLAG_OVERLAPPED;
    s->file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, s->flags, NULL);
    if (s->file == INVALID_HANDLE_VALUE) return NNK_E_FAIL;
    if (map) {
        s->mapping = CreateFileMappingA(s->file, NULL, PAGE_READONLY, 0, 0, NULL);
        if (s->mapping) s->view = MapViewOfFile(s->mapping, FILE_MAP_READ, 0, 0, 0);
    }
    return 0;
}

static _Noreturn void mount_fail(nnk_vfs *v, int32_t err, const char *ni, int line)
{
    char msg[512];   /* retail: 304 bytes (a long path overflows it — undefined) */
    nnk_release(v);
    snprintf(msg, sizeof msg, err != NNK_E_NOTFOUND
             ? "Archive [%s] is corrupt.\r\nPlease reinstall the game\r\nto prevent further issues."
             : "Failed to open [%s] archive.\r\nPlease reinstall the game,\r\nas the file may be corrupt.", ni);
    /* PORT-DEBT(rterror-report, stub, 0x4c3f70): retail first formats the message together
     * with the status code (0x4c3f70, 300-byte buffer) — not ported yet */
    rt_throw(line, ".\\core\\nnk_file.cpp", msg);
}

/* FUN_004d3450: mount data.ni/data.na from `base` into the next slot (in practice slot 0).
 * Quirk: the .na map flag passed to the slot open is `names_size` (always non-zero), not the
 * caller's `map` — retail always maps the base data.na (docs/formats/archive.md). */
int32_t nnk_mount_base(nnk_vfs *v, const char *base, uint32_t map)
{
    char ni[264], na[268];
    (void)map;
    snprintf(v->base, sizeof v->base, "%s", base);   /* retail: unbounded strcpy */
    snprintf(ni, sizeof ni, "%s%s", base, "data.ni");
    snprintf(na, sizeof na, "%s%s", base, "data.na");
    int32_t r = nnk_load_index(ni, &v->tab, &v->names, &v->count, &v->names_size);
    if (r < 0) mount_fail(v, r, ni, 261);
    r = nnk_slot_open(&v->slot[v->nslots], na, v->names_size);
    if (r < 0) mount_fail(v, r, ni, 276);
    *g_nnk = v;
    v->nslots++;
    return 0;
}

static int cmp_hash(const void *a, const void *b)   /* FUN_004d2f40 */
{
    return (int)(((const nnk_rec *)a)->hash - ((const nnk_rec *)b)->hash);
}

/* FUN_004d2f50: grow the table by n records and the pool by nbytes (copying both) */
static void grow(nnk_vfs *v, uint32_t n, uint32_t nbytes)
{
    uint32_t cnt = n + v->count;
    nnk_rec *t = malloc((size_t)cnt * 16);
    memcpy(t, v->tab, (size_t)v->count * 16);
    free(v->tab);
    v->count = cnt;
    v->tab = t;
    uint32_t nsz = nbytes + v->names_size;
    char *p = malloc(nsz);
    memcpy(p, v->names, v->names_size);
    free(v->names);
    v->names_size = nsz;
    v->names = p;
}

/* FUN_004d3850: mount an overlay archive `<base><name>.ni/.na` into the next slot. Records
 * whose name already exists overwrite that entry's size/offset; the rest are appended and
 * the table re-sorted by hash. */
int32_t nnk_mount_overlay(nnk_vfs *v, const char *name, uint32_t map)
{
    char ni[260], na[260];
    if (v->nslots >= NNK_MAX_SLOTS) return NNK_E_FAIL;
    snprintf(ni, sizeof ni, "%s%s.ni", v->base, name);
    snprintf(na, sizeof na, "%s%s.na", v->base, name);
    nnk_rec *recs = NULL;
    char *pool = NULL;
    uint32_t n = 0, psz = 0;
    if (nnk_load_index(ni, &recs, &pool, &n, &psz) < 0) return NNK_E_FAIL;
    uint32_t slotbits = v->nslots << 30, nnew = 0, nbytes = 0;
    for (uint32_t i = 0; i < n; i++) {
        const char *nm = pool + recs[i].name;
        nnk_rec *e = nnk_find(v, nm);
        if (e) {
            e->size = recs[i].size;
            e->offset = slotbits | recs[i].offset;
            recs[i].size = 0;
        } else {
            nnew++;
            nbytes += (uint32_t)strlen(nm) + 1;
        }
    }
    uint32_t k = v->count, pool_end = v->names_size;
    if (nnew) {
        grow(v, nnew, nbytes);
        char *dst = v->names + pool_end;
        for (uint32_t i = 0; i < n; i++) {
            if (!recs[i].size) continue;
            nnk_rec *d = &v->tab[k++];
            *d = recs[i];
            d->offset |= slotbits;
            d->name = (uint32_t)(dst - v->names);
            size_t len = strlen(pool + recs[i].name);
            memcpy(dst, pool + recs[i].name, len + 1);
            dst += len + 1;
        }
        crt_qsort(v->tab, v->count, sizeof(nnk_rec), cmp_hash);   /* retail's libcmt qsort: equal hashes (1,495 in the
                                                                     * merged table) keep retail's order */
    }
    free(recs);
    free(pool);
    if (nnk_slot_open(&v->slot[v->nslots], na, map) < 0) return NNK_E_FAIL;
    v->nslots++;
    return 0;
}

/* FUN_004d36e0: look a path up. Upper-case (CRT _mbsupr — code-page dependent, quirk #1), drop a leading "DATA\", collapse
 * "\.\" / "\..\", hash, then binary-step to the hash and compare names. */
nnk_rec *nnk_find(nnk_vfs *v, const char *name)
{
    char s[NNK_NAME_MAX], norm[NNK_NAME_MAX];
    /* retail strcpy's into 80-byte stack buffers (overflow = undefined); the port refuses */
    if (strlen(name) >= sizeof s) return NULL;
    strcpy(s, name);
    mbcs_upr((unsigned char *)s);                /* FUN_004fcf08 → CRT _mbsupr */
    const char *p = s;
    if (!memcmp(s, "DATA", 4) && s[4] == '\\') p = s + 5;
    nnk_collapse(p, norm);
    uint32_t h = nnk_hash(norm);
    int32_t n = (int32_t)v->count, pos = 0;
    for (int32_t i = n / 2; i; i >>= 1)
        if (v->tab[i + pos].hash < h) pos += i;
    for (; pos < n; pos++) {
        nnk_rec *e = &v->tab[pos];
        if (e->hash == h) {
            if (!strcmp(v->names + e->name, norm)) return e;
        } else if (e->hash > h) {
            return NULL;
        }
    }
    return NULL;
}

/* FUN_004d30f0: close every slot (view, mapping, file — last slot first), free the table.
 * Retail leaves `nslots` as it was. */
void nnk_release(nnk_vfs *v)
{
    for (int i = (int)v->nslots - 1; i >= 0; i--) {
        nnk_slot *s = &v->slot[i];
        if (s->view) { UnmapViewOfFile(s->view); s->view = NULL; }
        if (s->mapping) { CloseHandle(s->mapping); s->mapping = NULL; }
        if (s->file != INVALID_HANDLE_VALUE) {
            CloseHandle(s->file);
            s->file = INVALID_HANDLE_VALUE;
            s->flags = 0;
        }
    }
    if (v->tab) { free(v->tab); v->tab = NULL; }
    if (v->names) { free(v->names); v->names = NULL; }
    *g_nnk = NULL;
}

/* FUN_004d3820 */
int32_t nnk_open(nnk_file *f, const char *name)
{
    f->e = nnk_find(*g_nnk, name);
    return f->e ? 0 : NNK_E_NOTFOUND;
}

#ifdef _WIN32
/* 0x4c1a80 (CompletionRoutine): the byte count rides back in hEvent; ERROR_HANDLE_EOF → 0 */
static VOID CALLBACK read_done(DWORD err, DWORD n, LPOVERLAPPED ov)
{
    ov->hEvent = err != ERROR_HANDLE_EOF ? (HANDLE)(uintptr_t)n : NULL;
}
#endif

/* FUN_004d3240: read up to n bytes at the handle's position (clamped to the entry) */
int32_t nnk_read(nnk_file *f, void *buf, uint32_t n, int32_t *got)
{
    if (!f->e) return NNK_E_FAIL;
    int32_t r = 0, len = (int32_t)n;
    if ((uint32_t)len > f->e->size - f->pos) len = (int32_t)(f->e->size - f->pos);
    nnk_slot *s = &(*g_nnk)->slot[f->e->offset >> 30];
    uint32_t off = (f->e->offset & 0x3FFFFFFFu) + f->pos;
    if (len <= 0) {
        len = 0;
    } else if (s->view) {
        memcpy(buf, (const uint8_t *)s->view + off, (size_t)len);
        f->pos += (uint32_t)len;
    } else {
#ifdef _WIN32
        if (s->flags & FILE_FLAG_OVERLAPPED) {
            OVERLAPPED ov;
            memset(&ov, 0, sizeof ov);
            ov.Offset = off;
            if (ReadFileEx(s->file, buf, (DWORD)len, &ov, read_done)) {
                SleepEx(INFINITE, TRUE);
                len = (int32_t)(uintptr_t)ov.hEvent;
            } else {
                r = NNK_E_READ;
            }
        } else
#endif
        {
            if (SetFilePointer(s->file, (LONG)off, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER)
                return NNK_E_SEEK;
            DWORD rd = 0;
            if (ReadFile(s->file, buf, (DWORD)len, &rd, NULL)) len = (int32_t)rd;
            else r = NNK_E_READ;
        }
        f->pos += (uint32_t)len;
        if (r < 0) return r;
    }
    if (got) *got = len;
    *g_nnk_read_since_yield += (uint32_t)len;
    if (*g_nnk_read_since_yield > 0x200000u) {
#ifdef _WIN32
        SleepEx(1, TRUE);
#endif
        *g_nnk_read_since_yield = 0;
    }
    return r;
}
