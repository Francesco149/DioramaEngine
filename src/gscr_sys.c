/* gscr_sys.c — the event script's scene, map, sound and system handlers. See gscr_sys.h. x87: each retail `fstp dword`
 * forced (xf32), the float copies retail moves through fld / fstp too (xf32), its dword moves as plain copies; long double
 * where retail keeps a value on the x87 stack (the in-game 24-bit precision control rounds each operation alike); compares
 * decoded as retail branches (NaN noted). Blocks retail also sees from g_sys.new_arr / delete_arr (rhost: retail's CRT). */
#include "gscr_sys.h"
#include <stdio.h>
#include <string.h>
#include "crt.h"
#include "gactnew.h"
#include "gload.h"
#include "gplitem.h"
#include "gsound.h"
#include "mbcs.h"
#include "pstats.h"
#include "rdevice.h"
#include "rterror.h"
#include "strutil.h"
#include "sysapi.h"
#include "win32.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

static int32_t s_57a118, s_5797b0, s_music_id;
static float s_5797b4;
static uint32_t s_snd_now;
static uint8_t s_steam, s_galaxy, s_ta_unset, s_cleared, s_clear_rank;
gscr_sys_refs g_gscr_sys = { &s_57a118, &s_5797b0, &s_5797b4, &s_music_id, &s_snd_now, &s_steam, &s_galaxy, &s_ta_unset,
                             &s_cleared, &s_clear_rank };

/* PORT-DEBT(scr-sys-calls, stub, 0x43dcb0): the map change's start (0x43dcb0: the next map, Steam's rich presence) is not
 * ported — the port's own build changes no map from a script */
static void no_map_go(int32_t map, int32_t a) {}
/* PORT-DEBT(scr-sys-calls, stub, 0x4c00d0): the achievements' unlock (0x4c00d0: Steam / Galaxy) is not ported — the port's
 * own build unlocks none */
static void no_achv(int32_t k) {}
/* PORT-DEBT(scr-sys-calls, stub, 0x40c0c0): the clear record's save (0x40c0c0) is not ported — the port's own build keeps it
 * in memory only */
static uint32_t no_clear_save(void) { return 0; }
gscr_sys_calls g_gscr_sys_calls = {
    no_map_go, scene_file_load, scene_file_free, scene_file_free, scene_file_load, scene_file_free, scene_file_free,
    scene_file_load, scene_file_free, scene_file_free, no_achv, no_achv, no_achv, no_achv, no_achv, no_achv, no_achv, no_achv,
    { no_clear_save, no_clear_save, no_clear_save, no_clear_save }, { achv_rank, achv_rank, achv_rank, achv_rank }, ps_update,
};

static const char s_map_fmt[] = "data\\map\\%s%s%s.z";   /* .rdata 0x530478 */

/* the current map's directory (its record +4) */
static inline const char *map_dir_cur(void) { return (const char *)(*g_gmapload.maps + 0xe8 * g_gload.visit->map + 4); }

/* a new[] of n × size bytes as retail's multiply sizes it (mul; seto; neg; or: 0xFFFFFFFF on overflow) */
static void *new_n(uint32_t n, uint32_t size)
{
    const uint64_t m = (uint64_t)n * size;
    return g_sys.new_arr((m >> 32) ? 0xffffffffu : (uint32_t)m);
}

/* FUN_0043d460 (cdecl): dir (copied into 264 bytes, a trailing '\' added: 0x4c3c20) — its map record (0x440b30) becomes the
 * map the region load chains to (0x5676f8, the record's index word); none: RuntimeError (g_scene.cpp line 663, 0x80FF000F
 * "->dir"). EAX the record */
const uint8_t *scene_chain(const char *dir)
{
    char s[264];
    snprintf(s, sizeof s, "%s", dir);
    path_dir(s, '\\');
    const uint8_t *r = map_find(s, 1);                                /* gscr_scene.c (0x440b30) */
    if (!r) {
        char msg[300];
        rt_format(msg, sizeof msg, (int32_t)0x80ff000fu, dir, 0);
        rt_throw(663, ".\\game\\g_scene.cpp", msg);                   /* .rdata 0x5300d8 */
    }
    uint16_t k;
    memcpy(&k, r, 2);
    *g_gmapload.chain = k;
    return r;
}

/* FUN_00490df0 (stdcall, retn 8): to the map whose directory is dir (0x440b30; none: nothing) — 0x43dcb0 (its index, 0); the
 * second operand unread */
