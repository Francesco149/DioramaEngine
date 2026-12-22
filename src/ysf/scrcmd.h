/* ysf/scrcmd.h — what the interpreter's commands call (object/go_script.cpp, 0x4ba300..0x4be6d8): the actors by their script id so far. */
#pragma once
#include "gactnew.h"
#include "gobj.h"

typedef struct yscr_refs {
    const float *cam_yaw;                 /* 0x5b6324 */
    gplayer **player, **subject;          /* 0x5945dc, 0x5945d8 */
} yscr_refs;
extern yscr_refs g_yscr;
typedef struct yscr_calls {               /* the unported callees */
    void *(*xx_new)(void *o);                                                      /* 0x4e25a0 */
    void (*xx_image)(void *xx, const void *spec);                                  /* 0x500c80 */
    void (*init1)(gplayer *a, int32_t id, int32_t kind, int32_t v64, int32_t v68, int32_t v6c);   /* 0x42d730 */
    void (*init2)(gplayer *a, int32_t id, int32_t kind, int32_t v64, int32_t v68, int32_t v6c);
    void (*place1)(gplayer *a, const float *p, float yaw);                         /* 0x42e080 */
    void (*place2)(gplayer *a, const float *p, float yaw);
    void (*place3)(gplayer *a, const float *p, float yaw);
    void (*kill)(gplayer *a);                                                      /* 0x42d6e0 */
    void (*pl_skin)(gplayer *a);                                                   /* 0x435e20 */
    void (*blend)(gplayer *a, int32_t rgb, float t);                               /* 0x4307c0 */
} yscr_calls;
extern yscr_calls g_yscr_calls;

uint8_t yscr_idle(const char *name);                                   /* YSF_004ba460 */
void ymap_goto(const char *dir);                                       /* YSF_004ba4b0 */
void ycams_to(const float *at, int32_t frames, int32_t linear);        /* YSF_004ba4d0 */
void ycam_force(int32_t frames);                                       /* YSF_004ba500 */
void yfx_put(int32_t id, const float *at, float scale, uint32_t frames);   /* YSF_004ba530 */
void yfx_turned(int32_t id, const float *at, float scale, float deg);  /* YSF_004ba5d0 */
void ysa_fx(int32_t sid, int32_t id, float dist, float deg, float up, float scale, int32_t attach);   /* YSF_004ba660 */
void ypic_show(const char *name);                                      /* YSF_004ba880 */
void ychan_next(gchan *c);                                             /* YSF_004ba9c0 */
void ysa_new_1(int32_t sid, const float *at);                          /* YSF_004baa00 */
void ysa_new(int32_t kind, int32_t sid, const float *at, float deg);   /* YSF_004bab40 */
void ysa_kill(int32_t sid);                                            /* YSF_004bac90 */
void ysa_name(int32_t sid, const char *s);                             /* YSF_004bacd0 */
void ysa_look_at(int32_t sid, int32_t other);                          /* YSF_004bad20 */
void ysa_look_pt(int32_t sid, const uint32_t *xz);                     /* YSF_004bad90 */
void ysa_look_yaw(int32_t sid, float deg);                             /* YSF_004bade0 */
void ysa_yaw(int32_t sid, float deg);                                  /* YSF_004bae50 */
void ysa_yaw_cam(int32_t sid, float deg);                              /* YSF_004baeb0 */
void ysa_face(int32_t sid, int32_t other);                             /* YSF_004baf20 */
void ysa_jump(int32_t sid, float v);                                   /* YSF_004bafc0 */
void ysa_place(int32_t sid, const float *at);                          /* YSF_004bb040 */
void ysa_shadow(int32_t sid, int32_t on);                              /* YSF_004bb0a0 */
void ysa_walk_to(int32_t sid, const uint32_t *xz, float r, float v);   /* YSF_004bb0f0 */
void ysa_walk3_to(int32_t sid, const uint32_t *at, float r, float v);  /* YSF_004bb170 */
uint8_t ysa_alive(int32_t sid);                                        /* YSF_004bb3d0 */
uint8_t ysa_walking(int32_t sid);                                      /* YSF_004bb420 */
uint8_t ysa_near(int32_t sid, const float *at, float r);               /* YSF_004bb480 */
uint8_t ysa_near2(int32_t sid, const float *at, float r, float h);     /* YSF_004bb520 */
uint8_t ysa_in_box(int32_t sid, const float *b, const float *a);       /* YSF_004bb5d0 */
void ysa_flag10(int32_t sid, int32_t on);                              /* YSF_004bb660 */
void ysa_exits(int32_t sid, int32_t on);                               /* YSF_004bb6b0 */
void ysa_motion(int32_t sid, int32_t id);                              /* YSF_004bb700 */
void ysa_blend(int32_t sid, int32_t rgb, float t);                     /* YSF_004bb7d0 */
void ysa_flag40(int32_t sid, int32_t on);                              /* YSF_004bb820 */
void ysa_flag2000040(int32_t sid, int32_t on);                         /* YSF_004bb870 */
void ysa_coll80(int32_t sid, int32_t on);                              /* YSF_004bb8d0 */
void ysa_entry(int32_t sid, int32_t ent, int32_t frame);               /* YSF_004bb930 */
void ysa_5ba(int32_t sid, int32_t on);                                 /* YSF_004bb980 */
void ysa_6b0(int32_t sid);                                             /* YSF_004bb9d0 */
void ysa_no_hit(int32_t sid, int32_t on);                              /* YSF_004bba10 */
void ysa_wander(int32_t sid, const float *hi, const float *lo, float v);   /* YSF_004bba60 */
void ysa_solid(int32_t sid, int32_t on);                               /* YSF_004bbaf0 */
void ysa_484(int32_t sid, float v);                                    /* YSF_004bbb70 */
void ysa_ramp(int32_t sid, uint32_t frames, float from, float to);     /* YSF_004bbca0 */
void ysa_color(int32_t sid, const uint32_t *p);                        /* YSF_004bbd30 */
void ysa_mode400(int32_t sid, int32_t on);                             /* YSF_004bbdc0 */
void ysa_3a4(int32_t sid, float v);                                    /* YSF_004bbe20 */
void ysa_vanish(int32_t sid);                                          /* YSF_004bbe60 */
void ysa_tint(int32_t sid, int32_t mode);                              /* YSF_004bbea0 */
