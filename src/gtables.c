/* gtables.c — the app init's game-table set-up 0x445db0 and the tables it builds. See gtables.h. x87: the bitmap fonts'
 * glyph rects are each built in st0 from `fild` and retail's double constants (.rdata 0x52dd10 1/512, 0x52fbb0 24, 0x52fab0
 * 1/128, 0x52fba8 23/128; 0x52da80 16, 0x52d060 1/256, 0x52ec88 17, 0x52ce60 1/8) and stored as floats; u0 / v0 go through a
 * float stack slot (`fstp dword; fld dword`) before u1 / v1 are summed from them (wf32). Every operand is a small integer
 * times a power of two: exact at any precision. The effect table's distances: atof's st0 stored as a float (`fstp dword`). */
#include "gtables.h"
#include "gfile.h"
#include <mbstring.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "crt.h"
#include "gfade.h"
#include "gsave.h"
#include "gscr_scene.h"
#include "mbcs.h"
#include "nnk.h"
#include "rterror.h"
#include "sysapi.h"
#include "retail_data.h"

static inline float wf32(long double x) { volatile float v = (float)x; return v; }

#ifndef DE_GAME_YSF   /* Felghana: the effect table, its preload, the image names */
/* ---- the port's own build's state (tools/rhost binds every pointer to retail's) ---- */
static gs_effect *s_effects;
static uint32_t s_n_effects;
static uint8_t s_play_effect;
static void *s_ds;
static str_substs s_substs;
static char s_dict[260];
static char s_delim[8] = " \t";
static const uint8_t s_vt_file;
static rbmfont s_timer_font, s_menu_font;
static IDirect3DBaseTexture9 *s_imgtex[0x284];
/* .rdata 0x52fb40 / 0x52fab8: the two fonts' advances (characters 33..131) */
RETAIL_STATIC(0x52fb40, const int8_t, s_w_timer, [99]) = {
    9, 9, 15, 15, 20, 18, 6, 12, 12, 12, 14, 11, 12, 11, 15, 15, 10, 13, 14, 14, 14, 14, 14, 14, 13, 12, 13, 15, 16, 15, 16,
    16, 18, 18, 16, 17, 17, 17, 18, 21, 12, 14, 17, 17, 23, 19, 17, 17, 17, 18, 16, 18, 18, 18, 22, 18, 17, 18, 12, 11, 12,
    13, 17, 9, 14, 15, 13, 15, 13, 14, 15, 15, 10, 13, 15, 10, 21, 16, 13, 17, 14, 13, 13, 12, 15, 16, 19, 15, 16, 15, 13,
    13, 13, 15, 16, 16, 16, 16, 16 };
RETAIL_STATIC(0x52fab8, const int8_t, s_w_menu, [99]) = {
    7, 11, 12, 11, 15, 16, 6, 8, 8, 10, 12, 8, 8, 7, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 7, 8, 12, 12, 12, 10, 14,
    14, 14, 13, 15, 14, 13, 15, 16, 10, 11, 16, 14, 17, 15, 15, 14, 15, 15, 11, 14, 15, 15, 16, 15, 15, 14, 12, 8, 10, 12,
    12, 11, 11, 11, 11, 12, 10, 9, 12, 12, 8, 9, 12, 8, 15, 12, 11, 11, 11, 10, 10, 8, 12, 11, 15, 12, 11, 10, 10, 7, 10,
    11, 13, 13, 13, 13, 13 };
static gentries s_entries;
static gfog s_fog;
static gcams s_cams;
static const uint8_t s_vt_entry, s_vt_zone, s_vt_cam;
static int32_t s_title_map;
static rflash s_flash;
static uint8_t s_bb_format32, s_hires;
static int32_t s_bb_height = 480;
static gt_name s_img[GT_IMG_N], s_model[GT_MODEL_N];
static rmesh_ctx *s_models[GT_MODEL_N];
static pitem s_items[GT_IMG_ICON_N];
static HFONT s_font;
static rtext s_text;
gt_refs g_gt = { &s_effects, &s_n_effects, &s_play_effect, &s_ds, &s_substs, s_dict, s_delim, &s_vt_file, &s_timer_font,
                 &s_menu_font, s_imgtex, s_imgtex + 1, s_w_timer, s_w_menu, &s_entries, &s_fog, &s_cams, &s_vt_entry,
                 &s_vt_zone, &s_vt_cam, &s_title_map, &s_flash, &s_bb_format32, &s_bb_height, &s_hires, s_img, s_model,
                 s_models, s_items, &s_font, &s_text };

/* PORT-DEBT(tables-calls, stub, 0x440c00): the scenario data 0x440c00, the scene list 0x4418f0, the BGM table 0x443390, the
 * records 0x440e90 / 0x441130 / 0x4413e0 / 0x441670, the effect lists 0x427ed0 / 0x42a070 / 0x42fe00, the map change
 * 0x43dcb0, the texture / model caches (0x4de640, 0x4e7f80, 0x4e6870) and the text object 0x4df590 are not ported — the port's
 * own build calls nothing there. GDI: the real imports; the File class: gfile.c */
