/* ractor.c — actor draw callbacks. See ractor.h. */
#include <math.h>
#include <string.h>
#include "ractor.h"
#include "ranim.h"
#include "rfx.h"
#include "rstate.h"
#include "rxform.h"
#include "rview.h"
#include "rscene.h"
#include "rsprite.h"
#include "rtext.h"
#include "rdevice.h"
#include "d3dbuf.h"

/* PORT-DEBT(models-range, simplified, 0x4287be): a model id of 200 or more makes retail read past its table
 * (into 0x578054.. and the image textures); the port's table has the 56 more slots, empty */
static rmesh_ctx *s_models[256];
rmesh_ctx **g_models = s_models;

#define DEV (g_rd->dev)

static const D3DMATRIX s_identity = { ._11 = 1, ._22 = 1, ._33 = 1, ._44 = 1 };   /* .data 0x569ae0 */
static const float s_zero4[4];                                                     /* .rdata 0x537390 */

/* FUN_00427770: VS constant c2 */
static HRESULT set_c2(const float *v) { return IDirect3DDevice9_SetVertexShaderConstantF(DEV, 2, v, 1); }

/* FUN_00424a60 */
static HRESULT draw_prim(D3DPRIMITIVETYPE t, UINT start, UINT n) { return IDirect3DDevice9_DrawPrimitive(DEV, t, start, n); }

/* FUN_00427790: the billboard matrix moved to p (its translation), uploaded as the world */
static HRESULT billboard_at(const float *p)
{
    memcpy(&g_view->billboard._41, p, 12);
    return rs_upload_world(&g_view->billboard);
}

/* retail's inline stage-0 texture compare-then-set */
static void set_tex0(IDirect3DBaseTexture9 *t)
{
    if (g_rs->tex[0] == (uint32_t)(uintptr_t)t) return;
    g_rs->tex[0] = (uint32_t)(uintptr_t)t;
    IDirect3DDevice9_SetTexture(DEV, 0, t);
}

#ifdef DE_GAME_YSF                        /* the tree call inlined, no morph */
static void draw_tree(rmesh_ctx *m, uint32_t flags)
{
    m->morph = NULL;
    rs_walk_models_culled(m, m->root, flags);
    rs_mesh_end(m);
}
#define rs_draw_tree_morphed(m, flags, mo) draw_tree(m, flags)
#endif

/* FUN_00428790 / YSF_0040fc40 (Felghana: posed at its own time, from key t0; the lit models are 0x78 and 0x7A) (thiscall on the actor's sprite): with flag 0x200 its model (g_models[def->model], if any) — the
 * frame's uv scroll (+ the sprite's) into every material's c2 when either is non-zero as a dword, the frame's texture
 * over material 0's for the draw, the alpha from quad[0]'s colour byte, posed (0x4e3b80: world = its translation,
 * local = its orientation, time - t0 over floor(t1 - t0) keys), drawn as a morphed tree (model 0xAB: light 4
 * re-aimed by its angle and material mode bit 0x800 set from alpha 0.8 for the draw, tree flags 0x100 / 0x300).
 * Else, textured and with flags & 7: a strip (2n + 2 vertices coloured by quad[0], c2 = the frame's uv), a camera-
 * facing quad (size a · b · ref scale / 2 spun by its rotation, the frame's uv rect) or a quad at its world matrix
 * less the reference origin — all through VB 2 with shader pair 3 */
