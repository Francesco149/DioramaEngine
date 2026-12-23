/* ysf/main2.c — see main2.h. */
#include "main2.h"
#include <string.h>
#include "../drawlist.h"
#include "../gcache.h"
#include "../gdtor.h"
#include "../geffect.h"
#include "../gplitem.h"
#include "../rinput.h"
#include "../rsprite.h"
#include "../rtext.h"
#include "../rxform.h"
#include "sysboot.h"
#include "menstep.h"

#define G g_ym2
#define K g_ym2_calls
ym2_refs g_ym2;
ym2_calls g_ym2_calls;

static void tex_free(void **t)
{
    rc_release(*t, 0);
    *t = 0;
}

/* the cursor back where it was at the opening, the sprites, the screen channels' text object, the pages' textures */
void ymain2_dtor(gobj *o)
{
    const wg_main2 *w = (const wg_main2 *)(const void *)o;
    o->vt = g_wg.main2_vt;
    const int32_t x = w->cur_x, y = w->cur_y;
    cursor_put(x, y, 2);
    G.cursor_at[0] = (float)x;
    G.cursor_at[1] = (float)y;
    for (int i = 0; i < 58; i++) {
        rc_release(g_rs_sprite_tex[i], 0);
        g_rs_sprite_tex[i] = 0;
    }
    rt_release(g_rtext_channel);
    memset(g_rtext_channel, 0, 0xbc);
    tex_free(G.infobar_tex);
    tex_free(G.page_tex);
    tex_free(G.flags_tex);
    ym_book_free();
    if (*G.load_tex) tex_free(G.load_tex);
    o->vt = g_fxnew.vt_base;
}

gobj *ymain2_delete(gobj *o, int32_t f)
{
    ymain2_dtor(o);
    if (f & 1) pool_free(&g_gobj.pool[GP_WNDMAIN2], o);
    return o;
}

static void die(gobj *o)
{
    o->state |= 2;
    o->flags &= ~0x80u;
}

void ymain2_update(wg_main2 *w)
{
    if ((uint8_t)w->close) { die((gobj *)(void *)w); return; }
    if (*G.whole) {
        if (!K.step(w)) return;
        *G.dirty |= 0x75u;
        ps_update();
        input_clear();
    }
    if (!*G.follow) return;
    drawrec_cb *r = draw_alloc(13, 0, 36);
    if (!r) return;
    r->h.key0 = 0x05000000;
    r->h.key1 = 0;
    r->fn = (void (*)(drawrec *, uint32_t))(uintptr_t)G.cb_draw;
    r->arg = (uint32_t)(uintptr_t)w;
}

static void chan(uint32_t off) { rs_channel_draw((rchannel *)(uintptr_t)(G.tabs + off)); }

/* the sides (off 4:3), the bar, the tabs with the open one last, its frame and its title */
void ym2_tabs_draw(void)
{
    if (rs_aspect_x(0) != 1.0) {
        chan(0xac);
        chan(0x158);
    }
    chan(0);
    for (int32_t i = 0; i < 8; i++)
        if (i != *G.tab) chan(0x204 + 0xacu * (uint32_t)i);
    chan(0x204 + 0xacu * (uint32_t)*G.tab);
    chan(0x810);
    chan(0x764);
}
