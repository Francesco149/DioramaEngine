/* gmotion.h — the motion channel's AniScript (gchan, gregion.h: GoActor's sprite channel at +0x870): each motion table
 * entry (gmot_ent) holds a script of dwords — the top byte an opcode (0 nop, 1 end of frame, 2 a call: bits 12..23 its
 * funcid, bits 0..11 its operands' dwords; 3 / 11 jump, 5..10 jumps on the register's sign, 12 / 13 clear it, 14..19 an
 * operation on it with an immediate). The step (0x404790) runs it once a frame from the channel's pc until a wait, an
 * end or the stop mark (the end of the script chains to the next motion); the start (0x405d30) runs it up to a mark; a
 * dry run (0x402980) sums the waits between two marks. Funcids: the frame, the actor's take-off, push, colour blend,
 * attack, effects, sounds, objects; the register / local / global-flag arithmetic (150..217). Retail globals behind
 * pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "gregion.h"

struct gai_rec;
#ifdef DE_GAME_YSF
#define GMOT_NFLAG 0x200u                 /* the scripts' global flags (0x401df0) */
#else
#define GMOT_NFLAG 0x180u
#endif

typedef struct gmotion_refs {             /* its inputs (retail addresses in the comments; also rview.h g_view->yaw 0x5da660) */
    int32_t *flags;                       /* 0x579ac8 [0x180] the scripts' global flags (pstate.count on; 0x402220's base) */
    gplayer *const *players;              /* 0x578a80 [3]: [0] pushes relative to the view (0x403c40) */
    const int32_t *sword;                 /* 0x579c48 (pstate.sword) the attack's element (the player); ids 0..3 */
    const int32_t *armor;                 /* 0x579c4c (pstate.armor) ids 10..15 */
    const int32_t *shield;                /* 0x579c50 (pstate.shield) ids 4..9 */
    const int32_t *acc;                   /* 0x579a10 [nacc] (pstate.equip.acc) ids 28..47 */
    const int32_t *nacc;                  /* 0x579c54 (pstate.nacc) */
    const int32_t *list_b;                /* 0x579a24 [nlist_b] ids 16..27 */
    const int32_t *nlist_b;               /* 0x579c58 */
    const struct gai_rec *const *recs;    /* 0x578a9c the enemy records (+0xE0: an effect's colour) */
    const uint8_t *const *se_tab;         /* 0x578a90 the sound effects (0x6C-byte records; byte 0 bit 4: played at a point) */
} gmotion_refs;
extern gmotion_refs g_gmotion;

