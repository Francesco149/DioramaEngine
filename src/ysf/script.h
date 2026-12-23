/* ysf/script.h — GoScript (object/go_script.cpp, 0x4b6130..0x4b9df0): its destructor, its set-up, the interpreter. Ys VI's: gmisc.c, gscript_vm.c. */
#pragma once
#include "gactnew.h"
#include "gobj.h"
#include "gscr_flow.h"

struct gxx;
typedef struct ysvm_refs {
    const gobj_vt *vt_script, *vt_base;   /* .rdata 0x55d304, 0x55a91c */
    const uint8_t *paused, *run_on;       /* 0x59373b, 0x594761 */
    const uint8_t *halt;                  /* 0x594763 */
    uint32_t *flags;                      /* 0x5c5490 the variables */
    const uint8_t *steam_on, *galaxy_on;  /* 0x5bdc90, 0x5bdc91 */
    const double *aspect_x;               /* 0x596150 */
    int32_t *hurt;                        /* 0x5c5bd8 */
    const int32_t *new_game;              /* 0x5c5670 */
    int32_t *equip;                       /* 0x5c4328 */
    const int32_t *map, *title_map;       /* 0x5c4238, 0x5c4240 */
    uint8_t **maps;                       /* 0x59475c */
    uint8_t *fog_dim;                     /* 0x5c4297 */
    int32_t *bgm_kept;                    /* 0x5c5ce0 */
    const uint8_t *play_bgm, *play_effect;   /* 0x57d4be, 0x57d4bf */
    float *flash;                         /* 0x5c3f28 [0] now [1] target [2] speed [3], [4] its colours */
    uint32_t *fade_key;                   /* 0x593490 */
    float *goal;                          /* 0x5c4250 [2] */
    int32_t *goal_on;                     /* 0x605b3c */
    uint8_t *goal_done;                   /* 0x593728 */
    float *p258, *p260, *p274;            /* 0x5c4258 [2], 0x5c4260 [3], 0x5c4274 [3] */
    int32_t *p28c;                        /* 0x5c428c */
    float *p2bc, *clamp;                  /* 0x5c42bc [3], 0x5c42d0 [4] */
    int32_t *p2c8;                        /* 0x5c42c8 */
    uint8_t *tint_on;                     /* 0x5c4295 */
    int32_t *tint;                        /* 0x5c4290 */
    int32_t *pic_hold;                    /* 0x5c1f90 */
    int32_t *cam_blend;                   /* 0x5c40b0 */
    float *cam_rate;                      /* 0x5c40b4 */
    const uint8_t *ta_unset;              /* 0x5c1f7d */
    char *label, *place;                  /* 0x5948a8, 0x593744 */
    const float *byte_f;                  /* .rdata 0x558310 [256] */
    gplayer **player;                     /* 0x5945dc */
    uint32_t *dirty;                      /* 0x5c5488 */
    float *hp;                            /* 0x5c437c the player's stats: max HP, HP .. */
    int32_t *level;                       /* 0x5c4334 */
    const char *const *starts;            /* .rdata 0x559af8 */
    const int32_t *start;                 /* 0x5c562c */
    const int32_t *gems, *by_difficulty;  /* .rdata 0x55d2a4 [10], 0x55ba74 */
    const int32_t *difficulty;            /* 0x5c5648 */
    float *dmg_mul;                       /* 0x5c5cf4 */
    uint8_t *f_c90, *f_450, *killed;      /* 0x5c5c90, 0x5c5450, 0x5c43b8 (0x18 each) */
} ysvm_refs;
extern ysvm_refs g_ysvm;
struct gxx_flare_spec;
typedef struct ysvm_calls {               /* the CRT, the unported callees */
    void *(*op_new)(size_t n);                                                     /* 0x52fee5 */
    void (*op_delete)(void *p);                                                    /* 0x52f0b2 */
    void (*op_delete_arr)(void *p);                                                /* 0x52efaf */
    void (*ach_anya)(int32_t id);                                                  /* 0x502900 */
    void (*ach_pikkard)(int32_t id);
    void (*ach_ring)(int32_t id);
    void (*ach_berhardt)(int32_t id);
    void (*ach_black)(int32_t id);
    void (*ach_galbalan)(int32_t id);
    void (*ach_chris)(void);                                                       /* 0x502ea0 */
    void (*ach_elena)(void);                                                       /* 0x503050 */
    void (*ach_jewels)(void);                                                      /* 0x5037a0 */
    void (*ach_kills)(void);                                                       /* 0x502980 */
    void (*item_drop)(int32_t item, int32_t a, const float *at);                   /* 0x4e5830 */
    void (*xx_climb)(struct gxx *xx, const float *spec);                                  /* 0x4ee970 */
    const uint8_t *(*xx_wakes)(struct gxx *xx);                                                    /* 0x4eede0 */
    void (*xx_s24)(struct gxx *xx, const float *spec);                                    /* 0x4ef170 */
    void (*xx_shade)(struct gxx *xx, const char *name);                                  /* 0x4ef340 */
    int32_t (*xx_s26)(struct gxx *xx);                                                      /* 0x4ef540 */
    void (*xx_flare)(struct gxx *xx, const struct gxx_flare_spec *spec);                                  /* 0x4ea5f0 */
    uint32_t (*xx_283)(struct gxx *xx, const uint32_t *spec);                                    /* 0x4efb20 */
    void (*xx_293)(void *xx, const void *spec);                                    /* 0x4f15f0 */
    void (*xx_298)(void *xx, int32_t id, float x, float y, float z);               /* 0x4f2180 */
    void (*free_pl1)(void);                                                        /* 0x433e60 */
    void (*free_pl2)(void);                                                        /* 0x434440 */
    void (*auras_off)(void);                                                       /* 0x433d40 */
    void (*lock_pl)(void);                                                         /* 0x433dd0 */
    void (*items1)(const int32_t *ids, uint32_t n, int32_t base, uint32_t count, int32_t step, int32_t life, int32_t bits, const float *at, float size, float spin, float sp_lo, float sp_hi, float vy_lo, float vy_hi, float a_lo, float a_hi, uint32_t rgb);   /* 0x4e52e0 */
    void (*items2)(const int32_t *ids, uint32_t n, int32_t base, uint32_t count, int32_t step, int32_t life, int32_t bits, const float *at, float size, float spin, float sp_lo, float sp_hi, float vy_lo, float vy_hi, float a_lo, float a_hi, uint32_t rgb);
    void (*items3)(const int32_t *ids, uint32_t n, int32_t base, uint32_t count, int32_t step, int32_t life, int32_t bits, const float *at, float size, float spin, float sp_lo, float sp_hi, float vy_lo, float vy_hi, float a_lo, float a_hi, uint32_t rgb);
    void (*blood)(const float *at, int32_t n, uint32_t rgb, int32_t t, float f1, float f2, float f3, int32_t a, int32_t b);   /* 0x4ea160 */
} ysvm_calls;
extern ysvm_calls g_ysvm_calls;

void *yscript_delete(gscr *s, int32_t f);                              /* YSF_004b6130 */
void yscript_dtor(gscr *s);                                            /* YSF_004b6150 */
void yscript_setup(gscr *s, const char *path, const char *name, uint32_t n, const uint32_t *args);   /* YSF_004b61e0 */
void yscript_update(gscr *s);                                          /* YSF_004b63a0 */
void yscript_run(gscr *s);                                             /* YSF_004b63c0 */
extern uint32_t g_yscript_ran[512];                                    /* calls per funcid (rhost logs them) */
