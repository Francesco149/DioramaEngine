/* gquit.h — the game's shutdown 0x40a820 (the ini written back, the subsystems torn down) + the title's Exit 0x4984d0.
 *   0x40a820 (app_main 0x40aa50's, once the pump ends): when 0x56ed8d (the quit flag) the user save path + "ys6_win.ini" is
 *   loaded into a CIniFile (src/ginifile.c), [kernel] (0x4086c0) and [game] / [renderer] / [audio] / [input] (0x4084c0)
 *   written into it, saved, freed; the IME context re-attached (pre-Vista), the device's buffers / textures lost (0x40ad20),
 *   the engine's blocks (0x4cc4d0), the game's tables (0x446080), the platform (0x4cfa60), the window hidden + its class
 *   unregistered, the cursor shown, the pools (0x433810), the mutex, COM, Steam / Galaxy.
 * Retail globals behind g_gquit (+ g_gboot / g_gapp / g_gapp_init / g_gplatform / g_gaudio / g_rd / g_gobj / g_gpools,
 * already bound); every Win32 / CRT / still-retail call one g_gquit_calls field. Ported callees with a context of their own
 * (rhost: the ESP their retail call would give them) are called directly inside GQ_E(kind, depth, …): `enter(kind, the
 * call's depth below the running function's entry)` / `leave()` (the port's own build: no-ops). A tail jump: depth GQ_JMP. */
#pragma once
#include <stdint.h>
#include <windows.h>
#include "ginifile.h"

typedef struct gq_item20 { void *a, *b, *c; uint32_t unk[2]; } gq_item20;   /* 0x578a70 → [256] (new[]; +0 / +4 / +8 new[]) */
typedef struct gq_sword { uint8_t unk[0x30]; void *buf; } gq_sword;         /* 0x57ca08 [8], 0x34 bytes: +0x30 new[] (0x4ba630) */
typedef struct gq_cut { uint8_t unk[0x18]; void *buf; } gq_cut;             /* 0x5797b8: +0x18 new[] (0x43b1f0) */
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gq_item20) == 0x14 && sizeof(gq_sword) == 0x34, "gquit");
#endif

typedef struct gquit_refs {               /* retail addresses in the comments */
    void **eng_blocks[4];                 /* 0x5dab50 0x5dab5c 0x5dab64 0x5dab74: the engine's new[] blocks (0x4cc4d0) */
    void **blk_577cf0;                    /* 0x577cf0 new[] */
    struct rtext *menu_text;              /* 0x57db48 the text object (0x4df270) */
    void *cams;                           /* 0x579708 gcams (gregion.h; 0x43a220) */
    gq_cut *cut;                          /* 0x5797b8 (0x43b1f0) */
    void **zones;                         /* 0x57980c → new[] (0x43a9e0) */
    void **blocks6[6];                    /* 0x578a90 0x578a94 0x578a98 0x578a9c 0x578bf0 0x578bfc new[] */
    gq_item20 **items20;                  /* 0x578a70 */
    void **subst[2];                      /* 0x5a0894, 0x5a0890 the substitution table's blocks (0x446fd0, in that order) */
    gq_sword *swords;                     /* 0x57ca08 [8] (0x42fed0: from the last) */
    uint8_t *recs16;                      /* 0x57bfbc [165] × 16: +0 new[] (0x446080: from the last, 0x57c9fc) */
    uint8_t *anis;                        /* 0x57a1d8 [239] ani_file (0x446080: from the last, 0x57bf98) */
    void **res_tex;                       /* 0x578064 [643] (0x443fd0: rc_release(·, 0) every one, even NULL) */
    void **res_mdl;                       /* 0x577d34 [200] (0x444000: rc_release(·, 1) the non-NULL) */
    HFONT *font;                          /* 0x577790 (DeleteObject) */
    const char *osaka_en;                 /* .rdata 0x52cc48 "; use osaka.exe for dictionary" */
    const char *osaka_ja;                 /* .rdata 0x52cc28 the Japanese one (language ≠ 1) */
} gquit_refs;
extern gquit_refs g_gquit;

enum {                                    /* GQ_E kinds: the ported callees with a context (rhost maps them to its own) */
    GQ_K_SHUT, GQ_K_KCFG, GQ_K_GCFG, GQ_K_SFLT, GQ_K_HAS, GQ_K_SBYTE, GQ_K_TABLES, GQ_K_CAMS, GQ_K_RTAB, GQ_K_MTAB,
    GQ_K_OWN_N,                           /* the package's own functions above (rhost: their rows push them too) */
    GQ_K_USP = GQ_K_OWN_N,                /* 0x4c72b0 gpath.c */
    GQ_K_GI_INIT, GQ_K_GI_LOAD, GQ_K_GI_SAVE, GQ_K_GI_FREE, GQ_K_GI_SELECT, GQ_K_GI_SINT, GQ_K_GI_SSTR, GQ_K_GI_FIND,
    GQ_K_GI_ITEM, GQ_K_GI_ASSIGN,         /* ginifile.c (GI_*) */
    GQ_K_OBJRESET, GQ_K_GCAMS, GQ_K_RCREL, GQ_K_PURGE,   /* 0x436900 gobj.c, 0x4397e0 gregion.c, 0x4dc450 gcache.c, 0x4dc250 gmisc2.c */
    GQ_K_N
};
#define GQ_JMP ((uint32_t)-4)             /* a tail jump: the callee's entry ESP = the caller's */

