/* gscr_scene.c — the scene files the event scripts load, and their helpers. See gscr_scene.h. x87: each retail `fstp dword`
 * forced (xf32), the float copies retail moves through fld / fstp plain copies; compares decoded as retail branches (NaN
 * noted). Every `new` is the pool's alloc + the constructor; retail's catches (the pools' frees 0x43dc80 / 0x43dc60) cannot
 * run: the constructors cannot throw here (as gxxnew.c's). Blocks from g_sys.new_arr / delete_arr (rhost: retail's CRT
 * new[] / delete[]). */
#include "gscr_scene.h"
#include <stdio.h>
#include <string.h>
#include "crt.h"
#include "gactnew.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gload.h"
#include "gscript.h"
#include "gupdate.h"
#include "ini.h"
#include "mbcs.h"
#include "pstats.h"
#include "ranimstep.h"
#include "rterror.h"
#include "strutil.h"
#include "sysapi.h"

/* the port's own GoSkyBox / GoMesh / RegionEntry vtables (rhost binds retail's): slot 0 0x426bf0 returns +0x10;
 * PORT-DEBT(scene-vtables, stub, 0x48f1a0): the deleting destructors 0x497b50 / 0x48f1a0 free the slot only (the destructors'
 * releases not run); GoSkyBox's update 0x4981a0 does nothing; GoMesh's 0x48f8d0 is gupdate.c's mesh_update */
static uint8_t vt_get10(gobj *o) { return ((const uint8_t *)o)[0x10]; }
static gobj *vt_del_sky(gobj *o, int32_t f) { if (f & 1) pool_free(&g_gobj.pool[GP_SKYBOX], o); return o; }
static void vt_up_none(gobj *o) {}
static gobj *vt_del_mesh(gobj *o, int32_t f) { if (f & 1) pool_free(&g_gobj.pool[GP_MESH], o); return o; }
static void vt_up_mesh(gobj *o) { mesh_update((gmeshobj *)(void *)o); }
static const gobj_vt s_vt_sky = { vt_get10, vt_del_sky, vt_up_none };
static const gobj_vt s_vt_mesh = { vt_get10, vt_del_mesh, vt_up_mesh };
static void (*const s_vt_entry[1])(gentry *e) = { gentry_reset };
static uint32_t s_nmaps, s_sky_seq, s_mesh_seq;
static uint8_t s_ta_unset;
static int32_t s_hits;
static gplayer *s_player;
gscr_scene_refs g_gscr_scene = { &s_nmaps, &s_sky_seq, &s_vt_sky, &s_mesh_seq, &s_vt_mesh, s_vt_entry, &s_ta_unset, &s_hits,
                                 &s_player };

/* PORT-DEBT(scene-calls, stub, 0x48f1c0): GoMesh's set-up (0x48f1c0: its model, collision, animation) and GoSkyBox's
 * (0x497bd0) are not ported — the port's own build makes the objects bare; the time attack's records (0x49eef0 / 0x49efa0:
 * Steam's leaderboard) are not kept */
static void no_sky(void *sky, int32_t a, const uint8_t *rec, const float *scale) {}
static void no_mesh(void *mesh, const char *model, const float *pos, const float *scale, const float *rot, uint32_t flags,
                    int32_t type, int32_t a, const uint8_t *b, const uint8_t *c, const uint8_t *d) {}
static void no_rec(void) {}
gscr_scene_calls g_gscr_scene_calls = { scene_file_load, scene_file_free, no_sky, no_mesh, fx_spawn, scene_file_free,
                                        scene_file_load, scene_file_free, fx_spawn, scene_file_free,
                                        scene_file_load, scene_file_free, scene_file_free, scene_file_free,
                                        script_start, no_rec, no_rec };

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

static const float s_one3[3] = { 1.0f, 1.0f, 1.0f };   /* .rdata 0x537380 */
#define DEG2RAD 0x1.1df46a0000000p-6      /* .rdata 0x52c010 (double)0.0174533f */

