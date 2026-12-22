/* ysf/scene.h — game/g_scene.cpp: a map's files (objects, effects, fog, cameras, exits, actors), the music by number, the script start. */
#pragma once
#include "gactnew.h"
#include "gload.h"
#include "gregion.h"
#include "unpack.h"
#include "win32.h"

typedef struct yscene_refs {
    const uint8_t *music_on, *voice_on;   /* 0x57d4be, 0x57d4c0 */
    const int32_t *bgm_pack;              /* 0x57d4c4 the music's other recordings: 1 "p", 2 "x", 3 up "c" at the name's end */
    const uint32_t *voice_vol;            /* 0x57c7d0 not 0 */
    const uint32_t *n_bgm;                /* 0x5945ec */
    gbgm *const *bgms;                    /* 0x5945f4 */
    const int32_t *bgm_kept;              /* 0x5c5ce0 the number kept in the game's block */
    int32_t *bgm_now;                     /* 0x5c1f80 */
    int32_t *chain;                       /* 0x57e6bc */
    const int32_t *map;                   /* 0x5c4238 */
    int32_t *unk_940;                     /* 0x5c4248 */
    const float *spawn;                   /* 0x5c41d4 [4] the visit's: the place, the yaw */
    const int32_t *spawn_arg;             /* 0x5c41e4 */
    const char *mode;                     /* 0x5c41e8 */
    uint32_t *n_save;                     /* 0x594ee8 the save points' GoXx (sub 18) */
    const uint8_t *save_light;            /* 0x591290 */
    struct rcursor *cursor;               /* 0x5c2260 */
    gplayer **player, **subject;          /* 0x5945dc, 0x5945d8 */
    const void *vt_entry;                 /* .rdata 0x55acd8 */
    float *clip;                          /* 0x593708 [2] near, far as asked */
    float *z_near, *z_far;                /* 0x5b6308, 0x5b6304 */
    float *z_range;                       /* 0x5b6300 */
    float *z_near2, *z_far2;              /* 0x5b62f8 + 0.005, 0x596104 + 0.015 */
} yscene_refs;
extern yscene_refs g_yscene;
typedef struct yscene_calls {             /* the unported callees by call site */
    void *(*sky_new)(void *o);                                                     /* 0x4be5b0 */
    void (*sky_setup)(void *sky, const char *rec);                                 /* 0x4be6e0 */
    struct gxx *(*xx_new)(void *o);                                                /* 0x4e25a0 */
    struct gxx *(*xx_new2)(void *o);
    void (*pl_init)(gplayer *a, int32_t id, int32_t kind, int32_t v64, int32_t v68, int32_t v6c);    /* 0x42d730 */
    void (*act_init)(gplayer *a, int32_t id, int32_t kind, int32_t v64, int32_t v68, int32_t v6c);
    void (*pl_at)(gplayer *a, const float *p, float yaw);                          /* 0x42e080 */
    void (*act_at)(gplayer *a, const float *p, float yaw);
    void (*path_set)(gplayer *a, const float *pts, uint32_t n, const float *extra);   /* 0x430890 */
    const float *(*path_pick)(gplayer *a);                                         /* 0x4308f0 */
    void (*script_setup)(void *s, const char *path, const char *name, uint32_t n, const uint32_t *args);   /* 0x4b61e0 */
    void (*script_run)(void *s);                                                   /* 0x4b63c0 */
} yscene_calls;
extern yscene_calls g_yscene_calls;

void *yscene_load(unpack_buf *u, uint32_t *hdr, const char *name, uint32_t magic, uint32_t size, uint8_t missing_ok);   /* YSF_00423030 */
void ybgm_play(int32_t id, int32_t loop);                              /* YSF_00423240 */
void yvoice_say(const char *name, int32_t vol);                        /* YSF_00423400 */
void ybgm_stop(int32_t ms);                                            /* YSF_00423470 */
void yscene_chain(const char *dir);                                    /* YSF_00423490 */
int32_t ymap_objs(const char *name);                                   /* YSF_00423550 */
int32_t ymap_fx(const char *name);                                     /* YSF_00423a40 */
int32_t ymap_fog(const char *name);                                    /* YSF_00423c30 */
int32_t ymap_cams(const char *name);                                   /* YSF_00423ed0 */
int32_t ymap_exits(const char *name);                                  /* YSF_00424050 */
void yplayer_place(const float *pos, float yaw);                       /* YSF_00424360 */
int32_t ymap_actors(const char *name);                                 /* YSF_00424510 */
int32_t ymap_sbe(const char *name);                                    /* YSF_00424850 */
void yclip_set(float n, float f);                                      /* YSF_004249d0 */
void *yscript_start(const char *name, int32_t quiet, uint32_t n, const uint32_t *args, int32_t raw);   /* YSF_00424a20 */
gobj *ymesh_find(const char *name);                                    /* YSF_00425550 */
