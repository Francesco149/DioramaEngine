/* gpopup.h — GoPopup creation (the floating texts: damage numbers, "Level Up", an item's heal): the constructor 0x490520
 * (GoBase class 15 from the pool 0x559f30, vtable .rdata 0x533508, +0x160..+0x29B zero) and the set-up 0x4901f0 (its text
 * built by the bitmap font 0x57cba8 into the triangle pairs its draw 0x4905b0 animates; rfx.h rpopup). Retail globals behind
 * pointers; tools/rhost binds them (rh_gplitem.inc). */
#pragma once
#include <stdint.h>
#include "gobj.h"
#include "rfont.h"
#include "rfx.h"

typedef struct gpopup_refs {              /* retail addresses in the comments */
    uint32_t *seq;                        /* 0x5a1d34 GoPopup's id sequence */
    const gobj_vt *vt;                    /* .rdata 0x533508 its vtable (0x426bf0, 0x4901c0, 0x490800) */
    const rbmfont *font;                  /* 0x57cba8 the bitmap font (rhud.h's timer font) */
} gpopup_refs;
extern gpopup_refs g_gpopup;

void *popup_new(void *o);                 /* FUN_00490520 (thiscall: GoPopup's constructor; EAX o) */
void popup_set(void *o, int32_t owner, const char *s, uint32_t rgb, float scale);   /* FUN_004901f0 (thiscall, retn 10h) */