/* FUN_004c3640: '/' → '\' outside the game's SJIS pairs (0x569930; a lead byte's successor skipped) */
void path_slashes(char *s)
{
    unsigned char *p = (unsigned char *)s;
    for (unsigned c = *p++; c; c = *p++) {
        if (str_sjis_lead((uint8_t)c)) {
            if (!*p++) return;                                        /* (retail rewrites the NUL it stopped at) */
        } else if (c == '/') p[-1] = '\\';
    }
}

/* FUN_004c3c20: the path's slashes made '\' (0x4c3640), sep appended unless it is empty or ends in '\' (its end found by
 * _mbschr(s, 0)); its last pass rewrites each '\' outside the SJIS pairs with itself (no change) */
void path_dir(char *s, char sep)
{
    path_slashes(s);
    unsigned char *e = mbcs_chr((const unsigned char *)s, 0);
    if (s[0] && e[-1] != '\\') {
        e[0] = (unsigned char)sep;
        e[1] = 0;
    }
}

/* FUN_004c6580: each axis' min and max swapped where max < min (fcompp: NaN left) */
void box_order(float *b)
{
    for (int k = 0; k < 3; k++)
        if (b[k + 3] < b[k]) {
            const float t = b[k];
            b[k] = b[k + 3];
            b[k + 3] = t;
        }
}

/* FUN_00445700: degrees wrapped by fmod 360 (_CIfmod; a float), from 180 up (fcom: NaN not) 360 less, in radians (× .rdata
 * 0x52c010; a float) */
float deg_wrap_rad(float deg)
{
    float r = xf32(crt_fmod((long double)deg, 360.0L));               /* .rdata 0x5308b8 */
    if (r >= 180.0f) r = xf32((long double)r - 360.0L);               /* .rdata 0x5308c4; test ah,1 jnz */
    return xf32((long double)r * DEG2RAD);
}

/* FUN_00440b30 (cdecl): the map record (232 bytes, 0x578bfc) whose directory (+4) is name (_stricmp) — with slash the name
 * made a directory first (0x4c3c20 on a stack copy, '\'); NULL: none */
const void *map_find(const char *name, int32_t slash)
{
    char buf[strlen(name) + 2];                                       /* retail's _alloca (16-byte rounded) */
    strcpy(buf, name);
    if ((uint8_t)slash) path_dir(buf, '\\');
    const uint32_t n = *g_gscr_scene.nmaps;
    for (uint32_t i = 0; i < n; i++)
        if (!crt_stricmp((const char *)(*g_gmapload.maps + 0xe8 * i + 4), buf)) return *g_gmapload.maps + 0xe8 * i;
    return 0;
}

/* FUN_004e8ae0 (thiscall): an animation controller zeroed, its world matrix the identity */
void anim_ctl_new(struct ranim_ctl *c)
{
    memset(c, 0, 0xa0);
    c->world._44 = 1.0f;
    c->world._33 = 1.0f;
    c->world._22 = 1.0f;
    c->world._11 = 1.0f;
}

/* FUN_00497f80: GoSkyBox's constructor — GoBase class 0x12, id (++0x5a1d48 & 0xFFFFFF) | 0x12000000; its vtable; +0x160..+0x2DF
 * zero */
void *sky_new(void *o)
{
    const uint32_t n = ++*g_gscr_scene.sky_seq;
    gobase_init(o, 0x12, (n & 0xffffffu) | 0x12000000u);
    ((gobj *)o)->vt = g_gscr_scene.vt_sky;
    memset((uint8_t *)o + 0x160, 0, 0x180);
    return o;
}

/* FUN_0048f090: GoMesh's constructor — GoBase class 13, id (++0x5a1d2c & 0xFFFFFF) | 0x0D000000; its vtable; the member at
 * +0x160 built (0x48ee40: its animation controller +0x2E0, 0x4e8ae0), its three collision holders +0x410 / +0x424 / +0x438
 * zero; then +0x160..+0x40F zeroed (the controller's identity included); collides-by-default +0x2BD set */
