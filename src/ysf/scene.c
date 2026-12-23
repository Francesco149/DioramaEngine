/* ysf/scene.c — see ysf/scene.h. Ys VI's are gactnew.c, gscr_sys.c, gscr_scene.c, gscript.c: the same steps, other flags and kinds. */
#include "ysf/scene.h"
#include "ysf/acttick.h"
#include "gactnew.h"
#include <stdio.h>
#include <string.h>
#include "crt.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gmath.h"
#include "gobj.h"
#include "gscr_scene.h"
#include "gsound.h"
#include "gxx.h"
#include "mbcs.h"
#include "nnk.h"
#include "pstats.h"
#include "rinput.h"
#include "rterror.h"
#include "strutil.h"
#include "sysapi.h"
#include "ysf/audio.h"
#include "ysf/cursor.h"
#include "ysf/effect.h"
#include "ysf/mesh.h"
#include "ysf/region.h"

#define G g_yscene
#define K g_yscene_calls
#define AF(T, a, off) (*(T *)(void *)((uint8_t *)(a) + (off)))
#define CF(T, a, off) (*(const T *)(const void *)((const uint8_t *)(a) + (off)))
yscene_refs g_yscene;
yscene_calls g_yscene_calls;

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static const char SRC[] = ".\\game\\g_scene.cpp";
static const char *here_dir(void) { return (const char *)*g_gmapload.maps + 0xe8 * *G.map + 4; }

/* YSF_00423030 (ECX u, EDX hdr; 4 more): a scene file unpacked; absent: NULL with missing_ok, else RuntimeError; its header (16 bytes) into
 * hdr: magic, version 0, record size checked; the records behind it */
void *yscene_load(unpack_buf *u, uint32_t *hdr, const char *name, uint32_t magic, uint32_t size, uint8_t missing_ok)
{
    const uint32_t *p = unpack_load(u, name);
    int line;
    uint32_t code;
    if (!p) {
        if (missing_ok) return 0;
        line = 667, code = 0x80ff0009u;
    } else {
        memcpy(hdr, p, 16);
        if (hdr[0] != magic) line = 673, code = 0x80ff0001u;
        else if (hdr[1] != 0) line = 676, code = 0x80ff0003u;
        else if (hdr[2] != size) line = 679, code = 0x80ff0002u;
        else return (void *)(uintptr_t)(p + 4);
    }
    char msg[300];
    rt_format(msg, sizeof msg, (int32_t)code, name, 0);
    rt_throw(line, SRC, msg);
}

/* a map file's records copied out (new[], sized as retail's multiply does), the scratch block given back; n their number */
static uint8_t *records(unpack_buf *u, const char *name, const char *ext, uint32_t magic, uint32_t size, uint8_t missing_ok, uint32_t *n)
{
    char path[260];
    uint32_t hdr[4];
    snprintf(path, sizeof path, "data\\map\\%s%s%s.z", here_dir(), name, ext);
    u->data = 0;
    u->size = 0;
    const void *src = yscene_load(u, hdr, path, magic, size, missing_ok);
    if (!src) return 0;
    *n = hdr[3];
    const uint64_t s = (uint64_t)*n * size;
    uint8_t *blk = g_sys.new_arr((s >> 32) ? 0xffffffffu : (uint32_t)s);
    memcpy(blk, src, *n * size);
    scene_file_free(u);
    return blk;
}
static int32_t done(unpack_buf *u, uint8_t *blk)
{
    if (blk) g_sys.delete_arr(blk);
    scene_file_free(u);
    return 0;
}

/* YSF_00423240 (cdecl): music id (-1: the one kept) — the last one fading out over 3.5 s; 0: silence. Its record by number (none:
 * RuntimeError, music on or off), its name with the chosen recording's letter behind it */
