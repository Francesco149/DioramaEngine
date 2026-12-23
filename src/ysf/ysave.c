/* ysf/ysave.c — see ysf/ysave.h. */
#include "ysf/ysave.h"
#include <stdio.h>
#include <string.h>
#include "crt.h"
#include "gfile.h"
#include "gpath.h"
#include "gsave.h"
#include "nnk.h"
#include "pstats.h"
#include "sysapi.h"
#include <float.h>
#include "ani.h"
#include "crandom.h"
#include "gfade.h"
#include "gload.h"
#include "gmath.h"
#include "gobj.h"
#include "gregion.h"
#include "gscr_env.h"
#include "pacer.h"
#include "rhud.h"
#include "rscene.h"
#include "rstate.h"
#include "rdevice.h"
#include "rview.h"
#include "rdialog.h"
#include "../gwnddialognew.h"
#include "geax.h"
#include "ysf/audio.h"
#include "ysf/cache.h"
#include "ysf/gplayer.h"
#include "ysf/gstate.h"
#include "ysf/gstats.h"
#include "ysf/plstate.h"
#include "ysf/scene.h"
#include "ysf/skybox.h"
#include "../retail_data.h"

ysave_refs g_ysave;
ysave_calls g_ysave_calls;

/* YSF_004213d0: the dialog's OK does nothing */
void ysv_ok(void) {}

/* YSF_00420b40 (ECX buffer, EAX count, stack): n 24-byte vertices into the ring, 0: no lock */
uint8_t vb24_put(d3dvbuf *vb, uint32_t n, const void *v, uint32_t *start)
{
    void *p = d3dvbuf_lock_ring(vb, n, start, 24 * vb->pos, 24 * n);
    if (!p) return 0;
    memcpy(p, v, 24 * n);
    d3dvbuf_unlock(vb);
    return 1;
}

static uint32_t R32(const uint8_t *p, uint32_t off) { uint32_t v; memcpy(&v, p + off, 4); return v; }
static void W32(uint8_t *p, uint32_t off, uint32_t v) { memcpy(p + off, &v, 4); }
static uint32_t RI(const uint8_t *p, uint32_t off) { float v; memcpy(&v, p + off, 4); return (uint32_t)crt_ftol(v); }

typedef uint8_t (__attribute__((thiscall)) *cloud_put)(void *o, const char *name, const void *buf, uint32_t n);

/* YSF_00420d20 (Ys VI 0x43c3d0, cdecl): the game saved: the checkpoint taken, HP and MP = their max (live), the block copied, its header built, both parts
 * enciphered — the header's seed at +0x10, its CRC at +0xC (Ys VI: the other way round), the body's at +0xAC / +0xB0 from +0xBC on; then
 * Steam's cloud (a failure: a message box) and Galaxy's, 0; or Galaxy's and the local file, its HRESULT */
