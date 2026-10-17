/* gregion.h — the regions (RTTI RegionBase and its classes): the camera regions (RegionCamera, the manager 0x579708,
 * updated every frame by 0x43a240: the region the camera's subject stands in, its look-at and eye from the subject, the
 * blend between regions, then the view), the fog zones (RegionFog, 0x5797b8, blended by 0x43b520) and the entries
 * (RegionEntry, 0x57980c). Each manager holds one class; its virtual slot 0 resets an object. Retail layout behind
 * pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "pstats.h"

typedef struct gplayer {                  /* the actor fields the camera, the exits and the checkpoint use (the player
                                           * 0x578a80, the camera's subject 0x578a7c) */
    uint8_t unk_000[0x14];
    int32_t id;                           /* +0x14 (the HUD object's owner) */
    uint8_t unk_018[0x38];
    float pos[3];                         /* +0x50 */
    uint8_t unk_05c[0x78];
    pstats stats;                         /* +0x0D4 the player's: a copy of pstate's (0x42ecf0) */
    uint8_t unk_108[0x5c];
    int32_t kind;                         /* +0x164 (GoActor's record; 13 the player's) */
    uint8_t unk_168[4];
    uint32_t flags16c;                    /* +0x16C bit 5 */
    uint8_t unk_170[0x210];
    float unk_380;                        /* +0x380 (+ unk_408: the camera's height on it) */
    uint8_t unk_384[0x28];
    uint8_t unk_3ac;                      /* +0x3AC set: out of the view cone it idles (GoActor's template) */
    uint8_t unk_3ad[0x43];
    float heading;                        /* +0x3F0 an exit walks 100 along it */
    uint8_t unk_3f4[8];
    float yaw;                            /* +0x3FC */
    float unk_400;                        /* +0x400 a height (a GoXx floor hits within 0.05 of it) */
    uint8_t unk_404[4];
    float unk_408;                        /* +0x408 */
    uint8_t unk_40c[0x30];
    float walk_to[2];                     /* +0x43C x, z */
    uint8_t unk_444[4];
    float unk_448, unk_44c;               /* +0x448 0.1225, 1 on an exit */
    uint8_t unk_450[0x1e];
    uint8_t unk_46e;                      /* +0x46E (the level-up effect's argument) */
    uint8_t unk_46f[6];
    uint8_t unk_475;                      /* +0x475 (45 when a GoXx floor hits it) */
    uint8_t unk_476[0x62];
    float unk_4d8;                        /* +0x4D8 */
    uint8_t unk_4dc[0xb2];
    uint8_t unk_58e;                      /* +0x58E set: an exit keeps flags16c bit 5 */
    uint8_t unk_58f[0x125];
    int32_t sw_dir;                       /* +0x6B4 the sword switch's direction (−1, 0, 1; the HUD's ring turns by it) */
    void *aura[4];                        /* +0x6B8 the status effects' auras (0x44f1b0: effects 137 / 140 / 138 / 139) */
    uint8_t unk_6c8[0x220];
    int32_t unk_8e8;                      /* +0x8E8 (5: a level-up doesn't heal) */
} gplayer;

typedef struct gshape {                   /* a region's volume: a box about an origin, turned about y */
    float box[6];                         /* +0x00 min x, y, z, max x, y, z (relative to the origin) */
    float origin[3];                      /* +0x18 */
    float unk_24;
    float angle;                          /* +0x28 */
} gshape;

typedef struct gcam_spec {                /* 468 bytes: how a region places one end of the camera (0x439ac0) */
    gshape shape;                         /* +0x00 the result clamped into it when xform */
    uint8_t unk_2c[4];
    int32_t xform;                        /* +0x30 */
    int32_t mode;                         /* +0x34 0 fixed, 1 the subject's point, 3 an orbit about a centre; 2 left as set */
    float yaw, pitch, dist;               /* +0x38 the orbit */
    int32_t aim;                          /* +0x44 the orbit's yaw from the subject (bit 0: its sign); the eye's ≥ 3: the look-at
                                           * follows the subject (0x439d80) */
    uint8_t unk_48[4];
    float unk_4c;                         /* +0x4C */
    int32_t unk_50;                       /* +0x50 */
    float fixed[3];                       /* +0x54 */
    float unk_60[6];                      /* +0x60 */
    uint8_t unk_78[0x15c];
} gcam_spec;

