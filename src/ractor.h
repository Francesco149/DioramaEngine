/* ractor.h — draw callbacks of actors (type-0 draw records; the updates that queue them are retail's): an actor's
 * sprite or model (0x429a00 → 0x428790: a model posed and drawn as a morphed tree, or a textured strip / camera-
 * facing quad / world quad), the first boss's models (0x46f900) and a part of it (0x46fa20), queued by its update
 * 0x4700a0 with the boss as the argument. Retail layouts; tools/rhost binds the globals to retail's. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "drawlist.h"
#include "rmesh.h"
#include "rstate.h"

#ifdef DE_GAME_YSF
typedef struct ractor_def {               /* the same, the ids words: later by 4, 6, 8 bytes (gparticle.c DO) */
    uint16_t flags;                       /* +0 */
    uint8_t unk_002[6];
    uint32_t mode;                        /* +8 */
    uint8_t unk_00c[0xc];
    uint8_t model;                        /* +0x18 g_models; 0x78, 0x7A: lit from its own angle */
    uint8_t unk_019[7];
    float t0, t1;                         /* +0x20 */
    uint8_t unk_028[0x20];
    uint32_t ntex;                        /* +0x48 */
    int32_t tex[16];                      /* +0x4c */
    float frame[16][4];                   /* +0x8c */
    uint8_t unk_18c[0x76c];
    uint32_t strip;                       /* +0x8f8 */
} ractor_def;
#else
typedef struct ractor_def {               /* an actor sprite's definition (loaded by 0x42a760) */
    uint16_t flags;                       /* +0 0x200 a model; else drawn when & 7: 8 a strip, 0x100 camera-facing,
                                                 else a quad in the world */
    uint8_t unk_002[2];
    uint32_t mode;                        /* +4 render mode */
    uint8_t unk_008[0xa];
    uint8_t model;                        /* +0x12 g_models; 0xAB: lit from its own angle */
    uint8_t unk_013[5];
    float t0, t1;                         /* +0x18 the animation's range */
    uint8_t unk_020[0x20];
    uint32_t ntex;                        /* +0x40 non-zero: textured by frame */
    int32_t tex[16];                      /* +0x44 by frame: image texture IMGTEX_ACTOR + id */
    float frame[16][4];                   /* +0x84 by frame: uv rect (u0, v0, u1, v1); [0], [1]: c2.xy, a model's uv
                                                 scroll */
    uint8_t unk_184[0x76c];
    uint32_t strip;                       /* +0x8f0 a strip's segments n: 2n + 2 vertices */
} ractor_def;
#endif

typedef struct ractor_ref {               /* an actor sprite's reference frame */
    uint8_t unk_000[0x16c];
    float scale;                          /* +0x16c a camera-facing quad's size factor */
#ifdef DE_GAME_YSF
    uint8_t unk_170[0x54];                /* origin +0x1c4 */
#else
    uint8_t unk_170[0x50];
#endif
    float origin[3];                      /* +0x1c0 subtracted from the actor's position */
} ractor_ref;

typedef struct ractor_spr {               /* an actor's sprite (actor +0x160) */
    const ractor_ref *ref;                /* +0 */
    uint8_t unk_004[4];
    const ractor_def *def;                /* +8 */
    rvert28 *verts;                       /* +0xc what is drawn: a strip's 2n + 2, or 4 */
    float time;                           /* +0x10 */
    uint8_t unk_014[6];
    uint8_t frame;                        /* +0x1a */
    uint8_t unk_01b[5];
    int32_t angle;                        /* +0x20 model 0xAB's light angle */
    float size_a;                         /* +0x24 */
    uint8_t unk_028[8];
    float size_b;                         /* +0x30 */
    uint8_t unk_034[0x28];
    float rot;                            /* +0x5c a camera-facing quad's rotation */
    uint8_t unk_060[0x10];
    float uv_scroll[2];                   /* +0x70 a model's */
    rvert28 quad[4];                      /* +0x78 x, y, u, v written by the camera-facing path; quad[0]'s d0 / d1
                                                 colour a strip, d0's top byte a model's alpha */
} ractor_spr;

typedef struct ractor {                   /* an actor (the draw record's argument) */
    uint8_t unk_000[0x20];
    D3DMATRIX xform;                      /* +0x20 rows 0-2 a model's orientation, row 3 its translation */
    D3DMATRIX world;                      /* +0x60 a sprite's */
    uint8_t unk_0a0[0xc0];
    ractor_spr spr;                       /* +0x160 */
} ractor;

#if UINTPTR_MAX == 0xffffffffu
#ifdef DE_GAME_YSF
_Static_assert(__builtin_offsetof(ractor_def, model) == 0x18 && __builtin_offsetof(ractor_def, frame) == 0x8c &&
               __builtin_offsetof(ractor_def, strip) == 0x8f8 && __builtin_offsetof(ractor_ref, origin) == 0x1c4, "ysf ractor_def");
#else
_Static_assert(__builtin_offsetof(ractor_def, model) == 0x12 && __builtin_offsetof(ractor_def, frame) == 0x84 &&
               __builtin_offsetof(ractor_def, strip) == 0x8f0, "ractor_def");
_Static_assert(__builtin_offsetof(ractor_ref, origin) == 0x1c0, "ractor_ref");
#endif
_Static_assert(__builtin_offsetof(ractor_spr, frame) == 0x1a && __builtin_offsetof(ractor_spr, rot) == 0x5c &&
               __builtin_offsetof(ractor_spr, quad) == 0x78, "ractor_spr");
_Static_assert(__builtin_offsetof(ractor, spr) == 0x160, "ractor");
#endif

#define ACTOR_MODELS 200
extern rmesh_ctx **g_models;              /* retail 0x577d34: model contexts by id (released by 0x444000) */

typedef struct rboss1 {                   /* GoBoss1 (0x46fab0): what its draws read */
    uint8_t unk_000[0x20];
    D3DMATRIX xform;                      /* +0x20 as an actor's: a part's pose world */
    D3DMATRIX world;                      /* +0x60 a part's pose local */
    uint8_t unk_0a0[0xc0];
    rmesh_ctx *ctx[4];                    /* +0x160 its models: 0 and 1 the body, the part by +0x350 */
    uint8_t unk_170[0x150];
    float alpha;                          /* +0x2c0 the body's */
    uint8_t unk_2c4[4];
    float glow;                           /* +0x2c8 c23 by 0x4d8fc0 while non-zero */
    uint8_t unk_2cc[0x7c];
    float part_alpha;                     /* +0x348 */
    float part_t;                         /* +0x34c the part's pose time */
    uint32_t part;                        /* +0x350 always 3 (its one writer 0x471d9f, right before the record) */
    uint8_t unk_354[0x140];
    float glow_flat;                      /* +0x494 c23 = all four while non-zero */
} rboss1;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rboss1, alpha) == 0x2c0 && __builtin_offsetof(rboss1, part) == 0x350 &&
               __builtin_offsetof(rboss1, glow_flat) == 0x494, "rboss1");
#endif

void actor_draw_cb(drawrec *r, ractor *a);            /* FUN_00429a00 */
void actor_draw(ractor_spr *sp, ractor *a);            /* FUN_00428790 */
void boss1_draw(drawrec *r, rboss1 *b);                /* FUN_0046f900 */
void boss1_part_draw(drawrec *r, rboss1 *b);           /* FUN_0046fa20 */
