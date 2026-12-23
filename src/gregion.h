/* gregion.h — the regions (RTTI RegionBase and its classes): the camera regions (RegionCamera, the manager 0x579708,
 * updated every frame by 0x43a240: the region the camera's subject stands in, its look-at and eye from the subject, the
 * blend between regions, then the view), the fog zones (RegionFog, 0x5797b8, blended by 0x43b520) and the entries
 * (RegionEntry, 0x57980c). Each manager holds one class; its virtual slot 0 resets an object. Retail layout behind
 * pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "pstats.h"
#include "rani.h"
#include "rstate.h"

typedef struct gcoll {                    /* 0x2C bytes: a collision volume, chained (every GoBase's at +0xA0, gobj.flags its
                                           * first dword; GoXx's hit volume at +0x108; 0x46c450 tests two chains) */
    uint32_t flags;                       /* +0x00 bit 7 live; bit 0 (GoActor) the player's side (0x44c4b0) */
    uint32_t mask;                        /* +0x04 the bits of the other's flags it collides with */
    float r;                              /* +0x08 the radius */
    float at[3];                          /* +0x0C the centre (GoActor: pos raised by centre_h, the motion step's) */
    float h;                              /* +0x18 a cylinder's half-height */
    int32_t cyl;                          /* +0x1C non-zero: a vertical cylinder (r; ±h about the centre), else a sphere */
    uint32_t id, tag;                     /* +0x20 a contact list's key and value (0x46ca80) */
    struct gcoll *next;                   /* +0x28 */
} gcoll;

typedef struct gcontact {                 /* a contact list's slot (0x46ca80) */
    uint32_t id;
    uint32_t tag;                         /* 0: free */
} gcontact;

typedef struct gmot_head {                /* a motion table's header */
    uint8_t unk_0[8];
    int32_t n;                            /* +0x08 its entries */
    int32_t ani;                          /* +0x0C the archive its motions play from (0x402930 → gchan.ani) */
} gmot_head;
typedef struct gmot_ent {                 /* a motion table's entry (20 bytes): a motion and its AniScript (gmotion.c) */
    int32_t id;                           /* +0x00 the motion's id (0x402160 finds it) */
    uint32_t prio;                        /* +0x04 its priority (0x403b10: unsigned; 0x448ca0's value) */
    uint32_t ofs;                         /* +0x08 its script: the byte offset into gmot_tab.code, */
    uint32_t len;                         /* +0x0C … its length in dwords (the step ends the motion at it, unsigned) */
    int32_t unk_10;                       /* +0x10 */
} gmot_ent;
typedef struct gmot_tab {                 /* a channel's motion table */
    uint8_t unk_0[4];
    const gmot_head *head;                /* +0x04 */
    union {
        const int32_t *ent;               /* +0x08 head->n 20-byte entries: [0] an id, [1] its value (0x403b10: its priority,
                                           * unsigned) */
        const gmot_ent *ents;             /* … as records */
    };
    const uint8_t *code;                  /* +0x0C the scripts (gmot_ent.ofs into it) */
} gmot_tab;

typedef struct gchan {                    /* ChannelSubObj (0x108 bytes): an actor's sprite-animation channel and motion state
                                           * (GoActor +0x870; also 0x4a3980's): its archive's frame by entry, facing and frame,
                                           * decoded into its own textures (gactdraw.c: 0x4023c0, 0x4024a0, 0x4025b0, 0x403a70);
                                           * its motions (0x403b10 sets one, 0x405d30 starts it, 0x404790 steps it) */
    const gmot_tab *tab;                  /* +0x00 the motion table (0x448ca0) */
    anitex tex[2];                        /* +0x04 the frame's texture; [1] the paired frame's (frame flags bit 0; tex NULL: none) */
    uint8_t unk_5c[4];
    int32_t ani;                          /* +0x60 the archive (ani_get) */
    int32_t cur_ani, cur_ent;             /* +0x64 what the textures hold: the archive, entry, */
    uint32_t cur_dir, cur_frame;          /* +0x6C facing (dir + dir_ofs) and frame */
    uint8_t dirty;                        /* +0x74 the next 0x4024a0 uploads (and clears it) */
    uint8_t paired;                       /* +0x75 tex[1] holds the paired frame */
    uint8_t unk_76[2];
    int32_t id;                           /* +0x78 the current motion's id (5: a level-up doesn't heal; 9: the push-apart doesn't
                                           * move it) */
    int32_t unk_7c;                       /* +0x7C the moving mode's motion (0x44d380: .rdata 0x5310cc by the mode, airborne
                                           * included); a script's end chains to it (id 3: to unk_80) */
    int32_t unk_80;                       /* +0x80 … by the moving mode alone */
    int32_t prev_id;                      /* +0x84 the motion before (0x402930; script funcid 0x1E tests it) */
    union {
        int32_t step[3];                  /* +0x88 the motion's progress (0x402930 clears it): */
        struct {
            uint32_t pc;                  /* +0x88 the script's next dword (0: the step clears +0xA0..+0xDF first) */
            int32_t wait;                 /* +0x8C frames the script waits (funcid 2) */
            int32_t reg;                  /* +0x90 the script's register (the conditional jumps test it, signed) */
        };
    };
    int32_t ent;                          /* +0x94 the entry (script funcid 4) */
    uint32_t dir;                         /* +0x98 the facing (0x403a70 sets it from an angle) */
    uint32_t frame;                       /* +0x9C (script funcid 4) */
    /* +0xA0..+0xDF the script's state, cleared at its start (0x402240; the step at pc 0; the chain to the next motion) */
    int32_t mark;                         /* +0xA0 the last mark passed (funcid 5; 0x405d30 runs the script up to one) */
    union {
        int32_t unk_a4;                   /* +0xA4 */
        int32_t stop;                     /* +0xA4 the mark the step halts at (rewound onto it; −1 none) */
    };
    uint32_t dir_ofs;                     /* +0xA8 added to dir for the upload (not for the quad; funcid 0x15) */
    float bias;                           /* +0xAC added to the frame's +0x08 (0x4023c0; funcid 0x14) */
    float speed;                          /* +0xB0 the motion's speed (0x44d380: × the actor's walk speed; non-zero: it moves;
                                           * funcid 0x11) */
    uint8_t unk_b4;                       /* +0xB4 (funcid 0x0D, with can_jump; the player's state 0x450ad0: 0 stops walk_t) */
    uint8_t can_jump;                     /* +0xB5 the jump / fall logic on (0x44d380; GoXx sub 22 clears it on a climb;
                                           * funcid 0x0D, 0x10) */
    uint8_t unk_b6;                       /* +0xB6 (funcid 0x0E; read by the player's state 0x450ad0) */
    uint8_t unk_b7;                       /* +0xB7 (funcid 0x12; 0x450ad0) */
    uint8_t unk_b8;                       /* +0xB8 (funcid 0x0C; 0x450ad0) */
    uint8_t unk_b9;                       /* +0xB9 (funcid 0x0B; 0x450ad0) */
    uint8_t unk_ba;                       /* +0xBA airborne by the script (funcid 8's take-off, 0x4033e0, sets it) */
    uint8_t nohit;                        /* +0xBB the motion's no-hit flag (0x46ee90: not hit while set; funcid 0x13) */
    uint8_t unk_bc;                       /* +0xBC (funcid 0x0F) */
    uint8_t unk_bd[3];
    int32_t var[8];                       /* +0xC0 the script's locals (funcid 0x1F..0x22; the flags from 0x180 on: 0x402220) */
    union {
        uint8_t unk_e0[0x18];
        struct {
            int32_t cue;                  /* +0xE0 the script's local 8 (funcid 0x20 past var[]): a motion's cue — 0x45ee60
                                           * spawns its effect on the ground and clears it */
            uint8_t unk_e4[0x14];
        };
    };
    int32_t unk_f8;                       /* +0xF8 (state 0 clears it on landing) */
    uint8_t unk_fc[4];
    int32_t ent_ovr;                      /* +0x100 −1: none; else the entry shown … (and the script doesn't run) */
    uint32_t frame_ovr;                   /* +0x104 … with this frame */
} gchan;

