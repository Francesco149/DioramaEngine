/* gdata.c — the boot-time data loaders. See gdata.h.
 *
 * FORMATS (little-endian; the .z entries are the VFS's packed entries, unpacked by 0x4c1f00 — docs/formats/archive.md;
 * measured on the shipped archives 2026-11-24):
 *
 * data\misc\{castinfo,enemyinfo,invinfo,gameinfo,eex}.dat.z (0x440c00): a 16-byte header, then count records.
 *   +0x00 u32 0x5AD9882A, +0x04 u32 0x0013F7B8 (the same in all five; copied to dead locals, unread)
 *   +0x08 u32 the record size: must equal .data 0x55a248[i] (else 0x80FF0003 → RuntimeError g_scn_data.cpp:100)
 *   +0x0C u32 count
 *   +0x10 count × record:  castinfo 0x80 (166: the actor kinds, gactnew.h gakind; "CAST_NONE" first) → new[] 0x578bf0, count
 *         0x577cec; enemyinfo 0x108 (70: gai.h gai_rec) → new[] 0x578a9c, count 0x577ce4; invinfo 0xB8 (73: pstats.h pitem)
 *         → copied over the static 0x57dc08, no count kept, no bound; gameinfo 0x150 (1: pstats.h pcurve's 0x124 + 0x2C) →
 *         copied over 0x578aa0, no bound; eex 0x40 (18: 64-byte stat records) → new[] 0x578a98, count 0x577ce8.
 *   Missing entry: 0x80FF0009 → RuntimeError (same line).
 *
 * data\map\scenelist.sl.z (0x4418f0): +0x00 u32 0 (else 0x80FF0003 → RuntimeError g_scn_data.cpp:159, text
 *   "data\map\scenelist.sl"), +0x04 u32 count (236), +0x08 count × 232-byte map records (record i's id = i):
 *   +0x00 u16 the map's id (map_find 0x440b30 returns the record: its +0 word), +0x02 u8 the light set, +0x03 u8 the music,
 *   +0x04 char[80] the directory ("s_30\\s_3021\\"; "" for record 0), +0x54 char[48] the place's name ("Coast Town Entrance"),
 *   +0x84..+0x8F, +0xD4..+0xD7, +0xDC..+0xE1 data (unread here), +0xE2 / +0xE4 int16 the map list's position, +0xE6.
 *   After the copy each name becomes "<directory, '\\' → '/'>: <name>" (0x4c3520: both appends bounded to 48 bytes; the
 *   result copied back unbounded): "s_30/s_3021/: Coast Town Entrance". A missing entry: nothing (count / pointer untouched).
 *
 * release\music\bgmdef.txt (0x443390; the OS file system, not the VFS; missing: RuntimeError g_sound.cpp:34): text, CRLF.
 *   Tokens split at " \t\r:/.,-" (strtok; '\n' is no delimiter, so a line's first token starts with it); a token starting
 *   with ';' comments out the rest of its line; per line field 0 the id (atol), field 1 the file's base name (≤ 15 bytes;
 *   unbounded), more fields ignored. Shipped: "; id\tfile" then 31 lines "   1\tYs6_01". → gbgm {char name[16]; i32 id} × count
 *   (in line order), new[] 0x578a94, count 0x578a8c; built in an 800-byte (40-record) stack table.
 *
 * record.ta / recordc.ta (0x2B0 bytes) and record.ta2 / recordc.ta2 (0x40) in the save directory, or the Steam / GOG cloud
 *   under the same name (the writers: 0x441b40 / 0x441e10 / 0x4420e0 / 0x4423e0):
 *   +0x00 u32 0x00367359 "Ys6\0", +0x04 u32 13, +0x08 u32 random & 0xFFF (0x40cfa0), +0x0C u32 random & 0xFFF0FFF0 (0x429050)
 *   +0x10 char[16] "(o'-`o)Nacci,Thx" (no NUL)                                    — all unread by the loaders
 *   +0x20 u32 the seed (0x4e5a30(11, 21))
 *   +0x24 .. end enciphered with it (nnk_encrypt; the loader: nnk_decrypt from +0x24 to the end):
 *   +0x24 u32 CRC-32 (0x4e5030) of the deciphered +0x28 .. end
 *   +0x28 .ta: 54 × ta_record {u32 ms; u8 [6]; u8 fresh; u8} (difficulty × 18 + stage) → 0x577a50 / 0x5777c8;
 *         .ta2: 6 dwords (3 × {u32 ms; u32}) → 0x5777ac / 0x577794.
 *   Accepted when the file read / cloud size is exactly the size and the CRC matches; else .ta: every record {0, −1 (dword
 *   +4), 0xFF (+8), 0xFF (+0xA)}; .ta2: dwords 0, 2, 4 zeroed. .ta then clears the fresh flags (0x49eeb0).
 *
 * data\effect\eft\efttex.dat.z / eftmesh.dat.z (0x427ed0): +0x00 u32 0 (else 0x80FF0003), +0x04 u32 count (efttex < 200,
 *   eftmesh ≤ 200; else 0x80FF0004; missing 0x80FF0009: RuntimeError eft_new.cpp:1461), +0x08 count × 84-byte
 *   {u32 id; char name[80]} ("" skipped). efttex (175): image-name row 367 + id = {25, "data\\effect\\eft\\<name>"}
 *   ("ptl_c1.dds"); eftmesh (81): model-name row id's path = "data\\effect\\eft\\<name>.z" ("adol_x\\aef01_00.ymo", id 11;
 *   its kind untouched). Ids unchecked.
 *
 * data\effect\eft\eftlist.dat.z (0x42a070): +0x00 u32 0 (0x80FF0003), +0x04 u32 count (≤ 256, else 0x80FF0004; missing
 *   0x80FF0009: RuntimeError eft_new.cpp:1533), +0x08 count × 84-byte {u32 id; char name[80]} (254 shipped, ids 0..253, 6
 *   names ""; "adol\\counter.eft"). Each: 0x429dc0 on "data\\effect\\eft\\<name>" with its '.' extension replaced by ".ef2.z"
 *   (no '.' — the "" names: "data\\effect\\eft\\" itself, missing: the record stays zero) into the table's record id.
 *
 * <effect>.ef2.z (0x429dc0; 248 shipped):
 *   +0x00 "EF2\0", +0x04 u32 5, +0x08 u32 0x10, +0x0C u32 1 (unread), +0x10 u32 the bytes after the header (2 · npairs +
 *   0xA0C · n; copied to a dead local), +0x14 u32 npairs, +0x18 u32 n, +0x1C u32 0 (dead local)
 *   +0x20 npairs × {u8 template; u8 delay}, then n × 240-byte templates, then n × 0x91C-byte definitions.
 *   Fix-ups: each definition's 17 key curves (+0x198 + 0x68 c: {u32 keys; {f32 a; f32 v; f32 c}[8]}, ≤ 8 keys shipped) get
 *   keys = 1 when they have ≤ 1 or every key's v equals key 0's (x87 fucompp: a NaN differs); template i's +8 = &def i. */
