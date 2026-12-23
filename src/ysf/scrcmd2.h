/* ysf/scrcmd2.h — the second half of the interpreter's commands (object/go_script.cpp, 0x4ba300..0x4be5b0): the busy locks, pictures,
 * meshes, bosses, windows. The first (the actors): ysf/scrcmd.h. */
#pragma once
#include "gactnew.h"
#include "gmotion.h"
#include "gobj.h"
#include "gscr_flow.h"
#include "gxxnew.h"
#include "rwndtext.h"

typedef struct ycmd_refs {
    int32_t *busy;                        /* 0x5948a0 [2] the locks' counters */
    int32_t *busy_on;                     /* 0x5c56f0 either held */
    int32_t *nearer;                      /* 0x5c5708 */
    uint32_t *pl_ca8, *pl_cac;            /* 0x5c5ca8, 0x5c5cac the player's charge */
    gplayer **player;                     /* 0x5945dc */
    const int32_t *very_easy;             /* 0x5c5738 */
    const int32_t *map;                   /* 0x5c4238 */
    uint8_t **maps;                       /* 0x59475c (0xE8 each, the directory at +4) */
    const int32_t *boss4_on;              /* 0x5c5838 s_6298's boss: the last form */
    const uint32_t *in_idx;               /* 0x5b6498 */
    const uint8_t *in_slots;              /* 0x5b6430 (0x34 each: +0x24 the presses) */
    const uint32_t *ms;                   /* 0x5b8a14 the pacer's last_ms */
    const uint8_t *play_effect;           /* 0x57d4bf */
    uint8_t *const *banks;                /* 0x5b888c (0x74 each) */
    const uint32_t *voice_vol;            /* 0x57c7d0 */
    const uint8_t *voice_on;              /* 0x57d4c0 */
    int32_t *pic_hold;                    /* 0x5c1f90 the frames a picture's voice takes */
    IDirect3DBaseTexture9 **v2_tex;       /* 0x594e78 [8] the event pictures v200 .. v207 */
    const char *const *v2_names;          /* .rdata 0x558b48 [8] */
} ycmd_refs;
extern ycmd_refs g_ycmd;
typedef struct ycmd_calls {               /* the unported callees */
    void (*auras_off)(void);                                                       /* 0x433d40 */
    void (*lock_pl)(void);                                                         /* 0x433dd0 */
    void (*free_pl1)(void);                                                        /* 0x433e60 */
    void (*free_pl2)(void);                                                        /* 0x434440 */
    void (*xx_held)(void *xx, const void *spec);                                   /* 0x4eb340 */
    void (*shot)(gplayer *a, uint32_t v0, uint32_t v1, uint32_t v2, uint32_t v3, uint32_t v4, uint32_t v5, uint32_t v6, uint32_t v7,
                 uint32_t v8, uint32_t v9, uint32_t v10, uint32_t v11, uint32_t v12, uint32_t v13, uint32_t v14, uint32_t v15, uint32_t v16,
                 uint32_t v17, uint32_t v18, uint32_t v19, uint32_t v20);          /* 0x4f5ee0 */
    void (*kind_pre)(int32_t kind);                                                /* 0x430c50 */
    int32_t (*img_fmt)(const char *path);                                          /* 0x4eb750 */
    void (*sub9_setup)(void *xx, const uint32_t *spec);                            /* 0x4ed060 */
    void (*mesh_hit)(void *m, int32_t a, float b, float c);                        /* 0x480990 */
    void (*pickups)(const int32_t *ids, int32_t n, int32_t count, const float *at, int32_t spin, int32_t c, int32_t d);   /* 0x4e56e0 */
    void (*b1_init)(void *o);                                                      /* 0x47e4b0 */
    void *(*b2_new)(void *o);                                                      /* 0x480a30 */
    void (*b2_init)(void *o, void *o2);                                                 /* 0x480d00 */
    void (*b2_cmd)(const int32_t *d, void *o, uint32_t n);                         /* 0x4838f0 */
    void *(*b3_new)(void *o);                                                      /* 0x487090 */
    void (*b3_init)(void *o, void *o2);                                                 /* 0x487420 */
    void (*b3_cmd)(const int32_t *d, void *o, uint32_t n);                         /* 0x488050 */
    void *(*b4_new)(void *o);                                                      /* 0x4957e0 */
    void (*b4_init)(void *o);                                                      /* 0x495c10 */
    void *(*b5_new)(void *o);                                                      /* 0x49eaf0 */
    void (*b5_init)(void *o);                                                      /* 0x49ef30 */
    void *(*b7_new)(void *o);                                                      /* 0x4a7510 */
    void (*b7_init)(void *o);                                                      /* 0x4a7940 */
    void *(*b7_new2)(void *o);
    void (*b7_init2)(void *o);
    void *(*b8_new)(void *o);                                                      /* 0x4b13a0 */
    void (*b8_init)(void *o, void *o2);                                                 /* 0x4b1670 */
    void (*boss_cmd)(void *o, uint32_t n, void *queue, const int32_t *d);          /* 0x4b25a0 */
    void (*sky_layer)(uint32_t a, uint32_t b, void *sky, float c, float d, float e, float f, float g, float h);   /* 0x4beb50 */
    void *(*wt_new)(void *o);                                                      /* 0x4dd480 */
    void (*wt_init)(void *w);                                                      /* 0x4dd6a0 */
    void (*wt_set)(const char *text, const char *name, void *w);                   /* 0x4df090 */
    void *(*dlg_new1)(void *o);                                                    /* 0x4c19f0 */
    void *(*dlg_new2)(void *o);
    void *(*dlg_new3)(void *o);
    void (*dlg_msg)(void *w, const float *at, int32_t icon, const char *text);     /* 0x4c1bb0 */
    void (*dlg_setup1)(void *w, const char *text, const float *at, int32_t tick);  /* 0x4c1db0 */
    void (*dlg_setup2)(void *w, const char *text, const float *at, int32_t tick);
    void (*dlg_entry)(void *w, const char *text, const char *label);               /* 0x4c1e90 */
    void (*dlg_layout1)(void *w);                                                  /* 0x4c1fc0 */
    void (*dlg_layout2)(void *w);
    void (*pic_setup)(const void *spec, void *xx);                                 /* 0x4eb810 */
} ycmd_calls;
extern ycmd_calls g_ycmd_calls;