void *mesh_new(void *o)
{
    uint8_t *m = o;
    const uint32_t n = ++*g_gscr_scene.mesh_seq;
    gobase_init(o, 13, (n & 0xffffffu) | 0xd000000u);
    ((gobj *)o)->vt = g_gscr_scene.vt_mesh;
    anim_ctl_new((struct ranim_ctl *)(void *)(m + 0x2e0));
    memset(m + 0x410, 0, 0x3c);
    memset(m + 0x160, 0, 0x2b0);
    m[0x2bd] = 1;
    return o;
}

/* FUN_0048ec70 (thiscall): a mesh's collision volume — live, flags 0xA0, mask 0x29, radius r, half-height h, cylinder cyl;
 * the offset (+0x394) ofs */
void mesh_coll_set(void *m, int32_t cyl, float r, float h, const float *ofs)
{
    gcoll *c = (gcoll *)(void *)((uint8_t *)m + 0xa0);                /* GoBase's volume */
    c->r = r;
    c->cyl = cyl;
    c->h = h;
    c->flags = 0xa0;
    c->mask = 0x29;
    memcpy((uint8_t *)m + 0x394, ofs, 12);
}

/* a new[] of n × size bytes as retail's multiply sizes it (mul; seto; neg; or: 0xFFFFFFFF on overflow) */
static void *new_n(uint32_t n, uint32_t size)
{
    const uint64_t s = (uint64_t)n * size;
    return g_sys.new_arr((s >> 32) ? 0xffffffffu : (uint32_t)s);
}

static const char *cur_map_dir(void) { return (const char *)(*g_gmapload.maps + 0xe8 * g_gload.visit->map + 4); }

/* FUN_0043ecd0 (cdecl): the map's objects "data\map\<dir><name>.sob.z" (0x43d210: "SOB", version 0, 0x2A8-byte records; absent:
 * RuntimeError) copied out (new[]; the scratch block given back). Record 0 with flag 0x100: gvisit.unk_940 = 1. Each record:
 * type 2 a GoSkyBox (pool 1, 0x497f80) set up from it (0x497bd0); else a GoMesh (pool 12, 0x48f090) set up from its model,
 * position, scale, rotation, flags, type … (0x48f1c0) — its scale's mean (each axis summed, × 1/3 as a float); flag 4: the
 * stats' max HP and HP, STR, DEF from the record's three ints where non-zero, its collision volume (0x48ec70) scaled by the
 * mean; the save point's model ("…save_00.ymo", _stricmp): effect 198 at its position 0.02 up (qword 0x52ff80), turned by
 * its rotation (degrees). The copy freed (delete[]), the handle released again; 0 */
