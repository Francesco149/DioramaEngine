/* gscr_sys.h — the event script's scene, map, sound and system handlers: the next region's chain (0x43d460 — the map record
 * by directory 0x440b30 and the path helpers 0x4c3c20 / 0x4c3640 are gscr_scene.c's), a map change by name (0x490df0), the label (0x43d000),
 * 0x57a118 (0x43d410), the music stopped / its volume command (0x43d430 → 0x4d4e30, 0x43d450 → 0x4d5310), a sound command 7
 * (0x443350 → 0x4d5580), a sound effect's end (0x496e80 → 0x4d55e0 → 0x4d6000), the map's fog zones (.sfo: 0x43f2e0 →
 * 0x43b370 → 0x43ae30 / 0x4c6580: gscr_scene.c region_bounds / box_order), camera regions (.scm: 0x440940 → 0x439200, the backbuffer's aspect 0x4d7170 / 0x4d71d0)
 * and the unused .sbe (0x43f980), 0x5797b0 / 0x5797b4 (0x490ed0), a sword's level (0x42f3e0), the achievements (0x4c0220
 * 0x4c0280 0x4c02e0 0x4c0340 0x4c0390, 0x4c0150 → 0x4c00d0) and the clear record (0x40c2b0). Retail globals behind
 * pointers (also gload.h g_gload / g_gmapload / g_gbgm, gsound.h g_gsound, gregion.h's managers through g_gload, pstats.h
 * g_ps, gplitem.h g_gplitem.ta_on, rdevice.h g_rd); the unported callees and the ported ones reaching gates one pointer per
 * retail call site; tools/rhost binds both (rh_gscra.inc). */
#pragma once
#include <stdint.h>
#include "gregion.h"
#include "gscr_scene.h"
#include "unpack.h"

typedef struct gscr_sys_refs {            /* retail addresses in the comments */
    int32_t *unk_57a118;                  /* 0x57a118 (0x43d410: −1 keeps it) */
    int32_t *unk_5797b0;                  /* 0x5797b0 (0x490ed0's first operand) */
    float *unk_5797b4;                    /* 0x5797b4 (1 / its second, 1 for 0) */
    const int32_t *music_id;              /* 0x5dd59c the music's bank entry (the sound thread's commands 2 / 3) */
    const uint32_t *snd_now;              /* 0x5dd598 the sound thread's clock (0x4d6000 against a voice's start) */
    const uint8_t *steam, *galaxy;        /* 0x56eeac / 0x56eead an achievement back-end is up */
    const uint8_t *ta_unset;              /* 0x578c12 the time attack's time unset (rhud.h) */
    uint8_t *cleared;                     /* 0x578c0d the game cleared (0x40c2b0 sets it) */
    uint8_t *clear_rank;                  /* 0x578c0e the difficulties cleared (1..3; 4 and above wrap to 0) */
} gscr_sys_refs;
extern gscr_sys_refs g_gscr_sys;

typedef void *gss_load_fn(unpack_buf *u, uint32_t *hdr, const char *name, uint32_t magic, uint32_t ver, uint32_t size,
                          int32_t missing_ok);   /* 0x43d210 (gactnew.c scene_file_load; ECX u, EDX hdr, 5 cdecl) */
