/* rstate.c — the renderer's Direct3D state shadow. See rstate.h. */
#include "rstate.h"
#include "retail_data.h"

static rstate s_rs;
static d3dvbuf s_vbufs[RS_NVB];
static d3dibuf s_ibufs[RS_NIB];
static uint8_t s_dp3bump;
rstate *g_rs = &s_rs;
d3dvbuf *g_vbufs = s_vbufs;
d3dibuf *g_ibufs = s_ibufs;
uint8_t *g_dp3bump = &s_dp3bump;
#ifdef DE_GAME_YSF
static uint32_t s_rd_ps;
uint32_t *g_rd_ps = &s_rd_ps;
#endif

#define DEV (g_rd->dev)

/* retail indexes the cache flat (stage * 33 + state): render-mode 5 writes stage 4, whose COLOROP
 * slot is rs[1] (engine quirk #12) */
static uint32_t *tss_slot(uint32_t stage, uint32_t state)
{
    return (uint32_t *)((uint8_t *)g_rs + __builtin_offsetof(rstate, tss) + (stage * 33 + state) * 4);
}

/* FUN_00424aa0 / YSF_0040bfb0: the stage when cached, else SetTexture's result */
uint32_t rs_set_texture(uint32_t stage, IDirect3DBaseTexture9 *t)
{
    if (g_rs->tex[stage] == (uint32_t)(uintptr_t)t) return stage;
    g_rs->tex[stage] = (uint32_t)(uintptr_t)t;
    return (uint32_t)IDirect3DDevice9_SetTexture(DEV, stage, t);
}

/* FUN_00442750: the value when cached, else SetTextureStageState's result */
uint32_t rs_set_tss(uint32_t stage, uint32_t state, uint32_t value)
{
    uint32_t *c = tss_slot(stage, state);
    if (*c == value) return value;
    *c = value;
    return (uint32_t)IDirect3DDevice9_SetTextureStageState(DEV, stage, (D3DTEXTURESTAGESTATETYPE)state, value);
}

/* FUN_004e2890 / YSF_00521210 (usercall: EAX unread but returned for a count outside 1..4): the cached COLOROP .. ALPHAARG2 (states 1..6) of
 * stages 0 .. n − 1 into out[6 · stage + state − 1] (a jump table falling through from the highest stage) */
void rs_tss_save(uint32_t *out, int32_t n)
{
    if (n < 1 || n > 4) return;
    for (int32_t st = n - 1; st >= 0; st--)
        for (uint32_t k = 0; k < 6; k++) out[6 * st + k] = *tss_slot((uint32_t)st, k + 1);
}

/* FUN_004e29a0 / YSF_00521300 (cdecl): rs_tss_save's block put back, stage n − 1 down to 0, each state compare-then-set (stage 3 through
 * 0x442750, the others inline). Retail quirk: stage 1's ALPHAARG1 (state 5) is compared with and set to in[0] — stage 0's
 * COLOROP — not in[10] (0x4e2b87 `mov eax, [esi]`; Felghana's 0x521567 too) */
void rs_tss_restore(const uint32_t *in, int32_t n)
{
    if (n < 1 || n > 4) return;
    for (int32_t st = n - 1; st >= 0; st--)
        for (uint32_t k = 0; k < 6; k++) {
            const uint32_t v = st == 1 && k == 4 ? in[0] : in[6 * st + k];
            rs_set_tss((uint32_t)st, k + 1, v);
        }
}

/* FUN_0043dba0: the value when cached, else SetSamplerState's result */
uint32_t rs_set_sampler(uint32_t stage, uint32_t type, uint32_t value)
{
    uint32_t *c = &g_rs->samp[0][0] + stage * 14 + type;
    if (*c == value) return value;
    *c = value;
    return (uint32_t)IDirect3DDevice9_SetSamplerState(DEV, stage, (D3DSAMPLERSTATETYPE)type, value);
}

