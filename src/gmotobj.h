/* gmotobj.h — the AniScript's object handlers (gmotion.h: the step 0x404790's funcids 10, 26, 27, 37; thiscall on the
 * channel, which only the locus reads): an object by its type (0x4044c0: GoXx sub 10, a blow — sub 11 aimed along the
 * heading — sub 12 tied to the actor), a sword swing's trail (0x44fb50: a GoLocusSword, built 0x48df40 and set up 0x48dca0
 * from the actor's kind, the motion and the operands), an effect on an orbit about the actor or held on its matrix
 * (0x403ca0: 0x429a20, 0x4283c0), a projectile along its yaw (0x403f30: 0x4b1fd0). Retail globals behind pointers (also
 * gai.h g_gai.atk_seq, gmotion.h g_gmotion.sword, rview.h g_view->yaw, rlocus.h g_items52, rfx.h g_imgtex, gobj.h's pools);
 * the unported callees and the ported ones with gates one pointer per call site; tools/rhost binds both
 * (rh_gmotobj.inc). */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "gobj.h"
#include "gregion.h"
#include "gxx.h"

typedef struct gmo_aim_spec {             /* 13 dwords: 0x4b0680's (sub 11) as 0x4044c0 fills it */
    float pos[3];                         /* +0x00 the actor's, 1.5 out along its heading (d4 not 0) */
    float f3;                             /* +0x0C 0.45 */
    float heading;                        /* +0x10 the actor's */
    float d1, d2;                         /* +0x14 the operands */
    struct gplayer *owner;                /* +0x1C */
    uint32_t atk_id;                      /* +0x20 a new attack id (0x56ec80 + 1, | 0x1000000) */
    int32_t d3;                           /* +0x24 → GoXx +0x160 (non-zero after the set-up: the actor turns to its aim) */
    int32_t zero;                         /* +0x28 */
    int32_t d4, d5;                       /* +0x2C */
#ifdef DE_GAME_YSF
    uint32_t aim;                         /* 0x4f4ee0: which of its aims (0) */
#endif
} gmo_aim_spec;

typedef struct glocus {                   /* GoLocusSword (0x220 bytes, its pool 0x559ec4, vtable .rdata 0x53348c) as its
                                           * set-up 0x48dca0 fills it (rlocus.h rlocus: its draw's view) */
    uint8_t unk_000[0x50];
    float pos[3];                         /* +0x050 the owner's */
    uint8_t unk_05c[4];
    D3DMATRIX pre;                        /* +0x060 the item's scale */
    uint8_t unk_0a0[0x34];
#ifdef DE_GAME_YSF                        /* 15 dwords: the volume and its count 8 bytes further on, the owner where it was */
    uint8_t stats[0x3c];
#else
    uint8_t stats[0x34];                  /* +0x0D4 the owner's (13 dwords) */
#endif
    gcoll hit;                            /* +0x108 its hit volume (0x44c3c0); next: chain[0] */
    uint8_t unk_134[0x1c];                /* +0x134 the rest of 0x44c3c0's (ghit.h ghit_src) … */
    int32_t left;                         /* +0x150 … its hit tests left (glocus.c: 0 — no tip, no test, no sparks) */
#ifdef DE_GAME_YSF
    uint8_t unk_15c[4];
#else
    uint8_t unk_154[0xc];
#endif
    struct gplayer *owner;                /* +0x160 (held: its +0x18 count up) */
    int32_t item;                         /* +0x164 g_items52 index */
    float frame, end;                     /* +0x168 / +0x16C the sequence's first frame and last (count − 1) */
    uint8_t unk_170[4];
    IDirect3DBaseTexture9 *tex;           /* +0x174 */
    float alpha;                          /* +0x178 1 */
    float fade;                           /* +0x17C the alpha's fade rate (glocus.c: the owner's hp below 1 sets 0.15) */
    float scale;                          /* +0x180 the sequence's (+8) */
    float key[3];                         /* +0x184 the key frames' point at frame, scaled (0x4ba760) */
    float at[3];                          /* +0x190 the position again; then the sparks' last tip (glocus.c) */
    uint32_t d1;                          /* +0x19C 0x44fb50: the operand d1 (glocus.c: non-zero drifting sparks; 79 in frames
                                           * 79..82) … */
    float d2, d3;                         /* +0x1A0 … d2, d3 as floats (unsigned): the sparks' frames × the key frame's rate */
    int32_t flag;                         /* +0x1A8 the set-up's: the player's motions 0x10F..0x111 */
    int32_t bounced;                      /* +0x1AC glocus.c: a wall's push applied (once) */
    int32_t d4, d5;                       /* +0x1B0 the operands: the key frames [d4, d5) (unsigned) the tip's ray runs */
    uint8_t unk_1b8[4];
    int32_t side;                         /* +0x1BC the owner's flags bit 3 */
    int32_t stop;                         /* +0x1C0 whole sub-steps the frame holds (gdamage.c hit_stop 0x449ac0 adds to it) */
    gcoll chain[2];                       /* +0x1C4 copies of hit, chained after it */
    uint8_t unk_21c[4];
} glocus;

