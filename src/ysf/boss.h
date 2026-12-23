/* ysf/boss.h — Felghana's bosses (object/go_boss1.cpp .. go_boss8.cpp): what they share. Every boss has the head below (the script's
 * commands at +0x228: gmisc.c boss_script_cmd), plays one motion, eases toward what a script asked for, has its volumes on its model's
 * points, a mirror target (gres.c, gboss2.c mirror_pass) its shadow is drawn from. Retail has all of it inlined in each boss. */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "gboss1.h"
#include "gmisc.h"
#include "gmotobj.h"
#include "gobj.h"
#include "gregion.h"
#include "gxx.h"
#include "pstats.h"
#include "ranimstep.h"
#include "rmesh.h"

typedef struct yboss {                    /* bosses 1, 2, 4 and 8; the third and the last but one have more models, the fifth + 4 */
    uint8_t unk_000[0x14];
    int32_t id;                           /* +0x014 the HUD's owner */
    uint8_t unk_018[8];
    D3DMATRIX xform;                      /* +0x020 its place (row 3: +0x50) */
    D3DMATRIX local;                      /* +0x060 its yaw */
    gcoll coll;                           /* +0x0A0 its first volume; the chain goes on through the block of the others */
    uint32_t ncontact;                    /* +0x0CC */
    gcontact *contacts;                   /* +0x0D0 */
    pstats stats;                         /* +0x0D4 */
    uint8_t unk_110[0x50];
    rmesh_ctx *mdl[4];                    /* +0x160 the body, … */
    ranim_ctl ctl;                        /* +0x170 */
    float alpha;                          /* +0x210 */
    float yaw;                            /* +0x214 */
    float glow;                           /* +0x218 a hit's flash, down 0.075 a frame */
    float hud_hp;                         /* +0x21C the HP the HUD has */
    int32_t state;                        /* +0x220 the motion */
    uint32_t atk_id;                      /* +0x224 */
    wg_bqueue q;                          /* +0x228 the script's: on: no AI */
    int32_t prev;                         /* +0x270 the motion before */
} yboss;
_Static_assert(__builtin_offsetof(yboss, stats) == 0xd4 && __builtin_offsetof(yboss, mdl) == 0x160 && __builtin_offsetof(yboss, ctl) == 0x170 &&
               __builtin_offsetof(yboss, alpha) == 0x210 && __builtin_offsetof(yboss, q) == 0x228 && __builtin_offsetof(yboss, prev) == 0x270 &&
               sizeof(wg_bqueue) == 0x48, "yboss");

typedef struct yboss_refs {
    const uint8_t *paused;                /* 0x59373b */
    const uint8_t *whole;                 /* 0x594761 */
    const uint8_t *drawn;                 /* 0x594760 */
    const float *step;                    /* 0x57c774 */
    uint8_t *faded;                       /* 0x5c42cc not 0: a boss's record goes to layer 11 at alpha 1 too */
    struct rhud *bar;                     /* 0x57f054 */
    float *light;                         /* 0x5c5d60 [4] with DP3Bump */
    uint32_t *mirror_tex;                 /* 0x605a10 */
    const float *up;                      /* 0x590ef8 */
    struct gplayer *const *player;        /* 0x5945dc */
    int32_t *ta_run;                      /* 0x5c5710 the time attack's clock */
    const int32_t *solid;                 /* 0x5c5778 not 0: the first boss's second body is not drawn */
    int32_t *won;                         /* 0x5c577c, */
    uint8_t *won_b;                       /* 0x5c4460: 1 at a boss's end */
    uint32_t *atk_seq;                    /* 0x593268 */
    uint32_t *seq2, *seq8;                /* 0x606628 / 0x606640 class 2's and 8's numbers, their attacks' too */
    uint32_t *light_set;                  /* 0x606b80 bit 0: … */
    uint8_t *light_rec;                   /* 0x5914c8 … the first boss's light record's end filled */
    const gobj_vt *vt1, *vt8;             /* 0x55c4f8, 0x55ce08 */
    void (*cb_draw1)(drawrec *r, uint32_t arg);   /* 0x4806e0 */
    void (*cb_draw8)(drawrec *r, uint32_t arg);   /* 0x4b2410 */
} yboss_refs;
extern yboss_refs g_yboss;

typedef void yboss_dust_fn(int32_t n, uint32_t rgba, int32_t b, const float *at, float size, float d, float e, float f, int32_t under);
typedef struct yboss_calls {              /* the unported callees */
    void (*bolt1)(gxx *x, const gmo_aim_spec *s);                            /* → 0x4f4ee0 */
    void (*dust1)(int32_t n, uint32_t rgba, int32_t b, const float *at, float size, float d, float e, float f, int32_t under);   /* → 0x4e2fb0 */
    void (*dust8)(int32_t n, uint32_t rgba, int32_t b, const float *at, float size, float d, float e, float f, int32_t under);
    void (*ach_boss1)(void);              /* → 0x502980 the platform's kill count */
} yboss_calls;
extern yboss_calls g_yboss_calls;

