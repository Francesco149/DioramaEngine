/* gres.h — small resource set-ups / releases the ported objects still reached through retail call gates:
 *   the animation controller's set-up from a model context (0x4e8b10) and its reset (0x4e85a0) — ranimstep.h ranim_ctl;
 *   the mirror's render target (0x4b9e00: a format probe through IDirect3D9::CheckDeviceFormat (0x4b9d00), a one-level
 *   render-target texture, its surface 0, an ortho projection) and its release (0x4b9cc0) — gxx.h gxx_mirror;
 *   a ribbon's buffers (0x4bafc0) and their fixed strip layout (0x4bae50) — rfx.h rfx_ribbon;
 *   a collision part's release (0x4ead20), its tree's (0x4e9560), the recursive octree node free (0x4e8c60) and load
 *   (0x4eaef0);
 *   a text object's texture / DC (0x4df590) and its clear (0x4df2a0) — rtext.h rtext.
 * new[] / delete[] through g_sys.new_arr / delete_arr (rhost: retail's CRT); the CRT's aligned allocator, scalar
 * operator new / delete and the GDI import one pointer per retail call site (gres_calls); D3D9 COM calls direct (the
 * device / IDirect3D9 are rhost's proxies); D3DXMatrixOrthoLH direct (d3dx9_43, the system DLL retail imports).
 * Depths: bytes pushed since the function's entry at the call (spdelta.py), the call's own return address not counted. */
#pragma once
#include <stdint.h>
#include <windows.h>
#include <d3d9.h>
#include "gxx.h"
#include "ranimstep.h"
#include "rfx.h"
#include "rtext.h"

/* ---------- the collision part (retail layouts) ---------- */

typedef struct coct_node {                /* 0x48 bytes: an octree node (0x4eaef0 reads it whole from the file) */
    uint8_t unk_00[0x18];
    uint32_t n;                           /* +0x18 its triangles */
    uint8_t **tris;                       /* +0x1C [n] new[]: the file's indices, made pointers into the part's triangle
                                           * block (base + 96 · index) by the load */
    uint8_t unk_20[8];
    struct coct_node *kids[8];            /* +0x28 operator new'd (0x48); in the file: non-zero = present */
} coct_node;

typedef struct coct_tree {                /* 0x18 bytes (operator new'd by 0x4eb110, built by 0x4e8cd0) */
    coct_node *root;                      /* +0x00 operator new'd (0x48) */
    uint8_t unk_04[0x14];                 /* +0x04..+0x13 the file header's [4] / [5] / [6] / [3] */
} coct_tree;

typedef struct cpart {                    /* a collision part (GoMesh +0x410 / +0x424 / +0x438; loaded by 0x4eb110) */
    uint32_t n;                           /* +0x00 triangles */
    uint8_t *tris;                        /* +0x04 [n] 96 bytes each, new[] */
    coct_tree *tree;                      /* +0x08 operator new'd */
    void *owner;                          /* +0x0C 0x4eb110's second argument */
} cpart;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(coct_node) == 0x48 && __builtin_offsetof(coct_node, n) == 0x18 &&
               __builtin_offsetof(coct_node, kids) == 0x28, "coct_node");
_Static_assert(sizeof(coct_tree) == 0x18, "coct_tree");
_Static_assert(sizeof(cpart) == 0x10 && __builtin_offsetof(cpart, tree) == 8, "cpart");
#endif

/* ---------- retail globals and call sites ---------- */

typedef struct gres_refs {                /* retail addresses in the comments; port defaults: their initial values */
    const uint8_t *render_shadow;         /* 0x5676b0 [renderer] RenderShadow (0x407c70; .data 1): 0 = no mirror target */
    const uint8_t *lowreso_shadow;        /* 0x5676af [renderer] LowResoShadow (0x407c70; .data 0): the target halved */
    uint32_t *rflags;                     /* 0x5e6188 renderer flags (0x4da100: 0x20449); bit 0x4000 = the mirror's target
                                           * has alpha (0x4b9e00) */
#ifdef DE_GAME_YSF
    uint32_t *rflags2;                    /* 0x605a80 */
#endif
} gres_refs;
extern gres_refs g_gres;

typedef struct gres_calls {               /* the unported callees / imports, one per retail call site */
    /* 0x4e8b10 (ebx esi edi: 0xc) */
    void *(*snap_alloc)(uint32_t n, uint32_t align);   /* 0x4e8b60 → 0x4fad47 (cdecl _aligned_malloc: (0xD0 · nnodes,
                                           * mul-saturated; 16)); depth 0x14 */
    /* 0x4e85a0 (esi: 0x4) */
    void (*snap_free)(void *p);           /* 0x4e85c2 → 0x4fad2d (cdecl _aligned_free: +0x54); depth 0x8 */
    /* 0x4ead20 (esi edi: 0x8) */
    void (*tree_delete)(void *p);         /* 0x4ead4a → 0x4f5f4d (cdecl operator delete: +8, the tree); depth 0xc */
    /* 0x4e9560 (esi edi: 0x8) */
    void (*root_delete)(void *p);         /* 0x4e9572 → 0x4f5f4d (cdecl operator delete: the root node); depth 0xc */
    /* 0x4e8c60 (ebx esi edi: 0xc; recursive — the depth is per level, from that level's entry) */
    void (*kid_delete)(void *p);          /* 0x4e8c92 → 0x4f5f4d (cdecl operator delete: a child node); depth 0x10 */
    /* 0x4eaef0 (ebx ebp esi edi: 0x10; recursive) */
    void *(*node_new)(uint32_t n);        /* 0x4eaf7c → 0x4f87fa (cdecl operator new (0x48)); depth 0x14 */
    /* 0x4df590 (ebp esi edi: 0xc) */
    HDC (WINAPI *CreateCompatibleDC)(HDC dc);   /* 0x4df65f → import [0x52b044] (stdcall, (NULL)); depth 0x34 */
    /* the recursions (rhost: each level's own context) */
    void (*free_rec)(struct coct_node *n);     /* 0x4e8c8c → 0x4e8c60 (depth 0xc; default coct_free) */
    int32_t (*load_rec)(struct coct_node *n, const uint8_t **src, uint8_t *tris);   /* 0x4eafa2 → 0x4eaef0 (depth 0x18;
                                           * default coct_load) */
} gres_calls;
extern gres_calls g_gres_calls;

