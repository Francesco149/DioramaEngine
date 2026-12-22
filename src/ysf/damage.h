/* ysf/damage.h — what a landed hit does in Felghana (object/go_damage.cpp's range 0x479ce0..0x47e250): the hit test, the damage rolls, the hurt of a
 * player, an actor and a volume's owner, the kill's Exp and gold. No critical hits; the swords' elements instead (a bonus by the bracelet's level).
 * Shared with Ys VI: hp_add and the popups (gdamage.c), gold and Emel (genemy_c.c), the volumes' test and the contact list (gactpush.c). */
#pragma once
#include "gdamage.h"
#include "ghit.h"

typedef struct ydmg_refs {
    gplayer *const *players;              /* 0x5945dc [4] */
    const uint32_t *status;               /* 0x5c5cc0 bit 5: STR, DEF - 5 */
    const float *dmg_mul;                 /* 0x5c5cf4 */
    const uint8_t *boost;                 /* 0x5c5cfc bit 5: half the damage */
    int32_t *mirror;                      /* 0x5c5d24 hits the mirror takes */
    int32_t *hits;                        /* 0x5c572c */
    int32_t *hurt;                        /* 0x5c5bd8 */
    uint32_t *combo, *combo_t;            /* 0x5c5d0c (at most 99), 0x5c5d14 its time (at most 720) */
    const int32_t *boss_on;               /* 0x5c5610 */
    const int32_t *elem;                  /* 0x5c56e0 [3] the bracelets' levels: 1f, 18, 0d */
    const uint8_t *blood;                 /* 0x57c7de */
    uint8_t *const *kinds;                /* 0x5945fc the kinds' records from kind 14 */
    uint8_t *killed;                      /* 0x5c43b8 24 bytes by kind */
    gpool *recs;                          /* 0x5c223c */
    uint32_t *exp_once;                   /* 0x6067a4 */
    float *exp_dn;                        /* 0x60661c [3] by difficulty */
    uint32_t *obj_once;                   /* 0x606a5c bits 0..5: the scales below made */
    float *obj_one;                       /* 0x606a14 [6][3], the last bit's first */
    uint32_t *act_once;                   /* 0x606b64 */
    float *act_one;                       /* 0x606b1c [6][3] */
    uint32_t *new_id;                     /* 0x606628 */
    void *vt2;                            /* 0x55c4f8 */
} ydmg_refs;
extern ydmg_refs g_ydmg;


typedef struct ydmg_calls {               /* the unported callees by call site */
    void (*spot_boost)(float v);          /* 0x437d50 */
    void (*act_boost)(float v);
    void (*pl_boost)(float v);
    void (*spot_blood)(const float *at, int32_t a, uint32_t rgb, int32_t n, float b, float c, float d, int32_t e, int32_t f);   /* 0x4ea160 */
    void (*pl_blood)(const float *at, int32_t a, uint32_t rgb, int32_t n, float b, float c, float d, int32_t e, int32_t f);
    void (*particle)(void *o, int32_t a); /* 0x4b53f0 */
    float (*aim)(const void *o);          /* 0x4f4e90 */
    void (*stop)(gplayer *a);             /* 0x430b80 */
    void (*burst)(float a, const float *at, float b, float c, float d, float e, float f, float g);   /* 0x4e8c30 */
    void (*kill_mark)(void);              /* 0x502980 */
    int32_t (*act_phit)(void *self, void *o, int32_t a);   /* 0x40fab0 */
    int32_t (*pl_phit)(void *self, void *o, int32_t a);
    void (*status_add)(int32_t bit);      /* 0x434f10 */
    uint8_t (*revive)(void);              /* 0x433a90 */
    void (*sweat)(int32_t a, uint32_t rgb, int32_t b, const float *at, float c, float d, float e, float f, int32_t under);   /* 0x4e2fb0 */
    void (*voice)(const char *name, int32_t vol);          /* 0x423400 */
    void (*parts)(void *o);               /* 0x4b1470 */
} ydmg_calls;
extern ydmg_calls g_ydmg_calls;

float yexp_by_level(float exp, int32_t plv, int32_t tlv);   /* YSF_0047a4c0 */
int32_t ygold_scaled(int32_t gold);       /* YSF_0047a5c0 */
void yboss_award(const pstats *s);        /* YSF_0047a6d0 */
int32_t ydmg_roll(const void *a, const void *t, float atk_add, float dmg_min, uint32_t element);   /* YSF_0047a740 */
int32_t ydmg_player(const void *a, float atk_add);          /* YSF_0047a920 */
int32_t ydmg_ally(const void *a, const void *t, float atk_add, float dmg_min);   /* YSF_0047ab20 */
void yhit_flag(void *a);                  /* YSF_0047ae70 */
void ycom_pair_free(void *o);             /* YSF_0047e160 */
void *yobj2_new(void *o);                 /* YSF_0047e1a0 */
