/* inflate.h — zlib-wrapped deflate decoder (RFC 1950 + 1951).
 * Retail statically links zlib 1.1.4 (inflateInit_ "1.1.4" in FUN_004c1df0); this is our own
 * implementation of the same stream format with the same accept/reject conditions:
 * header check, CM 8, window <= 32K, no preset dictionary, Adler-32 trailer. */
#pragma once
#include <stddef.h>
#include <stdint.h>

enum {
    INFLATE_OK = 0,
    INFLATE_ERR_HEADER = -1,    /* "incorrect header check" / "unknown compression method" / "invalid window size" */
    INFLATE_ERR_DICT = -2,      /* FDICT set: zlib returns Z_NEED_DICT, a failure for retail's loop */
    INFLATE_ERR_DATA = -3,      /* bad block type / code lengths / distance, "incorrect data check" */
    INFLATE_ERR_INPUT = -4,     /* stream truncated */
    INFLATE_ERR_OUTPUT = -5,    /* output buffer full before the stream ended */
};

/* Decode one zlib stream from in[0..inlen) into out[0..outcap). *outlen = bytes produced
 * (also on error, = what was written before the error). *inused = bytes consumed (may be NULL). */
int inflate_zlib(const uint8_t *in, size_t inlen, uint8_t *out, size_t outcap, size_t *outlen, size_t *inused);
