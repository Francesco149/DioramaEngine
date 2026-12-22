/* gcpu.h — the CPU feature detection system startup 0x4cfcf0 runs first (0x4ed790): CPUID leaves 0, 1, 2, 0x80000000..6
 * and GetSystemInfo into retail's CPU block 0x5e6b50..0x5e6c2a (brand string, vendor, signature, feature flags, cache
 * sizes). Retail globals behind g_gcpu (one retail-layout block); every OS call and every call of the CPUID helper through
 * g_gcpu_calls, one field per retail call site (rhost: the helper's sites gate to retail's 0x4ece20, whose cpuid rhost
 * pins to the reference machine — headless-devices.md §1). Depths: the call instruction's ESP below the function's entry
 * ESP (spdelta.py). */
#pragma once
#include <stdint.h>
#include <windows.h>

#ifdef DE_GAME_YSF
typedef struct gcpu_state {               /* Felghana .bss 0x5bdb58: the same variables, laid out by its linker */
    uint8_t unk_00, has_3dnow_ext, has_3dnow, has_sse2;                  /* 0x5bdb58.. */
    uint8_t unk_04[0x20];
    uint8_t has_sse, has_mmxext, has_tsc, has_cmov;                      /* +0x24 0x5bdb7c */
    char brand[0x30];                     /* +0x28 0x5bdb80 */
    uint8_t unk_58[0x66];
    uint8_t has_mmx, apic_id;             /* +0xbe 0x5bdc16 */
    uint32_t vendor[3];                   /* +0xc0 0x5bdc18 */
    uint8_t vendor_nul, clflush, logical, cores, brand_id, stepping, model, family, type, ext_model, ext_family, unk_d7;   /* +0xcc 0x5bdc24 */
    uint16_t signature;                   /* +0xd8 0x5bdc30 */
    uint8_t unk_da[2];
    uint32_t ext_edx, ext_max, edx1, max_leaf;                           /* +0xdc 0x5bdc34 */
    uint16_t l1d_kb, l1i_kb, trace_k, l2_kb, l3_kb;                      /* +0xec 0x5bdc44 */
} gcpu_state;
_Static_assert(__builtin_offsetof(gcpu_state, brand) == 0x28 && __builtin_offsetof(gcpu_state, vendor) == 0xc0 && __builtin_offsetof(gcpu_state, signature) == 0xd8 &&
               __builtin_offsetof(gcpu_state, max_leaf) == 0xe8 && __builtin_offsetof(gcpu_state, l3_kb) == 0xf4, "gcpu_state");
#else
typedef struct gcpu_state {               /* retail .bss 0x5e6b50 (nothing else references 0x5e6b50..0x5e6c2b) */
    char brand[0x30];                     /* +0x00 0x5e6b50 non-Intel: leaves 0x80000002..4 (no terminator written: 0x5e6b80
                                           * is never written); Intel: the brand-index name, NUL-terminated ("" for 0) */
    uint8_t unk_30[0x66];                 /* +0x30 0x5e6b80..0x5e6be5: no references */
    uint8_t has_3dnow_ext;                /* +0x96 0x5e6be6 ext EDX bit 30 */
    uint8_t has_3dnow;                    /* +0x97 0x5e6be7 ext EDX bit 31 */
    uint32_t vendor[3];                   /* +0x98 0x5e6be8 leaf 0 EBX, EDX, ECX ("GenuineIntel", "AuthenticAMD", …) */
    uint8_t vendor_nul;                   /* +0xa4 0x5e6bf4 never written: the vendor's terminator for the inlined strcmps */
    uint8_t has_sse2;                     /* +0xa5 0x5e6bf5 leaf 1 EDX bit 26 */
    uint8_t has_sse;                      /* +0xa6 0x5e6bf6 leaf 1 EDX bit 25 (read: 0x4e2e50 / 0x4e2e80, the sqrt dispatch) */
    uint8_t has_mmxext;                   /* +0xa7 0x5e6bf7 SSE, or ext EDX bit 22 (AMD's MMX extensions) */
    uint8_t has_tsc;                      /* +0xa8 0x5e6bf8 leaf 1 EDX bit 4 */
    uint8_t has_cmov;                     /* +0xa9 0x5e6bf9 leaf 1 EDX bit 15 */
    uint8_t has_mmx;                      /* +0xaa 0x5e6bfa leaf 1 EDX bit 23 */
    uint8_t apic_id;                      /* +0xab 0x5e6bfb leaf 1 EBX >> 24 (only with HTT, bit 28) */
    uint8_t clflush;                      /* +0xac 0x5e6bfc (leaf 1 EBX bits 8..15) · 8, mod 256 (only with CLFSH, bit 19) */
    uint8_t logical;                      /* +0xad 0x5e6bfd 1; with HTT leaf 1 EBX bits 16..23 */
    uint8_t cores;                        /* +0xae 0x5e6bfe (uint8) dwNumberOfProcessors; with HTT / logical (idiv) */
    uint8_t brand_id;                     /* +0xaf 0x5e6bff leaf 1 EBX bits 0..7 */
    uint8_t stepping;                     /* +0xb0 0x5e6c00 leaf 1 EAX bits 0..3 */
    uint8_t model;                        /* +0xb1 0x5e6c01 bits 4..7 */
    uint8_t family;                       /* +0xb2 0x5e6c02 bits 8..11 */
    uint8_t type;                         /* +0xb3 0x5e6c03 bits 12..13 */
    uint8_t ext_model;                    /* +0xb4 0x5e6c04 bits 16..19 */
    uint8_t ext_family;                   /* +0xb5 0x5e6c05 bits 20..27 */
    uint8_t unk_b6[2];                    /* +0xb6 0x5e6c06: no references */
    uint16_t signature;                   /* +0xb8 0x5e6c08 leaf 1 EAX & 0x3fff */
    uint8_t unk_ba[6];                    /* +0xba 0x5e6c0a: no references */
    uint32_t ext_edx;                     /* +0xc0 0x5e6c10 meant as leaf 0x80000001 EDX, is leaf 0x80000000's EDX (retail
                                           * never runs 0x80000001; AMD: "enti" of the vendor), when its EAX > 0x80000000 */
    uint32_t ext_max;                     /* +0xc4 0x5e6c14 leaf 0x80000000 EAX */
    uint32_t edx1;                        /* +0xc8 0x5e6c18 leaf 1 EDX */
    uint32_t max_leaf;                    /* +0xcc 0x5e6c1c leaf 0 EAX */
    uint16_t l1d_kb;                      /* +0xd0 0x5e6c20 L1 data (leaf 2 descriptors; non-Intel: 0x80000005 / 6 ECX >> 24) */
    uint16_t l1i_kb;                      /* +0xd2 0x5e6c22 L1 code (non-Intel: EDX >> 24) */
    uint16_t trace_k;                     /* +0xd4 0x5e6c24 the trace cache (k µops; leaf 2 only) */
    uint16_t l2_kb;                       /* +0xd6 0x5e6c26 L2 (non-Intel: 0x80000006 ECX >> 16, two vendor exceptions) */
    uint16_t l3_kb;                       /* +0xd8 0x5e6c28 L3 (leaf 2 only) */
} gcpu_state;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(gcpu_state, has_3dnow_ext) == 0x96 && __builtin_offsetof(gcpu_state, vendor) == 0x98 &&
               __builtin_offsetof(gcpu_state, vendor_nul) == 0xa4 && __builtin_offsetof(gcpu_state, brand_id) == 0xaf &&
               __builtin_offsetof(gcpu_state, signature) == 0xb8 && __builtin_offsetof(gcpu_state, ext_edx) == 0xc0 &&
               __builtin_offsetof(gcpu_state, max_leaf) == 0xcc && __builtin_offsetof(gcpu_state, l3_kb) == 0xd8 &&
               sizeof(gcpu_state) == 0xdc, "gcpu_state");   /* ends 0x5e6c2c: dword_5E6C2C (0x4ede50) is the next global */
