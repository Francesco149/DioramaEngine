/* gmisc.c — GoWndMain2's constructor / opening, GoScript's constructor / set-up / dummy, the bosses' script queue, the
 * map change's start, GoXx sub 31 and GoXx's destructor body. See gmisc.h. x87: every float store retail makes (fstp
 * dword) is wf32(); sums and products at the thread's precision (long double here); .rdata constants as read from the exe
 * (peek.py, %a). */
#include "gmisc.h"
#include "gdtor.h"
#include "gmovie.h"
#include <stdio.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gactnew.h"
#include "geffect.h"
#include "gmgrid.h"
#include "gmitem.h"
#include "gmlist.h"
#include "gmpanel.h"
#include "gscr_scene.h"
#include "gshop.h"
#include "gshopu.h"
#include "gxxnew.h"
#include "rfx.h"
#include "rgoxx.h"
#include "rmenu.h"
#include "rsprite.h"
#include "rterror.h"
#include "rtext.h"
#include "sysapi.h"
#ifdef DE_GAME_YSF
#include "gcache.h"
#include "ysf/stl.h"
#include "ysf/xx3.h"
#endif

static inline float wf32(long double x) { volatile float v = (float)x; return v; }
static inline float rdf(const int32_t *p) { float f; memcpy(&f, p, 4); return f; }
static inline void dies(gobj *o) { o->state |= 2; o->flags &= ~0x80u; }
#ifndef DE_GAME_YSF   /* Felghana: main2_new, boss_script_cmd so far */
static inline void *M(uint32_t off) { return g_rm_menu + off; }

/* ---- the port's own build (rhost binds retail's) */
#include <stdlib.h>
#include "gcache.h"
#include "gdispatch.h"
#include "gwnd.h"
#include "rinput.h"
static uint8_t vt_get10(gobj *o) { return gobj_get10(o); }
/* the port's GoWndMain2 / GoScript deleting destructors 0x49bb40 / 0x491640: gdtor.c main2_delete / script_delete */
static gobj *vt_del_main2(gobj *o, int32_t f) { return main2_delete(o, f); }
static gobj *vt_del_script(gobj *o, int32_t f) { return script_delete(o, f); }
static void vt_up_main2(gobj *o) { main2_update(o); }
static void vt_up_script(gobj *o) { script_update(o); }
static const gobj_vt s_vt_main2 = { vt_get10, vt_del_main2, vt_up_main2 };
static const gobj_vt s_vt_script = { vt_get10, vt_del_script, vt_up_script };
static uint32_t s_main2_seq, s_script_seq;
static uint8_t s_steam_on, s_steam_off, s_ta_mode;
static void *s_lb;                        /* the port has no Steam */
wg_refs g_wg = { &s_main2_seq, &s_vt_main2, &rinput_idx, rinput_slots, &s_script_seq, &s_vt_script, &s_steam_on, &s_steam_off,
                 0, &s_lb, &s_ta_mode };
/* PORT-DEBT(wg-calls, stub, 0x4c03c0): Steam's stat (0x4c03c0) is not ported; the port has no Steam (its presence calls never run); the mirror's release 0x4b9cc0 is not
 * ported (sub 26's surfaces leak in the port's own build); operator delete of sub 7's channel: free() */
static void no_call(void) {}
static void *file_alloc(uint32_t n) { return malloc(n); }
static int32_t file_open_port(gscr_file *f, const char *path) { return aso_open((aso_file *)(void *)f, path); }
static void *no_ctx(const void *key) { return 0; }
static void no_iface(void *i) {}
static int32_t no_board(int32_t map) { return 0; }
static void no_find(int32_t stage) {}
static void no_presence(void *lb, const char *t) {}
static void op_free(void *p) { free(p); }
wg_calls g_wg_calls = { sh_sprite_load, sh_chantext_init, infobar_reset, top_set0, no_call, file_alloc, file_open_port, no_ctx, no_iface,
                        no_board, no_find, no_presence, op_free, rc_release, rc_release, rc_release, no_iface };

