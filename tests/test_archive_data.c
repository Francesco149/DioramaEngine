/* test_archive_data.c — the port's VFS + unpack on the user's real archives (skipped when the
 * game copy is absent). Default: a sample of entries; DIORAMA_SLOW=1: every entry.
 * Checks: mount order as FUN_004cff00, counts, every stored hash, every .Z entry unpacks to
 * usize with CRC-32 = header, and every zlib stream ends exactly at its entry's end (which
 * makes the port's read-everything-then-inflate equal to retail's streaming read pattern). */
#include "t.h"
#include "nnk.h"
#include "unpack.h"
#include "inflate.h"
#include "system.h"
#include "mbcs.h"
#include <stdlib.h>

uint32_t t_crc32(const uint8_t *p, size_t n);

static int mount_all(nnk_vfs *v)
{
    const char *g = t_game_dir();
    if (!g) return 0;
    char base[80];
    snprintf(base, sizeof base, "%s/release/", g);
    memset(v, 0, sizeof *v);
    for (int i = 0; i < NNK_MAX_SLOTS; i++) v->slot[i].file = INVALID_HANDLE_VALUE;
    if (nnk_mount_base(v, base, 0) < 0) return -1;
    if (nnk_mount_overlay(v, "data_1201", 0) < 0) return -1;
    if (nnk_mount_overlay(v, "data_a00", 0) < 0) return -1;
    if (nnk_mount_overlay(v, "data_us", 0) < 0) return -1;
    return 1;
}

TEST(archive_data_mount_and_hashes)
{
    nnk_vfs v;
    int m = mount_all(&v);
    if (!m) SKIP("no game data ($DIORAMA_GAME)");
    CHECK_EQ(m, 1);
    CHECK_EQ(v.nslots, 4);
    uint32_t slots[4] = { 0, 0, 0, 0 };
    for (uint32_t i = 0; i < v.count; i++) {
        CHECK_EQ(v.tab[i].hash, nnk_hash(v.names + v.tab[i].name));
        if (i) CHECK(v.tab[i - 1].hash <= v.tab[i].hash);
        slots[v.tab[i].offset >> 30]++;
        CHECK(strlen(v.names + v.tab[i].name) < NNK_NAME_MAX);
    }
    printf("  table %u entries, per slot %u/%u/%u/%u\n", v.count, slots[0], slots[1], slots[2], slots[3]);
    /* overlays: data_us replaces most of its 1,343 names and adds the rest */
    CHECK(nnk_find(&v, "MAP\\S_HIDDEN1\\TALKOGASUTO.XSO.Z") != NULL);
    CHECK_EQ(nnk_find(&v, "MAP\\S_HIDDEN1\\TALKOGASUTO.XSO.Z")->offset >> 30, 3);
    CHECK_EQ(nnk_find(&v, "MAP\\S_45\\S_4535\\S_4535__C.YCO.Z")->offset >> 30, 2);
    nnk_release(&v);
}

