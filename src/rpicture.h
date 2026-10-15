/* rpicture.h — the event picture: an image the event script shows on screen (opcode 90 → 0x4979e0 creates
 * a GoXx object, 0x4a3bf0 puts it in state 8 with the texture data\image\<name>.dds, the image's size and
 * the script's position). Its state-8 update 0x4ab220 fades it (alpha) and moves it, and queues the draw
 * 0x4a5f50 as a render task. The draw: one textured quad, its bottom-left corner at the position; on a
 * backbuffer wider than 4:3, the quad fitted to the 4:3 area by the picture's name, and for some "v"
 * pictures pillar-box side panels (the cSprite textures 30..53: Pillar, Tab1..5Pillar, Vis1..2Pillar, as
 * 16:9 or 16:10). Retail layout; tools/rhost runs the port on retail's objects. */
#pragma once
#include <stdint.h>
#include <d3d9.h>

typedef struct rpicture {                 /* the GoXx object (0x260 bytes) in state 8 */
    uint8_t unk_0[0x160];
    float x, y;                           /* +0x160 the bottom-left corner (virtual pixels) */
    char file[0x50];                      /* +0x168 the name as the script gave it */
    IDirect3DTexture9 *tex;               /* +0x1B8 data\image\<name>.dds */
    float alpha;                          /* +0x1BC 0..1 (0x4ab220) */
    uint8_t unk_1c0[0x28];                /* +0x1C0 the fade-out flag, the move, the task's sort key (0x4ab220) */
    uint32_t color[4];                    /* +0x1E8 by vertex (0x4a3bf0: white); [0] also tints the side panels */
    float fade_speed;                     /* +0x1F8 */
    int32_t w, h;                         /* +0x1FC the image's size */
    const char *name;                     /* +0x204 a heap copy of `file` */
    uint8_t unk_208[0x58];
} rpicture;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rpicture, tex) == 0x1b8 && __builtin_offsetof(rpicture, color) == 0x1e8, "rpicture");
_Static_assert(__builtin_offsetof(rpicture, w) == 0x1fc && __builtin_offsetof(rpicture, name) == 0x204, "rpicture");
_Static_assert(sizeof(rpicture) == 0x260, "rpicture");
#endif

void pic_draw(void *unused, const rpicture *p);   /* FUN_004a5f50 (the render task 0x4ab220 queues) */
