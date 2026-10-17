/* gplstate.h — GoActor's player controller (0x450ad0, thiscall, retn 10h: states 0 / 1 call it through 0x452550 / 0x452680,
 * gactpl.c): the pending sword switch (its effect, sound, the archive by sword 0x44eb00), the jump's eligibility, the dash
 * (a double-tapped direction, or button 0x800 with the mouse steering), the walk to a point, the run (the stick's magnitude
 * against 0x5db21c), the statuses' tick (0x4506b0: poison, the damage floors), the sound environment (0x4d5d90), talking
 * (0x44dea0: the nearest NPC / mesh in front, its script started), the boost attack and the sword pick (0x44eb70), sword 2's
 * charge, the attack chain (0x4501a0: combos, the dash attack, the air and plunge attacks), the lunge, the regeneration, an
 * item's use (0x446590, gplitem.c), the boost gauge's level-ups and the HUD's gauge, the jump (its wait, take-off,
 * rise, landing), the velocity (the walk eased toward speed × the heading, the run's factor, move_v + push_v capped at 0.36 and
 * damped) and the yaw turned toward the heading / a yaw / a point (0x4e5f10, fixed rates) with the object matrix's rotation
 * (0x44ec80). Retail globals behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "gregion.h"
#include "gframe.h"
#include "gload.h"
#include "gxx.h"
#include "rcursor.h"

enum {                                    /* pstate's count[] slots read as flags (0x579ac8 + 4·k) */
    PLS_PARTY = 82,                       /* 0x579c10 the companions follow (players 1, 2; their talk is skipped) */
    PLS_HELD = 86                         /* 0x579c20 the player held (GoXx sub 17 sets it): no jump, no lunge, vel x / z 0 */
};

typedef struct gplstate_refs {            /* its inputs (retail addresses in the comments; also pstate g_ps 0x5799d0 — its
                                           * equipment's effect flags +0x3C, item counts, sword, no_boost, difficulty — the
                                           * swords' levels g_ps_update.sword_lv 0x579cc4, the Catastrophe count 0x57a014, the
                                           * view's yaw g_view 0x5da660, the attacks' id counter g_gai.atk_seq 0x56ec80, the
                                           * pools g_gobj 0x559d38 and the .aso table g_gload.aso 0x57bfb8) */
    const int32_t *in_idx;                /* 0x5db224 the current input slot … */
    const ginput *in_slots;               /* 0x5db228 [2] (the other slot: the previous poll) */
    const rcursor *cursor;                /* 0x578c18 (mouse 1: button 0x800 dashes toward its angle) */
    gplayer *const *players;              /* 0x578a80 [3] */
    const int32_t *busy_a, *busy_b;       /* 0x5a1d38 / 0x5a1d3c */
    uint32_t *status;                     /* 0x57a0f8 the statuses: 1 poison, 8 (a slow jump, no run), 0x10 (turned around), 0x20 */
    int32_t *status_t;                    /* 0x57a0fc [4] their frames left (1, 8, 0x10, 0x20) */
    float *gauge;                         /* 0x57a0c8 [4] the swords' boost gauges */
    int32_t *full;                        /* 0x57a0d8 [4] … full (1: the boost attack) */
    const float *run_mag;                 /* 0x5db21c the stick's magnitude that runs (0x4d3e60 sets it from the key config;
                                           * unported, PORT-DEBT input-setup: the port's 0 runs always) */
    const uint8_t *env_on;                /* 0x5676ac the sound environment is set (gload.h unk_5676ac) */
    const int32_t *env_map;               /* 0x57a110 the map's environment (gload.c's "light set") … */
    int32_t *env_cur;                     /* 0x5799cc … the one set (22 under water, 25 busy with status 0x10 / 0x20) */
    int32_t *unk_567748;                  /* 0x567748 zeroed while the sword is past 2 (or none) */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *flash;                 /* 0x579984 (gvisit.unk_984) set: the ground kind 10 (wet: the velocity eased) */
    int32_t *held_n;                      /* 0x5a09c4 held: whole sub-steps (effect 210 every 15th) */
    uint32_t *gauge_once;                 /* 0x5a09cc bit 0: gauge_last built (0x450ad0's function-local static) */
    int32_t *gauge_last;                  /* 0x5a09c8 the worn sword's gauge (truncated) the HUD last got */
    const int8_t *mot_class;              /* .rdata 0x531100: the motion's class by id (ids from 0x100: 0x531200; below: 0) */
    const uint16_t *const *combo_tab;     /* .data 0x567a80 [4]: each sword's combo row (0x531124, 0x531134, 0x53113c, 0x531144) */
    int32_t *xx31_n;                      /* 0x5b9024 GoXx sub 31's count (0x4a26a0 bumps it) */
    const void *const *snd_prop;          /* 0x5dd71c the sound device's property set (0x5dd718 +4; 0: none) */
    void *snd_dev;                        /* 0x5dd718 */
} gplstate_refs;
extern gplstate_refs g_gplstate;