typedef struct gai_move {                 /* an enemy's walk parameters (8 dwords: its record's +0x90, 0x453b00) */
    float turn;                           /* +0x744 a turn rate (0x4675c0's idle: the heading + turn × 0.1 a call) */
    float base;                           /* +0x748 the speed */
    float walk, run;                      /* +0x74C its factor by gai.move (1, 2) */
    float adj;                            /* +0x754 added to the factor (subtracted above cap), itself adapting: */
    uint8_t unk_758[4];
    float adj_up, adj_down;               /* +0x75C … up while the factor stays below cap, down while above */
} gai_move;

typedef struct gai_hover {                /* an enemy's hover parameters (8 dwords: its record's +0xB0, 0x453b30) */
    float off;                            /* +0x764 the height kept above the ground */
    float rise, fall;                     /* +0x768 the steps toward it */
    float amp;                            /* +0x770 the bob's amplitude, */
    float rate, phase;                    /* +0x774 its phase's step, its phase (degrees) */
    uint8_t unk_77c[8];
} gai_hover;

typedef struct gai {                      /* GoActor +0x670 (0x160 bytes): an enemy's AI state (0x4540b0 clears it; the player
                                           * uses the same bytes otherwise: gplayer's no_hit, sw_dir, aura) */
    int32_t state;                        /* +0x670 1 (0x453700, 0x4540b0), 2 (0x453730) */
    int32_t prev_state;                   /* +0x674 state at the last pre-step (0x454f10: a change re-checks the spawn point) */
    int32_t move;                         /* +0x678 the walk: 0 none, 1 walks, 2 runs (0x454830) */
    uint32_t tick;                        /* +0x67C (0x454700 probes the ground when its low 4 bits are 0) */
    int32_t unk_680;                      /* +0x680 */
    int32_t wait;                         /* +0x684 frames the turn waits (0x453770 counts it down); non-zero: walks, not runs */
    int32_t aim;                          /* +0x688 how 0x453d40 picks dir (0x454f10 passes it; the sub's end zeroes it) */
    int32_t idle;                         /* +0x68C 0x455c10: 0 wanders, 1 stands, 2 stands (wait 1) */
    int32_t unk_690;                      /* +0x690 */
    int32_t unk_694;                      /* +0x694 */
    uint8_t unk_698[4];
    int32_t unk_69c;                      /* +0x69C a kind's timer: down by one a pre-step while unk_690 is −1 (0x454f10; not from
                                           * 0 or −1) */
    int32_t unk_6a0;                      /* +0x6A0 (0x455c10 passes it to 0x4537e0, which ignores it) */
    uint8_t stun;                         /* +0x6A4 state 3's hold (0x45e990 sets it with state 3, unk_694 150): the template
                                           * keeps motion 307 while set; unk_694 out: cleared, motion 306, state 2 (0x455103) */
    uint8_t unk_6a5[3];
    int32_t phase;                        /* +0x6A8 a state's phase (state 4: 0 mounts the parent, 1 rides it; the rider drops when
                                           * the parent's phase is 1) */
#ifdef DE_GAME_YSF
    int32_t phase_was;                    /* +0x6E8 state 36: its last call's phase (the actor's offsets: ysf/gplayer.h) */
#endif
    uint8_t unk_6ac[4];
    float vec[3];                         /* +0x6B0 a direction (0x453d40 2, 3) */
    float unk_6bc;                        /* +0x6BC below 0.75: no walk (0x454830 with a) */
    float spawn_d;                        /* +0x6C0 |pos − spawn| (0x454f10) */
    float dir[3];                         /* +0x6C4 the direction picked (0x453d40) */
    float ground;                         /* +0x6D0 the target's ground height while it stood on it (0x4537e0) */
    float crumb[4][3];                    /* +0x6D4 the chase's breadcrumbs (0x454310): [0] the next walked to (0x453d40 0), [n] the
                                           * target's place while seen from crumb n − 1 */
    uint32_t ncrumb;                      /* +0x704 their count (0x453d40 0 aims at crumb[0] while non-zero) */
    float cap;                            /* +0x708 the walk factor's target (0: none) */
    float home[3];                        /* +0x70C the wander's centre (0x4540b0: the spawn point) */
    int32_t timer;                        /* +0x718 a kind's countdown (0x45f270: 60 when hit; spr.unk_bc set while it runs) */
    int32_t timer2;                       /* +0x71C a kind's second countdown (0x45d3d0: its first ring at 40) or counter
                                           * (0x462250: its trail every other call) */
    int32_t timer3;                       /* +0x720 a third (0x45d3d0: its second ring at 40) */
    union {
        int32_t cnt3;                     /* +0x724 the heads' (0x45beb0, 0x45c560, 0x45cc60) calls in state 3: the effect at 1,
                                           * back to state 2 past 600 */
        uint32_t alpha_n;                 /* +0x724 0x462250's fade-in: up by 3 to 255, d0's alpha */
    };
    float turn0;                          /* +0x728 mv.turn at init (0x4663c0's state 0) */
    float def0;                           /* +0x72C stats.def at init (0x4663c0's state 0) */
    float unk_730;                        /* +0x730 (0x462250 zeroes it) */
    float unk_734;                        /* +0x734 (a fourth spare field) */
    float vel[3];                         /* +0x738 a thrown one's velocity (0x41fdc0's aim: 0x462250's own, 0x465eb0's
                                           * child's) */
#ifdef DE_GAME_YSF
    uint8_t unk_784y[0x14];
    float floor[3];                       /* +0x798 the place of its last call (a step into a map exit goes back to it: ysf/enemy.c keep_out) */
#endif
    gai_move mv;                          /* +0x744 */
    gai_hover hv;                         /* +0x764 */
    union {
        int32_t unk_784;                  /* +0x784 (kept by 0x4540b0) */
        struct gplayer *parent;           /* +0x784 the actor it belongs to (0x453fe0 counts the live ones naming an actor;
                                           * state 4 rides it: 0x457400, 0x461d80, 0x466890) */
    };
    struct gplayer *child;                /* +0x788 the actor it spawned (0x465eb0: kind 38, then thrown) */
    uint8_t fx_on;                        /* +0x78C an effect rides its matrix (0x45e990, 0x460260, 0x464c50 …): its death
                                           * (0x45576a) ends it (0x4286d0 on its rot) */
    uint8_t unk_78d[3];
    int32_t gold;                         /* +0x790 the gold its death pays (0x454a00 → 0x46c880: pstate.stats.gold) */
    int32_t emel;                         /* +0x794 the Emel (→ 0x46c840: pstate.emel) */
    int32_t dead_t;                       /* +0x798 1200 at the death (0x4556d0), down by one a frame once faded (no parent, no
                                           * unk_79c); nothing reads it */
    uint8_t unk_79c;                      /* +0x79C (kept by 0x4540b0) */
    uint8_t unk_79d[3];
    int32_t stance;                       /* +0x7A0 6: 0x45aca0's boss in its guard (motion 6, from the hit roll); 0 out of it */
    int32_t hits;                         /* +0x7A4 hits taken toward the guard roll (random % 100 < 6 × hits) */
    int32_t hits6;                        /* +0x7A8 touches (bit 2) in motion 6 toward breaking the guard (< 4 × it) */
    int32_t frames;                       /* +0x7AC up by one a frame (0x454f10); zeroed as an action starts */
    float bar_hp;                         /* +0x7B0 the HP last shown on the boss bar (HUD objs[2]: 0x45f270) */
    int32_t unk_7b4;                      /* +0x7B4 non-zero: 0x453730 changes nothing */
    struct gplayer *target;               /* +0x7B8 the actor whose ground it hovers over (NULL: the player); kind 0x52's: the
                                           * first live kind 0x53 */
#ifdef DE_GAME_YSF
    uint8_t unk_81c[4];
#endif
    float at2[3];                         /* +0x7BC a point (0x453d40 4) */
    uint32_t clock;                       /* +0x7C8 up by one each pre-step (0x454f10; never reset there — 0x458ab0 reads it) */
    float def_keep;                       /* +0x7CC stats.def at init (the heads 0x45beb0 …: DEF each call, 999 unless the worn
                                           * sword is theirs) */
#ifdef DE_GAME_YSF
    uint8_t unk_834[4];
#endif
} gai;

