/* gboss8.h — GoBoss8 (the Ark of Napishtim, map 206 "Sacred Fight" — leg-17b): its virtual update 0x48ce10 (vtable
 * 0x53308c slot 2) and the update's helpers: the orbs' death 0x48a960, the core's death 0x48acc0, the orbs' beams 0x48a1d0,
 * the electrified floor 0x48a570, the core's beam 0x48a720, the floor's sparks 0x487b00, a ring part's death 0x487bb0
 * (src/gboss8.c, row set gb8u). The AI 0x48b190 (gboss8a.c), the pose 0x488b30 (gboss8m.c), the set-up / draw / lifecycle
 * (gboss8s.c) are their own sets: the update reaches the AI and the pose through retail call gates (their rows land on the
 * ports).
 *
 * The fight (state +0x28F8): 0 the intro, 1 phase 1 — three orbs (parts 1..3) whose HP sum is the boss's (+0xD8); each
 * takes damage only from its own sword (0x579c48: orb 1 the sword 0 = Livart, 2 Brillante, 3 Ericcil; the others' DEF 999,
 * retail's per-sword DEF +0x28E8..+0x28F0 otherwise); the player held outside r 17 (17.00000953674316) while state < 4;
 * each orb's beams (0x48a1d0: the angles at .rdata 0x532bf0, r 20) hurt; the third orb down → state 2 (the transition) —
 * 4 phase 2: the ring parts 11..32 and the parts 7..10 take damage into the boss's HP (the core's, +0x28B8); the floor
 * (0x48a570: −5 HP a tick while the beam timer +0x2C90 is in 0..80 and the player's y is near the floor) and the core's beam
 * (0x48a720: timer +0x2C94 in 80..280); the core (part 33) down → state 5, flag 256 (0x579ec8) after 100 frames alive.
 *
 * GoBoss8's object (pool GP_BOSS8; offsets the update uses, retail's — the other GoBoss8 sets keep their own accessors):
 *   +0x014 hud id   +0x050 pos[3]   +0x0A8 radius   +0x0D4 pstats (max_hp +0xD4, hp +0xD8)
 *   +0x9E0 rmesh_ctx * (bounding sphere +0x94 / r +0xA0)   +0x1FBC the HP the HUD last got
 *   +0x204C + 4i the parts' hit ids   +0x20D4 the script's queue on   +0x20D8 its command   +0x211C the intro's trigger
 *   +0x2178 + 4i parts[0..33] (GoXx: +0x50 pos, +0xA0 coll mask (0x80 = on), +0xAC coll centre, +0xDC STR, +0xE0 DEF,
 *            +0x170 the damage pending)
 *   +0x2200 + 0x34i the parts' stats (pstats: hp +4, DEF +0xC)   +0x28B8 = parts[33]'s hp (the core)
 *   +0x28E8..+0x28F0 the orbs' DEF by sword   +0x28F4 orbs down   +0x28F8 state   +0x2900 the ring's turn sign (±1)
 *   +0x2904 the sign's flips   +0x2908 + 4i the parts' yaws ([0] the ring)   +0x2AA0 + 4i the parts' death steps
 *   +0x2BC8 + i the parts on (bytes)   +0x2C7C the core's height   +0x2C88 the death clock   +0x2C90 / +0x2C94 the floor's /
 *   the beam's timers   +0x2C98 the beams' sound on   +0x30B4 the death's frames */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "gactpush.h"
#include "ghit.h"

struct rhud;
struct gplayer;