void yscr_lock(gscr *s, int32_t k);                                    /* YSF_004ba300 */
void yscr_unlock(gscr *s);                                             /* YSF_004ba3f0 */
void ysa_held(int32_t sid, const char *mesh, const char *node);        /* YSF_004bb210 */
void ysa_shot(int32_t sid, const uint32_t *v);                         /* YSF_004bbbb0 */
void ysa_popup(int32_t sid, uint32_t rgb, const char *text);           /* YSF_004bbee0 */
void yscr_preload(int32_t kind);                                       /* YSF_004bbfd0 */
void yimg_bind(const char *name);                                      /* YSF_004bc050 */
void yxx_sub9(const uint32_t *at, int32_t id);                         /* YSF_004bc130 */
void ysm_fade(const char *name, float to, int32_t frames);             /* YSF_004bc240 */
void ysm_anim(const char *name, uint32_t k, int32_t at_end, int32_t blend);   /* YSF_004bc280 */
void ysm_node_fx(const char *name, const char *node, int32_t id);      /* YSF_004bc310 */
void ysm_hit(const char *name, int32_t a, float b, float c);           /* YSF_004bc3d0 */
void ysm_408(const char *name, float a, float b, float c);             /* YSF_004bc5c0 */
void ysm_pickup(const char *name, int32_t id, int32_t a);              /* YSF_004bc630 */
uint8_t ysm_still(const char *name);                                   /* YSF_004bc6a0 */
uint8_t ysm_dead(const char *name);                                    /* YSF_004bc6e0 */
uint8_t ysm_near(const char *name, float r);                           /* YSF_004bc720 */
uint8_t ysm_in_box(const char *name, float x0, float y0, float z0, float x1, float y1, float z1);   /* YSF_004bc7a0 */
uint8_t yboss_done(void);                                              /* YSF_004bc890 */
uint8_t yboss_still(void);                                             /* YSF_004bc950 */
void yboss_cmd(const int32_t *d, uint32_t n);                          /* YSF_004bca00 */
void ysky_layer(uint32_t a, uint32_t b, float c, float d, float e, float f, float g, float h);   /* YSF_004bceb0 */
void ywnd_drop(gscr *s);                                               /* YSF_004bd630 */
void ywnd_text(gscr *s, int32_t sid, int32_t expr, const char *name, const char *text);   /* YSF_004bd680 */
uint8_t ywnd_wait(gscr *s);                                            /* YSF_004bd850 */
uint8_t ywnd_opening(const gscr *s);                                   /* YSF_004bd920 */
uint8_t yse_idle(int32_t window, int32_t id);                          /* YSF_004bd9e0 */
void yscr_msg(gscr *s, const float *at, int32_t icon, const char *text);   /* YSF_004bda10 */
void ywnd_dialog(gscr *s, const uint32_t *ops, uint32_t n, const uint32_t *e);   /* YSF_004bdb00 */
void yscr_ask(gscr *s);                                                /* YSF_004bdce0 */
void ywnd_msg(gscr *s, const char *text);                              /* YSF_004bdde0 */
void ypic_new(const char *name, const uint32_t *at);                   /* YSF_004bdeb0 */
void ypic_move(const char *name, const uint32_t *to, int32_t frames, uint32_t a, uint32_t b);   /* YSF_004be340 */
void ypic_colors(const char *name, const uint32_t *c);                 /* YSF_004be3f0 */
