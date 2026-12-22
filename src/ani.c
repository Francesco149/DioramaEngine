/* ani.c — the sprite-animation archives. See ani.h. */
#include "ani.h"
#include "unpack.h"
#include "system.h"
#include "sysapi.h"
#include "rterror.h"
#include <stdio.h>
#include <string.h>
#ifdef DE_GAME_YSF
#include "retail_data.h"
#endif

static ani_file s_tab[ANI_N];
static uint8_t s_lowreso, s_tex32;
ani_refs g_ani = { s_tab, &s_lowreso, &s_tex32, ani_load };
static void *ld_unpack(void *u, const char *name) { return unpack_load((unpack_buf *)u, name); }
ani_calls g_ani_calls = { ld_unpack };

/* .data 0x557000: the archives' names by id (data\ani\NAME.aia) */
#ifdef DE_GAME_YSF
RETAIL_GLOBAL_PTRS(0x557000, const char *const, ani_names, [ANI_N]) = { 0 };   /* 0x58e490: retail's own */
#define ANI_GET_LINE 453
#else
#define ANI_GET_LINE 429
const char *const ani_names[ANI_N] = {
    "c_000", "c_010", "c_020", "c_030", "c_040", "c_050", "m_000", "m_010", "m_020", "m_030",
    "m_040", "m_050", "m_099", "c_101", "c_110", "c_111", "c_112", "c_113", "m_100", "m_110",
    "m_120", "m_130", "m_140", "m_150", "m_160", "m_170", "m_180", "m_190", "m_200", "m_210",
    "m_220", "m_230", "m_240", "m_250", "m_260", "m_270", "m_280", "m_290", "m_300", "m_310",
    "m_320", "m_330", "m_340", "m_350", "m_360", "m_370", "m_380", "m_390", "m_400", "m_410",
    "m_420", "m_430", "m_440", "m_450", "m_460", "m_470", "m_480", "m_490", "m_500", "m_510",
    "m_520", "m_530", "m_540", "m_550", "m_560", "m_570", "m_580", "m_590", "m_600", "m_610",
    "m_620", "m_630", "m_640", "m_650", "m_660", "m_670", "m_680", "m_690", "m_700", "m_710",
    "m_720", "m_730", "m_740", "m_750", "m_760", "m_770", "m_780", "m_790", "c_120", "c_121",
    "c_122", "c_131", "c_132", "c_133", "c_200", "c_210", "c_220", "c_230", "c_240", "c_250",
    "c_260", "c_270", "c_280", "c_290", "c_300", "c_310", "c_320", "c_330", "c_340", "c_350",
    "c_360", "c_370", "c_380", "c_390", "c_400", "c_410", "c_420", "c_430", "c_440", "c_450",
    "c_460", "c_470", "c_480", "c_490", "c_500", "c_510", "c_520", "c_530", "c_540", "c_550",
    "c_560", "c_570", "c_580", "c_590", "c_600", "c_610", "c_620", "c_630", "c_640", "c_650",
    "c_660", "c_670", "c_680", "c_690", "c_700", "c_710", "c_720", "c_730", "c_740", "c_750",
    "c_760", "c_770", "c_780", "c_790", "f200", "f210", "f220", "f230", "f240", "f250",
    "f260", "f270", "f280", "f290", "f300", "f310", "f320", "f330", "f340", "f350",
    "f360", "f370", "f380", "f390", "f400", "f410", "f420", "f430", "f440", "f450",
    "f460", "f470", "f480", "f490", "f500", "f510", "f520", "f530", "f540", "f550",
    "f560", "f570", "f580", "f590", "f600", "f610", "f620", "f630", "f640", "f650",
    "f660", "f670", "f680", "f690", "f700", "f710", "f720", "f730", "f740", "f750",
    "f760", "f770", "f780", "f790", "m_691", "m_692", "c_800", "c_810", "c_820", "c_830",
    "c_840", "c_850", "c_860", "c_870", "c_880", "c_890", "c_900", "c_910", "c_920", "c_930",
    "c_940", "c_950", "c_960", "c_970", "c_980", "c_990", "m_681", "m_682", "f800",
};
#endif

/* FUN_00401cd0 / YSF_00401000: archive `id`, loaded on first use (a failed load throws, line 429); archive 48's frames get
 * unk_08 = 0.3 and archive 42's unk_14 = −20 right after their load (Felghana: neither). Marks it used. */
