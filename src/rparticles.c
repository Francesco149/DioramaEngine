/* rparticles.c — the ground ripples' draw callback. See rparticles.h. x87: retail's operand order and association
 * per vertex value (each FSUB / FMUL / FADD rounds under the in-game control word alike, in registers as retail
 * keeps them); f32() where retail stores a float (fstp dword) and reloads it into arithmetic. */
#include <string.h>
#include "rparticles.h"
#include "rfx.h"
#include "rstate.h"
#include "rxform.h"
#include "rdevice.h"
#include "d3dbuf.h"
#include "gupdate.h"
#include "pacer.h"
#include "rflush.h"

#define DEV (g_rd->dev)
#ifdef DE_GAME_YSF
#define IMGTEX_RIPPLE 30
#else
#define IMGTEX_RIPPLE 29        /* data\image\ripple.dds: retail reads the slot as .data 0x5780d4 */
#endif

/* fstp dword (+ fld dword): rounded to float through memory */
static inline float f32(long double x) { volatile float v = (float)x; return v; }

static uint32_t fbits(float f)
{
    uint32_t b;
    memcpy(&b, &f, 4);
    return b;
}

/* retail's inline stage-0 texture compare-then-set */
static void set_tex0(IDirect3DBaseTexture9 *t)
{
    if (g_rs->tex[0] == (uint32_t)(uintptr_t)t) return;
    g_rs->tex[0] = (uint32_t)(uintptr_t)t;
    IDirect3DDevice9_SetTexture(DEV, 0, t);
}

/* Retail's 0x6000-byte stack buffer (__alloca_probe 0x602c). No bound in the loop: n <= the pool's cap 256 (0x43b9e0
 * refuses at n >= cap; cap is written only by 0x4347d0), 256 × 4 vertices × 24 bytes = 0x6000 exactly. */
static rvert24 s_verts[0x6000 / sizeof(rvert24)];

/* FUN_0043bd80 / YSF_00420680: every live ripple (the list base read once, the count each pass: 0x43c107) as a flat quad at its
 * height: half extent h = (age × 0.02f + 0.5) × size, vertex alpha 0xff below age 35 else (int64)((50 − age) × 17)
 * (fistp under chop), scaled by its alpha word / 256 unless 0x100, RGB white; axis-aligned (x ∓ h, z ∓ h; uv in the
 * texture's top half) or, with the byte at +0x1e, turned by its dir vector (the bottom half). Then the camera
 * constants (0x43bb30), render mode 0x46C1, shader pair 17 + VB 1, image texture 29 (ripple.dds), 4n vertices
 * through the ring and IB 2, one indexed triangle list of 2n triangles. The record argument is unused (queued 0). */
