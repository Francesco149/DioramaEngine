/* gactnew.h — GoActor's creation and placement: the constructor 0x449c80 (GoBase class 1 from the actor pool 0x559d38, vtable
 * .rdata 0x530ca4, +0x160..+0x977 zero), the kind's init 0x449d20 (its 128-byte record in 0x578bf0: the volume, the stats'
 * base, the flags by kind, the sprite channel 0x449b20 → 0x4042c0 and the first of a kind's preloads 0x449050), the script id
 * 0x43ec30, the spawns (a child of an actor 0x453e80 — the enemy routines' —, one at a point 0x453bf0), the player's placement
 * 0x43f4a0 (the map load's) and a map's .sct placements 0x43f670 (the interpreter's), with their small callees (the kind by
 * name 0x440ac0, the patrol points 0x448fb0 / 0x44b650, the cursor turned to the player's yaw 0x434c40, the effect preload
 * 0x443270, GoXx sub 21's set-up 0x4a7610, the scene file's load 0x43d210 / release 0x4c1de0, the .aso file's load 0x401e90 /
 * 0x4017b0 — the port's own build's, as gplstate.c aso_get's default); also the port's own build's GoActor vtable: the
 * deleting destructor 0x4498a0, the destructor 0x448e20, the channel's release 0x402390. Each C++ `new`
 * wraps a constructor in an SEH try whose catch only frees the slot (0x43dc40 / 0x403a60); the constructors cannot throw
 * here, so the port has no unwind. Retail globals behind pointers (also gobj.h g_gobj — the pool, the kinds, 0x579bfc —,
 * gai.h g_gai — the id counter 0x56ec80, the enemy records 0x578a9c —, gload.h g_gload / g_gmapload, genemy_c.h boss_on,
 * pstats.h g_ps); the unported callees and the ported ones whose gates need their context one pointer per call site;
 * tools/rhost binds both (rh_gactnew.inc). */
#pragma once
#include <stdint.h>
#include "ani.h"
#include "gload.h"
#include "gobj.h"
#include "gregion.h"
#include "gxx.h"
#include "rcursor.h"
#include "unpack.h"

typedef struct gakind {                   /* 128 bytes: an actor kind's record (0x578bf0 by GoActor +0x164; 0x440ac0 by name) */
    char name[0x30];                      /* +0x00 "CAST_ADOL" … (strcmp) */
    float coll_r;                         /* +0x30 → coll.r */
    float radius;                         /* +0x34 × 0.9 → radius */
    float base;                           /* +0x38 + 0.075 → unk_408 */
    float shadow;                         /* +0x3C → shadow_size */
    float cull_r;                         /* +0x40 → cull_r */
    float hover;                          /* +0x44 → unk_4d8; above 0: unk_46f (no gravity) */
    float speed;                          /* +0x48 → speed, unk_4d0 */
    float knock;                          /* +0x4C → knock_k */
    float jump;                           /* +0x50 → jump_v */
    float centre_h;                       /* +0x54 → centre_h */
    float coll_h;                         /* +0x58 → coll.h */
    int32_t coll_cyl;                     /* +0x5C → coll.cyl */
    int32_t kind;                         /* +0x60 → +0x164 (the record's own index; 13 the player) */
    int32_t state;                        /* +0x64 → +0x160 (actor_update's state) */
    int32_t aso;                          /* +0x68 → +0x3A8: the motion table's .aso (the channel's, 0x4042c0; 0x449b20's archive) */
    int32_t side;                         /* +0x6C 2 the player's side, 4, 16 enemies (the volume's flags; 0x449d20's a6) */
    uint32_t live;                        /* +0x70 live actors of the kind (0x449d20 up, 0x448ed0 down) */
    int32_t hp;                           /* +0x74 max HP / HP; × 1.13 STR, × 0.615 DEF; (hp − 15) / 8 + 1 the level (≤ 60) */
    uint8_t unk_78[8];
#ifdef DE_GAME_YSF
    uint8_t unk_80[0x180];                /* Felghana's record: 0x200 bytes; only the name (+0) is read by a ported function so far */
#endif
} gakind;
#ifdef DE_GAME_YSF
#define GAKIND_SHIFT 9
#else
#define GAKIND_SHIFT 7
#endif

