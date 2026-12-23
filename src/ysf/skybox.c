/* ysf/skybox.c — see skybox.h. */
#include "skybox.h"
#include <string.h>
#include "../gcache.h"
#include "../geffect.h"
#include "../gmovie.h"
#include "../gscr_scene.h"
#include <stdlib.h>
#include "../crt.h"
#include "../d3dbuf.h"
#include "../drawlist.h"
#include "../fild.h"
#include "../gfile.h"
#include "../gload.h"
#include "../gmath.h"
#include "../gpath.h"
#include "../gwnddialognew.h"
#include "../gboot.h"
#include "../mbcs.h"
#include "../rdevice.h"
#include "../rscene.h"
#include "../rstate.h"
#include "../rterror.h"
#include "../rview.h"
#include "../rxform.h"
#include "../sysapi.h"
#include "../system.h"
#include "../unpack.h"
#include "mesh.h"
#include "scene.h"
#include "sprite.h"
#include "audio.h"
#include "gstats.h"

ysky_refs g_ysky;
ysky_calls g_ysky_calls;
static char *rchr(char *s, unsigned c) { return (char *)mbcs_rchr((const unsigned char *)s, c); }
#define G g_ysky
#define K g_ysky_calls

/* YSF_004be660: the sky's destructor — its six textures (+0x178) let go */
void ysky_dtor(gobj *s)
{
    s->vt = g_gscr_scene.vt_sky;
    void **t = (void **)((uint8_t *)s + 0x178);
    for (int i = 0; i < 6; i++) rc_release(t[i], 0);
    s->vt = G.vt_base;
}

/* YSF_004be640: … and its deletion */
gobj *ysky_delete(gobj *s, int32_t f)
{
    ysky_dtor(s);
    if (f & 1) pool_free((gpool *)&g_gobj.pool[GP_SKYBOX], s);
    return s;
}

/* YSF_004bf3f0: Steam's first interface (Ys VI 0x498670) */
void *ysteam_first(void) { return *(void **)(*G.steam_ctx)(G.steam_key); }

/* FUN_00498350 / YSF_004bf440: GoWndDemo's constructor; the banks' fade without a time of its own */
gwnddemo *ydemo_new(void *o)
{
    const uint32_t n = ++*G.demo_seq;
    gobase_init(o, 20, (n & 0xffffffu) | 0x14000000u);
    gwnddemo *w = o;
    ((gobj *)o)->vt = G.vt_demo;
    rs_channel_reset(&w->side_l);
    rs_channel_reset(&w->side_r);
    memset(&w->end_req, 0, 0x10c);
    *G.demo_on = 1;
    ybanks_fade(1);
    G.fx->rank = 0.0f;
    G.fx->extra = 0.0f;
    G.fx->rank_on = 0;
    G.fx->extra_on = 0;
    return w;
}

/* FUN_004986b0 / YSF_004bf530: the destructor — a title: its picture, its mesh killed; a movie: the movie object */
void ydemo_dtor(gwnddemo *w)
{
    ((gobj *)(void *)w)->vt = G.vt_demo;
    if (w->state == 0) {
        rc_release(w->pic, 0);
        gobj *m = (gobj *)(uintptr_t)w->t0;
        if (m) {
            m->state |= 2;
            m->flags &= ~0x80u;
        }
    } else if (w->state == 1 && w->pic) {
        mv_release(w->pic);
        K.op_delete(w->pic);
        w->pic = 0;
    }
    ((gobj *)(void *)w)->vt = G.vt_base;
}

/* FUN_00498920 / YSF_004bf510 */
gobj *ydemo_delete(gobj *o, int32_t f)
{
    ydemo_dtor((gwnddemo *)(void *)o);
    if (f & 1) pool_free(&g_gobj.pool[GP_WNDDEMO], o);
    return o;
}

/* FUN_00498440 / YSF_004bf620: the map that follows */
void ydemo_map_set(gwnddemo *w, const char *map)
{
    const uint16_t *r = map_find(map, 1);
    if (r) w->map = *r;
}