typedef struct gcam_terms {               /* the camera's terms (0x43a240 → 0x439580) */
    float at[3];                          /* the look-at (rv_follow's target) */
    float eye[3];                         /* the eye (its base) */
    float ofs[3];                         /* the offset, in the camera's frame */
    float fovy;
    float pitch;                          /* the eye's: 0.4 · sin(it) → rview.unk_664 */
} gcam_terms;

typedef struct gcam {                     /* RegionCamera (vtable 0x52ff40), 1108 bytes; its reset 0x439940 */
    const void *vt;                       /* +0x000 */
    uint8_t on;                           /* +0x004 in use (0x439160) */
    uint8_t keep;                         /* +0x005 the update keeps the region it picked while this one is current */
    uint8_t unk_006[2];
    gshape shape;                         /* +0x008 */
    uint8_t unk_034[4];
    float at[3], eye[3];                  /* +0x038 the look-at, the eye: 0, 0, 0 and 0, 15, −30 after a reset */
    float at_smooth[3];                   /* +0x050 the look-at, its y eased (0x439d80) */
    uint8_t snap;                         /* +0x05C the next look-at taken as it is */
    uint8_t unk_05d[3];
    gcam_spec spec_at;                    /* +0x060 the look-at's (mode 1 after a reset; its fixed −17, 1, 1 …) */
    gcam_spec spec_eye;                   /* +0x234 the eye's (mode 3: pitch 0.6457718, dist 34) */
    uint8_t unk_408[4];
    float ofs[3];                         /* +0x40C the offset */
    float fovy;                           /* +0x418 π/10 after a reset */
    float rate;                           /* +0x41C the blend's step into this region (0.015) */
    uint8_t unk_420[0x24];
    float unk_444, unk_448;               /* +0x444 (passed to 0x439ac0, unread) */
    uint8_t unk_44c[8];
} gcam;

typedef struct gcams {                    /* retail 0x579708 (0x43a920 builds it) */
    gcam *r;                              /* +0x00 [64] (new[]) */
    uint32_t n;                           /* +0x04 in use (high-water) */
    uint32_t cur, prev;                   /* +0x08 the region, the one blended from */
    gcam_terms cur_terms;                 /* +0x10 the camera's terms (the regions' blended) */
    gcam_terms from;                      /* +0x3C the blend's start */
    float rate, t;                        /* +0x68 0.025, 1 */
    uint8_t reset;                        /* +0x70 */
    uint8_t blending;                     /* +0x71 a switch while blending: the terms also blended from `from` */
    uint8_t unk_72[2];
    float subj[3];                        /* +0x74 the subject's point (0x448f30) */
    float lerp_a[3], lerp_b[3];           /* +0x80 the subject's point is moved from b toward a by w */
    float w_target, w, w_rate;            /* +0x98 w moves toward its target by w_rate a frame (0 when there) */
    int32_t w_linear;                     /* +0xA4 0: w eased (0x4393e0) */
    int32_t force;                        /* +0xA8 a region forced (> −1); −2: force_rate until the blend ends */
    float force_rate;                     /* +0xAC */
} gcams;
typedef struct gzone {                    /* RegionFog (vtable 0x52ff7c), 88 bytes: a fog zone; its reset 0x43b8e0 */
    const void *vt;                       /* +0x00 */
    uint8_t on;                           /* +0x04 */
    uint8_t keep;                         /* +0x05 the blend keeps the zone it picked while this one is current */
    uint8_t unk_06[2];
    gshape shape;                         /* +0x08 */
    uint8_t unk_34[4];
    float unk_38;                         /* +0x38 */
    float param[7];                       /* +0x3C colour r, g, b, a; the fog's start, end; the blend's rate into it
                                           * (the map's default: 0, 0, 0, 1, 10, 150, 0.02; 0x43f2e0 the .sfo's) */
} gzone;