typedef struct gai_wander {               /* GoActor +0x4E8: the wander about home (0x4554b0) */
    int32_t stand;                        /* +0x4E8 1: stands still */
    int32_t walking;                      /* +0x4EC flipped as the timer runs out: 1 walks to a new point, 0 pauses */
    int32_t timer;                        /* +0x4F0 frames left (90..329) */
    uint8_t unk_4f4[4];
    float to[3];                          /* +0x4F8 the point: home + a random x, z in box */
    float box[6];                         /* +0x504 min x, y, z, max x, y, z (x, z all 0: ±3) */
    float box2[6];                        /* +0x51C (0x4540b0: x, z ±3) */
} gai_wander;

#ifdef DE_GAME_YSF
#include "ysf/gplayer.h"
#else
typedef struct gplayer {                  /* GoActor (0x980 bytes, its pool's slot): the player 0x578a80 [3], the camera's
                                           * subject 0x578a7c, the enemies and NPCs */
    uint8_t unk_000[0x14];
    int32_t id;                           /* +0x014 (the HUD object's owner) */
    uint8_t unk_018[8];
    float rot[3][4];                      /* +0x020 the object matrix's first three rows (0x44ec80: a yaw rotation); its fourth
                                           * row is pos */
    float pos[3];                         /* +0x050 */
    uint8_t unk_05c[0x34];
    float vel[3];                         /* +0x090 per frame: x, the vertical (vy through the fall's curve), z */
    uint8_t unk_09c[4];
    gcoll coll;                           /* +0x0A0 its collision volume (0x44c4b0 pushes it apart from the others) */
    uint32_t ncontact;                    /* +0x0CC the contact list's slots (0x46ca80) */
    gcontact *contacts;                   /* +0x0D0 */
    pstats stats;                         /* +0x0D4 the player's: a copy of pstate's (0x42ecf0); byte +0x105 the tint */
    gcoll hit;                            /* +0x108 its attack's hit volume (ghit.h ghit_src) */
    float atk_add;                        /* +0x134 added to the attack (0x46ce00; the player's attack 0x4501a0 zeroes it) */
    uint8_t unk_138[4];
    float unk_13c;                        /* +0x13C the knock-back's factor (0x46db80; 0x4501a0: 1) */
    uint8_t unk_140;
    uint8_t element;                      /* +0x141 the attack's element (0x46ce00; 0x4501a0: the worn sword) */
    uint8_t unk_142[2];
    float orbit_ang, orbit_r, orbit_h;    /* +0x144 its attack's hit volume about a point (0x46f0a0; 0x44c3c0 sets 0, 0.75, 0; the AI's
                                           * attack 0x453a50 its own) */
    int32_t hit_left;                     /* +0x150 its attack's hit tests left (0x46f0a0; 0x44c3c0; the AI's resets zero it) */
    uint8_t unk_154[0x10];
    int32_t kind;                         /* +0x164 (GoActor's record; 13 the player's) */
    uint8_t unk_168[4];
    uint32_t flags16c;                    /* +0x16C bit 0 no shadow, 1 the blob alone, 2 the shadow fades, 5 (exits), 9 never
                                           * the blob, 12 the plain move, 17 the edge guard, 24 (the view-cone test) */
    float cull_r;                         /* +0x170 the sprite's frustum sphere's radius */
    float shadow_size;                    /* +0x174 (0x426b50) */
    uint32_t d0, d1;                      /* +0x178 the sprite's diffuse (its top byte the alpha) and added colour */
    D3DMATRIX world;                      /* +0x180 the sprite's: the view's yaw rotation at its point */
    rvert28 quad[4];                      /* +0x1C0 the sprite (tex[0]) */
    rvert28 quad2[4];                     /* +0x230 the paired frame (tex[1]) */
    rvert28 shade[4];                     /* +0x2A0 the sprite's copy at half colour (layer 6) */
    rvert28 shade2[4];                    /* +0x310 that copy's, for the paired frame */
    float unk_380;                        /* +0x380 (+ unk_408: the camera's height on it) eased toward unk_384 */
    float unk_384;                        /* +0x384 the ground + unk_408 (set on the ground) */
    float unk_388;                        /* +0x388 down by 0.075 a frame to 0; non-zero: the added colour 0x6b3713 */
    float face_yaw;                       /* +0x38C the yaw the channel's facing was last set from */
    float spr_y;                          /* +0x390 the sprite's height above its base (pos y − unk_408) */
    uint8_t unk_394[4];
    float spr_scale;                      /* +0x398 */
    float scr[3];                         /* +0x39C its screen point (virtual 640×480; z) under the gauge, 0x452b00 reads it */
    uint8_t unk_3a8[4];
    uint8_t culled;                       /* +0x3AC the sprite's sphere was outside the frustum (the template then idles it out
                                           * of the view cone) */
    uint8_t no_shade;                     /* +0x3AD the sprite on layer 9 without the half-colour copies */
    uint8_t shadow_list;                  /* +0x3AE the shadow's scene triangle list (0x426b50) */
    uint8_t pulse;                        /* +0x3AF the tint's phase (g_cos256 index + 64) */
    float add_to[3], add_from[3];         /* +0x3B0 the added colour's blend: from → to … */
    float add_k;                          /* +0x3C8 … by min(k, 1); k up by add_rate × the step to 1 (the motion step) */
    float add_rate;                       /* +0x3CC non-zero: blending */
    uint32_t add_hold;                    /* +0x3D0 whole sub-steps held at 1 before the blend ends */
    uint32_t shadow_rgba;                 /* +0x3D4 (its alpha × the sprite's) */
    uint32_t mode;                        /* +0x3D8 the quads' render mode (| 0x200, | 0x80 the paired frame) */
    float ground_n[3];                    /* +0x3DC the ground triangle's normal (the shadow's, 0x426b50) */
    uint8_t unk_3e8[8];
    float heading;                        /* +0x3F0 an exit walks 100 along it */
    float speed;                          /* +0x3F4 the AI's walk: its speed (0x454830; 0x44e320: unk_44c × a factor) */
    float push_k;                         /* +0x3F8 the push-apart's strength (0x44c4b0: × 0.7 off an actor, × 1.05 off the
                                           * rest; at least 0.025) */
    float yaw;                            /* +0x3FC */
    float ground_y;                       /* +0x400 the ground's height under it (a GoXx floor hits within 0.05 of it) */
    float water_y;                        /* +0x404 the water's surface over it (0x44b810's probe up from the feet) */
    float unk_408;                        /* +0x408 */
    float radius;                         /* +0x40C the collision sphere's (the motion step's sweep) */
    float move_x;                         /* +0x410 the walk's velocity x (0x44d380: eased toward the target's, × the scale →
                                           * vel x) */
    float vy;                             /* +0x414 the vertical speed */
    float move_z;                         /* +0x418 … z */
    float move_v[3];                      /* +0x41C a velocity (0x44b810 accelerates it; a push off a non-actor zeroes x, z) */
    float push_v[3];                      /* +0x428 the push-apart's displacement (x, z: 0x44c4b0; state 0 zeroes it in mode 5) */
    float look_at[2];                     /* +0x434 the point faced (look 1 / 2: x, z; look_obj's position when set) */
    float walk_to[2];                     /* +0x43C x, z */
    float look_yaw;                       /* +0x444 the yaw faced (look 3) */
    float unk_448, unk_44c;               /* +0x448 0.1225, 1 on an exit (0x44d380: walk_to's arrival radius², non-zero: walking
                                           * to it; the walk's speed scale) */
    float turn_rate;                      /* +0x450 the yaw's turn per call (× 0.35 running, else × 0.18: 0x4e5f10) */
    const struct gobj *look_obj;          /* +0x454 the object faced (look not 0 / 3; its +0x50 / +0x58 → look_at) */
    float walk3_to[3];                    /* +0x458 a point walked to in 3D (the heading and the pitch) … */
    float walk3_r2;                       /* +0x464 … its arrival radius² (non-zero: walking to it) */
    uint8_t unk_468[4];
    uint8_t on_ground;                    /* +0x46C */
    uint8_t wading;                       /* +0x46D the water 0.35..2 over the feet (0x44b810; with a paired frame, it or
                                           * under: the sprite's second half-colour copy) */
    uint8_t under;                        /* +0x46E the water over 1.1 above the feet (0x44b810; the motion step's slow fall;
                                           * the level-up effect's argument) */
    uint8_t unk_46f;                      /* +0x46F the motion step: no gravity, no collision */
    uint8_t unk_470;
    uint8_t look;                         /* +0x471 what the yaw turns to: 0 the heading (the first player: less the view's
                                           * yaw), 3 look_yaw, else look_at (0x44e4c0: set, no wandering motion) */
    uint8_t wet_n;                        /* +0x472 whole sub-steps wading or under (wraps; 0 out of the water) */
    uint8_t print_wait;                   /* +0x473 sub-steps to the next footprint */
    uint8_t print_foot;                   /* +0x474 the footprint's foot (toggles) */
    uint8_t prints;                       /* +0x475 coloured footprints left (45 from a GoXx floor, 2 × 0x579984) */
    uint8_t unk_476[2];
    int32_t unk_478;                      /* +0x478 */
    uint32_t unk_47c;                     /* +0x47C down by 1 a call to 0 (0x44b810) */
    uint32_t unk_480;                     /* +0x480 the airborne motion's phase (0x44d380: 0 the jump's wait, 1 rising, 2 falling,
                                           * 3 landed) */
    uint32_t jump_wait;                   /* +0x484 calls to the jump's take-off (0x402980's count + 1) */
    int32_t unk_488;                      /* +0x488 motion 6's phase (2, 3) */
    float walk_t;                         /* +0x48C the time walking (up by the step; 0 still) */
    uint32_t touch;                       /* +0x490 bit 0 landed (since the last whole sub-step: state 0 reads and clears it),
                                           * bit 3 against an actor (0x44c4b0) */
    uint32_t unk_494;                     /* +0x494 bit 0 toggled by a landing without a weapon effect (state 0); 0x44b810 takes
                                           * it: the dust */
    uint32_t atk_id;                      /* +0x498 its attack's id (0x453a50) */
    float safe[3];                        /* +0x49C the last position on the ground */
    float last_pos[3];                    /* +0x4A8 pos at the last 0x44b810 (the wake's motion) */
    float plat_vel[3];                    /* +0x4B4 the ground mesh's velocity (GoMesh +0x2C8), kept off it */
    uint32_t death_t;                     /* +0x4C0 the death's frames (0x4556d0: 1 the first, up by one as the sprite fades 6/255
                                           * a frame, 0x100 faded; 0 alive — 0x454a00 bursts and drops while non-zero) */
    uint32_t nudge;                       /* +0x4C4 calls left of a push along the heading (move_v += 0.02 × its cos, sin) */
    int32_t mot_class;                    /* +0x4C8 the motion's class (0x451191: the byte table 0x531100 by the motion id); 5:
                                           * state 0 zeroes push_v; 0 / 5: a weak spot's hit fills no boost gauge (0x46d370) */
    float jump_v;                         /* +0x4CC the jump's vy (and its first rise) */
    float unk_4d0;                        /* +0x4D0 doubled with a champion's tint (0x42f5e0) */
    float knock_k;                        /* +0x4D4 while unk_58e: its hit's knock-back × it (0x46db80) */
    float unk_4d8;                        /* +0x4D8 (0x44cfd0: the hover's height over the ground) */
    float bob_t;                          /* +0x4DC the hover's bob phase (up 0.065 a call) */
    float centre_h;                       /* +0x4E0 */
    float vy_prev;                        /* +0x4E4 the last sub-step's vy (the move takes the mean) */
    gai_wander wander;                    /* +0x4E8 */
    uint8_t unk_534[0x49];
    uint8_t ground_kind;                  /* +0x57D the ground triangle's byte +0x55 */
    int8_t tone[3];                       /* +0x57E the floor's colour under it, −128 biased (the motion step); the sprite by
                                           * channel r, g, b: below 0 the diffuse 2v + 257, else 255 and 2v added */
    uint8_t steps;                        /* +0x581 footsteps on */
    uint8_t step_wait;                    /* +0x582 calls to the next footstep (0x44b710 sets it) */
    uint8_t step_n;                       /* +0x583 the footstep sound's variant (0x44b710 bumps it) */
    uint8_t unk_584;                      /* +0x584 (the footstep's / a landing's 0x44b710 argument) */
    uint8_t dust_wait;                    /* +0x585 calls before the next landing's dust */
    uint8_t splash_wait;                  /* +0x586 whole sub-steps before the next splash */
    uint8_t wade_wait;                    /* +0x587 … before the next wading effect (161, the player) */
    uint8_t bubble_t;                     /* +0x588 … down from 90 (25 with flags16c bit 11) going under or out: the bubbles' beat */
    uint8_t bubble_cyc;                   /* +0x589 the bubbles' cycle (125 down to 0) */
    uint16_t floor_t;                     /* +0x58A the damage floor's calls (0x4506b0: a burn every 30th) */
    uint16_t floor_kind;                  /* +0x58C the damage floor under the player (1: below −0.25, else below 0.5) */
    uint8_t unk_58e;                      /* +0x58E set: an exit keeps flags16c bit 5; the motion step keeps y off the sweep */
    uint8_t rebound;                      /* +0x58F the edge guard's bounce: 1 at its start, up a whole sub-step, 0 at 21 */
    int32_t unk_590;                      /* +0x590 (0x46db80: non-zero lifted by a hit — up a step a hit, 0.15 − n/100) */
    uint32_t hurt_t;                      /* +0x594 120 when a player-side hit lands (0x46e930) */
    float alpha;                          /* +0x598 the sprite's (0..1 → its diffuse's top byte) */
    float alpha_to;                       /* +0x59C alpha moves to it … */
    float alpha_rate;                     /* +0x5A0 … by this a call (0: still) */
    int32_t follow_t;                     /* +0x5A4 state 73's (Olha's) frames to its next look (50; 0x44e520) */
    uint16_t tint_n;                      /* +0x5A8 calls left of tint 3 (stats byte +0x31) */
    uint8_t unk_5aa[2];
    float unk_5ac;                        /* +0x5AC */
    uint32_t ai_req;                      /* +0x5B0 the AI's requests (bit 1: jump) */
    uint32_t ai_flags;                    /* +0x5B4 bit 2 (motion 6), bit 5 walk (not run) */
    uint8_t moving;                       /* +0x5B8 (0x453b60 / 0x44e4c0 set it): footsteps and footprints */
    uint8_t unk_5b9[3];
    int32_t unk_5bc;                      /* +0x5BC the player's sword to switch to (0x44eb70 sets it; −1 none: 0x450ad0 switches
                                           * when it may attack, then clears it); the death zeroes it with 0x5AC..0x5B8 */
    float spawn[3];                       /* +0x5C0 where it was placed (0x4540b0: the AI's home) */
    float spawn_yaw;                      /* +0x5CC the yaw it was placed with (0x44a590) */
    uint8_t unk_5d0[0x50];
    char talk[0x50];                      /* +0x620 its talk script's name (0x44dea0 starts it) */
    union {                               /* +0x670 the player's fields, or an enemy's AI state */
        struct {
            uint32_t combo;               /* +0x670 the attack chain's next hit (0x4501a0; 0 a new chain) */
            uint8_t atk_req;              /* +0x674 an attack queued (0x450ad0 runs 0x4501a0 when the motion allows) */
            uint8_t unk_675;              /* +0x675 (cleared with atk_req) */
            uint8_t atk_rearm;            /* +0x676 the queue waits for the motion's re-arm flag (gchan.unk_b8) */
            uint8_t unk_677;              /* +0x677 a weapon change's effect pending (state 0 spawns it on landing; 0x4501a0
                                           * sets it with the plunge) */
            int32_t unk_678, unk_67c;     /* +0x678 copied to +0x67C by each plain attack */
            uint8_t unk_680[4];
            uint32_t charge;              /* +0x684 sword 2's charge (attack held: up by 1 to 10, then its special) */
            float charge_t;               /* +0x688 its decay's sub-count (charge − 1 at each 1, once idle 12 calls) */
            float charge_idle;            /* +0x68C calls since the attack was held */
            float charge_cool;            /* +0x690 the special's cool-down (60, down by 1 a call) */
            int32_t dash;                 /* +0x694 the dash attack is armed (this call) */
            int32_t dash_st;              /* +0x698 the double tap's phase (0 none, 1 pressed, 2 released; 4 the mouse's) */
            float dash_yaw;               /* +0x69C the dash's heading */
            uint32_t dash_t;              /* +0x6A0 calls in the phase */
            uint8_t unk_6a4[4];
            float lunge;                  /* +0x6A8 an attack's step forward: its speed … */
            uint32_t lunge_t;             /* +0x6AC … calls to it (4) */
            int32_t no_hit;               /* +0x6B0 non-zero: the player (kind 13) isn't hit (0x46ee90) */
            int32_t sw_dir;               /* +0x6B4 the sword switch's direction (−1, 0, 1; the HUD's ring turns by it) */
            void *aura[4];                /* +0x6B8 the status effects' auras (0x44f1b0: effects 137 / 140 / 138 / 139) */
            uint32_t regen_t;             /* +0x6C8 calls standing still (equipment flag 0x400: 1 HP every 30th past 300) */
            uint32_t sw_wait;             /* +0x6CC calls the wheel is ignored after a sword pick (15) */
            uint8_t unk_6d0[0x100];
        };
        gai ai;                           /* +0x670 */
    };
    uint8_t unk_7d0[0xa0];
    gchan spr;                            /* +0x870 the sprite's channel and motion state */
    uint8_t unk_978[8];
} gplayer;
#endif

