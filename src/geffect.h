/* geffect.h — the effect spawner (0x429a20, cdecl, 12 arguments; 61 callers): a GoEffect (pool 0x559e7c, 0x1D0 bytes) at a
 * transform (0x4281f0: scale × yaw-pitch-roll × translation), set up from the effect table (0x578a70: 20-byte records by
 * id; 0x42a680) — each of its record's (template, delay) pairs (0x42a370) either spawns a child effect (definition flags
 * bit 4: 0x429a20 again) or that many GoParticles (pool 0x559f0c, 0x270 bytes) running a particle system copied from the
 * 240-byte template and jittered (0x4294c0: the random scales, rotations and offsets; a ring of vertices 0x427c80; the cone
 * 0x429270), each with a hit volume (0x44c3c0) when its definition attacks. Ids 110 / 200 make a GoXx instead (0x4958c0);
 * 198 / 240 / 12 / 60 add GoXx objects (a spring and its light, a target marker, an attack area). Retail globals behind
 * pointers (also rfx.h g_geffect_player 0x578a80, gupdate.h g_identity 0x569ae0, gobj.h's pools); the unported callees one
 * pointer per call site; tools/rhost binds both (rh_geffect.inc). */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "gobj.h"
#include "gxx.h"
#include "rfx.h"

/* GoEffect's fields this module sets beyond rfx.h geffect's (retail offsets; geffect.c FXM): +0x0D4 the stats (0x34 bytes,
 * GoBase's; copied from the spawner's 7th argument), +0x160 a pointer to its own transform (+0x20), +0x16C the scale (3
 * floats: 0x4281f0 copies it, 0x42a680 overwrites it with 1, 1, 1), +0x17C a hit id (0x44c3c0's; nothing here sets it),
 * +0x180 the 11th argument (dword), +0x184 / +0x188 the 8th / 9th (floats), +0x196 the 12th (byte), +0x197 the side
 * (6th: 0 / 1 — the particles' hit side and record pool), +0x199 the mode (9 / 11 by the 5th, under water; 12 for ids
 * 0x3B and 0x5E at or above 1), +0x19A the 10th (byte). */

typedef struct gpsys {                    /* a particle system: GoParticle +0x160 (0x110 bytes, its constructor's zeros); the first
                                           * 0xF0 a copy of the effect table's 240-byte template (0x4294c0), same layout */
    struct geffect *owner;                /* +0x00 the effect that made it */
    const uint8_t *parent;                /* +0x04 the GoParticle it came from (0x42a760's children; 0: an effect's setup) */
    const uint8_t *def;                   /* +0x08 its definition record (fields by offset: geffect.c D8 / D16 / D32 / DF) */
    rvert28 *verts;                       /* +0x0C definition flags & 7: bit 3 a ring of 2n + 2 (0x427c80, a new[] block), else
                                           * inl */
    float time;                           /* +0x10 a model's (definition flag 0x200) animation time: + definition +0x14 × the step,
                                           * at +0x1C back to +0x18 (+0x13) or held (0x42a760) */
    uint8_t dying;                        /* +0x14 fading out: fade_rate into fade each whole step (0x42a760) */
    uint8_t stop;                         /* +0x15 culled — outside the frustum (definition +0x10) or its parent's (0x42a760): not
                                           * drawn; no children from it (0x42a370) */
    uint8_t mode;                         /* +0x16 its effect's +0x199 (its record's layer) */
    uint8_t cull_wait;                    /* +0x17 shown: steps until the next frustum test (8) */
    uint8_t follow;                       /* +0x18 with definition +0x8C1: the effect's position added; 0x42a760: 1 / 2 / 3 its
                                           * transform follows the parent's whole / translation / rotation */
    uint8_t tick;                         /* +0x19 steps on the texture frame (definition +0x3C each) */
    uint8_t row;                          /* +0x1A the ring's texture row (definition +0x84 + 16·row); the texture frame (0x42a760:
                                           * through definition +0x40, +0x38 looping) */
    uint8_t hold;                         /* +0x1B the pair's delay + random % definition +0x20 (GoParticle's update holds) */
    int32_t total;                        /* +0x1C left as set up */
    int32_t left;                         /* +0x20 + random % definition +0x8CC (GoParticle dies at 0) */
    float scale[3];                       /* +0x24 × the random scales (definition +0x8D0) */
    float cscale[3];                      /* +0x30 the scale curves' factors (0x42a760: × scale) */
    float dir[3];                         /* +0x3C turned by the random angles (0x427b10) */
    float pos[3];                         /* +0x48 + the random cone (0x429270), the effect's / parent's position */
    float rot[3];                         /* +0x54 + random × definition +0x900 (a child effect's rotation) */
    uint8_t unk_60[4];
    float f64;                            /* +0x64 × a random scale (0x429440) */
    int32_t fade_rate;                    /* +0x68 dying: added to fade each whole step (0: dead at once; set from its effect's
                                           * +0x190 or its parent's, else 6) */
    int32_t fade;                         /* +0x6C subtracted from the alpha byte; dead past 255 */
    float uv[2];                          /* +0x70 a model's uv scroll (definition +0x184 / +0x188 × the step) */
    uint8_t inl[0x78];                    /* +0x78 (4 rvert28: vertex 0's d0 / d1 +0x84 / +0x88 the step's two colours) */
    uint8_t unk_f0[0x20];                 /* +0xF0 past the template */
} gpsys;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(gpsys, stop) == 0x15 && __builtin_offsetof(gpsys, hold) == 0x1b &&
               __builtin_offsetof(gpsys, scale) == 0x24 && __builtin_offsetof(gpsys, dir) == 0x3c, "gpsys");