static void no_call(void) {}
static int32_t no_text(rtext *t, HFONT font, uint32_t w, uint32_t h, uint8_t hires) { return 0; }
static int32_t no_go(int32_t map, int32_t b) { return 0; }
static IDirect3DBaseTexture9 *no_img(const char *path, int32_t kind, int32_t a, int32_t b, void *info, int32_t c) { return 0; }
static rmesh_ctx *no_model(const char *path, int32_t a, int32_t b) { return 0; }
static void no_flags(rmesh_ctx *ctx) {}
GFILE_VIEW(gt_file, gtf)                  /* the File class: gfile.c */
static BOOL del_file(const char *p) { return DeleteFileA(p); }
static BOOL scalable(DWORD hid, const char *fot, const char *ttf, const char *path)
{
    return CreateScalableFontResourceA(hid, fot, ttf, path);
}
static int add_font(const char *fot) { return AddFontResourceA(fot); }
static HFONT create_font(int h, int w, int esc, int orient, int weight, DWORD italic, DWORD under, DWORD strike,
                         DWORD charset, DWORD outprec, DWORD clipprec, DWORD quality, DWORD pitch, const char *face)
{
    return CreateFontA(h, w, esc, orient, weight, italic, under, strike, charset, outprec, clipprec, quality, pitch, face);
}
static void no_token(uint32_t off, uint32_t size) {}
unsigned char *(*g_gt_dict_line)(void);
gt_calls g_gt_calls = { no_call, no_call, no_call, no_call, no_call, no_call, no_call, no_call, no_call, del_file, scalable,
                        add_font, create_font, no_text, no_call, no_go, no_img, no_model, no_flags, gentry_reset, gtf_open,
                        gtf_size, gtf_read, gtf_close, gtf_dtor, game_reset, fog_reset, gcams_reset, no_token, atof, atof };


/* ======================================================================================================================
 * FUN_00445db0: the app init's game tables — the scenario data, the scene list, the BGM and sound effect tables (and the
 * effects' preload), the title's map, the time attack records, the region managers, the new game's state, the fade; the
 * menu icons' image names; the effect meshes, the image textures, the shared models, the effect list; the two bitmap fonts;
 * the GDI font "Felghana" (or MS PGothic) and the menus' text object in it; the effect archives, the text substitutions;
 * then the first map change: the attract map demo6.
 * ==================================================================================================================== */
void game_tables_init(void)
{
    char prefix[260];
    g_gt_calls.scn_data();
    g_gt_calls.scene_list();
    g_gt_calls.bgm_def();
    effect_table_load();
    effect_preload();
    *g_gt.title_map = *(const uint16_t *)map_find("title\\", 1);          /* movzx: the record's +0 word */
    g_gt_calls.rec_ta();
    g_gt_calls.rec_tac();
    g_gt_calls.rec_ta2();
    g_gt_calls.rec_tac2();
    entries_init(g_gt.entries);
    fog_init(g_gt.fog);
    cams_init(g_gt.cams);
    g_gt_calls.reset(0, 0);               /* 0x42f400: its 8 bytes stay pushed over the next call */
    const int32_t demo6 = *(const uint16_t *)map_find("demo6\\", 1);
    flash_reset(g_gt.flash);
    if (*g_gt.bb_format32) sprintf(prefix, "%sz_", "data\\menu\\icon\\");
    else memcpy(prefix, "data\\menu\\icon\\", 16);                         /* four dword moves (with the NUL) */
    gt_name *r = g_gt.img + GT_IMG_ICON;
    for (int32_t i = 0; i < GT_IMG_ICON_N; i++, r++) {
        r->kind = 25;
        sprintf(r->path, "%s%s.dds", prefix, (const char *)&g_gt.items[i] + GT_ITEM_ICON);
    }
    r->kind = 25;
    sprintf(r->path, "%s%s.dds", prefix, "tl_14");
    r++;
    r->kind = 25;
    sprintf(r->path, "%s%s.dds", prefix, "em_05");
    r++;
    r->kind = 25;
    sprintf(r->path, "%s%s.dds", prefix, "sw_04b");
    g_gt_calls.eft_tex();
    img_table_load();
    model_table_load();
    g_gt_calls.eft_list();
    /* the GDI font's cell: 20 (HighResoText: 20 × height / 480, unsigned); its width 0 unless that height is odd, then
     * 8 × height / 480 rounded up to even */
    int32_t w = 0, h = 20;
    if (*g_gt.hires) {
        const uint32_t bh = (uint32_t)*g_gt.bb_height;
        h = (int32_t)(bh * 20u / 480u);
        if (h % 2 != 0) {
            w = (int32_t)(bh * 8u / 480u);
            if (w % 2 != 0) w++;
        }
    }
    timer_font_init(g_gt.timer_font);
    menu_font_init(g_gt.menu_font);
    g_gt_calls.del_file("Release\\im04.fot");
    g_gt_calls.scalable(1, "Release\\im04.fot", "Release\\im04.dt", NULL);
    HFONT f;
    if (g_gt_calls.add_font("Release\\im04.fot"))
        f = g_gt_calls.create_font(h, w, 0, 0, 400, 0, 0, 0, 1, 4, 0x80, 2, 0x32, "Felghana");
    else
        f = g_gt_calls.create_font(h, w, 0, 0, 400, 0, 0, 0, 0x80, 4, 0, 2, 0x32, "MS PGothic");
    *g_gt.font = f;
    g_gt_calls.text_init(g_gt.text, f, 0x200, 0x1e, *g_gt.hires);
    g_gt_calls.effects_sl2();
    text_subst_load();
    g_gt_calls.map_go(demo6, 0);
}