typedef struct gshape {                   /* a region's volume: a box about an origin, turned about y */
    float box[6];                         /* +0x00 min x, y, z, max x, y, z (relative to the origin) */
    float origin[3];                      /* +0x18 */
    float unk_24;
    float angle;                          /* +0x28 */
} gshape;

typedef struct gcam_spec {                /* 468 bytes: how a region places one end of the camera (0x439ac0) */
    gshape shape;                         /* +0x00 the result clamped into it when xform */
    uint8_t unk_2c[4];
    int32_t xform;                        /* +0x30 */
    int32_t mode;                         /* +0x34 0 fixed, 1 the subject's point, 3 an orbit about a centre; 2 left as set */
    float yaw, pitch, dist;               /* +0x38 the orbit */
    int32_t aim;                          /* +0x44 the orbit's yaw from the subject (bit 0: its sign); the eye's ≥ 3: the look-at
                                           * follows the subject (0x439d80) */
    uint8_t unk_48[4];
    float unk_4c;                         /* +0x4C */
    int32_t unk_50;                       /* +0x50 */
    float fixed[3];                       /* +0x54 */
    float unk_60[6];                      /* +0x60 */
    uint8_t unk_78[0x15c];
} gcam_spec;

typedef struct gcam_terms {               /* the camera's terms (0x43a240 → 0x439580) */
    float at[3];                          /* the look-at (rv_follow's target) */
    float eye[3];                         /* the eye (its base) */
    float ofs[3];                         /* the offset, in the camera's frame */
    float fovy;
    float pitch;                          /* the eye's: 0.4 · sin(it) → rview.unk_664 */
} gcam_terms;

