/* gpopup.c — GoPopup creation. See gpopup.h. x87: each retail `fstp dword` forced (xf32); the vertex copies retail moves
 * through fld / fstp are plain float copies here (finite coordinates and texture coordinates from rf_build). Blocks from
 * g_sys.new_arr / delete_arr (rhost: retail's CRT new[] / delete[]). */
#include "gpopup.h"
#include <string.h>
#include "geffect.h"
#include "ini.h"
#include "rstate.h"
#include "sysapi.h"

/* the port's own GoPopup vtable (rhost binds retail's): slot 0 0x426bf0 returns +0x10; the deleting destructor 0x4901c0
 * PORT-DEBT(popup-vtable, stub, 0x490120): frees the slot only (the destructor 0x490120's delete[] of the vertices not run);
 * the update 0x490800 (rfx.c) */
static uint8_t vt_get10(gobj *o) { return ((const uint8_t *)o)[0x10]; }
static gobj *vt_del_popup(gobj *o, int32_t f) { if (f & 1) pool_free(&g_gobj.pool[GP_POPUP], o); return o; }
static void vt_up_popup(gobj *o) { popup_update((rpopup *)o); }
static const gobj_vt s_vt_popup = { vt_get10, vt_del_popup, vt_up_popup };
static uint32_t s_seq;
static rbmfont s_font;                    /* (the port's own build loads no bitmap font yet: rf_build's glyphs all zero) */
gpopup_refs g_gpopup = { &s_seq, &s_vt_popup, &s_font };

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

#define K002 0x1.47ae14p-6                /* .rdata 0x52ff80 (double)0.02f */

/* FUN_00490520: GoPopup's constructor — GoBase class 15, id (++0x5a1d34 & 0xFFFFFF) | 0x0F000000; its vtable; +0x160..+0x29B
 * zero */
void *popup_new(void *o)
{
    const uint32_t n = ++*g_gpopup.seq;
    gobase_init(o, 15, (n & 0xffffffu) | 0xf000000u);
    ((gobj *)o)->vt = g_gpopup.vt;
    memset((uint8_t *)o + 0x160, 0, 0x13c);
    return o;
}

/* a new[] of n × size bytes as retail's multiply sizes it (mul; seto; neg; or: 0xFFFFFFFF on overflow) */
static void *new_n(uint32_t n, uint32_t size)
{
    const uint64_t m = (uint64_t)n * size;
    return g_sys.new_arr((m >> 32) ? 0xffffffffu : (uint32_t)m);
}

/* FUN_004901f0 (thiscall): the popup's owner (+0x160, followed 0.75 above) and colour (low 24 bits); its text (at most 31
 * bytes, 0x4c34c0) laid out by the bitmap font from (0, 0) in rgb at scale 1 (0x42dae0, 24-byte vertices into a new[] of
 * 6 × 24 bytes a byte — strlen × 6 wraps unchecked, the × 24 saturates); n its triangles. With any: the vertices' new[]
 * (+0x298, 3n of 24 bytes), the text's size halved, k = scale × 0.02 (each a float); each glyph's corners 0 and 4 centred and
 * scaled — x (x − w/2)·k, y (−y − h/2)·k, written back — its two rows' heights to +0x198, and its six vertices x, z 0, u, v
 * (y and colour left: the draw writes them, quirk: the new[]'s bytes until then). The layout's block deleted */
void popup_set(void *o, int32_t owner, const char *s, uint32_t rgb, float scale)
{
    rpopup *w = o;
    w->owner = (const struct gobj *)(uintptr_t)(uint32_t)owner;
    w->rgb = rgb & 0xffffffu;
    char *txt = (char *)w->unk_174;                                   /* +0x174 [0x20] the text */
    ini_strncpy_mb(txt, s, 0x20);
    const uint32_t len = (uint32_t)strlen(txt);
    rbmvert *const lay = new_n(len * 6u, 0x18);
    float size[2];
    w->n = rf_build(0x142, lay, txt, 0.0f, 0.0f, rgb, g_gpopup.font, size, 0, 1.0f, 0, 0);
    if (w->n) {
        rvert24 *const out = new_n(w->n * 3u, 0x18);
        const uint32_t pairs = w->n >> 1;
        w->verts = out;
        size[0] = xf32((long double)size[0] * 0.5L);                  /* qword 0x52dab8 */
        size[1] = xf32(0.5L * size[1]);
        const float k = xf32((long double)scale * K002);
        for (uint32_t i = 0; i < pairs; i++) {
            rbmvert *g = lay + 6u * i;
            rvert24 *v = out + 6u * i;
            g[0].x = xf32(((long double)g[0].x - size[0]) * k);
            g[0].y = xf32((-(long double)g[0].y - size[1]) * k);       /* fchs; fsub; fmul */
            g[4].x = xf32(((long double)g[4].x - size[0]) * k);
            g[4].y = xf32((-(long double)g[4].y - size[1]) * k);
            w->y[i][0] = g[0].y;
            w->y[i][1] = g[4].y;
            v[5].x = g[0].x; v[2].x = v[5].x; v[0].x = v[2].x;
            v[4].x = g[4].x; v[3].x = v[4].x; v[1].x = v[3].x;
            v[5].z = v[4].z = v[3].z = v[2].z = v[1].z = v[0].z = 0.0f;
            v[5].u = g[0].u; v[2].u = v[5].u; v[0].u = v[2].u;
            v[3].v = g[0].v; v[1].v = v[3].v; v[0].v = v[1].v;
            v[4].u = g[4].u; v[3].u = v[4].u; v[1].u = v[3].u;
            v[5].v = g[4].v; v[4].v = v[5].v; v[2].v = v[4].v;
        }
    }
    if (lay) g_sys.delete_arr(lay);
}