/* ================================================================ GoWndMain2 */

#else
wg_refs g_wg;
#endif
/* FUN_0049ba10 / YSF_004c3b90 (thiscall; Felghana: stdcall): GoWndMain2's constructor — GoBase class 23, id (++0x5a1da4 & 0xFFFFFF) | 0x17000000; its vtable
 * (.rdata 0x533a84); +0x160..+0x177 zero (+0x178..+0x17F untouched) */
wg_main2 *main2_new(void *o)
{
    const uint32_t n = ++*g_wg.main2_seq;
    gobase_init(o, 0x17, (n & 0xffffffu) | 0x17000000u);             /* 0x49ba50 → 0x46c310 */
    wg_main2 *w = o;
    ((gobj *)o)->vt = g_wg.main2_vt;
    w->close = 0;
    w->tab = 0;
    w->cur_x = 0;
    w->cur_y = 0;
    w->state = 0;
    w->steps = 0;
    return w;
}
#ifndef DE_GAME_YSF

/* FUN_0049bb60 (thiscall, retn 4): opened on `tab` — +0x164 tab, the cursor from the input slot ([0] [1]); the panels'
 * state by the tab: 0 → 0, 1 → 17, 2 → 21, 4 → 30 (3 and others: unchanged); the sprite set `tab` (0x424af0: retail's
 * switch hands every case its own tab), the channels' font buffer (0x424500); every panel reset — the tabs, the 9- and
 * 8-grids, the 15- / 20- / 12-grids, the counted grids 32 / 24, the flags panel, the save list (from the slot: 1), the
 * load / save panels, the delete panel (with the state), the status panel, the stats panel at (128, 32) texture 11, the
 * info bar (0x416ab0), the top frame (0x40b180, the state); the shade channel 96, 24, 64 × 64 (anchor 2, 0), uv 0..1,
 * mode 0x24041, texture 0x18; the steps 0; Steam's items stat (0x4c03c0) */
void main2_open(wg_main2 *w, int32_t tab)
{
    const wg_calls *c = &g_wg_calls;
    w->tab = tab;
    const ginput *in = &g_wg.in_slots[*g_wg.in_idx];
    w->cur_x = in->cur_x;
    w->cur_y = in->cur_y;
    switch (tab) {                                                    /* .text 0x49bb90 jump table (unsigned: ≤ 4) */
    case 0: w->state = 0; break;
    case 1: w->state = 0x11; break;
    case 2: w->state = 0x15; break;
    case 4: w->state = 0x1e; break;
    default: break;
    }
    c->sprites((uint32_t)tab);                                        /* 0x49bbdd */
    c->font_buf();                                                    /* 0x49bbe5 */
    rm_tabs_reset(M(RM_TABS));                                        /* 0x49bbef → 0x41e650 (0x5a1db0) */
    rm_grid9_reset(M(RM_GRID9));                                      /* 0x49bbf9 → 0x414670 (0x5a25d0) */
    rm_grid8_reset(M(RM_GRID8));                                      /* 0x49bc03 → 0x4152e0 (0x5a3960) */
    rm_grid15_reset(M(RM_GRID15));                                    /* 0x49bc0d → 0x416130 (0x5a4ae8) */
    rm_grid20_reset(M(RM_GRID20));                                    /* 0x49bc17 → 0x412d80 (0x5a6a90) */
    rm_cgrid12_reset(M(RM_CGRID12));                                  /* 0x49bc21 → 0x413930 (0x5a9448) */
    rm_cgrid32_reset(M(RM_CGRID32));                                  /* 0x49bc2b → 0x417b30 (0x5aa680) */
    rm_cgrid24_reset(M(RM_CGRID24));                                  /* 0x49bc35 → 0x419320 (0x5ad658) */
    rm_flags_reset(M(RM_FLAGS));                                      /* 0x49bc3f → 0x410cd0 (0x5afb70) */
    rm_saves_reset(M(RM_SAVES), 1);                                   /* 0x49bc4b → 0x41d300 (0x5b1bf8) */
    rm_panel3a_reset(M(RM_PANEL3A));                                  /* 0x49bc55 → 0x40f710 (0x5b2820) */
    rm_panel3b_reset(M(RM_PANEL3B));                                  /* 0x49bc5f → 0x40fff0 (0x5b2b90) */
    rm_panel2_reset(M(RM_PANEL2), w->state);                          /* 0x49bc70 → 0x40ef00 (0x5b2f00) */
    rm_status_reset(M(RM_STATUS));                                    /* 0x49bc7a → 0x41b4e0 (0x5b31c8) */
    sh_stats_reset(M(RM_STATS), 0x80, 0x20, 0xbu);                    /* 0x49bc8d → 0x41c0f0 (0x5b4478) */
    c->infobar_reset(M(RM_INFOBAR));                                  /* 0x49bc97 */
    c->top_set0(M(RM_TOP), w->state);                                 /* 0x49bca8 */
    rchannel *shade = M(RM_SHADE);                                    /* 0x5b5258 */
    rs_channel_rect(shade, 96.0f, 24.0f, 64.0f, 64.0f, 2, 0);         /* .rdata 0x52ddd4 / 0x52dd24 / 0x52d668 (w, h) */
    rs_channel_uv(shade, 0.0f, 0.0f, 1.0f, 1.0f);                     /* fldz / fld1 */
    rs_channel_mode(shade, 0x24041u);
    rs_channel_tex_id(shade, 0x18u);
    w->steps = 0;
    c->stat_items();                                                  /* 0x49bd24 */
}

