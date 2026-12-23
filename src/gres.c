/* gres.c — see gres.h. Every new[] count retail computes with `mul; seto; neg; or` saturates to 0xFFFFFFFF (sat());
 * the counts it forms with lea / add first wrap (noted). x87: the ribbon's strip (0x4bae50) keeps its running u in a
 * float slot (each step stored, reloaded) and its half step in a register; the text object's scaled width is the aspect
 * factor (a double) × the integer width on the x87, truncated by __ftol2_sse (crt_ftol). */
#include "gres.h"
#include "fild.h"
#include <malloc.h>
#include <stdlib.h>
#include <string.h>
#include <d3dx9.h>
#include "crt.h"
#include "rdevice.h"
#include "rsprite.h"
#include "sysapi.h"
#include "gfile.h"
#include "mbcs.h"
#include "unpack.h"
#include "gactnew.h"
#include "system.h"

#ifdef DE_GAME_YSF   /* Felghana: the mirror and the ribbon with ggfx; the recursions are the port's own */
gres_calls g_gres_calls = { .free_rec = coct_free, .load_rec = coct_load };
gres_refs g_gres;
#endif
static uint32_t sat(uint64_t n) { return (n >> 32) ? 0xffffffffu : (uint32_t)n; }      /* mul; seto; neg; or */

/* ---------- the animation controller ---------- */

/* FUN_004e8b10 / YSF_00525d40 (thiscall, retn 8): the controller's set-up from a model context — init = flags, ctx = ctx; flag 1: the
 * motions (count +0x58 always copied; the array +0x1B0 when non-zero); flag 2: the snapshot block (nnodes +0x60, when
 * non-zero: _aligned_malloc (0xD0 each, 16)); flag 8: the points' positions out (+0x6C, when non-zero: new[] 12 each);
 * flag 4: the working materials (+0x54, when non-zero: new[] 0x184 each, the context's +0x1B4 copied in). Nothing else
 * is touched (the caller's reset 0x4e85a0 came first) */
void anim_ctl_init(ranim_ctl *c, rmesh_ctx *ctx, uint32_t flags)
{
    const uint8_t *x = (const uint8_t *)ctx;
    c->init = flags;
    c->ctx = ctx;
    if (flags & 1) {
        c->nseqs = *(const uint32_t *)(x + 0x58);
        if (c->nseqs) c->seqs = *(const ranim_seq *const *)(x + 0x1b0);
    }
    if (flags & 2) {
        const uint32_t n = *(const uint32_t *)(x + 0x60);
        if (n) {
            c->nnodes = n;
            c->snap = g_gres_calls.snap_alloc(sat((uint64_t)n * 0xd0u), 16);     /* 0x4e8b60 */
        }
    }
    if (flags & 8) {
        const uint32_t n = *(const uint32_t *)(x + 0x6c);
        if (n) {
            c->npts = n;
            c->pts = g_sys.new_arr(sat((uint64_t)n * 12u));                     /* 0x4e8b8e → 0x4f5c68 (depth 0x10) */
        }
    }
    if (flags & 4) {
        const uint32_t n = *(const uint32_t *)(x + 0x54);
        if (n) {
            c->nmats = n;
            c->mats = g_sys.new_arr(sat((uint64_t)n * 0x184u));                 /* 0x4e8bbc → 0x4f5c68 (depth 0x10) */
            memcpy(c->mats, *(void *const *)(x + 0x1b4), c->nmats * 0x184u);    /* 0x4e8bd9 → 0x4f6600 (imul: wraps) */
        }
    }
}

/* FUN_004e85a0 / YSF_00525cd0 (thiscall): the controller's reset — the materials delete[]d, the snapshot block _aligned_free'd, the
 * points delete[]d (each when non-NULL, then cleared), all 0xA0 bytes zeroed, the world matrix's diagonal 1.0f */
