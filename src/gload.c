/* gload.c — the map change. See gload.h. */
#include "gload.h"
#include "gscript.h"
#include <string.h>
#include "crt.h"
#include "gscr_sys.h"
#include "nnk.h"
#include "pacer.h"
#include "pstats.h"
#include "rscene.h"
#include "rview.h"
#include "sysapi.h"
#include <float.h>
#include "ani.h"
#include "crandom.h"
#include "rdevice.h"
#include "rstate.h"
#include "rhud.h"
#include "gfade.h"
#include "gframe.h"
#include "gobj.h"
#include "gxxnew.h"
#include "gactnew.h"
#include "gscr_xx.h"
#include "gplstate.h"
#include "retail_data.h"
#ifndef DE_GAME_YSF   /* Felghana: map_dir and bgm_find so far */

static uint8_t s_live[GBLOCK_CKPT], s_ckpt[GBLOCK_CKPT];
static uint8_t s_ta_sword, s_fade_bgm, s_loaded, s_5a1d40;
static uint32_t s_ta_now, s_ta_split, s_def_tex[3];
static char s_label[0x20];
static gcams s_regions;
static gfog s_fog;
static gentries s_zones;
static aso_file s_aso[ASO_N];
static gplayer *s_player;
/* the port's own build: the visit block and the checkpoint fields at their offsets in its own game block */
gload_refs g_gload = { s_live, s_ckpt, (gvisit *)(s_live + 0xb4), (int32_t *)(s_live + 0x4e4), (float *)(s_live + 0x8d0),
                       (float *)(s_live + 0x8dc), (float *)(s_live + 0x92c), (int32_t *)(s_live + 0x4d8), &s_ta_sword, &s_ta_now, &s_ta_split,
                       &s_fade_bgm, &s_loaded, &s_5a1d40, s_label, s_def_tex, &s_regions, &s_fog, &s_zones, s_aso, &s_player };

/* PORT-DEBT(gload-calls, stub, 0x4d54f0): the sounds' fade (0x4d54f0) and the texture sweep (0x4dc250) are not ported — the
 * port's own build calls nothing there */
static void no_fade(int32_t ms, int32_t all) {}
static void no_call(void) {}
gload_calls g_gload_calls = { no_fade, no_fade, no_call };

static int32_t s_chain = -1, s_busy_a, s_busy_b, s_bgm;
static uint8_t s_no_exit, s_5676ac, *s_maps;
static uint32_t s_nkinds, s_hud_color;
static float s_znear, s_zfar, s_hud_alpha;
gmapload_refs g_gmapload = { &s_chain, &s_no_exit, &s_fade_bgm, &s_maps, &s_nkinds, &s_znear, &s_zfar, &s_busy_a, &s_busy_b,
                             &s_bgm, &s_5676ac, &s_hud_color, &s_hud_alpha };
static void *xx_new_v(void *o) { return xx_new(o); }   /* xx_new for the pointer's untyped object */
/* PORT-DEBT(mapload-calls, stub, 0x498350): the title's and the demos' windows (0x498350 0x498da0 0x499520), the sounds'
 * fade (0x4d54f0) and 0x4c03c0 are not ported — the port's own build calls nothing there */
static void *no_new(void *o, int k) { return 0; }
static void no_demo(void *o, const char *m, int32_t k) {}
static void no_title(void *o, const char *m) {}
static void climb_v(void *o, const float *v) { xx_climb_setup(o, v); }   /* gscr_xx.c (sub 22) for the pointer's untyped object */
static void place_v(gvisit *v, float y) { player_place(v->spawn, y); }   /* gactnew.c: the visit's first field, the spawn */
gmapload_calls g_gmapload_calls = { no_new, no_demo, no_title, no_fade, xx_new_v, climb_v, place_v, no_call, snd_env_set };

RETAIL_GLOBAL(0x5305a0, const float, gload_diff_mul, [3]) = { 1.0f, 1.5f, 2.0f };