#else
#include "gcache.h"
#include "gmodel.h"
#include "ysf/sound.h"
gt_refs g_gt;
gt_calls g_gt_calls = { .token_out = yfx_token_out, .entry_reset = gentry_reset, .fog_reset = fog_reset, .cams_reset = gcams_reset };
#endif
/* ======================================================================================================================
 * FUN_00443630 / YSF_00427ed0: the sound effect table from data\wave\effect\effectdef.txt (the VFS; RuntimeError g_sound.cpp:107 when
 * missing). Tokens split at " \t\r:/.,-" (strtok; '\n' is no delimiter: a line's first token starts with it); a token
 * starting with ';' comments out the rest of its line (strtok's NUL put back from a pristine copy, then from after the next
 * '\n'), one starting with '\n' starts a new line (likewise put back; tokenizing again after the '\n'). Per line the fields:
 * id, name, 3D (DSBCAPS_CTRL3D | MUTE3DATMAXDISTANCE, always CTRLVOLUME), loop, one voice, voices, preload, 8, +0x10,
 * min / max distance (floats), software, hardware. Records are built in a 512-record scratch (new[] 0xD800, unchecked ids:
 * retail writes wherever the id points), then copied into new[] (max id + 1) records. Then retail's own patch, applied when
 * record 16 lacks GS_FX_ONE (not in Felghana): flags / voices of ~70 fixed records (up to 301 — with a shorter file retail writes past the
 * block).
 * ==================================================================================================================== */
#ifndef DE_GAME_YSF
enum { GT_OR, GT_SET };
static const struct { uint16_t off; uint8_t op, v; } s_fx_patch[] = {   /* 0x443a46..0x443d32, retail's order */
    { 0x8, GT_OR, 0x20 }, { 0x74, GT_OR, 0x40 }, { 0xe0, GT_OR, 0x40 }, { 0x14c, GT_OR, 0x20 }, { 0x1b8, GT_OR, 0x40 },
    { 0x224, GT_OR, 0x40 }, { 0x290, GT_OR, 0x40 }, { 0x2fc, GT_OR, 0x40 }, { 0x368, GT_OR, 0x40 }, { 0x3d4, GT_OR, 0x40 },
    { 0x440, GT_OR, 0x40 }, { 0x4ac, GT_OR, 0x40 }, { 0x518, GT_OR, 0x40 }, { 0x584, GT_OR, 0x40 }, { 0x5f0, GT_OR, 0x40 },
    { 0x65c, GT_OR, 0x40 }, { 0x6c8, GT_OR, 0x44 }, { 0x734, GT_OR, 0x44 }, { 0x7a0, GT_OR, 0x40 }, { 0x1b08, GT_OR, 0x20 },
    { 0x1b74, GT_OR, 0x20 }, { 0x1be0, GT_OR, 0x20 }, { 0x2a38, GT_OR, 0x30 }, { 0x3604, GT_SET, 2 }, { 0x3670, GT_SET, 2 },
    { 0x38f8, GT_SET, 2 }, { 0x3a3c, GT_SET, 2 }, { 0x3c58, GT_SET, 3 }, { 0x3cc4, GT_SET, 3 }, { 0x4388, GT_OR, 0x10 },
    { 0x4c60, GT_SET, 3 }, { 0x4c64, GT_OR, 0x40 }, { 0x5248, GT_SET, 3 }, { 0x524c, GT_OR, 0x40 }, { 0x5cd8, GT_OR, 0x30 },
    { 0x5cd4, GT_SET, 3 }, { 0x5e1c, GT_OR, 0x10 }, { 0x5e88, GT_OR, 0x10 }, { 0x5fc8, GT_SET, 3 }, { 0x6034, GT_SET, 3 },
    { 0x6548, GT_OR, 0x40 }, { 0x65b4, GT_OR, 0x40 }, { 0x6620, GT_OR, 0x40 }, { 0x668c, GT_OR, 0x40 }, { 0x66f8, GT_OR, 0x40 },
    { 0x6764, GT_OR, 0x40 }, { 0x67d0, GT_OR, 0x40 }, { 0x6db8, GT_OR, 0x40 }, { 0x6e24, GT_OR, 0x40 }, { 0x6e90, GT_OR, 0x40 },
    { 0x70ac, GT_OR, 0x40 }, { 0x7258, GT_SET, 2 }, { 0x72c4, GT_SET, 2 }, { 0x78ac, GT_SET, 2 }, { 0x7c78, GT_SET, 2 },
    { 0x7c7c, GT_OR, 0x40 }, { 0x7ce8, GT_OR, 0x40 }, { 0x7d54, GT_OR, 0x40 }, { 0x7dc0, GT_OR, 0x40 }, { 0x7e2c, GT_OR, 0x40 },
    { 0x7e98, GT_OR, 0x40 }, { 0x7f04, GT_OR, 0x40 },
};   /* byte offsets into the table: record off / 0x6C, +4 nvoice (GT_SET), +8 flags (GT_OR) */
#endif

