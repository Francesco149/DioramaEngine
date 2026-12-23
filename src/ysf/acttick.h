/* ysf/acttick.h — the actor's making, its preloads and small helpers as Felghana has them (the tick itself: gacttick.c; the push: gactpush.c;
 * the move: gactmove.c). Retail globals behind pointers; tools/rhost/ysf binds them. */
#pragma once
#include "gregion.h"
#include "gemotion.h"

typedef struct yact_refs {
    const struct gobj_vt *vt_emotion;     /* .rdata 0x55cfac */
    uint32_t *emo_seq;                    /* 0x6066b8 */
    gplayer **players;                    /* 0x5945dc the player, then the companions (kinds 0x57, 0x56, 0x81) */
    const int32_t *busy;                  /* 0x5948a0 [2] a scene change under way */
    const int32_t *map;                   /* 0x5c4238 */
    gplayer **subject;                    /* 0x5945d8 */
} yact_refs;
extern yact_refs g_yact;

gemotion *yemotion_ctor(void *o);                                            /* YSF_004b2720 */
gemotion *yemotion_new(gplayer *owner, int32_t kind, float height);          /* YSF_004307c0 */
const float *yact_path_pick(gplayer *a);                                     /* YSF_004308f0 */
void yact_hold(gplayer *a);                                                  /* YSF_00430b80 */
void yact_anim_init(gplayer *a);                                             /* YSF_00430bd0 */
void yact_preload(int32_t kind);                                             /* YSF_00430c50 */
void yactor_dtor(gplayer *a);                                                /* YSF_0042d620 */
struct gobj *yactor_delete(struct gobj *o, int32_t flags);                   /* YSF_0042d600 */
