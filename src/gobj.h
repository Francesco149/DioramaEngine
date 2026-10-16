/* gobj.h — the game objects' pools and their sweeps. Every GoBase class lives in its own pool, a yeti mempool
 * (yeti/core/mempool.h: 25 byte-identical instantiations of its alloc and free, each class's operator new / delete);
 * the 23 classes' pools and the ripples' sit in one .data run at 0x559d38, 0x24 bytes apart (built by the static
 * init 0x4347d0, freed by 0x433810). After each frame's render the dead-object sweep 0x436500 deletes the dead
 * objects nothing holds; a new scene (frame-pre bit 1) or the shutdown kills and deletes them all (0x436900).
 * Retail layouts; tools/rhost binds them to retail's. */
#pragma once
#include <stdint.h>

typedef struct gpool {                    /* a yeti mempool (0x24 bytes) */
    uint8_t *base;                        /* +0x00 the first slot: the block + a random multiple of the slot size */
    void **slots;                         /* +0x04 cap slot pointers: [n, cap) free, handed out at n */
    void **live;                          /* +0x08 the live objects in creation order; live[n] = 0 (and live[-1]: the
                                           * block's sentinels) */
    uint32_t n;                           /* +0x0c */
    uint32_t low;                         /* +0x10 lowered to n by the free (nothing else reads it) */
    uint32_t cap;                         /* +0x14 */
    uint32_t flags;                       /* +0x18 bit 0: a full pool throws (every 0x4347d0 pool: 0) */
    uint32_t align;                       /* +0x1c the slots' alignment */
    void *block;                          /* +0x20 the aligned allocation */
} gpool;

enum {                                    /* the pools at 0x559d38 + 0x24·k (class: its deleting destructor's pool) */
    GP_ACTOR, GP_SKYBOX, GP_BOSS1, GP_BOSS2, GP_BOSS3, GP_BOSS4, GP_BOSS5, GP_BOSS7, GP_BOSS8, GP_EFFECT, GP_EMOTION,
    GP_LOCUS, GP_MESH, GP_PARTICLE, GP_POPUP, GP_SCRIPT, GP_XX, GP_WNDDEMO, GP_WNDDIALOG, GP_WNDMAIN2, GP_WNDSHOP2,
    GP_WNDTEXT, GP_WNDZZZ,
    GP_RIPPLES,                           /* 0x55a074: the ground ripples' 32-byte records (no vtable; rparticles.h) */
    GP_N
};

typedef struct gobj gobj;
typedef struct gobj_vt {
    uint8_t (*get_10)(gobj *o);           /* [0] 0x426bf0 (every class): +0x10 */
    gobj *(*destroy)(gobj *o, int32_t free);   /* [1] the scalar deleting destructor: bit 0 frees it to its pool */
    void (*update)(gobj *o);              /* [2] */
} gobj_vt;
struct gobj {                             /* GoBase, the head every class shares */
    const gobj_vt *vt;                    /* +0x00 */
    uint8_t unk_04[0xd];
    uint8_t state;                        /* +0x11 bit 1: dead */
    uint16_t sub;                         /* +0x12 (GoXx: 1 an entry's kill zone takes it) */
    uint8_t unk_14[4];
    int32_t hold;                         /* +0x18 non-zero: a dead object the sweep leaves */
    uint8_t unk_1c[0x34];
    float pos[3];                         /* +0x50 */
    uint8_t unk_5c[0x44];
    uint32_t flags;                       /* +0xa0 bit 7 cleared when killed; GoActor: bit 3 counted (0x579bfc) */
    uint8_t unk_a4[0xc0];
    int32_t kind;                         /* +0x164 GoActor: its record in 0x578bf0 */
};

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gpool) == 0x24 && __builtin_offsetof(gpool, cap) == 0x14 && __builtin_offsetof(gpool, block) == 0x20,
               "gpool");
_Static_assert(__builtin_offsetof(gobj, state) == 0x11 && __builtin_offsetof(gobj, hold) == 0x18 &&
               __builtin_offsetof(gobj, flags) == 0xa0 && __builtin_offsetof(gobj, kind) == 0x164, "gobj");
#endif

typedef struct gobj_refs {
    gpool *pool;                          /* 0x559d38: GP_N pools */
    uint8_t **actor_kinds;                /* 0x578bf0: 128-byte records by GoActor +0x164; +0x70 the kind's live count */
    int32_t *counted;                     /* 0x579bfc: live actors with flags bit 3 (kind 16's, 0x449d20) */
    /* the virtual delete `push 1; call [vt+4]` at the retail call site `site` (rhost: a retail call gate there) */
    void (*destroy)(gobj *o, uint32_t site);
} gobj_refs;
extern gobj_refs g_gobj;

void *pool_alloc(gpool *p, uint32_t size);   /* FUN_00435d20 … (thiscall, 25 copies; size unused) */
void pool_free(gpool *p, void *o);        /* FUN_00435c70 … (thiscall, 25 copies) */
void actor_kill(gobj *a);                 /* FUN_00448ed0 (thiscall) */
void objs_sweep(void);                    /* FUN_00436500 (cdecl) */
void objs_reset(void);                    /* FUN_00436900 (cdecl) */
