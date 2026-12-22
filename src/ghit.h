/* ghit.h — the attack hit test (0x46f0a0, cdecl; ~75 callers: every GoActor state update, GoParticle's and GoLocusSword's
 * updates, GoXx subs 15 / 16): an attacker's hit volume (any GoBase's +0x108, optionally placed on an orbit about a point
 * first) against the players (0x46ee90) or else the actors (0x46efb0) and the other volumes — an unused pool's records, the
 * bosses' weak spots, the meshes (0x46d370: the damage roll, a critical's effect, a weak spot's flash and blood, the
 * knock-back, the hit spark and sound, the damage number). Retail globals behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "gobj.h"
#include "gregion.h"
#include "gactpush.h"


typedef struct ghit_src {                 /* the attacker: any GoBase (a GoActor, GoParticle, GoLocusSword, GoXx) */
    uint8_t unk_000[0x10];
    uint8_t cls;                          /* +0x010 the class (GoBase's constructor's: 1 GoActor, 11 GoLocusSword, 13 GoMesh,
                                           * 14 GoParticle, 19 GoXx; every vtable's slot 0, 0x426bf0, returns it) */
    uint8_t unk_011;
    uint16_t sub;                         /* +0x012 GoXx: its sub (11: 0x46db80 aims the knock-back by 0x4ae7a0, sound 76) */
    uint8_t unk_014[0x3c];
    float pos[3];                         /* +0x050 (GoBase's position) */
    uint8_t unk_05c[0x80];
    float str;                            /* +0x0DC an actor's STR (pstats +0x08): the damage rolls' attack (0x46ce00 0x46cfd0
                                           * 0x46d1e0) */
#ifdef DE_GAME_YSF                        /* the volume and what follows 8 bytes further on (0x404a90) */
    uint8_t unk_0e0[0x30];
#else
    uint8_t unk_0e0[0x28];
#endif
    gcoll hit;                            /* +0x108 the hit volume (mask +0x10C: the target flags it hits) */
    float atk_add;                        /* +0x134 0x46ce00: added to the attack */
    float dmg_min;                        /* +0x138 0x46ce00: the least damage */
    float unk_13c;                        /* +0x13C (0x44c3c0's 5th argument) the knock-back's factor (0x46db80) */
    uint8_t unk_140;                      /* +0x140 (its 8th) the hit's weight: 0x46e930's reaction (1 medium, 2 heavy),
                                           * 0x46db80's guard (above 1: none; 0: the attacker pushed back) */
    uint8_t element;                      /* +0x141 0x46ce00: the target's resistance by it (255: none) */
    uint8_t unk_142;
    uint8_t unk_143;                      /* +0x143 (0x44c3c0's 9th argument) statuses a hit inflicts, by bit (0x46e930 →
                                           * 0x44f620) */
    float orbit_ang;                      /* +0x144 given a point: the volume's centre at this angle (+ r) about it, */
    float orbit_r;                        /* +0x148 this far out (x, z), */
    float orbit_h;                        /* +0x14C this high */
    int32_t left;                         /* +0x150 the calls left that test (−1: forever, 0: none) */
    int32_t unk_154;                      /* +0x154 (0x44c3c0 zeroes it) bit 2: a landed hurt ends its tests (left 0) */
#ifndef DE_GAME_YSF
    uint8_t unk_158[8];
#endif
    gplayer *owner;                       /* +0x160 GoLocusSword's: the actor it belongs to */
} ghit_src;

