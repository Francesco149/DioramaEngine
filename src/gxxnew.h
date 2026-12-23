/* gxxnew.h — GoXx creation (event-script objects, gxx.h): the constructor 0x4a12e0 (GoBase class 19 from the pool 0x559f78,
 * vtable .rdata 0x534584, +0x160..+0x25F zero) and the makers that allocate one (the pool's alloc 0x403680), construct it
 * and set its sub up from a spec they fill: drifting particles (sub 0: dust 0x4a7dd0, sparkles 0x4a80b0, the water's splash
 * 0x4aa710), dropped items (sub 1: 0x4a8460 behind the point effects 0x4a87a0 / 0x4a8850), bouncing trails (sub 3:
 * 0x4a9f90), ground decals (sub 4: 0x4aa2c0 — blood 0x4aaa60, drips 0x4aace0, footprints 0x4aae70), a blow (sub 10:
 * 0x4ae9d0, with its sub-20 light), puffs (sub 19: 0x4ab970) and the projectile (sub 17: 0x4b1fd0 → 0x4b1a10, with
 * its sub-16 attack area 0x4b75f0 and its frame's turn 0x41fad0); the decal's triangle callback 0x4a2dd0 (its mesh query
 * gshadow.c's 0x48ece0); sub 12 0x4ae810 (only 0x4044c0, gmotobj.c mot_object, makes one). Each C++ `new` wraps the
 * constructor in an SEH try whose catch only frees the slot (0x403a60: the pool's free); the constructor cannot throw
 * here, so the port has no unwind. Retail globals behind pointers (also gxx.h g_gxx.down / airborne, geffect.h
 * g_fxnew.xx_live 0x5b8fa8, pstats.h g_ps_update.sword_lv, rfx.h g_imgtex, rlocus.h g_map_z, gupdate.h g_identity, gobj.h's
 * pools); the callees that need a context under rhost one pointer per call site; tools/rhost binds both (rh_gxxnew.inc). */
#pragma once
#include <stdint.h>
#include "gobj.h"
#include "gregion.h"
#include "gxx.h"

struct gee_xspec;
struct gcpair;
struct gdecal_q;
struct gmeshobj;

typedef struct gxx_drift_spec {           /* 27 dwords: 0x4a1390's (sub 0) */
    uint32_t key, mode, layer;            /* +0x00 → +0x160 / +0x164 / +0x168 */
    uint32_t rgba;                        /* +0x0C → +0x16C (low 24 bits); its alpha byte × the alpha keys */
    uint32_t delay;                       /* +0x10 → +0x170 */
    uint32_t unk_14;                      /* +0x14 (unread; 0x4aa710 sets 1) */
    float pos[3];                         /* +0x18 */
    float vel[3];                         /* +0x24 */
    const float *uv;                      /* +0x30 (u0, v0, u1, v1); NULL: .data 0x569ab8 (0, 0, 1, 1) */
    float angle;                          /* +0x34 → cos / sin by the 256-step table */
    float drag, depth, end;               /* +0x38 → +0x17C, +0x3C → +0x180, +0x40 → +0x18C */
    float k1, k2;                         /* +0x44 */
    float alpha[4];                       /* +0x4C */
    float size[4];                        /* +0x5C */
} gxx_drift_spec;

typedef struct gxx_item_spec {            /* 16 dwords: 0x4a8250's (sub 1) */
    void *tex;                            /* +0x00 → +0x160 */
    uint32_t mode, color;                 /* +0x04 → +0x164, +0x08 → +0x168 (low 24 bits) */
    uint32_t drop_arg;                    /* +0x0C → +0x174 (kept only for a non-swaying drop of a non-zero colour, blood ≥ 2) */
    uint32_t id;                          /* +0x10 → +0x178 */
    int32_t slot;                         /* +0x14 → +0x17C */
    uint8_t delay, bits, kind;            /* +0x18 → +0x180, +0x181, +0x18A */
    uint8_t unk_1b;
    float pos[3];                         /* +0x1C */
    float angle, speed, vy;               /* +0x28 the velocity: the 256-step cos / sin of angle × speed, vy */
    float spin;                           /* +0x34 → +0x190 (negated on bit 14 of a draw) */
    float size;                           /* +0x38 × 0.315 → +0x1A0 */
    float end;                            /* +0x3C → +0x198 */
} gxx_item_spec;

