/* rlocus.h — GoLocusSword's draw (a sword swing's trail): the type-0 draw-record callback 0x48de70 (queued twice by
 * the update 0x48dfd0, at 0x48ebe7 into layer 10 when g_map_z == 1 and at 0x48ec08 into layer 11; argument: the
 * object) and the trail renderer 0x4ba860 on its effect record — vertex positions blended between two key frames,
 * alpha into every vertex's colour, the base vertices scaled, one strip from VB 2. Retail layouts; tools/rhost
 * binds the globals to retail's. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "drawlist.h"
#include "rstate.h"

/* an effect's key frame (stride 12n + 8 bytes) */
typedef struct rlocus_frame {
    float rate;                           /* +0 the update's frame advance (× the frame step) */
    float alpha;                          /* +4 */
    float pos[][3];                       /* +8 n vertex positions */
} rlocus_frame;

typedef struct ritem52 {                  /* retail 0x57ca08 [8], 0x34 bytes: an effect (data\effect\*.sl2, read by
                                             0x4ba650 from 0x42fe00; freed by 0x4ba630) */
    uint32_t unk_000;                     /* +0x00 file header (0x1c bytes from +0) */
    uint32_t nframes;                     /* +0x04 key frames; 0 → nothing drawn */
    uint32_t n;                           /* +0x08 vertices per frame */
    uint32_t ntri;                        /* +0x0C the strip's primitive count */
    float scale;                          /* +0x10 the object's world scale (0x48dca0) */
    uint32_t unk_014;                     /* +0x14 */
    uint32_t nseq;                        /* +0x18 16-byte sequence entries (first frame, frames, scale, …) */
    rvert28 *verts;                       /* +0x1C n working vertices (the file's; x y z and colour written per draw) */
    void *seq;                            /* +0x20 verts + 28n */
    uint8_t *frames;                      /* +0x24 seq + 16 nseq: nframes key frames */
    uint32_t stride;                      /* +0x28 12n + 8 */
    float last;                           /* +0x2C the alpha last written into the colours (-1 at load) */
    void *buf;                            /* +0x30 the operator new[] block behind verts / seq / frames */
} ritem52;

typedef struct rlocus {                   /* GoLocusSword (0x220 bytes, vtable 0x53348c): the fields 0x48de70 reads */
    uint8_t unk_000[0x20];
    D3DMATRIX world;                      /* +0x20 */
    uint8_t unk_060[0x104];
    int32_t item;                         /* +0x164 g_items52 index */
    float frame;                          /* +0x168 key frame position (the fraction blends toward the next) */
    uint8_t unk_16c[8];                   /* +0x16C (end frame, …) */
    IDirect3DBaseTexture9 *tex;           /* +0x174 an image texture (0x48dca0: g_imgtex[k]) */
    float alpha;                          /* +0x178 */
    uint8_t unk_17c[4];                   /* +0x17C (the alpha's fade rate) */
    float scale;                          /* +0x180 the base vertices' x / z scale */
} rlocus;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(ritem52) == 0x34, "ritem52");
_Static_assert(__builtin_offsetof(ritem52, nframes) == 0x04 && __builtin_offsetof(ritem52, n) == 0x08 &&
               __builtin_offsetof(ritem52, ntri) == 0x0c && __builtin_offsetof(ritem52, verts) == 0x1c &&
               __builtin_offsetof(ritem52, frames) == 0x24 && __builtin_offsetof(ritem52, stride) == 0x28 &&
               __builtin_offsetof(ritem52, last) == 0x2c && __builtin_offsetof(ritem52, buf) == 0x30, "ritem52");
_Static_assert(__builtin_offsetof(rlocus_frame, pos) == 8, "rlocus_frame");
_Static_assert(__builtin_offsetof(rlocus, world) == 0x20 && __builtin_offsetof(rlocus, item) == 0x164 &&
               __builtin_offsetof(rlocus, frame) == 0x168 && __builtin_offsetof(rlocus, tex) == 0x174 &&
               __builtin_offsetof(rlocus, alpha) == 0x178 && __builtin_offsetof(rlocus, scale) == 0x180, "rlocus");
#endif

#define ITEMS52_N 8
extern ritem52 *g_items52;    /* [ITEMS52_N] retail 0x57ca08 */
extern int32_t *g_map_z;      /* retail 0x579944: 1 once the map's "%s%s.z" loaded (0x48f1c0; cleared by 0x43fac0) */

void locus_draw(drawrec *r, rlocus *o);   /* FUN_0048de70 */
void locus_trail(ritem52 *it, float frame, IDirect3DBaseTexture9 *tex, float alpha, float scale,
                 uint32_t mode);          /* FUN_004ba860 */