_Static_assert(__builtin_offsetof(gpsys, rot) == 0x54 && __builtin_offsetof(gpsys, f64) == 0x64 &&
               __builtin_offsetof(gpsys, inl) == 0x78 && sizeof(gpsys) == 0x110, "gpsys");
_Static_assert(__builtin_offsetof(gpsys, time) == 0x10 && __builtin_offsetof(gpsys, dying) == 0x14 &&
               __builtin_offsetof(gpsys, cull_wait) == 0x17 && __builtin_offsetof(gpsys, tick) == 0x19 &&
               __builtin_offsetof(gpsys, cscale) == 0x30 && __builtin_offsetof(gpsys, fade_rate) == 0x68 &&
               __builtin_offsetof(gpsys, fade) == 0x6c && __builtin_offsetof(gpsys, uv) == 0x70, "gpsys (the step)");
#endif

typedef struct fxnew_refs {               /* retail addresses in the comments */
    uint8_t *const *table;                /* 0x578a70 the effect table: 20-byte records by id (+4 the templates, +8 the
                                           * (template, delay) byte pairs, +0x10 their count) */
    uint32_t *fx_seq;                     /* 0x573524 GoEffect's id sequence */
    uint32_t *pt_seq;                     /* 0x5a1d30 GoParticle's */
    gpool *sides;                         /* 0x573548 [2] the particles' 8-byte hit records by side (ghit.h recs: [1]) */
    uint32_t *xx_live;                    /* 0x5b8fa8 [by sub] the live GoXx (gxx.h g_gxx.live) */
    const float *zaxis;                   /* .data 0x569aa0 (0, 0, 1) */
    const void *light_rec;                /* .data 0x559bc8 id 198's light keys (0x4C bytes) */
    const gobj_vt *vt_base;               /* .rdata 0x52f810 GoBase's vtable */
    const gobj_vt *vt_effect;             /* 0x52f8b0 GoEffect's */
    const gobj_vt *vt_particle;           /* 0x5334f8 GoParticle's */
} fxnew_refs;
extern fxnew_refs g_fxnew;

