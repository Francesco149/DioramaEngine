/* gload.h — the map change (retail `0x4405c0`, run by the frame glue's bit 0 before the next update): a continue's
 * checkpoint restored, the map's per-visit state reset, the regions reset (gregion.h), the archive tables swept
 * around the map load `0x43fac0` (map_load), the checkpoint taken after a load (`0x4457f0`).
 * Retail layout behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "ani.h"
#include "rhud.h"
#include "gregion.h"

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
    uint8_t unk_944[0x1c];
    float shake_amp[3];                   /* 0x579960 the camera shake's amplitude by axis */
    float unk_96c[3];                     /* 0x57996c the shake: added to the camera's offset while unk_978 (0x439580); each
                                           * frame amp × (2 random − 1) (0x438230) */
    int32_t unk_978;                      /* 0x579978 frames of shake left */
    uint32_t unk_97c;                     /* 0x57997c (0x30ff9000 after a change; 0x442af0 reads it) */
    uint8_t unk_980, unk_981;             /* 0x579980 the transition's draw (gfade), taken from unk_981 each frame */
    uint8_t wave_on;                      /* 0x579982 */
    uint8_t lantern_on;                   /* 0x579983 the catastrophe mode's lantern light */
    uint8_t unk_984;                      /* 0x579984 a frame countdown */
    uint8_t unk_985[7];
    float unk_98c;                        /* 0x57998c a clock (→ the water shaders' time) */
    float wave_t, wave;                   /* 0x579990 the wind's driver, its phase (→ the wind shaders' time) */
    float lantern_t, lantern;             /* 0x579998 the lantern's flicker phase, its strength toward 1 */
    float unk_9a0, unk_9a4;               /* 0x5799a0 the scroll's two terms (→ VS c3.xy) */
    uint32_t unk_9a8;                     /* 0x5799a8 its c3.z (a dword; 0: none) */
    float unk_9ac, unk_9b0;               /* 0x5799ac their rates (0.0005, 0.00015 after a change) */
    uint32_t unk_9b4;                     /* 0x5799b4 */
} gvisit;

typedef struct aso_file {                 /* 16 bytes: an .aso archive's slot (ctor 0x445610: id −1, the rest 0) */
    int32_t id;                           /* +0x00 */
    uint8_t *data;                        /* +0x04 new[] (0x401e90 loads "data\ani\%s.aso") */
    uint32_t unk_8[2];
} aso_file;
#ifdef DE_GAME_YSF
#define ASO_N 176                         /* 0x5c7d10, the names 0x58e880 */
#else
#define ASO_N 165                         /* the table 0x57bfb8 (0x5299a0 constructs it) */
#endif

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(gvisit, map) == 0x64 && __builtin_offsetof(gvisit, unk_978) == 0xac, "gvisit");
_Static_assert(__builtin_offsetof(gvisit, unk_98c) == 0xc0 && sizeof(gvisit) == 0xec, "gvisit");
_Static_assert(__builtin_offsetof(gvisit, shake_amp) == 0x94 && __builtin_offsetof(gvisit, lantern) == 0xd0, "gvisit");
_Static_assert(sizeof(aso_file) == 16, "aso_file");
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
    gcams *regions;                       /* 0x579708 the camera regions */
    gfog *fog;                            /* 0x5797b8 the fog zones */
    gentries *zones;                      /* 0x57980c the entries */
    aso_file *aso;                        /* 0x57bfb8 [ASO_N] */
    gplayer **player;                     /* 0x578a80 */
} gload_refs;
extern gload_refs g_gload;

typedef struct gload_calls {              /* the unported callees, one per retail call site (rhost: retail call gates) */
    void (*fade_load)(int32_t ms, int32_t all);   /* 0x4406a7 → 0x4d54f0 (the sounds faded out) */
    void (*fade)(int32_t ms, int32_t all);        /* 0x4406e7 → 0x4d54f0 */
    void (*tex_sweep)(void);              /* 0x4408a0 → 0x4dc250 (unreferenced textures released) */
} gload_calls;
extern gload_calls g_gload_calls;

extern const float gload_diff_mul[3];     /* .rdata 0x5305a0 (checked = retail at rhost startup) */