#include "gdata.h"
#include "gfile.h"
#include <stdio.h>
#include <string.h>
#include "ini.h"
#include "nnk.h"
#include "rterror.h"
#include "sysapi.h"

static uint32_t R32(const uint8_t *p, uint32_t off) { uint32_t v; memcpy(&v, p + off, 4); return v; }
static void W32(uint8_t *p, uint32_t off, uint32_t v) { memcpy(p + off, &v, 4); }
static float RF(const uint8_t *p, uint32_t off) { float v; memcpy(&v, p + off, 4); return v; }

/* operator new[](n × size): `mul; seto; neg; or` — 0xFFFFFFFF on overflow */
static void *new_n(uint32_t n, uint32_t size)
{
    const uint64_t b = (uint64_t)n * size;
    return g_sys.new_arr(b >> 32 ? 0xffffffffu : (uint32_t)b);
}

#ifdef DE_GAME_YSF
static const char s_caption[] = "Ys: The Oath in Felghana";           /* .rdata 0x5552a4 */
#else
static const char s_caption[] = "Ys VI: The Ark of Napishtim";        /* .rdata Caption */
#endif

/* ======================================================================================================================
 * FUN_004c3520 (cdecl): dst ← dst + src bounded to n bytes (n the buffer's size; 0: nothing): a full buffer (strlen = n)
 * gets its last byte cleared; else 0x4c34c0 (SJIS-safe) copies at most n − len − 1 bytes — a longer dst than n hands it a
 * negative count: only the NUL at dst + len.
 * ==================================================================================================================== */
void str_cat_n(char *dst, const char *src, int32_t n)
{
    if (n == 0) return;
    const uint32_t len = (uint32_t)strlen(dst);
    const uint32_t left = (uint32_t)n - len;
    if (left == 0) dst[n - 1] = 0;
    else ini_strncpy_mb(dst + len, src, (int)left);
}

/* ======================================================================================================================
 * FUN_00440c00 / YSF_00425cb0: the scenario data — five unpacked tables (header +8 the record size, +0xC the count): the actor kinds, the
 * enemy records and the stat records into new[] blocks (count stored first), the items and the status curves copied over
 * their static blocks. A missing entry or a record size mismatch: RuntimeError g_scn_data.cpp:100. Felghana: castinfo's records 0x200 bytes.
 * ==================================================================================================================== */
