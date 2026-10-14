/* rmesh.c — the model draw path. See rmesh.h. */
#include "rmesh.h"
#include "rstate.h"
#include "rxform.h"
#include "rscene.h"

#define DEV (g_rd->dev)
#define TEX(t) ((IDirect3DBaseTexture9 *)(uintptr_t)(t))
#define VS(va) rs_vs_for(RS_VST(va))

static rmatfx s_rmatfx;
rmatfx *g_rmatfx = &s_rmatfx;
rvsc rs_vsc_tab = {
    { 0, 0, 0x1.8p+1f, 0x1p+2f, 0x1p-1f, 0x1.921fb6p+1f, 0x1.921fb6p+2f, 0x1.45f306p-3f,
      0x1p+0f, -0x1p-1f, 0x1.555556p-5f, -0x1.6c16c2p-10f, 0x1p+0f, -0x1.555556p-3f, 0x1.111112p-7f, -0x1.a01a02p-13f },
    { 0, 0x1.333334p-3f, 0x1p+0f, 0, 0x1p-1f, 0x1.921fb6p+1f, 0x1.921fb6p+2f, 0x1.45f306p-3f,
      0x1p+0f, -0x1p-1f, 0x1.555556p-5f, -0x1.6c16c2p-10f, 0x1p+0f, -0x1.555556p-3f, 0x1.111112p-7f, -0x1.a01a02p-13f },};
rvsc *g_vsc = &rs_vsc_tab;

/* FUN_00427600 / FUN_004d8db0: two identical SetVertexShaderConstantF wrappers */
static HRESULT vsc(uint32_t reg, const void *p, uint32_t n) { return IDirect3DDevice9_SetVertexShaderConstantF(DEV, reg, (const float *)p, n); }

static int cover(void) { return g_scene->c3[2] != 0; }
static void stream_of(uint32_t n, const rstream *s) { rs_set_stream(n, s->vb, s->stride); }
static void morph_streams(const rmodel *m, const rmorph *mo)
{
    stream_of(1, &m->streams[mo->a + 1]);
    stream_of(2, &m->streams[mo->b + 1]);
}

/* FUN_004e3e80 (thiscall on the draw context): stream 0 + the index buffer; then either the flat
 * pass (untextured: mode 0x3d00, pixel shader 0, a fixed shader) or the material: streams 1 / 2
 * for skinned or morphed models, the vertex shader by model kind / flags / light count (the tables
 * at 0x538e78..0x539044, the skinned ones offset by the model's vs_base), the special textures of
 * the cover / second-texture / 0x400 paths, the wind / water constants (c32..c35), the alpha as the
 * texture factor (bit 0x1000) or opaque, blending by the flags, the stage textures by combiner,
 * then the mode, the factor, the shader and c2. Returns c2's upload (or its reset), else `ctx`
 * (retail's EAX; callers ignore it). */