typedef struct gcam {                     /* RegionCamera (vtable 0x52ff40), 1108 bytes; its reset 0x439940 */
    const void *vt;                       /* +0x000 */
    uint8_t on;                           /* +0x004 in use (0x439160) */
    uint8_t keep;                         /* +0x005 the update keeps the region it picked while this one is current */
    uint8_t unk_006[2];
    gshape shape;                         /* +0x008 */
    uint8_t unk_034[4];
    float at[3], eye[3];                  /* +0x038 the look-at, the eye: 0, 0, 0 and 0, 15, −30 after a reset */
    float at_smooth[3];                   /* +0x050 the look-at, its y eased (0x439d80) */
    uint8_t snap;                         /* +0x05C the next look-at taken as it is */
    uint8_t unk_05d[3];
    gcam_spec spec_at;                    /* +0x060 the look-at's (mode 1 after a reset; its fixed −17, 1, 1 …) */
    gcam_spec spec_eye;                   /* +0x234 the eye's (mode 3: pitch 0.6457718, dist 34) */
    uint8_t unk_408[4];
    float ofs[3];                         /* +0x40C the offset */
    float fovy;                           /* +0x418 π/10 after a reset */
    float rate;                           /* +0x41C the blend's step into this region (0.015) */
    uint8_t unk_420[0x24];
    float unk_444, unk_448;               /* +0x444 (passed to 0x439ac0, unread) */
    uint8_t unk_44c[8];
} gcam;

typedef struct gcams {                    /* retail 0x579708 (0x43a920 builds it) */
    gcam *r;                              /* +0x00 [64] (new[]) */
    uint32_t n;                           /* +0x04 in use (high-water) */
    uint32_t cur, prev;                   /* +0x08 the region, the one blended from */
    gcam_terms cur_terms;                 /* +0x10 the camera's terms (the regions' blended) */
    gcam_terms from;                      /* +0x3C the blend's start */
    float rate, t;                        /* +0x68 0.025, 1 */
    uint8_t reset;                        /* +0x70 */
    uint8_t blending;                     /* +0x71 a switch while blending: the terms also blended from `from` */
    uint8_t unk_72[2];
    float subj[3];                        /* +0x74 the subject's point (0x448f30) */
    float lerp_a[3], lerp_b[3];           /* +0x80 the subject's point is moved from b toward a by w */
    float w_target, w, w_rate;            /* +0x98 w moves toward its target by w_rate a frame (0 when there) */
    int32_t w_linear;                     /* +0xA4 0: w eased (0x4393e0) */
    int32_t force;                        /* +0xA8 a region forced (> −1); −2: force_rate until the blend ends */
    float force_rate;                     /* +0xAC */
} gcams;
typedef struct gzone {                    /* RegionFog (vtable 0x52ff7c), 88 bytes: a fog zone; its reset 0x43b8e0 */
    const void *vt;                       /* +0x00 */
    uint8_t on;                           /* +0x04 */
    uint8_t keep;                         /* +0x05 the blend keeps the zone it picked while this one is current */
    uint8_t unk_06[2];
    gshape shape;                         /* +0x08 */
    uint8_t unk_34[4];
    float unk_38;                         /* +0x38 */
    float param[7];                       /* +0x3C colour r, g, b, a; the fog's start, end; the blend's rate into it
                                           * (the map's default: 0, 0, 0, 1, 10, 150, 0.02; 0x43f2e0 the .sfo's) */
} gzone;

