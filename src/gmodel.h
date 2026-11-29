/* gmodel.h — the model loader (.ymo, "YMO\0" version 9) and the DDS decoder of the texture cache.
 *
 * The model: the resource cache's model kind (kind 1) makes an entry's object with 0x4e7ff0 — a 0x1F0-byte context
 * (rmesh.h rmesh_ctx, 16-aligned) loaded by 0x4e7cd0 from "<name>.z" when the archive has it (unpacked, 0x4c1f00), else
 * from <name> through the File class; 0x4e7910 parses the image: a 0x170-byte header copied whole into the context
 * (+0x40), then the motions (64 bytes each), the materials (0x184), the nodes (240 in the file → 0x170, 16-aligned),
 * the models (each a variable record: 0x4e6b60 — its submeshes, bone names, vertex / index buffers created in D3D),
 * the animation tracks (28 + keys: 0x4e7750), the attachment points (52: 0x4e6b00), with header flag bit 0 two floats
 * (the water shader's wave), then the nodes linked by name (child / next / parent nodes, their model). 0x4e7cd0 then
 * loads the materials' three textures each (0x4e6400: the cache's texture kind, the model's directory prepended).
 * 0x4e75b0 frees it all (0x4e7fc0 for the cache). 0x4e7f80 = the cache's model lookup (load on a miss).
 *
 * The DDS decoder (0x4f2350 load from the archive → 0x4f18e0 parse → 0x4f1bd0 the D3D texture, converting
 * R8G8B8 / A8R8G8B8 sources to what the device takes; 0x4f1870 frees the levels): the texture cache's (0x4de6e0).
 *
 * Retail layouts below; the D3D / D3DX calls direct (the port links them); the File class, the unpacked-entry helpers
 * (their scratch block is port state: LESSON demo review), the CRT's aligned allocator and the two element destructors
 * stay retail: one pointer per call site in g_mdl_calls. The resource cache (0x4dbxxx..0x4de6e0) is another draft's:
 * extern prototypes marked "rc draft". */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "rmesh.h"
#include "ranim.h"
#include "ranimstep.h"
#include "unpack.h"

/* ---------- the model context ---------- */

typedef struct mdl_vbuf {                 /* 32 bytes: a model's vertex stream (model +0x64 [+0x44]; rmesh.h rstream) */
    IDirect3DVertexBuffer9 *vb;           /* +0x00 (the file's dword until CreateVertexBuffer writes it; 0 count: kept) */
    uint32_t count;                       /* +0x04 vertices (0: no buffer) */
    uint32_t fvf;                         /* +0x08 */
    uint32_t stride;                      /* +0x0C */
    uint32_t unk_10;
    uint8_t *sys;                         /* +0x14 a system-memory copy (context flag 2) */
    uint32_t unk_18[2];
} mdl_vbuf;

typedef struct mdl_ibuf {                 /* 32 bytes: a model's index buffer (model +0x68 [+0x48]; rmesh.h rindices) */
    IDirect3DIndexBuffer9 *ib;            /* +0x00 */
    uint32_t count;                       /* +0x04 indices (0: no buffer) */
    uint32_t format;                      /* +0x08 D3DFORMAT (D3DFMT_INDEX16 = 101) */
    uint32_t stride;                      /* +0x0C bytes an index */
    uint32_t unk_10;
    uint16_t *sys;                        /* +0x14 a system-memory copy (context flag 4; rindices.tris) */
    float (*centroids)[3];                /* +0x18 per triangle (context flag 8, with the same-numbered stream's copy) */
    uint32_t unk_1c;
} mdl_ibuf;

