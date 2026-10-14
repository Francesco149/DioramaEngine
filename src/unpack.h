/* unpack.h — `.Z` archive entries (retail `.\core\unpack.cpp`): 8-byte header
 * {u32 crc32 (unread), u32 usize} + a zlib stream, unpacked into the global scratch block. */
#pragma once
#include <stdint.h>
#include "nnk.h"

typedef struct unpack_buf {
    void *data;         /* +0 the scratch block, or NULL */
    uint32_t size;      /* +4 usize from the header */
} unpack_buf;

int32_t unpack_inflate(void *dst, nnk_file *f);          /* FUN_004c1df0 */
void *unpack_load(unpack_buf *u, const char *name);      /* FUN_004c1f00 */
