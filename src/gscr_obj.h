/* gscr_obj.h — the event script's object handlers other than the actors': a GoMesh by name (0x43eba0) — its collision
 * (0x495b80), its motion (0x495c20 → 0x4e8650, 0x4e8610), an effect on one of its nodes (0x496590 → 0x48eda0 → 0x4e67d0:
 * gscr_xx.c mesh_node / model_node); the event picture, a GoXx of sub 8 by name (0x497860: gscr_xx.c pic_find) — made and set up (0x4979e0 → 0x4a3bf0: its image 0x4a17e0 /
 * 0x4a1870 / 0x4de640), faded out (0x4978c0), coloured (0x497960), its fade's speed (0x4979c0); the image bound to texture
 * stage 0 (0x495650); GoXx of sub 9 (0x4958c0 → 0x4a18b0) and sub 23, the river's wakes (0x4a1f30); the bosses' commands
 * (0x4967a0: made at the map's arena, placed, or sent a command) and their wait (0x496700). Retail globals behind pointers
 * (also gobj.h g_gobj — the GoXx and boss pools —, gload.h g_gload.visit / g_gmapload.maps, geffect.h g_fxnew.xx_live, gxx.h
 * g_gxx.wakes, rfx.h g_imgtex, rstate.h g_rs, rdevice.h g_rd); the unported callees and the ported ones reaching gates one
 * pointer per retail call site; tools/rhost binds both (rh_gscra.inc). */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "gxx.h"
#include "ranimstep.h"
#include "rmesh.h"
#include "rfx.h"
#include "rpicture.h"
#include "gscr_xx.h"

typedef struct gscr_obj_refs {            /* retail addresses in the comments */
    IDirect3DBaseTexture9 **pic_tex;      /* 0x5b8f80 [8] the v200..v207 pictures' textures, loaded once (0x495650) */
} gscr_obj_refs;
extern gscr_obj_refs g_gscr_obj;

#define SCR_IMG_N 76
extern const struct scr_img { const char *name; int32_t fmt; } scr_img[SCR_IMG_N];   /* .rdata 0x534590 (0x4a17e0) */
extern const char *const scr_img_v2[8];   /* .rdata 0x5340e0 "data\image\v200.dds" … (0x4a1870) */

typedef void *gso_fx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                        const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (cdecl) */
typedef IDirect3DBaseTexture9 *gso_tex_fn(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c);
                                          /* 0x4de640 (cdecl: an image's texture; info 24 bytes, +0x18 / +0x1A its size) */
typedef void *gso_obj_fn(void *o);        /* a constructor / set-up (thiscall; EAX) */
typedef void gso_cmd_fn(void *o, const int32_t *d, uint32_t n, void *boss);   /* 0x48d520 (thiscall, retn 0Ch) */
typedef void gso_cmd2_fn(void *boss, const int32_t *d, uint32_t n);           /* 0x495a50 … (thiscall, retn 8 → 0x48d520) */
typedef struct gscr_obj_calls {           /* one per retail call site (rhost: retail call gates, or a ported callee's entry
                                           * context: the running function's entry ESP − the frame there − its arguments − 4) */
    /* 0x496590: sub esp 24h; esi (0x28) */
    gso_fx_fn *node_fx;                   /* 0x496637 → 0x429a20 (fx_spawn, ported; at − 0x28) */
    /* 0x495650: sub esp 108h (the cookie); esi edi (0x110) */
    gso_tex_fn *img_tex;                  /* 0x4956ab → 0x4de640 (at − 0x110) */
    gso_tex_fn *img_tex_v2;               /* 0x4956ca → 0x4de640 (the v20x pictures; at − 0x110) */
    /* 0x4a3bf0: sub esp 124h (the cookie); ebx esi; edi and 0x4a1870's argument still pushed (0x134) */
    gso_tex_fn *pic_tex;                  /* 0x4a3d4f → 0x4de640 (at − 0x134) */
    /* 0x4967a0: push −1 / handler / fs:0; esi edi; the cookie (0x18): every site at − 0x18 */
    gso_obj_fn *boss_new[7];              /* 0x49681d 0x496c08 0x4968f0 0x496987 0x496b8d 0x496b0b 0x496a89 → 0x46fb10 0x473180
                                           * 0x476700 0x478fe0 0x47e8a0 0x482bd0 0x48b0f0 (the bosses' constructors, by pool
                                           * GP_BOSS1 .. GP_BOSS8) */
    gso_obj_fn *boss_setup[7];            /* 0x496832 0x496c1d 0x496905 0x49699c 0x496ba2 0x496b20 0x496a9e → 0x472170 0x472c60
                                           * 0x475930 0x478a70 0x47dd80 0x482310 0x487e70 (their set-ups; EAX unread) */
    void (*boss3_8)(void);                /* 0x4968aa → 0x475dc0 (the third boss's command 8) */
    gso_cmd_fn *boss1_cmd;                /* 0x496c5e → 0x48d520 (ECX the first boss + 0x2D8) */
    gso_cmd_fn *boss2_cmd;                /* 0x496c5e → 0x48d520 (ECX the second boss + 0x228: the same site) */
    gso_cmd2_fn *boss_cmd[5];             /* 0x49691f 0x4969b6 0x496bb9 0x496b3a 0x496ab8 → 0x495a50 0x495a90 0x495ab0 0x495af0
                                           * 0x495b30 (the third, fourth, fifth, seventh and eighth's) */
} gscr_obj_calls;
extern gscr_obj_calls g_gscr_obj_calls;

void sm_collides(const char *name, int32_t on);   /* FUN_00495b80 (stdcall, retn 8) */
void sm_anim(const char *name, uint32_t k, int32_t at_end, int32_t blend);   /* FUN_00495c20 (stdcall, retn 10h) */
geffect *sm_node_fx(const char *name, const char *node, int32_t id);   /* FUN_00496590 (stdcall, retn 0Ch) */
void anim_seek(ranim_ctl *c, float t);    /* FUN_004e8610 (thiscall, retn 4) */
void sx_fade_out(const char *name);       /* FUN_004978c0 (stdcall, retn 4) */
void sx_colors(const char *name, const uint32_t *rgba);   /* FUN_00497960 (stdcall, retn 8) */
void sx_fade_speed(const char *name, float v);           /* FUN_004979c0 (stdcall, retn 8) */
void sx_picture(const char *name, const float *at);       /* FUN_004979e0 (stdcall, retn 8) */
int32_t pic_setup(rpicture *p, const void *spec);         /* FUN_004a3bf0 (thiscall, retn 4; EAX: see gscr_obj.c) */
int32_t img_kind(const char *path);       /* FUN_004a17e0 (cdecl) */
int32_t img_v2(const char *path);         /* FUN_004a1870 (cdecl) */
void img_bind(const char *name);          /* FUN_00495650 (stdcall, retn 4) */
void sx_sub9(int32_t id, const float *at);      /* FUN_004958c0 (cdecl) */
uint32_t xx_sub9_setup(gxx *x, const uint32_t *spec);   /* FUN_004a18b0 (thiscall, retn 4; EAX sub 9) */
const uint8_t *xx_wakes_setup(gxx *x);    /* FUN_004a1f30 (thiscall; EAX the map record) */
void sb_cmd(uint32_t n, const int32_t *d);   /* FUN_004967a0 (stdcall, retn 8) */
uint8_t sb_idle(void);                    /* FUN_00496700 (cdecl; AL) */
uint8_t boss7_moving(const void *b);      /* FUN_00495b10 (thiscall; AL) */
