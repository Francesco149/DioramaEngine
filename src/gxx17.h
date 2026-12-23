/* gxx17.h — GoXx sub 17's update (0x4b2150: the projectile, gxx.h gxx_proj; set up by 0x4b1a10, gxxnew.c xx_proj_setup)
 * and the three helpers only it calls: the water line's ripples 0x4b1ea0, the scorch decal 0x4aa610, sub 30's set-up
 * 0x4a2650. The behaviour b (+0x164, 0..22) picks how it moves each whole sub-step: straight (19, 20 homing by period),
 * falling with bounces (2 3 9 10 12 16 20), a lob that stops and flies back to its owner (6), a ground-hugging shot that
 * keeps its height over the floor and bursts on landing (5), a bomb the player can carry and throw (7, 8: GoXx sub 16 its
 * hit volume; at its time it becomes an actor), corkscrews (3 11 16 18), a weaving shot (4, 10), a homing pickup that heals
 * the player or its owner (15, 22), a slowing grab that holds the player (21). Then the shared tail: the homing turn (i17),
 * the speed's change, the trail's effect (i15 every i16), the dust (f22), the frame turned toward d; the shadow when drawn.
 * Retail globals behind pointers; tools/rhost binds them (and runs the port behind an entry hook at 0x4b2150). */
#pragma once
#include <stdint.h>
#include "gxx.h"
#include "gxxnew.h"

struct gplayer;
struct ghit_src;
struct ghit_tgt;

typedef struct gxx17_refs {               /* retail addresses in the comments */
    const uint8_t *paused;                /* 0x577d07 the update is frozen (only the shadow) */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws (b 7 / 8 cast their shadow) */
    struct gplayer *const *players;       /* 0x578a80 [3]: [0] the player */
    int32_t *held;                        /* 0x579c20 the player is held (gplstate.h PLS_HELD: b 21 sets / clears it) */
    uint32_t *xx_live;                    /* 0x5b8fa8 [by sub] the live GoXx (sub 30's set-up counts [30]) */
    uint32_t *guard;                      /* 0x5b90bc function statics' guard: bit 0 down3, 1 down03, 2 grow */
    float *down3;                         /* 0x5b90b0 [3] (0, −3, 0): b 5's floor ray */
    float *down03;                        /* 0x5b90a4 [3] (0, −0.3, 0): b 7's ledge ray */
    float *grow;                          /* 0x5b9098 [3] (1.5, 1, 1.5): b 13's burst's scale */
    const float *up;                      /* .data 0x569a88 [3] (0, 1, 0) */
    const float *fwd;                     /* .data 0x569aac [3] (0, 0, −1): the frame's axis turned toward d (0x41fad0) */
    const float *last_row;                /* .data 0x569b10 [4] (0, 0, 0, 1): sub 30's second matrix's last row */
#ifdef DE_GAME_YSF
    const int8_t *caps;                   /* .rdata 0x5600b8 by the difficulty */
#endif
} gxx17_refs;
extern gxx17_refs g_gxx17;

typedef void *gxx17_fx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                          const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (geffect.c
                                           * fx_spawn; cdecl, 12) */
typedef struct gxx17_calls {              /* one per retail call site — every callee is ported; rhost gives the ones with
                                           * gates of their own the entry a retail call would (sub 17's frame: push ebp; and
                                           * esp, ~0Fh; SEH; sub esp, 4D8h; 3 pushes; the EH cookie — every site at its body
                                           * ESP ((entry − 4) & ~0xF) − 0x4F4) */
    gxx17_fx_fn *fx_land;                 /* 0x4b2f18 b 5: the burst on landing (75) */
    gxx17_fx_fn *fx_bomb;                 /* 0x4b33ea b 7: the splash (166) */
    gxx17_fx_fn *fx_crack;                /* 0x4b54c9 b 13: the burst (145) */
    gxx17_fx_fn *fx_splash;               /* 0x4b6142 b 17: the splash (166) */
    gxx17_fx_fn *fx_burst;                /* 0x4b62b7 b 17: the burst (ftol(f20)) */
    gxx17_fx_fn *fx_pop;                  /* 0x4b698e b 18: the burst (ftol(f21)) */
    gxx17_fx_fn *fx_trail;                /* 0x4b6fb7 the tail: the trail (i15) */
    int32_t (*hit_bomb7)(struct ghit_src *a, struct ghit_tgt *t, int32_t exact);   /* 0x4b3938 b 7 → 0x46d370 (ghit.c
                                           * hit_object) */
    int32_t (*hit_bomb8)(struct ghit_src *a, struct ghit_tgt *t, int32_t exact);   /* 0x4b42ac b 8 */
    struct gplayer *(*spawn7)(int32_t kind, uint32_t x, uint32_t y, uint32_t z, int32_t deg, uint32_t level);   /* 0x4b3867 →
                                           * 0x453bf0 (gactnew.c actor_spawn) */
    struct gplayer *(*spawn8)(int32_t kind, uint32_t x, uint32_t y, uint32_t z, int32_t deg, uint32_t level);   /* 0x4b4178 */
    void (*stats)(void);                  /* 0x4b5a04 b 15 → 0x42ecf0 (pstats.c ps_update) */
    void *(*shot)(struct gplayer *owner, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz,
                  float f10, float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18,
                  float f19, float f20, float f21, float f22);   /* 0x4b5f18 b 16 → 0x4b1fd0 (gxxnew.c xx_projectile) */
    void (*num_own)(int32_t v, const float *at, int32_t rgb);    /* 0x4b588a b 15 → 0x46cd10 (gdamage.c dmg_number): the
                                           * owner's heal */
    void (*num_pl)(int32_t v, const float *at, int32_t rgb);     /* 0x4b59db b 15: the player's */
    int32_t (*shadow)(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t fade, const float *n,
                      int32_t blob);
                                          /* 0x4b70f5 → 0x426b50 (gshadow.c shadow_put): b 7 / 8 */
    uint32_t (*floor)(gxx *x, const gxx_floor_spec *s);   /* 0x4aa6ef (in 0x4aa610) → 0x4aa2c0 (gxxnew.c xx_floor_setup) */
} gxx17_calls;
extern gxx17_calls g_gxx17_calls;
extern const uint8_t g_gxx17_caps[4];       /* .rdata 0x534d98 */

void xx_proj_update(gxx *o);               /* FUN_004b2150 (thiscall: GoXx sub 17) */
void xx_proj_waterline(gxx *o, const float *v);   /* FUN_004b1ea0 (thiscall, retn 4) */
void xx_scorch(uint32_t rgba, uint32_t frames, float radius, const float *at, uint8_t keep);   /* FUN_004aa610 (cdecl; EAX
                                           * unread) */
gxx *xx_sub30_setup(gxx *x, const void *const *spec);   /* FUN_004a2650 (thiscall, retn 4: {m, m2, a, b}; EAX x) */
void mat_rot_y(float *m, float a);         /* FUN_00420050 (cdecl; EAX m) */
