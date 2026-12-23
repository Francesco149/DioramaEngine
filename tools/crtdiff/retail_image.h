/* retail_image.h — the user's exe mapped at its image base (0x400000) inside a test process, on Windows and wine alike.
 * The range is a hole in this program's own .bss, linked at 0x100000 without ASLR (as tools/rhost/build.sh does it): asking
 * VirtualAlloc for it fails under wine, whose loader puts a file view at 0x3c0000 before main. Include in one file only,
 * before every other .bss object of size: retail_map checks that the hole covers the image. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t g_hole[0x700000] __attribute__((aligned(4096)));

static int map_exe(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *d = malloc((size_t)n);
    if (fread(d, 1, (size_t)n, f) != (size_t)n) return -1;
    fclose(f);
    const uint32_t pe = *(uint32_t *)(d + 0x3c);
    const uint16_t nsec = *(uint16_t *)(d + pe + 6), opt = *(uint16_t *)(d + pe + 20);
    const uint32_t base = *(uint32_t *)(d + pe + 24 + 28), size = *(uint32_t *)(d + pe + 24 + 56);
    if (base != 0x400000u) return -2;
    uint8_t *img = (uint8_t *)(uintptr_t)base;
    if (img < g_hole || img + size > g_hole + sizeof g_hole) {
        fprintf(stderr, "hole %p + %x does not cover %x + %x\n", (void *)g_hole, (unsigned)sizeof g_hole, base, size);
        return -3;
    }
    DWORD old;
    if (!VirtualProtect(img, size, PAGE_EXECUTE_READWRITE, &old)) return -4;
    memcpy(img, d, 0x1000);
    for (int i = 0; i < nsec; i++) {
        const uint8_t *s = d + pe + 24 + opt + 40 * i;
        const uint32_t vs = *(uint32_t *)(s + 8), va = *(uint32_t *)(s + 12), rs = *(uint32_t *)(s + 16), ra = *(uint32_t *)(s + 20);
        memcpy(img + va, d + ra, rs < vs ? rs : vs);
    }
    free(d);
    return 0;
}