typedef struct gmapload_refs {            /* the map load's state outside the game block (retail addresses in the comments) */
    int32_t *chain;                       /* 0x5676f8 a map the region load chains to (−1: none) */
    uint8_t *no_exit;                     /* 0x577d05 */
    uint8_t *fade_bgm;                    /* 0x577d04 */
    uint8_t *const *maps;                 /* 0x578bfc the map records (232 bytes: +2 the light set, +3 the music, +4 the
                                           * directory, "s_02\\s_020c\\") */
    const uint32_t *nkinds;               /* 0x577cec the actor kinds' records (g_gobj.actor_kinds) */
    float *znear, *zfar;                  /* 0x5777c4 / 0x577cd8 the clip range (1 / 500 on a load) */
    const int32_t *busy_a, *busy_b;       /* 0x5a1d38 / 0x5a1d3c (both 0: a map without a player places one) */
    int32_t *bgm;                         /* 0x578c14 the music playing (0: none) */
    const uint8_t *unk_5676ac;            /* 0x5676ac the light set goes to 0x4d5d90 */
    uint32_t *hud_color;                  /* 0x578a78 the HUD overlay's colour … */
    float *hud_alpha;                     /* 0x578a74 … and alpha (white, 0 unless the HUD stays on) */
} gmapload_refs;
extern gmapload_refs g_gmapload;

typedef struct gmapload_calls {           /* the callees, one per retail call site (rhost: retail call gates) */
    void *(*demo_new)(void *o, int k);    /* 0x43fdb5 (title) 0x43fe0c 0x43fe64 0x43fea9 0x43fef1 0x43ff39 0x43ff81 (demo k)
                                           * → 0x498350 (thiscall: GoWndDemo's constructor) */
    void (*demo_start)(void *o, const char *map, int32_t k);   /* 0x43fe2c → 0x498da0 (thiscall) */
    void (*title_start)(void *o, const char *map);             /* 0x43fdd4 → 0x499520 (thiscall) */
    void (*snd_fade)(int32_t ms, int32_t all);                 /* 0x43fd57 → 0x4d54f0 */
    void *(*xx_new)(void *o);             /* 0x440025 → 0x4a12e0 (xx_new, ported; thiscall: GoXx's
                                           * constructor) */
    void (*xx_setup)(void *o, const float *v);   /* 0x4400fa → 0x4a4070 (gscr_xx.c xx_climb_setup, ported; thiscall: 11 floats) */
    void (*place)(gvisit *v, float yaw);  /* 0x440128 → 0x43f4a0 (gactnew.c player_place: the player placed at the entrance) */
    void (*u4c03c0)(void);                /* 0x440151 → 0x4c03c0 */
    void (*u4d5d90)(const void *p);       /* 0x440223 → 0x4d5d90 (snd_env_set, ported: the light set and its scale, 8 bytes) */
} gmapload_calls;
extern gmapload_calls g_gmapload_calls;

int32_t gload(void);                                              /* FUN_004405c0 (cdecl) */
int32_t map_load(void);                                           /* FUN_0043fac0 (cdecl) */

typedef struct gbgm {                     /* 20 bytes: a music record (the game's data) */
    uint8_t unk_0[0x10];
    int32_t id;                           /* +0x10 */
} gbgm;
typedef struct gbgm_refs {
    const uint8_t *music_on;              /* 0x5676aa the music plays (no sound: nothing to fade or start) */
    const uint32_t *nbgm;                 /* 0x578a8c */
    gbgm *const *bgms;                    /* 0x578a94 [nbgm] */
} gbgm_refs;
extern gbgm_refs g_gbgm;
typedef struct gbgm_calls {               /* the unported callees, one per retail call site (rhost: retail call gates) */
    void (*fade)(int32_t ms);             /* 0x43df52 → 0x4d4e30 (the music fades out) */
    void (*play)(const gbgm *b, int32_t a, int32_t b2);   /* 0x43df7e → 0x4d50a0 */
    void (*missing)(int32_t id);          /* 0x43dfa0.. retail throws RuntimeError "Bgm_Play" */
} gbgm_calls;
extern gbgm_calls g_gbgm_calls;
gbgm *bgm_find(int32_t id);                                       /* FUN_0043d1d0 (cdecl) */
void bgm_play(int32_t id, int32_t a);                             /* FUN_0043df10 (cdecl): −1 the map's music, 0 none */
void map_dir(char *dst, const char *path);                        /* FUN_0043d020 (cdecl): a path's last directory */
void gload_ckpt(void);                                            /* FUN_004457f0 (cdecl) */
uint32_t fpu_setup(void);                                         /* FUN_00406760 */