int32_t map_objs_load(const char *name)
{
    const gscr_scene_calls *C = &g_gscr_scene_calls;
    char path[260];
    snprintf(path, sizeof path, "data\\map\\%s%s%s.z", cur_map_dir(), name, ".sob");   /* .rdata 0x530478, 0x53048c */
    unpack_buf u = { 0, 0 };
    uint32_t hdr[4];
    const uint8_t *src = C->sob_load(&u, hdr, path, 0x424f53u, 0, 0x2a8, 0);       /* "SOB" */
    const uint32_t n = hdr[3];
    uint8_t *blk = new_n(n, 0x2a8);
    memcpy(blk, src, n * 0x2a8u);
    C->sob_free(&u);
    for (uint32_t i = 0; i < n; i++) {
        if (i == 0 && (*(const uint32_t *)(const void *)(blk + 0x14c) & 0x100u)) g_gload.visit->unk_940 = 1;
        const uint8_t *r = blk + 0x2a8u * i;
#define RF(o) (*(const float *)(const void *)(r + (o)))
#define RI(o) (*(const int32_t *)(const void *)(r + (o)))
        if (RI(0x148) == 2) {
            void *o = pool_alloc(&g_gobj.pool[GP_SKYBOX], 0x2e0);    /* 0x43d8b0 */
            void *sky = o ? sky_new(o) : 0;
            if (sky) C->sky_setup(sky, 0, r, &RF(0x11c));
            continue;
        }
        void *o = pool_alloc(&g_gobj.pool[GP_MESH], 0x450);           /* 0x43d750 */
        uint8_t *m = o ? mesh_new(o) : 0;
        if (!m) continue;
        C->mesh_setup(m, (const char *)r, &RF(0x104), &RF(0x11c), &RF(0x110), (uint32_t)RI(0x14c), RI(0x148), RI(0x180), r + 0x128,
                      r + 0x188, r + 0x1a8);
        const float mean = xf32(((long double)RF(0x120) + RF(0x11c) + RF(0x124)) * 0x1.5555560000000p-2);   /* .rdata 0x52f920 */
        if (RI(0x14c) & 4) {
            pstats *st = (pstats *)(void *)(m + 0xd4);               /* GoBase's stats */
            const float hp = xf32((long double)RI(0x154));
            if (hp != 0.0f) { st->hp = hp; st->max_hp = hp; }
            const float str = xf32((long double)RI(0x158));
            if (str != 0.0f) st->str = str;
            const float def = xf32((long double)RI(0x15c));
            if (def != 0.0f) st->def = def;
            float ofs[3];
            ofs[0] = xf32((long double)RF(0x16c) * mean);
            ofs[1] = xf32((long double)RF(0x170) * mean);
            ofs[2] = xf32((long double)RF(0x174) * mean);
            const float h = xf32((long double)RF(0x178) * mean);
            const float rad = xf32((long double)mean * RF(0x168));
            mesh_coll_set(m, RI(0x17c), rad, h, ofs);
        }
        if (crt_stricmp("data\\map\\mapobj\\save_00\\save_00.ymo", (const char *)r)) continue;   /* .rdata 0x530454 */
        float at[3], rot[3], sc[3];
        at[0] = RF(0x104);
        at[1] = xf32((long double)RF(0x108) + 0x1.47ae140000000p-6);  /* .rdata 0x52ff80 */
        at[2] = RF(0x10c);
        rot[0] = xf32((long double)RF(0x110) * DEG2RAD);
        rot[1] = xf32((long double)RF(0x114) * DEG2RAD);
        rot[2] = xf32(DEG2RAD * (long double)RF(0x118));
        memcpy(sc, s_one3, 12);
        C->sob_fx(198, at, rot, sc, 0, 0, 0, 0.0f, 1.0f, 0, 0, -1);
#undef RF
#undef RI
    }
    if (blk) g_sys.delete_arr(blk);
    C->sob_free2(&u);
    return 0;
}

/* FUN_0043f110 (cdecl): the map's effects "data\map\<dir><name>.sef.z" (0x43d210: "SEF", version 0, 0x5C-byte records; absent:
 * none) copied out (new[]; the scratch block given back) — each record's effect (id +0; not 198) at its position (+4), turned
 * by its rotation (+0x10, degrees), unit scale. The copy freed, the handle released again; 0 */
int32_t map_fx_load(const char *name)
{
    const gscr_scene_calls *C = &g_gscr_scene_calls;
    char path[260];
    snprintf(path, sizeof path, "data\\map\\%s%s%s.z", cur_map_dir(), name, ".sef");   /* .rdata 0x530478, 0x530494 */
    unpack_buf u = { 0, 0 };
    uint32_t hdr[4];
    const uint8_t *src = C->sef_load(&u, hdr, path, 0x464553u, 0, 0x5c, 1);        /* "SEF" */
    if (src) {
        const uint32_t n = hdr[3];
        uint8_t *blk = new_n(n, 0x5c);
        memcpy(blk, src, n * 0x5cu);
        C->sef_free(&u);
        for (uint32_t i = 0; i < n; i++) {
            const uint8_t *r = blk + 0x5cu * i;
            const float *f = (const float *)(const void *)r;
            const int32_t id = *(const int32_t *)(const void *)r;
            if (id == 198) continue;
            float rot[3], sc[3];
            rot[0] = xf32((long double)f[4] * DEG2RAD);
            rot[1] = xf32((long double)f[5] * DEG2RAD);
            rot[2] = xf32(DEG2RAD * (long double)f[6]);
            memcpy(sc, s_one3, 12);
            C->sef_fx(id, f + 1, rot, sc, 0, 0, 0, 0.0f, 1.0f, 0, 0, -1);
        }
        if (blk) g_sys.delete_arr(blk);
    }
    C->sef_free2(&u);
    return 0;
}

