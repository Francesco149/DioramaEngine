/* ysf/gplayer.h — GoActor as Felghana lays it out: Ys VI's names (gregion.h gplayer) at Felghana's offsets, only what a ported function has
 * read there (the areas after motion add theirs; everything else is unk_). Included by gregion.h in Ys VI's place. */
#pragma once

typedef struct gplayer {
    uint8_t unk_000[0x20];
    float rot[3][4];                      /* +0x020 */
    float pos[3];                         /* +0x050 */
    uint8_t unk_05c[0x44];
    gcoll coll;                           /* +0x0A0 */
    uint32_t ncontact;                    /* +0x0CC */
    gcontact *contacts;                   /* +0x0D0 */
    pstats stats;                         /* +0x0D4 */
    gcoll hit;                            /* +0x110 (Ys VI +0x108) */
    uint8_t unk_13c[0x28];                /* +0x14C the hit's orbit, +0x15C its bit 2 (ghit.h ghit_src) */
    int32_t kind;                         /* +0x164 (13 the player's) */
    uint8_t unk_168[4];                   /* the script id (gactnew.h GACT_SID) */
    uint32_t flags16c;                    /* +0x16C */
    uint32_t flags170;                    /* +0x170 bit 2: enemy_stats leaves it alone */
    uint8_t unk_174[0x1c];
    D3DMATRIX world;                      /* +0x190 */
    rvert28 quad[4];                      /* +0x1D0 */
    uint8_t unk_240[0x150];
    float unk_380;                        /* +0x390 (Ys VI +0x380: the lantern's height) */
    uint8_t unk_394[0x2c];
    float add_to[3], add_from[3];         /* +0x3C0 the added colour's blend (funcid 7; Ys VI +0x3B0) */
    float add_k, add_rate;                /* +0x3D8 */
    uint32_t add_hold;                    /* +0x3E0 */
    float col_to[3], col_from[3];         /* +0x3E4 a second colour's (funcid 1, only here) */
    float col_k, col_rate;                /* +0x3FC */
    uint32_t col_hold;                    /* +0x404 */
    uint8_t pad_408[0x18];
    float heading;                        /* +0x420 */
    float speed;                          /* +0x424 */
    uint8_t unk_428[4];
    float yaw;                            /* +0x42C */
    uint8_t unk_430[0xc];
    float unk_408;                        /* +0x43C (Ys VI +0x408: the height over the ground) */
    uint8_t unk_440[8];
    float vy;                             /* +0x448 */
    uint8_t pad_44c[4];
    float move_v[3];                      /* +0x450 */
    uint8_t unk_45c[0x14];
    float walk_to[2];                     /* +0x470 x, z */
    uint8_t unk_478[4];
    float unk_448, unk_44c;               /* +0x47C (Ys VI +0x448) */
    uint8_t unk_484[0x1c];
    uint8_t on_ground;                    /* +0x4A0 */
    uint8_t wading;                       /* +0x4A1 */
    uint8_t under;                        /* +0x4A2 */
    uint8_t unk_4a3;
    uint8_t unk_46f;                      /* +0x4A4 (Ys VI +0x46F) */
    uint8_t unk_470;                      /* +0x4A5 guarding */
    uint8_t unk_4a6[0x1e];
    uint32_t touch;                       /* +0x4C4 (Ys VI +0x490) */
    uint32_t unk_494;                     /* +0x4C8 (Ys VI +0x494: bit 0 the dust) */
    uint32_t atk_id;                      /* +0x4CC */
    uint8_t unk_4d0[0x30];
    int32_t mot_class;                    /* +0x500 */
    float jump_v;                         /* +0x504 */
    uint8_t unk_508[4];
    float knock_k;                        /* +0x50C */
    uint8_t unk_510[0xc];
    float vy_prev;                        /* +0x51C */
    uint8_t unk_520[0xa6];
    uint8_t unk_58e;                      /* +0x5C6 (Ys VI +0x58E) */
    uint8_t unk_5c7;
    uint32_t unk_590;                     /* +0x5C8 held in the air: the hits so far */
    uint32_t hurt_t;                      /* +0x5CC */
    uint8_t unk_5d0[0x2c];
    float spawn[3];                       /* +0x5FC */
    uint8_t unk_608[0xa4];
    int32_t unk_6ac;                      /* +0x6AC */
    uint8_t unk_6b0[0x20];
    int32_t unk_6d0;                      /* +0x6D0 */
    uint8_t unk_6d4[0xc];
    uint8_t unk_6e0;                      /* +0x6E0 (funcid 50 reads it) */
    uint8_t unk_6e1[0xf];
    int32_t no_hit;                       /* +0x6F0 (Ys VI +0x6B0) */
    uint8_t unk_6f4[0x40];
    int32_t unk_734;                      /* +0x734 */
    uint8_t unk_738[0x10];
    uint32_t unk_748;                     /* +0x748 not 0: a quick save to load (the HUD's key line) */
    uint8_t unk_74c[0xa0];
    uint8_t unk_7ec;                      /* +0x7EC */
    uint8_t unk_7ed[0xc3];
    gchan spr;                            /* +0x8B0 */
} gplayer;

#if UINTPTR_MAX == 0xffffffffu
#define YA(f, o) _Static_assert(__builtin_offsetof(gplayer, f) == (o), "ysf gplayer." #f)
YA(coll, 0xa0); YA(stats, 0xd4); YA(flags16c, 0x16c); YA(hit, 0x110); YA(kind, 0x164); YA(world, 0x190); YA(quad, 0x1d0); YA(unk_380, 0x390); YA(add_to, 0x3c0); YA(add_hold, 0x3e0);
YA(col_to, 0x3e4); YA(col_k, 0x3fc); YA(col_hold, 0x404); YA(heading, 0x420); YA(yaw, 0x42c); YA(vy, 0x448);
YA(move_v, 0x450); YA(on_ground, 0x4a0); YA(under, 0x4a2); YA(atk_id, 0x4cc); YA(jump_v, 0x504); YA(vy_prev, 0x51c); YA(unk_748, 0x748); YA(spr, 0x8b0);
YA(contacts, 0xd0); YA(speed, 0x424); YA(unk_46f, 0x4a4); YA(touch, 0x4c4); YA(mot_class, 0x500); YA(knock_k, 0x50c); YA(unk_590, 0x5c8); YA(no_hit, 0x6f0); YA(unk_734, 0x734);
YA(unk_408, 0x43c); YA(walk_to, 0x470); YA(unk_448, 0x47c); YA(unk_58e, 0x5c6); YA(spawn, 0x5fc); YA(unk_6ac, 0x6ac); YA(unk_6d0, 0x6d0); YA(unk_6e0, 0x6e0); YA(unk_7ec, 0x7ec);
#undef YA
#endif
