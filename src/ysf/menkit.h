/* ysf/menkit.h — what the updates of the camp menu (menstep.c) and of the shop (shpstep.c) are made of: a page's channels by offset, moved, faded,
 * hit by the mouse, and the choice under it. */
#pragma once
#include "menstep.h"
#include <string.h>
#include "../crt.h"
#include "../gcache.h"
#include "../gsound.h"
#include "../rterror.h"
#include "../strutil.h"

#define G g_ym
#define S g_yms
#define I32(p, off) (*(int32_t *)(void *)((uint8_t *)(p) + (off)))
#define WHITE 0xffffffffu
#define GREY 0x808080u
enum { CH = 0xac };

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline void rect(void *p, uint32_t off, float x, float y, float w, float h) { rs_channel_rect(ym_ch(p, off), x, y, w, h, 2, 0); }
static inline void rect_as(void *p, uint32_t off, const rchannel *s) { rect(p, off, s->x, s->y, s->w, s->h); }
static inline void fade(void *p, uint32_t off, uint32_t a, uint32_t b, float v) { rs_channel_fade(ym_ch(p, off), a, b, v); }
static inline void fades(void *p, uint32_t off, int n, uint32_t a, uint32_t b, float v) { for (int i = 0; i < n; i++) fade(p, off + CH * (uint32_t)i, a, b, v); }
static inline void colors(void *p, uint32_t off, int n, uint32_t a) { for (int i = 0; i < n; i++) rs_channel_colors(ym_ch(p, off + CH * (uint32_t)i), a, 0); }
static inline void blink(void *p, uint32_t off, int on) { rs_channel_blink(ym_ch(p, off), (uint8_t)on, 8); }
static inline void uv(void *p, uint32_t off, float u0, float v0, float u1, float v1) { rs_channel_uv(ym_ch(p, off), u0, v0, u1, v1); }
static inline int step(void *p, uint32_t off, int n)
{
    int moved = 0;
    for (int i = 0; i < n; i++) moved |= rs_channel_step(ym_ch(p, off + CH * (uint32_t)i)) != 0;
    return moved;
}
static inline void glide(void *p, uint32_t off, float x, float y, float v)
{
    rchannel *c = ym_ch(p, off);
    c->x0 = x;
    c->y0 = y;
    memcpy(c->unk_20, &v, 4);                              /* +0x20 the glide's speed */
}
static inline int hit(void *p, uint32_t off, const ginput *in) { return rs_channel_hit(ym_ch(p, off), in->cur_x - 16, in->cur_y - 16); }
/* the first of n channels under the mouse, when it moved; else `sel` */
static inline int32_t under(void *p, uint32_t off, int n, const ginput *in, int32_t sel)
{
    if (*g_ml.moved)
        for (int32_t i = 0; i < n; i++)
            if (hit(p, off + CH * (uint32_t)i, in)) return i;
    return sel;
}
static inline int picked(void *p, uint32_t off, int32_t sel, const ginput *in)
{
    return (in->pressed & 0x2000) || ((in->pressed & 0x10000) && hit(p, off + CH * (uint32_t)sel, in));
}
static inline void play(int32_t id) { gs_play(id, 0x400); }

static inline IDirect3DBaseTexture9 *tex_load_in(const char *path, int32_t fmt, int32_t keep, int line, const char *file)
{
    IDirect3DBaseTexture9 *t = (IDirect3DBaseTexture9 *)rc_tex_load(path, fmt, 1, keep, NULL, 1);
    if (!t) {
        char msg[300];
        rt_format(msg, sizeof msg, (int32_t)0x80004005u, path, 0);
        rt_throw(line, file, msg);
    }
    return t;
}