/* ================================================================ GoScript */

/* FUN_00490b30 (thiscall): GoScript's constructor — GoBase class 16, id (++0x5a1d44 & 0xFFFFFF) | 0x10000000; its vtable
 * (.rdata 0x53361c); +0x160..+0x20B zero (memset 0xAC); the lock −1 (+0x20C..+0x20F untouched) */
gscr *script_new(void *o)
{
    const uint32_t n = ++*g_wg.script_seq;
    gobase_init(o, 0x10, (n & 0xffffffu) | 0x10000000u);             /* 0x490b70 → 0x46c310 */
    gscr *s = o;
    ((gobj *)o)->vt = g_wg.script_vt;
    memset((uint8_t *)o + 0x160, 0, 0xac);                           /* 0x490b91 _memset */
    s->lock = -1;
    return s;
}

/* FUN_00490bf0 (thiscall, retn 10h): the name copied to +0x164 (unbounded, as retail's inline strcpy); a new 16-byte image
 * handle {−1, 0, 0, 0} (0 when operator new fails — retail then opens through NULL) into +0x160 and `path` opened into it
 * (0x4017b0); a failure: RuntimeError line 81 with 0x80FF0009 whatever the open returned (the path as the text); then n
 * above 16 (unsigned): RuntimeError line 85, E_FAIL (after the open: the handle stays); else the n arguments into +0x1C0 */
void script_setup(gscr *s, const char *path, const char *name, uint32_t n, const uint32_t *args)
{
    const wg_calls *c = &g_wg_calls;
    strcpy(s->name, name);
    gscr_file *f = c->file_new(0x10);                                 /* 0x490c5c */
    if (f) {
        f->id = -1;
        f->data = 0;
        f->unk_08 = 0;
        f->image = 0;
    } else
        f = 0;
    s->file = f;
    if (c->file_open(f, path) < 0) {                                  /* 0x490c9a */
        char msg[300];                                                /* retail's [esp+0x41c] (308 bytes; 0x12C written) */
        rt_format(msg, 0x12c, (int32_t)0x80ff0009u, path, 0);        /* 0x490cb7 → 0x4c3f70 */
        rt_throw(81, ".\\object\\go_script.cpp", msg);                /* 0x490cd5 → 0x4c4420, 0x490cf6 → _CxxThrowException
                                                                       * (__TI1?AVRuntimeError@@) */
    }
    if (n > 0x10) {
        char msg[300];
        rt_format(msg, 0x12c, (int32_t)0x80004005u, path, 0);        /* 0x490d17 → 0x4c3f70 */
        rt_throw(85, ".\\object\\go_script.cpp", msg);                /* 0x490d32 / 0x490d56 */
    }
    if (n) memcpy(s->args, args, 4 * n);                              /* 0x490d73 _memcpy */
}