void scn_data_load(void)
{
    for (uint32_t i = 0; i < DL_SCN_N; i++) {
        const char *name = g_dl.scn_names[i];
        unpack_buf u = { NULL, 0 };
        const uint8_t *h = g_dl_calls.scn_unpack(&u, name);
        int32_t err;
        if (!h) {
            g_dl_calls.scn_free_none(&u);
            err = (int32_t)0x80ff0009u;
            goto fail;
        }
        const uint32_t n = R32(h, 0xc);   /* +0 / +4: dead locals */
        const uint8_t *src = h + 0x10;
        if (R32(h, 8) != g_dl.scn_rec_size[i]) {
            g_dl_calls.scn_free_bad(&u);
            err = (int32_t)0x80ff0003u;
            goto fail;
        }
        switch (i) {
        case 0: {
            *g_dl.n_kinds = n;
            void *p = new_n(n, DL_KIND_SIZE);
            *g_dl.kinds = p;
            memcpy(p, src, n * DL_KIND_SIZE);
            break;
        }
        case 1: {
            *g_dl.n_enemies = n;
            void *p = new_n(n, 0x108);
            *g_dl.enemies = p;
            memcpy(p, src, n * 0x108u);
            break;
        }
        case 2: memcpy(g_dl.items, src, n * 0xb8u); break;       /* unbounded */
        case 3: memcpy(g_dl.curve, src, n * 0x150u); break;      /* unbounded */
        case 4: {
            *g_dl.n_eex = n;
            void *p = new_n(n, 0x40);
            *g_dl.eex = p;
            memcpy(p, src, n << 6);
            break;
        }
        }
        g_dl_calls.scn_free(&u);
        continue;
    fail:;
        char msg[0x12c];
        rt_format(msg, 0x12c, err, name, 0);                              /* 0x440e1b → 0x4c3f70 */
#ifdef DE_GAME_YSF
        rt_throw(97, ".\\game\\g_scn_data.cpp", msg);
#endif
        rt_throw(100, ".\\game\\g_scn_data.cpp", msg);                    /* 0x440e39 → 0x4c4420, 0x440e5a → throw */
    }
}

/* ======================================================================================================================
 * FUN_004418f0 / YSF_00425f50: the scene list — the map records copied into new[] (count 0x578bf8), then each record's name rewritten as
 * "<its directory with '/'>: <name>" (48 bytes at most). Missing: nothing happens; header +0 ≠ 0: RuntimeError
 * g_scn_data.cpp:159.
 * ==================================================================================================================== */
void scene_list_load(void)
{
    unpack_buf u = { NULL, 0 };
    const uint8_t *h = g_dl_calls.sl_unpack(&u, "data\\map\\scenelist.sl.z");
    if (h) {
        uint32_t n = R32(h, 4);
        const uint8_t *src = h + 8;
        if (R32(h, 0) != 0) {
            g_dl_calls.sl_free_bad(&u);
            char msg[0x12c];
            rt_format(msg, 0x12c, (int32_t)0x80ff0003u, "data\\map\\scenelist.sl", 0);   /* 0x441991 → 0x4c3f70 */
#ifdef DE_GAME_YSF
            rt_throw(156, ".\\game\\g_scn_data.cpp", msg);
#endif
            rt_throw(159, ".\\game\\g_scn_data.cpp", msg);                /* 0x4419b2 → 0x4c4420, 0x4419d3 → throw */
        }
        *g_dl.n_maps = n;
        uint8_t *maps = new_n(n, DL_MAP_SIZE);
        *g_dl.maps = maps;
        memcpy(maps, src, n * DL_MAP_SIZE);
        /* retail's 48-byte buffer (ebp−0x178) runs into the unused 308-byte error text (ebp−0x148): a directory over 47
         * bytes overflows into it, not past the frame */
        char buf[0x30 + 0x134];
        for (uint32_t off = 0; n != 0; n--, off += DL_MAP_SIZE) {
            const char *dir = (const char *)*g_dl.maps + off + DL_MAP_DIR;   /* each step re-reads 0x578bfc */
            for (uint32_t i = 0;; i++) { buf[i] = dir[i]; if (!dir[i]) break; }   /* unbounded */
            for (uint32_t i = 0; i < strlen(buf); i++)
                if (buf[i] == '\\') buf[i] = '/';
            str_cat_n(buf, ": ", 0x30);                                   /* 0x441aac → 0x4c3520 */
            str_cat_n(buf, (const char *)*g_dl.maps + off + DL_MAP_NAME, 0x30);   /* 0x441ac6 → 0x4c3520 */
            char *name = (char *)*g_dl.maps + off + DL_MAP_NAME;
            for (uint32_t i = 0;; i++) { name[i] = buf[i]; if (!buf[i]) break; }   /* unbounded */
        }
    }
    g_dl_calls.sl_free(&u);
}

/* the CRT's strtok / atol (VC9: one strtok position; atol: spaces, a sign, decimal digits, wrapping) — the same as
 * gtables.c's gt_strtok / gt_atol. REVIEW: share them (one position: retail's lives in the CRT's per-thread data) */