/* FUN_00498940 / YSF_004bf640: the window's end, once — the fade to its map, from white to the first scene's. The entrance's record is retail's own frame, only
 * +0xC .. +0x14 written (the rest: the dead stack, zeroed) */
void ydemo_end(gwnddemo *w)
{
    if (w->ended) return;
    uint8_t rec[0x64];
    memset(rec, 0, sizeof rec);
    w->ended = 1;
    const uint16_t *m = map_find("s_00\\s_0000\\", 1);
    if (m && w->map == (int32_t)*m) {
        G.flash->rgb = 0xffffffu;
        G.flash->rgb2 = 0;
    }
    G.flash->alpha = 0.0f;
    G.flash->target = 1.0f;
    G.flash->pending_map = w->map;
    memcpy(G.flash->spawn, rec, sizeof rec);
}

/* YSF_004bf6e0 (Ys VI title_run): the run starts — the achievement of the second-lowest difficulty's double setting, the new game's block, the window's end */
void ytitle_run(void)
{
    if ((*G.steam_on || *G.galaxy_on) && *G.diff == 0 && *G.rush == 1 && *G.very_easy == 1 && *G.inferno == 0) K.achieve(2);
    ygame_reset();
    gwnddemo *d = (gwnddemo *)g_gobj.pool[GP_WNDDEMO].live[0];
    if (!d) return;
    ydemo_end(d);
    ymusic_fade(1500);
}

static void pick(uint8_t diff, uint8_t rush, uint8_t very_easy, uint8_t inferno)
{
    *G.diff = diff;
    *G.rush = rush;
    *G.very_easy = very_easy;
    *G.inferno = inferno;
    if (*G.attack == 1) {
        *G.ps_rush = 0;
        *G.ps_half = 0;
        *G.ps_inferno = 0;
        *G.title_mode = 2;
    } else ytitle_run();
}
void ytitle_diff0(void) { pick(0, 1, 1, 0); }                          /* YSF_004bf750 */
void ytitle_diff1(void) { pick(0, 1, 0, 0); }                          /* YSF_004bf7a0 */
void ytitle_diff2(void) { pick(0, 0, 0, 0); }                          /* YSF_004bf7f0 */
void ytitle_diff3(void) { pick(1, 0, 0, 0); }                          /* YSF_004bf830 */
void ytitle_diff4(void) { pick(2, 0, 0, 0); }                          /* YSF_004bf880 */
void ytitle_diff5(void) { pick(2, 0, 0, 1); }                          /* YSF_004bf8d0 */

/* FUN_00498470 / YSF_004bf920: Cancel — the main menu again */
void ytitle_back(void)
{
    *G.title_mode = 0;
    G.fx->rank_on = 0;
    G.fx->extra_on = 0;
}

/* FUN_00498490 / YSF_004bf940: New Game — the difficulties */
void ytitle_new(void)
{
    *G.row = 0;
    *G.attack = 0;
    *G.title_mode = 1;
    G.fx->rank_on = 1;
}

/* FUN_004984b0 / YSF_004bf960: a time attack — its difficulties */
void ytitle_ta(void)
{
    *G.story = 0;
    *G.rush = 0;
    *G.very_easy = 0;
    G.fx->extra_on = 1;
    *G.row = 2;
    *G.attack = 1;
    *G.title_mode = 1;
}

/* YSF_004bf990: the story's time attack: the stages at once */
void ytitle_ta_story(void)
{
    G.fx->extra_on = 1;
    G.fx->rank_on = 0;
    *G.row = 2;
    *G.attack = 0;
    *G.title_mode = 2;
    *G.story = 1;
}

/* YSF_004bf9c0: Achievements — Steam's overlay (the interface's slot 0x70); the row after the time attack's */
void ytitle_ach(void)
{
    if (!*G.steam_on || *G.steam_off) return;
    void *f = ysteam_first();
    typedef void __attribute__((thiscall)) open_fn(void *o, const char *page);
    ((open_fn *)(*(void ***)f)[0x70 / 4])(f, "Achievements");
    *G.row = 2;
    if (ta_unlocked()) ++*G.row;
}

