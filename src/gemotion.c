/* gemotion.c — GoEmotion's update. See gemotion.h. x87: long double where retail keeps a value on the x87 stack (the
 * in-game 24-bit precision control rounds each operation alike), f32() where it stores a float (fstp dword); retail's
 * constants are doubles of exact values. */
#include <string.h>
#include <d3dx9math.h>
#include "gemotion.h"
#include "crt.h"
#include "drawlist.h"
#include "rflush.h"
#include "rfx.h"
#include "rscene.h"
#include "rview.h"
#include "retail_data.h"

/* fstp dword (+ fld dword): rounded to float through memory */
static inline float f32(long double x) { volatile float v = (float)x; return v; }
/* fstp dword; mov reg, dword: the stored float's bits */
static inline uint32_t f32_bits(long double x)
{
    volatile union { float f; uint32_t u; } v;
    v.f = (float)x;
    return v.u;
}

RETAIL_GLOBAL(0x533308, const emotion_cell, emotion_anim, [EMOTION_KINDS][12]) = {
    { { 2, 10 }, { 3, 5 }, { 4, 5 }, { 5, -1 } },
    { { 0, 12 }, { 1, 12 }, { 0, 12 }, { 1, 12 }, { 0, 12 }, { 1, 12 }, { 0, 12 }, { 1, 12 }, { 0, -1 } },
    { { 8, 10 }, { 9, 10 }, { 8, 10 }, { 9, 10 }, { 8, 10 }, { 9, 10 }, { 8, 10 }, { 9, 10 }, { 8, -1 } },
    { { 10, 5 }, { 11, 5 }, { 12, 5 }, { 13, 10 }, { 10, 5 }, { 11, 5 }, { 12, 5 }, { 13, 10 }, { 10, 5 }, { 11, 5 },
      { 12, 5 }, { 13, -1 } },
};
RETAIL_GLOBAL(0x5332c4, const int32_t, emotion_life, [EMOTION_KINDS]) = { 60, 60, 50, 60 };
RETAIL_GLOBAL(0x5332f0, const float, emotion_x, [EMOTION_KINDS]) = { 0.375f, 0.375f, 0.0f, 0.0f };

#ifdef DE_GAME_YSF
gemotion_refs g_gemotion;
#else
static uint8_t s_paused, s_whole, s_follow;
gemotion_refs g_gemotion = { &s_paused, &s_whole, &s_follow };
#endif

static void emotion_dies(gemotion *e)
{
    gobj *o = (gobj *)e;
    o->state |= 2;
    o->flags &= ~0x80u;
}

/* FUN_0048d800 / YSF_004b2810: unfrozen: on its owner (height + 0.75 above); a whole sub-step ages it — the kind's cells walked by
 * their durations (signed; a −1 duration ends the walk on its cell), the cell's uv (column c & 7 of 1/8, row c / 8 of
 * 1/2), the quad's x (the kind's offset ± 0.375) and top y (0.75); alpha age / 15 below 15 (unsigned), 1 until the
 * kind's life, then (25 − (age − life)) / 25, dead at life + 25 (returning before the draw). Drawing: the alpha into the
 * colours (the float bits of alpha + 1), world = the view's yaw rotation × the translation to its position, a type-2
 * record on layer 13 (the sequence's key, 10000 × its squared distance to the eye, mode 0x41, emotion.dds) */
