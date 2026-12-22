/* ysf/imgview.c — see ysf/imgview.h. */
#include "ysf/imgview.h"
#include "gmovie.h"

void (*g_yimg_delete)(void *p);

/* YSF_00401bb0: Image16's bytes a pixel */
int32_t img16_bpp(void) { return 2; }

/* YSF_00401bc0 (ECX bits, EDX pitch; Ys VI 0x401440): a view owning nothing */
rimage *img16_init_view(rimage *m, void *bits, int32_t pitch, int32_t w, int32_t h)
{
    img16_init(m);
    m->bits = (uint8_t *)bits;
    m->pitch = pitch;
    m->w = w;
    m->h = h;
    return m;
}

/* YSF_00401c30 (ECX m): the deleting destructor the views share */
rimage *img_vdtor(rimage *m, uint32_t flags)
{
    img32_fini(m);
    if (flags & 1) g_yimg_delete(m);
    return m;
}
