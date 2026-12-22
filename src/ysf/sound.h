/* ysf/sound.h — game/g_sound.cpp's small callers in Felghana (its tables: gdata.c, gtables.c; its plays: gsound.c; the fade: gfade.c, rfx.c). */
#pragma once
#include "win32.h"
#include "d3dbuf.h"
#include "gactor.h"

typedef struct ysound_refs {
    const uint32_t *tint;                 /* 0x5c4290 the transition's colour (Ys VI: gvisit.unk_97c) */
    gplayer *const **actors;              /* 0x58eb48 */
    const uint32_t *n_actors;             /* 0x58eb4c */
} ysound_refs;
extern ysound_refs g_ysound;
typedef struct ysound_calls {
    void (*act_se)(gplayer *a, int32_t id);                                        /* 0x428652 (jmp) → 0x430aa0 */
    uint8_t *(*getptd)(void);                                                      /* 0x5352c5 __getptd */
} ysound_calls;
extern ysound_calls g_ysound_calls;

/* the caller's ESP at the entry of the table loaders: strtok leaves its position, an address in their _alloca, in the CRT's per-thread data
 * (+0x18): the rows set it, whoever calls the loaders from C has to (the value of ESP retail's call has at the callee's first instruction) */
extern uint32_t g_ysound_esp;
void ybgm_token_out(uint32_t off, uint32_t size);
void yfx_token_out(uint32_t off, uint32_t size);

uint8_t flash_put(d3dvbuf *vb, const void *v, uint32_t *start);         /* YSF_00427b40 */
void yfx_preload(int32_t id);                                          /* YSF_004284f0 */
void ysa_se(int32_t id, int32_t sid);                                  /* YSF_004285a0 */
void yse_fade(int32_t id, int32_t ms);                                 /* YSF_00428670 */
