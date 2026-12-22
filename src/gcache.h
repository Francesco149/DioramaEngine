/* gcache.h — the resource cache (retail `lowlv\d3d` resource lists): textures (list 0) and models (list 1) loaded once by
 * name and shared by reference count. The load by name 0x4dccd0, the release 0x4dc450, the id allocator 0x4dbef0, the lookup
 * by id 0x4dc000 / 0x4dc0c0, the texture load 0x4de640 and its loader 0x4de6e0, the texture's release 0x4de620, and the
 * cache's std::vector machinery (VC9, _SECURE_SCL): push_back 0x4dcb70, insert 0x4dc9f0, _Insert_n 0x4dc5b0, erase 0x4dc0f0,
 * the length error 0x4dc530, and the element helpers 0x4db310..0x4dbcb0 (plain C over the record).
 *
 * THE CACHE (retail globals):
 *   0x5e64c8  rc_list *lists — a heap array of 2 vectors made by 0x4dcc20 (operator new[] 0x34: the count 2 at −4, then
 *             2 × 24; each vector's aux allocated (0x4dcb10) and reserved to the caller's capacity (0x4dc8d0)); freed by
 *             0x4dc880 (0x4dc160 empties list 1 then 0; `eh vector destructor iterator` with 0x4dbba0; delete[]; 0).
 *             list 0 = textures (IDirect3DTexture9), list 1 = models (0x4e7ff0's object). Index = rc_rec.type.
 *   0x5e64c0  uint32_t seq[2] — each list's id sequence (0..0xFFFFFF, wraps to 0).
 *   0x5e64cc  int32_t hr — the last load's HRESULT (0x4dccd0 writes it; ten game functions read it after 0x4de640).
 *   An id = ((list | 0x40) << 24) + seq: bits 24..29 the list (0x4dc000 / 0x4db360 take `id >> 24 & 0x3F`), bit 30 set
 *   (never 0). 0x4dbef0 hands out the first free id from seq on (it bumps seq only past ids in use: the id just taken is
 *   seen as a collision by the next call, which then steps seq).
 * A list = MSVC 2008's std::vector<rc_rec> (24 bytes): +0 the aux (a 4-byte heap block holding a pointer back to the
 * vector: the checked iterators' container proxy), +4 / +8 the (empty) allocators, +0xC first, +0x10 last, +0x14 end.
 * Iterators are {aux, ptr} pairs. Records are kept in load order: push_back at the end (growth ×1.5: cap + cap / 2, at
 * least the new size, clamped by max_size 0x1E1E1E1), erase by shifting the tail down one record (std::copy).
 * The lookups are linear: by name (crt_stricmp, the list's records first to last; a hit adds a reference), by id, by the
 * resource pointer (the release).
 *
 * The _SECURE_SCL checks (iterator / range checks calling _invalid_parameter_noinfo 0x4fbf0e) never fire on a well-formed
 * vector and are not ported (REVIEW: a check that would fire in retail terminates the process).
 * Retail globals behind pointers (rc_refs); tools/rhost binds them. The vectors' blocks are retail's CRT heap (operator new
 * 0x4f87fa / delete 0x4f5f4d): reached through rc_calls. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include <d3dx9.h>

typedef struct rc_texinfo {               /* 28 bytes: a texture record's +0x60 (0x4de6e0 zeroes then fills it on success;
                                           * 0x4de640 copies it to its caller) */
    uint32_t width, height;               /* +0x00 level 0's D3DSURFACE_DESC Width / Height */
    uint32_t levels;                      /* +0x08 GetLevelCount */
    uint32_t usage;                       /* +0x0C desc.Usage */
    uint32_t format;                      /* +0x10 desc.Format (D3DFORMAT) */
    uint32_t pool;                        /* +0x14 desc.Pool */
    uint16_t img_w, img_h;                /* +0x18 the image file's size (D3DXIMAGE_INFO Width / Height, low words) */
} rc_texinfo;

typedef struct rc_rec {                   /* 136 bytes: a cached resource (built on 0x4dccd0's stack, copied whole) */
    uint32_t id;                          /* +0x00 ((list | 0x40) << 24) + seq (0x4dbef0) */
    void *res;                            /* +0x04 the resource: IDirect3DTexture9 * (type 0) / the model (type 1, an
                                           * _aligned_malloc'd object: 0x4e7fc0 releases it) */
    uint8_t type;                         /* +0x08 the list it lives in: 0 texture, 1 model (another: load fails E_FAIL) */
    uint8_t keep;                         /* +0x09 the load's mode (0x4de640's 4th argument): 2 = resident — the release
                                           * never frees it, only the purge 0x4dc250 does (refs ≤ 1) */
    uint8_t pad_0a[2];                    /* never written (quirk #15: stack garbage in retail; rhost zeroes it) */
    int32_t refs;                         /* +0x0C 1 at load (2 when keep == 2); +1 per hit by name; −1 per release */
    char name[80];                        /* +0x10 the name as loaded (zero-filled, then copied unbounded) */
    rc_texinfo info;                      /* +0x60 textures only (models: never written) */
    uint8_t unk_7c[12];                   /* +0x7C never written (quirk #15: rhost widens the name's memset to 0x78) */
} rc_rec;