void actor_draw(ractor_spr *sp, ractor *a)
{
    const ractor_def *d = sp->def;
    const uint32_t fr = sp->frame;
    if (d->flags & 0x200) {
        rmesh_ctx *m = g_models[d->model];
        if (!m) return;
        const float u = sp->uv_scroll[0] + d->frame[fr][0];
        const float v = sp->uv_scroll[1] + d->frame[fr][1];
        uint32_t ub, vb;
        memcpy(&ub, &u, 4);
        memcpy(&vb, &v, 4);
        if (ub | vb)
            for (uint32_t i = 0; i < m->nmat; i++) {
                rmaterial *mt = &m->materials[i];
                mt->flags |= 2;
                mt->c2[0] = u;
                mt->c2[1] = v;
            }
        D3DMATRIX world, local;
        memcpy(&world, &s_identity, 48);
        memcpy(&world._41, &a->xform._41, 16);
        memcpy(&local, &a->xform, 48);
        memcpy(&local._41, &s_identity._41, 16);
        uint32_t saved = 0;
        if (d->ntex) {
            saved = m->materials[0].tex_a;
            m->materials[0].tex_a = (uint32_t)(uintptr_t)g_imgtex[IMGTEX_ACTOR + d->tex[fr]];
        }
        const float alpha = g_u8f[sp->quad[0].d0 >> 24];
        m->alpha = alpha;
        const float span = d->t1 - d->t0;
        const float keys = floor(span);
#ifdef DE_GAME_YSF
        anim_pose(m, &world, &local, sp->time, (int32_t)d->t0, (int32_t)keys + 1, 0.0f);
        if (sp->def->model == 0x78 || sp->def->model == 0x7a) {
#else
        const float t = sp->time - d->t0;
        anim_pose(m, &world, &local, t, 0, (int32_t)keys, 0.0f);
        if (sp->def->model == 0xab) {
#endif
            const int32_t ai = (int32_t)((double)sp->angle * 1.0185916423797607);
            float light[4];
            memcpy(light, g_scene->light[4], 16);
            g_scene->light[4][0] = g_cos256[ai & 0xff];
            g_scene->light[4][2] = g_cos256[(ai - 64) & 0xff];
            const uint32_t bit = alpha < 0.800000011920929 ? 0 : 0x800;   /* 0x428a9d: NaN sets it */
            for (uint32_t i = 0; i < m->nmat; i++) m->materials[i].mode = (m->materials[i].mode & 0xFFFFF7FFu) | bit;
            rs_draw_tree_morphed(m, *g_dp3bump ? 0x300 : 0x100, NULL);
            memcpy(g_scene->light[4], light, 16);
        } else {
            rs_draw_tree_morphed(m, 0, NULL);
        }
        if (sp->def->ntex) m->materials[0].tex_a = saved;
        return;
    }
    d3dvbuf *vb = rs_bind_vb_quads_vs3();
    if (!d->ntex) return;
    set_tex0(g_imgtex[IMGTEX_ACTOR + d->tex[fr]]);
    const uint16_t kind = sp->def->flags;
    if (!(kind & 7)) return;
    uint32_t start;
    float c2[4];
    if (kind & 8) {
        if (g_rs->mode != sp->def->mode) rs_select(sp->def->mode);
        const float fv = sp->def->frame[fr][1];
        c2[0] = sp->def->frame[fr][0];
        c2[1] = fv;
        c2[2] = 0.0f;
        c2[3] = 0.0f;
        IDirect3DDevice9_SetVertexShaderConstantF(DEV, 2, c2, 1);
        rs_upload_world(&a->world);
        const uint32_t prims = 2 * sp->def->strip, nv = prims + 2;
        for (uint32_t i = 0; i < nv; i++) {
            sp->verts[i].d0 = sp->quad[0].d0;
            sp->verts[i].d1 = sp->quad[0].d1;
        }
        if (d3dvbuf_put2(vb, sp->verts, nv, &start)) {
            rs_set_indices_1();
            IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLESTRIP, (INT)start, 0, nv, 0, prims);
        }
        IDirect3DDevice9_SetVertexShaderConstantF(DEV, 2, s_zero4, 1);
        return;
    }
    if (kind & 0x100) {
        const ractor_ref *ref = sp->ref;
        const float size = sp->size_b * sp->size_a * ref->scale * 0.5;
        const int32_t ai = (int32_t)(sp->rot * 40.7436637878418);
        const float A = g_cos256[ai & 0xff] * size;
        const float B = size * g_cos256[(ai - 64) & 0xff];
        const float nA = -A, nB = -B;
        sp->quad[0].x = nA - nB;
        sp->quad[0].y = B + A;
        const float p = nA - B;
        sp->quad[1].x = p;
        sp->quad[1].y = B - A;
        sp->quad[2].x = A - nB;
        const float q = A - B;
        sp->quad[2].y = q;
        sp->quad[3].x = q;
        sp->quad[3].y = p;
        const float *f = sp->def->frame[fr];
        sp->quad[0].u = f[0];
        sp->quad[0].v = f[1];
        sp->quad[1].u = f[0];
        sp->quad[1].v = f[3];
        sp->quad[2].u = f[2];
        sp->quad[2].v = f[1];
        sp->quad[3].u = f[2];
        sp->quad[3].v = f[3];
        float at[3];
        at[0] = a->world._41 - ref->origin[0];
        at[1] = a->world._42 - ref->origin[1];
        at[2] = a->world._43 - ref->origin[2];
        billboard_at(at);
        rs_select_cached(sp->def->mode);
        if (d3dvbuf_put2(vb, sp->verts, 4, &start)) draw_prim(D3DPT_TRIANGLESTRIP, start, 2);
        return;
    }
    const ractor_ref *ref = sp->ref;
    D3DMATRIX w = a->world;
    w._41 = w._41 - ref->origin[0];
    w._42 = w._42 - ref->origin[1];
    w._43 = w._43 - ref->origin[2];
    rs_select_cached(sp->def->mode);
    const float fv = sp->def->frame[fr][1];
    c2[0] = sp->def->frame[fr][0];
    c2[1] = fv;
    c2[2] = 0.0f;
    c2[3] = 0.0f;
    set_c2(c2);
    rs_upload_world(&w);
    if (d3dvbuf_put2(vb, sp->verts, 4, &start)) draw_prim(D3DPT_TRIANGLESTRIP, start, 2);
    set_c2(s_zero4);
}

