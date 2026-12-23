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
#include "rfx.h"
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

typedef float yboss_spot[3];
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
    uint8_t *won_b;                       /* 0x5c4460: 1 at a boss's end (the first [0], the second [10] / [0x18]) */
    uint32_t *atk_seq;                    /* 0x593268 */
    uint32_t *seq2, *seq3, *seq4, *seq8;  /* 0x606628 / 0x60662c / 0x606630 / 0x606640 class 2's, 3's, 4's and 8's numbers, their attacks' too */
    uint32_t *light_set;                  /* 0x606b80 bit 0: … */
    uint8_t *light_rec;                   /* 0x5914c8 … the first boss's light record's end filled */
    uint32_t *light_set2;                 /* 0x606b68, */
    uint8_t *light_rec2;                  /* 0x591530: the second's */
    const float *perch;                   /* 0x58fe90 [7][3] where it hovers */
    float *route;                         /* 0x58fee8 [40][3] eight ways of five points, from */
    const float *routes[2];               /* 0x5900c8 (Very Easy) / 0x5902a8 */
    const float *up3;                     /* 0x590f1c */
    float *light_dir;                     /* 0x6065b0 [4] the models' light, turned for the third's draw */
    uint32_t *seq5;                       /* 0x606634 class 5's */
    rflash *fade;                         /* 0x5c3f28 */
    uint8_t *const *cam;                  /* 0x5c4008 the cameras' state */
    uint8_t *cam_on;                      /* 0x5c4078 */
    uint32_t *charge;                     /* 0x5c5ca8 [2] the player's */
    float *blur;                          /* 0x5c4258 [2] */
    uint32_t *seq6, *seq7;                /* 0x606638 class 6's, 0x60663c class 7's */
    const gobj_vt *vt5, *vt7;             /* 0x55cad0, 0x55cd9c */
    const int32_t *map;                   /* 0x5c4238 */
    const uint8_t *const *maps;           /* 0x59475c records of 0xE8 bytes, +4 the directory */
    uint32_t *mirror_tex2;                /* 0x605a88 */
    void (*cb_draw5)(drawrec *r, uint32_t arg);   /* 0x4a6ec0 */
    int32_t *no_draw;                     /* 0x6064f0 a draw of the fourth boss left out, cleared by it */
    yboss_spot *spots;                    /* 0x606758 [6][3] the seventh's places, */
    uint32_t *spots_set;                  /* 0x6067a0: filled at the first use, */
    yboss_spot *spots_h;                  /* 0x606724 [4][3] its hands', */
    uint32_t *spots_h_set;                /* 0x606754 */
    yboss_spot *rain[2];                  /* 0x606b00, 0x606ae8 [2][3] where motion 16's shots fall in act 1, by hand, */
    uint32_t *rain_set;                   /* 0x606b18 bits 0, 1: filled at the first use */
    const int16_t *mp_cost;               /* 0x559b5c by the magic's level */
    const gobj_vt *vt4;                   /* 0x55c974 */
    const gobj_vt *vt1, *vt2, *vt3, *vt8;   /* 0x55c4f8, 0x55c64c, 0x55c834, 0x55ce08 */
    int32_t *cam_blend;                   /* 0x5c40b0 the camera's way back, */
    float *cam_rate;                      /* 0x5c40b4 */
    int32_t *shake_t;                     /* 0x5c428c */
    float *shake;                         /* 0x5c4274 [3] */
    void (*cb_draw1)(drawrec *r, uint32_t arg);   /* 0x4806e0 */
    void (*cb_draw2)(drawrec *r, uint32_t arg);   /* 0x486e20 */
    void (*cb_draw3)(drawrec *r, uint32_t arg);   /* 0x495460 */
    void (*cb_draw4)(drawrec *r, uint32_t arg);   /* 0x49e870 */
    void (*cb_draw7)(drawrec *r, uint32_t arg);   /* 0x4b08f0 */
    void (*cb_draw7h)(drawrec *r, uint32_t arg);  /* 0x4b0a10 */
    void (*cb_draw8)(drawrec *r, uint32_t arg);   /* 0x4b2410 */
} yboss_refs;
extern yboss_refs g_yboss;

typedef struct yboss3 yboss3_fwd;
typedef struct yboss8 yboss8_fwd;
typedef struct yboss_calls {              /* the unported callees */
    void (*bolt1)(gxx *x, const gmo_aim_spec *s);                            /* → 0x4f4ee0 */
    void (*mark2)(const float *at, int32_t n, float r);   /* → 0x4e9d40 a mark on the ground where a ball is to fall */
    void (*mirrors7)(void *o);            /* → 0x4a7400 its two mirrors' targets */
    void (*ach_boss7)(void);
    void (*ach_boss2)(void);
    void (*ach_boss3)(void);
    void (*ach_boss4)(void);
    void (*ach_boss5)(void);
    void (*parts7)(void *m);              /* → 0x4a7600 the seventh's members' constructor */
    void (*ach_boss1)(void);              /* → 0x502980 the platform's kill count */
    void (*rain3)(int32_t n, yboss3_fwd *o, const float *at);   /* → 0x4e7840 homing shots */
    void (*blood3a)(const float *at, int32_t a, uint32_t rgb, int32_t n, float b, float c, float d, int32_t e, int32_t f);   /* → 0x4ea160 */
    void (*blood3b)(const float *at, int32_t a, uint32_t rgb, int32_t n, float b, float c, float d, int32_t e, int32_t f);
    void (*blood3u)(const float *at, int32_t a, uint32_t rgb, int32_t n, float b, float c, float d, int32_t e, int32_t f);
} yboss_calls;
extern yboss_calls g_yboss_calls;