void anim_ctl_reset(ranim_ctl *c)
{
    if (c->mats) {
        g_sys.delete_arr(c->mats);                                              /* 0x4e85ab → 0x4f5e66 (depth 0x8) */
        c->mats = 0;
    }
    if (c->snap) {
        g_gres_calls.snap_free(c->snap);                                        /* 0x4e85c2 */
        c->snap = 0;
    }
    if (c->pts) {
        g_sys.delete_arr(c->pts);                                               /* 0x4e85d9 → 0x4f5e66 (depth 0x8) */
        c->pts = 0;
    }
    memset(c, 0, sizeof *c);                                                    /* 0x4e85f0 → 0x4f6a50 (depth 0x10) */
    c->world._44 = 1.0f;
    c->world._33 = 1.0f;
    c->world._22 = 1.0f;
    c->world._11 = 1.0f;
}

/* ---------- the mirror's render target ---------- */

/* FUN_004b9d00 / YSF_00506eb0 (cdecl): IDirect3D9::CheckDeviceFormat (the adapter, the device type, the backbuffer's format,
 * D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE, fmt) succeeded */
int32_t mirror_fmt_ok(D3DFORMAT fmt)
{
    return IDirect3D9_CheckDeviceFormat(g_rd->d3d, (UINT)g_rd->cfg.adapter, (D3DDEVTYPE)(g_rd->cfg.device + 1),
                                        g_rd->pp.BackBufferFormat, D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE, fmt) >= 0;
}

/* FUN_004b9e00 / YSF_00506ad0 (thiscall, retn 18h): the mirror's render target — RenderShadow off: E_FAIL. The size halved (signed,
 * toward zero) with LowResoShadow. +0x4C = 0; the first of A1R5G5B5 (0x19), R5G6B5 (0x17) — CheckDeviceFormat inline —
 * and A8R8G8B8 (0x15, through 0x4b9d00) the device takes as a render-target texture: +0x48 that format, +0x4C = 1; none:
 * the backbuffer's format (+0x4C stays 0). The renderer flags' bit 0x4000 = +0x4C. CreateTexture (w, h, 1 level,
 * RENDERTARGET, +0x48, DEFAULT, +0x40), GetSurfaceLevel (0, +0x44), D3DXMatrixOrthoLH (+0x00, vw, vh, zn, zf); 0. A
 * failed create / surface: its HRESULT */
int32_t mirror_target(gxx_mirror *m, int32_t w, int32_t h, float vw, float vh, float zn, float zf)
{
    if (!*g_gres.render_shadow) return (HRESULT)0x80004005u;
    if (*g_gres.lowreso_shadow) {
        w /= 2;
        h /= 2;
    }
    m->clear = 0;
    if (IDirect3D9_CheckDeviceFormat(g_rd->d3d, (UINT)g_rd->cfg.adapter, (D3DDEVTYPE)(g_rd->cfg.device + 1),
                                     g_rd->pp.BackBufferFormat, D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE,
                                     D3DFMT_A1R5G5B5) >= 0) {                   /* 0x4b9e73 (depth 0x2c) */
        m->fmt = D3DFMT_A1R5G5B5;
        m->clear = 1;
    } else if (IDirect3D9_CheckDeviceFormat(g_rd->d3d, (UINT)g_rd->cfg.adapter, (D3DDEVTYPE)(g_rd->cfg.device + 1),
                                            g_rd->pp.BackBufferFormat, D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE,
                                            D3DFMT_R5G6B5) >= 0) {              /* 0x4b9eab (depth 0x48) */
        m->fmt = D3DFMT_R5G6B5;
        m->clear = 1;
    } else if (mirror_fmt_ok(D3DFMT_A8R8G8B8)) {                                /* 0x4b9ebf → 0x4b9d00 (depth 0x4c) */
        m->fmt = D3DFMT_A8R8G8B8;
        m->clear = 1;
    } else {
        m->fmt = g_rd->pp.BackBufferFormat;
    }
    uint32_t f = *g_gres.rflags & 0xffffbfffu;
    if (m->clear) f |= 0x4000u;
    *g_gres.rflags = f;
#ifdef DE_GAME_YSF
    *g_gres.rflags2 = (*g_gres.rflags2 & 0xffffbfffu) | (m->clear ? 0x4000u : 0u);
#endif
    HRESULT hr = IDirect3DDevice9_CreateTexture(g_rd->dev, (UINT)w, (UINT)h, 1, D3DUSAGE_RENDERTARGET, (D3DFORMAT)m->fmt,
                                                D3DPOOL_DEFAULT, (IDirect3DTexture9 **)&m->tex, NULL);   /* 0x4b9f18 */
    if (hr < 0) return hr;
    hr = IDirect3DTexture9_GetSurfaceLevel((IDirect3DTexture9 *)m->tex, 0, (IDirect3DSurface9 **)&m->surf);   /* 0x4b9f2c */
    if (hr < 0) return hr;
    D3DXMatrixOrthoLH((D3DXMATRIX *)(void *)m, vw, vh, zn, zf);                 /* 0x4b9f55 (import) */
    return 0;
}

