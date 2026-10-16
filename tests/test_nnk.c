/* test_nnk.c — src/nnk.c + src/unpack.c on synthetic archives built at runtime (our own
 * bytes): cipher, hash, path collapse, lookup, overlay merge, .Z unpack, code-page quirk. */
#include "t.h"
#include "nnk.h"
#include "unpack.h"
#include "system.h"
#include "rterror.h"
#include "mbcs.h"
#include <setjmp.h>
#include <stdlib.h>
#include <unistd.h>

uint32_t t_crc32(const uint8_t *p, size_t n);
void t_vec_text(const uint8_t **z, size_t *zlen, size_t *rawlen, uint32_t *crc);

/* inverse of FUN_004e5b00 */
static void encrypt(uint8_t *p, size_t n)
{
    uint32_t s = NNK_SEED;
    for (size_t i = 0; i < n; i++) { s *= 15625u; p[i] = (uint8_t)(p[i] + (uint8_t)(s >> 16)); }
}

TEST(nnk_cipher_roundtrip_and_seed0)
{
    uint8_t a[64], b[64];
    for (int i = 0; i < 64; i++) a[i] = b[i] = (uint8_t)(i * 7);
    encrypt(a, 64);
    nnk_decrypt(NNK_SEED, a, a + 64);
    CHECK(!memcmp(a, b, 64));
    nnk_decrypt(0, a, a + 64);                   /* seed 0: untouched */
    CHECK(!memcmp(a, b, 64));
    /* first keystream bytes, from the formula (s *= 15625; byte -= s >> 16) */
    uint8_t z[3] = { 0, 0, 0 };
    nnk_decrypt(NNK_SEED, z, z + 3);
    uint32_t s = NNK_SEED;
    for (int i = 0; i < 3; i++) { s *= 15625u; CHECK_EQ(z[i], (uint8_t)(0 - (uint8_t)(s >> 16))); }
}

TEST(nnk_encrypt_inverse)
{
    uint8_t a[64], b[64], c[64];
    for (int i = 0; i < 64; i++) a[i] = b[i] = c[i] = (uint8_t)(i * 13 + 5);
    nnk_encrypt(NNK_SEED, a, a + 64);            /* FUN_004e5070 = the formula's inverse of the decipher */
    encrypt(c, 64);
    CHECK(!memcmp(a, c, 64));
    nnk_encrypt(0xfd39af0au, a, a + 64);         /* the checkpoint's seed, round trip */
    nnk_decrypt(0xfd39af0au, a, a + 64);
    CHECK(!memcmp(a, c, 64));
    nnk_encrypt(0, a, a + 64);                   /* seed 0: untouched */
    CHECK(!memcmp(a, c, 64));
}

TEST(nnk_hash_values)
{
    CHECK_EQ(nnk_hash(""), 0);
    CHECK_EQ(nnk_hash("A"), 33);                              /* 'A' - 32 */
    CHECK_EQ(nnk_hash("AB"), 33 + (34 << 5));
    /* the shift wraps to 0 after 5 characters (0,5,10,15,20) */
    CHECK_EQ(nnk_hash("!!!!!!"), (1 + (1 << 5) + (1 << 10) + (1 << 15) + (1 << 20) + 1) % 0xFFF1);
    /* bytes below 32 wrap through uint8_t */
    CHECK_EQ(nnk_hash("\x1f"), 255);
    /* values from the shipped data.ni (every record's stored hash = hash(name), all 14,753) */
    CHECK_EQ(nnk_hash("MENU\\ICON\\Z_AC_01.DDS.Z"), 0x1a);
    CHECK_EQ(nnk_hash("MAP\\S_HIDDEN1\\TALKOGASUTO.XSO.Z"), 0xf);
}