/* FUN_004d8e40 / YSF_005178c0: stream n's vertex buffer through the cache (offset 0); the stream when cached */
uint32_t rs_set_stream(uint32_t n, IDirect3DVertexBuffer9 *vb, uint32_t stride)
{
    if (g_rs->stream_vb[n] == (uint32_t)(uintptr_t)vb) return n;
    g_rs->stream_vb[n] = (uint32_t)(uintptr_t)vb;
    return (uint32_t)IDirect3DDevice9_SetStreamSource(DEV, n, vb, 0, stride);
}

void rs_set_rs_cached(D3DRENDERSTATETYPE state, uint32_t value)
{
    if (g_rs->rs[state] == value) return;
    g_rs->rs[state] = value;
    IDirect3DDevice9_SetRenderState(DEV, state, value);
}

/* the inline render-state compare-then-set of 0x4e1880: `keep` when cached, else SetRenderState's result */
static uint32_t set_rs(D3DRENDERSTATETYPE state, uint32_t value, uint32_t keep)
{
    if (g_rs->rs[state] == value) return keep;
    g_rs->rs[state] = value;
    return (uint32_t)IDirect3DDevice9_SetRenderState(DEV, state, value);
}

/* FUN_004d9e10 / YSF_00517870: declaration + shader pair idx; the FVF cache is forgotten. When the shader is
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

/* FUN_004e2cd0 / YSF_0051f700 (after CreateDevice / Reset): forget everything but the sampler states; textures
 * are unbound for real. Returns the last SetTexture's result. */
HRESULT rs_invalidate(void)
{
    for (int i = 0; i < 210; i++) g_rs->rs[i] = RS_RS_UNKNOWN;
    g_rs->vs = 0;
    RD_PS = 0;
    for (int i = 0; i < 4; i++) g_rs->stream_vb[i] = RS_UNKNOWN;
    HRESULT hr = 0;
    for (uint32_t st = 0; st < 4; st++) {
        for (int k = 0; k < 33; k++) g_rs->tss[st][k] = RS_UNKNOWN;
        g_rs->tex[st] = 0;
        hr = IDirect3DDevice9_SetTexture(DEV, st, NULL);
    }
    return hr;
}

/* .rdata 0x5392d0..0x539360, one block: {MINFILTER, MAGFILTER, MIPFILTER, -} rows by TextureFilter,
 * then the colour ops by 4-bit selector, the cull modes, the alpha refs, the stage-0 second
 * arguments. TextureFilter is not range-checked, so rows 3..8 read the tables after it, as retail.
 * Felghana's block 0x5566d0 ends with the cull modes; the alpha refs and second arguments lie at 0x5617fc / 0x5617f4. */
#ifdef DE_GAME_YSF
#define S_TAB_N 30
#else
#define S_TAB_N 36
#endif
RETAIL_STATIC(0x5392d0, const uint32_t, s_tab, [S_TAB_N]) = {
    D3DTEXF_POINT, D3DTEXF_POINT, D3DTEXF_POINT, 1,               /* 0x5392d0 */
    D3DTEXF_LINEAR, D3DTEXF_LINEAR, D3DTEXF_POINT, 1,
    D3DTEXF_LINEAR, D3DTEXF_LINEAR, D3DTEXF_LINEAR, 1,
    D3DTOP_MODULATE, D3DTOP_SELECTARG1, D3DTOP_SELECTARG2, D3DTOP_MODULATE2X,       /* 0x539300 */
    D3DTOP_MODULATE4X, D3DTOP_ADD, D3DTOP_ADDSIGNED, D3DTOP_ADDSIGNED2X,
    D3DTOP_ADDSMOOTH, D3DTOP_SUBTRACT, D3DTOP_BLENDDIFFUSEALPHA, D3DTOP_BLENDFACTORALPHA,
    D3DTOP_BLENDTEXTUREALPHA, D3DTOP_BLENDCURRENTALPHA, D3DTOP_BUMPENVMAP, D3DTOP_DOTPRODUCT3,
    D3DCULL_NONE, D3DCULL_CCW,                                     /* 0x539340 */
#ifndef DE_GAME_YSF
    0x08, 0x60, 0xa0, 0xf8,                                        /* 0x539348 */
    D3DTA_DIFFUSE, D3DTA_TFACTOR,                                  /* 0x539358 */
#endif
};
#define TAB_OP (s_tab + 12)
#define TAB_CULL (s_tab + 28)
#ifndef DE_GAME_YSF
#define TAB_AREF (s_tab + 30)
#define TAB_ARG (s_tab + 34)
#else
RETAIL_STATIC(0x539348, const uint32_t, TAB_AREF, [4]) = { 0x08, 0x60, 0xa0, 0xf8 };
RETAIL_STATIC(0x539358, const uint32_t, TAB_ARG, [2]) = { D3DTA_DIFFUSE, D3DTA_TFACTOR };
#endif