typedef struct ghit_tgt {                 /* a volume's owner 0x46d370 hits: a boss's weak spot (a GoXx of sub 16), a mesh, … */
    uint8_t unk_000[0x10];
    uint8_t cls;                          /* +0x010 (ghit_src.cls) */
    uint8_t unk_011;
    uint16_t sub;                         /* +0x012 GoXx: its sub (16 a weak spot) */
    uint8_t unk_014[0x3c];
    float pos[3];                         /* +0x050 */
    uint8_t unk_05c[0x44];
    gcoll coll;                           /* +0x0A0 */
    uint8_t unk_0cc[8];                   /* +0x0CC the contact list (0x46ca80) */
    float max_hp;                         /* +0x0D4 (pstats' place; a critical's effect gets its address) */
    float hp;                             /* +0x0D8 */
    float str;                            /* +0x0DC (pstats') */
    float def;                            /* +0x0E0 the damage rolls' defence (0x46ce00, 0x46d1e0; 999 or more: no minimum 1) */
    uint8_t unk_0e4[8];
    float resist[4];                      /* +0x0EC by element (pstats.unk_18; 0x46ce00: the damage × (1 − it), unchecked index) */
    uint8_t unk_0fc[0x64];
    int32_t boss;                         /* +0x160 a weak spot's boss: 0..4 the first five, 6 the seventh, 7 the eighth (their
                                           * pools); 8: no hit sound */
    int32_t one;                          /* +0x164 the fifth boss's: a hit takes 1 */
    uint8_t unk_168[8];
    float dealt;                          /* +0x170 a weak spot's damage taken, summed */
    int32_t quiet;                        /* +0x174 non-zero: no damage number */
} ghit_tgt;

#if UINTPTR_MAX == 0xffffffffu
#ifdef DE_GAME_YSF
_Static_assert(__builtin_offsetof(ghit_src, hit) == 0x110 && __builtin_offsetof(ghit_src, orbit_ang) == 0x14c &&
               __builtin_offsetof(ghit_src, orbit_h) == 0x154 && __builtin_offsetof(ghit_src, unk_154) == 0x15c, "ysf ghit_src");
#else
_Static_assert(__builtin_offsetof(ghit_src, pos) == 0x50 && __builtin_offsetof(ghit_src, unk_143) == 0x143 && __builtin_offsetof(ghit_src, unk_154) == 0x154, "ghit_src");
_Static_assert(__builtin_offsetof(ghit_src, hit) == 0x108 && __builtin_offsetof(ghit_src, element) == 0x141 &&
               __builtin_offsetof(ghit_src, orbit_ang) == 0x144 && __builtin_offsetof(ghit_src, left) == 0x150 &&
               __builtin_offsetof(ghit_src, owner) == 0x160, "ghit_src");
#endif
_Static_assert(__builtin_offsetof(ghit_src, sub) == 0x12 && __builtin_offsetof(ghit_src, str) == 0xdc, "ghit_src");
_Static_assert(__builtin_offsetof(ghit_tgt, str) == 0xdc && __builtin_offsetof(ghit_tgt, def) == 0xe0 &&
               __builtin_offsetof(ghit_tgt, resist) == 0xec, "ghit_tgt");
_Static_assert(__builtin_offsetof(ghit_tgt, sub) == 0x12 && __builtin_offsetof(ghit_tgt, coll) == 0xa0 &&
               __builtin_offsetof(ghit_tgt, hp) == 0xd8 && __builtin_offsetof(ghit_tgt, boss) == 0x160 &&
               __builtin_offsetof(ghit_tgt, quiet) == 0x174, "ghit_tgt");
#endif

typedef struct ghit_refs {                /* its inputs (retail addresses in the comments; the pools: g_gobj) */
    gplayer *const *players;              /* 0x578a80 [3] */
    gpool *recs;                          /* 0x57356c a pool of 8-byte records (0x4347d0 builds it, 0x433810 frees it; nothing
                                           * allocates): each record's first dword a target */
    const float *crit_rate;               /* 0x579a78 (pstate.stats.unk_10) a hit is critical when rand % 100 ≤ floor(it) + 1 */
    const int32_t *sword;                 /* 0x579c48 (pstate.sword) the worn sword: a critical's effect by it */
    const uint8_t *blood;                 /* 0x5676b3 the ini's BloodyEffectLevel: above 1 a weak spot bleeds */
    uint32_t *crit_once;                  /* 0x5a0ad0 bit 0: crit_rgb built (a function-local static's guard) */
    float *crit_rgb;                      /* 0x5a0ac4 [3] 0.5 each (the static) */
    const char *critical;                 /* .rdata 0x531660 "CRITICAL" */
} ghit_refs;
extern ghit_refs g_ghit;