typedef struct mdl_model {                /* 0x80 bytes: a model (context +0x1B8 [+0x5C]; rmesh.h rmodel's first 0x70) */
    float bound[10];                      /* +0x00 from the file (rmodel: centre, radius, …) */
    uint8_t unk_28[0x18];                 /* +0x28 not read (zeroed by the element constructor 0x4e68c0) */
    uint32_t nsub;                        /* +0x40 */
    uint32_t nvb;                         /* +0x44 */
    uint32_t nib;                         /* +0x48 */
    uint32_t nbones;                      /* +0x4C bone slots a submesh (its +0x14 array) */
    uint32_t vs_base;                     /* +0x50 */
    int32_t nbone_names;                  /* +0x54 (rmodel.skinned: non-zero → kind 106) */
    uint32_t kind;                        /* +0x58 106 skinned; else by stream 0's FVF: 0x42 → 1, 0x142 → 17, 0x152 → 73,
                                           * 0x1C2 → 3, 0x1D2 → 26 (other / no stream: 0) */
    float alpha;                          /* +0x5C 1.0 */
    rsubmesh *subs;                       /* +0x60 [nsub] 32 bytes each */
    mdl_vbuf *vbs;                        /* +0x64 [nvb] */
    mdl_ibuf *ibs;                        /* +0x68 [nib] */
    rnode **bone_nodes;                   /* +0x6C [nbone_names] the nodes named (0: none) */
    uint32_t unk_70;
    char name[8];                         /* +0x74 (0x4e6760 matches it) */
    char (*bone_names)[8];                /* +0x7C [nbone_names] */
} mdl_model;

typedef struct mdl_ctx {                  /* 0x1F0 bytes (rmesh.h rmesh_ctx) */
    D3DMATRIX world;                      /* +0x000 */
    /* +0x040 the file's header, copied whole (0x170 bytes) */
    uint32_t magic;                       /* +0x040 0x004F4D59 "YMO\0" (else 0x80FF0001) */
    uint32_t version;                     /* +0x044 9 (else 0x80FF0003) */
    uint32_t hdr_08[3];                   /* +0x048 */
    uint32_t nmat;                        /* +0x054 (0x4e7cd0 / 0x4e75b0 / 0x4e6870 count it signed) */
    uint32_t nseqs;                       /* +0x058 */
    uint32_t nmodels;                     /* +0x05C */
    uint32_t nnodes;                      /* +0x060 */
    uint32_t ntracks;                     /* +0x064 */
    uint32_t hdr_28;                      /* +0x068 */
    uint32_t npts;                        /* +0x06C */
    uint32_t hdr_30[2];                   /* +0x070 */
    uint32_t hdr_flags;                   /* +0x078 bit 0: the wave pair follows the points */
    uint8_t hdr_3c[0x134];                /* +0x07C (lead, unverified: three 80-byte collision names at file +0x78) */
    ranim_seq *seqs;                      /* +0x1B0 [nseqs] */
    rmaterial *mats;                      /* +0x1B4 [nmat] */
    mdl_model *models;                    /* +0x1B8 [nmodels] (an eh-vector block: its count at [-1]) */
    rnode *nodes;                         /* +0x1BC [nnodes] (16-aligned) */
    ranim_track *tracks;                  /* +0x1C0 [ntracks] (an eh-vector block) */
    ranim_pt *pts;                        /* +0x1C4 [npts] */
    uint32_t flags;                       /* +0x1C8 the load's: 1 write-only buffers, 2 keep the vertices, 4 keep the
                                           * indices, 8 the triangles' centroids */
    int32_t life;                         /* +0x1CC the cache entry's +9 (its textures' lifetime class) */
    float alpha;                          /* +0x1D0 */
    uint8_t unk_1d4[8];                   /* +0x1D4 rmesh_ctx morph, c2_set */
    float wave_a, wave_b;                 /* +0x1DC / +0x1E0 */
    uint8_t unk_1e4[0xc];
} mdl_ctx;

typedef struct mdl_rc_entry {             /* a resource-cache entry as these read it (rc draft owns the layout) */
    uint32_t unk_0;
    void *data;                           /* +0x04 the object (here: the mdl_ctx) */
    uint8_t kind;                         /* +0x08 0 texture, 1 model */
    uint8_t life;                         /* +0x09 lifetime class (2: kept at refcount 0) */
    uint8_t unk_a[2];
    int32_t refs;                         /* +0x0C */
    char name[1];                         /* +0x10 */
} mdl_rc_entry;

