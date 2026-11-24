/* gshopu.h — the shop window's remaining panels and the sword-upgrade window, the
 * logic half of rshop.h's draws. GoWndShop2's step 0x49d0a0 calls the updates (thiscall, the frame's input BY VALUE, the
 * window's state word +0x170 as `st`) and the rect getters, its set-up 0x49ca70 the resets. Objects (rshop.h g_sh + SH_*;
 * retail .bss from 0x5b5310):
 *   the Catastrophe 4-slot grid (SH_CGRID4 0x5b7058):  update 0x423560, reset 0x423360, cursor rect 0x4232e0
 *   the shop's menu panel (SH_PANEL 0x5b6228):          update 0x423f10, reset 0x423cc0, cursor rect 0x424460
 *   the upgrade list (SH_UPGRADE 0x5b53c0):             update 0x40e250, reset 0x40dcd0, cursor rect 0x40ed70
 *   the upgrade's yes / no panel (SH_UPANEL 0x5b5c88):  update 0x40d780, cursor rect 0x40dc50 (its reset 0x40d600 is
 *                                                        rshop.h sh_ures_reset — misnamed there: it is this panel's)
 *   the upgrade result (SH_URESULT 0x5b5f48):          update 0x40cff0, reset 0x40caf0, textures freed 0x40caa0, the
 *                                                        animation frame blitted 0x40c7f0
 *   the menus' top channel (g_rm_menu + RM_TOP 0x5b51a0): update 0x40b910 (it glides between the panels' rects), set 0x40b1a0
 *   cSprite: the channels' text object 0x424500, the sprite texture sets 0x424af0
 * Retail globals behind g_su (or the ported headers' refs); unported callees through g_su_calls, one pointer per retail
 * call site (depth = spdelta.py's ESP depth at the call). Ported callees called directly: rs_channel_* (rsprite.h, incl.
 * rs_channel_step 0x424ee0, rs_channel_hit 0x424940), gs_play 0x4432a0, sh_ures_reset 0x40d600 (rshop.h), actor_sqrt
 * 0x402460 (gactmove.h), random_u15 0x40cfa0 (crandom.h), rt_format 0x4c3f70 / rt_throw (0x4c4420 + _CxxThrowException;
 * rterror.h), crt_ftol (_ftol2 0x4f6ad0), floor (_floor 0x4fa5a0: exact). D3D9 COM calls (LockRect / UnlockRect) direct. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "gframe.h"
#include "image.h"
#include "rsprite.h"
#include "rtext.h"

/* the Catastrophe grid's slot records (.data 0x559b08 [4], 36 bytes; rshop.h's g_sh_held4 = &[0].count) */
typedef struct su_slot {
    uint8_t col, row, pad[2];             /* +0x00 the cell at (40 col + 56, 40 row + 124) */
    int32_t item;                         /* +0x04 */
    int32_t count;                        /* +0x08 the count held (pstate.count[item]; −1: empty) */
    int32_t nx[3];                        /* +0x0C the slot left / here / right (indexed by rep_x + 1, unchecked) */
    int32_t ny[3];                        /* +0x18 … up / here / down (rep_y + 1) */
} su_slot;

/* the swords' upgrade records (.data 0x558278 [3], 72 bytes; rshop.h's sh_sword views the same records from +0x8) */
typedef struct su_sword {
    int32_t item;                         /* +0x00 the sword's item id (0..2: also its index in pequip.sword[]) */
    int32_t unk_4;
    int32_t avail;                        /* +0x08 the count held (sh_sword.avail) */
    int32_t level;                        /* +0x0C copied from pequip.sword[i].level */
    float str;                            /* +0x10 … .atk */
    float unk_14;                         /* +0x14 … the float at +4 (the Emel put into it: the upgrade adds the cost) */
    float next;                           /* +0x18 the next level's cost */
    uint8_t unk_1c[0x2c];                 /* +0x1C the per-level descriptions (sh_sword.desc) … */
} su_sword;