/* FUN_004984d0 / YSF_004bfd10: Exit */
void ytitle_quit(void) { K.PostMessageA(*G.hwnd, WM_CLOSE, 0, 0); }

/* ---- the sky */
static inline float yf32(long double x) { volatile float v = (float)x; return v; }

/* the faces: the unit box's at the sky's size */
static void faces_set(ysky *s, int all)
{
    for (int i = 0; i < 24; i++) {
        const float k = s->size;
        for (int j = 0; j < 3; j++) s->face[i / 4][i % 4][j] = yf32((long double)G.faces[72 * all + 3 * i + j] * k);
    }
}

/* YSF_004be6e0: the sky's set-up — the name with .sbx, "<name>.z" unpacked (missing: RuntimeError): the size, the vertices' two dwords, +0x16C, six textures' names (80 bytes
 * each, beside the name's directory); two layers with their speeds, or the box's six faces */
void ysky_setup(void *o, const char *name)
{
    ysky *s = o;
    char path[264], dir[80], file[80], names[6][80];
    strcpy(s->name, name);
    char *dot = rchr(s->name, '.');
    if (!dot) dot = s->name + strlen(s->name);
    strcpy(dot, ".sbx");
    sprintf(path, "%s.z", s->name);
    unpack_buf u = { 0, 0 };
    const uint8_t *p = unpack_load(&u, path);
    if (!p) {
        char msg[300];
        rt_format(msg, sizeof msg, (int32_t)0x80ff0009u, path, 0);
        rt_throw(101, ".\\object\\go_skybox.cpp", msg);
    }
    memcpy(&s->size, p + 16, 16);
    memcpy(names, p + 32, sizeof names);
    scene_file_free(&u);
    if (s->box) {
        s->n = 6;
        faces_set(s, 1);
    } else {
        s->n = 2;
        faces_set(s, 0);
        s->speed[0] = 7.5e-05f;                                        /* .rdata 0x564084 .. 0x564070 */
        s->speed[1] = 0.000125f;
        s->speed[2] = 0.000175f;
        s->speed[3] = 0.000225f;
        s->speed[4] = 0.000275f;
        s->speed[5] = 0.000325f;
    }
    strcpy(dir, name);
    path_slashes(dir);
    char *q = rchr(dir, '\\');
    if (q) q[1] = 0;
    else sprintf(dir, "%s\\", name);
    for (int i = 0; i < 6; i++) {
        strcpy(file, dir);
        strcat(file, names[i]);
        s->tex[i] = rc_tex_load(file, 25, 1, 2, NULL, 1);
    }
}

/* YSF_004beb50: a script's layers: n (6 at most), the speeds, the faces anew */
void ysky_layers(uint32_t box, uint32_t n, void *o, float a, float b, float c, float d, float e, float f)
{
    ysky *s = o;
    s->box = box;
    s->n = n > 6 ? 6 : n;
    const float v[6] = { a, b, c, d, e, f };
    memcpy(s->speed, v, sizeof v);
    faces_set(s, box != 0);
}

/* YSF_004bf000 (Ys VI sky_update 0x4981a0): the layers scrolled a whole sub-step; at the camera's subject, drawn at once or through the draw list */
void ysky_update(ysky *s)
{
    if (*G.no_sky) return;
    if (*G.whole)
        for (int i = 0; i < 6; i++) s->scroll[i] = (float)((long double)s->speed[i] + s->scroll[i]);
    if (!*G.follow) return;
    memcpy(&s->world._41, G.subj, 12);
    if (!(G.overlay[0] | G.overlay[1])) { ysky_draw(NULL, s); return; }
    drawrec_cb *r = draw_alloc(5, 0, 36);
    if (!r) return;
    const float dx = yf32((long double)g_view->eye[0] - s->world._41);
    const float dy = yf32((long double)g_view->eye[1] - s->world._42);
    const float dz = yf32((long double)g_view->eye[2] - s->world._43);
    r->h.key0 = (int32_t)(g_rspecial->seq++ & 0xffffffu);
    r->h.key1 = crt_ftol(((long double)dy * dy + (long double)dx * dx + (long double)dz * dz) * x87_rt(10000.0L));   /* .rdata 0x563408 */
    r->fn = (void (*)(drawrec *, uint32_t))(uintptr_t)G.cb_sky;
    r->arg = (uint32_t)(uintptr_t)s;
}

