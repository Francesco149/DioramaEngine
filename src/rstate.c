/* rstate.c — the renderer's Direct3D state shadow. See rstate.h. */
#include "rstate.h"

static rstate s_rs;
static uint32_t s_ps;
static IDirect3DDevice9 *s_nodev;
static d3dvbuf s_vbufs[RS_NVB];
static d3dibuf s_ibufs[RS_NIB];
rstate *g_rs = &s_rs;
uint32_t *g_rs_ps = &s_ps;
IDirect3DDevice9 **g_rdev = &s_nodev;
d3dvbuf *g_vbufs = s_vbufs;
d3dibuf *g_ibufs = s_ibufs;

#define DEV (*g_rdev)

/* FUN_00424aa0: the stage when cached, else SetTexture's result */
uint32_t rs_set_texture(uint32_t stage, IDirect3DBaseTexture9 *t)
{
    if (g_rs->tex[stage] == (uint32_t)(uintptr_t)t) return stage;
    g_rs->tex[stage] = (uint32_t)(uintptr_t)t;
    return (uint32_t)IDirect3DDevice9_SetTexture(DEV, stage, t);
}

/* FUN_00442750: the value when cached, else SetTextureStageState's result */
uint32_t rs_set_tss(uint32_t stage, uint32_t state, uint32_t value)
{
    uint32_t *c = &g_rs->tss[0][0] + stage * 33 + state;
    if (*c == value) return value;
    *c = value;
    return (uint32_t)IDirect3DDevice9_SetTextureStageState(DEV, stage, (D3DTEXTURESTAGESTATETYPE)state, value);
}

/* FUN_004d9e10: declaration + shader pair idx; the FVF cache is forgotten. When the shader is
 * already bound retail returns whatever EAX held (callers ignore it) — here 0. */
HRESULT rs_bind_shader(uint32_t idx)
{
    rs_shader *s = &g_rs->shader[idx];
    if (g_rs->vs == (uint32_t)(uintptr_t)s->vs) return 0;
    g_rs->vs = (uint32_t)(uintptr_t)s->vs;
    IDirect3DDevice9_SetVertexDeclaration(DEV, s->decl);
    HRESULT hr = IDirect3DDevice9_SetVertexShader(DEV, s->vs);
    g_rs->fvf = 0;
    return hr;
}

/* FUN_004e2cd0 (after CreateDevice / Reset): forget everything but the sampler states; textures
 * are unbound for real. Returns the last SetTexture's result. */
HRESULT rs_invalidate(void)
{
    for (int i = 0; i < 210; i++) g_rs->rs[i] = RS_RS_UNKNOWN;
    g_rs->vs = 0;
    *g_rs_ps = 0;
    for (int i = 0; i < 4; i++) g_rs->stream_vb[i] = RS_UNKNOWN;
    HRESULT hr = 0;
    for (uint32_t st = 0; st < 4; st++) {
        for (int k = 0; k < 33; k++) g_rs->tss[st][k] = RS_UNKNOWN;
        g_rs->tex[st] = 0;
        hr = IDirect3DDevice9_SetTexture(DEV, st, NULL);
    }
    return hr;
}

/* the pre-transformed binders: switch to FVF mode (vertex shader NULL) if needed, then stream 0 */
static d3dvbuf *bind_fvf_vb(int k, uint32_t fvf, uint32_t stride)
{
    if (g_rs->fvf != fvf) {
        g_rs->vs = 0;
        IDirect3DDevice9_SetVertexShader(DEV, NULL);
        g_rs->fvf = fvf;
        IDirect3DDevice9_SetFVF(DEV, fvf);
    }
    d3dvbuf *b = &g_vbufs[k];
    if (g_rs->stream_vb[0] != (uint32_t)(uintptr_t)b->vb) {
        g_rs->stream_vb[0] = (uint32_t)(uintptr_t)b->vb;
        IDirect3DDevice9_SetStreamSource(DEV, 0, b->vb, 0, stride);
    }
    return b;
}
/* FUN_004d9600 */
d3dvbuf *rs_bind_vb_tl_ds(void) { return bind_fvf_vb(4, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR, 24); }
/* FUN_004d9680 */
d3dvbuf *rs_bind_vb_tl_d_t1(void) { return bind_fvf_vb(5, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1, 28); }
/* FUN_004d9700 */
d3dvbuf *rs_bind_vb_tl_ds_t1(void) { return bind_fvf_vb(6, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX1, 32); }
/* FUN_004d9780 */
d3dvbuf *rs_bind_vb_tl_ds_t2(void) { return bind_fvf_vb(7, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX2, 40); }

/* FUN_004d9860 */
d3dvbuf *rs_bind_vb_quads(void)
{
    d3dvbuf *b = &g_vbufs[2];
    if (g_rs->stream_vb[0] != (uint32_t)(uintptr_t)b->vb) {
        g_rs->stream_vb[0] = (uint32_t)(uintptr_t)b->vb;
        IDirect3DDevice9_SetStreamSource(DEV, 0, b->vb, 0, 28);
    }
    return b;
}

static d3dibuf *set_indices(int k) { IDirect3DDevice9_SetIndices(DEV, g_ibufs[k].ib); return &g_ibufs[k]; }
/* FUN_004d9980 */
d3dibuf *rs_set_indices_0(void) { return set_indices(0); }
/* FUN_004d99a0 */
d3dibuf *rs_set_indices_1(void) { return set_indices(1); }
/* FUN_004d99c0 */
d3dibuf *rs_set_indices_2(void) { return set_indices(2); }
/* FUN_004d99e0 */
d3dibuf *rs_set_indices_3(void) { return set_indices(3); }
