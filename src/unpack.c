/* unpack.c — `.Z` entries. See unpack.h, docs/formats/archive.md. */
#include "unpack.h"
#include "inflate.h"
#include "rterror.h"
#include "system.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHUNK 0x10000u

/* FUN_004c1df0: inflate the rest of the entry into dst. Retail streams 64 KiB reads through
 * zlib 1.1.4 (static buffers 0x5c9568 in / 0x5b9568 out); the port issues the same 64 KiB
 * reads — every shipped stream ends exactly at its entry's end, so retail reads it all too
 * (tests/test_archive_data.c) — then decodes in one pass. Returns 0, a negative zlib-style
 * status, or Z_NEED_DICT (2), which retail's caller does not treat as an error. */
int32_t unpack_inflate(void *dst, nnk_file *f)
{
    uint32_t total = f->e->size - f->pos, have = 0;
    uint8_t *in = malloc(total ? total : 1);
    for (;;) {
        int32_t got = 0;
        nnk_read(f, in + have, CHUNK, &got);
        if (got <= 0) break;
        have += (uint32_t)got;
    }
    size_t outlen = 0;
    int r = inflate_zlib(in, have, dst, g_scratch_cap, &outlen, NULL);
    free(in);
    switch (r) {
    case INFLATE_OK: return 0;
    case INFLATE_ERR_DICT: return 2;                 /* Z_NEED_DICT */
    case INFLATE_ERR_INPUT: return -5;               /* Z_BUF_ERROR: input ran out */
    case INFLATE_ERR_OUTPUT: return -5;              /* retail overruns the block instead */
    default: return -3;                              /* Z_DATA_ERROR */
    }
}

/* FUN_004c1f00: unpack `name` into the scratch block; NULL when the entry is absent or the
 * block is busy / too small. A read or inflate error throws (retail line 141). */
void *unpack_load(unpack_buf *u, const char *name)
{
    nnk_file f = { NULL, 0 };
    if (nnk_open(&f, name) < 0) return NULL;
    uint8_t hdr[8];
    int32_t got = 0;
    int32_t r = nnk_read(&f, hdr, 8, &got);
    if (r >= 0) {
        memcpy(&u->size, hdr + 4, 4);
        u->data = scratch_take(u->size);
        if (u->data) r = unpack_inflate(u->data, &f);
    }
    if (r < 0) {
        char msg[308];
        scratch_give(u->data);
        u->data = NULL;
        snprintf(msg, sizeof msg, "%s read error.\r\nArchive is corrupt.\r\nPlease reinstall the game.", name);
        rt_throw(141, ".\\core\\unpack.cpp", msg);
    }
    return u->data;
}

/* FUN_004c36d0 */
void path_z(char *buf, const char *name) { sprintf(buf, "%s.z", name); }

/* FUN_004c1cf0: CreateFileA(path, 0, share, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL) succeeds (closed again) */
int file_exists(const char *path, uint32_t share)
{
    HANDLE h = CreateFileA(path, 0, share, NULL, OPEN_EXISTING, 0x80u, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    CloseHandle(h);
    return 1;
}
