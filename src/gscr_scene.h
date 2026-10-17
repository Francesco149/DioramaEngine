/* gscr_scene.h — the scene files the event scripts load into the current map (.\game\g_scene.cpp: the interpreter 0x491660's)
 * and their helpers: the map objects "<dir><name>.sob" (0x43ecd0: GoSkyBox 0x497f80 / GoMesh 0x48f090 made and set up — the
 * set-ups 0x497bd0 / 0x48f1c0 retail call gates —, a mesh's collision volume 0x48ec70, the save point's effect), the map
 * effects ".sef" (0x43f110), the exits ".sen" (0x4402c0: RegionEntry set up 0x43aad0 and added 0x43b070 / 0x43ae30, its
 * map looked up 0x440b30), the warp script by the player's quadrant (0x42e4f0); the path helpers 0x4c3640 / 0x4c3c20, the box
 * order 0x4c6580, the angle wrap 0x445700, the animation controller's constructor 0x4e8ae0. Retail globals behind pointers
 * (also gload.h g_gload.visit / g_gmapload.maps, gregion.h g_genv.entries, gobj.h's pools); the callees with retail call gates
 * under rhost one pointer per call site; tools/rhost binds both (rh_gscrb.inc). */
#pragma once
#include <stdint.h>
#include "gobj.h"
#include "gregion.h"
#include "unpack.h"

struct ranim_ctl;

typedef struct gscr_scene_refs {          /* retail addresses in the comments */
    const uint32_t *nmaps;                /* 0x578bf8 the map records' count (g_gmapload.maps: 232 bytes each) */
    uint32_t *sky_seq;                    /* 0x5a1d48 GoSkyBox's id sequence */
    const gobj_vt *vt_sky;                /* .rdata 0x5337e4 GoSkyBox's vtable (0x426bf0, 0x497b50, 0x4981a0) */
    uint32_t *mesh_seq;                   /* 0x5a1d2c GoMesh's id sequence */
    const gobj_vt *vt_mesh;               /* .rdata 0x5334c8 GoMesh's vtable (0x426bf0, 0x48f1a0, 0x48f8d0) */
    const void *vt_entry;                 /* .rdata 0x52ff54 RegionEntry's vtable (0x43b110: gregion.c gentry_reset) */
    const uint8_t *ta_unset;              /* 0x578c12 no time-attack time yet (rhud.h) */
    const int32_t *hits;                  /* 0x579d10 the player's own hits on actors (gdamage.h) */
    gplayer *const *player;               /* 0x578a80 */
} gscr_scene_refs;
extern gscr_scene_refs g_gscr_scene;

typedef void *gscr_load_fn(unpack_buf *u, uint32_t *hdr, const char *name, uint32_t magic, uint32_t ver, uint32_t size,
                           int32_t missing_ok);   /* 0x43d210 (ECX u, EDX hdr; 5 on the stack, cdecl: gactnew.c scene_file_load) */