typedef struct rc_aux {                   /* the vector's container proxy (operator new(4), 0x4dcb10) */
    struct rc_list *cont;
} rc_aux;

typedef struct rc_list {                  /* 24 bytes: std::vector<rc_rec> (VC9) */
    rc_aux *aux;                          /* +0x00 */
    uint32_t unk_04[2];                   /* +0x04 the allocators (empty; +8 is passed to the uninitialized copies) */
    rc_rec *first;                        /* +0x0C */
    rc_rec *last;                         /* +0x10 */
    rc_rec *end;                          /* +0x14 */
} rc_list;

typedef struct rc_iter {                  /* a checked iterator (8 bytes) */
    rc_aux *aux;
    rc_rec *ptr;
} rc_iter;

typedef struct rc_texparam {              /* 28 bytes: 0x4de640's local, the texture loader's parameters */
    uint32_t unk_00, unk_04;              /* +0x00 0 (unread by 0x4de6e0) */
    uint32_t mips;                        /* +0x08 MipLevels (the loader takes 1 when renderer.Mipmap is off) */
    uint32_t usage;                       /* +0x0C 0 (D3DX's Usage) */
    uint32_t format;                      /* +0x10 D3DFORMAT (D3DX gets 0 — D3DFMT_UNKNOWN — with tex32x) */
    uint32_t pool;                        /* +0x14 D3DPOOL */
    uint16_t unk_18, unk_1a;              /* +0x18 0 */
} rc_texparam;

#define RC_MAX_SIZE 0x1E1E1E1u            /* max_size: 0xFFFFFFFF / 136 */

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rc_rec) == 0x88 && __builtin_offsetof(rc_rec, refs) == 0xc && __builtin_offsetof(rc_rec, name) == 0x10 &&
               __builtin_offsetof(rc_rec, info) == 0x60 && __builtin_offsetof(rc_rec, unk_7c) == 0x7c, "rc_rec");
_Static_assert(sizeof(rc_texinfo) == 0x1c && __builtin_offsetof(rc_texinfo, img_w) == 0x18, "rc_texinfo");
_Static_assert(sizeof(rc_list) == 0x18 && __builtin_offsetof(rc_list, first) == 0xc, "rc_list");
_Static_assert(sizeof(rc_texparam) == 0x1c && __builtin_offsetof(rc_texparam, pool) == 0x14, "rc_texparam");
#endif

typedef struct rc_refs {                  /* retail addresses in the comments (also g_rd 0x5da308: cfg.mipmap 0x5da36c,
                                           * cfg.compressed_tex 0x5da361, cfg.lowreso_tex 0x5da362, tex32x 0x5da31c, dev
                                           * 0x5da320; g_nnk 0x5db118) */
    rc_list *const *lists;                /* 0x5e64c8 → [2] (0: the cache not made) */
    uint32_t *seq;                        /* 0x5e64c0 [2] */
    int32_t *hr;                          /* 0x5e64cc the last load's HRESULT */
} rc_refs;
extern rc_refs g_rc;

typedef struct rc_img rc_img;             /* 0x88 bytes: the image decoder's object (0x4f1870..0x4f2350; zeroed by its user) */
struct rc_img { uint32_t w[34]; };

#ifdef DE_GAME_YSF                        /* the callees are ports there: their own types */
typedef uint32_t rc_path_ret;
typedef struct unpack_buf rc_unpack_buf;
#else
typedef void rc_path_ret;
typedef void rc_unpack_buf;
#endif

