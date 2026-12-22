/* ysf/sprite.c — see sprite.h. */
#include "ysf/sprite.h"
#include <string.h>
#include "gcache.h"
#include "gres.h"
#include "rgoxx.h"
#include "rsprite.h"
#include "rterror.h"
#include "rtext.h"

yspr_refs g_yspr;

/* YSF_0040af20: (x, z)'s direction by the table root, y 0; a zero vector gives zeros (a NaN goes on) */
void yspr_dir_flat(const float *v, float *out)
{
    out[1] = 0.0f;
    volatile float s = v[0] * v[0] + v[2] * v[2];
    if (s == 0.0f) {
        out[0] = 0.0f;
        out[2] = 0.0f;
        return;
    }
    s = sqrt_tab(s);
    s = 1.0f / s;
    const float x = s * v[0];
    out[0] = x;
    out[2] = s * v[2];
}

/* FUN_00424500 / YSF_0040afb0: the channels' text object gets its buffers, 384 × 90 in the channels' first font; a failure throws */
void yspr_text_init(void)
{
    const int32_t hr = rt_setup(g_rtext_channel, g_rs_channel_fonts[0], 0x180, 0x5a, *g_yspr.hires);
    if (hr < 0) {
        char msg[300];
        rt_format(msg, sizeof msg, hr, "Font buffer generation failed.", 0);
        rt_throw(114, ".\\yoshi\\cSprite.cpp", msg);
    }
}

/* FUN_00424af0 / YSF_0040b060: a set of the sprite textures into the table (0x5bdc98), the load yield off around it — 0 / 1 / 2 / 4: the
 * 58 records flagged for it, each at its index (2 and 4 keep the image: 2); 3: the 13 of the second table over 0..12. A failed load throws */
void yspr_load(uint32_t set)
{
    static const uint8_t col[5] = { 0, 1, 2, 0, 3 };
    static const int line[5] = { 143, 157, 171, 197, 185 };
    *g_yspr.yield = 0;
    if (set <= 4) {
        const yspr_def *d = set == 3 ? g_yspr.defs3 : g_yspr.defs;
        const int32_t n = set == 3 ? 13 : RS_NSPRITE_TEX;
        for (int32_t i = 0; i < n; i++) {
            if (set != 3 && !d[i].in_set[col[set]]) continue;
            g_rs_sprite_tex[i] = (IDirect3DBaseTexture9 *)rc_tex_load(d[i].path, d[i].fmt, 1, set == 2 || set == 4 ? 2 : 0, NULL, 1);
            if (!g_rs_sprite_tex[i]) {
                char msg[300];
                rt_format(msg, sizeof msg, (int32_t)0x80004005u, d[i].path, 0);
                rt_throw(line[set], ".\\yoshi\\cSprite.cpp", msg);
            }
        }
    }
    *g_yspr.yield = 1;
}

/* YSF_0040bf30: four 32-byte vertices appended to the ring; 1 when written */
uint8_t yspr_put4(d3dvbuf *b, const void *q, uint32_t *start)
{
    void *p = d3dvbuf_lock_ring(b, 4, start, b->pos * 32, 0x80);
    if (!p) return 0;
    memcpy(p, q, 0x80);
    d3dvbuf_unlock(b);
    return 1;
}