/* boss.c: the shared pieces (o: any boss with the head above) */
float *yboss_pos(yboss *o);
void yboss_models(yboss *o, const char *const *names, uint32_t n, int line, const char *file);
void yboss_volumes(yboss *o, uint32_t *nvol, gcoll **vols, gcontact *contact, int32_t first, float k);
void ymesh_send(uint8_t *m, const float *to, float reach, float speed);   /* YSF_00480990 */
gxx *yboss_part(yboss *o, int32_t boss, int32_t one, float r, int32_t quiet, uint32_t nvol, float hp);
void yboss_mirror(gxx_mirror *m, float r, float g, float b);
void yboss_free(yboss *o, uint32_t nmdl, gcoll **vols, gxx **parts, uint32_t nparts, gxx_mirror *m);
void yboss_script(yboss *o);
void yboss_ease(yboss *o);
void yboss_ease_alpha(yboss *o);
void yboss_ease_yaw(yboss *o);
void yboss_face(yboss *o, float dx, float dz, int32_t slow);
void yboss_light(yboss *o, uint32_t *set, uint8_t *r, float r1, uint32_t n0, uint32_t n1);
void yboss_glow(yboss *o);
void yboss_hud(yboss *o);
void yboss_points(yboss *o);
void yboss_debris(yboss *o, uint8_t *done, int32_t n, uint8_t max, int32_t one_in, int32_t fx);
void yxx_dust(int32_t n, uint32_t rgba, int32_t add, const float *at, float size, float spread, float speed, float drag, int32_t under);   /* YSF_004e2fb0 */
uint8_t yboss_seen(const yboss *o);
void yboss_queue_at(void *o, float alpha, const float *p, void (*fn)(drawrec *, uint32_t));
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

typedef struct yboss2 {                   /* GoBoss2 */
    yboss b;
    uint32_t cue;                         /* +0x274 how often the motion acted */
    uint32_t nmove;                       /* +0x278 the route's points left */
    int32_t act;                          /* +0x27C what it does: 5 to a perch, 9 a route over the floor, 6 / 7 / 8 a shot, 1 / 2 between */
    uint32_t path, last;                  /* +0x280 the point it flies to, the last perch */
    uint32_t wait;                        /* +0x288 calls until the next act */
    float turn_t;                         /* +0x28C 0 .. 1 from where it looks to where it is to go */
    float speed;                          /* +0x290 */
    float turn_k;                         /* +0x294 */
    float slow;                           /* +0x298 the speed's factor near the point */
    uint32_t slow_n;                      /* +0x29C */
    uint32_t puff_n;                      /* +0x2A0 */
    float puff, puff_v, puff_up, puff_down;   /* +0x2A4 the dust of its wings: the peak, the size, its rates */
    float top, accel;                     /* +0x2B4 */
    uint32_t nfly;                        /* +0x2BC */
    uint32_t delay;                       /* +0x2C0 calls until it gets faster */
    uint32_t nvol;                        /* +0x2C4 */
    gcoll *vols;                          /* +0x2C8 */
    gcontact contact[10];                 /* +0x2CC */
    gxx *parts[2];                        /* +0x31C */
    uint8_t unk_324[4];
    float face_to, face;                  /* +0x328 */
    uint8_t dead;                         /* +0x330 */
    uint8_t debris[0x67];                 /* +0x331 */
    float flash;                          /* +0x398 */
    uint8_t unk_39c[8];
    int32_t cue_se;                       /* +0x3A4 the frame a sound was at */
    int32_t shut;                         /* +0x3A8 */
    int32_t was_on;                       /* +0x3AC */
    uint32_t on_n;                        /* +0x3B0 */
    uint8_t ended;                        /* +0x3B4 */
    uint8_t unk_3b5[0xb];
    int32_t scripted;                     /* +0x3C0 command 125: its own flight in a scene */
    gobj *tile[128];                      /* +0x3C4 the floor */
    int32_t ntile;                        /* +0x5C4 */
    void *ball_fx[128];                   /* +0x5C8 */
    float ball_v[128][3];                 /* +0x7C8 */
    float ball_at[128][3];                /* +0xDC8 */
    int32_t ball_id[128];                 /* +0x13C8 the effect: 92 turns every tile, 96 shows where, 98 */
    int32_t used[128];                    /* +0x15C8 */
    int32_t ball_quiet[128];              /* +0x17C8 it hangs in the air */
    uint8_t unk_19c8[8];
    float ball_m[128][16];                /* +0x19D0 their matrices */
    float vy[128], turn[128];             /* +0x39D0 */
    int32_t st[128];                      /* +0x3DD0 */
    float life[128];                      /* +0x3FD0 */
    int32_t fixed[128];                   /* +0x41D0 the ends */
    int32_t shot, shot_n;                 /* +0x43D0 */
    int32_t wave_kind;                    /* +0x43D8 */
    float wave, wave_at[3];               /* +0x43DC how far it has come, from */
    float beat_t;                         /* +0x43EC */
    int32_t beat, beat_seen;              /* +0x43F0 */
    int32_t aimed;                        /* +0x43F8 */
    int32_t dead_f, dead_n;               /* +0x43FC */
    int32_t nhit;                         /* +0x4404 */
    float hurt_t;                         /* +0x4408 */
    int32_t side;                         /* +0x440C */
    float unk_4410[3];
    float aim[3];                         /* +0x441C */
    float look[3];                        /* +0x4428 */
    int32_t odd;                          /* +0x4434 1 / 2: every other tile stays */
    int32_t diff;                         /* +0x4438 */
    uint8_t *wing[6];                     /* +0x443C the nodes' matrices */
    uint8_t unk_4454[0x6c];
    gxx_mirror mirror;                    /* +0x44C0 */
} yboss2;
_Static_assert(__builtin_offsetof(yboss2, vols) == 0x2c8 && __builtin_offsetof(yboss2, parts) == 0x31c && __builtin_offsetof(yboss2, flash) == 0x398 &&
               __builtin_offsetof(yboss2, scripted) == 0x3c0 && __builtin_offsetof(yboss2, ntile) == 0x5c4 && __builtin_offsetof(yboss2, used) == 0x15c8 &&
               __builtin_offsetof(yboss2, ball_m) == 0x19d0 && __builtin_offsetof(yboss2, vy) == 0x39d0 && __builtin_offsetof(yboss2, shot) == 0x43d0 &&
               __builtin_offsetof(yboss2, look) == 0x4428 && __builtin_offsetof(yboss2, wing) == 0x443c && __builtin_offsetof(yboss2, mirror) == 0x44c0, "yboss2");
