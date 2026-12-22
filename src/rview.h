/* rview.h — the camera transforms (retail dx9 .data 0x5da630..0x5dab50, built by 0x4c5dd0 /
 * 0x4c5850): projection and view matrices, their product, the transposes the vertex shaders get
 * as constants, a second projection with its own clip range, the eye / look-at / up vectors.
 * Retail layout behind g_view (tools/rhost binds 0x5da630). docs/findings/renderer-state.md. */
#pragma once
#include <stdint.h>
#include <d3d9.h>

typedef struct rview {                    /* retail 0x5da630 */
#ifndef DE_GAME_YSF
    float zfar2, znear2;                  /* 0x5da630 the second projection's clip range */
    float dist;                           /* 0x5da638 |at − eye| (0x4c6150) */
    float range;                          /* 0x5da63c zfar − znear (0x4c5100) */
    float zfar, znear;                    /* 0x5da640 */
    D3DVIEWPORT9 vp;                      /* 0x5da648 the frame's viewport (0x4dd770 sets it without the overlay) */
    float yaw;                            /* 0x5da660 the view's heading + pi/2, wrapped to (-pi, pi] */
    float unk_664;                        /* 0x5da664 0.4 · sin(the camera update's second argument) */
    float unk_668;                        /* 0x5da668 fovy · 0.7778 */
    float fovy, aspect;                   /* 0x5da66c */
#else                                     /* 0x601060: proj .. viewproj2_t, then dir; the lens is a block of its own */
#endif
#ifndef DE_GAME_YSF
    float dir[3];                         /* 0x5da674 at − eye, normalized (unless its length is 0) */
#endif
    D3DMATRIX proj;                       /* 0x5da680 D3DXMatrixPerspectiveFovLH */
    D3DMATRIX view;                       /* 0x5da6c0 D3DXMatrixLookAtLH(eye, at, up) */
    D3DMATRIX viewproj;                   /* 0x5da700 */
    D3DMATRIX proj_t;                     /* 0x5da740 transposes: vertex shader constants */
    D3DMATRIX view_t;                     /* 0x5da780 */
    D3DMATRIX viewproj_t;                 /* 0x5da7c0 */
    D3DMATRIX view_inv;                   /* 0x5da800 */
    D3DMATRIX m840;                       /* 0x5da840 */
    D3DMATRIX m880;                       /* 0x5da880 viewproj x m840 */
    D3DMATRIX billboard;                  /* 0x5da8c0 view inverse, translation cleared */
    D3DMATRIX yaw_rot;                    /* 0x5da900 rotation about Y by yaw */
    D3DMATRIX m940;                       /* 0x5da940 translation by the eye */
    D3DMATRIX proj2;                      /* 0x5da980 */
    D3DMATRIX viewproj2;                  /* 0x5da9c0 */
    D3DMATRIX proj2_t;                    /* 0x5daa00 */
    D3DMATRIX viewproj2_t;                /* 0x5daa40 */
#ifdef DE_GAME_YSF
    float dir[3];                         /* 0x5da674 at − eye, normalized (unless its length is 0) */
#endif
    float up[3];                          /* 0x5daa80 */
    float unk_a8c[3];                     /* 0x5daa8c (1, 0, 0) after 0x4c6150 */
    float eye[3];                         /* 0x5daa98 */
    float at[3];                          /* 0x5daaa4 */
    float eye_view[4];                    /* 0x5daab0 the eye in view space */
    float corners[4][3];                  /* 0x5daac0 the unit quad's corners through billboard */
#ifdef DE_GAME_YSF
    uint32_t unk_47c;                     /* 0x6014dc */
#endif
    float planes[6][4];                   /* 0x5daaf0 the view frustum (0x4c5290): inside when n·p + d > 0 */
} rview;