typedef struct ghit_calls {               /* the unported callees, one per retail call site (rhost: retail call gates) */
    void (*pl_boost)(float v, int32_t scaled);                    /* 0x46ef8c → 0x44fea0 (boost_add, ported; cdecl; char) */
    int32_t (*pl_hurt)(ghit_src *a, gplayer *t, gcoll_hit *h);    /* 0x46ef9b → 0x46e930 (hurt_player, ported; cdecl) */
    int32_t (*act_hurt)(ghit_src *a, gplayer *t, gcoll_hit *h);   /* 0x46f083 → 0x46db80 (hurt_actor, ported; cdecl) */
    int32_t (*damage)(ghit_src *a, ghit_tgt *t, float atk_add, float dmg_min, int32_t element, int32_t crit);
                                                                  /* 0x46d4f6 → 0x46ce00 (dmg_roll, ported; cdecl) */
    void (*spot_boost)(float v, int32_t scaled);                  /* 0x46d553 → 0x44fea0 (boost_add, ported) */
    uint8_t (*blood)(uint32_t kind, uint32_t rgb, int32_t a3, int32_t a4, float a5, float a6, const float *at, float a8,
                     int32_t a9, int32_t a10);                    /* 0x46d82e → 0x4aaa60 (xx_blood, ported; cdecl; a9,
                                                                   * a10 char) */
    int32_t (*crit_cue)(int32_t k);                               /* 0x46d879 → 0x4d3dc0 (pad_cue, ported; cdecl) */
    void *(*crit_fx)(int32_t id, const float *at, const float *a3, const float *a4, int32_t a5, int32_t a6, const void *a7,
                     float a8, float a9, int32_t a10, int32_t a11, int32_t a12);   /* 0x46d930 → 0x429a20 (cdecl; a6, a10,
                                                                                    * a12 char) */
    void (*crit_se)(int32_t id, const float *at);                 /* 0x46d93f → 0x4432f0 (gs_play_at, ported; cdecl) */
    void (*crit_text)(ghit_tgt *t, const char *s, int32_t rgb);   /* 0x46d94e → 0x46cc50 (dmg_text, ported; usercall: t in ESI, s and rgb on
                                                                   * the stack, caller pops) */
    void *(*spark)(int32_t id, const float *at, const float *a3, const float *a4, int32_t a5, int32_t a6, const void *a7,
                   float a8, float a9, int32_t a10, int32_t a11, int32_t a12);     /* 0x46dae1 → 0x429a20 */
    void (*hit_se)(int32_t id, const float *at);                  /* 0x46daff → 0x4432f0 (gs_play_at, ported) */
    void (*number)(int32_t v, const float *at, int32_t a3);       /* 0x46db12 → 0x46cd10 (dmg_number, ported; cdecl) */
    int32_t (*particle_hit)(ghit_tgt *t, int32_t a, int32_t b, const float *at);   /* 0x46db31 → 0x48fb20 (particle_hit, ported; thiscall,
                                                                                    * retn 0Ch) */
    /* the sub-tests (ported here; rhost: their entry contexts, 0x46f0a0's body − 0x10) */
    int32_t (*test_player)(ghit_src *a, gplayer *t, int32_t exact);   /* 0x46f187 → 0x46ee90 */
    int32_t (*test_actor)(ghit_src *a, gplayer *t, int32_t exact);    /* 0x46f1bb → 0x46efb0 */
    int32_t (*test_object)(ghit_src *a, ghit_tgt *t, int32_t exact);  /* 0x46f1fa … 0x46f407 → 0x46d370 */
} ghit_calls;
extern ghit_calls g_ghit_calls;

void hit_start(void *o, int32_t side, int32_t n, int32_t a, float b, float c, float r, int32_t id, int32_t d, int32_t e,
               int32_t f);                /* FUN_0044c3c0 (thiscall, retn 28h) */
int32_t hit_test(int32_t players, void *src, const float *at, float r);   /* FUN_0046f0a0 (cdecl) */
int32_t hit_player(ghit_src *a, gplayer *t, int32_t exact);              /* FUN_0046ee90 (cdecl) */
int32_t hit_actor(ghit_src *a, gplayer *t, int32_t exact);               /* FUN_0046efb0 (cdecl) */
int32_t hit_object(ghit_src *a, ghit_tgt *t, int32_t exact);             /* FUN_0046d370 (cdecl) */