void map_goto(const char *dir, int32_t unused)
{
    (void)unused;
    const uint8_t *r = map_find(dir, 1);
    if (!r) return;
    uint16_t k;
    memcpy(&k, r, 2);
    g_gscr_sys_calls.map_go(k, 0);
}

/* FUN_0043d000 (cdecl): the script label (0x5a1d50) ← s */
void label_set(const char *s) { strcpy(g_gload.label, s); }

/* FUN_0043d410 (cdecl): 0x57a118 ← v (−1: kept); EAX it */
int32_t set_57a118(int32_t v)
{
    if (v == -1) v = *g_gscr_sys.unk_57a118;
    *g_gscr_sys.unk_57a118 = v;
    return v;
}

/* FUN_0043d430 (cdecl): no music playing (0x578c14 0); with music on, faded out over ms (its tail jmp to 0x4d4e30) */
void bgm_stop(int32_t ms)
{
    *g_gmapload.bgm = 0;
    if (*g_gbgm.music_on) music_fade(ms);
}

/* FUN_004d4e30 (cdecl): under the slot queue's lock, with two slots free (unsigned): command 3 for the music's entry (its
 * +0x10 0, +0x14 ms, when one was found), then command 2 delayed by ms */
void music_fade(int32_t ms)
{
    EnterCriticalSection(g_gsound.lock);
    const uint32_t nfree = *g_gsound.slots_free;
    *g_gsound.locked = 1;
    if (nfree >= 2) {
        gs_slot *s = gs_slot_alloc(3, 0, *g_gscr_sys.music_id);
        if (s) {
            s->loop = 0;
            s->vol = (uint32_t)ms;
        }
        gs_slot_alloc(2, (uint32_t)ms, *g_gscr_sys.music_id);
    }
    LeaveCriticalSection(g_gsound.lock);
    *g_gsound.locked = 0;
}

/* FUN_0043d450 (cdecl): with music on (its tail jmp into 0x4d5310) — under the lock, with a slot free: command 3 for the
 * music's entry with a, b (+0x10 / +0x14) when one was found */
void music_cmd(int32_t a, int32_t b)
{
    if (!*g_gbgm.music_on) return;
    EnterCriticalSection(g_gsound.lock);
    *g_gsound.locked = 1;
    if (*g_gsound.slots_free >= 1) {
        gs_slot *s = gs_slot_alloc(3, 0, *g_gscr_sys.music_id);
        if (s) {
            s->loop = (uint32_t)a;
            s->vol = (uint32_t)b;
        }
    }
    LeaveCriticalSection(g_gsound.lock);
    *g_gsound.locked = 0;
}

/* FUN_00443350 (cdecl): with effects on and a sound manager (its tail jmp into 0x4d5580) — under the lock, with a slot free:
 * command 7 for entry id with a, b */
void se_cmd7(int32_t id, int32_t a, int32_t b)
{
    if (!*g_gsound.play_effect || !*g_gsound.banks) return;
    EnterCriticalSection(g_gsound.lock);
    *g_gsound.locked = 1;
    if (*g_gsound.slots_free >= 1) {
        gs_slot *s = gs_slot_alloc(7, 0, id);
        if (s) {
            s->loop = (uint32_t)a;
            s->vol = (uint32_t)b;
        }
    }
    LeaveCriticalSection(g_gsound.lock);
    *g_gsound.locked = 0;
}

/* FUN_00496e80 (stdcall, retn 8; AL): sound effect id done — always with effects off; else not playing (0x4d55e0) */
uint8_t se_done(int32_t id, int32_t window)
{
    if (!*g_gsound.play_effect) return 1;
    return (uint8_t)(~se_playing(id, window) & 1u);
}

/* FUN_004d55e0 (cdecl): entry id busy (0x4d6000 at the sound thread's clock); 0 without a sound manager */
uint32_t se_playing(int32_t id, int32_t window)
{
    gs_bank *b = *g_gsound.banks;
    if (!b) return 0;
    return (uint32_t)bank_busy(&b[id], *g_gscr_sys.snd_now, window);
}

/* FUN_004d6000 (thiscall, retn 8): the entry busy — no voices: 0; a play pending: 1; else a voice playing (GetStatus bit 0,
 * the status zeroed before each call) with window 0, or started within window of now (|now − start| as a signed dword: jl) */
