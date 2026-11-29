/* gcredits.c — the credits roll's start / end / timer callback and the ini path. See gcredits.h.
 * x87: retail's int → float conversions are `fild` + `fstp dword` (exact: the lines' coordinates are small); the uv terms
 * go through its dword temporaries (xf32); no other float arithmetic. */
#include "gcredits.h"
#include <string.h>
#include "retail_data.h"
#include "gmovie.h"
#include "gpath.h"
#include "gquit.h"
#include "gscr_sys.h"
#include "gtarec.h"
#include "gupdate.h"
#include "pstats.h"
#include "rcredits.h"
#include "rsprite.h"
#include "rterror.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

/* ---------- the port's own build's state (tools/rhost binds every pointer to retail's) ---------- */

static uint32_t s_timer_id;
static int32_t s_timer_users;
static TIMECAPS s_caps;
static uint8_t s_busy, s_held, s_here;
static IDirect3DTexture9 *s_tex[CR_TEX_N];
static uint32_t s_rec[16];                /* 0x577794 .. 0x5777d4: recordc.ta2's 6 dwords, record.ta2's 6, then what retail's
                                           * clear-time index reaches past them (0x5777c4 / 0x5777cc: other globals there) */
static void *s_lb;
gcredits_refs g_gcredits = { &s_timer_id, &s_timer_users, &s_caps, &s_busy, &s_held, s_tex, s_rec + 6, s_rec, &s_lb, &s_here };

/* .rdata 0x52cff0 [14] the credits textures' names */
RETAIL_STATIC(0x52cfd4, const char, s_st00, [28]) = "data\\menu\\edcredit\\st00.dds";
RETAIL_STATIC(0x52cfb8, const char, s_st01, [28]) = "data\\menu\\edcredit\\st01.dds";
RETAIL_STATIC(0x52cf9c, const char, s_st02, [28]) = "data\\menu\\edcredit\\st02.dds";
RETAIL_STATIC(0x52cf80, const char, s_st03, [28]) = "data\\menu\\edcredit\\st03.dds";
RETAIL_STATIC(0x52cf64, const char, s_st04, [28]) = "data\\menu\\edcredit\\st04.dds";
RETAIL_STATIC(0x52cf48, const char, s_st05, [28]) = "data\\menu\\edcredit\\st05.dds";
RETAIL_STATIC(0x52cf2c, const char, s_st06, [28]) = "data\\menu\\edcredit\\st06.dds";
RETAIL_STATIC(0x52cf10, const char, s_st07, [28]) = "data\\menu\\edcredit\\st07.dds";
RETAIL_STATIC(0x52cef4, const char, s_st08, [28]) = "data\\menu\\edcredit\\st08.dds";
RETAIL_STATIC(0x52ced8, const char, s_st09, [28]) = "data\\menu\\edcredit\\st09.dds";
RETAIL_STATIC(0x52cebc, const char, s_st10, [28]) = "data\\menu\\edcredit\\st10.dds";
RETAIL_STATIC(0x52cea0, const char, s_st11, [28]) = "data\\menu\\edcredit\\st11.dds";
RETAIL_STATIC(0x52ce84, const char, s_st12, [28]) = "data\\menu\\edcredit\\st12.dds";
RETAIL_STATIC(0x52ce68, const char, s_fin, [27]) = "data\\menu\\edcredit\\fin.dds";
RETAIL_STATIC_PTRS(0x52cff0, const char *const, s_tex_names, [CR_TEX_N]) = {
    s_st00, s_st01, s_st02, s_st03, s_st04, s_st05, s_st06, s_st07, s_st08, s_st09, s_st10, s_st11, s_st12, s_fin,
};

/* PORT-DEBT(credits-calls, stub, 0x4c1230): Steam's leaderboard upload (0x4c1230) is not ported — the port has no Steam (its
 * object 0x5b955c stays 0: the upload never runs) */
