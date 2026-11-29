/* gcredits.h — the credits roll's start 0x40c0c0 (cedrollctrl.cpp: the game cleared, 0x40c2b0's tail jmps), its end 0x40bda0
 * (0x40bfc0's tail jmp once the last line has left the screen; 0x40c0c0's own call when a roll is already on), its 20 ms
 * multimedia timer callback 0x40c070 and the ini path 0x406890 (the user save path + "ys6_win.ini"; also 0x42e600's).
 *   start: the 14 credits textures (.rdata 0x52cff0: data\menu\edcredit\st00..st12.dds, fin.dds; 0x4de640, A4R4G4B4, 1
 *          level, keep 2, pool 1; one missing: RuntimeError cedrollctrl.cpp line 372, 0x80004005 "-><name>") into 0x56eed4 [14];
 *          the 94 channels 0x56ef20 placed from the lines 0x5579a8 (x, 480, w, h, anchor 1, 0; mode 0x24041; their texture;
 *          uv 0, y / 256, 1, (y + h) / 256); the timer's bytes 0x56eed0 / 0x56eed1 cleared; timeBeginPeriod(wPeriodMin) once
 *          (0x56ef14 the users, TIMECAPS 0x56ef0c); timeSetEvent(20, 20, 0x40c070, 0, TIME_PERIODIC) → 0x56ef1c; on (0x56ef18).
 *   end:   off (0x56ef18 = 0); the timer killed (0x56ef1c = 0), the period's users down one (timeEndPeriod at 0); a callback in
 *          progress (0x56eed0): SleepEx(1, TRUE); 0x56eed0 / 0x56eed1 = 0; the 14 textures released (0x4dc450, list 0) and
 *          zeroed; the game cleared: 0x578c0d = 1 (ini GameFirstPlay), the clear rank 0x578c0e raised to difficulty + 1
 *          (0x579c2c 0..2; ini GameClearFlag), 4 and up wrapped to 0; the achievements (0x4c0150); the clear time
 *          ms = frames 0x579d0c × 1000 / 60 (64-bit, truncated) kept when smaller or the slot is 0, in dword [2 × (difficulty
 *          + 2)] (another difficulty: [0]) of 0x577794 (Catastrophe, 0x57a014 > 0) or 0x5777ac (retail's index: from the
 *          tables' third pair on — see gcredits.c); Steam's leaderboard (0x5b955c, 0x4c1230; never without Steam); record.ta2
 *          (0x4420e0, gtarec.c: 0x5777ac's 6 dwords only); ys6_win.ini loaded, [game] / [renderer] / [audio] / [input]
 *          written (0x4084c0, gquit.c), saved, freed.
 *   tick:  (stdcall, 5 arguments unread) with 0x56eed1 set: 0x56eed0 = 1, the update 0x40bfc0, the roll still on: its 94
 *          channels drawn (0x425500); 0x56eed0 = 0.
 * Retail globals behind g_gcredits (+ g_credits / g_credits_on, g_gmovie.cred, g_gscr_sys.cleared / clear_rank, g_ps,
 * g_ps_catastrophe, g_gupdate.frames); every callee one g_gcredits_calls field per retail call site (rhost: the ported
 * callees with the context their retail call would give them, the imports through retail's IAT). */
#pragma once
#include <stdint.h>
#include <windows.h>
#include <mmsystem.h>
#include <d3d9.h>
#include "gcache.h"
#include "ginifile.h"

#define CR_TEX_N 14

typedef struct gcredits_refs {            /* retail addresses in the comments */
    uint32_t *timer_id;                   /* 0x56ef1c the roll's timer event (0: none) */
    int32_t *timer_users;                 /* 0x56ef14 timeBeginPeriod's count (gteardown.h) */
    TIMECAPS *caps;                       /* 0x56ef0c (wPeriodMin the period) */
    uint8_t *busy;                        /* 0x56eed0 a callback in progress (gframe.h timer_on) */
    uint8_t *held;                        /* 0x56eed1 the callback runs only while set (gframe.h timer_held: 0x40bce0 / 0x40bd00) */
    IDirect3DTexture9 **tex;              /* 0x56eed4 [14] the credits textures */
    uint32_t *clear_ms;                   /* 0x5777ac record.ta2's 6 dwords (gdata.h ta2) */
    uint32_t *clear_ms_cat;               /* 0x577794 recordc.ta2's (gdata.h ta2_cat; 0x5777ac follows it) */
    void *const *lb;                      /* 0x5b955c Steam's leaderboards object (0: no Steam) */
    const uint8_t *here;                  /* 0x56ed8c common.ini UserProfileHere */
} gcredits_refs;
extern gcredits_refs g_gcredits;

