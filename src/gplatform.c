/* gplatform.c — the Steam / Galaxy layer. See gplatform.h. No float arithmetic. */
#include "gplatform.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* PORT-DEBT(platform-glue, stub, 0x4c1510): the platform-present paths' glue (the stats object 0x4c1510, the achievements
 * list 0x4c0920, the stat / achievement wrappers 0x4bfdf0 0x4bfa80 0x4bc040 0x4bfb80 0x4bffd0, Galaxy's User / Stats
 * 0x4bb420 / 0x4bb440, std::string 0x4bf000 / 0x409620) is unported: rhost binds retail's VAs (never reached: the DLLs are
 * whited out), the port's own build no-ops */
/* ---- the port's own build: the host CRT, the Win32 imports; no platform DLL glue (the probes find none it can use) */
static uint8_t no_steam_init(void) { return 0; }
static void *no_ptr(void) { return 0; }
static void *no_ctx(void *k) { (void)k; return 0; }
static void *__attribute__((thiscall)) no_ctor(void *o) { return o; }
static void __attribute__((thiscall)) no_this(void *o) { (void)o; }
static void no_stat_get(const char *n, int32_t *v) { (void)n; (void)v; }
static void no_stat_set(const char *n, int32_t v) { (void)n; (void)v; }
static void no_void(void) {}
static void no_ach_set(const char *n) { (void)n; }
static void no_ach_flush(int32_t k) { (void)k; }
static void *no_str(void *s, const char *c) { (void)c; return s; }
static void *h_fopen(const char *n, const char *m) { return fopen(n, m); }
static int32_t h_fclose(void *f) { return fclose((FILE *)f); }
static void *h_new(uint32_t n) { return malloc(n); }
static uint8_t s_steam, s_galaxy, s_steam_off, s_galaxy_on = 1;
static uint32_t s_cloud1, s_stats_obj, s_cloud2;
static int32_t s_lang = 1;
static HWND s_hwnd;
gplatform_refs g_gplatform = { &s_steam, &s_galaxy, &s_steam_off, &s_galaxy_on, &s_cloud1, &s_stats_obj, &s_cloud2, &s_lang, &s_hwnd };
gplatform_calls g_gplatform_calls = { h_fopen, h_fclose, sprintf, _stricmp, h_new, IsDebuggerPresent, VerSetConditionMask,
                                      VerifyVersionInfoW, SetWindowTextA, no_steam_init, no_ctx, no_ptr, no_ptr, no_ctor, no_this,
                                      no_stat_get, no_stat_set, no_void, no_ach_set, no_ach_flush, no_ptr, no_ptr, no_str, no_this };
#define R (&g_gplatform)
#define K (&g_gplatform_calls)

typedef void *(__attribute__((thiscall)) *vfn0)(void *o);
typedef uint8_t (__attribute__((thiscall)) *vfn_u32)(void *o, uint32_t a);
static inline void *vt(void *o, uint32_t off) { return *(void **)(*(uint8_t **)o + off); }
static inline void *at(void *o, uint32_t off) { return *(void **)((uint8_t *)o + off); }

/* FUN_00406670: Windows at least major.minor service pack sp — an OSVERSIONINFOEXW zeroed (size 0x11C), the three numbers,
 * the condition mask (minor, major, service pack major: each VER_GREATER_EQUAL, in that order) and VerifyVersionInfoW
 * (VER_MINORVERSION | VER_MAJORVERSION | VER_SERVICEPACKMAJOR) — non-zero → 1 */
uint8_t os_at_least(uint16_t major, uint16_t minor, uint16_t sp)
{
    OSVERSIONINFOEXW v;
    memset(&v, 0, sizeof v);
    v.dwOSVersionInfoSize = 0x11c;
    ULONGLONG m = K->ver_mask(0, VER_MINORVERSION, VER_GREATER_EQUAL);   /* 0x4066e8 */
    m = K->ver_mask(m, VER_MAJORVERSION, VER_GREATER_EQUAL);             /* 0x4066ec */
    m = K->ver_mask(m, VER_SERVICEPACKMAJOR, VER_GREATER_EQUAL);         /* 0x4066f0 */
    v.dwMajorVersion = major;
    v.dwMinorVersion = minor;
    v.wServicePackMajor = sp;
    return K->ver_verify(&v, VER_MINORVERSION | VER_MAJORVERSION | VER_SERVICEPACKMAJOR, m) != 0;   /* 0x406723 */
}

