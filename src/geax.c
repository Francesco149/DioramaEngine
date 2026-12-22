/* geax.c — the EAX listener. See geax.h. */
#include "geax.h"
#include "retail_data.h"

#include <string.h>

static uint32_t s_level;
geax_refs g_geax = { &s_level };

/* the GUIDs retail passes by address (.rdata) */
RETAIL_STATIC(0x5483c8, const GUID, s_iid_3dbuf, [1]) = {   /* IID_IDirectSound3DBuffer */
    { 0x279afa86, 0x4981, 0x11ce, { 0xa5, 0x21, 0x00, 0x20, 0xaf, 0x0b, 0xe5, 0x60 } } };
RETAIL_STATIC(0x548418, const GUID, s_iid_propset, [1]) = {   /* IID_IKsPropertySet */
    { 0x31efac30, 0x515c, 0x11d0, { 0xa9, 0xaa, 0x00, 0xaa, 0x00, 0x61, 0xbe, 0x93 } } };
RETAIL_STATIC(0x53b118, const GUID, s_eax20_listener, [1]) = {   /* DSPROPSETID_EAX20_ListenerProperties */
    { 0x0306a6a8, 0xb224, 0x11d2, { 0x99, 0xe5, 0x00, 0x00, 0xe8, 0xd8, 0xc7, 0x22 } } };
RETAIL_STATIC(0x53b128, const GUID, s_eax20_buffer, [1]) = {   /* DSPROPSETID_EAX20_BufferProperties */
    { 0x0306a6a7, 0xb224, 0x11d2, { 0x99, 0xe5, 0x00, 0x00, 0xe8, 0xd8, 0xc7, 0x22 } } };
RETAIL_STATIC(0x53b138, const GUID, s_eax_reverb, [1]) = {   /* DSPROPSETID_EAX_ReverbProperties (EAX 1.0) */
    { 0x4a4e6fc1, 0xc341, 0x11d1, { 0xb7, 0x3a, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } } };
RETAIL_STATIC(0x53b148, const GUID, s_eax_bufreverb, [1]) = {   /* DSPROPSETID_EAXBUFFER_ReverbProperties (EAX 1.0) */
    { 0x4a4e6fc0, 0xc341, 0x11d1, { 0xb7, 0x3a, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } } };
RETAIL_STATIC(0x539598, const uint32_t, s_census_ids, [16]) = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
RETAIL_STATIC(0x531350, const float, s_reverb_mix, [1]) = { 0.2f };

#define QI(p, iid, out) ((IUnknown *)(void *)(p))->lpVtbl->QueryInterface((IUnknown *)(void *)(p), (iid), (void **)(out))
#define REL(p) ((IUnknown *)(void *)(p))->lpVtbl->Release((IUnknown *)(void *)(p))

/* FUN_004eeb10 / YSF_0052a710 (cdecl; /GS): a static 3D buffer (DSBUFFERDESC 0x24 bytes, flags 0x12 = CTRL3D | STATIC, 2 · rate bytes;
 * the format PCM mono at `rate`, bits (a word: shr 3 for the block, movzx · rate for the bytes per second), cbSize 0x12 —
 * retail's literal) made on `ds`; failed: its HRESULT. Then *level 0 and, in turn, its IDirectSound3DBuffer into *b3d, the
 * 3D buffer's IKsPropertySet into *ps and EAX 2.0's listener set (0x53b118) id 1 supported (both get and set bits): *level
 * 0x200. Any step refused: *ps and *b3d released and cleared, the property set asked again of the buffer itself and EAX 1.0's
 * reverb sets 0x53b138 / 0x53b148 id 0 both get + set: *level 0x100. Returns the buffer's HRESULT (≥ 0) on every path past
 * it (the support out starts 0; each test is `and 3; cmp cl, 3`) */
int32_t eax_probe(uint32_t *level, IDirectSoundBuffer **buf, IDirectSound3DBuffer **b3d, IKsPropertySet **ps,
                  IDirectSound8 *ds, uint32_t rate, uint32_t bits)
{
    const uint16_t b = (uint16_t)bits;
    WAVEFORMATEX wf;
    memset(&wf, 0, sizeof wf);
    wf.wFormatTag = 1;                                                /* WAVE_FORMAT_PCM */
    wf.nChannels = 1;
    wf.nSamplesPerSec = rate;
    wf.wBitsPerSample = b;
    wf.nBlockAlign = (uint16_t)(b >> 3);
    wf.nAvgBytesPerSec = (uint32_t)(uint16_t)(b >> 3) * rate;         /* movzx eax, ax; imul eax, edx */
    wf.cbSize = 0x12;
    DSBUFFERDESC d;
    memset(&d, 0, sizeof d);
    d.dwSize = 0x24;
    d.dwFlags = 0x12;
    d.dwBufferBytes = rate + rate;                                    /* add edx, edx */
    d.lpwfxFormat = &wf;
    const HRESULT hr = IDirectSound8_CreateSoundBuffer(ds, &d, buf, NULL);   /* 0x4eebe2 (vt + 0xC) */
    if (hr < 0) return hr;
    *level = 0;
    DWORD sup = 0;
    if (QI(*buf, s_iid_3dbuf, b3d) == 0 &&                            /* 0x4eec0d */
        QI(*b3d, s_iid_propset, ps) == 0 &&                           /* 0x4eec20 */
        IKsPropertySet_QuerySupport(*ps, s_eax20_listener, 1, &sup) == 0 &&   /* 0x4eec3a (vt + 0x14) */
        (uint8_t)(sup & 3) == 3) {
        *level = 0x200;
        return hr;
    }
    if (*ps) { REL(*ps); *ps = NULL; }                                /* 0x4eec77 */
    if (*b3d) { REL(*b3d); *b3d = NULL; }                             /* 0x4eec8b */
    if (QI(*buf, s_iid_propset, ps) == 0 &&                           /* 0x4eeca0 */
        IKsPropertySet_QuerySupport(*ps, s_eax_reverb, 0, &sup) == 0 && (uint8_t)(sup & 3) == 3 &&   /* 0x4eecba */
        IKsPropertySet_QuerySupport(*ps, s_eax_bufreverb, 0, &sup) == 0 && (uint8_t)(sup & 3) == 3)  /* 0x4eecdf */
        *level = 0x100;
    return hr;
}

