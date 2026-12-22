/* rshader.c — the renderer's vertex shaders. See rshader.h. */
#include <stdio.h>
#include "rshader.h"
#include "rstate.h"
#include "nnk.h"
#include "rterror.h"
#include "sysapi.h"
#include "retail_data.h"

#define DEV (g_rd->dev)
#define SRC_FILE ".\\lowlv\\d3d\\d3d_shader.cpp"

#define E(s, o, t, u, i) { s, o, D3DDECLTYPE_##t, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_##u, i }
RETAIL_STATIC(0x53a438, const D3DVERTEXELEMENT9, s_decl0, [3]) = {   /* 0x53a438 */
    E(0, 0, FLOAT3, POSITION, 0), E(0, 12, D3DCOLOR, COLOR, 0), D3DDECL_END()
};
RETAIL_STATIC(0x53a470, const D3DVERTEXELEMENT9, s_decl1, [5]) = {   /* 0x53a470 */
    E(0, 0, FLOAT3, POSITION, 0), E(0, 12, D3DCOLOR, COLOR, 0), E(0, 16, D3DCOLOR, COLOR, 1),
    E(0, 20, FLOAT2, TEXCOORD, 0), D3DDECL_END()
};
RETAIL_STATIC(0x53a498, const D3DVERTEXELEMENT9, s_decl2, [6]) = {   /* 0x53a498 */
    E(0, 0, FLOAT3, POSITION, 0), E(0, 12, D3DCOLOR, COLOR, 0), E(0, 16, D3DCOLOR, COLOR, 1),
    E(0, 20, FLOAT2, TEXCOORD, 0), E(0, 28, FLOAT2, TEXCOORD, 1), D3DDECL_END()
};
RETAIL_STATIC(0x53a450, const D3DVERTEXELEMENT9, s_decl3, [4]) = {   /* 0x53a450 */
    E(0, 0, FLOAT3, POSITION, 0), E(0, 12, D3DCOLOR, COLOR, 0), E(0, 16, FLOAT2, TEXCOORD, 0),
    D3DDECL_END()
};
RETAIL_STATIC(0x53a4f0, const D3DVERTEXELEMENT9, s_decl4, [6]) = {   /* 0x53a4f0 */
    E(0, 0, FLOAT3, POSITION, 0), E(0, 12, FLOAT3, NORMAL, 0), E(0, 24, D3DCOLOR, COLOR, 0),
    E(0, 28, D3DCOLOR, COLOR, 1), E(0, 32, FLOAT2, TEXCOORD, 0), D3DDECL_END()
};
RETAIL_STATIC(0x53a4c8, const D3DVERTEXELEMENT9, s_decl5, [5]) = {   /* 0x53a4c8 */
    E(0, 0, FLOAT3, POSITION, 0), E(0, 12, FLOAT3, NORMAL, 0), E(0, 24, D3DCOLOR, COLOR, 0),
    E(0, 28, FLOAT2, TEXCOORD, 0), D3DDECL_END()
};
RETAIL_STATIC(0x53a560, const D3DVERTEXELEMENT9, s_decl6, [9]) = {   /* 0x53a560 */
    E(0, 0, D3DCOLOR, BLENDINDICES, 0), E(0, 4, D3DCOLOR, COLOR, 0), E(0, 8, FLOAT2, TEXCOORD, 0),
    E(1, 0, FLOAT3, POSITION, 0), E(1, 12, FLOAT3, NORMAL, 0), E(1, 24, FLOAT3, TANGENT, 0),
    E(1, 36, FLOAT3, TANGENT, 1), E(1, 48, FLOAT3, TANGENT, 2), D3DDECL_END()
};
RETAIL_STATIC(0x53a5a8, const D3DVERTEXELEMENT9, s_decl7, [10]) = {   /* 0x53a5a8 */
    E(0, 0, FLOAT1, BLENDWEIGHT, 0), E(0, 4, D3DCOLOR, BLENDINDICES, 0), E(0, 8, D3DCOLOR, COLOR, 0),
    E(0, 12, FLOAT2, TEXCOORD, 0), E(1, 0, FLOAT3, POSITION, 0), E(1, 12, FLOAT3, NORMAL, 0),
    E(1, 24, FLOAT3, TANGENT, 0), E(1, 36, FLOAT3, TANGENT, 1), E(1, 48, FLOAT3, TANGENT, 2), D3DDECL_END()
};
RETAIL_STATIC(0x53a5f8, const D3DVERTEXELEMENT9, s_decl8, [10]) = {   /* 0x53a5f8 */
    E(0, 0, FLOAT2, BLENDWEIGHT, 0), E(0, 8, D3DCOLOR, BLENDINDICES, 0), E(0, 12, D3DCOLOR, COLOR, 0),
    E(0, 16, FLOAT2, TEXCOORD, 0), E(1, 0, FLOAT3, POSITION, 0), E(1, 12, FLOAT3, NORMAL, 0),
    E(1, 24, FLOAT3, TANGENT, 0), E(1, 36, FLOAT3, TANGENT, 1), E(1, 48, FLOAT3, TANGENT, 2), D3DDECL_END()
};
RETAIL_STATIC(0x53a648, const D3DVERTEXELEMENT9, s_decl9, [10]) = {   /* 0x53a648 */
    E(0, 0, FLOAT3, BLENDWEIGHT, 0), E(0, 12, D3DCOLOR, BLENDINDICES, 0), E(0, 16, D3DCOLOR, COLOR, 0),
    E(0, 20, FLOAT2, TEXCOORD, 0), E(1, 0, FLOAT3, POSITION, 0), E(1, 12, FLOAT3, NORMAL, 0),
    E(1, 24, FLOAT3, TANGENT, 0), E(1, 36, FLOAT3, TANGENT, 1), E(1, 48, FLOAT3, TANGENT, 2), D3DDECL_END()
};
RETAIL_STATIC(0x53a698, const D3DVERTEXELEMENT9, s_decl10, [14]) = {   /* 0x53a698 */
    E(0, 0, D3DCOLOR, BLENDINDICES, 0), E(0, 4, D3DCOLOR, COLOR, 0), E(0, 8, FLOAT2, TEXCOORD, 0),
    E(1, 0, FLOAT3, POSITION, 0), E(1, 12, FLOAT3, NORMAL, 0), E(1, 24, FLOAT3, TANGENT, 0),
    E(1, 36, FLOAT3, TANGENT, 1), E(1, 48, FLOAT3, TANGENT, 2), E(2, 0, FLOAT3, POSITION, 1),
    E(2, 12, FLOAT3, NORMAL, 1), E(2, 24, FLOAT3, TANGENT, 3), E(2, 36, FLOAT3, TANGENT, 4),
    E(2, 48, FLOAT3, TANGENT, 5), D3DDECL_END()
};
RETAIL_STATIC(0x53a708, const D3DVERTEXELEMENT9, s_decl11, [15]) = {   /* 0x53a708 */
    E(0, 0, FLOAT1, BLENDWEIGHT, 0), E(0, 4, D3DCOLOR, BLENDINDICES, 0), E(0, 8, D3DCOLOR, COLOR, 0),
    E(0, 12, FLOAT2, TEXCOORD, 0), E(1, 0, FLOAT3, POSITION, 0), E(1, 12, FLOAT3, NORMAL, 0),
    E(1, 24, FLOAT3, TANGENT, 0), E(1, 36, FLOAT3, TANGENT, 1), E(1, 48, FLOAT3, TANGENT, 2),
    E(2, 0, FLOAT3, POSITION, 1), E(2, 12, FLOAT3, NORMAL, 1), E(2, 24, FLOAT3, TANGENT, 3),
    E(2, 36, FLOAT3, TANGENT, 4), E(2, 48, FLOAT3, TANGENT, 5), D3DDECL_END()
};
RETAIL_STATIC(0x53a780, const D3DVERTEXELEMENT9, s_decl12, [15]) = {   /* 0x53a780 */
    E(0, 0, FLOAT2, BLENDWEIGHT, 0), E(0, 8, D3DCOLOR, BLENDINDICES, 0), E(0, 12, D3DCOLOR, COLOR, 0),
    E(0, 16, FLOAT2, TEXCOORD, 0), E(1, 0, FLOAT3, POSITION, 0), E(1, 12, FLOAT3, NORMAL, 0),
    E(1, 24, FLOAT3, TANGENT, 0), E(1, 36, FLOAT3, TANGENT, 1), E(1, 48, FLOAT3, TANGENT, 2),
    E(2, 0, FLOAT3, POSITION, 1), E(2, 12, FLOAT3, NORMAL, 1), E(2, 24, FLOAT3, TANGENT, 3),
    E(2, 36, FLOAT3, TANGENT, 4), E(2, 48, FLOAT3, TANGENT, 5), D3DDECL_END()
};
RETAIL_STATIC(0x53a7f8, const D3DVERTEXELEMENT9, s_decl13, [15]) = {   /* 0x53a7f8 */
    E(0, 0, FLOAT3, BLENDWEIGHT, 0), E(0, 12, D3DCOLOR, BLENDINDICES, 0), E(0, 16, D3DCOLOR, COLOR, 0),
    E(0, 20, FLOAT2, TEXCOORD, 0), E(1, 0, FLOAT3, POSITION, 0), E(1, 12, FLOAT3, NORMAL, 0),
    E(1, 24, FLOAT3, TANGENT, 0), E(1, 36, FLOAT3, TANGENT, 1), E(1, 48, FLOAT3, TANGENT, 2),
    E(2, 0, FLOAT3, POSITION, 1), E(2, 12, FLOAT3, NORMAL, 1), E(2, 24, FLOAT3, TANGENT, 3),
    E(2, 36, FLOAT3, TANGENT, 4), E(2, 48, FLOAT3, TANGENT, 5), D3DDECL_END()
};
RETAIL_STATIC(0x53a520, const D3DVERTEXELEMENT9, s_decl14, [8]) = {   /* 0x53a520 */
    E(0, 0, FLOAT3, POSITION, 0), E(0, 12, FLOAT3, NORMAL, 0), E(0, 24, D3DCOLOR, COLOR, 0),
    E(0, 28, D3DCOLOR, COLOR, 1), E(0, 32, FLOAT2, TEXCOORD, 0), E(1, 0, FLOAT1, BLENDWEIGHT, 0),
    E(1, 4, FLOAT1, BLENDWEIGHT, 1), D3DDECL_END()
};
#undef E