void ybgm_play(int32_t id, int32_t loop)
{
    if (id == -1) id = *G.bgm_kept;
    *G.bgm_now = 0;
    if (*G.music_on) ymusic_fade(3500);
    if (!id) return;
    const gbgm *r = 0;
    for (uint32_t i = 0; i < *G.n_bgm; i++)
        if ((*G.bgms)[i].id == id) {
            r = &(*G.bgms)[i];
            break;
        }
    if (!r) {
        char msg[300];
        rt_format(msg, sizeof msg, (int32_t)0x80004005u, "Bgm_Play", 0);
        rt_throw(724, SRC, msg);
    }
    if (*G.music_on) {
        char name[18 + 16];
        memset(name, 0, sizeof name);
        strcpy(name, (const char *)r);
        const uint32_t k = (uint32_t)*G.bgm_pack;
        if (k) strcat(name, k == 1 ? "p" : k == 2 ? "x" : "c");
        ymusic_play(name, loop);
    }
    *G.bgm_now = id;
}

/* YSF_00423400 (cdecl): a voice — the last one fading out over 3.5 s (command 9; under the queue's lock, with a slot free), then name at vol */
void yvoice_say(const char *name, int32_t vol)
{
    EnterCriticalSection(g_gsound.lock);
    *g_gsound.locked = 1;
    if (*g_gsound.slots_free) {
        gs_slot *s = gs_slot_alloc(9, 0, 2);
        if (s) AF(int32_t, s, 0x10) = 3500;
    }
    LeaveCriticalSection(g_gsound.lock);
    *g_gsound.locked = 0;
    if (*G.voice_vol && *G.voice_on) yvoice_play(name, vol);
}

/* YSF_00423470 (ESI) */
void ybgm_stop(int32_t ms)
{
    *G.bgm_now = 0;
    if (*G.music_on) ymusic_fade(ms);
}

/* YSF_00423490 (ECX): the map the region's load chains to, by its directory */
void yscene_chain(const char *dir)
{
    char s[264];
    snprintf(s, sizeof s, "%s", dir);
    path_dir(s, '\\');
    const uint8_t *r = map_find(s, 1);
    if (!r) {
        char msg[300];
        rt_format(msg, sizeof msg, (int32_t)0x80ff000fu, dir, 0);
        rt_throw(769, SRC, msg);
    }
    *G.chain = CF(uint16_t, r, 0);
}

/* the models whose meshes take an effect or a shadow of their own (GoMesh +0x414) */
static const struct { const char *model; uint32_t flag; } s_marks[] = {
    { "data\\map\\mapobj\\ironball_00\\ironball_00.ymo", 1 }, { "data\\map\\mapobj\\bucket_00\\bucket_00.ymo", 2 },
    { "data\\map\\mapobj\\bucket_16\\bucket_16.ymo", 2 },     { "data\\map\\mapobj\\bucket_24\\bucket_24.ymo", 2 },
    { "data\\map\\mapobj\\bucket_32\\bucket_32.ymo", 2 },     { "data\\map\\mapobj\\foothold_01\\foothold_01.ymo", 4 },
    { "data\\map\\mapobj\\roll_edge\\roll_edge.ymo", 8 },     { "data\\map\\mapobj\\roll_edge2\\roll_edge2.ymo", 16 },
};

/* YSF_00423550 (ECX): the map's objects, .sob (0x2A8-byte records): a sky (type 2) or a mesh; flag 4: a thing to hit (HP, STR, DEF, its volume
 * by the scale's mean); the save point gets its GoXx (sub 18) and its light */