typedef struct su_sprite_def {            /* 12 bytes: a cSprite texture (.rdata 0x52f400 [55], 0x52f698 [14]) */
    const char *path;
    uint8_t in_set[4];                    /* +0x04 loaded by set 0 / 1 / 2 / 4 (set 3 loads the second table whole) */
    int32_t fmt;                          /* +0x08 0x4de640's format */
} su_sprite_def;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(su_slot) == 36 && __builtin_offsetof(su_slot, ny) == 0x18, "su_slot");
_Static_assert(sizeof(su_sword) == 72 && __builtin_offsetof(su_sword, next) == 0x18, "su_sword");
_Static_assert(sizeof(su_sprite_def) == 12, "su_sprite_def");
#endif

/* object layouts (offsets from the object; retail address = object + off) */
enum {
    /* the 4-slot grid (0x5b7058) */
    SU_G4_STATE = 0x0, SU_G4_SEL = 0x4, SU_G4_FRAME = 0x8, SU_G4_CURSOR = 0xb4, SU_G4_CELL = 0x160,   /* cells [4] */
    /* the menu panel (0x5b6228): +0 the choice (0 buy, 1 sell, 2 leave), +4 the state */
    SU_PN_SEL = 0x0, SU_PN_STATE = 0x4, SU_PN_BACK = 0x8, SU_PN_FRAME = 0xb4, SU_PN_CURSOR = 0x160,
    SU_PN_ROW = 0x20c,                    /* rows [3] */
    SU_PN_HEAD = 0x410,                   /* the picked choice's header */
    /* the upgrade list (0x5b53c0): +0 the sword selected, +4 the state */
    SU_UG_SEL = 0x0, SU_UG_STATE = 0x4, SU_UG_ROW = 0x8, SU_UG_ICON = 0x20c,   /* [3] each */
    SU_UG_CURSOR = 0x410, SU_UG_POOR = 0x4bc, SU_UG_MAX = 0x568,              /* "not enough Emel" / "level max" */
    SU_UG_BACK = 0x614, SU_UG_TITLE = 0x6c0, SU_UG_TIMER = 0x8c4,
    /* the yes / no panel (0x5b5c88) */
    SU_UP_STATE = 0x0, SU_UP_SEL = 0x4, SU_UP_X = 0x8, SU_UP_Y = 0xc,
    SU_UP_FRAME = 0x10, SU_UP_CURSOR = 0xbc, SU_UP_ROW = 0x168,               /* rows [2] */
    /* the upgrade result (0x5b5f48) */
    SU_UR_STATE = 0x0, SU_UR_TEX = 0x4,   /* the 256 × 256 frame texture (0x401230) */
    SU_UR_SHEET = 0x8,                    /* [4] the 1024 × 1024 sheets, 16 frames each (0x4de640) */
    SU_UR_ANIM = 0x18, SU_UR_PANEL = 0xc4, SU_UR_ARROW = 0x170, SU_UR_TEXT = 0x21c,   /* channels */
    SU_UR_FRAME = 0x2c8, SU_UR_TICK = 0x2cc, SU_UR_HOLD = 0x2d0, SU_UR_SWORD = 0x2d4, SU_UR_STR = 0x2d8,
    SU_UR_SHOWN = 0x2dc,                  /* the frame last blitted (the reset leaves it) */
    /* the menus' top channel (g_rm_menu + RM_TOP) */
    SU_TOP_STATE = 0x4, SU_TOP_CH = 0x8, SU_TOP_HIDE = 0xb4
};

