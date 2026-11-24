/* gsave.h — the save files (`ys6_%02d.nacci`, the pause menu's save / load / delete panels): the summary read 0x43c740,
 * the save 0x43c3d0, the load 0x43ca80, the delete 0x43c2c0; the new game's state 0x42f400; the CRC-32 0x4e4f60 / 0x4e4ff0 /
 * 0x4e5030; the seed draw 0x4e5a30. The file = the game block 0x579818 (0x96c bytes) whose first 0xb4 bytes are the
 * file's header (the block reserves them): see the format comment in gsave.c. Steam Cloud (the object *0x5b9558) and
 * GOG Galaxy's (*0x5b9554) take precedence over the local file; they, the File class 0x4c18xx, the save directory 0x4c72b0
 * and the OS calls stay retail through sv_calls. Retail globals behind pointers (sv_refs); tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "rmenu.h"
#include "rfx.h"
#include "rdialog.h"

#define SV_SIZE 0x96c                     /* the file = the game block */
#define SV_HDR 0xb4                       /* the header: the block's first 0xb4 bytes */
#define SV_MAGIC 0x367359u                /* "Ys6\0" */
#define SV_VERSION 4                      /* 3 still loads: size 0x954, its body CRC over 0x8a0 */
#define SV_E_CORRUPT ((int32_t)0x80FF0006)
#define SV_E_VERSION ((int32_t)0x80FF0003)

typedef struct sv_file {                  /* retail's File (vtable .rdata 0x52bdc0), on the stack: 5 dwords */
    const void *vt;                       /* +0x00 */
    int32_t handle;                       /* +0x04 −1 */
    uint32_t unk_8[3];                    /* +0x08 zero */
} sv_file;

typedef struct sv_systime {               /* SYSTEMTIME */
    uint16_t year, month, dow, day, hour, minute, second, ms;
} sv_systime;

typedef struct sv_refs {                  /* retail addresses in the comments (also g_ps 0x5799d0, g_ps_catastrophe 0x57a014) */
    uint8_t *block;                       /* 0x579818 the game block (SV_SIZE) */
    uint8_t *ckpt;                        /* 0x578cb8 the checkpoint: its copy, enciphered (GBLOCK_SEED) */
    void *const *steam;                   /* 0x5b9558 Steam Cloud's object (0: none) */
    void *const *gog;                     /* 0x5b9554 GOG Galaxy's (0: none) */
    const uint8_t *profile_here;          /* 0x56ed8c common.ini UserProfileHere (the save directory's flag) */
    const int32_t *lang;                  /* 0x55783c 1: English (the summary's file errors; else Shift-JIS) */
    const char *place;                    /* 0x577d10 the place's name (the summary's text, strcpy'd unbounded) */
    const void *file_vt;                  /* .rdata 0x52bdc0 File's vtable */
    const uint32_t *tag;                  /* .rdata 0x52ffb8 [4] + the byte 0x52ffc8: "(o'-`o)Nacci,Thx" enciphered (seed
                                           * 0xF4BC6579) */
    const uint32_t *magic_enc;            /* .rdata 0x52ffec 0x2629f5 ("Ys6\0" enciphered; its decipher is dead) */
    /* the load */
    float *ckpt_pos, *ckpt_yaw;           /* 0x57a0e8 [3] / 0x57a0f4 where a continue resumes */
    uint8_t *flags;                       /* 0x57a16c [0x18] (block +0x954: absent from version 3's files) */
    rflash *flash;                        /* 0x579628 the transition's fade (+0x74 its map, +0x78 its entrance record) */
    const int32_t *map;                   /* 0x579930 gvisit.map */
    uint8_t *unk_5a1d40;                  /* 0x5a1d40 */
    uint32_t cb_ok;                       /* the "Data is corrupt." dialog's OK: retail 0x43c3c0 (an empty function) */
    /* the new game 0x42f400 */
    const uint8_t *diff_pick;             /* 0x578c0f the difficulty picked */
    const uint8_t *ta_mode;               /* 0x578c10 1: a time attack */
    const int8_t *ta_stage;               /* 0x578c12 its stage (0 the boss rush) */
    int32_t *ta_on;                       /* 0x579cf0 */
    int32_t *stage_n;                     /* 0x579cf8 the run's stage */
    char *mode;                           /* 0x5798e0 gvisit.mode */
    uint32_t *ta_now, *ta_split;          /* 0x577cfc / 0x577cf8 */
    float *hud_alpha;                     /* 0x578a74 */
    uint32_t *hud_color;                  /* 0x578a78 */
    int32_t *unk_57a128;                  /* 0x57a128 (128) */
    const int8_t *start_level;            /* 0x578aa0 pcurve +0 (movsx: pl_level_set's argument) */
    const int32_t *title_map;             /* 0x577cdc → the checkpoint's next map (0x578dd4 = ckpt +0x11c) */
} sv_refs;
extern sv_refs g_sv;

