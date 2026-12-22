/* gsave.c — the save files. See gsave.h.
 *
 * FORMAT (`ys6_NN.nacci`, NN = page × 8 + slot; the save directory 0x4c72b0: "user\<GetUserName>\" with UserProfileHere,
 * else the profile's "ys6_win\"): exactly SV_SIZE = 0x96c bytes = the game block 0x579818, its first 0xb4 bytes the header.
 * Little-endian dwords. Offsets in the file:
 *   0x000 u32 magic 0x00367359 ("Ys6\0")
 *   0x004 u32 version 4 (3 accepted: size 0x954, the body CRC over 0x8a0)
 *   0x008 u32 size 0x96c (0x954 accepted)
 *   0x00C u32 the header's seed (0x4e5a30(11, 21): a random dword with 11..21 bits set)
 *   0x010 u32 the header's CRC-32 (0x4e5030: reflected 0xEDB88320, init ~0, final ~) over the ENCIPHERED 0x030..0x060
 *   0x014 u32 [3] random (0x4e5a30), unread
 *   0x020 char[16] "(o'-`o)Nacci,Thx" (no NUL; unread)
 *   0x030..0x0B4 enciphered with the header's seed (nnk_encrypt 0x4e5070: seed ×= 15625, byte += seed >> 16; read back
 *         with nnk_decrypt 0x4e5b00). Deciphered = the summary (rm_saveinfo +0x00..+0x74 = file +0x30..+0xA4):
 *     0x030 u8 0, then the block's bytes 0x31..0x33           (summary +0x00: the status, overwritten)
 *     0x034 i32 level (pstate stats.level, block +0x27c)     (+0x04)
 *     0x038 i32 HP, ftol (block +0x254 — the save sets HP = max HP first)   (+0x08)
 *     0x03C i32 max HP, ftol (block +0x250)                  (+0x0C)
 *     0x040 i32 Exp, ftol (block +0x264)                     (+0x10)
 *     0x044 i32 gold (block +0x278)                          (+0x14)
 *     0x048 i32 difficulty + 1 (0x579c2c; the summary −1s it) (+0x18)
 *     0x04C the block's own dword                            (+0x1C)
 *     0x050 i32 Catastrophe (0x57a014)                       (+0x20)
 *     0x054 the block's +4 (the summary: the file's version)  (+0x24: 3 tints the slot)
 *     0x058 the block's own 8 bytes                          (+0x28)
 *     0x060 char[11] "MM/DD/YYYY" (GetLocalTime)             (+0x30)
 *     0x06B char[9] "hh:mm:ss"                               (+0x3B)
 *     0x074 char[0x30] the place's name (0x577d10)           (+0x44; the summary's error text goes here too)
 *     0x0A4 u32 the body's seed (0x4e5a30)
 *     0x0A8 u32 the body's CRC-32 over the ENCIPHERED body 0x0B4..0x96C (0x8b8 bytes; version 3: 0x8a0)
 *     0x0AC u32 0
 *     0x0B0 u32 random (0x4e5a30), unread
 *   0x0B4..0x96C the body: the game block's bytes from +0xb4 (gvisit, pstate 0x5799d0, …, the flags 0x57a16c at +0x954),
 *         enciphered with the body's seed (nnk_encrypt).
 * The save: the header's fields from the block's copy, the body enciphered and its CRC, then the header enciphered and its
 * CRC. The load: magic / version / size, the header's CRC, the header deciphered, the body's CRC, the body deciphered; the
 * header's seeds, CRCs, magic, version and +0x54 zeroed; the whole 0x96c copied over the live block (the header's leftovers
 * — summary, date, place, size — stay in the block's first 0xb4 bytes). */
#include "gsave.h"
#include "retail_data.h"
#include "gfile.h"
#include <stdio.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gload.h"
#include "gobj.h"
#include "gplitem.h"
#include "gscr_actor.h"
#include "gwnddialognew.h"
#include "nnk.h"
#include "pstats.h"
#include "sysapi.h"
#ifndef DE_GAME_YSF   /* Felghana: only the CRC and random_bits so far (the rest with save) */

