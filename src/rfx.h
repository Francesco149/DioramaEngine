/* rfx.h — draw callbacks of effects and the sky box (type-0 draw records; the update code that queues them is
 * retail's): a spinning billboard quad (0x4b7b10, queued by 0x4b7d80), a ribbon of triangles (0x4bb280: the
 * bosses' trails, queued by 0x4700a0 / 0x4831c0), the sky box's six faces (0x498010, queued by 0x4981a0 or called
 * from it directly). Retail layouts; tools/rhost binds the globals to retail's. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "drawlist.h"

typedef struct rvert24 { float x, y, z; uint32_t color; float u, v; } rvert24;   /* VB 1 */

typedef struct rfx_spin {                 /* 0x4b7b10's record argument */
    uint8_t unk_000[0x50];
    float pos[3];                         /* +0x50 the billboard's translation */
    uint8_t unk_05c[0x104];
    uint32_t fade;                        /* +0x160 0..10: alpha fade / 10; above: opaque white */
    uint8_t unk_164[8];
    float angle;                          /* +0x16c */
    uint8_t unk_170[4];
    IDirect3DBaseTexture9 *tex;           /* +0x174 */
    rvert24 v[4];                         /* +0x178 a strip; x, y and colour written per draw */
} rfx_spin;

typedef struct rfx_ribbon {               /* 0x4bb280's record argument (20-byte entries) */
    uint32_t tex;                         /* +0 image texture id */
    uint32_t n;                           /* +4 segments: 3n + 2 vertices, 4n triangles */
    float alpha;                          /* +8 the texture factor's alpha */
    const rvert24 *verts;                 /* +0xc */
    const uint16_t *idx;                  /* +0x10 12n indices */
} rfx_ribbon;

typedef struct rsky {                     /* 0x498010's record argument (GoSkyBox) */
    uint8_t unk_000[0x20];
    D3DMATRIX world;                      /* +0x20 */
    uint8_t unk_060[0x104];
    uint32_t vd[2];                       /* +0x164 every vertex's 4th and 5th dwords */
    uint8_t unk_16c[4];
    float face[6][4][3];                  /* +0x170 the six faces' corners (a strip each) */
} rsky;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rfx_spin, fade) == 0x160 && __builtin_offsetof(rfx_spin, v) == 0x178, "rfx_spin");
_Static_assert(sizeof(rfx_ribbon) == 0x14, "rfx_ribbon");
_Static_assert(__builtin_offsetof(rsky, vd) == 0x164 && __builtin_offsetof(rsky, face) == 0x170, "rsky");
#endif

/* the image textures (data\image\*.dds, loaded by 0x443f40 into slots 1..; retail .data 0x578060): the sky's
 * faces are 41..46 */
#define IMGTEX_SKY 41
extern IDirect3DBaseTexture9 **g_imgtex;

void fx_spin_draw(drawrec *r, rfx_spin *e);       /* FUN_004b7b10 */
void fx_ribbon_draw(drawrec *r, rfx_ribbon *e);   /* FUN_004bb280 */
void sky_draw(drawrec *r, rsky *s);               /* FUN_00498010 */