/* YSF_004bf180 (Ys VI sky_draw 0x498010): a strip a layer, its u from the scroll to the scroll + 1 */
void ysky_draw(void *rec, ysky *s)
{
    (void)rec;
    struct { float p[3]; uint32_t d[2]; float u, v; } q[4];
    for (int i = 0; i < 4; i++) {
        q[i].d[0] = s->vd[0];
        q[i].d[1] = s->vd[1];
        q[i].v = (float)(i & 1);
    }
    if (g_rs->mode != 0x8441u) rs_select(0x8441u);
    rs_upload_world(&s->world);
    d3dvbuf *vb = rs_bind_vb_quads_vs3();
    for (uint32_t k = 0; k < s->n; k++) {
        for (int i = 0; i < 4; i++) memcpy(q[i].p, s->face[k][i], 12);
        q[0].u = q[1].u = yf32((long double)s->scroll[k] + x87_rt(0.0L));
        q[2].u = q[3].u = yf32((long double)s->scroll[k] + 1.0);
        if (g_rs->tex[0] != (uint32_t)(uintptr_t)s->tex[k]) {
            g_rs->tex[0] = (uint32_t)(uintptr_t)s->tex[k];
            IDirect3DDevice9_SetTexture(g_rd->dev, 0, s->tex[k]);
        }
        uint32_t start;
        if (!d3dvbuf_put(vb, q, 4, &start)) continue;
        rs_set_indices_1();
        IDirect3DDevice9_DrawIndexedPrimitive(g_rd->dev, D3DPT_TRIANGLESTRIP, (INT)start, 0, 4, 0, 2);
    }
}

/* ---- the title and the movies in GoWndDemo (Ys VI: gwnddemo.c) */
static void die(void *o) { ((gobj *)o)->state |= 2; ((gobj *)o)->flags &= ~0x80u; }
void title_rank(const void *w) { K.rank(w); }                          /* until rtitle.c's is ported (0x4e1f20) */

/* YSF_004bf5f0: the window's update, by its state */
void ydemo_update(gwnddemo *w)
{
    if (!w->state) ytitle_step(w);
    else if (w->state == 1) ymovie_step(w);
}

static int steam_up(void) { return *G.steam_on && !*G.steam_off; }
static int has_ach(void)                                               /* the stats' slot 0x44 */
{
    if (!steam_up()) return 0;
    void *o = *(void **)(*G.steam_ctx)(G.steam_key2);
    return (*(uint8_t (__attribute__((thiscall)) *const **)(void *))o)[0x44 / 4](o) != 0;
}

/* the pause menu opened from the title: a page (Ys VI's main2_open) */
static void page_open(int32_t tab, int32_t state, int32_t spr)
{
    if (g_gobj.pool[GP_WNDMAIN2].n || g_gobj.pool[GP_WNDSHOP2].n) return;
    wg_main2 *m = pool_alloc((gpool *)&g_gobj.pool[GP_WNDMAIN2], 0);
    if (m) m = main2_new(m);
    if (!m) return;
    const int32_t *in = (const int32_t *)(const void *)&G.in_slots[*G.in_idx];
    m->tab = tab;
    m->cur_x = in[0];
    m->cur_y = in[1];
    m->state = state;
    yspr_load(spr);
    yspr_text_init();
    K.m2_a();
    K.m2_b();
    K.m2_c();
    K.m2_d();
    K.m2_e();
    K.m2_f(11, 114, 38);
    K.m2_g(1);
    K.m2_h();
    K.m2_i();
    K.m2_j(m->state);
    K.m2_k();
    K.m2_l();
    K.m2_m();
    K.m2_n();
    K.m2_o();
    K.m2_p();
    *G.m2_state = m->state;
    *G.m2_on = 1;
    *G.m2_mode = 0x24041;
    m->steps = 0;
}

