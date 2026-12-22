/* ysf/xform.h — Felghana's renderer.cpp where it differs from Ys VI's: the set-up (the cut quad), the release, one vertex's snap. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
struct rtrilist;

typedef struct xform_refs {
    D3DVIEWPORT9 *overlay_vp;                               /* 0x57c744 */
    D3DVIEWPORT9 *half_vp;                                  /* 0x57c75c */
} xform_refs;
extern xform_refs g_xform;
typedef struct xform_calls {
    void (*tri_alloc)(struct rtrilist *l, uint32_t n);      /* 0x51b9a4 → 0x52b3a0 (trilist_alloc: ESI n, EDI l) */
} xform_calls;
extern xform_calls g_xform_calls;

uint8_t xf_in_depth(const float *p);                         /* YSF_00509e20 */
void xf_cone_dir(const float *axis, float *out, float ang); /* YSF_0050a3c0 */
int32_t xf_renderer_init(const uint32_t *layers);           /* YSF_0051aaf0 */
void xf_lists_free(void);                                   /* YSF_0051b9f0 */
