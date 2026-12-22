/* ysf/bootwin.h — the start's parts Ys VI has not (or as functions of their own). */
#pragma once
#include <stdint.h>
#include <windows.h>

typedef struct ybootwin_refs {
    void *sstp_addr;                      /* 0x593270 sockaddr_in's first 14 bytes: AF_INET, port 9801, "127.0.0.1" as text */
    HANDLE (WINAPI *open_mutex)(DWORD access, BOOL inherit, LPCSTR name);          /* OpenMutexA */
    BOOL (WINAPI *close)(HANDLE h);                                                /* CloseHandle */
} ybootwin_refs;
extern ybootwin_refs g_ybootwin;
void yboot_sstp(void);
typedef void **ysteam_init_fn(const void *key);
typedef struct yboot_refs {
    ysteam_init_fn *const *steam_ctx;     /* 0x592750 SteamInternal_ContextInit */
    const void *steam_key;                /* 0x59102c */
    const uint8_t *steam_on, *steam_off;  /* 0x5bdc90, 0x5bdc92 */
    const uint8_t *here;                  /* 0x593374 */
} yboot_refs;
extern yboot_refs g_yboot;
typedef struct yboot_calls {
    int (*atoi)(const char *s);           /* the CRT's */
    ULONGLONG (WINAPI *ver_mask)(ULONGLONG m, DWORD type, BYTE cond);              /* VerSetConditionMask */
    BOOL (WINAPI *ver_verify)(LPOSVERSIONINFOEXW v, DWORD types, DWORDLONG m);     /* VerifyVersionInfoW */
} yboot_calls;
extern yboot_calls g_yboot_calls;
void *ysteam_ctx(void);                   /* YSF_004059d0 */
int32_t ynet_state(const char *arg);      /* YSF_004059f0 */
int32_t yos_vista(void);                  /* YSF_00405c00 */
char *yini_path(char *out);               /* YSF_00405db0 */