/* what the two games differ in: the Steam application, the title */
#ifdef DE_GAME_YSF
#define PF_APP 0x329d8u
#define PF_TITLE "Ys: The Oath in Felghana"
#else
#define PF_APP 0x4c4dcu
#define PF_TITLE "Ys VI: The Ark of Napishtim"
#endif
/* FUN_00408180 / YSF_00407770 (SEH): the platform start-up —
 * the flags 0x56eeac / 0x56eead = whether steam_api.dll / Galaxy.dll open ("r": fopen, fclose); IsDebuggerPresent (its
 * result unread); the cloud / stats objects 0. Steam found: the API started (SteamAPI_Init) and the app (312540) owned
 * (the context's +0x18: vtable +0x18) — else 0x56eeae = 1 —, then its stats requested (+0x14: vtable +0), the remote
 * storage (+0x24) kept, the stats object made (new 0x67F8, 0x4c1510); the language "english", or Steam's (+0x18: vtable
 * +0x10, "%s") while it runs; 0x55783c = it is not "japanese" (_stricmp). Windows 6+ (0x406670 (6, 0, 0)) with Galaxy
 * found: its instance made and initialized (vtable +8: the client id, the secret, 1), then while signed in (0x557840) the
 * achievements list (0x4c0920 on 0x56eeb0) and the instance's listener (vtable +0x14 → its vtable +0x18 (0)); not 6+: the
 * Galaxy flag 0. No release\data_us.na: 0x55783c = 0. The window's title "Ys VI: The Ark of Napishtim" + " (Steam)" while
 * Steam runs (SetWindowTextA, "%s%s%s"). AL 1.
 * PORT-DEBT(platform-galaxy-eh, simplified, 0x408395): Galaxy's two calls run in try blocks (the init's catch clears
 * 0x557840, the listener's prints what() to stderr) — the port has no C++ exceptions; reached only with Galaxy.dll */
uint8_t platform_startup(void)
{
    *R->steam = 0;
    *R->galaxy = 0;
    void *f = K->fopen_("steam_api.dll", "r");                         /* 0x4081d4 */
    if (f) {
        *R->steam = 1;
        K->fclose_(f);
    }
    f = K->fopen_("Galaxy.dll", "r");                                  /* 0x4081fa */
    if (f) {
        *R->galaxy = 1;
        K->fclose_(f);
    }
    K->is_debugger();                                                  /* 0x408216 */
    *R->cloud1 = 0;
    *R->stats_obj = 0;
    *R->cloud2 = 0;
    if (*R->steam) {
        *R->steam_off = 0;
        if (!K->steam_init()) *R->steam_off = 1;                       /* 0x408240 */
        else {
            void *apps = at(K->steam_ctx(R->steam_ctx_key), 0x18);
            if (!((vfn_u32)vt(apps, 0x18))(apps, PF_APP)) *R->steam_off = 1;   /* BIsSubscribedApp(312540) */
            else if (!*R->steam_off) {
                void *us = at(K->steam_ctx(R->steam_ctx_key), 0x14);
                ((vfn0)vt(us, 0))(us);                                 /* 0x408298 */
                *R->cloud1 = (uint32_t)(uintptr_t)at(K->steam_ctx(R->steam_ctx_key), 0x24);
                void *o = K->new_(0x67f8);                             /* 0x4082ae */
                *R->stats_obj = (uint32_t)(uintptr_t)(o ? K->stats_ctor(o) : 0);   /* 0x4082c2 */
            }
        }
        char lang[256];
        memcpy(lang, "english", 8);                                    /* .rdata 0x52cba4 */
        if (!*R->steam_off) {
            void *apps = at(K->steam_ctx(R->steam_ctx_key), 0x18);
            K->sprintf_(lang, "%s", (const char *)((vfn0)vt(apps, 0x10))(apps));   /* 0x408318 */
        }
        *R->lang = K->stricmp_(lang, "japanese") != 0;                 /* 0x40832c */
    }
    if (!os_at_least(6, 0, 0)) *R->galaxy = 0;                         /* 0x408343 */
    else if (*R->galaxy) {
        const char *secret = *R->galaxy_secret, *id = *R->galaxy_id;
        void *g = K->galaxy_create();                                  /* 0x408379 */
        ((void (__attribute__((thiscall)) *)(void *, const char *, const char *, uint32_t))vt(g, 8))(g, id, secret, 1);
        if (*R->galaxy_on) {
            K->ach_list_init(R->ach_list);                             /* 0x4083c2 */
            void *l = K->galaxy_get();                                 /* 0x4083d4 */
            if (l) {
                void *i = K->galaxy_get();                             /* 0x4083da */
                l = ((vfn0)vt(i, 0x14))(i);
            }
            ((void (__attribute__((thiscall)) *)(void *, uint32_t))vt(l, 0x18))(l, 0);
        }
    }
    f = K->fopen_("release\\data_us.na", "r");                         /* 0x408432 */
    if (f) K->fclose_(f);
    else *R->lang = 0;
    const char *steam = (*R->steam && !*R->steam_off) ? " (Steam)" : "";
    char title[1024];
    K->sprintf_(title, "%s%s%s", PF_TITLE, steam, "");   /* 0x40847d */
    K->set_title(*R->hwnd, title);                                     /* 0x40848f */
    return 1;
}