int32_t ysv_save(const char *name)
{
    const ysave_refs *g = &g_ysave;
    int32_t hr = 0;
    ycheckpoint();
    uint8_t *b = g_sys.new_arr(YSV_SIZE);
    g_ps->stats.hp = g_ps->stats.max_hp;
    g_ps->stats.mp = g_ps->stats.max_mp;
    memcpy(b, g->block, YSV_SIZE);
    W32(b, 0x34, R32(b, 0x298));                                       /* level */
    W32(b, 0x38, RI(b, 0x268));                                        /* HP */
    W32(b, 0x3c, RI(b, 0x270));                                        /* MP */
    W32(b, 0x40, RI(b, 0x264));
    W32(b, 0x44, RI(b, 0x26c));
    W32(b, 0x4c, R32(b, 0x294));                                       /* gold */
    W32(b, 0x48, RI(b, 0x280));                                        /* Exp */
    W32(b, 0x50, (uint32_t)g_ps->difficulty + 1u);
    W32(b, 0x58, (uint32_t)g_ps->rush);
    W32(b, 0x5c, (uint32_t)g_ps->half);
    W32(b, 0x60, (uint32_t)g_ps->unk_144c);
    W32(b, 0x64, *g->unk_5728);
    /* 0x420e2e: the enciphered "Ys3" (.rdata 0x55ace4) deciphered at +0: dead, the magic overwrites it */
    W32(b, 0, YSV_MAGIC);
    W32(b, 4, 1);
    W32(b, 8, YSV_SIZE);
    SYSTEMTIME t;
    g_ysave_calls.GetLocalTime(&t);
    sprintf((char *)b + 0x73, "%02d:%02d:%02d", t.wHour, t.wMinute, t.wSecond);
    sprintf((char *)b + 0x68, "%02d/%02d/%04d", t.wMonth, t.wDay, t.wYear);
    strcpy((char *)b + 0x7c, g->place);                                /* unbounded */
    for (int i = 0; i < 3; i++) W32(b, 0x14 + 4 * i, random_bits(11, 21));
    W32(b, 0xb8, random_bits(11, 21));
    memcpy(b + 0x20, "(o'-`o)Nacci,Thx", 17);                       /* .rdata 0x55ad08, enciphered there */
    const uint32_t body = random_bits(11, 21);
    W32(b, 0xac, body);
    nnk_encrypt(body, b + YSV_HDR, b + YSV_SIZE);
    W32(b, 0xb0, crc32_of(b + YSV_HDR, YSV_SIZE - YSV_HDR));
    W32(b, 0xb4, 0);
    const uint32_t hdr = random_bits(11, 21);
    W32(b, 0x10, hdr);
    nnk_encrypt(hdr, b + 0x30, b + YSV_HDR);
    W32(b, 0xc, crc32_of(b + 0x30, 0x30));
    if (*g->steam) {
        if (!(**(cloud_put **)*g->steam)(*g->steam, name, b, YSV_SIZE))
            g_ysave_calls.MessageBoxA(NULL, "Failed to write save\nto the Steam Cloud.", "Ys: The Oath in Felghana", 0x40);
        if (*g->gog) (*(cloud_put **)*g->gog)[1](*g->gog, name, b, YSV_SIZE);
    } else {
        if (*g->gog) (*(cloud_put **)*g->gog)[1](*g->gog, name, b, YSV_SIZE);
        char path[260];
        user_save_path(path, *g->here);
        strcat(path, name);
        gfile f = { g->file_vt, INVALID_HANDLE_VALUE, 0, 0, 0 };
        hr = file_create(&f, path, 0x8000000u);                        /* FILE_FLAG_SEQUENTIAL_SCAN */
        if (hr >= 0) hr = file_write(&f, b, YSV_SIZE, NULL);
        file_dtor(&f);
    }
    g_sys.delete_arr(b);
    return hr;
}

/* YSF_00421e70 (EDI, stack; Ys VI's map_change_start, gmisc.c): another map and no fall under way: 0x5c5bd4 cleared. With Steam up: its rich
 * presence cleared, then for a map other than 1, 5, 7, 41 the time attack's leaderboard or "Story Mode - <difficulty>". Then a change under way and
 * force 0: E_FAIL; else the frame's flags |= 3, the scripts halted, the map to go to, the visit's mode emptied: 0 */
ymapgo_refs g_ymapgo;
ymapgo_calls g_ymapgo_calls;
int32_t ymap_change(int32_t map, int32_t force)
{
    const ymapgo_refs *g = &g_ymapgo;
    if (*g->here != map && !*g->fell) *g->unk_5bd4 = 0;
    if (*g->steam_on && !*g->steam_off) {
        void *o = *(*g->steam_ctx)(g->steam_key);
        (*(void (__attribute__((thiscall)) *const **)(void *))o)[10](o);
        if (*g->board && map != 1 && map != 5 && map != 7 && map != 0x29) {
            if (*g->attack == 1) g_ymapgo_calls.find(ystage_of(map));
            else {
                char text[128];
                const int32_t d = *g->difficulty;
                sprintf(text, "%s - %s", "Story Mode",
                        *g->very_easy ? "Very Easy" : *g->easy ? "Easy" : *g->inferno ? "Inferno"
                        : d == 0 ? "Normal" : d == 1 ? "Hard" : d == 2 ? "Nightmare" : "Unknown");
                g_ymapgo_calls.presence(text);
            }
        }
    }
    if (!force && *g->next) return (int32_t)0x80004005u;
    *g->flags |= 3u;
    *g->halt = 1;
    *g->next = map;
    *g->mode = 0;
    return 0;
}