void *yboss2_new(void *o);                /* YSF_00480a30 */
yboss2 *yboss2_setup(yboss2 *o);          /* YSF_00480d00 */
void yboss2_dtor(yboss2 *o);              /* YSF_00480b10 */
gobj *yboss2_delete(gobj *o, int32_t f);  /* YSF_00480af0 */
void yboss2_cmd(const int32_t *d, yboss2 *o, uint32_t n);   /* YSF_004838f0 */
void yboss2_scene(yboss2 *o);             /* YSF_00481720 */
void yboss2_think(yboss2 *o);             /* YSF_00482380 */
void yboss2_ball(yboss2 *o, int32_t id, float x, float y, float z, float vx, float vy, float vz, int32_t quiet);   /* YSF_004836f0 */
void yboss2_wave0(yboss2 *o, float x, float y, float z);    /* YSF_00483aa0 */
void yboss2_wave1(yboss2 *o, float x, float y, float z);    /* YSF_00483af0 */
void yboss2_balls(yboss2 *o);             /* YSF_00484b00 */
void yboss2_floor(yboss2 *o);             /* YSF_00483b40 */
void yboss2_update(yboss2 *o);            /* YSF_00484e70 */
void yboss2_draw(drawrec *r, yboss2 *o);  /* YSF_00486e20 */

