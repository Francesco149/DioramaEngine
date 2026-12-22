/* rfx.h — draw callbacks of effects and the sky box (type-0 draw records; the update code that queues them is
 * retail's): a spinning billboard quad (0x4b7b10, queued by 0x4b7d80), a ribbon of triangles (0x4bb280: the
 * bosses' trails, queued by 0x4700a0 / 0x4831c0), a particle (0x4a47c0: alpha and size by three time keys), the sky
 * box's six faces, GoPopup's band of triangle pairs (0x4905b0), a standing
 * sprite and its ground shadow (0x4a4a00 / 0x4a4c20), a screen flash (0x4429d0) (0x498010, queued by 0x4981a0 or called
 * from it directly). Retail layouts; tools/rhost binds the globals to retail's. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "drawlist.h"
#include "rstate.h"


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

typedef struct rfx_particle {             /* 0x4a47c0's record argument (queued by 0x4a7250 / 0x4a7bf0) */
    uint8_t unk_000[0x50];
    float pos[3];                         /* +0x50 */
    uint8_t unk_05c[0x104];
    IDirect3DBaseTexture9 *tex;           /* +0x160 */
    uint32_t mode;                        /* +0x164 render mode (bit 7: additive) */
    uint8_t unk_168[4];
    uint32_t rgb;                         /* +0x16c the vertex colour under the alpha */
    uint8_t unk_170[4];
    uint32_t yawed;                       /* +0x174 non-zero: turned by the view's yaw, not facing the camera */
    float t;                              /* +0x178 */
    uint8_t unk_17c[4];
    float depth;                          /* +0x180 moved along the camera's forward */
    float sx, sy;                         /* +0x184 half extents at size 1 */
    float k_end, k1, k2;                  /* +0x18c the time keys: phases 0..k1, k1..k2, k2..k_end */
    float alpha[4];                       /* +0x198 by key */
    float size[4];                        /* +0x1a8 by key */
    rvert28 v[4];                         /* +0x1b8 a strip */
} rfx_particle;

typedef struct rpopup {                   /* GoPopup: 0x4905b0's record argument (queued by its update 0x490800) */
    uint8_t unk_000[0x50];
    float pos[3];                         /* +0x50 */
    uint8_t unk_05c[0x104];
    const struct gobj *owner;             /* +0x160 it follows (0.75 above its position) */
    uint32_t age;                         /* +0x164 whole sub-steps lived: fades in over 14, holds n + 21, fades out over 8 */
    uint32_t rgb;                         /* +0x168 */
    float alpha;                          /* +0x16c the vertex alpha (float-bits factor) */
    float t;                              /* +0x170 the first pair's phase; each next one 2 less */
    uint8_t unk_174[0x20];
    uint32_t n;                           /* +0x194 triangles (pairs n / 2, six vertices each) */
    float y[32][2];                       /* +0x198 by pair: the base heights of its two rows */
    rvert24 *verts;                       /* +0x298 3n vertices; y and colour written per draw */
} rpopup;

typedef struct rfx_bill {                 /* 0x4a4a00 / 0x4a4c20's record argument (queued by 0x4ad530): a sprite standing
                                             facing the camera, and its shadow on the ground */
    uint8_t unk_000[0x50];
    float pos[3];                         /* +0x50 */
    uint8_t unk_05c[0x104];
    IDirect3DBaseTexture9 *tex;           /* +0x160 */
    uint32_t mode;                        /* +0x164 the sprite's render mode (through the material shader) */
    uint32_t color;                       /* +0x168 the sprite's vertex colour */
    uint32_t shadow_color;                /* +0x16c */
    uint32_t d1;                          /* +0x170 the sprite's vertices' 5th dword */
    uint8_t unk_174[0x14];
    uint8_t back;                         /* +0x188 0: the sprite drawn 0.15 nearer the camera */
    uint8_t unk_189;
    uint8_t lit;                          /* +0x18a back and not 1: the sprite's RGB halved */
    uint8_t unk_18b[0x11];
    float ground;                         /* +0x19c the shadow's height */
    uint8_t unk_1a0[4];
    float h[4];                           /* +0x1a4 the corners' heights (the shadow's depths) */
    uint8_t unk_1b4[0x20];
    rvert28 v[4];                         /* +0x1d4 a strip; x preset */
} rfx_bill;