static uint32_t R32(const uint8_t *p, uint32_t off) { uint32_t v; memcpy(&v, p + off, 4); return v; }
static void W32(uint8_t *p, uint32_t off, uint32_t v) { memcpy(p + off, &v, 4); }
static float RF(const uint8_t *p, uint32_t off) { float v; memcpy(&v, p + off, 4); return v; }

static const char s_caption[] = "Ys VI: The Ark of Napishtim";        /* .rdata Caption */

/* strcat onto the save directory (retail's inline strlen + rep movs) */
static void path_of(char *out, const char *name) { strcat(out, name); }

#endif
/* FUN_004e4f60 / YSF_005238a0: the CRC-32 table (reflected polynomial 0xEDB88320), 256 entries; EAX the last entry (unread) */
uint32_t crc32_table(uint32_t *t)
{
    uint32_t c = 0;
    for (uint32_t i = 0; i < 256; i++) {
        c = i;
        for (int k = 0; k < 8; k++) c = (c & 1) ? (c >> 1) ^ 0xEDB88320u : c >> 1;
        t[i] = c;
    }
    return c;
}

/* FUN_004e4ff0: the CRC-32 of n bytes by the table: init ~0, final ~ */
uint32_t crc32_with(const uint8_t *p, uint32_t n, const uint32_t *t)
{
    uint32_t c = 0xffffffffu;
    for (uint32_t i = 0; i < n; i++) c = t[(uint8_t)(c ^ p[i])] ^ (c >> 8);
    return ~c;
}

/* FUN_004e5030 / YSF_00523930: the table built on the stack (1 KiB), then the CRC-32 */
uint32_t crc32_of(const void *p, uint32_t n)
{
    uint32_t t[256];
    crc32_table(t);
    return crc32_with(p, n, t);
}

/* FUN_004e5a30 / YSF_005237e0: g_crandom's tempered draws (inline: the index, the reload at 351) until one has lo..hi bits set (retail's
 * SWAR count, unsigned compares); that draw */
uint32_t random_bits(uint32_t lo, uint32_t hi)
{
    uint32_t r, n;
    do {
        r = crandom_next(g_crandom);
        const uint32_t a = ((r >> 1) & 0x49249249u) + ((r >> 2) & 0x09249249u) + (r & 0x49249249u);
        const uint32_t b = (((a >> 3) + a) & 0x381C0E07u) + ((a >> 6) & 0x1C0E07u);
        n = ((b >> 18) + b + (b >> 27) + (b >> 9)) & 0x3fu;
    } while (n < lo || n > hi);
    return r;
}

#ifndef DE_GAME_YSF
/* FUN_00436470 (cdecl): GoWndDialog's pool (0x559fc0) frees o (0x435e10, a pool_free copy) — reached only from 0x43ca80's
 * unwind (the dialog's constructor throwing) */
void wnddialog_free(void *o)
{
    pool_free(&g_gobj.pool[GP_WNDDIALOG], o);
}

/* FUN_0043c2c0 (cdecl): the file deleted — Steam Cloud's if it has it (EAX 1), else Galaxy's if it has it (1), else the local
 * file (DeleteFileA's BOOL). A Steam copy's delete leaves Galaxy's */
int32_t sv_delete(const char *name)
{
    const sv_refs *g = &g_sv;
    const sv_calls *c = &g_sv_calls;
    if (*g->steam && c->del_steam_has(*g->steam, name)) {
        c->del_steam(*g->steam, name);                                 /* (ECX re-read) */
        return 1;
    }
    if (*g->gog && c->del_gog_has(*g->gog, name)) {
        c->del_gog(*g->gog, name);
        return 1;
    }
    char path[260];
    c->del_path(path, *g->profile_here);
    path_of(path, name);
    return c->del_file(path);
}

/* FUN_0043c3d0 (cdecl): the game saved to `name` — the checkpoint taken (0x4457f0), HP = max HP (live), the block copied
 * into a new[] buffer, its header built and both parts enciphered (the format above), then written: with Steam its cloud
 * (failure: a message box) and Galaxy's too if present, EAX 0; without Steam, Galaxy's if present and the local file
 * (File::Create + Write: EAX their HRESULT); the buffer freed */
