/* gscr_act.h — the event script's actor handlers (the interpreter 0x491660's calls by script id, GoActor +0x168, found by
 * 0x43ebf0): what an actor faces (0x494820 an actor, 0x494870 a point, 0x4948b0 a yaw; 0x494900 / 0x494940 its heading),
 * walks to (0x494a70 / 0x494ad0) or wanders in (0x494e00), its flags (shadow 0x494a30, exits 0x494c10, solid 0x494e70,
 * footsteps 0x494d70), motion (0x494c50), emotion balloon (0x494cd0 → 0x449a00), fade (0x494fb0), tint (0x4950b0 →
 * 0x42e810), +0x394 (0x495060), the player's no-hit (0x494dd0 → 0x446d90), its placement (0x494a00) and creation (0x4951d0),
 * the range tests (0x495400 / 0x495470, 0x494b50 alive), its effects (0x4912b0) and sounds (0x443e10), its projectiles
 * (0x494ef0), the player's status auras dropped (0x44e9c0). The lookup by script id and the player's reset are gscr_actor.c's
 * (actor_by_sid, pl_reset). Retail globals behind pointers (also gobj.h g_gobj — the actor,
 * dialog, emotion and GoXx pools, the kinds —, gactnew.h g_gactnew.player, gplitem.h g_gplitem — the statuses, the flash,
 * the exits / music flags —, gsound.h g_gsound); the unported callees and the ported ones reaching gates one pointer per
 * retail call site; tools/rhost binds both (rh_gscra.inc). */
#pragma once
#include <stdint.h>
#include "gactnew.h"
#include "gscr_actor.h"
#include "gemotion.h"
#include "gregion.h"
#include "pstats.h"

typedef struct gscr_act_refs {            /* retail addresses in the comments */
    uint32_t *emo_seq;                    /* 0x5a1d24 GoEmotion's id sequence */
    const gobj_vt *emo_vt;                /* .rdata 0x5332d8 its vtable (0x426bf0, 0x48d780, 0x48d800) */
} gscr_act_refs;
extern gscr_act_refs g_gscr_act;

typedef void *gsa_fx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                        const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (cdecl) */
typedef void *gsa_shot_fn(gplayer *o, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz, float f10,
                          float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19,
                          float f20, float f21, float f22);   /* 0x4b1fd0 (cdecl, 22) */
typedef struct gscr_act_calls {           /* one per retail call site (rhost: retail call gates, or a ported callee's entry
                                           * context: the running function's entry ESP − the frame there − its arguments − 4) */
    /* 0x4912b0: sub esp 3Ch; ebx esi edi (0x48) */
    gsa_fx_fn *fx_free;                   /* 0x4913c5 → 0x429a20 (fx_spawn, ported; mode 0: about the actor; at − 0x48) */
    gsa_fx_fn *fx_held;                   /* 0x491440 → 0x429a20 (mode ≠ 0: at the origin, then attached; − 0x48) */
    /* 0x4951d0: push −1 / handler / fs:0; esi edi; the cookie (0x18) */
    gact_init_fn *init;                   /* 0x49526d → 0x449d20 (actor_init, ported; its entry − 0x30) */
    /* 0x494ef0: no frame */
    gsa_shot_fn *shot;                    /* 0x494fa3 → 0x4b1fd0 (xx_projectile, ported; its entry − 0x5C) */
    /* 0x494c50: esi edi (8) */
    aso_file *(*skin)(gplayer *a);        /* 0x494c6c → 0x44eb00 (gplstate.c pl_skin, ported; its entry − 0xC) */
} gscr_act_calls;
extern gscr_act_calls g_gscr_act_calls;