RETAIL_GLOBAL_PTRS(0x56a150, const D3DVERTEXELEMENT9 *const, rs_decl_elems, [RS_NDECL]) = {
    s_decl0, s_decl1, s_decl2, s_decl3, s_decl4, s_decl5, s_decl6, s_decl7,
    s_decl8, s_decl9, s_decl10, s_decl11, s_decl12, s_decl13, s_decl14,
};

rs_vsrc rs_vsrc_tab[RS_NSHADER] = {
    { NULL, NULL, 0 }, { NULL, "b__d", 0 }, { NULL, "b_ndt1", 5 }, { NULL, "b_dst1", 1 },
    { NULL, "b_dst1_cover", 1 }, { NULL, "b_dst1_cover_l1", 1 }, { NULL, "b_dst1_cover_l2", 1 },
    { NULL, "b_dst1_cover_l3", 1 }, { NULL, "b_dst1_cover_l4", 1 }, { NULL, "b_dst1_l1", 1 },
    { NULL, "b_dst1_l2", 1 }, { NULL, "b_dst1_l3", 1 }, { NULL, "b_dst1_l4", 1 }, { NULL, "b_dst1_s1", 1 },
    { NULL, "b_dst1_s2", 1 }, { NULL, "b_dst1_s3", 1 }, { NULL, "b_dst1_s4", 1 }, { NULL, "b_dt1", 3 },
    { NULL, "b_dt1_l1", 3 }, { NULL, "b_dt1_l2", 3 }, { NULL, "b_dt1_l3", 3 }, { NULL, "b_dt1_l4", 3 },
    { NULL, "b_dt1_s1", 3 }, { NULL, "b_dt1_s2", 3 }, { NULL, "b_dt1_s3", 3 }, { NULL, "b_dt1_s4", 3 },
    { NULL, "b_ndst1", 4 }, { NULL, "b_ndst1_cover", 4 }, { NULL, "b_ndst1_cover_l1", 4 },
    { NULL, "b_ndst1_cover_l2", 4 }, { NULL, "b_ndst1_cover_l3", 4 }, { NULL, "b_ndst1_cover_l4", 4 },
    { NULL, "b_ndst1_l1", 4 }, { NULL, "b_ndst1_l2", 4 }, { NULL, "b_ndst1_l3", 4 },
    { NULL, "b_ndst1_l4", 4 }, { NULL, "b_ndst1_s1", 4 }, { NULL, "b_ndst1_s2", 4 },
    { NULL, "b_ndst1_s3", 4 }, { NULL, "b_ndst1_s4", 4 }, { NULL, "b_ndst1_sphere", 4 },
    { NULL, "b_ndst1_sphere_l1", 4 }, { NULL, "b_ndst1_sphere_l2", 4 }, { NULL, "b_ndst1_sphere_l3", 4 },
    { NULL, "b_ndst1_sphere_l4", 4 }, { NULL, "b_ndst1_water", 4 }, { NULL, "b_ndst1_water_l1", 4 },
    { NULL, "b_ndst1_water_l2", 4 }, { NULL, "b_ndst1_water_l3", 4 }, { NULL, "b_ndst1_water_l4", 4 },
    { NULL, "b_ndst1_water_s1", 4 }, { NULL, "b_ndst1_water_s2", 4 }, { NULL, "b_ndst1_water_s3", 4 },
    { NULL, "b_ndst1_water_s4", 4 }, { NULL, "b_ndst1_water_sphere", 4 },
    { NULL, "b_ndst1_water_sphere_l1", 4 }, { NULL, "b_ndst1_water_sphere_l2", 4 },
    { NULL, "b_ndst1_water_sphere_l3", 4 }, { NULL, "b_ndst1_water_sphere_l4", 4 },
    { NULL, "b_ndst1_wind", 14 }, { NULL, "b_ndst1_wind_cover", 14 }, { NULL, "b_ndst1_wind_cover_l1", 14 },
    { NULL, "b_ndst1_wind_cover_l2", 14 }, { NULL, "b_ndst1_wind_cover_l3", 14 },
    { NULL, "b_ndst1_wind_cover_l4", 14 }, { NULL, "b_ndst1_wind_l1", 14 }, { NULL, "b_ndst1_wind_l2", 14 },
    { NULL, "b_ndst1_wind_l3", 14 }, { NULL, "b_ndst1_wind_l4", 14 }, { NULL, "b_ndst1_wind_s1", 14 },
    { NULL, "b_ndst1_wind_s2", 14 }, { NULL, "b_ndst1_wind_s3", 14 }, { NULL, "b_ndst1_wind_s4", 14 },
    { NULL, "b_ndt1", 5 }, { NULL, "b_ndt1_cover", 5 }, { NULL, "b_ndt1_cover_l1", 5 },
    { NULL, "b_ndt1_cover_l2", 5 }, { NULL, "b_ndt1_cover_l3", 5 }, { NULL, "b_ndt1_cover_l4", 5 },
    { NULL, "b_ndt1_l1", 5 }, { NULL, "b_ndt1_l2", 5 }, { NULL, "b_ndt1_l3", 5 }, { NULL, "b_ndt1_l4", 5 },
    { NULL, "b_ndt1_s1", 5 }, { NULL, "b_ndt1_s2", 5 }, { NULL, "b_ndt1_s3", 5 }, { NULL, "b_ndt1_s4", 5 },
    { NULL, "b_ndt1_sphere", 5 }, { NULL, "b_ndt1_sphere_l1", 5 }, { NULL, "b_ndt1_sphere_l2", 5 },
    { NULL, "b_ndt1_sphere_l3", 5 }, { NULL, "b_ndt1_sphere_l4", 5 }, { NULL, "b_ndt1_sphere_stealth", 5 },
    { NULL, "b_ndt1_sphere_stealth_l1", 5 }, { NULL, "b_ndt1_sphere_stealth_l2", 5 },
    { NULL, "b_ndt1_sphere_stealth_l3", 5 }, { NULL, "b_ndt1_sphere_stealth_l4", 5 },
    { NULL, "b_ndt1_stealth", 5 }, { NULL, "b_ndt1_stealth_l1", 5 }, { NULL, "b_ndt1_stealth_l2", 5 },
    { NULL, "b_ndt1_stealth_l3", 5 }, { NULL, "b_ndt1_stealth_l4", 5 }, { NULL, "s__base_1w", 6 },
    { NULL, "s__base_2w", 7 }, { NULL, "s__base_3w", 8 }, { NULL, "s__base_4w", 9 },
    { NULL, "s_base_1w", 6 }, { NULL, "s_base_2w", 7 }, { NULL, "s_base_3w", 8 }, { NULL, "s_base_4w", 9 },
    { NULL, "s_base_l1_1w", 6 }, { NULL, "s_base_l1_2w", 7 }, { NULL, "s_base_l1_3w", 8 },
    { NULL, "s_base_l1_4w", 9 }, { NULL, "s_base_l2_1w", 6 }, { NULL, "s_base_l2_2w", 7 },
    { NULL, "s_base_l2_3w", 8 }, { NULL, "s_base_l2_4w", 9 }, { NULL, "s_sphere_1w", 6 },
    { NULL, "s_sphere_2w", 7 }, { NULL, "s_sphere_3w", 8 }, { NULL, "s_sphere_4w", 9 },
    { NULL, "s_sphere_l1_1w", 6 }, { NULL, "s_sphere_l1_2w", 7 }, { NULL, "s_sphere_l1_3w", 8 },
    { NULL, "s_sphere_l1_4w", 9 }, { NULL, "s_sphere_l2_1w", 6 }, { NULL, "s_sphere_l2_2w", 7 },
    { NULL, "s_sphere_l2_3w", 8 }, { NULL, "s_sphere_l2_4w", 9 }, { NULL, "s_sphere_stealth_1w", 6 },
    { NULL, "s_sphere_stealth_2w", 7 }, { NULL, "s_sphere_stealth_3w", 8 },
    { NULL, "s_sphere_stealth_4w", 9 }, { NULL, "s_sphere_stealth_l1_1w", 6 },
    { NULL, "s_sphere_stealth_l1_2w", 7 }, { NULL, "s_sphere_stealth_l1_3w", 8 },
    { NULL, "s_sphere_stealth_l1_4w", 9 }, { NULL, "s_sphere_stealth_l2_1w", 6 },
    { NULL, "s_sphere_stealth_l2_2w", 7 }, { NULL, "s_sphere_stealth_l2_3w", 8 },
    { NULL, "s_sphere_stealth_l2_4w", 9 }, { NULL, "s_stealth_1w", 6 }, { NULL, "s_stealth_2w", 7 },
    { NULL, "s_stealth_3w", 8 }, { NULL, "s_stealth_4w", 9 }, { NULL, "s_stealth_l1_1w", 6 },
    { NULL, "s_stealth_l1_2w", 7 }, { NULL, "s_stealth_l1_3w", 8 }, { NULL, "s_stealth_l1_4w", 9 },
    { NULL, "s_stealth_l2_1w", 6 }, { NULL, "s_stealth_l2_2w", 7 }, { NULL, "s_stealth_l2_3w", 8 },
    { NULL, "s_stealth_l2_4w", 9 }, { NULL, "sb_base_1w", 6 }, { NULL, "sb_base_2w", 7 },
    { NULL, "sb_base_3w", 8 }, { NULL, "sb_base_4w", 9 }, { NULL, "sb_sphere_1w", 6 },
    { NULL, "sb_sphere_2w", 7 }, { NULL, "sb_sphere_3w", 8 }, { NULL, "sb_sphere_4w", 9 },
    { NULL, "st__base_1w", 10 }, { NULL, "st__base_2w", 11 }, { NULL, "st__base_3w", 12 },
    { NULL, "st__base_4w", 13 }, { NULL, "st_base_1w", 10 }, { NULL, "st_base_2w", 11 },
    { NULL, "st_base_3w", 12 }, { NULL, "st_base_4w", 13 }, { NULL, "st_base_l1_1w", 10 },
    { NULL, "st_base_l1_2w", 11 }, { NULL, "st_base_l1_3w", 12 }, { NULL, "st_base_l1_4w", 13 },
    { NULL, "st_base_l2_1w", 10 }, { NULL, "st_base_l2_2w", 11 }, { NULL, "st_base_l2_3w", 12 },
    { NULL, "st_base_l2_4w", 13 }, { NULL, "st_sphere_1w", 10 }, { NULL, "st_sphere_2w", 11 },
    { NULL, "st_sphere_3w", 12 }, { NULL, "st_sphere_4w", 13 }, { NULL, "st_sphere_l1_1w", 10 },
    { NULL, "st_sphere_l1_2w", 11 }, { NULL, "st_sphere_l1_3w", 12 }, { NULL, "st_sphere_l1_4w", 13 },
    { NULL, "st_sphere_l2_1w", 10 }, { NULL, "st_sphere_l2_2w", 11 }, { NULL, "st_sphere_l2_3w", 12 },
    { NULL, "st_sphere_l2_4w", 13 }, { NULL, "st_sphere_stealth_1w", 10 },
    { NULL, "st_sphere_stealth_2w", 11 }, { NULL, "st_sphere_stealth_3w", 12 },
    { NULL, "st_sphere_stealth_4w", 13 }, { NULL, "st_sphere_stealth_l1_1w", 10 },
    { NULL, "st_sphere_stealth_l1_2w", 11 }, { NULL, "st_sphere_stealth_l1_3w", 12 },
    { NULL, "st_sphere_stealth_l1_4w", 13 }, { NULL, "st_sphere_stealth_l2_1w", 10 },
    { NULL, "st_sphere_stealth_l2_2w", 11 }, { NULL, "st_sphere_stealth_l2_3w", 12 },
    { NULL, "st_sphere_stealth_l2_4w", 13 }, { NULL, "st_stealth_1w", 10 }, { NULL, "st_stealth_2w", 11 },
    { NULL, "st_stealth_3w", 12 }, { NULL, "st_stealth_4w", 13 }, { NULL, "st_stealth_l1_1w", 10 },
    { NULL, "st_stealth_l1_2w", 11 }, { NULL, "st_stealth_l1_3w", 12 }, { NULL, "st_stealth_l1_4w", 13 },
    { NULL, "st_stealth_l2_1w", 10 }, { NULL, "st_stealth_l2_2w", 11 }, { NULL, "st_stealth_l2_3w", 12 },
    { NULL, "st_stealth_l2_4w", 13 }, { NULL, "stb_base_1w", 10 }, { NULL, "stb_base_2w", 11 },
    { NULL, "stb_base_3w", 12 }, { NULL, "stb_base_4w", 13 }, { NULL, "stb_sphere_1w", 10 },
    { NULL, "stb_sphere_2w", 11 }, { NULL, "stb_sphere_3w", 12 }, { NULL, "stb_sphere_4w", 13 },
};
rs_vsrc *g_vsrc = rs_vsrc_tab;
const char *g_vs_prefix = "";

