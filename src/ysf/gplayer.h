/* ysf/gplayer.h — GoActor as Felghana lays it out: Ys VI's names (gregion.h gplayer) at Felghana's offsets, only what a ported function has
 * read there (the areas after motion add theirs; everything else is unk_). Included by gregion.h in Ys VI's place. */
#pragma once

typedef struct gplayer {
    uint8_t unk_000[0x20];
    float rot[3][4];                      /* +0x020 */
    float pos[3];                         /* +0x050 */
    uint8_t unk_05c[0x34];
    float vel[3];                         /* +0x090 */
    uint8_t unk_09c[4];
    gcoll coll;                           /* +0x0A0 */
    uint32_t ncontact;                    /* +0x0CC */
    gcontact *contacts;                   /* +0x0D0 */
    pstats stats;                         /* +0x0D4 */
    gcoll hit;                            /* +0x110 (Ys VI +0x108) */
    float atk_add;                        /* +0x13C (Ys VI +0x134) */
    uint8_t unk_140[4];
    float unk_13c;                        /* +0x144 (Ys VI +0x13C) */
    uint8_t unk_148[4];
    float orbit_ang, orbit_r, orbit_h;    /* +0x14C (Ys VI +0x144) */
    int32_t hit_left;                     /* +0x158 */
    uint8_t unk_15c[4];                   /* +0x15C its bit 2 (ghit.h ghit_src) */
    int32_t state;                        /* +0x160 the update's (0x42e310's table) */
    int32_t kind;                         /* +0x164 (13 the player's) */
    uint8_t unk_168[4];                   /* the script id (gactnew.h GACT_SID) */
    uint32_t flags16c;                    /* +0x16C */
    uint32_t flags170;                    /* +0x170 bit 2: enemy_stats leaves it alone */
    uint8_t unk_174[0xc];
    float cull_r, shadow_size;            /* +0x180 (Ys VI +0x170) */
    uint32_t d0, d1;                      /* +0x188 the sprite's diffuse and added colour */
    D3DMATRIX world;                      /* +0x190 */
    rvert28 quad[4];                      /* +0x1D0 */
    rvert28 quad2[4];                     /* +0x240 the paired frame's */
    rvert28 shade[4];                     /* +0x2B0 */
    rvert28 shade2[4];                    /* +0x320 */
    float unk_380, unk_384, unk_388;      /* +0x390 (Ys VI +0x380: the lantern's height, eased; the hit's flash) */
    float face_yaw;                       /* +0x39C the yaw its facing was made for */
    float spr_y;                          /* +0x3A0 the hover's bob */
    uint8_t unk_3a4[4];
    float spr_scale;                      /* +0x3A8 */
    float scr[3];                         /* +0x3AC its screen point */
    int32_t aso;                          /* +0x3B8 its .aso */
    uint8_t culled;                       /* +0x3BC out of the view this frame */
    uint8_t no_shade, shadow_list, pulse; /* +0x3BD */
    float add_to[3], add_from[3];         /* +0x3C0 the added colour's blend (funcid 7; Ys VI +0x3B0) */
    float add_k, add_rate;                /* +0x3D8 */
    uint32_t add_hold;                    /* +0x3E0 */
    float col_to[3], col_from[3];         /* +0x3E4 a second colour's (funcid 1, only here) */
    float col_k, col_rate;                /* +0x3FC */
    uint32_t col_hold;                    /* +0x404 */
    uint32_t shadow_rgba, mode;           /* +0x408 */
    float ground_n[3];                    /* +0x410 */
    uint8_t pulse2;                       /* +0x41C up by 4 a tick */
    uint8_t unk_41d[3];
    float heading;                        /* +0x420 */
    float speed;                          /* +0x424 */
    float push_k;                         /* +0x428 */
    float yaw;                            /* +0x42C */
    float ground_y;                       /* +0x430 */
    float unk_434;                        /* +0x434 the height it was placed at (only here) */
    float water_y;                        /* +0x438 (Ys VI +0x404) */
    float unk_408;                        /* +0x43C (Ys VI +0x408: the height over the ground) */
    float radius;                         /* +0x440 */
    float move_x;                         /* +0x444 */
    float vy;                             /* +0x448 */
    float move_z;                         /* +0x44C */
    float move_v[3];                      /* +0x450 */
    float push_v[3];                      /* +0x45C */
    float look_at[2];                     /* +0x468 */
    float walk_to[2];                     /* +0x470 x, z */
    float look_yaw;                       /* +0x478 */
    float unk_448, unk_44c;               /* +0x47C (Ys VI +0x448) */
    float turn_rate;                      /* +0x484 */
    const struct gobj *look_obj;          /* +0x488 */
    float walk3_to[3];                    /* +0x48C */
    float walk3_r2;                       /* +0x498 */
    float unk_49c;                        /* +0x49C (Ys VI +0x468) 1; by kind 1.1, 0.55 */
    uint8_t on_ground;                    /* +0x4A0 */
    uint8_t wading;                       /* +0x4A1 */
    uint8_t under;                        /* +0x4A2 */
    uint8_t unk_4a3;
    uint8_t unk_46f;                      /* +0x4A4 (Ys VI +0x46F) */
    uint8_t unk_470;                      /* +0x4A5 guarding */
    uint8_t look, wet_n, print_wait, print_foot, prints;    /* +0x4A6 */
    uint8_t unk_4ab;
    int32_t unk_478;                      /* +0x4AC */
    uint32_t unk_47c, unk_480, jump_wait; /* +0x4B0 */
    int32_t unk_488;                      /* +0x4BC */
    float walk_t;                         /* +0x4C0 */
    uint32_t touch;                       /* +0x4C4 (Ys VI +0x490) */
    uint32_t unk_494;                     /* +0x4C8 (Ys VI +0x494: bit 0 the dust) */
    uint32_t atk_id;                      /* +0x4CC */
    float safe[3];                        /* +0x4D0 */
    float last_pos[3];                    /* +0x4DC */
    float plat_vel[3];                    /* +0x4E8 */
    uint8_t plat_on;                      /* +0x4F4 plat_vel carries it, until it lands */
    uint8_t unk_4f5[3];
    uint32_t death_t;                     /* +0x4F8 the death's frames */
    uint32_t nudge;                       /* +0x4FC */
    int32_t mot_class;                    /* +0x500 */
    float jump_v;                         /* +0x504 */
    float unk_4d0;                        /* +0x508 (Ys VI +0x4D0) */
    float knock_k;                        /* +0x50C */
    float unk_4d8;                        /* +0x510 the hover's height */
    float bob_t, centre_h;                /* +0x514 */
    float vy_prev;                        /* +0x51C */
    gai_wander wander;                    /* +0x520 */
    uint8_t unk_56c[0x48];
    uint8_t path_i;                       /* +0x5B4 the patrol point it is at */
    uint8_t ground_kind;                  /* +0x5B5 */
    uint8_t land_kind;                    /* +0x5B6 state 0's landing: the ground's kind for its sound */
    int8_t tone[3];                       /* +0x5B7 */
    uint8_t steps, step_wait, step_n;     /* +0x5BA */
    uint8_t unk_584;                      /* +0x5BD (Ys VI +0x584: the footsteps' ground, 0 its own) */
    uint8_t dust_wait, splash_wait, wade_wait, bubble_t, bubble_cyc;   /* +0x5BE */
    uint8_t unk_5c3;
    uint16_t floor_t;                     /* +0x5C4 calls on a damage floor (ground kind 14) */
    uint8_t unk_58e;                      /* +0x5C6 (Ys VI +0x58E) */
    uint8_t rebound;                      /* +0x5C7 */
    uint32_t unk_590;                     /* +0x5C8 held in the air: the hits so far */
    uint32_t hurt_t;                      /* +0x5CC */
    float alpha, alpha_to, alpha_rate;    /* +0x5D0 */
    int32_t follow_t;                     /* +0x5DC */
    uint16_t tint_n;                      /* +0x5E0 */
    uint8_t flash_in;                     /* +0x5E2 0 on the ground but on kind 10 */
    uint8_t unk_5e3;
    uint32_t ticks;                       /* +0x5E4 */
    float unk_5ac;                        /* +0x5E8 the stick's magnitude */
    uint32_t ai_req, ai_flags;            /* +0x5EC */
    uint8_t moving;                       /* +0x5F4 */
    uint8_t unk_5b9[3];
    int32_t unk_5bc;                      /* +0x5F8 */
    float spawn[3];                       /* +0x5FC */
    float spawn_yaw;                      /* +0x608 */
    uint8_t unk_60c[0x50];
    char talk[0x50];                      /* +0x65C its talk script's name */
    union {                               /* +0x6AC the player's, or an enemy's AI state (gregion.h gai) */
    struct {
    union { int32_t unk_6ac; uint32_t combo; };   /* +0x6AC the attack chain's next hit */
    uint8_t atk_req, unk_675, atk_rearm;  /* +0x6B0 */
    uint8_t unk_677;                      /* +0x6B3 a landing's effect pending (Ys VI +0x677) */
    uint8_t unk_6b4[4];
    int32_t unk_6b8;                      /* +0x6B8 0 at a bracelet's pick, as +0x6C4 */
    uint8_t unk_6bc[8];
    float unk_6c4;
    int32_t dash, dash_st;                /* +0x6C8 */
    union { int32_t unk_6d0; float dash_yaw; };   /* +0x6D0 */
    uint32_t dash_t;                      /* +0x6D4 */
    uint8_t unk_6d8[4];
    uint32_t run_st;                      /* +0x6DC the double tap to run (only here): 0 .. 4 */
    union { uint8_t unk_6e0; float run_ang; };    /* +0x6E0 (funcid 50 reads it) */
    uint32_t run_t;                       /* +0x6E4 */
    float lunge;                          /* +0x6E8 */
    uint32_t lunge_t;                     /* +0x6EC */
    int32_t no_hit;                       /* +0x6F0 (Ys VI +0x6B0) */
    int32_t sw_dir;                       /* +0x6F4 */
    void *aura[4], *aura2[4];             /* +0x6F8 the statuses' effects, +0x708 the boosts' (only here) */
    uint32_t regen_t, sw_wait;            /* +0x718 */
    uint8_t unk_720[4];
    int32_t unk_724;                      /* +0x724 */
    int32_t unk_728;                      /* +0x728 non-zero: no dash or air attack */
    int32_t mp_cost;                      /* +0x72C the bracelet's */
    uint8_t unk_730[4];
    int32_t unk_734;                      /* +0x734 */
    int32_t unk_738;                      /* +0x738 */
    uint32_t unk_73c;                     /* +0x73C up by 1 a call */
    int32_t mp_cost2;                     /* +0x740 */
    int32_t unk_744;                      /* +0x744 the queued attack is the bracelet's */
    uint32_t unk_748;                     /* +0x748 not 0: a quick save to load (the HUD's key line) */
    uint8_t unk_74c[0xa0];
    uint8_t unk_7ec;                      /* +0x7EC */
    uint8_t unk_7ed[0x4b];
    };
    gai ai;                               /* +0x6AC */
    };
    uint8_t unk_838[0x78];
    gchan spr;                            /* +0x8B0 */
} gplayer;