/* the CRT's strtok / atol, VC9's semantics (strtok: one position, here gt_tok_pos — retail's lives in its CRT's per-thread
 * data and stays pointing into the _alloca'd buffer: g_gt_calls.token_out puts retail's value there; atol: spaces, a sign,
 * decimal digits, wrapping) */
#ifdef DE_GAME_YSF
#define GT_FX_LINE 108
#else
#define GT_FX_LINE 107
#endif
static char *gt_tok_pos;
static char *gt_strtok(char *s, const char *delim)
{
    if (!s) s = gt_tok_pos;
    if (!s) return NULL;
    while (*s && strchr(delim, *s)) s++;
    if (!*s) { gt_tok_pos = s; return NULL; }
    char *t = s;
    while (*s && !strchr(delim, *s)) s++;
    if (*s) *s++ = 0;
    gt_tok_pos = s;
    return t;
}
static long gt_atol(const char *p)
{
    while (*p == ' ' || (*p >= '\t' && *p <= '\r')) p++;
    int neg = 0;
    if (*p == '-' || *p == '+') neg = *p++ == '-';
    uint32_t v = 0;
    while (*p >= '0' && *p <= '9') v = v * 10u + (uint32_t)(*p++ - '0');
    return (long)(neg ? 0u - v : v);
}
void effect_table_load(void)
{
    static const char path[] = "data\\wave\\effect\\effectdef.txt";
    static const char delim[] = " \t\r:/.,-";                             /* .rdata 0x530810 */
    nnk_file fh = { 0, 0 };
    const int32_t r = nnk_open(&fh, path);
    if (r < 0) {
        char msg[0x12c];
        rt_format(msg, 0x12c, r, path, 0);                                /* 0x44369b → 0x4c3f70 */
        rt_throw(GT_FX_LINE, ".\\game\\g_sound.cpp", msg);                       /* 0x4436b4 → 0x4c4420, 0x4436d5 → throw */
    }
    const uint32_t size = fh.e ? fh.e->size : 0;
    char buf[size + 1];                                                   /* retail's _alloca (16-byte rounded) */
    nnk_read(&fh, buf, size, NULL);
    buf[size] = 0;
    char copy[size + 1];                                                  /* the pristine copy (byte loop through the NUL) */
    for (uint32_t i = 0;; i++) { copy[i] = buf[i]; if (!buf[i]) break; }
    uint8_t *scratch = g_sys.new_arr(0xd800);                             /* 512 records */
    memset(scratch, 0, 0xd800);
    *g_gt.n_effects = 0;
    int32_t id = 0, field = 0, max = 0;
    char *tok = gt_strtok(buf, delim);
    while (tok) {
        char *next;
        if (*tok == ';') {
            memcpy(tok, copy + (tok - buf), strlen(tok) + 1);
            char *nl = strchr(tok, '\n');
            if (!nl) break;
            next = gt_strtok(nl + 1, delim);
            id = 0;
            field = 0;
        } else if (*tok == '\n') {
            memcpy(tok, copy + (tok - buf), strlen(tok) + 1);
            next = gt_strtok(tok + 1, delim);
            id = 0;
            field = 0;
        } else {
            gs_effect *e = (gs_effect *)(scratch + 0x6c * id);             /* `imul 6Ch` before each case's call */
            uint32_t *fl = &e->flags;                                     /* cases 3, 4, 6, 7, 11, 12: taken before the call */
            switch (field++) {
            case 0:
                id = (int32_t)gt_atol(tok);                                  /* 0x4f6bda */
                if (max <= id) max = id;
                ((gs_effect *)(scratch + 0x6c * id))->bank = id;
                break;
            case 1: strcpy(e->name, tok); break;                          /* unbounded */
            case 2: e->ds_flags = (gt_atol(tok) ? 0x20010u : 0u) | 0x80u; break;
            case 3: *fl |= gt_atol(tok) != 0; break;
            case 4: *fl |= gt_atol(tok) ? 4u : 0u; break;
            case 5: e->nvoice = (uint32_t)gt_atol(tok); break;
            case 6: *fl |= gt_atol(tok) ? 0x10u : 0u; break;
            case 7: *fl |= gt_atol(tok) ? 8u : 0u; break;
            case 8: e->unk_10 = (uint32_t)gt_atol(tok); break;
            case 9: e->min_dist = (float)g_gt_calls.atof_min(tok); break;   /* 0x4fbc08; fstp dword (a float slot), fld, fstp dword */
            case 10: e->max_dist = (float)g_gt_calls.atof_max(tok); break;
            case 11: *fl |= gt_atol(tok) ? 0x40u : 0u; break;
            case 12: *fl |= gt_atol(tok) ? 0x20u : 0u; break;
            default: break;
            }
            next = gt_strtok(NULL, delim);
        }
        tok = next;
    }
    g_gt_calls.token_out((uint32_t)(gt_tok_pos - buf), size);           /* retail's ptd->_token: buf + that */
    *g_gt.n_effects = (uint32_t)max + 1;
    const uint64_t bytes = (uint64_t)*g_gt.n_effects * 0x6c;              /* mul; seto: −1 on overflow */
    uint8_t *tab = g_sys.new_arr(bytes >> 32 ? 0xffffffffu : (uint32_t)bytes);
    *g_gt.effects = (gs_effect *)tab;
    memcpy(tab, scratch, *g_gt.n_effects * 0x6c);
    if (scratch) g_sys.delete_arr(scratch);
#ifndef DE_GAME_YSF
    tab = (uint8_t *)*g_gt.effects;
    if (!(tab[0x6c8] & 4)) {                                              /* test byte: record 16's flags */
        for (uint32_t i = 0; i < sizeof s_fx_patch / sizeof s_fx_patch[0]; i++) {
            uint32_t *p = (uint32_t *)((uint8_t *)*g_gt.effects + s_fx_patch[i].off);   /* each re-reads 0x578a90 */
            if (s_fx_patch[i].op == GT_OR) *p |= s_fx_patch[i].v;
            else *p = s_fx_patch[i].v;
        }
    }
#endif
    fh.e = NULL;                                                          /* 0x443d42 → 0x4d31e0: the handle's reset */
}