static char *dl_tok_pos;
static char *dl_strtok(char *s, const char *delim)
{
    if (!s) s = dl_tok_pos;
    if (!s) return NULL;
    while (*s && strchr(delim, *s)) s++;
    if (!*s) { dl_tok_pos = s; return NULL; }
    char *t = s;
    while (*s && !strchr(delim, *s)) s++;
    if (*s) *s++ = 0;
    dl_tok_pos = s;
    return t;
}
static int32_t dl_atol(const char *p)
{
    while (*p == ' ' || (*p >= '\t' && *p <= '\r')) p++;
    int neg = 0;
    if (*p == '-' || *p == '+') neg = *p++ == '-';
    uint32_t v = 0;
    while (*p >= '0' && *p <= '9') v = v * 10u + (uint32_t)(*p++ - '0');
    return (int32_t)(neg ? 0u - v : v);
}

/* ======================================================================================================================
 * FUN_00443390 / YSF_00427ba0: the music table from release\music\bgmdef.txt (the File class; RuntimeError g_sound.cpp:34 when it won't
 * open). The text read into an _alloca'd buffer and copied to a second (the pristine copy); tokens as the sound effect table
 * 0x443630 (gtables.c effect_table_load): ';' comments out the rest of the line, a token starting with '\n' starts a new
 * line (both put back from the copy, then tokenizing restarts after it); field 0 the id (atol), field 1 the name copied
 * into the next 20-byte record with the id after it. Then new[] count records (0x578a94) ← the stack table.
 * ==================================================================================================================== */
static void bgm_unwind_dtor(void *f) { g_dl_calls.bgm_dtor(f); }
void bgm_table_load(void)
{
    static const char path[] = "release\\music\\bgmdef.txt";
    static const char delim[] = " \t\r:/.,-";                             /* .rdata Delimiter */
    sv_file f = { g_dl.file_vt, -1, { 0, 0, 0 } };
    rt_unwind u;
    rt_unwind_push(&u, bgm_unwind_dtor, &f);                              /* state 0 (0x4433e2): File's destructor 0x4c1da0 */
    const int32_t r = g_dl_calls.bgm_open(&f, path, 0x8000000u);
    if (r < 0) {
        char msg[0x12c];
        rt_format(msg, 0x12c, r, path, 0);                                /* 0x44340e → 0x4c3f70 */
#ifdef DE_GAME_YSF
        rt_throw(35, ".\\game\\g_sound.cpp", msg);
#endif
        rt_throw(34, ".\\game\\g_sound.cpp", msg);                        /* 0x443427 → 0x4c4420, 0x443448 → throw */
    }
    const uint32_t size = g_dl_calls.bgm_size(&f);
    char buf[size + 1];                                                   /* retail's _alloca (16-byte rounded) */
    g_dl_calls.bgm_read(&f, buf, size, NULL);
    buf[size] = 0;
    char copy[size + 1];                                                  /* the pristine copy (byte loop through the NUL) */
    for (uint32_t i = 0;; i++) { copy[i] = buf[i]; if (!buf[i]) break; }
    /* REVIEW: retail's table is 800 bytes (ebp+0x200) with the unused 300-byte error text after it (ebp+0x520): records 41..55
     * land there, more overwrite the frame — the port's array spans both */
    uint8_t tab[0x320 + 0x12c];
    memset(tab, 0, 0x320);
    *g_dl.n_bgm = 0;
    int32_t id = 0;
    uint32_t field = 0, count = 0;
    uint8_t *slot = tab + 0x10;                                           /* the next record's id */
    char *tok = dl_strtok(buf, delim);
    while (tok) {
        char *next;
        if (*tok == ';') {
            memcpy(tok, copy + (tok - buf), strlen(tok) + 1);
            char *nl = strchr(tok, '\n');
            if (!nl) break;
            next = dl_strtok(nl + 1, delim);
            id = 0;
            field = 0;
        } else if (*tok == '\n') {
            memcpy(tok, copy + (tok - buf), strlen(tok) + 1);
            next = dl_strtok(tok + 1, delim);
            id = 0;
            field = 0;
        } else {
            switch (field++) {
            case 0: id = dl_atol(tok); break;                             /* 0x443591 → 0x4f6bda */
            case 1: {
                char *name = (char *)slot - 0x10;
                for (uint32_t i = 0;; i++) { name[i] = tok[i]; if (!tok[i]) break; }   /* unbounded */
                count++;
                W32(slot, 0, (uint32_t)id);
                slot += 20;
                break;
            }
            default: break;
            }
            next = dl_strtok(NULL, delim);
        }
        tok = next;
    }
    g_dl_calls.bgm_token_out((uint32_t)(dl_tok_pos - buf), size);       /* retail's ptd->_token: buf + that */
    *g_dl.n_bgm = count;
    gbgm *b = new_n(count, 20);
    *g_dl.bgms = b;
    memcpy(b, tab, *g_dl.n_bgm * 20u);
    rt_unwind_pop(&u);                                                    /* state −1 */
    g_dl_calls.bgm_dtor(&f);
}

