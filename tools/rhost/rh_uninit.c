/* rh_uninit.c — uninitialized-read fixes (OpenSummoners origin: its quirk #123 `uninit-fix`).
 *
 * Retail copies a few uninitialized stack bytes into state or into the D3D stream. Under rhost the
 * garbage is retail's own (deterministic) — but it depends on what ran at that stack depth before,
 * so it differs between a pure run and one where port code ran instead of a retail function, or
 * where a port function calls retail code (draw callbacks under the port's flush run on the hook
 * stack: different stack addresses in the garbage). Each site below zeroes exactly the bytes retail
 * leaves uninitialized, in EVERY run (pure included: the corpus is blessed with them), so pure and
 * hybrid runs are comparable. The bytes carry no meaning in retail (engine quirks #10, #14, #15, #65, #71).
 * --no-uninit-fix keeps raw retail behaviour. Every site checks the original bytes first. */
#include "rhost.h"

typedef struct {
    const char *ed, *what;
    uint32_t va;
    uint8_t len;                         /* bytes replaced at va */
    uint8_t orig[12];
    uint8_t patch[12];                   /* in place (stub_len == 0) */
    uint8_t stub[24], stub_len;          /* or: jmp to a stub = these bytes + the original ones + jmp back */
} uninit_site;

static const uninit_site SITES[] = {
    /* quirk #10: FUN_00437d30 zeroes an 84-byte local (3 vertices) and uploads 4: zero all 112 */
    { "dx9", "437d30 4th vertex", 0x437d61u, 2, { 0x6A, 0x54 }, { 0x6A, 0x70 }, { 0 }, 0 },
    /* quirk #14: zlib 1.1 huft_build (FUN_004f4720, the archive inflater's table builder) stores its
     * 8-byte local `r` whole, but never writes the upper half of r.word (pad): zero it after the
     * prologue (ESP is constant from here; r at [esp+0x34]) */
    { "dx9", "huft_build r.pad", 0x4f473au, 8, { 0x89, 0x6C, 0x24, 0x50, 0x89, 0x6C, 0x24, 0x54 }, { 0 },
      { 0x66, 0xC7, 0x44, 0x24, 0x36, 0x00, 0x00 }, 7 },   /* mov word [esp+0x36],0 */
    /* quirk #15: FUN_004dccd0 (the resource cache's load-by-name) builds a 136-byte record on the
     * stack — +8 type byte, +9 flag byte, +0xA..+0xB padding never written — and push_back copies it
     * whole (0x4dcb70): zero the padding where the two bytes are stored ([esp+0x30] here) */
    { "dx9", "4dccd0 record padding", 0x4dce02u, 8, { 0x88, 0x4C, 0x24, 0x30, 0x89, 0x54, 0x24, 0x34 }, { 0 },
      { 0x66, 0xC7, 0x44, 0x24, 0x32, 0x00, 0x00 }, 7 },   /* mov word [esp+0x32],0 */
    /* quirk #15, the tail: the same record's +0x60..+0x87 — the texture loader 0x4de6e0 zeroes
     * +0x60..+0x7B only, the model loader 0x4e7ff0 none of it: widen the name's memset (+0x10, 0x50
     * bytes, before either loader runs) to the record's end */
    { "dx9", "4dccd0 record tail", 0x4dcdf0u, 2, { 0x6A, 0x50 }, { 0x6A, 0x78 }, { 0 }, 0 },
    /* quirk #65: FUN_00498940 (a map start's entrance record: new game, load, demo, time attack) writes
     * +0xC, +0x10, +0x14 (one byte) of its 100-byte local and copies all of it to 0x5796a0: zero the
     * local after `push esi` (local at [esp+4]; edi / ecx / eax kept; the cookie already stored) */
    { "dx9", "498940 entrance record", 0x49894fu, 9, { 0x8B, 0xF1, 0x80, 0xBE, 0xB9, 0x02, 0x00, 0x00, 0x00 }, { 0 },
      { 0x57, 0x51, 0x50, 0x8D, 0x7C, 0x24, 0x10, 0xB9, 0x19, 0x00, 0x00, 0x00, 0x31, 0xC0, 0xF3, 0xAB,
        0x58, 0x59, 0x5F }, 19 },
      /* push edi; push ecx; push eax; lea edi,[esp+0x10]; mov ecx,25; xor eax,eax; rep stosd; pop eax; pop ecx; pop edi */
    /* quirk #71: FUN_004da020 (the lights into a world's object space) inverts the world into its 64-byte local
     * [esp+0x20]; D3DXMatrixInverse leaves it unwritten on a singular / NaN matrix (returns NULL), and c19 / c22 are
     * then transformed from stack garbage: zero the local after the prologue (eax / ecx / edi kept) */
    { "dx9", "4da020 inverse local", 0x4da029u, 6, { 0x8B, 0x45, 0x08, 0x50, 0x6A, 0x00 }, { 0 },
      { 0x57, 0x51, 0x50, 0x8D, 0x7C, 0x24, 0x2C, 0xB9, 0x10, 0x00, 0x00, 0x00, 0x31, 0xC0, 0xF3, 0xAB,
        0x58, 0x59, 0x5F }, 19 },
      /* push edi; push ecx; push eax; lea edi,[esp+0x2c]; mov ecx,16; xor eax,eax; rep stosd; pop eax; pop ecx; pop edi */
};

int rh_uninit_install(void)
{
    int n = 0;
    for (size_t i = 0; i < sizeof SITES / sizeof *SITES; i++) {
        const uninit_site *s = &SITES[i];
        if (strcmp(s->ed, g_ed->tag)) continue;
        uint8_t *q = (uint8_t *)(uintptr_t)s->va;
        if (memcmp(q, s->orig, s->len)) { rh_log("uninit-fix: %s @%08x: bytes differ — skipped\n", s->what, s->va); continue; }
        if (!s->stub_len) {
            memcpy(q, s->patch, s->len);
        } else {
            uint8_t code[40], *o = code;
            memcpy(o, s->stub, s->stub_len); o += s->stub_len;
            memcpy(o, s->orig, s->len); o += s->len;
            *o++ = 0xE9; o += 4;                                  /* jmp va + len (fixed up below) */
            uint8_t *c = rh_fixed_code(code, (size_t)(o - code));
            *(int32_t *)(c + (o - code) - 4) = (int32_t)(s->va + s->len - ((uint32_t)(uintptr_t)c + (uint32_t)(o - code)));
            q[0] = 0xE9;
            *(int32_t *)(q + 1) = (int32_t)((uint32_t)(uintptr_t)c - (s->va + 5));
            for (int k = 5; k < s->len; k++) q[k] = 0x90;
        }
        n++;
    }
    return n;
}