typedef struct gmotion_calls {            /* one per retail call site (rhost: retail call gates, or the ports' entry contexts).
                                           * Frames: ESP before the argument pushes; 0x404790's is aligned: ((entry ESP − 4) &
                                           * ~7) − 0x15B8 */
    void (*create)(gchan *c, gplayer *a, const int32_t *d, uint32_t n);   /* 0x404a31 → 0x4044c0 (gmotobj.h mot_object,
                                           * ported; thiscall, retn 0Ch; funcid 10: an object; n the operands' dwords) */
    void (*locus)(gchan *c, gplayer *a, const int32_t *d);                /* 0x404b32 → 0x44fb50 (mot_locus, ported; retn 8;
                                           * funcid 26: a GoLocusSword) */
    void (*effect)(gchan *c, gplayer *a, const int32_t *d);               /* 0x404b44 → 0x403ca0 (mot_effect, ported; retn 8;
                                           * 27) */
    void (*footstep)(gplayer *a, uint32_t k);                             /* 0x404c05 → 0x44b710 (gacttick.c act_step_se,
                                           * ported; thiscall on the actor, retn 4; 36) */
    void (*spawn)(gchan *c, gplayer *a, const int32_t *d, uint32_t n);    /* 0x404c18 → 0x403f30 (mot_shot, ported; retn
                                           * 0Ch; 37) */
#ifdef DE_GAME_YSF
    void (*fx_a)(const int32_t *p, uint32_t n, uint32_t a, const float *at, int32_t b, int32_t c, int32_t d, uint32_t rgb);
#else
    void (*fx_a)(const int32_t *p, int32_t n, int32_t a, const float *at, int32_t b, int32_t c, int32_t d, uint32_t rgb);
#endif
                                          /* 0x4035d0 → 0x4a8850 (xx_pickups_rgb, ported; cdecl; 0x403530's frame:
                                           * entry ESP − 4) */
#ifdef DE_GAME_YSF
    void (*fx_b)(const int32_t *p, uint32_t n, uint32_t a, const float *at, int32_t b, int32_t c, int32_t d);
#else
    void (*fx_b)(const int32_t *p, int32_t n, int32_t a, const float *at, int32_t b, int32_t c, int32_t d);
#endif
                                          /* 0x403648 → 0x4a87a0 (xx_pickups, ported; cdecl; 0x4035e0's: − 0) */
    void (*se)(int32_t id, int32_t b);    /* 0x403f25 → 0x4432a0 (gs_play, ported; cdecl: a sound effect;
                                           * 0x403ec0's: − 0) */
    void (*se_at)(int32_t id, const float *at);   /* 0x449039 → 0x4432f0 (gs_play_at, ported; cdecl: at a point;
                                           * 0x449020's: − 0) */
    /* the port's own, reaching gates (default: the port; rhost gives each its callee's entry context) */
    void (*fx_a_p)(gchan *c, gplayer *a, const int32_t *d, uint32_t n);   /* 0x404790's funcid 28 → 0x403530 (3 pushes) */
    void (*fx_b_p)(gchan *c, gplayer *a, const int32_t *d, uint32_t n);   /* funcid 29 → 0x4035e0 (3 pushes) */
    void (*se_p)(gchan *c, gplayer *a, const int32_t *d);                 /* funcid 35 → 0x403ec0 (2 pushes) */
    int32_t (*step_p)(gchan *c, gplayer *a);                              /* 0x405ddc → 0x404790 (1 push; 0x405d30's
                                           * frame ((entry ESP − 4) & ~7) − 0x550) */
} gmotion_calls;
extern gmotion_calls g_gmotion_calls;

const gmot_ent *mot_entry(const gmot_tab *t, int32_t id);         /* FUN_00402160 (thiscall, retn 4) */
uint32_t mot_shift(uint32_t v, int32_t n);                        /* FUN_004021b0 (cdecl) */
int32_t *mot_flag(gchan *c, int32_t *flags, uint32_t i);          /* FUN_00402220 (thiscall, retn 8) */
void chan_clear(gchan *c);                                        /* FUN_00402240 (thiscall) */
void act_blend(gplayer *a, const float *from, const float *to, float rate, uint32_t hold);   /* FUN_00402320 (thiscall,
                                                                   * retn 10h) */
void mot_take_off(gchan *c, gplayer *a, const int32_t *d);        /* FUN_004033e0 (thiscall, retn 8) */
void mot_dust(gchan *c, gplayer *a, const int32_t *d);            /* FUN_00403440 (retn 8) */
void mot_attack(gchan *c, gplayer *a, const int32_t *d);          /* FUN_00403460 (retn 8) */
void mot_fx_a(gchan *c, gplayer *a, const int32_t *d, uint32_t n);   /* FUN_00403530 (retn 0Ch) */
void mot_fx_b(gchan *c, gplayer *a, const int32_t *d, uint32_t n);   /* FUN_004035e0 (retn 0Ch) */
void mot_push(gchan *c, gplayer *a, const int32_t *d);            /* FUN_00403c40 (retn 8) */
void mot_se(gchan *c, gplayer *a, const int32_t *d);              /* FUN_00403ec0 (retn 8) */
void act_se(gplayer *a, int32_t id, uint8_t seen);                /* FUN_00449020 (thiscall, retn 8) */
int32_t mot_cmp(int32_t a, uint32_t op, int32_t b);               /* FUN_00490f40 (cdecl) */
uint8_t ps_equipped(uint32_t id);                                 /* FUN_00445750 (cdecl; AL) */
int32_t mot_frames(gchan *c, int32_t id, uint32_t lo, uint32_t hi);   /* FUN_00402980 (thiscall, retn 0Ch) */
int32_t mot_step(gchan *c, gplayer *a);                           /* FUN_00404790 (thiscall, retn 4) */
int32_t mot_start(gchan *c, gplayer *a, int32_t k);               /* FUN_00405d30 (thiscall, retn 8) */
