/* ysf/enemy.h — the enemies' updates by state (.data 0x591350; docs/findings/ysf-enemy-states.tsv): one template, `yenemy_update`, a row per state with
 * its AI and what it has beside the template; the pieces the AIs share. The AIs: enemy1.c (states 4 .. 17; state 3's is aistep.c yai_hop). */
#pragma once
#include "gregion.h"

typedef struct yen_refs {
    const uint8_t *frozen;                /* 0x59373a the enemies stand still */
    const int32_t *idle;                  /* 0x5c5614 all of them idle */
    const float *step;                    /* 0x57c774 (gdraw's pacer: added to state 5's ai.unk_730 a call) */
    const int32_t *rush, *difficulty;     /* 0x5c5644, 0x5c5648 */
    const float *speed_by;                /* .data 0x5914a4 by the difficulty: state 11's speed */
    int32_t *shake_t;                     /* 0x5c428c the view shaken: calls, */
    float *shake;                         /* 0x5c4274 [3] by how much */
} yen_refs;
extern yen_refs g_yen;

typedef struct yen_calls {                /* the unported callees: 0x4f5ee0, a shot (its place, its velocity, …) */
    void (*shot13)(gplayer *a, int32_t side, int32_t id, float x, float y, float z, float vx, float vy, float vz, float r, float a10, float a11, float a12,
                   float a13, int32_t a14, int32_t a15, int32_t a16, float a17, float a18, float a19, float a20, float a21);     /* 0x441bbd */
    void (*shot15)(gplayer *a, int32_t side, int32_t id, float x, float y, float z, float vx, float vy, float vz, float r, float a10, float a11, float a12,
                   float a13, int32_t a14, int32_t a15, int32_t a16, float a17, float a18, float a19, float a20, float a21);     /* 0x442f10 */
} yen_calls;
extern yen_calls g_yen_calls;

typedef void yen_ai_fn(gplayer *a);
void yenemy_update(gplayer *a, int32_t state);   /* the states' updates (YSF_ citations in enemy.c) */

int32_t yen_rnd(int32_t n);                      /* random_u15() % n, signed */
void yen_start(gplayer *a, int32_t rec, uint8_t hover);   /* an AI's first call: ai_init, the walk (and the hover) of the enemies' record */
void yen_keep_out(gplayer *a);
void yen_pick(gplayer *a, int32_t ev, int32_t n, int32_t m, int32_t per_mille, float range, int32_t n2, int32_t m2);
uint8_t yen_faces(const gplayer *a, float cone);
uint8_t yen_ready(const gplayer *a);
uint8_t yen_wants(gplayer *a, float range, int32_t per_mille, float cone);
void yen_strike(gplayer *a, int32_t mot, int32_t ev, int32_t t, int32_t n, int32_t m);
uint8_t *yen_fx(gplayer *a, int32_t id);
void yen_rides(gplayer *a, uint8_t *fx);
void yen_turn_away(gplayer *a, float ang);
void yen_hop_up(gplayer *a, float v);

void yen_ai4(gplayer *a);                 /* YSF_0043d600 */
void yen_ai5(gplayer *a);                 /* YSF_0043dff0 */
void yen_ai6(gplayer *a);                 /* YSF_0043e7a0 */
void yen_ai7(gplayer *a);                 /* YSF_0043f530 */
void yen_ai8(gplayer *a);                 /* YSF_0043fb30 */
void yen_ai9(gplayer *a);                 /* YSF_00440070 */
void yen_ai10(gplayer *a);                /* YSF_00440a20 */
void yen_ai11(gplayer *a);                /* YSF_00440e60 */
void yen_ai12(gplayer *a);                /* YSF_004414a0 */
void yen_ai13(gplayer *a);                /* YSF_00441950 */
void yen_ai14(gplayer *a);                /* YSF_004421d0 */
void yen_ai15(gplayer *a);                /* YSF_00442d40 */
void yen_ai16(gplayer *a);                /* YSF_00443370 */
void yen_ai17(gplayer *a);                /* YSF_00443f10 */