typedef void *pls_fx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                        const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (cdecl) */
typedef void pls_mstart_fn(gchan *c, gplayer *a, int32_t k);                                      /* 0x405d30 (EAX unread) */
typedef void pls_num_fn(int32_t v, const float *at, int32_t rgb);                                 /* 0x46cd10 (cdecl) */
typedef void *pls_script_fn(const char *name, int32_t quiet, int32_t a, int32_t b, int32_t raw);  /* 0x43e070 (cdecl) */
typedef struct gplstate_calls {           /* the unported callees and the ported ones reaching gates (rhost: their contexts),
                                           * one per retail call site */
    /* 0x450ad0 */
    pls_fx_fn *sw_fx;                     /* 0x450cee → 0x429a20 (fx_spawn: the sword switch's effect) */
    void (*skin)(gplayer *a);             /* 0x450d72 → 0x44eb00 (pl_skin) */
    void (*status)(void);                 /* 0x4511d9 → 0x4506b0 (pl_status) */
    void (*env)(const void *p);           /* 0x451236 → 0x4d5d90 (snd_env_set) */
    uint8_t (*talk)(gplayer *a);          /* 0x4512ae → 0x44dea0 (pl_talk) */
    void (*atk_boost)(gplayer *a, int32_t boost);   /* 0x451368 → 0x4501a0 (pl_attack) */
    void (*atk)(gplayer *a, int32_t boost);         /* 0x45185a → 0x4501a0 */
    void (*item)(int32_t id, int32_t a);  /* 0x4519ac → 0x446590 (gplitem.c item_use; cdecl) */
    void (*boost)(float v, int32_t scaled);   /* 0x451a34 → 0x44fea0 (boost_add) */
    pls_mstart_fn *jump_rise;             /* 0x451c5b → 0x405d30 (mot_start) */
    pls_mstart_fn *jump_fall;             /* 0x451c8c → 0x405d30 */
    pls_mstart_fn *jump_land;             /* 0x451cae → 0x405d30 */
    int32_t (*mot)(gchan *c, gplayer *a); /* 0x451cc4 → 0x404790 (mot_step) */
    pls_fx_fn *held_fx;                   /* 0x45207d → 0x429a20 (effect 210 while held) */
    /* 0x4506b0 */
    void (*st_add1)(int32_t bit);         /* 0x4506f2 → 0x44f620 (gplitem.c status_add; cdecl) */
    void (*st_add8)(int32_t bit);         /* 0x45071c → 0x44f620 */
    pls_num_fn *st_num1;                  /* 0x45080c → 0x46cd10 (dmg_number: the poison's) */
    pls_num_fn *st_num2;                  /* 0x450991 → 0x46cd10 (the floor's) */
    pls_fx_fn *st_fx;                     /* 0x450a02 → 0x429a20 (effect 25: the floor's burn) */
    void (*st_stats)(void);               /* 0x450a8f → 0x42ecf0 (ps_update) */
    uint8_t (*st_revive)(void);           /* 0x450aa3 → 0x44ef90 (gplitem.c pl_revive; AL: a dying player revived) */
    /* 0x4501a0 */
    pls_mstart_fn *atk_chain;             /* 0x450268 → 0x405d30 (mot_start) */
    void *(*atk_xx_new)(void *o);         /* 0x4503e8 → 0x4a12e0 (thiscall: GoXx's constructor; EAX o) */
    /* 0x44dea0 */
    pls_script_fn *talk_npc;              /* 0x44e213 → 0x43e070 (script_start: an actor's +0x620) */
    pls_script_fn *talk_obj;              /* 0x44e29c → 0x43e070 (a mesh's +0x27C) */
    /* 0x4d5d90, 0x44eb00, 0x4020a0 */
    void (*env_set)(void *dev, const void *p);   /* 0x4d5da3 → 0x4eee90 (thiscall: the property set's environment) */
    aso_file *(*aso)(int32_t k);          /* 0x44eb23 → 0x4020a0 (aso_get) */
    int32_t (*aso_load)(aso_file *f, int32_t k);   /* 0x4020d4 → 0x401e90 (thiscall: "data\ani\%s.aso" loaded; < 0 failed) */
} gplstate_calls;
extern gplstate_calls g_gplstate_calls;