typedef struct yboss3 {                   /* GoBoss3: two bodies ([2]: the first, the second) */
    struct {
        uint8_t unk_000[0x14];
        int32_t id;                       /* +0x014 */
        uint8_t unk_018[8];
        D3DMATRIX xform, local;           /* +0x020 */
        gcoll coll;                       /* +0x0A0 its chain: body[0] .., body[1] .. */
        uint32_t ncontact;
        gcontact *contacts;
        pstats stats;                     /* +0x0D4 */
        uint8_t unk_110[0x50];
    } h;                                  /* yboss's head */
    float pace;                           /* +0x160 the calls since the fight last ran */
    float clock;                          /* +0x164 */
    rmesh_ctx *mdl[4];                    /* +0x168 the bodies, their mirrors' */
    uint8_t unk_178[8];
    ranim_ctl ctl[2];                     /* +0x180 */
    float alpha[2];                       /* +0x2C0 */
    float glow_a, glow_b;                 /* +0x2C8 of the first body's materials */
    float yaw;                            /* +0x2D0 */
    float yaw2;                           /* +0x2D4 where the second body looks */
    float glow;                           /* +0x2D8 a hit's flash */
    float hud_hp;                         /* +0x2DC */
    int32_t state[2];                     /* +0x2E0 the motions */
    uint32_t atk_id;                      /* +0x2E8 */
    wg_bqueue q[2];                       /* +0x2EC the script's */
    int32_t prev[2];                      /* +0x37C */
    uint32_t act;                         /* +0x384 what the first body does: 13 .. 26 (0 the start) */
    uint32_t act_next;                    /* +0x388 … after 22 (it gets up) */
    float t;                              /* +0x38C the act's time, up by the pace */
    uint32_t n, n2;                       /* +0x390 calls counted (n: both bodies' acts) */
    int32_t step;                         /* +0x398 the act's */
    float lag;                            /* +0x39C (no reader), 0 .. 1 */
    float speed;                          /* +0x3A0 */
    float turn, turn_acc, turn_max;       /* +0x3A4 how fast it turns, by what that grows, up to */
    float turn_v;                         /* +0x3B0 what it turned a call, smoothed */
    float brake;                          /* +0x3B4 */
    int32_t brake_n;                      /* +0x3B8 calls it braked: over 80 it stands */
    float speed_max, speed_acc;           /* +0x3BC */
    int32_t started;                      /* +0x3C4 its first motion has run */
    float drift[3];                       /* +0x3C8 the way it went: a new one takes over by 0.05 a call */
    uint32_t act2;                        /* +0x3D4 what the second body does: 0 .. 12 */
    float t2;                             /* +0x3D8 */
    int32_t struck;                       /* +0x3DC the scene's blow has hit the player */
    uint32_t act2_was;                    /* +0x3E0 */
    int32_t point;                        /* +0x3E4 the place the first goes to (-1 none), an act's once */
    int32_t on2;                          /* +0x3E8 the second body's in its hole: 1 up */
    float lag2;                           /* +0x3EC 0 .. 1 how much of a new way it takes */
    float speed2, turn2_max, speed2_max, speed2_acc;   /* +0x3F0 */
    float brake2;                         /* +0x400 */
    int32_t brake2_n;                     /* +0x404 */
    uint8_t unk_408[8];
    float xform2[16], local2[16];         /* +0x410 the second body's place and yaw */
    uint32_t since;                       /* +0x490 acts since 24 */
    int32_t unk_494;
    float accel_k;                        /* +0x498 its speeds' factor */
    gcoll body[2];                        /* +0x49C each body's first volume */
    uint32_t nvol[2];                     /* +0x4F4 */
    gcoll *vols[2];                       /* +0x4FC */
    gcontact contact[10];                 /* +0x504 */
    gxx *parts[6];                        /* +0x554 */
    int32_t part_n[6];                    /* +0x56C a part's volumes beside its own */
    uint8_t unk_584[4];
    float unk_588, unk_58c;
    uint8_t unk_590[0x64];
    float flash;                          /* +0x5F4 */
    void *fx[2];                          /* +0x5F8 each body's effect */
    void *bolt_fx[10];                    /* +0x600 */
    float bolt_t[10];                     /* +0x628 */
    float bolt_v[10][3];                  /* +0x650 */
    float drop_at[90][3];                 /* +0x6C8 */
    float drop_t[90];                     /* +0xB00 */
    float drop_v[90][3];                  /* +0xC68 */
    uint8_t ended;                        /* +0x10A0 */
    uint8_t unk_10a1[0xf];
    gxx_mirror mirror;                    /* +0x10B0 */
} yboss3;
_Static_assert(__builtin_offsetof(yboss3, h.stats) == 0xd4 && __builtin_offsetof(yboss3, pace) == 0x160 && __builtin_offsetof(yboss3, ctl) == 0x180 &&
               __builtin_offsetof(yboss3, alpha) == 0x2c0 && __builtin_offsetof(yboss3, q) == 0x2ec && __builtin_offsetof(yboss3, act_next) == 0x388 &&
               __builtin_offsetof(yboss3, act2) == 0x3d4 && __builtin_offsetof(yboss3, xform2) == 0x410 && __builtin_offsetof(yboss3, body) == 0x49c &&
               __builtin_offsetof(yboss3, contact) == 0x504 && __builtin_offsetof(yboss3, parts) == 0x554 && __builtin_offsetof(yboss3, unk_588) == 0x588 &&
               __builtin_offsetof(yboss3, flash) == 0x5f4 && __builtin_offsetof(yboss3, bolt_t) == 0x628 && __builtin_offsetof(yboss3, drop_t) == 0xb00 && __builtin_offsetof(yboss3, drop_v) == 0xc68 && __builtin_offsetof(yboss3, brake2_n) == 0x404 &&
               __builtin_offsetof(yboss3, mirror) == 0x10b0, "yboss3");
void yboss3_parts_new(void *m);           /* YSF_00487160 */
void yboss3_parts_dtor(void *m);          /* YSF_004871c0 */
void *yboss3_new(void *o);                /* YSF_00487090 */
uint32_t yboss3_seq(void);                /* YSF_00487010 */
float yboss3_paced(const yboss3 *o, float v);   /* YSF_00487030 */
yboss3 *yboss3_setup(yboss3 *o);          /* YSF_00487420 */
void yboss3_dtor(yboss3 *o);              /* YSF_00487220 */
gobj *yboss3_delete(gobj *o, int32_t f);  /* YSF_00487140 */
void yboss3_cmd(const int32_t *d, yboss3 *o, uint32_t n);   /* YSF_00488050 */
void yboss3_touch(yboss3 *o, uint8_t one);   /* YSF_00488210 */
uint8_t yboss3_ahead(const yboss3 *o);    /* YSF_00488310 */
void yboss3_cam(float rate);              /* YSF_00486fe0 */
void yboss3_think(yboss3 *o);             /* YSF_00488400: boss3a.c */
void yboss3_update(yboss3 *o);            /* YSF_00490d80: boss3u.c */
void yboss3_draw(drawrec *r, yboss3 *o);  /* YSF_00495460 */