typedef struct mdl_file {                 /* retail's File object (20 bytes, on the stack of 0x4e7cd0) */
    const void *vt;                       /* .rdata 0x52bdc0 */
    void *handle;                         /* −1 */
    uint32_t unk[3];
} mdl_file;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(mdl_vbuf) == 32 && __builtin_offsetof(mdl_vbuf, sys) == 0x14, "mdl_vbuf");
_Static_assert(sizeof(mdl_ibuf) == 32 && __builtin_offsetof(mdl_ibuf, centroids) == 0x18, "mdl_ibuf");
_Static_assert(sizeof(mdl_model) == 0x80 && __builtin_offsetof(mdl_model, nsub) == 0x40 &&
               __builtin_offsetof(mdl_model, kind) == 0x58 && __builtin_offsetof(mdl_model, subs) == 0x60 &&
               __builtin_offsetof(mdl_model, bone_nodes) == 0x6c && __builtin_offsetof(mdl_model, name) == 0x74 &&
               __builtin_offsetof(mdl_model, bone_names) == 0x7c, "mdl_model");
_Static_assert(__builtin_offsetof(mdl_model, nbones) == __builtin_offsetof(rmodel, nbones) &&
               __builtin_offsetof(mdl_model, kind) == __builtin_offsetof(rmodel, kind) &&
               __builtin_offsetof(mdl_model, vbs) == __builtin_offsetof(rmodel, streams), "mdl_model vs rmodel");
_Static_assert(sizeof(mdl_ctx) == 0x1f0 && __builtin_offsetof(mdl_ctx, nmat) == 0x54 &&
               __builtin_offsetof(mdl_ctx, nmodels) == 0x5c && __builtin_offsetof(mdl_ctx, npts) == 0x6c &&
               __builtin_offsetof(mdl_ctx, hdr_flags) == 0x78 && __builtin_offsetof(mdl_ctx, seqs) == 0x1b0 &&
               __builtin_offsetof(mdl_ctx, models) == 0x1b8 && __builtin_offsetof(mdl_ctx, flags) == 0x1c8 &&
               __builtin_offsetof(mdl_ctx, alpha) == 0x1d0 && __builtin_offsetof(mdl_ctx, wave_a) == 0x1dc, "mdl_ctx");
_Static_assert(__builtin_offsetof(mdl_ctx, mats) == __builtin_offsetof(rmesh_ctx, materials) &&
               __builtin_offsetof(mdl_ctx, nodes) == __builtin_offsetof(rmesh_ctx, root) &&
               __builtin_offsetof(mdl_ctx, tracks) == __builtin_offsetof(rmesh_ctx, tracks) &&
               __builtin_offsetof(mdl_ctx, wave_b) == __builtin_offsetof(rmesh_ctx, wave_b), "mdl_ctx vs rmesh_ctx");
_Static_assert(__builtin_offsetof(mdl_rc_entry, refs) == 0xc && __builtin_offsetof(mdl_rc_entry, name) == 0x10, "rc entry");
#endif

/* ---------- the DDS decoder ---------- */

typedef struct mdl_dds_level {            /* 16 bytes */
    uint8_t *data;                        /* +0x0 new[] */
    uint32_t size;                        /* +0x4 RGB: the row pitch ((max(w,1) · bpp/8 + 3) & ~3); DXT: the level's bytes */
    int32_t width;                        /* +0x8 header width >> level */
    int32_t height;                       /* +0xC header height >> level */
} mdl_dds_level;

typedef struct mdl_dds {                  /* 0x88 bytes: the texture cache's DDS image */
    uint32_t hdr[31];                     /* +0x00 DDSURFACEDESC2 (the file's +4, 0x7C bytes): [0] size 124, [1] flags
                                           * (& 0x1007 required), [2] height, [3] width, [6] mip count, [18] pf size 32,
                                           * [19] pf flags (& 0x44: 0x40 RGB, 4 FourCC), [20] FourCC, [21] bit count,
                                           * [22..25] R / G / B / A masks */
    uint32_t format;                      /* +0x7C D3DFORMAT: 20 R8G8B8, 21 A8R8G8B8, 23 R5G6B5, 25 A1R5G5B5, 26 A4R4G4B4,
                                           * 'DXT1' / 'DXT3' (never cleared by the parse: 0 from the object's zeroing) */
    uint32_t nlevels;                     /* +0x80 the mip count (0 → 1) */
    mdl_dds_level *levels;                /* +0x84 [nlevels] */
} mdl_dds;