TEST(archive_data_unpack_sweep)
{
    nnk_vfs v;
    int m = mount_all(&v);
    if (!m) SKIP("no game data ($DIORAMA_GAME)");
    CHECK_EQ(m, 1);
    int slow = getenv("DIORAMA_SLOW") && *getenv("DIORAMA_SLOW") == '1';
    uint32_t cap = 0;
    uint8_t hdr[8];
    for (uint32_t i = 0; i < v.count; i++) {
        nnk_file f = { &v.tab[i], 0 };
        int32_t got = 0;
        const char *nm = v.names + v.tab[i].name;
        size_t l = strlen(nm);
        if (l < 2 || strcmp(nm + l - 2, ".Z")) continue;
        nnk_read(&f, hdr, 8, &got);
        uint32_t us;
        memcpy(&us, hdr + 4, 4);
        if (us > cap) cap = us;
    }
    uint8_t *block = malloc(cap);
    g_scratch = block; g_scratch_cap = cap; g_scratch_owner = NULL;
    mbcs_init(1252);                              /* the en-US Windows box: quirk #1 */
    uint32_t n_ok = 0, n_bad = 0, n_raw = 0, n_seen = 0, n_unfindable = 0;
    const char *bad = NULL;
    for (uint32_t i = 0; i < v.count; i++) {
        const char *nm = v.names + v.tab[i].name;
        size_t l = strlen(nm);
        int is_z = l >= 2 && !strcmp(nm + l - 2, ".Z");
        if (!is_z) { n_raw++; continue; }
        if (!slow && i % 97 && !strstr(nm, "S_9021__W")) continue;
        n_seen++;
        /* the payload once more, to see where the stream ends */
        nnk_file f = { &v.tab[i], 0 };
        uint8_t *raw = malloc(v.tab[i].size);
        int32_t got = 0;
        nnk_read(&f, raw, v.tab[i].size, &got);
        uint32_t crc, us;
        memcpy(&crc, raw, 4);
        memcpy(&us, raw + 4, 4);
        size_t outlen = 0, used = 0;
        int r = inflate_zlib(raw + 8, v.tab[i].size - 8, block, cap, &outlen, &used);
        free(raw);
        if (r != INFLATE_OK) { n_bad++; bad = nm; continue; }
        CHECK_EQ(outlen, us);
        CHECK_EQ(t_crc32(block, outlen), crc);
        CHECK_EQ(used, v.tab[i].size - 8);
        /* and through the port's unpack path — by name, as the game asks */
        if (!nnk_find(&v, nm)) { n_unfindable++; n_ok++; continue; }
        unpack_buf u = { NULL, 0 };
        CHECK(unpack_load(&u, nm) == block);
        CHECK_EQ(u.size, us);
        CHECK_EQ(t_crc32(block, us), crc);
        scratch_give(block);
        n_ok++;
    }
    printf("  .Z checked %u (ok %u, bad %u%s%s, unfindable by name on cp1252 %u), raw %u, scratch %u bytes%s\n",
           n_seen, n_ok, n_bad, bad ? ": " : "", bad ? bad : "", n_unfindable, n_raw, cap,
           slow ? "" : " (sample; DIORAMA_SLOW=1 for all)");
    /* 8 of the 12 SJIS-named MAP\S_HIDDEN2 textures: TEST地面 (…92 6E…) and TEST壁奥 (…89 9C);
     * TEST壁左 (95 C7 8D B6) has no byte cp1252 upper-cases, so its 4 still resolve */
    if (slow) CHECK_EQ(n_unfindable, 8);
    CHECK_EQ(n_bad, 1);                       /* the zero-filled S_9021__W.YCO.Z (engine quirk #2) */
    CHECK(bad && strstr(bad, "S_9021__W.YCO.Z"));
    g_scratch = NULL; g_scratch_cap = 0;
    free(block);
    nnk_release(&v);
}

/* the vertex shaders FUN_004ef700 loads (data\vs_dx9\NAME.vso, 221 names in src/rshader.c): it
 * reads `size` bytes into a block of size rounded down to whole dwords — every shipped one must
 * be whole dwords (shader bytecode) or retail overruns the block; the port reads the rounded size */
TEST(archive_data_vso_whole_dwords)
{
    nnk_vfs v;
    int m = mount_all(&v);
    if (!m) SKIP("no game data ($DIORAMA_GAME)");
    CHECK_EQ(m, 1);
    uint32_t n = 0;
    for (uint32_t i = 0; i < v.count; i++) {
        const char *nm = v.names + v.tab[i].name;
        if (strncmp(nm, "VS_DX9\\", 7) || !strstr(nm, ".VSO")) continue;   /* the index drops "data\\" */
        n++;
        CHECK_EQ(v.tab[i].size % 4, 0);
    }
    printf("  data\\vs_dx9: %u .vso entries\n", n);
    CHECK(n >= 221);
    nnk_release(&v);
}
