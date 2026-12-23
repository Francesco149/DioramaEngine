/* gxx.h — GoXx's per-sub updates (event-script objects, 0x260 bytes; the dispatcher 0x4ae610 (gdispatch.c) tail-jumps by
 * sub +0x12 through the jump table .text 0x4ae6c8; each sub reads the 0x100 bytes from +0x160 its own way): a drifting
 * particle (sub 0), a ground pattern of coloured triangles that colours the footprints of the players standing on it (4),
 * a banner (14), a spinning billboard (15), an attack area (16), a puff (19), a point light through keyframes (20); a falling, bouncing
 * object leaving a ribbon (3), a lens flare (5), the event picture (8), a climb the stick carries the player along (22);
 * a dropped item the player picks up (1), wakes along a river (23), a mirror drawing a reflection (26).
 * Retail globals behind pointers; tools/rhost binds them (and runs each port behind an entry hook at the sub's retail VA). */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "gactmove.h"
#include "gregion.h"

struct ginput;
struct gobj;
struct geffect;

typedef struct gxx_drift {                /* sub 0 (rfx.h rfx_particle: its draw's view of the same fields; set up by 0x4a1390,
                                           * gxxnew.c xx_drift_setup) */
    uint32_t key;                         /* +0x160 the record's batch key (the texture) */
    uint32_t mode;                        /* +0x164 the record's render mode (0x46C1: additive, 0x4641) */
    uint32_t layer;                       /* +0x168 the record's layer */
    uint32_t rgb;                         /* +0x16C the vertex colour under the alpha (the spec's low 24 bits) */
    uint32_t delay;                       /* +0x170 whole sub-steps before it starts (no update, no draw) */
    uint8_t unk_174[4];
    float t;                              /* +0x178 its age (the step added) … */
    float drag;                           /* +0x17C each whole sub-step the velocity × (1 − drag) (0: none) */
    float depth;                          /* +0x180 (rfx_particle: moved along the camera's forward) */
    float sx, sy;                         /* +0x184 the cosine / sine of the spec's angle (256 steps, .rdata 0x5377d0) */
    float end;                            /* +0x18C … dead once end ≤ t */
    float k1, k2;                         /* +0x190 the time keys (rfx_particle) */
    float alpha[4];                       /* +0x198 by key: the spec's × its colour's alpha byte */
    float size[4];                        /* +0x1A8 by key */
    struct { uint8_t unk_0[0x14]; float u, v; } v[4];   /* +0x1B8 the strip (rvert28): the uv rectangle's corners */
} gxx_drift;

