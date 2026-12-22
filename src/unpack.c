/* unpack.c — `.Z` entries. See unpack.h, docs/formats/archive.md. */
#include "unpack.h"
#include "zinflate.h"
#include "rterror.h"
#include "system.h"
#ifdef _WIN32
#include "gfile.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHUNK 0x10000u

static uint8_t s_in[CHUNK], s_out[CHUNK];
unpack_refs g_unpack = { s_in, s_out };
unpack_calls g_unpack_calls = { zi_inflateInit_, zi_inflate, zi_inflateEnd, zi_inflateEnd };
unpack_ld_calls g_unpack_ld_calls = { unpack_inflate };

/* FUN_004c1df0 / YSF_00508ab0: inflate the rest of the entry into dst. A z_stream on the stack (zalloc / zfree / opaque, next_in,
 * avail_in cleared; the rest left to inflateInit_), inflateInit_(&z, "1.1.4" 0x535644, 56); then: whenever avail_in
 * is 0, a 64 KiB nnk_read into the read buffer (its status ignored: avail_in = the bytes read); inflate(&z, 0); every
 * full 64 KiB of output copied to dst + off. Z_STREAM_END: the partial tail copied, inflateEnd's 0 returned; any
 * other non-Z_OK (Z_NEED_DICT 2 included, retail's caller takes it as success): inflateEnd, that status. No bound on
 * dst (retail's caller sized it from the header; every shipped stream inflates to exactly usize:
 * tests/test_archive_data.c). */
int32_t unpack_inflate(void *dst, nnk_file *f)
{
    zi_stream z;
    int32_t r;
    uint32_t off;
    memset(&z, 0, sizeof z);                                    /* retail: +0x20 / +0x24 / +0x28, +0x00, +0x04 only */
    r = g_unpack_calls.init(&z, "1.1.4", (int32_t)sizeof z);   /* 0x4c1e16 → 0x4f2a90 (depth 0x4c) */
    if (r != ZI_OK) return r;
    off = 0;
    for (;;) {
        z.avail_out = CHUNK;
        z.next_out = g_unpack.out;
        for (;;) {
            if (z.avail_in == 0) {
                int32_t got = 0;
                z.next_in = g_unpack.in;
                nnk_read(f, g_unpack.in, CHUNK, &got);          /* 0x4c1e65 → 0x4d3240 (depth 0x58) */
                z.avail_in = (uint32_t)got;
            }
            r = g_unpack_calls.inflate(&z, 0);                 /* 0x4c1e78 → 0x4f2ab0 (depth 0x54) */
            if (r == ZI_STREAM_END) {
                if (z.avail_out != CHUNK)
                    memcpy((uint8_t *)dst + off, g_unpack.out, CHUNK - z.avail_out);   /* 0x4c1eda */
                return g_unpack_calls.end(&z);                  /* 0x4c1ee7 → 0x4f2940 (depth 0x50) */
            }
            if (r != ZI_OK) {
                g_unpack_calls.end_err(&z);                     /* 0x4c1eb4 → 0x4f2940 (depth 0x50) */
                return r;
            }
            if (z.avail_out == 0) break;
        }
        memcpy((uint8_t *)dst + off, g_unpack.out, CHUNK);      /* 0x4c1e9f */
        off += CHUNK;
    }
}

/* FUN_004c1f00 / YSF_00508bd0: unpack `name` into the scratch block; NULL when the entry is absent or the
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
        if (u->data) r = g_unpack_ld_calls.inflate(u->data, &f);   /* 0x4c1fbe */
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

/* 0x4c1cf0 (gfile.c gfile_exists): CreateFileA(path, 0, share, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL) succeeds (closed
 * again); the host suite (no gfile.c) asks its own shim */
int file_exists(const char *path, uint32_t share)
{
#ifdef _WIN32
    return gfile_exists(path, share);
#else
    HANDLE h = CreateFileA(path, 0, share, NULL, OPEN_EXISTING, 0x80u, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    CloseHandle(h);
    return 1;
#endif
}
