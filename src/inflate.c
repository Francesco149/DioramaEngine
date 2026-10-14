/* inflate.c — zlib-wrapped deflate decoder. See inflate.h.
 * Canonical-Huffman decoding with a 9-bit first-level lookup table; the stream format is
 * RFC 1951, the wrapper RFC 1950. Not a port of retail code: retail uses zlib 1.1.4, whose
 * output is fully determined by the stream, so any correct decoder gives the same bytes. */
#include "inflate.h"
#include <string.h>

#define MAXBITS 15
#define FASTBITS 9

typedef struct {
    uint16_t fast[1 << FASTBITS];   /* (len << 12) | sym for codes <= FASTBITS bits, 0 = slow */
    uint16_t count[MAXBITS + 1];
    uint16_t symbol[320];
} huff_t;

typedef struct {
    const uint8_t *in; size_t inlen, inpos;
    uint32_t bitbuf; int bitcnt;
    uint8_t *out; size_t outcap, outpos;
    int err;
} st_t;

static inline int need(st_t *s, int n)
{
    while (s->bitcnt < n) {
        if (s->inpos >= s->inlen) { s->err = INFLATE_ERR_INPUT; return 0; }
        s->bitbuf |= (uint32_t)s->in[s->inpos++] << s->bitcnt;
        s->bitcnt += 8;
    }
    return 1;
}
static inline uint32_t getbits(st_t *s, int n)
{
    if (!n) return 0;
    if (!need(s, n)) return 0;
    uint32_t v = s->bitbuf & ((1u << n) - 1);
    s->bitbuf >>= n; s->bitcnt -= n;
    return v;
}

static uint16_t bitrev(uint16_t v, int n)
{
    uint16_t r = 0;
    for (int i = 0; i < n; i++) { r = (uint16_t)((r << 1) | (v & 1)); v >>= 1; }
    return r;
}

/* build from code lengths; returns 0 ok, <0 over-subscribed, >0 incomplete (allowed for
 * single-code distance trees, as zlib allows) */
static int build(huff_t *h, const uint8_t *len, int n)
{
    uint16_t offs[MAXBITS + 1];
    memset(h->count, 0, sizeof h->count);
    memset(h->fast, 0, sizeof h->fast);
    for (int i = 0; i < n; i++) h->count[len[i]]++;
    if (h->count[0] == n) return 0;
    int left = 1;
    for (int b = 1; b <= MAXBITS; b++) {
        left <<= 1; left -= h->count[b];
        if (left < 0) return -1;
    }
    offs[1] = 0;
    for (int b = 1; b < MAXBITS; b++) offs[b + 1] = (uint16_t)(offs[b] + h->count[b]);
    for (int i = 0; i < n; i++) if (len[i]) h->symbol[offs[len[i]]++] = (uint16_t)i;
    /* fast table: canonical codes in order, bit-reversed (deflate is LSB-first) */
    int code = 0, idx = 0;
    for (int b = 1; b <= FASTBITS; b++) {
        for (int k = 0; k < h->count[b]; k++, idx++, code++) {
            uint16_t r = bitrev((uint16_t)code, b);
            for (int fill = r; fill < (1 << FASTBITS); fill += 1 << b)
                h->fast[fill] = (uint16_t)((b << 12) | h->symbol[idx]);
        }
        code <<= 1;
    }
    return left;
}

