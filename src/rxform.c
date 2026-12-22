/* rxform.c — per-draw vertex-shader constants. See rxform.h. The matrix / vector math is D3DX
 * (d3dx9_43.dll, the same CPU-dispatched DLL retail imports); retail never aliases a D3DX output
 * with an input except where noted, and neither does the port. */
#include <string.h>
#include <d3dx9math.h>
#include "rxform.h"
#include "rstate.h"
#include "rview.h"
#include "rscene.h"

#define DEV (g_rd->dev)
#define VSC(reg, p, n) IDirect3DDevice9_SetVertexShaderConstantF(DEV, reg, (const float *)(p), n)

static const D3DMATRIX s_identity = { ._11 = 1, ._22 = 1, ._33 = 1, ._44 = 1 };   /* .data 0x569ae0 */
static float s_glow[4];
float *g_glow = s_glow;

/* the cover-map path: c3.z non-zero as a dword (-0.0 counts) */
static int cover(void) { return g_scene->c3[2] != 0; }

/* FUN_004d9e80 / YSF_0051a8b0: c36 = world^T (cover path), c28 = (world x view)^T, c24 = (world x view x proj)^T */
HRESULT rs_upload_world(const D3DMATRIX *world)
{
    D3DXMATRIX t, m, wv;
    if (cover()) {
        D3DXMatrixTranspose(&t, (const D3DXMATRIX *)world);
        VSC(36, &t, 4);
    }
    D3DXMatrixMultiply(&m, (const D3DXMATRIX *)world, (const D3DXMATRIX *)&g_view->view);
    wv = m;
    D3DXMatrixTranspose(&t, &wv);
    VSC(28, &t, 4);
    D3DXMatrixMultiplyTranspose(&t, &wv, (const D3DXMATRIX *)&g_view->proj);
    return VSC(24, &t, 4);
}

/* FUN_004da020 / YSF_0051a970: light terms 4 and 2 into the world's object space, normalized: c19 (w forced to 1)
 * and c22. The normalizes run in place, as retail's. A singular / NaN world: D3DXMatrixInverse returns
 * NULL and leaves `inv` unwritten — retail transforms its stack garbage (engine quirk #71; rhost's
 * uninit-fix zeroes retail's local in every run): the port's starts zeroed. */
HRESULT rs_upload_lights(const D3DMATRIX *world)
{
    D3DXMATRIX inv;
    memset(&inv, 0, sizeof inv);
    D3DXVECTOR4 a, b;
    D3DXMatrixInverse(&inv, NULL, (const D3DXMATRIX *)world);
    D3DXVec4Transform(&a, (const D3DXVECTOR4 *)g_scene->light[4], &inv);
    D3DXVec4Normalize(&a, &a);
    a.w = 1.0f;
    VSC(19, &a, 1);
    D3DXVec4Transform(&b, (const D3DXVECTOR4 *)g_scene->light[2], &inv);
    D3DXVec4Normalize(&b, &b);
    return VSC(22, &b, 1);
}

/* FUN_004da0c0 / YSF_0051aa10: light term 4 as it is (world space: skinned models), normalized, w forced to 1 → c19 */
HRESULT rs_upload_light_world(void)
{
    D3DXVECTOR4 a;
    D3DXVec4Normalize(&a, (const D3DXVECTOR4 *)g_scene->light[4]);
    a.w = 1.0f;
    return VSC(19, &a, 1);
}

/* FUN_0043bb30 / YSF_00420cb0: the camera without a world: c36 identity (cover path), c28 view^T, c24 viewproj^T,
 * c4 proj^T */
HRESULT rs_upload_camera(void)
{
    if (cover()) VSC(36, &s_identity, 4);
    VSC(28, &g_view->view_t, 4);
    VSC(24, &g_view->viewproj_t, 4);
    return VSC(4, &g_view->proj_t, 4);
}

/* FUN_004a2990 / YSF_004f2ef0: the same through the second projection (c24 viewproj2^T, c4 proj2^T) */
HRESULT rs_upload_camera2(void)
{
    if (cover()) VSC(36, &s_identity, 4);
    VSC(28, &g_view->view_t, 4);
    VSC(24, &g_view->viewproj2_t, 4);
    return VSC(4, &g_view->proj2_t, 4);
}

/* .rdata 0x538e14..0x539058: vertex shader by the scene's light count (0..4), 29 tables of 5 in one
 * block, named by their retail address (RS_VST). The first five are the plain material families
 * (b_dst1_cover*, b_dst1 + _lN, + _sN, b_dt1 + _lN, + _sN); the rest serve 0x4e3e80. */
