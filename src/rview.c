/* rview.c — the camera transforms. See rview.h. x87: each fstp dword is a rounding (f32), retail's constants keep
 * their types; the D3DX math is the system DLL's (CLAUDE.md). */
#include "rview.h"
#include <d3dx9math.h>
#include "crt.h"
#include "crtm.h"
#include <math.h>
#include <string.h>
#include "gmath.h"
#include "rgoxx.h"

static rview s_view;
rview *g_view = &s_view;
#ifdef DE_GAME_YSF
static rview_lens s_lens;
rview_lens *g_lens = &s_lens;
static float s_zfar2;
float *g_zfar2 = &s_zfar2;
#endif
static const float s_up[3] = { 0.0f, 1.0f, 0.0f };
static const int32_t s_ofs_on;
static const float s_ofs[3];
rview_refs g_rview = { s_up, &s_ofs_on, s_ofs };

static inline float f32(long double x) { volatile float v = (float)x; return v; }


/* FUN_004c5290 / YSF_00509810: the six planes from viewproj's columns (c3 − c0, c3 + c0, c3 + c1, c3 − c1, c3 − c2, c3 + c2), each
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

/* FUN_004c5dd0 / YSF_00509a40: view = LookAtLH(eye, at, up) and its transpose, the eye in view space, the view's inverse; the heading
 * atan2(−view_t._33, view_t._31) (the CRT's x87 intrinsic, stored) + π/2, wrapped once past π (the double constants
 * of the float values) and its Y rotation; the billboard (the inverse without translation) and the unit quad's corners
 * through it; proj = PerspectiveFovLH(fovy, aspect, znear, zfar), its transpose, viewproj = view × proj and its
 * transpose, m880 = viewproj × m840, the planes; the second projection (znear2, zfar2) likewise. */
void rv_build(void)
{
    rview *v = g_view;
    rview_lens *l = RV_LENS(v);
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
    l->yaw = yaw;
    D3DXMatrixRotationY((D3DXMATRIX *)&v->yaw_rot, yaw);
    D3DXMatrixInverse((D3DXMATRIX *)&v->billboard, 0, (const D3DXMATRIX *)&v->view);
    v->billboard._41 = v->billboard._42 = v->billboard._43 = 0.0f;
    static const float corner[4][3] = { { -0.5f, -0.5f, 0 }, { -0.5f, 0.5f, 0 }, { 0.5f, -0.5f, 0 }, { 0.5f, 0.5f, 0 } };
    for (int i = 0; i < 4; i++)
        D3DXVec3TransformCoord((D3DXVECTOR3 *)v->corners[i], (const D3DXVECTOR3 *)corner[i], (const D3DXMATRIX *)&v->billboard);
    D3DXMatrixPerspectiveFovLH((D3DXMATRIX *)&v->proj, l->fovy, l->aspect, l->znear, l->zfar);
    D3DXMatrixTranspose((D3DXMATRIX *)&v->proj_t, (const D3DXMATRIX *)&v->proj);
    D3DXMatrixMultiply((D3DXMATRIX *)&v->viewproj, (const D3DXMATRIX *)&v->view, (const D3DXMATRIX *)&v->proj);
    D3DXMatrixTranspose((D3DXMATRIX *)&v->viewproj_t, (const D3DXMATRIX *)&v->viewproj);
    D3DXMatrixMultiply((D3DXMATRIX *)&v->m880, (const D3DXMATRIX *)&v->viewproj, (const D3DXMATRIX *)&v->m840);
    rv_planes();
    D3DXMatrixPerspectiveFovLH((D3DXMATRIX *)&v->proj2, l->fovy, l->aspect, l->znear2, RV_ZFAR2(l));
    D3DXMatrixTranspose((D3DXMATRIX *)&v->proj2_t, (const D3DXMATRIX *)&v->proj2);
    D3DXMatrixMultiply((D3DXMATRIX *)&v->viewproj2, (const D3DXMATRIX *)&v->view, (const D3DXMATRIX *)&v->proj2);
    D3DXMatrixTranspose((D3DXMATRIX *)&v->viewproj2_t, (const D3DXMATRIX *)&v->viewproj2);
}

/* FUN_004c6150 / YSF_00509cd0: eye and at set, m940 = Translation(eye); dir = at − eye (stored), dist = its length (0x403940), dir
 * scaled by the stored 1 / dist unless dist is 0; up set, unk_a8c = (1, 0, 0) */
void rv_look(const float *eye, const float *at, const float *up)
{
    rview *v = g_view;
    rview_lens *l = RV_LENS(v);
    memcpy(v->eye, eye, 12);
    memcpy(v->at, at, 12);
    D3DXMatrixTranslation((D3DXMATRIX *)&v->m940, v->eye[0], v->eye[1], v->eye[2]);
    const float dx = f32(at[0] - eye[0]);
    v->dir[0] = dx;
    v->dir[1] = f32(at[1] - eye[1]);
    v->dir[2] = f32(at[2] - eye[2]);
    l->dist = vec3_length(v->dir);
    if (l->dist != 0.0f) {
        const float inv = f32(1.0L / l->dist);
        v->dir[0] = dx * inv;
        v->dir[1] = v->dir[1] * inv;
        v->dir[2] = inv * v->dir[2];
    }
    memcpy(v->up, up, 12);
    v->unk_a8c[0] = 1.0f;
    v->unk_a8c[1] = 0.0f;
    v->unk_a8c[2] = 0.0f;
}

