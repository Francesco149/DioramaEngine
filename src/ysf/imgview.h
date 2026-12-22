/* ysf/imgview.h — the image views' members Felghana keeps as functions (Ys VI's: inlined or folded; the rest: gmovie.c, image.c). */
#pragma once
#include "image.h"

extern void (*g_yimg_delete)(void *p);    /* 0x52f0b2 operator delete */
int32_t img16_bpp(void);                  /* YSF_00401bb0 (Image16's vtable +0x20) */
rimage *img16_init_view(rimage *m, void *bits, int32_t pitch, int32_t w, int32_t h);   /* YSF_00401bc0 */
rimage *img_vdtor(rimage *m, uint32_t flags);   /* YSF_00401c30 (the vtables' +0x10) */
