/* zinflate.h — retail's statically linked zlib 1.1.4 inflate (0x4f2900..0x4f5260, the decoder `.\core\unpack.cpp`
 * 0x4c1df0 drives), as retail's binary has it: retail-layout state (under rhost the port runs on retail's heap blocks),
 * every zalloc / zfree / checkfn call through g_zinf_calls (one field per retail call site; rhost: retail call gates),
 * the tables / messages / callback addresses retail stores into the state behind g_zinf (rhost binds retail's).
 * src/inflate.c stays (the host suite's one-shot decoder). Depths: the call instruction's ESP below the function's
 * entry ESP (spdelta.py --no-infer: every callee here is cdecl). zlib names in the comments are leads (zlib 1.1.4
 * source); the asm is the evidence. */
#pragma once
#include <stdint.h>

#define ZI_OK            0
#define ZI_STREAM_END    1
#define ZI_NEED_DICT     2
#define ZI_STREAM_ERROR (-2)
#define ZI_DATA_ERROR   (-3)
#define ZI_MEM_ERROR    (-4)
#define ZI_BUF_ERROR    (-5)
#define ZI_VERSION_ERROR (-6)
#define ZI_FINISH        4
#define ZI_MANY          1440                 /* hufts per blocks state (inftrees.h MANY) */

typedef void *(*zi_alloc_fn)(void *opaque, uint32_t items, uint32_t size);
typedef void (*zi_free_fn)(void *opaque, void *p);
typedef uint32_t (*zi_check_fn)(uint32_t adler, const uint8_t *buf, uint32_t len);

typedef struct zi_huft {                      /* inflate_huft (inftrees.h), 8 bytes */
    uint8_t exop;                             /* +0 word.what.Exop: 0 literal, 16+n length/distance base + n extra bits,
                                               * n < 16 (no 64) a link (n = the subtable's bits), 32+64 end of block,
                                               * 128+64 invalid */
    uint8_t bits;                             /* +1 word.what.Bits: bits this entry consumes */
    uint16_t pad;                             /* +2 word.pad's upper half: huft_build stores its local r whole, these
                                               * two bytes never written (retail: stale stack, NOTES.md §huft pad) */
    uint32_t base;                            /* +4 literal / base value / link offset (in entries from this table) */
} zi_huft;

typedef struct zi_codes {                     /* inflate_codes_state (infcodes.c), calloc(1, 28) at 0x4f3f4c */
    uint32_t mode;                            /* +0x00 START 0 LEN 1 LENEXT 2 DIST 3 DISTEXT 4 COPY 5 LIT 6 WASH 7 END 8
                                               * BADCODE 9 */
    uint32_t len;                             /* +0x04 the match length */
    union {
        struct { zi_huft *tree; uint32_t need; } code;   /* +0x08 / +0x0C LEN / DIST */
        uint32_t lit;                                     /* +0x08 LIT */
        struct { uint32_t get; uint32_t dist; } copy;     /* +0x08 / +0x0C LENEXT / DISTEXT / COPY */
    } sub;
    uint8_t lbits;                            /* +0x10 */
    uint8_t dbits;                            /* +0x11 */
    uint8_t unk_12[2];
    zi_huft *ltree;                           /* +0x14 */
    zi_huft *dtree;                           /* +0x18 */
} zi_codes;

typedef struct zi_blocks {                    /* inflate_blocks_state (infutil.h), calloc(1, 64) at 0x4f3073 */
    uint32_t mode;                            /* +0x00 TYPE 0 LENS 1 STORED 2 TABLE 3 BTREE 4 DTREE 5 CODES 6 DRY 7
                                               * DONE 8 BAD 9 */
    union {
        uint32_t left;                        /* +0x04 STORED: bytes left to copy */
        struct {
            uint32_t table;                   /* +0x04 the 14 table bits (HLIT 5, HDIST 5, HCLEN 4) */
            uint32_t index;                   /* +0x08 */
            uint32_t *blens;                  /* +0x0C calloc(258 + HLIT + HDIST, 4) at 0x4f3455 */
            uint32_t bb;                      /* +0x10 */
            zi_huft *tb;                      /* +0x14 */
        } trees;
        struct { zi_codes *codes; } decode;   /* +0x04 CODES */
    } sub;
    uint32_t last;                            /* +0x18 */
    uint32_t bitk;                            /* +0x1C */
    uint32_t bitb;                            /* +0x20 */
    zi_huft *hufts;                           /* +0x24 calloc(8, 1440) at 0x4f308b */
    uint8_t *window;                          /* +0x28 calloc(1, 1 << wbits) at 0x4f30b2 */
    uint8_t *end;                             /* +0x2C */
    uint8_t *read;                            /* +0x30 */
    uint8_t *write;                           /* +0x34 */
    zi_check_fn checkfn;                      /* +0x38 adler32 0x4f3dc0, or NULL (nowrap) */
    uint32_t check;                           /* +0x3C */
} zi_blocks;

