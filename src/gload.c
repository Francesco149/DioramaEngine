/* gload.c — the map change. See gload.h. */
#include "gload.h"
#include <string.h>
#include "crt.h"
#include "nnk.h"
#include "pacer.h"
#include "pstats.h"
#include "rscene.h"
#include "sysapi.h"

static uint8_t s_live[GBLOCK_CKPT], s_ckpt[GBLOCK_CKPT];
static uint8_t s_ta_sword, s_fade_bgm, s_loaded, s_5a1d40;
static uint32_t s_ta_now, s_ta_split, s_def_tex[3];
static char s_label[0x20];
static uint8_t s_regions[0xb0], s_zones[0xc];
static gfog s_fog;
static aso_file s_aso[ASO_N];
static gplayer *s_player;
/* the port's own build: the visit block and the checkpoint fields at their offsets in its own game block */
gload_refs g_gload = { s_live, s_ckpt, (gvisit *)(s_live + 0xb4), (int32_t *)(s_live + 0x4e4), (float *)(s_live + 0x8d0),
                       (float *)(s_live + 0x8dc), (float *)(s_live + 0x92c), (int32_t *)(s_live + 0x4d8), &s_ta_sword, &s_ta_now, &s_ta_split,
                       &s_fade_bgm, &s_loaded, &s_5a1d40, s_label, s_def_tex, s_regions, &s_fog, s_zones, s_aso, &s_player };

/* PORT-DEBT(gload-calls, stub, 0x43fac0): the map load, the sounds' fade (0x4d54f0), the camera transforms (0x4c5dd0),
 * the region / zone managers' resets (0x4397e0, 0x4391e0, 0x43b290, 0x43aaa0) and the texture sweep (0x4dc250) are not
 * ported — the port's own build calls nothing there */
static void no_fade(int32_t ms, int32_t all) {}
static void no_call(void) {}
static void no_reset(void *m) {}
static void no_fog_reset(gfog *m) {}
static int32_t no_map_load(void) { return 0; }
gload_calls g_gload_calls = { no_fade, no_fade, no_call, no_reset, no_reset, no_fog_reset, no_reset, no_map_load, no_call };

const float gload_diff_mul[3] = { 1.0f, 1.5f, 2.0f };

/* FUN_00406760: the x87 / SSE control words — denormals kept, every exception masked, round to nearest, projective
 * infinity off, 24-bit precision (_control87: retail's CRT under rhost, the linked one in the port); returns the last
 * call's control word */
uint32_t fpu_setup(void)
{
    g_sys.control87(0, 0x3000000u);
    g_sys.control87(0x8001fu, 0x8001fu);
    g_sys.control87(0, 0x300u);
    g_sys.control87(0, 0x40000u);
    return g_sys.control87(0x20000u, 0x30000u);
}

/* FUN_0043b2d0: a zone's parameters — the colour's bytes (r = bits 16..23) scaled by 1/255 (x87: the double constant,
 * one rounding at the precision in force), alpha 1, the three terms */
void fog_param(float *p, uint32_t rgb, float a, float b, float c)
{
    const double k = 0.003921568859368563;      /* .rdata 0x52ff58 */
    p[0] = (float)((double)(int32_t)((rgb >> 16) & 0xff) * k);
    p[1] = (float)((double)(int32_t)((rgb >> 8) & 0xff) * k);
    p[2] = (float)(k * (double)(int32_t)(rgb & 0xff));
    p[3] = 1.0f;
    p[4] = a;
    p[5] = b;
    p[6] = c;
}

/* FUN_0043b210: the first free zone of 16 taken (on), n raised past it; none: −1 */
int32_t fog_slot(gfog *m)
{
    int32_t i = 0;
    while (m->zone[i].on)
        if (++i >= 16) return -1;
    m->zone[i].on = 1;
    if (m->n < (uint32_t)(i + 1)) m->n = (uint32_t)(i + 1);
    return i;
}

/* FUN_0043b340: zone 0 taken if it is free (0x43b210: the first free one — zone 0 itself), its parameters set */
void fog_put(gfog *m, const float *p)
{
    if (!m->zone[0].on) fog_slot(m);
    memcpy(m->zone[0].param, p, sizeof m->zone[0].param);
}

/* FUN_004457f0: the checkpoint — unless a load is pending, where the player stands (y less its +0x4d8 + +0x408) and
 * faces, the map as the next one, the game block copied and enciphered */
void gload_ckpt(void)
{
    gvisit *v = g_gload.visit;
    if (!crt_stricmp("load", v->mode)) return;
    const gplayer *pl = *g_gload.player;
    if (pl) {
        memcpy(g_gload.ckpt_pos, pl->pos, 12);
        g_gload.ckpt_pos[1] = g_gload.ckpt_pos[1] - (pl->unk_4d8 + pl->unk_408);
        *g_gload.ckpt_yaw = pl->yaw;
    }
    v->next_map = v->map;
    memcpy(g_gload.ckpt, g_gload.live, GBLOCK_CKPT);
    nnk_encrypt(GBLOCK_SEED, g_gload.ckpt, g_gload.ckpt + GBLOCK_CKPT);
    v->next_map = 0;
}