/* FUN_00490bc0 (thiscall): a scripted exit's stand-in — named "dummy" (.rdata 0x533628: a dword and a word copied), held
 * (+0x18 up), dead (+0x11 |= 2, +0xA0 &= ~0x80) */
void script_dummy(gscr *s)
{
    gobj *o = (gobj *)s;
    memcpy(s->name, "dummy", 6);
    o->hold++;
    dies(o);
}

/* ================================================================ the bosses' script queue */

#endif
/* FUN_0048d520 / YSF_004b25a0 (thiscall, retn 0Ch): a command d (n dwords) into a boss's queue q — by d[0]: 1 the boss dies; 2 on = d[1];
 * 3 act, blend = d[1], d[2], ofs = d[3] (0 under 4 dwords), stop = d[4] (−1 under 5); 4 alpha_rate, alpha = d[1], d[2]
 * (floats); 5 to = d[2..4] (dwords), r = d[5], vel = to − the boss's position (each a float), normalized (0x4039a0), × d[1]
 * (a float; vel[0] and vel[2] as d[1] × v, vel[1] as v × d[1]: the same product); 6 yaw = deg_wrap_rad(d[1]) − π (.rdata
 * 0x5311f8, the double of π's float), f_3c = d[2]; 7 i_44 = d[1]; 9 f_40 = d[1]; others (8 too) nothing. The float copies
 * go through fld / fstp (a signalling NaN comes out quiet) */
void boss_script_cmd(wg_bqueue *q, const int32_t *d, uint32_t n, gobj *boss)
{
    switch (d[0]) {                                                   /* .text 0x48d537 jump table (d[0] − 1 ≤ 8) */
    case 1:
        dies(boss);
        break;
    case 2:
        q->on = d[1];
        break;
    case 3:
        q->act = d[1];
        q->blend = d[2];
        q->ofs = n < 4 ? 0u : (uint32_t)d[3];
        q->stop = n < 5 ? 0xffffffffu : (uint32_t)d[4];
        break;
    case 4:
        q->alpha_rate = wf32(rdf(&d[1]));
        q->alpha = wf32(rdf(&d[2]));
        break;
    case 5: {
        memcpy(&q->to[0], &d[2], 4);
        memcpy(&q->to[1], &d[3], 4);
        memcpy(&q->to[2], &d[4], 4);
        q->r = wf32(rdf(&d[5]));
        const float vx = wf32((long double)q->to[0] - boss->pos[0]);  /* [esp+0x10] */
        const float vy = wf32((long double)q->to[1] - boss->pos[1]);  /* [esp+0x14] */
        const float vz = wf32((long double)q->to[2] - boss->pos[2]);  /* [esp+0x18] */
        q->vel[0] = vx;
        q->vel[1] = vy;
        q->vel[2] = vz;
        vec3_normalize(q->vel, q->vel);                               /* 0x48d60c → 0x4039a0 (its st0 popped) */
        const float s = wf32(rdf(&d[1]));                             /* arg_8's slot */
        q->vel[0] = wf32((long double)s * q->vel[0]);
        q->vel[1] = wf32((long double)q->vel[1] * s);
        q->vel[2] = wf32((long double)s * q->vel[2]);
        break;
    }
    case 6:
        q->yaw = wf32((long double)deg_wrap_rad(rdf(&d[1])) - 0x1.921fb6p+1);   /* 0x48d644 → 0x445700; .rdata 0x5311f8 */
        q->f_3c = wf32(rdf(&d[2]));
        break;
    case 7:
        q->i_44 = d[1];
        break;
    case 9:
        q->f_40 = wf32(rdf(&d[1]));
        break;
    default:
        break;
    }
}
#ifndef DE_GAME_YSF