typedef struct mdl_image_info {           /* 0x1C bytes: D3DXIMAGE_INFO's layout (0x4de640 copies it out) */
    uint32_t width, height, depth;        /* depth 1 */
    uint32_t mips;                        /* the header's mip count as stored (0 stays 0) */
    uint32_t format;                      /* the image's (not the texture's) */
    uint32_t rtype;                       /* 3 D3DRTYPE_TEXTURE */
    uint32_t file_format;                 /* 4 D3DXIFF_DDS */
} mdl_image_info;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(mdl_dds) == 0x88 && __builtin_offsetof(mdl_dds, format) == 0x7c, "mdl_dds");
_Static_assert(sizeof(mdl_image_info) == 0x1c, "mdl_image_info");
#endif

/* ---------- retail globals and call sites ---------- */

typedef struct mdl_refs {                 /* retail addresses in the comments (g_rd 0x5da308 and g_nnk 0x5db118: theirs) */
    const void *file_vt;                  /* .rdata 0x52bdc0 the File class's vtable */
} mdl_refs;
extern mdl_refs g_mdl;

typedef struct mdl_calls {                /* the unported callees, one per retail call site (rhost: retail call gates) */
    void *(*ctx_alloc)(uint32_t n, uint32_t align);   /* 0x4e803e → 0x4fad47 (cdecl: _aligned_malloc (0x1F0, 16));
                                           * depth 0x134 */
    void (*ctx_free_fail)(void *p);       /* 0x4e80d8 → 0x4fad2d (cdecl _aligned_free); depth 0x130 */
    void (*ctx_free_unwind)(void *p);     /* 0x4e7f50 (a jmp to 0x4fad2d: the aligned new's unwind funclet in 0x4e7ff0) */
    void (*ctx_free_entry)(void *p);      /* 0x4e7fd3 → 0x4fad2d (cdecl); depth 0xc */
    void *(*nodes_alloc)(uint32_t n, uint32_t align); /* 0x4e7a2b → 0x4fad47 (0x170 · nnodes, 16); depth 0x28 */
    void (*nodes_free)(void *p);          /* 0x4e760a → 0x4fad2d (cdecl; NULL too); depth 0x1c */
    void *(*mkeys_alloc)(uint32_t n, uint32_t align); /* 0x4e77bb → 0x4fad47 (80 · nmat keys, mul-saturated; 16);
                                           * depth 0x18 */
    void (*model_dtor)(mdl_model *m, uint32_t n);   /* the whole array (n elements) */     /* 0x4e75ef → 0x4fb2c2 (the CRT's eh vector destructor iterator, stdcall; depth
                                           * 0x28) calling 0x4e68e0 → 0x4e62a0 (thiscall: the model's buffers released,
                                           * arrays freed) per element, last first */
    void (*track_dtor)(ranim_track *t, uint32_t n);   /* 0x4e7631 → 0x4fb2c2 (depth 0x28) calling 0x4e6170 (thiscall: the keys freed)
                                           * per element, last first */
    void *(*unpack)(unpack_buf *u, const char *name);  /* 0x4e7d4f → 0x4c1f00 (thiscall: the .z entry unpacked into the
                                           * scratch block; NULL: absent); depth 0x14c */
    void (*unpack_free_fail)(unpack_buf *u);   /* 0x4e7d67 → 0x4c1de0 (thiscall: the scratch block given back); 0x148 */
    void (*unpack_free)(unpack_buf *u);   /* 0x4e7d96 → 0x4c1de0; depth 0x148 */
    void (*unpack_free2)(unpack_buf *u);  /* 0x4e7daa → 0x4c1de0 (the handle's destructor: again); depth 0x148 */
    int32_t (*file_open)(mdl_file *f, const char *name, uint32_t flags);   /* 0x4e7de5 → 0x4c18f0 (thiscall, retn 8;
                                           * (name, FILE_FLAG_SEQUENTIAL_SCAN 0x8000000)); depth 0x150 */
    void (*file_dtor_fail)(mdl_file *f);  /* 0x4e7dff → 0x4c1da0 (thiscall); depth 0x148 */
    uint32_t (*file_size)(mdl_file *f);   /* 0x4e7e0b → 0x4c1cc0 (thiscall); depth 0x148 */
    int32_t (*file_read)(mdl_file *f, void *buf, uint32_t n, uint32_t *got);   /* 0x4e7e25 → 0x4c1aa0 (thiscall, retn
                                           * 0xc; got NULL; result unread); depth 0x154 */
    void (*file_close)(mdl_file *f);      /* 0x4e7e2e → 0x4c19b0 (thiscall); depth 0x148 */
    void (*file_dtor)(mdl_file *f);       /* 0x4e7e6b → 0x4c1da0 (thiscall); depth 0x148 */
} mdl_calls;
extern mdl_calls g_mdl_calls;
typedef struct mdl_dtor_calls {           /* the element destructors' CRT callee (rhost: the CRT's port) */
    void (*aligned_free)(void *p);        /* 0x4e61ca → 0x4fad2d _aligned_free (cdecl) */
} mdl_dtor_calls;
extern mdl_dtor_calls g_mdl_dtor_calls;
void mdl_model_dtor(mdl_model *m);        /* FUN_004e62a0 (thiscall; via 0x4e68e0's jmp) */
void mdl_track_dtor(ranim_track *t);      /* FUN_004e6170 (thiscall) */