typedef struct zi_state {                     /* internal_state (inflate.c), calloc(1, 24) at 0x4f29ef */
    uint32_t mode;                            /* +0x00 METHOD 0 FLAG 1 DICT4..DICT0 2..6 BLOCKS 7 CHECK4..CHECK1 8..11
                                               * DONE 12 BAD 13 */
    union {
        uint32_t method;                      /* +0x04 */
        struct { uint32_t was; uint32_t need; } check;   /* +0x04 / +0x08 */
        uint32_t marker;                      /* +0x04 */
    } sub;
    uint32_t nowrap;                          /* +0x0C */
    uint32_t wbits;                           /* +0x10 */
    zi_blocks *blocks;                        /* +0x14 */
} zi_state;

typedef struct zi_stream {                    /* z_stream (zlib.h), 56 bytes: 0x4c1df0's local at [esp+8] */
    const uint8_t *next_in;                   /* +0x00 */
    uint32_t avail_in;                        /* +0x04 */
    uint32_t total_in;                        /* +0x08 */
    uint8_t *next_out;                        /* +0x0C */
    uint32_t avail_out;                       /* +0x10 */
    uint32_t total_out;                       /* +0x14 */
    const char *msg;                          /* +0x18 retail's .data strings (g_zinf.msg_*) */
    zi_state *state;                          /* +0x1C */
    zi_alloc_fn zalloc;                       /* +0x20 NULL → g_zinf.zcalloc (0x4f3f10) */
    zi_free_fn zfree;                         /* +0x24 NULL → g_zinf.zcfree (0x4f3f30) */
    void *opaque;                             /* +0x28 */
    int32_t data_type;                        /* +0x2C (inflate never writes it) */
    uint32_t adler;                           /* +0x30 */
    uint32_t reserved;                        /* +0x34 */
} zi_stream;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(zi_huft) == 8, "zi_huft");
_Static_assert(sizeof(zi_codes) == 28 && __builtin_offsetof(zi_codes, sub.code.need) == 0x0c &&
               __builtin_offsetof(zi_codes, lbits) == 0x10 && __builtin_offsetof(zi_codes, dbits) == 0x11 &&
               __builtin_offsetof(zi_codes, ltree) == 0x14 && __builtin_offsetof(zi_codes, dtree) == 0x18, "zi_codes");
_Static_assert(sizeof(zi_blocks) == 64 && __builtin_offsetof(zi_blocks, sub.trees.blens) == 0x0c &&
               __builtin_offsetof(zi_blocks, sub.trees.tb) == 0x14 && __builtin_offsetof(zi_blocks, last) == 0x18 &&
               __builtin_offsetof(zi_blocks, hufts) == 0x24 && __builtin_offsetof(zi_blocks, write) == 0x34 &&
               __builtin_offsetof(zi_blocks, check) == 0x3c, "zi_blocks");
_Static_assert(sizeof(zi_state) == 24 && __builtin_offsetof(zi_state, sub.check.need) == 0x08 &&
               __builtin_offsetof(zi_state, nowrap) == 0x0c && __builtin_offsetof(zi_state, blocks) == 0x14,
               "zi_state");
_Static_assert(sizeof(zi_stream) == 56 && __builtin_offsetof(zi_stream, msg) == 0x18 &&
               __builtin_offsetof(zi_stream, zalloc) == 0x20 && __builtin_offsetof(zi_stream, opaque) == 0x28 &&
               __builtin_offsetof(zi_stream, adler) == 0x30, "zi_stream");
