/* ysf/textsub.h — the text substitutions' loader (game/g_tf.cpp) on the ini files' vector of string pairs (ginifile.h gi_items; the find /
 * apply half: strutil.c). */
#pragma once
#include "ginifile.h"
#include "strutil.h"

typedef struct ytextsub_refs {
    const char *dict;                     /* 0x594778 [260] ini TextFilter_Dictionary ("": none) */
    const char *delim;                    /* 0x57ef5c [8] ini TextFilter_Delimiter */
    uint8_t *on;                          /* 0x594762 a table is loaded */
    str_substs *tab;                      /* 0x59476c rec, the strings, n (no `on` behind them: 0x594778 is the path) */
    const void *file_vt;                  /* 0x554cc4 */
} ytextsub_refs;
extern ytextsub_refs g_ytextsub;
typedef struct ytextsub_calls {
    unsigned char *(*mbstok)(unsigned char *s, const unsigned char *delim);        /* 0x531dde */
    uint8_t *(*getptd)(void);                                                      /* 0x5352c5 */
} ytextsub_calls;
extern ytextsub_calls g_ytextsub_calls;
extern uint32_t g_ytextsub_esp;           /* the entry's ESP: _mbstok's position stays behind as an address in retail's frame */

void items_reserve(gi_items *v);          /* YSF_0042cc50 */
int32_t ytextsub_cmp(const void *a, const void *b);   /* YSF_0042c470 */
void ytextsub_load(void);                 /* YSF_0042c480 */