typedef struct gxx_trail_spec {           /* 13 dwords: 0x4a1540's (sub 3) */
    uint32_t tex, mode, rgb;              /* +0x00 → +0x160, +0x164, +0x168 (low 24 bits) */
    uint8_t delay;                        /* +0x0C → +0x170 */
    uint8_t unk_d[3];
    float pos[3];                         /* +0x10 (also the 11 history entries) */
    const float *vel;                     /* +0x1C non-NULL: the velocity; else fcos / fsin of angle × speed, vy */
    float angle, speed, vy;               /* +0x20 */
    float width;                          /* +0x2C × 0.5 → +0x17C */
    float end;                            /* +0x30 → +0x178 */
} gxx_trail_spec;

typedef struct gxx_floor_spec {           /* 11 dwords: 0x4aa2c0's (sub 4) */
    uint32_t list, mode;                  /* +0x00 → +0x1A0, +0x04 → +0x1A4 */
    uint32_t rgba;                        /* +0x08 → +0x1A8 (low 24 bits); the alpha byte / 255 (.rdata 0x5373d0) → +0x1C8 */
    uint8_t delay;                        /* +0x0C → +0x1AC */
    uint8_t unk_d;
    uint8_t keep, white;                  /* +0x0E → +0x1AE, +0x0F → +0x1AF */
    uint8_t hits;                         /* +0x10 → +0x1B0 */
    uint8_t unk_11[3];
    float at[3];                          /* +0x14 the ground ray's start (down 5: 0x5b9040) */
    float angle;                          /* +0x20 the decal's turn */
    float radius;                         /* +0x24 → +0x1CC, the decal's scale */
    float end;                            /* +0x28 → +0x1C4 */
} gxx_floor_spec;

typedef struct gxx_puff_spec {            /* 25 dwords: 0x4a1d30's (sub 19) */
    uint32_t key, mode;                   /* +0x00 → +0x160, +0x04 → +0x164 */
    uint32_t rgba;                        /* +0x08 → +0x168 (low 24 bits); its alpha byte × the alpha keys */
    uint32_t delay;                       /* +0x0C → +0x16C */
    float pos[3], vel[3];                 /* +0x10, +0x1C */
    const float *uv;                      /* +0x28 (u0, v0, u1, v1); NULL: .data 0x569ab8 */
    float angle;                          /* +0x2C → fcos / fsin */
    float drag, depth, end;               /* +0x30 → +0x174, +0x34 → +0x178, +0x38 → +0x184 */
    float k1, k2;                         /* +0x3C */
    float alpha[4];                       /* +0x44 */
    float size[4];                        /* +0x54 */
} gxx_puff_spec;

typedef struct gxx_proj_spec {            /* 26 dwords: 0x4b1a10's (sub 17, copied whole: gxx.h gxx_proj), 0x4b1fd0's 22 arguments */
    struct gplayer *owner;                /* +0x00 */
    int32_t b, kind;                      /* +0x04 */
    float pos[3], d[3];                   /* +0x0C, +0x18 (dword copies) */
    float f10, f11, f12, f13, f14;        /* +0x24 */
    int32_t i15, i16, i17;                /* +0x38 */
    float f18, f19, f20, f21, f22;        /* +0x44 */
    uint8_t unk_58[0x10];                 /* +0x58 zero */
} gxx_proj_spec;

typedef struct gxx_atk_spec {             /* 5 dwords: 0x4b75f0's (sub 16) */
    int32_t boss;                         /* +0x00 → +0x160 */
    int32_t one;                          /* +0x04 → +0x164 */
    float r;                              /* +0x08 → its volume's radius (+0xA8; 0.5 with more than one volume) */
    int32_t quiet;                        /* +0x0C → +0x174 */
    uint32_t nvol;                        /* +0x10 → +0x168 */
} gxx_atk_spec;

typedef struct gxx_lightrec {             /* 0x4C bytes: geffect.c xx_light_init's keys (.data 0x568d60: sub 10's light) */
    float color[3][3];
    float a[3], b[3];                     /* +0x24 / +0x30 */
    uint32_t dur[2];                      /* +0x3C */
    uint32_t light, loop;                 /* +0x44 */
} gxx_lightrec;

