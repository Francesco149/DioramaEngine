/* gload.h — the map change (retail `0x4405c0`, run by the frame glue's bit 0 before the next update): a continue's
 * checkpoint restored, the map's per-visit state reset, the environment managers reset, the archive tables swept
 * around the map load `0x43fac0` (unported: a retail call gate), the checkpoint taken after a load (`0x4457f0`).
 * Retail layout behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "ani.h"
#include "rhud.h"

#define GBLOCK_CKPT 0x96c                 /* the bytes of the game block a checkpoint copies */
#define GBLOCK_SEED 0xfd39af0au           /* their cipher's seed (nnk_decrypt / nnk_encrypt) */

typedef struct gvisit {                   /* retail 0x5798cc..0x5799b8, in the game block 0x579818 (+0xb4) */
    float spawn[3];                       /* 0x5798cc where the next map is entered (0x43f4a0 places the player) */
    float spawn_yaw;                      /* 0x5798d8 */
    int32_t spawn_arg;                    /* 0x5798dc (0x43fac0 copies it to 0x579c6c) */
    char mode[0x50];                      /* 0x5798e0 how: "continue", "load", "timeattack_init" — or empty */
    int32_t map, next_map, prev_map;      /* 0x579930 indices into the map records (0x578bfc, 232 bytes each) */
    int32_t unk_93c;                      /* 0x57993c (−1 after a change) */
    int32_t unk_940;                      /* 0x579940 (0x43fac0: 1 with a demo window) */
    uint8_t unk_944[0x28];
    float unk_96c[3];                     /* 0x57996c added to the camera's offset while unk_978 (0x439580) */
    int32_t unk_978;                      /* 0x579978 */
    uint32_t unk_97c;                     /* 0x57997c (0x30ff9000 after a change; 0x442af0 reads it) */
    uint8_t unk_980, unk_981;             /* 0x579980 */
    uint8_t unk_982[2];
    uint8_t unk_984;                      /* 0x579984 */
    uint8_t unk_985[7];
    float unk_98c;                        /* 0x57998c */
    uint8_t unk_990[0x10];
    float unk_9a0, unk_9a4, unk_9a8;      /* 0x5799a0 */
    float unk_9ac, unk_9b0;               /* 0x5799ac (0.0005, 0.00015 after a change) */
    uint32_t unk_9b4;                     /* 0x5799b4 */
} gvisit;

typedef struct gzone {                    /* 88 bytes: a fog manager's zone (ctor 0x43b8d0; slot 0 resets it) */
    const void *vt;                       /* +0x00 */
    uint8_t on;                           /* +0x04 */
    uint8_t unk_05[0x37];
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

typedef struct gplayer {                  /* the fields of the player actor (0x578a80) a checkpoint keeps */
    uint8_t unk_000[0x50];
    float pos[3];                         /* +0x50 */
    uint8_t unk_05c[0x3a0];
    float yaw;                            /* +0x3FC */
    uint8_t unk_400[8];
    float unk_408;                        /* +0x408 subtracted from y with +0x4d8 */
    uint8_t unk_40c[0xcc];
    float unk_4d8;                        /* +0x4D8 */
} gplayer;

typedef struct aso_file {                 /* 16 bytes: an .aso archive's slot (ctor 0x445610: id −1, the rest 0) */
    int32_t id;                           /* +0x00 */
    uint8_t *data;                        /* +0x04 new[] (0x401e90 loads "data\ani\%s.aso") */
    uint32_t unk_8[2];
} aso_file;
#define ASO_N 165                         /* the table 0x57bfb8 (0x5299a0 constructs it) */

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(gvisit, map) == 0x64 && __builtin_offsetof(gvisit, unk_978) == 0xac, "gvisit");
_Static_assert(__builtin_offsetof(gvisit, unk_98c) == 0xc0 && sizeof(gvisit) == 0xec, "gvisit");
_Static_assert(sizeof(gzone) == 88 && sizeof(gfog) == 0x54 && sizeof(aso_file) == 16, "gfog");
_Static_assert(__builtin_offsetof(gplayer, yaw) == 0x3fc && __builtin_offsetof(gplayer, unk_4d8) == 0x4d8, "gplayer");
#endif

