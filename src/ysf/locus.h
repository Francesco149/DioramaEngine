/* ysf/locus.h — GoEmotion and GoLocusSword where Felghana's code is in no shared file of the build (gemotion.c, gmotobj.c, gdtor.c have the rest). */
#pragma once
#include "gobj.h"

typedef struct ylocus_refs {
    const gobj_vt *vt_emotion;            /* .rdata 0x55cfac */
} ylocus_refs;
extern ylocus_refs g_ylocus;

gobj *yemotion_delete(gobj *o, int32_t flags);   /* YSF_004b27b0 */