typedef struct gcredits_calls {
    /* 0x40c0c0 (push ebp; and esp, ~7; sub 540h; esi edi: the body at ((E − 4) & ~7) − 0x548) */
    void (*st_end)(void);                 /* 0x40c0e5 → 0x40bda0 (a roll already on; depth: body) */
    IDirect3DTexture9 *(*st_tex)(const char *name, uint32_t fmt, uint32_t mips, int32_t keep, rc_texinfo *info,
                                 uint32_t pool);   /* 0x40c102 → 0x4de640 (body − 0x18) */
    MMRESULT (WINAPI *st_caps)(LPTIMECAPS tc, UINT n);    /* 0x40c1f4 → [0x52b3b0] timeGetDevCaps */
    MMRESULT (WINAPI *st_begin)(UINT ms);                 /* 0x40c201 → [0x52b3ac] timeBeginPeriod */
    MMRESULT (WINAPI *st_event)(UINT delay, UINT res, LPTIMECALLBACK cb, DWORD_PTR user, UINT fl);   /* 0x40c21a →
                                           * [0x52b3a8] timeSetEvent */
    LPTIMECALLBACK st_cb;                 /* 0x40c211 the callback handed over: 0x40c070 (rhost: retail's VA — its entry
                                           * hook brings the timer to credits_tick; the port's own build: credits_tick) */
    /* 0x40bda0 (SEH frame; sub 24Ch; ebx esi; the cookie: the body at E − 0x264) */
    MMRESULT (WINAPI *en_kill)(UINT id);  /* 0x40bdeb → [0x52b3a0] timeKillEvent */
    MMRESULT (WINAPI *en_end)(UINT ms);   /* 0x40be0e → [0x52b3b4] timeEndPeriod */
    DWORD (WINAPI *en_sleep)(DWORD ms, BOOL alertable);   /* 0x40be20 → [0x52b20c] SleepEx */
    void (*en_rel)(void *res, int32_t list);              /* 0x40be3b → 0x4dc450 (body − 8) */
    void (*en_achv)(void);                /* 0x40bebc → 0x4c0150 (body) */
    void (*en_lb)(void *lb, uint32_t ms, int32_t *zero);  /* 0x40bf21 → 0x4c1230 (thiscall on Steam's leaderboards, retn 8:
                                           * the clear time uploaded; its third argument a zeroed local) */
    void (*en_ta2)(void);                 /* 0x40bf26 → 0x4420e0 (body) */
    int32_t (*en_usp)(char *out, uint8_t here);           /* 0x40bf3b → 0x4c72b0 (body − 8; its result unread) */
    char *(*en_ini)(char *out);           /* 0x40bf45 → 0x406890 (body − 0xC) */
    cini *(*en_gi_init)(cini *f, const char *path);       /* 0x40bf56 → 0x4cbfe0 (body − 4) */
    int32_t (*en_gi_load)(cini *f);       /* 0x40bf66 → 0x4cc310 (body; its result unread) */
    void (*en_gcfg)(cini *f);             /* 0x40bf70 → 0x4084c0 (body − 4) */
    int32_t (*en_gi_save)(cini *f);       /* 0x40bf7c → 0x4c98e0 (body) */
    void (*en_gi_free)(cini *f);          /* 0x40bf90 → 0x40a2a0 (body) */
    /* 0x40c070 (no frame) */
    void (*tk_update)(void);              /* 0x40c080 → 0x40bfc0 (its entry: E − 4) */
    /* 0x406890 (esi; 2 arguments) */
    int32_t (*ip_usp)(char *out, uint8_t here);           /* 0x40689e → 0x4c72b0 (its entry: E − 0x10) */
} gcredits_calls;
extern gcredits_calls g_gcredits_calls;

MMRESULT credits_start(void);             /* FUN_0040c0c0 (EAX timeSetEvent's id) */
void credits_end(void);                   /* FUN_0040bda0 */
void CALLBACK credits_tick(UINT id, UINT msg, DWORD_PTR user, DWORD_PTR dw1, DWORD_PTR dw2);   /* FUN_0040c070 (stdcall,
                                           * retn 14h) */
char *ini_path(char *out);                /* FUN_00406890 (cdecl: EAX where "ys6_win.ini" went) */
