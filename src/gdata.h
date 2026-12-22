/* gdata.h — the boot-time data loaders the app init's table set-up (gtables.c game_tables_init 0x445db0) calls: today its
 * retail gates g_gt_calls.scn_data / scene_list / bgm_def / rec_ta / rec_tac / rec_ta2 / rec_tac2 / eft_tex / eft_list.
 *   - the scenario data 0x440c00 (data\misc\{castinfo,enemyinfo,invinfo,gameinfo,eex}.dat.z → the actor kinds 0x578bf0, the
 *     enemy records 0x578a9c, the items 0x57dc08, the status curves 0x578aa0, the 64-byte stat records 0x578a98);
 *   - the scene list 0x4418f0 (data\map\scenelist.sl.z → the map records 0x578bfc, count 0x578bf8; each record's name
 *     becomes "<dir with '/'>: <name>", 0x4c3520 bounded to 48 bytes);
 *   - the music table 0x443390 (release\music\bgmdef.txt, the OS file system through the File class → 20-byte gbgm
 *     records new[] 0x578a94, count 0x578a8c);
 *   - the time attack's record files 0x440e90 "record.ta" (0x577a50 [54]), 0x441130 "recordc.ta" (0x5777c8 [54]),
 *     0x4413e0 "record.ta2" (0x5777ac [6 dwords]), 0x441670 "recordc.ta2" (0x577794 [6 dwords]) — from Steam Cloud, else GOG
 *     Galaxy's cloud, else the save directory (0x4c72b0); enciphered (nnk_decrypt) and CRC-checked (crc32_of); else reset;
 *   - the effect textures' / meshes' names 0x427ed0 (data\effect\eft\efttex.dat.z → image-name rows 367 + id,
 *     eftmesh.dat.z → model-name rows id);
 *   - the effect table 0x42a070 (data\effect\eft\eftlist.dat.z → new[] 0x578a70 [256] of dl_eft) and one effect's
 *     definitions 0x429dc0 ("<name>.ef2.z").
 * The unpacked-entry handle (0x4c1f00 / 0x4c1de0: the ported unpack_load's scratch block is port state — demo-review
 * LESSON), the File class 0x4c18xx, the save directory 0x4c72b0, MessageBoxA and the Steam / GOG cloud objects' virtuals stay
 * retail: calls struct, one pointer per call site (depth = the ESP below 0x445db0's call's entry, spdelta.py; a "SEVERAL"
 * line's thiscall virtuals pop their own arguments: the lowest value is the real one). new[] / delete[]: g_sys. The RuntimeError
 * throw: rterror.h (rt_format / rt_throw, as gtables.c). Formats: see the FORMATS block in gdata.c. */
#pragma once
#include <stdint.h>
#include "gactnew.h"
#include "gai.h"
#include "gload.h"
#include "gsave.h"
#include "gtables.h"
#include "gwndzzz.h"
#include "pstats.h"
#include "unpack.h"

enum {
    DL_SCN_N = 5,                         /* the scenario data's files (.rdata 0x5305d4) */
    DL_MAP_SIZE = 232,                    /* a map record */
    DL_MAP_DIR = 0x04,                    /* char[80] "s_02\\s_020c\\" */
    DL_MAP_NAME = 0x54,                   /* char[48] the place's name; the scene list makes it "s_02/s_020c/: <name>" */
    DL_BGM_MAX = 40,                      /* bgmdef's 800-byte stack table (more: retail writes past it) */
#ifdef DE_GAME_YSF
    DL_KIND_SIZE = 0x200,                 /* castinfo's record */
    DL_TA_N = 48,                         /* 3 difficulties × 16 stages */
    DL_TA_SIZE = 0x268,
    DL_TA2_N = 12,                        /* 6 × {ms, ?} */
    DL_TA2_SIZE = 0x58,
#else
    DL_KIND_SIZE = 0x80,                  /* castinfo's record */
    DL_TA_N = 54,                         /* ta_record's per file (3 difficulties × 18 stages) */
    DL_TA_SIZE = 0x2b0,                   /* record.ta / recordc.ta */
    DL_TA2_N = 6,                         /* record.ta2's dwords */
    DL_TA2_SIZE = 0x40,                   /* record.ta2 / recordc.ta2 */
#endif
#ifdef DE_GAME_YSF
    DL_IMG_EFT = 423,                     /* 0x587c40 = 0x57f174 + 84 x 423 */
    DL_EFT_DEF = 0x924, DL_EFT_CV = 0x1a0, DL_EFT_LINE = 1638,
    DL_EFT_N2 = 144,                      /* the second list's records at most */
    DL_EFT_ALL = 400,                     /* the table's records */
#else
    DL_IMG_EFT = 367,                     /* efttex's row 0 in the image-name table (.data 0x561b98 = 0x55a32c + 84 × 367) */
    DL_EFT_CV = 0x198, DL_EFT_LINE = 1461,
    DL_EFT_DEF = 0x91c,                   /* an .ef2 definition (2332 bytes) */
#endif
    DL_EFT_MAX = 200,                     /* efttex: count < 200; eftmesh: count ≤ 200 */
    DL_EFT_N = 256,                       /* the effect table's records (new[] 0x1400); eftlist: count ≤ 256 */
    DL_EFT_TMPL = 0xf0,                   /* an .ef2 template (240 bytes: geffect.h gpsys's first 0xF0; +8 its definition) */
    DL_EFT_CURVES = 17,                   /* a definition's key curves at +0x198, 0x68 bytes apart: {u32 n; {f32 a, v, c}[8]} */
};

