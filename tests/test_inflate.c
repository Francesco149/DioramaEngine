/* test_inflate.c — src/inflate.c against synthetic zlib streams + corruption cases. */
#include "t.h"
#include "inflate.h"
#include "fixtures/zlib_vectors.h"
#include <stdlib.h>

uint32_t t_crc32(const uint8_t *p, size_t n)
{
    uint32_t c = 0xffffffffu;
    while (n--) {
        c ^= *p++;
        for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1)));
    }
    return ~c;
}

/* the text_l9 vector, for tests that wrap it in a .Z entry */
void t_vec_text(const uint8_t **z, size_t *zlen, size_t *rawlen, uint32_t *crc)
{
    *z = ZVECS[2].z; *zlen = ZVECS[2].zlen; *rawlen = ZVECS[2].rawlen; *crc = ZVECS[2].crc;
}

TEST(inflate_vectors)
{
    for (size_t i = 0; i < sizeof ZVECS / sizeof *ZVECS; i++) {
        const zvec *v = &ZVECS[i];
        uint8_t *out = malloc(v->rawlen + 64);
        size_t n = 0, used = 0;
        int r = inflate_zlib(v->z, v->zlen, out, v->rawlen + 64, &n, &used);
        if (r != INFLATE_OK || n != v->rawlen || t_crc32(out, n) != v->crc || used != v->zlen)
            printf("  vector %s: r=%d n=%zu/%zu used=%zu/%zu\n", v->name, r, n, v->rawlen, used, v->zlen);
        CHECK_EQ(r, INFLATE_OK);
        CHECK_EQ(n, v->rawlen);
        CHECK_EQ(t_crc32(out, n), v->crc);
        CHECK_EQ(used, v->zlen);
        free(out);
    }
}

TEST(inflate_exact_output_capacity)
{
    const zvec *v = &ZVECS[1];
    uint8_t *out = malloc(v->rawlen);
    size_t n = 0;
    CHECK_EQ(inflate_zlib(v->z, v->zlen, out, v->rawlen, &n, NULL), INFLATE_OK);
    CHECK_EQ(inflate_zlib(v->z, v->zlen, out, v->rawlen - 1, &n, NULL), INFLATE_ERR_OUTPUT);
    free(out);
}

TEST(inflate_rejects_bad_header)
{
    uint8_t out[16], z[64];
    size_t n;
    memcpy(z, ZVECS[1].z, 64);
    z[1] ^= 1;                                   /* FCHECK no longer divides by 31 */
    CHECK_EQ(inflate_zlib(z, 64, out, sizeof out, &n, NULL), INFLATE_ERR_HEADER);
    static const uint8_t zeros[8] = { 0 };       /* the zero-filled archive entry's shape */
    CHECK_EQ(inflate_zlib(zeros, 8, out, sizeof out, &n, NULL), INFLATE_ERR_HEADER);
    static const uint8_t cm7[2] = { 0x77, 0x09 };    /* CM 7 ("unknown compression method"), FCHECK ok */
    CHECK_EQ((0x7709 % 31), 0);
    CHECK_EQ(inflate_zlib(cm7, 2, out, sizeof out, &n, NULL), INFLATE_ERR_HEADER);
    static const uint8_t win64k[2] = { 0x88, 0x1c }; /* CINFO 8 ("invalid window size"), FCHECK ok */
    CHECK_EQ((0x881c % 31), 0);
    CHECK_EQ(inflate_zlib(win64k, 2, out, sizeof out, &n, NULL), INFLATE_ERR_HEADER);
}

TEST(inflate_preset_dictionary_is_need_dict)
{
    uint8_t out[4096];
    size_t n;
    CHECK_EQ(inflate_zlib(zv_dict, sizeof zv_dict, out, sizeof out, &n, NULL), INFLATE_ERR_DICT);
    CHECK_EQ(n, 0);
}

TEST(inflate_truncated_and_bad_adler)
{
    const zvec *v = &ZVECS[2];
    uint8_t *out = malloc(v->rawlen);
    uint8_t *z = malloc(v->zlen);
    size_t n;
    CHECK_EQ(inflate_zlib(v->z, v->zlen - 1, out, v->rawlen, &n, NULL), INFLATE_ERR_INPUT);
    CHECK_EQ(inflate_zlib(v->z, v->zlen / 2, out, v->rawlen, &n, NULL), INFLATE_ERR_INPUT);
    memcpy(z, v->z, v->zlen);
    z[v->zlen - 1] ^= 0x55;                      /* Adler-32 trailer */
    CHECK_EQ(inflate_zlib(z, v->zlen, out, v->rawlen, &n, NULL), INFLATE_ERR_DATA);
    CHECK_EQ(n, v->rawlen);                      /* the bytes were produced before the check */
    free(z);
    free(out);
}