TEST(nnk_collapse_segments)
{
    char out[80];
    nnk_collapse("MAP\\.\\A.DDS", out);       CHECK_STR(out, "MAP\\A.DDS");
    nnk_collapse("MAP\\X\\..\\A.DDS", out);   CHECK_STR(out, "MAP\\A.DDS");
    nnk_collapse("X\\..\\A", out);            CHECK_STR(out, "..\\A");    /* no '\' left ⇒ ".." */
    nnk_collapse("A\\.B", out);               CHECK_STR(out, "A\\.B");
    nnk_collapse("A\\..B", out);              CHECK_STR(out, "A\\..B");
    nnk_collapse("", out);                    CHECK_STR(out, "");
    /* SJIS pairs copy through even when the trail byte is '\' (0x5C) */
    nnk_collapse("\x95\x5c.\\X", out);        CHECK_STR(out, "\x95\x5c.\\X");
    nnk_collapse("AB\x95", out);              CHECK_STR(out, "AB");       /* dangling lead dropped */
}

/* ---- synthetic archive on disk ---- */
typedef struct { const char *name; const uint8_t *data; uint32_t size; } fent;

static char g_dir[64];

static void write_archive(const char *stem, const fent *f, int n)
{
    char p[160];
    nnk_rec *r = calloc((size_t)n, sizeof *r);
    size_t psz = 0;
    for (int i = 0; i < n; i++) psz += strlen(f[i].name) + 1;
    char *pool = calloc(1, psz);
    uint32_t off = 0, noff = 0;
    snprintf(p, sizeof p, "%s/%s.na", g_dir, stem);
    FILE *na = fopen(p, "wb");
    /* records sorted by hash, as the tools that built the shipped archives did */
    int *ord = malloc(sizeof(int) * (size_t)n);
    for (int i = 0; i < n; i++) ord[i] = i;
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            if (nnk_hash(f[ord[j]].name) < nnk_hash(f[ord[i]].name)) { int t = ord[i]; ord[i] = ord[j]; ord[j] = t; }
    for (int k = 0; k < n; k++) {
        const fent *e = &f[ord[k]];
        r[k].hash = nnk_hash(e->name);
        r[k].size = e->size;
        r[k].offset = off;
        r[k].name = noff;
        fwrite(e->data, 1, e->size, na);
        off += e->size;
        strcpy(pool + noff, e->name);
        noff += (uint32_t)strlen(e->name) + 1;
    }
    fclose(na);
    uint32_t hdr[4] = { 0x00494E4E, (uint32_t)n, (uint32_t)psz, 0 };
    encrypt((uint8_t *)r, sizeof *r * (size_t)n);
    encrypt((uint8_t *)pool, psz);
    snprintf(p, sizeof p, "%s/%s.ni", g_dir, stem);
    FILE *ni = fopen(p, "wb");
    fwrite(hdr, 1, 16, ni);
    fwrite(r, sizeof *r, (size_t)n, ni);
    fwrite(pool, 1, psz, ni);
    fclose(ni);
    free(ord); free(r); free(pool);
}

static const uint8_t D_A[] = "alpha-base", D_B[] = "bravo-base", D_A2[] = "alpha-OVERLAY", D_C[] = "charlie-new";

static void mk_fixture(nnk_vfs *v)
{
    strcpy(g_dir, "/tmp/de-nnk-XXXXXX");
    if (!mkdtemp(g_dir)) abort();
    fent base[] = { { "MAP\\A.DDS", D_A, sizeof D_A }, { "MAP\\B.DDS", D_B, sizeof D_B } };
    fent over[] = { { "MAP\\A.DDS", D_A2, sizeof D_A2 }, { "MENU\\C.TXT", D_C, sizeof D_C } };
    write_archive("data", base, 2);
    write_archive("data_us", over, 2);
    memset(v, 0, sizeof *v);
    for (int i = 0; i < NNK_MAX_SLOTS; i++) v->slot[i].file = INVALID_HANDLE_VALUE;
    char b[80];
    snprintf(b, sizeof b, "%s/", g_dir);
    CHECK_EQ(nnk_mount_base(v, b, 0), 0);
}

static void rm_fixture(nnk_vfs *v)
{
    char cmd[128];
    nnk_release(v);
    snprintf(cmd, sizeof cmd, "rm -rf %s", g_dir);
    if (system(cmd)) {}
}

