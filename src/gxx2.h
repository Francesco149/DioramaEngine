/* gxx2.h — GoXx's per-sub updates, part 2 (gxx.h: the object, its subs' layouts; the dispatcher 0x4ae610's jump table
 * .text 0x4ae6c8 by sub +0x12): a homing shot with a trail (sub 2, with its draw), an actor's sprite frozen at a mesh's node
 * (7), a lamp's halo that hides when occluded (9), a blow running along the ground (10), ripples where a player wades (12),
 * ripples along a line (24), the floor shadow under a mesh (25, with its draw), a falling glob leaving a decal (27), ripples
 * over the water with mist before the eye (28), a light following an actor (29), one that dies at its first whole sub-step
 * (32); GoEffect's owner setter 0x426eb0 (sub 10's). Retail globals behind pointers (also gxx.h g_gxx, gobj.h's pools,
 * rview.h g_view, rdevice.h g_rd, rscene.h g_rspecial, rfx.h g_imgtex, rstate.h g_rs); the callees that need a context under
 * rhost one pointer per call site; tools/rhost binds both (rh_gxx3.inc) and runs each update behind an entry hook at its
 * retail VA. */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "ghit.h"
#include "gxx.h"
#include "gxxnew.h"

typedef struct gxx2_refs {                /* retail addresses in the comments */
    void (*cb_homing)(drawrec *r, uint32_t arg);   /* sub 2's record callback: retail 0x4a4dd0 (ported: xx_homing_draw) */
    void (*cb_shade)(drawrec *r, uint32_t arg);    /* sub 25's: 0x4a44e0 (ported: xx_shade_draw) */
    uint32_t *blow_guard;                 /* 0x5b906c bit 0: sub 10's static ray set (a function static's guard) */
    float *blow_down;                     /* 0x5b9060 [3] (0, −2.6, 0) */
    void (*cb_fade)(drawrec *r, uint32_t arg);     /* sub 30's: 0x4a4750 (ported: xx_fade_draw) */
    int32_t *ripples_n;                   /* 0x5b9018 the sub-28 set-ups so far (0x4a2600) */
} gxx2_refs;
extern gxx2_refs g_gxx2;

typedef void *gxx2_fx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                         const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (geffect.c
                                           * fx_spawn; cdecl, 12) */
typedef struct gxx2_calls {               /* one per retail call site (rhost: the ported callees' entry contexts; frame: the
                                           * update's entry ESP − it = the ESP before the site's argument pushes) */
    int32_t (*hit_player)(ghit_src *a, gplayer *t, int32_t exact);   /* 0x4a94ff → 0x46ee90 (ghit.c hit_player; cdecl; sub
                                           * 2's frame 0x110: sub esp, 100h, the cookie, 4 pushes) */
    gxx2_fx_fn *fx_hit;                   /* 0x4a95cc → 0x429a20 (sub 2, 0x110) */
    gxx_floor_fn *blow_floor;             /* 0x4af701 → 0x4aa2c0 (gxxnew.c xx_floor_setup; thiscall, retn 4; sub 10's frame
                                           * 0x2D4: an SEH frame, sub esp, 2B4h, the cookie, 4 pushes, the EH cookie) */
    gxx2_fx_fn *fx_blow;                  /* 0x4af83d → 0x429a20 (sub 10, 0x2D4) */
    uint8_t (*glob_blood)(uint32_t n, uint32_t rgb, int32_t step, int32_t life, float lo, float hi, const float *at, float r,
                          int32_t keep, int32_t white);   /* 0x4acd2d → 0x4aaa60 (gxxnew.c xx_blood; cdecl, 10; AL unread;
                                           * sub 27's frame 0xE4: sub esp, 0DCh, the cookie, 2 pushes) */
} gxx2_calls;
extern gxx2_calls g_gxx2_calls;

void xx_homing_update(gxx *o);            /* FUN_004a90a0 (thiscall: sub 2) */
void xx_homing_draw(drawrec *r, gxx *o);  /* FUN_004a4dd0 (cdecl: sub 2's record callback) */
float *view_corners_scaled(float *dst, int32_t stride, float s);   /* FUN_004a2890 (cdecl: the view's quad corners × s; EAX the
                                           * last corner) */
void xx_sprite_update(gxx *o);            /* FUN_004a3980 (thiscall: sub 7) */
void xx_glow_update(gxx *o);              /* FUN_004ab420 (thiscall: sub 9) */
void xx_blow_update(gxx *o);              /* FUN_004af3e0 (thiscall: sub 10) */
void xx_wade_update(gxx *o);              /* FUN_004af1c0 (thiscall: sub 12) */
void xx_shade_update(gxx *o);             /* FUN_004a7980 (thiscall: sub 25) */
void xx_shade_draw(drawrec *r, gxx *o);   /* FUN_004a44e0 (cdecl: sub 25's record callback) */
void xx_glob_update(gxx *o);              /* FUN_004acbb0 (thiscall: sub 27) */
void xx_ripples_update(gxx *o);           /* FUN_004acd60 (thiscall: sub 28) */
uint32_t xx_ripples_setup(gxx *o, const uint32_t rec[6]);   /* FUN_004a2600 (thiscall, retn 4: sub 28 from the record) */
void xx_fade_update(gxx *o);              /* FUN_004a7a90 (thiscall: sub 30) */
void xx_fade_draw(drawrec *r, gxx *o);    /* FUN_004a4750 (cdecl: sub 30's record callback; EAX the draw's, unread) */
void xx_line_update(gxx *o);              /* FUN_004aca30 (thiscall: sub 24) */
void xx_aura_update(gxx *o);              /* FUN_004a45a0 (thiscall: sub 29) */
void xx_expire_update(gxx *o);            /* FUN_004a26e0 (thiscall: sub 32) */
void fx_owner_set(void *fx, void *owner, uint32_t id);   /* FUN_00426eb0 (thiscall on a GoEffect, retn 8) */
