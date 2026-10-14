/* rshader.h — the renderer's vertex shaders (retail `.\lowlv\d3d\d3d_shader.cpp`): 15 vertex
 * declarations and 221 named vertex shaders (`data\vs_dx9\NAME.vso` in the archive), created
 * after CreateDevice / Reset into the state shadow (rstate.h decl[] / shader[]) and released
 * before. The source table keeps each shader's bytecode block (retail `new[]`, via g_sys).
 * docs/findings/renderer-state.md. */
#pragma once
#include <stdint.h>
#include <d3d9.h>

#define RS_NDECL 15
#define RS_NSHADER 222                    /* record 0 is empty */

typedef struct rs_vsrc {                  /* retail 0x56a190, 12-byte records */
    uint32_t *code;                       /* bytecode block (new[]) while loaded */
    const char *name;                     /* NULL: no shader */
    uint32_t decl;                        /* declaration index */
} rs_vsrc;

extern rs_vsrc rs_vsrc_tab[RS_NSHADER];   /* the port's own table (retail's initial contents) */
extern const D3DVERTEXELEMENT9 *const rs_decl_elems[RS_NDECL];   /* retail 0x56a150 */
extern rs_vsrc *g_vsrc;                   /* the live table: rs_vsrc_tab, or retail's under rhost */
extern const char *g_vs_prefix;           /* 0x5da520 path prefix (never written in retail: "") */

HRESULT rs_load_shaders(void);            /* FUN_004ef700 */
HRESULT rs_release_shaders(void);         /* FUN_004ef650 */
