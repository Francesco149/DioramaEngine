/* rxform.h — the vertex-shader constants the renderer uploads per draw: transforms (c4 projection,
 * c24 world-view-projection, c28 world-view, c36 world — all transposed), light terms in object
 * space (c19, c22), and the material shader choice by light count (cover map path: c3).
 * Shader index tables .rdata 0x538e14..0x538e78. docs/findings/renderer-state.md. */
#pragma once
#include <stdint.h>
#include <d3d9.h>

HRESULT rs_upload_world(const D3DMATRIX *world);     /* FUN_004d9e80 */
HRESULT rs_upload_lights(const D3DMATRIX *world);    /* FUN_004da020 */
HRESULT rs_upload_light_world(void);                 /* FUN_004da0c0 */
HRESULT rs_upload_camera(void);                      /* FUN_0043bb30 */
HRESULT rs_upload_camera2(void);                     /* FUN_004a2990 */
uint32_t rs_material_shader(uint32_t id);            /* FUN_004dae80 */
HRESULT rs_upload_glow(float s);                     /* FUN_004d8fc0: c23 */

/* c23's staging (retail .data 0x569918): a model's glow colour; written by rs_upload_glow and, with
 * one value in all four, by some draw callbacks before they upload it themselves */
extern float *g_glow;

/* the vertex shader by the scene's light count from one of the 29 five-entry tables at .rdata
 * 0x538e14..0x539058 (RS_VST(va): the table at retail address va) */
#define RS_VS_N 145
#define RS_VST(va) ((int)(((va) - 0x538e14u) / 4))
enum { RS_VS_COVER = RS_VST(0x538e14), RS_VS_L = RS_VST(0x538e28), RS_VS_S = RS_VST(0x538e3c),
       RS_VS_DT_L = RS_VST(0x538e50), RS_VS_DT_S = RS_VST(0x538e64) };
extern const uint8_t rs_vs_by_lights[RS_VS_N];
uint32_t rs_vs_for(int table);
