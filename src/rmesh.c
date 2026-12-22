/* rmesh.c — the model draw path. See rmesh.h. */
#include "rmesh.h"
#include "retail_data.h"
#include "rstate.h"
#include "rxform.h"
#include "rscene.h"
#include "rview.h"
#include "rflush.h"
#include "drawlist.h"
#include <string.h>
#include <d3dx9math.h>

#define DEV (g_rd->dev)
#define TEX(t) ((IDirect3DBaseTexture9 *)(uintptr_t)(t))
#define VS(va) rs_vs_for(RS_VST(va))

static rmatfx s_rmatfx;
rmatfx *g_rmatfx = &s_rmatfx;
#ifdef DE_GAME_YSF
rvsc *g_vsc;                                /* 0x592368, retail's own */
#else
RETAIL_GLOBAL(0x56a090, rvsc, rs_vsc_tab, ) = {
    { 0, 0, 0x1.8p+1f, 0x1p+2f, 0x1p-1f, 0x1.921fb6p+1f, 0x1.921fb6p+2f, 0x1.45f306p-3f,
      0x1p+0f, -0x1p-1f, 0x1.555556p-5f, -0x1.6c16c2p-10f, 0x1p+0f, -0x1.555556p-3f, 0x1.111112p-7f, -0x1.a01a02p-13f },
    { 0, 0x1.333334p-3f, 0x1p+0f, 0, 0x1p-1f, 0x1.921fb6p+1f, 0x1.921fb6p+2f, 0x1.45f306p-3f,
      0x1p+0f, -0x1p-1f, 0x1.555556p-5f, -0x1.6c16c2p-10f, 0x1p+0f, -0x1.555556p-3f, 0x1.111112p-7f, -0x1.a01a02p-13f },};
rvsc *g_vsc = &rs_vsc_tab;
#endif
float rs_morph_c3_tab[4] = { 0, 0x1.47ae14p-7f, 0, 0 };   /* .data 0x5697d8 */
float *g_morph_c3 = rs_morph_c3_tab;

/* FUN_00427600 / FUN_004d8db0: two identical SetVertexShaderConstantF wrappers */
static HRESULT vsc(uint32_t reg, const void *p, uint32_t n) { return IDirect3DDevice9_SetVertexShaderConstantF(DEV, reg, (const float *)p, n); }

static int cover(void) { return g_scene->c3[2] != 0; }
static void stream_of(uint32_t n, const rstream *s) { rs_set_stream(n, s->vb, s->stride); }
static void morph_streams(const rmodel *m, const rmorph *mo)
{
    stream_of(1, &m->streams[mo->a + 1]);
    stream_of(2, &m->streams[mo->b + 1]);
}

/* FUN_004e3e80 / YSF_00522c10 (thiscall on the draw context): stream 0 + the index buffer; then either the flat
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
    IDirect3DDevice9_SetIndices(DEV, model->ind->ib);
    rspecial *X = g_rspecial;
    rscene *S = g_scene;
    if (!ctx->materials) {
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
        if (RD_PS != (uint32_t)(uintptr_t)g_rs->ps[0]) {
            RD_PS = (uint32_t)(uintptr_t)g_rs->ps[0];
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

/* FUN_004e3e10 / YSF_00522bb0: after a mesh: zero c2 if a material colour went there, forget `morph`. Returns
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

/* FUN_00427620 / YSF_004120e0 */
HRESULT rs_draw_indexed(uint32_t type, int32_t base, uint32_t minv, uint32_t nverts, uint32_t start, uint32_t prims)
{
    return IDirect3DDevice9_DrawIndexedPrimitive(DEV, (D3DPRIMITIVETYPE)type, base, minv, nverts, start, prims);
}

/* FUN_00427720 / YSF_00412270: a sphere against the six frustum planes — 0 when it lies wholly outside one
 * (n·c + d + r <= 0, summed y, x, z, d, r as retail; a NaN distance counts as inside) */
uint8_t rs_frustum_sphere(const float c[3], float r)
{
    for (int i = 0; i < 6; i++) {
        const float *p = g_view->planes[i];
        float d = p[1] * c[1] + p[0] * c[0] + p[2] * c[2] + p[3] + r;
        if (d <= 0) return 0;
    }
    return 1;
}

