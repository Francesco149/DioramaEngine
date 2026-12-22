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

uint8_t vb24_put(d3dvbuf *vb, uint32_t n, const void *v, uint32_t *start);   /* YSF_00420b40 */
int32_t ysv_save(const char *name);                                    /* YSF_00420d20 */