typedef struct rtlvert_ds { float x, y, z, rhw; uint32_t diffuse, specular; } rtlvert_ds;   /* VB 4 (FVF 0xC4) */

typedef struct rflash {                   /* Obj442980 (0x579628; updated by 0x443080 in the game update): the screen
                                           * flash, the map transition's fade (gfade.h) */
    float alpha;                          /* +0 the alpha factor's strength: the fade's value */
    float target;                         /* +4 it moves toward */
    float speed;                          /* +8 by speed × the pacer's step (0.05 after a reset) */
    uint32_t rgb, rgb2;                   /* +0xc diffuse, +0x10 specular, under the alpha */
    rtlvert_ds v[4];                      /* +0x14 a pre-transformed strip */
    int32_t pending_map;                  /* +0x74 the map changed to once the fade arrives (an exit sets it) */
    uint8_t spawn[0x64];                  /* +0x78 its entrance record (→ the visit block 0x5798cc) */
} rflash;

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
_Static_assert(__builtin_offsetof(rflash, v) == 0x14 && __builtin_offsetof(rflash, pending_map) == 0x74 && sizeof(rflash) == 0xdc, "rflash");
_Static_assert(__builtin_offsetof(rfx_bill, back) == 0x188 && __builtin_offsetof(rfx_bill, ground) == 0x19c &&
               __builtin_offsetof(rfx_bill, v) == 0x1d4, "rfx_bill");
_Static_assert(__builtin_offsetof(rpopup, n) == 0x194 && __builtin_offsetof(rpopup, verts) == 0x298 &&
               __builtin_offsetof(rpopup, owner) == 0x160 && __builtin_offsetof(rpopup, rgb) == 0x168, "rpopup");
_Static_assert(__builtin_offsetof(rfx_particle, tex) == 0x160 && __builtin_offsetof(rfx_particle, k_end) == 0x18c &&
               __builtin_offsetof(rfx_particle, v) == 0x1b8, "rfx_particle");
_Static_assert(__builtin_offsetof(rsky, vd) == 0x164 && __builtin_offsetof(rsky, face) == 0x170, "rsky");
#endif

/* the image textures (data\image\*.dds, 643 names from .data 0x55a330, loaded by 0x443f40 into slots 1..; retail
 * .data 0x578060): the sky's faces are 41..46; actor sprites' textures from 368 (retail reads them as 0x578620) */
#define IMGTEX_SKY 41
#ifdef DE_GAME_YSF
#define IMGTEX_ACTOR 424
#else
#define IMGTEX_ACTOR 368
#endif
#define IMGTEX_POPUP 7
extern IDirect3DBaseTexture9 **g_imgtex;

void fx_spin_draw(drawrec *r, rfx_spin *e);       /* FUN_004b7b10 */
void fx_ribbon_draw(drawrec *r, rfx_ribbon *e);   /* FUN_004bb280 */
void sky_draw(drawrec *r, rsky *s);               /* FUN_00498010 */
typedef struct rsky_refs {                /* the sky box's update's inputs (retail addresses in the comments) */
    const int32_t *unk_579ce0;            /* 0x579ce0 non-zero: no sky (the map load clears it) */
    const uint8_t *follow;                /* 0x578c00 the view follows the camera */
    const float *subj;                    /* 0x57977c [3] the camera's subject (gcams.subj): the sky box follows it */
    void (*cb)(drawrec *r, uint32_t arg); /* the record's callback: retail 0x498010 (sky_draw) */
} rsky_refs;
extern rsky_refs g_rsky;
void sky_update(rsky *s);                 /* FUN_004981a0 (thiscall: GoSkyBox's virtual update) */