/* .rdata tables the port copies (checked = retail at rhost startup) */
extern const int16_t pls_boost_mot[4];    /* 0x53110c (movsx) the boost attack's motion by sword */
extern const uint16_t pls_dash_mot[4];    /* 0x531114 the dash attack's */
extern const uint16_t pls_plunge_mot[4];  /* 0x53111c the plunge's (from the airborne motion 3) */
extern const uint16_t pls_combo_mot[20]; /* 0x531124 the combos' motions: sword 0's 8, then 3 and a 0 each (refs combo_tab) */
extern const uint8_t pls_combo_n[4];      /* 0x53114c the combos' lengths */
extern const uint16_t pls_skin[5];        /* 0x531150 the player's .aso archive by sword + 1 (13 none) */
extern const uint16_t pls_air_mot[4];     /* 0x531198 the air attack's */
extern const float pls_floor_dmg[3];      /* 0x5311ac the damage floor's by difficulty */
extern const uint16_t pls_mode_mot[4];    /* 0x5311e8 the moving mode's motion (still, walk, run, airborne) */
extern const int32_t pls_sw_fx[4];        /* 0x53122c the sword switch's effect by sword */

void pl_state(gplayer *a, float ang, int32_t wheel, int32_t mouse, int32_t k);   /* FUN_00450ad0 (thiscall, retn 10h; mouse,
                                           * k bytes; EAX: 0x44ec80's, unread) */
void pl_attack(gplayer *a, int32_t boost);   /* FUN_004501a0 (thiscall, retn 4; boost a byte) */
void pl_status(void);                     /* FUN_004506b0 (cdecl) */
uint8_t pl_talk(gplayer *a);              /* FUN_0044dea0 (thiscall; AL) */
int32_t pl_sword_pick(gplayer *a, int32_t wheel);   /* FUN_0044eb70 (thiscall, retn 4; EAX the step / the sword, unread) */
aso_file *pl_skin(gplayer *a);            /* FUN_0044eb00 (thiscall; EAX the .aso slot) */
void pl_combo_clear(gplayer *a);          /* FUN_0044eb50 (thiscall; EAX 0) */
aso_file *aso_get(int32_t k);             /* FUN_004020a0 (cdecl) */
void snd_env_set(const void *p);          /* FUN_004d5d90 (cdecl: p → { int32 environment, float scale }) */
void xx_follow_set(gxx *x, gplayer *owner);   /* FUN_004a26a0 (thiscall, retn 4) */
