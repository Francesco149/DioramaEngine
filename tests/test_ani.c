/* test_ani.c — the sprite-animation layer (src/ani.c) and the frames' RLE decoders (src/image.c): a hand-made stream
 * through both decoders, the rectangle clears, and a sweep of the user's archives (skipped without the game copy):
 * every name loads, the tables point inside the file, every entry's frames exist, every frame's rectangle fits its
 * texture and decodes (both pixel formats, under ASan) without reading past the file; the A4R4G4B4 palettes are the
 * 32-bit ones' top nibbles. Retail itself: rhost's shadows (ani_load, the lookups, img32_rle) on the corpus. */
#include "t.h"
#include "ani.h"
#include "image.h"
#include "nnk.h"
#include "unpack.h"
#include "system.h"
#include "sysapi.h"
#include "mbcs.h"
#include <stdlib.h>

/* row 0: skip 1, 3 literals (1 2 3), 2 alpha pairs ((0x80, 4) (0x3F, 5)) = 6; row 1: 5 literals (1..5), skip 1 */
static const uint8_t RLE[] = { 0x00, 0x01, 0x80, 0x03, 1, 2, 3, 0x40, 0x02, 0x80, 4, 0x3F, 5,
                               0x80, 0x05, 1, 2, 3, 4, 5, 0x00, 0x01, 0xEE };

TEST(ani_rle32_synthetic)
{
    uint32_t pal[256], px[2 * 8];
    for (int i = 0; i < 256; i++) pal[i] = 0xFF000000u | (uint32_t)i * 0x010203u;
    for (int i = 0; i < 16; i++) px[i] = 0xDEADBEEFu;
    rimage m = { NULL, (uint8_t *)px, 8 * 4, 6, 2, NULL };
    const uint8_t *e = img32_rle(&m, pal, RLE);
    CHECK_EQ(e - RLE, (long)sizeof RLE - 1);
    const uint32_t want[16] = { 0xDEADBEEFu, pal[1], pal[2], pal[3], 0x80FFFFFFu & pal[4], 0x3FFFFFFFu & pal[5], 0xDEADBEEFu, 0xDEADBEEFu,
                                pal[1], pal[2], pal[3], pal[4], pal[5], 0xDEADBEEFu, 0xDEADBEEFu, 0xDEADBEEFu };
    for (int i = 0; i < 16; i++) CHECK_EQ(px[i], want[i]);
}

TEST(ani_rle16_synthetic)
{
    uint32_t pal[256];
    uint16_t px[2 * 8];
    for (int i = 0; i < 256; i++) pal[i] = 0xF000u | (uint32_t)i * 0x011u;
    for (int i = 0; i < 16; i++) px[i] = 0xBEEF;
    rimage m = { NULL, (uint8_t *)px, 8 * 2, 6, 2, NULL };
    const uint8_t *e = img16_rle(&m, pal, RLE);
    CHECK_EQ(e - RLE, (long)sizeof RLE - 1);
    const uint16_t want[16] = { 0xBEEF, (uint16_t)pal[1], (uint16_t)pal[2], (uint16_t)pal[3], (uint16_t)(0x8000 | (pal[4] & 0xFFF)),
                                (uint16_t)(0x3000 | (pal[5] & 0xFFF)), 0xBEEF, 0xBEEF,
                                (uint16_t)pal[1], (uint16_t)pal[2], (uint16_t)pal[3], (uint16_t)pal[4], (uint16_t)pal[5], 0xBEEF, 0xBEEF, 0xBEEF };
    for (int i = 0; i < 16; i++) CHECK_EQ(px[i], want[i]);
}

TEST(ani_clear)
{
    uint32_t px[4 * 4];
    uint16_t hx[4 * 4];
    for (int i = 0; i < 16; i++) { px[i] = 0xFFFFFFFFu; hx[i] = 0xFFFF; }
    rimage m = { NULL, (uint8_t *)px, 16, 4, 4, NULL };
    const int32_t r[4] = { 1, 1, 3, 4 };
    img32_clear(&m, r);
    for (int y = 0; y < 4; y++)
        for (int x = 0; x < 4; x++) CHECK_EQ(px[4 * y + x], (y >= 1 && x >= 1 && x < 3) ? 0u : 0xFFFFFFFFu);
    const int32_t empty[4] = { 2, 0, 2, 4 };
    img32_clear(&m, empty);
    CHECK_EQ(px[2], 0xFFFFFFFFu);
    rimage h = { NULL, (uint8_t *)hx, 8, 4, 4, NULL };
    img16_clear(&h, NULL);
    for (int i = 0; i < 16; i++) CHECK_EQ(hx[i], 0);
}

static uint32_t s_last_new;
static void *new_capture(uint32_t n) { s_last_new = n; return malloc(n ? n : 1); }

static int mount_all(nnk_vfs *v)
{
    const char *g = t_game_dir();
    if (!g) return 0;
    char base[80];
    snprintf(base, sizeof base, "%s/release/", g);
    memset(v, 0, sizeof *v);
    for (int i = 0; i < NNK_MAX_SLOTS; i++) v->slot[i].file = INVALID_HANDLE_VALUE;
    if (nnk_mount_base(v, base, 0) < 0) return -1;
    if (nnk_mount_overlay(v, "data_1201", 0) < 0) return -1;
    if (nnk_mount_overlay(v, "data_a00", 0) < 0) return -1;
    if (nnk_mount_overlay(v, "data_us", 0) < 0) return -1;
    return 1;
}