typedef struct gact_sct {                 /* 0x2B0 bytes: a map's .sct record (0x43f670) */
    char name[0x20];                      /* +0x000 the kind's name */
    uint8_t unk_020[0xe8];
    int32_t angle;                        /* +0x108 degrees (0x446eb0) */
    float pos[3];                         /* +0x10C */
    uint32_t npts;                        /* +0x118 the patrol points (0x448fb0: 8 at most) */
    uint8_t unk_11c[4];
    float pts[8][3];                      /* +0x120 */
    uint8_t unk_180[4];
    float when;                          /* +0x184 placed only when it truncates to the visit's spawn_arg */
    int32_t id;                           /* +0x188 the script id (0: 0x43ec30 picks one) */
    uint8_t unk_18c[0x114];
    int16_t box[4];                       /* +0x2A0 → the wander box's min z, min x, max x, max z */
    int32_t stand;                        /* +0x2A8 non-zero: wander.stand */
    uint8_t unk_2ac[4];
} gact_sct;

typedef struct gxx_ribbon {               /* GoXx sub 21 (0x4a7610's): 1 or 2 blocks of 72 segments behind an actor */
    struct gplayer *owner;                /* +0x160 */
    int32_t arg;                          /* +0x164 0: two blocks */
    uint8_t unk_168[8];
    uint32_t n;                           /* +0x170 the blocks */
    uint8_t *block;                       /* +0x174 new[] n × 0x1F94: 72 112-byte segments (+0x20 / +0x3C / +0x58 / +0x74 1.0 and
                                           * the colour, alpha 40 − 39 i / 72 truncated; +0x48 / +0x60 / +0x7C / +0x80 1.0) */
    uint32_t primed;                      /* +0x178 non-zero: every vertex set once to the first point (gxx21.c's update) */
} gxx_ribbon;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(gakind, unk_78) == 0x78 && __builtin_offsetof(gakind, coll_r) == 0x30 && __builtin_offsetof(gakind, kind) == 0x60 &&
               __builtin_offsetof(gakind, live) == 0x70 && __builtin_offsetof(gakind, hp) == 0x74, "gakind");
_Static_assert(sizeof(gact_sct) == 0x2b0 && __builtin_offsetof(gact_sct, angle) == 0x108 && __builtin_offsetof(gact_sct, pts) == 0x120 &&
               __builtin_offsetof(gact_sct, when) == 0x184 && __builtin_offsetof(gact_sct, box) == 0x2a0 &&
               __builtin_offsetof(gact_sct, stand) == 0x2a8, "gact_sct");
_Static_assert(__builtin_offsetof(gxx, u) + __builtin_offsetof(gxx_ribbon, n) == 0x170 &&
               __builtin_offsetof(gxx, u) + __builtin_offsetof(gxx_ribbon, primed) == 0x178, "gxx_ribbon");
#endif

#define ACT_PRELOAD_N 308                 /* .rdata 0x530cbc .. 0x530f24: 0x449050's id lists */
extern const uint16_t act_preload_ids[ACT_PRELOAD_N];
extern const char act_cast_adol[];        /* .rdata 0x5304b0 "CAST_ADOL" */
extern const char *const aso_names[ASO_N];   /* .data 0x5573c0 the .aso files' names (0x401e90) */

typedef struct gactnew_refs {             /* retail addresses in the comments */
    const gobj_vt *vt_actor;              /* .rdata 0x530ca4 GoActor's vtable (0x426bf0, 0x4498a0, 0x448f20) */
    gplayer **player;                     /* 0x578a80 */
    gplayer **subject;                    /* 0x578a7c the camera's subject */
    gplayer **kind82, **kind83;           /* 0x578a84 / 0x578a88 the live actor of kind 82 / 83 */
    const int32_t *visit_944;             /* 0x579944 (gvisit.unk_944, +0x78) 2: every new actor wading and under */
    rcursor *cursor;                      /* 0x578c18 */
    const int32_t *in_idx;                /* 0x5db224 the current input slot … */
    const ginput *in_slots;               /* 0x5db228 [2] (its stick's angle against the yaw) */
} gactnew_refs;
extern gactnew_refs g_gactnew;