#endif

typedef struct zinf_refs {                    /* retail addresses in the comments; the port's copies by default */
    /* the callbacks retail stores into the state (values, not calls: the calls are g_zinf_calls) */
    zi_alloc_fn zcalloc;                      /* .text 0x4f3f10 (port: zi_zcalloc) → z->zalloc */
    zi_free_fn zcfree;                        /* .text 0x4f3f30 (port: zi_zcfree) → z->zfree */
    zi_check_fn adler32;                      /* .text 0x4f3dc0 (port: zi_adler32) → s->checkfn */
    /* tables */
    const uint32_t *border;                   /* .rdata 0x53b160 [19] the code-length code order (infblock.c) */
    const uint32_t *cplens;                   /* .rdata 0x53b1e0 [31] length bases (inftrees.c) */
    const uint32_t *cplext;                   /* .rdata 0x53b260 [31] length extra bits (112 = invalid) */
    const uint32_t *cpdist;                   /* .rdata 0x53b2e0 [30] distance bases */
    const uint32_t *cpdext;                   /* .rdata 0x53b358 [30] distance extra bits */
    const uint32_t *mask;                     /* .data 0x56bfb8 [17] inflate_mask (infutil.c): (1 << n) - 1 */
    const uint32_t *fixed_bl;                 /* .data 0x56adc0 9 (inffixed.h) */
    const uint32_t *fixed_bd;                 /* .data 0x56adc4 5 */
    zi_huft *fixed_tl;                        /* .data 0x56adc8 [512] (stored in zi_codes.ltree / sub.code.tree) */
    zi_huft *fixed_td;                        /* .data 0x56bdc8 [32] */
    /* z->msg values */
    const char *msg_need_dict;                /* .data 0x56ac10 "need dictionary" */
    const char *msg_data_check;               /* .data 0x56ac20 "incorrect data check" */
    const char *msg_header_check;             /* .data 0x56ac38 "incorrect header check" */
    const char *msg_window_size;              /* .data 0x56ac50 "invalid window size" */
    const char *msg_method;                   /* .data 0x56ac64 "unknown compression method" */
    const char *msg_bl_repeat;                /* .data 0x56ac80 "invalid bit length repeat" */
    const char *msg_too_many;                 /* .data 0x56ac9c "too many length or distance symbols" */
    const char *msg_stored;                   /* .data 0x56acc0 "invalid stored block lengths" */
    const char *msg_block_type;               /* .data 0x56ace0 "invalid block type" */
    const char *msg_lit_code;                 /* .data 0x56ad8c "invalid literal/length code" (0x4f3f80, 0x4f4e90) */
    const char *msg_dist_code;                /* .data 0x56ada8 "invalid distance code" (0x4f3f80, 0x4f4e90) */
    const char *msg_bl_incomplete;            /* .data 0x56bec8 "incomplete dynamic bit lengths tree" */
    const char *msg_bl_over;                  /* .data 0x56beec "oversubscribed dynamic bit lengths tree" */
    const char *msg_ll_incomplete;            /* .data 0x56bf14 "incomplete literal/length tree" */
    const char *msg_ll_over;                  /* .data 0x56bf34 "oversubscribed literal/length tree" */
    const char *msg_d_empty;                  /* .data 0x56bf58 "empty distance tree with lengths" */
    const char *msg_d_incomplete;             /* .data 0x56bf7c "incomplete distance tree" */
    const char *msg_d_over;                   /* .data 0x56bf98 "oversubscribed distance tree" */
} zinf_refs;
extern zinf_refs g_zinf;