TEST(ani_data_sweep)
{
    nnk_vfs v;
    int m = mount_all(&v);
    if (!m) SKIP("no game data ($DIORAMA_GAME)");
    CHECK_EQ(m, 1);
    mbcs_init(1252);
    const uint32_t cap = 16u << 20;
    uint8_t *block = malloc(cap);
    g_scratch = block; g_scratch_cap = cap; g_scratch_owner = NULL;
    const sysapi_t sv = g_sys;
    g_sys.new_arr = new_capture;
    static ani_file tab[ANI_N];
    uint8_t lowreso = 0, tex32 = 1;
    const ani_refs rv = g_ani;
    g_ani = (ani_refs){ tab, &lowreso, &tex32, ani_load };
    uint32_t nent = 0, nframe = 0, npaired = 0, nface = 0, nface256 = 0, nmissing = 0, nempty = 0, nnozero = 0;
    uint64_t npix = 0;
    uint32_t *p32 = malloc(256u << 10);                     /* the 32-bit palettes, for the A4R4G4B4 pass */
    for (int32_t id = 0; id < ANI_N; id++) {
        for (int pass = 0; pass < 2; pass++) {
            ani_file *f = &tab[id];
            memset(f, 0, sizeof *f);
            f->id = -1;
            tex32 = pass == 0;
            s_last_new = 0;
            const int32_t r = ani_load(f, id);
            CHECK_EQ(g_scratch_owner, NULL);
            if (r == (int32_t)0x80FF0009u) {                   /* no such entry: retail would throw (ani_dat.cpp 429) */
                if (pass == 0) { nmissing++; printf("  missing: %s\n", ani_names[id]); }
                continue;
            }
            CHECK_EQ(r, 0);
            const uint32_t size = s_last_new;
            const ani_hdr *h = (const ani_hdr *)f->data;
            CHECK_EQ(h->version, ANI_VERSION);
            CHECK_EQ(f->id, id);
            CHECK(f->pix - f->data <= (long)size);
            CHECK(h->nent > 0 && h->nframe > 0 && h->npal > 0 && h->tex_w > 0 && h->tex_h > 0);
            int32_t z = -1;                                     /* the first id-0 entry; none: ent0 keeps its 0 */
            for (uint32_t i = 0; i < h->nent && z < 0; i++) if (f->ent[i].id == 0) z = (int32_t)i;
            CHECK_EQ(f->ent0, z < 0 ? 0 : z);
            nnozero += pass == 0 && z < 0;
            for (uint32_t i = 0; i < h->nent; i++) {
                const ani_ent *e = &f->ent[i];
                CHECK(e->ndir > 0 && e->nframe > 0);
                const uint32_t last = ani_frame_index(f, e->id, e->ndir - 1, e->nframe - 1);
                CHECK_EQ(ani_find(f, e->id)->id, e->id);                 /* duplicate ids: the first */
                CHECK(last + ((h->flags & 1) ? 1 : 0) < h->nframe);
            }
            const size_t bpp = tex32 ? 4 : 2;
            uint8_t *tex = malloc((size_t)h->tex_w * h->tex_h * bpp);
            for (uint32_t k = 0; k < h->nframe; k++) {
                const ani_frame *fr = &f->frame[k];
                CHECK(fr->x0 <= fr->x1 && fr->x1 <= h->tex_w && fr->y0 <= fr->y1 && fr->y1 <= h->tex_h);
                CHECK(fr->pal < h->npal);
                const uint32_t streams = size - (uint32_t)(f->pix - f->data);
                CHECK(fr->x0 == fr->x1 || fr->y0 == fr->y1 ? fr->data <= streams : fr->data < streams);   /* empty: may sit at the end */
                nempty += pass == 0 && (fr->x0 == fr->x1 || fr->y0 == fr->y1);
                rimage im = { NULL, tex + ((size_t)fr->y0 * h->tex_w + fr->x0) * bpp, (int32_t)(h->tex_w * bpp),
                              fr->x1 - fr->x0, fr->y1 - fr->y0, NULL };
                const uint32_t *pal = (const uint32_t *)((const uint8_t *)f->pal + ((uint32_t)fr->pal << 10));
                const uint8_t *e = tex32 ? img32_rle(&im, pal, f->pix + fr->data) : img16_rle(&im, pal, f->pix + fr->data);
                CHECK(e <= f->data + size);
                if (pass == 0) npix += (uint64_t)im.w * im.h;
            }
            free(tex);
            if (pass == 0) {
                nent += h->nent; nframe += h->nframe; npaired += (h->flags & 1) != 0;
                nface += ani_names[id][0] == 'f'; nface256 += ani_names[id][0] == 'f' && h->tex_w == 256 && h->tex_h == 128;
                CHECK(h->npal <= 256);
                memcpy(p32, f->pal, h->npal << 10);
            } else {
                for (uint32_t i = 0; i < h->npal << 8; i++) {
                    const uint32_t c = p32[i];
                    CHECK_EQ(f->pal[i], 0xF000u | (c >> 12 & 0xF00u) | (c >> 8 & 0xF0u) | (c >> 4 & 0xFu));
                }
            }
            free(f->data);
        }
    }
    printf("  %d archives (%u not shipped, %u without an id-0 entry): %u entries, %u frames (%u empty, %llu pixels), %u paired; faces (f*) 256x128: %u of %u\n",
           ANI_N, nmissing, nnozero, nent, nframe, nempty, (unsigned long long)npix, npaired, nface256, nface);
    free(p32);
    g_ani = rv;
    g_sys = sv;
    g_scratch = NULL; g_scratch_cap = 0;
    free(block);
    nnk_release(&v);
}
