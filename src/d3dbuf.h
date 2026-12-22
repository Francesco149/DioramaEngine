/* d3dbuf.h — the renderer's vertex / index buffer wrappers (retail: a D3D buffer pointer, its
 * creation descriptor, and a ring position for streaming draws).
 *
 * A ring lock (FUN_004e0ee0 / FUN_004e1030) appends `count` elements at `pos` with
 * D3DLOCK_NOOVERWRITE, or — when the buffer is marked to discard, or `pos + count` would reach
 * `cap` (unsigned, >=) — restarts at 0 with D3DLOCK_DISCARD. The caller passes the byte offset it
 * computed from `pos` beforehand; it is used only when the ring does not restart. Success
 * (D3D_OK exactly for ring locks, any non-negative HRESULT for the plain IB lock) hands back the
 * start element, marks the buffer locked and advances `pos`; the mapped pointer is returned
 * either way (NULL unless D3D set it).
 *
 * Both structs have retail's exact layout (dx9 instances: vertex buffers 0x28 apart from
 * 0x569e98, index buffers 0x24 apart from 0x5e28c0), so tools/rhost can run the port on
 * retail's own objects. With software vertex processing (`g_rd->swvp`, rdevice.h) creation adds
 * D3DUSAGE_SOFTWAREPROCESSING and uses D3DPOOL_SYSTEMMEM. */
#pragma once
#include <stdint.h>
#include <d3d9.h>

typedef struct d3dvbuf {              /* 0x28 bytes */
    IDirect3DVertexBuffer9 *vb;       /* +0x00 */
    D3DVERTEXBUFFER_DESC desc;        /* +0x04 Format 100 (VERTEXDATA), Type 6, Usage, Pool, Size, FVF */
    uint32_t cap;                     /* +0x1C capacity, vertices */
    uint32_t pos;                     /* +0x20 next free vertex of the ring */
    uint8_t locked;                   /* +0x24 */
    uint8_t discard;                  /* +0x25 the next ring lock discards (set at creation for D3DUSAGE_DYNAMIC) */
} d3dvbuf;

typedef struct d3dibuf {              /* 0x24 bytes */
    IDirect3DIndexBuffer9 *ib;        /* +0x00 */
    D3DINDEXBUFFER_DESC desc;         /* +0x04 Format 101/102 (INDEX16/32), Type 7, Usage, Pool, Size */
    uint32_t cap;                     /* +0x18 capacity, indices */
    uint32_t pos;                     /* +0x1C */
    uint8_t locked;                   /* +0x20 */
    uint8_t discard;                  /* +0x21 (never set by creation) */
} d3dibuf;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(d3dvbuf) == 0x28 && __builtin_offsetof(d3dvbuf, pos) == 0x20, "d3dvbuf");
_Static_assert(sizeof(d3dibuf) == 0x24 && __builtin_offsetof(d3dibuf, locked) == 0x20, "d3dibuf");
#endif

HRESULT d3dvbuf_create(d3dvbuf *b, IDirect3DDevice9 *dev, uint32_t fvf, uint32_t count, uint32_t stride,
                       uint32_t pool, uint32_t usage);                                             /* FUN_004e0e10 */
void *d3dvbuf_lock_ring(d3dvbuf *b, uint32_t count, uint32_t *start, uint32_t off_bytes, uint32_t size_bytes);   /* FUN_004e0ee0 */
void d3dvbuf_unlock(d3dvbuf *b);                                                                   /* FUN_004e0df0 */
void d3dvbuf_release(d3dvbuf *b);                                                                  /* FUN_004e10a0 */
uint8_t d3dvbuf_put(d3dvbuf *b, const void *src, uint32_t n, uint32_t *start);                    /* FUN_0042c970: 28-byte vertices */
uint8_t d3dvbuf_put2(d3dvbuf *b, const void *src, uint32_t n, uint32_t *start);   /* FUN_00428720 (thiscall) */

HRESULT d3dibuf_create(d3dibuf *b, IDirect3DDevice9 *dev, uint32_t count, uint32_t isize, uint32_t pool,
                       uint32_t usage);                                                            /* FUN_004e0f70 */
void *d3dibuf_lock(d3dibuf *b, uint32_t count, uint32_t *start, uint32_t off_bytes, uint32_t size_bytes);        /* FUN_004e0fe0 */
void *d3dibuf_lock_ring(d3dibuf *b, uint32_t count, uint32_t *start, uint32_t off_bytes, uint32_t size_bytes);   /* FUN_004e1030 */
void d3dibuf_unlock(d3dibuf *b);                                                                   /* FUN_004e0f50 */
void d3dibuf_release(d3dibuf *b);                                                                  /* FUN_004e10e0 */
/* Felghana: not ported, as in Ys VI (0x4e2db0..0x4e2e80): the SSE root pair 0x51f610 / 0x51f630 and its two dispatchers 0x51f6a0 / 0x51f6d0 —
 * nothing calls them, their pointers 0x57c708 / 0x57c70c are read by nobody else. */