typedef struct zinf_calls {                   /* one per retail call site (rhost: retail call gates); fn = the pointer
                                               * retail calls through ([z+0x20] / [z+0x24] / [s+0x38]) */
    /* 0x4f3f10 zcalloc / 0x4f3f30 zcfree */
    void *(*crt_calloc)(uint32_t n, uint32_t size);   /* 0x4f3f1a → 0x4fdf74 (calloc; depth 0x8) */
    void (*crt_free)(void *p);                        /* 0x4f3f35 → 0x4fb15f _free (depth 0x4) */
    /* 0x4f2990 inflateInit2_ */
    void *(*a_state)(zi_alloc_fn fn, void *opaque, uint32_t n, uint32_t size);  /* 0x4f29ef (1, 24; depth 0x14) */
    /* 0x4f2940 inflateEnd */
    void (*f_state)(zi_free_fn fn, void *opaque, void *p);                      /* 0x4f2970 (depth 0xc) */
    /* 0x4f2fe0 inflate_blocks_reset */
    void (*f_reset_blens)(zi_free_fn fn, void *opaque, void *p);                /* 0x4f300c (BTREE / DTREE; 0x14) */
    uint32_t (*c_reset)(zi_check_fn fn, uint32_t adler, const uint8_t *buf, uint32_t len);  /* 0x4f304f (0, NULL, 0;
                                                                                 * depth 0x14) */
    /* 0x4f3060 inflate_blocks_new */
    void *(*a_blocks)(zi_alloc_fn fn, void *opaque, uint32_t n, uint32_t size); /* 0x4f3073 (1, 64; depth 0x1c) */
    void *(*a_hufts)(zi_alloc_fn fn, void *opaque, uint32_t n, uint32_t size);  /* 0x4f308b (8, 1440; depth 0x1c) */
    void (*f_new_blocks0)(zi_free_fn fn, void *opaque, void *p);                /* 0x4f309d (no hufts: s; depth 0x18) */
    void *(*a_window)(zi_alloc_fn fn, void *opaque, uint32_t n, uint32_t size); /* 0x4f30b2 (1, 1 << w; depth 0x1c) */
    void (*f_new_hufts)(zi_free_fn fn, void *opaque, void *p);                  /* 0x4f30c7 (no window: hufts; 0x18) */
    void (*f_new_blocks1)(zi_free_fn fn, void *opaque, void *p);                /* 0x4f30cb (then s; depth 0x20) */
    /* 0x4f3100 inflate_blocks */
    void *(*a_blens)(zi_alloc_fn fn, void *opaque, uint32_t n, uint32_t size);  /* 0x4f3455 (258 + HLIT + HDIST, 4;
                                                                                 * depth 0x58) */
    void (*f_blens_done)(zi_free_fn fn, void *opaque, void *p);                 /* 0x4f37b8 (DTREE → CODES; 0x54) */
    void (*f_blens_bits)(zi_free_fn fn, void *opaque, void *p);                 /* 0x4f3a71 (trees_bits error; 0x54) */
    void (*f_blens_repeat)(zi_free_fn fn, void *opaque, void *p);               /* 0x4f3b03 (bit length repeat; 0x54) */
    void (*f_blens_dyn)(zi_free_fn fn, void *opaque, void *p);                  /* 0x4f3b5e (trees_dynamic data error;
                                                                                 * depth 0x54) */
    /* 0x4f3d30 inflate_blocks_free (cdecl pops deferred: the depths grow) */
    void (*f_free_window)(zi_free_fn fn, void *opaque, void *p);                /* 0x4f3d4f (depth 0x20) */
    void (*f_free_hufts)(zi_free_fn fn, void *opaque, void *p);                 /* 0x4f3d56 (depth 0x28) */
    void (*f_free_blocks)(zi_free_fn fn, void *opaque, void *p);                /* 0x4f3d5a (depth 0x30) */
    /* 0x4f3f40 inflate_codes_new / 0x4f4650 inflate_codes_free */
    void *(*a_codes)(zi_alloc_fn fn, void *opaque, uint32_t n, uint32_t size);  /* 0x4f3f4c (1, 28; depth 0xc) */
    void (*f_codes)(zi_free_fn fn, void *opaque, void *p);                      /* 0x4f465d (depth 0x8) */
    /* 0x4f4670 inflate_trees_bits */
    void *(*a_bits_v)(zi_alloc_fn fn, void *opaque, uint32_t n, uint32_t size); /* 0x4f4687 (19, 4; depth 0x18) */
    void (*f_bits_v_over)(zi_free_fn fn, void *opaque, void *p);                /* 0x4f46db (oversubscribed; 0x1c) */
    void (*f_bits_v)(zi_free_fn fn, void *opaque, void *p);                     /* 0x4f4705 (else; depth 0x1c) */
    /* 0x4f4bd0 inflate_trees_dynamic */
    void *(*a_dyn_v)(zi_alloc_fn fn, void *opaque, uint32_t n, uint32_t size);  /* 0x4f4bec (288, 4; depth 0x20) */
    void (*f_dyn_v_ok)(zi_free_fn fn, void *opaque, void *p);                   /* 0x4f4ca0 (success; depth 0x1c) */
    void (*f_dyn_v)(zi_free_fn fn, void *opaque, void *p);                      /* 0x4f4d14 (errors; depth 0x1c) */
    /* 0x4f4d60 inflate_flush */
    uint32_t (*c_flush0)(zi_check_fn fn, uint32_t adler, const uint8_t *buf, uint32_t len);  /* 0x4f4db9 (to the
                                                                                 * window's end or write; depth 0x20) */
    uint32_t (*c_flush1)(zi_check_fn fn, uint32_t adler, const uint8_t *buf, uint32_t len);  /* 0x4f4e47 (wrapped
                                                                                 * part; depth 0x20) */
} zinf_calls;
extern zinf_calls g_zinf_calls;