static int read_all(const char *name, char *buf, int cap)
{
    nnk_file f = { NULL, 0 };
    if (nnk_open(&f, name) < 0) return -1;
    int32_t got = 0;
    nnk_read(&f, buf, (uint32_t)cap, &got);
    return got;
}

TEST(nnk_mount_find_read)
{
    nnk_vfs v;
    mk_fixture(&v);
    char buf[64];
    CHECK_EQ(*g_nnk, &v);
    CHECK_EQ(v.nslots, 1);
    CHECK(v.slot[0].view != NULL);               /* base .na always mapped (names_size quirk) */
    CHECK_EQ(read_all("MAP\\A.DDS", buf, 64), sizeof D_A);
    CHECK_STR(buf, "alpha-base");
    CHECK_EQ(read_all("map\\b.dds", buf, 64), sizeof D_B);          /* upper-cased */
    CHECK_STR(buf, "bravo-base");
    CHECK_EQ(read_all("DATA\\MAP\\B.DDS", buf, 64), sizeof D_B);    /* DATA\ dropped */
    CHECK_EQ(read_all("MAP\\X\\..\\B.DDS", buf, 64), sizeof D_B);   /* collapsed */
    CHECK_EQ(read_all("MAP\\C.DDS", buf, 64), -1);
    /* reads clamp to the entry and advance the position */
    nnk_file f = { NULL, 0 };
    int32_t got = 0;
    CHECK_EQ(nnk_open(&f, "MAP\\A.DDS"), 0);
    CHECK_EQ(nnk_read(&f, buf, 4, &got), 0);    CHECK_EQ(got, 4);
    CHECK_EQ(nnk_read(&f, buf, 64, &got), 0);   CHECK_EQ(got, (int)sizeof D_A - 4);
    CHECK_EQ(nnk_read(&f, buf, 64, &got), 0);   CHECK_EQ(got, 0);
    rm_fixture(&v);
}

TEST(nnk_overlay_merge)
{
    nnk_vfs v;
    mk_fixture(&v);
    char buf[64];
    CHECK_EQ(nnk_mount_overlay(&v, "data_us", 0), 0);
    CHECK_EQ(v.nslots, 2);
    CHECK_EQ(v.count, 3);                         /* A replaced in place, C appended */
    CHECK(v.slot[1].view == NULL);                /* overlays honour map = 0 */
    for (uint32_t i = 1; i < v.count; i++) CHECK(v.tab[i - 1].hash <= v.tab[i].hash);
    nnk_rec *a = nnk_find(&v, "MAP\\A.DDS");
    CHECK(a != NULL);
    CHECK_EQ(a->offset >> 30, 1);
    CHECK_EQ(read_all("MAP\\A.DDS", buf, 64), sizeof D_A2);
    CHECK_STR(buf, "alpha-OVERLAY");
    CHECK_EQ(read_all("MENU\\C.TXT", buf, 64), sizeof D_C);
    CHECK_STR(buf, "charlie-new");
    CHECK_EQ(read_all("MAP\\B.DDS", buf, 64), sizeof D_B);
    CHECK_EQ(nnk_mount_overlay(&v, "missing", 0), NNK_E_FAIL);
    CHECK_EQ(v.nslots, 2);
    rm_fixture(&v);
}

TEST(mbcs_semantics)
{
    /* the VC9 libcmt probe on the Windows box (en-US, ACP 1252) printed, for
     * "map\\test" 92 6E 96 CA 89 9C 95 5C ".dds" after _mbsupr:
     * 4d 41 50 5c 54 45 53 54 92 4e 96 ca 89 8c 95 5c 2e 44 44 53, and _mbsrchr("A\\B" 95 5C, '\\') = +4 */
    unsigned char a[] = "map\\test\x92n\x96\xca\x89\x9c\x95\x5c.dds";
    static const unsigned char want[] = "MAP\\TEST\x92N\x96\xca\x89\x8c\x95\x5c.DDS";
    mbcs_init(1252);
    mbcs_upr(a);
    CHECK(!memcmp(a, want, sizeof want));
    const unsigned char *s = (const unsigned char *)"A\\B\x95\x5c";
    CHECK_EQ(mbcs_rchr(s, '\\') - s, 4);
    mbcs_init(932);
    CHECK_EQ(mbcs_rchr(s, '\\') - s, 1);         /* the 95 5C pair is one character */
    unsigned char b[] = "a\x82\x81z";          /* fullwidth ａ → Ａ (82 60) on cp932 */
    mbcs_upr(b);
    CHECK(!memcmp(b, "A\x82\x60Z", 5));
    mbcs_init(1252);
}