static _Noreturn void fail(int line, HRESULT hr, const char *what)
{
    char msg[300];
    rt_format(msg, sizeof msg, hr, what, 0);                           /* 0x4c3f70 */
    rt_throw(line, SRC_FILE, msg);
}

/* FUN_004ef700 / YSF_00529570 (after CreateDevice / Reset). Retail first fetches the exe's path
 * (GetModuleFileNameA + _strlwr) and never uses it. Each shader: open, new[] a block of the size
 * rounded down to whole dwords, read, CreateVertexShader, pair it with its declaration (AddRef'd)
 * — the pair is stored even when creation failed, then the error is thrown. Then the 96 vertex
 * shader constants are zeroed. Returns the last SetVertexShaderConstantF's result. */
HRESULT rs_load_shaders(void)
{
    for (uint32_t i = 0; i < RS_NDECL; i++) {
        HRESULT hr = IDirect3DDevice9_CreateVertexDeclaration(DEV, rs_decl_elems[i], &g_rs->decl[i]);
        if (hr < 0) fail(750, hr, NULL);
    }
    for (uint32_t k = 1; k < RS_NSHADER; k++) {
        rs_vsrc *r = &g_vsrc[k];
        if (!r->name) continue;
        char path[304];
        snprintf(path, sizeof path, "%sdata\\vs_dx9\\%s.vso", g_vs_prefix, r->name);
        nnk_file f = { NULL, 0 };
        HRESULT hr = nnk_open(&f, path);
        if (hr < 0) fail(774, hr, path);
        uint32_t size = f.e ? f.e->size : 0;
        r->code = g_sys.new_arr(4 * (size >> 2));
        /* retail reads `size` bytes into the rounded-down block: a .vso whose size is not a
         * multiple of 4 would overrun it; shader bytecode is whole dwords */
        nnk_read(&f, r->code, 4 * (size >> 2), NULL);
        hr = IDirect3DDevice9_CreateVertexShader(DEV, (const DWORD *)r->code, &g_rs->shader[k].vs);
        IDirect3DVertexDeclaration9 *d = g_rs->decl[r->decl];
        g_rs->shader[k].decl = d;
        IDirect3DVertexDeclaration9_AddRef(d);
        if (hr < 0) fail(789, hr, path);
    }
    static const float zero[4] = { 0, 0, 0, 0 };
    HRESULT hr = 0;
    for (uint32_t k = 0; k < 96; k++) hr = IDirect3DDevice9_SetVertexShaderConstantF(DEV, k, zero, 1);
    return hr;
}