/* ================================================================ the map change's start */

/* FUN_0043dcb0 (cdecl): with Steam up (0x56eeac, not 0x56eeae): its rich presence cleared ([[ctx + 0x14] + 0x28]); with
 * the leaderboards object and a map other than 1, 5, 7, 41: a time attack (0x578c10 == 1) finds the map's stage's
 * leaderboard (0x43d080 → 0x49ebe0), else the presence "Story Mode - <Standard | Catastrophe> - <Normal | Hard | Nightmare
 * | Unknown>" (0x4c10d0). Then a change already pending (next_map non-zero) and force 0: E_FAIL; else the frame flags |= 3,
 * next_map = map, the scripts halted (0x5a1d40 = 1), the visit's mode emptied (its first byte only) — 0 */
int32_t map_change_start(int32_t map, int32_t force)
{
    const wg_refs *g = &g_wg;
    const wg_calls *c = &g_wg_calls;
    if (*g->steam_on && !*g->steam_off) {
        const uint8_t *ctx = c->steam_ctx(g->steam_key);              /* 0x43dceb */
        void *iface;
        memcpy(&iface, ctx + 0x14, sizeof iface);
        c->presence_clear(iface);                                     /* 0x43dcfc */
        if (*g->lb && map != 1 && map != 5 && map != 7 && map != 0x29) {
            if (*g->ta_mode == 1)
                c->lb_find(c->map_board(map));                        /* 0x43dd39, 0x43dd3f */
            else {
                char mode[32], kind[32], diff[32], text[128];         /* retail's var_A4, var_C4, var_E4, Buffer */
                strcpy(mode, "Story Mode");                           /* .rdata 0x530134 */
                strcpy(kind, "Standard");                             /* .rdata 0x530128 */
                if (*g_ps_catastrophe > 0) strcpy(kind, "Catastrophe"); /* aCatastrophe (12 bytes copied) */
                strcpy(diff, "Unknown");                              /* .rdata 0x530120 */
                const int32_t dl = g_ps->difficulty;                 /* 0x579c2c */
                if (dl == 0) strcpy(diff, "Normal");                  /* .rdata 0x530118 */
                else if (dl == 1) strcpy(diff, "Hard");               /* .rdata 0x530110 */
                else if (dl == 2) strcpy(diff, "Nightmare");          /* .rdata 0x530104 */
                sprintf(text, "%s - %s - %s", mode, kind, diff);      /* aSSS_0; 0x43de50 _sprintf (CRT) */
                c->presence_set(*g->lb, text);                        /* 0x43de63 (the object re-read) */
            }
        }
    }
    gvisit *v = g_gload.visit;
    if (!force && v->next_map) return (int32_t)0x80004005u;
    *g_gframe.flags |= 3u;
    v->next_map = map;
    *g_gload.unk_5a1d40 = 1;
    v->mode[0] = 0;                                                   /* `mov byte ptr [0x5798e0], 0` (IDA shows a dword) */
    return 0;
}

#endif
/* ================================================================ GoXx sub 31 */

#define K256 0x1.45f306p+5                /* .rdata 0x52f8c0 (double)(float)(256 / 2π) */
#define TWO_PI 0x1.921fb6p+2              /* .rdata 0x52c0a0 (double)(float)2π */

