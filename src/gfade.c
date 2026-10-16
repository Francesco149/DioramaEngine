/* gfade.c — the map transition's fade. See gfade.h. */
#include "gfade.h"
#include <string.h>
#include "gmath.h"
#include "pacer.h"
#include "rflush.h"

static void flash_cb(drawrec *r, uint32_t arg) { flash_draw(r, (rflash *)(uintptr_t)arg); }
static inline float f32(long double x) { volatile float v = (float)x; return v; }

static uint32_t s_key;
static uint8_t s_follow, s_transition, s_no_exit, s_fade_bgm, s_visit_spawn[0x64];
static float s_map_ready;
/* PORT-DEBT(transition-draw, stub, 0x442af0): the transition's draw callback is not ported — the port's own build queues
 * no record for it */
gfade_refs g_gfade = { &s_key, &s_follow, &s_transition, &s_map_ready, &s_no_exit, &s_fade_bgm, s_visit_spawn, 0,
                       flash_cb };
/* PORT-DEBT(map-change-start, stub, 0x43dcb0): Steam's rich presence and the change's flags are not ported — the port's own
 * build refuses the change */
static int32_t no_map_change(int32_t map, int32_t force) { return (int32_t)0x80004005u; }
gfade_calls g_gfade_calls = { no_map_change };

/* FUN_0043ded0: the map change started (0x43dcb0); taken (0): the entrance record into the visit block. Returns 0 */
int32_t fade_done(int32_t map, const uint8_t *spawn, int32_t force)
{
    if (!g_gfade_calls.map_change(map, force)) memcpy(g_gfade.visit_spawn, spawn, 0x64);
    return 0;
}

static void queue(uint32_t key, void (*cb)(drawrec *, uint32_t), rflash *f)
{
    drawrec_cb *r = draw_alloc(13, 0, 36);
    if (!r) return;
    r->h.key0 = (int32_t)key;
    r->h.key1 = 0;
    r->fn = cb;
    r->arg = (uint32_t)(uintptr_t)f;
}

/* FUN_00443080: the value approaches its target by speed × step (0x4c6460); there, a pending map changes (with the map
 * ready and exits on, or while the music fades) and is cleared; following the camera: the transition's record (key + 1,
 * while the visit wants it) and the flash's (key, while its value is not 0) queued on layer 13 */
void fade_update(rflash *f)
{
    if (!(f->target == f->alpha)) {
        approach(&f->alpha, f->target, f32((long double)f->speed * g_pacer_cfg->step));
    } else if (f->pending_map) {
        if ((1.0f <= *g_gfade.map_ready && !*g_gfade.no_exit) || *g_gfade.fade_bgm) fade_done(f->pending_map, f->spawn, 1);
        f->pending_map = 0;
    }
    if (!*g_gfade.follow) return;
    if (*g_gfade.transition) queue(*g_gfade.key + 1, g_gfade.cb_transition, f);
    if (0.0f != f->alpha) queue(*g_gfade.key, g_gfade.cb_flash, f);
}