typedef void *fxnew_spawn_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                             const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 */
typedef struct fxnew_calls {              /* one per retail call site (rhost: retail call gates; frame: 0x429a20's entry ESP − it =
                                           * the ESP before the site's argument pushes) */
    void (*xx_spawn)(int32_t id, const float *pos);  /* 0x429d95 → 0x4958c0 (cdecl: a GoXx; frame 0x4c) */
    gxx *(*xx_new198a)(void *o);          /* 0x429b5e → 0x4a12e0 (xx_new, ported; thiscall: GoXx's
                                           * constructor; EAX o; 0x4c) */
    gxx *(*xx_new198b)(void *o);          /* 0x429bab → 0x4a12e0 (xx_new, ported; 0x4c) */
    gxx *(*xx_new240)(void *o);           /* 0x429c5d → 0x4a12e0 (xx_new, ported; 0x4c) */
    gxx *(*xx_new12)(void *o);            /* 0x429cd9 → 0x4a12e0 (xx_new, ported; 0x4c) */
    void (*xx_setup12)(gxx *x, const void *spec);   /* 0x429d74 → 0x4aa2c0 (xx_floor_setup, ported;
                                           * thiscall, retn 4: the attack area from an 11-dword spec; 0x4c) */
    fxnew_spawn_fn *child_a;              /* 0x42a40c → 0x429a20 (ported; rhost: its nested entry = the outer's − 0x108) */
    fxnew_spawn_fn *child_b;              /* 0x42a4a4 → 0x429a20 (the same) */
} fxnew_calls;
extern fxnew_calls g_fxnew_calls;

void *fx_spawn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side, const void *stats,
               float h, float i, int32_t j, int32_t k, int32_t l);   /* FUN_00429a20 (cdecl; EAX the GoEffect or 0) */
gobj *gobase_init(gobj *o, uint8_t cls, uint32_t id);              /* FUN_0046c310 (thiscall, retn 8; EAX o) */
geffect *effect_new(void *o);             /* FUN_00428fa0 (thiscall: GoEffect's constructor; EAX o) */
void *particle_new(void *o);              /* FUN_0048fdc0 (thiscall: GoParticle's constructor; EAX o) */
float *fx_place(geffect *fx, const float *pos, const float *rot, const float *scale);   /* FUN_004281f0 (thiscall, retn 0Ch;
                                           * EAX &fx->xform) */
void fx_setup(geffect *fx, int32_t id, int32_t side, const void *stats, int32_t mode);  /* FUN_0042a680 (thiscall, retn 10h) */
void fx_child(geffect *fx, const gpsys *t, int32_t hold, const uint8_t *parent);       /* FUN_0042a370 (cdecl) */
void psys_init(gpsys *s, geffect *fx, const gpsys *t, int32_t hold, const uint8_t *parent);   /* FUN_004294c0 (thiscall,
                                           * retn 10h) */
void psys_ring(gpsys *s);                 /* FUN_00427c80 (thiscall) */
float fx_rscale(float a);                 /* FUN_00429440 (cdecl; st0) */
float *rand_cone(float *out, const float *axis, const float *ext, float lo, float hi);   /* FUN_00429270 (cdecl; EAX out) */
float *vec_turn(float *v, const float *ang);   /* FUN_00427b10 (cdecl; EAX v) */
float *basis_from(float *a, float *b, float *c);   /* FUN_00427830 (cdecl; EAX c) */
D3DMATRIX *rot_axes(D3DMATRIX *out, float x, float y, float z, const float *ax, const float *ay, const float *az);   /* FUN_00427a20
                                           * (cdecl; EAX out) */
void particle_side(void *p, int32_t side);     /* FUN_0048fd10 (thiscall, retn 4) */
void particle_set254(void *p, float v);        /* FUN_0048fb00 (thiscall, retn 4) */
void *particle_find(const geffect *fx);        /* FUN_0048fd50 (cdecl; EAX) */
void *area_ray_init(void *r, const float *a, const float *d, float f, int32_t g, int32_t h);   /* FUN_0042fff0 (thiscall,
                                           * retn 14h; EAX r) */
void xx_spring_init(gxx *x);              /* FUN_004a19c0 (thiscall) */
void xx_light_init(gxx *x, const void *rec);   /* FUN_004a1ec0 (thiscall, retn 4) */
void xx_target_init(gxx *x, void *actor);      /* FUN_004ad1c0 (thiscall, retn 4) */
