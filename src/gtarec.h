/* gtarec.h — the time attack's records file: Standard's record.ta 0x441b40 and Catastrophe's recordc.ta 0x441e10 (0x2B0
 * bytes: magic 0x367359, 13, a random u15 & 0xFFF, a random u32 & 0xFFF0FFF0, the deciphered 20-byte key block (0x4c7520),
 * the cipher's seed (random_bits(11, 21)), the CRC of the 648 record bytes, the records — enciphered from the CRC on), to
 * Steam's cloud (0x5b9558: vtable +0, a message box when it fails) or the save directory's file (0x4c72b0, the File
 * class), and the second cloud (0x5b9554: vtable +4) when it exists. Retail globals behind g_gtarec. */
#pragma once
#include <stdint.h>
#include <windows.h>
#include "gfile.h"

typedef struct gtarec_refs {              /* retail addresses in the comments */
    void *const *cloud1;                  /* 0x5b9558 */
    void *const *cloud2;                  /* 0x5b9554 */
    const uint8_t *here;                  /* 0x56ed8c the save directory beside the exe */
    const uint32_t *key_cloud[2];         /* .data 0x530768 / 0x530790 (Standard / Catastrophe) the cloud's key blocks */
    const uint32_t *key_file[2];          /* .data 0x530728 / 0x53077c the file's */
    const uint8_t *records[2];            /* 0x577a50 / 0x5777c8 648 bytes */
} gtarec_refs;
extern gtarec_refs g_gtarec;

typedef struct gtarec_calls {             /* the callees with gates of their own (rhost: retail call gates) */
    int32_t (*save_path)(char *out, uint8_t here);                 /* 0x441c8c / 0x441f… → 0x4c72b0 */
    int32_t (*create)(gfile *f, const char *path, uint32_t attr);  /* 0x441cf8 → 0x4c1870 */
    int32_t (*write)(gfile *f, const void *b, uint32_t n, uint32_t *d);   /* 0x441dc7 → 0x4c1ba0 */
    uint32_t (*dtor)(gfile *f);                                    /* 0x441ddb → 0x4c1da0 */
    int (WINAPI *msgbox)(HWND h, LPCSTR t, LPCSTR c, UINT f);     /* 0x441c4d → [0x52b308] MessageBoxA */
} gtarec_calls;
extern gtarec_calls g_gtarec_calls;

void ta_key_decode(uint8_t *dst, const uint32_t *src, int32_t n);   /* FUN_004c7520 (cdecl) */
void ta_records_save(void);               /* FUN_00441b40 (record.ta) */
void ta_records_cat_save(void);           /* FUN_00441e10 (recordc.ta) */
