/* gscr_xx.h — the GoXx objects and effects the event scripts make (the interpreter 0x491660's): a banner image (0x4914a0 →
 * sub 14), an effect at a point (0x491240) or moving between two (0x491190 with GoEffect's 0x426dc0), an actor's sprite frozen
 * at a mesh's node (0x495730 → sub 7 0x4a3810, the node by name 0x48eda0 / 0x4e67d0), an item dropped (0x4a88f0 → sub 1); the
 * set-ups the interpreter runs on its own GoXx: a flare (sub 5 0x4a1730), sub 24 (0x4a1f90), the floor shadow (sub 25
 * 0x4a1ff0), a climb (sub 22 0x4a4070), the mirror (sub 26 0x4a7a30); a picture by file (sub 8 0x497860) moved (0x4978e0) or
 * reordered (0x4979a0). Retail globals behind pointers (also geffect.h g_fxnew.xx_live, rhud.h g_hud.icons, gobj.h's pools);
 * the callees with retail call gates under rhost one pointer per call site; tools/rhost binds both (rh_gscrb.inc). */
#pragma once
#include <stdint.h>
#include "gplitem.h"
#include "gregion.h"
#include "gxx.h"
#include "rfx.h"
#include "rstate.h"

typedef struct gxx_sprite7 {              /* sub 7 (+0x160; the first 0x3C bytes 0x495730's spec): an actor's sprite frozen at a
                                           * mesh's node */
    float at[3];                          /* +0x160 its point in the node's frame (the actor's position through the node's
                                           * inverse); the node's matrix × it → pos */
    float yaw;                            /* +0x16C the actor's */
    int32_t aso;                          /* +0x170 the actor's channel's +0x5C (the channel's init 0x4042c0) */
    int32_t ani;                          /* +0x174 its archive (gchan.ani) */
    int32_t mot;                          /* +0x178 its motion (gchan.id: 0x402930) */
    uint32_t frame;                       /* +0x17C its frame (gchan.frame) */
    float spr_y, unk_184;                 /* +0x180 the actor's spr_y, +0x394 */
    float base, ground;                   /* +0x188 its unk_408, ground_y */
    float shadow;                         /* +0x190 its shadow_size */
    const char *mesh, *node;              /* +0x194 / +0x198 the mesh's name (0x43eba0), the node's (0x48eda0) */
    gchan *chan;                          /* +0x19C new (0x108 bytes, zeroed) */
    rvert28 *verts;                       /* +0x1A0 new[] (its quad, 0x70 bytes) */
} gxx_sprite7;

typedef struct gxx_s24 {                  /* sub 24: ripples along a line (0x4a1f90: 11 dwords copied to +0x160, script
                                           * funcid 256; the update 0x4aca30: gxx2.c xx_line_update) */
    union {
        float p[11];                      /* +0x160 (p[0], p[2] one point's x, z; p[4], p[6] another's) */
        struct {
            float a[4], b[4];             /* +0x160 / +0x170 the line's ends: x, y, z and the ripples' size there */
            uint32_t n;                   /* +0x180 the sources along it (at (i + 1) / (n + 1) of the way; their counters
                                           * follow: n ≤ 20 fits before yaw) */
            uint32_t base, range;         /* +0x184 / +0x188 a source's wait after it spawns: base + random % range */
        };
    };
    uint32_t cool[20];                    /* +0x18C by source: whole sub-steps to its next ripple */
    float yaw;                            /* +0x1DC atan2(p[6] − p[2], p[4] − p[0]) + π: the ripples' turn */
} gxx_s24;

typedef struct gxx_shade25 {              /* sub 25 (0x4a1ff0): the floor shadow ("10_yukakage") under a mesh */
    uint32_t model;                       /* +0x160 0x4e7f80's */
    float scale;                          /* +0x164 1 */
    char mesh[0x60];                      /* +0x168 the mesh's name (strcpy; 0x43eba0: its position) */
} gxx_shade25;

typedef struct gxx_flare_spec {           /* 9 dwords: 0x4a1730's (sub 5) */
    float pos[3];                         /* +0x00 → pos (the follow point when no object) */
    float vel[3];                         /* +0x0C → vel */
    struct gobj *follow;                  /* +0x18 → +0x160 (its position → +0x164) */
    uint32_t frames;                      /* +0x1C → +0x174 */
    uint8_t occl;                         /* +0x20 → +0x182 */
    uint8_t unk_21[3];
} gxx_flare_spec;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gxx_flare_spec) == 0x24, "gxx_flare_spec");
_Static_assert(sizeof(gxx_sprite7) == 0x44 && __builtin_offsetof(gxx_sprite7, mesh) == 0x34 &&
               __builtin_offsetof(gxx_sprite7, chan) == 0x3c, "gxx_sprite7");
