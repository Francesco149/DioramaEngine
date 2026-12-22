/* gupdate.h — the game's update (retail 0x438230, once per sub-step from 0x4390c0): the pause and follow flags, the
 * frame's BeginScene and scene reset, the time attack's clock, the scripts, the screen effects (radial blur, fade,
 * camera shake, the wind's wave), the frame's render state (0x4dd770), the HUD's objects, the windows, the HUD
 * overlay's fade, the meshes' pre-pass, the camera's subject, the catastrophe mode's lantern light, the scroll and the
 * scene lights from the save block, then every pool's objects' virtual update (slot 2) and the HUD's draw records.
 * Retail globals behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "gobj.h"
#include <d3d9.h>

typedef struct gupdate_refs {             /* where its inputs live (retail addresses in the comments) */
    uint8_t *paused, *paused2;            /* 0x577d07 / 0x577d06 the update is frozen (0x578c08); 0x577d06 also while
                                           * 0x5a1d3c */
    uint8_t *follow;                      /* 0x578c00 this sub-step draws (the pacer's sub-step count is 1) */
    uint8_t *active;                      /* 0x577d02 follow, or the environment on */
    const uint8_t *b5799b8;               /* 0x5799b8 (→ the scene's unk_2a8) */
    int32_t *frames;                      /* 0x579d0c frames run */
    int32_t *ta_on;                       /* 0x579cf0 time attack (2: start it, 0x4a0a20) */
    const int32_t *ta_run;                /* 0x579cf4 its clock runs */
    const float *hp;                      /* 0x579a6c the player's HP (pstate.stats) */
    uint32_t *ta_now, *ta_split;          /* 0x577cfc / 0x577cf8 */
    float *blur, *blur_rate;              /* 0x579950 / 0x579954 the radial blur toward 0 or 1 */
    float *fade, *fade_rate;              /* 0x579948 / 0x57994c the layer-12 fade */
    float *hud_alpha;                     /* 0x578a74 the HUD overlay's alpha … */
    uint32_t *hud_color;                  /* 0x578a78 … as its colour */
    const float *hud_dim;                 /* 0x57a10c the overlay's target is 1 − this … */
    const int32_t *hud_on;                /* 0x579cd0 … (0 while this is 0) */
    const uint8_t *fade_bgm;              /* 0x577d04 the music fades out: the pools between freeze */
    const uint8_t *lantern_on;            /* 0x5da36a the lantern lights (the alt-light shaders) */
    const uint8_t *scroll_on;             /* 0x5da369 */
    const uint32_t *equip_flags;          /* 0x579a0c bit 8: the brighter lantern (no draw record) */
    uint32_t *zero3;                      /* 0x578054 [3] cleared each update */
    const uint8_t *hud_extra;             /* 0x5676ae renderer.ShowFPS: the FPS record (1: "FPS: n"; else + the device) */
    void *obj578c18;                      /* 0x578c18 the cursor (rcursor.h; 0x4352c0's object) */
    void (*cb_lantern)(drawrec *r, uint32_t arg);   /* the lantern's draw: 0x437f50 (lantern_draw; rhost: retail's address, an
                                           * entry hook) */
    void (*cb_hud)(drawrec *r, uint32_t arg);       /* the HUD's: 0x437d30 (rhud.c hud_task) */
    void (*cb_hud2)(drawrec *r, uint32_t arg);      /* 0x437440 (rhud.c fps_draw) */
} gupdate_refs;
extern gupdate_refs g_gupdate;

typedef struct gupdate_calls {            /* the callees, one per retail call site (rhost: retail call gates) */
    void (*ta_start)(void);               /* 0x438300 → 0x4a0a20 */
    void (*vupdate)(gobj *o, uint32_t site);   /* an object's virtual update `call [vt+8]` at retail call site `site` (the
                                           * port's own build: its vtable's slot 2) */
} gupdate_calls;
extern gupdate_calls g_gupdate_calls;

