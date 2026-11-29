/* gboss8a.h — GoBoss8 (the Ark of Napishtim, map 206 "Sacred Fight" — leg-17b): its parts' AI 0x48b190 (the update 0x48ce10
 * calls it, +0x1ac), the signed random 0x429240 and GoBoss8's fsin / fcos thunks 0x487aa0 / 0x487ab0.
 *
 * The AI walks the Ark's 34 parts (i = 0..33; part i's GoXx at +0x2178 + 4i, its frame's translation at +0x190 + 64i):
 *   part 0, while the fight's state (+0x28F8) is 4 (phase 2) — the core's dance, a state machine at +0x2C74:
 *     0: the core (+0x21FC, part 33) made hittable (+0xA0 |= 0x80); the Ark's stats = kind 12's (0x446af0: 5000 HP on
 *        Normal), its HP mirrored to +0x28B4 / +0x28B8 and to the core (HP = max, +0xE0 = the Ark's − 50, +0xEC..F4 0) → 1;
 *     1: wait until the core's height +0x2C80 (the goal) equals +0x2C7C (the level it rides at) → 2;
 *     2: at levels 3 or 5 (the player alive) effect 94 below the core (y − 3.82), +0x2C90 100, +0x2C8C 1, sound 140 → 3;
 *     3: at levels 4 or 2 (alive): the spin +0x2A18 (a random quarter: +0.005, −0.005 or none), 310 frames, effects 102 and
 *        181 on the frame 0x5a1be0 (181 0.75 below), sound 141 at (7 sin, level − 2.3, 7 cos) of the yaw +0x2908 − π, +0x2C94
 *        300 and a GoXx sub 20 (the light 0x568060: radius 8 / 9, 25 / 80) at 8.5 × the same → 4; else → 5;
 *     4: the timer +0x2C84 to +0x2C88 → 5; 5: at the end a random spin ((r & 15) − 8) / 100, sound 146 and the next level:
 *        0 / −4 → 3 (120), 3 → 4 (200), 4 → 5 (120), 5 → 2 (120), 2 → −4 (300) — +0x2BC8 (part 0's byte) on at 3 / 4 / 2;
 *   parts 7..10 (the beam turrets) and 11..32 (the shooters), while the state is 4 or 5 (phase 2 / dying): each its own
 *     machine (a float state; 7..10 at +0x3004 + 4i, 11..32 at +0x2CC8 + 4i) — flag +0x2AA0 + 4i = 1 (set outside the AI, unverified:
 *     destroyed): unless dying, retired (state 0, a random rate ±0.0005 + 0.001, flag 2); state 0: re-armed — HP 10, its home
 *     from .data 0x5681b8 / 0x5680b0 (7..10 / 11..32), a direction from it (XZ × 10, y 4 / XZ × 20, y 1); then each: 7..10 wait
 *     100 → 2 (π/2 reached: 0x488b30's) → 3: after 400 / 280 / 160 frames (by difficulty) and the player within 10 (alive):
 *     effect 202 aimed at him + sound 144 → 4: after 40 a shot (GoXx sub 17 kind 0x12, 0x5b, effect 204) → 5: after 100 back
 *     toward (the player's +0xAC x, 4, z) → 6: the rate +0x3074 − 0.006 until ≤ 0 → 3; 11..32: count 500 down → 2 → (π/2)
 *     → 5 (rate 0.2, direction (0.5, 0, 0.5)) → after 200 / 125 / 50 frames, within 10 (alive) → 3: effect 203 + sound 143
 *     → 4: after 30 a shot (kind 0x13, 0x67, effect 104) → 5;
 *   part 33 (the core), while the state is 4: +0x2BE9 = 0 < the level.
 * Then (+0x20D4 0: not paused): the clock +0x28FC; before phase 2 (state < 4) the three rings' lights — for each ring g (its
 * angles .rdata 0x532bf0, −1 ends a ring; its yaw +0x2918 + 4g; effects .rdata 0x533270 108 / 106 / 107) every light k gets
 * effect 93 (once: 0x5a1348[k]) on the frame 0x5a1460 + 64k (0x488b30 places them) and, after 100 frames, the ring's effect
 * (0x5a13c0[k]); the first time state 0 → 1 with sound 137 (+0x2C98 once); state 2: every light told to end (+0x190 3,
 * +0x194 1). State 2 → 3 (+0x2C88 0, flag 256 = 0x579ec8 on); 3 once flag 256 is off (the scene's) → 4: sound 139, music 2,
 * the script "DelayedZoomBlur", stats kind 12 again (the core too, its +0xE0 the Ark's − 100), pad cue 4, the time attack's
 * clock on (0x579cf4 = 1 when 0x579cf0).
 *
 * The offsets this file relies on (GoBoss8's object, the bytes of `this`): +0xD4 pstats (max_hp, +0xD8 hp, +0xDC str,
 * +0xE0 def), +0x190 + 64i the parts' positions, +0x20D4 paused, +0x2178 + 4i parts, +0x21FC the core, +0x2200 / +0x2204 +
 * 0x34i, +0x28B4 / +0x28B8 the HP copies, +0x28F8 state, +0x28FC clock, +0x2908 the yaw, +0x2918 + 4g the rings' yaws,
 * +0x2A18 the spin, +0x2AA0 + 4i flags, +0x2B28 + 4i, +0x2BC8 + i bytes, +0x2BEC + 4i, +0x2C70 + 4i (11..32 countdowns),
 * +0x2C74 the core's state, +0x2C7C / +0x2C80 the level / goal, +0x2C84 / +0x2C88 the timer / its end, +0x2C8C, +0x2C90,
 * +0x2C94, +0x2C98, +0x2CC8 + 4i (11..32 states) / + 12i (their homes), +0x2DD0 + 12i (their directions), +0x2F30 + 4i
 * (rates), +0x2F88 + 4i (11..32 timers), +0x2FDC + 12i (7..10 homes), +0x2FF4 + 4i (7..10 sub-timers), +0x3004 + 4i (7..10
 * states), +0x300C + 12i (7..10 directions), +0x3074 + 4i (rates), +0x3084 + 4i (7..10 timers). The parts' GoXx: +0x50
 * position, +0xA0 flags, +0xAC the sound's point, +0xD4 / +0xD8 / +0xDC / +0xE0 stats. */