/* boss.c: the shared pieces (o: any boss with the head above) */
float *yboss_pos(yboss *o);
void yboss_models(yboss *o, const char *const *names, uint32_t n, int line, const char *file);
void yboss_volumes(yboss *o, uint32_t *nvol, gcoll **vols, gcontact *contact);
gxx *yboss_part(yboss *o, int32_t boss, int32_t one, float r, int32_t quiet, uint32_t nvol, float hp);
void yboss_mirror(gxx_mirror *m, float r, float g, float b);
void yboss_free(yboss *o, uint32_t nmdl, gcoll **vols, gxx **parts, uint32_t nparts, gxx_mirror *m);
void yboss_script(yboss *o);
void yboss_ease(yboss *o);
void yboss_glow(yboss *o);
void yboss_hud(yboss *o);
void yboss_points(yboss *o);
void yboss_debris(yboss *o, uint8_t *done, int32_t fx, yboss_dust_fn *dust);
uint8_t yboss_seen(const yboss *o);
void yboss_queue(yboss *o, void (*fn)(drawrec *, uint32_t));
int32_t yboss_reflect(yboss *o, gxx_mirror *m, rmesh_ctx *x, float h);
uint8_t yboss_flash_on(const yboss *o, float flash);
void yboss_flash_off(uint8_t on, float flash);
void yboss_body(rmesh_ctx *x, float alpha, uint32_t flags);
uint32_t yboss_rgba(float alpha, float by);

typedef struct yboss1 {                   /* GoBoss1 */
    yboss b;
    int32_t cue;                          /* +0x274 the motion's frame acted on */
    uint32_t light_n;                     /* +0x278 every 240th call of a fight a light */
    int32_t beam_wait;                    /* +0x27C calls to the next beam (motion 11) */
    uint32_t nvol;                        /* +0x280 */
    gcoll *vols;                          /* +0x284 */
    gcontact contact[10];                 /* +0x288 */
    gxx *parts[6];                        /* +0x2D8 */
    uint8_t unk_2f0[4];
    float face_to, face;                  /* +0x2F4 its head's yaw */
    uint8_t dead;                         /* +0x2FC motion 10 over: it fades */
    uint8_t debris[0x67];                 /* +0x2FD by volume: burst */
    float flash;                          /* +0x364 */
    uint8_t unk_368[8];
    uint8_t ended, armed;                 /* +0x370 */
    uint8_t unk_372[0xe];
    gxx_mirror mirror;                    /* +0x380 */
} yboss1;
_Static_assert(__builtin_offsetof(yboss1, vols) == 0x284 && __builtin_offsetof(yboss1, parts) == 0x2d8 && __builtin_offsetof(yboss1, dead) == 0x2fc &&
               __builtin_offsetof(yboss1, flash) == 0x364 && __builtin_offsetof(yboss1, ended) == 0x370 && __builtin_offsetof(yboss1, mirror) == 0x380, "yboss1");
void yboss1_setup(yboss1 *o);             /* YSF_0047e4b0 */
void yboss1_dtor(yboss1 *o);              /* YSF_0047e270 */
gobj *yboss1_delete(gobj *o, int32_t f);  /* YSF_0047e250 */
void yboss1_think(yboss1 *o);             /* YSF_0047ea90 */
void yboss1_update(yboss1 *o);            /* YSF_0047f0a0 */
void yboss1_draw(drawrec *r, yboss1 *o);  /* YSF_004806e0 */

typedef struct yboss8 {                   /* GoBoss8 (its map: s_62\s_6298) */
    yboss b;
    uint8_t unk_274[4];
    uint32_t nvol;                        /* +0x278 */
    gcoll *vols;                          /* +0x27C */
    gcontact contact[10];                 /* +0x280 */
    gxx *held;                            /* +0x2D0 let go at its end */
    uint8_t unk_2d4[4];
    float face_to, face;                  /* +0x2D8 */
    uint8_t debris[0x64];                 /* +0x2E0 */
    float flash;                          /* +0x344 */
    uint8_t unk_348[0x18];
    gxx_mirror mirror;                    /* +0x360 */
} yboss8;
_Static_assert(__builtin_offsetof(yboss8, held) == 0x2d0 && __builtin_offsetof(yboss8, debris) == 0x2e0 && __builtin_offsetof(yboss8, flash) == 0x344 &&
               __builtin_offsetof(yboss8, mirror) == 0x360, "yboss8");
yboss8 *yboss8_setup(yboss8 *o);          /* YSF_004b1670 */
void yboss8_dtor(yboss8 *o);              /* YSF_004b14e0 */
gobj *yboss8_delete(gobj *o, int32_t f);  /* YSF_004b1450 */
void yboss8_idle(yboss8 *o);              /* YSF_004b1bc0 */
void yboss8_update(yboss8 *o);            /* YSF_004b1c70 */
void yboss8_draw(drawrec *r, yboss8 *o);  /* YSF_004b2410 */
void yboss_parts_new(void *m);            /* YSF_004b1470 */