static const uint32_t *filter_row(void)
{
    uint32_t n = g_rd->cfg.tex_filter;
    /* PORT-DEBT(rs-filter-range, simplified, 0x4e1880): TextureFilter >= 9 (a hand-edited ini) makes
     * retail read unrelated .rdata past 0x539360; the port falls back to row 0 */
    return s_tab + 4 * (n < S_TAB_N / 4 ? n : 0);
}

/* the anisotropic upgrade shared by 0x4e1220 / 0x4e1880: Anisotropy >= 2 turns LINEAR min / mag
 * filtering into ANISOTROPIC where the device can */
static uint32_t aniso_filters(const uint32_t *row, uint32_t *minf, uint32_t *magf)
{
    uint32_t a = g_rd->cfg.anisotropy, caps = g_rd->caps.TextureFilterCaps;
    *minf = row[0]; *magf = row[1];
    if (a < 2) return 1;
    if (*minf == D3DTEXF_LINEAR && (caps & D3DPTFILTERCAPS_MINFANISOTROPIC)) *minf = D3DTEXF_ANISOTROPIC;
    if (*magf == D3DTEXF_LINEAR && (caps & D3DPTFILTERCAPS_MAGFANISOTROPIC)) *magf = D3DTEXF_ANISOTROPIC;
    return a;
}

/* the six combiner states of one stage, in retail's order */
static void stage(uint32_t st, uint32_t cop, uint32_t carg1, uint32_t carg2, uint32_t aop, uint32_t aarg1, uint32_t aarg2)
{
    rs_set_tss(st, D3DTSS_COLOROP, cop);
    rs_set_tss(st, D3DTSS_COLORARG1, carg1);
    rs_set_tss(st, D3DTSS_COLORARG2, carg2);
    rs_set_tss(st, D3DTSS_ALPHAOP, aop);
    rs_set_tss(st, D3DTSS_ALPHAARG1, aarg1);
    rs_set_tss(st, D3DTSS_ALPHAARG2, aarg2);
}

/* FUN_004e1880 / YSF_0051fe40. The mode id:
 *   bits 0-2   combiner: 0 untextured; 1 texture (colour op A, alpha modulate); 2 two textures
 *              (A, then B on stage 1); 3 texture colour, alpha diffuse × factor; 4 / 5 dot3 + A
 *              (+ B) + × factor on 3 / 4 stages; 6 vertex colour, texture alpha; 7 texture alpha
 *              replicated through A
 *   bit 3      blend ZERO / INVSRCCOLOR (unless bit 7)   bits 4-5  alpha ref 8 / 0x60 / 0xa0 / 0xf8
 *   bit 6      alpha blend    bit 7  additive (SRCALPHA / ONE, black fog); bits 6-7 also drop MSAA
 *   bit 8      cull CCW (bit 15: CW)   bit 9  fog   bit 10  z test   bit 11  z write
 *   bit 12/13  stage-0 alpha / colour second argument TFACTOR instead of DIFFUSE
 *   bit 14     alpha test   bits 16-17 / 18-19  stage-0 / stage-1 addressing MIRROR / CLAMP (else WRAP)
 *   bit 20     anisotropic filtering   bits 24-27 / 28-31  colour ops A / B (s_tab)
 * Returns the fog flag, or the result of the last of the fog enable / colour writes that happened. */
