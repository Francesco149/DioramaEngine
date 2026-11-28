/* test_zinflate.c — src/zinflate.c (retail's zlib 1.1.4 inflate): the synthetic vectors, the preset-dictionary and
 * zero-stream cases, the allocation balance + retail's first allocations, and on the user's archives (skipped when
 * the game copy is absent) unpack_inflate against src/inflate.c — a sample, DIORAMA_SLOW=1: every .Z entry. */
#include "t.h"
#include "zinflate.h"
#include "unpack.h"
#include "inflate.h"
#include "nnk.h"
#include "fixtures/zlib_vectors.h"
#include <stdlib.h>

uint32_t t_crc32(const uint8_t *p, size_t n);

static long z_live, z_allocs;
static uint32_t z_log[8][2]; static int z_nlog;
static void *z_calloc(uint32_t n, uint32_t s)
{
    if (z_nlog < 8) { z_log[z_nlog][0] = n; z_log[z_nlog][1] = s; z_nlog++; }
    z_live++; z_allocs++;
    return calloc(n, s);
}
static void z_free(void *p) { z_live--; free(p); }
static void z_hook(void) { g_zinf_calls.crt_calloc = z_calloc; g_zinf_calls.crt_free = z_free; z_nlog = 0; }

/* one-shot through zi_*, 64 KiB output steps as 0x4c1df0 */
static int32_t z_once(const uint8_t *in, size_t n, uint8_t *out, size_t cap, size_t *outlen)
{
    zi_stream z;
    memset(&z, 0, sizeof z);
    int32_t r = zi_inflateInit_(&z, "1.1.4", (int32_t)sizeof z);
    if (r != ZI_OK) return r;
    z.next_in = in; z.avail_in = (uint32_t)n;
    z.next_out = out; z.avail_out = (uint32_t)cap;
    r = zi_inflate(&z, 0);
    *outlen = z.total_out;
    zi_inflateEnd(&z);
    return r;
}

TEST(zinflate_vectors)
{
    z_hook();
    for (size_t i = 0; i < sizeof ZVECS / sizeof *ZVECS; i++) {
        const zvec *v = &ZVECS[i];
        uint8_t *out = malloc(v->rawlen + 64);
        size_t n = 0;
        int32_t r = z_once(v->z, v->zlen, out, v->rawlen + 64, &n);
        if (r != ZI_STREAM_END || n != v->rawlen) printf("  vector %s: r=%d n=%zu/%zu\n", v->name, (int)r, n, v->rawlen);
        CHECK_EQ(r, ZI_STREAM_END);
        CHECK_EQ(n, v->rawlen);
        CHECK_EQ(t_crc32(out, n), v->crc);
        free(out);
    }
    CHECK_EQ(z_live, 0);
}

TEST(zinflate_alloc_order_and_errors)
{
    z_hook();
    const zvec *v = &ZVECS[2];
    uint8_t *out = malloc(v->rawlen + 64);
    size_t n = 0;
    CHECK_EQ(z_once(v->z, v->zlen, out, v->rawlen + 64, &n), ZI_STREAM_END);
    /* inflateInit2_: the state, then inflate_blocks_new: the state, the hufts (8 × 1440), the window (1 << 15) */
    CHECK(z_nlog >= 4);
    CHECK_EQ(z_log[0][0], 1); CHECK_EQ(z_log[0][1], sizeof(zi_state));
    CHECK_EQ(z_log[1][0], 1); CHECK_EQ(z_log[1][1], sizeof(zi_blocks));
    CHECK_EQ(z_log[2][0], 8); CHECK_EQ(z_log[2][1], 1440);
    CHECK_EQ(z_log[3][0], 1); CHECK_EQ(z_log[3][1], 0x8000);
    CHECK_EQ(z_live, 0);
    /* a preset dictionary: Z_NEED_DICT (2) with adler = the dictionary's id */
    CHECK_EQ(z_once(zv_dict, sizeof zv_dict, out, v->rawlen + 64, &n), ZI_NEED_DICT);
    /* zeros (S_9021__W.YCO.Z): unknown compression method, Z_DATA_ERROR */
    static const uint8_t zeros[16];
    zi_stream z;
    memset(&z, 0, sizeof z);
    CHECK_EQ(zi_inflateInit_(&z, "1.1.4", (int32_t)sizeof z), ZI_OK);
    z.next_in = zeros; z.avail_in = sizeof zeros; z.next_out = out; z.avail_out = 64;
    CHECK_EQ(zi_inflate(&z, 0), ZI_DATA_ERROR);
    CHECK(z.msg == g_zinf.msg_method);
    CHECK_EQ(zi_inflateEnd(&z), ZI_OK);
    /* the version check: first character and the stream size */
    CHECK_EQ(zi_inflateInit_(&z, "2.0", (int32_t)sizeof z), ZI_VERSION_ERROR);
    CHECK_EQ(zi_inflateInit_(&z, "1.1.4", 55), ZI_VERSION_ERROR);
    /* truncated input: Z_BUF_ERROR once nothing moves */
    CHECK_EQ(z_once(v->z, v->zlen / 2, out, v->rawlen + 64, &n), ZI_OK);
    CHECK_EQ(z_live, 0);
    free(out);
}