typedef struct gxx_floor {                /* sub 4 (set up by 0x4aa2c0, gxxnew.c xx_floor_setup: a decal of the meshes'
                                           * triangles under it) */
    float m[16];                          /* +0x160 the decal's frame (D3DX): scaling × the turn about the ground's normal,
                                           * translated to its centre, inverted */
    uint32_t list;                        /* +0x1A0 the scene's triangle list it appends to (rflush.h rtrilist) */
    uint32_t mode;                        /* +0x1A4 (the spec's: 0x24641) */
    uint32_t rgb;                         /* +0x1A8 the vertices' colour under the alpha; the players' footprints' */
    uint8_t delay;                        /* +0x1AC whole sub-steps before it starts */
    uint8_t faint;                        /* +0x1AD non-zero: the triangle callback's weights × 0.4824, not 0.8745 (0x4a2dd0;
                                           * no writer found: the set-up skips the spec's +0x0D) */
    uint8_t keep;                         /* +0x1AE never dies of age, no fade-out */
    uint8_t white;                        /* +0x1AF a hit: everyone's footprints white (55 frames), not the player's own */
    uint8_t hits;                         /* +0x1B0 a player standing on it is hit */
    uint8_t unk_1b1[3];
    void *block;                          /* +0x1B4 the new[] block (0xEC4: cap 24-byte vertices, then cap weights) */
    void *verts;                          /* +0x1B8 3 · ntri 24-byte vertices (their colours written; position, u, v: 0x4a2dd0) */
    float *weight;                        /* +0x1BC by vertex: its alpha's factor (0x4a2dd0) */
    float t;                              /* +0x1C0 its age (the step added) */
    float end;                            /* +0x1C4 dead once end ≤ t (unless keep); hits until 50 before, fading over the last 50 */
    float alpha;                          /* +0x1C8 fading in over the first 6 */
    float radius;                         /* +0x1CC a player within 0.275 × it (xz), 0.05 of its height (+0x54), is hit */
    float n[3];                           /* +0x1D0 the ground's normal under it (the set-up's ray) */
    uint32_t ntri;                        /* +0x1DC triangles (fewer when the list is short of room; dead at none) */
    uint32_t nvert;                       /* +0x1E0 the vertices the mesh query's callback (0x4a2dd0) wrote */
    uint32_t cap;                         /* +0x1E4 the block's vertices (135) */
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

typedef struct gxx_attack {               /* sub 16: an attack area / a boss's weak spot (ghit.h ghit_tgt: its view; set up by
                                           * 0x4b75f0, gxxnew.c xx_attack_setup, from gxxnew.h gxx_atk_spec) */
    int32_t boss;                         /* +0x160 (ghit_tgt.boss: 8 no hit sound) */
    int32_t one;                          /* +0x164 (ghit_tgt.one) */
    uint32_t nvol;                        /* +0x168 its volumes: its own (+0xA0) and nvol − 1 more chained after it */
    int32_t arg;                          /* +0x16C passed on to 0x44c3c0 */
    float dealt;                          /* +0x170 (ghit_tgt.dealt) */
    int32_t quiet;                        /* +0x174 (ghit_tgt.quiet) */
    gcoll *vols;                          /* +0x178 the new[] block of the nvol − 1 more (nvol above 1) */
    gcontact contacts[10];                /* +0x17C the contact list's slots (GoBase +0xD0 points here) */
    int32_t kind;                         /* +0x1CC 1: it attacks the players */
} gxx_attack;

typedef struct gxx_proj {                 /* sub 17: a projectile (set up by 0x4b1a10, gxxnew.c xx_proj_setup, from gxxnew.h
                                           * gxx_proj_spec, copied whole; the update 0x4b2150: gxx17.c xx_proj_update) */
    void *owner;                          /* +0x160 the spec's owner (its stats +0xD4 to the effect); b 7 / 8: the sub-16 GoXx
                                           * made for it (its hit volume) */
    int32_t b;                            /* +0x164 its behaviour (11 / 12: chained through 0x5b9094; 14: a second effect) */
    int32_t kind;                         /* +0x168 the effect's id (78: a random turn and scale; 69: scale 3, 2, 3) */
    float at[3];                          /* +0x16C its start */
    float d[3];                           /* +0x178 its direction: the frame turned from −z toward it (0x41fad0) */
    float f10, f11, f12, f13, f14;        /* +0x184 f10 the speed, f11 added to it each whole sub-step, f12 the fall (b-specific;
                                           * f13 / f14: the effect's h / i) */
    int32_t i15, i16, i17;                /* +0x198 i15 the trail's effect id, i16 its period, i17 the homing's (0: none) */
    float f18, f19, f20, f21, f22;        /* +0x1A4 f18 the homing's turn (radians); f22 non-zero: dust every other sub-step (b
                                           * 14: ftol(f19) the second effect's id; the rest b-specific) */
    uint8_t tick, side;                   /* +0x1B8 a counter (b 5: ripples every 4th; b 10 / 14 / 20: 0x4b1ea0's wait), +0x1B9
                                           * (0x4b1ea0: above the water line or not) */
    uint8_t unk_1ba[2];
    uint32_t n;                           /* +0x1BC whole sub-steps run (zeroed at set-up) */
    struct geffect *fx;                   /* +0x1C0 its GoEffect (+0x178 0: it dies; +0x194 1: it has landed / stops) */
    union {
        struct gxx *prev;                 /* +0x1C4 b 12: the chain's head before it (b 12's homing aims at its point) */
        uint32_t phase;                   /* (b 6 7 8 9 13 18 21: the behaviour's phase; b 2 / 19: the homing's period kept) */
    };
} gxx_proj;

typedef struct gxx_wade {                 /* sub 12: ripples where its owner wades (set up by 0x4ae810, gxxnew.c xx_wade_setup; the
                                           * update 0x4af1c0: gxx2.c xx_wade_update) */
    gplayer *owner;                       /* +0x160 followed from its 7th whole sub-step */
    uint32_t n;                           /* +0x164 whole sub-steps run; dead past frames */
    uint32_t cool;                        /* +0x168 whole sub-steps to the next ripples (7) */
    uint32_t frames;                      /* +0x16C 37 (110 with the owner in motion 0x105) */
    float h;                              /* +0x170 the ripples' ray from h above the owner down h (2.25; 10) */
    struct gxx *light;                    /* +0x174 the sub-20 light it made (motion 0x105) */
} gxx_wade;

typedef struct gxx_puff {                 /* sub 19 (drawn by 0x4a47c0 like sub 0, whose fields it does not share; set up by
                                           * 0x4a1d30, gxxnew.c xx_puff_setup) */
    uint32_t key;                         /* +0x160 */
    uint32_t mode;                        /* +0x164 the record's render mode */
    uint32_t rgb;                         /* +0x168 the spec's colour, low 24 bits */
    uint32_t delay;                       /* +0x16C */
    float t;                              /* +0x170 */
    float drag;                           /* +0x174 */
    float depth;                          /* +0x178 */
    float sx, sy;                         /* +0x17C fcos / fsin of the spec's angle */
    float end;                            /* +0x184 */
    float k1, k2;                         /* +0x188 the time keys */
    float alpha[4];                       /* +0x190 by key: the spec's × its colour's alpha byte */
    float size[4];                        /* +0x1A0 by key */
    struct { uint8_t unk_0[0x10]; float u, v; } v[4];   /* +0x1B0 the strip (rvert24): the uv rectangle's corners */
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
#ifdef DE_GAME_YSF
    uint8_t follow;                       /* +0x1C4 at the player */
#endif
} gxx_light;

typedef struct gxx_trail {                /* sub 3 (rgoxx.h goxx_trail: its draw's view) */
    uint32_t tex;                         /* +0x160 the texture: the record's batch key */
    uint32_t mode;                        /* +0x164 (the draw's render mode) */
    uint32_t rgb;                         /* +0x168 the spec's colour, low 24 bits (set up by 0x4a1540, gxxnew.c xx_trail_setup) */
    uint32_t skip;                        /* +0x16C whole sub-steps left without the bounce test (1 with more than 12 live
                                           * sub-3 objects, 2 with more than 20) */
    uint8_t delay;                        /* +0x170 whole sub-steps before it starts (no update, no draw) */
    uint8_t unk_171[3];
    float t;                              /* +0x174 its age (the step added) … */
    float end;                            /* +0x178 … dead once end ≤ t */
    float width;                          /* +0x17C (the draw's) */
    uint8_t unk_180[4];
    float hist[11][3];                    /* +0x184 [0] the position at the last bounce test (the ray's start), [1..10] the
                                           * position by whole sub-step, newest first */
} gxx_trail;

typedef struct gxx_flare {                /* sub 5 (rgoxx.h goxx_flare: its draw's view) */
    struct gobj *follow;                  /* +0x160 an object it follows (dropped once dead) … */
    float follow_pos[3];                  /* +0x164 … its position (the occlusion ray's end) */
    uint32_t frame;                       /* +0x170 whole sub-steps run */
    uint32_t frames;                      /* +0x174 dead once frame reaches it */
    float peak;                           /* +0x178 the intensity's cap: up 0.05 a whole sub-step and 0.05 × the step (to 1)
                                           * over the first 20, down 0.05 a whole sub-step over the last 20 */
    float intensity;                      /* +0x17C 0.075 × the step toward the peak (on screen, not occluded), else toward 0 */
    uint8_t onscreen;                     /* +0x180 (the draw's) */
    uint8_t occluded;                     /* +0x181 the eye → follow_pos ray hits the meshes (each 4th whole sub-step) */
    uint8_t test_occlusion;               /* +0x182 */
} gxx_flare;

typedef struct gxx_pic {                  /* sub 8 (rpicture.h rpicture: its draw's view) */
    float x, y;                           /* +0x160 the bottom-left corner (virtual pixels) */
    char file[0x50];                      /* +0x168 */
    void *tex;                            /* +0x1B8 */
    float alpha;                          /* +0x1BC 0..1: up / down by fade_speed × 0.02 × the step */
    int32_t fade_out;                     /* +0x1C0 non-zero: fading out (dead at 0), else in (to 1) */
    float from[2], to[2];                 /* +0x1C4 / +0x1CC the move: (x, y) from → to … */
    float s;                              /* +0x1D4 … by s (eased unless linear), up by rate × the step; at 1 (x, y) = to */
    float rate;                           /* +0x1D8 0: no move */
    uint8_t unk_1dc[4];
    uint32_t order;                       /* +0x1E0 the record's batch key: its low 24 bits + 0x0A000000 */
    int32_t linear;                       /* +0x1E4 non-zero: the move not eased (ease01) */
    uint32_t color[4];                    /* +0x1E8 (the draw's) */
    float fade_speed;                     /* +0x1F8 */
} gxx_pic;

typedef struct gxx_climb {                /* sub 22 (set up by 0x4a4070 from 44 bytes of the map's: rate 0.05 / |b − a|, the
                                           * angles from degrees): the player steps on `at` and pushes the stick toward `angle`
                                           * (within π/4); k then carries it a → b */
    float at[3];                          /* +0x160 the foot: the player within 0.25 (xz) and 0.2 of its ground height */
    float a[3], b[3];                     /* +0x16C / +0x178 the climb's ends (below 0.1 of k the player is first eased onto a) */
    float yaw;                            /* +0x184 the player's yaw and heading while on it */
    float angle;                          /* +0x188 the stick's direction that climbs (within π/4; others go back) */
    float k;                              /* +0x18C 0: off; 0.01 at the start; ± rate × the step while the stick is held (≤ 1;
                                           * at ≤ 0.1 going back: off) */
    float rate;                           /* +0x190 */
} gxx_climb;

typedef struct gxx_item {                 /* sub 1: a dropped item (rfx.h rfx_bill: its draws' view; set up by 0x4a8250) */
    void *tex;                            /* +0x160 (the draws') */
    uint32_t mode;                        /* +0x164 the sprite's render mode: | 0x4810 in the water (kinds 0, 2) */
    uint32_t color;                       /* +0x168 the sprite's colour: white, the fade's alpha */
    uint32_t shadow_color;                /* +0x16C the shadow's alpha (0x427500) */
    uint32_t grey;                        /* +0x170 a pickup's blink (the sprite's 5th dword): 7·k grey at k ≤ 10 of 85 */
    uint32_t drop_arg;                    /* +0x174 non-zero: 0x4aace0's first argument (2 bounces at most, after 8) */
    uint32_t id;                          /* +0x178 the item: 0x44..0x48 Emel, else pstate.count[id] */
    int32_t slot;                         /* +0x17C pstate.count index raised on pickup (−1: none) */
    uint8_t delay;                        /* +0x180 whole unfrozen sub-steps before it starts (no update, no draw) */
    uint8_t bits;                         /* +0x181 1: the casts at col_a (else col_c), 2: no ground ray, 4: a pickup, 8: no
                                           * death of age nor fade-out, 0x20 (kind 2): sinks once nothing is busy */
    uint8_t skip;                         /* +0x182 whole sub-steps left without the rays */
    uint8_t blink;                        /* +0x183 the blink's phase */
    uint8_t tick;                         /* +0x184 sparkles (0x4a80b0) on every other whole sub-step */
    uint8_t drops;                        /* +0x185 0x4aace0's calls */
    uint8_t landed;                       /* +0x186 at rest: no rays, no motion (0x5b8fa0 counted down) */
    uint8_t grounded;                     /* +0x187 the ground ray hit: a shadow */
    uint8_t water;                        /* +0x188 fell into the map's water (0x579944 == 1: the upward probe hit) */
    uint8_t sinking;                      /* +0x189 kind 2 */
    uint8_t kind;                         /* +0x18A 0 a drop, 1 a swaying drop, 2 a rise from base */
    uint8_t unk_18b;
    float angle;                          /* +0x18C */
    float spin;                           /* +0x190 the angle's rate (kind 1: the sway's too) */
    float t;                              /* +0x194 its age (the step added) */
    float end;                            /* +0x198 dead once end ≤ t (unless bits 8); fading over the last 35 */
    float ground;                         /* +0x19C the ground's height under it (+ 0.02) */
    float size;                           /* +0x1A0 the sprite's half size */
    float h[4];                           /* +0x1A4 the corners' offsets (the draws') */
    float rise;                           /* +0x1B4 kind 2: u − 30 from u 30 (0.55 high at 60); − 5 × the step sinking */
    float u;                              /* +0x1B8 kind 2: its frames (the step added) */
    float base[3];                        /* +0x1BC kind 2: its position at rise 0 */
    float prev[3];                        /* +0x1C8 the last whole sub-step's position (the bounce ray's start) */
    struct { float x; uint8_t unk_4[8]; uint32_t color; uint8_t unk_10[4]; float u, v; } v[4];   /* +0x1D4 the sprite's strip
                                           * (rvert28; x set here; colour white, uv 0 / 1 by 0x4a8250) */
} gxx_item;

typedef struct gxx_wakes {                /* sub 23: wakes along a river's path (gxx_refs.wakes) */
    uint8_t unk_160[4];
    uint32_t alpha;                       /* +0x164 the ripples' alpha word (0x43bbc0 takes its low 16 bits) */
} gxx_wakes;

typedef struct gxx_blow {                 /* sub 10 (set up by 0x4ae9d0, gxxnew.c xx_blow_setup, from genemy_e.h gee_xspec) */
    float pos0[3];                        /* +0x160 the spec's 13 dwords copied: its point, */
    float f3;                             /* +0x16C a step: (i12 >> 1) × it along the angle */
    float ang;                            /* +0x170 */
    float f5, f6, f7;                     /* +0x174 (f5 also to the hit's atk_add +0x134) */
    void *owner;                          /* +0x180 its stats copied to +0xD4 */
    uint32_t atk_id;                      /* +0x184 */
    int32_t i10, i11, i12;                /* +0x188 */
    uint32_t n;                           /* +0x194 i10 · i12 + 1 */
    float c;                              /* +0x198 fcos(ang): the step's x (the update 0x4af3e0: gxx2.c xx_blow_update) */
    float vy;                             /* +0x19C its y (0 on the ground ray's hit, −0.75 off it; −0.125 at least over water) */
    float s;                              /* +0x1A0 fsin(ang): the step's z */
    float floor_y;                        /* +0x1A4 the ground's height (the ray's hit above it) */
    uint32_t cool;                        /* +0x1A8 whole sub-steps to the next effect (i12 after each) */
    float at[3];                          /* +0x1AC the start (moved along the angle, 0.75 down); then the last effect's point */
    struct gxx *light;                    /* +0x1B8 the sub-20 light it made (owner in motion 0x10C) */
} gxx_blow;

typedef struct gxx_mirror {               /* sub 26: the mirror ("kagami123" / "kagami0"); from +0x160 0x4ba010's target */
    uint8_t unk_160[0x40];
    void *tex;                            /* +0x1A0 (released with surf by the destructor's 0x4b9cc0) */
    void *surf;                           /* +0x1A4 an IDirect3DSurface9: render target 0 while the reflection draws */
    uint32_t fmt;                         /* +0x1A8 the target's D3DFORMAT (0x4b9e00) */
    int32_t clear;                        /* +0x1AC non-zero: the target cleared transparent, else opaque black */
    uint8_t unk_1b0[4];
    float h;                              /* +0x1B4 the mirror's height: the mesh's at the first draw (below 0 until then) */
} gxx_mirror;

typedef struct gxx_trailpt {              /* 16 bytes: sub 2's trail point */
    float pos[3];
    uint32_t left;                        /* +0x0C whole sub-steps it has left (n − 1 when written; the draw's) */
} gxx_trailpt;

typedef struct gxx_homing {               /* sub 2: a homing shot leaving a trail (set up by 0x4a89f0, not ported; the update
                                           * 0x4a90a0: gxx2.c xx_homing_update; its draw 0x4a4dd0: gxx2.c xx_homing_draw) */
    uint32_t tex;                         /* +0x160 the record's batch key; the draw's stage-0 texture */
    uint32_t mode;                        /* +0x164 the draw's render mode (the spec's +0x04) */
    uint32_t n;                           /* +0x168 the trail's points */
    uint32_t segs;                        /* +0x16C the draw's quads between two points (the spec's +0x0C) */
    uint32_t color;                       /* +0x170 the vertices' (the set-up's; the draw ors its low 24 bits under 0xFFFFFF: no
                                           * effect) */
    uint32_t nverts;                      /* +0x174 4 · n · (segs + 1) */
    float t;                              /* +0x178 its age (the step added) … */
    float end;                            /* +0x17C … dead once end ≤ t */
    float radius;                         /* +0x180 the reach: + 0.4 × the player's volume radius; the draw's quad scale */
    float speed;                          /* +0x184 the velocity's length (× 1.0001 each homing step; 0 once it hits) */
    float turn;                           /* +0x188 the homing blend (0.075 at the start) */
    uint32_t head;                        /* +0x18C the ring's newest point */
    uint8_t wait;                         /* +0x190 whole sub-steps before it homes (counted down while not homing: wraps) */
    uint8_t unk_191[3];
    const gplayer *target;                /* +0x194 (dropped below 1 HP) … */
    const float *target_at;               /* +0x198 … its point, followed into aim */
    float aim[3];                         /* +0x19C */
    uint32_t unk_1a8[3];                  /* +0x1A8 (the spec's +0x30..+0x38; the draw's) */
    void *verts;                          /* +0x1B4 the draw's new[] block (24 · nverts) */
    gxx_trailpt *ring;                    /* +0x1B8 new[] [n] */
    int32_t hit;                          /* +0x1BC it reached the player */
#ifdef DE_GAME_YSF
    int32_t aimed;                        /* +0x1C0 1: the third boss's, after the actors about him (ysf/xx4.c) */
#endif
} gxx_homing;

typedef struct gxx_glow {                 /* sub 9: a lamp's halo (set up by 0x4a18b0, not ported; the update 0x4ab420: gxx2.c
                                           * xx_glow_update) */
    float p[3];                           /* +0x160 its point (pos only mirrors the draw's frame) */
    int32_t kind;                         /* +0x16C 0 / 1 (the set-up's texture and sizes) */
    int32_t tick;                         /* +0x170 whole sub-steps, wrapping at period (from live[9] & 3) */
    int32_t period;                       /* +0x174 (90 / 112) */
    uint8_t hidden;                       /* +0x178 off screen, or the eye's ray toward it hit (each 4th whole sub-step) */
    uint8_t unk_179[3];
    float size;                           /* +0x17C the quad's half size (1.25 / 0.85) … */
    float pulse;                          /* +0x180 … + this × the triangle wave tick / (period / 2) (0.125 / 0.09) */
    float vis;                            /* +0x184 0..1: up 0.15 × the step shown, down 0.065 × the step hidden */
    float alpha;                          /* +0x188 (1 / 0.75): × vis the vertices' alpha */
    uint32_t tex;                         /* +0x18C the record's texture */
    rvert28 v[4];                         /* +0x190 the quad */
} gxx_glow;

typedef struct gxx_glob {                 /* sub 27: a falling glob carrying effect 71 (set up by 0x4a2460, not ported; the update
                                           * 0x4acbb0: gxx2.c xx_glob_update) */
    float prev[3];                        /* +0x160 its point at the last whole sub-step (the ray's start) */
    void *fx;                             /* +0x16C its GoEffect (rfx.h geffect: alive 0 — it dies too) */
    uint8_t landed;                       /* +0x170 the ray hit: still (a blood decal left) */
} gxx_glob;

typedef struct gxx_ripples {              /* sub 28: ripples over the water around a point, mist before the eye (set up by
                                           * 0x4a2600: gxx2.c xx_ripples_setup, 6 dwords; the update 0x4acd60: gxx2.c xx_ripples_update) */
    float at[3];                          /* +0x160 */
    uint32_t delay;                       /* +0x16C whole sub-steps before it starts */
    uint32_t count;                       /* +0x170 whole sub-steps it runs */
    uint32_t nrip;                        /* +0x174 ripples a whole sub-step */
    uint32_t n;                           /* +0x178 whole sub-steps run */
    uint8_t unk_17c[4];
    void *model;                          /* +0x180 the first live GoMesh's model (+0x1E0), written each run (no reader here) */
} gxx_ripples;

typedef struct gxx_aura {                 /* sub 29: a light following an actor (set up by 0x4ad1c0, geffect.c xx_target_init:
                                           * effect 240's; the update 0x4a45a0: gxx2.c xx_aura_update) */
    const gplayer *actor;                 /* +0x160 followed (dropped once dead: GoBase state bit 1) */
    float t;                              /* +0x164 its age (the step added); dead at 480 */
    float ang;                            /* +0x168 random × 2π at the set-up, + 0.075 × the step (no reader) */
} gxx_aura;

typedef struct gxx {                      /* GoXx */
    uint8_t unk_000[0x11];
    uint8_t state;                        /* +0x011 bit 1: dead */
    uint16_t sub;                         /* +0x012 */
    uint8_t unk_014[0x3c];
    float pos[3];                         /* +0x050 */
    uint8_t unk_05c[0x34];
    float vel[3];                         /* +0x090 per frame */
    uint8_t unk_09c[4];
    union {
        struct {
            uint32_t flags;               /* +0x0A0 bit 7 cleared when it dies */
            uint8_t unk_0a4[4];
            float fa8;                    /* +0x0A8 (sub 16: passed on to 0x44c3c0) */
        };
        gcoll coll;                       /* +0x0A0 its collision volume (GoBase's; sub 16's set-up 0x4b75f0 makes it live) */
    };
    uint32_t ncontact;                    /* +0x0CC the contact list's slots (0x46ca80; sub 16: 10) */
    gcontact *contacts;                   /* +0x0D0 */
#ifdef DE_GAME_YSF
    uint8_t unk_0d4[0x14];                /* (two more stats: everything to hit_left 8 further on) */
#else
    uint8_t unk_0d4[0xc];
#endif
    float def;                            /* +0x0E0 (GoBase's stats: ghit.h ghit_tgt def; the projectile's sub-16 GoXx 999) */
    uint8_t unk_0e4[0x2c];
    float hit_r;                          /* +0x110 the hit sphere (0x46f0a0): its radius, */
    float hit_at[3];                      /* +0x114 its centre */
    float hit_d;                          /* +0x120 2 × the radius */
    uint8_t unk_124[0xc];
    gcoll *hit_next;                      /* +0x130 the hit volume's chain (sub 16: its own volume's next) */
    float atk_add;                        /* +0x134 (ghit.h ghit_src; sub 10: its spec's f5) */
    uint8_t unk_138[0x18];
    int32_t hit_left;                     /* +0x150 the hit test's calls left (0x46f0a0: −1 forever, 0 none) */
#ifdef DE_GAME_YSF
    uint8_t unk_15c[4];
#else
    uint8_t unk_154[0xc];
#endif
    union {
        gxx_drift drift;
        gxx_floor floor;
        gxx_banner banner;
        gxx_spin spin;
        gxx_attack attack;
        gxx_puff puff;
        gxx_light light;
        gxx_spring spring;
        gxx_trail trail;
        gxx_flare flare;
        gxx_pic pic;
        gxx_climb climb;
        gxx_item item;
        gxx_wakes wakes;
        gxx_mirror mirror;
        gxx_blow blow;
        gxx_proj proj;
        gxx_wade wade;
        gxx_homing homing;
        gxx_glow glow;
        gxx_glob glob;
        gxx_ripples ripples;
        gxx_aura aura;
        uint8_t raw[0x100];
    } u;                                  /* +0x160 */
} gxx;

#if UINTPTR_MAX == 0xffffffffu
#ifdef DE_GAME_YSF
#define GXX_LATER 1
#else
#define GXX_LATER 0
#endif
_Static_assert(__builtin_offsetof(gxx, vel) == 0x90 && __builtin_offsetof(gxx, flags) == 0xa0 && __builtin_offsetof(gxx, fa8) == 0xa8,
               "gxx");
#ifdef DE_GAME_YSF
_Static_assert(__builtin_offsetof(gxx, def) == 0xe8 && __builtin_offsetof(gxx, atk_add) == 0x13c && __builtin_offsetof(gxx, hit_left) == 0x158, "gxx");
#else
_Static_assert(__builtin_offsetof(gxx, hit_r) == 0x110 && __builtin_offsetof(gxx, hit_d) == 0x120 && __builtin_offsetof(gxx, hit_left) == 0x150,
               "gxx");
#endif
_Static_assert(__builtin_offsetof(gxx, u) == 0x160 && sizeof(gxx) == 0x260, "gxx");
_Static_assert(__builtin_offsetof(gxx_drift, end) == 0x2c && __builtin_offsetof(gxx_floor, list) == 0x40, "gxx subs");
_Static_assert(__builtin_offsetof(gxx_floor, verts) == 0x58 && __builtin_offsetof(gxx_floor, ntri) == 0x7c, "gxx_floor");
_Static_assert(__builtin_offsetof(gxx_spin, tex) == 0x14 && __builtin_offsetof(gxx_attack, kind) == 0x6c, "gxx subs");
_Static_assert(__builtin_offsetof(gxx_puff, end) == 0x24 && __builtin_offsetof(gxx_light, dur) == 0x3c, "gxx subs");
_Static_assert(__builtin_offsetof(gxx_light, start) == 0x5c, "gxx_light");
_Static_assert(__builtin_offsetof(gxx_trail, skip) == 0xc && __builtin_offsetof(gxx_trail, delay) == 0x10 &&
               __builtin_offsetof(gxx_trail, t) == 0x14 && __builtin_offsetof(gxx_trail, hist) == 0x24 && sizeof(gxx_trail) == 0xa8,
               "gxx_trail");
_Static_assert(__builtin_offsetof(gxx_flare, frame) == 0x10 && __builtin_offsetof(gxx_flare, intensity) == 0x1c &&
               __builtin_offsetof(gxx_flare, test_occlusion) == 0x22, "gxx_flare");
_Static_assert(__builtin_offsetof(gxx_pic, tex) == 0x58 && __builtin_offsetof(gxx_pic, fade_out) == 0x60 &&
               __builtin_offsetof(gxx_pic, s) == 0x74 && __builtin_offsetof(gxx_pic, order) == 0x80 &&
               __builtin_offsetof(gxx_pic, fade_speed) == 0x98, "gxx_pic");
_Static_assert(__builtin_offsetof(gxx_climb, yaw) == 0x24 && __builtin_offsetof(gxx_climb, k) == 0x2c &&
               __builtin_offsetof(gxx_climb, rate) == 0x30, "gxx_climb");
_Static_assert(__builtin_offsetof(gxx_item, id) == 0x18 && __builtin_offsetof(gxx_item, delay) == 0x20 &&
               __builtin_offsetof(gxx_item, kind) == 0x2a && __builtin_offsetof(gxx_item, angle) == 0x2c &&
               __builtin_offsetof(gxx_item, ground) == 0x3c && __builtin_offsetof(gxx_item, rise) == 0x54 &&
               __builtin_offsetof(gxx_item, prev) == 0x68 && __builtin_offsetof(gxx_item, v) == 0x74 && sizeof(gxx_item) == 0xe4,
               "gxx_item");
_Static_assert(__builtin_offsetof(gxx_wakes, alpha) == 0x4 && __builtin_offsetof(gxx_mirror, surf) == 0x44 &&
               __builtin_offsetof(gxx_mirror, clear) == 0x4c && __builtin_offsetof(gxx_mirror, h) == 0x54, "gxx subs");
_Static_assert(__builtin_offsetof(gxx, atk_add) == 0x134 + 8 * GXX_LATER && __builtin_offsetof(gxx_drift, depth) == 0x20 &&
               __builtin_offsetof(gxx_drift, k1) == 0x30 && __builtin_offsetof(gxx_drift, alpha) == 0x38 &&
               __builtin_offsetof(gxx_drift, v) == 0x58 && sizeof(gxx_drift) == 0xc8, "gxx_drift");
_Static_assert(__builtin_offsetof(gxx_floor, mode) == 0x44 && __builtin_offsetof(gxx_floor, block) == 0x54 &&
               __builtin_offsetof(gxx_floor, n) == 0x70 && __builtin_offsetof(gxx_floor, nvert) == 0x80 &&
               __builtin_offsetof(gxx_floor, cap) == 0x84, "gxx_floor");
_Static_assert(__builtin_offsetof(gxx_puff, depth) == 0x18 && __builtin_offsetof(gxx_puff, k1) == 0x28 &&
               __builtin_offsetof(gxx_puff, alpha) == 0x30 && __builtin_offsetof(gxx_puff, v) == 0x50 && sizeof(gxx_puff) == 0xb0,
               "gxx_puff");
_Static_assert(__builtin_offsetof(gxx_trail, rgb) == 0x8 && sizeof(((gxx_item *)0)->v[0]) == 0x1c, "gxx subs");
_Static_assert(__builtin_offsetof(gxx_blow, owner) == 0x20 && __builtin_offsetof(gxx_blow, n) == 0x34 &&
               __builtin_offsetof(gxx_blow, s) == 0x40 && __builtin_offsetof(gxx_blow, at) == 0x4c &&
               __builtin_offsetof(gxx_blow, light) == 0x58, "gxx_blow");
_Static_assert(__builtin_offsetof(gxx, coll) == 0xa0 && __builtin_offsetof(gxx, fa8) == 0xa8 && __builtin_offsetof(gxx, ncontact) == 0xcc &&
               __builtin_offsetof(gxx, contacts) == 0xd0 && __builtin_offsetof(gxx, def) == 0xe0 + 8 * GXX_LATER &&
               __builtin_offsetof(gxx, hit_next) == 0x130 + 8 * GXX_LATER, "gxx");
_Static_assert(__builtin_offsetof(gxx_floor, faint) == 0x4d && __builtin_offsetof(gxx_floor, weight) == 0x5c, "gxx_floor");
_Static_assert(__builtin_offsetof(gxx_attack, nvol) == 0x8 && __builtin_offsetof(gxx_attack, arg) == 0xc &&
               __builtin_offsetof(gxx_attack, quiet) == 0x14 && __builtin_offsetof(gxx_attack, vols) == 0x18 &&
               __builtin_offsetof(gxx_attack, contacts) == 0x1c, "gxx_attack");
_Static_assert(__builtin_offsetof(gxx_proj, at) == 0xc && __builtin_offsetof(gxx_proj, d) == 0x18 &&
               __builtin_offsetof(gxx_proj, f13) == 0x30 && __builtin_offsetof(gxx_proj, i15) == 0x38 &&
               __builtin_offsetof(gxx_proj, f19) == 0x48 && __builtin_offsetof(gxx_proj, tick) == 0x58 && __builtin_offsetof(gxx_proj, n) == 0x5c &&
               __builtin_offsetof(gxx_proj, fx) == 0x60 && sizeof(gxx_proj) == 0x68, "gxx_proj");
_Static_assert(__builtin_offsetof(gxx_wade, frames) == 0xc && __builtin_offsetof(gxx_wade, light) == 0x14, "gxx_wade");
_Static_assert(__builtin_offsetof(gxx_blow, vy) == 0x3c && __builtin_offsetof(gxx_blow, floor_y) == 0x44 &&
               __builtin_offsetof(gxx_blow, cool) == 0x48, "gxx_blow (the update)");
_Static_assert(sizeof(gxx_trailpt) == 0x10 && __builtin_offsetof(gxx_homing, t) == 0x18 &&
               __builtin_offsetof(gxx_homing, turn) == 0x28 && __builtin_offsetof(gxx_homing, wait) == 0x30 &&
               __builtin_offsetof(gxx_homing, target) == 0x34 && __builtin_offsetof(gxx_homing, aim) == 0x3c &&
               __builtin_offsetof(gxx_homing, verts) == 0x54 && __builtin_offsetof(gxx_homing, hit) == 0x5c &&
               sizeof(gxx_homing) == 0x60 + 4 * (GXX_LATER != 0), "gxx_homing");
_Static_assert(__builtin_offsetof(gxx_glow, hidden) == 0x18 && __builtin_offsetof(gxx_glow, vis) == 0x24 &&
               __builtin_offsetof(gxx_glow, tex) == 0x2c && __builtin_offsetof(gxx_glow, v) == 0x30 && sizeof(gxx_glow) == 0xa0,
               "gxx_glow");
_Static_assert(__builtin_offsetof(gxx_glob, fx) == 0xc && __builtin_offsetof(gxx_glob, landed) == 0x10, "gxx_glob");
_Static_assert(__builtin_offsetof(gxx_ripples, n) == 0x18 && __builtin_offsetof(gxx_ripples, model) == 0x20, "gxx_ripples");
_Static_assert(__builtin_offsetof(gxx_aura, t) == 0x4 && __builtin_offsetof(gxx_aura, ang) == 0x8, "gxx_aura");
#endif

typedef struct gxx_mat {                  /* 0x184 bytes: a model's material as subs 23 / 26 touch it */
    uint8_t unk_00[4];
    int32_t m4;                           /* +0x04 (sub 26: −1) */
    uint32_t m8;                          /* +0x08 (sub 26: 0x5076) */
    float mc;                             /* +0x0C (sub 26: 1) */
    uint8_t unk_10[0xc];
    float phase;                          /* +0x1C (sub 23: materials 22 and 23's, the waves' phase) */
    uint8_t unk_20[0x164];
} gxx_mat;

typedef struct gxx_model {                /* a GoMesh's model (+0x1E0) as subs 23 / 26 read it */
    uint8_t unk_000[0x54];
    int32_t nmat;                         /* +0x54 materials */
    uint8_t unk_058[8];
    int32_t frame;                        /* +0x60 (sub 26: frames + 0x170 · frame − 0xFC, a float: the reflection's top) */
    uint8_t unk_064[0x150];
    gxx_mat *mats;                        /* +0x1B4 [nmat] */
    uint8_t unk_1b8[4];
    uint8_t *frames;                      /* +0x1BC 0x170-byte records */
} gxx_model;

typedef struct gxx_mesh {                 /* GoMesh as subs 23 / 26 read it (gupdate.h gmeshobj) */
    uint8_t unk_000[0x50];
    float pos[3];                         /* +0x050 */
    uint8_t unk_05c[0x184];
    gxx_model *model;                     /* +0x1E0 */
    uint8_t unk_1e4[0x78];
    char name[0x60];                      /* +0x25C (0x43eba0 matches it case-insensitively) */
    uint8_t collides;                     /* +0x2BC (gmeshobj) */
} gxx_mesh;

typedef struct gxx_sword {                /* GoLocusSword as sub 1 reads it (rlocus.h rlocus) */
#ifdef DE_GAME_YSF
    uint8_t unk_000[0x11c];
    float hit_at[3];
    uint8_t unk_128[0x38];
#else
    uint8_t unk_000[0x114];
    float hit_at[3];                      /* +0x114 its hit sphere's centre */
    uint8_t unk_120[0x40];
#endif
    const void *owner;                    /* +0x160 the actor swinging it */
} gxx_sword;

typedef struct gxx_wake {                 /* 12 bytes: a point of sub 23's path (.data 0x5688e8 [82]) */
    float x, z;                           /* +0x0 */
    uint8_t calm;                         /* +0x8 1: its wakes not shifted by the phase */
    uint8_t cool;                         /* +0x9 updates before it spawns again (24 after each) */
    uint8_t unk_a[2];
} gxx_wake;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gxx_mat) == 0x184 && __builtin_offsetof(gxx_mat, phase) == 0x1c, "gxx_mat");
_Static_assert(__builtin_offsetof(gxx_model, nmat) == 0x54 && __builtin_offsetof(gxx_model, frame) == 0x60 &&
               __builtin_offsetof(gxx_model, mats) == 0x1b4 && __builtin_offsetof(gxx_model, frames) == 0x1bc, "gxx_model");