int32_t bank_busy(const void *bank, uint32_t now, int32_t window)
{
    const gs_bank *b = bank;
    if (!b->voice) return 0;
    if (b->pending) return 1;
    for (uint32_t i = 0; i < b->fx.nvoice; i++) {
        DWORD st = 0;
        IDirectSoundBuffer_GetStatus(b->voice[i].buf, &st);
        if (!(st & 1)) continue;
        if (!window) return 1;
        const uint32_t d = now - b->voice[i].t0, m = (uint32_t)((int32_t)d >> 31);
        if ((int32_t)((d ^ m) - m) < window) return 1;
    }
    return 0;
}

typedef struct sfo_rec {                  /* 64 bytes: a .sfo fog zone */
    float origin[3];                      /* +0x00 */
    float lo[3], hi[3];                   /* +0x0C / +0x18 its box about the origin */
    float start, end;                     /* +0x24 the fog's (fog_param's terms a, b) */
    uint32_t rgb;                         /* +0x2C */
    int32_t keep;                         /* +0x30 (the first record's: every zone's keep) */
    uint8_t unk_34[0xc];
} sfo_rec;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(sfo_rec) == 0x40 && __builtin_offsetof(sfo_rec, rgb) == 0x2c, "sfo_rec");
#endif

/* FUN_0043f2e0 (cdecl): the map's "data\map\<dir><name>.sfo.z" (0x43d210: "SFO", version 0, 64-byte records; absent: none)
 * copied out (new[]; the scratch block given back) — the first 16 records, each a zone's parameters (0x43b2d0: its colour,
 * start, end, the blend rate 0.02): record 0 the map's zone (0x43b340), the rest positioned zones (0x43b370: the record's box
 * and origin, angle 0, keep — quirk: the first record's flag for all). The copy freed, the handle released again; 0 */
int32_t map_sfo(const char *name)
{
    const gscr_sys_calls *C = &g_gscr_sys_calls;
    char path[260];
    snprintf(path, sizeof path, s_map_fmt, map_dir_cur(), name, ".sfo");   /* .rdata 0x53049c */
    unpack_buf u = { 0, 0 };
    uint32_t hdr[4];
    const void *src = C->sfo_load(&u, hdr, path, 0x4f4653u, 0, 0x40, 1);   /* "SFO" */
    if (src) {
        uint32_t n = hdr[3];
        sfo_rec *blk = new_n(n, 0x40);
        memcpy(blk, src, n << 6);
        C->sfo_free(&u);
        if (n > 16) n = 16;
        for (uint32_t i = 0; i < n; i++) {
            const sfo_rec *r = &blk[i];
            float p[7];
            fog_param(p, r->rgb, xf32(r->start), xf32(r->end), 0x1.47ae14p-6f);   /* .rdata 0x52fec8 0.02f */
            if (!i) fog_put(g_gload.fog, p);
            else fog_zone_new(g_gload.fog, p, r->lo, r->hi, r->origin, 0.0f, blk[0].keep != 0);
        }
        if (blk) g_sys.delete_arr(blk);
    }
    C->sfo_free2(&u);
    return 0;
}

/* FUN_0043b370 (thiscall, retn 18h): zone 0 taken if free (0x43b210); the first free of 16 taken (none: 0), n raised past it
 * — its parameters (7 floats), keep, its shape (0x43ae30). EAX it */
gzone *fog_zone_new(gfog *m, const float *param, const float *lo, const float *hi, const float *origin, float angle, uint8_t keep)
{
    if (!m->zone[0].on) fog_slot(m);
    int32_t i = 0;
    while (m->zone[i].on)
        if (++i >= 16) return 0;
    m->zone[i].on = 1;
    if (m->n < (uint32_t)(i + 1)) m->n = (uint32_t)(i + 1);
    gzone *z = &m->zone[i];
    memcpy(z->param, param, 28);
    z->keep = keep;
    region_bounds(z, lo, hi, origin, xf32(angle));                   /* gscr_scene.c (0x43ae30) */
    return z;
}

/* FUN_00440940 (cdecl): the map's "data\map\<dir><name>.scm.z" (0x43d210: "SCM", version 0, 0x410-byte records; absent:
 * RuntimeError) copied out (new[]; the scratch block given back), each record a camera region (0x439200). The copy freed, the
 * handle released again; 0 */
