/* ractor.c — actor draw callbacks. See ractor.h. */
#include "ractor.h"
#include "rstate.h"
#include "rxform.h"
#include "rdevice.h"

#define DEV (g_rd->dev)

/* FUN_0046f900: the first boss's two models (tree flags 0x100, 0x300 with DP3Bump) at its alpha, with c23 = its
 * glow (0x4d8fc0) and / or a flat glow while those are non-zero (NaN counts), both reset to zero afterwards */
void boss1_draw(drawrec *r, rboss1 *b)
{
    (void)r;
    uint8_t glow = 0;
    if (!(0.0 == b->glow)) {
        glow = 1;
        rs_upload_glow(b->glow);
    }
    if (0.0 != b->glow_flat) {
        g_glow[0] = b->glow_flat;
        g_glow[1] = b->glow_flat;
        g_glow[2] = b->glow_flat;
        g_glow[3] = b->glow_flat;
        IDirect3DDevice9_SetVertexShaderConstantF(DEV, 23, g_glow, 1);
    }
    const uint32_t flags = *g_dp3bump ? 0x300 : 0x100;
    b->ctx[0]->alpha = b->alpha;
    rs_draw_tree_morphed(b->ctx[0], flags, NULL);
    b->ctx[1]->alpha = b->alpha;
    rs_draw_tree_morphed(b->ctx[1], flags, NULL);
    if (0.0 != b->glow_flat) rs_upload_glow(0.0f);
    if (glow) rs_upload_glow(0.0f);
}