typedef struct gxx_homing_spec {          /* 17 dwords: 0x4a89f0's (sub 2), filled by 0x4a96e0 */
    uint32_t tex;                         /* +0x00 → +0x160 */
    uint32_t unk_04;                      /* +0x04 → +0x164 */
    uint32_t n, segs;                     /* +0x08 → +0x168 the trail's points, +0x0C → +0x16C */
    uint32_t color;                       /* +0x10 → +0x170 */
    uint32_t unk_14;                      /* +0x14 (unread) */
    float end, radius, speed;             /* +0x18 → +0x17C, +0x1C → +0x180, +0x20 → +0x184 */
    float pos[3];                         /* +0x24 → pos */
    float p[3];                           /* +0x30 → +0x1A8 (0x4a96e0: a point about the shooter when it has no target) */
    const struct gplayer *target;         /* +0x3C → +0x194 */
    const float *target_at;               /* +0x40 → +0x198 */
#ifdef DE_GAME_YSF
    int32_t aimed;                        /* +0x44 */
#endif
} gxx_homing_spec;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gxx_drift_spec) == 0x6c && __builtin_offsetof(gxx_drift_spec, uv) == 0x30 &&
               __builtin_offsetof(gxx_drift_spec, alpha) == 0x4c, "gxx_drift_spec");
_Static_assert(sizeof(gxx_item_spec) == 0x40 && __builtin_offsetof(gxx_item_spec, delay) == 0x18 &&
               __builtin_offsetof(gxx_item_spec, pos) == 0x1c && __builtin_offsetof(gxx_item_spec, end) == 0x3c, "gxx_item_spec");
_Static_assert(sizeof(gxx_trail_spec) == 0x34 && __builtin_offsetof(gxx_trail_spec, vel) == 0x1c, "gxx_trail_spec");
_Static_assert(sizeof(gxx_floor_spec) == 0x2c && __builtin_offsetof(gxx_floor_spec, hits) == 0x10 &&
               __builtin_offsetof(gxx_floor_spec, at) == 0x14, "gxx_floor_spec");
_Static_assert(sizeof(gxx_puff_spec) == 0x64 && __builtin_offsetof(gxx_puff_spec, uv) == 0x28 &&
               __builtin_offsetof(gxx_puff_spec, alpha) == 0x44, "gxx_puff_spec");
_Static_assert(sizeof(gxx_proj_spec) == 0x68 && __builtin_offsetof(gxx_proj_spec, i15) == 0x38, "gxx_proj_spec");
_Static_assert(sizeof(gxx_lightrec) == 0x4c && __builtin_offsetof(gxx_lightrec, dur) == 0x3c, "gxx_lightrec");
_Static_assert(sizeof(gxx_atk_spec) == 0x14 && __builtin_offsetof(gxx_atk_spec, nvol) == 0x10, "gxx_atk_spec");
_Static_assert(__builtin_offsetof(gxx_homing_spec, target_at) == 0x40 && __builtin_offsetof(gxx_homing_spec, pos) == 0x24 &&
               __builtin_offsetof(gxx_homing_spec, target) == 0x3c, "gxx_homing_spec");
#endif

typedef struct gxxnew_refs {              /* retail addresses in the comments */
    uint32_t *xx_seq;                     /* 0x5b902c GoXx's id sequence */
    const gobj_vt *vt_xx;                 /* .rdata 0x534584 GoXx's vtable (0x426bf0, 0x4a47a0, 0x4ae610) */
    const float *uv_full;                 /* .data 0x569ab8 (0, 0, 1, 1): the specs' default uv rectangle */
    const uint8_t *blood;                 /* 0x5676b3 the ini's BloodyEffectLevel */
    uint32_t *floor_guard;                /* 0x5b904c bit 0: 0x4aa2c0's static ray set (a function static's guard) */
    float *floor_down;                    /* 0x5b9040 [3] (0, −5, 0) */
    void (*floor_tris)(const struct gcpair *pairs, uint32_t n, void *x);   /* the triangle callback the decal's query
                                           * carries (+0x4C): 0x4a2dd0 (cdecl; ported: xx_decal_tris; rhost binds the retail
                                           * address — gshadow's leaf gate runs it, its entry hook the port) */
    uint32_t *light_guard;                /* 0x5b905c bit 0: sub 10's light keys set (only the first call's) */
    gxx_lightrec *light_rec;              /* .data 0x568d60 */
    int32_t *flip_a, *flip_b;             /* 0x5b9054 / 0x5b9050 0x4ab970's modes 0 / 1 toggle them each call */
    const uint16_t *sway_tex;             /* .data 0x568cd4 [27] the image textures of the swaying drops (kind 1) */
    gxx **proj_head;                      /* 0x5b9094 the projectile chain's head (b 11 starts it, b 12 links to it) */
    const float *zneg;                    /* .data 0x569aac (0, 0, −1): the projectile frame's axis turned toward d */
    uint32_t *wade_guard;                 /* 0x5b9058 bit 0: sub 12's light keys set (only the first call's) */
    gxx_lightrec *wade_rec;               /* .data 0x568d10 */
} gxxnew_refs;
extern gxxnew_refs g_gxxnew;