int32_t map_scm(const char *name)
{
    const gscr_sys_calls *C = &g_gscr_sys_calls;
    char path[260];
    snprintf(path, sizeof path, s_map_fmt, map_dir_cur(), name, ".scm");   /* .rdata 0x5305b4 */
    unpack_buf u = { 0, 0 };
    uint32_t hdr[4];
    const void *src = C->scm_load(&u, hdr, path, 0x4d4353u, 0, 0x410, 0);   /* "SCM" */
    uint32_t n = hdr[3];
    uint8_t *blk = new_n(n, 0x410);
    memcpy(blk, src, 0x410u * n);
    C->scm_free(&u);
    for (uint8_t *r = blk; n; n--, r += 0x410) gcam_spawn(g_gload.regions, r);
    if (blk) g_sys.delete_arr(blk);
    C->scm_free2(&u);
    return 0;
}

/* FUN_00439200 (thiscall, retn 4): the first free of 64 camera regions taken, n raised past it (none: index −1 — retail then
 * writes the region before the array); the record's 0x3E0 bytes to +0x60 (the two specs, the offset, fovy, rate …), keep
 * its +0x3A8 bit 0, its shape (0x43ae30 from +0x3E0 / +0x3EC / +0x3F8, the angle +0x408), both specs' boxes ordered
 * (0x4c6580); a backbuffer not 4:3 (0x4d71d0's aspect not 1: fcomp, NaN too) narrows the look-at spec's box: min x v → v −
 * f/16·v, max x + f/16·that (f 0x4d7170's, the double v kept). EAX it */
gcam *gcam_spawn(gcams *m, const void *rec)
{
    int32_t i = 0;
    while (m->r[i].on)
        if (++i >= 64) {
            i = -1;
            break;
        }
    if (i >= 0) {
        m->r[i].on = 1;
        if (m->n < (uint32_t)(i + 1)) m->n = (uint32_t)(i + 1);
    }
    gcam *g = m->r + i;
    const uint8_t *s = rec;
    memcpy((uint8_t *)g + 0x60, s, 0x3e0);
    g->keep = s[0x3a8] & 1;
    float ang;
    memcpy(&ang, s + 0x408, 4);
    region_bounds(g, (const float *)(const void *)(s + 0x3e0), (const float *)(const void *)(s + 0x3ec),
                  (const float *)(const void *)(s + 0x3f8), xf32(ang));   /* gscr_scene.c (0x43ae30, 0x4c6580) */
    box_order(g->spec_at.shape.box);
    box_order(g->spec_eye.shape.box);
    if (rd_aspect0() == 1.0) return g;
    float *b = g->spec_at.shape.box;
    const double v = b[0];
    b[0] = xf32((long double)v - rd_aspect_w() * 0.0625 * (long double)v);   /* .rdata 0x52fed0 */
    b[3] = xf32(rd_aspect_w() * 0.0625 * b[0] + b[3]);
    return g;
}

/* FUN_004d7170 (cdecl; st0): 1 with StretchAspect; else, the backbuffer wider than 4:3 of its height (w against 4h/3 as
 * ints: the multiply wrapping, the division truncating; fcom, test ah, 41h): 1 − (w / (4h/3) − 1); else 1 */
long double rd_aspect_w(void)
{
    if (g_rd->cfg.stretch_aspect) return 1.0L;
    const int32_t c = (int32_t)(g_rd->pp.BackBufferHeight * 4u) / 3;
    const long double w = (long double)(int32_t)g_rd->pp.BackBufferWidth, h = (long double)c;
    if (!(w > h)) return 1.0L;
    const long double q = w / h;
    const long double d = q - 1.0L;
    return 1.0L - d;
}

/* FUN_004d71d0 (cdecl; st0): the backbuffer's width aspect against 4:3 (0x5da370, the config's aspect[0]) */
long double rd_aspect0(void) { return g_rd->cfg.aspect[0]; }

/* FUN_0043f980 (cdecl): the map's "data\map\<dir><name>.sbe.z" (0x43d210: "SBZ", version 0, 0x1B0-byte records; absent:
 * none) copied out (new[]; the scratch block given back) and freed unread; the handle released again; 0 */
int32_t map_sbe(const char *name)
{
    const gscr_sys_calls *C = &g_gscr_sys_calls;
    char path[260];
    snprintf(path, sizeof path, s_map_fmt, map_dir_cur(), name, ".sbe");   /* .rdata 0x5304c4 */
    unpack_buf u = { 0, 0 };
    uint32_t hdr[4];
    const void *src = C->sbe_load(&u, hdr, path, 0x5a4253u, 0, 0x1b0, 1);   /* "SBZ" */
    if (src) {
        const uint32_t n = hdr[3];
        void *blk = new_n(n, 0x1b0);
        memcpy(blk, src, 0x1b0u * n);
        C->sbe_free(&u);
        if (blk) g_sys.delete_arr(blk);
    }
    C->sbe_free2(&u);
    return 0;
}

