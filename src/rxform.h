/* rxform.h — the vertex-shader constants the renderer uploads per draw: transforms (c4 projection,
 * c24 world-view-projection, c28 world-view, c36 world — all transposed), light terms in object
 * space (c19, c22), and the material shader choice by light count (cover map path: c3).
 * Shader index tables .rdata 0x538e14..0x538e78. docs/findings/renderer-state.md. */
#pragma once
#include <stdint.h>
#include <d3d9.h>

HRESULT rs_upload_world(const D3DMATRIX *world);     /* FUN_004d9e80 */
HRESULT rs_upload_lights(const D3DMATRIX *world);    /* FUN_004da020 */
HRESULT rs_upload_camera(void);                      /* FUN_0043bb30 */
HRESULT rs_upload_camera2(void);                     /* FUN_004a2990 */
uint32_t rs_material_shader(uint32_t id);            /* FUN_004dae80 */