/* FUN_0043ae30 (thiscall on a region — RegionCamera / RegionFog / RegionEntry, their shape at +8): the box lo..hi, the origin
 * at, the turn ang (gshape +0x24 and the region's +0x34 zero); the box's corners ordered (0x4c6580) */
void region_bounds(void *r, const float *lo, const float *hi, const float *at, float ang)
{
    uint8_t *b = r;
    gshape *s = (gshape *)(void *)(b + 8);
    memcpy(s->box, lo, 12);
    memcpy(s->box + 3, hi, 12);
    memcpy(s->origin, at, 12);
    s->unk_24 = 0.0f;                                                 /* +0x2C */
    s->angle = ang;                                                   /* +0x30 */
    *(float *)(void *)(b + 0x34) = 0.0f;
    box_order(s->box);
}

/* FUN_0043aad0 (thiscall): an exit set up — reset (its vtable's slot 0: gentry_reset), the kill zone (kill ≠ 0), +0x3C idx,
 * the map to go to, its directory (+0xAC) and the entrance record's mode (+0x5C) copied (0x4c34c0, 0x50 bytes), the record's
 * position, yaw and argument, the kind */
void gentry_setup(gentry *e, int32_t idx, int32_t kill, const char *mode, const char *dir, int32_t map, const float *pos,
                  float yaw, int32_t arg, int32_t kind)
{
    gentry_reset(e);
    e->kill = kill != 0;
    e->unk_3c = (uint32_t)idx;
    e->next_map = map;
    ini_strncpy_mb((char *)&e->unk_ac, dir, 0x50);
    ini_strncpy_mb((char *)e->spawn + 0x14, mode, 0x50);
    memcpy(e->spawn, pos, 12);                                        /* +0x48 */
    memcpy(e->spawn + 0xc, &yaw, 4);                                  /* +0x54 */
    memcpy(e->spawn + 0x10, &arg, 4);                                 /* +0x58 */
    e->kind = kind;
}

/* FUN_0043b070 (thiscall on the entries 0x57980c): the first of the 32 not on — none: 0. It on, the high-water mark raised;
 * the template copied in (0xFC bytes), +5 keep, on again; its bounds (0x43ae30); 1 */
uint8_t gentries_add(gentries *m, const gentry *t, const float *lo, const float *hi, const float *at, float ang, uint8_t keep)
{
    int32_t i = 0;
    while (m->e[i].on)
        if (++i >= 32) return 0;
    m->e[i].on = 1;
    if (m->n < (uint32_t)i + 1u) m->n = (uint32_t)i + 1u;
    gentry *e = &m->e[i];
    memcpy(e, t, 0xfc);
    e->unk_05 = keep;
    e->on = 1;
    region_bounds(e, lo, hi, at, ang);
    return 1;
}

/* FUN_004402c0 (cdecl): the map's exits "data\map\<dir><name>.sen.z" (0x43d210: "SEN", version 0, 0x25C-byte records; absent:
 * none) copied out (new[]; the scratch block given back) — each record naming a map (+0x128): its directory form (0x4c3c20)
 * looked up (0x440b30; absent: RuntimeError, line 893, 0x80FF000F); a RegionEntry (one stack template for every record — the
 * port zeroes it once: retail's is the frame's dead stack, scrubbed at the call 0x4917f9) set up (0x43aad0: the record's index, kill flag +0x244,
 * mode +0, the directory, the map's index (its first word), position +0x22C, yaw +0x238 (degrees, 0x446eb0), +0x240, kind
 * +0x248) and added (0x43b070: box +0x110..+0x11C, origin +0x104, turn +0x23C (degrees, 0x445700), keep 1) — the entries full:
 * the handle released, 0x80004005 (quirk: the copy leaks). The copy freed, the handle released again; 0 */