/* FUN_00490ed0 (stdcall, retn 8): 0x5797b4 ← 1 / n (n a signed int; 0: 1), 0x5797b0 ← a; EAX a */
int32_t set_5797b0(int32_t a, int32_t n)
{
    float v = 1.0f;
    if (n) v = xf32(1.0L / (long double)n);
    *g_gscr_sys.unk_5797b4 = xf32(v);
    *g_gscr_sys.unk_5797b0 = a;
    return a;
}

/* FUN_0042f3e0 (cdecl): sword k's level lv (the equip block's +0x64 + 16k), the swords' attack recomputed (dirty 0x10; its
 * tail jmp to 0x42ecf0) */
void sword_level(int32_t k, int32_t lv)
{
    g_ps->equip.sword[k].level = lv;
    g_ps->dirty |= 0x10u;
    g_gscr_sys_calls.stats();
}

/* an achievement back-end up (0x56eeac Steam, 0x56eead Galaxy) */
static inline int achv_on(void) { return *g_gscr_sys.steam || *g_gscr_sys.galaxy; }

/* FUN_004c0220 (cdecl): achievement 0 (0x4c00d0) with a back-end, outside the time attack (0x579cf0) */
void achv_0(void)
{
    if (achv_on() && !*g_gplitem.ta_on) g_gscr_sys_calls.achv0(0);
}

/* FUN_004c0280 (cdecl): achievement 2 likewise */
void achv_2(void)
{
    if (achv_on() && !*g_gplitem.ta_on) g_gscr_sys_calls.achv2(2);
}

/* FUN_004c02e0 (cdecl): achievement 4 likewise */
void achv_4(void)
{
    if (achv_on() && !*g_gplitem.ta_on) g_gscr_sys_calls.achv4(4);
}

/* FUN_004c0390 (cdecl): achievement 7 likewise */
void achv_7(void)
{
    if (achv_on() && !*g_gplitem.ta_on) g_gscr_sys_calls.achv7(7);
}

/* FUN_004c0340 (cdecl): with a back-end (both flags read once): achievement 6 outside the time attack; in it, 13 when its
 * time is set (0x578c12 clear) */
void achv_6(void)
{
    const uint8_t s = *g_gscr_sys.steam, g = *g_gscr_sys.galaxy;
    if (!s && !g) return;
    if (!*g_gplitem.ta_on) {
        g_gscr_sys_calls.achv6(6);
        return;
    }
    if ((s || g) && !*g_gscr_sys.ta_unset) g_gscr_sys_calls.achv13(13);
}

/* FUN_004c0150 (cdecl): with a back-end: achievement 11 on difficulty 2, 12 in Catastrophe mode (0x57a014 above 0) */
void achv_rank(void)
{
    if (!achv_on()) return;
    if (g_ps->difficulty == 2) g_gscr_sys_calls.achv11(11);
    if (*g_ps_catastrophe > 0) g_gscr_sys_calls.achv12(12);
}

/* FUN_0040c2b0 (cdecl): the game cleared (0x578c0d) — the clear record (0x578c0e, unsigned) raised to the difficulty + 1
 * when below it (difficulty 0..2), else wrapped to 0 from 4 up; then the achievements (0x4c0150) and the record's save
 * (0x40c0c0, a tail jmp; EAX its) */
uint32_t game_cleared(void)
{
    const gscr_sys_calls *C = &g_gscr_sys_calls;
    const int32_t d = g_ps->difficulty;
    const uint8_t c = *g_gscr_sys.clear_rank;
    *g_gscr_sys.cleared = 1;
    if (d == 0 && c < 1) {
        *g_gscr_sys.clear_rank = 1;
        C->clear_achv[2]();
        return C->clear_save[2]();
    }
    if (d == 1 && c < 2) {
        *g_gscr_sys.clear_rank = 2;
        C->clear_achv[1]();
        return C->clear_save[1]();
    }
    if (d == 2 && c < 3) {
        *g_gscr_sys.clear_rank = 3;
        C->clear_achv[0]();
        return C->clear_save[0]();
    }
    if (c >= 4) *g_gscr_sys.clear_rank = 0;
    C->clear_achv[3]();
    return C->clear_save[3]();
}
