/* gfade.c — the map transition's fade. See gfade.h. */
#include "gfade.h"
#include "fild.h"
#include <string.h>
#include "gmath.h"
#include "pacer.h"
#include "rflush.h"
#include "rdevice.h"

static void flash_cb(drawrec *r, uint32_t arg) { flash_draw(r, (rflash *)(uintptr_t)arg); }
static void transition_cb(drawrec *r, uint32_t arg) { transition_draw(r, (rflash *)(uintptr_t)arg); }
static inline float f32(long double x) { volatile float v = (float)x; return v; }

static uint32_t s_key;
static uint8_t s_follow, s_transition, s_no_exit, s_fade_bgm, s_visit_spawn[0x64];
static float s_hp;
gfade_refs g_gfade = { &s_key, &s_follow, &s_transition, &s_hp, &s_no_exit, &s_fade_bgm, s_visit_spawn, transition_cb,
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

/* FUN_00443080 / YSF_004272e0: the value approaches its target by speed × step (0x4c6460); there, a pending map changes (with the map
 * ready and exits on, or while the music fades) and is cleared; following the camera: the transition's record (key + 1,
 * while the visit wants it) and the flash's (key, while its value is not 0) queued on layer 13 */
void fade_update(rflash *f)
{
    if (!(f->target == f->alpha)) {
        approach(&f->alpha, f->target, f32((long double)f->speed * g_pacer_cfg->step));
    } else if (f->pending_map) {
        if ((1.0f <= *g_gfade.hp && !*g_gfade.no_exit) || *g_gfade.fade_bgm) fade_done(f->pending_map, f->spawn, 1);
        f->pending_map = 0;
    }
    if (!*g_gfade.follow) return;
    if (*g_gfade.transition) queue(*g_gfade.key + 1, g_gfade.cb_transition, f);
    if (0.0f != f->alpha) queue(*g_gfade.key, g_gfade.cb_flash, f);
}

/* FUN_00442810 / YSF_00427260 (the one record, 0x5c3f28): the strip covers the back buffer — x −0.5 / width − 0.5, y −0.5 / height − 0.5 (the sizes as unsigned) */
void flash_layout(rflash *f)
{
    const float lo = -0.5f;                                                  /* .rdata 0x52fe54 */
    f->v[2].x = f->v[0].x = lo;
    const float w = f32(fild_u32(g_rd->pp.BackBufferWidth) - 0.5);         /* 0x5da4e0; .rdata 0x52dab8 */
    f->v[3].x = f->v[1].x = w;
    f->v[1].y = f->v[0].y = lo;
    const float h = f32(fild_u32(g_rd->pp.BackBufferHeight) - 0.5);        /* 0x5da4e4 */
    f->v[3].y = f->v[2].y = h;
}

/* FUN_00442980 / YSF_004271f0 (the one record): cleared; value 1, target 0, speed 0.05, the strip's rhw 1, no pending map; the batch key back to 0x09000000;
 * the strip laid out (0x442810: a tail call) */
void flash_reset(rflash *f)
{
    memset(f, 0, sizeof *f);
    f->speed = 0x1.99999ap-5f;                                               /* .rdata 0x5307f4 (0.05) */
    f->pending_map = 0;
    for (int k = 0; k < 4; k++) f->v[k].rhw = 1.0f;
    f->alpha = 1.0f;
    f->target = 0.0f;
    *g_gfade.key = 0x09000000u;
    flash_layout(f);
}

/* FUN_004426d0: value 1, target 0 */
void flash_unit(rflash *f) { f->alpha = 1.0f; f->target = 0.0f; }