/* YSF_00421d10 (EAX map id): the time attack's stage of a boss's map, else -1 */
int32_t ystage_of(int32_t map)
{
    static const uint8_t at[15] = { 69, 67, 108, 128, 130, 83, 142, 159, 174, 188, 196, 206, 213, 226, 229 };
    for (int32_t i = 0; i < 15; i++)
        if (at[i] == map) return i + 1;
    return -1;
}

/* ---- the saves read, deleted (Ys VI: gsave.c) */
typedef uint8_t (__attribute__((thiscall)) *cloud_has)(void *o, const char *name);
typedef int32_t (__attribute__((thiscall)) *cloud_get)(void *o, const char *name, void *buf, uint32_t n);
typedef void (__attribute__((thiscall)) *cloud_del)(void *o, const char *name);
enum { YSV_E_CORRUPT = (int32_t)0x80FF0006, YSV_E_VERSION = (int32_t)0x80FF0003 };
static const char s_cap[] = "Ys: The Oath in Felghana";
static int steam_has(const char *name) { void *o = *g_ysave.steam; return o && (*(cloud_has **)o)[52 / 4](o, name); }
static int gog_has(const char *name) { void *o = *g_ysave.gog; return o && (*(cloud_has **)o)[16 / 4](o, name); }

/* YSF_004212d0 (ECX; Ys VI sv_delete 0x43c2c0): a cloud that has it deletes it (Steam's first): 1; else the local file: DeleteFileA's */
int32_t ysv_delete(const char *name)
{
    if (steam_has(name)) {
        (*(cloud_del **)*g_ysave.steam)[24 / 4](*g_ysave.steam, name);
        return 1;
    }
    if (gog_has(name)) {
        (*(cloud_del **)*g_ysave.gog)[12 / 4](*g_ysave.gog, name);
        return 1;
    }
    char path[260];
    user_save_path(path, *g_ysave.here);
    strcat(path, name);
    return g_ysave_calls.DeleteFileA(path);
}

/* a cloud's copy into b (a failure: a message box); 0: neither has it */
static int cloud_read(const char *name, uint8_t *b)
{
    if (steam_has(name)) {
        if ((*(cloud_get **)*g_ysave.steam)[1](*g_ysave.steam, name, b, YSV_SIZE) <= 0)
            g_ysave_calls.MessageBoxA(NULL, "Failed to read save\nfrom the Steam Cloud.", s_cap, 0x40);
        return 1;
    }
    if (gog_has(name)) {
        if ((*(cloud_get **)*g_ysave.gog)[2](*g_ysave.gog, name, b, YSV_SIZE) <= 0)
            g_ysave_calls.MessageBoxA(NULL, "Failed to read save\nfrom the GOG Cloud.", s_cap, 0x40);
        return 1;
    }
    return 0;
}

/* the local file's first n bytes: *opened 0 when there is none; the HRESULT */
static int32_t local_read(const char *name, uint8_t *b, uint32_t n, int *opened)
{
    char path[260];
    user_save_path(path, *g_ysave.here);
    strcat(path, name);
    gfile f = { g_ysave.file_vt, INVALID_HANDLE_VALUE, 0, 0, 0 };
    int32_t hr = file_open_read(&f, path, 0x8000000u);                 /* FILE_FLAG_SEQUENTIAL_SCAN */
    *opened = hr >= 0;
    if (hr >= 0) hr = file_read(&f, b, n, NULL);
    file_dtor(&f);
    return hr;
}