#endif
/* FUN_00406760 (Felghana: inlined, 0x4225ea and 0x42266a): the x87 / SSE control words — denormals kept, every exception masked, round to nearest, projective
 * infinity, 24-bit precision (_control87: retail's CRT under rhost, the linked one in the port); returns the last
 * call's control word */
uint32_t fpu_setup(void)
{
    g_sys.control87(0, 0x3000000u);
    g_sys.control87(0x8001fu, 0x8001fu);
    g_sys.control87(0, 0x300u);
    g_sys.control87(0, 0x40000u);
    return g_sys.control87(0x20000u, 0x30000u);
}
#ifndef DE_GAME_YSF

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
    v->unk_9a8 = 0;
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
    rv_build();
    gcams_reset(g_gload.regions);
    gcams_first(g_gload.regions);
    fog_reset(g_gload.fog);
    float p[7];
    fog_param(p, 0, 10.0f, 150.0f, 0.02f);      /* .rdata 0x52ec60, 0x52f8e8, 0x52fec8 */
    fog_put(g_gload.fog, p);
    gentries_reset(g_gload.zones);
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
    const int32_t r = map_load();                                  /* 0x43fac0 */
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

#endif
/* FUN_0043d020 / YSF_00421cc0: the path's last directory — after the last '\\' that has something behind it, up to the next '\\' */
void map_dir(char *dst, const char *path)
{
    const char *s = path, *p = strchr(s, '\\');
    while (p && *++p) s = p, p = strchr(s, '\\');
    strcpy(dst, s);
    char *q = strrchr(dst, '\\');
    if (q) *q = 0;
}
#ifndef DE_GAME_YSF

#define GB(T, va) ((T *)(g_gload.live + ((va) - 0x579818u)))   /* a game-block field by its retail address */

static inline float lf32(long double x) { volatile float v = (float)x; return v; }

/* FUN_0043fac0 (from the map change): the flash reset (after the first change), the exits and the music's fade cleared, the
 * map's state reset (the light set, the music, the wind's phases, the bounds, the boss and time-attack flags, the actor
 * kinds' counts, the clip range 1 / 500); the title or a demo opens its window instead of a map; else the sounds fade, the
 * map's script starts (and may chain another map), the player's HUD and the items held are set up; then the music, the clip
 * range, the LOD bias 0, the light set's sound environment and the field's archives */
