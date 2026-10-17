/* gxx.h — GoXx's per-sub updates (event-script objects, 0x260 bytes; the dispatcher 0x4ae610 (gdispatch.c) tail-jumps by
 * sub +0x12 through the jump table .text 0x4ae6c8; each sub reads the 0x100 bytes from +0x160 its own way): a drifting
 * particle (sub 0), a ground pattern of coloured triangles that colours the footprints of the players standing on it (4), a banner (14), a
 * spinning billboard (15), an attack area (16), a puff (19), a point light through keyframes (20). Retail globals behind
 * pointers; tools/rhost binds them (and runs each port behind an entry hook at the sub's retail VA). */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "gregion.h"

typedef struct gxx_drift {                /* sub 0 (rfx.h rfx_particle: its draw's view of the same fields) */
    uint32_t key;                         /* +0x160 the record's batch key (the texture) */
    uint8_t unk_164[4];
    uint32_t layer;                       /* +0x168 the record's layer */
    uint8_t unk_16c[4];
    uint32_t delay;                       /* +0x170 whole sub-steps before it starts (no update, no draw) */
    uint8_t unk_174[4];
    float t;                              /* +0x178 its age (the step added) … */
    float drag;                           /* +0x17C each whole sub-step the velocity × (1 − drag) (0: none) */
    uint8_t unk_180[0xc];
    float end;                            /* +0x18C … dead once end ≤ t */
} gxx_drift;

typedef struct gxx_floor {                /* sub 4 */
    uint8_t unk_160[0x40];
    uint32_t list;                        /* +0x1A0 the scene's triangle list it appends to (rflush.h rtrilist) */
    uint8_t unk_1a4[4];
    uint32_t rgb;                         /* +0x1A8 the vertices' colour under the alpha; the players' footprints' */
    uint8_t delay;                        /* +0x1AC whole sub-steps before it starts */
    uint8_t unk_1ad;
    uint8_t keep;                         /* +0x1AE never dies of age, no fade-out */
    uint8_t white;                        /* +0x1AF a hit: everyone's footprints white (55 frames), not the player's own */
    uint8_t hits;                         /* +0x1B0 a player standing on it is hit */
    uint8_t unk_1b1[7];
    void *verts;                          /* +0x1B8 3 · ntri 24-byte vertices (their colours written) */
    const float *weight;                  /* +0x1BC by vertex: its alpha's factor */
    float t;                              /* +0x1C0 its age (the step added) */
    float end;                            /* +0x1C4 dead once end ≤ t (unless keep); hits until 50 before, fading over the last 50 */
    float alpha;                          /* +0x1C8 fading in over the first 6 */
    float radius;                         /* +0x1CC a player within 0.275 × it (xz), 0.05 of its height (+0x54), is hit */
    uint8_t unk_1d0[0xc];
    uint32_t ntri;                        /* +0x1DC triangles (fewer when the list is short of room; dead at none) */
} gxx_floor;

typedef struct gxx_banner {               /* sub 14 (the draw 0x4b7780, rhud.c banner_draw) */
    uint32_t frames;                      /* +0x160 whole sub-steps left; dead at 0 */
    uint32_t hold;                        /* +0x164 non-zero: held at 45 */
} gxx_banner;

typedef struct gxx_spin {                 /* sub 15 (rfx.h rfx_spin: its draw's view) */
    uint32_t frames;                      /* +0x160 whole sub-steps left (70 at the start); dead at 0 */
    uint8_t unk_164[4];
    float scale;                          /* +0x168 the hit sphere's radius at the start: toward 1.75 over the first 20 */
    float angle;                          /* +0x16C */
    float spin;                           /* +0x170 the angle's rate */
    uint32_t tex;                         /* +0x174 the record's batch key (with a first or seventh boss: its frame by
                                           * frames, from the boss's table) */
} gxx_spin;

typedef struct gxx_attack {               /* sub 16 */
    uint8_t unk_160[0xc];
    int32_t arg;                          /* +0x16C passed on to 0x44c3c0 */
    uint8_t unk_170[0x5c];
    int32_t kind;                         /* +0x1CC 1: it attacks the players */
} gxx_attack;