ygl_refs g_ygl;
ygl_calls g_ygl_calls;
/* the game block's fields by their offset (the address less 0x5c4118) */
#define GB(T, off) (*(T *)(void *)(g_ysave.block + (off)))
#define GI(off) GB(int32_t, off)
#define GF(off) GB(float, off)
#define GC(off) GB(uint8_t, off)

/* YSF_004213e0 (ECX; Ys VI sv_load 0x43ca80): the game loaded: a buffer with the live block, the file over it; magic, version 1 and size, the header's CRC, the
 * header deciphered, the body's CRC, the body deciphered, the header's leftovers zeroed; the new game's state, then the block; the gold's
 * cap; the way out to the saved map as "load". Failed: the "Data is corrupt." window and the new game's state. The status */
int32_t ysv_load(const char *name)
{
    int32_t st = 0;
    int opened;
    uint8_t *b = g_sys.new_arr(YSV_SIZE);
    memcpy(b, g_ysave.block, YSV_SIZE);
    if (!cloud_read(name, b)) st = local_read(name, b, YSV_SIZE, &opened);
    if (st >= 0) {
        if (R32(b, 0) != YSV_MAGIC || R32(b, 4) != 1 || R32(b, 8) != YSV_SIZE) st = YSV_E_VERSION;
        else if (crc32_of(b + 0x30, 0x30) != R32(b, 0xc)) st = YSV_E_CORRUPT;
        else {
            if (R32(b, 0x10)) nnk_decrypt(R32(b, 0x10), b + 0x30, b + YSV_HDR);
            if (crc32_of(b + YSV_HDR, YSV_SIZE - YSV_HDR) != R32(b, 0xb0)) st = YSV_E_CORRUPT;
            else {
                if (R32(b, 0xac)) nnk_decrypt(R32(b, 0xac), b + YSV_HDR, b + YSV_SIZE);
                W32(b, 0x10, 0), W32(b, 0xac, 0), W32(b, 0xc, 0), W32(b, 0xb0, 0), W32(b, 0xb4, 0);
                W32(b, 0, 0), W32(b, 4, 0), W32(b, 8, 0);
                ygame_reset();
                memcpy(g_ysave.block, b, YSV_SIZE);
                if (GI(0x294) > 999999 && GI(0x294) <= 9999999) GI(0x294) = 999999;
                uint8_t rec[0x64] = { 0 };                             /* from +0x19 on: retail's own frame, never written (dead_stack) */
                memcpy(rec, &GF(0x1b98), 16);                        /* where the save was made, the yaw */
                memcpy(rec + 0x10, &GI(0x1570), 4);
                memcpy(rec + 0x14, "load", 5);
                memset(&GF(0x1b98), 0, 16);
                g_ysky.flash->target = 1.0f;
                g_ysky.flash->alpha = 1.0f;
                g_ysky.flash->pending_map = GI(0x120);
                memcpy(g_ysky.flash->spawn, rec, sizeof rec);
                GC(0x29d) = 0xff;
                *g_ygl.halt = 1;
                *g_ygl.rush_exit = 0;
            }
        }
    }
    if (b) g_sys.delete_arr(b);
    if (st >= 0) return st;
    rdialog *w = pool_alloc(&g_gobj.pool[GP_WNDDIALOG], 0);
    if (w) w = dialog_new(w);
    if (w) {
        const float at[2] = { 320.0f, 236.0f };
        YSF_TABLE(0x55adb8, const char, jp_corrupt, [17]) = "\x83\x66\x81\x5b\x83\x5e\x82\xaa\x88\xd9\x8f\xed\x82\xc5\x82\xb7";
        dialog_setup(w, at, *g_ygl.lang == 1 ? "Data is corrupt." : jp_corrupt, 0);
        dialog_add(w, "OK", (uint32_t)(uintptr_t)g_ygl.ok_fn);
        dialog_layout(w);
        if (w->input != 1) {
            w->input = 1;
            w->t_open = *g_ygl.ms;
        }
        w->fast = 1;
    }
    ygame_reset();
    return st;
}