/* FUN_00443db0 / YSF_00428490: with a sound device and ini PlayEffect, every GS_FX_PRELOAD effect loaded up front (gs_effect_load);
 * without a device PlayEffect is cleared */
void effect_preload(void)
{
    if (!*g_gt.ds) { *g_gt.play_effect = 0; return; }
    if (!*g_gt.play_effect) return;
    for (uint32_t i = 0; i < *g_gt.n_effects; i++) {                      /* the count re-read each pass */
#ifdef DE_GAME_YSF
        (*g_gt.effects)[i].ds_flags &= ~0x200u;                           /* no DSBCAPS_CTRLFX */
#endif
        if ((*g_gt.effects)[i].flags & GS_FX_PRELOAD) gs_effect_load((int32_t)i);   /* 0x443ded → 0x4431a0 */
    }
}

#ifndef DE_GAME_YSF
/* ======================================================================================================================
 * FUN_004486f0: the text substitutions from the ini's TextFilter_Dictionary (a file path; "" — nothing). Read whole through
 * the File class (RuntimeError g_tf.cpp:97 when it can't be opened). Each line (ended by NUL, CR or LF; CR / LF runs
 * skipped) is copied into a 100-byte buffer — at most 99 bytes, an SJIS pair (0x569930) only whole and only while two bytes
 * fit, a lead byte before the NUL dropped — then split by _mbstok at the ini's TextFilter_Delimiter: token 0 the text
 * replaced, token 1 its replacement (missing: ""); lines whose token 0 is empty or starts with '#' are skipped. The pairs
 * (a std::vector of two std::strings, 1024 reserved) are then sorted by the replaced text's length, longest first
 * (crt_qsort, comparator 0x446fc0 — unstable: equal lengths keep the libcmt sort's order), and packed: new[] a pool of
 * both strings with their NULs, new[] 16 × n records {from, to, from_len, to_len} (strutil.h str_subst); the table's
 * `on` set when n > 0 (never cleared).
 * ==================================================================================================================== */
/* the vector's element (retail's Item56: two std::string of 28 bytes, the word at +0 never written): retail's stores and nothing
 * else, since the freed vector's bytes stay in the heap */