typedef struct sv_calls {                 /* the callees that stay retail, one per call site (rhost: retail call gates).
                                           * depth = spdelta's ESP depth at the call (indirect thiscalls' pops given; where it
                                           * printed SEVERAL the MessageBoxA path's join, the lower value is the real one) */
    /* the delete 0x43c2c0 */
    uint8_t (*del_steam_has)(void *o, const char *name);   /* 0x43c2ec → [[0x5b9558]+0x34] (thiscall, pops 4; AL) depth 0x110 */
    void (*del_steam)(void *o, const char *name);          /* 0x43c2fe → [[0x5b9558]+0x18] (thiscall, pops 4) depth 0x110 */
    uint8_t (*del_gog_has)(void *o, const char *name);     /* 0x43c32b → [[0x5b9554]+0x10] (thiscall, pops 4; AL) depth 0x110 */
    void (*del_gog)(void *o, const char *name);            /* 0x43c33d → [[0x5b9554]+0x0C] (thiscall, pops 4) depth 0x110 */
    int32_t (*del_path)(char *out, int32_t flag);          /* 0x43c367 → 0x4c72b0 (cdecl: the save directory, GetUserNameA)
                                                            * depth 0x114 */
    int32_t (*del_file)(const char *path);                 /* 0x43c39d → DeleteFileA (import 0x52b1f0, stdcall) depth 0x114 */
    /* the save 0x43c3d0 */
    void (*sv_time)(sv_systime *t);                        /* 0x43c4cb → GetLocalTime (import 0x52b1ec) depth 0x144 */
    uint8_t (*sv_steam)(void *o, const char *name, const void *buf, uint32_t n);   /* 0x43c60d → [[0x5b9558]+0] (thiscall,
                                                            * pops 12; AL: written) depth 0x150 */
    int32_t (*sv_steam_msg)(void *hwnd, const char *text, const char *cap, uint32_t type);   /* 0x43c621 → MessageBoxA
                                                            * (import 0x52b308) depth 0x154 */
    void (*sv_gog_too)(void *o, const char *name, const void *buf, uint32_t n);    /* 0x43c641 → [[0x5b9554]+4] (thiscall,
                                                            * pops 12; EAX unread) depth 0x150 */
    void (*sv_gog)(void *o, const char *name, const void *buf, uint32_t n);        /* 0x43c662 → [[0x5b9554]+4] depth 0x150 */
    int32_t (*sv_path)(char *out, int32_t flag);           /* 0x43c671 → 0x4c72b0 depth 0x14c */
    int32_t (*sv_create)(sv_file *f, const char *path, uint32_t attr);   /* 0x43c6db → 0x4c1870 (thiscall, retn 8: File::Create,
                                                            * CREATE_ALWAYS, the directories made (0x4c7740)) depth 0x14c */
    int32_t (*sv_write)(sv_file *f, const void *buf, uint32_t n, uint32_t *done);   /* 0x43c6f1 → 0x4c1ba0 (thiscall, retn 0Ch)
                                                            * depth 0x150 */
    void (*sv_close)(sv_file *f);                          /* 0x43c707 → 0x4c1da0 (thiscall: File's destructor) depth 0x144 */
    /* the summary read 0x43c740 (depths below its aligned frame: `and esp, ~7`) */
    int32_t (*in_path)(char *out, int32_t flag);           /* 0x43c7b5 → 0x4c72b0 depth 0x224 */
    uint8_t (*in_steam_has)(void *o, const char *name);    /* 0x43c7ff → [[0x5b9558]+0x34] depth 0x208 */
    int32_t (*in_steam)(void *o, const char *name, void *buf, uint32_t n);   /* 0x43c83a → [[0x5b9558]+4] (thiscall, pops 12;
                                                            * the bytes read, ≤ 0 failed) depth 0x210 */
    uint8_t (*in_gog_has)(void *o, const char *name);      /* 0x43c862 → [[0x5b9554]+0x10] depth 0x208 */
    int32_t (*in_gog)(void *o, const char *name, void *buf, uint32_t n);     /* 0x43c89d → [[0x5b9554]+8] depth 0x210 */
    int32_t (*in_msg)(void *hwnd, const char *text, const char *cap, uint32_t type);   /* 0x43c8b1 → MessageBoxA (both clouds'
                                                            * failures share the site) depth 0x214 */
    int32_t (*in_open)(sv_file *f, const char *path, uint32_t attr);   /* 0x43c8ff → 0x4c18f0 (thiscall, retn 8: File::OpenRead)
                                                            * depth 0x20c */
    void (*in_close_none)(sv_file *f);                     /* 0x43c93c → 0x4c1da0 depth 0x204 */
    int32_t (*in_read)(sv_file *f, void *buf, uint32_t n, uint32_t *done);   /* 0x43c955 → 0x4c1aa0 (thiscall, retn 0Ch)
                                                            * depth 0x210 */
    void (*in_close_bad)(sv_file *f);                      /* 0x43c998 → 0x4c1da0 depth 0x204 */
    void (*in_close)(sv_file *f);                          /* 0x43c9b1 → 0x4c1da0 depth 0x204 */
    /* the load 0x43ca80 */
    uint8_t (*ld_steam_has)(void *o, const char *name);    /* 0x43caf1 → [[0x5b9558]+0x34] depth 0x1ac */
    int32_t (*ld_steam)(void *o, const char *name, void *buf, uint32_t n);   /* 0x43cb0d → [[0x5b9558]+4] depth 0x1b4 */
    int32_t (*ld_steam_msg)(void *hwnd, const char *text, const char *cap, uint32_t type);   /* 0x43cb24 → MessageBoxA
                                                            * depth 0x1b8 */
    uint8_t (*ld_gog_has)(void *o, const char *name);      /* 0x43cb3f → [[0x5b9554]+0x10] depth 0x1ac */
    int32_t (*ld_gog)(void *o, const char *name, void *buf, uint32_t n);     /* 0x43cb5b → [[0x5b9554]+8] depth 0x1b4 */
    int32_t (*ld_gog_msg)(void *hwnd, const char *text, const char *cap, uint32_t type);     /* 0x43cb72 → MessageBoxA
                                                            * depth 0x1b8 */
    int32_t (*ld_path)(char *out, int32_t flag);           /* 0x43cb8d → 0x4c72b0 depth 0x1b0 */
    int32_t (*ld_open)(sv_file *f, const char *path, uint32_t attr);   /* 0x43cbff → 0x4c18f0 depth 0x1b0 */
    void (*ld_close_none)(sv_file *f);                     /* 0x43cc17 → 0x4c1da0 depth 0x1a8 */
    int32_t (*ld_read)(sv_file *f, void *buf, uint32_t n, uint32_t *done);   /* 0x43cc2e → 0x4c1aa0 depth 0x1b4 */
    void (*ld_close_bad)(sv_file *f);                      /* 0x43cc46 → 0x4c1da0 depth 0x1a8 */
    void (*ld_close)(sv_file *f);                          /* 0x43cc5d → 0x4c1da0 depth 0x1a8 */
    void (*ld_layout)(rdialog *w);        /* 0x43cefc → 0x49a500 (dialog_layout, ported; gated as in title_mode_pick / game_over:
                                           * its text object's set-up is retail's) depth 0x1a8 */
    /* ported callees with gates of their own (rhost: their contexts at the entry a retail call would have) */
    void (*reset_ok)(int32_t keep_ta, int32_t kit);    /* 0x43cd36 → 0x42f400 (the good load; depth 0x1bc) */
    void (*reset_bad)(int32_t keep_ta, int32_t kit);   /* 0x43cf13 → 0x42f400 (after "Data is corrupt."; depth 0x1b0) */
    void (*level_set)(uint32_t lv);       /* 0x42f55f → 0x42f310 (pl_level_set; depth 0x10) */
    void (*stats_sword)(void);            /* 0x42f579 → 0x42ecf0 (ps_update, the swords' loop; depth 0xc) */
    void (*stats_all)(void);              /* 0x42f58f → 0x42ecf0 (ps_update, 0x75; depth 0xc) */
} sv_calls;
extern sv_calls g_sv_calls;