/* FUN_00439580 / YSF_0041dfc0: the camera from base toward target — f = normalize(target − base), r = normalize(up × f), u = f × r
 * (each stored); the offset (+ the visit's while it is on) turned into that frame, w = (r·o.x + u·o.y) + f·o.z per
 * axis, eye = base + w, at = target + w; fovy, fovy · 0.7778, 0.4 · fsin(sway) (0x439140; the double constants of
 * the float values); 0x4c6150, 0x4c5dd0 */
void rv_follow(float fovy, float sway, const float *base, const float *target, const float *ofs)
{
    rview_lens *l = g_lens;
    const float *U = g_rview.up;
    float f[3] = { f32(target[0] - base[0]), f32(target[1] - base[1]), f32(target[2] - base[2]) };
    vec3_normalize(f, f);
    float r[3] = { f32(U[1] * f[2] - U[2] * f[1]), f32(U[2] * f[0] - U[0] * f[2]), f32(U[0] * f[1] - U[1] * f[0]) };
    vec3_normalize(r, r);
    const float u[3] = { f32(f[1] * r[2] - f[2] * r[1]), f32(f[2] * r[0] - r[2] * f[0]), f32(r[1] * f[0] - f[1] * r[0]) };
    float o[3] = { ofs[0], ofs[1], ofs[2] };
    if (*g_rview.ofs_on)
        for (int k = 0; k < 3; k++) o[k] = f32(o[k] + g_rview.ofs[k]);
    float w[3];
    for (int k = 0; k < 3; k++) w[k] = f32((r[k] * o[0] + o[1] * u[k]) + f[k] * o[2]);
    float e[3], t[3];
    for (int k = 0; k < 3; k++) {
        e[k] = f32(base[k] + w[k]);
        t[k] = f32(w[k] + target[k]);
    }
    l->fovy = fovy;
    l->unk_668 = (float)((long double)fovy * 0x1.8e3e18p-1);    /* .rdata 0x52fed8 (double)0.7778175f */
    l->unk_664 = (float)(x87_fsin(sway) * 0x1.99999ap-2);       /* 0x52fee0 (double)0.4f */
    rv_look(e, t, U);
    rv_build();
}

#ifndef DE_GAME_YSF
/* FUN_004c5100: the clip range, its length, the second projection's (near + 0.005, far + 0.015: doubles) */
void rv_clip(float znear, float zfar)
{
    rview *v = g_view;
    v->znear = znear;
    v->zfar = zfar;
    v->range = f32((long double)zfar - znear);
    v->znear2 = f32((long double)znear + 0x1.47ae14p-8);                     /* .rdata 0x531470 */
    v->zfar2 = f32((long double)zfar + 0x1.eb851ep-7);                       /* .rdata 0x534cd8 */
}

/* FUN_004c5720: the point through m880 — w (a float) above 0 (NaN: no), z / w (a float) within the viewport's MinZ..MaxZ
 * (ordered) */
int rv_depth_in(const float *p)
{
    const D3DMATRIX *m = &g_view->m880;
    const float w = f32((long double)p[0] * m->_14 + (long double)m->_24 * p[1] + (long double)m->_34 * p[2] + m->_44);
    if (!(w > 0.0f)) return 0;
    const float z = f32((long double)p[0] * m->_13 + (long double)m->_23 * p[1] + (long double)m->_33 * p[2] + m->_43);
    const float q = f32((long double)z / w);
    return g_view->vp.MinZ <= q && g_view->vp.MaxZ >= q;
}

/* FUN_00456210 (cdecl; AL): p within the cone from eye along dir — d = p − eye (floats), l = |d| (0x403940: the table
 * root); l not above r² (or NaN): inside. Else s = the table root of l (a second root: retail normalises by √|d|), c =
 * (dir · d) / (s · dist), each a float; inside when atan(r / s) + (half − acos(c)) is not below 0 (fcomp 0.0: test ah,1 jnz,
 * NaN outside) */
uint8_t view_cone(const float *eye, const float *dir, float dist, float half, const float *p, float r)
{
    float d[3];
    for (int i = 0; i < 3; i++) d[i] = f32((long double)p[i] - eye[i]);
    const float l = vec3_length(d);
    if (!(l > (long double)r * r)) return 1;                           /* fcompp l, r·r: test ah,41h jnz */
    const float s = sqrt_tab(l);
    const float dot = f32((long double)dir[1] * d[1] + (long double)dir[0] * d[0] + (long double)dir[2] * d[2]);
    const float c = f32(dot / ((long double)s * dist));
    const float w = f32(half - (long double)f32(crt_ci_acos(c)));       /* __CIacos 0x4fa710 */
    const float q = f32((long double)r / s);
    const float at = f32(crt_ci_atan(q));                               /* __CIatan 0x4fc2c0 */
    return (long double)at + w >= 0.0;
}

/* FUN_00456380 (cdecl; AL): view_cone from the camera — its eye, dir, dist and unk_668 (fovy · 0.7778) */
uint8_t view_sees(const float *p, float r)
{
    return view_cone(g_view->eye, g_view->dir, g_view->dist, g_view->unk_668, p, r);
}
#endif