/* YSF_004bfa10: Load Game */
void ytitle_load(void)
{
    *G.row = 1;
    page_open(2, 8, 2);
}

/* YSF_004bfb70: Options (its row after the time attack's and the achievements') */
void ytitle_options(void)
{
    const int ach = has_ach();
    *G.row = (uint8_t)(ta_unlocked() + 2 + ach);
    page_open(4, 17, 4);
}

/* a side channel off 4:3: the sprite's look */
static void side_look(rchannel *c, float u0, float u1, uint32_t tex)
{
    c->u0 = u0;
    c->v0 = 0.0f;
    c->u1 = u1;
    c->v1 = 0.75f;
    c->mode = 0x20001;
    c->tex = g_rs_sprite_tex[tex];
}

/* YSF_004bfd30 (Ys VI title_start 0x499520): the title: its map, the picture, the menu (back from a time attack: its stages), "Release\data.no" beside the exe (Very Easy and Inferno
 * offered), the side strips off 4:3, the backdrop mesh */
void ytitle_start(gwnddemo *w)
{
    w->state = 0;
    const uint16_t *rec = map_find("s_11\\s_1112\\", 1);
    if (rec) w->map = *rec;
    w->w = 0;
    w->pic = rc_tex_load("data\\image\\title_000.dds", 23, 1, 2, NULL, 1);
    if (*G.title_mode == 3) {
        *G.story = 0;
        *G.rush = 0;
        *G.very_easy = 0;
        G.fx->extra_on = 1;
        *G.row = 2;
        *G.attack = 1;
        *G.ps_rush = 0;
        *G.ps_half = 0;
        *G.ps_inferno = 0;
        *G.title_mode = 2;
    } else *G.title_mode = 0;
    char path[264];
    K.GetModuleFileNameA(NULL, path, 260);
    strcpy(rchr(path, '\\') + 1, "Release\\data.no");
    void *f = K.fopen(path, "r");
    w->unk_2bb = f != NULL;
    if (f) K.fclose(f);
    if (rs_aspect_x(0) != 1.0) {
        yspr_load(0);
        const uint32_t tex = rs_aspect_x(0) < 1.21 ? 0x39 : 0x38;   /* 0x5bdd7c, 0x5bdd78 */
        const float h = fild_u32(g_rd->pp.BackBufferHeight);
        rs_channel_rect(&w->side_l, 0.0f, 0.0f, yf32(rs_fit_x(0.0, 2, 0)), h, 573, 0);
        side_look(&w->side_l, 0.0f, tex == 0x39 ? 0.1015625f : 0.16796875f, tex);
        const double a = rs_fit_x(640.0, 3, 0);
        const float rw = yf32((long double)a - rs_fit_x(640.0, 2, 0)), rx = yf32(rs_fit_x(640.0, 2, 0));
        rs_channel_rect(&w->side_r, rx, 0.0f, rw, h, 573, 0);
        side_look(&w->side_r, tex == 0x39 ? 0.8984375f : 0.83203125f, 1.0f, tex);
    }
    K.pics_free();
    mem_trim();
    void *o = pool_alloc((gpool *)&g_gobj.pool[GP_MESH], 0);
    if (o) o = mesh_new(o);
    w->t0 = (uint32_t)(uintptr_t)o;
    if (!o) return;
    const float zero[3] = { 0.0f, 0.0f, 0.0f }, one[3] = { 1.0f, 1.0f, 1.0f };
    ymesh_setup(o, zero, "data\\map\\s_00\\s_0000\\s_0000.ymo", zero, one, 0, 0, 0, "", NULL, NULL);
}