int32_t ymap_objs(const char *name)
{
    unpack_buf u;
    uint32_t n = 0;
    uint8_t *blk = records(&u, name, ".sob", 0x424f53u, 0x2a8, 0, &n);
    for (uint32_t i = 0; i < n; i++) {
        if (i == 0 && (CF(uint32_t, blk, 0x14c) & 0x100u)) *G.unk_940 = 1;
        const uint8_t *r = blk + 0x2a8u * i;
#define RF(o) CF(float, r, o)
#define RI(o) CF(int32_t, r, o)
        if (RI(0x148) == 2) {
            void *o = pool_alloc(&g_gobj.pool[GP_SKYBOX], 0);
            void *sky = o ? K.sky_new(o) : 0;
            if (sky) K.sky_setup(sky, (const char *)r);
            continue;
        }
        void *o = pool_alloc(&g_gobj.pool[GP_MESH], 0);
        uint8_t *m = o ? mesh_new(o) : 0;
        if (!m) continue;
        ymesh_setup(m, &RF(0x110), (const char *)r, &RF(0x104), &RF(0x11c), (uint32_t)RI(0x14c), (uint32_t)RI(0x148), RI(0x180),
                    (const char *)r + 0x128, (const char *)r + 0x188, (const char *)r + 0x1a8);
        const float mean = xf32(((long double)RF(0x120) + RF(0x11c) + RF(0x124)) * x87_rt(0x1.555556p-2));   /* .rdata 0x5631c0 */
        if (RI(0x14c) & 4) {
            const float hp = xf32((long double)RI(0x154));
            if (hp != 0.0f) { AF(float, m, 0xd8) = hp; AF(float, m, 0xd4) = hp; }
            const float str = xf32((long double)RI(0x158));
            if (str != 0.0f) AF(float, m, 0xe4) = str;
            const float def = xf32((long double)RI(0x15c));
            if (def != 0.0f) AF(float, m, 0xe8) = def;
            float ofs[3];
            ofs[0] = xf32((long double)RF(0x16c) * mean);
            ofs[1] = xf32((long double)RF(0x170) * mean);
            ofs[2] = xf32((long double)RF(0x174) * mean);
            const float h = xf32((long double)RF(0x178) * mean);
            const float rad = xf32((long double)mean * RF(0x168));
            mesh_coll_set(m, RI(0x17c), rad, h, ofs);
        }
        if (!crt_stricmp("data\\map\\mapobj\\save_00\\save_00.ymo", (const char *)r)) {
            void *b = pool_alloc(&g_gobj.pool[GP_XX], 0);
            gxx *x = b ? K.xx_new(b) : 0;
            if (x) {
                memcpy(x->pos, r + 0x104, 12);
                x->sub = 18;
                ++*G.n_save;
            }
            b = pool_alloc(&g_gobj.pool[GP_XX], 0);
            x = b ? K.xx_new2(b) : 0;
            if (x) {
                memcpy(x->pos, r + 0x104, 12);
                yxx_light_init(x, G.save_light);
            }
        }
        for (uint32_t k = 0; k < sizeof s_marks / sizeof *s_marks; k++)
            if (!crt_stricmp(s_marks[k].model, (const char *)r)) AF(uint32_t, m, 0x414) |= s_marks[k].flag;
#undef RF
#undef RI
    }
    return done(&u, blk);
}

/* YSF_00423a40 (ECX): the map's effects, .sef (0x5C bytes: id, place, degrees) */
int32_t ymap_fx(const char *name)
{
    unpack_buf u;
    uint32_t n = 0;
    uint8_t *blk = records(&u, name, ".sef", 0x464553u, 0x5c, 1, &n);
    for (uint32_t i = 0; i < n; i++) {
        const float *f = (const float *)(const void *)(blk + 0x5cu * i);
        float rot[3], one[3] = { 1.0f, 1.0f, 1.0f };
        for (int k = 0; k < 3; k++) rot[k] = xf32((long double)f[4 + k] * x87_rt(0x1.1df46ap-6));   /* .rdata 0x562d60 */
        fx_spawn(CF(int32_t, f, 0), f + 1, rot, one, 0, 1, 0, 0.0f, 1.0f, 0, 0, -1);
    }
    return done(&u, blk);
}

/* YSF_00423c30 (ECX): the map's fog, .sfo (0x40 bytes, the first 16): the first record is the map's, the others zones of their own;
 * quirk: the first record's keep flag for all */
