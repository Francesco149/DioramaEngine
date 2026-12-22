/* gscr_env.c — the event scripts' camera, view, light, sound and achievement helpers. See gscr_env.h. x87: each retail `fstp
 * dword` forced (xf32); compares decoded as retail branches (NaN noted). */
#include "gscr_env.h"
#include <string.h>
#include "gframe.h"
#include "gload.h"
#include "gsound.h"
#include "rgoxx.h"
#include "rscene.h"
#include "rview.h"

#ifndef DE_GAME_YSF   /* Felghana: only rgba_unpack so far (ini); the rest with the areas that use it */
static float s_znear, s_zfar, s_hp;
static uint8_t s_steam, s_galaxy;
static int32_t s_hurt, s_hp1, s_ta_on;
gscr_env_refs g_gscr_env = { &s_znear, &s_zfar, &s_steam, &s_galaxy, &s_hurt, &s_hp, &s_hp1, &s_ta_on };

/* PORT-DEBT(gscr-steam, stub, 0x4c00d0): the achievements' unlock (0x4c00d0: Steam / Galaxy user stats) is not ported — the
 * port's own build has no store client (both flags 0: never called) */
static void no_ach(int32_t k) {}
gscr_env_calls g_gscr_env_calls = { no_ach, no_ach, no_ach, no_ach, no_ach };

#endif
static inline float xf32(long double x) { volatile float v = (float)x; return v; }

#ifndef DE_GAME_YSF
/* 1 / frames (fild; fld1; fdivrp; fstp dword), 1 when frames is 0 */
static float rate_of(int32_t frames) { return frames ? xf32(1.0L / (long double)frames) : 1.0f; }

#endif
/* FUN_00490990 / YSF_004b5f50 (thiscall on the camera regions 0x579708): the subject point's lerp — a = at, b = the camera's look-at (its
 * terms' first point), the weight 0 toward 1 by rate a frame (linear or eased); rate exactly 1 (fucompp): reset set */
void cams_lerp_set(gcams *m, const float *at, float rate, int32_t linear)
{
    memcpy(m->lerp_a, at, 12);
    m->w_rate = rate;
    m->w = 0.0f;
    memcpy(m->lerp_b, m->cur_terms.at, 12);
    m->w_target = 1.0f;
    m->w_linear = linear;
    if (rate == 1.0f) m->reset = 1;
}
#ifndef DE_GAME_YSF

/* FUN_00490e20 (stdcall): the subject point eased to at over frames (0: at once) */
void cam_lerp_to(const float *at, int32_t frames, int32_t linear)
{
    cams_lerp_set(g_genv.cams, at, rate_of(frames), linear);
}

/* FUN_00490e60 (stdcall): the subject point eased back — b = the subject's point, the weight's target 0 by 1 / frames a frame
 * (the weight and a left); rate exactly 1: reset set */
void cam_lerp_back(int32_t frames, int32_t linear)
{
    gcams *m = g_genv.cams;
    const float r = rate_of(frames);
    m->w_rate = r;
    m->w_target = 0.0f;
    memcpy(m->lerp_b, m->subj, 12);
    m->w_linear = linear;
    if (r == 1.0f) m->reset = 1;
}

/* FUN_00490f00 (stdcall): the region blend forced (−2) at 1 / frames a frame */
void cam_force_blend(int32_t frames)
{
    gcams *m = g_genv.cams;
    const float r = rate_of(frames);
    m->force = -2;
    m->force_rate = r;
}

/* FUN_0043d540: on 1 — the lantern light on (gvisit 0x579983); anything else leaves it */
void lantern_set(int32_t on)
{
    if (on == 1) g_gload.visit->lantern_on = 1;
}

/* FUN_0043d560: the clip range kept (0x5777c4 / 0x577cd8) and applied (0x4c5100) */
void clip_set(float znear, float zfar)
{
    *g_gscr_env.znear = znear;
    *g_gscr_env.zfar = zfar;
    rv_clip(znear, zfar);
}

#endif
#define K255 0x1.0101020000000p-8         /* .rdata 0x52ff58 (double)(1 / 255.0f) */