static int decode(st_t *s, const huff_t *h)
{
    /* fast path when enough bits are buffered (or can be) */
    if (s->bitcnt < FASTBITS) {
        while (s->bitcnt < FASTBITS && s->inpos < s->inlen) {
            s->bitbuf |= (uint32_t)s->in[s->inpos++] << s->bitcnt;
            s->bitcnt += 8;
        }
    }
    if (s->bitcnt >= FASTBITS) {
        uint16_t e = h->fast[s->bitbuf & ((1u << FASTBITS) - 1)];
        if (e) { int l = e >> 12; s->bitbuf >>= l; s->bitcnt -= l; return e & 0xfff; }
    }
    /* canonical slow path, one bit at a time */
    int code = 0, first = 0, index = 0;
    for (int len = 1; len <= MAXBITS; len++) {
        code |= (int)getbits(s, 1);
        if (s->err) return -1;
        int count = h->count[len];
        if (code - count < first) return h->symbol[index + (code - first)];
        index += count; first += count; first <<= 1; code <<= 1;
    }
    s->err = INFLATE_ERR_DATA;
    return -1;
}

static const uint16_t LBASE[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
                                    35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
static const uint8_t LEXT[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
static const uint16_t DBASE[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
                                    257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
static const uint8_t DEXT[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };

static int codes(st_t *s, const huff_t *lc, const huff_t *dc)
{
    for (;;) {
        int sym = decode(s, lc);
        if (sym < 0) return s->err;
        if (sym < 256) {
            if (s->outpos >= s->outcap) return INFLATE_ERR_OUTPUT;
            s->out[s->outpos++] = (uint8_t)sym;
        } else if (sym == 256) {
            return 0;
        } else {
            sym -= 257;
            if (sym >= 29) return INFLATE_ERR_DATA;
            size_t len = LBASE[sym] + getbits(s, LEXT[sym]);
            int ds = decode(s, dc);
            if (ds < 0) return s->err;
            if (ds >= 30) return INFLATE_ERR_DATA;
            size_t dist = DBASE[ds] + getbits(s, DEXT[ds]);
            if (s->err) return s->err;
            if (dist > s->outpos) return INFLATE_ERR_DATA;   /* "invalid distance too far back" */
            if (len > s->outcap - s->outpos) return INFLATE_ERR_OUTPUT;
            uint8_t *d = s->out + s->outpos;
            const uint8_t *p = d - dist;
            for (size_t i = 0; i < len; i++) d[i] = p[i];
            s->outpos += len;
        }
    }
}

static int fixed(st_t *s)
{
    static huff_t lc, dc;
    static int built;
    if (!built) {
        uint8_t l[288];
        int i = 0;
        for (; i < 144; i++) l[i] = 8;
        for (; i < 256; i++) l[i] = 9;
        for (; i < 280; i++) l[i] = 7;
        for (; i < 288; i++) l[i] = 8;
        build(&lc, l, 288);
        for (i = 0; i < 30; i++) l[i] = 5;
        build(&dc, l, 30);
        built = 1;
    }
    return codes(s, &lc, &dc);
}

static int dynamic(st_t *s)
{
    static const uint8_t ORD[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
    uint8_t lens[320];
    huff_t lc, dc;
    int nlen = (int)getbits(s, 5) + 257, ndist = (int)getbits(s, 5) + 1, ncode = (int)getbits(s, 4) + 4;
    if (s->err) return s->err;
    if (nlen > 286 || ndist > 30) return INFLATE_ERR_DATA;   /* "too many length or distance symbols" */
    int i = 0;
    for (; i < ncode; i++) lens[ORD[i]] = (uint8_t)getbits(s, 3);
    for (; i < 19; i++) lens[ORD[i]] = 0;
    if (s->err) return s->err;
    if (build(&lc, lens, 19) != 0) return INFLATE_ERR_DATA;   /* code-length code must be complete */
    for (i = 0; i < nlen + ndist;) {
        int sym = decode(s, &lc);
        if (sym < 0) return s->err;
        if (sym < 16) { lens[i++] = (uint8_t)sym; continue; }
        uint8_t v = 0; int rep;
        if (sym == 16) {
            if (i == 0) return INFLATE_ERR_DATA;
            v = lens[i - 1]; rep = 3 + (int)getbits(s, 2);
        } else if (sym == 17) rep = 3 + (int)getbits(s, 3);
        else rep = 11 + (int)getbits(s, 7);
        if (s->err) return s->err;
        if (i + rep > nlen + ndist) return INFLATE_ERR_DATA;
        while (rep--) lens[i++] = v;
    }
    if (lens[256] == 0) return INFLATE_ERR_DATA;   /* no end-of-block code */
    int e = build(&lc, lens, nlen);
    if (e < 0 || (e > 0 && nlen - lc.count[0] != 1)) return INFLATE_ERR_DATA;
    e = build(&dc, lens + nlen, ndist);
    if (e < 0 || (e > 0 && ndist - dc.count[0] != 1)) return INFLATE_ERR_DATA;
    return codes(s, &lc, &dc);
}

/* drop the partial byte; give back whole bytes the decoder's lookahead already pulled in */
static void align(st_t *s)
{
    s->inpos -= (size_t)(s->bitcnt >> 3);
    s->bitbuf = 0; s->bitcnt = 0;
}

static int stored(st_t *s)
{
    align(s);
    if (s->inpos + 4 > s->inlen) return INFLATE_ERR_INPUT;
    unsigned len = s->in[s->inpos] | (s->in[s->inpos + 1] << 8);
    unsigned nlen = s->in[s->inpos + 2] | (s->in[s->inpos + 3] << 8);
    s->inpos += 4;
    if (len != (~nlen & 0xffffu)) return INFLATE_ERR_DATA;   /* "invalid stored block lengths" */
    if (s->inpos + len > s->inlen) return INFLATE_ERR_INPUT;
    if (len > s->outcap - s->outpos) return INFLATE_ERR_OUTPUT;
    memcpy(s->out + s->outpos, s->in + s->inpos, len);
    s->inpos += len; s->outpos += len;
    return 0;
}

static uint32_t adler32(const uint8_t *p, size_t n)
{
    uint32_t a = 1, b = 0;
    while (n) {
        size_t k = n < 5552 ? n : 5552;
        n -= k;
        while (k--) { a += *p++; b += a; }
        a %= 65521; b %= 65521;
    }
    return (b << 16) | a;
}

int inflate_zlib(const uint8_t *in, size_t inlen, uint8_t *out, size_t outcap, size_t *outlen, size_t *inused)
{
    st_t s = { in, inlen, 0, 0, 0, out, outcap, 0, 0 };
    int r = 0;
    if (outlen) *outlen = 0;
    if (inused) *inused = 0;
    if (inlen < 2) return INFLATE_ERR_INPUT;
    unsigned cmf = in[0], flg = in[1];
    if (((cmf << 8) | flg) % 31) return INFLATE_ERR_HEADER;
    if ((cmf & 0x0f) != 8) return INFLATE_ERR_HEADER;
    if ((cmf >> 4) + 8 > 15) return INFLATE_ERR_HEADER;
    if (flg & 0x20) return INFLATE_ERR_DICT;
    s.inpos = 2;
    int last;
    do {
        last = (int)getbits(&s, 1);
        int type = (int)getbits(&s, 2);
        if (s.err) { r = s.err; break; }
        if (type == 0) r = stored(&s);
        else if (type == 1) r = fixed(&s);
        else if (type == 2) r = dynamic(&s);
        else r = INFLATE_ERR_DATA;
    } while (!r && !last);
    if (!r) {
        align(&s);   /* the trailer is byte aligned */
        if (s.inpos + 4 > s.inlen) r = INFLATE_ERR_INPUT;
        else {
            uint32_t want = ((uint32_t)in[s.inpos] << 24) | ((uint32_t)in[s.inpos + 1] << 16) |
                            ((uint32_t)in[s.inpos + 2] << 8) | in[s.inpos + 3];
            s.inpos += 4;
            if (want != adler32(out, s.outpos)) r = INFLATE_ERR_DATA;   /* "incorrect data check" */
        }
    }
    if (outlen) *outlen = s.outpos;
    if (inused) *inused = s.inpos;
    return r;
}