/* FUN_004eee40 (thiscall, retn 0Ch): the probe into the level 0x5e6c50 and +0x4C / +0x50 / +4 (rate, bits a word); failed
 * (≠ 0, also a success code): E_FAIL; else the census */
int32_t eaxl_init(gm_eaxl *x, IDirectSound8 *ds, uint32_t rate, uint32_t bits)
{
    if (eax_probe(g_geax.level, (IDirectSoundBuffer **)(void *)&GEAX_BUF(x), (IDirectSound3DBuffer **)(void *)&GEAX_B3D(x),
                  (IKsPropertySet **)(void *)&x->iface, ds, rate, bits) != 0)   /* 0x4eee63 */
        return (int32_t)0x80004005;
    return eaxl_census(x);                                            /* 0x4eee7a */
}

/* FUN_004eee00 / YSF_0052a960 (thiscall): +8 cleared; no EAX level: E_FAIL; else each of the 16 ids (.rdata 0x539598) asked in turn (a
 * negative answer ends it with that; the support test itself always answers 0) */
int32_t eaxl_census(gm_eaxl *x)
{
    x->unk_08 = 0;
    if (*g_geax.level == 0) return (int32_t)0x80004005;
    for (uint32_t i = 0; i < 16; i++) {
        const int32_t r = eaxl_support(x, s_census_ids[i]);           /* 0x4eee29 */
        if (r < 0) return r;
    }
    return 0;
}

/* FUN_004eed90 / YSF_0052a900 (thiscall, retn 4): the level 0x100 (EAX 1.0) asks EAX 2.0's LISTENER set (0x53b118) with id 0, any other
 * level the buffer set (0x53b128) with `id` (retail's order: `jne` past the 0x53b118 / 0 pair); supported for both get and
 * set: +8 |= 1 << id (shl by cl). The support out is the argument's own slot, zeroed first. Returns 0 */
int32_t eaxl_support(gm_eaxl *x, uint32_t id)
{
    DWORD sup = 0;
    const GUID *set = s_eax20_buffer;
    uint32_t prop = id;
    if (*g_geax.level == 0x100) { set = s_eax20_listener; prop = 0; }
    IKsPropertySet *p = (IKsPropertySet *)x->iface;                   /* +4: no null test (the census runs only with a level) */
    if (IKsPropertySet_QuerySupport(p, set, prop, &sup) == 0 && (uint8_t)(sup & 3) == 3)   /* 0x4eedcc */
        x->unk_08 |= 1u << (id & 31);
    return 0;
}

/* FUN_004eee90 / YSF_0052aaa0 (thiscall, retn 4): with a property set (+4): env's two dwords into +0x44 / +0x48; the level 0x100: EAX 1.0
 * reverb's property 1 = +0x44 (4 bytes) then property 2 = 0.2f (.rdata 0x531350, through the argument's slot); else EAX
 * 2.0 listener's 11 = +0x44 then 9 = 125. No instance data. Returns the last Set's HRESULT; no property set: 0 */
int32_t eaxl_env(gm_eaxl *x, const float *env)
{
    IKsPropertySet *p = (IKsPropertySet *)x->iface;
    if (!p) return 0;
    memcpy(&x->unk_44, &env[0], 4);
    memcpy(&x->unk_48, &env[1], 4);
    if (*g_geax.level == 0x100) {
        IKsPropertySet_Set(p, s_eax_reverb, 1, NULL, 0, &x->unk_44, 4);   /* 0x4eeed2 (vt + 0x10) */
        float mix = s_reverb_mix[0];                                  /* fld dword 0x531350; fstp dword */
        return IKsPropertySet_Set((IKsPropertySet *)x->iface, s_eax_reverb, 2, NULL, 0, &mix, 4);   /* 0x4eeef9 */
    }
    IKsPropertySet_Set(p, s_eax20_listener, 11, NULL, 0, &x->unk_44, 4);  /* 0x4eef0b */
    int32_t room = 125;
    return IKsPropertySet_Set((IKsPropertySet *)x->iface, s_eax20_listener, 9, NULL, 0, &room, 4);
}