typedef struct su_refs {                  /* retail globals (addresses in the comments); also g_ps (pstats.h: count[] 0x579ac8,
                                           * equip.sword 0x579a28, difficulty 0x579c2c, emel 0x579c74), g_rs_sprite_tex 0x573388,
                                           * g_rtext_channel 0x573468, g_rs_channel_fonts 0x577790, g_gwnddialognew.hires 0x5676b1,
                                           * g_gframe.yield 0x5db114, g_rd->tex32x 0x5da31c, g_gobj.pool[GP_WNDSHOP2].live 0x55a010 */
    const int32_t *moved;                 /* 0x578c28 the cursor moved this update (rcursor +0x10) */
    const int32_t *mouse;                 /* 0x578c24 the mouse steers (rcursor +0x0C) */
    void *cursor;                         /* 0x578c18 the cursor object (0x434c00's ECX) */
    IDirect3DBaseTexture9 *const *icons;  /* 0x578940 the item icons by id */
    su_slot *slots4;                      /* .data 0x559b08 [4] */
    su_sword *swords;                     /* .data 0x558278 [3] */
    const int32_t *cost;                  /* .rdata 0x52da34 [12] the next level's cost by level */
    const int32_t *cost_top;              /* .rdata 0x52da5c [3] level 10's by difficulty (> 0) */
    const int32_t (*up_rows)[2];          /* .rdata 0x52d68c [2] the yes / no rows' offsets (262, 40), (262, 68) */
    const int32_t (*up_rows_b)[2];        /* .rdata 0x52d6b8 [2] the same values: 0x40dc50's copy */
    const char *const (*sheets)[4];       /* .rdata 0x52d540 [3][4] the upgrade animation's sheets per sword */
    const su_sprite_def *sprites;         /* .rdata 0x52f400 [55] */
    const su_sprite_def *sprites3;        /* .rdata 0x52f698 [14] set 3's */
    const void *vt_handler;               /* .rdata 0x52bde8 ImageHandler's vtable (written before each 0x4c2270) */
    const void *vt_img32, *vt_img16;      /* .rdata 0x52bdf8 Image32's / 0x52be08 Image16's */
} su_refs;
extern su_refs g_su;

typedef struct su_calls {                 /* the unported callees, one per retail call site (rhost: retail call gates) */
    /* 0x40b910 */
    void (*top_warp)(void *cursor, int32_t x, int32_t y, int32_t a, int32_t b);
                                          /* 0x40bbfd → 0x434c00 (thiscall, ECX 0x578c18, ret 0x10; depth 0xbc) */
    /* 0x40c7f0 (SEH frame: the two stack Image objects' destructors) */
    int32_t (*blit32)(rimage *dst, const rimage *src, int32_t x, int32_t y, const int32_t *clip, const int32_t *srect);
                                          /* 0x40c95d → 0x4c2520 (thiscall, ret 0x14; depth 0xa8) */
    void (*free_dst32)(rimage *m);        /* 0x40c96f → 0x4c2270 (thiscall; depth 0x94) */
    void *(*blit16)(rimage *dst, const rimage *src, int32_t x, int32_t y, const int32_t *clip, const int32_t *srect);
                                          /* 0x40ca2b → 0x4c4660 (thiscall, ret 0x14; depth 0xa8) */
    void (*free_dst16)(rimage *m);        /* 0x40ca3d → 0x4c2270 (depth 0x94) */
    void (*free_src)(rimage *m);          /* 0x40ca52 → 0x4c2270 (both paths' source; depth 0x94) */
    /* 0x40caa0 */
    void (*free_tex)(void *h, int32_t list);     /* 0x40caae → 0x4dc450 (cdecl: (+4, 0); depth 0x10) */
    void (*free_sheet)(void *h, int32_t list);   /* 0x40cace → 0x4dc450 (cdecl: (+8 + 4 i, 0); depth 0x10) */
    /* 0x40cff0 (frame: push ebp; and esp, ~7; sub 0x544) */
    HRESULT (*ur_create)(int32_t w, int32_t h, int32_t levels, int32_t usage, int32_t fmt, int32_t pool, IDirect3DTexture9 **out);
                                          /* 0x40d0a7 → 0x401230 (cdecl: (256, 256, 1, 0, fmt, 1, +4); depth 0x56c) */
    IDirect3DTexture9 *(*ur_load)(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c);
                                          /* 0x40d0e0 → 0x4de640 (cdecl: (sheet, fmt, 1, 2, NULL, 2); depth 0x568) */
    /* 0x424500 (frame: push ebp; and esp, ~7; sub 0x538; esi edi) */
    int32_t (*text_init)(rtext *t, HFONT font, uint32_t w, uint32_t h, uint8_t hires);
                                          /* 0x424537 → 0x4df590 (thiscall, ECX 0x573468, ret 0x10; depth 0x550) */
    /* 0x424af0 (frame: push ebp; and esp, ~7; sub 0xd38; esi edi): one per set, cdecl (path, fmt, 1, b, NULL, 1) */
    IDirect3DBaseTexture9 *(*load0)(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c);
                                          /* 0x424b45 → 0x4de640 (set 0, b 0; depth 0xd58) */
    IDirect3DBaseTexture9 *(*load1)(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c);
                                          /* 0x424c07 → 0x4de640 (set 1, b 0; depth 0xd58) */
    IDirect3DBaseTexture9 *(*load2)(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c);
                                          /* 0x424cad → 0x4de640 (set 2, b 2; depth 0xd58) */
    IDirect3DBaseTexture9 *(*load4)(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c);
                                          /* 0x424d59 → 0x4de640 (set 4, b 2; depth 0xd58) */
    IDirect3DBaseTexture9 *(*load3)(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c);
                                          /* 0x424dff → 0x4de640 (set 3, b 0; depth 0xd58) */
} su_calls;
extern su_calls g_su_calls;