typedef struct gxx_puff {                 /* sub 19 (drawn by 0x4a47c0 like sub 0, whose fields it does not share) */
    uint32_t key;                         /* +0x160 */
    uint8_t unk_164[8];
    uint32_t delay;                       /* +0x16C */
    float t;                              /* +0x170 */
    float drag;                           /* +0x174 */
    uint8_t unk_178[0xc];
    float end;                            /* +0x184 */
} gxx_puff;

typedef struct gxx_spring {               /* sub 18: a healing spring */
    uint32_t cool;                        /* +0x160 whole sub-steps before it heals again */
} gxx_spring;

typedef struct gxx_light {                /* sub 20: the scene's point light `light` through three keys */
    float color[3][3];                    /* +0x160 by key (w 0) */
    float a[3], b[3];                     /* +0x184 / +0x190 by key: its two terms (rquads.unk_61f8) */
    uint32_t dur[2];                      /* +0x19C phase k's whole sub-steps … */
    uint32_t light;                       /* +0x1A4 0..3 */
    uint32_t loop;                        /* +0x1A8 non-zero: back to the start after end[1], else dead */
    uint32_t n;                           /* +0x1AC whole sub-steps run */
    uint32_t phase;                       /* +0x1B0 0 (key 0 → 1) until n reaches end[0], then 1 (key 1 → 2) */
    uint32_t end[2];                      /* +0x1B4 */
    uint32_t start[2];                    /* +0x1BC … from start[k] */
} gxx_light;

typedef struct gxx {                      /* GoXx */
    uint8_t unk_000[0x11];
    uint8_t state;                        /* +0x011 bit 1: dead */
    uint16_t sub;                         /* +0x012 */
    uint8_t unk_014[0x3c];
    float pos[3];                         /* +0x050 */
    uint8_t unk_05c[0x34];
    float vel[3];                         /* +0x090 per frame */
    uint8_t unk_09c[4];
    uint32_t flags;                       /* +0x0A0 bit 7 cleared when it dies */
    uint8_t unk_0a4[4];
    float fa8;                            /* +0x0A8 (sub 16: passed on to 0x44c3c0) */
    uint8_t unk_0ac[0x64];
    float hit_r;                          /* +0x110 the hit sphere (0x46f0a0): its radius, */
    float hit_at[3];                      /* +0x114 its centre */
    float hit_d;                          /* +0x120 2 × the radius */
    uint8_t unk_124[0x2c];
    int32_t hit_left;                     /* +0x150 the hit test's calls left (0x46f0a0: −1 forever, 0 none) */
    uint8_t unk_154[0xc];
    union {
        gxx_drift drift;
        gxx_floor floor;
        gxx_banner banner;
        gxx_spin spin;
        gxx_attack attack;
        gxx_puff puff;
        gxx_light light;
        gxx_spring spring;
        uint8_t raw[0x100];
    } u;                                  /* +0x160 */
} gxx;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(gxx, vel) == 0x90 && __builtin_offsetof(gxx, flags) == 0xa0 && __builtin_offsetof(gxx, fa8) == 0xa8,
               "gxx");
_Static_assert(__builtin_offsetof(gxx, hit_r) == 0x110 && __builtin_offsetof(gxx, hit_d) == 0x120 && __builtin_offsetof(gxx, hit_left) == 0x150,
               "gxx");
_Static_assert(__builtin_offsetof(gxx, u) == 0x160 && sizeof(gxx) == 0x260, "gxx");
_Static_assert(__builtin_offsetof(gxx_drift, end) == 0x2c && __builtin_offsetof(gxx_floor, list) == 0x40, "gxx subs");
_Static_assert(__builtin_offsetof(gxx_floor, verts) == 0x58 && __builtin_offsetof(gxx_floor, ntri) == 0x7c, "gxx_floor");
_Static_assert(__builtin_offsetof(gxx_spin, tex) == 0x14 && __builtin_offsetof(gxx_attack, kind) == 0x6c, "gxx subs");
_Static_assert(__builtin_offsetof(gxx_puff, end) == 0x24 && __builtin_offsetof(gxx_light, dur) == 0x3c, "gxx subs");
_Static_assert(__builtin_offsetof(gxx_light, start) == 0x5c, "gxx_light");
#endif