typedef void *gscr_fx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                         const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (fx_spawn) */
typedef struct gscr_scene_calls {         /* one per retail call site (rhost: gates / the ported callees' contexts; frame: the
                                           * function's entry ESP − it = the ESP before the site's argument pushes) */
    /* 0x43ecd0 (SEH, sub 164h, 4 pushes, cookie: 0x184) */
    gscr_load_fn *sob_load;               /* 0x43ed6c → 0x43d210 (− 0x198: sprintf's 5 arguments still pushed) */
    void (*sob_free)(unpack_buf *u);      /* 0x43edbf → 0x4c1de0 (thiscall: scene_file_free; − 0x184) */
    void (*sky_setup)(void *sky, int32_t a, const uint8_t *rec, const float *scale);   /* 0x43ee47 → 0x497bd0 (thiscall, retn
                                           * 0Ch: GoSkyBox's set-up from the record; − 0x184) */
    void (*mesh_setup)(void *mesh, const char *model, const float *pos, const float *scale, const float *rot, uint32_t flags,
                       int32_t type, int32_t a, const uint8_t *b, const uint8_t *c, const uint8_t *d);   /* 0x43eecf → 0x48f1c0
                                           * (thiscall, retn 28h: GoMesh's set-up; − 0x184) */
    gscr_fx_fn *sob_fx;                   /* 0x43f09c → 0x429a20 (fx_spawn, ported: the save point's effect 198; − 0x184) */
    void (*sob_free2)(unpack_buf *u);     /* 0x43f0d7 → 0x4c1de0 (− 0x184) */
    /* 0x43f110 (SEH, sub 130h, 4 pushes, cookie: 0x150) */
    gscr_load_fn *sef_load;               /* 0x43f1a4 → 0x43d210 (− 0x164) */
    void (*sef_free)(unpack_buf *u);      /* 0x43f1fb → 0x4c1de0 (− 0x150) */
    gscr_fx_fn *sef_fx;                   /* 0x43f275 → 0x429a20 (fx_spawn, ported; − 0x150) */
    void (*sef_free2)(unpack_buf *u);     /* 0x43f2a9 → 0x4c1de0 (− 0x150) */
    /* 0x4402c0 (SEH, sub 858h, 4 pushes, cookie: 0x878) */
    gscr_load_fn *sen_load;               /* 0x44035d → 0x43d210 (− 0x88C) */
    void (*sen_free)(unpack_buf *u);      /* 0x4403b7 → 0x4c1de0 (− 0x878) */
    void (*sen_free2)(unpack_buf *u);     /* 0x440504 → 0x4c1de0 (− 0x878) */
    void (*sen_free3)(unpack_buf *u);     /* 0x4405a5 → 0x4c1de0 (− 0x878: the full entry table's way out) */
    /* 0x42e4f0 (sub 0Ch, a cookie: 0xC) */
    void *(*warp_start)(const char *name, int32_t quiet, int32_t a, int32_t b, int32_t raw);   /* 0x42e560 → 0x43e070
                                           * (gscript.c script_start; − 0x1C: sprintf's 4 arguments still pushed) */
    void (*warp_rec)(void);               /* 0x42e568 → 0x49eef0 (the time attack's record: Steam's leaderboard; − 0xC) */
    void (*warp_rec2)(void);              /* 0x42e56d → 0x49efa0 (− 0xC) */
} gscr_scene_calls;
extern gscr_scene_calls g_gscr_scene_calls;

void path_slashes(char *s);                                            /* FUN_004c3640 (cdecl) */
void path_dir(char *s, char sep);                                      /* FUN_004c3c20 (cdecl) */
void box_order(float *box);                                            /* FUN_004c6580 (cdecl) */
float deg_wrap_rad(float deg);                                             /* FUN_00445700 (cdecl; st0) */
const void *map_find(const char *name, int32_t slash);                 /* FUN_00440b30 (cdecl) */
void anim_ctl_new(struct ranim_ctl *c);                                /* FUN_004e8ae0 (thiscall; EAX c) */
void *sky_new(void *o);                                                /* FUN_00497f80 (thiscall: GoSkyBox's constructor; EAX o) */
void *mesh_new(void *o);                                               /* FUN_0048f090 (thiscall: GoMesh's constructor; EAX o) */
void mesh_coll_set(void *m, int32_t cyl, float r, float h, const float *ofs);   /* FUN_0048ec70 (thiscall, retn 10h) */
int32_t map_objs_load(const char *name);                               /* FUN_0043ecd0 (cdecl; EAX 0) */
int32_t map_fx_load(const char *name);                                 /* FUN_0043f110 (cdecl; EAX 0) */
void region_bounds(void *r, const float *lo, const float *hi, const float *at, float ang);   /* FUN_0043ae30 (thiscall, retn
                                                                                              * 10h) */
void gentry_setup(gentry *e, int32_t idx, int32_t kill, const char *mode, const char *dir, int32_t map, const float *pos,
                  float yaw, int32_t arg, int32_t kind);                /* FUN_0043aad0 (thiscall, retn 24h) */
uint8_t gentries_add(gentries *m, const gentry *t, const float *lo, const float *hi, const float *at, float ang, uint8_t keep);
                                                                       /* FUN_0043b070 (thiscall, retn 18h; AL) */
int32_t map_exits_load(const char *name);                              /* FUN_004402c0 (cdecl; EAX 0 / 0x80004005) */
void scr_warp(void);                                                   /* FUN_0042e4f0 */