/* the port → port calls that reach a gate site (or huft_build's stale entry, below): direct by default; rhost binds
 * each to a wrapper that pushes the callee's context at the caller's entry − depth − 4 (a callee with several callers
 * has no unique parent edge) */
typedef struct zinf_edges {
    int32_t (*init2)(zi_stream *z, int32_t w, const char *version, int32_t stream_size);   /* 0x4f2aa1 (depth 0x10) */
    zi_blocks *(*init2_bnew)(zi_stream *z, zi_check_fn c, uint32_t w);                     /* 0x4f2a41 (depth 0x14) */
    int32_t (*init2_end_mem)(zi_stream *z);                                                /* 0x4f2a54 (depth 0xc) */
    int32_t (*init2_reset)(zi_stream *z);                                                  /* 0x4f2a64 (depth 0xc) */
    int32_t (*init2_end_w)(zi_stream *z);                                                  /* 0x4f2a72 (depth 0xc) */
    void (*reset_breset)(zi_blocks *s, zi_stream *z, uint32_t *c);                         /* 0x4f292d (depth 0x10) */
    int32_t (*end_bfree)(zi_blocks *s, zi_stream *z);                                      /* 0x4f2960 (depth 0xc) */
    int32_t (*inf_blocks)(zi_blocks *s, zi_stream *z, int32_t r);                          /* 0x4f2bd7 (depth 0x1c) */
    void (*inf_breset)(zi_blocks *s, zi_stream *z, uint32_t *c);                           /* 0x4f2c18 (depth 0x1c) */
    void (*breset_cfree)(zi_codes *c, zi_stream *z);                                       /* 0x4f301d (depth 0x10) */
    void (*bnew_breset)(zi_blocks *s, zi_stream *z, uint32_t *c);                          /* 0x4f30f1 (depth 0x1c) */
    zi_codes *(*blk_cnew_fixed)(uint32_t bl, uint32_t bd, zi_huft *tl, zi_huft *td, zi_stream *z);  /* 0x4f3204 (0x74) */
    int32_t (*blk_tbits)(uint32_t *c, uint32_t *bb, zi_huft **tb, zi_huft *hp, zi_stream *z);       /* 0x4f3548 (0x60) */
    int32_t (*blk_tdyn)(uint32_t nl, uint32_t nd, uint32_t *c, uint32_t *bl, uint32_t *bd, zi_huft **tl, zi_huft **td,
                        zi_huft *hp, zi_stream *z);                                        /* 0x4f3774 (depth 0x70) */
    zi_codes *(*blk_cnew_dyn)(uint32_t bl, uint32_t bd, zi_huft *tl, zi_huft *td, zi_stream *z);    /* 0x4f379d (0x60) */
    void (*blk_cfree)(zi_codes *c, zi_stream *z);                                          /* 0x4f381b (depth 0x54) */
    void (*bfree_breset)(zi_blocks *s, zi_stream *z, uint32_t *c);                         /* 0x4f3d3f (depth 0x18) */
    int32_t (*tbits_huft)(const uint32_t *b, uint32_t n, uint32_t s, const uint32_t *d, const uint32_t *e, zi_huft **t,
                          uint32_t *m, zi_huft *hp, uint32_t *hn, uint32_t *v);            /* 0x4f46c0 (depth 0x3c) */
    int32_t (*tdyn_huft_l)(const uint32_t *b, uint32_t n, uint32_t s, const uint32_t *d, const uint32_t *e, zi_huft **t,
                           uint32_t *m, zi_huft *hp, uint32_t *hn, uint32_t *v);           /* 0x4f4c31 (depth 0x3c) */
    int32_t (*tdyn_huft_d)(const uint32_t *b, uint32_t n, uint32_t s, const uint32_t *d, const uint32_t *e, zi_huft **t,
                           uint32_t *m, zi_huft *hp, uint32_t *hn, uint32_t *v);           /* 0x4f4c79 (depth 0x3c) */
    /* huft_build's entry: its table entry r's initial word / base (never fully set by retail: [entry ESP − 0xD8] /
     * [− 0xD4] of its frame — stale stack; the port's default: 0) */
    void (*huft_r0)(zi_huft *r);
} zinf_edges;
extern zinf_edges g_zinf_edges;

