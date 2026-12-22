/* nnk.h — the archive VFS (retail `.\core\nnk_file.cpp`): `.ni` index + `.na` payload,
 * up to 4 overlay slots merged into one hash-sorted table. Format + VAs: docs/formats/archive.md. */
#pragma once
#include <stdint.h>
#include "win32.h"

#define NNK_SEED 0x7C53F961u            /* index cipher seed (FUN_004d2d80) */
#define NNK_MAX_SLOTS 4
#ifdef DE_GAME_YSF
#define NNK_SLOT_SHIFT 31               /* a record's slot: one bit (0x5172d5), the overlay's records get it set (0x516c24) */
#define NNK_SLOT_BITS(slot) 0x80000000u
#define NNK_LINE_NI 268                 /* nnk_file.cpp's lines in the errors */
#define NNK_LINE_NA 283
#else
#define NNK_SLOT_SHIFT 30
#define NNK_SLOT_BITS(slot) ((slot) << 30)
#define NNK_LINE_NI 261
#define NNK_LINE_NA 276
#endif
#define NNK_NAME_MAX 80                 /* lookup's stack buffers (FUN_004d36e0) */

/* status codes retail returns */
#define NNK_E_FAIL     ((int32_t)0x80004005)
#define NNK_E_NOTFOUND ((int32_t)0x80FF0009)
#define NNK_E_READ     ((int32_t)0x80FF000A)
#define NNK_E_SEEK     ((int32_t)0x80FF000C)

typedef struct nnk_rec {
    uint32_t hash;      /* +0 FUN_004d2d30(name); table sorted ascending */
    uint32_t size;      /* +4 bytes in the .na */
    uint32_t offset;    /* +8 bits 0-29 offset, 30-31 slot */
    uint32_t name;      /* +C offset into the name pool */
} nnk_rec;

typedef struct nnk_slot {
    HANDLE file;        /* +0 the .na (INVALID_HANDLE_VALUE when closed) */
    HANDLE mapping;     /* +4 */
    void *view;         /* +8 MapViewOfFile, or NULL: read through the handle */
    uint32_t flags;     /* +C CreateFileA flags (bit 30 = overlapped reads) */
} nnk_slot;

/* retail object: the static at 0x5dac28 (dx9) */
typedef struct nnk_vfs {
    uint8_t unk_000[260];               /* +0 not touched by the archive code */
    nnk_slot slot[NNK_MAX_SLOTS];       /* +260 */
    nnk_rec *tab;                       /* +324 */
    char *names;                        /* +328 */
    uint32_t count;                     /* +332 */
    uint32_t names_size;                /* +336 */
    char base[80];                      /* +340 base dir (copied unbounded in retail) */
    uint32_t nslots;                    /* +420 */
    uint32_t unk_1a8[2];                /* +424 set by the constructor 0x4d33a0 (gminit.c) */
} nnk_vfs;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(nnk_slot) == 16, "nnk_slot");
_Static_assert(__builtin_offsetof(nnk_vfs, slot) == 260, "nnk_vfs.slot");
_Static_assert(__builtin_offsetof(nnk_vfs, tab) == 324, "nnk_vfs.tab");
_Static_assert(__builtin_offsetof(nnk_vfs, base) == 340, "nnk_vfs.base");
_Static_assert(__builtin_offsetof(nnk_vfs, nslots) == 420, "nnk_vfs.nslots");
#endif

/* a file handle on the VFS (FUN_004d31e0 resets it) */
typedef struct nnk_file {
    nnk_rec *e;
    uint32_t pos;
} nnk_file;

/* retail globals, behind pointers so tools/rhost can bind them to retail's */
#ifdef DE_GAME_YSF
nnk_vfs *nnk_vfs_init(nnk_vfs *v);        /* YSF_00516850 (a static initializer) */
void nnk_file_clear(uint32_t *f);         /* YSF_00517290 */
#endif
extern nnk_vfs **g_nnk;                 /* DAT_005db118 the mounted VFS (nnk_open / nnk_read) */
extern uint32_t *g_nnk_read_since_yield; /* DAT_005db110 bytes read since the last yield (quirk #3) */

