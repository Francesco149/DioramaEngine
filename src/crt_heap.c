/* crt_heap.c — the VC9 heap as retail runs it: the SYSTEM heap. _heap_init 0x50e45f does HeapCreate(mt == 0, 0x1000, 0)
 * and sets __active_heap 0x5e780c = 1 (__SYSTEM_HEAP) unconditionally — no __heap_select, no _GetLinkerVersion check:
 * the 48-byte body has no other path, and no other code writes 0x5e780c (data_xrefs: _heap_init only writes it). So
 * every malloc / calloc / realloc / free / _msize is HeapAlloc / HeapAlloc(HEAP_ZERO_MEMORY) / HeapReAlloc / HeapFree /
 * HeapSize on _crtheap 0x5e759c, through retail's IAT slots (rhost: its deterministic heap arena under them, so block
 * addresses = pure retail's as long as the call sequence is the same). The V6 small-block-heap branches
 * (__active_heap == 3: __sbh_*) are dead code in this exe and are not ported (docs/findings/msvc-crt.md "The heap").
 * The *_crt wrappers' retry (Sleep 0, 1000, … up to _maxwait 0x5e7580) only runs when _maxwait ≠ 0 (never set here). */
#include "crt_core.h"

#define C g_crt_calls
#define HEAP ((HANDLE)CRT_P(*g_crt.crtheap))

/* FUN_0050e45f / YSF_0053bfd9 (_heap_init) */
int32_t crt_heap_init(int32_t mt)
{
    HANDLE h = C.hi_create(mt == 0, 0x1000u, 0);
    *g_crt.crtheap = CRT_A(h);
    if (!h) return 0;
    *g_crt.active_heap = 1;
    return 1;
}

/* FUN_004fcd9e / YSF_0053289d (_callnewh): the decoded new handler's verdict (none: 0) */
int32_t crt_callnewh(uint32_t n)
{
    uint32_t h = crt_decode_pointer(*g_crt.pnhheap);
    return h && ((int (*)(uint32_t))CRT_P(h))(n) != 0;
}

/* FUN_004fb061 / YSF_005317f6 (malloc): > _HEAP_MAXREQ (0xffffffe0) → _callnewh, ENOMEM; no heap → R6030 + exit(255); HeapAlloc(n or
 * 1); on failure the new handler is consulted only under _newmode (never set: operator new consults it itself) */
void *crt_malloc(uint32_t n)
{
    if (n > 0xffffffe0u) {
        crt_callnewh(n);
        *crt_errno() = CRT_ENOMEM;
        return NULL;
    }
    for (;;) {
        void *p;
        if (!*g_crt.crtheap) {
            crt_ff_msgbanner();
            crt_nmsg_write(30);
            crt_exit_process(0xff);
        }
        if (*g_crt.active_heap == 1) {
            p = C.ma_alloc(HEAP, 0, n ? n : 1);
        } else {
            /* __active_heap 3 (V6): __sbh_alloc_block first — dead in this exe (see the top comment) */
            p = C.ma_alloc(HEAP, 0, ((n ? n : 1) + 15u) & ~15u);
        }
        if (p) return p;
        if (!*g_crt.newmode) {
            *crt_errno() = CRT_ENOMEM;
            *crt_errno() = CRT_ENOMEM;   /* retail stores it twice (0x4fb100, 0x4fb107) */
            return NULL;
        }
        if (!crt_callnewh(n)) {
            *crt_errno() = CRT_ENOMEM;
            return NULL;
        }
    }
}

/* FUN_004fb15f / YSF_0053199f (free): HeapFree; failure → errno from GetLastError (doserrno untouched) */
void crt_free(void *p)
{
    if (!p) return;
    /* __active_heap 3: __sbh_find_block / __sbh_free_block under _HEAP_LOCK first — dead */
    if (!C.fr_free(HEAP, 0, p)) {
        int32_t *e = crt_errno();
        *e = crt_get_errno_from_oserr(C.fr_lasterr());
    }
}