/* ======================================================================================================================
 * The time attack's record files (0x440e90 / 0x441130 / 0x4413e0 / 0x441670: four copies of one body). The bytes come from
 * Steam Cloud when it has the file (its size must be n, else the reset), else GOG Galaxy's likewise, else the save
 * directory's file (File: a failed open / read → the reset). A cloud read failing (≤ 0) shows a message box and goes on
 * with the buffer as it was. Accepted when the local read got n bytes or the cloud's size was n: deciphered from +0x24
 * (seed +0x20) and the CRC of +0x28.. equal to +0x24. Felghana: the two files of Standard, 48 records (3 x 16) and 12 dwords.
 * ==================================================================================================================== */
static int rec_fetch(const dl_rec_calls *c, const char *name, uint8_t *buf, uint32_t n)
{
    int32_t csize = 0;                                                    /* edi */
    uint32_t got = 0;
    if (*g_dl.steam && c->steam_has(*g_dl.steam, name)) {
        csize = c->steam_size(*g_dl.steam, name);
        if ((uint32_t)csize != n) return 0;
        if (c->steam_read(*g_dl.steam, name, buf, n) <= 0)
            c->steam_msg(NULL, "Failed to read records\nfrom the Steam Cloud.", s_caption, 0x40);
    } else if (*g_dl.gog && c->gog_has(*g_dl.gog, name)) {
        csize = c->gog_size(*g_dl.gog, name);
        if ((uint32_t)csize != n) return 0;
        if (c->gog_read(*g_dl.gog, name, buf, n) <= 0)
            c->gog_msg(NULL, "Failed to read records\nfrom the GOG Cloud.", s_caption, 0x40);
    } else {
        char path[260];
        c->path(path, *g_dl.profile_here);
        strcat(path, name);                                               /* inline strlen + dword moves */
        sv_file f = { g_dl.file_vt, -1, { 0, 0, 0 } };
        int32_t st = c->open(&f, path, 0x8000000u);
        if (st >= 0) {
            memset(buf, 0, n);
            st = c->read(&f, buf, n, &got);
        }
        c->dtor(&f);
        if (st < 0) return 0;
    }
    return got == n || (uint32_t)csize == n;
}
static int rec_check(uint8_t *buf, uint32_t n)
{
    nnk_decrypt(R32(buf, 0x20), buf + 0x24, buf + n);                     /* end: the buffer's end (retail: the path after it) */
    return crc32_of(buf + 0x28, n - 0x28) == R32(buf, 0x24);
}
static void ta_load(const dl_rec_calls *c, const char *name, ta_record *rec)
{
    /* REVIEW: retail's buffer is uninitialized stack on the cloud paths (a failed cloud read deciphers whatever was there —
     * its CRC failing in practice); the port's is zeroed */
    uint8_t buf[DL_TA_SIZE] = { 0 };
    if (rec_fetch(c, name, buf, DL_TA_SIZE) && rec_check(buf, DL_TA_SIZE)) {
        memcpy(rec, buf + 0x28, DL_TA_N * sizeof(ta_record));            /* rep movsd 0xA2 */
    } else {
        for (uint32_t i = 0; i < DL_TA_N; i++) {                          /* 3 × 18 */
            rec[i].ms = 0;
            memset(rec[i].unk_4, 0xff, 4);                               /* +4 dword −1 */
            rec[i].unk_4[4] = 0xff;                                       /* +8 */
            rec[i].fresh = 0xff;                                          /* +0xA */
        }
    }
#ifdef DE_GAME_YSF
    for (uint32_t i = 0; i < DL_TA_N; i++) rec[i].fresh = 0;              /* inlined */
#else
    ta_clear_new();                                                       /* 0x49eeb0 (ported) */
#endif
}
static void ta2_load(const dl_rec_calls *c, const char *name, uint32_t *rec)
{
    uint8_t buf[DL_TA2_SIZE] = { 0 };                                     /* REVIEW: as ta_load */
    if (rec_fetch(c, name, buf, DL_TA2_SIZE) && rec_check(buf, DL_TA2_SIZE)) {
        for (uint32_t i = 0; i < DL_TA2_N; i++) rec[i] = R32(buf, 0x28 + 4 * i);
    } else {
        rec[0] = 0;
        rec[2] = 0;
        rec[4] = 0;
#ifdef DE_GAME_YSF
        rec[6] = 0;
        rec[8] = 0;
        rec[10] = 0;
#endif
    }
}
/* FUN_00440e90 / YSF_00426370: "record.ta" → 0x577a50 [54], then the fresh flags cleared (0x49eeb0) */
void ta_records_load(void) { ta_load(&g_dl_calls.ta, "record.ta", g_dl.ta); }
#ifndef DE_GAME_YSF
/* FUN_00441130: "recordc.ta" → 0x5777c8 [54] (Catastrophe's), then 0x49eeb0 */
void ta_records_cat_load(void) { ta_load(&g_dl_calls.ta_cat, "recordc.ta", g_dl.ta_cat); }
#endif
/* FUN_004413e0 / YSF_00426ad0: "record.ta2" → 0x5777ac [6] */
void ta2_records_load(void) { ta2_load(&g_dl_calls.ta2, "record.ta2", g_dl.ta2); }
#ifndef DE_GAME_YSF
/* FUN_00441670: "recordc.ta2" → 0x577794 [6] (Catastrophe's) */
void ta2_records_cat_load(void) { ta2_load(&g_dl_calls.ta2_cat, "recordc.ta2", g_dl.ta2_cat); }