TEST(zinflate_fixed_tables)
{
    /* the fixed tables = huft_build over the fixed lengths (retail .data 0x56adc8 / 0x56bdc8 match byte for byte) */
    static zi_huft mem[544];
    uint32_t c[288], v[288], f = 0, bl = 9, bd = 5;
    zi_huft *tl, *td;
    int k;
    for (k = 0; k < 144; k++) c[k] = 8;
    for (; k < 256; k++) c[k] = 9;
    for (; k < 280; k++) c[k] = 7;
    for (; k < 288; k++) c[k] = 8;
    CHECK_EQ(zi_huft_build(c, 288, 257, g_zinf.cplens, g_zinf.cplext, &tl, &bl, mem, &f, v), ZI_OK);
    for (k = 0; k < 30; k++) c[k] = 5;
    CHECK_EQ(zi_huft_build(c, 30, 0, g_zinf.cpdist, g_zinf.cpdext, &td, &bd, mem, &f, v), ZI_BUF_ERROR);
    CHECK_EQ(bl, *g_zinf.fixed_bl);
    CHECK_EQ(bd, *g_zinf.fixed_bd);
    CHECK(!memcmp(tl, g_zinf.fixed_tl, 512 * sizeof *tl));
    CHECK(!memcmp(td, g_zinf.fixed_td, 32 * sizeof *td));
}

TEST(zinflate_archive_sweep)
{
    const char *g = t_game_dir();
    if (!g) SKIP("no game data ($DIORAMA_GAME)");
    z_hook();
    char base[300];
    snprintf(base, sizeof base, "%s/release/", g);
    static nnk_vfs v;
    memset(&v, 0, sizeof v);
    for (int i = 0; i < NNK_MAX_SLOTS; i++) v.slot[i].file = INVALID_HANDLE_VALUE;
    CHECK(nnk_mount_base(&v, base, 0) >= 0);
    CHECK(nnk_mount_overlay(&v, "data_1201", 0) >= 0);
    CHECK(nnk_mount_overlay(&v, "data_a00", 0) >= 0);
    CHECK(nnk_mount_overlay(&v, "data_us", 0) >= 0);
    int slow = getenv("DIORAMA_SLOW") && *getenv("DIORAMA_SLOW") == '1';
    uint32_t cap = 0;
    uint8_t hdr[8];
    for (uint32_t i = 0; i < v.count; i++) {
        const char *nm = v.names + v.tab[i].name;
        size_t l = strlen(nm);
        if (l < 2 || strcmp(nm + l - 2, ".Z")) continue;
        nnk_file f = { &v.tab[i], 0 };
        int32_t got = 0;
        nnk_read(&f, hdr, 8, &got);
        uint32_t us;
        memcpy(&us, hdr + 4, 4);
        if (us > cap) cap = us;
    }
    uint8_t *a = malloc(cap + 1), *b = malloc(cap + 1);
    unsigned seen = 0, same = 0, bad = 0;
    for (uint32_t i = 0; i < v.count; i++) {
        const char *nm = v.names + v.tab[i].name;
        size_t l = strlen(nm);
        if (l < 2 || strcmp(nm + l - 2, ".Z")) continue;
        if (!slow && i % 41 && !strstr(nm, "S_9021__W")) continue;
        seen++;
        nnk_file f = { &v.tab[i], 0 };
        int32_t got = 0;
        uint8_t *raw = malloc(v.tab[i].size);
        nnk_read(&f, raw, v.tab[i].size, &got);
        uint32_t us;
        memcpy(&us, raw + 4, 4);
        size_t outlen = 0;
        int r0 = inflate_zlib(raw + 8, v.tab[i].size - 8, a, cap, &outlen, NULL);
        free(raw);
        nnk_file f2 = { &v.tab[i], 0 };
        nnk_read(&f2, hdr, 8, &got);
        b[us] = 0xCD;
        int32_t r1 = unpack_inflate(b, &f2);
        CHECK_EQ(z_live, 0);
        if (r0 != INFLATE_OK) {                   /* only the zero-filled S_9021__W.YCO.Z (engine quirk #2) */
            CHECK(strstr(nm, "S_9021__W.YCO.Z") != NULL);
            CHECK_EQ(r1, ZI_DATA_ERROR);
            bad++;
            continue;
        }
        CHECK_EQ(r1, 0);
        CHECK_EQ(outlen, us);
        CHECK(!memcmp(a, b, us));
        CHECK_EQ(b[us], 0xCD);                    /* nothing past usize */
        same++;
    }
    printf("  zinflate: .Z %u (equal to inflate.c %u, both bad %u), %ld allocations%s\n", seen, same, bad, z_allocs,
           slow ? "" : " (sample; DIORAMA_SLOW=1 for all)");
    CHECK_EQ(bad, 1);
    free(a);
    free(b);
    nnk_release(&v);
}