typedef struct gt_text { uint32_t unk_0; union { char b[16]; char *p; } u; uint32_t len, res; } gt_text;
typedef struct gt_pair { gt_text from, to; } gt_pair;
_Static_assert(sizeof(gt_pair) == 56 || sizeof(void *) != 4, "Item56");
static char *gt_str(gt_text *t) { return t->res < 16 ? t->u.b : t->u.p; }
static void gt_text_set(gt_text *t, const char *s, uint32_t len)          /* the constructor, then 0x4099b0 */
{
    t->res = 15;
    t->len = 0;
    t->u.b[0] = 0;
    if (len > 15) {                                                       /* 0x409440: operator new((len | 15) + 1) */
        char *b = g_sys.new_arr((len | 15u) + 1u);
        t->u.p = b;
        t->res = len | 15u;
    }
    memcpy(gt_str(t), s, len);
    t->len = len;
    gt_str(t)[len] = 0;
}
static void gt_text_free(gt_text *t)
{
    if (t->res >= 16) g_sys.delete_arr(t->u.p);
    t->res = 15;
    t->len = 0;
    t->u.b[0] = 0;
}
static void gt_pair_copy(gt_pair *d, gt_pair *s)
{
    gt_text_set(&d->from, gt_str(&s->from), s->from.len);
    gt_text_set(&d->to, gt_str(&s->to), s->to.len);
}
static void gt_pair_free(gt_pair *p) { gt_text_free(&p->to); gt_text_free(&p->from); }   /* FUN_004476a0 */
typedef struct gt_sortrec { const gt_pair *p; uint32_t from_len, to_len; } gt_sortrec;   /* 12 bytes, the _alloca'd array */
static int by_from_len(const void *a, const void *b)                      /* FUN_00446fc0 (cdecl) */
{
    return (int)(((const gt_sortrec *)b)->from_len - ((const gt_sortrec *)a)->from_len);
}

void text_subst_load(void)
{
    if (!g_gt.dict[0]) return;
    gt_file fh = { g_gt.vt_file, -1, { 0, 0, 0 } };
    const int32_t r = g_gt_calls.f_open(&fh, g_gt.dict, 0x8000000);
    if (r < 0) {
        char msg[0x12c];
        rt_format(msg, 0x12c, r, g_gt.dict, 0);                           /* 0x44877e → 0x4c3f70 */
        rt_throw(97, ".\\game\\g_tf.cpp", msg);                           /* 0x448797 → 0x4c4420, 0x4487b8 → throw */
    }
    const uint32_t size = g_gt_calls.f_size(&fh);
    uint8_t *text = malloc(size + 1);                                     /* retail: _alloca */
    g_gt_calls.f_read(&fh, text, size, NULL);
    text[size] = 0;
    g_gt_calls.f_close(&fh);
    /* the vector's heap blocks in retail's order and sizes, so the two kept blocks land where retail's do: the debug proxy
     * (4 bytes, 0x447d90), the reserve of 1024 × 56 (0x4480b0) */
    void *aux = g_sys.new_arr(4);
    uint32_t n = 0, cap = 0x400;
    gt_pair *v = g_sys.new_arr(cap * sizeof *v);
    char from[100], to[100];
    unsigned char own[100], *const line = g_gt_dict_line ? g_gt_dict_line() : own;
    unsigned char *(*const tok)(unsigned char *, const unsigned char *) = g_mbcs_tok ? g_mbcs_tok : _mbstok;
    memset(from, 0, sizeof from);                                         /* word + memset(0x62) each */
    memset(to, 0, sizeof to);
    memset(line, 0, 100);
    const uint8_t *p = text;
    for (;;) {
        uint32_t k = 0;
        int8_t c;
        for (;;) {
            c = (int8_t)*p;
            if (c == 0 || c == '\r' || c == '\n') break;
            p++;
            if (str_sjis_lead((uint8_t)c)) {                              /* the game's table 0x569930 */
                const uint8_t t = *p;
                if (t) {
                    p++;
                    if (k < 0x62) { line[k++] = (uint8_t)c; line[k++] = t; }
                }
            } else if (k < 0x63) {
                line[k++] = (uint8_t)c;
            }
        }
        line[k] = 0;
        from[0] = 0;
        to[0] = 0;
        int32_t ti = 0;
        for (unsigned char *t = tok(line, (const unsigned char *)g_gt.delim); t;                   /* 0x4488c5 */
             t = tok(NULL, (const unsigned char *)g_gt.delim)) {
            if (ti == 0) strcpy(from, (const char *)t);
            else if (ti == 1) strcpy(to, (const char *)t);
            else break;
            ti++;
        }
        if (from[0] && from[0] != '#') {                                  /* 0x447900 the pair, 0x448640 push_back */
            gt_pair t;                                                    /* the temporary, then its copy in the vector */
            const uint32_t fl = (uint32_t)strlen(from), tl = (uint32_t)strlen(to);
            gt_text_set(&t.from, from, fl);
            gt_text_set(&t.to, to, tl);
            if (n == cap) {                                               /* 0x4481f0: ×1.5; the new element, the old ones' copies */
                cap += cap / 2;
                gt_pair *w = g_sys.new_arr(cap * sizeof *w);
                gt_pair_copy(&w[n], &t);
                for (uint32_t i = 0; i < n; i++) gt_pair_copy(&w[i], &v[i]);
                for (uint32_t i = 0; i < n; i++) gt_pair_free(&v[i]);
                g_sys.delete_arr(v);
                v = w;
            } else {
                gt_pair_copy(&v[n], &t);
            }
            n++;
            gt_pair_free(&t);
        }
        if (c == 0) break;
        int8_t d = (int8_t)*++p;
        if (d == 0) break;
        while (d == '\r' || d == '\n') {
            d = (int8_t)*++p;
            if (d == 0) goto packed;
        }
        line[0] = 0;
    }
packed:;
    const int32_t cnt = (int32_t)n;
    gt_sortrec *idx = malloc((cnt > 0 ? cnt : 1) * sizeof *idx);          /* retail: _alloca(12 × n) */
    uint32_t total = 0;
    for (int32_t i = 0; i < cnt; i++) {
        idx[i].p = &v[i];
        idx[i].from_len = v[i].from.len;                                  /* std::string +0x14 */
        idx[i].to_len = v[i].to.len;                                      /* +0x30 */
        total = total + idx[i].to_len + idx[i].from_len + 2;
    }
    crt_qsort(idx, n, 12, by_from_len);                                   /* 0x448a99 → 0x4fbff0 */
    str_substs *s = g_gt.substs;
    char *pool = g_sys.new_arr(total);                                    /* 0x5a0894 */
    s->unk_4 = (uint32_t)(uintptr_t)pool;
    s->n = (int32_t)n;
    s->rec = g_sys.new_arr(16 * n);
    for (int32_t i = 0; i < cnt; i++) {
        str_subst *e = &s->rec[i];
        e->from_len = (int32_t)idx[i].from_len;
        e->to_len = (int32_t)idx[i].to_len;
        e->from = pool;
        memcpy(pool, gt_str(&idx[i].p->from), idx[i].from_len + 1);
        pool += idx[i].from_len + 1;
        e->to = pool;
        memcpy(pool, gt_str(&idx[i].p->to), idx[i].to_len + 1);
        pool += idx[i].to_len + 1;
    }
    if (s->n) s->on = 1;
    for (uint32_t i = 0; i < n; i++) gt_pair_free(&v[i]);
    g_sys.delete_arr(v);
    g_sys.delete_arr(aux);
    free(idx);
    free(text);
    g_gt_calls.f_dtor(&fh);
}