static void add(rdialog *d, const char *s, const void *fn) { dialog_add(d, s, (uint32_t)(uintptr_t)fn); }
static rdialog *title_dialog(float y)
{
    rdialog *d = pool_alloc((gpool *)&g_gobj.pool[GP_WNDDIALOG], 0);
    if (d) d = dialog_new(d);
    if (!d) return NULL;
    const float at[2] = { 320.0f, y };
    dialog_setup(d, at, "<nocount>                 ", 0);
    d->frameless = 1;
    return d;
}

/* YSF_004c0680 (Ys VI demo_title_step 0x499cb0): the title's step: the menu for its mode, the draw */
void ytitle_step(gwnddemo *w)
{
    if (!w->ended) {
        if (w->end_req) ydemo_end(w);
        if (!*G.paused && *G.whole && w->h == 0 && G.flash->alpha == G.flash->target && !g_gobj.pool[GP_WNDDIALOG].n && !g_gobj.pool[GP_WNDMAIN2].n) {
            rdialog *d;
            if (*G.title_mode == 2) {
                if (!g_gobj.pool[GP_WNDZZZ].n) {
                    void *z = pool_alloc((gpool *)&g_gobj.pool[GP_WNDZZZ], 0);
                    if (z) z = K.zzz_new(z);
                    if (z) K.zzz_open(z);
                }
            } else if (*G.title_mode == 1) {
                static const int32_t ys[2][5] = { { 340, 340, 340, 320, 300 }, { 320, 320, 320, 300, 280 } };
                const int board = steam_up() && *G.board;
                const int more = w->unk_2bb != 0, attack = *G.attack != 0;
                const int rows = more ? ta_unlocked() + 3 : 2;
                d = title_dialog(attack ? 360.0f : (float)ys[board][rows]);
                if (d) {
                    int32_t n = 0;
                    if (!attack) {
                        if (more) add(d, "Very Easy", G.cb_diff0), n = 1;
                        add(d, "Easy", G.cb_diff1), n++;
                    }
                    add(d, "Normal", G.cb_diff2);
                    add(d, "Hard", G.cb_diff3);
                    add(d, "Nightmare", G.cb_diff4);
                    n += 3;
                    if (!attack) {
                        if (more && ta_unlocked()) add(d, "Inferno", G.cb_diff5), n++;
                        if (board) add(d, "View Steam Leaderboards", G.cb_ta_story), n++;
                    }
                    add(d, "Cancel", G.cb_back);
                    dialog_layout(d);
                    dialog_input(d, 1);
                    d->cancel = n + 1;
                    d->sel = *G.diff + 1;
                }
            } else {
                G.fx->extra_on = 0;
                G.fx->rank_on = 0;
                const int ach = has_ach();
                d = title_dialog(ach && ta_unlocked() ? 316.0f : 340.0f);
                if (d) {
                    add(d, "New Game", G.cb_new);
                    add(d, "Load Game", G.cb_load);
                    if (ta_unlocked()) add(d, "Time Attack", G.cb_ta);
                    if (ach) add(d, "Achievements", G.cb_ach);
                    add(d, "Options", G.cb_opt);
                    add(d, "Exit", G.cb_quit);
                    dialog_layout(d);
                    dialog_input(d, 1);
                    d->sel = *G.row + 1;
                }
            }
        }
    }
    if (!*G.follow) return;
    if (++w->k > 2 && w->t0) {                                         /* the backdrop mesh: gone after the second draw */
        die((void *)(uintptr_t)w->t0);
        w->t0 = 0;
    }
    drawrec_cb *r = draw_alloc(13, 0, 36);
    if (!r) return;
    r->h.key0 = 0x0e000000;
    r->h.key1 = 0;
    r->fn = (void (*)(drawrec *, uint32_t))(uintptr_t)G.cb_title;
    r->arg = (uint32_t)(uintptr_t)w;
}