typedef void gss_free_fn(unpack_buf *u);  /* 0x4c1de0 (gactnew.c scene_file_free; thiscall) */
typedef struct gscr_sys_calls {           /* one per retail call site (rhost: retail call gates, or a ported callee's entry
                                           * context: the running function's entry ESP − the frame there − its arguments − 4) */
    /* 0x490df0: no frame */
    void (*map_go)(int32_t map, int32_t a);   /* 0x490e09 → 0x43dcb0 (cdecl: the map change's start, Steam's rich presence;
                                           * at − 0) */
    /* 0x43f2e0: push −1 / handler / fs:0; sub esp 130h (the cookie); 4 pushes; the cookie (0x150) */
    gss_load_fn *sfo_load;                /* 0x43f374 → 0x43d210 (at − 0x164: sprintf's 5 arguments still pushed) */
    gss_free_fn *sfo_free, *sfo_free2;    /* 0x43f3cc / 0x43f471 → 0x4c1de0 (− 0x150) */
    /* 0x440940 / 0x43f980: push −1 / handler / fs:0; sub esp 124h (the cookie); 4 pushes; the cookie (0x144) */
    gss_load_fn *scm_load;                /* 0x4409d6 → 0x43d210 (− 0x158) */
    gss_free_fn *scm_free, *scm_free2;    /* 0x440a25 / 0x440a62 → 0x4c1de0 (− 0x144) */
    gss_load_fn *sbe_load;                /* 0x43fa17 → 0x43d210 (− 0x158) */
    gss_free_fn *sbe_free, *sbe_free2;    /* 0x43fa6b / 0x43fa8c → 0x4c1de0 (− 0x144) */
    /* the achievements: no frame, 0x4c00d0 (cdecl: unlocked through Steam / Galaxy) at the wrapper's entry ESP */
    void (*achv0)(int32_t k);             /* 0x4c023d (0x4c0220: 0) */
    void (*achv2)(int32_t k);             /* 0x4c029d (0x4c0280: 2) */
    void (*achv4)(int32_t k);             /* 0x4c02fd (0x4c02e0: 4) */
    void (*achv6)(int32_t k);             /* 0x4c035e (0x4c0340: 6) */
    void (*achv13)(int32_t k);            /* 0x4c037a (0x4c0340: 13) */
    void (*achv7)(int32_t k);             /* 0x4c03ad (0x4c0390: 7) */
    void (*achv11)(int32_t k);            /* 0x4c016d (0x4c0150: 11) */
    void (*achv12)(int32_t k);            /* 0x4c0180 (0x4c0150: 12) */
    /* 0x40c2b0: no frame; its tail jumps keep its entry ESP (the gate's call at entry + 4) */
    uint32_t (*clear_save[4])(void);      /* 0x40c2e4 0x40c2fa 0x40c30e 0x40c324 → 0x40c0c0 (the credits roll's start, gcredits.c; tail jmps; EAX returned) */
    void (*clear_achv[4])(void);          /* 0x40c2df 0x40c2f5 0x40c309 0x40c31f → 0x4c0150 (ported; its entry − 4) — both
                                           * arrays by branch: difficulty 2, 1, 0 raised; nothing raised */
    /* 0x42f3e0: no frame */
    void (*stats)(void);                  /* 0x42f3f8 → 0x42ecf0 (pstats.c ps_update, ported; a tail jmp: its entry =
                                           * 0x42f3e0's) */
} gscr_sys_calls;
extern gscr_sys_calls g_gscr_sys_calls;

const uint8_t *scene_chain(const char *dir);   /* FUN_0043d460 (cdecl): RuntimeError for an unknown map */
void map_goto(const char *dir, int32_t unused);   /* FUN_00490df0 (stdcall, retn 8) */
void label_set(const char *s);            /* FUN_0043d000 (cdecl) */
int32_t set_57a118(int32_t v);            /* FUN_0043d410 (cdecl; EAX v) */
void bgm_stop(int32_t ms);                /* FUN_0043d430 (cdecl) */
void music_fade(int32_t ms);              /* FUN_004d4e30 (cdecl) */
void music_cmd(int32_t a, int32_t b);     /* FUN_0043d450 (cdecl; its tail 0x4d5310) */
void se_cmd7(int32_t id, int32_t a, int32_t b);   /* FUN_00443350 (cdecl; its tail 0x4d5580) */
uint8_t se_done(int32_t id, int32_t window);      /* FUN_00496e80 (stdcall, retn 8; AL) */
uint32_t se_playing(int32_t id, int32_t window);  /* FUN_004d55e0 (cdecl; EAX 0 / 1, or 0 without banks) */
int32_t bank_busy(const void *bank, uint32_t now, int32_t window);   /* FUN_004d6000 (thiscall, retn 8) */
int32_t map_sfo(const char *name);        /* FUN_0043f2e0 (cdecl; EAX 0) */
gzone *fog_zone_new(gfog *m, const float *param, const float *lo, const float *hi, const float *origin, float angle,
                    uint8_t keep);        /* FUN_0043b370 (thiscall, retn 18h) */
int32_t map_scm(const char *name);        /* FUN_00440940 (cdecl; EAX 0) */
gcam *gcam_spawn(gcams *m, const void *rec);   /* FUN_00439200 (thiscall, retn 4) */
long double rd_aspect_w(void);            /* FUN_004d7170 (cdecl; st0) */
long double rd_aspect0(void);             /* FUN_004d71d0 (cdecl; st0) */
int32_t map_sbe(const char *name);        /* FUN_0043f980 (cdecl; EAX 0) */
int32_t set_5797b0(int32_t a, int32_t n); /* FUN_00490ed0 (stdcall, retn 8; EAX a) */
void sword_level(int32_t k, int32_t lv);  /* FUN_0042f3e0 (cdecl) */
void achv_0(void);                        /* FUN_004c0220 (cdecl) */
void achv_2(void);                        /* FUN_004c0280 (cdecl) */
void achv_4(void);                        /* FUN_004c02e0 (cdecl) */
void achv_6(void);                        /* FUN_004c0340 (cdecl) */
void achv_7(void);                        /* FUN_004c0390 (cdecl) */
void achv_rank(void);                     /* FUN_004c0150 (cdecl) */
uint32_t game_cleared(void);              /* FUN_0040c2b0 (cdecl; EAX 0x40c0c0's) */