_Static_assert(__builtin_offsetof(gxx_mesh, model) == 0x1e0 && __builtin_offsetof(gxx_mesh, name) == 0x25c &&
               __builtin_offsetof(gxx_mesh, collides) == 0x2bc, "gxx_mesh");
_Static_assert(__builtin_offsetof(gxx_sword, hit_at) == 0x114 + 8 * GXX_LATER && __builtin_offsetof(gxx_sword, owner) == 0x160, "gxx_sword");
_Static_assert(sizeof(gxx_wake) == 12 && __builtin_offsetof(gxx_wake, cool) == 9, "gxx_wake");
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
    const uint32_t *live;                 /* 0x5b8fa8 [by sub] the live GoXx objects (sub 3 thins its bounce tests by it) */
    void (*cb_trail)(drawrec *r, uint32_t arg);      /* the records' callbacks: 0x4a5410 (rgoxx.c goxx_trail_draw), */
    void (*cb_flare)(drawrec *r, uint32_t arg);      /* 0x4a5960 (goxx_flare_draw), */
    void (*cb_pic)(drawrec *r, uint32_t arg);        /* 0x4a5f50 (rpicture.c pic_draw) */
    const int32_t *busy_a, *busy_b;       /* 0x5a1d38 / 0x5a1d3c (their sum non-zero: busy — sub 22 lets the player go) */
    const int32_t *in_idx;                /* 0x5db224 the current input slot */
    const struct ginput *in_slots;        /* 0x5db228 [2] */
    const float *down;                    /* 0x5677cc (.data: 0, −50, 0) sub 1's ground ray */
    const float *probe_up;                /* 0x5677d8 (.data: 0, 50, 0) sub 1's water probe */
    int32_t *airborne;                    /* 0x5b8fa0 the sub-1 objects not landed (0x4a8250 counts them up) */
    gxx_wake *wakes;                      /* .data 0x5688e8 [82] sub 23's path */
    void (*cb_bill)(drawrec *r, uint32_t arg);          /* the records' callbacks: 0x4a4a00 (rfx.c fx_bill_draw), */
    void (*cb_bill_shadow)(drawrec *r, uint32_t arg);   /* 0x4a4c20 (fx_bill_shadow_draw) */
