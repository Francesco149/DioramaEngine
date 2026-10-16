/* rview.h — the camera transforms (retail dx9 .data 0x5da630..0x5dab50, built by 0x4c5dd0 /
 * 0x4c5850): projection and view matrices, their product, the transposes the vertex shaders get
 * as constants, a second projection with its own clip range, the eye / look-at / up vectors.
 * Retail layout behind g_view (tools/rhost binds 0x5da630). docs/findings/renderer-state.md. */
#pragma once
#include <stdint.h>
#include <d3d9.h>

typedef struct rview {                    /* retail 0x5da630 */
    float zfar2, znear2;                  /* 0x5da630 the second projection's clip range */
    uint8_t unk_638[8];                   /* 0x5da638 */
    float zfar, znear;                    /* 0x5da640 */
    uint8_t unk_648[0x18];                /* 0x5da648 */
    float yaw;                            /* 0x5da660 the view's heading + pi/2, wrapped to (-pi, pi] */
    uint8_t unk_664[8];                   /* 0x5da664 */
    float fovy, aspect;                   /* 0x5da66c */
    uint8_t unk_674[0xc];                 /* 0x5da674 */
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
    D3DMATRIX m940;                       /* 0x5da940 */
    D3DMATRIX proj2;                      /* 0x5da980 */
    D3DMATRIX viewproj2;                  /* 0x5da9c0 */
    D3DMATRIX proj2_t;                    /* 0x5daa00 */
    D3DMATRIX viewproj2_t;                /* 0x5daa40 */
    float up[3];                          /* 0x5daa80 */
    float unk_a8c[3];                     /* 0x5daa8c */
    float eye[3];                         /* 0x5daa98 */
    float at[3];                          /* 0x5daaa4 */
    float eye_view[4];                    /* 0x5daab0 the eye in view space */
    float corners[4][3];                  /* 0x5daac0 the unit quad's corners through billboard */
    float planes[6][4];                   /* 0x5daaf0 the view frustum (0x4c5290): inside when n·p + d > 0 */
} rview;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rview, yaw) == 0x30, "rview.yaw");
_Static_assert(__builtin_offsetof(rview, proj) == 0x50, "rview.proj");
_Static_assert(__builtin_offsetof(rview, viewproj2_t) == 0x410, "rview.viewproj2_t");
_Static_assert(__builtin_offsetof(rview, eye) == 0x468, "rview.eye");
_Static_assert(sizeof(rview) == 0x520, "rview");
#endif

extern rview *g_view;

void rv_build(void);                      /* FUN_004c5dd0: every transform from the eye, look-at, up, fov, aspect, ranges */
void rv_planes(void);                     /* FUN_004c5290: the frustum's planes from viewproj */