typedef struct gfog {                     /* retail 0x5797b8 (0x43b910 builds it; 0x43b520 blends between zones) */
    float rate, t;                        /* +0x00 the blend step, its progress */
    uint32_t n;                           /* +0x08 zones in use (high-water) */
    uint32_t cur, prev;                   /* +0x0C */
    uint8_t reset, blending;              /* +0x14 */
    uint8_t unk_16[2];
    gzone *zone;                          /* +0x18 [16] (new[]): [0] the map's, the rest positioned */
    float param[7], from[7];              /* +0x1C the blended zone parameters, the blend's start */
} gfog;

typedef struct gentry {                   /* RegionEntry (vtable 0x52ff54), 252 bytes: a map exit and / or a kill zone; its
                                           * reset 0x43b110 */
    const void *vt;                       /* +0x00 */
    uint8_t on;                           /* +0x04 */
    uint8_t unk_05;
    uint8_t unk_06[2];
    gshape shape;                         /* +0x08 */
    uint8_t unk_34[4];
    uint8_t kill;                         /* +0x38 actors (not the player) and GoXx of sub 1 inside are killed */
    uint8_t unk_39[3];
    uint32_t unk_3c;                      /* +0x3C */
    int32_t next_map;                     /* +0x40 the player inside: the map changes to it */
    int32_t kind;                         /* +0x44 1: through a GoScript; else the player walks out */
    uint8_t spawn[0x64];                  /* +0x48 the entrance record (→ 0x5796a0) */
    uint8_t unk_ac;                       /* +0xAC */
    uint8_t unk_ad[0x4f];
} gentry;

typedef struct gentries {                 /* retail 0x57980c (0x43b140 builds it) */
    gentry *e;                            /* +0x00 [32] (new[]) */
    uint32_t n;                           /* +0x04 */
    uint32_t unk_08;
} gentries;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gplayer) == 0x8ec && __builtin_offsetof(gplayer, stats) == 0xd4 && __builtin_offsetof(gplayer, kind) == 0x164 &&
               __builtin_offsetof(gplayer, unk_46e) == 0x46e && __builtin_offsetof(gplayer, flags16c) == 0x16c && __builtin_offsetof(gplayer, sw_dir) == 0x6b4 && __builtin_offsetof(gplayer, unk_380) == 0x380 && __builtin_offsetof(gplayer, yaw) == 0x3fc, "gplayer");
_Static_assert(__builtin_offsetof(gplayer, heading) == 0x3f0 && __builtin_offsetof(gplayer, walk_to) == 0x43c && __builtin_offsetof(gplayer, unk_4d8) == 0x4d8, "gplayer");
_Static_assert(__builtin_offsetof(gplayer, unk_3ac) == 0x3ac && __builtin_offsetof(gplayer, unk_400) == 0x400 && __builtin_offsetof(gplayer, unk_475) == 0x475, "gplayer");
_Static_assert(sizeof(gshape) == 0x2c && sizeof(gcam_spec) == 0x1d4 && __builtin_offsetof(gcam_spec, fixed) == 0x54, "gcam_spec");
_Static_assert(sizeof(gcam) == 1108 && __builtin_offsetof(gcam, at) == 0x38 && __builtin_offsetof(gcam, spec_eye) == 0x234, "gcam");
_Static_assert(__builtin_offsetof(gcam, ofs) == 0x40c && __builtin_offsetof(gcam, unk_444) == 0x444 && sizeof(gcam_terms) == 44, "gcam");
_Static_assert(sizeof(gcams) == 0xb0 && __builtin_offsetof(gcams, from) == 0x3c && __builtin_offsetof(gcams, subj) == 0x74, "gcams");
_Static_assert(__builtin_offsetof(gcams, w_target) == 0x98 && __builtin_offsetof(gcams, force) == 0xa8, "gcams");
_Static_assert(sizeof(gzone) == 88 && sizeof(gfog) == 0x54, "gfog");
_Static_assert(sizeof(gentry) == 252 && __builtin_offsetof(gentry, unk_ac) == 0xac && sizeof(gentries) == 0xc, "gentry");
_Static_assert(__builtin_offsetof(gentry, kill) == 0x38 && __builtin_offsetof(gentry, spawn) == 0x48 && __builtin_offsetof(gzone, param) == 0x3c, "gentry");
#endif

