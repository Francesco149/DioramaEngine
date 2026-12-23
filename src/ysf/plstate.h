/* ysf/plstate.h — the player in Felghana (object/go_actor*.cpp's ranges 0x432220..0x434d70 and 0x434f10..0x4386a0): his statuses and boosts, the
 * bracelets' magic (three swords there: the elements 1f, 18, 0d), the attacks, the controller. What is as in Ys VI: gactidle.c, gplstate.c (pl_talk). */
#pragma once
#include "gregion.h"
#include "gmotion.h"

typedef struct ypl_refs {
    gplayer *const *player;               /* 0x5945dc */
    const int32_t *busy_a, *busy_b;       /* 0x5948a0, 0x5948a4 */
    uint32_t *status;                     /* 0x5c5cc0 1, 8, 0x10, 0x20 */
    int32_t *status_t;                    /* 0x5c5cc4 [4] */
    uint32_t *boosts;                     /* 0x5c5cfc 1 STR, 8 DEF, 0x10 MP, 0x20 the boost */
    int32_t *boost_t;                     /* 0x5c5d00 [3] */
    float *gauge;                         /* 0x5c5d18 the boost's (at most 30000) */
    int32_t *mirror;                      /* 0x5c5d24 */
    float *charge;                        /* 0x5c5ca8 the magic's */
    int32_t *charge_lv;                   /* 0x5c5cac 0 .. 2 */
    float *mp_trail;                      /* 0x5c5cf8 */
    uint32_t *combo, *combo_last;         /* 0x5c5d0c, 0x5c5d10 */
    int32_t *combo_t;                     /* 0x5c5d14 */
    uint8_t *auto_run;                    /* 0x5c5d20 */
    const int32_t *spring;                /* 0x5c5704 */
    const int32_t *env_map;               /* 0x5c5cd8 */
    int32_t *env_cur;                     /* 0x5c42e0 */
    const uint8_t *env_on;                /* 0x57d4c1 */
    uint8_t *snd_dev;                     /* 0x601f88 (+4: it has a property set) */
    const int32_t *elem;                  /* 0x5c56e0 [3] the bracelets' levels */
    int32_t *cheated;                     /* 0x5c5724 */
    const float *view_yaw;                /* 0x5b6324 */
    const float *run_mag;                 /* 0x5b6428 */
    const uint8_t *flash;                 /* 0x5c4298 */
    const uint8_t *cfg;                   /* 0x57d4ce [+0] a double tap runs, [+1] the attack held charges, [+2] always running */
    uint8_t *cheats;                      /* 0x57d4d3 [4] a level, gold, emel, the pickups */
    const uint8_t *cleared;               /* 0x5bdc94 [+0] the difficulty, [+1] the game cleared */
    uint32_t *atk_seq;                    /* 0x593268 */
    int32_t *xx35_n;                      /* 0x594f2c */
    const int32_t *map;                   /* 0x5c4238 */
    const uint16_t *const *combo_tab;     /* .data 0x57d3c4 [4] the attacks' motions by the sword's level, [4] in the air */
    const int8_t *mot_class;              /* .rdata 0x55bd48 by motion id */
    uint32_t *rv_guard, *st_guard, *bo_guard, *mg_guard;   /* 0x606924, 0x606914, 0x606bbc, 0x606904 */
    float *rv_at, *st_at, *bo_at, *mg_at1, *mg_at2;        /* 0x606918, 0x606908, 0x606bb0, 0x6068f8, 0x6068ec [3] */
} ypl_refs;
extern ypl_refs g_ypl;

struct gxx;
typedef struct ypl_calls {                /* the unported callees */
    void (*blood)(const float *at, int32_t a, uint32_t rgb, int32_t n, float b, float c, float d, int32_t e, int32_t f);   /* 0x4ea160 */
    void (*items)(const int32_t *ids, uint32_t n, int32_t base, uint32_t count, int32_t step, int32_t life, int32_t bits, const float *at,
                  float size, float spin, float sp_lo, float sp_hi, float vy_lo, float vy_hi, float a_lo, float a_hi, uint32_t rgb);   /* 0x4e52e0 */
    void (*ach_spot)(void);               /* 0x503ad0 (platform) */
    void (*ach_level)(int32_t level);     /* 0x503600 (platform) */
    void (*pickup)(int32_t n, struct gxx *x, float px, float py, float pz);   /* 0x4f2180 (enemy5.c yxx_spout) */
} ypl_calls;
extern ypl_calls g_ypl_calls;

void ypl_ach_spot(const gplayer *a);
void yactor_die1(gplayer *a);             /* YSF_00432220 */
void yactor_state1(gplayer *a);           /* YSF_00432630 */
uint8_t ypl_revive_item(void);            /* YSF_00433a90 */
void ypl_boosts_end(void);                /* YSF_00433d20 */
void ypl_auras_off(void);                 /* YSF_00433d40 */
void ypl_auras2_off(void);                /* YSF_00433dd0 */
void ypl_auras(void);                     /* YSF_00433e60 */
void ypl_auras2(void);                    /* YSF_00434440 */
void ypl_status(void);                    /* YSF_004348c0 */
void ypl_boost_tick(int32_t force);       /* YSF_00434d70 */
void ypl_status_add(int32_t bits);        /* YSF_00434f10 */
void ypl_boost_add(int32_t bits, float v);   /* YSF_004355e0 */
void ymot_locus(gchan *c, gplayer *a, const int32_t *d);   /* YSF_00435be0 */
void ypl_skin(gplayer *a);                /* YSF_00435e20 */
void ypl_state(gplayer *a, float ang, int32_t wheel, int32_t mouse, int32_t k);   /* YSF_00435e80 */
void ypl_sword_pick(gplayer *a, int32_t wheel);   /* YSF_00437c40 */
void ypl_gauge_add(float v);              /* YSF_00437d50 */
void ypl_magic(float v, int32_t scaled, int32_t held);   /* YSF_00437fb0 */
int32_t ypl_magic_kind(void);             /* YSF_00438500 */
int32_t ypl_magic_lv(void);               /* YSF_00438600 */
int32_t ypl_mot_elem(void);               /* YSF_00438630 */
void ypl_attack(gplayer *a, int32_t magic);   /* YSF_004386a0 */