/* FUN_004ef650 / YSF_005298a0 (before Reset / at release): every shader pair and bytecode block, the
 * declarations, the pixel shaders. Returns the last pixel shader's Release (0 if none). */
HRESULT rs_release_shaders(void)
{
    for (uint32_t k = 0; k < RS_NSHADER; k++) {
        rs_shader *s = &g_rs->shader[k];
        if (s->decl) { IDirect3DVertexDeclaration9_Release(s->decl); s->decl = NULL; }
        if (s->vs) { IDirect3DVertexShader9_Release(s->vs); s->vs = NULL; }
        if (g_vsrc[k].code) { g_sys.delete_arr(g_vsrc[k].code); g_vsrc[k].code = NULL; }
    }
    for (uint32_t i = 0; i < RS_NDECL; i++)
        if (g_rs->decl[i]) { IDirect3DVertexDeclaration9_Release(g_rs->decl[i]); g_rs->decl[i] = NULL; }
    HRESULT r = 0;
    for (uint32_t i = 0; i < 3; i++) {
        r = (HRESULT)(uintptr_t)g_rs->ps[i];
        if (g_rs->ps[i]) { r = (HRESULT)IDirect3DPixelShader9_Release(g_rs->ps[i]); g_rs->ps[i] = NULL; }
    }
    return r;
}