#endif
/* ======================================================================================================================
 * FUN_0042d4c0 / YSF_00412e50 (the object folded in): the timer / popup bitmap font — 99 glyphs (characters 33..131) in 24 × 24 cells, 21 a row, on a 512 × 128
 * texture: glyph i's cell (i % 21, i / 21); u0 = col × 24 / 512, v0 = row × 24 / 128, u1 = u0 + adv / 512, v1 = v0 + 23 / 128;
 * line height, space and +0x7C4 all 24; the texture image slot 7 (0x57807c). Retail unrolls 9 glyphs a pass.
 * ==================================================================================================================== */
void timer_font_init(rbmfont *f)
{
    const float k24 = 24.0f;
    f->space = 24.0f;                                                     /* fld dword 0x52dd24; fst +0x7c0, +0x7c4, fstp +0x7bc */
    memcpy(&f->unk_7c4, &k24, 4);
    f->line_h = 24.0f;
    for (int32_t i = 0; i < 99; i++) {
        rbmglyph *g = &f->g[i];
        g->adv = (float)g_gt.w_timer[i];                                  /* movsx, fild */
        const int32_t row = i / 21, col = i - row * 21;
        const float u0 = wf32((long double)col * 24.0 * 0.001953125);
        g->u0 = u0;
        const float v0 = wf32((long double)row * 24.0 * 0.0078125);
        g->v0 = v0;
        g->u1 = wf32((long double)g->adv * 0.001953125 + u0);
        g->v1 = wf32((long double)v0 + 0.1796875);
    }
    f->tex = g_gt.imgtex[7];
}

/* ======================================================================================================================
 * FUN_0042d010 / YSF_00412970 (the object folded in): the menus' bitmap font — 99 glyphs, glyph i in cell c = i + 1 of 16 × 17 cells, 16 a row, on a 256 × 128
 * texture: u0 = (col × 16 + 1) / 256, v0 = row × 17 / 128, u1 = u0 + adv / 256, v1 = v0 + 16 / 128; space 16, line height
 * and +0x7C4 17; the texture image slot 6 (0x578078). Retail unrolls 9 glyphs a pass (11 passes).
 * ==================================================================================================================== */
void menu_font_init(rbmfont *f)
{
    f->space = 16.0f;                                                     /* fld dword 0x52ce58; fstp +0x7c0 */
    const float k17 = 17.0f;
    memcpy(&f->unk_7c4, &k17, 4);                                         /* fld dword 0x52fb38; fst +0x7c4, fstp +0x7bc */
    f->line_h = 17.0f;
    for (int32_t i = 0; i < 99; i++) {
        rbmglyph *g = &f->g[i];
        g->adv = (float)g_gt.w_menu[i];
        const int32_t c = i + 1;
        const float u0 = wf32(((long double)(c % 16) * 16.0 + 1.0) * 0.00390625);
        g->u0 = u0;
        const float v0 = wf32((long double)(c / 16) * 17.0 * 0.0078125);
        g->v0 = v0;
        g->u1 = wf32((long double)g->adv * 0.00390625 + u0);
        g->v1 = wf32((long double)v0 + 0.125);
    }
    f->tex = g_gt.imgtex[6];
}