typedef int32_t gact_init_fn(gplayer *a, int32_t id, int32_t state, int32_t kind, int32_t aso, int32_t side);   /* 0x449d20 */
typedef void gact_stats_fn(gplayer *a, uint32_t rec, uint32_t level);   /* 0x42f5e0 (genemy_c.c enemy_stats) */
typedef struct gactnew_calls {            /* one per retail call site (rhost: retail call gates, or the context a ported callee's
                                           * gates need: its entry, the running function's − the frame there − its arguments − 4) */
    /* 0x449d20: SEH, sub 0Ch, 4 pushes, cookie (0x2C) */
    void (*anim)(gplayer *a);             /* 0x44a1db → 0x449b20 (ported; its entry − 0x30) */
    /* 0x449b20: 3 pushes (0xC) */
    int32_t (*chan_init)(gchan *c, int32_t aso);   /* 0x449b4c → 0x4042c0 (ported; − 0x14) */
    aso_file *(*anim_aso)(int32_t k);     /* 0x449b73 → 0x4020a0 (gplstate.c aso_get; − 0x14) */
    ani_file *(*anim_ani)(int32_t id);    /* 0x449b7f → 0x401cd0 (ani.c ani_get; − 0x18: aso_get's argument still pushed) */
    void (*preload)(int32_t kind);        /* 0x449b8b → 0x449050 (ported; − 0x1C) */
    /* 0x4042c0: push ebp; and esp, ~7; sub esp, 544h; 3 pushes — its body ((entry − 4) & ~7) − 0x550 */
    aso_file *(*chan_aso)(int32_t k);     /* 0x4042eb → 0x4020a0 (body − 8) */
    ani_file *(*chan_ani)(int32_t id);    /* 0x4043f6 → 0x401cd0 (body − 8) */
    /* 0x449050: 4 pushes (0x10) */
    aso_file *(*pre_aso)(int32_t k);      /* 0x449495 → 0x4020a0 (− 0x18) */
    ani_file *(*pre_ani)(int32_t id);     /* 0x4494a1 → 0x401cd0 (− 0x1C) */
    /* 0x453e80 / 0x453bf0: SEH, sub 10h, 4 pushes, cookie (0x30) */
    gact_init_fn *child_init;             /* 0x453f1b → 0x449d20 (ported; − 0x48) */
    gact_stats_fn *child_stats;           /* 0x453f64 → 0x42f5e0 (− 0x40) */
    gact_init_fn *spawn_init;             /* 0x453c92 → 0x449d20 (− 0x48) */
    gact_stats_fn *spawn_stats;           /* 0x453cd5 → 0x42f5e0 (− 0x40) */
    /* 0x43f4a0: SEH, sub 10h, 3 pushes, cookie (0x2C) */
    gact_init_fn *pl_init;                /* 0x43f597 → 0x449d20 (− 0x44) */
    void (*pl_cursor)(rcursor *o, float yaw);   /* 0x43f5ed → 0x434c40 (ported; − 0x34) */
    void (*pl_stats)(void);               /* 0x43f649 → 0x42ecf0 (pstats.c ps_update; − 0x30) */
    /* 0x434c40: push ecx, esi, edi (0xC) */
    int32_t (*cursor_set)(int32_t x, int32_t y, int32_t a, int32_t b);   /* 0x434ca1 → 0x4d3c40 (the input slots' cursor,
                                           * SetCursorPos; at − 0xC) */
    /* 0x43f670: SEH, sub 130h (cookie), 4 pushes, cookie (0x150) */
    void *(*sct_load)(unpack_buf *u, uint32_t *hdr, const char *name, uint32_t magic, uint32_t ver, uint32_t size,
                      int32_t missing_ok);   /* 0x43f707 → 0x43d210 (ECX u, EDX hdr; at − 0x164: sprintf's 5 arguments still
                                           * pushed) */
    void (*sct_free)(unpack_buf *u);      /* 0x43f762 → 0x4c1de0 (thiscall; at − 0x150) */
    void (*map_player)(const float *pos, float yaw);   /* 0x43f7e8 → 0x43f4a0 (ported; − 0x15C) */
    gact_init_fn *map_init;               /* 0x43f885 → 0x449d20 (− 0x168) */
    gact_stats_fn *map_stats;             /* 0x43f8b1 → 0x42f5e0 (− 0x160) */
    void (*sct_free2)(unpack_buf *u);     /* 0x43f951 → 0x4c1de0 (at − 0x150) */
} gactnew_calls;
extern gactnew_calls g_gactnew_calls;

