/* rani.c — the sprite-animation textures. See rani.h. */
#include "rani.h"
#include "rdevice.h"
#include "image.h"

/* FUN_004018f0 / YSF_004016e0 (thiscall): release the old texture, CreateTexture(w, h, 1 level, usage 0, fmt, D3DPOOL_MANAGED); on
 * success the size, the scale and the scaled size (fild × scale, scale × fimul: each rounded to a float) */
HRESULT anitex_create(anitex *t, int32_t w, int32_t h, uint32_t fmt, float scale)
{
    if (t->tex) {
        IDirect3DTexture9_Release(t->tex);
        t->tex = NULL;
    }
    const HRESULT hr = IDirect3DDevice9_CreateTexture(g_rd->dev, (UINT)w, (UINT)h, 1, 0, (D3DFORMAT)fmt, D3DPOOL_MANAGED, &t->tex, NULL);
    if (hr < 0) return hr;
    t->w = w;
    t->scale = scale;
    t->h = h;
    t->fmt = fmt;
    t->sw = (float)((long double)w * scale);
    t->sh = (float)((long double)scale * h);
    return 0;
}

/* FUN_00401ef0 / YSF_00401750 (thiscall): lock level 0; through an Image32 / Image16 view of it (other formats: nothing) clear the
 * last rectangle, then decode `src` with `pal` into the frame's; unlock; remember the rectangle. A failed lock
 * returns its status and changes nothing; else retail's EAX holds the frame's y1. */
int32_t anitex_upload(anitex *t, const uint8_t *src, const uint32_t *pal, const ani_frame *fr)
{
    D3DLOCKED_RECT lr;
    const HRESULT hr = IDirect3DTexture9_LockRect(t->tex, 0, &lr, NULL, 0);
    if (hr < 0) return hr;
    rimage m = { NULL, (uint8_t *)lr.pBits, lr.Pitch, t->w, t->h, NULL };
    if (t->fmt == D3DFMT_A8R8G8B8) {
        img32_clear(&m, t->rect);
        m.bits += m.pitch * fr->y0 + 4 * fr->x0;
        m.w = fr->x1 - fr->x0;
        m.h = fr->y1 - fr->y0;
        img32_rle(&m, pal, src);
    } else if (t->fmt == D3DFMT_A4R4G4B4) {
        img16_clear(&m, t->rect);
        m.bits += m.pitch * fr->y0 + 2 * fr->x0;
        m.w = fr->x1 - fr->x0;
        m.h = fr->y1 - fr->y0;
        img16_rle(&m, pal, src);
    }
    IDirect3DTexture9_UnlockRect(t->tex, 0);
    t->rect[0] = fr->x0;
    t->rect[1] = fr->y0;
    t->rect[2] = fr->x1;
    t->rect[3] = fr->y1;
    return fr->y1;
}
