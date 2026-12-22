/* d3dbuf.c — the renderer's vertex / index buffer wrappers. See d3dbuf.h. */
#include <string.h>
#include "d3dbuf.h"
#include "rdevice.h"

/* FUN_004e0e10 / YSF_005216b0 (Felghana: pool 0 and usage DYNAMIC | WRITEONLY folded in) */
HRESULT d3dvbuf_create(d3dvbuf *b, IDirect3DDevice9 *dev, uint32_t fvf, uint32_t count, uint32_t stride,
                       uint32_t pool, uint32_t usage)
{
    if (g_rd->swvp) { usage |= D3DUSAGE_SOFTWAREPROCESSING; pool = D3DPOOL_SYSTEMMEM; }
    b->discard = (usage >> 9) & 1;                     /* D3DUSAGE_DYNAMIC */
    b->pos = 0;
    b->cap = count;
    b->desc.Format = D3DFMT_VERTEXDATA;
    b->desc.Size = count * stride;
    b->desc.Type = D3DRTYPE_VERTEXBUFFER;
    b->desc.FVF = fvf;
    b->desc.Pool = (D3DPOOL)pool;
    b->desc.Usage = usage;
    return IDirect3DDevice9_CreateVertexBuffer(dev, count * stride, usage, fvf, (D3DPOOL)pool, &b->vb, NULL);
}

/* FUN_004e0ee0 / YSF_00521730 */
void *d3dvbuf_lock_ring(d3dvbuf *b, uint32_t count, uint32_t *start, uint32_t off_bytes, uint32_t size_bytes)
{
    void *p = NULL;
    DWORD flags = D3DLOCK_NOOVERWRITE;
    if (b->discard || b->pos + count >= b->cap) {
        b->discard = 0;
        b->pos = 0;
        flags = D3DLOCK_DISCARD;
        off_bytes = 0;
    }
    if (IDirect3DVertexBuffer9_Lock(b->vb, off_bytes, size_bytes, &p, flags) == D3D_OK) {
        *start = b->pos;
        b->locked = 1;
        b->pos += count;
    }
    return p;
}

/* FUN_004e0df0 */
void d3dvbuf_unlock(d3dvbuf *b)
{
    if (b->locked && b->vb) {
        IDirect3DVertexBuffer9_Unlock(b->vb);
        b->locked = 0;
    }
}

/* FUN_0042c970 / YSF_00412900 (thiscall): append n 28-byte vertices to the ring (lock, copy, unlock); 1 when written.
 * Retail returns the flag in AL (its callers test AL only). */
uint8_t d3dvbuf_put(d3dvbuf *b, const void *src, uint32_t n, uint32_t *start)
{
    void *p = d3dvbuf_lock_ring(b, n, start, 28 * b->pos, 28 * n);
    if (!p) return 0;
    memcpy(p, src, 28 * n);
    d3dvbuf_unlock(b);
    return 1;
}

/* FUN_00428720 (thiscall): byte-identical to 0x42c970 */
uint8_t d3dvbuf_put2(d3dvbuf *b, const void *src, uint32_t n, uint32_t *start) { return d3dvbuf_put(b, src, n, start); }

/* FUN_004e10a0 / YSF_0051a1b0 YSF_0051a230 YSF_0051a2b0 YSF_0051a330 YSF_0051a3b0 YSF_0051a430 YSF_0051a4b0 YSF_0051a530 (the eight global
 * buffers' destructors at exit, inlined): a buffer still locked without a D3D object is left alone */
void d3dvbuf_release(d3dvbuf *b)
{
    if (b->locked) {
        if (!b->vb) return;
        IDirect3DVertexBuffer9_Unlock(b->vb);
        b->locked = 0;
    }
    if (b->vb) {
        IDirect3DVertexBuffer9_Release(b->vb);
        b->vb = NULL;
    }
}

/* FUN_004e0f70 */
HRESULT d3dibuf_create(d3dibuf *b, IDirect3DDevice9 *dev, uint32_t count, uint32_t isize, uint32_t pool,
                       uint32_t usage)
{
    if (g_rd->swvp) { usage |= D3DUSAGE_SOFTWAREPROCESSING; pool = D3DPOOL_SYSTEMMEM; }
    D3DFORMAT fmt = isize != 2 ? D3DFMT_INDEX32 : D3DFMT_INDEX16;
    b->pos = 0;
    b->cap = count;
    b->desc.Size = count * isize;
    b->desc.Format = fmt;
    b->desc.Type = D3DRTYPE_INDEXBUFFER;
    b->desc.Pool = (D3DPOOL)pool;
    b->desc.Usage = usage;
    return IDirect3DDevice9_CreateIndexBuffer(dev, count * isize, usage, fmt, (D3DPOOL)pool, &b->ib, NULL);
}

/* FUN_004e0fe0 / YSF_0051d1a0: a plain lock at the caller's offset (flags 0) */
void *d3dibuf_lock(d3dibuf *b, uint32_t count, uint32_t *start, uint32_t off_bytes, uint32_t size_bytes)
{
    void *p = NULL;
    if (IDirect3DIndexBuffer9_Lock(b->ib, off_bytes, size_bytes, &p, 0) >= 0) {
        *start = b->pos;
        b->locked = 1;
        b->pos += count;
    }
    return p;
}

/* FUN_004e1030 / YSF_005217b0 */
void *d3dibuf_lock_ring(d3dibuf *b, uint32_t count, uint32_t *start, uint32_t off_bytes, uint32_t size_bytes)
{
    void *p = NULL;
    DWORD flags = D3DLOCK_NOOVERWRITE;
    if (b->discard || b->pos + count >= b->cap) {
        b->discard = 0;
        b->pos = 0;
        flags = D3DLOCK_DISCARD;
        off_bytes = 0;
    }
    if (IDirect3DIndexBuffer9_Lock(b->ib, off_bytes, size_bytes, &p, flags) == D3D_OK) {
        *start = b->pos;
        b->locked = 1;
        b->pos += count;
    }
    return p;
}

/* FUN_004e0f50 / YSF_00521790 */
void d3dibuf_unlock(d3dibuf *b)
{
    if (b->locked && b->ib) {
        IDirect3DIndexBuffer9_Unlock(b->ib);
        b->locked = 0;
    }
}

/* FUN_004e10e0 / YSF_0051a630 (stdcall) / YSF_0051a5b0 (the first global one's destructor, inlined) */
void d3dibuf_release(d3dibuf *b)
{
    if (b->locked) {
        if (!b->ib) return;
        IDirect3DIndexBuffer9_Unlock(b->ib);
        b->locked = 0;
    }
    if (b->ib) {
        IDirect3DIndexBuffer9_Release(b->ib);
        b->ib = NULL;
    }
}