/* YSF_004218c0 (cdecl; Ys VI sv_info 0x43c740): a file's summary: out (0x7c bytes) = the header's from +0x30 deciphered, its difficulty less 1, the
 * status first: 1 good, 0 no file, else the error, its text at +0x4c. A cloud's copy: the whole file read (the buffer leaks), its header taken */
int32_t ysv_info(const char *name, uint8_t *out)
{
    YSF_TABLE(0x55ade4, const char, jp_none, [23]) = "\x83\x74\x83\x40\x83\x43\x83\x8b\x82\xaa\x82\xa0\x82\xe8\x82\xdc\x82\xb9\x82\xf1\x81\x42";   /* 0x55ade4 */
    YSF_TABLE(0x55ae10, const char, jp_bad, [27]) = "\x83\x74\x83\x40\x83\x43\x83\x8b\x82\xaa\x94\x6a\x91\xb9\x82\xb5\x82\xc4\x82\xa2\x82\xdc\x82\xb7\x81\x42";   /* 0x55ae10 */
    YSF_TABLE(0x55ae58, const char, jp_data, [25]) = "\x83\x66\x81\x5b\x83\x5e\x82\xaa\x94\x6a\x91\xb9\x82\xb5\x82\xc4\x82\xa2\x82\xdc\x82\xb7\x81\x42";   /* 0x55ae58 */
    YSF_TABLE(0x55ae40, const char, jp_ver, [23]) = "\x83\x6f\x81\x5b\x83\x57\x83\x87\x83\x93\x82\xaa\x88\xe1\x82\xa2\x82\xdc\x82\xb7\x81\x42";   /* 0x55ae40 */
    const int en = *g_ygl.lang == 1;
    char *text = (char *)out + 0x4c;
    uint8_t hdr[YSV_HDR];
    memset(out, 0, 0x7c);
    memset(hdr, 0, sizeof hdr);
    if (steam_has(name) || gog_has(name)) {
        uint8_t *b = g_sys.new_arr(YSV_SIZE);
        memcpy(b, g_ysave.block, YSV_SIZE);
        cloud_read(name, b);
        memcpy(hdr, b, YSV_HDR);
    } else {
        int opened;
        if (local_read(name, hdr, YSV_HDR, &opened) < 0) {
            if (!opened) strcpy(text, en ? "File doesn't exist." : jp_none);
            else {
                W32(out, 0, (uint32_t)YSV_E_CORRUPT);
                strcpy(text, en ? "File is corrupted." : jp_bad);
            }
            return (int32_t)R32(out, 0);
        }
    }
    if (R32(hdr, 0) != YSV_MAGIC || R32(hdr, 4) != 1 || R32(hdr, 8) != YSV_SIZE) {
        W32(out, 0, (uint32_t)YSV_E_VERSION);
        strcpy(text, en ? "Version mismatch." : jp_ver);
    } else if (crc32_of(hdr + 0x30, 0x30) != R32(hdr, 0xc)) {
        W32(out, 0, (uint32_t)YSV_E_CORRUPT);
        strcpy(text, en ? "File is corrupted." : jp_data);
    } else {
        if (R32(hdr, 0x10)) nnk_decrypt(R32(hdr, 0x10), hdr + 0x30, hdr + YSV_HDR);
        memcpy(out, hdr + 0x30, 0x7c);
        W32(out, 0x20, R32(out, 0x20) - 1u);
        W32(out, 0, 1);
    }
    return (int32_t)R32(out, 0);
}

/* YSF_004220d0 (Ys VI gload 0x4405c0): the map change. "continue": the checkpoint over the game block (0x5c5bd4 kept), resumed where it was taken; "load": the
 * sounds faded, a checkpoint at the end; "timeattack_init": the run's times 0. The quick mode's flag 0x5c5734 on the bosses' maps below; the visit's
 * state reset, the special textures, camera, regions, fog, entries, .aso files, the HUD; the map loaded, the archives it did not mark let go */