int32_t map_load(void)
{
    static const char *const demo_map[6] = { "demo1\\", "demo2\\", "demo3\\", "demo4\\", "demo5\\", "demo6\\" };   /* .rdata 0x530580.. */
    static const char *const demo_dir[6] = { "s_02\\s_020a\\", "s_66\\s_6600\\", "s_40\\s_4011\\", "s_45\\s_4519\\",
                                             "s_05\\s_0563\\", "title\\" };      /* .rdata 0x530538.. */
    gmapload_refs *m = &g_gmapload;
    const gmapload_calls *c = &g_gmapload_calls;
    gvisit *v = g_gload.visit;
    *m->chain = -1;
    if (*g_gload.loaded) { flash_reset(g_gframe.fade); flash_unit(g_gframe.fade); }
    *m->no_exit = 0;
    *m->fade_bgm = 0;
    if (g_ps->stats.hp < 1.0f) g_ps->stats.hp = g_ps->stats.max_hp;   /* dead: revived */
    const uint8_t *rec;
    for (;;) {
        rec = *m->maps + 0xe8 * v->map;
        v->lantern_on = 0;
        *GB(int32_t, 0x579944) = 0;                                 /* the map's .z (rlocus.h g_map_z) */
        *GB(float, 0x57a114) = 1.0f;
        *GB(int32_t, 0x57a110) = rec[2];                             /* the light set */
        *GB(int32_t, 0x57a118) = 0;
        v->wave_t = lf32((long double)random_f() * 0x1.921fb6p+2);   /* .rdata 0x52c0a0 (2π, a float's) */
        const long double r = random_f();
        v->wave_on = 0;
        *GB(uint8_t, 0x5799b8) = 0;
        v->wave = lf32(r * 0x1.921fb6p+2);
        v->lantern = 0.0f;
        *GB(int32_t, 0x57a118) = rec[3];                             /* the music (retail compares the byte with −1 first) */
        *GB(float, 0x5799bc) = *GB(float, 0x5799c0) = -FLT_MAX;      /* .rdata 0x530594 */
        g_ps->unk_29c = v->spawn_arg;                                /* 0x579c6c */
        *GB(int32_t, 0x579c70) = 0;
        *GB(float, 0x5799c4) = *GB(float, 0x5799c8) = FLT_MAX;       /* 0x52f8d8 */
        *GB(int32_t, 0x579c5c) = 0;                                  /* a boss fight (gregion.h boss_on) */
        *GB(int32_t, 0x579bf4) = 0;
        *GB(int32_t, 0x579bfc) = 0;                                  /* the counted actors (gobj.h) */
        *GB(int32_t, 0x579ce0) = 0;
        *GB(int32_t, 0x579ce4) = 0;
        *GB(int32_t, 0x579cf4) = 0;                                  /* the time attack's clock runs */
        *GB(int32_t, 0x579d00) = 1;
        *GB(int32_t, 0x579d04) = 0;
        *GB(int32_t, 0x579d10) = 0;
        *GB(int32_t, 0x579c20) = 0;
        if (*g_gload.ta_on) *GB(float, 0x579aac) = *GB(float, 0x579ab0) = *GB(float, 0x579ab4) = 0.0f;
        *g_gload.ta_split = 0;
        for (uint32_t i = 0; i < *m->nkinds; i++) *(uint32_t *)(*g_gobj.actor_kinds + 0x80 * i + 0x70) = 0;
        *m->znear = 1.0f;
        *m->zfar = 500.0f;                                           /* .rdata 0x530590 */
        *GB(int32_t, 0x579c08) = 0;
        *GB(int32_t, 0x579cd0) = 1;                                  /* the HUD on */
        memset(GB(uint8_t, 0x579c80), 0, 0x40);
        const char *map = (const char *)rec + 4;
        /* PORT-DEBT(ctor-unwind, simplified, 0x43fac0): retail's EH frame frees a window's slot if its constructor throws; the
         * port has no exceptions across the gates */
        if (!crt_stricmp(map, "title\\")) {
            void *o = pool_alloc(&g_gobj.pool[GP_WNDDEMO], 0x3d0);   /* 0x43da10 */
            if (o) o = c->demo_new(o, 0);
            if (o) { c->title_start(o, "s_05\\s_0551\\"); v->unk_940 = 1; }
            goto done;
        }
        for (int k = 0; k < 6; k++)
            if (!crt_stricmp(map, demo_map[k])) {
                void *o = pool_alloc(&g_gobj.pool[GP_WNDDEMO], 0x3d0);
                if (o) o = c->demo_new(o, k + 1);
                if (o) { c->demo_start(o, demo_dir[k], k); v->unk_940 = 1; }
                goto done;
            }
        c->snd_fade(1500, 0);
        char dir[260];
        map_dir(dir, map);
        script_start(dir, 0, 0, 0, 0);                              /* 0x43e070: the map's script */
        if (*m->chain == -1) break;
        v->map = *m->chain;
        *m->chain = -1;
    }
    if (!*GB(int32_t, 0x579cd0)) { *m->hud_color = 0xffffffu; *m->hud_alpha = 0.0f; }
    if (*g_gload.ta_on) {
        const int32_t s = (int8_t)*g_gload.ta_sword;
        if (g_ps->count[s] > 0) g_ps->sword = s;
        *g_gload.ta_sword = (uint8_t)g_ps->sword;
    }
    if (!crt_stricmp((const char *)rec + 4, "s_02\\s_020c\\")) {          /* the last record loaded */
        void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);           /* 0x403680 */
        if (o) o = c->xx_new(o);
        if (o) {
            static const float k[11] = { -55.5f, 0.025f, 60.9f, -55.0f, 0.225f, 60.9f, -54.5f, 3.2f, 60.9f, 90.0f, 90.0f };   /* .rdata
                                          * 0x5304e4 0x52fee8 0x5304e0 0x5304dc 0x5304d8 0x5304e0 0x5304d4 0x5304d0 0x5304e0 0x5304cc ×2 */
            float a[11];
            memcpy(a, k, sizeof a);
            c->xx_setup(o, a);
        }
    }
    gplayer *pl = *g_gload.player;
    if (!pl && !(*m->busy_a + *m->busy_b)) c->place(v, v->spawn_yaw);
    const int32_t cap = ps_item_cap();
    for (int i = 0; i < 73; i++)                                     /* 0x579ac8 .. 0x579bec */
        if (cap < g_ps->count[i]) g_ps->count[i] = cap;
    c->u4c03c0();
    if (pl) {
        ps_auras();                                                 /* 0x44f1b0 */
        hud_set(&g_hud.objs[0], pl->id, 6, pl->stats.hp, pl->stats.max_hp);
        hud_gauge_set();                                            /* 0x44ea80 */
    }