#endif
/* ======================================================================================================================
 * FUN_00427ed0 / YSF_00410fb0: the effect textures' and meshes' names — efttex.dat.z's {id, name} records into the image-name table's rows
 * 367 + id (kind 25, "data\\effect\\eft\\<name>"), then eftmesh.dat.z's into the model-name table's row id
 * ("data\\effect\\eft\\<name>.z"). Header +0 ≠ 0, too many records or a missing entry: RuntimeError eft_new.cpp:1461 (text
 * "").
 * ==================================================================================================================== */
void eft_names_load(void)
{
    unpack_buf tu = { NULL, 0 }, mu = { NULL, 0 };
    unpack_buf *eu = &tu;
    int32_t err;
    const uint8_t *h = g_dl_calls.tex_unpack(&tu, "data\\effect\\eft\\efttex.dat.z");
    if (!h) { err = (int32_t)0x80ff0009u; goto fail; }
    uint32_t n = R32(h, 4);
    if (R32(h, 0) != 0) { err = (int32_t)0x80ff0003u; goto fail; }
    if (n >= DL_EFT_MAX) { err = (int32_t)0x80ff0004u; goto fail; }
    for (const uint8_t *r = h + 8; n != 0; n--, r += 84) {
        if (r[4] == 0) continue;
        gt_name *row = g_dl.img + DL_IMG_EFT + (int32_t)R32(r, 0);        /* imul 54h: unchecked */
        sprintf(row->path, "data\\effect\\eft\\%s", (const char *)r + 4);
        row->kind = 25;
    }
    g_dl_calls.tex_free(&tu);
    eu = &mu;
    h = g_dl_calls.mesh_unpack(&mu, "data\\effect\\eft\\eftmesh.dat.z");
    if (!h) { err = (int32_t)0x80ff0009u; goto fail; }
    n = R32(h, 4);
    if (R32(h, 0) != 0) { err = (int32_t)0x80ff0003u; goto fail; }
    if (n > DL_EFT_MAX) { err = (int32_t)0x80ff0004u; goto fail; }
    for (const uint8_t *r = h + 8; n != 0; n--, r += 84) {
        if (r[4] == 0) continue;
        sprintf(g_dl.model[(int32_t)R32(r, 0)].path, "data\\effect\\eft\\%s.z", (const char *)r + 4);
    }
    g_dl_calls.mesh_free(&mu);
    return;
fail:;
    g_dl_calls.eft_free_err(eu);
    char msg[0x12c];
    rt_format(msg, 0x12c, err, "", 0);                                    /* 0x427f60 → 0x4c3f70 (.rdata 0x52c549 "") */
    rt_throw(DL_EFT_LINE, ".\\gfx\\eft_new.cpp", msg);                           /* 0x427f81 → 0x4c4420, 0x427fa2 → throw */
}

#ifndef DE_GAME_YSF
/* ======================================================================================================================
 * FUN_0042a070: the effect table — new[] 256 zeroed 20-byte records (0x578a70); eftlist.dat.z's {id, name} records copied
 * out (new[]: the scratch block is given back before 0x429dc0 reuses it) and each loaded into record id (0x429dc0's result
 * ignored). Header +0 ≠ 0, over 256 records or a missing entry: RuntimeError eft_new.cpp:1533 (text "").
 * ==================================================================================================================== */
