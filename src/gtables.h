/* gtables.h — the app init's game-table set-up 0x445db0 (app_init 0x40a320's call 0x40a7bd; no arguments: IDA's
 * "usercall EDI / ESI" is its callee-saved pushes, EDI's 20 comes from `lea edi, [ebx+14h]` after the icon loop) and the
 * tables it builds itself:
 *   - the sound effect table 0x443630 (data\wave\effect\effectdef.txt → new[] 0x578a90 of gs_effect, count 0x577ce0;
 *     gsound.h's reader gs_play) and its preload 0x443db0 (GS_FX_PRELOAD records loaded up front);
 *   - the text substitutions 0x4486f0 (ini [kernel] TextFilter_Dictionary, a user file: "from<TAB>to" lines → strutil.h's
 *     str_substs 0x5a0890; unset by default: nothing happens);
 *   - the two bitmap fonts' glyph tables (rfont.h rbmfont): 0x42d4c0 the timer / popup font 0x57cba8 (24 × 24 cells,
 *     21 a row, on image slot 7 = 512 × 128), 0x42d010 the menus' font 0x57d378 (16 × 17 cells, 16 a row, character 33 in
 *     cell 1, on image slot 6 = 256 × 128);
 *   - the region managers' arrays (gregion.h): entries 0x43b140, fog zones 0x43b910, cameras 0x43a920;
 *   - the image-name table's generated rows (rfx.h g_imgtex: 643 records of {kind, path[80]} at .data 0x55a32c, record k
 *     loaded by 0x443f40 into slot k + 1): the debris 52..366 (0x443f40), the menu icons 567..642 (0x445db0: the items'
 *     icons 0..72, then tl_14 / em_05 / sw_04b; "z_" prefixed with a 32-bit backbuffer) — and its loads (0x443f40);
 *   - the shared models (ractor.h g_models 0x577d34, 200 names at .data 0x5735f0, filled by the effect-mesh loader 0x427ed0;
 *     loaded by 0x443eb0);
 *   - the channels' first GDI font (rsprite.h g_rs_channel_fonts[0], 0x577790): "Felghana" from Release\im04.dt (registered
 *     as a scalable font resource) or MS PGothic, 20 px (HighResoText: 20 × BackBufferHeight / 480), and the menus' text
 *     object 0x57db48 (rmenu.h g_rm_text: 512 × 30) set up in it.
 * The rest — the scenario data, the scene list, the BGM table, the time attack records, the effect lists / meshes / .sl2
 * archives, the texture / model caches, GDI, the first map change (the title's attract map demo6) — stays retail: calls
 * struct. Retail globals behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "win32.h"
#include "gsound.h"
#include "gregion.h"
#include "pstats.h"
#include "rfont.h"
#include "rmesh.h"
#include "rfx.h"
#include "rtext.h"
#include "strutil.h"

typedef struct gt_name {                  /* 84 bytes: a row of the image-name table (.data 0x55a32c [643]) and of the model-
                                           * name table (.data 0x5735ec [200]) */
    int32_t kind;                         /* +0x00 the texture loader's second argument (25; 26 for debris rows 369, 401);
                                           * unused for models */
    char path[80];                        /* +0x04 "" — no load */
} gt_name;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gt_name) == 84, "gt_name");
#endif
enum {
#ifdef DE_GAME_YSF
    GT_IMG_N = 717,                       /* 0x57f174 .. */
    GT_IMG_DEBRIS = 48,                   /* 0x580134 */
    GT_IMG_DEBRIS_N = 375,
    GT_IMG_KIND26_A = 425, GT_IMG_KIND26_B = 457,   /* 0x587ce8 / 0x588768 */
#else
    GT_IMG_N = 643,                       /* rows (0x443f40's end 0x56762c = path of row 643) */
    GT_IMG_DEBRIS = 52,                   /* rows 52..366: data\image\debris\debris%03d.dds (0x55b43c) */
    GT_IMG_DEBRIS_N = 315,
    GT_IMG_KIND26_A = 369, GT_IMG_KIND26_B = 401,   /* 0x561c40 / 0x5626c0: kind 26 */
#endif
    GT_IMG_ICON = 567,                    /* rows 567..639: the items' icons (0x565d38), 640 tl_14, 641 em_05, 642 sw_04b */
    GT_IMG_ICON_N = 73,
    GT_MODEL_N = 200,
    GT_ITEM_ICON = 0x34,                  /* pitem +0x34: the icon's name (73 items read) */
};