/* FUN_004e2f80 / YSF_00521810: a submesh record for the flush (type 1) */
uint32_t rs_rec_mesh(drawrec_mesh *r, rmesh_ctx *ctx, rmodel *m, rmaterial *mt, const rsubmesh *s, const D3DMATRIX *world, uint8_t flags)
{
    r->ctx = ctx; r->model = m; r->mat = mt; r->sub = s; r->world = world;
    r->h.flags = flags;
    return (uint32_t)(uintptr_t)world;
}
/* FUN_004e2f30: a triangle record for the flush (type 3) */
void rs_rec_tri(drawrec_tri *r, uint32_t mode, rmesh_ctx *ctx, rmodel *m, rmaterial *mt, const rsubmesh *s, const D3DMATRIX *world,
                const uint16_t idx[3], uint8_t flags)
{
    r->mode = mode; r->ctx = ctx; r->model = m; r->mat = mt; r->sub = s; r->world = world;
    memcpy(r->idx, idx, 6);
    r->h.flags = flags;
}

static int32_t next_key(void) { return (int32_t)(g_rspecial->seq++ & 0xFFFFFFu); }

/* FUN_004e4b10 / YSF_00522840 (thiscall on the context): object-space lights + world constants, then per
 * submesh (hidden materials and zero alpha skipped): flag 4 → a record on layer 11; flags 0/3
 * with sorted alpha (config) or flag 3 → one record per triangle on layer 11, keyed by the
 * squared distance of its centroid to the eye × 10000; mode bit 0x40 → layer 10 keyed by the
 * submeshes left; else drawn now — or, while the flush has an overlay pending, a record on
 * layer 5. A failed allocation falls through to the next way. Then the mesh end. */
void rs_draw_model(rmesh_ctx *ctx, rmodel *m, const D3DMATRIX *world, uint32_t flags)
{
    if (!m->streams || !m->ind) return;
    rs_upload_lights(world);
    rs_upload_world(world);
    uint8_t sorted = g_rd->cfg.sort_alpha_tex;
    if (!ctx->materials) return;
    int32_t n = m->nsub;
    for (int32_t i = 0; i < n; i++) {
        const rsubmesh *s = &m->subs[i];
        rmaterial *mt = &ctx->materials[s->mat];
        if (mt->flags & 0x10) continue;
        float a = ctx->alpha * m->alpha * mt->alpha;
        if (a == 0) continue;
        drawrec_mesh *r;
        if (mt->flags & 4) {
            if ((r = draw_alloc(11, 1, 32))) {
                r->h.key0 = next_key(); r->h.key1 = 0;
                rs_rec_mesh(r, ctx, m, mt, s, world, (uint8_t)flags);
                continue;
            }
        } else if (mt->flags & 9) {
            if (sorted || (mt->flags & 8)) {
                int32_t key = next_key(), cnt = (int32_t)s->tris;
                uint8_t *t = draw_alloc_n(11, 3, 0x34, &cnt);
                if (t) {
                    const uint16_t (*tri)[3] = &m->ind->tris[s->first_tri];
                    const float (*cen)[3] = &m->ind->centroids[s->first_tri];
                    const float *eye = g_view->eye;
                    for (uint32_t k = 0; k < (uint32_t)cnt; k++, t += 0x34) {
                        drawrec_tri *q = (drawrec_tri *)t;
                        float dx = eye[0] - cen[k][0], dy = eye[1] - cen[k][1], dz = eye[2] - cen[k][2];
                        q->h.key0 = key;
                        q->h.key1 = (int32_t)(((dy * dy + dx * dx) + dz * dz) * 10000.0);
                        rs_rec_tri(q, mt->mode | 0x800, ctx, m, mt, s, world, tri[k], (uint8_t)flags);
                    }
                    continue;
                }
            }
        } else if (mt->mode & 0x40) {
            if ((r = draw_alloc(10, 1, 32))) {
                r->h.key0 = next_key(); r->h.key1 = n - i;
                rs_rec_mesh(r, ctx, m, mt, s, world, (uint8_t)flags);
                continue;
            }
        }
        if (g_scene->overlay || g_scene->unk_2a8) {
            if ((r = draw_alloc(5, 1, 32))) {
                r->h.key0 = next_key(); r->h.key1 = 0;
                rs_rec_mesh(r, ctx, m, mt, s, world, (uint8_t)flags);
            }
            continue;
        }
        rs_mesh_material(ctx, m, mt, flags, a);
        rs_draw_indexed(D3DPT_TRIANGLELIST, 0, s->min_index, s->num_verts, 3 * s->first_tri, s->tris);
    }
    rs_mesh_end(ctx);
}