typedef struct gquit_calls {
    void (*enter)(int kind, uint32_t depth);
    void (*leave)(void);
    /* 0x40a820 (cdecl; SEH frame + sub 144h + 2 pushes: the body at entry − 0x158) */
    BOOL (WINAPI *version)(LPOSVERSIONINFOA v);           /* 0x40a90b → [0x52b2a0] GetVersionExA */
    HIMC (WINAPI *ime_assoc)(HWND h, HIMC c);             /* 0x40a92a → 0x4f5df4 (jmp [0x52b070] ImmAssociateContext) */
    void (*platform)(void);                               /* 0x40a93e → 0x4cfa60 (depth 0x158; integration: → gq_platform_teardown) */
    BOOL (WINAPI *is_window)(HWND h);                     /* 0x40a94d → [0x52b2ec] IsWindow */
    BOOL (WINAPI *show)(HWND h, int c);                   /* 0x40a960 → [0x52b338] ShowWindow */
    int (WINAPI *cursor)(BOOL on);                        /* 0x40a978 → [0x52b34c] ShowCursor (TRUE until ≥ 0) */
    HMODULE (WINAPI *module)(LPCSTR n);                   /* 0x40a980 → [0x52b274] GetModuleHandleA */
    BOOL (WINAPI *unregister)(LPCSTR c, HINSTANCE i);     /* 0x40a98c → [0x52b2e8] UnregisterClassA ("Falcom") */
    BOOL (WINAPI *mutex_release)(HANDLE h);               /* 0x40a9a1 → [0x52b210] ReleaseMutex */
    BOOL (WINAPI *close)(HANDLE h);                       /* 0x40a9ae → [0x52b240] CloseHandle */
    void (WINAPI *co_uninit)(void);                       /* 0x40a9be → [0x52b470] CoUninitialize */
    void (*steam_shutdown)(void);                         /* 0x40a9d6 → [0x56ec58] SteamAPI_Shutdown (delay-load slot) */
    void (*listeners_clear)(void *self);                  /* 0x40a9f3 → 0x4bef20 (thiscall on 0x56eeb0; depth 0x158;
                                           * integration: → gt_listeners_clear) */
    void *(*galaxy_get)(void);                            /* 0x40aa07 / 0x40aa0d → [0x56ec38] GalaxyFactory::GetInstance */
    void (*galaxy_shutdown)(void *g);                     /* 0x40aa16 → [[g] + 0x10] (thiscall: IGalaxy's Shutdown) */
    void (*galaxy_reset)(void);                           /* 0x40aa18 → [0x56ec40] GalaxyFactory::ResetInstance */
    /* 0x4cb410 */
    int32_t (*sprintf_)(char *buf, const char *fmt, ...); /* 0x4cb442 → 0x4f6444 sprintf ("%0.8f", the value as a double) */
    /* 0x446080 */
    BOOL (WINAPI *delete_object)(HGDIOBJ o);              /* 0x4461bd → [0x52b054] DeleteObject */
    /* 0x433810: the 26 pools' blocks (the CRT's) */
    void (*free_)(void *p);                               /* → 0x4fb15f free */
    void (*aligned_free)(void *p);                        /* → 0x4fad2d _aligned_free */
    /* 0x4984d0 */
    BOOL (WINAPI *post)(HWND w, UINT m, WPARAM wp, LPARAM lp);   /* 0x4984dc → [0x52b358] PostMessageA (WM_CLOSE) */
} gquit_calls;
extern gquit_calls g_gquit_calls;

void gq_shutdown(void);                   /* FUN_0040a820 (cdecl) */
void gq_cfg_kernel(cini *f);              /* FUN_004086c0 (cdecl): [""] IniVersion 0x103 (hex), [kernel] WindowPosX / Y */
void gq_cfg_game(cini *f);                /* FUN_004084c0 (cdecl): [game] [renderer] [audio] [input] */
uint8_t gq_ini_has(cini *f, const char *key);                         /* FUN_004c9040 (thiscall, retn 4; EAX 0 / 1) */
ms_string *gq_ini_set_float(cini *f, const char *key, float v);       /* FUN_004cb410 (thiscall, retn 8) */
ms_string *gq_ini_set_byte(cini *f, const char *key, uint8_t v, int32_t radix);   /* FUN_004cb8a0 (thiscall: jmp 0x4cb480) */
void gq_dev_lose(void);                   /* FUN_0040ad20 (cdecl) */
void gq_eng_free(void);                   /* FUN_004cc4d0 (cdecl) */
void gq_tables_free(void);                /* FUN_00446080 (cdecl) */
void gq_items20_free(void);               /* FUN_00426d20 (cdecl) */
void gq_swords_free(void);                /* FUN_0042fed0 (cdecl) */
void gq_sword_free(gq_sword *s);          /* FUN_004ba630 (thiscall) */
void gq_cams_free(void *cams);            /* FUN_0043a220 (thiscall: 0x4397e0, then +0 new[]) */
void gq_zones_free(void **z);             /* FUN_0043a9e0 (thiscall: +0 new[]) */
void gq_cut_free(gq_cut *c);              /* FUN_0043b1f0 (thiscall: +0x18 new[]) */
void gq_res_tex_free(void);               /* FUN_00443fd0 (cdecl) */
void gq_res_mdl_free(void);               /* FUN_00444000 (cdecl) */
void gq_subst_free(void);                 /* FUN_00446fd0 (cdecl) */
void gq_pools_free(void);                 /* FUN_00433810 (cdecl) */
BOOL gq_title_exit(void);                 /* FUN_004984d0 (the title's Exit: PostMessageA(hwnd, WM_CLOSE, 0, 0)) */
