/* ysf/ysave.h — game/g_save.cpp: the game saved (the format: gsave.h's, other offsets), a ring buffer's put. */
#pragma once
#include "win32.h"
#include "d3dbuf.h"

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
    int32_t (*stage)(int32_t map);        /* 0x421f13 -> 0x421d10 */
    void (*find)(int32_t stage);          /* 0x421f1a -> 0x4df870 */
    void (*presence)(const char *text);   /* 0x422044 -> 0x506340 */
} ymapgo_calls;
extern ymapgo_calls g_ymapgo_calls;
int32_t ymap_change(int32_t map, int32_t force);                       /* YSF_00421e70 */

uint8_t vb24_put(d3dvbuf *vb, uint32_t n, const void *v, uint32_t *start);   /* YSF_00420b40 */
int32_t ysv_save(const char *name);                                    /* YSF_00420d20 */