/* FUN_004405c0: the map change. "continue": the checkpoint deciphered over the game block (a time attack keeps its
 * sword), resumed where it was taken, one more continue in a row; else the count cleared — "load" fades the sounds and
 * takes a checkpoint at the end, "timeattack_init" clears the run's times. Then: the sounds faded if flagged; the map
 * becomes the next one; the visit's state reset (the difficulty's multiplier); the default special textures; the
 * camera, regions, fog zones (zone 0: colour 0, 10, 150, 0.02) and zones reset; every .aso freed (last to first) and
 * every animation archive unmarked; the HUD objects off; the FPU set; one pacer measure; the map load; the archives it
 * did not mark freed; the textures swept; the FPU set again; the spawn cleared. Returns the map load's result. */
int32_t gload(void)
{
    gvisit *v = g_gload.visit;
    const gload_calls *c = &g_gload_calls;
    int load = 0;
    if (!crt_stricmp("continue", v->mode)) {
        if (*g_gload.ta_on) *g_gload.ta_sword = (uint8_t)g_ps->sword;
        memcpy(g_gload.live, g_gload.ckpt, GBLOCK_CKPT);
        nnk_decrypt(GBLOCK_SEED, g_gload.live, g_gload.live + GBLOCK_CKPT);
        v->spawn_yaw = *g_gload.ckpt_yaw;
        memcpy(v->mode, "continue", 9);
        memcpy(v->spawn, g_gload.ckpt_pos, 12);
        ++*g_gload.continues;
        v->spawn_arg = g_ps->unk_29c;
    } else {
        *g_gload.continues = 0;
        if (!crt_stricmp("load", v->mode)) {
            c->fade_load(1500, 1);
            load = 1;
        } else if (!crt_stricmp("timeattack_init", v->mode)) {
            *g_gload.ta_now = 0;
            *g_gload.ta_split = 0;
        }
    }
    if (*g_gload.fade_bgm) c->fade(1500, 1);
    v->unk_98c = 0.0f;
    v->unk_9ac = 0.0005f;                       /* .rdata 0x5305b0 */
    v->prev_map = v->map;
    v->unk_9b0 = 0.00015f;                      /* .rdata 0x5305ac */
    v->map = v->next_map;
    *g_gload.unk_5a1d40 = 0;
    v->unk_9a0 = 0.0f;
    v->next_map = 0;
    v->unk_9a4 = 0.0f;
    v->unk_940 = 0;
    v->unk_9a8 = 0.0f;
    v->unk_978 = 0;
    /* PORT-DEBT(diff-mul-range, simplified, 0x440760): a difficulty past 2 makes retail read the floats after the
     * table (0.00015, 0.0005, …) */
    *g_gload.diff_mul = gload_diff_mul[g_ps->difficulty];
    v->unk_980 = 0;
    v->unk_981 = 0;
    v->unk_97c = 0x30ff9000u;
    v->unk_9b4 = 0;
    v->unk_984 = 0;
    g_rspecial->tex[1] = g_gload.def_tex[0];
    g_rspecial->tex[2] = g_gload.def_tex[1];
    g_rspecial->tex[0] = g_gload.def_tex[2];
    c->view();
    c->regions_reset(g_gload.regions);
    c->region0(g_gload.regions);
    c->fog_reset(g_gload.fog);
    float p[7];
    fog_param(p, 0, 10.0f, 150.0f, 0.02f);      /* .rdata 0x52ec60, 0x52f8e8, 0x52fec8 */
    fog_put(g_gload.fog, p);
    c->zones_reset(g_gload.zones);
    g_gload.label[0] = 0;
    for (int i = ASO_N - 1; i >= 0; i--)
        if (g_gload.aso[i].data) {
            g_sys.delete_arr(g_gload.aso[i].data);
            g_gload.aso[i].data = 0;
        }
    for (int i = ANI_N - 1; i >= 0; i--) g_ani.tab[i].used = 0;
    for (int i = 0; i < 3; i++) g_hud.objs[i].on = 0;
    fpu_setup();
    pacer_measure();
    const int32_t r = c->map_load();
    for (int i = ANI_N - 1; i >= 0; i--)
        if (g_ani.tab[i].data && !g_ani.tab[i].used) ani_free(&g_ani.tab[i]);
    c->tex_sweep();
    fpu_setup();
    v->prev_map = 0;
    v->unk_93c = -1;
    v->mode[0] = 0;
    v->spawn_yaw = 0.0f;
    v->spawn_arg = 0;
    v->spawn[0] = v->spawn[1] = v->spawn[2] = 0.0f;   /* .rdata 0x537390 */
    *g_gload.loaded = 1;
    if (load) gload_ckpt();
    return r;
}