uint32_t rs_select(uint32_t id)
{
    const uint32_t *row = filter_row();
    uint32_t minf = row[0], magf = row[1], aniso = 1;
    g_rs->mode = id;
    if (id & 0x100000) aniso = aniso_filters(row, &minf, &magf);
    for (uint32_t st = 0; st < 4; st++) {
        rs_set_sampler(st, D3DSAMP_MAXANISOTROPY, aniso);
        rs_set_sampler(st, D3DSAMP_MINFILTER, minf);
        rs_set_sampler(st, D3DSAMP_MAGFILTER, magf);
    }
    uint32_t addr0 = id & 0x20000 ? D3DTADDRESS_CLAMP : id & 0x10000 ? D3DTADDRESS_MIRROR : D3DTADDRESS_WRAP;
    uint32_t addr1 = id & 0x80000 ? D3DTADDRESS_CLAMP : id & 0x40000 ? D3DTADDRESS_MIRROR : D3DTADDRESS_WRAP;
    uint32_t opa = TAB_OP[(id >> 24) & 15], opb = TAB_OP[id >> 28];
    uint32_t carg = TAB_ARG[(id >> 13) & 1], aarg = TAB_ARG[(id >> 12) & 1];
    uint32_t msaa = g_rd->cfg.msaa_ok && g_rd->cfg.msaa_type > 1 && !(id & 0xC0);
    uint32_t n, addr_st1 = addr0;                   /* stages with textures; stage 1's addressing */
    switch (id & 7) {
    default:
    case 0:
        n = 0; msaa = 0;
        break;
    case 1:
        stage(0, opa, D3DTA_TEXTURE, carg, D3DTOP_MODULATE, D3DTA_TEXTURE, aarg);
        n = 1;
        break;
    case 2:
        stage(0, opa, D3DTA_TEXTURE, carg, D3DTOP_MODULATE, D3DTA_TEXTURE, aarg);
        stage(1, opb, D3DTA_TEXTURE, D3DTA_CURRENT, D3DTOP_MODULATE, D3DTA_TEXTURE, D3DTA_CURRENT);
        n = 2; addr_st1 = addr1;
        break;
    case 3:
        stage(0, opa, D3DTA_TEXTURE, carg, D3DTOP_MODULATE, D3DTA_DIFFUSE, D3DTA_TFACTOR);
        n = 1;
        break;
    case 4:
    case 5:
        stage(0, D3DTOP_DOTPRODUCT3, D3DTA_TEXTURE, D3DTA_DIFFUSE, D3DTOP_SELECTARG2, D3DTA_TEXTURE, D3DTA_DIFFUSE);
        stage(1, opa, D3DTA_TEXTURE, D3DTA_CURRENT, D3DTOP_SELECTARG1, D3DTA_TEXTURE, D3DTA_CURRENT);
        n = 2;
        if ((id & 7) == 5) stage(n++, opb, D3DTA_TEXTURE, D3DTA_CURRENT, D3DTOP_MODULATE, D3DTA_TEXTURE, D3DTA_CURRENT);
        stage(n++, D3DTOP_MODULATE, D3DTA_TFACTOR, D3DTA_CURRENT, D3DTOP_MODULATE, D3DTA_TFACTOR, D3DTA_CURRENT);
        break;
    case 6:
        stage(0, D3DTOP_SELECTARG2, D3DTA_TEXTURE, carg, D3DTOP_MODULATE, D3DTA_TEXTURE, aarg);
        n = 1; msaa = 0;
        break;
    case 7:
        stage(0, opa, D3DTA_TEXTURE | D3DTA_ALPHAREPLICATE, carg, D3DTOP_MODULATE, D3DTA_TEXTURE, aarg);
        n = 1;
        break;
    }
    rs_set_tss(n, D3DTSS_COLOROP, D3DTOP_DISABLE);
    for (uint32_t st = 0; st < (n ? n : 1); st++) {
        uint32_t a = st == 1 ? addr_st1 : addr0;
        rs_set_sampler(st, D3DSAMP_ADDRESSU, a);
        rs_set_sampler(st, D3DSAMP_ADDRESSV, a);
    }

    uint32_t cull = id & 0x8000 ? D3DCULL_CW : TAB_CULL[(id >> 8) & 1];
    set_rs(D3DRS_CULLMODE, cull, 0);
    if (g_rd->caps.RasterCaps & D3DPRASTERCAPS_MULTISAMPLE_TOGGLE) set_rs(D3DRS_MULTISAMPLEANTIALIAS, msaa, 0);
    set_rs(D3DRS_ZENABLE, (id >> 10) & 1, 0);
    set_rs(D3DRS_ZWRITEENABLE, (id >> 11) & 1, 0);
    set_rs(D3DRS_ALPHABLENDENABLE, (id >> 6) & 1, 0);
    set_rs(D3DRS_ALPHATESTENABLE, (id >> 14) & 1, 0);
    uint32_t dst;
    if (id & 0x80) { set_rs(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA, 0); dst = D3DBLEND_ONE; }
    else if (id & 8) { set_rs(D3DRS_SRCBLEND, D3DBLEND_ZERO, 0); dst = D3DBLEND_INVSRCCOLOR; }
    else { set_rs(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA, 0); dst = D3DBLEND_INVSRCALPHA; }
    set_rs(D3DRS_DESTBLEND, dst, 0);
    set_rs(D3DRS_ALPHAREF, TAB_AREF[(id >> 4) & 3], 0);
    uint32_t fog = (id >> 9) & 1;
    uint32_t r = set_rs(D3DRS_FOGENABLE, fog, fog);
    if (fog) r = set_rs(D3DRS_FOGCOLOR, g_rd->fog_color[(id >> 7) & 1], r);
    return r;
}