/* every Win32 call one field per retail call site (defaults: the APIs; tools/rhost binds retail's IAT slots — rh_files.c's
 * hermetic overrides); heap blocks through sysapi.h g_sys (retail's new[] / delete[] under rhost) */
typedef struct nnk_calls {
    __typeof__(&CreateFileA) li_open;                 /* 0x4d2dcf → [0x52b224] CreateFileA (the .ni; SEQUENTIAL_SCAN) */
    __typeof__(&GetFileSize) li_size;                 /* 0x4d2dfb → [0x52b07c] GetFileSize */
    __typeof__(&ReadFile) li_read;                    /* 0x4d2e20 → [0x52b084] ReadFile */
    __typeof__(&CloseHandle) li_close;                /* 0x4d2e27 → [0x52b240] CloseHandle */
    __typeof__(&CreateFileA) so_open;                 /* 0x4d3050 → [0x52b224] CreateFileA (the .na) */
    __typeof__(&CreateFileMappingA) so_map;           /* 0x4d307a → [0x52b1f4] CreateFileMappingA */
    __typeof__(&MapViewOfFile) so_view;               /* 0x4d3090 → [0x52b1f8] MapViewOfFile */
    __typeof__(&UnmapViewOfFile) rl_unmap;            /* 0x4d3128 → [0x52b1fc] UnmapViewOfFile */
    __typeof__(&CloseHandle) rl_close_map;            /* 0x4d3138 → [0x52b240] CloseHandle (the mapping) */
    __typeof__(&CloseHandle) rl_close_file;           /* 0x4d3147 → [0x52b240] CloseHandle (the .na) */
#ifdef _WIN32
    __typeof__(&ReadFileEx) rd_readex;                /* 0x4d32e6 → [0x52b088] ReadFileEx (the routine: rd_done) */
    __typeof__(&SleepEx) rd_wait;                     /* 0x4d32f4 → [0x52b20c] SleepEx (INFINITE, TRUE) */
    LPOVERLAPPED_COMPLETION_ROUTINE rd_done;          /* .text 0x4c1a80 (gfile.c file_done) */
    __typeof__(&SleepEx) rd_yield;                    /* 0x4d3372 → [0x52b20c] SleepEx (1, TRUE) */
#endif
    __typeof__(&SetFilePointer) rd_seek;              /* 0x4d3308 → [0x52b080] SetFilePointer */
    __typeof__(&ReadFile) rd_read;                    /* 0x4d3335 → [0x52b084] ReadFile */
} nnk_calls;
extern nnk_calls g_nnk_calls;
extern const uint32_t *g_nnk_os_index;  /* DAT_005dac1c the OS index (system.h g_os_index): ≥ 0xB overlapped .na reads */

void nnk_decrypt(uint32_t seed, uint8_t *p, uint8_t *end);                       /* FUN_004e5b00 */
void nnk_encrypt(uint32_t seed, uint8_t *p, uint8_t *end);                       /* FUN_004e5070 */
uint32_t nnk_hash(const char *s);                                                /* FUN_004d2d30 */
char *nnk_collapse(const char *src, char *dst);                                  /* FUN_004d3660 */
int32_t nnk_load_index(const char *path, nnk_rec **tab, char **names,
                       uint32_t *count, uint32_t *names_size);                   /* FUN_004d2d80 */
int32_t nnk_slot_open(nnk_slot *s, const char *path, uint32_t map);              /* FUN_004d3020 */
int32_t nnk_mount_base(nnk_vfs *v, const char *base, uint32_t map);              /* FUN_004d3450 */
int32_t nnk_mount_overlay(nnk_vfs *v, const char *name, uint32_t map);           /* FUN_004d3850 */
nnk_rec *nnk_find(nnk_vfs *v, const char *name);                                 /* FUN_004d36e0 */
int nnk_cmp_hash(const void *a, const void *b);                                  /* FUN_004d2f40: the qsort order */
void nnk_grow(nnk_vfs *v, uint32_t n, uint32_t nbytes);                          /* FUN_004d2f50 */
void nnk_release(nnk_vfs *v);                                                    /* FUN_004d30f0 */
int32_t nnk_open(nnk_file *f, const char *name);                                 /* FUN_004d3820 */
int32_t nnk_read(nnk_file *f, void *buf, uint32_t n, int32_t *got);              /* FUN_004d3240 */