/* the resource cache (gcache.h): rc_load 0x4dccd0, rc_res 0x4dc0c0, rc_release 0x4dc450, rc_tex_load 0x4de640 */
#include "gcache.h"

/* ---------- the functions ---------- */

int32_t mdl_mat_textures(mdl_ctx *c, rmaterial *m, const char *dir);                  /* FUN_004e6400 (thiscall, retn 8) */
int32_t mdl_read_node(const uint8_t **p, rnode *n);                                    /* FUN_004e6520 (stdcall, retn 8) */
mdl_model *mdl_model_by_name(const mdl_ctx *c, const char *name);                      /* FUN_004e6760 (thiscall, retn 4) */
void mdl_mats_flag(mdl_ctx *c);                                                        /* FUN_004e6870 (thiscall) */
void mdl_node_init(rnode *n);                                                          /* FUN_004e68f0 (thiscall) */
int32_t mdl_read_point(mdl_ctx *c, const uint8_t **p, ranim_pt *pt);                   /* FUN_004e6b00 (thiscall, retn 8) */
int32_t mdl_read_model(mdl_ctx *c, const uint8_t **p, mdl_model *m, const uint8_t **unused);   /* FUN_004e6b60 (thiscall,
                                                                                        * retn 0xc) */
mdl_ctx *mdl_ctx_init(mdl_ctx *c);                                                     /* FUN_004e7590 (thiscall) */
mdl_ctx *mdl_ctx_free(mdl_ctx *c);                                                     /* FUN_004e75b0 (thiscall) */
mdl_ctx *mdl_ctx_free_fwd(mdl_ctx *c);                                                 /* FUN_004e7900 (a jmp to 0x4e75b0) */
int32_t mdl_read_track(mdl_ctx *c, const uint8_t **p, ranim_track *t);                 /* FUN_004e7750 (thiscall, retn 8) */
int32_t mdl_parse(mdl_ctx *c, const uint8_t *data, int32_t life, uint32_t flags);      /* FUN_004e7910 (thiscall, retn 0xc) */
int32_t mdl_load_file(mdl_ctx *c, const char *name, int32_t life, uint32_t flags);     /* FUN_004e7cd0 (thiscall, retn 0xc) */
void mdl_aligned_delete(void *p);                                                      /* FUN_004e7f50 (cdecl) */
mdl_ctx *mdl_get(const char *name, int32_t flags, int32_t life);                       /* FUN_004e7f80 (cdecl) */
void mdl_entry_free(mdl_rc_entry *e);                                                  /* FUN_004e7fc0 (thiscall) */
int32_t mdl_entry_load(mdl_rc_entry *e, const uint32_t *flags);                        /* FUN_004e7ff0 (thiscall, retn 4) */

void mdl_dds_free(mdl_dds *d);                                                         /* FUN_004f1870 (thiscall) */
int32_t mdl_dds_parse(mdl_dds *d, const uint8_t *src);                                 /* FUN_004f18e0 (thiscall, retn 4) */
HRESULT mdl_dds_texture(mdl_dds *d, IDirect3DTexture9 **out, mdl_image_info *info, int32_t one_level, D3DPOOL pool,
                        D3DFORMAT fallback);                                           /* FUN_004f1bd0 (thiscall, retn 0x14) */
int32_t mdl_dds_load(mdl_dds *d, const char *name);                                    /* FUN_004f2350 (thiscall, retn 4) */