int32_t ygload(void)
{
    static const char *const quick[18] = { "s_25\\s_2502\\", "s_25\\s_2509\\", "s_25\\s_2510\\", "s_31\\s_3101\\", "s_31\\s_3106\\", "s_50\\s_5005\\",
        "s_50\\s_5105\\", "s_50\\s_5010\\", "s_50\\s_5110\\", "s_53\\s_5301\\", "s_53\\s_5302\\", "s_54\\s_5401\\", "s_54\\s_5402\\",
        "s_54\\s_5403\\", "s_54\\s_5404\\", "s_61\\s_6101\\", "s_61\\s_6105\\", "s_61\\s_6106\\" };
    const ygl_refs *g = &g_ygl;
    char *mode = &GB(char, 0xd0);
    int load = 0;
    if (!crt_stricmp("continue", mode)) {
        if (GI(0x15f4)) *g->kept_sword = GC(0x154c);
        const int32_t keep = GI(0x1abc);
        memcpy(g_ysave.block, g->ckpt, YSV_SIZE);
        nnk_decrypt(0xfd39af0au, g_ysave.block, g_ysave.block + YSV_SIZE);
        GF(0x1c04) = 0.0f;
        GI(0x1600)++;
        GF(0xc8) = GF(0x1ba4);
        memcpy(mode, "continue", 9);
        GI(0x1abc) = keep;
        memcpy(&GI(0xbc), &GI(0x1b98), 12);
        GI(0xcc) = GI(0x1570);
    } else {
        GI(0x1600) = 0;
        if (!crt_stricmp("load", mode)) {
            ybanks_fade(1);
            load = 1;
        } else if (!crt_stricmp("timeattack_init", mode)) *g->ta_now = *g->ta_split = 0;
    }
    if (*g->fade_bgm) ybanks_fade(1);
    GI(0x161c) = 0;
    if (GI(0x1620) > 0) {
        const char *dir = (const char *)*g->maps + 0xe8 * GI(0x124) + 4;
        for (int i = 0; i < 18; i++)
            if (!crt_stricmp(dir, quick[i])) { GI(0x161c) = 1; break; }
    }
    GF(0x188) = 0.0f;
    GF(0x1a8) = 0.0005f;                                            /* .rdata 0x563e88 */
    GI(0x128) = GI(0x120);
    GF(0x1ac) = 0.00015f;                                           /* .rdata 0x5646f8 */
    GI(0x120) = GI(0x124);
    *g->halt = 0;
    GI(0x19c) = GI(0x124) = GI(0x1a0) = GI(0x130) = GI(0x1a4) = GI(0x174) = GI(0x148) = 0;
    GC(0x17c) = GC(0x17d) = 0;
    *g->f605b54 = 0.0f;
    GF(0x1bdc) = g->diff_mul[GI(0x1530)];
    GI(0x178) = 0x30ff9000;
    GI(0x1b0) = 0;
    GC(0x180) = 0;
    GI(0x14fc) = GI(0x1800) = 0;
    g_rspecial->tex[1] = g->def_tex[0];
    g_rspecial->tex[2] = g->def_tex[1];
    g_rspecial->tex[0] = g->def_tex[2];
    rv_build();
    gcams_reset(g_genv.cams);
    if (!g_genv.cams->r[0].on) gcams_slot(g_genv.cams);
    gcam_reset(&g_genv.cams->r[0]);                                    /* its slot 0 */
    fog_reset(g_genv.fog);
    const float p[7] = { 0.0f, 0.0f, 0.0f, 1.0f, 10.0f, 150.0f, 0.02f };
    fog_put(g_genv.fog, p);
    gentries_reset(g_genv.entries);
    g->label[0] = 0;
    for (int i = 175; i >= 0; i--) yaso_free(&g->aso[i]);
    for (int i = 251; i >= 0; i--) g->ani[32 * i + 0x1c] = 0;
    for (int i = 0; i < 4; i++) g_hud.objs[i].on = 0;
    fpu_setup();
    pacer_measure();
    const int32_t r = ymap_load();
    for (int i = 251; i >= 0; i--) {
        uint8_t *a = g->ani + 32 * i;
        if (*(void **)(void *)(a + 4) && !a[0x1c]) yani_free(a);
    }
    rc_purge_resident();
    fpu_setup();
    GI(0x128) = 0;
    GI(0x12c) = -1;
    mode[0] = 0;
    memset(&GI(0xbc), 0, 20);
    *g->loaded = 1;
    if (load) ycheckpoint();
    return r;
}