/* FUN_004e4800 / YSF_00522550 (thiscall on the context): flag 8 tests the bounding sphere against the frustum.
 * Skinned models: the light in world space (flag 0x200) or object space, and per submesh its bone
 * palette — (bone pair product × view)ᵀ into c24 + 3 per slot — before the material and the draw;
 * others: lights + world constants, then material + draw. Every submesh is drawn now (alpha 0 and
 * hidden materials skipped); without materials the flat pass gets an unused material pointer. */
void rs_draw_model_culled(rmesh_ctx *ctx, rmodel *m, const D3DMATRIX *world, uint32_t flags)
{
    if (!m->streams || !m->ind) return;
    if (flags & 8) {
        D3DXVECTOR3 c;
        D3DXVec3TransformCoord(&c, (const D3DXVECTOR3 *)m->center, (const D3DXMATRIX *)world);
        if (!rs_frustum_sphere((const float *)&c, m->radius)) return;
    }
    if (m->skinned) {
        if (flags & 0x200) rs_upload_light_world();
        else rs_upload_lights(world);
    } else {
        rs_upload_lights(world);
        rs_upload_world(world);
    }
    int32_t n = m->nsub;
    for (int32_t i = 0; i < n; i++) {
        const rsubmesh *s = &m->subs[i];
        rmaterial *mt = (rmaterial *)((uintptr_t)ctx->materials + s->mat * sizeof(rmaterial));
        float a = ctx->alpha * m->alpha;
        if (ctx->materials) {
            if (mt->flags & 0x10) continue;
            a = mt->alpha * a;
        }
        if (a == 0) continue;
        if (m->skinned) {
            for (int32_t j = 0; j < m->nbones; j++) {
                int32_t b = s->bones[j];
                if (b == -1) continue;
                const D3DMATRIX *bm = m->bone_mats[b];
                D3DXMATRIX t __attribute__((aligned(16)));
                D3DXMatrixMultiply(&t, (const D3DXMATRIX *)bm, (const D3DXMATRIX *)(bm + 1));
                D3DXMatrixMultiplyTranspose(&t, &t, (const D3DXMATRIX *)&g_view->view);   /* in place, as retail */
                vsc(24 + 3 * (uint32_t)j, &t, 3);
            }
        }
        rs_mesh_material(ctx, m, mt, flags, a);
        IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLELIST, 0, s->min_index, s->num_verts, 3 * s->first_tri, s->tris);
    }
}

/* FUN_004e4e20 / YSF_00522b60 / FUN_004e4e90 / YSF_00522500 (thiscall): a node's model with the node's world matrix, then its
 * children, depth first */
void rs_walk_models(rmesh_ctx *ctx, rnode *n, uint32_t flags)
{
    if (n->model) rs_draw_model(ctx, n->model, &n->world, flags);
    for (rnode *c = n->child; c; c = c->next) rs_walk_models(ctx, c, flags);
}
void rs_walk_models_culled(rmesh_ctx *ctx, rnode *n, uint32_t flags)
{
    if (n->model) rs_draw_model_culled(ctx, n->model, &n->world, flags);
    for (rnode *c = n->child; c; c = c->next) rs_walk_models_culled(ctx, c, flags);
}

#ifndef DE_GAME_YSF   /* Felghana: the trees with their own areas */
/* FUN_004e4e70 (thiscall) */
void rs_draw_tree(rmesh_ctx *ctx, uint32_t flags) { rs_walk_models(ctx, ctx->root, flags); }

/* FUN_004e4ee0 (thiscall): with a morph (weight t, or a target pair set) the morphing shaders get
 * c3 = {0, 0.01, t, 1 - t}; the tree through 0x4e4800; then the mesh end (its result returned) */
HRESULT rs_draw_tree_morphed(rmesh_ctx *ctx, uint32_t flags, const rmorph *mo)
{
    if (mo && (mo->t != 0 || mo->a != 0)) {
        ctx->morph = mo;
        float t = mo->t;
        g_morph_c3[2] = t;
        g_morph_c3[3] = 1.0f - t;
        vsc(3, g_morph_c3, 1);
    } else {
        ctx->morph = NULL;
    }
    rs_walk_models_culled(ctx, ctx->root, flags);
    return rs_mesh_end(ctx);
}
#endif