typedef struct yboss4 {                   /* GoBoss4: stone columns grow under the player (rock) */
    yboss b;
    int32_t cue;                          /* +0x274 */
    int32_t unk_278;
    uint32_t nvol;                        /* +0x27C */
    gcoll *vols;                          /* +0x280 */
    gcontact contact[10];                 /* +0x284 */
    gxx *parts[9];                        /* +0x2D4 */
    uint8_t unk_2f8[4];
    float face_to, face;                  /* +0x2FC */
    float look_to, look;                  /* +0x304 its gaze up and down */
    uint8_t puffed[0x64];                 /* +0x30C by volume: dead, its effect was there */
    float flash;                          /* +0x370 */
    uint8_t unk_374[8];
    float shade, shade_to, shade_rate;    /* +0x37C the shadow's factor */
    uint8_t ended;                        /* +0x388 */
    uint8_t unk_389[7];
    gobj *rock[512];                      /* +0x390 */
    float ring_m[12];                     /* +0xB90 the matrix of `fx`, its place: */
    float ring_at[3];                     /* +0xBC0 */
    float ring_w;
    int32_t close;                        /* +0xBD0 the player close: motion 11 */
    int32_t wish;                         /* +0xBD4 1: motion 13, 2: motion 20 (-1 / -2 under way) */
    uint8_t fresh, asleep;                /* +0xBD8 not fought yet; in the floor until the script's 101 */
    uint8_t unk_bda[2];
    float *ahead;                         /* +0xBDC kept 20 past the player (nobody sets it) */
    int32_t unk_be0;
    uint8_t unk_be4[0xc];
    uint8_t mirror[0x50];                 /* +0xBF0 a gxx_mirror up to its `clear` */
    void *fx;                             /* +0xC40 */
    float strike_at[3];                   /* +0xC44 where its hand came down */
    int32_t rock_st[512];                 /* +0xC50 0 grown, 1 falls, 10 broken */
    uint8_t rock_kind[512];               /* +0x1450 */
    float rock_v[512];                    /* +0x1650 its turn while it falls */
    float ray;                            /* +0x1E50 motions 4 / 5: the way the rocks run */
    uint8_t rock_hard[512];               /* +0x1E54 a stamp does not break it */
    uint8_t unk_2054[0xc];
    float rock_m[512][16];                /* +0x2060 */
    float rock_r[512][16];                /* +0xA060 its first turn */
    float rain_m[64][16];                 /* +0x12060 the falling stones' effects, by cue */
    float late_at[64][4];                 /* +0x13060 rocks to come: x, y, z, size */
    float seen[3];                        /* +0x13460 the player's place */
    int32_t nlate;                        /* +0x1346C */
    uint32_t late_t[64];                  /* +0x13470 */
    uint8_t hurt_n, unk_13571[3];         /* +0x13570 30 .. 0 after a hit on a weak spot */
    uint32_t clock;                       /* +0x13574 */
    int32_t unk_13578, was_idle;          /* +0x1357C */
    int32_t dead_n;                       /* +0x13580 */
    int32_t drip;                         /* +0x13584 */
    float tick, shown;                    /* +0x13588 a frame of `clock`; the alpha's factor */
    uint8_t rises, unk_13591[3];          /* +0x13590 `shown` grows */
    float unk_13594;
    int32_t wish_wait, wish_n;            /* +0x13598 */
    uint32_t turns;                       /* +0x135A0 */
    int32_t diff;                         /* +0x135A4 */
    void *rise_fx;                        /* +0x135A8 */
    void *arm_fx[12];                     /* +0x135AC the shaft's hands: */
    int32_t arm_i[12];                    /* +0x135DC */
    float arm_y[12];                      /* +0x1360C */
    int32_t arm_side[12];                 /* +0x1363C */
    int32_t shaft;                        /* +0x1366C the fall in the shaft: 1 .. 4 */
    int32_t climbs;                       /* +0x13670 */
    uint32_t climb_t;                     /* +0x13674 */
    int32_t arms, narm;                   /* +0x13678 */
    int32_t dive;                         /* +0x13680 after motion 16 the climb */
} yboss4;
#define Y4(m, o) _Static_assert(__builtin_offsetof(yboss4, m) == (o), "yboss4 " #m)
Y4(parts, 0x2d4); Y4(face_to, 0x2fc); Y4(flash, 0x370); Y4(shade, 0x37c); Y4(ended, 0x388); Y4(rock, 0x390); Y4(ring_at, 0xbc0); Y4(close, 0xbd0); Y4(fresh, 0xbd8); Y4(ahead, 0xbdc); Y4(strike_at, 0xc44); Y4(ray, 0x1e50); Y4(rain_m, 0x12060); Y4(seen, 0x13460);
Y4(rises, 0x13590); Y4(rise_fx, 0x135a8);
Y4(mirror, 0xbf0); Y4(fx, 0xc40); Y4(rock_st, 0xc50); Y4(rock_kind, 0x1450); Y4(rock_v, 0x1650); Y4(rock_hard, 0x1e54); Y4(rock_m, 0x2060); Y4(rock_r, 0xa060);
Y4(late_at, 0x13060); Y4(nlate, 0x1346c); Y4(clock, 0x13574); Y4(shown, 0x1358c); Y4(turns, 0x135a0); Y4(arm_fx, 0x135ac); Y4(arm_side, 0x1363c); Y4(dive, 0x13680);
void *yboss4_new(void *o);                /* YSF_004957e0 */
void yboss4_setup(yboss4 *o);             /* YSF_00495c10 */
void yboss4_parts_dtor(void *m);          /* YSF_004958f0 */
void yboss4_dtor(yboss4 *o);              /* YSF_00495940 */
gobj *yboss4_delete(gobj *o, int32_t f);  /* YSF_004958d0 */
int32_t yboss4_room(float x, float z);    /* YSF_004964d0 */
int32_t yboss4_grow(yboss4 *o, float x, float y, float z, float s, int32_t late, int32_t hard);   /* YSF_004965f0 */
void yboss4_topple(yboss4 *o);            /* YSF_00496d00 */
int32_t yboss4_rocks(const yboss4 *o);    /* YSF_00496df0 */
void yboss4_smash(yboss4 *o, float x, float y, float z, float r);   /* YSF_00496e30 */
void yboss4_rocks_step(yboss4 *o);        /* YSF_00496f30 */
void yboss4_think(yboss4 *o);             /* YSF_00497590 */
float yboss4_cos(float a);                /* YSF_0049ea60 */
float yboss4_sin(float a);                /* YSF_0049ea80 */
void yboss4_update(yboss4 *o);            /* YSF_00499300: boss4u.c */
void yboss4_draw(drawrec *r, yboss4 *o);  /* YSF_0049e870 */