typedef struct gt_file {                  /* retail's File (vtable .rdata 0x52bdc0), 20 bytes on the stack */
    const void *vt;
    int32_t h;                            /* −1 */
    uint32_t unk_08[3];
} gt_file;

typedef struct gt_refs {                  /* their inputs and outputs (retail addresses in the comments) */
    gs_effect **effects;                  /* 0x578a90 the effect table (new[]) */
    uint32_t *n_effects;                  /* 0x577ce0 its records */
    uint8_t *play_effect;                 /* 0x5676ab ini [audio] PlayEffect (cleared without a sound device) */
    void *const *ds;                      /* 0x5dd710 the DirectSound device (0: none) */
    str_substs *substs;                   /* 0x5a0890 the text substitutions (rec, pool +4, n +8, on +0xC) */
    const char *dict;                     /* 0x5a08a0 [260] ini [kernel] TextFilter_Dictionary ("" — none) */
    const char *delim;                    /* 0x5677e4 [8] ini [kernel] TextFilter_Delimiter (" \t") */
    const void *vt_file;                  /* .rdata 0x52bdc0 File's vtable */
    rbmfont *timer_font;                  /* 0x57cba8 */
    rbmfont *menu_font;                   /* 0x57d378 */
    IDirect3DBaseTexture9 *const *imgtex; /* 0x578060 the image slots (rfx.h g_imgtex; [6] 0x578078, [7] 0x57807c) */
    IDirect3DBaseTexture9 **imgtex_w;     /* 0x578064 = slot 1: row k's texture (0x443f40) */
    const int8_t *w_timer;                /* .rdata 0x52fb40 [99] the timer font's advances (movsx) */
    const int8_t *w_menu;                 /* .rdata 0x52fab8 [99] the menus' font's */
    gentries *entries;                    /* 0x57980c */
    gfog *fog;                            /* 0x5797b8 */
    gcams *cams;                          /* 0x579708 */
    const void *vt_entry;                 /* .rdata 0x52ff54 RegionEntry (ctor 0x43b100) */
    const void *vt_zone;                  /* .rdata 0x52ff7c RegionFog (ctor 0x43b8d0) */
    const void *vt_cam;                   /* .rdata 0x52ff40 RegionCamera (ctor 0x43a910) */
    int32_t *title_map;                   /* 0x577cdc the title's map id (map_find("title\\")'s +0) */
    rflash *flash;                        /* 0x579628 the transition's fade */
    const uint8_t *bb_format32;           /* 0x5da35c rdevice.h cfg.bb_format32 (a 32-bit backbuffer: "z_" icons) */
    const int32_t *bb_height;             /* 0x5da33c cfg.bb_height */
    const uint8_t *hires;                 /* 0x5676b1 ini [kernel] HighResoText */
    gt_name *img;                         /* .data 0x55a32c [643] the image-name table */
    gt_name *model;                       /* .data 0x5735ec [200] the model-name table: row r's model is g_models[r] (retail
                                           * indexes 0x577d30 by r + 1) */
    rmesh_ctx **models;                   /* 0x577d34 (ractor.h g_models) [200] */
    const pitem *items;                   /* 0x57dc08 (pstats.h g_ps_items): icon names at +0x34 */
    HFONT *font;                          /* 0x577790 (rsprite.h g_rs_channel_fonts[0]) */
    rtext *text;                          /* 0x57db48 (rmenu.h g_rm_text) the menus' text object */
} gt_refs;
extern gt_refs g_gt;