/* FUN_004b9cc0 (thiscall): the surface (+0x44) then the texture (+0x40) released ([vt+8]) and cleared, each when set */
void mirror_release(gxx_mirror *m)
{
    if (m->surf) {
        IDirect3DSurface9_Release((IDirect3DSurface9 *)m->surf);              /* 0x4b9cd0 (depth 0x8) */
        m->surf = 0;
    }
    if (m->tex) {
        IDirect3DTexture9_Release((IDirect3DTexture9 *)m->tex);               /* 0x4b9ce6 (depth 0x8) */
        m->tex = 0;
    }
}
#ifndef DE_GAME_YSF

/* ---------- the ribbon ---------- */

/* FUN_004bae50 (cdecl): a ribbon's fixed strip — vertex 0 uv (0, 0), vertex 1 (0, 1); per segment k (step = (float)
 * (1 / n), u the running (float) k·step + step): vertex 3k+2 (u − step/2, 0.5), 3k+3 (u, 0), 3k+4 (u, 1), their colours
 * `color` (vertices 0 / 1 keep theirs); the indices per segment (b = 3k): b, b+1, b+2, b+2, b, b+3, b+2, b+1, b+4,
 * b+3, b+2, b+4 (16-bit, wrapping). Positions untouched */
void ribbon_mesh(rvert24 *v, uint16_t *idx, uint32_t n, uint32_t color)
{
    v[0].u = 0.0f;
    v[0].v = 0.0f;
    v[1].u = 0.0f;
    v[1].v = 1.0f;
    const float step = (float)(1.0L / fild_u32(n));                               /* fild (unsigned fix-up 0x52dd58); fld1;
                                                                                 * fdivrp; fstp float */
    float u = step;
    if (n) {
        const double half = 0.5 * step;                                       /* dbl 0x52dab8 × step (a register) */
        rvert24 *p = v + 2;
        for (uint32_t k = n; k; k--, p += 3) {
            p[0].color = color;
            p[1].color = color;
            p[2].color = color;
            p[0].u = (float)(u - half);
            p[0].v = 0.5f;                                                     /* flt 0x52c64c */
            p[1].u = u;
            p[1].v = 0.0f;
            p[2].u = u;
            p[2].v = 1.0f;
            u = u + step;                                                      /* fstp float, fld next round */
        }
    }
    uint32_t b = 0;
    for (uint32_t k = n; k; k--, idx += 12, b += 3) {
        const uint16_t c = (uint16_t)b;
        idx[0] = c;
        idx[3] = c;
        idx[1] = (uint16_t)(c + 1);
        idx[2] = (uint16_t)(c + 2);
        idx[4] = (uint16_t)(c + 2);
        idx[5] = (uint16_t)(c + 3);
        idx[6] = (uint16_t)(c + 2);
        idx[7] = (uint16_t)(c + 1);
        idx[8] = (uint16_t)(c + 4);
        idx[9] = (uint16_t)(c + 3);
        idx[10] = (uint16_t)(c + 2);
        idx[11] = (uint16_t)(c + 4);
    }
}

/* FUN_004bafc0 (thiscall, retn 0Ch; SEH, /GS): tex, n; verts = new[] (3n + 2 (lea: wraps) · 24, saturated), idx =
 * new[] (12n (lea / add: wraps) · 2, saturated); the strip laid out (0x4bae50, colour c) */