/* FUN_004ad210 / YSF_004f12c0 (thiscall): GoXx sub 31 (35 there), the plunge attack's trail (+0x160 the player, 0x4a26a0). Unfrozen (0x577d07) on a
 * whole sub-step: the player on the ground — it dies; else one drifting particle (sub 0, 0x4a1390): image texture 373
 * (0x578634), mode 0x46C1, layer 9 under water (+0x46E) else 11, colour 0xFFFFFFFF, keys 5 / 14, alpha keys 0.5, 1, 0.5,
 * 0; the point half a unit out along the yaw (the 256-step table by ftol(yaw × 256/2π)) from the player, 0.85 lower
 * (each a float, once); each particle: q = random_f × 0.25 + 0.05 (each a float), depth −q/4, sizes q/2, q, 0.75 q, q/2;
 * the pool's slot and the constructor (a full pool: nothing more); a direction random_f × 2π (a float) through the table,
 * vel (c × 0.005, 0.02, s × 0.005), the point + (random_f × 0.13 (from 0.13 − 0) + 0) × (c, s) in x / z; end
 * random_mod(3) + 20; delay the loop's counter. Retail's loop steps its counter by 2 while below 2: one particle */
void xx_plunge_update(gxx *o)
{
    if (*g_gxx.paused || !*g_gxx.whole) return;                      /* 0x577d07 / 0x578c01 */
    const gplayer *p = *(gplayer *const *)o->u.raw;
    if (p->on_ground) {
        dies((gobj *)o);
        return;
    }
    gxx_drift_spec sp;                                                /* [esp+0x1C], 0x6C bytes */
    memset(&sp, 0, sizeof sp);                                        /* 0x4ad290 _memset */
    const int32_t k = crt_ftol((long double)p->yaw * K256);           /* 0x4ad2e6 __ftol2_sse */
#ifdef DE_GAME_YSF
    sp.key = (uint32_t)(uintptr_t)g_imgtex[429];                     /* 0x59414c */
#else
    sp.key = (uint32_t)(uintptr_t)g_imgtex[373];                     /* 0x578634 = 0x578060 + 4·373 */
#endif
    sp.mode = 0x46c1u;
    sp.rgba = 0xffffffffu;
    sp.layer = p->under ? 9u : 11u;                                   /* 2·(under == 0) + 9 */
    const float px = p->pos[0], pz = p->pos[2];
    float A = px, B = p->pos[1], C = pz;                              /* [esp+0x10] / [esp+0x14] / [esp+0x18] */
    const float c0 = g_cos256[(uint32_t)k & 0xffu];                   /* [esp+0xc] */
    A = wf32((long double)c0 * 0.5 + A);                              /* .rdata 0x52dab8 */
    const float s0 = g_cos256[((uint32_t)k - 64u) & 0xffu];
    C = wf32(0.5 * (long double)s0 + C);
    B = wf32((long double)B - 0x1.b33334p-1);                         /* .rdata 0x5311c8 (double)0.85f */
    for (uint32_t i = 0; i < 2; i += 2) {
        float q = wf32((long double)random_f() * 0.25);              /* 0x4ad345 → 0x4290a0; .rdata 0x52ec78 */
        q = wf32((long double)q + 0x1.99999ap-5);                    /* .rdata 0x52fea0 (double)0.05f */
        sp.depth = wf32(-0.25 * (long double)q);                      /* .rdata 0x5334a0 */
        sp.k1 = 5.0f;                                                 /* .rdata 0x5312dc */
        sp.k2 = 14.0f;                                                /* .rdata 0x532a40 */
        const float h = wf32(0.5 * (long double)q);
        sp.size[0] = h;
#ifdef DE_GAME_YSF
        sp.size[1] = wf32((long double)q * 5.0);
#else
        sp.size[1] = q;
#endif
        sp.size[2] = wf32((long double)q * 0.75);                     /* .rdata 0x52f928 */
        sp.size[3] = h;
        sp.alpha[0] = 0.5f;                                           /* .rdata 0x52c64c */
        sp.alpha[1] = 1.0f;
        sp.alpha[2] = 0.5f;
        void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);         /* 0x4ad3d5 → 0x403680 (0x559f78) */
        /* (retail's EH frame frees the slot if the constructor throws: PORT-DEBT ctor-unwind, as gxxnew.c's) */
        gxx *x = slot ? xx_new(slot) : 0;                             /* 0x4ad3ef → 0x4a12e0 */
        if (!x) return;
        const float a = wf32((long double)random_f() * TWO_PI);      /* 0x4ad40d */
        const int32_t j = crt_ftol((long double)a * K256);            /* 0x4ad426 */
        sp.vel[0] = g_cos256[(uint32_t)j & 0xffu];
        sp.vel[2] = g_cos256[((uint32_t)j - 64u) & 0xffu];
        sp.vel[1] = 0x1.47ae14p-6f;                                   /* .rdata 0x52fec8 (0.02f) */
        const long double r = random_f();                             /* 0x4ad45b */
        const float w = wf32(0x1.0a3d7p-3 - 0.0);                     /* .rdata 0x534cc8 (double)0.13f, − fldz */
        const float d0 = wf32(r * w);
        const float dist = wf32(0.0L + d0);
        sp.pos[0] = wf32((long double)dist * sp.vel[0] + A);
        sp.pos[2] = wf32((long double)dist * sp.vel[2] + C);
        sp.pos[1] = B;
        sp.vel[0] = wf32((long double)sp.vel[0] * 0x1.47ae14p-8);    /* .rdata 0x531470 (double)0.005f */
        sp.vel[2] = wf32((long double)sp.vel[2] * 0x1.47ae14p-8);
        const uint32_t m = random_mod(3);                             /* 0x4ad4d0 → 0x47e840 */
        long double e = (long double)(int32_t)m;                      /* fild; negative: + 2^32 (.rdata 0x52dd58) */
        if ((int32_t)m < 0) e += 0x1p32;
        sp.end = wf32(e + 20.0);                                      /* .rdata 0x52fbd8 */
        sp.delay = i;
        xx_drift_setup(x, &sp);                                       /* 0x4ad4ff → 0x4a1390 */
    }
}
/* ================================================================ GoXx's destructor body */