void emotion_update(gemotion *e)
{
    const gemotion_refs *g = &g_gemotion;
    gobj *o = (gobj *)e;
    float *pos = o->pos;                                               /* +0x50: world row 3 */
    if (!*g->paused) {
        if (e->owner) {
            const long double h = (long double)e->height + 0.75;       /* .rdata 0x52f928 (before the copy) */
            memcpy(pos, e->owner->pos, 12);                            /* dword moves */
            pos[1] = f32(h + pos[1]);
        }
        if (*g->whole) {
            /* PORT-DEBT(emotion-kind-range, simplified, 0x48d859): a kind past 3 makes retail read the .rdata after its tables;
             * the port uses kind 0's */
            const uint32_t k = e->kind < EMOTION_KINDS ? e->kind : 0;
            const uint32_t age = ++e->age;
            const emotion_cell *a = emotion_anim[k];
            int32_t rem = (int32_t)age;
            uint32_t i = 0;
            if (rem >= a[0].dur) {                                     /* 0x48d874: jl */
                while (a[i].dur != -1) {                               /* 0x48d892 */
                    rem = (int32_t)((uint32_t)rem - (uint32_t)a[i].dur);
                    i++;
                    if (rem < a[i].dur) break;                         /* 0x48d8ac: jge */
                }
            }
            const int32_t c = a[i].cell;
            const float cu = f32((long double)(c & 7) * 32.0);        /* .rdata 0x52d030 */
            const float u0 = f32((long double)cu * 0x1p-8);            /* 0x52d060 */
            const float cv = f32(32.0L * (c / 8));                     /* fimul (cdq; and 7; add; sar 3) */
            const float v0 = f32((long double)cv * 0x1p-6);            /* 0x533300 */
            const float u1 = f32((long double)u0 + 0.125);             /* 0x52ce60 */
            const float v1 = f32((long double)v0 + 0.5);               /* 0x52dab8 */
            e->v[0].u = u0;
            e->v[1].u = u0;
            e->v[0].v = v0;
            e->v[1].v = v1;
            e->v[2].u = u1;
            e->v[3].u = u1;
            e->v[2].v = v0;
            e->v[3].v = v1;
            const float x0 = f32((long double)emotion_x[k] - 0.375);  /* 0x5332e8 */
            e->v[1].x = x0;
            e->v[0].x = x0;
            const float x1 = f32(0.375L + emotion_x[k]);
            e->v[3].x = x1;
            e->v[2].x = x1;
            e->v[2].y = 0.75f;                                         /* .rdata 0x52dd54 */
            e->v[0].y = 0.75f;
            if (age < 15u) e->alpha = f32((long double)age / 15.0);   /* 0x48d9bb: jae; 0x52bf50 */
            else {
                const int32_t t = (int32_t)(age - (uint32_t)emotion_life[k]);
                if (t <= 0) e->alpha = 1.0f;                           /* 0x48db06: jg; fld1 */
                else if (t >= 25) {                                    /* 0x48db12: jge */
                    emotion_dies(e);
                    return;
                } else e->alpha = f32((long double)(25 - t) / 25.0);   /* 0x52dd18 */
            }
        }
    }
    if (!*g->follow) return;
    const uint32_t bits = f32_bits((long double)e->alpha + 1.0);      /* .rdata 0x52c080 */
    const uint32_t color = (bits << 9) | (0u - (bits >> 30)) | 0xffffffu;
    e->v[0].d0 = color;
    e->v[1].d0 = color;
    e->v[2].d0 = color;
    e->v[3].d0 = color;
    D3DXMATRIX t;
    D3DXMatrixTranslation(&t, pos[0], pos[1], pos[2]);
    D3DXMatrixMultiply((D3DXMATRIX *)&e->world, (const D3DXMATRIX *)&g_view->yaw_rot, &t);   /* rewrites pos (row 3) */
    const float dx = f32((long double)g_view->eye[0] - pos[0]);
    const float dy = f32((long double)g_view->eye[1] - pos[1]);
    const float dz = f32((long double)g_view->eye[2] - pos[2]);
    drawrec_quad *r = draw_alloc(13, 2, 28);
    if (!r) return;
    r->h.key0 = (int32_t)(g_rspecial->seq++ & 0xffffffu);
    r->h.key1 = crt_ftol(((long double)dy * dy + (long double)dx * dx + (long double)dz * dz) * 10000.0);   /* .rdata 0x531250 */
    r->mode = 0x41;
    r->world = &e->world;
    r->tex = (uint32_t)(uintptr_t)g_imgtex[IMGTEX_EMOTION];
    r->verts = e->v;
}