void ribbon_init(rfx_ribbon *e, uint32_t n, uint32_t tex, int32_t c)
{
    e->tex = tex;
    e->n = n;
    rvert24 *v = g_sys.new_arr(sat((uint64_t)(uint32_t)(3u * n + 2u) * 24u));   /* 0x4bb005 → 0x4f5c68 (depth 0x18) */
    e->verts = v;
    uint16_t *ix = g_sys.new_arr(sat((uint64_t)(uint32_t)(12u * e->n) * 2u));   /* 0x4bb03c → 0x4f5c68 (depth 0x1c) */
    e->idx = ix;
    ribbon_mesh(v, ix, e->n, (uint32_t)c);                                     /* 0x4bb052 (depth 0x2c) */
}

#endif
/* ---------- the collision part ---------- */

/* FUN_004e8c60 / YSF_00526220 (thiscall): an octree node's release — its triangle list (+0x1C) delete[]d and cleared; each of its 8
 * children: released (recursively), operator delete'd, cleared */
void coct_free(coct_node *n)
{
    if (n->tris) {
        g_sys.delete_arr(n->tris);                                             /* 0x4e8c6d → 0x4f5e66 (depth 0x10) */
        n->tris = 0;
    }
    for (int i = 0; i < 8; i++) {
        coct_node *k = n->kids[i];
        if (k) {
            g_gres_calls.free_rec(k);                                          /* 0x4e8c8c (depth 0xc) */
            g_gres_calls.kid_delete(k);                                        /* 0x4e8c92 */
            n->kids[i] = 0;
        }
    }
}

/* FUN_004e9560 (thiscall): the tree's root released (0x4e8c60), operator delete'd and cleared */
void coct_tree_free(coct_tree *t)
{
    coct_node *r = t->root;
    if (!r) return;
    coct_free(r);                                                              /* 0x4e956c (depth 0x8) */
    g_gres_calls.root_delete(r);                                               /* 0x4e9572 */
    t->root = 0;
}

/* FUN_004ead20 / YSF_00526270 (thiscall): a collision part's release — its triangles (+4) delete[]d and cleared; its tree (+8)
 * released (0x4e9560), operator delete'd and cleared */
void cpart_free(cpart *p)
{
    if (p->tris) {
        g_sys.delete_arr(p->tris);                                             /* 0x4ead2c → 0x4f5e66 (depth 0xc) */
        p->tris = 0;
    }
    coct_tree *t = p->tree;
    if (t) {
        coct_tree_free(t);                                                     /* 0x4ead44 (depth 0x8) */
        g_gres_calls.tree_delete(t);                                           /* 0x4ead4a */
        p->tree = 0;
    }
}

/* FUN_004eaef0 / YSF_00526670 (thiscall, retn 8): an octree node from the file — 0x48 bytes copied (rep movsd), the list new[]'d
 * (n · 4, saturated) and copied (n · 4: add / add, wraps), each index i made tris + 96 · i (lea / shl: wraps); each child
 * slot the file left non-zero: operator new (0x48) zeroed (NULL: no memset), stored, loaded recursively (the NULL too).
 * EAX 0 */
int32_t coct_load(coct_node *n, const uint8_t **src, uint8_t *tris)
{
    memcpy(n, *src, 0x48);
    *src += 0x48;
    n->tris = g_sys.new_arr(sat((uint64_t)n->n * 4u));                         /* 0x4eaf1c → 0x4f5c68 (depth 0x14) */
    memcpy(n->tris, *src, n->n * 4u);                                          /* 0x4eaf30 → 0x4f6600 (depth 0x20) */
    *src += n->n * 4u;
    uint32_t *raw = (uint32_t *)(void *)n->tris;
    for (uint32_t i = 0; i < n->n; i++) n->tris[i] = tris + raw[i] * 96u;
    for (int i = 0; i < 8; i++) {
        if (!n->kids[i]) continue;
        coct_node *k = g_gres_calls.node_new(0x48);                            /* 0x4eaf7c */
        if (k) memset(k, 0, 0x48);                                             /* 0x4eaf8f → 0x4f6a50 (depth 0x1c) */
        n->kids[i] = k;
        g_gres_calls.load_rec(k, src, tris);                                   /* 0x4eafa2 (depth 0x18) */
    }
    return 0;
}

/* ---------- the text object ---------- */