/* FUN_00424a80 */
uint32_t rs_select_cached(uint32_t id)
{
    if (g_rs->mode == id) return id;
    return rs_select(id);
}

/* FUN_004e1220 / YSF_0051f7e0 (after CreateDevice / Reset, behind rs_invalidate): every default written and set
 * unconditionally. Returns the last SetSamplerState's result. */
static const uint32_t s_rs_defaults[][2] = {
    { D3DRS_ALPHABLENDENABLE, FALSE }, { D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL }, { D3DRS_ALPHAREF, 8 },
    { D3DRS_ALPHATESTENABLE, FALSE }, { D3DRS_COLORWRITEENABLE, 15 }, { D3DRS_SHADEMODE, D3DSHADE_GOURAUD },
    { D3DRS_TEXTUREFACTOR, 0xFFFFFFFF }, { D3DRS_ZENABLE, FALSE }, { D3DRS_ZFUNC, D3DCMP_LESSEQUAL },
    { D3DRS_ZWRITEENABLE, FALSE }, { D3DRS_STENCILREF, 1 }, { D3DRS_STENCILENABLE, FALSE },
    { D3DRS_STENCILFAIL, D3DSTENCILOP_KEEP }, { D3DRS_STENCILZFAIL, D3DSTENCILOP_KEEP },
    { D3DRS_STENCILMASK, 0xFFFFFFFF }, { D3DRS_STENCILWRITEMASK, 0xFFFFFFFF }, { D3DRS_AMBIENT, 0 },
    { D3DRS_CLIPPING, TRUE }, { D3DRS_COLORVERTEX, TRUE }, { D3DRS_CULLMODE, D3DCULL_CCW },
    { D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA }, { D3DRS_LIGHTING, FALSE }, { D3DRS_LOCALVIEWER, FALSE },
    { D3DRS_NORMALIZENORMALS, FALSE }, { D3DRS_SPECULARENABLE, TRUE }, { D3DRS_SRCBLEND, D3DBLEND_SRCALPHA },
    { D3DRS_VERTEXBLEND, D3DVBF_DISABLE }, { D3DRS_FOGVERTEXMODE, D3DFOG_NONE }, { D3DRS_FOGTABLEMODE, D3DFOG_NONE },
    { D3DRS_RANGEFOGENABLE, FALSE },
};
static void put_rs(D3DRENDERSTATETYPE state, uint32_t value)
{
    g_rs->rs[state] = value;
    IDirect3DDevice9_SetRenderState(DEV, state, value);
}
static void put_tss(uint32_t st, uint32_t state, uint32_t value)
{
    *tss_slot(st, state) = value;
    IDirect3DDevice9_SetTextureStageState(DEV, st, (D3DTEXTURESTAGESTATETYPE)state, value);
}
static HRESULT put_samp(uint32_t st, uint32_t type, uint32_t value)
{
    g_rs->samp[st][type] = value;
    return IDirect3DDevice9_SetSamplerState(DEV, st, (D3DSAMPLERSTATETYPE)type, value);
}
HRESULT rs_defaults(void)
{
    for (size_t i = 0; i < sizeof s_rs_defaults / sizeof *s_rs_defaults; i++)
        put_rs((D3DRENDERSTATETYPE)s_rs_defaults[i][0], s_rs_defaults[i][1]);
    put_rs(D3DRS_MULTISAMPLEANTIALIAS, g_rd->cfg.msaa_ok);
    put_rs(D3DRS_DITHERENABLE, g_rd->pp.BackBufferFormat == D3DFMT_R5G6B5);
    const uint32_t *row = filter_row();
    uint32_t mip = g_rd->cfg.mipmap ? row[2] : D3DTEXF_NONE;
    for (uint32_t st = 0; st < 4; st++) {
        if (g_rs->tex[st]) {
            g_rs->tex[st] = 0;
            IDirect3DDevice9_SetTexture(DEV, st, NULL);
        }
        /* stage 0 modulates texture × diffuse, the others pass the current colour through */
        uint32_t off = st != 0, op = off ? D3DTOP_DISABLE : D3DTOP_MODULATE, arg2 = off ? D3DTA_CURRENT : D3DTA_DIFFUSE;
        put_tss(st, D3DTSS_COLOROP, op);
        put_tss(st, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        put_tss(st, D3DTSS_COLORARG2, arg2);
        put_tss(st, D3DTSS_ALPHAOP, op);
        put_tss(st, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        put_tss(st, D3DTSS_ALPHAARG2, arg2);
        put_samp(st, D3DSAMP_MIPFILTER, mip);
        put_samp(st, D3DSAMP_ADDRESSU, D3DTADDRESS_MIRROR);
        put_samp(st, D3DSAMP_ADDRESSV, D3DTADDRESS_MIRROR);
    }
    uint32_t minf, magf, aniso = aniso_filters(row, &minf, &magf);
    HRESULT hr = 0;
    for (uint32_t st = 0; st < 4; st++) {
        put_samp(st, D3DSAMP_MAXANISOTROPY, aniso);
        put_samp(st, D3DSAMP_MINFILTER, minf);
        hr = put_samp(st, D3DSAMP_MAGFILTER, magf);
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
/* FUN_004d9600 / YSF_0051c9d0 */
d3dvbuf *rs_bind_vb_tl_ds(void) { return bind_fvf_vb(4, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR, 24); }
/* FUN_004d9680 / YSF_0051ca50 */
d3dvbuf *rs_bind_vb_tl_d_t1(void) { return bind_fvf_vb(5, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1, 28); }
/* FUN_004d9700 / YSF_0051cad0 */
d3dvbuf *rs_bind_vb_tl_ds_t1(void) { return bind_fvf_vb(6, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX1, 32); }
/* FUN_004d9780 / YSF_0051cb50 */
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

/* FUN_004dad80 / YSF_0051c950: shader pair 3 (0x4d9e10's body) and VB 2's stream (0x4d9860's) */
d3dvbuf *rs_bind_vb_quads_vs3(void)
{
    rs_bind_shader(3);
    return rs_bind_vb_quads();
}

/* FUN_004dad00 / YSF_0051c8d0: shader pair 17 (0x4d9e10's body) and VB 1's stream, 24-byte stride */
d3dvbuf *rs_bind_vb_tris_vs17(void)
{
    rs_bind_shader(17);
    d3dvbuf *b = &g_vbufs[1];
    if (g_rs->stream_vb[0] != (uint32_t)(uintptr_t)b->vb) {
        g_rs->stream_vb[0] = (uint32_t)(uintptr_t)b->vb;
        IDirect3DDevice9_SetStreamSource(DEV, 0, b->vb, 0, 24);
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