/* FUN_00429a00 / YSF_0040dac0: the draw record's callback — the actor's sprite */
void actor_draw_cb(drawrec *r, ractor *a)
{
    (void)r;
    actor_draw(&a->spr, a);
}

#ifndef DE_GAME_YSF   /* Felghana: its bosses have files of their own */
/* FUN_0046f900: the first boss's two models (tree flags 0x100, 0x300 with DP3Bump) at its alpha, with c23 = its
 * glow (0x4d8fc0) and / or a flat glow while those are non-zero (NaN counts), both reset to zero afterwards */
void boss1_draw(drawrec *r, rboss1 *b)
{
    (void)r;
    uint8_t glow = 0;
    if (!(0.0 == b->glow)) {
        glow = 1;
        rs_upload_glow(b->glow);
    }
    if (0.0 != b->glow_flat) {
        g_glow[0] = b->glow_flat;
        g_glow[1] = b->glow_flat;
        g_glow[2] = b->glow_flat;
        g_glow[3] = b->glow_flat;
        IDirect3DDevice9_SetVertexShaderConstantF(DEV, 23, g_glow, 1);
    }
    const uint32_t flags = *g_dp3bump ? 0x300 : 0x100;
    b->ctx[0]->alpha = b->alpha;
    rs_draw_tree_morphed(b->ctx[0], flags, NULL);
    b->ctx[1]->alpha = b->alpha;
    rs_draw_tree_morphed(b->ctx[1], flags, NULL);
    if (0.0 != b->glow_flat) rs_upload_glow(0.0f);
    if (glow) rs_upload_glow(0.0f);
}

/* FUN_0046fa20: one part of the first boss (ctx[part]) at its alpha, posed by the boss's matrices (+0x20 world,
 * +0x60 local) at part_t over keys 0..21, drawn as a morphed tree */
void boss1_part_draw(drawrec *r, rboss1 *b)
{
    (void)r;
    b->ctx[b->part]->alpha = b->part_alpha;
    anim_pose(b->ctx[b->part], &b->xform, &b->world, b->part_t, 0, 22, 0.0f);
    rs_draw_tree_morphed(b->ctx[b->part], 0, NULL);
}
#endif
