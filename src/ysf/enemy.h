/* ysf/enemy.h — the enemies' updates by state (.data 0x591350; docs/findings/ysf-enemy-states.tsv): one template, `yenemy_update`, a row per state with
 * its AI and what it has beside the template; the pieces the AIs share. The AIs: enemy1.c (states 4 .. 17), enemy2.c (18 .. 36), enemy3.c (37 .. 53), enemy4.c (54 .. 59, 63), entrio.c (60 .. 62), enemy5.c (64 .. 70), enemy6.c (71 .. 79), enemy7.c (80 .. 84; state 3's is aistep.c yai_hop). */
#pragma once
#include "gregion.h"

struct gxx;
struct gxx_lightrec;
typedef struct yen_refs {
    const uint8_t *frozen;                /* 0x59373a the enemies stand still */
    const int32_t *idle;                  /* 0x5c5614 all of them idle */
    const float *step;                    /* 0x57c774 (gdraw's pacer: added to state 5's ai.unk_730 a call) */
    const int32_t *rush, *difficulty;     /* 0x5c5644, 0x5c5648 */
    const float *speed_by;                /* .data 0x5914a4 by the difficulty: state 11's speed */
    const int32_t *alone;                 /* 0x5c5654 state 35 never loses its target */
    int32_t *ring;                  /* 0x5c5678 a boss fight: the states 37, 46 kept inside */
    const int32_t *guard_wait;            /* .rdata 0x55a22c by the difficulty: its calls between two guards */
    int32_t *shake_t;                     /* 0x5c428c the view shaken: calls, */
    float *shake;                         /* 0x5c4274 [3] by how much */
    const uint32_t *equip;                /* 0x5c4324 the equipment's flags: bit 15, the states 43, 44 do not rise again */
    int32_t *trio;                        /* 0x5c5684 the three's number (entrio.c) */
    const float *hp;                      /* 0x5c4380 the player's HP */
    const int32_t *boss_on;               /* 0x5c5610 (damage.h) */
    uint8_t *const *actors;               /* 0x594750 the actors' records, 0x200 bytes a kind */
    float *shell, *shock;                 /* 0x6068dc, 0x6068cc [4] the statics of its two effects' size, [3] their guard */
    const int32_t *shell_wait;            /* .rdata 0x55a238 by the difficulty */
    const float *up;                      /* 0x590ef8 */
    struct rhud *bar;                     /* 0x57f054 the boss's HP bar */
    const int32_t *half;                  /* 0x5c5738 (pstate.h) */
    const uint8_t *held;                  /* 0x593739 (update.h no_exit): a partner stands still */
    int32_t *follows;                     /* 0x5c564c he is with the player */
    float *partner_hp;                    /* 0x5c5d1c */
    const int32_t *raval;                 /* 0x5c5690 */
    int32_t *rage;                        /* 0x5c5bcc state 83 rages */
    int32_t *no_drops;                    /* 0x5c5bc8 */
    const float *part_reach;              /* .rdata 0x55a25c by the difficulty: the states 65, 66 */
    const int32_t *alive;                 /* 0x5c5618 the counted enemies alive */
    float *tint4;                         /* 0x606a60 state 67's function statics: four colours, [12] the guard's bits; */
    struct gxx_lightrec *tint_light;      /* 0x6065d0 its light (the colour of the first one for good) */
    const int32_t *duel;                  /* 0x5c567c state 69's fight: 1, 2 */
    float *sway;                          /* 0x5c4258 [2] beside the shake (state 68's motion 7) */
    struct gplayer **parts;               /* 0x59487c [9] state 64's parts, the nearest first */
    const float *places;                  /* .data 0x58fe54 [5][3] where it goes down */
    const float *pace;                    /* .rdata 0x55a244 by the difficulty: state 64's speeds, */
    const int32_t *dives;                 /* .rdata 0x55a250 how often it dives rather than shoots */
    int32_t *part_look;                   /* 0x5c5680 0 whole, 1 .. 5 down through the floor and up */
    int32_t *cam_blend;                   /* 0x5c40b0 */
    float *cam_rate;                      /* 0x5c40b4 */
} yen_refs;
extern yen_refs g_yen;

typedef struct yen_calls {                /* the unported callees */
    void (*blood)(const float *at, int32_t a, uint32_t rgb, int32_t n, float b, float c, float d, int32_t e, int32_t f);   /* 0x4ea160 (state 39) */
    void (*items)(const int32_t *ids, uint32_t n, int32_t base, uint32_t count, int32_t step, int32_t life, int32_t bits, const float *at,
                  float size, float spin, float sp_lo, float sp_hi, float vy_lo, float vy_hi, float a_lo, float a_hi, uint32_t rgb);   /* 0x4e52e0 (state 80) */
} yen_calls;
extern yen_calls g_yen_calls;