void particles_draw(drawrec *r, void *arg)
{
    (void)r;
    (void)arg;
    const gpool *pool = &g_gobj.pool[GP_RIPPLES];
    rparticle **list = (rparticle **)pool->live;
    uint32_t nv = 0;
    /* var_600C: the loop's scratch (last: the bits of the last ripple's x + h or −c) and the lock's start out-param;
     * a lock that maps without D3D_OK draws from the stale bits (retail: stack garbage when the list is empty) */
    uint32_t start = 0;
    rvert24 *v = s_verts;
    for (uint32_t i = 0; i < pool->n; i++, v += 4, nv += 4) {
        const rparticle *p = list[i];
        uint32_t col = 0xFF000000u;
        /* 0x43bdc6 fld 35.0f; fcomp age; test ah, 41h; jp: 35 > age or unordered keep 0xff */
        if (35.0f <= p->age) {
            /* 0x43bde1 fsubr st, st(4) (the 50.0 kept at the stack's bottom); fmul 17.0 before the chop fldcw */
            const int64_t a = (int64_t)((50.0 - p->age) * 17.0);
            col = (uint32_t)a << 24;
        }
        if (p->alpha != 0x100) col = (col >> 8) * p->alpha;   /* shr; imul: wraps */
        col |= 0xFFFFFFu;
        const float h = f32((p->age * 0.019999999552965164 + 0.5) * p->size);   /* var_6014 */
        const float y = p->pos[1];
        if (!p->oriented) {                                   /* 0x43be28 cmp byte [+1e], 0; jnz at 0x43be3f */
            const float xm = f32(p->pos[0] - h);              /* var_6010: fld x; fld h; fld st; fsubp st(2) */
            const float zm = f32(p->pos[2] - h);              /* var_6014: fld z; fsub st, st(1) */
            const float xp = f32(p->pos[0] + h);              /* var_600C: fld x; fadd st, st(1) */
            const float zp = f32(h + p->pos[2]);              /* var_6004: fadd dword [+8] */
            start = fbits(xp);
            v[0] = (rvert24){ xm, y, zm, col, 0.0f, 0.0f };
            v[1] = (rvert24){ xm, y, zp, col, 0.0f, 0.5f };
            v[2] = (rvert24){ xp, y, zm, col, 1.0f, 0.0f };
            v[3] = (rvert24){ xp, y, zp, col, 1.0f, 0.5f };
        } else {
            const float c = p->dir[0], s = p->dir[1];
            const float nc = f32(-c);                         /* var_600C: fchs; fstp; fld (exact) */
            start = fbits(nc);
            /* 0x43bf7c..0x43bfc3: (−c − (−s)) h + x; (−c − s) h + z */
            v[0] = (rvert24){ (nc - (-s)) * h + p->pos[0], y, (nc - s) * h + p->pos[2], col, 0.0f, 0.5f };
            /* 0x43bfee..0x43c01b: fld c; fchs; fsub s; fmul h; fadd x — fld c; fsub s; fmul h; fadd z */
            v[1] = (rvert24){ (-c - s) * h + p->pos[0], y, (c - s) * h + p->pos[2], col, 0.0f, 1.0f };
            /* 0x43c049..0x43c077: fld c; fld s; fchs; fsubp; fmul h; fadd x — fld s; fsub c; fmul h; fadd z */
            v[2] = (rvert24){ (c - (-s)) * h + p->pos[0], y, (s - c) * h + p->pos[2], col, 1.0f, 0.5f };
            /* 0x43c0a3..0x43c0c7: fld c; fsub s; fmul h; fadd x — fld s; fadd c; fmulp (h × that); faddp z */
            v[3] = (rvert24){ (c - s) * h + p->pos[0], y, h * (s + c) + p->pos[2], col, 1.0f, 1.0f };
        }
    }
    rs_upload_camera();
    if (g_rs->mode != 0x46c1u) rs_select(0x46c1u);
    d3dvbuf *vb = rs_bind_vb_tris_vs17();
    set_tex0(g_imgtex[IMGTEX_RIPPLE]);
    void *dst = d3dvbuf_lock_ring(vb, nv, &start, 24 * vb->pos, 24 * nv);
    if (!dst) return;
    memcpy(dst, s_verts, 24 * nv);
    d3dvbuf_unlock(vb);
    rs_set_indices_2();
    IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLELIST, (INT)start, 0, nv, 0, nv >> 1);
}

static void ripples_cb(drawrec *r, uint32_t arg) { particles_draw(r, (void *)(uintptr_t)arg); }
void (*g_ripples_cb)(drawrec *r, uint32_t arg) = ripples_cb;

/* FUN_0043c1e0 / YSF_004205d0: unless paused, every ripple ages by the step (a stored copy) and is freed at 50 (the count and index stepped
 * back); any left (or paused): following the camera, their draw record on layer 10 (keys 0) */
void ripples_update(void)
{
    gpool *p = &g_gobj.pool[GP_RIPPLES];
    uint32_t n = p->n;
    if (!n) return;
    if (!*g_gupdate.paused) {
        volatile float step = g_pacer_cfg->step;
        void **live = p->live;
        for (uint32_t i = 0; i < n; i++) {
            rparticle *r = (rparticle *)live[i];
            r->age = (float)((long double)r->age + step);
            if ((long double)((rparticle *)live[i])->age >= 50.0) {   /* .rdata 0x52fbe0 */
                pool_free(p, live[i]);
                n--;
                i--;
            }
        }
        if (!n) return;
    }
    if (!*g_gupdate.follow) return;
    drawrec_cb *rec = draw_alloc(10, 0, 36);
    if (!rec) return;
    rec->h.key0 = 0;
    rec->h.key1 = 0;
    rec->fn = g_ripples_cb;
    rec->arg = 0;
}