#if UINTPTR_MAX == 0xffffffffu
#ifdef DE_GAME_YSF
_Static_assert(__builtin_offsetof(rview, viewproj2_t) == 0x3c0 && __builtin_offsetof(rview, dir) == 0x400, "rview.dir");
_Static_assert(__builtin_offsetof(rview, eye) == 0x424 && __builtin_offsetof(rview, planes) == 0x480, "rview.eye");
#else
_Static_assert(__builtin_offsetof(rview, yaw) == 0x30 && __builtin_offsetof(rview, dist) == 0x08, "rview.yaw");
_Static_assert(__builtin_offsetof(rview, unk_664) == 0x34 && __builtin_offsetof(rview, dir) == 0x44, "rview.dir");
_Static_assert(__builtin_offsetof(rview, proj) == 0x50, "rview.proj");
_Static_assert(__builtin_offsetof(rview, viewproj2_t) == 0x410, "rview.viewproj2_t");
_Static_assert(__builtin_offsetof(rview, eye) == 0x468, "rview.eye");
_Static_assert(sizeof(rview) == 0x520, "rview");
#endif
#endif

extern rview *g_view;
/* the lens / viewport half: part of the same block in Ys VI, 0x5b62f4 in Felghana */
#ifdef DE_GAME_YSF
typedef struct rview_lens {
    uint32_t unk_00;                      /* 0x5b62f4 (Ys VI's zfar2 is elsewhere: g_zfar2) */
    float znear2;                         /* 0x5da634 the second projection's near plane */
    float dist;                           /* 0x5da638 |at − eye| (0x4c6150) */
    float range;                          /* 0x5da63c zfar − znear (0x4c5100) */
    float zfar, znear;                    /* 0x5da640 */
    D3DVIEWPORT9 vp;                      /* 0x5da648 the frame's viewport (0x4dd770 sets it without the overlay) */
    float yaw;                            /* 0x5da660 the view's heading + pi/2, wrapped to (-pi, pi] */
    float unk_664;                        /* 0x5da664 0.4 · sin(the camera update's second argument) */
    float unk_668;                        /* 0x5da668 fovy · 0.7778 */
    float fovy, aspect;                   /* 0x5da66c */
} rview_lens;
extern rview_lens *g_lens;
extern float *g_zfar2;                    /* 0x596104 the second projection's far plane */
#define RV_ZFAR2(l) (*g_zfar2)
#define RV_LENS(v) g_lens
#else
#define g_lens g_view
#define RV_ZFAR2(l) ((l)->zfar2)
#define RV_LENS(v) (v)
typedef rview rview_lens;
#endif

typedef struct rview_refs {               /* the camera update's other inputs (retail addresses in the comments) */
    const float *up;                      /* 0x569a88 the world's up (0, 1, 0) */
    const int32_t *ofs_on;                /* 0x579978 (gvisit.unk_978): the offset below is added */
    const float *ofs;                     /* 0x57996c [3] (gvisit.unk_96c) */
} rview_refs;
extern rview_refs g_rview;

void rv_build(void);                      /* FUN_004c5dd0: every transform from the eye, look-at, up, fov, aspect, ranges */
void rv_planes(void);                     /* FUN_004c5290: the frustum's planes from viewproj */
void rv_clip(float znear, float zfar);    /* FUN_004c5100 (cdecl): the clip ranges */
void rv_look(const float *eye, const float *at, const float *up);   /* FUN_004c6150 (cdecl) */
int rv_depth_in(const float *p);          /* FUN_004c5720 (cdecl, AL): z / w through m880 within the viewport's MinZ..MaxZ */
void rv_follow(float fovy, float sway, const float *base, const float *target, const float *ofs);   /* FUN_00439580 (cdecl) */

uint8_t view_cone(const float *eye, const float *dir, float dist, float half, const float *p, float r);   /* FUN_00456210
                                           * (cdecl; AL) */
uint8_t view_sees(const float *p, float r);   /* FUN_00456380 (cdecl; AL): the camera's cone (eye, dir, dist, unk_668) */