int32_t ymap_fog(const char *name)
{
    unpack_buf u;
    uint32_t n = 0;
    uint8_t *blk = records(&u, name, ".sfo", 0x4f4653u, 0x40, 1, &n);
    if (n > 16) n = 16;
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t *r = blk + 0x40u * i;
        float p[7];
        fog_param(p, CF(uint32_t, r, 0x2c), CF(float, r, 0x24), CF(float, r, 0x28), 0x1.47ae14p-6f);   /* .rdata 0x563740 0.02f */
        if (!i) fog_put(g_genv.fog, p);
        else yfog_zone_new(p, &CF(float, r, 0x0c), &CF(float, r, 0x18), &CF(float, r, 0), 0.0f, CF(int32_t, blk, 0x30) != 0);
    }
    return done(&u, blk);
}

/* YSF_00423ed0 (ECX): the map's cameras, .scm (0x410 bytes) */
int32_t ymap_cams(const char *name)
{
    unpack_buf u;
    uint32_t n = 0;
    uint8_t *blk = records(&u, name, ".scm", 0x4d4353u, 0x410, 0, &n);
    for (uint32_t i = 0; i < n; i++) ycam_add(blk + 0x410u * i);
    return done(&u, blk);
}

/* YSF_00424050 (ECX): the map's exits, .sen (0x25C bytes), those that name a map. One template in the frame for all: what no set-up writes
 * comes from the dead stack (zeroed by the bench, zeros here). The entries full: E_FAIL (quirk: the copy leaks) */
int32_t ymap_exits(const char *name)
{
    unpack_buf u;
    uint32_t n = 0;
    uint8_t *blk = records(&u, name, ".sen", 0x4e4553u, 0x25c, 1, &n);
    gentry t;
    memset(&t, 0, sizeof t);
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t *r = blk + 0x25cu * i;
        if (!r[0x128]) continue;
        char dir[264];
        strcpy(dir, (const char *)r + 0x128);
        path_dir(dir, '\\');
        const uint8_t *map = map_find(dir, 1);
        if (!map) {
            char msg[300];
            rt_format(msg, sizeof msg, (int32_t)0x80ff000fu, dir, 0);
            rt_throw(1065, SRC, msg);
        }
        const float yaw = xf32(ang_from_deg(CF(int32_t, r, 0x238)));
        const float ang = xf32(deg_wrap_rad(xf32((long double)CF(int32_t, r, 0x23c))));
        AF(const void *, &t, 0) = G.vt_entry;
        gentry_setup(&t, (int32_t)i, CF(int32_t, r, 0x244), (const char *)r, dir, CF(uint16_t, map, 0), &CF(float, r, 0x22c), yaw,
                     CF(int32_t, r, 0x240), CF(int32_t, r, 0x248));
        if (!gentries_add(g_genv.entries, &t, &CF(float, r, 0x110), &CF(float, r, 0x11c), &CF(float, r, 0x104), ang, 1)) {
            scene_file_free(&u);
            return (int32_t)0x80004005;
        }
    }
    return done(&u, blk);
}

/* YSF_00424360 (ECX pos): the player (kind 13, "CAST_ADOL") at pos facing yaw, or with a visit mode at the visit's place; the cursor turned
 * with it; the stick more than 4 pi / 7 off the yaw: +0x5F5 */