static inline void *ptr_at(gxx *o, uint32_t off) { void *p; memcpy(&p, (uint8_t *)o + off, sizeof p); return p; }
static inline void ptr_clear(gxx *o, uint32_t off) { memset((uint8_t *)o + off, 0, sizeof(void *)); }
/* a new[] block at off freed (retail's delete[] 0x4f5e66: g_sys.delete_arr, rhost: retail's) and the field zeroed */
static void free_arr(gxx *o, uint32_t off)
{
    void *p = ptr_at(o, off);
    if (p) {
        g_sys.delete_arr(p);
        ptr_clear(o, off);
    }
}

#ifdef DE_GAME_YSF
#define DTOR_DELETE(p) g_stl_calls.op_delete(p)
#define DTOR_RELEASE(m, p, l) rc_release(p, l)
#define DTOR_BANNER 0x16c
#else
#define DTOR_DELETE(p) g_wg_calls.op_delete(p)
#define DTOR_RELEASE(m, p, l) g_wg_calls.m(p, l)
#define DTOR_BANNER 0x170
#endif

/* FUN_004a2a00 / YSF_004e2650 (thiscall): GoXx's destructor — its vtable (.rdata 0x534584); by the sub (.text 0x4a2c70 index bytes →
 * 0x4a2a4f's table): 1 not landed (+0x186 zero): the airborne count (0x5b8fa0) down; 2 the blocks +0x1B4, +0x1B8 freed; 4
 * +0x1B4; 7 the channel +0x19C released (0x402390) — and, re-read, released again and deleted — then +0x1A0 freed; 8 the
 * texture +0x1B8 released (0x4dc450, list 0); 11 the block +0x168 freed, the two objects +0x16C / +0x170 their +0x18 hold
 * down and dropped; 13 +0x160 freed; 14 the texture +0x170 released (0); 16 +0x178 freed; 21 +0x174 freed; 25 the
 * texture +0x160 released (list 1); 26 the mirror's surfaces (0x4b9cc0 on +0x160); the rest nothing. Then the sub's live
 * count (0x5b8fa8 [sub]) down, GoBase's vtable (.rdata 0x52f810). EAX the sub (movzx) */
