/* gscr_env.h — the event scripts' camera, view, light, sound and achievement helpers (the interpreter 0x491660's): the camera
 * regions' subject point eased to a point (0x490e20 → 0x490990) or back to the subject (0x490e60), the region blend forced
 * (0x490f00), the lantern (0x43d540), the clip range (0x43d560 → rv_clip), the scene's ambient / directional light terms
 * (0x4458a0 / 0x446d10 with the colour unpack 0x4c7560), an effect's fade-out queued for the sound thread (0x443340 → its
 * tail 0x4d5490, command 6), and the achievements' unlocks (0x4c01c0 / 0x4c0250 / 0x4c02b0 / 0x4c0310 → 0x4c00d0: Steam /
 * Galaxy, a retail call gate). Retail globals behind pointers (also gregion.h g_genv.cams, gload.h g_gload.visit, gframe.h
 * g_gframe.saved_lights, rscene.h g_scene, gsound.h g_gsound); tools/rhost binds them (rh_gscrb.inc). */
#pragma once
#include <stdint.h>
#include "gregion.h"

typedef struct gscr_env_refs {            /* retail addresses in the comments */
    float *znear, *zfar;                  /* 0x5777c4 / 0x577cd8 the clip range (gload.h gmapload) */
    const uint8_t *steam_on, *galaxy_on;  /* 0x56eeac / 0x56eead a store client is up (rhost: both 0) */
    const int32_t *hurt;                  /* 0x57a01c the player lost HP (gdamage.h) */
    const float *hp;                      /* 0x579a6c the player's HP (pstate.stats) */
    int32_t *hp1_flag;                    /* 0x57a020 (pstats.h ps_update_refs.hp_at_level; 0x4c01c0 tests it for 1, zeroes it) */
    const int32_t *ta_on;                 /* 0x579cf0 time attack */
} gscr_env_refs;
extern gscr_env_refs g_gscr_env;

typedef struct gscr_env_calls {           /* the unported callee, one per retail call site (rhost: retail call gates at the
                                           * wrappers' entry ESP: none of them has a frame) */
    void (*ach_9)(int32_t k);             /* 0x4c01dd → 0x4c00d0 (cdecl: the achievement k unlocked on Steam / Galaxy) */
    void (*ach_10)(int32_t k);            /* 0x4c01ff → 0x4c00d0 */
    void (*ach_1)(int32_t k);             /* 0x4c026d → 0x4c00d0 */
    void (*ach_3)(int32_t k);             /* 0x4c02cd → 0x4c00d0 */
    void (*ach_5)(int32_t k);             /* 0x4c032d → 0x4c00d0 */
} gscr_env_calls;
extern gscr_env_calls g_gscr_env_calls;

void cams_lerp_set(gcams *m, const float *at, float rate, int32_t linear);   /* FUN_00490990 (thiscall, retn 0Ch) */
void cam_lerp_to(const float *at, int32_t frames, int32_t linear);           /* FUN_00490e20 (stdcall, retn 0Ch) */
void cam_lerp_back(int32_t frames, int32_t linear);                          /* FUN_00490e60 (stdcall, retn 8) */
void cam_force_blend(int32_t frames);                                        /* FUN_00490f00 (stdcall, retn 4) */
void lantern_set(int32_t on);                                                /* FUN_0043d540 (cdecl) */
void clip_set(float znear, float zfar);                                      /* FUN_0043d560 (cdecl) */
void rgba_unpack(float *out, uint32_t argb);                                 /* FUN_004c7560 (cdecl; EAX unread) */
void light_amb_set(uint32_t c0, uint32_t c1, const float *v);                /* FUN_004458a0 (cdecl; EAX unread) */
void light_dir_set(uint32_t c, const float *dir);                            /* FUN_00446d10 (cdecl; EAX unread) */
void gs_fade_out(int32_t id, int32_t ms);                                    /* FUN_00443340 (cdecl) */
void ach_hp(void);                                                           /* FUN_004c01c0 */
void ach_1(void);                                                            /* FUN_004c0250 */
void ach_3(void);                                                            /* FUN_004c02b0 */
void ach_5(void);                                                            /* FUN_004c0310 */
