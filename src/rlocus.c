/* rlocus.c — GoLocusSword's draw. See rlocus.h. x87: retail's operand order; long double where retail keeps a value
 * on the x87 stack (the in-game 24-bit precision control rounds each operation alike), f32() where it stores a
 * float (fstp dword) and reloads it. Flag tests: the C form named per site keeps retail's unordered branch. */
#include <math.h>
#include <string.h>
#include "rlocus.h"
#include "rstate.h"
#include "rxform.h"
#include "rdevice.h"
#include "d3dbuf.h"

static ritem52 s_items52[ITEMS52_N];     /* 0x57ca08..0x57cba8 (loaded by 0x42fe00) */
ritem52 *g_items52 = s_items52;
static int32_t s_map_z;
int32_t *g_map_z = &s_map_z;

#define DEV (g_rd->dev)

/* fstp dword (+ fld dword): rounded to float through memory */
static inline float f32(long double x) { volatile float v = (float)x; return v; }

/* (b − a) × f + a, stored and reloaded: fld b; fld a; fld st; fsubp st(2), st; fld f; fmulp st(2), st;
 * faddp st(1), st; fstp dword; fld dword */
static inline float lerp(float a, float b, float f) { return f32(((long double)b - a) * f + a); }

/* key frame k (32-bit wrapping products, as retail's imul + add) */
static const rlocus_frame *frame_at(const ritem52 *it, int32_t k)
{
    return (const rlocus_frame *)((uintptr_t)it->frames + (uintptr_t)(intptr_t)(int32_t)((uint32_t)k * it->stride));
}

/* retail's inline stage-0 texture compare-then-set (0x4badb7) */
static void set_tex0(IDirect3DBaseTexture9 *t)
{
    if (g_rs->tex[0] == (uint32_t)(uintptr_t)t) return;
    g_rs->tex[0] = (uint32_t)(uintptr_t)t;
    IDirect3DDevice9_SetTexture(DEV, 0, t);
}

/* FUN_004ba860 / YSF_005074c0 (thiscall, ret 0x14): an effect's strip at key frame position `frame` — nothing when it has no key
 * frames (0x4ba86a: unsigned); k = (int)floor(frame) (stored float, __ftol2_sse), f = frame − k (fisub, stored);
 * f == 0 (0x4ba8bf: test ah, 44h; jp — not equal or unordered blends) copies frame k's positions and alpha × `alpha`,
 * else blends frame k toward k + 1 by f. A new alpha (0x4bacfa: test ah, 44h; jnp — only equal keeps the colours)
 * becomes every vertex's colour (the texture-factor form of rs_alpha_factor) and `last`; vertices with v == 0
 * (0x4bad6a: test ah, 44h; jp — not equal or unordered skips) scaled x, z by `scale` and y by (1 + scale) × 0.5.
 * Render mode `mode`, `tex` on stage 0, shader pair 3 + VB 2, n vertices, one strip of ntri primitives */
void locus_trail(ritem52 *it, float frame, IDirect3DBaseTexture9 *tex, float alpha, float scale, uint32_t mode)
{
    if (it->nframes == 0) return;                                    /* 0x4ba866: cmp; jbe */
    const float fl = floor(frame);                                   /* 0x4ba87d; fstp var_14 */
    const int32_t k = (int32_t)fl;                                   /* 0x4ba88d __ftol2_sse */
    const float f = f32((long double)frame - k);                     /* 0x4ba8a2 fisub; fstp arg_0 */
    const rlocus_frame *f0 = frame_at(it, k);                        /* edx */
    float a;                                                         /* arg_8 */
    if (f == 0.0f) {                                                 /* 0x4ba8b9 fucom: equal */
        const int32_t n = (int32_t)it->n;                            /* 0x4ba8c8 */
        a = f32((long double)f0->alpha * alpha);                     /* 0x4ba8cd..0x4ba8dd */
        /* 0x4ba8e7..0x4ba9c8: four vertices a pass while n >= 4 (signed), then the rest; fld / fstp dword copies */
        for (int32_t i = 0; i < n; i++) {
            it->verts[i].x = f0->pos[i][0];
            it->verts[i].y = f0->pos[i][1];
            it->verts[i].z = f0->pos[i][2];
        }
    } else {
        const rlocus_frame *f1 = frame_at(it, (int32_t)((uint32_t)k + 1));   /* 0x4ba9d2 lea eax, [ecx+1]; imul */
        const float la = lerp(f0->alpha, f1->alpha, f);              /* 0x4ba9cf..0x4ba9fe */
        const int32_t n = (int32_t)it->n;                            /* 0x4ba9ea */
        a = f32((long double)la * alpha);                            /* 0x4baa06..0x4baa16 */
        /* 0x4baa20..0x4bace1: four vertices a pass while n >= 4 (signed), then the rest */
        for (int32_t i = 0; i < n; i++) {
            it->verts[i].x = lerp(f0->pos[i][0], f1->pos[i][0], f);
            it->verts[i].y = lerp(f0->pos[i][1], f1->pos[i][1], f);
            it->verts[i].z = lerp(f0->pos[i][2], f1->pos[i][2], f);
        }
    }
    if (a != it->last) {                                             /* 0x4bacf2 fucomp; 0x4bacfa jnp: equal skips */
        const int32_t n = (int32_t)it->n;                            /* 0x4bacff */
        it->last = a;                                                /* 0x4bad04 fst */
        const uint32_t col = rs_alpha_factor(a);                     /* 0x4bad07..0x4bad1d: a + 1 (fld1), stored */
        for (int32_t i = 0; i < n; i++) it->verts[i].d0 = col;       /* 0x4bad22 test; jle (signed) */
    }
    const float h = f32(((long double)1.0 + scale) * 0.5);           /* 0x4bad3b..0x4bad4d: dbl_52DAB8 */
    for (uint32_t i = 0; i < it->n; i++) {                           /* 0x4bad51 jbe / 0x4bad9a jb (unsigned) */
        rvert28 *v = &it->verts[i];
        if (0.0f == v->v) {                                          /* 0x4bad61 fcomp: equal */
            v->x = v->x * scale;
            v->y = v->y * h;
            v->z = v->z * scale;
        }
    }
    if (g_rs->mode != mode) rs_select(mode);                         /* 0x4bada6 */
    set_tex0(tex);
    d3dvbuf *vb = rs_bind_vb_quads_vs3();                            /* 0x4baddc */
    const rvert28 *src = it->verts;
    const uint32_t n = it->n;
    uint32_t start;
    void *p = d3dvbuf_lock_ring(vb, n, &start, 28 * vb->pos, 28 * n);
    if (!p) return;                                                  /* 0x4bae17 */
    memcpy(p, src, 28 * n);
    d3dvbuf_unlock(vb);
    IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, it->ntri);
}

/* FUN_0048de70 / YSF_004b3b00: the draw record's callback — the object's world matrix, then its effect's trail (0x4ba860) at its
 * key frame position with its texture, alpha (× 0.72 when g_map_z == 1: dbl_533498) and scale, render mode 0x246C1 */
void locus_draw(drawrec *r, rlocus *o)
{
    (void)r;
    rs_upload_world(&o->world);
    float a = o->alpha;                                              /* 0x48de7e; fstp arg_4 */
    if (*g_map_z == 1) a = f32((long double)a * 0.7200000286102295);   /* 0x48de8b */
    locus_trail(&g_items52[o->item], o->frame, o->tex, a, o->scale, 0x246C1u);
}