HRESULT rs_mesh_material(rmesh_ctx *ctx, rmodel *model, rmaterial *mat, uint32_t flags, float alpha)
{
    const rstream *st = model->streams;
    if (g_rs->stream_vb[0] != (uint32_t)(uintptr_t)st[0].vb) {
        g_rs->stream_vb[0] = (uint32_t)(uintptr_t)st[0].vb;
        IDirect3DDevice9_SetStreamSource(DEV, 0, st[0].vb, 0, st[0].stride);
    }
    IDirect3DDevice9_SetIndices(DEV, *model->ib);
    rspecial *X = g_rspecial;
    rscene *S = g_scene;
    if (!ctx->textured) {
        if (g_rs->tex[0]) { g_rs->tex[0] = 0; IDirect3DDevice9_SetTexture(DEV, 0, NULL); }
        uint32_t vs;
        if (model->skinned) {
            if (!ctx->morph) { stream_of(1, &st[1]); vs = 102; }
            else { morph_streams(model, ctx->morph); vs = 162; }
            vs = vs + model->vs_base - 1;
        } else {
            vs = st[0].fvf == 0x152 ? 2 : st[0].fvf != 0x1c2 ? 17 : 3;
        }
        rs_select_cached(0x3d00);
        rs_set_rs_cached(D3DRS_TEXTUREFACTOR, 0xFFFFFFFFu);
        if (g_rd->ps != (uint32_t)(uintptr_t)g_rs->ps[0]) {
            g_rd->ps = (uint32_t)(uintptr_t)g_rs->ps[0];
            IDirect3DDevice9_SetPixelShader(DEV, g_rs->ps[0]);
        }
        return rs_bind_shader(vs);
    }
    uint32_t f = mat->flags;
    if (flags & 2) f |= 0x80;
    if (flags & 0x100) f |= 0x100;
    uint32_t tf = mat->tf, mode = mat->mode, vs = model->kind;
    uint32_t tex_a = mat->tex_a, t2 = mat->tex_b, tex_c = mat->tex_c;
    if (model->skinned) {
        const rmorph *mo = ctx->morph;
        if (f & 0x80) {
            mode = (mode & ~0x300u) | 0x8000;
            if (!mo) { vs = 102; stream_of(1, &st[1]); }
            else { vs = 162; morph_streams(model, mo); }
        } else {
            vs = mo ? VS(0x539008) : VS(0x538fb8);
            if ((flags & 0x200) && !(flags & 0x400)) {
                mode = (mode & ~3u) | 4;
                vs = mo ? 214 : 154;
                if (!tex_c) tex_c = X->tex[0];
                tf = (tf & 0xFF000000u) | g_rmatfx->tf_rgb;
                if (f & 0x100) {
                    t2 = X->tex[2];
                    mode = (mode & ~2u) | S->id_bits2 | 5;
                    vs = mo ? 218 : 158;
                }
            } else if (f & 0x100) {
                t2 = X->tex[2];
                vs = mo ? VS(0x53901c) : VS(0x538fcc);
                mode = (mode & ~5u) | S->id_bits2 | 2;
                if (flags & 0x400) { tex_a = X->tex_7a8; vs = mo ? VS(0x539030) : VS(0x538fe0); }
            } else if (flags & 0x400) {
                tex_a = X->tex_7a8;
                vs = mo ? VS(0x539044) : VS(0x538ff4);
            }
            if (!mo) stream_of(1, &st[1]);
            else morph_streams(model, mo);
        }
        vs = vs + model->vs_base - 1;
    } else if (model->kind == 26) {
        if (f & 0x80) mode &= ~0x200u;
        uint32_t alt = S->alt_lights;
        if (alt) vs = VS(0x538ea0);
        else if (f & 0x100) { vs = VS(0x538eb4); t2 = X->tex[2]; mode = (mode & ~5u) | S->id_bits2 | 2; }
        else if (!(mode & 0x80)) {
            if (!cover()) vs = VS(0x538e8c);
            else {
                vs = VS(0x538e78);
                t2 = X->tex[1];
                mode = (mode & 0xFFF3FFFAu) | S->id_bits | 2;
                vsc(3, S->c3, 1);
                alt = S->alt_lights;
            }
        }
        if (f & 0x20) {
            if (g_rd->cfg.water_vs) {
                if (f & 0x100) { vs = VS(0x538edc); t2 = X->tex[2]; mode = (mode & ~5u) | S->id_bits2 | 2; }
                else if (alt) vs = VS(0x538ef0);
                else { vs = 45; if (mode & 0x800) vs = VS(0x538ec8); }
                g_vsc->water[0] = (float)(g_rmatfx->water_t * 0.05000000074505806);
                g_vsc->water[1] = ctx->wave_a;
                g_vsc->water[2] = (float)(ctx->wave_b * 0.75);
                vsc(32, g_vsc->water, 4);
            }
        } else if ((f & 0x40) && g_rd->cfg.wind_vs) {
            if (alt) vs = VS(0x538f2c);
            else if (cover()) {
                vs = VS(0x538f04);
                t2 = X->tex[1];
                mode = (mode & 0xFFF3FFFAu) | S->id_bits | 2;
                vsc(3, S->c3, 1);
            } else vs = VS(0x538f18);
            g_vsc->wind[0] = g_rmatfx->wind_t;
            vsc(32, g_vsc->wind, 4);
            stream_of(1, &st[1]);
        }
    } else if (model->kind == 73) {
        if (f & 0x80) { mode &= ~0x200u; vs = 2; }
        if (S->alt_lights) {
            if (!(mode & 0x80)) vs = VS(0x538f68);
        } else if (f & 0x100) {
            vs = VS(0x538f7c);
            t2 = X->tex[2];
            mode = (mode & ~5u) | S->id_bits2 | 2;
            if (flags & 0x400) { vs = VS(0x538f90); tex_a = X->tex_7a8; }
        } else if (flags & 0x400) {
            tex_a = X->tex_7a8;
            vs = VS(0x538fa4);
        } else if (!(mode & 0x80)) {
            vs = VS(0x538f54);
            if (cover()) {
                t2 = X->tex[1];
                mode = (mode & 0xFFF3FFFAu) | S->id_bits | 2;
                vsc(3, S->c3, 1);
            }
        }
    } else if (f & 0x80) {
        mode &= ~0x200u;
    }
    uint32_t blend = mode & 0x80;
    if (alpha == 1.0f) tf |= 0xFF000000u;
    else { mode |= 0x1000; tf = rs_alpha_factor(alpha); blend = 1; }
    if (f & 9) {
        blend |= g_rd->cfg.sort_alpha_tex | (f & 8);
        if (model->skinned) mode |= 0x4800;
        else if (blend & 0x80) mode &= ~0x800u;
    }
    if (blend) mode = (mode & ~0x30u) | 0x40;
    else mode = (mode & ~0x50u) | 0x820;
    switch (mode & 7) {
    case 1: case 3: case 6: rs_set_texture(0, TEX(tex_a)); break;
    case 2: rs_set_texture(0, TEX(tex_a)); rs_set_texture(1, TEX(t2)); break;
    case 4: rs_set_texture(0, TEX(tex_c)); rs_set_texture(1, TEX(tex_a)); break;
    case 5: rs_set_texture(0, TEX(tex_c)); rs_set_texture(1, TEX(tex_a)); rs_set_texture(2, TEX(t2)); break;
    default: break;
    }
    rs_select_cached(mode);
    rs_set_rs_cached(D3DRS_TEXTUREFACTOR, tf);
    rs_bind_shader(vs);
    if (f & 2) {
        HRESULT hr = vsc(2, mat->c2, 1);
        ctx->c2_set = 1;
        return hr;
    }
    if (ctx->c2_set) {
        static const float zero[4] = { 0, 0, 0, 0 };
        ctx->c2_set = 0;
        return vsc(2, zero, 1);
    }
    return (HRESULT)(uintptr_t)ctx;
}

/* FUN_004e3e10: after a mesh: zero c2 if a material colour went there, forget `morph`. Returns
 * SetVertexShaderConstantF's result; without the reset retail returns EAX as it came (callers
 * ignore it) — here 0. */
HRESULT rs_mesh_end(rmesh_ctx *m)
{
    HRESULT hr = 0;
    if (m->c2_set) {
        static const float zero[4] = { 0, 0, 0, 0 };
        m->c2_set = 0;
        hr = IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, 2, zero, 1);
    }
    m->morph = NULL;
    return hr;
}
