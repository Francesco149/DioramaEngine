/* gai.h — the helpers GoActor's per-enemy AI states share (each kind's state routine, e.g. 0x45e990, 0x461b30, 0x460a30,
 * 0x463c50, calls them on its actor): the AI state's resets and init, its records' walk / hover parameters, the walk along
 * the heading (with the ground probe ahead), the turn toward a direction, the wander about home, the hover and its bob, the
 * direction picks, the attack's start; the motion channel's motion select. Retail globals
 * behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "gregion.h"
#include "gactmove.h"

typedef struct gai_rec {                  /* an enemy record (0x108 bytes; the table 0x578a9c points at, by index) */
    uint8_t unk_000[0x90];
    gai_move mv;                          /* +0x90 → gai.mv (0x453b00) */
    gai_hover hv;                         /* +0xB0 → gai.hv (0x453b30) */
    uint8_t unk_0d0[0x38];
} gai_rec;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gai_rec) == 0x108 && __builtin_offsetof(gai_rec, hv) == 0xb0, "gai_rec");
#endif

typedef struct gai_refs {                 /* their inputs (retail addresses in the comments) */
    gplayer *const *player;               /* 0x578a80 (the hover's target when it has none) */
    const gai_rec *const *recs;           /* 0x578a9c */
    uint32_t *atk_seq;                    /* 0x56ec80 the attacks' id counter (also 0x402300, 0x4044c0, 0x449c80, 0x449d20) */
} gai_refs;
extern gai_refs g_gai;
typedef struct gai_calls {                /* the unported callees, one per retail call site (rhost: retail call gates); the walk
                                           * chain's port-to-port calls (rhost: the callee's entry context) */
    void (*attack_start)(void *o, int32_t side, int32_t n, int32_t a, float b, float c, float r, int32_t id, int32_t d,
                         int32_t e, int32_t f);                       /* 0x453ac8 → 0x44c3c0 (thiscall, retn 28h) */
    uint8_t (*probe_hit)(gray *ray);                                  /* 0x4547e3 → 0x437aa0 (cdecl; AL) */
    int32_t (*probe)(gplayer *a, float x, float y, float z);          /* 0x45484b → 0x454700 (ported) */
    void (*walk)(gplayer *a, int32_t a1, int32_t a2);                 /* 0x4555f4 0x45560a 0x455677 0x455699 → 0x454830 (ported) */
    void (*wander)(gplayer *a);                                       /* 0x455c8f (jmp) → 0x4554b0 (ported) */
} gai_calls;
extern gai_calls g_gai_calls;

void ai_reset(gplayer *a);                /* FUN_00453700 (thiscall) */
void ai_reset2(gplayer *a);               /* FUN_00453730 (thiscall) */
void ai_stop(gplayer *a, uint8_t wait);   /* FUN_00453a20 (thiscall, retn 4) */
void ai_move_params(gplayer *a, int32_t rec);    /* FUN_00453b00 (thiscall, retn 4) */
void ai_hover_params(gplayer *a, int32_t rec);   /* FUN_00453b30 (thiscall, retn 4) */
void ai_init(gplayer *a);                 /* FUN_004540b0 (thiscall) */
void ai_face(gplayer *a, const float *v, float rate);   /* FUN_00453770 (thiscall, retn 8) */
void ai_hover(gplayer *a, int32_t unused);   /* FUN_004537e0 (thiscall, retn 4) */
void ai_float(gplayer *a);                /* FUN_00453920 (thiscall) */
void ai_attack(gplayer *a, int32_t n, float f1, float f2, float f3, float r, float hz, float hy, float hx, int32_t c8,
               int32_t c9);               /* FUN_00453a50 (thiscall, retn 28h) */
void ai_aim(gplayer *a, int32_t how);     /* FUN_00453d40 (thiscall, retn 4) */
int32_t ai_probe(gplayer *a, float x, float y, float z);   /* FUN_00454700 (thiscall, retn 0Ch; EAX 0 / 1) */
void ai_walk(gplayer *a, int32_t a1, int32_t a2);   /* FUN_00454830 (thiscall, retn 8) */
void ai_wander(gplayer *a);               /* FUN_004554b0 (thiscall) */
void ai_idle(gplayer *a);                 /* FUN_00455c10 (thiscall) */
void chan_set(gchan *c, int32_t id);      /* FUN_00402930 (thiscall, retn 4) */
uint8_t chan_motion(gchan *c, int32_t id, int32_t once);   /* FUN_00403b10 (thiscall, retn 8; AL) */