/* FUN_004df2a0 / YSF_0051d560 (thiscall): the texture's level 0 locked (whole, flags 0), Pitch · h (+0xC) bytes zeroed, unlocked. EAX
 * the lock's failure, else the unlock's */
int32_t rt_tex_clear(rtext *t)
{
    D3DLOCKED_RECT r;
    HRESULT hr = IDirect3DTexture9_LockRect(t->tex, 0, &r, NULL, 0);          /* 0x4df2b9 (depth 0x20) */
    if (hr < 0) return hr;
    memset(r.pBits, 0, (size_t)(uint32_t)(r.Pitch * t->h));                   /* 0x4df2cf → 0x4f6a50 (depth 0x2c) */
    return IDirect3DTexture9_UnlockRect(t->tex, 0);                           /* 0x4df2e1 (depth 0x28) */
}

/* FUN_004df590 / YSF_0051d480 (thiscall, retn 10h): a text object's set-up — scaled (+0x22) = the flag; scaled: w = ftol(aspect_x(0)
 * × (w · BackBufferWidth (imul: wraps) / 640, unsigned)), h = h · BackBufferHeight / 480 (unsigned). Each side rounded up
 * to a power of two from its lowest set bit (0 stays 0). CreateTexture (w, h, 1, 0, A4R4G4B4, MANAGED, +0); failed: its
 * HRESULT. Then w, h, the clip {0, 0, w, h}, font = font; the texture cleared (0x4df2a0, result unread), a memory DC
 * (CreateCompatibleDC (NULL)) at +0x24, the live count (0x5e6aa0) up; 0 */
int32_t rt_setup(rtext *t, HFONT font, uint32_t w, uint32_t h, uint8_t scaled)
{
    uint32_t sw = w, sh = h;
    t->scaled = scaled;
    if (scaled) {
        const uint32_t q = (w * (uint32_t)g_rd->cfg.bb_width) / 640u;           /* mul 0xCCCCCCCD; shr 9 */
        sw = (uint32_t)crt_ftol(rs_aspect_x(0) * (double)q);                   /* 0x4df5ae → 0x4d7110 (rsprite.c, ported;
                                                                                 * depth 0x10); fild (unsigned fix-up
                                                                                 * 0x539248); fmulp; 0x4df5dd → 0x4f6ad0 */
        sh = (h * (uint32_t)g_rd->cfg.bb_height) / 480u;                       /* mul 0x88888889; shr 8 */
    }
    uint32_t pw = sw & (0u - sw);
    while (pw < sw) pw += pw;
    uint32_t ph = sh & (0u - sh);
    while (ph < sh) ph += ph;
    const HRESULT hr = IDirect3DDevice9_CreateTexture(g_rd->dev, pw, ph, 1, 0, D3DFMT_A4R4G4B4, D3DPOOL_MANAGED, &t->tex,
                                                      NULL);                   /* 0x4df62f (depth 0x30) */
    if (hr < 0) return hr;
    t->w = (int32_t)pw;
    t->h = (int32_t)ph;
    t->clip[0] = 0;
    t->clip[1] = 0;
    t->clip[2] = (int32_t)pw;
    t->clip[3] = (int32_t)ph;
    t->font = font;
    rt_tex_clear(t);                                                           /* 0x4df658 (depth 0x30) */
    t->dc = g_gres_calls.CreateCompatibleDC(NULL);                             /* 0x4df65f */
#ifdef DE_GAME_YSF
    ++*g_rt_objects;
#else
    g_rt_tabs->objects++;
#endif
    return 0;
}

#ifndef DE_GAME_YSF
/* ---------- the port's own bindings ---------- */

static uint8_t render_shadow = 1, lowreso_shadow = 0;                          /* .data 0x5676b0 / 0x5676af */
static uint32_t rflags = 0x20449u;                                             /* 0x4da100's */
gres_refs g_gres = { &render_shadow, &lowreso_shadow, &rflags };

static void *op_new(uint32_t n) { return malloc(n); }
static void op_delete(void *p) { free(p); }
static void *al_malloc(uint32_t n, uint32_t align) { return _aligned_malloc(n, align); }
static void al_free(void *p) { _aligned_free(p); }
gres_calls g_gres_calls = { al_malloc, al_free, op_delete, op_delete, op_delete, op_new, CreateCompatibleDC, coct_free, coct_load };