typedef struct gload_refs {               /* where the map change's state lives (retail addresses in the comments) */
    uint8_t *live;                        /* 0x579818 the game block (its first GBLOCK_CKPT bytes) */
    uint8_t *ckpt;                        /* 0x578cb8 the checkpoint: a copy of them, enciphered */
    gvisit *visit;                        /* 0x5798cc */
    int32_t *continues;                   /* 0x579cfc continues in a row */
    float *ckpt_pos, *ckpt_yaw;           /* 0x57a0e8 [3] / 0x57a0f4 where a continue resumes */
    float *diff_mul;                      /* 0x57a144 by difficulty (0x5305a0) */
    int32_t *ta_on;                       /* 0x579cf0 time attack */
    uint8_t *ta_sword;                    /* 0x577cf5 the sword the time attack started with */
    uint32_t *ta_now, *ta_split;          /* 0x577cfc / 0x577cf8 */
    const uint8_t *fade_bgm;              /* 0x577d04 the music fades out with the map change */
    uint8_t *loaded;                      /* 0x577cf4 set after every change (0x43fac0 reads it) */
    uint8_t *unk_5a1d40;                  /* 0x5a1d40 */
    char *label;                          /* 0x5a1d50 a script label (emptied) */
    const uint32_t *def_tex;              /* 0x5780f8 [3] the renderer's special textures, by default (→ 0x5e2784,
                                           * 0x5e2788, 0x5e2780) */
    void *regions;                        /* 0x579708 (0x4397e0 / 0x4391e0) */
    gfog *fog;                            /* 0x5797b8 */
    void *zones;                          /* 0x57980c (0x43aaa0) */
    aso_file *aso;                        /* 0x57bfb8 [ASO_N] */
    gplayer **player;                     /* 0x578a80 */
} gload_refs;
extern gload_refs g_gload;

typedef struct gload_calls {              /* the unported callees, one per retail call site (rhost: retail call gates) */
    void (*fade_load)(int32_t ms, int32_t all);   /* 0x4406a7 → 0x4d54f0 (the sounds faded out) */
    void (*fade)(int32_t ms, int32_t all);        /* 0x4406e7 → 0x4d54f0 */
    void (*regions_reset)(void *m);       /* 0x4407b0 → 0x4397e0 (thiscall; 64 virtual resets) */
    void (*region0)(void *m);             /* 0x4407ba → 0x4391e0 (thiscall; region 0's slot 0) */
    void (*fog_reset)(gfog *m);           /* 0x4407c4 → 0x43b290 (thiscall; 16 virtual resets) */
    void (*zones_reset)(void *m);         /* 0x440807 → 0x43aaa0 (thiscall; 32 virtual resets) */
    int32_t (*map_load)(void);            /* 0x440878 → 0x43fac0 */
    void (*tex_sweep)(void);              /* 0x4408a0 → 0x4dc250 (unreferenced textures released) */
} gload_calls;
extern gload_calls g_gload_calls;

extern const float gload_diff_mul[3];     /* .rdata 0x5305a0 (checked = retail at rhost startup) */

int32_t gload(void);                                              /* FUN_004405c0 (cdecl) */
void gload_ckpt(void);                                            /* FUN_004457f0 (cdecl) */
uint32_t fpu_setup(void);                                         /* FUN_00406760 */
void fog_param(float *p, uint32_t rgb, float a, float b, float c);   /* FUN_0043b2d0 (thiscall, retn 10h) */
int32_t fog_slot(gfog *m);                                        /* FUN_0043b210 (thiscall) */
void fog_put(gfog *m, const float *p);                            /* FUN_0043b340 (thiscall, retn 4) */