static void movie_lock(int d) { if (G.movie_lock) *G.movie_lock += d; }

/* YSF_004c0f60 (Ys VI demo_start 0x498da0): a movie: its object, the file and its music read once (1 MB), opened, played with the music; no video or a failure: the window's end */
void ymovie_start(gwnddemo *w, const char *dir, int32_t k)
{
    w->state = 1;
    const uint16_t *rec = map_find(dir, 1);
    if (rec) w->map = *rec;
    gmovie *mv = NULL;
    if (!*G.no_video) {
        mv = K.op_new(sizeof(gmovie));
        w->pic = mv ? mv_init(mv) : NULL;
    }
    if (!mv) {
        ydemo_end(w);
        die(w);
        return;
    }
    w->k = k;
    gfile f = { G.file_vt, INVALID_HANDLE_VALUE, 0, 0, 0 };
    void *buf = scratch_take(0x100000);
    if (buf) {
        if (file_open_read(&f, G.movies[w->k], 0x8000000u) >= 0) {
            file_read(&f, buf, 0x100000, NULL);
            file_close(&f);
        }
        const gbgm *b = bgm_find(G.movie_bgm[w->k]);
        if (b) {
            char path[264];
            const int32_t pack = *G.bgm_pack;
            sprintf(path, "release\\music\\%s%s.ogg", (const char *)b, pack == 1 ? "p" : pack == 2 ? "x" : (uint32_t)pack >= 3 ? "c" : "");
            if (file_open_read(&f, path, 0x8000000u) >= 0) {
                file_read(&f, buf, 0x100000, NULL);
                file_close(&f);
            }
        }
        scratch_give(buf);
    }
    movie_lock(1);
    const HRESULT hr = mv_open(w->pic, G.movies[w->k], 0);
    movie_lock(-1);
    if (hr >= 0) {
        mv = w->pic;
        mv_play(mv);
        w->w = mv->w;
        w->h = mv->h;
        memcpy(&w->mv_18, (const uint8_t *)mv + 0x18, 8);
        ybgm_play(G.movie_bgm[w->k], 0);
        w->t0 = g_sys.timeGetTime();
    } else {
        ydemo_end(w);
        die(w);
    }
    file_dtor(&f);
}

/* YSF_004c12c0 (Ys VI demo_movie_step 0x499a80): a movie's step */
void ymovie_step(gwnddemo *w)
{
    if (!w->ended) {
        if (w->end_req) ydemo_end(w);
        if (!*G.paused) {
            if (*G.whole) {
                const uint32_t b = G.in_slots[*G.in_idx].held & 0x1001u;
                if (!b) w->released = 1;
                if (w->released && b) {
                    const char *dir = (const char *)*G.maps + 0xe8 * *G.map + 4;
                    if ((!crt_stricmp(dir, "demo1\\") && *G.cleared) || !crt_stricmp(dir, "demo6\\")) ydemo_end(w);
                }
                if (mv_done(w->pic)) ydemo_end(w);
            }
            if (*G.follow) {
                mv_step(w->pic);
                movie_lock(1);
                mv_upload(w->pic);
                movie_lock(-1);
            }
        }
    }
    if (*G.whole) input_clear();
    if (!*G.follow) return;
    drawrec_cb *r = draw_alloc(10, 0, 36);
    if (!r) return;
    r->h.key0 = 0x05000000;
    r->h.key1 = 0;
    r->fn = (void (*)(drawrec *, uint32_t))(uintptr_t)G.cb_movie;
    r->arg = (uint32_t)(uintptr_t)w;
}

/* YSF_004c3ab0: the menu's sprites (0x5ec4f8: thirteen channels from +0x10 on) as new, nothing picked */
void ymenu_sprites_init(void)
{
    for (int i = 0; i < 13; i++) rs_channel_reset((rchannel *)(void *)(G.menu + 0x10 + 0xac * i));
    const int32_t v[3] = { -1, 0, 0 };
    memcpy(G.menu + 4, v, sizeof v);
}