void yplayer_place(const float *pos, float yaw)
{
    void *o = pool_alloc(&g_gobj.pool[GP_ACTOR], 0);
    gplayer *a = o ? actor_new(o) : 0;
    if (!a) return;
    float p[3];
    memcpy(p, pos, 12);
    const int32_t id = actor_id(13);
    const gakind *k = kind_find("CAST_ADOL");
    actor_init(a, id, CF(int32_t, k, 0x64), CF(int32_t, k, 0x60), CF(int32_t, k, 0x68), CF(int32_t, k, 0x6c));
    if (*G.mode) {
        yaw = G.spawn[3];
        memcpy(p, G.spawn, 12);
    }
    actor_place(a, p, yaw);
    ycursor_turn((rcursor *)(void *)G.cursor, yaw);
    const float d = xf32(__builtin_fabsl(ang_delta(g_rinput.slots[*g_rinput.idx].angle, yaw)));
    if (d > 0x1.cb91f4p+0) AF(uint8_t, a, 0x5f5) = 1;                  /* .rdata 0x564308 */
    g_ps->dirty |= 0x75u;
    *G.player = a;
    *G.subject = a;
    ps_update();
    hp_hud();
}

/* YSF_00424510 (ECX): the map's actors, .sct (0x2B0 bytes) of the known kinds: kind 13 is the player's place, the others when the record's
 * number is the visit's: patrol points, the first of them the place, the enemy's stats, the wander box */
int32_t ymap_actors(const char *name)
{
    unpack_buf u;
    uint32_t n = 0;
    uint8_t *blk = records(&u, name, ".sct", 0x544353u, 0x2b0, 1, &n);
    for (uint32_t i = 0; i < n; i++) {
        const gact_sct *r = (const gact_sct *)(const void *)(blk + 0x2b0u * i);
        const gakind *k = kind_find(r->name);
        if (!k) continue;
        const int32_t kind = CF(int32_t, k, 0x60);
        const int32_t id = r->id ? r->id : actor_id(kind);
        const float yaw = xf32(ang_from_deg(r->angle));
        float p[3];
        memcpy(p, r->pos, 12);
        if (kind == 13) {
            yplayer_place(p, yaw);
            continue;
        }
        if (*G.spawn_arg != crt_ftol(r->when)) continue;
        void *o = pool_alloc(&g_gobj.pool[GP_ACTOR], 0);
        gplayer *a = o ? actor_new(o) : 0;
        actor_path_set(a, &r->pts[0][0], r->npts, p);
        const float *pp = yact_path_pick(a);
        if (pp) memcpy(p, pp, 12);
        actor_init(a, id, CF(int32_t, k, 0x64), kind, CF(int32_t, k, 0x68), CF(int32_t, k, 0x6c));
        actor_place(a, p, yaw);
        if (AF(uint8_t, a, 0xa0) & 8u) enemy_stats(a, (uint32_t)(kind - 14), 0);
        AF(int32_t, a, 0x520) = r->stand != 0;
        AF(float, a, 0x544) = (float)r->box[0];
        AF(float, a, 0x53c) = (float)r->box[1];
        AF(float, a, 0x548) = (float)r->box[2];
        AF(float, a, 0x550) = (float)r->box[3];
    }
    return done(&u, blk);
}

/* YSF_00424850 (ECX): .sbe (0x1B0 bytes), read and dropped */
int32_t ymap_sbe(const char *name)
{
    unpack_buf u;
    uint32_t n = 0;
    uint8_t *blk = records(&u, name, ".sbe", 0x5a4253u, 0x1b0, 1, &n);
    return done(&u, blk);
}

/* YSF_004249d0 (cdecl): the near and far planes, the second projection's a little further */
void yclip_set(float n, float f)
{
    G.clip[0] = n;
    G.clip[1] = f;
    *G.z_far = f;
    *G.z_near = n;
    *G.z_range = xf32((long double)f - n);
    *G.z_near2 = xf32((long double)n + x87_rt(0x1.47ae14p-8));         /* .rdata 0x562cb0 */
    *G.z_far2 = xf32((long double)f + x87_rt(0x1.eb851ep-7));          /* .rdata 0x562ca8 */
}