int32_t sv_save(const char *name)
{
    const sv_refs *g = &g_sv;
    const sv_calls *c = &g_sv_calls;
    int32_t hr = 0;
    gload_ckpt();                                                      /* 0x4457f0 */
    uint8_t *b = g_sys.new_arr(SV_SIZE);
    g_ps->stats.hp = g_ps->stats.max_hp;                               /* 0x579a6c ← 0x579a68 (fld / fstp dword) */
    memcpy(b, g->block, SV_SIZE);
    W32(b, 0x34, R32(b, 0x27c));                                       /* level */
    W32(b, 0x38, (uint32_t)crt_ftol(RF(b, 0x254)));                    /* HP */
    W32(b, 0x3c, (uint32_t)crt_ftol(RF(b, 0x250)));                    /* max HP */
    const uint32_t gold = R32(b, 0x278);
    const int32_t exp = crt_ftol(RF(b, 0x264));
    W32(b, 0x44, gold);
    W32(b, 0x40, (uint32_t)exp);
    W32(b, 0x48, (uint32_t)g_ps->difficulty + 1u);                     /* 0x579c2c (live) */
    W32(b, 0x50, (uint32_t)*g_ps_catastrophe);                         /* 0x57a014 */
    W32(b, 0x54, R32(b, 4));
    W32(b, 0, *g->magic_enc);                                          /* 0x2629f5 */
    nnk_decrypt(0xBC9051FDu, b, b + 3);                                /* "Ys6" — dead: the magic overwrites it */
    W32(b, 0, SV_MAGIC);
    W32(b, 4, SV_VERSION);
    W32(b, 8, SV_SIZE);
    sv_systime t;
    c->sv_time(&t);
    sprintf((char *)b + 0x6b, "%02d:%02d:%02d", t.hour, t.minute, t.second);
    sprintf((char *)b + 0x60, "%02d/%02d/%04d", t.month, t.day, t.year);
    strcpy((char *)b + 0x74, g->place);                                /* unbounded (0x30 bytes to +0xA4) */
    for (int i = 0; i < 3; i++) W32(b, 0x14 + 4 * i, random_bits(11, 21));
    W32(b, 0xb0, random_bits(11, 21));
    memcpy(b + 0x20, g->tag, 16);                                      /* .rdata 0x52ffb8 */
    b[0x30] = ((const uint8_t *)g->tag)[16];                           /* 0x52ffc8: 0 */
    nnk_decrypt(0xF4BC6579u, b + 0x20, b + 0x30);                      /* "(o'-`o)Nacci,Thx" */
    const uint32_t body_seed = random_bits(11, 21);
    W32(b, 0xa4, body_seed);
    nnk_encrypt(body_seed, b + SV_HDR, b + SV_SIZE);
    W32(b, 0xa8, crc32_of(b + SV_HDR, SV_SIZE - SV_HDR));
    W32(b, 0xac, 0);
    const uint32_t hdr_seed = random_bits(11, 21);
    W32(b, 0xc, hdr_seed);
    nnk_encrypt(hdr_seed, b + 0x30, b + SV_HDR);
    W32(b, 0x10, crc32_of(b + 0x30, 0x30));
    if (*g->steam) {
        if (!c->sv_steam(*g->steam, name, b, SV_SIZE))
            c->sv_steam_msg(0, "Failed to write save\nto the Steam Cloud.", s_caption, 0x40);
        if (*g->gog) c->sv_gog_too(*g->gog, name, b, SV_SIZE);
    } else {
        if (*g->gog) c->sv_gog(*g->gog, name, b, SV_SIZE);
        char path[260];
        c->sv_path(path, *g->profile_here);
        path_of(path, name);
        sv_file f = { g->file_vt, -1, { 0, 0, 0 } };
        hr = c->sv_create(&f, path, 0x8000000u);                       /* FILE_FLAG_SEQUENTIAL_SCAN */
        if (hr >= 0) hr = c->sv_write(&f, b, SV_SIZE, NULL);
        c->sv_close(&f);
    }
    g_sys.delete_arr(b);
    return hr;
}

/* sv_info's Japanese messages (.rdata 0x530034 "the file does not exist", 0x530004 "the file is corrupted") */
RETAIL_STATIC(0x530034, const char, s_no_file_jp, [23]) =
    "\x83t\x83@\x83""C\x83\x8b\x82\xaa\x82\xa0\x82\xe8\x82\xdc\x82\xb9\x82\xf1\x81""B";
