/* ysf/rtext.c — see ysf/rtext.h. */
#include "ysf/rtext.h"
#include <string.h>
#include "sysapi.h"

rtx_refs g_rtx;
rtx_calls g_rtx_calls;

/* YSF_0051cca0 YSF_0051cd30 YSF_0051cdc0 YSF_0051ce50 YSF_0051cee0 YSF_0051cf70 YSF_0051d000 YSF_0051d090 (the eight global buffers' constructors
 * at start-up, inlined; the address the result): no buffer, the next ring lock discards */
d3dvbuf *rtx_vbuf_ctor(d3dvbuf *b)
{
    b->vb = NULL;
    b->cap = 0;
    b->pos = 0;
    b->locked = 0;
    b->discard = 1;
    memset(&b->desc, 0, sizeof b->desc);
    return b;
}

/* YSF_0051d120 (the global index buffer's; inlined): as above, no discard */
d3dibuf *rtx_ibuf_ctor(d3dibuf *b)
{
    b->ib = NULL;
    b->cap = 0;
    b->pos = 0;
    b->locked = 0;
    b->discard = 0;
    memset(&b->desc, 0, sizeof b->desc);
    return b;
}

/* YSF_0051d1f0 (stdcall): an empty 8-bit view */
rimage *rtx_image8_ctor(rimage *m)
{
    m->bits = NULL;
    m->pitch = 0;
    m->w = 0;
    m->h = 0;
    m->owned = NULL;
    m->vtbl = g_rtx.vt_image8;
    return m;
}

/* YSF_0051d250: the 8-bit view's bytes per pixel (its vtable's +0x20; folded with every `return 1`) */
int32_t rtx_ret1(void) { return 1; }

/* YSF_0051d280 (stdcall): an image view's end — its own pixels freed, everything zeroed */
void rtx_image_fini(rimage *m)
{
    m->vtbl = g_rtx.vt_image;
    if (m->owned) {
        g_sys.delete_arr(m->owned);
        m->owned = NULL;
    }
    m->bits = NULL;
    m->pitch = 0;
    m->w = 0;
    m->h = 0;
}

/* YSF_0051d260 (ECX, retn 4): the views' deleting destructor */
rimage *rtx_image_delete(rimage *m, uint8_t flags)
{
    rtx_image_fini(m);
    if (flags & 1) g_rtx_calls.op_delete(m);
    return m;
}