#endif
/* ================================================================ the collision part's file */
static void *col_new(uint32_t n) { return malloc(n); }
static void col_delete(void *p) { free(p); }
static void *col_unpack(void *u, const char *n) { return unpack_load((unpack_buf *)u, n); }
gres_col_calls g_gres_col_calls = { coct_tree_free, col_delete, col_new, col_new, coct_load, col_unpack, col_parse, col_parse };

/* FUN_004e8cd0 */
coct_tree *coct_tree_init(coct_tree *t) { t->root = NULL; return t; }

/* FUN_004eb110 / YSF_005262d0: the old triangles (delete[]) and tree (0x4e9560 + operator delete) dropped; the owner kept; the header —
 * "YCO\0" (0x80FF0001) version 1 (0x80FF0003); the triangles new[]'d and copied; the tree operator new'd (0x18: no NULL
 * test past the init) with the header's [4] [5] [6] [3] at +4 / +8 / +0xC / +0x10; its root operator new'd (0x48) zeroed
 * (NULL: no memset) and loaded (0x4eaef0) — its EAX */
int32_t col_parse(cpart *p, const uint8_t *src, void *owner)
{
    const gres_col_calls *C = &g_gres_col_calls;
    if (p->tris) {
        g_sys.delete_arr(p->tris);
        p->tris = NULL;
    }
    coct_tree *old = p->tree;
    if (old) {
        C->cp_tree_free(old);
        C->cp_delete(old);
        p->tree = NULL;
    }
    p->owner = owner;
    uint32_t h[7];
    memcpy(h, src, sizeof h);
    src += 28;
    if (h[0] != 0x4f4359u) return (int32_t)0x80ff0001u;
    if (h[1] != 1) return (int32_t)0x80ff0003u;
    p->n = h[2];
    p->tris = g_sys.new_arr(96u * h[2]);
    memcpy(p->tris, src, 96u * p->n);
    src += 96u * p->n;
    coct_tree *t = C->cp_tree_new(0x18);
    if (t) t = coct_tree_init(t);
    p->tree = t;
    memcpy((uint8_t *)t + 0x10, &h[3], 4);
    memcpy((uint8_t *)t + 4, &h[4], 12);
    coct_node *root = C->cp_root_new(0x48);
    if (root) memset(root, 0, 0x48);
    p->tree->root = root;
    return C->cp_load(p->tree->root, &src, p->tris);
}

#ifdef DE_GAME_YSF
#define FILE_FREE(u) scratch_give((u)->data)                                   /* 0x401d60, inlined */
#else
#define FILE_FREE(u) scene_file_free(u)
#endif

/* FUN_004eb2c0 / YSF_00526470: by the extension (_mbsrchr '.'; _stricmp ".z") — a .z: the archives' entry unpacked (absent: 0x80FF0009)
 * and parsed (EAX unread), the handle released; else the file opened (SEQUENTIAL_SCAN; its error returned), read whole into
 * a new[] block, closed, parsed, the block deleted; 0 */
int32_t col_load(cpart *p, const char *path, void *owner)
{
    const gres_col_calls *C = &g_gres_col_calls;
    const char *dot = (const char *)mbcs_rchr((const unsigned char *)path, '.');
    if (dot && !crt_stricmp(dot, ".z")) {
        unpack_buf u = { 0, 0 };
        const uint8_t *d = C->cl_unpack(&u, path);
        if (!d) {
            FILE_FREE(&u);
            return (int32_t)0x80ff0009u;
        }
        C->cl_parse_z(p, d, owner);
        FILE_FREE(&u);
        return 0;
    }
    gfile f;
    file_ctor(&f);
    const int32_t r = file_open_read(&f, path, FILE_FLAG_SEQUENTIAL_SCAN);
    if (r < 0) {
        file_dtor(&f);
        return r;
    }
    const uint32_t n = file_size(&f);
    uint8_t *b = g_sys.new_arr(n);
    file_read(&f, b, n, NULL);
    file_close(&f);
    C->cl_parse(p, b, owner);
    if (b) g_sys.delete_arr(b);
    file_dtor(&f);
    return 0;
}