typedef struct gt_calls {                 /* the unported callees, one per retail call site (rhost: retail call gates) */
    /* 0x445db0 */
    void (*scn_data)(void);               /* 0x445dc4 → 0x440c00 (the scenario data: items 0x57dc08, curves 0x578aa0, …;
                                           * g_scn_data.cpp; depth 0x10c) */
    void (*scene_list)(void);             /* 0x445dc9 → 0x4418f0 (data\map\scenelist.sl[.z] → the map records 0x578bfc,
                                           * count 0x578bf8; depth 0x10c) */
    void (*bgm_def)(void);                /* 0x445dce → 0x443390 (release\music\bgmdef.txt → 0x578a8c / 0x578a94; File class;
                                           * depth 0x10c) */
    void (*rec_ta)(void);                 /* 0x445df4 → 0x440e90 ("record.ta": the time attack records 0x577a50; the profile
                                           * dir 0x4c72b0, File, decrypt 0x4e5b00, Steam / GOG cloud; depth 0x10c) */
    void (*rec_tac)(void);                /* 0x445df9 → 0x441130 ("recordc.ta": Catastrophe's 0x5777c8; depth 0x10c) */
    void (*rec_ta2)(void);                /* 0x445dfe → 0x4413e0 ("record.ta2"; depth 0x10c) */
    void (*rec_tac2)(void);               /* 0x445e03 → 0x441670 ("recordc.ta2"; depth 0x10c) */
    void (*eft_tex)(void);                /* 0x445f35 → 0x427ed0 (data\effect\eft\eftmesh.dat.z / efttex.dat.z; fills the
                                           * model names 0x5735ec; depth 0x11c) */
    void (*eft_list)(void);               /* 0x445f44 → 0x42a070 (data\effect\eft\eftlist.dat.z → 0x578a70; depth 0x11c) */
    BOOL (*del_file)(const char *path);   /* 0x445fbd → [0x52b1f0] DeleteFileA ("Release\\im04.fot"; depth 0x120) */
    BOOL (*scalable)(DWORD hidden, const char *fot, const char *ttf, const char *path);   /* 0x445fd1 → [0x52b03c]
                                           * CreateScalableFontResourceA (1, fot, "Release\\im04.dt", NULL; depth 0x130) */
    int (*add_font)(const char *fot);     /* 0x445fdc → [0x52b058] AddFontResourceA (depth 0x134; EAX 0: MS PGothic) */
    HFONT (*create_font)(int h, int w, int esc, int orient, int weight, DWORD italic, DWORD under, DWORD strike,
                         DWORD charset, DWORD outprec, DWORD clipprec, DWORD quality, DWORD pitch, const char *face);
                                          /* 0x44601c → [0x52b05c] CreateFontA (stdcall; depth 0x16c) */
    int32_t (*text_init)(rtext *t, HFONT font, uint32_t w, uint32_t h, uint8_t hires);   /* 0x44603c → 0x4df590 (thiscall,
                                           * ECX 0x57db48, retn 10h: (font, 0x200, 0x1e, HighResoText); EAX unread;
                                           * depth 0x17c) */
    void (*effects_sl2)(void);            /* 0x446041 → 0x42fe00 (the 8 data\effect\%s.sl2 archives → 0x57ca08; depth 0x16c) */
    int32_t (*map_go)(int32_t map, int32_t b);   /* 0x446052 → 0x43dcb0 (cdecl: the map change's start, (demo6's id, 0);
                                           * EAX unread; depth 0x174) */
    /* 0x443f40 */
    IDirect3DBaseTexture9 *(*img_load)(const char *path, int32_t kind, int32_t a, int32_t b, void *info, int32_t c);
                                          /* 0x443fa9 → 0x4de640 (cdecl: (path, kind, 1, 0, a 28-byte stack scratch, 1); EAX
                                           * the texture, 0 failed; depth 0x3c) */
    /* 0x443eb0 */
    rmesh_ctx *(*model_load)(const char *path, int32_t a, int32_t b);   /* 0x443eca → 0x4e7f80 (cdecl: (path, 1, 0); EAX
                                           * the model's context, 0: none; depth 0x14) */
    void (*model_flags)(rmesh_ctx *ctx);  /* 0x443f08 → 0x4e6870 (thiscall: its materials' flags |= 0x100000; depth 0x8) */
    /* 0x43b140 */
    void (*entry_reset)(gentry *e);       /* 0x43b1b0 `call eax` → [vt] slot 0 = 0x43b110 (gregion.h gentry_reset, ported;
                                           * depth 0x1c) */
    /* 0x4486f0: the File class */
    int32_t (*f_open)(gt_file *f, const char *path, uint32_t attr);   /* 0x448762 → 0x4c18f0 (thiscall, retn 8: OpenRead
                                           * (dict, FILE_FLAG_SEQUENTIAL_SCAN); depth 0x6f8) */
    uint32_t (*f_size)(gt_file *f);       /* 0x4487c0 → 0x4c1cc0 (thiscall: GetSize; depth 0x6f0) */
    int32_t (*f_read)(gt_file *f, void *buf, uint32_t n, uint32_t *got);   /* 0x4487d7 → 0x4c1aa0 (thiscall, retn 0Ch:
                                           * (buf, size, NULL); depth 0x6fc) */
    void (*f_close)(gt_file *f);          /* 0x4487e3 → 0x4c19b0 (thiscall: Close; depth 0x6f0) */
    void (*f_dtor)(gt_file *f);           /* 0x448c14 → 0x4c1da0 (thiscall: the destructor; depth 0x6f0) */
    /* ported callees with gates of their own (rhost: their contexts) */
    void (*reset)(int32_t keep_ta, int32_t kit);   /* 0x445e2a → 0x42f400 (gsave.c game_reset; depth 0x114) */
    void (*fog_reset)(gfog *m);           /* 0x43b974 → 0x43b290 (gregion.c fog_reset; depth 0x1c) */
    void (*cams_reset)(gcams *m);         /* 0x43a9b6 → 0x4397e0 (gregion.c gcams_reset; depth 0x1c) */
    void (*token_out)(uint32_t off, uint32_t size);   /* 0x443630's strtok left its CRT's per-thread `_token` at the
                                           * _alloca'd buffer + off (the buffer: ((entry − 0x570) − (size + 1)) & ~15, the
                                           * probe 0x4fba70's rounding): rhost writes retail's slot; the port's own build: none */
    double (*atof_min)(const char *s);    /* 0x443630's case 9 → 0x4fbc08 atof (st0; rhost / product: crt_atof, the port) */
    double (*atof_max)(const char *s);    /* its case 10 → 0x4fbc08 */
} gt_calls;
extern gt_calls g_gt_calls;
/* retail's line buffer in 0x4486f0's frame ([entry ESP − 0x6c], 100 bytes) — _mbstok leaves its place in the ptd (+0x20), a pointer
 * into it; NULL: the port's own */
extern unsigned char *(*g_gt_dict_line)(void);

void game_tables_init(void);              /* FUN_00445db0 (no arguments; EAX — 0x43dcb0's — unread by app_init) */
void effect_table_load(void);             /* FUN_00443630 */
void effect_preload(void);                /* FUN_00443db0 (EAX junk, unread) */
void text_subst_load(void);               /* FUN_004486f0 */
void timer_font_init(rbmfont *f);         /* FUN_0042d4c0 (thiscall; EAX the texture, unread) */
void menu_font_init(rbmfont *f);          /* FUN_0042d010 (thiscall; EAX the texture, unread) */
void entries_init(gentries *m);           /* FUN_0043b140 (thiscall; EAX 0, unread) */
void fog_init(gfog *m);                   /* FUN_0043b910 (thiscall; EAX 0, unread) */
void cams_init(gcams *m);                 /* FUN_0043a920 (thiscall; EAX 0, unread) */
void img_table_load(void);                /* FUN_00443f40 (EAX junk, unread) */
void model_table_load(void);              /* FUN_00443eb0 */