/* FUN_00513151 / YSF_0053eb17 (_calloc_impl): num · size overflow → ENOMEM + _invalid_parameter; HeapAlloc(HEAP_ZERO_MEMORY, total
 * or 1); failure: *perr = ENOMEM (errno is the caller's business) */
void *crt_calloc_impl(uint32_t num, uint32_t size, int32_t *perr)
{
    if (num && 0xffffffe0u / num < size) {
        *crt_errno() = CRT_ENOMEM;
        crt_invalid_parameter();
        return NULL;
    }
    uint32_t total = num * size, n = total ? total : 1;
    for (;;) {
        void *p = NULL;
        if (n <= 0xffffffe0u) {
            if (*g_crt.active_heap == 3) n = (n + 15u) & ~15u;   /* the V6 rounding (+ __sbh_alloc_block: dead) */
            p = C.ci_alloc(HEAP, HEAP_ZERO_MEMORY, n);
        }
        if (p) return p;
        if (!*g_crt.newmode) {
            if (perr) *perr = CRT_ENOMEM;
            return NULL;
        }
        if (!crt_callnewh(n)) {
            if (perr) *perr = CRT_ENOMEM;
            return NULL;
        }
    }
}

/* FUN_004fdf74 / YSF_00533706 (calloc) */
void *crt_calloc(uint32_t num, uint32_t size)
{
    int32_t err = 0;
    void *p = crt_calloc_impl(num, size, &err);
    if (!p && err && crt_errno()) *crt_errno() = err;
    return p;
}

/* FUN_0051c438 / YSF_0054094d (realloc), the system-heap path: NULL → malloc; 0 → free, NULL; HeapReAlloc(0); failure: without
 * _newmode errno from GetLastError (0x51c640), with it the new handler (declined: errno from GetLastError, 0x51c5b3);
 * > _HEAP_MAXREQ: _callnewh, ENOMEM */
void *crt_realloc(void *p, uint32_t n)
{
    if (!p) return crt_malloc(n);
    if (!n) {
        crt_free(p);
        return NULL;
    }
    /* __active_heap 3: the __sbh_resize_block / __sbh_alloc_block + memcpy path — dead */
    while (n <= 0xffffffe0u) {
        if (!n) n = 1;
        void *q = C.ra_realloc(HEAP, 0, p, n);
        if (q) return q;
        if (!*g_crt.newmode) {
            int32_t *e = crt_errno();
            *e = crt_get_errno_from_oserr(C.ra_lasterr());
            return NULL;
        }
        if (!crt_callnewh(n)) {
            int32_t *e = crt_errno();
            *e = crt_get_errno_from_oserr(C.ra_lasterr_nh());
            return NULL;
        }
    }
    crt_callnewh(n);
    *crt_errno() = CRT_ENOMEM;
    return NULL;
}

/* FUN_0050b040 / YSF_00536521 (_msize): NULL → EINVAL + _invalid_parameter, −1; else HeapSize */
uint32_t crt_msize(void *p)
{
    if (!p) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return 0xffffffffu;
    }
    /* __active_heap 3: the SBH block's size word − 9 — dead */
    return (uint32_t)C.ms_size(HEAP, 0, p);
}

/* the *_crt retry: Sleep(0), Sleep(1000), … while the wait stays ≤ _maxwait (0: no retry) */
static uint32_t next_wait(uint32_t w)
{
    uint32_t n = w + 1000u;
    return n > *g_crt.maxwait ? 0xffffffffu : n;
}

/* FUN_00504c07 / YSF_00536442 (_malloc_crt) */
void *crt_malloc_crt(uint32_t n)
{
    uint32_t w = 0;
    void *p;
    do {
        p = crt_malloc(n);
        if (p || !*g_crt.maxwait) break;
        C.mc_sleep(w);
        w = next_wait(w);
    } while (w != 0xffffffffu);
    return p;
}

