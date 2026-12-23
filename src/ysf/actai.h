/* ysf/actai.h — GoActor's state 0 (the player's update), his death, the script's and the enemies' spawns, where Felghana differs from
 * gactor.c, gactpl.c, gactnew.c. The enemies' shared AI helpers are gai.c's. */
#pragma once
#include "gregion.h"
#include "gactnew.h"

typedef struct yai_refs {
    const uint8_t *paused, *whole, *follow;   /* 0x59373b, 0x594761, 0x594760 */
    gplayer *const *subject;              /* 0x5945d8 the camera's */
    const int32_t *clamp_on;              /* 0x5c5700 keep the player in … */
    const float *clamp;                   /* 0x5c42d0 min x, min z, max x, max z */
    uint32_t *fx_guard;                   /* 0x606bcc bit 0: the landing effect's scale set (a function static) */
    float *fx_scale;                      /* 0x606bc0 [3] */
    const int32_t *revive;                /* 0x5c561c a script's flag: the player does not die */
    int32_t *flag_a, *flag_b;             /* 0x5c5610, 0x57f058 cleared with it */
    const uint8_t *const *kinds;          /* 0x594750 the actor kinds' records (0x200 bytes) */
} yai_refs;
extern yai_refs g_yai;

typedef struct yai_calls {                /* the unported callees */
    void (*draw)(gplayer *a);             /* 0x439378 -> 0x439510 (the actor's draw) */
    void (*hover)(gplayer *a);            /* 0x43909f -> 0x4326e0 (act_hover) */
    void (*ach_death)(void);              /* 0x438e6f -> 0x5036c0 (platform) */
    void (*game_over)(void);              /* 0x438ede -> 0x41a510 */
} yai_calls;
extern yai_calls g_yai_calls;

void yplayer_die(gplayer *a);             /* YSF_00438e00 */
void yactor_state0(gplayer *a);           /* YSF_004390d0 */
gplayer *yactor_spawn(int32_t kind, uint32_t x, uint32_t y, uint32_t z, int32_t deg, uint32_t level);     /* YSF_0043a330 */
gplayer *yactor_child(gplayer *parent, int32_t kind, float dx, float dy, float dz, uint32_t level, int32_t still);   /* YSF_0043ad40 */
