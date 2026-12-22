/* ysf/rtext.h — what lies between the render states and the text runs in Felghana's rtext area: the global buffers' constructors, the text
 * pass's image views. */
#pragma once
#include "d3dbuf.h"
#include "image.h"

typedef struct rtx_refs {
    const void *vt_image;                                   /* 0x554d0c the image views' base class */
    const void *vt_image8;                                  /* 0x5617cc */
} rtx_refs;
extern rtx_refs g_rtx;
typedef struct rtx_calls {
    void (*op_delete)(void *p);                             /* 0x51d271 → 0x52f0b2 */
} rtx_calls;
extern rtx_calls g_rtx_calls;

d3dvbuf *rtx_vbuf_ctor(d3dvbuf *b);                         /* YSF_0051cca0 … YSF_0051d090 */
d3dibuf *rtx_ibuf_ctor(d3dibuf *b);                         /* YSF_0051d120 */
rimage *rtx_image8_ctor(rimage *m);                         /* YSF_0051d1f0 */
int32_t rtx_ret1(void);                                     /* YSF_0051d250 */
void rtx_image_fini(rimage *m);                             /* YSF_0051d280 */
rimage *rtx_image_delete(rimage *m, uint8_t flags);         /* YSF_0051d260 */