const uint8_t rs_vs_by_lights[RS_VS_N] = {
      4,   5,   6,   7,   8,   /* 0x538e14 */
      3,   9,  10,  11,  12,   /* 0x538e28 */
      3,  13,  14,  15,  16,   /* 0x538e3c */
     17,  18,  19,  20,  21,   /* 0x538e50 */
     17,  22,  23,  24,  25,   /* 0x538e64 */
     27,  28,  29,  30,  31,   /* 0x538e78 */
     26,  32,  33,  34,  35,   /* 0x538e8c */
     26,  36,  37,  38,  39,   /* 0x538ea0 */
     40,  41,  42,  43,  44,   /* 0x538eb4 */
     45,  46,  47,  48,  49,   /* 0x538ec8 */
     54,  55,  56,  57,  58,   /* 0x538edc */
     45,  50,  51,  52,  53,   /* 0x538ef0 */
     60,  61,  62,  63,  64,   /* 0x538f04 */
     59,  65,  66,  67,  68,   /* 0x538f18 */
     59,  69,  70,  71,  72,   /* 0x538f2c */
     74,  75,  76,  77,  78,   /* 0x538f40 */
     73,  79,  80,  81,  82,   /* 0x538f54 */
     73,  83,  84,  85,  86,   /* 0x538f68 */
     87,  88,  89,  90,  91,   /* 0x538f7c */
     92,  93,  94,  95,  96,   /* 0x538f90 */
     97,  98,  99, 100, 101,   /* 0x538fa4 */
    106, 110, 114, 114, 114,   /* 0x538fb8 */
    118, 122, 126, 126, 126,   /* 0x538fcc */
    130, 134, 138, 138, 138,   /* 0x538fe0 */
    142, 146, 150, 150, 150,   /* 0x538ff4 */
    166, 170, 174, 174, 174,   /* 0x539008 */
    178, 182, 186, 186, 186,   /* 0x53901c */
    190, 194, 198, 198, 198,   /* 0x539030 */
    202, 206, 210, 210, 210,   /* 0x539044 */
};
uint32_t rs_vs_for(int table)
{
    uint32_t i = (uint32_t)table + g_scene->lights;
    /* PORT-DEBT(rs-lights-range, simplified, 0x4dae80): a light count past the block (retail reads
     * on through .rdata unchecked) takes the table's first entry */
    return rs_vs_by_lights[i < RS_VS_N ? i : (uint32_t)table];
}

/* FUN_004dae80 / YSF_0051cbd0: bind a material's vertex shader for render mode `id` and return the mode to
 * select. Additive materials (bit 7) always take shader 3. The _sN family binds its variant; the
 * cover path also puts the cover map on stage 1, uploads c3 and turns `id` into a two-texture
 * mode (combiner 2, stage-1 addressing cleared) with the scene's extra bits. */
uint32_t rs_material_shader(uint32_t id)
{
    uint32_t vs = 3;
    if (g_scene->alt_lights) {
        if (!(id & 0x80)) { rs_bind_shader(rs_vs_for(RS_VS_S)); return id; }
    } else if (cover()) {
        if (!(id & 0x80)) {
            uint32_t v = rs_vs_for(RS_VS_COVER);
            rs_set_texture(1, (IDirect3DBaseTexture9 *)(uintptr_t)g_rspecial->tex[1]);
            uint32_t r = g_scene->id_bits | (id & 0xFFF3FFFAu) | 2;
            VSC(3, g_scene->c3, 1);
            rs_bind_shader(v);
            return r;
        }
    } else if (!(id & 0x80)) {
        vs = rs_vs_for(RS_VS_L);
    }
    rs_bind_shader(vs);
    return id;
}

/* FUN_004d8fc0 / YSF_0051aa50: c23 = the glow of strength s — zero for 0 (any sign; integer zeros), else a fixed orange
 * (0.2098, 0.1078, 0.0373) × s with alpha s / 2, s above 1 first lowered by 0.65 (as a float) */
HRESULT rs_upload_glow(float s)
{
    if (s == 0.0) {
        uint32_t *z = (uint32_t *)g_glow;
        z[0] = z[1] = z[2] = z[3] = 0;
    } else {
        if (s > 1.0) s = s - 0.6499999761581421;
        g_glow[0] = 0.20980392396450043 * s;
        g_glow[1] = 0.10784313827753067 * s;
        g_glow[2] = 0.037254903465509415 * s;
        g_glow[3] = s * 0.5;
    }
    return VSC(23, g_glow, 1);
}