/* the player's name in a script's name ("\x1") -> "Adol". Ys VI's list with one more, "\x1Surprise" */
static const char *const s_alias[][2] = {
    { "\\x1_Move", "Adol_Move" }, { "\\x1Sleep", "AdolSleep" }, { "Stop\\x1", "StopAdol" }, { "\\x1BeCarryed", "AdolBeCarryed" },
    { "After\\x1WakeUp", "AfterAdolWakeUp" }, { "Run\\x1", "RunAdol" }, { "Walk\\x1", "WalkAdol" }, { "\\x1_Back", "Adol_Back" },
    { "\\x1_Back_1", "Adol_Back_1" }, { "\\x1_Back_2", "Adol_Back_2" }, { "\\x1_Back_3", "Adol_Back_3" },
    { "\\x1_Move1", "Adol_Move1" }, { "\\x1_Move2", "Adol_Move2" }, { "\\x1Awaken", "AdolAwaken" },
    { "\\x1LookAround", "AdolLookAround" }, { "\\x1Surprise", "AdolSurprise" }, { "Battle_\\x1", "Battle_Adol" },
    { "Fallen\\x1", "FallenAdol" }, { "GoodBy_\\x1", "GoodBy_Adol" }, { "kyodoru\\x1", "kyodoruAdol" }, { "Move_\\x1", "Move_Adol" },
    { "Move_\\x1_1", "Move_Adol_1" }, { "Move_\\x1_2", "Move_Adol_2" }, { "Move_\\x1_3", "Move_Adol_3" },
    { "Move_\\x1_5", "Move_Adol_5" }, { "Stop_\\x1", "Stop_Adol" }, { "Stop_\\x1_1", "Stop_Adol_1" },
    { "Stop_\\x1_2", "Stop_Adol_2" }, { "Stop_\\x1_3", "Stop_Adol_3" }, { "Stop\\x1_2", "StopAdol_2" },
    { "TalkDummy\\x1", "TalkDummyAdol" } };                            /* "Stop\x1" is asked for twice: the second never matches */

/* YSF_00424a20 (cdecl): a script by its name (raw: by its path) with n arguments; 0 when it runs already (by either name) or is missing (quiet;
 * else RuntimeError). Made, set up and run to its first wait */
void *yscript_start(const char *name, int32_t quiet, uint32_t n, const uint32_t *args, int32_t raw)
{
    char alias[256], path[264 + 256], packed[264 + 256];
    strcpy(alias, name);
    for (uint32_t k = 0; k < sizeof s_alias / sizeof *s_alias; k++)
        if (!crt_stricmp(alias, s_alias[k][0])) {
            strcpy(alias, s_alias[k][1]);
            break;
        }
    const gpool *sp = &g_gobj.pool[GP_SCRIPT];
    const uint32_t live = sp->n;
    for (uint32_t i = 0; i < live; i++) {
        const char *running = (const char *)sp->live[i] + 0x164;
        if (!crt_stricmp(running, alias) || !crt_stricmp(running, name)) return 0;
    }
    if (raw) strcpy(path, name);
    else {
        sprintf(path, "data\\map\\%s%s", here_dir(), alias);
        if (!mbcs_rchr((const unsigned char *)path, '.')) strcat(path, ".xso");
    }
    path_z(packed, path);
    if (!nnk_find(*g_nnk, packed)) {
        if (quiet) return 0;
        char text[600], msg[300];
        sprintf(text, "StartScript target doesn't exist: %s", path);
        rt_format(msg, sizeof msg, (int32_t)0x80004005u, text, 0);
        rt_throw(1363, SRC, msg);
    }
    void *o = pool_alloc(&g_gobj.pool[GP_SCRIPT], 0);
    if (o) o = yscript_new(o);
    K.script_setup(o, path, alias, n, args);
    K.script_run(o);
    return o;
}

/* YSF_00425550 (cdecl): the mesh of that name (+0x25C) */
gobj *ymesh_find(const char *name)
{
    const gpool *p = &g_gobj.pool[GP_MESH];
    const uint32_t n = p->n;
    for (uint32_t i = 0; i < n; i++)
        if (!crt_stricmp((const char *)p->live[i] + 0x25c, name)) return p->live[i];
    return 0;
}