/* the player's bar: hud_set (rhud.c) */
static void bar_set(rhud *h, int32_t id, float v, float max)
{
    volatile float t = v, m = max;
    h->hp_trail = h->on == id ? h->hp : t;
    h->hp = t;
    h->max_hp = m;
    h->on = id;
    h->flags = 6;
    h->unk_c = 0;
    h->unk_3c = (float)(((long double)h->unk_18 - 2.0) / m);
    hud_color(h);
}

/* YSF_00422730 (Ys VI map_load 0x43fac0): the visit's state, then the title, a demo or the map's script (which may name another map: again), the player's place, the
 * caps by difficulty, the HUD's bars; the music, the clip range, the LOD bias, the reverb, the player's animation files */
int32_t ymap_load(void)
{
    static const char *const demo[6] = { "demo1\\", "demo2\\", "demo3\\", "demo4\\", "demo5\\", "demo6\\" };
    static const char *const demo_dir[6] = { "s_10\\s_1010\\", "s_60\\s_6001\\", "s_60\\s_6001\\", "s_10\\s_1005\\", "s_00\\s_0000\\", "title\\" };
    const ygl_refs *g = &g_ygl;
    *g_yscene.chain = -1;
    if (*g->loaded) {
        flash_reset(g_ysky.flash);
        g_ysky.flash->alpha = 1.0f;
        g_ysky.flash->target = 0.0f;
    }
    *g->no_exit = 0;
    *g->fade_bgm = 0;
    if (GF(0x268) < 1.0f) {                                         /* dead: revived */
        GI(0x268) = GI(0x264);
        GI(0x270) = GI(0x26c);
    }
    for (;;) {
        const uint8_t *rec = *g->maps + 0xe8 * GI(0x120);
        const char *map = (const char *)rec + 4;
        GC(0x17f) = 0;
        GI(0x134) = 0;
        GF(0x1bc4) = 1.0f;
        GI(0x1bc0) = rec[2];
        const float w1 = random_f(), w2 = random_f();
        GF(0x18c) = (float)((long double)w1 * 0x1.921fb6p+2);       /* .rdata 0x562dd8 */
        GF(0x190) = (float)((long double)w2 * 0x1.921fb6p+2);
        GC(0x17e) = GC(0x1b4) = 0;
        GF(0x198) = 0.0f;
        GI(0x1bc8) = rec[3];                                         /* (compared with -1 first: a byte) */
        GF(0x1b8) = GF(0x1bc) = -FLT_MAX;                        /* .rdata 0x5646f4 */
        GF(0x1c0) = GF(0x1c4) = FLT_MAX;                         /* 0x563128 */
        GI(0x1570) = GI(0xcc);
        GI(0x1574) = GI(0x1560) = GI(0x14f8) = GI(0x1500) = GI(0x15e4) = GI(0x15e8) = GI(0x15f8) = GI(0x1608) = GI(0x1614) = 0;
        if (GI(0x15f4)) GI(0x1358) = GI(0x1360) = GI(0x1364) = 0;
        *g->ta_split = 0;
        for (uint32_t i = 0; i < *g->n_kinds; i++) *(uint32_t *)(void *)(*g->kinds + 0x200 * i + 0x70) = 0;
        g_yscene.clip[0] = 1.0f;
        g_yscene.clip[1] = 500.0f;                                     /* .rdata 0x562ea4 */
        GI(0x150c) = 0;
        GI(0x15d4) = 1;
        memset(&GC(0x1584), 0, 0x40);
        int k = -1;
        if (crt_stricmp(map, "title\\"))
            for (k = 0; k < 6 && crt_stricmp(map, demo[k]); k++) {}
        if (k < 6) {
            gwnddemo *w = pool_alloc(&g_gobj.pool[GP_WNDDEMO], 0);
            if (w) w = ydemo_new(w);
            if (w) {
                if (k < 0) g_ygl_calls.title_start(w);
                else g_ygl_calls.demo_start(w, demo_dir[k], k);
                GI(0x130) = 1;
                if (k == 5) GI(0x1bc8) = 36;
            }
            goto done;
        }
        ybanks_fade(0);
        char dir[264];
        map_dir(dir, map);
        yscript_start(dir, 0, 0, NULL, 0);
        if (*g_yscene.chain == -1) break;
        GI(0x120) = *g_yscene.chain;
        *g_yscene.chain = -1;
    }
    if (!GI(0x15d4)) {
        *g->hud_alpha = 0.0f;
        *g->hud_color = 0xffffffu;
    }
    gplayer *pl = *g_yscene.player;
    if (!pl) {
        if (g->busy[0] + g->busy[1] == 0) yplayer_place(&GF(0xbc), GF(0xc8));
    } else if (*g->rush_exit == 2) {
        *g->rush_exit = 0;
        memcpy(pl->spawn, &GF(0x1b98), 12);
        memcpy(pl->pos, pl->spawn, 12);
        pl->yaw = pl->heading = GF(0x1ba4);
        memset(&GF(0x1b98), 0, 16);
    }
    const int32_t cap = g->cap[GI(0x1530)];
    for (uint32_t a = 0x1378; a < 0x14e0; a += 4)
        if (cap < GI(a)) GI(a) = cap;
    for (uint32_t a = 0x21c; a < 0x21c + 0x48; a += 4)
        if (GI(a) > 2) {
            GI(a) = 2;
            GI(0x1370) |= 0x10;
            ps_update();
        }
    ypl_auras();
    ypl_auras2();
    if (pl) {
        bar_set(&g_hud.objs[0], *(const int32_t *)(const void *)((const uint8_t *)pl + 0x14), pl->stats.hp, pl->stats.max_hp);
        bar_set(&g_hud.objs[1], *(const int32_t *)(const void *)((const uint8_t *)pl + 0x14), pl->stats.mp, pl->stats.max_mp);
    }
done:
    if (*g_yscene.bgm_now != GI(0x1bc8)) ybgm_play(GI(0x1bc8), 1);
    g_sys.SleepEx(1, 1);
    GI(0x1370) |= 0x75;
    ps_update();
    yclip_set(g_yscene.clip[0], g_yscene.clip[1]);
    if (g_rs->samp[0][D3DSAMP_MIPMAPLODBIAS] != 0) {                   /* the bits of 0.0f */
        g_rs->samp[0][D3DSAMP_MIPMAPLODBIAS] = 0;
        IDirect3DDevice9_SetSamplerState(g_rd->dev, 0, D3DSAMP_MIPMAPLODBIAS, 0);
    }
    if (*g->reverb) {
        const struct { int32_t set; float scale; } p = { GI(0x1bc0), GF(0x1bc4) };
        if (*(const int32_t *)(const void *)(g_ypl.snd_dev + 4)) eaxl_env((void *)g_ypl.snd_dev, (const void *)&p);
        GI(0x1c8) = GI(0x1bc0);
    }
    if (crt_stricmp((const char *)*g->maps + 0xe8 * GI(0x120) + 4, "demo6\\")) {
        static const uint8_t armor[5] = { 6, 7, 8, 9, 10 }, more[5] = { 15, 16, 17, 11, 12 };
        ani_get(13);
        ani_get(14);
        const uint32_t i = (uint32_t)GI(0x1548) - 1u;
        if (i < 5) ani_get(armor[i]);
        const uint32_t j = (uint32_t)GI(0x1548) - 1u;
        if (j < 5) ani_get(more[j]);
    }
    return 0;
}