RETAIL_STATIC(0x530004, const char, s_corrupt_jp, [27]) =
    "\x83t\x83@\x83""C\x83\x8b\x82\xaa\x94j\x91\xb9\x82\xb5\x82\xc4\x82\xa2\x82\xdc\x82\xb7\x81""B";

/* FUN_0043c740 (cdecl): a file's summary into out (the menus' save list: out +0x74 ← EAX, the text +0x44 → +0x78). out
 * +0x00..+0x74 zeroed. The header (0xb4 bytes): with Steam's or Galaxy's copy, a new[] buffer gets the live block then the
 * cloud's file (failure: a message box; the block's own bytes then parsed) — the buffer is never freed (retail leaks it);
 * else the local file (no file: status 0, "File doesn't exist."; a short read: 0x80FF0006, "File is corrupted." — each
 * in Shift-JIS unless 0x55783c is 1). Then: magic / version / size wrong: 0x80FF0003 "Version mismatch."; the header's
 * CRC wrong: 0x80FF0006 "File is corrupted." (English either way); else the header deciphered, its 0x74 bytes from +0x30
 * into out, +0x18 (difficulty) −1, +0x24 the version, status 1. EAX: out's first dword */
int32_t sv_info(const char *name, rm_saveinfo *out)
{
    const sv_refs *g = &g_sv;
    const sv_calls *c = &g_sv_calls;
    uint8_t *o = (uint8_t *)out;
    uint8_t hdr[SV_HDR];
    char path[260];
    memset(o, 0, 0x74);
    memset(hdr, 0, sizeof hdr);
    c->in_path(path, *g->profile_here);
    path_of(path, name);
    W32(o, 0, 0);
    const uint8_t *cloud = NULL;
    if (*g->steam && c->in_steam_has(*g->steam, name)) {
        uint8_t *b = g_sys.new_arr(SV_SIZE);
        memcpy(b, g->block, SV_SIZE);
        cloud = b;
        if (c->in_steam(*g->steam, name, b, SV_SIZE) <= 0)
            c->in_msg(0, "Failed to read save\nfrom the Steam Cloud.", s_caption, 0x40);
    } else if (*g->gog && c->in_gog_has(*g->gog, name)) {
        uint8_t *b = g_sys.new_arr(SV_SIZE);
        memcpy(b, g->block, SV_SIZE);
        cloud = b;
        if (c->in_gog(*g->gog, name, b, SV_SIZE) <= 0)
            c->in_msg(0, "Failed to read save\nfrom the GOG Cloud.", s_caption, 0x40);
    }
    if (cloud) {
        memcpy(hdr, cloud, SV_HDR);                                    /* (the buffer leaks) */
    } else {
        sv_file f = { g->file_vt, -1, { 0, 0, 0 } };
        if (c->in_open(&f, path, 0x8000000u) < 0) {
            strcpy((char *)o + 0x44, *g->lang == 1 ? "File doesn't exist."
                                                   : s_no_file_jp);
            c->in_close_none(&f);
            return (int32_t)R32(o, 0);
        }
        if (c->in_read(&f, hdr, SV_HDR, NULL) < 0) {
            W32(o, 0, (uint32_t)SV_E_CORRUPT);
            strcpy((char *)o + 0x44, *g->lang == 1 ? "File is corrupted."
                                                   : s_corrupt_jp);
            c->in_close_bad(&f);
            return (int32_t)R32(o, 0);
        }
        c->in_close(&f);
    }
    const uint32_t ver = R32(hdr, 4), size = R32(hdr, 8);
    if (R32(hdr, 0) != SV_MAGIC || (ver != 4 && ver != 3) || (size != 0x96c && size != 0x954)) {
        W32(o, 0, (uint32_t)SV_E_VERSION);
        strcpy((char *)o + 0x44, "Version mismatch.");
    } else if (crc32_of(hdr + 0x30, 0x30) != R32(hdr, 0x10)) {
        W32(o, 0, (uint32_t)SV_E_CORRUPT);
        strcpy((char *)o + 0x44, "File is corrupted.");
    } else {
        nnk_decrypt(R32(hdr, 0xc), hdr + 0x30, hdr + SV_HDR);
        memcpy(o, hdr + 0x30, 0x74);
        W32(o, 0x18, R32(o, 0x18) - 1u);
        W32(o, 0x24, R32(hdr, 4));                                     /* (read before the copy: the same bytes) */
        W32(o, 0, 1);
    }
    return (int32_t)R32(o, 0);
}