static void no_lb(void *lb, uint32_t ms, int32_t *zero) {}
gcredits_calls g_gcredits_calls = {
    credits_end, rc_tex_load, timeGetDevCaps, timeBeginPeriod, timeSetEvent, credits_tick,
    timeKillEvent, timeEndPeriod, SleepEx, rc_release, achv_rank, no_lb, ta2_records_save, user_save_path, ini_path,
    gini_init, gini_load, gq_cfg_game, gini_save, gini_free,
    credits_update,
    user_save_path,
};
#define C g_gcredits_calls
#define R g_gcredits

/* FUN_0040c0c0 (aligned frame): the roll's start — an old roll ended first (0x40bda0); the 14 textures (a missing one: a
 * RuntimeError); the 94 channels from their lines; the timer's flags cleared, the period begun once, the 20 ms periodic
 * timer; the roll on. EAX the timer's id */
MMRESULT credits_start(void)
{
    if (*g_credits_on) C.st_end();                                                    /* 0x40c0e5 */
    for (int i = 0; i < CR_TEX_N; i++) {
        IDirect3DTexture9 *t = C.st_tex(s_tex_names[i], 26, 1, 2, NULL, 1);           /* 0x40c102 (D3DFMT_A4R4G4B4) */
        R.tex[i] = t;
        if (!t) {
            char msg[300];
            rt_format(msg, sizeof msg, (int32_t)0x80004005u, s_tex_names[i], 0);   /* 0x40c25f (E_FAIL) */
            rt_throw(372, ".\\YOSHI\\cedrollctrl.cpp", msg);                         /* 0x40c280 (.rdata 0x52d048) */
        }
    }
    const gcred_rec *r = g_gmovie.cred;
    rchannel *ch = g_credits;
    for (int i = 0; i < CREDITS_N; i++, r++, ch++) {
        /* fild h, w; fld m32 0x52d068 (480.0f); fild x — each fstp dword */
        rs_channel_rect(ch, (float)r->x, 480.0f, (float)r->w, (float)r->h, 1, 0);     /* 0x40c14f */
        rs_channel_mode(ch, 0x24041);                                                 /* 0x40c15b */
        rs_channel_tex(ch, (IDirect3DBaseTexture9 *)R.tex[r->tex]);                   /* 0x40c16d */
        /* fild (y + h) (int add); fld m64 0x52d060 (0.00390625); fmul; fstp dword temp → v1; fimul y; fstp dword temp → v0 */
        const int32_t yh = (int32_t)((uint32_t)r->y + (uint32_t)r->h);
        const float v1 = xf32((long double)yh * 0.00390625L);
        const float v0 = xf32(0.00390625L * (long double)r->y);
        rs_channel_uv(ch, 0.0f, v0, 1.0f, v1);                                       /* 0x40c1bc */
    }
    const int32_t users = *R.timer_users;
    *R.held = 0;
    *R.busy = 0;
    if (users == 0) {
        C.st_caps(R.caps, sizeof *R.caps);                                            /* 0x40c1f4 (8) */
        C.st_begin(R.caps->wPeriodMin);                                               /* 0x40c201 */
        ++*R.timer_users;
    }
    const MMRESULT id = C.st_event(20, 20, C.st_cb, 0, TIME_PERIODIC);                /* 0x40c21a */
    *R.timer_id = id;
    *g_credits_on = 1;
    return id;
}

/* FUN_0040bda0 (SEH): the roll's end — off; the timer killed, the period ended with its last user; a callback in progress
 * let run (SleepEx(1, TRUE)); the timer's flags cleared; the textures released; the clear flags, the achievements, the clear
 * time, Steam's leaderboard, record.ta2 and ys6_win.ini (gcredits.h) */