#if UINTPTR_MAX == 0xffffffffu
#define YA(f, o) _Static_assert(__builtin_offsetof(gplayer, f) == (o), "ysf gplayer." #f)
YA(coll, 0xa0); YA(stats, 0xd4); YA(flags16c, 0x16c); YA(hit, 0x110); YA(kind, 0x164); YA(world, 0x190); YA(quad, 0x1d0); YA(unk_380, 0x390); YA(add_to, 0x3c0); YA(add_hold, 0x3e0);
YA(col_to, 0x3e4); YA(col_k, 0x3fc); YA(col_hold, 0x404); YA(heading, 0x420); YA(yaw, 0x42c); YA(vy, 0x448);
YA(move_v, 0x450); YA(on_ground, 0x4a0); YA(under, 0x4a2); YA(atk_id, 0x4cc); YA(jump_v, 0x504); YA(vy_prev, 0x51c); YA(unk_748, 0x748); YA(spr, 0x8b0);
YA(contacts, 0xd0); YA(speed, 0x424); YA(unk_46f, 0x4a4); YA(touch, 0x4c4); YA(mot_class, 0x500); YA(knock_k, 0x50c); YA(unk_590, 0x5c8); YA(no_hit, 0x6f0); YA(unk_734, 0x734);
YA(unk_408, 0x43c); YA(walk_to, 0x470); YA(unk_448, 0x47c); YA(unk_58e, 0x5c6); YA(spawn, 0x5fc); YA(unk_6ac, 0x6ac); YA(unk_6d0, 0x6d0); YA(unk_6e0, 0x6e0); YA(unk_7ec, 0x7ec);
YA(culled, 0x3bc); YA(vel, 0x90); YA(orbit_ang, 0x14c); YA(hit_left, 0x158); YA(d0, 0x188); YA(shade, 0x2b0); YA(unk_388, 0x398); YA(scr, 0x3ac); YA(push_k, 0x428);
YA(ground_y, 0x430); YA(water_y, 0x438); YA(radius, 0x440); YA(move_z, 0x44c); YA(push_v, 0x45c); YA(death_t, 0x4f8); YA(unk_4d8, 0x510); YA(wander, 0x520); YA(unk_584, 0x5bd); YA(land_kind, 0x5b6); YA(plat_on, 0x4f4); 
YA(alpha, 0x5d0); YA(unk_5ac, 0x5e8); YA(moving, 0x5f4); YA(unk_5bc, 0x5f8); YA(spawn_yaw, 0x608); YA(unk_677, 0x6b3); YA(unk_724, 0x724); YA(unk_738, 0x738); YA(ai, 0x6ac);
YA(ai.unk_690, 0x6cc); YA(ai.stun, 0x6e0); YA(ai.phase, 0x6e4); YA(ai.vec, 0x6f0); YA(ai.unk_6bc, 0x6fc); YA(ai.dir, 0x704); YA(ai.ground, 0x710); YA(ai.crumb, 0x714); YA(ai.ncrumb, 0x744);
YA(ai.cap, 0x748); YA(ai.home, 0x74c); YA(ai.mv, 0x7a4); YA(ai.hv, 0x7c4); YA(ai.parent, 0x7e4); YA(ai.unk_79c, 0x7fc); YA(ai.unk_7b4, 0x814); YA(ai.target, 0x818); YA(ai.at2, 0x820);
_Static_assert(sizeof(gai) == 0x18c, "ysf gai");
YA(state, 0x160); YA(atk_add, 0x13c); YA(unk_13c, 0x144); YA(cull_r, 0x180); YA(spr_scale, 0x3a8); YA(aso, 0x3b8); YA(pulse, 0x3bf); YA(shadow_rgba, 0x408); YA(pulse2, 0x41c);
YA(turn_rate, 0x484); YA(unk_49c, 0x49c); YA(prints, 0x4aa); YA(unk_478, 0x4ac); YA(unk_480, 0x4b4); YA(safe, 0x4d0); YA(last_pos, 0x4dc); YA(plat_vel, 0x4e8); YA(nudge, 0x4fc);
YA(unk_4d0, 0x508); YA(centre_h, 0x518); YA(ground_kind, 0x5b5); YA(steps, 0x5ba); YA(dust_wait, 0x5be); YA(rebound, 0x5c7); YA(tint_n, 0x5e0); YA(ticks, 0x5e4);
YA(quad2, 0x240); YA(shade2, 0x320); YA(face_yaw, 0x39c); YA(spr_y, 0x3a0); YA(look_obj, 0x488); YA(walk3_r2, 0x498); YA(unk_488, 0x4bc); YA(floor_t, 0x5c4); YA(talk, 0x65c); YA(atk_req, 0x6b0); YA(unk_6b8, 0x6b8); YA(unk_6c4, 0x6c4);
YA(dash_yaw, 0x6d0); YA(run_st, 0x6dc); YA(lunge, 0x6e8); YA(aura, 0x6f8); YA(aura2, 0x708); YA(regen_t, 0x718); YA(unk_728, 0x728); YA(unk_744, 0x744);
#undef YA
#endif