/* FUN_0043ca80 (cdecl): the game loaded from `name`. A new[] buffer gets the live block, then the file: Steam's or Galaxy's
 * copy (failure: a message box, status still 0 — the block's own bytes then checked), else the local file (open / read
 * failing: their HRESULT). Checked: magic / version / size (0x80FF0003), the header's CRC, the header deciphered, the body's
 * CRC (0x8b8 bytes; version 3 0x8a0 — both computed) (0x80FF0006); then the body deciphered, the seeds / CRCs / magic /
 * version / +0x54 zeroed, the new game's state (0x42f400(0, 0)) and the buffer over the live block; gold in (999999,
 * 9999999] capped to 999999; a file not 0x96c long: the flags 0x57a16c..0x57a183 zeroed; flags byte 0 = 1. The transition:
 * its entrance record (the continue position / yaw, the spawn argument 0x579c6c, "load"), item 79's count, the continue's
 * position / yaw and 0x579a99 (0xFF) reset, a fade out (0x4426e0) to the current map at full strength, 0x5a1d40 = 1.
 * The buffer freed. Status < 0: a "Data is corrupt." dialog (OK) at (320, 236) and the new game's state (0x42f400(0, 0)).
 * EAX the status */
int32_t sv_load(const char *name)
{
    const sv_refs *g = &g_sv;
    const sv_calls *c = &g_sv_calls;
    int32_t st = 0;
    uint8_t *b = g_sys.new_arr(SV_SIZE);
    memcpy(b, g->block, SV_SIZE);
    if (*g->steam && c->ld_steam_has(*g->steam, name)) {
        if (c->ld_steam(*g->steam, name, b, SV_SIZE) <= 0)
            c->ld_steam_msg(0, "Failed to read save\nfrom the Steam Cloud.", s_caption, 0x40);
    } else if (*g->gog && c->ld_gog_has(*g->gog, name)) {
        if (c->ld_gog(*g->gog, name, b, SV_SIZE) <= 0)
            c->ld_gog_msg(0, "Failed to read save\nfrom the GOG Cloud.", s_caption, 0x40);
    } else {
        char path[260];
        c->ld_path(path, *g->profile_here);
        path_of(path, name);
        sv_file f = { g->file_vt, -1, { 0, 0, 0 } };
        st = c->ld_open(&f, path, 0x8000000u);
        if (st < 0) {
            c->ld_close_none(&f);
            goto done;
        }
        st = c->ld_read(&f, b, SV_SIZE, NULL);   /* REVIEW: no check of the bytes read — a short (version 3, 0x954-byte) file
                                                  * passes only if 0x4c1aa0 returns ≥ 0 on a short read; the tail keeps the
                                                  * live block's bytes */
        if (st < 0) {
            c->ld_close_bad(&f);
            goto done;
        }
        c->ld_close(&f);                      /* st stays the read's result (≥ 0): a good local file's EAX is it, a cloud's 0 */
    }
    {
        const uint32_t ver = R32(b, 4), size = R32(b, 8);
        if (R32(b, 0) != SV_MAGIC || (ver != 4 && ver != 3) || (size != 0x96c && size != 0x954)) {
            st = SV_E_VERSION;
            goto done;
        }
        if (crc32_of(b + 0x30, 0x30) != R32(b, 0x10)) {
            st = SV_E_CORRUPT;
            goto done;
        }
        nnk_decrypt(R32(b, 0xc), b + 0x30, b + SV_HDR);
        uint32_t crc = crc32_of(b + SV_HDR, 0x8b8);
        if (R32(b, 4) == 3) crc = crc32_of(b + SV_HDR, 0x8a0);
        if (crc != R32(b, 0xa8)) {
            st = SV_E_CORRUPT;
            goto done;
        }
        nnk_decrypt(R32(b, 0xa4), b + SV_HDR, b + SV_SIZE);
        W32(b, 0xc, 0);
        W32(b, 0xa4, 0);
        W32(b, 0x10, 0);
        W32(b, 0xa8, 0);
        W32(b, 0xac, 0);
        W32(b, 0, 0);
        W32(b, 4, 0);
        W32(b, 0x54, 0);
        c->reset_ok(0, 0);                                             /* 0x42f400 */
        memcpy(g->block, b, SV_SIZE);
        if (g_ps->stats.gold > 999999 && g_ps->stats.gold <= 9999999) g_ps->stats.gold = 999999;   /* 0x579a90 */
        if (R32(b, 8) != SV_SIZE) memset(g->flags, 0, 0x18);           /* 0x57a16c..0x57a183 */
        g->flags[0] = 1;
        W32(b, 8, 0);                                                  /* (dead: the buffer) */
        uint8_t rec[0x64];                    /* REVIEW: retail's local (esp+0x30) — only +0x00..+0x18 written; its bytes
                                               * 0x19..0x63 are uninitialized stack, copied into the fade's record (→ gvisit at
                                               * the map change → the block → the next save file). Zeroed here: a divergence */
        memset(rec, 0, sizeof rec);
        memcpy(rec + 0x00, g->ckpt_pos, 12);
        memcpy(rec + 0x0c, g->ckpt_yaw, 4);
        memcpy(rec + 0x10, &g_ps->unk_29c, 4);                         /* 0x579c6c */
        memcpy(rec + 0x14, "load", 5);                                 /* .rdata aLoad (a dword + a byte) */
        g_ps->count[79] = 0;                                           /* 0x579c04 */
        *g->ckpt_yaw = 0.0f;                                           /* fldz */
        g->ckpt_pos[1] = 0.0f;                                         /* .rdata 0x537394 (0.0f) */
        ((uint8_t *)g_ps)[0xc9] = 0xff;                                /* 0x579a99 */
        g->ckpt_pos[0] = 0.0f;                                         /* 0x537390 */
        g->ckpt_pos[2] = 0.0f;                                         /* 0x537398 */
        flash_out(g->flash);                                           /* 0x4426e0 */
        g->flash->pending_map = *g->map;                               /* 0x57969c ← 0x579930 */
        memcpy(g->flash->spawn, rec, sizeof rec);                      /* 0x5796a0 */
        g->flash->alpha = 1.0f;                                        /* fld1 */
        *g->unk_5a1d40 = 1;
    }
done:
    g_sys.delete_arr(b);
    if (st < 0) {
        void *m = pool_alloc(&g_gobj.pool[GP_WNDDIALOG], 0x2560);      /* 0x435d20 */
        rdialog *w = m ? dialog_new(m) : NULL;
        if (w) {
            const float at[2] = { 320.0f, 236.0f };                    /* .rdata 0x52fe30, 0x5300b8 */
            dialog_setup(w, at, "Data is corrupt.", 0);
            dialog_add(w, "OK", g->cb_ok);                             /* 0x43c3c0 */
            c->ld_layout(w);
            dialog_input(w, 1);
            w->fast = 1;                                               /* +0x18A4 */
        }
        c->reset_bad(0, 0);
    }
    return st;
}