/* ---------- the functions ---------- */

void anim_ctl_init(ranim_ctl *c, rmesh_ctx *ctx, uint32_t flags);        /* FUN_004e8b10 (thiscall, retn 8; EAX junk) */
void anim_ctl_reset(ranim_ctl *c);                                      /* FUN_004e85a0 (thiscall; EAX c) */

int32_t mirror_fmt_ok(D3DFORMAT fmt);                                    /* FUN_004b9d00 (cdecl) */
int32_t mirror_target(gxx_mirror *m, int32_t w, int32_t h, float vw, float vh, float zn, float zf);   /* FUN_004b9e00
                                                                         * (thiscall, retn 18h) */
void mirror_release(gxx_mirror *m);                                     /* FUN_004b9cc0 (thiscall; EAX junk) */

void ribbon_mesh(rvert24 *v, uint16_t *idx, uint32_t n, uint32_t color);   /* FUN_004bae50 (cdecl; EAX junk) */
void ribbon_init(rfx_ribbon *e, uint32_t n, uint32_t tex, int32_t c);   /* FUN_004bafc0 (thiscall, retn 0Ch; EAX junk) */

void coct_free(coct_node *n);                                           /* FUN_004e8c60 (thiscall) */
void coct_tree_free(coct_tree *t);                                      /* FUN_004e9560 (thiscall) */
void cpart_free(cpart *p);                                              /* FUN_004ead20 (thiscall) */
/* the collision part's file (.YCO: "YCO\0", version 1, the triangle count, 4 header dwords for the tree; the triangles
 * 96 bytes each; the octree) */
typedef struct gres_col_calls {           /* one per retail call site (rhost: gates; frames in the comments) */
    /* 0x4eb110 (thiscall, retn 8; sub esp 1Ch, SEH, 3 pushes) */
    void (*cp_tree_free)(coct_tree *t);   /* 0x4eb158 → 0x4e9560 (coct_tree_free; depth 0x38) */
    void (*cp_delete)(void *p);           /* 0x4eb15e → 0x4f5f4d operator delete (the tree; 0x3c) */
    void *(*cp_tree_new)(uint32_t n);     /* 0x4eb215 → 0x4f87fa operator new (0x18; 0x4c) */
    void *(*cp_root_new)(uint32_t n);     /* 0x4eb266 → 0x4f87fa (0x48; 0x3c) */
    int32_t (*cp_load)(coct_node *n, const uint8_t **src, uint8_t *tris);   /* 0x4eb298 → 0x4eaef0 (coct_load; 0x40) */
    /* 0x4eb2c0 (thiscall, retn 8; sub esp 24h, SEH, 3 pushes) */
    void *(*cl_unpack)(void *u, const char *name);   /* 0x4eb321 → 0x4c1f00 (thiscall on the {data, size} handle; 0x40) */
    int32_t (*cl_parse_z)(cpart *p, const uint8_t *src, void *owner);   /* 0x4eb34d → 0x4eb110 (col_parse; 0x44) */
    int32_t (*cl_parse)(cpart *p, const uint8_t *src, void *owner);     /* 0x4eb3e0 → 0x4eb110 (0x44) */
} gres_col_calls;
extern gres_col_calls g_gres_col_calls;
coct_tree *coct_tree_init(coct_tree *t);                                /* FUN_004e8cd0 (thiscall): the root 0 */
int32_t col_parse(cpart *p, const uint8_t *src, void *owner);           /* FUN_004eb110 (thiscall, retn 8): 0, 0x80FF0001
                                                                         * (not "YCO"), 0x80FF0003 (version), or the tree's */
int32_t col_load(cpart *p, const char *path, void *owner);              /* FUN_004eb2c0 (thiscall, retn 8): a .z entry of the
                                                                         * archives or a plain file; 0 / 0x80FF0009 / the open's */
int32_t coct_load(coct_node *n, const uint8_t **src, uint8_t *tris);    /* FUN_004eaef0 (thiscall, retn 8; EAX 0) */

int32_t rt_tex_clear(rtext *t);                                         /* FUN_004df2a0 (thiscall) */
int32_t rt_setup(rtext *t, HFONT font, uint32_t w, uint32_t h, uint8_t scaled);   /* FUN_004df590 (thiscall, retn 10h) */
