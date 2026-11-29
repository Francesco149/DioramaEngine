/* gtarec.c — the time attack's records file. See gtarec.h. No float arithmetic. */
#include "gtarec.h"
#include <string.h>
#include "crandom.h"
#include "gsave.h"
#include "gpath.h"
#include "nnk.h"
#include "retail_data.h"

static void *s_null;
static uint8_t s_here;
static const uint32_t s_nokey[5];
static const uint8_t s_norec[648];
static const uint32_t s_nota2[6];
gtarec_refs g_gtarec = { &s_null, &s_null, &s_here, { s_nokey, s_nokey }, { s_nokey, s_nokey }, { s_norec, s_norec }, s_nota2 };
gtarec_calls g_gtarec_calls = { user_save_path, file_create, file_write, file_dtor, MessageBoxA,
                                user_save_path, file_create, file_write, file_dtor, MessageBoxA };
/* record.ta2's key blocks (.rdata; the two are equal): the cloud's 0x5307b8, the file's 0x5307a4 */
RETAIL_STATIC(0x5307b8, const uint32_t, s_ta2_key_cloud, [5]) = { 0xb03e2700u, 0x5e555fa2u, 0x6e032048u, 0xf5859294u, 0x6bef3c05u };
RETAIL_STATIC(0x5307a4, const uint32_t, s_ta2_key_file, [5]) = { 0xb03e2700u, 0x5e555fa2u, 0x6e032048u, 0xf5859294u, 0x6bef3c05u };
#define R (&g_gtarec)
#define K (&g_gtarec_calls)

/* FUN_004c7520: a key block — its n − 4 bytes after the seed dword copied out, a NUL after them, deciphered by the seed
 * (0x4e5b00) */
void ta_key_decode(uint8_t *dst, const uint32_t *src, int32_t n)
{
    memcpy(dst, src + 1, (size_t)(n - 4));
    dst[n - 4] = 0;
    nnk_decrypt(src[0], dst, dst + n - 4);
}

/* the 0x28 + n bytes (0x2B0; record.ta2's 0x40): zeroed, the key block at +0x10, the n record bytes at +0x28, their CRC
 * (+0x24), the seed (+0x20; random_bits(11, 21)), enciphered from +0x24 to the end, then the header (+0 magic, +4 13, +8 a
 * u15 & 0xFFF, +0xC a u32 & 0xFFF0FFF0: those two draws in that order) */
static void build(uint32_t *b, const uint32_t *key, const void *rec, uint32_t n)
{
    memset(b, 0, 0x28 + n);
    ta_key_decode((uint8_t *)&b[4], key, 20);
    memcpy(&b[10], rec, n);
    b[9] = crc32_of(&b[10], n);
    b[8] = random_bits(11, 21);
    nnk_encrypt(b[8], (uint8_t *)&b[9], (uint8_t *)b + 0x28 + n);
    b[0] = 0x367359;
    b[1] = 13;
    b[2] = random_u15() & 0xfff;
    b[3] = random_u32() & 0xfff0fff0u;
}

typedef uint8_t (__attribute__((thiscall)) *cloud_put)(void *o, const char *name, const void *b, uint32_t n);
static inline cloud_put cloud_fn(void *o, uint32_t off) { return *(cloud_put *)(*(uint8_t **)o + off); }

/* the shared body (k: 0 Standard, 1 Catastrophe) */
static void save(int k, const char *name)
{
    uint32_t b[172];
    void *c1 = *R->cloud1;
    if (c1) {
        build(b, R->key_cloud[k], R->records[k], 648);
        if (!cloud_fn(c1, 0)(c1, name, b, 0x2b0))
            K->msgbox(NULL, "Failed to write records\nto the Steam Cloud.", "Ys VI: The Ark of Napishtim", MB_ICONINFORMATION);
        void *c2 = *R->cloud2;
        if (c2) cloud_fn(c2, 4)(c2, name, b, 0x2b0);
        return;
    }
    char path[268];
    K->save_path(path, *R->here);
    strcat(path, name);                                                /* the inline end scan + copy */
    gfile f;
    file_ctor(&f);                                                     /* inlined: the vtable, −1, 0, 0, 0 */
    if (K->create(&f, path, 0x8000000u) >= 0) {
        build(b, R->key_file[k], R->records[k], 648);
        void *c2 = *R->cloud2;
        if (c2) cloud_fn(c2, 4)(c2, name, b, 0x2b0);
        K->write(&f, b, 0x2b0, NULL);
    }
    K->dtor(&f);
}

/* FUN_00441b40 (SEH, an aligned frame): Standard's records → record.ta (.rdata 0x5306c4) */
void ta_records_save(void) { save(0, "record.ta"); }

/* FUN_00441e10 (SEH): Catastrophe's → recordc.ta */
void ta_records_cat_save(void) { save(1, "recordc.ta"); }

/* FUN_004420e0 (SEH): the story's clear times (0x5777ac [6]) → record.ta2 (.rdata 0x5306dc): with Steam's cloud its file
 * (failure: a message box), then the second cloud's; else the save directory's file (File::Create; created: the block, the
 * second cloud's copy, the write), the File destroyed either way. Each path builds the block itself (its own key) */
void ta2_records_save(void)
{
    uint32_t b[16];
    void *c1 = *R->cloud1;
    if (c1) {
        build(b, s_ta2_key_cloud, R->ta2, 0x18);
        if (!cloud_fn(c1, 0)(c1, "record.ta2", b, 0x40))                              /* 0x4421f3 */
            K->ta2_msgbox(NULL, "Failed to write records\nto the Steam Cloud.", "Ys VI: The Ark of Napishtim", MB_ICONINFORMATION);
        void *c2 = *R->cloud2;
        if (c2) cloud_fn(c2, 4)(c2, "record.ta2", b, 0x40);                          /* 0x44222b */
        return;
    }
    char path[268];
    K->ta2_path(path, *R->here);                                                      /* 0x44223f */
    strcat(path, "record.ta2");                                                       /* the inline end scan + copy */
    gfile f;
    file_ctor(&f);                                                                    /* inlined: the vtable, −1, 0, 0, 0 */
    if (K->ta2_create(&f, path, 0x8000000u) >= 0) {                                   /* 0x4422ae */
        build(b, s_ta2_key_file, R->ta2, 0x18);
        void *c2 = *R->cloud2;
        if (c2) cloud_fn(c2, 4)(c2, "record.ta2", b, 0x40);                          /* 0x44238d */
        K->ta2_write(&f, b, 0x40, NULL);                                              /* 0x44239b */
    }
    K->ta2_dtor(&f);                                                                  /* 0x4423af */
}
