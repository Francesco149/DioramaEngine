/* ysf/ggfx.c — see ggfx.h. */
#include "ysf/ggfx.h"
#include <d3d9.h>
#include <stdio.h>
#include "gobj.h"
#include "rflush.h"
#include "rfx.h"
#include "rterror.h"

yggfx_refs g_yggfx;
yggfx_calls g_yggfx_calls;

#define AT(o, off) ((void *)((uint8_t *)(o) + (off)))
#define TEX_OF(m) (*(const uint32_t *)AT(m, 0x40))

/* FUN_0042fe00 / YSF_00415310: the six trails "data\effect\%s.sl2"; a failure throws */
void ytrails_load(void)
{
    for (int32_t i = 0; i < 6; i++) {
        char buf[264];
        snprintf(buf, sizeof buf, "data\\effect\\%s.sl2", g_yggfx.trails[i]);
        const int32_t r = g_yggfx_calls.sl2_load(&g_yggfx.items[i], buf);
        if (r < 0) {
            char msg[300];
            rt_format(msg, sizeof msg, r, buf, 0);
            rt_throw(36, ".\\gfx\\g_gfx.cpp", msg);
        }
    }
}

/* an object's mirror target made again; list 4 draws with it */
static void rehook(ymirror_make *mk, void *o, uint32_t off, int32_t size, float view)
{
    void *m = AT(o, off);
    if (mk(m, size, size, view, view, 0.01f, 128.0f) >= 0) g_rquads->lists[4].tex = TEX_OF(m);
}

/* FUN_00430270 / YSF_004153e0: the scene's eleven triangle lists' textures from the image slots; each boss alive and each mirror effect
 * (sub 26, from the last) makes its target again */
void ytex_rehook(void)
{
    const yggfx_calls *c = &g_yggfx_calls;
    void *b;
    for (int32_t i = 0; i < 11; i++) g_rquads->lists[i].tex = (uint32_t)(uintptr_t)g_imgtex[g_yggfx.list_img[i]];
    if ((b = g_gobj.pool[GP_BOSS1].live[0])) rehook(c->mk_boss1, b, 0x380, 0x200, 16.0f);
    if ((b = g_gobj.pool[GP_BOSS2].live[0])) rehook(c->mk_boss2, b, 0x44c0, 0x200, 16.0f);
    if ((b = g_gobj.pool[GP_BOSS3].live[0])) rehook(c->mk_boss3, b, 0x10b0, 0x200, 16.0f);
    if ((b = g_gobj.pool[GP_BOSS4].live[0])) rehook(c->mk_boss4, b, 0xbf0, 0x200, 16.0f);
    if ((b = g_gobj.pool[GP_BOSS5].live[0])) rehook(c->mk_boss5, b, 0x430, 0x200, 16.0f);
    if ((b = g_gobj.pool[GP_BOSS7].live[0])) c->mk_boss7(b);
    if ((b = g_gobj.pool[GP_BOSS8].live[0])) rehook(c->mk_boss8, b, 0x360, 0x200, 16.0f);
    void **live = g_gobj.pool[GP_XX].live;
    for (int32_t i = (int32_t)g_gobj.pool[GP_XX].n - 1; i >= 0; i--)
        if (((const gobj *)live[i])->sub == 26) rehook(c->mk_xx, live[i], 0x160, 0x40, 2.5f);
}

static void drop(void **p)
{
    if (!*p) return;
    IDirect3DSurface9_Release((IDirect3DSurface9 *)*p);
    *p = NULL;
}

/* a boss's mirror target (texture, then surface: the higher slot first) */
static void lost(void *o, uint32_t off)
{
    void **p = (void **)(void *)((uint8_t *)o + off);
    drop(&p[1]);
    drop(&p[0]);
}
void yboss2_lost(void *o) { lost(o, 0x4500); }
void yboss3_lost(void *o) { lost(o, 0x10f0); }
void yboss4_lost(void *o) { lost(o, 0xc30); }

/* FUN_00430370 / YSF_00415690: the pools built — the bosses' and the mirror effects' targets released before a reset */
void ytex_lost(void)
{
    const yggfx_calls *c = &g_yggfx_calls;
    void *b;
    if (!*g_yggfx.built) return;
    if ((b = g_gobj.pool[GP_BOSS1].live[0])) c->lost1(b);
    if ((b = g_gobj.pool[GP_BOSS2].live[0])) yboss2_lost(b);
    if ((b = g_gobj.pool[GP_BOSS3].live[0])) yboss3_lost(b);
    if ((b = g_gobj.pool[GP_BOSS4].live[0])) yboss4_lost(b);
    if ((b = g_gobj.pool[GP_BOSS5].live[0])) c->lost5(b);
    if ((b = g_gobj.pool[GP_BOSS7].live[0])) c->lost7(b);
    if ((b = g_gobj.pool[GP_BOSS8].live[0])) c->lost8(b);
    void **live = g_gobj.pool[GP_XX].live;
    for (int32_t i = (int32_t)g_gobj.pool[GP_XX].n - 1; i >= 0; i--) {
        gobj *x = live[i];
        if (x->sub != 26) continue;
        drop(AT(x, 0x1a4));
        drop(AT(x, 0x1a0));
    }
}
