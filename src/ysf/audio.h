/* ysf/audio.h — Felghana's sound: volumes and channels (the rest of the area — the groups, the queue, the 3D sources — is retail's yet). */
#pragma once
#include "ysf/ogg.h"

typedef struct yaudio_refs {
    int32_t *vol_bgm, *vol_se;            /* 0x57c7cc, 0x57c7d0 the master volumes 0..0x400 */
    void *ci_pow, *ci_log10;              /* .text 0x545730 __CIpow, 0x545090 __CIlog10 (x87 stack in, st0 out) */
} yaudio_refs;
extern yaudio_refs g_yaudio;

int32_t vol_db(int32_t v, int32_t master);                             /* YSF_00514410 */
void ychan_set(yo_chan *c, int32_t v);                                  /* YSF_00515630 */
void ychan_fade(yo_chan *c);                                            /* YSF_005155d0 */
void ychan_apply(yo_chan *c);                                           /* YSF_00515680 */