typedef struct gregion_calls {            /* the classes' virtual resets, one per retail call site (rhost: retail call gates) */
    void (*cam)(gcam *r);                 /* 0x4397ff `call eax` (→ [vt] 0x439940) in 0x4397e0's loop */
    void (*cam_first)(gcam *r);           /* 0x4391f3 `jmp eax` (a tail call) in 0x4391e0 */
    void (*zone)(gzone *z);               /* 0x43b2a1 in 0x43b290's loop (→ 0x43b8e0) */
    void (*entry)(gentry *e);             /* 0x43aab0 in 0x43aaa0's loop (→ 0x43b110) */
} gregion_calls;
extern gregion_calls g_gregion_calls;

void gcam_reset(gcam *r);                                         /* FUN_00439940 (thiscall; RegionCamera's slot 0) */
void gzone_reset(gzone *z);                                       /* FUN_0043b8e0 (thiscall; RegionFog's slot 0) */
void gentry_reset(gentry *e);                                     /* FUN_0043b110 (thiscall; RegionEntry's slot 0) */
void gcams_reset(gcams *m);                                       /* FUN_004397e0 (thiscall) */
int32_t gcams_slot(gcams *m);                                     /* FUN_00439160 (thiscall) */
void gcams_first(gcams *m);                                       /* FUN_004391e0 (thiscall) */
void fog_reset(gfog *m);                                          /* FUN_0043b290 (thiscall) */
void fog_param(float *p, uint32_t rgb, float a, float b, float c);   /* FUN_0043b2d0 (thiscall, retn 10h) */
int32_t fog_slot(gfog *m);                                        /* FUN_0043b210 (thiscall) */
void fog_put(gfog *m, const float *p);                            /* FUN_0043b340 (thiscall, retn 4) */
void gentries_reset(gentries *m);                                 /* FUN_0043aaa0 (thiscall) */

typedef struct gboss2 {                  /* the second boss's fields its camera override reads */
    uint8_t unk_000[0x50];
    float pos[3];                         /* +0x50 */
    uint8_t unk_05c[0x1cc];
    int32_t unk_228;                      /* +0x228 0: the eye's dist / pitch from it; else region 2's look-at centre */
    uint8_t unk_22c[0xe0];
    float dist;                           /* +0x30C */
    uint8_t unk_310[4];
    float pitch;                          /* +0x314 */
} gboss2;

typedef struct gboss7 {                   /* the seventh boss's */
    uint8_t unk_000[0x3c0];
    float at_fixed[3], eye_fixed[3];      /* +0x3C0 */
    uint8_t unk_3d8[0xc];
    float dist;                           /* +0x3E4 */
    uint8_t unk_3e8[4];
    float pitch;                          /* +0x3EC */
    uint8_t unk_3f0[4];
    float fovy;                           /* +0x3F4 */
} gboss7;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(gboss2, dist) == 0x30c && __builtin_offsetof(gboss7, fovy) == 0x3f4, "gboss");
#endif

