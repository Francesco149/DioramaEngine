/* gscr_flow.c — GoScript's own small methods. See gscr_flow.h. */
#include "gscr_flow.h"
#include "crt.h"

#ifndef DE_GAME_YSF
static int32_t s_busy[2], s_busy_on;
gscr_flow_refs g_gscr_flow = { s_busy, &s_busy_on };
#endif

/* FUN_00490a80 / YSF_004b6050 (thiscall on the image handle): i −1: 0; else the table hdr names (base image + hdr[2] + 4 hdr[3]) — its i-th
 * offset added to it, + 4 hdr[4] */
uint8_t *xso_ptr(const gscr_file *f, const uint32_t *hdr, int32_t i)
{
    if (i == -1) return 0;
    uint8_t *t = f->image + hdr[2] + 4u * hdr[3];
    return t + *(const uint32_t *)(const void *)(t + 4u * (uint32_t)i) + 4u * hdr[4];
}

/* FUN_00490af0 / YSF_004b6080 (thiscall): variable i's slot — from 0x180 (Felghana 0x200) the script's arguments (this + 4i − 0x440, Felghana − 0x640), else
 * vars[i] */
uint32_t *scr_var(gscr *s, uint32_t *vars, uint32_t i)
{
#ifdef DE_GAME_YSF
    if (i >= 0x200u) return (uint32_t *)(uintptr_t)((uintptr_t)s + 4u * i - 0x640u);
#else
    if (i >= 0x180u) return (uint32_t *)(uintptr_t)((uintptr_t)s + 4u * i - 0x440u);
#endif
    return (uint32_t *)(uintptr_t)((uintptr_t)vars + 4u * i);
}

#ifndef DE_GAME_YSF
/* FUN_00490db0 (thiscall): the busy counter the script holds down by one (to 0), the flag = either counter non-zero; the
 * lock −1. EAX the flag (−1 when it held none) */
int32_t scr_unlock(gscr *s)
{
    const gscr_flow_refs *R = &g_gscr_flow;
    const int32_t k = s->lock;
    if (k == -1) return -1;
    const int32_t v = R->busy[k];
    if (v > 0) R->busy[k] = v - 1;
    const int32_t on = (R->busy[0] | R->busy[1]) != 0;
    *R->busy_on = on;
    s->lock = -1;
    return on;
}

/* FUN_00491140 (stdcall): 0 when a live GoScript (pool 15) has the name (_stricmp), else 1 */
uint8_t scr_name_free(const char *name)
{
    const gpool *p = &g_gobj.pool[GP_SCRIPT];
    void *const *live = p->live;
    const uint32_t n = p->n;
    for (uint32_t i = 0; i < n; i++)
        if (!crt_stricmp(((const gscr *)live[i])->name, name)) return 0;
    return 1;
}

/* a boss's motion done: its frame (+f) at its end (+e) and bit 0 of its byte +b; else 0 */
static uint8_t boss_done(const uint8_t *b, uint32_t f, uint32_t e, uint32_t bit)
{
    if (*(const uint32_t *)(const void *)(b + f) != *(const uint32_t *)(const void *)(b + e)) return 0;
    return b[bit] & 1u;
}

/* FUN_00496660: the first live boss of the kinds 1, 2, 3, 5, 7 (their pools' first object) — its motion done (boss 1: +0x2DC
 * = +0x2D0, bit 0 of +0x210; boss 2: +0x22C / +0x220, +0x200; boss 3: +0x240 / +0x234, then +0x200 (retail jumps into boss 2's
 * test with boss 3); boss 5: +0x26C / +0x260, +0x240; boss 7 the tail 0x496560: +0x2AC / +0x2A0, +0x280). None: 1 */
uint8_t boss_idle(void)
{
    const uint8_t *b;
    if ((b = g_gobj.pool[GP_BOSS1].live[0])) return boss_done(b, 0x2dc, 0x2d0, 0x210);
    if ((b = g_gobj.pool[GP_BOSS2].live[0])) return boss_done(b, 0x22c, 0x220, 0x200);
    if ((b = g_gobj.pool[GP_BOSS3].live[0])) return boss_done(b, 0x240, 0x234, 0x200);
    if ((b = g_gobj.pool[GP_BOSS5].live[0])) return boss_done(b, 0x26c, 0x260, 0x240);
    if ((b = g_gobj.pool[GP_BOSS7].live[0])) return boss_done(b, 0x2ac, 0x2a0, 0x280);
    return 1;
}

#endif
/* FUN_00497470 / YSF_004bd9c0: no GoWndText and no GoWndDialog live (their pools' first object) */
uint8_t no_window(void)
{
    if (g_gobj.pool[GP_WNDTEXT].live[0]) return 0;
    return !g_gobj.pool[GP_WNDDIALOG].live[0];
}

/* FUN_00490a50 / YSF_004b6030 (thiscall on two floats — the flash 0x579628's value and target): 1 when f[1] == f[0] (fucompp: NaN unequal) */
uint32_t flash_at_target(const float *f)
{
    return f[1] == f[0];
}