void eft_table_load(void)
{
    dl_eft *t = g_sys.new_arr(0x1400);
    *g_dl.eft = t;
    memset(t, 0, 0x1400);
    unpack_buf u = { NULL, 0 };
    int32_t err;
    const uint8_t *h = g_dl_calls.list_unpack(&u, "data\\effect\\eft\\eftlist.dat.z");
    if (!h) { err = (int32_t)0x80ff0009u; goto fail; }
    uint32_t n = R32(h, 4);
    if (R32(h, 0) != 0) { err = (int32_t)0x80ff0003u; goto fail; }
    if (n > DL_EFT_N) { err = (int32_t)0x80ff0004u; goto fail; }
    uint8_t *list = new_n(n, 84);
    memcpy(list, h + 8, n * 84u);
    g_dl_calls.list_free(&u);
    char path[0x134];
    for (const uint8_t *r = list; n != 0; n--, r += 84) {
        sprintf(path, "data\\effect\\eft\\%s", (const char *)r + 4);
        eft_load(*g_dl.eft + (int32_t)R32(r, 0), path);                   /* re-reads 0x578a70; unchecked id */
    }
    if (list) g_sys.delete_arr(list);
    g_dl_calls.list_free2(&u);
    return;
fail:;
    g_dl_calls.list_free_err(&u);
    char msg[0x12c];
    rt_format(msg, 0x12c, err, "", 0);                                    /* 0x42a120 → 0x4c3f70 */
    rt_throw(1533, ".\\gfx\\eft_new.cpp", msg);                           /* 0x42a141 → 0x4c4420, 0x42a162 → throw */
}

#endif
/* ======================================================================================================================
 * FUN_00429dc0 / YSF_00410ce0: one effect's definitions from "<path without its extension>.ef2.z" into e — the (template, delay) pairs,
 * the templates and the definitions each into new[]; each definition's 17 key curves collapsed to one key when they have
 * at most one or all keys' values equal key 0's; each template's +8 pointed at its definition. Missing: 0x80FF0009, e
 * untouched.
 * ==================================================================================================================== */
int32_t eft_load(dl_eft *e, const char *path)
{
    char s[260];
    for (uint32_t i = 0;; i++) { s[i] = path[i]; if (!path[i]) break; }  /* unbounded */
    char *dot = strrchr(s, '.');
    if (dot) memcpy(dot, ".ef2.z", 7);                                    /* dword + word + byte from .rdata 0x52f8f8 */
    unpack_buf u = { NULL, 0 };
    const uint8_t *d = g_dl_calls.ef2_unpack(&u, s);
    if (!d) {
        g_dl_calls.ef2_free_none(&u);
        return (int32_t)0x80ff0009u;
    }
    e->n = R32(d, 0x18);                                                  /* +0x10 / +0x1C: dead locals */
    e->npairs = R32(d, 0x14);
    e->pairs = new_n(e->npairs, 2);
    e->tmpl = new_n(e->n, DL_EFT_TMPL);
    e->defs = new_n(e->n, DL_EFT_DEF);
    const uint8_t *src = d + 0x20;
    memcpy(e->pairs, src, e->npairs * 2u);
    src += e->npairs * 2u;
    memcpy(e->tmpl, src, e->n * DL_EFT_TMPL);
    memcpy(e->defs, src + e->n * DL_EFT_TMPL, e->n * DL_EFT_DEF);
    for (uint32_t i = 0; i < e->n; i++) {
        for (uint32_t c = 0; c < DL_EFT_CURVES; c++) {
            uint8_t *cv = e->defs + DL_EFT_DEF * i + DL_EFT_CV + 0x68 * c;    /* each access re-reads e->defs */
            const float v0 = RF(cv, 8);                                   /* fld dword; fstp dword (a float slot) */
            if (R32(cv, 0) > 1) {
                uint32_t k = 1;
                for (;;) {
                    if (RF(cv, 8 + 12 * k) != v0) goto keep;              /* fucompp; test ah, 44h; jp: NaN differs */
                    k++;
                    if (k >= R32(cv, 0)) break;
                }
            }
            W32(cv, 0, 1);
        keep:;
        }
    }
    for (uint32_t i = 0; i < e->n; i++)
        *(uint8_t **)(e->tmpl + DL_EFT_TMPL * i + 8) = e->defs + DL_EFT_DEF * i;
    g_dl_calls.ef2_free(&u);
    return 0;
}

/* PORT-DEBT(dl-calls, stub, 0x4c1f00): the unpack, the save directory and the clouds are retail's under rhost; the port's
 * own build has no refs or calls here yet but the File class (gfile.c; its app init does not run these loaders) */