#ifdef DE_GAME_YSF
    uint32_t *take_guard;                 /* 0x606bac bit 0: the boost's effect point set */
    const int32_t *take_cap;              /* .rdata 0x55ba74 [3] the items at most, by difficulty */
    float *take_at;                       /* 0x606ba0 [3] (0, -1, 0) */
#endif
} gxx_refs;
extern gxx_refs g_gxx;
typedef struct gxx_calls {                /* the unported callees, one per retail call site (rhost: retail call gates) */
    int32_t (*hit_spin)(int32_t players, void *o, const float *at, float r);     /* 0x4b7e58 → 0x46f0a0 (cdecl) */
    int32_t (*hit_attack)(int32_t players, void *o, const float *at, float r);   /* 0x4b7443 → 0x46f0a0 */
    void (*se_enter)(int32_t id, int32_t b);      /* 0x4a1ab7 → 0x4432a0 (gs_play, ported; cdecl: a sound effect) */
    void *(*effect_spring)(int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, void *stats,
                           float d, float e, int32_t f, int32_t g, int32_t h);   /* 0x4a1b67 → 0x429a20 (fx_spawn,
                                                                                  * ported; cdecl, 12 arguments) */
    void (*u44e990)(int32_t k);           /* 0x4a1b84 → 0x44e990 (gplitem.c status_cure; cdecl) */
    uint8_t (*heal)(float v);             /* 0x4a1b92 → 0x46c7a0 (hp_add, ported; cdecl; AL: the player healed) */
    void (*u46c760)(void);                /* 0x4a1ba2 → 0x46c760 (hp_hud, ported) */
    void (*stats_update)(void);           /* 0x4a1bae → 0x42ecf0 (pstats.c ps_update; rhost: its context) */
    void (*se_heal)(int32_t id, int32_t b);       /* 0x4a1bba → 0x4432a0 (gs_play, ported) */
    void *(*effect_heal)(int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, void *stats,
                         float d, float e, int32_t f, int32_t g, int32_t h);     /* 0x4a1c29 → 0x429a20 (fx_spawn, ported) */
    void (*fix_to)(void *fx, const void *m, const float *at, const float *a, const float *b, int32_t k);   /* 0x4a1c88 → 0x4283c0
                                                                                   * (fx_attach, ported; thiscall on the
                                                                                   * effect) */
    /* sub 1 (FUN_004ad530: sub esp, 268h, a cookie, 4 pushes — every site at entry − 0x278) */
    void (*spark_rise)(const float *at, float ang, float speed, int32_t water);   /* 0x4ad88e → 0x4a80b0 (xx_sparkle, ported;
                                                                                   * cdecl; a GoXx) */
    uint8_t (*drop)(uint32_t a, int32_t b, float c, float d, const float *at);   /* 0x4add87 → 0x4aace0 (xx_drip, ported;
                                                                                   * cdecl; AL, unread) */
    void (*spark)(const float *at, float ang, float speed, int32_t water);        /* 0x4ade0d → 0x4a80b0 (xx_sparkle,
                                                                                   * ported) */
    void (*use_item)(int32_t id, int32_t b);                                      /* 0x4ae061 → 0x446590 (gplitem.c item_use; cdecl;
                                           * port: entry − 0x284) */
    void (*stats_emel)(void);             /* 0x4ae0f5 → 0x4c03c0 (cdecl: Steam / Galaxy stats) */
    void *(*effect_take)(int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, void *stats,
                         float d, float e, int32_t f, int32_t g, int32_t h);     /* 0x4ae183 → 0x429a20 (cdecl, 12) */
    void (*stats_take)(void);             /* 0x4ae192 → 0x4c03c0 */
    void (*stats_item)(void);             /* 0x4ae1d2 → 0x4c03c0 */
    /* sub 26 (FUN_004a20d0: sub esp, 14h, 4 pushes — every site at entry − 0x24) */
    void (*mirror_draw)(gxx_mirror *t, gxx_model *m, const float *at, float s, int32_t a, const void *b);   /* 0x4a236a →
                                                                                   * 0x4ba010 (thiscall on t, retn 14h) */
    int32_t (*act_table)(int32_t a, uint32_t color, const float *at, float b, float c, int32_t d);   /* 0x4a241e → 0x431990
                                                                                   * (cdecl; EAX; gshadow.c shadow_decal,
                                                                                   * rhost: its entry context) */
    int32_t (*act_setup)(int32_t a, uint32_t color, const float *at, float b, float c, int32_t d, const float *e);   /* 0x4a2449
                                                                                   * → 0x4307e0 (cdecl; shadow_blob) */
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
void xx_trail_update(gxx *o);             /* FUN_004a9a20 (thiscall: sub 3) */
void xx_flare_update(gxx *o);             /* FUN_004aaf70 (thiscall: sub 5) */
void xx_pic_update(gxx *o);               /* FUN_004ab220 (thiscall: sub 8) */
void xx_climb_update(gxx *o);             /* FUN_004a4100 (thiscall: sub 22) */
void xx_item_update(gxx *o);              /* FUN_004ad530 / YSF_004e3810 (thiscall: sub 1) */
void xx_wakes_update(gxx *o);             /* FUN_004ac700 (thiscall: sub 23) */
void xx_mirror_update(gxx *o);            /* FUN_004a20d0 (thiscall: sub 26) */
/* their leaves */
void ripple_spawn_turned(const float *at, float s, float a, uint16_t alpha);   /* FUN_0043bbc0 (cdecl) */
void ripple_spawn(const float *at, float s, uint16_t alpha);                    /* FUN_0043bcf0 (cdecl) */
uint32_t color_pack_alpha(const float *a);                                      /* FUN_00427500 (cdecl) */
#ifdef DE_GAME_YSF
struct gobj *ymesh_find(const char *name);                                   /* YSF_00425550 (ysf/scene.c) */
#define mesh_find(name) ((gxx_mesh *)ymesh_find(name))
#else
gxx_mesh *mesh_find(const char *name);                                          /* FUN_0043eba0 (cdecl) */
#endif
int32_t mirror_rt_begin(gxx_mirror *t);                                         /* FUN_004b9f70 (thiscall) */
void mirror_rt_end(void);                                                       /* FUN_004b9ff0 */
void rs_rt_restore(void);                                                       /* FUN_004dd840 */