int32_t map_exits_load(const char *name)
{
    const gscr_scene_calls *C = &g_gscr_scene_calls;
    char path[260];
    snprintf(path, sizeof path, "data\\map\\%s%s%s.z", cur_map_dir(), name, ".sen");   /* .rdata 0x530478, 0x530598 */
    unpack_buf u = { 0, 0 };
    uint32_t hdr[4];
    const uint8_t *src = C->sen_load(&u, hdr, path, 0x4e4553u, 0, 0x25c, 1);       /* "SEN" */
    if (!src) {
        C->sen_free2(&u);
        return 0;
    }
    uint32_t n = hdr[3];
    uint8_t *blk = new_n(n, 0x25c);
    memcpy(blk, src, n * 0x25cu);
    C->sen_free(&u);
    gentry t;                                                         /* one frame slot: the bytes no set-up writes carry over */
    memset(&t, 0, sizeof t);
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t *r = blk + 0x25cu * i;
        if (!r[0x128]) continue;
        char dir[260];
        strcpy(dir, (const char *)r + 0x128);
        path_dir(dir, '\\');
        const uint8_t *mrec = map_find(dir, 1);
        if (!mrec) {
            char msg[300];
            /* PORT-DEBT(rterror-report, stub, 0x4c3f70): retail formats the message from the status code and the name */
            snprintf(msg, sizeof msg, "%08lx %s", (unsigned long)0x80ff000fu, dir);
            rt_throw(893, ".\\game\\g_scene.cpp", msg);                /* .rdata 0x5300d8 */
        }
        const float yaw = xf32(ang_from_deg(*(const int32_t *)(const void *)(r + 0x238)));
        const float ang = xf32(deg_wrap_rad(xf32((long double)*(const int32_t *)(const void *)(r + 0x23c))));
        t.vt = g_gscr_scene.vt_entry;
        gentry_setup(&t, (int32_t)i, *(const int32_t *)(const void *)(r + 0x244), (const char *)r, dir,
                     *(const uint16_t *)(const void *)mrec, (const float *)(const void *)(r + 0x22c), yaw,
                     *(const int32_t *)(const void *)(r + 0x240), *(const int32_t *)(const void *)(r + 0x248));
        if (!gentries_add(g_genv.entries, &t, (const float *)(const void *)(r + 0x110), (const float *)(const void *)(r + 0x11c),
                          (const float *)(const void *)(r + 0x104), ang, 1)) {
            C->sen_free3(&u);
            return (int32_t)0x80004005;
        }
        n = hdr[3];
    }
    if (blk) g_sys.delete_arr(blk);
    C->sen_free2(&u);
    return 0;
}

/* FUN_0042e4f0: with a time-attack time and 20 hits or more (signed) — the warp script "warp<k>" (k: 1 west of x 0 (fcomp: NaN
 * too), + 2 from y 4 up) started (0x43e070), the time attack's records kept (0x49eef0, 0x49efa0) */
void scr_warp(void)
{
    const gscr_scene_refs *R = &g_gscr_scene;
    if (*R->ta_unset) return;
    if (*R->hits < 20) return;
    const gplayer *p = R->player[0];
    int32_t k = !(p->pos[0] >= 0.0f);
    if (p->pos[1] >= 4.0f) k += 2;                                    /* .rdata 0x52fbc8 */
    char buf[8];
    snprintf(buf, sizeof buf, "%s%d", "warp", k);                     /* .rdata 0x52fbb8, 0x52fbc0 */
    g_gscr_scene_calls.warp_start(buf, 0, 0, 0, 0);
    g_gscr_scene_calls.warp_rec();
    g_gscr_scene_calls.warp_rec2();
}