#pragma once
#include <stdint.h>

struct gplayer;

typedef struct bs8a_refs {                  /* retail addresses in the comments */
    struct gplayer *const *players;       /* 0x578a80 [3]: [0] the player (+0x50 pos, +0xAC, +0xD8 hp) */
    const int32_t *difficulty;            /* 0x579c2c */
    int32_t *flag256;                     /* 0x579ec8 flag 256 (the phase change's scene; the kill) */
    const int32_t *ta_on;                 /* 0x579cf0 a time attack */
    int32_t *ta_run;                      /* 0x579cf4 its clock runs */
    float *frame;                         /* 0x5a1be0 the Ark's frame (a matrix): effects 102 / 181 ride it */
    void **fx102;                         /* 0x5a1340 */
    void **fx181;                         /* 0x5a133c */
    void **light_fx;                      /* 0x5a1348 [k] effect 93 per ring light */
    void **ring_fx;                       /* 0x5a13c0 [k] the ring's effect per light */
    float *light_frames;                  /* 0x5a1460 [k][16] */
    uint32_t *guard;                      /* 0x5a1d20 the function's static guards (bit 0: at181, bit 1: the light record) */
    float *at181;                         /* 0x5a1d14 [3] (0, 0, −0.75) */
    uint8_t *light_rec;                   /* .data 0x568060 the GoXx sub 20 record (0x4C; +0x24.. set once) */
} bs8a_refs;
extern bs8a_refs g_bs8a;

typedef void *bs8a_fx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                         const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (fx_spawn) */
typedef void *bs8a_shot_fn(struct gplayer *owner, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz,
                           float f10, float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18,
                           float f19, float f20, float f21, float f22);   /* 0x4b1fd0 (xx_projectile) */
typedef struct bs8a_calls {                 /* one per retail call site (depths: the body is entry − 0x180) */
    bs8a_fx_fn *fx94;                       /* 0x48b417 → 0x429a20 (depth 0x1b0) */
    bs8a_fx_fn *fx102;                      /* 0x48b5fd */
    bs8a_fx_fn *fx181;                      /* 0x48b751 */
    bs8a_fx_fn *fx202;                      /* 0x48bed5 */
    bs8a_fx_fn *fx203;                      /* 0x48c59c */
    bs8a_fx_fn *fx93;                       /* 0x48c9c2 */
    bs8a_fx_fn *fx_ring;                    /* 0x48cb3f */
    bs8a_shot_fn *shot7;                    /* 0x48c048 → 0x4b1fd0 (depth 0x1d8) */
    bs8a_shot_fn *shot11;                   /* 0x48c6e3 → 0x4b1fd0 (depth 0x1d8) */
    void (*bgm)(int32_t id, int32_t a);     /* 0x48ccd6 → 0x43df10 (depth 0x190) */
    void *(*script)(const char *name, int32_t quiet, int32_t a, int32_t b, int32_t raw);   /* 0x48cce8 → 0x43e070 (0x1a4) */
} bs8a_calls;
extern bs8a_calls g_bs8a_calls;

void boss8a_ai(void *o);                     /* FUN_0048b190 (thiscall) */
float boss8a_rand_sym(float a);              /* FUN_00429240 (cdecl; st0) */
float boss8a_rand_sym_v(float a, int32_t *eax);   /* the same, EAX's value too (the drawn difference) */
long double boss8a_fsin(float x);            /* FUN_00487aa0 (stdcall, retn 4; st0) */
long double boss8a_fcos(float x);            /* FUN_00487ab0 (stdcall, retn 4; st0) */