typedef struct yboss5 {                   /* GoBoss5: yboss's head to the HUD's HP, then 4 bytes more */
    struct {
        uint8_t unk_000[0x14];
        int32_t id;                       /* +0x014 */
        uint8_t unk_018[8];
        D3DMATRIX xform, local;           /* +0x020 */
        gcoll coll;                       /* +0x0A0 */
        uint32_t ncontact;
        gcontact *contacts;
        pstats stats;                     /* +0x0D4 */
        uint8_t unk_110[0x50];
        rmesh_ctx *mdl[4];                /* +0x160 (two) */
        ranim_ctl ctl;                    /* +0x170 */
        float alpha, yaw, glow, hud_hp;   /* +0x210 */
    } h;                                  /* the pieces of boss.c that go no further take it */
    float pace;                           /* +0x220 its way's factor */
    int32_t state;                        /* +0x224 the motion */
    uint32_t atk_id;                      /* +0x228 */
    wg_bqueue q;                          /* +0x22C */
    int32_t prev;                         /* +0x274 */
    uint32_t cue;                         /* +0x278 how often the motion / the act did something */
    uint32_t clock;                       /* +0x27C calls of the fight */
    uint32_t rain;                        /* +0x280 0 .. 400 above Normal: what falls beside the acts */
    uint32_t t;                           /* +0x284 the act's calls, up to 1000 */
    uint32_t rage;                        /* +0x288 110 a hit: over 400 / 500 it breaks off */
    int32_t unk_28c;
    uint32_t n;                           /* +0x290 0 .. 10000 */
    int32_t hold;                         /* +0x294 1: the motion stands */
    int32_t unk_298;                      /* 1: another order of the acts */
    uint32_t act;                         /* +0x29C 0 .. 19 */
    int32_t again;                        /* +0x2A0 the motion's repeats left */
    int32_t next_state, next_act;         /* +0x2A4 after this motion (255: none) */
    float ring;                           /* +0x2AC the second half's ring: its size, up to 7 */
    uint32_t ring_wait;                   /* +0x2B0 */
    uint8_t shield;                       /* +0x2B4 1: it can not be hurt, */
    uint8_t half;                         /* +0x2B5 0 the start, 1, 2 below 50 % HP */
    uint8_t arena;                        /* +0x2B6 1 on s_55\s_5699 */
    uint8_t unk_2b7;
    float kick[3];                        /* +0x2B8 pushes the player */
    float cam_at[3], cam_eye[3];          /* +0x2C4 the camera's */
    uint8_t unk_2dc[0xc];
    float cam_to[3];                      /* +0x2E8 */
    float cam_dist, cam_pitch, cam_fov;   /* +0x2F4 */
    uint32_t cam_n;                       /* +0x300 up to 92 in motion 12 */
    float ring_yaw;                       /* +0x304 */
    uint32_t nvol;                        /* +0x308 */
    gcoll *vols;                          /* +0x30C */
    gcontact contact[10];                 /* +0x310 */
    gxx *parts[4];                        /* +0x360 (one) */
    uint8_t unk_370[4];
    float face_to, face;                  /* +0x374 */
    uint8_t unk_37c[0x64];
    float flash;                          /* +0x3E0 */
    uint8_t unk_3e4[8];
    uint8_t ended;                        /* +0x3EC */
    uint8_t unk_3ed[3];
    void *unk_3f0[3];
    void *fx_rage;                        /* +0x3FC 79 */
    void *fx_void;                        /* +0x400 81 */
    void *fx_ring;                        /* +0x404 276 */
    void *fx_ring2;                       /* +0x408 282 */
    void *fx_hand;                        /* +0x40C 231 */
    uint8_t *mesh[8];                     /* +0x410 0, 3 the shield; 1, 2 its broken halves at the end */
    gxx_mirror mirror;                    /* +0x430 */
} yboss5;
#define Y5(m, o) _Static_assert(__builtin_offsetof(yboss5, m) == (o), "yboss5 " #m)
Y5(h.ctl, 0x170); Y5(pace, 0x220); Y5(q, 0x22c); Y5(prev, 0x274); Y5(rage, 0x288); Y5(act, 0x29c); Y5(ring, 0x2ac); Y5(shield, 0x2b4); Y5(kick, 0x2b8); Y5(cam_eye, 0x2d0);
Y5(cam_to, 0x2e8); Y5(cam_dist, 0x2f4); Y5(cam_n, 0x300); Y5(vols, 0x30c); Y5(parts, 0x360); Y5(face_to, 0x374); Y5(flash, 0x3e0); Y5(ended, 0x3ec); Y5(fx_rage, 0x3fc); Y5(mesh, 0x410);
Y5(mirror, 0x430);
void *yboss5_new(void *o);                /* YSF_0049eaf0 */
void yboss5_setup(yboss5 *o);             /* YSF_0049ef30 */
void yboss5_dtor(yboss5 *o);              /* YSF_0049ec30 */
gobj *yboss5_delete(gobj *o, int32_t f);  /* YSF_0049ec10 */
void yboss5_think(yboss5 *o);             /* YSF_0049fc20 */
void yboss5_face(yboss5 *o, float k);     /* YSF_004a6fd0 */
void yboss5_mesh(yboss5 *o, int32_t i, const char *model, float x, float y, float z, float size);   /* YSF_004a7070 */
void yboss5_mirror_free(yboss5 *o);       /* YSF_0049eab0 */
void yboss5_meshes_free(yboss5 *o);       /* YSF_004a7250 */
void yboss5_update(yboss5 *o);            /* YSF_004a0290: boss5u.c */
void yboss5_draw(drawrec *r, yboss5 *o);  /* YSF_004a6ec0 */
void yboss_shake(int32_t n, float x, float y, float z);   /* YSF_004a73d0 */
void *yboss7_new(void *o);                /* YSF_004a7510 */
void yboss7_mirrors(void *o);             /* YSF_004a7400 */
void yboss7_mirrors_free(void *o);        /* YSF_004a74a0 */