ani_file *ani_get(int32_t id)
{
    ani_file *f = &g_ani.tab[id];
    if (!f->data) {
        const int32_t r = g_ani.load(f, id);
        if (r < 0) {
            char msg[300];
            rt_format(msg, sizeof msg, r, ani_names[id], 0);           /* 0x4c3f70 */
            rt_throw(ANI_GET_LINE, ".\\gfx\\ani_dat.cpp", msg);
        }
#ifndef DE_GAME_YSF
        if (id == 48) {
            const int32_t n = (int32_t)((const ani_hdr *)g_ani.tab[48].data)->nframe;
            for (int32_t k = 0; k < n; k++) g_ani.tab[48].frame[k].unk_08 = 0.3f;   /* flt_52BE3C */
        } else if (id == 42) {
            const int32_t n = (int32_t)((const ani_hdr *)g_ani.tab[42].data)->nframe;
            for (int32_t k = 0; k < n; k++) g_ani.tab[42].frame[k].unk_14 = -20.0f; /* flt_52BE38 */
        }
#endif
    }
    f->used = 1;
    return f;
}

/* FUN_00401540 / YSF_004011a0: unpack the file into a new[] block (from the scratch block) and point the tables into it: 0, or
 * 0x80FF0009 (no such entry) / 0x80FF0003 (version not 0x140; the block stays). The fallback entry: the first with
 * id 0 (none: ent0 unchanged). Without 32-bit textures every palette dword becomes A4R4G4B4 (alpha F, the top
 * nibble of each channel). Retail also constructs and destroys an unopened File object (vtbl_File, handle −1). */
int32_t ani_load(ani_file *f, int32_t id)
{
    char name[260], path[260];
    f->id = id;
    if (!*g_ani.lowreso
        || (snprintf(name, sizeof name, "data\\ani\\l\\%s.aia", ani_names[f->id]), path_z(path, name), !file_exists(path, 3))) {
        snprintf(name, sizeof name, "data\\ani\\%s.aia", ani_names[f->id]);
        path_z(path, name);
    }
    unpack_buf u = { NULL, 0 };
    const void *src = g_ani_calls.unpack(&u, path);   /* 0x40163d */
    if (!src) {
        scratch_give(u.data);
        return (int32_t)0x80FF0009u;
    }
    f->data = g_sys.new_arr(u.size);
    memcpy(f->data, src, u.size);
    scratch_give(u.data);
    const ani_hdr *h = (const ani_hdr *)f->data;
    if (h->version != ANI_VERSION) {
        scratch_give(u.data);
        return (int32_t)0x80FF0003u;
    }
    f->ent = (ani_ent *)(f->data + 32);
    f->frame = (ani_frame *)((uint8_t *)f->ent + 16 * h->nent);
    f->pal = (uint32_t *)((uint8_t *)f->frame + 32 * h->nframe);
    f->pix = (uint8_t *)f->pal + (h->npal << 10);
    const int32_t nent = (int32_t)h->nent;
    for (int32_t i = 0; i < nent; i++)
        if (f->ent[i].id == 0) { f->ent0 = i; break; }
    if (!*g_ani.tex32) {
        const int32_t n = (int32_t)(h->npal << 8);
        for (int32_t i = 0; i < n; i++) {
            const uint32_t c = f->pal[i];
            f->pal[i] = ((((c & 0xF00000u) | 0xF000000u) >> 4 | (c & 0xF000u)) >> 4 | (c & 0xF0u)) >> 4;
        }
    }
    scratch_give(u.data);
    return 0;
}

/* FUN_004010c0: the unpacked file freed (retail's delete[]), unmarked */
void ani_free(ani_file *f)
{
    if (f->data) {
        g_sys.delete_arr(f->data);
        f->data = 0;
    }
    f->used = 0;
}

/* FUN_004010e0 (Felghana: inlined): the entry with `id`, else the fallback (also when the file has no entries) */
ani_ent *ani_find(ani_file *f, int32_t id)
{
    const int32_t n = (int32_t)((const ani_hdr *)f->data)->nent;
    for (int32_t i = 0; i < n; i++)
        if (f->ent[i].id == id) return &f->ent[i];
    return &f->ent[f->ent0];
}

/* FUN_00401120 / YSF_00401470: the frame index of entry `id`, direction `dir` (wrapped: dir % ndir once dir ≥ ndir) and frame `k`
 * (clamped to the last); paired files (flags bit 0) count two frames a step */
uint32_t ani_frame_index(ani_file *f, int32_t id, uint32_t dir, uint32_t k)
{
    const ani_ent *e = ani_find(f, id);
    if (dir >= e->ndir) dir %= e->ndir;
    if (k >= e->nframe) k = e->nframe - 1;
    const uint32_t n = e->nframe * dir;
    if (((const ani_hdr *)f->data)->flags & 1) return e->first + 2 * (n + k);
    return n + e->first + k;
}