done:
    if (*m->bgm != *GB(int32_t, 0x57a118)) bgm_play(*GB(int32_t, 0x57a118), 1);   /* 0x43df10 */
    g_sys.SleepEx(1, 1);
    g_ps->dirty |= 0x75;                                             /* 0x579ac0 */
    ps_update();                                                     /* 0x42ecf0 */
    rv_clip(*m->znear, *m->zfar);
    if (g_rs->samp[0][D3DSAMP_MIPMAPLODBIAS] != 0) {                 /* the bits of 0.0f */
        g_rs->samp[0][D3DSAMP_MIPMAPLODBIAS] = 0;
        IDirect3DDevice9_SetSamplerState(g_rd->dev, 0, D3DSAMP_MIPMAPLODBIAS, 0);
    }
    if (*m->unk_5676ac) {
        struct { int32_t set; float scale; } p = { *GB(int32_t, 0x57a110), *GB(float, 0x57a114) };
        c->u4d5d90(&p);
        *GB(int32_t, 0x5799cc) = *GB(int32_t, 0x57a110);
    }
    if (crt_stricmp((const char *)*m->maps + 0xe8 * v->map + 4, "demo6\\")) {
        ani_get(13);
        if (g_ps->count[3]) ani_get(17);
        else { ani_get(14); ani_get(15); ani_get(16); }
    }
    return 0;
}

static uint8_t s_music_on;
static uint32_t s_nbgm;
static gbgm *s_bgms;
gbgm_refs g_gbgm = { &s_music_on, &s_nbgm, &s_bgms };
/* PORT-DEBT(bgm-calls, stub, 0x4d50a0): the music's start is not ported — the port's own build plays nothing (its fade:
 * gscr_sys.c music_fade). PORT-DEBT(bgm-missing, stub, 0x43dfa0): an unknown music throws RuntimeError in retail; the port
 * goes on */
static void no_bplay(const gbgm *b, int32_t a, int32_t c) {}
static void no_bmissing(int32_t id) {}
gbgm_calls g_gbgm_calls = { music_fade, no_bplay, no_bmissing };

#else
gbgm_refs g_gbgm;
#endif
/* FUN_0043d1d0 / YSF_004220a0: the music record by id (0: none) */
gbgm *bgm_find(int32_t id)
{
    for (uint32_t i = 0; i < *g_gbgm.nbgm; i++)
        if ((*g_gbgm.bgms)[i].id == id) return &(*g_gbgm.bgms)[i];
    return 0;
}

#ifndef DE_GAME_YSF
/* FUN_0043df10: none playing; the music faded out (3.5 s); then `id` (−1: the map's) started (1024, a) */
void bgm_play(int32_t id, int32_t a)
{
    if (id == -1) id = *GB(int32_t, 0x57a118);
    *g_gmapload.bgm = 0;
    if (*g_gbgm.music_on) g_gbgm_calls.fade(3500);
    if (!id) return;
    const gbgm *b = bgm_find(id);                                   /* 0x43d1d0 */
    if (!b) { g_gbgm_calls.missing(id); return; }
    if (*g_gbgm.music_on) g_gbgm_calls.play(b, 0x400, a);
    *g_gmapload.bgm = id;
}
#endif