int32_t zi_inflateReset(zi_stream *z);                                          /* FUN_004f2900 */
int32_t zi_inflateEnd(zi_stream *z);                                            /* FUN_004f2940 */
int32_t zi_inflateInit2_(zi_stream *z, int32_t w, const char *version, int32_t stream_size);  /* FUN_004f2990 */
int32_t zi_inflateInit_(zi_stream *z, const char *version, int32_t stream_size);              /* FUN_004f2a90 */
int32_t zi_inflate(zi_stream *z, int32_t f);                                    /* FUN_004f2ab0 */
void zi_blocks_reset(zi_blocks *s, zi_stream *z, uint32_t *c);                  /* FUN_004f2fe0 */
zi_blocks *zi_blocks_new(zi_stream *z, zi_check_fn c, uint32_t w);              /* FUN_004f3060 */
int32_t zi_inflate_blocks(zi_blocks *s, zi_stream *z, int32_t r);                       /* FUN_004f3100 */
int32_t zi_blocks_free(zi_blocks *s, zi_stream *z);                             /* FUN_004f3d30 */
uint32_t zi_adler32(uint32_t adler, const uint8_t *buf, uint32_t len);          /* FUN_004f3dc0 */
void *zi_zcalloc(void *opaque, uint32_t items, uint32_t size);                  /* FUN_004f3f10 */
void zi_zcfree(void *opaque, void *p);                                          /* FUN_004f3f30 */
zi_codes *zi_codes_new(uint32_t bl, uint32_t bd, zi_huft *tl, zi_huft *td, zi_stream *z);     /* FUN_004f3f40 */
int32_t zi_inflate_codes(zi_blocks *s, zi_stream *z, int32_t r);                        /* FUN_004f3f80 */
void zi_codes_free(zi_codes *c, zi_stream *z);                                  /* FUN_004f4650 */
int32_t zi_trees_bits(uint32_t *c, uint32_t *bb, zi_huft **tb, zi_huft *hp, zi_stream *z);    /* FUN_004f4670 */
int32_t zi_huft_build(const uint32_t *b, uint32_t n, uint32_t s, const uint32_t *d, const uint32_t *e, zi_huft **t,
                      uint32_t *m, zi_huft *hp, uint32_t *hn, uint32_t *v);    /* FUN_004f4720 */
int32_t zi_trees_dynamic(uint32_t nl, uint32_t nd, uint32_t *c, uint32_t *bl, uint32_t *bd, zi_huft **tl,
                         zi_huft **td, zi_huft *hp, zi_stream *z);              /* FUN_004f4bd0 */
int32_t zi_trees_fixed(uint32_t *bl, uint32_t *bd, zi_huft **tl, zi_huft **td);  /* FUN_004f4d30 */
int32_t zi_flush(zi_blocks *s, zi_stream *z, int32_t r);                        /* FUN_004f4d60 */
int32_t zi_fast(uint32_t bl, uint32_t bd, zi_huft *tl, zi_huft *td, zi_blocks *s, zi_stream *z);  /* FUN_004f4e90 */