typedef struct gxx_refs {                 /* their inputs (retail addresses in the comments) */
    const uint8_t *paused;                /* 0x577d07 the update is frozen */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws */
    gplayer *const *players;              /* 0x578a80 [3] (sub 4's hits) */
    uint8_t *prints_all;                  /* 0x579984 (gvisit.unk_984) frames every actor leaves coloured footprints (0x44b810) … */
    uint32_t *print_rgb;                  /* 0x579988 … the footprints' colour (a floor's own, the player's prints) */
    void (*cb_particle)(drawrec *r, uint32_t arg);   /* the records' callbacks: retail 0x4a47c0 (rfx.c fx_particle_draw), */
    void (*cb_banner)(drawrec *r, uint32_t arg);     /* 0x4b7780 (rhud.c banner_draw), */
    void (*cb_spin)(drawrec *r, uint32_t arg);       /* 0x4b7b10 (fx_spin_draw) */
    int32_t *inside;                      /* 0x579ce8 the player stands in a spring (sub 18) */
    uint32_t *fx_guard;                   /* 0x5b903c bit 0: the spring's effect point set (a function static's guard) */
    float *fx_at;                         /* 0x5b9030 [3] (0, −1, 0) */
    const float *ones3, *zero3;           /* .rdata 0x537380 [3] ones / 0x537390 [3] zeros */
} gxx_refs;
extern gxx_refs g_gxx;
typedef struct gxx_calls {                /* the unported callees, one per retail call site (rhost: retail call gates) */
    int32_t (*hit_spin)(int32_t players, void *o, const float *at, float r);     /* 0x4b7e58 → 0x46f0a0 (cdecl) */
    void (*attack_start)(void *o, int32_t a, int32_t b, int32_t c, float d, float e, float f, int32_t g, int32_t h,
                         int32_t i, int32_t j);                                   /* 0x4b7429 → 0x44c3c0 (thiscall) */
    int32_t (*hit_attack)(int32_t players, void *o, const float *at, float r);   /* 0x4b7443 → 0x46f0a0 */
    void (*se_enter)(int32_t id, int32_t b);      /* 0x4a1ab7 → 0x4432a0 (cdecl: a sound effect) */
    void *(*effect_spring)(int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, void *stats,
                           float d, float e, int32_t f, int32_t g, int32_t h);   /* 0x4a1b67 → 0x429a20 (cdecl, 12 arguments) */
    void (*u44e990)(int32_t k);           /* 0x4a1b84 → 0x44e990 (cdecl) */
    uint8_t (*heal)(float v);             /* 0x4a1b92 → 0x46c7a0 (cdecl; AL: the player healed) */
    void (*u46c760)(void);                /* 0x4a1ba2 → 0x46c760 */
    void (*stats_update)(void);           /* 0x4a1bae → 0x42ecf0 (pstats.c ps_update; rhost: its context) */
    void (*se_heal)(int32_t id, int32_t b);       /* 0x4a1bba → 0x4432a0 */
    void *(*effect_heal)(int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, void *stats,
                         float d, float e, int32_t f, int32_t g, int32_t h);     /* 0x4a1c29 → 0x429a20 */
    void (*fix_to)(void *fx, const void *m, const float *at, const float *a, const float *b, int32_t k);   /* 0x4a1c88 → 0x4283c0
                                                                                   * (thiscall on the effect) */
} gxx_calls;
extern gxx_calls g_gxx_calls;

void xx_drift_update(gxx *o);             /* FUN_004a7bf0 (thiscall: sub 0) */
void xx_floor_update(gxx *o);             /* FUN_004a32a0 (thiscall: sub 4) */
void xx_banner_update(gxx *o);            /* FUN_004b7d00 (thiscall: sub 14) */
void xx_spin_update(gxx *o);              /* FUN_004b7d80 (thiscall: sub 15) */
void xx_attack_update(gxx *o);            /* FUN_004b73d0 (thiscall: sub 16) */
void xx_puff_update(gxx *o);              /* FUN_004a7250 (thiscall: sub 19) */
void xx_light_update(gxx *o);             /* FUN_004a3eb0 (thiscall: sub 20) */
void xx_spring_update(gxx *o);            /* FUN_004a19d0 (thiscall: sub 18) */
