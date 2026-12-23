/* rgoxx.h — draw callbacks of two GoXx states (event-script objects; GoXx::vf8 0x4ae610 dispatches the state's
 * update, the update queues the draw as a type-0 record on layer 11): state 3's trail (update 0x4a9a20: a falling,
 * bouncing object leaving a ribbon, the draw 0x4a5410) and state 5's lens flare (update 0x4aaf70: a world point
 * projected to the screen, 19 sprites along the line through the screen centre, the draw 0x4a5960). Plus the
 * vector helpers they use: retail's table square root (inlined at 135 sites), Vec3Length and Vec3Normalize.
 * Retail layouts; tools/rhost runs the port on retail's objects. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "drawlist.h"
#ifdef DE_GAME_YSF
#define IMGTEX_FLARE 38                   /* .data 0x593b30 */
#else
#define IMGTEX_FLARE 37                   /* .data 0x5780f4 (g_imgtex[37]): the flare sprites' sheet */
#endif

typedef struct goxx_trail {               /* the GoXx object (0x260 bytes) in state 3 */
    uint8_t unk_000[0x50];
    float pos[3];                         /* +0x50 (the record's depth key: its distance to the eye) */
    uint8_t unk_05c[0x104];
    IDirect3DBaseTexture9 *tex;           /* +0x160 also the record's batch key */
    uint32_t mode;                        /* +0x164 render mode */
    uint8_t unk_168[0xc];                 /* +0x16c frames to skip the bounce test, +0x170 (byte) a start delay:
                                             neither update nor draw (0x4a9a20) */
    float t;                              /* +0x174 age (advanced by the frame step) */
    float end;                            /* +0x178 age at which it dies; the last 20 fade */
    float width;                          /* +0x17c the ribbon's half width */
    uint8_t unk_180[4];
    float hist[11][3];                    /* +0x184 [0] the position at the last bounce test, [1..10] the position
                                             history, newest first (0x4a9a20 shifts it by one entry a frame) */
    uint8_t unk_208[0x58];
} goxx_trail;

typedef struct goxx_flare {               /* the GoXx object (0x260 bytes) in state 5 */
    uint8_t unk_000[0x50];
    float pos[3];                         /* +0x50 the light's world position */
    uint8_t unk_05c[0x104];
    void *follow;                         /* +0x160 an object whose +0x50 position it copies to +0x164 (0x4aaf70) */
    float follow_pos[3];                  /* +0x164 */
    uint32_t frame;                       /* +0x170 */
    uint32_t frames;                      /* +0x174 lifetime */
    float peak;                           /* +0x178 the intensity's cap: rising over the first 20 frames (to 1), down
                                             0.05 a frame over the last 20 */
    float intensity;                      /* +0x17c 0.075 a step towards peak while on screen and not occluded, else
                                             towards 0 */
    uint8_t onscreen;                     /* +0x180 written by the draw: the projected point inside the backbuffer */
    uint8_t occluded;                     /* +0x181 the eye → follow_pos ray hits geometry (every 4th frame) */
    uint8_t test_occlusion;               /* +0x182 */
    uint8_t unk_183[0xdd];
} goxx_flare;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(goxx_trail, tex) == 0x160 && __builtin_offsetof(goxx_trail, mode) == 0x164, "goxx_trail");
_Static_assert(__builtin_offsetof(goxx_trail, t) == 0x174 && __builtin_offsetof(goxx_trail, end) == 0x178, "goxx_trail");
_Static_assert(__builtin_offsetof(goxx_trail, width) == 0x17c && __builtin_offsetof(goxx_trail, hist) == 0x184, "goxx_trail");
_Static_assert(sizeof(goxx_trail) == 0x260, "goxx_trail");
_Static_assert(__builtin_offsetof(goxx_flare, pos) == 0x50 && __builtin_offsetof(goxx_flare, follow_pos) == 0x164, "goxx_flare");
_Static_assert(__builtin_offsetof(goxx_flare, intensity) == 0x17c && __builtin_offsetof(goxx_flare, onscreen) == 0x180, "goxx_flare");
_Static_assert(__builtin_offsetof(goxx_flare, test_occlusion) == 0x182 && sizeof(goxx_flare) == 0x260, "goxx_flare");
#endif

/* retail's table square root (inlined; the instance in FUN_00403940 at 0x403960..0x403998): a piecewise-linear
 * fit on the float's bits — not IEEE sqrt (sqrt(0) is a denormal, 0x003504f6) */
float sqrt_tab(float s);
extern const uint32_t g_sqrt_tab[1280];  /* retail .rdata 0x535f68 (transcribed, checked = retail at rhost startup) */

typedef struct flare_sprite {             /* .rdata 0x534ad8 [19], 16 bytes */
    float v;                              /* +0 the sheet row (v .. v + 0.125; u 0 .. 1) */
    uint32_t color;                       /* +4 its alpha scaled by the intensity */
    float t;                              /* +8 the position along the line: 0 the light, 1.25 the screen centre (at
                                             scale 1) */
    float size;                           /* +0xc half extent, pixels */
} flare_sprite;
extern const flare_sprite goxx_flare_tab[19];
float vec3_length(const float *v);                     /* FUN_00403940 */
float vec3_normalize(float *dst, const float *src);    /* FUN_004039a0: returns the length (0 when it is 0) */

void goxx_trail_draw(drawrec *r, goxx_trail *o);       /* FUN_004a5410 */
void goxx_flare_draw(drawrec *r, goxx_flare *o);       /* FUN_004a5960 */
