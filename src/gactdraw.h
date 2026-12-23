/* gactdraw.h — GoActor's draw step (0x452c10, thiscall on the actor; ~73 GoActor state updates tail-call it on a drawing
 * sub-step): the sprite's channel (ChannelSubObj at +0x870: gregion.h gchan) faced and uploaded, its quad built at a point
 * pulled toward the eye by the frame's depth bias, culled by the frustum, coloured (the tone, the added-colour blend, the
 * tint's pulse, the alpha) and queued as type-2 quads (the flush's draw_quads: the sprite on layer 11 — 9 when translucent or
 * flagged — its half-colour copies on layer 6, the paired frame's), then its blob shadow (0x426b50), the player's screen
 * point (the cursor's, rcursor.scr) and, for the partners and kinds 76..78 while switched on, the HP gauge's record (layer
 * 13, the draw 0x452b00). Also the channel's helpers and the screen point's unscale 0x4d9300. Retail globals behind
 * pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "gregion.h"
#include "rstate.h"

typedef struct gactdraw_refs {            /* its inputs (retail addresses in the comments) */
    gplayer *const *subject;              /* 0x578a7c the camera's subject (the shadow's detail range is about it) */
    gplayer *const *players;              /* 0x578a80 [3]: [0] the player (its screen point), [1] / [2] the partners */
    float *cursor_scr;                    /* 0x578c18 [3] (rcursor.scr): the player's screen point */
    const int32_t *gauge_on;              /* 0x579c10 the partners' gauges (lifted 2) */
    const int32_t *gauge_kinds;           /* 0x579bf4 kinds 76..78's gauges (lifted 1) */
    const float *tint;                    /* .rdata 0x531258 [4][4] by the stats' tint byte (+0x105): r, g, b (16 bytes apart) */
    void (*cb_gauge)(drawrec *r, uint32_t arg);   /* the gauge record's callback: retail 0x452b00 (actor_gauge_draw) */
#ifdef DE_GAME_YSF
    const float *tint_magic;              /* .rdata 0x55bee8 [3][4] by the bracelet, its magic charged */
    const float *skew;                    /* 0x5b6328 */
#endif
} gactdraw_refs;
extern gactdraw_refs g_gactdraw;
typedef struct gactdraw_calls {           /* the ported callee whose gates need its context (rhost: its entry), one per retail call
                                           * site */
    int32_t (*shadow)(int32_t list, uint32_t rgba, float *at, float size, float ground, int32_t fade, float *n,
                      int32_t blob);      /* 0x45358a → 0x426b50 (cdecl, 8 args; gshadow.c shadow_put) */
} gactdraw_calls;
extern gactdraw_calls g_gactdraw_calls;

float chan_bias(const gchan *s);          /* FUN_004023c0 (thiscall; st0) */
uint8_t chan_upload(gchan *s);            /* FUN_004024a0 (thiscall; AL) */
rvert28 *chan_quad(const gchan *s, rvert28 *v, float skew, uint32_t d0, uint32_t d1, int32_t which, float scale);
                                          /* FUN_004025b0 (thiscall, retn 18h) */
int32_t chan_face(gchan *s, float angle); /* FUN_00403a70 (thiscall, retn 4) */
void rs_screen_unscale(int32_t n, float *xy, int32_t stride);   /* FUN_004d9300 (cdecl) */
void actor_draw_step(gplayer *a);         /* FUN_00452c10 (thiscall) */
void actor_gauge_draw(drawrec *r, gplayer *a);   /* FUN_00452b00 (cdecl: the gauge record's callback) */