typedef struct yboss7_way {               /* how a body goes to a place: at `v0` + `v`, that up by `acc` until `top` */
    float to[3], v[3];
    float r;                              /* +0x18 from how near it is there (then 0: it stands) */
    float v0, top, acc, more;             /* +0x1C */
} yboss7_way;
typedef struct yboss7 {                   /* GoBoss7: three bodies ([3]: itself, its two hands), six orbs (its nodes) */
    struct {
        uint8_t unk_000[0x14];
        int32_t id;                       /* +0x014 */
        uint8_t unk_018[8];
        D3DMATRIX xform, local;           /* +0x020 */
        gcoll coll;                       /* +0x0A0 */
        uint32_t ncontact;
        gcontact *contacts;
        pstats stats;                     /* +0x0D4 */
        uint8_t unk_110[0x50];
    } h;                                  /* yboss's head */
    rmesh_ctx *mdl[6];                    /* +0x160 the bodies, their mirrors' */
    uint8_t unk_178[8];
    ranim_ctl ctl[3];                     /* +0x180 */
    float alpha;                          /* +0x360 */
    float yaw;                            /* +0x364 */
    float glow;                           /* +0x368 a hit's flash */
    float hud_hp;                         /* +0x36C */
    int32_t state[3];                     /* +0x370 the motions */
    uint32_t atk_id;                      /* +0x37C */
    wg_bqueue q[3];                       /* +0x380 the script's */
    int32_t prev[3];                      /* +0x458 */
    int32_t hurt;                         /* +0x464 bit 1: hit where it hurts in the last call (cleared by the update) */
    int32_t act, step;                    /* +0x468 0 the hands hold it, 1 the hands alone / the body before them, 2 the last quarter */
    int32_t cue[3];                       /* +0x470 */
    uint32_t blows;                       /* +0x47C act 0's since the hands' beam */
    uint32_t hand_blows[2];               /* +0x480 a hand's blows left */
    uint32_t hand_n[2];                   /* +0x488 its motion 14 run */
    uint32_t hand_wait;                   /* +0x490 0 .. 19 more of them */
    uint32_t rounds[2];                   /* +0x494 */
    int32_t unk_49c;
    uint32_t blows1;                      /* +0x4A0 act 1's since the waves */
    uint8_t unk_4a4[4];
    void *ray_fx;                         /* +0x4A8 the hand's effect 331 */
    uint32_t nloop;                       /* +0x4AC motion 6 run */
    uint32_t spot, hand_spot;             /* +0x4B0 where they are, of six */
    float home[3];                        /* +0x4B8 */
    yboss7_way way;                       /* +0x4C4 */
    float turn_k;                         /* +0x4F0 */
    uint8_t unk_4f4[0xc];
    D3DMATRIX hand_xform, hand_local;     /* +0x500 */
    float hand_alpha;                     /* +0x580 */
    float hand_at[3];                     /* +0x584 */
    yboss7_way hand_way;                  /* +0x590 */
    float hand_yaw, hand_k;               /* +0x5BC */
    void *trail[6];                       /* +0x5C4 the orbs' effects 339 */
    void *orb_fx[6];                      /* +0x5DC 239 */
    uint32_t orbs;                        /* +0x5F4 0 at their nodes, 1 out, 2 they fly, 3 back */
    uint32_t orb_kind, orb_t;             /* +0x5F8 the flight, 0 .. 2, its time */
    float orb_home[6][3];                 /* +0x600 where the motion has them, */
    float orb_at[6][3];                   /* +0x648 are, */
    float orb_to[6][3];                   /* +0x690 go */
    float orb_v[6][3];                    /* +0x6D8 */
    float orb_r[6];                       /* +0x720 0: there */
    float orb_speed, orb_speed2;          /* +0x738 */
    uint8_t orb_free;                     /* +0x740 the next flight begins where they are */
    uint8_t orb_again;                    /* +0x741 another flight after this one */
    uint8_t unk_742[2];
    gcoll body[3];                        /* +0x744 each body's first volume */
    uint32_t nvol[3];                     /* +0x7C8 */
    gcoll *vols[3];                       /* +0x7D4 */
    gcontact contact[10];                 /* +0x7E0 */
    gxx *parts[35];                       /* +0x830 */
    float face[6], face_to[6];            /* +0x8BC */
    void *flame[16];                      /* +0x8EC the images data\image\flame\flame%03d.dds */
    uint8_t dead;                         /* +0x92C its last motion over: it bursts */
    uint8_t burst[0x67];                  /* +0x92D by volume */
    float flash;                          /* +0x994 */
    uint8_t unk_998[8];
    uint32_t t, t2, t3;                   /* +0x9A0 the step's calls */
    float taken;                          /* +0x9AC what act 1 cost it */
    void *aura;                           /* +0x9B0 240, turned as it is */
    void *ball;                           /* +0x9B4 345 */
    void *orbit;                          /* +0x9B8 the projectile 36 (it writes it) */
    void *hole;                           /* +0x9BC 344, on the floor: who stands in it falls */
    float fall_at[3];                     /* +0x9C0 the player's place in it */
    float fall_v;                         /* +0x9CC */
    int32_t orbit_n;                      /* +0x9D0 */
    int32_t unk_9d4, unk_9d8;
    uint32_t hole_t;                      /* +0x9DC */
    int32_t unk_9e0;
    uint8_t floored;                      /* +0x9E4 its HP stop at 1000 */
    uint8_t safe;                         /* +0x9E5 its HP stay */
    uint8_t mute;                         /* +0x9E6 its last map (s_62\s_6298): it says nothing */
    uint8_t unk_9e7;
    uint32_t clock;                       /* +0x9E8 */
    uint32_t dead_n;                      /* +0x9EC */
    uint8_t ended;                        /* +0x9F0 */
    uint8_t unk_9f1[0xf];
    uint8_t mirror[2][0x50];              /* +0xA00 a gxx_mirror up to its `clear` */
} yboss7;
#define Y7(m, o) _Static_assert(__builtin_offsetof(yboss7, m) == (o), "yboss7 " #m)
Y7(h.stats, 0xd4); Y7(ctl, 0x180); Y7(alpha, 0x360); Y7(state, 0x370); Y7(q, 0x380); Y7(prev, 0x458); Y7(act, 0x468); Y7(cue, 0x470); Y7(turn_k, 0x4f0); Y7(hand_alpha, 0x580);
Y7(hand_yaw, 0x5bc); Y7(body, 0x744); Y7(nvol, 0x7c8); Y7(contact, 0x7e0); Y7(parts, 0x830); Y7(face, 0x8bc); Y7(flame, 0x8ec); Y7(t, 0x9a0); Y7(floored, 0x9e4);
Y7(blows1, 0x4a0); Y7(spot, 0x4b0); Y7(way, 0x4c4); Y7(hand_xform, 0x500); Y7(hand_way, 0x590); Y7(trail, 0x5c4); Y7(orbs, 0x5f4); Y7(orb_at, 0x648); Y7(orb_r, 0x720);
Y7(orb_free, 0x740); Y7(flash, 0x994); Y7(hole, 0x9bc); Y7(fall_v, 0x9cc); Y7(clock, 0x9e8); Y7(ended, 0x9f0); Y7(mirror, 0xa00);
void yboss7_parts_new(void *m);           /* YSF_004a7600 */
void yboss7_parts_dtor(void *m);          /* YSF_004a7660 */
void yboss7_dtor(yboss7 *o);              /* YSF_004a76c0 */
gobj *yboss7_delete(gobj *o, int32_t f);  /* YSF_004a75e0 */
void yboss7_setup(yboss7 *o);             /* YSF_004a7940 */
void yboss7_play(yboss7 *o, int32_t motion, uint8_t blend, int32_t body);   /* YSF_004a84a0 */
void yboss7_rise(yboss7 *o);              /* YSF_004a8390 */
int32_t yboss7_side(const yboss7 *o);     /* YSF_004a8410 */
void yboss7_turn(yboss7 *o, int32_t ahead, float k);        /* YSF_004a8500 */
void yboss7_turn_hand(yboss7 *o, int32_t ahead, float k);   /* YSF_004a85f0 */
void yboss7_go(yboss7 *o, uint32_t spot, float k);          /* YSF_004a86f0 */
void yboss7_go_hand(yboss7 *o, uint32_t spot);              /* YSF_004a8970 */
void yboss7_hands_idle(yboss7 *o);        /* YSF_004a8b00 */
void yboss7_hands_down(yboss7 *o);        /* YSF_004a8b30 */
void yboss7_think(yboss7 *o);             /* YSF_004a8b90: boss7a.c */
void yboss7_next(yboss7 *o);              /* YSF_004b0b60: boss7a.c */
void yboss7_update(yboss7 *o);            /* YSF_004ab440: boss7u.c */
void yboss7_draw(drawrec *r, yboss7 *o);        /* YSF_004b08f0 */
void yboss7_draw_hands(drawrec *r, yboss7 *o);  /* YSF_004b0a10 */
void yboss8_lost(yboss8_fwd *o);          /* YSF_004b1360 */

typedef struct yxx_spin_spec {            /* GoXx sub 15's */
    float at[3];
    float ang, speed, vy;                 /* +0x0C its way */
    float rot, spin, scale;               /* +0x18 */
    uint32_t id;                          /* +0x24 the attack's */
} yxx_spin_spec;
void yxx_spin_setup(gxx *x, const yxx_spin_spec *s);   /* YSF_00501170 */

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
void *yboss8_new(void *o);                /* YSF_004b13a0 */
yboss8 *yboss8_setup(yboss8 *o);          /* YSF_004b1670 */
void yboss8_dtor(yboss8 *o);              /* YSF_004b14e0 */
gobj *yboss8_delete(gobj *o, int32_t f);  /* YSF_004b1450 */
void yboss8_idle(yboss8 *o);              /* YSF_004b1bc0 */
void yboss8_update(yboss8 *o);            /* YSF_004b1c70 */
void yboss8_draw(drawrec *r, yboss8 *o);  /* YSF_004b2410 */
void yboss_parts_new(void *m);            /* YSF_004b1470 */