typedef void yen_ai_fn(gplayer *a);
void yenemy_update(gplayer *a, int32_t state);   /* the states' updates (YSF_ citations in enemy.c) */

int32_t yen_rnd(int32_t n);                      /* random_u15() % n, signed */
void yen_start(gplayer *a, int32_t rec, uint8_t hover);   /* an AI's first call: ai_init, the walk (and the hover) of the enemies' record */
void yen_keep_out(gplayer *a);
void yen_pick(gplayer *a, int32_t ev, int32_t n, int32_t m, int32_t per_mille, float range, int32_t n2, int32_t m2);
uint8_t yen_faces(const gplayer *a, float cone);
uint8_t yen_ready(const gplayer *a);
uint8_t yen_wants(gplayer *a, float range, int32_t per_mille, float cone);
void yen_strike(gplayer *a, int32_t mot, int32_t ev, int32_t t, int32_t n, int32_t m);
uint8_t *yen_fx(gplayer *a, int32_t id);
void yen_rides(gplayer *a, uint8_t *fx);
void yen_turn_away(gplayer *a, float ang);
void yen_hop_up(gplayer *a, float v);
void yen_egg(gplayer *a);                 /* state 25's bomb on its way down, at the end of the update */
void yen_burst(gplayer *a);               /* state 42's death, */
void yen_rise_before(gplayer *a, uint8_t veil), yen_rise_after(gplayer *a, uint8_t veil);   /* 43's, 44's (veil): what their updates do about yai_die */
void yen_hop_back(gplayer *a, float range);   /* the states 18, 46: ready again, now and then a hop back from a player who moves within range */

void yen_reflect(gplayer *a, float reach, float r2, uint32_t first, uint32_t last);   /* the frames of its strike that put his effects 20, 21 out */

void yen_shell(gplayer *a);               /* YSF_00461a10 the state 63's (and 71's) closed form's effect, */
void yen_shock(gplayer *a);               /* YSF_00461c00 the shock as it opens or goes */

uint8_t yen_shell_strikes(gplayer *a, float part);   /* enemy4.c, for the state 71 too */
void yen_shell_rests(gplayer *a, int32_t n, int32_t m);
void yen_shell_fades(gplayer *a);
uint8_t yen_struck(gplayer *a, uint32_t n);

void yen_takes_along(gplayer *a);         /* state 70's death, before yai_die */
void yen_lands(gplayer *a);               /* state 83's landings, at the end of the update */
void yen_rain(gplayer *a);                /* state 76's debris, at the end of the update */
void yen_leaper(gplayer *a, int32_t rec, uint8_t late);   /* the states 73, 81 (late) */
uint8_t yen_he_swings(int32_t m);         /* the states 74, 83: */
void yen_flies(gplayer *a, int32_t m);
void yen_circles(gplayer *a);
void yen_keeps_off(gplayer *a, float dist, float *v);
void yen_leaps_off(gplayer *a, float vx, float vz);
void yen_wakes(gplayer *a, int32_t m);


typedef struct yen_trio {                 /* the states 60 .. 62: the three that live, their AIs */
    gai *x[3];
    gplayer *t[3];
} yen_trio;
void yen_trio_turn(gai **xs, gplayer **ts, gai *x, gplayer *a, int32_t who);
void yen_trio_dies(yen_trio *w, gplayer *a, int32_t who);
void yen_trio_strike(gai *x, gai *const *xs, gplayer *a, gplayer *const *t, int32_t who);
void yen_trio_fall(gplayer *a, int32_t who, gai *x, gplayer *const *t);
uint8_t yen_trio_last(gai *x, gplayer *a, int32_t who);