typedef struct gfog {                     /* retail 0x5797b8 (0x43b910 builds it; 0x43b520 blends between zones) */
    float rate, t;                        /* +0x00 the blend step, its progress */
    uint32_t n;                           /* +0x08 zones in use (high-water) */
    uint32_t cur, prev;                   /* +0x0C */
    uint8_t reset, blending;              /* +0x14 */
    uint8_t unk_16[2];
    gzone *zone;                          /* +0x18 [16] (new[]): [0] the map's, the rest positioned */
    float param[7], from[7];              /* +0x1C the blended zone parameters, the blend's start */
} gfog;

typedef struct gentry {                   /* RegionEntry (vtable 0x52ff54), 252 bytes: a map exit and / or a kill zone; its
                                           * reset 0x43b110 */
    const void *vt;                       /* +0x00 */
    uint8_t on;                           /* +0x04 */
    uint8_t unk_05;
    uint8_t unk_06[2];
    gshape shape;                         /* +0x08 */
    uint8_t unk_34[4];
    uint8_t kill;                         /* +0x38 actors (not the player) and GoXx of sub 1 inside are killed */
    uint8_t unk_39[3];
    uint32_t unk_3c;                      /* +0x3C */
    int32_t next_map;                     /* +0x40 the player inside: the map changes to it */
    int32_t kind;                         /* +0x44 1: through a GoScript; else the player walks out */
    uint8_t spawn[0x64];                  /* +0x48 the entrance record (→ 0x5796a0) */
    uint8_t unk_ac;                       /* +0xAC */
    uint8_t unk_ad[0x4f];
} gentry;

typedef struct gentries {                 /* retail 0x57980c (0x43b140 builds it) */
    gentry *e;                            /* +0x00 [32] (new[]) */
    uint32_t n;                           /* +0x04 */
    uint32_t unk_08;
} gentries;

#if UINTPTR_MAX == 0xffffffffu
#ifndef DE_GAME_YSF
_Static_assert(sizeof(gplayer) == 0x980 && __builtin_offsetof(gplayer, stats) == 0xd4 && __builtin_offsetof(gplayer, kind) == 0x164 &&
               __builtin_offsetof(gplayer, under) == 0x46e && __builtin_offsetof(gplayer, flags16c) == 0x16c && __builtin_offsetof(gplayer, sw_dir) == 0x6b4 && __builtin_offsetof(gplayer, unk_380) == 0x380 && __builtin_offsetof(gplayer, yaw) == 0x3fc, "gplayer");
_Static_assert(__builtin_offsetof(gplayer, heading) == 0x3f0 && __builtin_offsetof(gplayer, walk_to) == 0x43c && __builtin_offsetof(gplayer, unk_4d8) == 0x4d8, "gplayer");
_Static_assert(__builtin_offsetof(gplayer, water_y) == 0x404 && __builtin_offsetof(gplayer, wet_n) == 0x472 && __builtin_offsetof(gplayer, unk_47c) == 0x47c &&
               __builtin_offsetof(gplayer, last_pos) == 0x4a8 && __builtin_offsetof(gplayer, nudge) == 0x4c4 && __builtin_offsetof(gplayer, steps) == 0x581 &&
               __builtin_offsetof(gplayer, bubble_cyc) == 0x589 && __builtin_offsetof(gplayer, alpha_rate) == 0x5a0 && __builtin_offsetof(gplayer, tint_n) == 0x5a8 &&
               __builtin_offsetof(gplayer, moving) == 0x5b8 && __builtin_offsetof(gplayer, unk_677) == 0x677, "gplayer");
_Static_assert(__builtin_offsetof(gplayer, orbit_ang) == 0x144 && __builtin_offsetof(gplayer, hit_left) == 0x150 && __builtin_offsetof(gplayer, speed) == 0x3f4 &&
               __builtin_offsetof(gplayer, atk_id) == 0x498 && __builtin_offsetof(gplayer, wander) == 0x4e8 && __builtin_offsetof(gplayer, spawn) == 0x5c0 &&
               __builtin_offsetof(gplayer, ai) == 0x670 && __builtin_offsetof(gplayer, no_hit) == 0x6b0 && __builtin_offsetof(gplayer, aura) == 0x6b8, "gplayer");
#endif
_Static_assert(sizeof(gai_wander) == 0x4c && __builtin_offsetof(gai_wander, box) == 0x1c && sizeof(gai_move) == 0x20 && sizeof(gai_hover) == 0x20, "gai");
#ifndef DE_GAME_YSF
_Static_assert(sizeof(gai) == 0x160 && __builtin_offsetof(gai, wait) == 0x14 && __builtin_offsetof(gai, vec) == 0x40 && __builtin_offsetof(gai, dir) == 0x54 &&
               __builtin_offsetof(gai, home) == 0x9c && __builtin_offsetof(gai, mv) == 0xd4 && __builtin_offsetof(gai, hv) == 0xf4 &&
               __builtin_offsetof(gai, target) == 0x148 && __builtin_offsetof(gai, at2) == 0x14c, "gai");
#endif
_Static_assert(sizeof(gmot_head) == 0x10 && __builtin_offsetof(gchan, prev_id) == 0x84 && __builtin_offsetof(gchan, step) == 0x88, "gmot");
#ifndef DE_GAME_YSF
_Static_assert(__builtin_offsetof(gplayer, rot) == 0x20 && __builtin_offsetof(gplayer, move_x) == 0x410 && __builtin_offsetof(gplayer, move_z) == 0x418 &&
               __builtin_offsetof(gplayer, look_at) == 0x434 && __builtin_offsetof(gplayer, look_yaw) == 0x444 && __builtin_offsetof(gplayer, turn_rate) == 0x450 &&
               __builtin_offsetof(gplayer, look_obj) == 0x454 && __builtin_offsetof(gplayer, walk3_r2) == 0x464 && __builtin_offsetof(gplayer, look) == 0x471 &&
               __builtin_offsetof(gplayer, jump_wait) == 0x484 && __builtin_offsetof(gplayer, walk_t) == 0x48c && __builtin_offsetof(gplayer, jump_v) == 0x4cc &&
               __builtin_offsetof(gplayer, bob_t) == 0x4dc && __builtin_offsetof(gplayer, unk_5ac) == 0x5ac && __builtin_offsetof(gplayer, ai_flags) == 0x5b4, "gplayer");
#endif
_Static_assert(__builtin_offsetof(gchan, unk_80) == 0x80 && __builtin_offsetof(gchan, speed) == 0xb0 && __builtin_offsetof(gchan, can_jump) == 0xb5 &&
               __builtin_offsetof(gchan, unk_ba) == 0xba, "gchan");
#ifndef DE_GAME_YSF
_Static_assert(__builtin_offsetof(gai, aim) == 0x18 && __builtin_offsetof(gai, phase) == 0x38 && __builtin_offsetof(gai, timer) == 0xa8 &&
               __builtin_offsetof(gai, parent) == 0x114 && __builtin_offsetof(gai, frames) == 0x13c && __builtin_offsetof(gai, bar_hp) == 0x140 &&
               __builtin_offsetof(gai_move, turn) == 0 && __builtin_offsetof(gai, idle) == 0x1c && __builtin_offsetof(gai, unk_690) == 0x20 &&
               __builtin_offsetof(gai, unk_6bc) == 0x4c, "gai");
#endif
#ifndef DE_GAME_YSF
_Static_assert(__builtin_offsetof(gai, stun) == 0x34 && __builtin_offsetof(gai, turn0) == 0xb8 && __builtin_offsetof(gai, def0) == 0xbc &&
               __builtin_offsetof(gai, fx_on) == 0x11c && __builtin_offsetof(gai, unk_79c) == 0x12c, "gai");
#endif
#ifndef DE_GAME_YSF
_Static_assert(__builtin_offsetof(gai, stance) == 0x130 && __builtin_offsetof(gai, hits6) == 0x138 && __builtin_offsetof(gai, frames) == 0x13c &&
               __builtin_offsetof(gplayer, unk_4d0) == 0x4d0 && __builtin_offsetof(gplayer, spawn_yaw) == 0x5cc, "gai / gplayer");
