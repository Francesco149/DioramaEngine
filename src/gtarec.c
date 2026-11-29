/* gtarec.c — the time attack's records file. See gtarec.h. No float arithmetic. */
#include "gtarec.h"
#include <string.h>
#include "crandom.h"
#include "gsave.h"
#include "gpath.h"
#include "nnk.h"

static void *s_null;
static uint8_t s_here;
static const uint32_t s_nokey[5];
static const uint8_t s_norec[648];
gtarec_refs g_gtarec = { &s_null, &s_null, &s_here, { s_nokey, s_nokey }, { s_nokey, s_nokey }, { s_norec, s_norec } };
gtarec_calls g_gtarec_calls = { user_save_path, file_create, file_write, file_dtor, MessageBoxA };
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

/* the 0x2B0 bytes: zeroed, the key block at +0x10, the records at +0x28, their CRC (+0x24), the seed (+0x20; random_bits
 * (11, 21)), enciphered from +0x24 to the end, then the header (+0 magic, +4 13, +8 a u15 & 0xFFF, +0xC a u32 & 0xFFF0FFF0:
 * those two draws in that order) */
static void build(uint32_t *b, const uint32_t *key, const uint8_t *rec)
{
    memset(b, 0, 0x2b0);
    ta_key_decode((uint8_t *)&b[4], key, 20);
    memcpy(&b[10], rec, 648);
    b[9] = crc32_of(&b[10], 0x288);
    b[8] = random_bits(11, 21);
    nnk_encrypt(b[8], (uint8_t *)&b[9], (uint8_t *)b + 0x2b0);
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
        build(b, R->key_cloud[k], R->records[k]);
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
        build(b, R->key_file[k], R->records[k]);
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