typedef struct dl_eft {                   /* 20 bytes: an effect table record (0x578a70 [256], by id; geffect.h fxnew_refs.table) */
    uint8_t *defs;                        /* +0x00 new[] n × 0x91c definitions */
    uint8_t *tmpl;                        /* +0x04 new[] n × 0xF0 templates (+8 → defs + 0x91c · i) */
    uint8_t *pairs;                       /* +0x08 new[] npairs × 2 bytes: (template, delay) */
    uint32_t n;                           /* +0x0C */
    uint32_t npairs;                      /* +0x10 */
} dl_eft;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(dl_eft) == 20, "dl_eft");
#endif

typedef struct dl_refs {                  /* retail addresses in the comments */
    /* 0x440c00 */
    const char *const *scn_names;         /* .rdata 0x5305d4 [5] "data\\misc\\castinfo.dat.z", enemyinfo, invinfo, gameinfo, eex */
    const uint32_t *scn_rec_size;         /* .data 0x55a248 [5] 0x80, 0x108, 0xB8, 0x150, 0x40: header +8 must match */
    uint32_t *n_kinds;                    /* 0x577cec */
    gakind **kinds;                       /* 0x578bf0 new[] (gactnew.h; 128 bytes) */
    uint32_t *n_enemies;                  /* 0x577ce4 */
    gai_rec **enemies;                    /* 0x578a9c new[] (gai.h; 0x108 bytes) */
    pitem *items;                         /* 0x57dc08 (pstats.h g_ps_items; a static array: no count kept, no bound) */
    pcurve *curve;                        /* 0x578aa0 (pstats.h; 0x150 bytes a record — pcurve's first 0x124 known) */
    uint32_t *n_eex;                      /* 0x577ce8 */
    uint8_t **eex;                        /* 0x578a98 new[] 64-byte stat records (gboss1.h stat_recs) */
    /* 0x4418f0 */
    uint32_t *n_maps;                     /* 0x578bf8 */
    uint8_t **maps;                       /* 0x578bfc new[] 232-byte map records (gload.h g_gmapload.maps) */
    /* 0x443390 */
    uint32_t *n_bgm;                      /* 0x578a8c */
    gbgm **bgms;                          /* 0x578a94 new[] (gload.h) */
    /* the records */
    void *const *steam;                   /* 0x5b9558 Steam Cloud's object (0: none) */
    void *const *gog;                     /* 0x5b9554 GOG Galaxy's (0: none) */
    const uint8_t *profile_here;          /* 0x56ed8c common.ini UserProfileHere (0x4c72b0's second argument, movzx) */
    const void *file_vt;                  /* .rdata 0x52bdc0 File's vtable */
    ta_record *ta;                        /* 0x577a50 [54] (gwndzzz.h) */
    ta_record *ta_cat;                    /* 0x5777c8 [54] Catastrophe's */
    uint32_t *ta2;                        /* 0x5777ac [6]: 3 × {ms, ?} by difficulty (rtitle.h records) */
    uint32_t *ta2_cat;                    /* 0x577794 [6] Catastrophe's */
    /* the effects */
    gt_name *img;                         /* .data 0x55a32c [643] the image-name table (gtables.h; efttex: rows 367..566) */
    gt_name *model;                       /* .data 0x5735ec [200] the model-name table */
    dl_eft **eft;                         /* 0x578a70 new[] [256] */
} dl_refs;
extern dl_refs g_dl;