/* FUN_004c7560 / YSF_0050a7b0: an ARGB colour as four floats r, g, b, a (each byte × 1/255) */
void rgba_unpack(float *out, uint32_t argb)
{
    out[0] = xf32((long double)(int32_t)((argb >> 16) & 0xffu) * K255);
    out[1] = xf32((long double)(int32_t)((argb >> 8) & 0xffu) * K255);
    out[2] = xf32((long double)(int32_t)(argb & 0xffu) * K255);
    out[3] = xf32((long double)(argb >> 24) * K255);
}

/* FUN_004458a0 / YSF_0042bdb0 (EAX, stack, ECX): the save block's light terms 2 and 3 (0x57a1a4 / 0x57a1b4) from two colours, term 4's first three from v
 * (0x57a1c4); the scene's terms 2, 0, 1 (0x5e63e8, 0x5e63c8, 0x5e63d8) copied from them, four dwords each */
void light_amb_set(uint32_t c0, uint32_t c1, const float *v)
{
    uint32_t *sv = g_gframe.saved_lights;
    rgba_unpack((float *)(void *)&sv[8], c0);
    rgba_unpack((float *)(void *)&sv[12], c1);
    memcpy(&sv[16], v, 12);
    memcpy(g_scene->light[2], &sv[16], 16);
    memcpy(g_scene->light[0], &sv[8], 16);
    memcpy(g_scene->light[1], &sv[12], 16);
}

/* FUN_00446d10 / YSF_0042bd30 (EAX, EDI): the save block's light term 1 (0x57a194) from the colour, term 0's first three the direction normalized
 * (0x4039a0, its length dropped); the scene's terms 3 and 4 (0x5e63f8 / 0x5e6408) copied from them */
void light_dir_set(uint32_t c, const float *dir)
{
    uint32_t *sv = g_gframe.saved_lights;
    rgba_unpack((float *)(void *)&sv[4], c);
    (void)vec3_normalize((float *)(void *)&sv[0], dir);
    memcpy(g_scene->light[3], &sv[4], 16);
    memcpy(g_scene->light[4], &sv[0], 16);
}
#ifndef DE_GAME_YSF

/* FUN_00443340: with the effects on (0x5676ab) its tail 0x4d5490 — with a sound manager, under the slot queue's lock: a free
 * slot (unsigned ≥ 1) takes command 6 (the thread's 0x4d61b0: the effect faded out) for bank id, ms in its +0x10 */
void gs_fade_out(int32_t id, int32_t ms)
{
    const gsound_refs *S = &g_gsound;
    if (!*S->play_effect) return;
    if (!*S->banks) return;
    EnterCriticalSection(S->lock);
    *S->locked = 1;
    if (*S->slots_free >= 1u) {           /* cmp, 1; jb */
        gs_slot *s = gs_slot_alloc(6, 0, id);
        if (s) s->loop = (uint32_t)ms;
    }
    LeaveCriticalSection(S->lock);
    *S->locked = 0;
}

/* FUN_004c01c0: with a store client — no HP lost: achievement 9; the HP exactly 1 (fcomp: NaN not) or 0x57a020 at 1:
 * achievement 10; 0x57a020 zeroed */
void ach_hp(void)
{
    const gscr_env_refs *R = &g_gscr_env;
    if (!*R->steam_on && !*R->galaxy_on) return;
    if (*R->hurt <= 0) g_gscr_env_calls.ach_9(9);
    if (*R->hp == 1.0f || *R->hp1_flag == 1) g_gscr_env_calls.ach_10(10);
    *R->hp1_flag = 0;
}

static int ach_on(void) { return (*g_gscr_env.steam_on || *g_gscr_env.galaxy_on) && !*g_gscr_env.ta_on; }

/* FUN_004c0250: with a store client, outside time attack — achievement 1 */
void ach_1(void) { if (ach_on()) g_gscr_env_calls.ach_1(1); }
/* FUN_004c02b0: … achievement 3 */
void ach_3(void) { if (ach_on()) g_gscr_env_calls.ach_3(3); }
/* FUN_004c0310: … achievement 5 */
void ach_5(void) { if (ach_on()) g_gscr_env_calls.ach_5(5); }
#endif