uint32_t xx_dtor(gxx *o)
{
#ifndef DE_GAME_YSF
    const wg_calls *c = &g_wg_calls;
#endif
    ((gobj *)o)->vt = g_gxxnew.vt_xx;
    switch (o->sub) {
    case 1:
        if (!o->u.raw[0x26]) --*g_gxx.airborne;                      /* +0x186 */
        break;
    case 2:
        free_arr(o, 0x1b4);                                           /* 0x4a2a78 */
        free_arr(o, 0x1b8);                                           /* 0x4a2a95 */
        break;
    case 4:
        free_arr(o, 0x1b4);                                           /* 0x4a2ab7 */
        break;
    case 7: {
        gchan *ch = ptr_at(o, 0x19c);
        if (ch) {
            chan_release(ch);                                         /* 0x4a2ad4 → 0x402390 */
            gchan *ch2 = ptr_at(o, 0x19c);                            /* (re-read) */
            if (ch2) {
                chan_release(ch2);                                    /* 0x4a2ae5: a second time */
                DTOR_DELETE(ch2);                                    /* 0x4a2aeb */
                ptr_clear(o, 0x19c);
            }
        }
        free_arr(o, 0x1a0);                                           /* 0x4a2b08 */
        break;
    }
    case 8: {
        void *t = ptr_at(o, 0x1b8);
        if (t) {
            DTOR_RELEASE(release8, t, 0);                                        /* 0x4a2b2b */
            ptr_clear(o, 0x1b8);
        }
        break;
    }
    case 11:
        free_arr(o, 0x168);                                           /* 0x4a2b49 */
        for (uint32_t off = 0x16c; off < 0x174; off += 4) {
            uint8_t *h = ptr_at(o, off);
            if (h) {
                int32_t v;
                memcpy(&v, h + 0x18, 4);
                v = (int32_t)((uint32_t)v + 0xffffffffu);             /* `add [eax+18h], ebp` (ebp −1) */
                memcpy(h + 0x18, &v, 4);
                ptr_clear(o, off);
            }
        }
        break;
    case 13:
        free_arr(o, 0x160);                                           /* 0x4a2b89 */
        break;
    case 14: {
        void *t = ptr_at(o, DTOR_BANNER);
        if (t) {
            DTOR_RELEASE(release14, t, 0);                                       /* 0x4a2ba5 */
            ptr_clear(o, DTOR_BANNER);
        }
        break;
    }
    case 16:
        free_arr(o, 0x178);                                           /* 0x4a2bc0 */
        break;
    case 21:
        free_arr(o, 0x174);                                           /* 0x4a2bdb */
        break;
    case 25: {
        void *t = ptr_at(o, 0x160);
        if (t) {
            DTOR_RELEASE(release25, t, 1);                                       /* 0x4a2bf8 */
            ptr_clear(o, 0x160);
        }
        break;
    }
    case 26:
#ifdef DE_GAME_YSF
        yxx_mirror_release(o);
#else
        c->mirror_free(o->u.raw);                                     /* 0x4a2c0e */
#endif
        break;
    default:
        break;
    }
    const uint32_t sub = o->sub;                                      /* re-read (movzx) */
    g_fxnew.xx_live[sub] += 0xffffffffu;                             /* 0x5b8fa8 [sub] (`add [..], ebp`) */
    ((gobj *)o)->vt = g_fxnew.vt_base;                                /* 0x52f810 */
    return sub;
}
#ifndef DE_GAME_YSF

/* FUN_0040b180 (thiscall, retn 4): the top frame's state (+0) set, its dirty flag (+0xB4) 1; its channel (+8) mode 0x24041
 * (a tail jmp into 0x4248b0) */
uint32_t top_set0(void *top, int32_t st)
{
    uint8_t *t = top;
    memcpy(t, &st, 4);
    t[0xb4] = 1;
    return rs_channel_mode((rchannel *)(t + 8), 0x24041);
}
#endif