typedef struct dl_rec_calls {             /* one record loader's unported callees (each loader its own instance: one per site) */
    uint8_t (*steam_has)(void *o, const char *name);   /* [[0x5b9558]+0x34] FileExists (thiscall, pops 4; AL) */
    int32_t (*steam_size)(void *o, const char *name);  /* [[0x5b9558]+0x3C] GetFileSize (thiscall, pops 4) */
    int32_t (*steam_read)(void *o, const char *name, void *buf, uint32_t n);   /* [[0x5b9558]+4] FileRead (thiscall, pops 12) */
    int32_t (*steam_msg)(void *hwnd, const char *text, const char *cap, uint32_t type);   /* [0x52b308] MessageBoxA */
    uint8_t (*gog_has)(void *o, const char *name);     /* [[0x5b9554]+0x10] FileExists (thiscall, pops 4; AL) */
    int32_t (*gog_size)(void *o, const char *name);    /* [[0x5b9554]+0x14] GetFileSize (thiscall, pops 4) */
    int32_t (*gog_read)(void *o, const char *name, void *buf, uint32_t n);     /* [[0x5b9554]+8] FileRead (thiscall, pops 12) */
    int32_t (*gog_msg)(void *hwnd, const char *text, const char *cap, uint32_t type);     /* [0x52b308] MessageBoxA */
    int32_t (*path)(char *out, int32_t flag);          /* 0x4c72b0 (cdecl: the save directory; EAX unread) */
    int32_t (*open)(sv_file *f, const char *path, uint32_t attr);   /* 0x4c18f0 (thiscall, retn 8: File::OpenRead) */
    int32_t (*read)(sv_file *f, void *buf, uint32_t n, uint32_t *got);   /* 0x4c1aa0 (thiscall, retn 0Ch: File::Read) */
    void (*dtor)(sv_file *f);                          /* 0x4c1da0 (thiscall: File's destructor) */
} dl_rec_calls;