#if UINTPTR_MAX == 0xffffffffu
#ifdef DE_GAME_YSF
_Static_assert(sizeof(gmo_aim_spec) == 0x38, "gmo_aim_spec");
#define GLOCUS_HIT 0x110
#else
_Static_assert(sizeof(gmo_aim_spec) == 0x34, "gmo_aim_spec");
#define GLOCUS_HIT 0x108
#endif
_Static_assert( __builtin_offsetof(gmo_aim_spec, owner) == 0x1c &&
               __builtin_offsetof(gmo_aim_spec, d3) == 0x24, "gmo_aim_spec");
_Static_assert(sizeof(glocus) == 0x220 && __builtin_offsetof(glocus, pre) == 0x60 && __builtin_offsetof(glocus, hit) == GLOCUS_HIT &&
               __builtin_offsetof(glocus, owner) == 0x160 && __builtin_offsetof(glocus, tex) == 0x174 &&
               __builtin_offsetof(glocus, scale) == 0x180 && __builtin_offsetof(glocus, at) == 0x190 &&
               __builtin_offsetof(glocus, flag) == 0x1a8 && __builtin_offsetof(glocus, side) == 0x1bc &&
               __builtin_offsetof(glocus, chain) == 0x1c4, "glocus");
_Static_assert(__builtin_offsetof(glocus, left) == GLOCUS_HIT + 0x48 && __builtin_offsetof(glocus, fade) == 0x17c &&
               __builtin_offsetof(glocus, key) == 0x184 && __builtin_offsetof(glocus, bounced) == 0x1ac &&
               __builtin_offsetof(glocus, stop) == 0x1c0, "glocus");
#endif

typedef struct gmotobj_refs {             /* retail addresses in the comments */
    uint32_t *shot_seq;                   /* 0x56ec84 0x403f30's kind-0x22 shots counted (its parity taken, unused) */
    const float *shot_dir;                /* .data 0x569aac [3] (0, 0, −1): kind 0xBB's direction */
    uint32_t *locus_seq;                  /* 0x5a1d28 GoLocusSword's id sequence */
    const gobj_vt *vt_locus;              /* .rdata 0x53348c GoLocusSword's vtable (0x426bf0, 0x48df00, 0x48dfd0) */
} gmotobj_refs;
extern gmotobj_refs g_gmotobj;

typedef struct gmotobj_calls {            /* one per retail call site (rhost: retail call gates; frame: the function's entry ESP
                                           * − it = the ESP before the site's argument pushes) */
    void (*aim_setup)(gxx *x, const gmo_aim_spec *s);   /* 0x404673 → 0x4b0680 (glocus.c xx_aim_setup; thiscall, retn 4: sub
                                           * 11; 0x4044c0's frame 0x50, its entry 8 below) */
#ifdef DE_GAME_YSF
    void *(*tie_setup)(gxx *x, struct gplayer *const *owner);   /* 0x4047b9 → 0x4f3140 (xx_wade_setup) */
#else
    void (*tie_setup)(gxx *x, struct gplayer *const *owner);   /* 0x40454c → 0x4ae810 (gxxnew.c xx_wade_setup; thiscall, retn 4: sub 12 of *owner;
                                           * 0x50) */
#endif
    /* ported, with gates of their own (default: the port; rhost gives each its callee's entry context) */
    void *(*fx_orbit)(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side, const void *stats,
                      float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x403da9 → 0x429a20 (fx_spawn; 0x403ca0's frame 0x44) */
    void *(*fx_held)(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side, const void *stats,
                      float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x403e4d → 0x429a20 (fx_spawn; 0x48) */
    void *(*shot)(struct gplayer *owner, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz, float f10, float f11,
                  float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19, float f20, float f21, float f22);   /* 0x4040b0 → 0x4b1fd0 (xx_projectile; 0x403f30's frame 0x28) */
} gmotobj_calls;
extern gmotobj_calls g_gmotobj_calls;

void mot_object(gchan *c, struct gplayer *a, const int32_t *d, uint32_t n);   /* FUN_004044c0 (thiscall, retn 0Ch) */
void mot_locus(gchan *c, struct gplayer *a, const int32_t *d);                 /* FUN_0044fb50 (thiscall, retn 8) */
void mot_effect(gchan *c, struct gplayer *a, const int32_t *d);                /* FUN_00403ca0 (thiscall, retn 8) */
void mot_shot(gchan *c, struct gplayer *a, const int32_t *d, uint32_t n);     /* FUN_00403f30 (thiscall, retn 0Ch) */
glocus *locus_new(void *o);               /* FUN_0048df40 (thiscall: GoLocusSword's constructor; EAX o) */
void locus_setup(glocus *l, struct gplayer *owner, int32_t item, int32_t seq, int32_t tex, uint32_t id, float b, float c,
                 int32_t flag, int32_t d4, int32_t d5, int32_t n, int32_t m, int32_t elem);   /* FUN_0048dca0 (thiscall,
                                           * retn 34h; EAX junk) */