typedef struct bs8u_refs {                  /* retail addresses in the comments */
    const uint8_t *paused;                /* 0x577d07 */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws */
    struct gplayer *const *players;       /* 0x578a80 [3]: [0] the player */
    struct rhud *hud;                     /* 0x567788 the boss's HUD object */
    int32_t *boss_on;                     /* 0x579c5c */
    int32_t *ta_run;                      /* 0x579cf4 the time attack's clock runs (0 at the core's death) */
    int32_t *intro_t;                     /* 0x579d2c 20 at the intro's trigger */
    const int32_t *sword;                 /* 0x579c48 the sword in hand (0 Livart, 1 Brillante, 2 Ericcil) */
    const float *pl_hp;                   /* 0x579a6c the player's HP (gdamage.h) */
    int32_t *ark_dead;                    /* 0x579ec8 flag 256 */
    uint32_t *ps_dirty;                   /* 0x579ac0 (|= 0x75 at a floor hit) */
    void *const *orb_fx;                  /* 0x5a132c [4] each orb's effect (+0x190 3, +0x194 1 when it fades) */
    uint32_t *light_once;                 /* 0x5a1cfc bit 0: the orbs' light record built */
    uint8_t *light_rec;                   /* 0x568010 the orbs' GoXx sub-20 light record (0x4C bytes) */
    uint32_t *core_once;                  /* 0x5a1d10 bit 0: the core's light colour built */
    float *core_light;                    /* 0x5a1d00 [4] (0.75, 0.75, 0.75, 0) */
    const float *beam_angles;             /* .rdata 0x532bf0 [24] the orbs' beams by orb (degrees, −1 ends each) */
    void (*draw_cb)(drawrec *r, uint32_t arg);   /* the type-0 record's callback: retail 0x48af40 (gboss8s.c) */
} bs8u_refs;
extern bs8u_refs g_bs8u;

/* one pointer per retail call site whose callee has gates of its own (a context), or is another set's / unported */
typedef struct bs8u_calls {
    void (*pose)(void *o);                /* 0x48ce25 → 0x488b30 (gboss8m.c) */
    void (*ai)(void *o);                  /* 0x48cfb7 → 0x48b190 (gboss8a.c) */
    void (*orb_dead)(void *o, uint32_t i);    /* 0x48d145 → 0x48a960 */
    void (*core_dead)(void *o, uint32_t i);   /* 0x48d2fb → 0x48acc0 */
    void (*beams)(void *o);               /* 0x48d319 → 0x48a1d0 */
    void (*floor)(void *o);               /* 0x48d331 → 0x48a570 */
    void (*beam)(void *o);                /* 0x48d344 → 0x48a720 */
    void *(*fx_orb)(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                    const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x48aac0 → 0x429a20 */
    void *(*fx_core)(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                     const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);  /* 0x48adf5 → 0x429a20 */
    void (*boost_beams)(float v, int32_t s);  /* 0x48a513 → 0x44fea0 */
    int32_t (*hurt_beams)(ghit_src *a, struct gplayer *t, gcoll_hit *h);   /* 0x48a51f → 0x46e930 */
    void (*boost_beam)(float v, int32_t s);   /* 0x48a941 */
    int32_t (*hurt_beam)(ghit_src *a, struct gplayer *t, gcoll_hit *h);    /* 0x48a94d */
    void (*number_floor)(int32_t v, const float *at, int32_t rgb);        /* 0x48a6b4 → 0x46cd10 */
    void (*boost_floor)(float v, int32_t s);  /* 0x48a6c8 */
    void (*stats_floor)(void);            /* 0x48a6dc → 0x42ecf0 */
} bs8u_calls;
extern bs8u_calls g_bs8u_calls;

void boss8_update(void *o);               /* FUN_0048ce10 (thiscall; vtable slot 2) */
void boss8_orb_dead(void *o, uint32_t i); /* FUN_0048a960 (thiscall, retn 4) */
void boss8_core_dead(void *o, uint32_t i);/* FUN_0048acc0 (thiscall, retn 4) */
void boss8_beams(void *o);                /* FUN_0048a1d0 (thiscall) */
void boss8_floor(void *o);                /* FUN_0048a570 (thiscall) */
void boss8_beam(void *o);                 /* FUN_0048a720 (thiscall) */
void *boss8_spark(struct gplayer *a, float ang, uint32_t rgba);   /* FUN_00487b00 (usercall: EAX a; cdecl a2, a3; EAX) */
void boss8_part_off(void *o, uint32_t i); /* FUN_00487bb0 (thiscall, retn 4) */