TEST(nnk_codepage_quirk)
{
    /* the stored name of a shipped test texture: TEST地面 = 92 6E 96 CA (trail 'n' lower case) */
    nnk_vfs v;
    memset(&v, 0, sizeof v);
    char name[] = "MAP\\TEST\x92n\x96\xca.DDS";
    nnk_rec r = { nnk_hash(name), 1, 0, 0 };
    v.tab = &r; v.names = name; v.count = 1;
    mbcs_init(932);
    CHECK(nnk_find(&v, name) == &r);              /* cp932: trail bytes untouched */
    mbcs_init(1252);
    CHECK(nnk_find(&v, name) == NULL);            /* cp1252 (en-US, measured): 'n' → 'N' */
}

static jmp_buf g_jb;
static char g_thrown[320];
static void catch_rt(int line, const char *file, const char *msg)
{
    snprintf(g_thrown, sizeof g_thrown, "%s:%d %s", file, line, msg);
    longjmp(g_jb, 1);
}

TEST(unpack_z_entry)
{
    /* a .Z entry: {crc32, usize} + zlib; from the synthetic vectors */
    const uint8_t *t_vec_text_z; size_t t_vec_text_zlen, t_vec_text_rawlen; uint32_t t_vec_text_crc;
    t_vec_text(&t_vec_text_z, &t_vec_text_zlen, &t_vec_text_rawlen, &t_vec_text_crc);
    uint8_t *z = malloc(8 + t_vec_text_zlen);
    uint32_t hdr[2] = { t_vec_text_crc, (uint32_t)t_vec_text_rawlen };
    memcpy(z, hdr, 8);
    memcpy(z + 8, t_vec_text_z, t_vec_text_zlen);
    static const uint8_t junk[16] = { 0 };
    strcpy(g_dir, "/tmp/de-nnk-XXXXXX");
    if (!mkdtemp(g_dir)) abort();
    fent f[] = { { "T.TXT.Z", z, (uint32_t)(8 + t_vec_text_zlen) }, { "BAD.Z", junk, sizeof junk } };
    write_archive("data", f, 2);
    nnk_vfs v;
    memset(&v, 0, sizeof v);
    for (int i = 0; i < NNK_MAX_SLOTS; i++) v.slot[i].file = INVALID_HANDLE_VALUE;
    char b[80];
    snprintf(b, sizeof b, "%s/", g_dir);
    CHECK_EQ(nnk_mount_base(&v, b, 0), 0);
    uint8_t *block = malloc(1 << 16);
    g_scratch = block; g_scratch_cap = 1 << 16; g_scratch_owner = NULL;
    unpack_buf u = { NULL, 0 };
    CHECK(unpack_load(&u, "T.TXT.Z") == block);
    CHECK_EQ(u.size, t_vec_text_rawlen);
    CHECK_EQ(t_crc32(block, u.size), t_vec_text_crc);
    CHECK(unpack_load(&u, "T.TXT.Z") == NULL);    /* block busy until given back */
    scratch_give(block);
    CHECK(unpack_load(&u, "NOPE.Z") == NULL);
    rt_set_handler(catch_rt);
    if (!setjmp(g_jb)) {
        unpack_load(&u, "BAD.Z");                 /* usize 0, zlib header 00 00 → throws */
        rt_set_handler(NULL);
        CHECK(!"BAD.Z did not throw");
    }
    rt_set_handler(NULL);
    CHECK(strstr(g_thrown, "unpack.cpp:141 BAD.Z read error.") != NULL);
    CHECK(g_scratch_owner == NULL);               /* released on the error path */
    g_scratch = NULL; g_scratch_cap = 0;
    free(block);
    free(z);
    rm_fixture(&v);
}
