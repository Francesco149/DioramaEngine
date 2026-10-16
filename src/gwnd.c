/* gwnd.c — the main menu's and the shop's window updates. See gwnd.h. */
#include "gwnd.h"
#include "gobj.h"
#include "pstats.h"
#include "rflush.h"
#include "rinput.h"
#include "rmenu.h"
#include "rshop.h"
#include "rsprite.h"
#include "rxform.h"

static void main2_cb(drawrec *r, uint32_t arg) { rm_menu_draw(r, (const void *)(uintptr_t)arg); }
static void shop2_cb(drawrec *r, uint32_t arg) { sh_draw(r, (const void *)(uintptr_t)arg); }
static uint8_t s_whole, s_follow;
gwnd_refs g_gwnd = { &s_whole, &s_follow, main2_cb, shop2_cb };
/* PORT-DEBT(wnd-calls, stub, 0x49bd50): the main menu's and the shop's steps (0x49d0a0) are not ported — the port's own
 * build steps no window */
static int32_t no_step(void *w) { return 0; }
gwnd_calls g_gwnd_calls = { no_step, no_step };

static int closing(void *w)
{
    if (!((const uint8_t *)w)[0x160]) return 0;                       /* asked to close (0x446380 sets it) */
    gobj *o = w;
    o->state |= 2;
    o->flags &= ~0x80u;
    return 1;
}

/* a step that changed the equipment: the stats recomputed (0x42ecf0), the input cleared (0x4d3bc0) */
static void changed(void)
{
    g_ps->dirty |= 0x75;
    ps_update();
    input_clear();
}

static void task(void (*cb)(drawrec *, uint32_t), void *w)
{
    drawrec_cb *r = draw_alloc(13, 0, 36);
    if (!r) return;
    r->h.key0 = 0x05000000;
    r->h.key1 = 0;
    r->fn = cb;
    r->arg = (uint32_t)(uintptr_t)w;
}

/* FUN_0049c730: closing, it dies; a whole sub-step steps it — 0: nothing more this sub-step (no task) —; drawing, its task */
void main2_update(void *w)
{
    if (closing(w)) return;
    if (*g_gwnd.whole) {
        if (!g_gwnd_calls.main2_step(w)) return;                       /* (no task this sub-step) */
        changed();
    }
    if (*g_gwnd.follow) task(g_gwnd.cb_main2, w);
}

/* FUN_0049d620: as the menu's; on a wide screen (aspect ≠ 1, unordered too) its two channels (+0x230 / +0x2DC) drawn now */
void shop2_update(void *w)
{
    if (closing(w)) return;
    if (rs_aspect_x(0) != 1.0) {                                       /* 0x4d7110; .rdata 0x52c080 */
        rs_channel_draw((rchannel *)((uint8_t *)w + 0x230));          /* 0x425500 */
        rs_channel_draw((rchannel *)((uint8_t *)w + 0x2dc));
    }
    if (*g_gwnd.whole) {
        if (!g_gwnd_calls.shop2_step(w)) return;
        changed();
    }
    if (*g_gwnd.follow) task(g_gwnd.cb_shop2, w);
}