_Static_assert(__builtin_offsetof(gai, prev_state) == 0x4 && __builtin_offsetof(gai, unk_69c) == 0x2c && __builtin_offsetof(gai, spawn_d) == 0x50 &&
               __builtin_offsetof(gai, gold) == 0x120 && __builtin_offsetof(gai, emel) == 0x124 && __builtin_offsetof(gai, dead_t) == 0x128 &&
               __builtin_offsetof(gai, clock) == 0x158 && __builtin_offsetof(gplayer, death_t) == 0x4c0 && __builtin_offsetof(gplayer, unk_5bc) == 0x5bc,
               "gai / gplayer");
#endif
#ifndef DE_GAME_YSF
_Static_assert(__builtin_offsetof(gai, cnt3) == 0xb4 && __builtin_offsetof(gai, def_keep) == 0x15c && __builtin_offsetof(gchan, cue) == 0xe0 &&
               __builtin_offsetof(gchan, unk_f8) == 0xf8, "gai / gchan (genemy_e)");
#endif
#ifndef DE_GAME_YSF
_Static_assert(__builtin_offsetof(gai, timer2) == 0xac && __builtin_offsetof(gai, timer3) == 0xb0 && __builtin_offsetof(gai, alpha_n) == 0xb4 &&
               __builtin_offsetof(gai, unk_730) == 0xc0 && __builtin_offsetof(gai, vel) == 0xc8 && __builtin_offsetof(gai, child) == 0x118, "gai (genemy_f)");
#endif
_Static_assert(sizeof(gcoll) == 0x2c && __builtin_offsetof(gcoll, cyl) == 0x1c && __builtin_offsetof(gcoll, next) == 0x28, "gcoll");
_Static_assert(__builtin_offsetof(gmot_tab, ent) == 8 && __builtin_offsetof(gmot_head, n) == 8, "gmot");
_Static_assert(sizeof(gmot_ent) == 20 && __builtin_offsetof(gmot_ent, len) == 0xc && __builtin_offsetof(gmot_tab, code) == 0xc, "gmot");
_Static_assert(__builtin_offsetof(gchan, pc) == 0x88 && __builtin_offsetof(gchan, wait) == 0x8c && __builtin_offsetof(gchan, reg) == 0x90 &&
               __builtin_offsetof(gchan, mark) == 0xa0 && __builtin_offsetof(gchan, stop) == 0xa4 && __builtin_offsetof(gchan, unk_b9) == 0xb9 &&
               __builtin_offsetof(gchan, unk_bc) == 0xbc && __builtin_offsetof(gchan, var) == 0xc0 && __builtin_offsetof(gchan, unk_e0) == 0xe0,
               "gchan");
_Static_assert(sizeof(gchan) == 0x108 && __builtin_offsetof(gchan, ani) == 0x60 && __builtin_offsetof(gchan, dirty) == 0x74 && __builtin_offsetof(gchan, id) == 0x78 &&
               __builtin_offsetof(gchan, ent) == 0x94 && __builtin_offsetof(gchan, unk_a4) == 0xa4 && __builtin_offsetof(gchan, dir_ofs) == 0xa8 &&
               __builtin_offsetof(gchan, unk_ba) == 0xba && __builtin_offsetof(gchan, unk_f8) == 0xf8 && __builtin_offsetof(gchan, ent_ovr) == 0x100, "gchan");
#ifndef DE_GAME_YSF
_Static_assert(__builtin_offsetof(gplayer, vel) == 0x90 && __builtin_offsetof(gplayer, coll) == 0xa0 && __builtin_offsetof(gplayer, ncontact) == 0xcc &&
               __builtin_offsetof(gplayer, contacts) == 0xd0 && __builtin_offsetof(gplayer, cull_r) == 0x170 && __builtin_offsetof(gplayer, world) == 0x180 &&
               __builtin_offsetof(gplayer, quad) == 0x1c0 && __builtin_offsetof(gplayer, shade2) == 0x310, "gplayer");
_Static_assert(__builtin_offsetof(gplayer, unk_388) == 0x388 && __builtin_offsetof(gplayer, scr) == 0x39c && __builtin_offsetof(gplayer, culled) == 0x3ac &&
               __builtin_offsetof(gplayer, add_to) == 0x3b0 && __builtin_offsetof(gplayer, add_rate) == 0x3cc && __builtin_offsetof(gplayer, shadow_rgba) == 0x3d4 &&
               __builtin_offsetof(gplayer, ground_n) == 0x3dc && __builtin_offsetof(gplayer, push_k) == 0x3f8 && __builtin_offsetof(gplayer, ground_y) == 0x400, "gplayer");
_Static_assert(__builtin_offsetof(gplayer, radius) == 0x40c && __builtin_offsetof(gplayer, vy) == 0x414 && __builtin_offsetof(gplayer, move_v) == 0x41c &&
               __builtin_offsetof(gplayer, push_v) == 0x428 && __builtin_offsetof(gplayer, on_ground) == 0x46c && __builtin_offsetof(gplayer, prints) == 0x475 &&
               __builtin_offsetof(gplayer, unk_478) == 0x478 && __builtin_offsetof(gplayer, touch) == 0x490 && __builtin_offsetof(gplayer, unk_494) == 0x494 &&
               __builtin_offsetof(gplayer, safe) == 0x49c, "gplayer");
_Static_assert(__builtin_offsetof(gplayer, plat_vel) == 0x4b4 && __builtin_offsetof(gplayer, mot_class) == 0x4c8 && __builtin_offsetof(gplayer, vy_prev) == 0x4e4 &&
               __builtin_offsetof(gplayer, ground_kind) == 0x57d && __builtin_offsetof(gplayer, tone) == 0x57e && __builtin_offsetof(gplayer, unk_584) == 0x584 &&
               __builtin_offsetof(gplayer, rebound) == 0x58f && __builtin_offsetof(gplayer, alpha) == 0x598 && __builtin_offsetof(gplayer, unk_677) == 0x677 &&
               __builtin_offsetof(gplayer, spr) == 0x870, "gplayer");
_Static_assert(__builtin_offsetof(gplayer, knock_k) == 0x4d4 && __builtin_offsetof(gplayer, hurt_t) == 0x594, "gplayer");
_Static_assert(__builtin_offsetof(gplayer, hit) == 0x108 && __builtin_offsetof(gplayer, atk_add) == 0x134 && __builtin_offsetof(gplayer, unk_13c) == 0x13c &&
               __builtin_offsetof(gplayer, element) == 0x141 && __builtin_offsetof(gplayer, floor_t) == 0x58a &&
               __builtin_offsetof(gplayer, floor_kind) == 0x58c && __builtin_offsetof(gplayer, talk) == 0x620 && __builtin_offsetof(gplayer, combo) == 0x670 &&
               __builtin_offsetof(gplayer, atk_rearm) == 0x676 && __builtin_offsetof(gplayer, unk_67c) == 0x67c && __builtin_offsetof(gplayer, charge) == 0x684 &&
               __builtin_offsetof(gplayer, charge_cool) == 0x690 && __builtin_offsetof(gplayer, dash_t) == 0x6a0 && __builtin_offsetof(gplayer, lunge) == 0x6a8 &&
               __builtin_offsetof(gplayer, lunge_t) == 0x6ac && __builtin_offsetof(gplayer, regen_t) == 0x6c8 && __builtin_offsetof(gplayer, sw_wait) == 0x6cc,
               "gplayer (gplstate)");