_Static_assert(__builtin_offsetof(gxx_s24, yaw) == 0x7c && __builtin_offsetof(gxx_shade25, mesh) == 8, "gxx subs 24 / 25");
_Static_assert(__builtin_offsetof(gxx_s24, n) == 0x20 && __builtin_offsetof(gxx_s24, range) == 0x28 &&
               __builtin_offsetof(gxx_s24, cool) == 0x2c, "gxx_s24");
#endif

typedef struct gscr_xx_refs {             /* retail addresses in the comments */
    uint32_t *mirror_tex;                 /* 0x5e6190 the mirror's texture (sub 26's target +0x40) */
} gscr_xx_refs;
extern gscr_xx_refs g_gscr_xx;

typedef void *gscr_xfx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                          const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (fx_spawn) */
typedef struct gscr_xx_calls {            /* one per retail call site (rhost: gates / the ported callees' contexts; frame: the
                                           * function's entry ESP − it = the ESP before the site's argument pushes) */
    void (*bn_setup)(gxx *x, const gxx_banner_spec *s);   /* 0x491544 → 0x4b7180 (gplitem.c banner_setup; 0x4914a0: SEH, sub
                                           * 60h, 2 pushes, cookie — − 0x78) */
    gscr_xfx_fn *mv_fx;                   /* 0x4911f0 → 0x429a20 (fx_spawn; 0x491190: sub 18h, esi — − 0x1C) */
    gscr_xfx_fn *at_fx;                   /* 0x49129e → 0x429a20 (fx_spawn; 0x491240: sub 18h — − 0x18) */
    void (*nd_setup)(gxx *x, const gxx_sprite7 *s);   /* 0x495897 → 0x4a3810 (ported: xx_sprite_setup; 0x495730: push ebp;
                                           * and esp, ~0Fh; SEH, sub 98h, 3 pushes, cookie — ((entry − 4) & ~0xF) − 0xB4) */
    int32_t (*sp_chan)(gchan *c, int32_t aso);   /* 0x4a3903 → 0x4042c0 (gactnew.c chan_init; 0x4a3810: SEH, sub 10h, 4
                                           * pushes, cookie — − 0x30) */
    uint32_t (*s25_model)(const char *path, int32_t a, int32_t b);   /* 0x4a200c → 0x4e7f80 (cdecl: a model loaded; 0x4a1ff0:
                                           * esi, edi — − 8) */
    int32_t (*s26_target)(void *t, int32_t w, int32_t h, float a, float b, float c, float d);   /* 0x4a7a7c → 0x4b9e00
                                           * (thiscall on +0x160, retn 18h: a render-target texture; HRESULT; 0x4a7a30: esi —
                                           * − 4, the four floats written into its sub esp, 10h) */
} gscr_xx_calls;
extern gscr_xx_calls g_gscr_xx_calls;

void xx_banner_by_name(const char *name);                              /* FUN_004914a0 (stdcall, retn 4; EAX unread) */
void fx_move_set(geffect *fx, float rate, const float *ab);            /* FUN_00426dc0 (thiscall, retn 8) */
void *fx_moving(int32_t id, float scale, uint32_t frames, const float *ab);   /* FUN_00491190 (stdcall, retn 10h) */
void *fx_at(int32_t id, const float *pos, float scale);                /* FUN_00491240 (stdcall, retn 0Ch) */
void *model_node(void *model, const char *name);                       /* FUN_004e67d0 (thiscall, retn 4) */
void *mesh_node(void *mesh, const char *name);                         /* FUN_0048eda0 (thiscall, retn 4) */
void xx_sprite_setup(gxx *x, const gxx_sprite7 *s);                    /* FUN_004a3810 (thiscall, retn 4; EAX unread) */
void xx_node_sprite(int32_t sid, const char *mesh, const char *node);  /* FUN_00495730 (stdcall, retn 0Ch; EAX unread) */
void xx_item_drop(int32_t item, int32_t water, const float *at);       /* FUN_004a88f0 (cdecl; EAX unread) */
void xx_flare_setup(gxx *x, const gxx_flare_spec *s);                  /* FUN_004a1730 (thiscall, retn 4; EAX unread) */
void xx_s24_setup(gxx *x, const float *spec);                          /* FUN_004a1f90 (thiscall, retn 4) */
void xx_shade_setup(gxx *x, const char *mesh);                         /* FUN_004a1ff0 (thiscall, retn 4; EAX unread) */
void xx_climb_setup(gxx *x, const float *spec);                        /* FUN_004a4070 (thiscall, retn 4) */
int32_t xx_mirror_setup(gxx *x);                                       /* FUN_004a7a30 (thiscall; EAX 0x4b9e00's) */
gxx *pic_find(const char *name);                                       /* FUN_00497860 (cdecl) */
void pic_move(const char *name, const float *to, int32_t frames, int32_t linear, uint32_t v1dc);   /* FUN_004978e0 (stdcall,
                                                                                                   * retn 14h) */
void pic_order(const char *name, uint32_t order);                      /* FUN_004979a0 (stdcall, retn 8) */
