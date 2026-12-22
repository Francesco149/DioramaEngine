/* ysf/gtabs.h — game/g_state.cpp's tables: built at the start (the icons' image names, the menus' font), let go at the end. */
#pragma once
#include "win32.h"
#include "ani.h"
#include "gtables.h"

enum { YGT_ICONS = 90, YGT_ICON0 = 623, YGT_N_IMG = 717, YGT_N_MODEL = 200 };

typedef struct yaso { int32_t id; uint8_t *buf; int32_t unk_8, unk_c; } yaso;            /* 176 at 0x5c7d10 */
typedef struct ysword { uint8_t unk_00[0x30]; uint8_t *buf; } ysword;                    /* 6 at 0x5c8810 */

typedef struct ygtabs_refs {
    rflash *flash;                        /* 0x5c3f28 */
    int32_t *title_map;                   /* 0x593710 */
    const uint8_t *bb_format32;           /* 0x59613c */
    const int32_t *bb_height;             /* 0x59611c */
    const uint8_t *hires;                 /* 0x57d4cc */
    gt_name *img;                         /* 0x57f174 [717] */
    const pitem *items;                   /* 0x5c8a08 */
    HFONT *font;                          /* 0x593494 */
    rtext *text;                          /* 0x5c8948 */
    uint8_t **blk;                        /* 0x593724 */
    uint8_t **cams, **fog, **entries;     /* 0x5c4008, 0x5c40d0, 0x5c410c their records */
    uint8_t **blocks4;                    /* 0x5945f0 .. 0x5945fc */
    uint8_t **scenes, **scn;              /* 0x594750, 0x59475c */
    uint8_t **subst;                      /* 0x59476c: +4 freed first */
    ysword *swords;                       /* 0x5c8810 */
    yaso *aso;                            /* 0x5c7d10 */
    uint8_t *ani;                         /* 0x5c5d90: 252 of 32 bytes, +4 the block, +0x1C loaded */
    void **imgtex;                        /* 0x593a9c */
    void **models;                        /* 0x593774 */
} ygtabs_refs;
extern ygtabs_refs g_ygtabs;
typedef struct ygtabs_calls {
    void (*cams_init)(void);                                                       /* 0x41f4b0 */
    void (*entries_init)(void);                                                    /* 0x41fdf0 */
    void (*fog_init)(void);                                                        /* 0x41df00 */
    void (*eft_names)(void);                                                       /* 0x410fb0 */
    void (*models)(void);                                                          /* 0x428720 */
    void (*eft_list)(void);                                                        /* 0x411220 */
    void (*timer_font)(void);                                                      /* 0x412e50 */
    void (*menu_font)(void);                                                       /* 0x412970 */
    void (*effects_sl2)(void);                                                     /* 0x415310 */
    void (*text_subst)(void);                                                      /* 0x42c480 */
    void (*map_go)(int32_t map, int32_t b);                                        /* 0x421e70 */
    BOOL (WINAPI *DeleteFileA)(LPCSTR);
    BOOL (WINAPI *CreateScalableFontResourceA)(DWORD, LPCSTR, LPCSTR, LPCSTR);
    int (WINAPI *AddFontResourceA)(LPCSTR);
    HFONT (WINAPI *CreateFontW)(int, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, LPCWSTR);
    BOOL (WINAPI *DeleteDC)(HDC);
    BOOL (WINAPI *DeleteObject)(HGDIOBJ);
    void (*objs_reset)(void);                                                      /* 0x41bf70 */
    void (*cams_reset)(void);                                                      /* 0x41eaf0 */
    void (*items20_free)(void);                                                    /* 0x4115e0 */
} ygtabs_calls;
extern ygtabs_calls g_ygtabs_calls;

yaso *yaso_ctor(yaso *a);                                              /* YSF_0042a7b0 */
void yaso_free(yaso *a);                                               /* YSF_0042a7d0 */
void yani_free(uint8_t *a);                                            /* YSF_0042a7f0 */
ysword *ysword_ctor(ysword *s);                                        /* YSF_0042a810 */
void ysword_free(ysword *s);                                           /* YSF_0042a830 */
void ygame_tables_init(void);                                          /* YSF_0042a870 */
void ygame_tables_free(void);                                          /* YSF_0042abe0 */
