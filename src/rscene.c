/* rscene.c — the renderer's scene state. See rscene.h. */
#include "rscene.h"

static rscene s_scene;
static rspecial s_rspecial;
static rplight s_rplight;
rplight *g_rplight = &s_rplight;
rscene *g_scene = &s_scene;
rspecial *g_rspecial = &s_rspecial;

#include <string.h>
#include "drawlist.h"
#include "rflush.h"
#include "rdevice.h"
#include "rview.h"

static inline float fb(uint32_t b) { float f; memcpy(&f, &b, 4); return f; }

/* FUN_004d9110 (after a map load 0x4461d0, and 0x438230 / 0x4daa60): every layer's bytes used 0, the flush's resolve
 * flag from 0x5e62a8, c3.z 0, the ten triangle lists' counts 0, the record sequence 0x111, the render-target state 4,
 * the _sN family off, the material id bits 0 / 0x50000000, the two records at 0x5e61f8 zeroed */
void rs_scene_reset(void)
{
    for (int i = 0; i < DRAW_LAYERS; i++) g_drawlayers[i].used = 0;
    g_scene->resolve = g_scene->unk_2a8;
    g_scene->c3[2] = 0;                                                  /* fldz; fstp: +0.0 */
    for (int k = 0; k < 10; k++) g_rquads->lists[k].count = 0;
    g_rspecial->seq = 0x111;
    g_rbatch->rt_state = 4;
    g_scene->alt_lights = 0;
    g_scene->id_bits = 0;
    g_scene->id_bits2 = 0x50000000u;
    memset(g_rquads->unk_61f8, 0, sizeof g_rquads->unk_61f8);
}

/* FUN_004d91e0 */
void rs_c3_reset(void)
{
    const float c[4] = { 0.0f, 0.0f, fb(0x3c4ccccdu), fb(0x3ecccccdu) };   /* flt_539070 0.0125, flt_530F90 0.4 */
    memcpy(g_scene->c3, c, sizeof c);
}

/* FUN_004dab30: ambient-ish (0.451, 0.471, 0.490, 1), (0.294, 0.337, 0.314, 1), (0, 1, 0, 0.1), (1, 1, 1, 1) and the
 * light direction (−0.193, 0.781, −0.594, 0) — .rdata 0x539214..0x539234, 0x530fa0 */
void rs_lights_reset(void)
{
    static const uint32_t L[5][4] = {
        { 0x3ee6e6e7u, 0x3ef0f0f1u, 0x3efafafbu, 0x3f800000u },
        { 0x3e969697u, 0x3eacacadu, 0x3ea0a0a1u, 0x3f800000u },
        { 0x00000000u, 0x3f800000u, 0x00000000u, 0x3dcccccdu },
        { 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u },
        { 0xbe45ac8au, 0x3f47e708u, 0xbf181840u, 0x00000000u },
    };
    memcpy(g_scene->light, L, sizeof L);
}

static const D3DVIEWPORT9 s_overlay_vp;
const D3DVIEWPORT9 *g_rs_overlay_vp = &s_overlay_vp;

/* FUN_004d7bc0: the device's cooperative level, then Clear(0, NULL, flags, color, z 1, stencil) */
int32_t rs_clear(uint32_t flags, uint32_t color, uint32_t stencil)
{
    const HRESULT r = IDirect3DDevice9_TestCooperativeLevel(g_rd->dev);
    if (r < 0) return r;
    return IDirect3DDevice9_Clear(g_rd->dev, 0, NULL, flags, color, 1.0f, stencil);
}

/* FUN_004dd770: with the layer-12 overlay: the special target / depth (0x5e278c / 0x5e2794) and the overlay's viewport,
 * the batches' target state 0; else the overlay target / depth (0x5e279c / 0x5e27a0) and the view's viewport, state 4;
 * then the clear (flags, opaque black, stencil 0) */
int32_t rs_render_setup(uint32_t flags)
{
    if (g_scene->overlay) {
        IDirect3DDevice9_SetRenderTarget(g_rd->dev, 0, (IDirect3DSurface9 *)(uintptr_t)g_rspecial->unk_78c);
        IDirect3DDevice9_SetDepthStencilSurface(g_rd->dev, (IDirect3DSurface9 *)(uintptr_t)g_rspecial->unk_794);
        IDirect3DDevice9_SetViewport(g_rd->dev, g_rs_overlay_vp);
        g_rbatch->rt_state = 0;
    } else {
        IDirect3DDevice9_SetRenderTarget(g_rd->dev, 0, (IDirect3DSurface9 *)(uintptr_t)g_rspecial->overlay_rt);
        IDirect3DDevice9_SetDepthStencilSurface(g_rd->dev, (IDirect3DSurface9 *)(uintptr_t)g_rspecial->overlay_ds);
        IDirect3DDevice9_SetViewport(g_rd->dev, &g_view->vp);
        g_rbatch->rt_state = 4;
    }
    return rs_clear(flags, 0xff000000u, 0);
}