typedef struct rc_calls {                 /* the unported callees, one per retail call site (rhost: retail call gates) */
    /* 0x4dccd0 */
    int32_t (*model_load)(rc_rec *r, const void *param);   /* 0x4dce4a → 0x4e7ff0 (thiscall ECX the record, retn 4: the
                                           * model loaded into +4; HRESULT; depth 0xac) */
    /* 0x4dc450 */
    void (*model_free)(rc_rec *r);        /* 0x4dc50a → 0x4e7fc0 (thiscall ECX the record: 0x4e7900 + _aligned_free of +4,
                                           * +4 = 0; depth 0x18) */
    /* 0x4dc5b0 / 0x4db510 */
    void (*too_long)(void);               /* 0x4dc644 → 0x4dc530 (fastcall, no return: throws std::length_error("vector<T> too
                                           * long"); depth 0xbc). REVIEW: 0x4dc530 is in this assignment but its body is a C++
                                           * throw (std::string 0x4099b0, logic_error 0x409b20, _CxxThrowException): kept retail.
                                           * Unreachable (a list is never 31.5M records) */
    void *(*op_new)(uint32_t n);          /* 0x4db524 → 0x4f87fa (cdecl operator new(136 × count); depth 0x10 in 0x4db510) */
    void (*op_delete)(void *p);           /* 0x4dc733 → 0x4f5f4d (cdecl operator delete: the old block; depth 0xc0) */
    /* 0x4de6e0 (depths: the call instruction's ESP below the return address) */
    rc_path_ret (*path_l_c)(char *buf, const char *fmt, const char *ext, const char *dir);   /* 0x4de79b → 0x4c3c90 (cdecl:
                                           * sprintf(buf, fmt) — the name used as the format — then `dir` inserted after the
                                           * last '\\' (ext: NULL, unread); (String, name, 0, "l\\_c_"); depth 0x314) */
    rc_path_ret (*path_l2)(char *buf, const char *fmt, const char *ext, const char *dir);    /* 0x4de7fd → 0x4c3c90 ("l\\") */
    rc_path_ret (*path_l)(char *buf, const char *fmt, const char *ext, const char *dir);     /* 0x4de88a → 0x4c3c90 ("l\\") */
    rc_path_ret (*path_h_c)(char *buf, const char *fmt, const char *ext, const char *dir);   /* 0x4de8fc → 0x4c3c90 ("h\\_c_") */
    rc_path_ret (*path_h2)(char *buf, const char *fmt, const char *ext, const char *dir);    /* 0x4de95e → 0x4c3c90 ("h\\") */
    rc_path_ret (*path_h)(char *buf, const char *fmt, const char *ext, const char *dir);     /* 0x4dea07 → 0x4c3c90 ("h\\") */
    unsigned char *(*mbsrchr)(const unsigned char *s, unsigned int c);   /* 0x4dead1 → 0x4f71f6 (cdecl _mbsrchr: the code
                                           * page's lead bytes; (String, '.'); depth 0x30c) */
    void *(*unpack)(rc_unpack_buf *u, const char *name);   /* 0x4deb13 → 0x4c1f00 (thiscall ECX the {data, size} handle, retn 4:
                                           * unpack_load — ported, but its scratch block is port state (demo-review LESSON);
                                           * depth 0x308) */
    void (*unpack_free0)(void *u);        /* 0x4deb33 → 0x4c1de0 (thiscall: the scratch block given back; the entry absent;
                                           * depth 0x304) */
    int32_t (*img_mem)(rc_img *d, const void *src);   /* 0x4deb74 → 0x4f18e0 (thiscall, retn 4: the decoder over an
                                           * unpacked image; HRESULT; depth 0x308) */
    int32_t (*img_tex_mem)(rc_img *d, IDirect3DTexture9 **out, D3DXIMAGE_INFO *info, int32_t one_level, uint32_t pool,
                           uint32_t format);   /* 0x4deb9d → 0x4f1bd0 (thiscall, retn 0x14: the decoded image's texture;
                                           * HRESULT; depth 0x318) */
    HRESULT (WINAPI *d3dx_mem)(IDirect3DDevice9 *dev, const void *data, UINT size, UINT w, UINT h, UINT mips, DWORD usage,
                               D3DFORMAT fmt, D3DPOOL pool, DWORD filter, DWORD mip_filter, D3DCOLOR key,
                               D3DXIMAGE_INFO *info, PALETTEENTRY *pal, IDirect3DTexture9 **out);
                                          /* 0x4debdf → import 0x52b414 D3DXCreateTextureFromFileInMemoryEx (stdcall; depth 0x340) */
    void (*img_free_mem)(rc_img *d);      /* 0x4debf2 → 0x4f1870 (thiscall: the decoder's items freed; depth 0x304) */
    void (*unpack_free)(void *u);         /* 0x4dec06 → 0x4c1de0 (depth 0x304) */
    int32_t (*img_file)(rc_img *d, const char *path);   /* 0x4dec4c → 0x4f2350 (thiscall, retn 4: the decoder over a
                                           * file; HRESULT; depth 0x308) */
    int32_t (*img_tex_file)(rc_img *d, IDirect3DTexture9 **out, D3DXIMAGE_INFO *info, int32_t one_level, uint32_t pool,
                            uint32_t format);   /* 0x4dec75 → 0x4f1bd0 (depth 0x318) */
    HRESULT (WINAPI *d3dx_file)(IDirect3DDevice9 *dev, const char *path, UINT w, UINT h, UINT mips, DWORD usage,
                                D3DFORMAT fmt, D3DPOOL pool, DWORD filter, DWORD mip_filter, D3DCOLOR key,
                                D3DXIMAGE_INFO *info, PALETTEENTRY *pal, IDirect3DTexture9 **out);
                                          /* 0x4decb6 → import 0x52b418 D3DXCreateTextureFromFileExA (stdcall; depth 0x33c) */
    void (*img_free_file)(rc_img *d);     /* 0x4deccc → 0x4f1870 (depth 0x304) */
} rc_calls;
extern rc_calls g_rc_calls;