void sa_look_obj(int32_t sid, int32_t tsid);   /* FUN_00494820 (stdcall, retn 8) */
void sa_look_at(int32_t sid, const float *xz);   /* FUN_00494870 (stdcall, retn 8) */
void sa_look_yaw(int32_t sid, float deg); /* FUN_004948b0 (stdcall, retn 8) */
void sa_heading(int32_t sid, float deg);  /* FUN_00494900 (stdcall, retn 8) */
void sa_head_to(int32_t sid, int32_t tsid);   /* FUN_00494940 (stdcall, retn 8) */
uint8_t sa_place(int32_t sid, const float *p);   /* FUN_00494a00 (stdcall, retn 8; EAX actor_place's or 0) */
void sa_shadow(int32_t sid, int32_t on);  /* FUN_00494a30 (stdcall, retn 8) */
void sa_walk_to(int32_t sid, const float *xz, float r, float speed);    /* FUN_00494a70 (stdcall, retn 10h) */
void sa_walk3_to(int32_t sid, const float *p, float r, float speed);    /* FUN_00494ad0 (stdcall, retn 10h) */
uint8_t sa_alive(int32_t sid);            /* FUN_00494b50 (stdcall, retn 4; AL) */
void sa_exits(int32_t sid, int32_t on);   /* FUN_00494c10 (stdcall, retn 8) */
void sa_motion(int32_t sid, int32_t id);  /* FUN_00494c50 (stdcall, retn 8) */
void sa_emotion(int32_t sid, int32_t kind, float height);   /* FUN_00494cd0 (stdcall, retn 0Ch) */
void sa_steps(int32_t sid, int32_t on);   /* FUN_00494d70 (stdcall, retn 8) */
void sa_no_hit(int32_t sid, int32_t on);  /* FUN_00494dd0 (stdcall, retn 8) */
void sa_wander(int32_t sid, const float *lo, const float *hi, float speed);   /* FUN_00494e00 (stdcall, retn 10h) */
void sa_solid(int32_t sid, int32_t on);   /* FUN_00494e70 (stdcall, retn 8) */
void *sa_shot(int32_t sid, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz, float f10, float f11,
              float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19, float f20, float f21,
              float f22);                 /* FUN_00494ef0 (stdcall, retn 58h; EAX the projectile or 0) */
void sa_fade(int32_t sid, float from, float to, uint32_t n);   /* FUN_00494fb0 (stdcall, retn 10h) */
void sa_unk394(int32_t sid, float v);     /* FUN_00495060 (stdcall, retn 8) */
void sa_tint(int32_t sid, int32_t mode);  /* FUN_004950b0 (stdcall, retn 8) */
uint8_t sa_new(int32_t sid, const float *p);   /* FUN_004951d0 (stdcall, retn 8; EAX the placement's AL, or 0) */
uint8_t sa_near(int32_t sid, const float *p, float r);              /* FUN_00495400 (stdcall, retn 0Ch; AL) */
uint8_t sa_near_cyl(int32_t sid, const float *p, float r, float h); /* FUN_00495470 (stdcall, retn 10h; AL) */
void sa_effect(int32_t id, int32_t sid, float dist, float deg, float height, float scale, int32_t mode);   /* FUN_004912b0
                                           * (stdcall, retn 1Ch; AL unread) */
void sa_se(int32_t id, int32_t sid, int32_t unused, float deg);   /* FUN_00443e10 (cdecl) */
void pl_auras_off(void);                  /* FUN_0044e9c0 (cdecl) */
void pl_revive_all(void);                 /* FUN_00446d90 (cdecl) */
void stats_tint(pstats *s, int32_t mode); /* FUN_0042e810 (cdecl) */
gemotion *emotion_new(gplayer *owner, int32_t kind, float height);   /* FUN_00449a00 (thiscall on the owner, retn 8) */
gemotion *emotion_ctor(void *o);          /* FUN_0048db50 (thiscall: GoEmotion's constructor; EAX o) */
void emotion_expire(gemotion *e);         /* FUN_0048d730 (thiscall) */
void emotion_set(gemotion *e, const gobj *owner, uint32_t kind, float height);   /* FUN_0048d750 (thiscall, retn 0Ch) */
gobj *emotion_delete(gobj *o, int32_t flags);   /* FUN_0048d780 (thiscall, retn 4: GoEmotion's deleting destructor) */