typedef struct gcams_refs {               /* the camera update's other inputs (retail addresses in the comments) */
    gplayer **subject;                    /* 0x578a7c the actor the camera follows */
    gplayer **player;                     /* 0x578a80 */
    const int32_t *boss_on;               /* 0x579c5c a boss fight (its camera overrides: 0x439e90) */
    const int32_t *boss1_region;          /* 0x5a0ae4 the first boss's arena's first region */
    const uint8_t *follow;                /* 0x578c00 the view follows the terms (0x439580) */
    const uint8_t *listener_on;           /* 0x5676ab the 3D sound's listener follows the camera */
} gcams_refs;
extern gcams_refs g_gcams;
typedef struct gcams_calls {              /* the update's unported callee (rhost: a retail call gate) */
    void (*listener)(const float *pos, float yaw);   /* 0x43a8f5 → 0x4d67c0 (the DirectSound 3D listener) */
} gcams_calls;
extern gcams_calls g_gcams_calls;

typedef struct genv_refs {                /* the environment frame's other inputs (retail addresses in the comments) */
    gcams *cams;                          /* 0x579708 */
    gfog *fog;                            /* 0x5797b8 */
    gentries *entries;                    /* 0x57980c */
    const uint8_t *paused;                /* 0x577d07 none of it runs */
    uint8_t *on;                          /* 0x578c01 the entries and the fog run (the frame sets it: a whole sub-step) */
    const uint8_t *no_exit;               /* 0x577d05 the exits don't fire */
    const int32_t *busy_a, *busy_b;       /* 0x5a1d38 / 0x5a1d3c (either: no exit) */
    const int32_t *exit_lock;             /* 0x579bf0 */
    int32_t *next_map;                    /* 0x579934 (gvisit.next_map) */
    float *fade;                          /* 0x579628 [2]: (0, 1) on an exit (0x4426e0) */
    int32_t *exit_map;                    /* 0x57969c */
    uint8_t *spawn;                       /* 0x5796a0 [0x64] the entrance record */
    const uint8_t *fog_dim, *fog_dim_on;  /* 0x579983 / 0x5da36a both: the fog's colour × 0.65 */
} genv_refs;
extern genv_refs g_genv;
typedef struct genv_calls {               /* the unported callees, one per retail call site (rhost: retail call gates) */
    void *(*script_new)(void *o);         /* 0x43ad6e → 0x490b30 (thiscall: GoScript's constructor) */
    void (*script_init)(void *o);         /* 0x43ad8b → 0x490bc0 (thiscall) */
    void (*script_start)(void *o, int32_t a);   /* 0x43ad94 → 0x491020 (thiscall, retn 4) */
} genv_calls;
extern genv_calls g_genv_calls;

void gcam_subject(const gplayer *a, float *out);                  /* FUN_00448f30 (thiscall, retn 4) */
void gshape_xform(const gshape *s, float *out, const float *in);  /* FUN_004394c0 (thiscall, retn 8) */
void gcam_spec_eval(gcams *m, int32_t which, float *out, const gcam_spec *s, const float *c, const float *unused);
                                                                  /* FUN_00439ac0 (stdcall, retn 18h) */
void gcam_terms_update(gcam *r, gcams *m);                        /* FUN_00439d80 (thiscall, retn 4) */
uint8_t gcams_pick(gcams *m, int32_t *region);                    /* FUN_00439e90 (thiscall, retn 4; AL) */
void gcams_update(gcams *m);                                      /* FUN_0043a240 (thiscall) */
void fog_color(const float *rgba);                                /* FUN_0043b430 (cdecl) */
void fog_blend(gfog *m);                                          /* FUN_0043b520 (thiscall) */
void gentry_exit(gentry *e);                                      /* FUN_0043acd0 (stdcall) */
void gentries_update(gentries *m);                                /* FUN_0043aeb0 (thiscall) */
void genv_update(void);                                           /* FUN_00435a30 (reached through 0x448f20's table) */