/* FUN_0042f400 (cdecl): the new game's state — the block zeroed; pstate: +0xF4 = 1, the difficulty picked (0x578c0f; kit:
 * 1), the item counts 0..72 −1 (then the starting kit: items 3, 4 = 1 (kit: 0, 1, 2, 10 too)), the sword 3, the armor −1
 * (kit: 10), the shield 4, one accessory slot, +0x288 = 1; a time attack (0x578c10 == 1): 0x579cf0 = 1 and (keep_ta 0) the
 * run's stage (0x578c12, 0 → 1) and the mode "timeattack_init"; keep_ta 0: the time attack's times zeroed. The accessories
 * and the active slot −1, the HUD overlay clear white, 0x57a128 = 128, HP 1, the level (pl_level_set(pcurve +0)); the four
 * swords' levels 1, each with its attack recomputed (dirty |= 0x10, 0x42ecf0); dirty = 0x75 and the stats recomputed; HP =
 * max HP; +0xC9 = 0xFF; the checkpoint = the block, its next map the title's, enciphered */
void game_reset(int32_t keep_ta, int32_t kit)
{
    const sv_refs *g = &g_sv;
    uint8_t *ps = (uint8_t *)g_ps;
    memset(g->block, 0, SV_SIZE);
    W32(ps, 0xf4, 1);                                                  /* 0x579ac4 */
    g_ps->difficulty = *g->diff_pick;                                  /* 0x579c2c ← (movzx) 0x578c0f */
    if (kit) g_ps->difficulty = 1;
    memset(g_ps->count, 0xff, 0x124);                                  /* 0x579ac8: 0x49 dwords */
    g_ps->nacc = 1;                                                    /* 0x579c54 */
    W32(ps, 0x288, 1);                                                 /* 0x579c58 */
    g_ps->count[3] = 1;                                                /* 0x579ad4 */
    g_ps->count[4] = 1;                                                /* 0x579ad8 */
    g_ps->sword = 3;                                                   /* 0x579c48 */
    g_ps->shield = 4;                                                  /* 0x579c50 */
    if (kit) {
        g_ps->count[0] = 1;
        g_ps->count[1] = 1;
        g_ps->count[2] = 1;
        g_ps->count[10] = 1;                                           /* 0x579af0 */
        g_ps->armor = 10;                                              /* 0x579c4c */
    } else
        g_ps->armor = -1;
    if (*g->ta_mode == 1) {
        *g->ta_on = 1;
        if (!keep_ta) {
            *g->stage_n = *g->ta_stage;                                /* movsx */
            if (*g->ta_stage == 0) *g->stage_n = 1;
            memcpy(g->mode, "timeattack_init", 16);                    /* .rdata 0x52fc10 (four dwords) */
            *g->ta_now = 0;
            *g->ta_split = 0;
        }
    } else if (!keep_ta) {
        *g->ta_now = 0;
        *g->ta_split = 0;
    }
    for (int i = 0; i < 5; i++) g_ps->equip.acc[i] = -1;               /* 0x579a10..0x579a20 */
    *g->hud_alpha = 0.0f;
    g_ps->equip.active = -1;                                           /* 0x579a24 (order: interleaved in retail) */
    g_ps->stats.hp = 1.0f;                                             /* 0x579a6c */
    *g->hud_color = 0xffffff;
    *g->unk_57a128 = 128;
    g_sv_calls.level_set((uint32_t)(int32_t)*g->start_level);          /* 0x42f310 */
    for (int k = 0; k < 4; k++) {
        g_ps->equip.sword[k].level = 1;                                /* 0x579a34 + 16k */
        g_ps->dirty |= 0x10;                                           /* 0x579ac0 */
        g_sv_calls.stats_sword();                                      /* 0x42ecf0 */
    }
    g_ps->dirty = 0x75;
    g_sv_calls.stats_all();
    g_ps->stats.hp = g_ps->stats.max_hp;
    ps[0xc9] = 0xff;                                                   /* 0x579a99 */
    memcpy(g->ckpt, g->block, SV_SIZE);
    W32(g->ckpt, 0x11c, (uint32_t)*g->title_map);                      /* 0x578dd4: the checkpoint's gvisit.next_map */
    nnk_encrypt(GBLOCK_SEED, g->ckpt, g->ckpt + SV_SIZE);              /* 0x578cb8..0x579624 */
}

/* PORT-DEBT(save-calls, stub, 0x4c72b0): the save directory 0x4c72b0, the clouds (Steam / Galaxy) and the Win32 calls are
 * retail's under rhost; the port's own build has no refs or calls here yet but the File class (gfile.c; it reaches no save). */
GFILE_VIEW(sv_file, svf)
sv_refs g_sv;
sv_calls g_sv_calls = { .sv_create = svf_create, .sv_write = svf_write, .sv_close = svf_dtor,
                        .in_open = svf_open, .in_close_none = svf_dtor, .in_read = svf_read, .in_close_bad = svf_dtor, .in_close = svf_dtor,
                        .ld_open = svf_open, .ld_close_none = svf_dtor, .ld_read = svf_read, .ld_close_bad = svf_dtor, .ld_close = svf_dtor,
                        .reset_ok = game_reset, .reset_bad = game_reset, .level_set = pl_level_set, .stats_sword = ps_update,
                        .stats_all = ps_update };
#endif