gplayer *actor_new(void *o);              /* FUN_00449c80 (thiscall: GoActor's constructor; EAX o) */
int32_t actor_id(int32_t want);           /* FUN_0043ec30 (cdecl): want unless an actor holds it (or 0), else the first free from 166 */
int32_t actor_init(gplayer *a, int32_t id, int32_t state, int32_t kind, int32_t aso, int32_t side);   /* FUN_00449d20
                                           * (thiscall, retn 14h; EAX: see gactnew.c) */
void actor_anim_init(gplayer *a);         /* FUN_00449b20 (thiscall) */
int32_t chan_init(gchan *c, int32_t aso); /* FUN_004042c0 (thiscall, retn 4; EAX 0 or the texture's HRESULT) */
void chan_release(gchan *c);              /* FUN_00402390 (thiscall) */
void actor_preload(int32_t kind);         /* FUN_00449050 (cdecl) */
void fx_preload(int32_t id);              /* FUN_00443270 (cdecl) */
void xx_ribbon_setup(gxx *x, const uint32_t *spec);   /* FUN_004a7610 (thiscall, retn 4: {owner, arg, rgb}) */
gplayer *actor_spawn_child(gplayer *parent, int32_t kind, float dx, float dy, float dz, uint32_t level);   /* FUN_00453e80
                                           * (thiscall, retn 14h) */
gplayer *actor_spawn(int32_t kind, uint32_t x, uint32_t y, uint32_t z, int32_t deg, uint32_t level);   /* FUN_00453bf0 (cdecl;
                                           * x, y, z: the floats' bits) */
void player_place(const float *pos, float yaw);   /* FUN_0043f4a0 (cdecl; EAX unread) */
int32_t map_place(const char *name);      /* FUN_0043f670 (cdecl; EAX 0) */
const gakind *kind_find(const char *name);   /* FUN_00440ac0 (cdecl) */
void actor_path_set(gplayer *a, const float *pts, uint32_t n, const float *extra);   /* FUN_00448fb0 (thiscall, retn 0Ch) */
const float *actor_path_pick(gplayer *a, uint8_t cull);   /* FUN_0044b650 (thiscall, retn 4) */
void cursor_turn(rcursor *o, float yaw);  /* FUN_00434c40 (thiscall, retn 4) */
typedef struct gactnew_ld_calls {         /* the file loads' unpacks (0x4c1f00's zlib needs its context: rhost gates at the site) */
    void *(*sf_unpack)(unpack_buf *u, const char *name);   /* 0x43d232 → 0x4c1f00 (0x43d210: aligned base − 0x544) */
    void *(*ao_unpack)(unpack_buf *u, const char *name);   /* 0x40182e → 0x4c1f00 (0x4017b0: entry − 0x130) */
} gactnew_ld_calls;
extern gactnew_ld_calls g_gactnew_ld_calls;

void *scene_file_load(unpack_buf *u, uint32_t *hdr, const char *name, uint32_t magic, uint32_t ver, uint32_t size,
                      int32_t missing_ok);   /* FUN_0043d210 (ECX u, EDX hdr, 5 on the stack, cdecl) */
void scene_file_free(unpack_buf *u);      /* FUN_004c1de0 (thiscall) */
int32_t aso_open(aso_file *f, const char *path);   /* FUN_004017b0 (thiscall, retn 4; EAX 0 / 0x80FF0009 / 0x80FF0003) */
int32_t aso_load(aso_file *f, int32_t k); /* FUN_00401e90 (thiscall, retn 4: "data\ani\%s.aso") */
void actor_dtor(gplayer *a);              /* FUN_00448e20 (thiscall) */
gobj *actor_delete(gobj *o, int32_t flags);   /* FUN_004498a0 (thiscall, retn 4: GoActor's deleting destructor) */