void credits_end(void)
{
    *g_credits_on = 0;
    const uint32_t id = *R.timer_id;
    if (id) {
        C.en_kill(id);                                                                /* 0x40bdeb */
        *R.timer_id = 0;
    }
    if (*R.timer_users > 0 && --*R.timer_users == 0) C.en_end(R.caps->wPeriodMin);    /* 0x40be0e */
    if (*R.busy) C.en_sleep(1, TRUE);                                                 /* 0x40be20 */
    *R.held = 0;
    *R.busy = 0;
    for (int i = 0; i < CR_TEX_N; i++) {
        C.en_rel(R.tex[i], 0);                                                        /* 0x40be3b */
        R.tex[i] = NULL;
    }
    int32_t v = 0;                                                                    /* esi */
    uint8_t *rank = g_gscr_sys.clear_rank;
    *g_gscr_sys.cleared = 1;
    switch (g_ps->difficulty) {                                                       /* 0x579c2c (unsigned byte compares) */
    case 0: if (*rank < 1) *rank = 1; v = 2; break;
    case 1: if (*rank < 2) *rank = 2; v = 3; break;
    case 2: if (*rank < 3) *rank = 3; v = 4; break;
    default: break;
    }
    if (*rank >= 4) *rank = 0;
    C.en_achv();                                                                      /* 0x40bebc */
    /* mov eax, [0x579d0c]; mul 1000 (edx:eax); __aulldiv by 60 — the low dword */
    const uint32_t ms = (uint32_t)((uint64_t)(uint32_t)*g_gupdate.frames * 1000u / 60u);
    /* retail's index: [esi × 8 + table], esi = difficulty + 2 (another difficulty: 0) — from the tables' third pair on: past
     * record.ta2's 6 dwords for difficulty 1 / 2 (0x5777c4 / 0x5777cc), into record.ta2's for Catastrophe 1 / 2 */
    uint32_t *slot = (*g_ps_catastrophe > 0 ? R.clear_ms_cat : R.clear_ms) + 2 * v;
    if (*slot == 0 || ms < *slot) *slot = ms;
    void *lb = *R.lb;
    if (lb) {
        int32_t zero = 0;
        C.en_lb(lb, ms, &zero);                                                       /* 0x40bf21 */
    }
    C.en_ta2();                                                                       /* 0x40bf26 */
    char usp[260], path[260];
    C.en_usp(usp, *R.here);                                                           /* 0x40bf3b (unread) */
    C.en_ini(path);                                                                   /* 0x40bf45 */
    cini f;
    C.en_gi_init(&f, path);                                                           /* 0x40bf56 */
    C.en_gi_load(&f);                                                                 /* 0x40bf66 (its result unread) */
    C.en_gcfg(&f);                                                                    /* 0x40bf70 */
    C.en_gi_save(&f);                                                                 /* 0x40bf7c */
    C.en_gi_free(&f);                                                                 /* 0x40bf90 */
}

/* FUN_0040c070 (stdcall, retn 14h: the timer's callback): with 0x56eed1 set — busy, the update (0x40bfc0), the roll still on:
 * its 94 channels drawn; not busy */
void CALLBACK credits_tick(UINT id, UINT msg, DWORD_PTR user, DWORD_PTR dw1, DWORD_PTR dw2)
{
    (void)id; (void)msg; (void)user; (void)dw1; (void)dw2;
    if (!*R.held) return;
    *R.busy = 1;
    C.tk_update();                                                                    /* 0x40c080 */
    if (*g_credits_on)
        for (int i = 0; i < CREDITS_N; i++) rs_channel_draw(&g_credits[i]);           /* 0x40c096 */
    *R.busy = 0;
}

/* FUN_00406890 (cdecl): out ← the user save path (0x4c72b0) + "ys6_win.ini" (.rdata 0x52c518, 12 bytes); EAX where the
 * name went */
char *ini_path(char *out)
{
    C.ip_usp(out, *R.here);                                                           /* 0x40689e */
    char *e = out + strlen(out);
    memcpy(e, "ys6_win.ini", 12);
    return e;
}