/* the virtual-update call sites, in order (rhost gates and scrubs them) */
enum { GU_SCRIPT, GU_WNDZZZ, GU_DIALOG, GU_WNDTEXT, GU_WNDMAIN2, GU_WNDSHOP2, GU_WNDDEMO, GU_SUBJECT, GU_ACTOR, GU_XX, GU_BOSS1,
       GU_BOSS2, GU_BOSS3, GU_BOSS4, GU_BOSS5, GU_BOSS7, GU_BOSS8, GU_MESH, GU_SKYBOX, GU_LOCUS, GU_POPUP, GU_EMOTION, GU_EFFECT,
       GU_PARTICLE, GU_SITES };
extern const uint32_t gupdate_sites[GU_SITES];   /* their retail VAs (the `call` instructions) */

typedef struct gmeshobj {                 /* GoMesh's fields its pre-pass, transform and the ray casts use */
    uint8_t unk_000[0x20];
    D3DMATRIX xform;                      /* +0x020 its local transform: row 3 the position (GoBase pos) */
    D3DMATRIX pre;                        /* +0x060 */
    uint8_t unk_0a0[0xc0];
    D3DMATRIX world;                      /* +0x160 pre × xform */
    D3DMATRIX world_inv;                  /* +0x1A0 */
    uint8_t unk_1e0[0xdc];
    uint8_t collides;                     /* +0x2BC its collision objects are live (the casts and dispatchers check it) */
    uint8_t unk_2bd[3];
    uint8_t cast_c;                       /* +0x2C0 0x437bd0 casts at col_c */
    uint8_t cast_b;                       /* +0x2C1 0x437970 casts at col_b */
    uint8_t cast_a;                       /* +0x2C2 0x437aa0 casts (0x437020 sweeps) at col_a */
    uint8_t identity;                     /* +0x2C3 world is the identity */
    uint8_t unk_2c4[4];
    float vel[3];                         /* +0x2C8 */
    uint8_t unk_2d4[0x11c];
    float target[3];                      /* +0x3F0 homing toward it … */
    float reach;                          /* +0x3FC … while its squared distance is above this (0: not homing) */
    float speed;                          /* +0x400 */
#ifdef DE_GAME_YSF                        /* + 0x10 from here on at the latest */
    uint8_t unk_404[0x24];
#else
    uint8_t unk_404[0x14];
#endif
    struct gmeshcol *col_a;               /* +0x418 its collision objects (gcast.h gmeshcol; 0: none) … */
    uint8_t unk_41c[0x10];
    struct gmeshcol *col_b;               /* +0x42C */
    uint8_t unk_430[0x10];
    struct gmeshcol *col_c;               /* +0x440 */
} gmeshobj;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(gmeshobj, world) == 0x160 && __builtin_offsetof(gmeshobj, identity) == 0x2c3, "gmeshobj");
_Static_assert(__builtin_offsetof(gmeshobj, target) == 0x3f0 && __builtin_offsetof(gmeshobj, speed) == 0x400, "gmeshobj");
#ifdef DE_GAME_YSF
_Static_assert(__builtin_offsetof(gmeshobj, col_a) == 0x428 && __builtin_offsetof(gmeshobj, col_b) == 0x43c &&
               __builtin_offsetof(gmeshobj, col_c) == 0x450, "gmeshobj (collision)");
#else
_Static_assert(__builtin_offsetof(gmeshobj, collides) == 0x2bc && __builtin_offsetof(gmeshobj, cast_a) == 0x2c2 &&
               __builtin_offsetof(gmeshobj, col_a) == 0x418 && __builtin_offsetof(gmeshobj, col_b) == 0x42c &&
               __builtin_offsetof(gmeshobj, col_c) == 0x440 && sizeof(gmeshobj) == 0x444, "gmeshobj (collision)");
#endif
#endif
extern const float *g_identity;           /* retail .data 0x569ae0: the identity matrix */

