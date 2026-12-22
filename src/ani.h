/* ani.h — the sprite-animation archives (retail `.\gfx\ani_dat.cpp`): data\ani\NAME.aia (.z-packed; a `data\ani\l\`
 * copy first with LowResoTexture), loaded on first use into the table 0x57a1d8 and kept until the map change's sweep
 * (0x4405c0 frees those not used since). A file = a header, entries (an id → a run of frames by direction), frames
 * (an RLE stream, its palette, the rectangle it decodes into), 256-colour palettes, the streams. docs/formats/aia.md.
 * Retail layout; tools/rhost binds the table and the device flags to retail's. Portable (the host suite sweeps the
 * user's archives). */
#pragma once
#include <stdint.h>

#ifdef DE_GAME_YSF
#define ANI_N 252                         /* 0x58e490, 0x5c5d90 */
#else
#define ANI_N 239                         /* archives (the names 0x557000, the table's length) */
#endif
#define ANI_VERSION 0x140

typedef struct ani_hdr {                  /* the file's first 32 bytes */
    uint32_t unk_00;
    uint16_t version;                     /* +0x04 0x140 (else the load fails, 0x80FF0003) */
    uint16_t flags;                       /* +0x06 bit 0: frames in pairs (0x401120 indexes 2 × …; a second texture) */
    uint32_t npal;                        /* +0x08 palettes (256 ARGB dwords each) */
    uint32_t nent;                        /* +0x0C entries */
    uint32_t nframe;                      /* +0x10 frames */
    uint16_t tex_w, tex_h;                /* +0x14 the texture its frames decode into */
    float scale;                          /* +0x18 */
    uint32_t unk_1c;
} ani_hdr;

typedef struct ani_ent {                  /* 16 bytes */
    int32_t id;                           /* +0x00 (0: the fallback entry) */
    uint32_t first;                       /* +0x04 its first frame */
    uint32_t ndir;                        /* +0x08 directions */
    uint32_t nframe;                      /* +0x0C frames per direction */
} ani_ent;

typedef struct ani_frame {                /* 32 bytes */
    uint32_t data;                        /* +0x00 the RLE stream: offset into the streams */
    uint16_t pal;                         /* +0x04 its palette */
    uint16_t unk_06;
    float unk_08;                         /* archive 48's set to 0.3 at its load */
    uint32_t unk_0c, unk_10;
    float unk_14;                         /* archive 42's set to −20 at its load */
    uint16_t x0, y0, x1, y1;              /* +0x18 the rectangle it decodes into (texels) */
} ani_frame;

typedef struct ani_file {                 /* 32 bytes (ctor 0x4010a0: id −1, the rest 0) */
    int32_t id;                           /* +0x00 */
    uint8_t *data;                        /* +0x04 the unpacked file (new[]; NULL: not loaded) */
    ani_ent *ent;                         /* +0x08 data + 32 */
    uint32_t *pal;                        /* +0x0C after the frames (A4R4G4B4 in the low word with 16-bit textures) */
    ani_frame *frame;                     /* +0x10 after the entries */
    uint8_t *pix;                         /* +0x14 the streams, after the palettes */
    int32_t ent0;                         /* +0x18 the first entry with id 0: the fallback for an unknown id */
    uint8_t used;                         /* +0x1C set by every 0x401cd0 (cleared by the map change's sweep) */
    uint8_t pad_1d[3];
} ani_file;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(ani_hdr) == 32 && sizeof(ani_ent) == 16 && sizeof(ani_frame) == 32 && sizeof(ani_file) == 32, "ani");
_Static_assert(__builtin_offsetof(ani_frame, x0) == 0x18 && __builtin_offsetof(ani_file, used) == 0x1c, "ani");
#endif

typedef struct ani_refs {                 /* where the layer's inputs live (retail addresses in the comments) */
    ani_file *tab;                        /* 0x57a1d8 [ANI_N] */
    const uint8_t *lowreso;               /* 0x5da362 renderer.LowResoTexture (rdevice cfg.lowreso_tex) */
    const uint8_t *tex32;                 /* 0x5da31b 32-bit textures (rdevice tex32): else the palettes go A4R4G4B4 */
    int32_t (*load)(ani_file *f, int32_t id);   /* the call 0x401d09 (→ 0x401540; rhost: a retail call gate) */
} ani_refs;
extern ani_refs g_ani;
typedef struct ani_calls {                /* 0x401540's unpack (0x4c1f00's zlib needs its context: rhost gates at the site) */
    void *(*unpack)(void *u, const char *name);   /* 0x40163d → 0x4c1f00 (thiscall, ECX the unpack_buf; entry − 0x24c) */
} ani_calls;
extern ani_calls g_ani_calls;
extern const char *const ani_names[ANI_N];      /* .data 0x557000 (checked = retail at rhost startup) */

ani_file *ani_get(int32_t id);                                       /* FUN_00401cd0 (cdecl) */
int32_t ani_load(ani_file *f, int32_t id);                           /* FUN_00401540 (thiscall) */
ani_ent *ani_find(ani_file *f, int32_t id);                          /* FUN_004010e0 (thiscall) */
void ani_free(ani_file *f);                                          /* FUN_004010c0 (thiscall) */
uint32_t ani_frame_index(ani_file *f, int32_t id, uint32_t dir, uint32_t k);   /* FUN_00401120 (thiscall) */