#endif
_Static_assert(sizeof(gshape) == 0x2c && sizeof(gcam_spec) == 0x1d4 && __builtin_offsetof(gcam_spec, fixed) == 0x54, "gcam_spec");
_Static_assert(sizeof(gcam) == 1108 && __builtin_offsetof(gcam, at) == 0x38 && __builtin_offsetof(gcam, spec_eye) == 0x234, "gcam");
_Static_assert(__builtin_offsetof(gcam, ofs) == 0x40c && __builtin_offsetof(gcam, unk_444) == 0x444 && sizeof(gcam_terms) == 44, "gcam");
_Static_assert(sizeof(gcams) == 0xb0 && __builtin_offsetof(gcams, from) == 0x3c && __builtin_offsetof(gcams, subj) == 0x74, "gcams");
_Static_assert(__builtin_offsetof(gcams, w_target) == 0x98 && __builtin_offsetof(gcams, force) == 0xa8, "gcams");
_Static_assert(sizeof(gzone) == 88 && sizeof(gfog) == 0x54, "gfog");
_Static_assert(sizeof(gentry) == 252 && __builtin_offsetof(gentry, unk_ac) == 0xac && sizeof(gentries) == 0xc, "gentry");
_Static_assert(__builtin_offsetof(gentry, kill) == 0x38 && __builtin_offsetof(gentry, spawn) == 0x48 && __builtin_offsetof(gzone, param) == 0x3c, "gentry");
#endif

typedef struct gregion_calls {            /* the classes' virtual resets, one per retail call site (rhost: retail call gates) */
    void (*cam)(gcam *r);                 /* 0x4397ff `call eax` (→ [vt] 0x439940) in 0x4397e0's loop */
    void (*cam_first)(gcam *r);           /* 0x4391f3 `jmp eax` (a tail call) in 0x4391e0 */
    void (*zone)(gzone *z);               /* 0x43b2a1 in 0x43b290's loop (→ 0x43b8e0) */
    void (*entry)(gentry *e);             /* 0x43aab0 in 0x43aaa0's loop (→ 0x43b110) */
} gregion_calls;
extern gregion_calls g_gregion_calls;

void gcam_reset(gcam *r);                                         /* FUN_00439940 (thiscall; RegionCamera's slot 0) */
void gzone_reset(gzone *z);                                       /* FUN_0043b8e0 (thiscall; RegionFog's slot 0) */
void gentry_reset(gentry *e);                                     /* FUN_0043b110 (thiscall; RegionEntry's slot 0) */
void gcams_reset(gcams *m);                                       /* FUN_004397e0 (thiscall) */
int32_t gcams_slot(gcams *m);                                     /* FUN_00439160 (thiscall) */
void gcams_first(gcams *m);                                       /* FUN_004391e0 (thiscall) */
void fog_reset(gfog *m);                                          /* FUN_0043b290 (thiscall) */
void fog_param(float *p, uint32_t rgb, float a, float b, float c);   /* FUN_0043b2d0 (thiscall, retn 10h) */
int32_t fog_slot(gfog *m);                                        /* FUN_0043b210 (thiscall) */
void fog_put(gfog *m, const float *p);                            /* FUN_0043b340 (thiscall, retn 4) */
void gentries_reset(gentries *m);                                 /* FUN_0043aaa0 (thiscall) */

typedef struct gboss2 {                  /* the second boss's fields its camera override reads */
    uint8_t unk_000[0x50];
    float pos[3];                         /* +0x50 */
    uint8_t unk_05c[0x1cc];
    int32_t unk_228;                      /* +0x228 0: the eye's dist / pitch from it; else region 2's look-at centre */
    uint8_t unk_22c[0xe0];
    float dist;                           /* +0x30C */
    uint8_t unk_310[4];
    float pitch;                          /* +0x314 */
} gboss2;

typedef struct gboss7 {                   /* the seventh boss's */
    uint8_t unk_000[0x3c0];
    float at_fixed[3], eye_fixed[3];      /* +0x3C0 */
    uint8_t unk_3d8[0xc];
    float dist;                           /* +0x3E4 */
    uint8_t unk_3e8[4];
    float pitch;                          /* +0x3EC */
    uint8_t unk_3f0[4];
    float fovy;                           /* +0x3F4 */
} gboss7;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(gboss2, dist) == 0x30c && __builtin_offsetof(gboss7, fovy) == 0x3f4, "gboss");
#endif

typedef struct gcams_refs {               /* the camera update's other inputs (retail addresses in the comments) */
    gplayer **subject;                    /* 0x578a7c the actor the camera follows */
    gplayer **player;                     /* 0x578a80 */
    const int32_t *boss_on;               /* 0x579c5c a boss fight (its camera overrides: 0x439e90) */
    const int32_t *boss1_region;          /* 0x5a0ae4 the first boss's arena's first region */
    const uint8_t *follow;                /* 0x578c00 the view follows the terms (0x439580) */
    const uint8_t *listener_on;           /* 0x5676ab the 3D sound's listener follows the camera */
} gcams_refs;
extern gcams_refs g_gcams;
typedef struct gcams_calls {              /* the update's callee (rhost: its wrapper checks the context, counts) */
    void (*listener)(const float *pos, float yaw);   /* 0x43a8f5 → 0x4d67c0 (gsound.h snd_listener, ported: the
                                           * DirectSound 3D listener; its EAX unread) */
} gcams_calls;
extern gcams_calls g_gcams_calls;

typedef struct genv_refs {                /* the environment frame's other inputs (retail addresses in the comments) */
    gcams *cams;                          /* 0x579708 */
    gfog *fog;                            /* 0x5797b8 */
    gentries *entries;                    /* 0x57980c */
    const uint8_t *paused;                /* 0x577d07 none of it runs */
    uint8_t *on;                          /* 0x578c01 the entries and the fog run (the frame sets it: a whole sub-step) */
    const uint8_t *no_exit;               /* 0x577d05 the exits don't fire */
    const int32_t *busy_a, *busy_b;       /* 0x5a1d38 / 0x5a1d3c (either: no exit) */
    const int32_t *exit_lock;             /* 0x579bf0 */
    int32_t *next_map;                    /* 0x579934 (gvisit.next_map) */
    float *fade;                          /* 0x579628 [2]: (0, 1) on an exit (0x4426e0) */
    int32_t *exit_map;                    /* 0x57969c */
    uint8_t *spawn;                       /* 0x5796a0 [0x64] the entrance record */
    const uint8_t *fog_dim, *fog_dim_on;  /* 0x579983 / 0x5da36a both: the fog's colour × 0.65 */
} genv_refs;
extern genv_refs g_genv;
typedef struct genv_calls {               /* the unported callees, one per retail call site (rhost: retail call gates) */
    void *(*script_new)(void *o);         /* 0x43ad6e → 0x490b30 (thiscall: GoScript's constructor) */
    void (*script_init)(void *o);         /* 0x43ad8b → 0x490bc0 (thiscall) */
    void (*script_start)(void *o, int32_t a);   /* 0x43ad94 → 0x491020 (thiscall, retn 4) */
} genv_calls;
extern genv_calls g_genv_calls;

void gcam_subject(const gplayer *a, float *out);                  /* FUN_00448f30 (thiscall, retn 4) */
void gshape_xform(const gshape *s, float *out, const float *in);  /* FUN_004394c0 (thiscall, retn 8) */
void gcam_spec_eval(gcams *m, int32_t which, float *out, const gcam_spec *s, const float *c, const float *unused);
                                                                  /* FUN_00439ac0 (stdcall, retn 18h) */
void gcam_terms_update(gcam *r, gcams *m);                        /* FUN_00439d80 (thiscall, retn 4) */
uint8_t gcams_pick(gcams *m, int32_t *region);                    /* FUN_00439e90 (thiscall, retn 4; AL) */
void gcams_update(gcams *m);                                      /* FUN_0043a240 (thiscall) */
void fog_color(const float *rgba);                                /* FUN_0043b430 (cdecl) */
void fog_blend(gfog *m);                                          /* FUN_0043b520 (thiscall) */
void gentry_exit(gentry *e);                                      /* FUN_0043acd0 (stdcall) */
void gentries_update(gentries *m);                                /* FUN_0043aeb0 (thiscall) */
void genv_update(void);                                           /* FUN_00435a30 (reached through 0x448f20's table) */