typedef struct gmesh_refs {               /* GoMesh's update's inputs (retail addresses in the comments) */
    const uint8_t *paused;                /* 0x577d07 */
    const uint8_t *whole;                 /* 0x578c01 */
    const uint8_t *follow;                /* 0x578c00 */
    void (*cb)(drawrec *r, uint32_t arg); /* the records' callback: mesh_draw (rhost: retail's 0x48f050, an entry hook) */
} gmesh_refs;
extern gmesh_refs g_gmesh;
struct ranim_ctl;                         /* ranimstep.h */
typedef struct gmesh_calls {              /* one per retail call site (rhost: the wrappers check the context, count) */
    void (*anim_step)(struct ranim_ctl *c, float dt);   /* 0x48f900 → 0x4e8850 (anim_step, ported; thiscall on the mesh's
                                           * controller +0x2E0) */
    void (*anim_pose)(struct ranim_ctl *c, const D3DMATRIX *xform, const D3DMATRIX *pre);   /* 0x48f823 → 0x4e8a00
                                           * (anim_ctl_pose, ported) */
    void (*draw_now)(drawrec *r, uint32_t m);   /* 0x48f75c → 0x48f050 (mesh_draw, ported; cdecl, r 0) */
} gmesh_calls;
extern gmesh_calls g_gmesh_calls;
typedef struct gparticle_calls {          /* GoParticle's update's unported callees, one per retail call site (rhost: gates) */
    void (*step)(void *sys, void *p);     /* 0x48ff7e → 0x42a760 (gparticle.c particle_step, ported; thiscall, ECX its system
                                           * +0x160; rhost: its entry context) */
    void (*u48fe50)(void *p);             /* 0x48ffd3 → 0x48fe50 (particle_sweep, ported; thiscall; rhost: its entry context) */
    void (*hit)(void *a, void *p, const float *at, float r);   /* 0x49008a → 0x46f0a0 (its attack's hit test) */
    int32_t (*hit2)(void *o, int32_t a, const void *b, const void *c);   /* 0x48ff2c (in 0x48fe50) → 0x48fb20 (gdamage.c
                                           * particle_hit, ported; thiscall, retn 0Ch; rhost: its entry context) */
} gparticle_calls;
extern gparticle_calls g_gparticle_calls;
typedef struct glantern_refs {            /* the lantern's draw's inputs (retail addresses in the comments) */
    struct gplayer *const *players;       /* 0x578a80 [3] */
    IDirect3DBaseTexture9 *const *tex;    /* 0x5780cc its texture */
    const float *phase;                   /* 0x579998 gvisit.lantern_t the flicker phase */
    const uint8_t *on;                    /* 0x5da36a the lantern lights */
    const uint32_t *equip;                /* 0x579a0c bit 8 */
} glantern_refs;
extern glantern_refs g_glantern;
void lantern_draw(drawrec *r, uint32_t arg);   /* FUN_00437f50 (cdecl draw callback; FUN_00435920 inlined: fsin) */
void particle_update(void *p);            /* FUN_0048ff70 (thiscall: GoParticle's virtual update) */
void particle_sweep(void *p);             /* FUN_0048fe50 (thiscall: its move cast at the meshes' col_c) */
void obj_dec_counts(void *o);             /* FUN_00448da0 (thiscall: +0xCC records of 8 bytes at +0xD0, each count > 0 −1) */
void mesh_update(gmeshobj *m);            /* FUN_0048f8d0 (thiscall: GoMesh's virtual update) */
void mesh_draw(drawrec *r, uint32_t m);   /* FUN_0048f050 (cdecl: GoMesh's records' callback; r unread) */
void mesh_xform(gmeshobj *m);             /* FUN_0048efd0 (thiscall) */
void mesh_home(gmeshobj *m);              /* FUN_004362f0 (thiscall: the meshes' pre-pass) */
void game_update(void);                   /* FUN_00438230 */
