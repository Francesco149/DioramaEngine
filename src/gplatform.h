/* gplatform.h — the Steam / Galaxy layer: the start-up 0x408180 (the DLLs probed by fopen, Steam's API started and its
 * cloud / stats objects, the language, Windows 6+'s Galaxy init, release\data_us.na, the window title), the Windows
 * version test 0x406670, the items-held / emel stats 0x4c03c0 and the achievement query 0x4bfc80. Without the DLLs
 * (rhost whites them out; a copy without them) retail takes its no-platform paths: the port takes them exactly. The
 * platform-present paths are ported to the same structure; their callees that are platform glue still unported (the
 * stats object 0x4c1510, the achievements list 0x4c0920, the stat / achievement wrappers 0x4bfdf0 0x4bfa80 0x4bc040
 * 0x4bfb80 0x4bffd0, Galaxy's User / Friends 0x4bb420 / 0x4bb440, the std::string helpers 0x4bf000 / 0x409620) go
 * through gplatform_calls, as do the DLLs' delay-load slots (.data 0x56ec38 …). Retail globals behind g_gplatform. */
#pragma once
#include <stdint.h>
#include <windows.h>

typedef struct gplatform_refs {           /* retail addresses in the comments */
    uint8_t *steam;                       /* 0x56eeac steam_api.dll found */
    uint8_t *galaxy;                      /* 0x56eead Galaxy.dll found (and Windows 6+) */
    uint8_t *steam_off;                   /* 0x56eeae Steam's API did not start / the app is not owned */
    uint8_t *galaxy_on;                   /* 0x557840 Galaxy signed in (.data: 1; its init's catch clears it) */
    uint32_t *cloud1;                     /* 0x5b9558 Steam's remote storage (the context's +0x24) */
    uint32_t *stats_obj;                  /* 0x5b955c the stats object (new 0x67F8, 0x4c1510) */
    uint32_t *cloud2;                     /* 0x5b9554 */
    int32_t *lang;                        /* 0x55783c 1: not Japanese */
    const HWND *hwnd;                     /* 0x56eea4 */
    void *steam_ctx_key;                  /* .data 0x557710 (SteamInternal_ContextInit's argument) */
    char *const *galaxy_id;               /* 0x55787c → "48766841064064101" */
    char *const *galaxy_secret;           /* 0x557880 */
    void *ach_list;                       /* 0x56eeb0 (gminit.h: the Item56 vector) */
    const char *const *stat_items;        /* 0x568e50 the items-held stat's name */
    const char *const *stat_emel;         /* 0x568e38 */
    const int32_t *items;                 /* 0x579ac8 [16] */
    const int32_t *emel;                  /* 0x579b98 [5] */
    char *stat_buf;                       /* 0x5b9150 "STAT_%s" */
    void *ach_time;                       /* 0x5b9550 (Galaxy's unlock time out) */
} gplatform_refs;
extern gplatform_refs g_gplatform;

typedef struct gplatform_calls {          /* one per retail call site (rhost: the CRT's ports, retail's IAT, unported VAs) */
    void *(*fopen_)(const char *n, const char *m);        /* 0x4081d4 0x4081fa 0x408432 → 0x4f8ff6 fopen */
    int32_t (*fclose_)(void *f);                          /* 0x4081e8 0x40820e 0x40843f → 0x4f8eb6 fclose */
    int32_t (*sprintf_)(char *b, const char *f, ...);     /* 0x408318 0x40847d 0x4c0452 … → 0x4f6444 sprintf */
    int32_t (*stricmp_)(const char *a, const char *b);    /* 0x40832c → 0x4f8ded _stricmp */
    void *(*new_)(uint32_t n);                            /* 0x4082ae → 0x4f87fa operator new */
    BOOL (WINAPI *is_debugger)(void);                     /* 0x408216 → [0x52b26c] IsDebuggerPresent */
    ULONGLONG (WINAPI *ver_mask)(ULONGLONG m, DWORD t, BYTE c);   /* 0x4066e8 0x4066ec 0x4066f0 → [0x52b2a4] */
    BOOL (WINAPI *ver_verify)(OSVERSIONINFOEXW *v, DWORD t, DWORDLONG m);   /* 0x406723 → [0x52b238] VerifyVersionInfoW */
    BOOL (WINAPI *set_title)(HWND h, LPCSTR s);           /* 0x40848f → [0x52b31c] SetWindowTextA */
    /* the platform DLLs (their delay-load slots: called only when the DLL was found) */
    uint8_t (*steam_init)(void);                          /* 0x408240 → [0x56ec6c] SteamAPI_Init */
    void *(*steam_ctx)(void *key);                        /* 0x40825e … → [0x56ec48] SteamInternal_ContextInit (cdecl) */
    void *(*galaxy_create)(void);                         /* 0x408379 → [0x56ec3c] GalaxyFactory::CreateInstance */
    void *(*galaxy_get)(void);                            /* 0x4083d4 0x4083da → [0x56ec38] GalaxyFactory::GetInstance */
    /* the unported platform glue (PORT-DEBT platform-glue) */
    void *(__attribute__((thiscall)) *stats_ctor)(void *o);            /* 0x4082c2 → 0x4c1510 */
    void (__attribute__((thiscall)) *ach_list_init)(void *v);          /* 0x4083c2 → 0x4c0920 (ECX 0x56eeb0) */
    void (*stat_get)(const char *name, int32_t *v);                    /* 0x4c0461 0x4c0539 → 0x4bfdf0 */
    void (*stat_set)(const char *name, int32_t v);                     /* 0x4c048b 0x4c0563 → 0x4bfa80 */
    void (*stats_store)(void);                                         /* 0x4c0493 0x4c056b → 0x4bc040 */
    void (*ach_set)(const char *name);                                 /* 0x4c04d1 0x4c05aa → 0x4bfb80 */
    void (*ach_flush)(int32_t k);                                      /* 0x4c04da 0x4c05b3 → 0x4bffd0 */
    void *(*galaxy_user)(void);                                        /* 0x4bfd10 → 0x4bb420 */
    void *(*galaxy_stats)(void);                                       /* 0x4bfd17 → 0x4bb440 */
    void *(*str_ctor)(void *s, const char *c);                         /* 0x4bfd26 → 0x4bf000 (std::string from c) */
    void (__attribute__((thiscall)) *str_tidy)(void *s);               /* 0x4bfd78 → 0x409620 */
} gplatform_calls;
extern gplatform_calls g_gplatform_calls;

uint8_t os_at_least(uint16_t major, uint16_t minor, uint16_t sp);   /* FUN_00406670 (cdecl; EAX 0 / 1) */
uint8_t platform_startup(void);           /* FUN_00408180 (cdecl; AL 1) */
int32_t platform_stats(void);             /* FUN_004c03c0 (cdecl; 0: no platform — retail returns EAX as it came) */
uint8_t platform_ach_get(const char *name, uint8_t *got);   /* FUN_004bfc80 (cdecl; AL *got) */
