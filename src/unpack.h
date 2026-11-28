/* unpack.h — `.Z` archive entries (retail `.\core\unpack.cpp`): 8-byte header
 * {u32 crc32 (unread), u32 usize} + a zlib stream, unpacked into the global scratch block. */
#pragma once
#include <stdint.h>
#include "nnk.h"
#include "zinflate.h"

typedef struct unpack_buf {
    void *data;         /* +0 the scratch block, or NULL */
    uint32_t size;      /* +4 usize from the header */
} unpack_buf;

typedef struct unpack_refs {
    uint8_t *in;        /* .bss 0x5c9568 [0x10000] 0x4c1df0's read buffer (next_in) */
    uint8_t *out;       /* .bss 0x5b9568 [0x10000] its output buffer (next_out) */
} unpack_refs;
extern unpack_refs g_unpack;

typedef struct unpack_calls {    /* 0x4c1df0's zlib calls (rhost: the callee's context at 0x4c1df0's entry − depth − 4) */
    int32_t (*init)(zi_stream *z, const char *version, int32_t stream_size);   /* 0x4c1e16 → 0x4f2a90 (depth 0x4c) */
    int32_t (*inflate)(zi_stream *z, int32_t f);                               /* 0x4c1e78 → 0x4f2ab0 (depth 0x54) */
    int32_t (*end_err)(zi_stream *z);                                          /* 0x4c1eb4 → 0x4f2940 (depth 0x50) */
    int32_t (*end)(zi_stream *z);                                              /* 0x4c1ee7 → 0x4f2940 (depth 0x50) */
} unpack_calls;
extern unpack_calls g_unpack_calls;

typedef struct unpack_ld_calls {  /* 0x4c1f00's call into 0x4c1df0 (its zlib calls need their context: rhost pushes it at
                                   * 0x4c1f00's aligned base − 0x57c − 4) */
    int32_t (*inflate)(void *dst, nnk_file *f);                                /* 0x4c1fbe → 0x4c1df0 (depth 0x57c) */
} unpack_ld_calls;
extern unpack_ld_calls g_unpack_ld_calls;

int32_t unpack_inflate(void *dst, nnk_file *f);          /* FUN_004c1df0 */
void *unpack_load(unpack_buf *u, const char *name);      /* FUN_004c1f00 */
void path_z(char *buf, const char *name);                /* FUN_004c36d0: "%s.z" (the packed entry's name) */
int file_exists(const char *path, uint32_t share);       /* FUN_004c1cf0: the OS file system (not the archives) */