typedef struct dl_calls {                 /* the unported callees, one per retail call site (rhost: retail call gates) */
    /* 0x440c00 */
    void *(*scn_unpack)(unpack_buf *u, const char *name);   /* 0x440c71 → 0x4c1f00 (thiscall, retn 4; EAX the entry or 0);
                                           * depth 0x578 */
    void (*scn_free)(unpack_buf *u);      /* 0x440d9f → 0x4c1de0 (thiscall: the scratch block given back); depth 0x574 */
    void (*scn_free_none)(unpack_buf *u); /* 0x440de6 → 0x4c1de0 (the entry missing); depth 0x574 */
    void (*scn_free_bad)(unpack_buf *u);  /* 0x440e01 → 0x4c1de0 (header +8 ≠ the record size); depth 0x574 */
    /* 0x4418f0 */
    void *(*sl_unpack)(unpack_buf *u, const char *name);    /* 0x44194a → 0x4c1f00; depth 0x598 */
    void (*sl_free_bad)(unpack_buf *u);   /* 0x441974 → 0x4c1de0 (header +0 ≠ 0); depth 0x594 */
    void (*sl_free)(unpack_buf *u);       /* 0x441b08 → 0x4c1de0 (also the entry missing: no error); depth 0x594 */
    /* 0x443390: the File class (sv_file on the stack) */
    int32_t (*bgm_open)(sv_file *f, const char *path, uint32_t attr);   /* 0x4433f2 → 0x4c18f0 (FILE_FLAG_SEQUENTIAL_SCAN);
                                           * depth 0x69c */
    uint32_t (*bgm_size)(sv_file *f);     /* 0x443450 → 0x4c1cc0 (thiscall: GetSize); depth 0x694 */
    int32_t (*bgm_read)(sv_file *f, void *buf, uint32_t n, uint32_t *got);   /* 0x44346d → 0x4c1aa0 ((buf, size, NULL); EAX
                                           * unread); depth 0x6a0 + the first _alloca */
    void (*bgm_dtor)(sv_file *f);         /* 0x4435ff → 0x4c1da0; depth 0x694 + both _allocas */
    void (*bgm_token_out)(uint32_t off, uint32_t size);   /* strtok left its CRT's per-thread `_token` at the first _alloca'd
                                           * buffer + off (that buffer: ((entry − 0x694) − (size + 1)) & ~15, the probe
                                           * 0x4fba70's rounding): rhost writes retail's slot (as g_gt_calls.token_out) */
    /* the records: 0x440e90 "record.ta" — sites 0x440ee7 0x440efd 0x440f23 0x440f3a, 0x440f59 0x440f6f 0x440f95 0x440fac,
     * 0x440fc7 0x441034 0x441065 0x441077; depths 0x3f4 0x3f4 0x3fc 0x400, 0x3f4 0x3f4 0x3fc 0x400, 0x3f8 0x3f8 0x3fc 0x3f0 */
    dl_rec_calls ta;
    /* 0x441130 "recordc.ta" — 0x441187 0x44119d 0x4411c3 0x4411da, 0x4411f9 0x44120f 0x441235 0x44124c, 0x441267 0x4412dd
     * 0x44130e 0x441320; depths as 0x440e90's */
    dl_rec_calls ta_cat;
    /* 0x4413e0 "record.ta2" — 0x441436 0x44144c 0x44146f 0x441485, 0x4414a4 0x4414ba 0x4414dd 0x4414f3, 0x44150b 0x441576
     * 0x4415a1 0x4415b7; depths 0x180 0x180 0x188 0x18c, 0x180 0x180 0x188 0x18c, 0x184 0x184 0x188 0x17c */
    dl_rec_calls ta2;
    /* 0x441670 "recordc.ta2" — 0x4416c6 0x4416dc 0x4416ff 0x441715, 0x441734 0x44174a 0x44176d 0x441783, 0x44179b 0x4417fb
     * 0x441826 0x44183c; depths as 0x4413e0's */
    dl_rec_calls ta2_cat;
    /* 0x427ed0 */
    void *(*tex_unpack)(unpack_buf *u, const char *name);   /* 0x427f2a → 0x4c1f00 (efttex); depth 0x570 */
    void (*eft_free_err)(unpack_buf *u);  /* 0x427f47 → 0x4c1de0 (either file's error path: efttex's or eftmesh's handle);
                                           * depth 0x56c */
    void (*tex_free)(unpack_buf *u);      /* 0x428019 → 0x4c1de0; depth 0x56c */
    void *(*mesh_unpack)(unpack_buf *u, const char *name);  /* 0x42803a → 0x4c1f00 (eftmesh); depth 0x570 */
    void (*mesh_free)(unpack_buf *u);     /* 0x4280d5 → 0x4c1de0; depth 0x56c */
    /* 0x42a070 */
    void *(*list_unpack)(unpack_buf *u, const char *name);  /* 0x42a0e8 → 0x4c1f00 (eftlist); depth 0x568 */
    void (*list_free_err)(unpack_buf *u); /* 0x42a107 → 0x4c1de0; depth 0x564 */
    void (*list_free)(unpack_buf *u);     /* 0x42a1c1 → 0x4c1de0 (after the copy: 0x429dc0 reuses the scratch block);
                                           * depth 0x564 */
    void (*list_free2)(unpack_buf *u);    /* 0x42a22c → 0x4c1de0 (the handle's destructor: again); depth 0x564 */
    /* 0x429dc0 (its own entry: called at 0x42a1fc, depth 0x574 there) */
    void *(*ef2_unpack)(unpack_buf *u, const char *name);   /* 0x429e5a → 0x4c1f00; depth 0x14c */
    void (*ef2_free_none)(unpack_buf *u); /* 0x429e74 → 0x4c1de0; depth 0x148 */
    void (*ef2_free)(unpack_buf *u);      /* 0x42a042 → 0x4c1de0; depth 0x148 */
} dl_calls;
extern dl_calls g_dl_calls;

void scn_data_load(void);                 /* FUN_00440c00 (EAX 0x4c1de0's, unread) */
void scene_list_load(void);               /* FUN_004418f0 (EAX 0x4c1de0's, unread) */
void bgm_table_load(void);                /* FUN_00443390 (EAX 0x4c1da0's, unread) */
void ta_records_load(void);               /* FUN_00440e90 (EAX 0x49eeb0's, unread) */
void ta_records_cat_load(void);           /* FUN_00441130 */
void ta2_records_load(void);              /* FUN_004413e0 (EAX junk, unread) */
void ta2_records_cat_load(void);          /* FUN_00441670 (EAX junk, unread) */
void eft_names_load(void);                /* FUN_00427ed0 (EAX 0x4c1de0's, unread) */
void eft_table_load(void);                /* FUN_0042a070 (EAX 0x4c1de0's, unread) */
int32_t eft_load(dl_eft *e, const char *path);   /* FUN_00429dc0 (usercall: ESI e, one cdecl stack argument; EAX 0, or
                                           * 0x80FF0009 the entry missing — unread by 0x42a070) */
void str_cat_n(char *dst, const char *src, int32_t n);   /* FUN_004c3520 (cdecl): bounded strcat (n the buffer's size; SJIS-
                                           * safe through 0x4c34c0) */