/* the cache */
uint32_t rc_load(const char *name, const void *param, int32_t list, int32_t keep);   /* FUN_004dccd0 (cdecl): the id (0: none
                                           * / failed — *g_rc.hr the loader's HRESULT) */
void rc_release(void *res, int32_t list); /* FUN_004dc450 (cdecl) */
uint32_t rc_new_id(int32_t list);         /* FUN_004dbef0 (cdecl) */
rc_rec *rc_find(uint32_t id);             /* FUN_004dc000 (cdecl): NULL when absent */
void *rc_res(uint32_t id, int32_t list);  /* FUN_004dc0c0 (cdecl): the record's +4 (0: id 0, another list, absent) */
void rc_tex_free(rc_rec *r);              /* FUN_004de620 (thiscall): Release +4, 0 (EAX Release's count, read by no caller) */
IDirect3DTexture9 *rc_tex_load(const char *name, uint32_t format, uint32_t mips, int32_t keep, rc_texinfo *info,
                               uint32_t pool);   /* FUN_004de640 (cdecl) */
int32_t rc_tex_loader(rc_rec *r, const rc_texparam *p);   /* FUN_004de6e0 (thiscall, retn 4): HRESULT */

/* the vector (thiscall on the list) */
rc_iter *rc_erase(rc_list *l, rc_iter *out, rc_aux *aux, rc_rec *where);   /* FUN_004dc0f0 (retn 0xc) */
void rc_push_back(rc_list *l, const rc_rec *v);                            /* FUN_004dcb70 (retn 4) */
rc_iter *rc_insert(rc_list *l, rc_iter *out, rc_aux *aux, rc_rec *where, const rc_rec *v);   /* FUN_004dc9f0 (retn 0x10) */
void rc_insert_n(rc_list *l, rc_aux *aux, rc_rec *where, uint32_t n, const rc_rec *v);       /* FUN_004dc5b0 (retn 0x10; EAX
                                           * junk, read by no caller) */
rc_rec *rc_iter_deref(const rc_iter *it);                                  /* FUN_004db6b0 (thiscall on the iterator) */
/* the element helpers (cdecl unless noted; each returns its destination's end / start as retail's EAX) */
rc_rec *rc_alloc(uint32_t n);                                              /* FUN_004db510 */
rc_rec *rc_copy(const rc_rec *first, const rc_rec *last, rc_rec *dst);     /* FUN_004db580 (std::copy, forward) */
rc_rec *rc_copy_backward_n(const rc_rec *first, const rc_rec *last, rc_rec *dst_end);   /* FUN_004db310 */
rc_rec *rc_copy_backward(const rc_rec *first, const rc_rec *last, rc_rec *dst_end);     /* FUN_004db600 */
rc_rec *rc_move_backward(const rc_rec *first, const rc_rec *last, rc_rec *dst_end);     /* FUN_004db9f0 */
rc_rec *rc_ucopy(const rc_rec *first, const rc_rec *last, rc_rec *dst);    /* FUN_004db670 (uninitialized copy: NULL dst
                                                                             * skipped) */
rc_rec *rc_fill(rc_rec *first, rc_rec *last, const rc_rec *v);             /* FUN_004db810 */
void rc_ufill_n(rc_rec *dst, int32_t n, const rc_rec *v);                  /* FUN_004db850 */
rc_rec *rc_ufill(rc_rec *dst, int32_t n, const rc_rec *v);                 /* FUN_004dba90 (stdcall + ECX unread) */
rc_rec *rc_umove(const rc_rec *first, const rc_rec *last, rc_rec *dst);    /* FUN_004dbcb0 (stdcall + ECX unread) */