typedef struct geffect {                  /* GoEffect's fields its update uses */
    uint8_t unk_000[0x11];
    uint8_t state;                        /* +0x011 bit 1: dead */
    uint8_t unk_012[0xe];
    D3DMATRIX xform;                      /* +0x020 its transform (row 3 the position, +0x50) */
    D3DMATRIX local;                      /* +0x060 relative to its parent */
    uint32_t flags;                       /* +0x0A0 bit 7 cleared when it dies */
    uint8_t unk_0a4[0xc0];
    const float *parent;                  /* +0x164 a matrix it follows (attach 1: × it, 2: its translation added) */
    uint8_t unk_168[0x10];
    int32_t alive;                        /* +0x178 0: it dies */
    uint8_t unk_17c[0x18];
    uint8_t check;                        /* +0x194 0x426e10 runs once (its id 0x9B spawns 0x4aaa60) */
    uint8_t attach;                       /* +0x195 1 / 2 the parent, 3 the player's position (its +0x380 as y) */
    uint8_t unk_196[2];
#ifdef DE_GAME_YSF
    int16_t id;                           /* +0x198; from here on the offsets are Ys VI's + 4 */
    uint8_t unk_19a[2];
    uint8_t checked;                      /* +0x19C */
#else
    uint8_t id;                           /* +0x198 */
    uint8_t unk_199[2];
    uint8_t checked;                      /* +0x19B */
#endif
    float rate, t;                        /* +0x19C t += rate × step: it moves from a to b, dying at 1 (rate 0: still) */
    float a[3], b[3];                     /* +0x1A4 / +0x1B0 */
    float speed;                          /* +0x1BC non-zero: dir = speed × the unit vector from the eye */
    float dir[3];                         /* +0x1C0 */
} geffect;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(geffect, parent) == 0x164 && __builtin_offsetof(geffect, check) == 0x194, "geffect");
#ifdef DE_GAME_YSF
_Static_assert(__builtin_offsetof(geffect, checked) == 0x19c && __builtin_offsetof(geffect, rate) == 0x1a0 && __builtin_offsetof(geffect, dir) == 0x1c4, "ysf geffect");
#else
_Static_assert(__builtin_offsetof(geffect, rate) == 0x19c && __builtin_offsetof(geffect, dir) == 0x1c0 && sizeof(geffect) == 0x1cc, "geffect");
#endif
#endif
typedef struct geffect_calls {            /* the unported callee (rhost: a retail call gate) */
    void (*check_state)(geffect *e);      /* 0x42863c → 0x426e10 (thiscall) */
} geffect_calls;
extern geffect_calls g_geffect_calls;
extern struct gplayer *const *g_geffect_player;   /* retail 0x578a80 */
void effect_update(geffect *e);           /* FUN_004284b0 (thiscall: GoEffect's virtual update) */
void fx_particle_draw(drawrec *r, rfx_particle *p);   /* FUN_004a47c0 */
void popup_draw(drawrec *r, rpopup *w);           /* FUN_004905b0 */
typedef struct rpopup_refs {              /* GoPopup's update's inputs (retail addresses in the comments) */
    const uint8_t *paused;                /* 0x577d07 the update is frozen */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws */
    void (*cb)(drawrec *r, uint32_t arg); /* the record's callback: retail 0x4905b0 (popup_draw) */
} rpopup_refs;
extern rpopup_refs g_rpopup;
void popup_update(rpopup *w);             /* FUN_00490800 (thiscall: GoPopup's virtual update) */
void fx_bill_draw(drawrec *r, rfx_bill *b);           /* FUN_004a4a00 */
void fx_bill_shadow_draw(drawrec *r, rfx_bill *b);    /* FUN_004a4c20 */
void flash_draw(drawrec *r, rflash *f);               /* FUN_004429d0 */
void transition_draw(drawrec *r, rflash *f);          /* FUN_00442af0 (the map transition's tint: script funcid 225) */