#endif
#endif

typedef struct gcpu_refs {                /* retail addresses in the comments */
    gcpu_state *s;                        /* 0x5e6b50 */
} gcpu_refs;
extern gcpu_refs g_gcpu;

typedef int32_t (*gcpu_cpuid_fn)(uint32_t out[4], uint32_t leaf);   /* 0x4ece20 (cdecl; EAX = out[0]; clobbers EBX!) */
/* the `cpuid` instruction itself inside 0x4ece20 (the port's own build: the CPU's; rhost: the reference machine's table,
 * as its patch of retail's helper) — ECX 0 */
typedef struct gcpu_hw { void (*cpuid)(uint32_t leaf, uint32_t out[4]); } gcpu_hw;
extern gcpu_hw g_gcpu_hw;
typedef struct gcpu_calls {               /* one per retail call site (rhost: retail call gates) */
    /* 0x4ed790 */
    gcpu_cpuid_fn id_vendor;              /* 0x4ed7b0 → 0x4ece20 (leaf 0; depth 0x44) */
    gcpu_cpuid_fn id_sig;                 /* 0x4ed7f1 → 0x4ece20 (leaf 1; depth 0x44) */
    void (WINAPI *sysinfo)(SYSTEM_INFO *si);   /* 0x4ed8a3 → [0x52b10c] GetSystemInfo (depth 0x40) */
    gcpu_cpuid_fn id_ext;                 /* 0x4ed938 → 0x4ece20 (leaf 0x80000000; depth 0x44) */
    /* 0x4ecea0 */
    gcpu_cpuid_fn id_desc;                /* 0x4ecf0f → 0x4ece20 (leaf 2; depth 0x60) */
    gcpu_cpuid_fn id_l1;                  /* 0x4ed247 → 0x4ece20 (leaf 0x80000005; depth 0x60) */
    gcpu_cpuid_fn id_l2;                  /* 0x4ed27a → 0x4ece20 (leaf 0x80000006; depth 0x60) */
    /* 0x4ed520 */
    gcpu_cpuid_fn id_brand0;              /* 0x4ed6a1 → 0x4ece20 (leaf 0x80000002; depth 0x48) */
    gcpu_cpuid_fn id_brand1;              /* 0x4ed6d5 → 0x4ece20 (leaf 0x80000003; depth 0x48) */
    gcpu_cpuid_fn id_brand2;              /* 0x4ed709 → 0x4ece20 (leaf 0x80000004; depth 0x48) */
} gcpu_calls;
extern gcpu_calls g_gcpu_calls;

uint8_t cpu_has_cpuid(void);              /* FUN_004ecdf0 (AL: EFLAGS.ID toggles; leaves it toggled) */
int32_t cpu_cpuid(uint32_t out[4], uint32_t leaf);   /* FUN_004ece20 (cdecl): out = EAX, EBX, ECX, EDX; EAX */
void cpu_caches(void);                    /* FUN_004ecea0 (EAX junk, unread) */
void cpu_brand(void);                     /* FUN_004ed520 (EAX junk, unread) */
int32_t cpu_detect(void);                 /* FUN_004ed790: −1 no CPUID, 0 otherwise (unread by 0x4cfcf0) */