void yen_ai4(gplayer *a);                 /* YSF_0043d600 */
void yen_ai5(gplayer *a);                 /* YSF_0043dff0 */
void yen_ai6(gplayer *a);                 /* YSF_0043e7a0 */
void yen_ai7(gplayer *a);                 /* YSF_0043f530 */
void yen_ai8(gplayer *a);                 /* YSF_0043fb30 */
void yen_ai9(gplayer *a);                 /* YSF_00440070 */
void yen_ai10(gplayer *a);                /* YSF_00440a20 */
void yen_ai11(gplayer *a);                /* YSF_00440e60 */
void yen_ai12(gplayer *a);                /* YSF_004414a0 */
void yen_ai13(gplayer *a);                /* YSF_00441950 */
void yen_ai14(gplayer *a);                /* YSF_004421d0 */
void yen_ai15(gplayer *a);                /* YSF_00442d40 */
void yen_ai16(gplayer *a);                /* YSF_00443370 */
void yen_ai17(gplayer *a);                /* YSF_00443f10 */
void yen_ai18(gplayer *a);                /* YSF_00444b80 */
void yen_ai19(gplayer *a);                /* YSF_004451a0 */
void yen_ai20(gplayer *a);                /* YSF_00445db0 */
void yen_ai21(gplayer *a);                /* YSF_00446970 */
void yen_ai22(gplayer *a);                /* YSF_00446fb0 */
void yen_ai23(gplayer *a);                /* YSF_004474d0 */
void yen_ai24(gplayer *a);                /* YSF_00447df0 */
void yen_ai25(gplayer *a);                /* YSF_00448b30 */
void yen_ai26(gplayer *a);                /* YSF_00449510 */
void yen_ai27(gplayer *a);                /* YSF_00449bb0 */
void yen_ai28(gplayer *a);                /* YSF_0044a250 */
void yen_ai29(gplayer *a);                /* YSF_0044a8d0 */
void yen_ai30(gplayer *a);                /* YSF_0044adf0 */
void yen_ai31(gplayer *a);                /* YSF_0044b3b0 */
void yen_ai32(gplayer *a);                /* YSF_0044ba80 */
void yen_ai33(gplayer *a);                /* YSF_0044c4a0 */
void yen_ai34(gplayer *a);                /* YSF_0044cf10 */
void yen_ai35(gplayer *a);                /* YSF_0044d660 */
void yen_ai36(gplayer *a);                /* YSF_0044ddc0 */
void yen_ai37(gplayer *a);                /* YSF_0044ed30 */
void yen_ai38(gplayer *a);                /* YSF_0044f440 */
void yen_ai39(gplayer *a);                /* YSF_0044f8a0 */
void yen_ai40(gplayer *a);                /* YSF_0044fe40 */
void yen_ai41(gplayer *a);                /* YSF_00450a30 */
void yen_ai42(gplayer *a);                /* YSF_004510c0 */
void yen_ai43(gplayer *a);                /* YSF_00451a50 */
void yen_ai44(gplayer *a);                /* YSF_00452430 */
void yen_ai45(gplayer *a);                /* YSF_00452f60 */
void yen_ai46(gplayer *a);                /* YSF_004536b0 */
void yen_ai47(gplayer *a);                /* YSF_00453db0 */
void yen_ai48(gplayer *a);                /* YSF_00454380 */
void yen_ai49(gplayer *a);                /* YSF_00455160 */
void yen_ai50(gplayer *a);                /* YSF_00455690 */
void yen_ai51(gplayer *a);                /* YSF_00455980 */
void yen_ai52(gplayer *a);                /* YSF_00456060 */
void yen_ai53(gplayer *a);                /* YSF_004564a0 */
void yen_ai54(gplayer *a);                /* YSF_00456640 */
void yen_ai55(gplayer *a);                /* YSF_004571f0 */
void yen_ai56(gplayer *a);                /* YSF_004577b0 */
void yen_ai57(gplayer *a);                /* YSF_00458430 */
void yen_ai58(gplayer *a);                /* YSF_004586b0 */
void yen_ai59(gplayer *a);                /* YSF_00458c10 */
void yen_ai60(gplayer *a);                /* YSF_0045c0b0 */
void yen_ai61(gplayer *a);                /* YSF_0045dec0 */
void yen_ai62(gplayer *a);                /* YSF_0045fdd0 */
void yen_ai63(gplayer *a);                /* YSF_00461de0 */
void yen_ai64(gplayer *a);                /* YSF_004628f0 */
void yen_ai65(gplayer *a);                /* YSF_00464fa0 */
void yen_ai66(gplayer *a);                /* YSF_00465340 */
void yen_ai67(gplayer *a);                /* YSF_004656f0 */
void yen_ai68(gplayer *a);                /* YSF_00466f40 */
void yen_ai69(gplayer *a);                /* YSF_00469500 */
void yen_throws(gplayer *a);              /* YSF_00469320 its shots as it vanishes */
void yen_ai70(gplayer *a);                /* YSF_0046bd50 */
void yen_ai71(gplayer *a);                /* YSF_0046ee50 */
void yen_ai72(gplayer *a);                /* YSF_004706e0 */
void yen_ai73(gplayer *a);                /* YSF_00470b20 */
void yen_ai74(gplayer *a);                /* YSF_00471bb0 */
void yen_ai75(gplayer *a);                /* YSF_00472cd0 */
void yen_ai76(gplayer *a);                /* YSF_00473730 */
void yen_ai77(gplayer *a);                /* YSF_00473f00 */
void yen_ai78(gplayer *a);                /* YSF_00474720 */
void yen_ai79(gplayer *a);                /* YSF_00474fe0 */
void yen_ai80(gplayer *a);                /* YSF_00475370 */
void yen_ai81(gplayer *a);                /* YSF_00475eb0 */
void yen_ai82(gplayer *a);                /* YSF_00476f30 */
void yen_ai83(gplayer *a);                /* YSF_00477570 */
void yen_ai84(gplayer *a);                /* YSF_00479040 */