/* FUN_00504c4c / YSF_00536487 (_calloc_crt) */
void *crt_calloc_crt(uint32_t num, uint32_t size)
{
    uint32_t w = 0;
    void *p;
    do {
        p = crt_calloc_impl(num, size, NULL);
        if (p || !*g_crt.maxwait) break;
        C.cc_sleep(w);
        w = next_wait(w);
    } while (w != 0xffffffffu);
    return p;
}

/* FUN_00504c98 / YSF_005364d3 (_realloc_crt) */
void *crt_realloc_crt(void *blk, uint32_t n)
{
    uint32_t w = 0;
    void *p;
    do {
        p = crt_realloc(blk, n);
        if (p || !n || !*g_crt.maxwait) break;
        C.rc_sleep(w);
        w = next_wait(w);
    } while (w != 0xffffffffu);
    return p;
}

/* FUN_004f87fa / YSF_0052fee5 (operator new): malloc until it succeeds or the new handler declines; then std::bad_alloc — built once
 * into 0x5e6d38 (bit 0 of 0x5e6d44; its destructor atexit'd), copied, thrown (_CxxThrowException: the EH runtime is
 * unported — call fields) */
void *crt_new(uint32_t n)
{
    for (;;) {
        void *p = crt_malloc(n);
        if (p) return p;
        if (!crt_callnewh(n)) break;
    }
    uint8_t exc[12];
    if (!(*g_crt.nomem_once & 1)) {
        *g_crt.nomem_once |= 1;
        C.nw_badalloc_ctor(g_crt.nomem_obj);
        crt_atexit(g_crt.badalloc_dtor);
    }
    C.nw_badalloc_copy(exc, g_crt.nomem_obj);
    C.nw_throw(exc, g_crt.ti_badalloc);
}

/* FUN_004f5c68 / YSF_0052eead (operator new[]): operator new */
void *crt_new_arr(uint32_t n) { return crt_new(n); }

/* FUN_004f5f4d / YSF_0052f0b2 (operator delete): free */
void crt_delete(void *p) { crt_free(p); }

/* FUN_004f5e66 / YSF_0052efaf (operator delete[]): operator delete */
void crt_delete_arr(void *p) { crt_delete(p); }

/* FUN_004fac2a / YSF_005318c0 (_aligned_offset_malloc): align a power of two (≥ 4), off < n; the block's address stored in the dword
 * before the aligned pointer (gap = (−off) & 3 bytes kept for the pointer's own alignment) */
void *crt_aligned_offset_malloc(uint32_t n, uint32_t align, uint32_t off)
{
    if ((align - 1) & align) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return NULL;
    }
    if (off && off >= n) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return NULL;
    }
    if (align <= 4) align = 4;
    uint32_t a1 = align - 1, gap = (0u - off) & 3u, pad = gap + a1 + 4;
    if (n > pad + n) {
        *crt_errno() = CRT_ENOMEM;
        return NULL;
    }
    uint8_t *blk = crt_malloc(pad + n);
    if (!blk) return NULL;
    uint32_t r = ((CRT_A(blk) + pad + off) & ~a1) - off;
    *(uint32_t *)CRT_P(r - gap - 4) = CRT_A(blk);
    return CRT_P(r);
}

/* FUN_004fad47 / YSF_00531988 (_aligned_malloc) */
void *crt_aligned_malloc(uint32_t n, uint32_t align) { return crt_aligned_offset_malloc(n, align, 0); }

/* FUN_004fad2d / YSF_0053196e (_aligned_free): the block address at ((p & ~3) − 4) */
void crt_aligned_free(void *p)
{
    if (p) crt_free(CRT_P(*(uint32_t *)CRT_P((CRT_A(p) & ~3u) - 4)));
}

/* FUN_004fdad0 / YSF_00532cbf (_freea): a heap-marked _malloca block (marker 0xDDDD 8 bytes below) is freed; a stack one (0xCCCC) not */
void crt_freea(void *p)
{
    if (p && *(uint32_t *)((uint8_t *)p - 8) == 0xddddu) crt_free((uint8_t *)p - 8);
}