uint32_t crc32_table(uint32_t *t);        /* FUN_004e4f60 (cdecl: the 256 entries, polynomial 0xEDB88320; EAX the last) */
uint32_t crc32_with(const uint8_t *p, uint32_t n, const uint32_t *t);   /* FUN_004e4ff0 (cdecl) */
uint32_t crc32_of(const void *p, uint32_t n);   /* FUN_004e5030 (cdecl: the table on the stack, then 0x4e4ff0) */
uint32_t random_bits(uint32_t lo, uint32_t hi);   /* FUN_004e5a30 (cdecl: g_crandom's draws until one has lo..hi bits set) */
int32_t sv_delete(const char *name);      /* FUN_0043c2c0 (cdecl: 1 from a cloud, else DeleteFileA's BOOL) */
int32_t sv_save(const char *name);        /* FUN_0043c3d0 (cdecl: the File's HRESULT; 0 with a cloud) */
int32_t sv_info(const char *name, rm_saveinfo *out);   /* FUN_0043c740 (cdecl: out's first dword — 1, 0 no file, or an error) */
int32_t sv_load(const char *name);        /* FUN_0043ca80 (cdecl: 0, or < 0: "Data is corrupt.") */
void game_reset(int32_t keep_ta, int32_t kit);   /* FUN_0042f400 (cdecl: the new game's block, its checkpoint; every caller
                                           * passes (0, 0)) */
void wnddialog_free(void *o);             /* FUN_00436470 (cdecl: GoWndDialog's pool free — 0x43ca80's unwind only) */