/* one of the two stats: "STAT_<name>" read (0x4bfdf0) and raised to n (0x4bfa80, stored 0x4bc040); at the threshold its
 * achievement set unless already (0x4bfc80 / 0x4bfb80, with a platform), then 0x4bffd0(0) */
static void stat_sync(const char *const *name, int32_t n, int32_t at_n)
{
    int32_t v = 0;
    K->sprintf_(R->stat_buf, "STAT_%s", *name);
    K->stat_get(R->stat_buf, &v);
    if (n > v) {
        K->sprintf_(R->stat_buf, "STAT_%s", *name);
        K->stat_set(R->stat_buf, n);
        K->stats_store();
    }
    if (n >= at_n) {
        if (*R->steam || *R->galaxy) {
            uint8_t got = 0;
            platform_ach_get(*name, &got);
            if (!got) K->ach_set(*name);
        }
        K->ach_flush(0);
    }
}

/* FUN_004c03c0: with a platform (0x56eeac or 0x56eead): the items held — 0x579ac8 [16], each > 0 counted, the fourth only
 * while none before it was — to "STAT_" 0x568e50 (15: its achievement); the emel — 0x579b98 [5] > 0 counted — to
 * 0x568e38 (5). 0: no platform (retail returns EAX as it came) */
int32_t platform_stats(void)
{
    if (!*R->steam && !*R->galaxy) return 0;
    int32_t n = 0;
    for (int32_t j = 0; j < 16; j++) {
        if (j == 3 && n) continue;
        if (R->items[j] > 0) n++;
    }
    stat_sync(R->stat_items, n, 15);
    n = 0;
    for (int32_t j = 0; j < 5; j++)
        if (R->emel[j] > 0) n++;
    stat_sync(R->stat_emel, n, 5);
    return 1;
}

/* FUN_004bfc80 / YSF_00502560 (SEH): an achievement's state into *got — Steam running: the context's +0x14 (vtable +0x18: name, got),
 * its result kept; Galaxy signed in: the user's id (User 0x4bb420: vtable +8) and Stats (0x4bb440: vtable +0x1C: the name
 * as a std::string's (0x4bf000 / 0x409620), got, 0x5b9550, the id by value), then *got cleared when Steam said no. AL
 * *got (the rest of EAX: rhost composes retail's) */
uint8_t platform_ach_get(const char *name, uint8_t *got)
{
    uint32_t steam_got = 1;
    if (*R->steam && !*R->steam_off) {
        void *us = at(K->steam_ctx(R->steam_ctx_key), 0x14);
        ((void (__attribute__((thiscall)) *)(void *, const char *, uint8_t *))vt(us, 0x18))(us, name, got);
        steam_got = *got;
    }
    if (!*R->galaxy || !*R->galaxy_on) return *got;
    void *user = K->galaxy_user();                                     /* 0x4bfd10 */
    void *stats = K->galaxy_stats();                                   /* 0x4bfd17 */
    uint32_t tmp[9];
    uint8_t *s = K->str_ctor(tmp, name);                               /* 0x4bfd26 */
    const char *c = *(uint32_t *)(s + 0x18) < 16 ? (const char *)(s + 4) : *(const char **)(s + 4);
    uint32_t id[2];
    ((void *(__attribute__((thiscall)) *)(void *, uint32_t *))vt(user, 8))(user, id);
    ((void (__attribute__((thiscall)) *)(void *, const char *, uint8_t *, void *, uint32_t, uint32_t))vt(stats, 0x1c))(
        stats, c, got, R->ach_time, id[0], id[1]);
    K->str_tidy(tmp);                                                  /* 0x4bfd78 */
    if (*got && !steam_got) *got = 0;
    return *got;
}