#ifndef DE_GAME_YSF
/* ======================================================================================================================
 * The region managers' arrays (new[] without a cookie: the classes have no destructor to run)
 * ==================================================================================================================== */
#endif
/* FUN_0043b140 / YSF_0041f4b0: the entries — 32 RegionEntry (new[] 0x1F80; each its vtable, ctor 0x43b100), each reset through its
 * vtable's slot 0; none in use */
void entries_init(gentries *m)
{
    gentry *e = g_sys.new_arr(0x1f80);
    if (e)
        for (int32_t i = 0; i < 32; i++) e[i].vt = g_gt.vt_entry;        /* 0x43b191 → 0x4011d0 (ehvec_ctor) */
    m->e = e;
    for (int32_t i = 0; i < 32; i++) g_gt_calls.entry_reset(&m->e[i]);   /* `mov eax, [edi]` each pass */
    m->n = 0;
}

/* FUN_0043b910 / YSF_0041fdf0: the fog zones — 16 RegionFog (new[] 0x580; ctor 0x43b8d0), then fog_reset */
void fog_init(gfog *m)
{
    gzone *z = g_sys.new_arr(0x580);
    if (z)
        for (int32_t i = 0; i < 16; i++) z[i].vt = g_gt.vt_zone;
    m->zone = z;
    g_gt_calls.fog_reset(m);                                              /* 0x43b974 → 0x43b290 */
}

/* FUN_0043a920 / YSF_0041df00: the camera regions — 64 RegionCamera (new[] 0x11500; ctor 0x43a910), each one's +0x60..+0x43F (both
 * specs, +0x408, the offset, fovy, rate, +0x420..+0x43F) zeroed, then gcams_reset */
void cams_init(gcams *m)
{
    gcam *r = g_sys.new_arr(0x11500);
    if (r)
        for (int32_t i = 0; i < 64; i++) r[i].vt = g_gt.vt_cam;
    m->r = r;
    for (int32_t i = 0; i < 64; i++) memset((uint8_t *)&m->r[i] + 0x60, 0, 0x3e0);
    g_gt_calls.cams_reset(m);                                             /* 0x43a9b6 → 0x4397e0 */
}

/* ======================================================================================================================
 * FUN_00443f40 / YSF_00428690: the debris rows' names (52..366: debris000..314, kind 25), rows 369 / 401 kind 26; then every named row k's
 * texture loaded (0x4de640(path, kind, 1, 0, scratch, 1)) into image slot k + 1 (an unnamed row's slot untouched). Felghana: 717 rows, debris
 * 48..422, kind 26 at 425 / 457 (gtables.h)
 * ==================================================================================================================== */
void img_table_load(void)
{
    uint8_t info[28];                                                     /* the loader's out-record, unread */
    for (int32_t i = 0; i < GT_IMG_DEBRIS_N; i++) {
        gt_name *r = &g_gt.img[GT_IMG_DEBRIS + i];
        sprintf(r->path, "data\\image\\debris\\debris%03d.dds", i);
        r->kind = 25;
    }
    g_gt.img[GT_IMG_KIND26_A].kind = 26;
    g_gt.img[GT_IMG_KIND26_B].kind = 26;
    for (int32_t k = 0; k < GT_IMG_N; k++) {
        const gt_name *r = &g_gt.img[k];
#ifdef DE_GAME_YSF
        if (r->path[0])
            g_gt.imgtex_w[k] = (IDirect3DBaseTexture9 *)rc_tex_load(r->path, (uint32_t)r->kind, 1, 0, (rc_texinfo *)(void *)info, 1);
#else
        if (r->path[0]) g_gt.imgtex_w[k] = g_gt_calls.img_load(r->path, r->kind, 1, 0, info, 1);
#endif
    }
}

/* FUN_00443eb0 / YSF_00428720: the shared models — row r's model (0x4e7f80(path, 1, 0)) into g_models[r]; one that fails loading clears
 * its name; models 63, 172, 174, 184, 195 (retail ids 64, 173, 175, 185, 196) get 0x4e6870 (their materials' flag
 * 0x100000); Felghana: ids 35, 61, 89, 105, 150, 162 */
void model_table_load(void)
{
    for (int32_t i = 1; i < 201; i++) {
        gt_name *r = &g_gt.model[i - 1];
        if (!r->path[0]) continue;
#ifdef DE_GAME_YSF
        rmesh_ctx *m = (rmesh_ctx *)mdl_get(r->path, 1, 0);
#else
        rmesh_ctx *m = g_gt_calls.model_load(r->path, 1, 0);
#endif
        g_gt.models[i - 1] = m;
        if (!m) { r->path[0] = 0; continue; }
#ifdef DE_GAME_YSF
        if (i == 35 || i == 61 || i == 89 || i == 105 || i == 150 || i == 162) mdl_mats_flag((mdl_ctx *)m);
#else
        if (i == 64 || i == 173 || i == 175 || i == 185 || i == 196) g_gt_calls.model_flags(m);
#endif
    }
}
