/* rview.c — the camera transforms. See rview.h. x87: each fstp dword is a rounding (f32), retail's constants keep
 * their types; the D3DX math is the system DLL's (CLAUDE.md). */
#include "rview.h"
#include <d3dx9math.h>
#include "crt.h"
#include "gmath.h"

static rview s_view;
rview *g_view = &s_view;

static inline float f32(long double x) { volatile float v = (float)x; return v; }

/* FUN_004c5290: the six planes from viewproj's columns (c3 − c0, c3 + c0, c3 + c1, c3 − c1, c3 − c2, c3 + c2), each
 * scaled by the inverse length of its normal ((x² + y²) + z², stored, through 0x4e2e10; 0 for a zero normal) */
void rv_planes(void)
{
    const D3DMATRIX *m = &g_view->viewproj;
    float (*p)[4] = g_view->planes;
    for (int j = 0; j < 4; j++) {
        const float c0 = m->m[j][0], c1 = m->m[j][1], c2 = m->m[j][2], c3 = m->m[j][3];
        p[0][j] = f32(c3 - c0);
        p[1][j] = f32(c0 + c3);
        p[2][j] = f32(c1 + c3);
        p[3][j] = f32(c3 - c1);
        p[4][j] = f32(c3 - c2);
        p[5][j] = f32(c2 + c3);
    }
    for (int i = 0; i < 6; i++) {
        const float inv = inv_sqrt(f32(p[i][0] * p[i][0] + p[i][1] * p[i][1] + p[i][2] * p[i][2]));
        p[i][0] = p[i][0] * inv;
        p[i][1] = p[i][1] * inv;
        p[i][2] = p[i][2] * inv;
        p[i][3] = inv * p[i][3];
    }
}

/* FUN_004c5dd0: view = LookAtLH(eye, at, up) and its transpose, the eye in view space, the view's inverse; the heading
 * atan2(−view_t._33, view_t._31) (the CRT's x87 intrinsic, stored) + π/2, wrapped once past π (the double constants
 * of the float values) and its Y rotation; the billboard (the inverse without translation) and the unit quad's corners
 * through it; proj = PerspectiveFovLH(fovy, aspect, znear, zfar), its transpose, viewproj = view × proj and its
 * transpose, m880 = viewproj × m840, the planes; the second projection (znear2, zfar2) likewise. */
void rv_build(void)
{
    rview *v = g_view;
    D3DXMatrixLookAtLH((D3DXMATRIX *)&v->view, (const D3DXVECTOR3 *)v->eye, (const D3DXVECTOR3 *)v->at,
                       (const D3DXVECTOR3 *)v->up);
    D3DXMatrixTranspose((D3DXMATRIX *)&v->view_t, (const D3DXMATRIX *)&v->view);
    const D3DXVECTOR4 e = { v->eye[0], v->eye[1], v->eye[2], 1.0f };
    D3DXVec4Transform((D3DXVECTOR4 *)v->eye_view, &e, (const D3DXMATRIX *)&v->view);
    float det;
    D3DXMatrixInverse((D3DXMATRIX *)&v->view_inv, &det, (const D3DXMATRIX *)&v->view);
    const float a = f32(crt_atan2(-(long double)v->view_t._33, v->view_t._31));
    float yaw = f32((long double)a + 0x1.921fb6p+0);                /* .rdata 0x52c0a8 (double)(float)(π/2) */
    if ((long double)yaw > 0x1.921fb6p+1)                            /* 0x5311f8, (double)(float)π */
        yaw = f32((long double)yaw - 0x1.921fb6p+2);                 /* 0x52c0a0 */
    v->yaw = yaw;
    D3DXMatrixRotationY((D3DXMATRIX *)&v->yaw_rot, yaw);
    D3DXMatrixInverse((D3DXMATRIX *)&v->billboard, 0, (const D3DXMATRIX *)&v->view);
    v->billboard._41 = v->billboard._42 = v->billboard._43 = 0.0f;
    static const float corner[4][3] = { { -0.5f, -0.5f, 0 }, { -0.5f, 0.5f, 0 }, { 0.5f, -0.5f, 0 }, { 0.5f, 0.5f, 0 } };
    for (int i = 0; i < 4; i++)
        D3DXVec3TransformCoord((D3DXVECTOR3 *)v->corners[i], (const D3DXVECTOR3 *)corner[i], (const D3DXMATRIX *)&v->billboard);
    D3DXMatrixPerspectiveFovLH((D3DXMATRIX *)&v->proj, v->fovy, v->aspect, v->znear, v->zfar);
    D3DXMatrixTranspose((D3DXMATRIX *)&v->proj_t, (const D3DXMATRIX *)&v->proj);
    D3DXMatrixMultiply((D3DXMATRIX *)&v->viewproj, (const D3DXMATRIX *)&v->view, (const D3DXMATRIX *)&v->proj);
    D3DXMatrixTranspose((D3DXMATRIX *)&v->viewproj_t, (const D3DXMATRIX *)&v->viewproj);
    D3DXMatrixMultiply((D3DXMATRIX *)&v->m880, (const D3DXMATRIX *)&v->viewproj, (const D3DXMATRIX *)&v->m840);
    rv_planes();
    D3DXMatrixPerspectiveFovLH((D3DXMATRIX *)&v->proj2, v->fovy, v->aspect, v->znear2, v->zfar2);
    D3DXMatrixTranspose((D3DXMATRIX *)&v->proj2_t, (const D3DXMATRIX *)&v->proj2);
    D3DXMatrixMultiply((D3DXMATRIX *)&v->viewproj2, (const D3DXMATRIX *)&v->view, (const D3DXMATRIX *)&v->proj2);
    D3DXMatrixTranspose((D3DXMATRIX *)&v->viewproj2_t, (const D3DXMATRIX *)&v->viewproj2);
}