GFILE_VIEW(sv_file, dlf)
#define DL_REC_FILE { .open = dlf_open, .read = dlf_read, .dtor = dlf_dtor }
dl_refs g_dl;
#ifdef DE_GAME_YSF
#include "gpath.h"
#include "gtarec.h"
#include "ysf/sound.h"
/* the clouds' virtuals (thiscall), called straight */
#define DL_VT(o, off, T) (*(T *)(void *)(*(uint8_t **)(o) + (off)))
typedef int32_t (__attribute__((thiscall)) *dl_vn)(void *o, const char *name);
typedef int32_t (__attribute__((thiscall)) *dl_vr)(void *o, const char *name, void *buf, uint32_t n);
static uint8_t dl_st_has(void *o, const char *name) { return (uint8_t)DL_VT(o, 0x34, dl_vn)(o, name); }
static int32_t dl_st_size(void *o, const char *name) { return DL_VT(o, 0x3c, dl_vn)(o, name); }
static int32_t dl_st_read(void *o, const char *name, void *buf, uint32_t n) { return DL_VT(o, 4, dl_vr)(o, name, buf, n); }
static uint8_t dl_gg_has(void *o, const char *name) { return (uint8_t)DL_VT(o, 0x10, dl_vn)(o, name); }
static int32_t dl_gg_size(void *o, const char *name) { return DL_VT(o, 0x14, dl_vn)(o, name); }
static int32_t dl_gg_read(void *o, const char *name, void *buf, uint32_t n) { return DL_VT(o, 8, dl_vr)(o, name, buf, n); }
static int32_t dl_path(char *out, int32_t here) { return user_save_path(out, (uint8_t)here); }
static int32_t dl_msg(void *h, const char *t, const char *c, uint32_t type) { return g_gtarec_calls.msgbox((HWND)h, t, c, type); }
#define DL_REC_YSF { dl_st_has, dl_st_size, dl_st_read, dl_msg, dl_gg_has, dl_gg_size, dl_gg_read, dl_msg, dl_path, dlf_open, dlf_read, dlf_dtor }
dl_calls g_dl_calls = { .scn_unpack = unpack_load, .scn_free = scene_file_free, .scn_free_none = scene_file_free, .scn_free_bad = scene_file_free,
                        .sl_unpack = unpack_load, .sl_free_bad = scene_file_free, .sl_free = scene_file_free, .ta = DL_REC_YSF, .ta2 = DL_REC_YSF,
                        .bgm_open = dlf_open, .bgm_size = dlf_size, .bgm_read = dlf_read, .bgm_dtor = dlf_dtor,
                        .bgm_token_out = ybgm_token_out,
                        .tex_unpack = unpack_load, .eft_free_err = scene_file_free, .tex_free = scene_file_free, .mesh_unpack = unpack_load, .mesh_free = scene_file_free,
                        .list_unpack = unpack_load, .list_free_err = scene_file_free, .list_free = scene_file_free, .list_free2 = scene_file_free,
                        .ef2_unpack = unpack_load, .ef2_free_none = scene_file_free, .ef2_free = scene_file_free };
#else
dl_calls g_dl_calls = { .bgm_open = dlf_open, .bgm_size = dlf_size, .bgm_read = dlf_read, .bgm_dtor = dlf_dtor,
                        .ta = DL_REC_FILE, .ta_cat = DL_REC_FILE, .ta2 = DL_REC_FILE, .ta2_cat = DL_REC_FILE };
#endif
#undef DL_REC_FILE
#ifdef DE_GAME_YSF
/* YSF_00411220: the effect table — new[] 400 zeroed records; eftlist.dat.z's names (at most 256), then eftlist2.dat.z's (144), each copied
 * out, loaded in order (the record is the place in the list, not the id; the second list's from place 256 on whatever the first one's length) */
static int32_t eft_list(unpack_buf *u, const char *name, uint32_t max, uint8_t **list, uint32_t *n)
{
    const uint8_t *h = g_dl_calls.list_unpack(u, name);
    if (!h) return (int32_t)0x80ff0009u;
    *n = R32(h, 4);
    if (R32(h, 0) != 0) return (int32_t)0x80ff0003u;
    if (*n > max) return (int32_t)0x80ff0004u;
    *list = new_n(*n, 84);
    memcpy(*list, h + 8, *n * 84u);
    g_dl_calls.list_free(u);
    return 0;
}
void eft_table_load(void)
{
    dl_eft *t = g_sys.new_arr(sizeof(dl_eft) * DL_EFT_ALL);
    *g_dl.eft = t;
    memset(t, 0, sizeof(dl_eft) * DL_EFT_ALL);
    unpack_buf u = { NULL, 0 }, u2 = { NULL, 0 };
    uint8_t *a, *b;
    uint32_t na, nb;
    int32_t err = eft_list(&u, "data\\effect\\eft\\eftlist.dat.z", DL_EFT_N, &a, &na);
    if (!err) err = eft_list(&u2, "data\\effect\\eft\\eftlist2.dat.z", DL_EFT_N2, &b, &nb);
    if (err) {
        g_dl_calls.list_free_err(&u2);
        g_dl_calls.list_free_err(&u);
        char msg[0x12c];
        rt_format(msg, 0x12c, err, "", 0);
        rt_throw(1756, ".\\gfx\\eft_new.cpp", msg);
    }
    char path[0x134];
    for (uint32_t i = 0; i < na + nb; i++) {
        const uint8_t *r = i < na ? a + 84 * i : b + 84 * ((int32_t)i - DL_EFT_N);
        sprintf(path, "data\\effect\\eft\\%s", (const char *)r + 4);
        eft_load(*g_dl.eft + i, path);
    }
    if (a) g_sys.delete_arr(a);
    if (b) g_sys.delete_arr(b);
    g_dl_calls.list_free2(&u2);
    g_dl_calls.list_free2(&u);
}
#endif
