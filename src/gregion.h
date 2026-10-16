/* gregion.h — the regions (RTTI RegionBase and its classes): the camera regions (RegionCamera, the manager 0x579708,
 * updated by 0x43a240), the fog zones (RegionFog, 0x5797b8, blended by 0x43b520) and the entries (RegionEntry,
 * 0x57980c). Each manager holds one class; its virtual slot 0 resets an object. Retail layout behind pointers;
 * tools/rhost binds them. */
#pragma once
#include <stdint.h>

typedef struct gcam_terms {               /* the camera's terms (0x43a240 → 0x439580) */
    float at[3];                          /* the look-at (rv_follow's target) */
    float eye[3];                         /* the eye (its base) */
    float ofs[3];                         /* the offset, in the camera's frame */
    float fovy;
    float sway;                           /* 0.4 · sin(it) → rview.unk_664 */
} gcam_terms;

typedef struct gcam {                     /* RegionCamera (vtable 0x52ff40), 1108 bytes; its reset 0x439940 */
    const void *vt;                       /* +0x000 */
    uint8_t on;                           /* +0x004 in use (0x439160) */
    uint8_t unk_005;
    uint8_t unk_006[0x32];
    float at[3], eye[3];                  /* +0x038 the look-at, the eye: 0, 0, 0 and 0, 15, −30 after a reset */
    float unk_050[3];                     /* +0x050 (0x43a240: the look-at's copy) */
    uint8_t unk_05c;                      /* +0x05C 1 */
    uint8_t unk_05d[3];
    uint8_t unk_060[0x34];                /* +0x060 .. +0x440 zeroed by a reset, then: */
    int32_t unk_094;                      /* +0x094 1 */
    uint8_t unk_098[0x14];
    float unk_0ac;                        /* +0x0AC 0.01 */
    int32_t unk_0b0;                      /* +0x0B0 3 */
    float unk_0b4[9];                     /* +0x0B4 −17, 1, 1, −9, 1, −4, −4, 1, 4 */
    uint8_t unk_0d8[0x190];
    int32_t unk_268;                      /* +0x268 3 */
    uint8_t unk_26c[4];
    float sway;                           /* +0x270 0.6457718 after a reset */
    float unk_274;                        /* +0x274 34 */
    uint8_t unk_278[0xc];
    int32_t unk_284;                      /* +0x284 1 */
    uint8_t unk_288[0x184];
    float ofs[3];                         /* +0x40C the offset */
    float fovy;                           /* +0x418 π/10 after a reset */
    float rate;                           /* +0x41C the blend's step into this region (0.015) */
    uint8_t unk_420[0x34];
} gcam;

typedef struct gcams {                    /* retail 0x579708 (0x43a920 builds it) */
    gcam *r;                              /* +0x00 [64] (new[]) */
    uint32_t n;                           /* +0x04 in use (high-water) */
    uint32_t cur;                         /* +0x08 the active region */
    uint32_t unk_0c;
    gcam_terms cur_terms;                 /* +0x10 the camera's terms (the regions' blended) */
    gcam_terms from;                      /* +0x3C the blend's start */
    float rate, t;                        /* +0x68 0.025, 1 */
    uint8_t reset;                        /* +0x70 */
    uint8_t unk_71[3];
    float unk_74[12];                     /* +0x74 */
    int32_t unk_a4;                       /* +0xA4 */
    int32_t force;                        /* +0xA8 a region forced (> −1) */
    float unk_ac;                         /* +0xAC */
} gcams;

typedef struct gzone {                    /* RegionFog (vtable 0x52ff7c), 88 bytes: a fog zone; its reset 0x43b8e0 */
    const void *vt;                       /* +0x00 */
    uint8_t on;                           /* +0x04 */
    uint8_t unk_05[0x33];
    float unk_38;                         /* +0x38 */
    float param[7];                       /* +0x3C colour (r, g, b, 1), then three terms (10, 150, 0.02: the map's
                                           * default; 0x43f2e0 the .sfo's) */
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

typedef struct gentry {                   /* RegionEntry (vtable 0x52ff54), 252 bytes; its reset 0x43b110 */
    const void *vt;                       /* +0x00 */
    uint8_t on;                           /* +0x04 */
    uint8_t unk_05;
    uint8_t unk_06[0x32];
    uint8_t unk_38;                       /* +0x38 */
    uint8_t unk_39[3];
    uint32_t unk_3c, unk_40;              /* +0x3C */
    uint8_t unk_44[4];
    uint8_t unk_48[0x64];                 /* +0x48 zeroed by a reset */
    uint8_t unk_ac;                       /* +0xAC */
    uint8_t unk_ad[0x4f];
} gentry;

typedef struct gentries {                 /* retail 0x57980c (0x43b140 builds it) */
    gentry *e;                            /* +0x00 [32] (new[]) */
    uint32_t n;                           /* +0x04 */
    uint32_t unk_08;
} gentries;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gcam) == 1108 && __builtin_offsetof(gcam, at) == 0x38 && __builtin_offsetof(gcam, unk_0b4) == 0xb4, "gcam");
_Static_assert(__builtin_offsetof(gcam, sway) == 0x270 && __builtin_offsetof(gcam, ofs) == 0x40c && sizeof(gcam_terms) == 44, "gcam");
_Static_assert(sizeof(gcams) == 0xb0 && __builtin_offsetof(gcams, from) == 0x3c && __builtin_offsetof(gcams, force) == 0xa8, "gcams");
_Static_assert(sizeof(gzone) == 88 && sizeof(gfog) == 0x54, "gfog");
_Static_assert(sizeof(gentry) == 252 && __builtin_offsetof(gentry, unk_ac) == 0xac && sizeof(gentries) == 0xc, "gentry");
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
