/* rmesh.c — the model draw path. See rmesh.h. */
#include "rmesh.h"
#include "rstate.h"

/* FUN_004e3e10: after a mesh: zero c2 if a material colour went there, forget `morph`. Returns
 * SetVertexShaderConstantF's result; without the reset retail returns EAX as it came (callers
 * ignore it) — here 0. */
HRESULT rs_mesh_end(rmesh_ctx *m)
{
    HRESULT hr = 0;
    if (m->c2_set) {
        static const float zero[4] = { 0, 0, 0, 0 };
        m->c2_set = 0;
        hr = IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, 2, zero, 1);
    }
    m->morph = NULL;
    return hr;
}
