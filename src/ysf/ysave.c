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
#include "ysf/gstate.h"

ysave_refs g_ysave;
ysave_calls g_ysave_calls;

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
