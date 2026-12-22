/* ysf/xform.h — Felghana's renderer.cpp where it differs from Ys VI's: the set-up (the cut quad), the release, one vertex's snap. */
#pragma once
#include <stdint.h>
#include <d3d9.h>

typedef struct xform_refs {
    D3DVIEWPORT9 *overlay_vp;                               /* 0x57c744 */
    D3DVIEWPORT9 *half_vp;                                  /* 0x57c75c */
} xform_refs;
extern xform_refs g_xform;
typedef struct xform_calls {
    void (*tri_alloc)(uint32_t cap, void *list);            /* 0x51b9a4 → 0x52b3a0 (ESI, EDI) */
} xform_calls;
extern xform_calls g_xform_calls;

int32_t xf_renderer_init(const uint32_t *layers);           /* YSF_0051aaf0 */
void xf_lists_free(void);                                   /* YSF_0051b9f0 */
void xf_snap(float *xy);                                    /* YSF_0051c790 */
