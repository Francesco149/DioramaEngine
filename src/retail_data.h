/* retail_data.h — a table the port transcribed from retail's .rdata / .data, read at its retail VA where retail's image
 * is mapped.
 *
 *   RETAIL_STATIC(0x5377d0, const float, s_cos, [256]) = { 1.0f, … };      a file-scope static        
 *   RETAIL_GLOBAL(0x5377d0, const float, g_cos256, [256]) = { 1.0f, … };   a table a header declares extern
 *   RETAIL_STATIC_DECL(0x5377d0, const float, s_cos, [256]);              a static's forward declaration
 *   RETAIL_STATIC_PART(0x531100, 0x100, 0x128, const int8_t, s_cls, [0x140]) = { [0x100] = 1, … };
 *       a static whose transcription is retail's only in bytes [from, to) — the rest is read past retail's object (the
 *       rhost builds read retail's neighbours there, as retail does; the host builds have the literal's zeros)
 *   RETAIL_STATIC_PTRS / RETAIL_GLOBAL_PTRS(0x56a150, const D3DVERTEXELEMENT9 *const, rs_decl_elems, [15]) = { s_decl0, … };
 *       a table of pointers to RETAIL_* tables, retail's own at the VA: under DIORAMA_RHOST its entries are those tables' VAs,
 *       which retail's holds too; the host builds' literal points at their own copies (no registry entry: never byte-equal)
 * The VA is Ys VI's. Felghana's build (DE_GAME_YSF) keeps the line as it is: its module's registry file maps it ("tables":
 * {"0x5377d0": "0x58…"}, tools/rhost/ysf/portreg.py), a table with no mapping stops the link with its name.
 *   YSF_TABLE(0x55c4a0, const int8_t, s_chain, [36]) = { 0, 1, … };       Felghana code only, file or block scope: a table of Felghana's own at its VA
 *       there (no registry entry; the symbol `__yva_<va>` from portreg.py; tools/standalone/check_retail_tables.py --ed ysf compares the literal)
 * RETAIL_*: file scope only (the host form declares the name twice around its registry entry).
 *
 * Host builds (src/Makefile build/diorama.exe, tests/: no retail image) get the literal definition, `static T name dims`
 * / `T name dims`. Under DIORAMA_RHOST (every port object of tools/rhost/build.sh: rhost.exe pure / hybrid / --standalone
 * and the product diorama-standalone.exe — the user's exe is mapped at 0x400000 before the first port instruction) the
 * name is an absolute symbol at the VA instead: references read retail's own bytes (for .data, retail's live object —
 * what the hook glue's binds point at anyway), and the transcription is a dead `static … __rd` the compiler drops at -O2,
 * so the product carries no retail bytes (tools/standalone/prove_no_retail_code.py, check 3).
 *
 * The symbols: a static is `__rva_<va>` (asm label; tools/rhost/build.sh generates the `.set` for every one the objects
 * reference), a global its own C name (`.globl` + `.set` here). The literal must be the bytes retail has at the VA —
 * tools/standalone/check_retail_tables.py compares every RETAIL_* of build/diorama.exe against the user's exe (registry:
 * section .rtab, host Windows builds). `dims` is required (the extern needs a complete type). */
#ifndef DIORAMA_RETAIL_DATA_H
#define DIORAMA_RETAIL_DATA_H
#include <stdint.h>

#define RD_STR_(x) #x
#define RD_STR(x) RD_STR_(x)

#ifdef DIORAMA_RHOST
#ifdef RD_KEEP_LITERALS   /* check_retail_tables.py --ed ysf: the transcription kept, under a name that says the VA */
#define YSF_TABLE(va, T, name, dims) \
    extern T name dims __asm__("__yva_" #va); \
    static const uint32_t name##__rn __asm__("__ylen_" #va) __attribute__((used)) = sizeof name; \
    static T name##__rd dims __asm__("__ylit_" #va) __attribute__((used))
#else
#define YSF_TABLE(va, T, name, dims) \
    extern T name dims __asm__("__yva_" #va); \
    static T name##__rd dims __attribute__((unused))
#endif
#define RETAIL_STATIC_DECL(va, T, name, dims) extern T name dims __asm__("__rva_" #va)
#define RETAIL_STATIC(va, T, name, dims) \
    extern T name dims __asm__("__rva_" #va); \
    static T name##__rd dims __attribute__((unused))
#define RETAIL_STATIC_PART(va, from, to, T, name, dims) RETAIL_STATIC(va, T, name, dims)
#define RETAIL_STATIC_PTRS(va, T, name, dims) RETAIL_STATIC(va, T, name, dims)
#define RETAIL_GLOBAL_PTRS(va, T, name, dims) RETAIL_GLOBAL(va, T, name, dims)
#ifdef DE_GAME_YSF   /* tools/rhost/ysf/portreg.py defines the name at Felghana's VA */
#define RETAIL_GLOBAL(va, T, name, dims) \
    extern T name dims; \
    static T name##__rd dims __attribute__((unused))
#else
#define RETAIL_GLOBAL(va, T, name, dims) \
    __asm__(".globl " RD_STR(__USER_LABEL_PREFIX__) #name "\n\t.set " RD_STR(__USER_LABEL_PREFIX__) #name ", " #va); \
    extern T name dims; \
    static T name##__rd dims __attribute__((unused))
#endif
#else
#define YSF_TABLE(va, T, name, dims) static T name dims
#if defined(_WIN32)
/* the registry check_retail_tables.py reads: { va, our address, size } per table, in section .rtab */
typedef struct { uint32_t va; const void *p; uint32_t n; } retail_tab_entry;
#define RD_REGP_(va, name, from, to) \
    static const retail_tab_entry name##__rtab __attribute__((used, section(".rtab"))) = \
        { (va) + (from), (const char *)&name + (from), (to) - (from) }
#else
#define RD_REGP_(va, name, from, to) struct rd_unused_
#endif
#define RD_REG_(va, name) RD_REGP_(va, name, 0, sizeof name)
#define RETAIL_STATIC_PART(va, from, to, T, name, dims) \
    static T name dims; RD_REGP_(va, name, from, to); static T name dims
#define RETAIL_STATIC_PTRS(va, T, name, dims) static T name dims
#define RETAIL_GLOBAL_PTRS(va, T, name, dims) T name dims
#define RETAIL_STATIC_DECL(va, T, name, dims) static T name dims
#define RETAIL_STATIC(va, T, name, dims) \
    static T name dims; RD_REG_(va, name); static T name dims
#define RETAIL_GLOBAL(va, T, name, dims) \
    extern T name dims; RD_REG_(va, name); T name dims
#endif

#endif
