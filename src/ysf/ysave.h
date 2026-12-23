/* ysf/ysave.h — game/g_save.cpp: the game saved (the format: gsave.h's, other offsets), a ring buffer's put. */
#pragma once
#include "win32.h"
#include "d3dbuf.h"
#include "gwnddemo.h"
#include "ysf/gtabs.h"

enum { YSV_SIZE = 0x1c28, YSV_HDR = 0xbc, YSV_MAGIC = 0x337359 };      /* "Ys3" */

typedef struct ysave_refs {
    uint8_t *block;                       /* 0x5c4118 */
    const char *place;                    /* 0x593744 */
    const uint32_t *unk_5728;             /* 0x5c5728 */
    const uint8_t *here;                  /* 0x593374 */
    void *const *steam, *const *gog;      /* 0x59533c, 0x595338 */
    const void *file_vt;                  /* 0x554cc4 */
} ysave_refs;
extern ysave_refs g_ysave;
typedef struct ysave_calls {
    void (WINAPI *GetLocalTime)(LPSYSTEMTIME);
    int (WINAPI *MessageBoxA)(HWND, LPCSTR, LPCSTR, UINT);
    BOOL (WINAPI *DeleteFileA)(LPCSTR);
} ysave_calls;
extern ysave_calls g_ysave_calls;

typedef void **ysteam_ctx_fn(const void *key);
typedef struct ymapgo_refs {
    const int32_t *here;                  /* 0x5c4238 the map */
    int32_t *next;                        /* 0x5c423c the change under way (0: none) */
    const int32_t *fell;                  /* 0x5c5678 (hud.h g_yhud.fell) */
    int32_t *unk_5bd4;                    /* 0x5c5bd4 */
    const uint8_t *steam_on, *steam_off;  /* 0x5bdc90, 0x5bdc92 */
    const void *steam_key;                /* 0x59102c */
    void *const *board;                   /* 0x595340 the leaderboards object */
    const uint8_t *attack;                /* 0x5c1f7b 1: a time attack */
    const int32_t *very_easy, *easy, *inferno, *difficulty;   /* 0x5c5738, 0x5c5644, 0x5c5730, 0x5c5648 */
    uint32_t *flags;                      /* 0x594754 the frame's */
    uint8_t *halt;                        /* 0x594763 the scripts'  */
    uint8_t *mode;                        /* 0x5c41e8 the visit's */
    ysteam_ctx_fn *const *steam_ctx;      /* 0x592750 SteamInternal_ContextInit */
} ymapgo_refs;
extern ymapgo_refs g_ymapgo;
typedef struct ymapgo_calls {             /* the platform's glue: Steam is off under the bench */
    void (*find)(int32_t stage);          /* 0x421f1a -> 0x4df870 */
    void (*presence)(const char *text);   /* 0x422044 -> 0x506340 */
} ymapgo_calls;
extern ymapgo_calls g_ymapgo_calls;
int32_t ymap_change(int32_t map, int32_t force);                       /* YSF_00421e70 */

uint8_t vb24_put(d3dvbuf *vb, uint32_t n, const void *v, uint32_t *start);   /* YSF_00420b40 */
int32_t ysv_save(const char *name);                                    /* YSF_00420d20 */
int32_t ystage_of(int32_t map);           /* YSF_00421d10 (EAX) */

int32_t ysv_delete(const char *name);                                  /* YSF_004212d0 (ECX) */
int32_t ysv_load(const char *name);                                    /* YSF_004213e0 (ECX) */
int32_t ysv_info(const char *name, uint8_t *out);                      /* YSF_004218c0 (cdecl) */

typedef struct ygl_refs {                 /* the map change and load, the game's load: what lies outside the game block */
    uint8_t *ckpt;                        /* 0x5c2300 the checkpoint, enciphered */
    uint8_t *kept_sword;                  /* 0x593729 the sword a time attack started with */
    const uint32_t *def_tex;              /* 0x593b34 [3] */
    const float *diff_mul;                /* .rdata 0x55afe8 by difficulty */
    const int32_t *cap;                   /* .rdata 0x55ba74 the items' most by difficulty */
    float *f605b54;                       /* 0x605b54 */
    uint8_t *loaded;                      /* 0x593728 */
    uint32_t *ta_now, *ta_split;          /* 0x593730, 0x59372c */
    uint8_t *fade_bgm, *no_exit;          /* 0x593738, 0x593739 */
    float *hud_alpha;                     /* 0x5945d0 */
    uint32_t *hud_color;                  /* 0x5945d4 */
    uint8_t *rush_exit;                   /* 0x57d4d2 2: the player goes to the rush's place */
    uint8_t *halt;                        /* 0x594763 */
    uint8_t *const *maps;                 /* 0x59475c the map records (232 bytes) */
    const uint32_t *n_kinds;              /* 0x593720 */
    uint8_t *const *kinds;                /* 0x594750 the actor kinds' (512 bytes) */
    const uint32_t *busy;                 /* 0x5948a0 [2] */
    char *label;                          /* 0x5948a8 */
    yaso *aso;                            /* 0x5c7d10 [176] */
    uint8_t *ani;                         /* 0x5c5d90 [252] 32 bytes */
    const uint8_t *reverb;                /* 0x57d4c1 */
    const int32_t *lang;                  /* 0x57e7ec 1: English */
    const uint32_t *ms;                   /* 0x5b8a14 */
    const void *ok_fn;                    /* 0x4213d0 the dialog's OK: nothing */
} ygl_refs;
extern ygl_refs g_ygl;
typedef struct ygl_calls {
    void (*title_start)(gwnddemo *w);                                  /* 0x422a67 -> 0x4bfd30 */
    void (*demo_start)(gwnddemo *w, const char *dir, int32_t k);       /* 0x422aab .. 0x422c03 -> 0x4c0f60 */
} ygl_calls;
extern ygl_calls g_ygl_calls;
void ysv_ok(void);                                                      /* YSF_004213d0: `ret` */
int32_t ygload(void);                                                  /* YSF_004220d0 */
int32_t ymap_load(void);                                               /* YSF_00422730 */