/* the Catastrophe 4-slot grid */
float *sh_cgrid4_rect(const void *p, float *out);                           /* FUN_004232e0 (thiscall, ret 4; EAX out) */
void sh_cgrid4_reset(void *p);                                               /* FUN_00423360 (thiscall) */
void sh_cgrid4_update(void *p, ginput in, int32_t *st, int32_t item);        /* FUN_00423560 (thiscall, ret 0x3c) */
/* the shop's menu panel */
uint32_t sh_panel_reset(void *p, IDirect3DBaseTexture9 *back);              /* FUN_00423cc0 (thiscall, ret 4; EAX unread) */
void sh_panel_update(void *p, ginput in, int32_t *st);                       /* FUN_00423f10 (thiscall, ret 0x38) */
float *sh_panel_rect(const void *p, float *out);                            /* FUN_00424460 (thiscall, ret 4; EAX out) */
/* cSprite */
int32_t sh_chantext_init(void);                                              /* FUN_00424500 (EAX the HRESULT) */
uintptr_t sh_sprite_load(uint32_t set);                                      /* FUN_00424af0 (cdecl; EAX unread) */
/* the menus' top channel */
uint32_t sh_top_set(void *p, int32_t st);                                    /* FUN_0040b1a0 (thiscall, ret 4; EAX
                                                                              * 0x4248b0's: 0x49ca70 returns it) */
void sh_top_update(void *p, int32_t st, const float *r_list, const float *r_upanel, const float *r_panel,
                   const float *r_grid, const float *r_panel2, const float *r_row, const float *r_qty);
                                                                             /* FUN_0040b910 (thiscall, ret 0x20; AL unread) */
/* the upgrade result */
void sh_ures_frame(void *p);                                                 /* FUN_0040c7f0 (thiscall; EAX unread) */
void sh_ures_free(void *p);                                                  /* FUN_0040caa0 (thiscall) */
void sh_uresult_reset(void *p);                                              /* FUN_0040caf0 (thiscall) */
void sh_uresult_update(void *p, ginput in, int32_t *st, int32_t sword, int32_t cost);   /* FUN_0040cff0 (thiscall, ret 0x40) */
/* the yes / no panel */
void sh_upanel_update(void *p, ginput in, int32_t *st, const float *anchor); /* FUN_0040d780 (thiscall, ret 0x3c) */
float *sh_upanel_rect(const void *p, float *out);                           /* FUN_0040dc50 (thiscall, ret 4; EAX out) */
/* the upgrade list */
void sh_upgrade_reset(void *p, IDirect3DBaseTexture9 *back);                /* FUN_0040dcd0 (thiscall, ret 4) */
void sh_upgrade_update(void *p, ginput in, int32_t *st);                     /* FUN_0040e250 (thiscall, ret 0x38) */
float *sh_upgrade_rect(const void *p, float *out);                          /* FUN_0040ed70 (thiscall, ret 4; EAX out) */