typedef uint32_t gxx_floor_fn(gxx *x, const gxx_floor_spec *s);   /* 0x4aa2c0 (thiscall, retn 4; ported: xx_floor_setup) */
typedef struct gxxnew_calls {             /* one per retail call site (rhost: retail call gates; frame: the function's entry ESP
                                           * − it = the ESP before the site's argument pushes) */
    uint32_t (*proj_setup)(gxx *x, const gxx_proj_spec *s);   /* 0x4b213a → 0x4b1a10 (ported: xx_proj_setup; thiscall, retn 4;
                                           * EAX returned; rhost: its entry = 0x4b1fd0's − 0x88, its frame 0x80) */
    void (*floor_query)(struct gmeshobj *m, struct gdecal_q *q);   /* 0x4aa5ba → 0x48ece0 (ported: gshadow.c mesh_decal;
                                           * thiscall on the first live GoMesh, retn 4: its col_c octree's leaves under the
                                           * query, then the query's callback; rhost: its entry = 0x4aa2c0's body ((entry − 4)
                                           * & ~0xF) − 0x1A4, − 8) */
    gxx_floor_fn *blood_floor;            /* 0x4aac9e → 0x4aa2c0 (ported; rhost: its entry = 0x4aaa60's − 0x5C) */
    gxx_floor_fn *drip_floor;             /* 0x4aae55 → 0x4aa2c0 (ported; 0x4aace0's − 0x58) */
    gxx_floor_fn *print_floor;            /* 0x4aaf4d → 0x4aa2c0 (ported; 0x4aae70's − 0x44) */
    void *(*proj_fx)(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                     const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x4b1d46 → 0x429a20 (ported:
                                           * fx_spawn; rhost: at 0x4b1a10's body ((entry − 4) & ~0xF) − 0xF4) */
    void *(*proj_fx14)(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                       const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x4b1d8d → 0x429a20 (the
                                           * same) */
} gxxnew_calls;
extern gxxnew_calls g_gxxnew_calls;

gxx *xx_new(void *o);                     /* FUN_004a12e0 (thiscall: GoXx's constructor; EAX o) */
uint32_t random_mod(uint32_t m);          /* FUN_0047e840 (cdecl; EAX) */
void rand_dir_xz(float *x, float *z, float r);                 /* FUN_00449bb0 (cdecl) */
void rand_ring_xz(float *x, float *z, float lo, float hi);     /* FUN_00449c30 (cdecl) */
void mat_axis_angle(float *m, const float *axis, float ang);   /* FUN_004a2720 (cdecl) */
const float *xx_drift_setup(gxx *x, const gxx_drift_spec *s);  /* FUN_004a1390 (thiscall, retn 4; EAX the uv rectangle) */
void xx_item_setup(gxx *x, const gxx_item_spec *s);            /* FUN_004a8250 (thiscall, retn 4; EAX −1) */
uint32_t xx_trail_setup(gxx *x, const gxx_trail_spec *s);      /* FUN_004a1540 (thiscall, retn 4; EAX pos z's bits) */
uint32_t xx_floor_setup(gxx *x, const gxx_floor_spec *s);      /* FUN_004aa2c0 (thiscall, retn 4; EAX: see gxxnew.c) */
const float *xx_puff_setup(gxx *x, const gxx_puff_spec *s);    /* FUN_004a1d30 (thiscall, retn 4; EAX the spec's uv) */
void *xx_dust(uint32_t n, int32_t tex, uint32_t rgba, int32_t add, int32_t step, int32_t life, const float *at, float size,
              float spread, float speed, float drag, int32_t under);   /* FUN_004a7dd0 (cdecl, 12) */
#ifdef DE_GAME_YSF
void xx_sparkle(const float *at, float ang, float speed, int32_t water, int32_t item);
#else
void xx_sparkle(const float *at, float ang, float speed, int32_t water);   /* FUN_004a80b0 (cdecl) */
#endif
void *xx_bounce_burst(uint32_t n, int32_t step, int32_t life, int32_t tex, float width, const float *at, float sp_lo, float sp_hi,
                      float vy_lo, float vy_hi, float a_lo, float a_hi);   /* FUN_004a9f90 (cdecl, 12) */
uint8_t xx_splash(uint32_t n, uint32_t rgba, int32_t step, int32_t life, float lo, float hi, const float *at, float r);   /* FUN_004aa710
                                           * (cdecl; AL) */
uint8_t xx_blood(uint32_t n, uint32_t rgb, int32_t step, int32_t life, float lo, float hi, const float *at, float r, int32_t keep,
                 int32_t white);          /* FUN_004aaa60 (cdecl, 10; AL) */
uint8_t xx_drip(uint32_t rgb, int32_t life, float lo, float hi, const float *at);   /* FUN_004aace0 (cdecl; AL) */
void xx_footprint(int32_t foot, uint32_t rgba, float scale, const float *pos, float angle, int32_t keep);   /* FUN_004aae70 (cdecl) */
#ifdef DE_GAME_YSF
void xx_items(const int32_t *ids, uint32_t n, int32_t base, uint32_t count, int32_t step, int32_t life, int32_t bits, const float *at,
              float size, float spin, float sp_lo, float sp_hi, float vy_lo, float vy_hi, float a_lo, float a_hi, uint32_t rgb);
#else
void xx_items(const int32_t *ids, uint32_t n, int32_t base, uint32_t count, int32_t step, int32_t life, int32_t bits, const float *at,
              float size, float spin, float sp_lo, float sp_hi, float vy_lo, float vy_hi, float a_lo, float a_hi, uint32_t rgb,
              const int32_t *slots);      /* FUN_004a8460 (cdecl, 18) */
#endif
void xx_pickups(const int32_t *ids, uint32_t n, uint32_t count, const float *at, int32_t spin, int32_t c, int32_t d);   /* FUN_004a87a0
                                           * (cdecl) */
void xx_pickups_rgb(const int32_t *ids, uint32_t n, uint32_t count, const float *at, int32_t spin, int32_t c, int32_t d,
                    uint32_t rgb);        /* FUN_004a8850 (cdecl) */
void xx_puffs(int32_t mode, uint32_t n, int32_t tex, int32_t rgba, int32_t step, int32_t life, const float *at, float yaw, float size,
              float speed, float drag);   /* FUN_004ab970 (cdecl, 11) */
void *xx_blow_setup(void *xx, const struct gee_xspec *s);   /* FUN_004ae9d0 (thiscall, retn 4: sub 10) */
void xx_decal_tris(const struct gcpair *pairs, uint32_t n, void *x);   /* FUN_004a2dd0 (cdecl; the decal query's callback) */
float *mat_aim(float *m, const float *from, const float *axis, const float *to);   /* FUN_0041fad0 (cdecl; EAX m) */
uint32_t xx_attack_setup(gxx *x, const gxx_atk_spec *s);        /* FUN_004b75f0 (thiscall, retn 4: sub 16; EAX: see gxxnew.c) */
uint32_t xx_proj_setup(gxx *x, const gxx_proj_spec *s);         /* FUN_004b1a10 (thiscall, retn 4: sub 17; EAX: see gxxnew.c) */
void *xx_wade_setup(gxx *x, struct gplayer *const *owner);      /* FUN_004ae810 (thiscall, retn 4: sub 12; EAX: see gxxnew.c) */
void *xx_projectile(struct gplayer *owner, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz, float f10,
                    float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19, float f20,
                    float f21, float f22);   /* FUN_004b1fd0 (cdecl, 22) */
uint32_t xx_homing_setup(gxx *x, const gxx_homing_spec *s);    /* FUN_004a89f0 / YSF_004e5920 (thiscall, retn 4: sub 2; EAX the spec's
                                           * +0x40) */
int xx_homing_key_cmp(const void *a, const void *b);            /* FUN_004a1530 (cdecl: crt_qsort's, *a − *b) */
void xx_homing_shots(uint32_t n, struct gplayer *from);         /* FUN_004a96e0 (cdecl; a caller's third dword unread) */
