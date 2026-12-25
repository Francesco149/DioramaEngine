/* rh_dinput.c — a fake DirectInput8 for retail Ys VI: the keyboard is the input script.
 *
 * Retail (FUN_004d0670): DirectInput8Create(hinst, 0x800, IID_IDirectInput8A) → mouse
 * (FUN_004d02f0: CreateDevice(GUID_SysMouse), SetCooperativeLevel, SetDataFormat, SetProperty
 * BUFFERSIZE 16, Acquire), joystick (FUN_004d0500: EnumDevices(DI8DEVCLASS_GAMECTRL) — none
 * unless the trace declares a pad, so it returns E_FAIL, which retail ignores), keyboard (FUN_004d03b0:
 * CreateDevice(GUID_SysKeyboard), SetDataFormat, SetCooperativeLevel, Acquire).
 *
 * Nothing touches real DirectInput: the keyboard reports the trace's held LEVEL for the current
 * frame (GetDeviceState), and level changes at each frame boundary are queued as buffered edge
 * events (GetDeviceData: dwOfs = DIK, dwData 0x80/0, dwTimeStamp = virtual ms, dwSequence
 * monotonic). The mouse never moves unless the trace has "mouse" lines (rh_trace.c): then GetDeviceState(DIMOUSESTATE)
 * reports the motion since the last read (the level's change at each frame boundary), the wheel (× 120) and the buttons. Numpad handling (FUN_00407690: WM_KEYDOWN, which
 * rhost otherwise drops) reads GetAsyncKeyState / GetKeyboardState and injects keybd_event: a virtual keyboard state here —
 * Shift = the trace's level, NumLock = the {"numlock": 1} header, toggled by DIK_NUMLOCK (0x45) or an injected VK_NUMLOCK. A
 * numpad digit pressed with NumLock on and Shift up (Windows sends VK_NUMPADn then, VK_HOME … otherwise) and F1 post their
 * WM_KEYDOWN (Felghana's 0x408c70: F2..F5, F11, F12 too); every other key's is a no-op in retail (0x407690 looks at no other) and is not posted. An injected key's
 * device events join the keyboard's buffer (GetDeviceData; its down / up fall inside one frame: no level).
 * --record: the level comes from the real keyboard (GetAsyncKeyState while the game window is
 * foreground), sampled once per frame boundary and written to the trace — the game is fed
 * through the same fake, so a recording replays bit-exactly. (OpenSummoners DI7 origin.)
 *
 * The virtual game pad (2026-11-30): only when the trace has a {"gamepad": …} line (rh_trace.c) — every other run sees no
 * game controller, exactly as before (no object allocated, nothing logged differently but the EnumDevices line).
 * EnumDevices(GAMECTRL) calls retail's callback (0x4d0420) once per pad with a fixed DIDEVICEINSTANCEA; CreateDevice of
 * its instance GUID gives a fake device: GetCapabilities (attached, gamepad, force feedback when "ff" > 0), EnumObjects
 * (the axes X Y Z Rx Ry Rz in DIJOYSTATE order, the first "ff" of them FF actuators; buttons, POVs), Get/SetProperty
 * (DIPROP_RANGE per axis — retail sets −1024..1024 —, the rest accepted), Acquire / Unacquire (a state: Poll and
 * GetDeviceState answer DIERR_NOTACQUIRED while unacquired — retail's pad_open acquires only after its effects were
 * made, so "ff": 0 exercises input_pad's re-acquire path), GetDeviceState = DIJOYSTATE (0x50 bytes) of the trace's
 * level for the frame (axes from −1024..1024 onto each axis' range; POVs beyond "povs" centred; buttons beyond
 * "buttons" up), CreateEffect (ff > 0: a fake effect whose Start / Stop / SetParameters are counted; else
 * DIERR_UNSUPPORTED). All of it on the virtual clock's frame boundary, nothing from the real DirectInput. */
#include "rhost.h"
#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif
#include <dinput.h>

#define S_OK_ 0
#define DIERR_NOTFOUND_  ((HRESULT)0x80070002L)
#define E_NOTIMPL_       ((HRESULT)0x80004001L)

/* the device GUIDs retail passes, read from its .rdata (dinput8.lib's copies; src/retail_data.h's rule: no retail bytes in
 * our binaries): GUID_SysKeyboard {6F1D2B61-D5A0-11CF-BFC7-444553540000}, GUID_SysMouse {6F1D2B60-…} */
#define kGUID_SysKeyboard ED_GUID_SysKeyboard
#define kGUID_SysMouse    ED_GUID_SysMouse

typedef struct { void **vtbl; LONG refs; int kind; } fake_t;   /* kind 1 keyboard, 2 mouse */

static uint8_t g_level[256];
static rh_mouse g_mlev, g_mprev;     /* the latched mouse level; the level the last mouse GetDeviceState reported from */
static int g_mhas;
typedef struct { DWORD ofs, data, ts, seq; UINT_PTR app; } dod_t;   /* DIDEVICEOBJECTDATA (DI8: 20 bytes) */
static dod_t g_q[512]; static int g_qh, g_qn;
static DWORD g_seq;
static long g_gds_calls, g_gdd_calls, g_events;
static int g_kbd_created;
static uint32_t g_numlock = 2;       /* the virtual NumLock toggle (2: the trace's header not read yet) */
static long g_vk_down, g_vk_inj;     /* WM_KEYDOWNs posted, keybd_events retail injected */
static uint32_t numlock(void) { if (g_numlock > 1) g_numlock = (uint32_t)rh_trace_numlock(); return g_numlock; }
static uint8_t g_vk_of[256];

static void enqueue(DWORD ofs, DWORD data)
{
    if (g_qn == 512) { g_qh = (g_qh + 1) & 511; g_qn--; }
    dod_t *e = &g_q[(g_qh + g_qn) & 511];
    e->ofs = ofs; e->data = data; e->ts = rh_vms(); e->seq = ++g_seq; e->app = 0;
    g_qn++; g_events++;
}
static void record_sample(uint8_t out[256])
{
    memset(out, 0, 256);
    HWND fg = GetForegroundWindow(); DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    if (pid != GetCurrentProcessId()) return;
    for (int sc = 1; sc < 256; sc++)
        if (g_vk_of[sc] && (GetAsyncKeyState(g_vk_of[sc]) & 0x8000)) out[sc] = 0x80;
}
static void level_to(const uint8_t next[256]);
static rh_padstate g_pad_level;
static void pad_to(uint32_t frame)
{
    if (!rh_trace_gamepad()) return;
    const rh_padstate *p = rh_trace_pad(frame);
    if (O.log_input && memcmp(p, &g_pad_level, sizeof *p)) {
        char b[160]; int o = 0;
        for (int i = 0; i < 32; i++) if (p->btn[i]) o += snprintf(b + o, sizeof b - o, " %d", i + 1);
        b[o] = 0;
        rh_log("input f%u pad x %d y %d z %d rx %d ry %d rz %d pov %ld buttons%s\n", g_frame, p->axis[0], p->axis[1], p->axis[2],
               p->axis[3], p->axis[4], p->axis[5], (long)(int32_t)p->pov[0], o ? b : " -");
    }
    g_pad_level = *p;
}
void rh_dinput_frame(uint32_t frame)
{
    uint8_t next[256];
    if (O.record) { record_sample(next); rh_trace_record(frame, next); }
    else memcpy(next, rh_trace_keys(frame), 256);
    level_to(next);
    if (!O.record) pad_to(frame);
    const rh_mouse *m = O.record ? NULL : rh_trace_mouse(frame);
    if (m) {
        if (!g_mhas) { g_mprev = *m; g_mprev.wheel = 0; }   /* the first latch: no motion */
        g_mhas = 1;
        if (g_mprev.wheel) g_mprev.wheel = 0;               /* last frame's notches were reported (or are dropped) */
        g_mlev = *m;
        if (m->wheel) rh_post_wheel(m->wheel);
    }
}
const rh_mouse *rh_dinput_mouse(void) { return g_mhas ? &g_mlev : NULL; }
/* rh_serve.c: the level for the frame about to run, from the command loop instead of the trace (the pad: the trace's —
 * a session replaying a pad scenario gets its pad; commands cannot drive it) */
void rh_dinput_set(uint32_t frame, const uint8_t keys[256]) { level_to(keys); pad_to(frame); }
/* the window messages of this frame's presses that retail's window procedure looks at (0x407690) */
static void post_presses(const uint8_t next[256])
{
    static const uint8_t pad_vk[14] = { VK_NUMPAD7, VK_NUMPAD8, VK_NUMPAD9, 0, VK_NUMPAD4, VK_NUMPAD5, VK_NUMPAD6, 0,
                                        VK_NUMPAD1, VK_NUMPAD2, VK_NUMPAD3, VK_NUMPAD0 };      /* DIK 0x47.. */
    #define PRESS(sc) ((next[sc] & 0x80) && !(g_level[sc] & 0x80))
    if (PRESS(0x45)) g_numlock = !numlock();
    if (PRESS(0x3b)) { g_vk_down++; rh_post_keydown(VK_F1, 0x3b); }
    if (!strcmp(g_ed->tag, "ysf")) {                /* Felghana's 0x408c70 also looks at F2..F5 (the cheat keys), F11, F12 (the quick save) */
        for (int sc = 0x3c; sc <= 0x3f; sc++) if (PRESS(sc)) { g_vk_down++; rh_post_keydown(VK_F2 + sc - 0x3c, sc); }
        for (int sc = 0x57; sc <= 0x58; sc++) if (PRESS(sc)) { g_vk_down++; rh_post_keydown(VK_F11 + sc - 0x57, sc); }
    }
    if (numlock() && !((next[0x2a] | next[0x36]) & 0x80))
        for (int sc = 0x47; sc <= 0x52; sc++)
            if (PRESS(sc) && pad_vk[sc - 0x47]) { g_vk_down++; rh_post_keydown(pad_vk[sc - 0x47], sc); }
    #undef PRESS
}
static void level_to(const uint8_t next[256])
{
    if (!O.record) post_presses(next);
    /* Print Screen: retail never reads it through DirectInput — its window procedure takes WM_KEYUP VK_SNAPSHOT (the
     * screenshot 0x430410); the trace's DIK_SYSRQ (0xB7) release posts one (rhost.c rh_post_snapshot_keyup) */
    if ((g_level[0xB7] & 0x80) && !(next[0xB7] & 0x80)) rh_post_snapshot_keyup();
    if (!g_kbd_created) { memcpy(g_level, next, 256); return; }
    for (int sc = 0; sc < 256; sc++)
        if ((next[sc] ^ g_level[sc]) & 0x80) {
            enqueue((DWORD)sc, next[sc] & 0x80);
            if (O.log_input) rh_log("input f%u DIK %02x %s\n", g_frame, sc, next[sc] ? "down" : "up");
        }
    memcpy(g_level, next, 256);
}

/* ---- the virtual game pad (only with a {"gamepad"} trace line) ---- */
#define DIERR_NOTACQUIRED_ ((HRESULT)0x8007000CL)
#define DIERR_UNSUPPORTED_ ((HRESULT)0x80004001L)
#define DIERR_INVALIDPARAM_ ((HRESULT)0x80070057L)
#define NPAD 4
#define NFX 32
typedef struct { void **vtbl; LONG refs; int kind; int idx; } fake_pad_t;      /* kind 3 pad, 4 effect (idx = its number) */
static fake_pad_t *g_pad[NPAD], *g_fx[NFX];
static int g_nfx;
static int g_pad_acq[NPAD];
static LONG g_pad_lo[NPAD][8], g_pad_hi[NPAD][8];
static long g_pad_enum, g_pad_gds, g_pad_notacq, g_pad_poll, g_fx_start, g_fx_stop, g_fx_set, g_fx_made;
static const rh_padcfg *pad_cfg(void) { return rh_trace_gamepad(); }
/* the instance / product GUIDs of virtual pad i (not real hardware's; retail only hands them back to CreateDevice) */
static GUID pad_guid(int i, int product)
{
    GUID g = { 0x44494f52u + (unsigned)product, 0x4144, 0x4d41, { 0x50, 0x41, 0x44, 0x00, 0x00, 0x00, 0x00, (uint8_t)i } };
    return g;
}
/* the axes' / buttons' / POVs' standard GUIDs, read from retail's .rdata (dinput8.lib's copies, as the keyboard's above:
 * no retail bytes in our binaries): GUID_XAxis .. GUID_RzAxis 0x548068 [6] (X Y Z Rx Ry Rz), GUID_Button 0x5480d8,
 * GUID_POV 0x5480f8 (retail reads none of them back) */
#define kAxisGuid ED_GUID_Axes
#define kButtonGuid ED_GUID_Button
#define kPovGuid ED_GUID_Pov
static const char *const kAxisName[6] = { "X Axis", "Y Axis", "Z Axis", "X Rotation", "Y Rotation", "Z Rotation" };

static HRESULT WINAPI f_QI(fake_t *s, REFIID r, void **o) { (void)r; *o = s; s->refs++; return S_OK_; }
static ULONG WINAPI f_AddRef(fake_t *s) { return (ULONG)++s->refs; }
static ULONG WINAPI f_Release(fake_t *s) { return (ULONG)(s->refs > 0 ? --s->refs : 0); }
static HRESULT WINAPI f_ok0(fake_t *s) { (void)s; return S_OK_; }
static HRESULT WINAPI f_ok1(fake_t *s, void *a) { (void)s; (void)a; return S_OK_; }
static HRESULT WINAPI f_ok2(fake_t *s, void *a, void *b) { (void)s; (void)a; (void)b; return S_OK_; }
static HRESULT WINAPI f_ok3(fake_t *s, void *a, void *b, void *c) { (void)s; (void)a; (void)b; (void)c; return S_OK_; }
static HRESULT WINAPI f_ni1(fake_t *s, void *a) { (void)s; (void)a; return E_NOTIMPL_; }
static HRESULT WINAPI f_ni2(fake_t *s, void *a, void *b) { (void)s; (void)a; (void)b; return E_NOTIMPL_; }
static HRESULT WINAPI f_ni3(fake_t *s, void *a, void *b, void *c) { (void)s; (void)a; (void)b; (void)c; return E_NOTIMPL_; }
static HRESULT WINAPI f_ni4(fake_t *s, void *a, void *b, void *c, void *d) { (void)s; (void)a; (void)b; (void)c; (void)d; return E_NOTIMPL_; }

static HRESULT WINAPI d_GetDeviceState(fake_t *s, DWORD n, void *buf)
{
    g_gds_calls++;
    memset(buf, 0, n);
    if (s->kind == 1) memcpy(buf, g_level, n < 256 ? n : 256);
    if (s->kind == 2 && g_mhas && n >= 16) {   /* DIMOUSESTATE: lX lY lZ relative since the last read, rgbButtons[4] */
        LONG d[3] = { g_mlev.x - g_mprev.x, g_mlev.y - g_mprev.y, (LONG)g_mlev.wheel * 120 - (LONG)g_mprev.wheel * 120 };
        memcpy(buf, d, 12);
        memcpy((uint8_t *)buf + 12, g_mlev.btn, 4);
        g_mprev = g_mlev;
    }
    return S_OK_;
}
static HRESULT WINAPI d_GetDeviceData(fake_t *s, DWORD cb, void *rg, DWORD *inout, DWORD fl)
{
    g_gdd_calls++;
    if (s->kind != 1) { *inout = 0; return S_OK_; }
    DWORD want = *inout, got = 0;
    int peek = (fl & 1) != 0;   /* DIGDD_PEEK */
    int h = g_qh, n = g_qn;
    while (got < want && n) {
        if (rg) { memset((uint8_t *)rg + got * cb, 0, cb); memcpy((uint8_t *)rg + got * cb, &g_q[h], cb < sizeof(dod_t) ? cb : sizeof(dod_t)); }
        h = (h + 1) & 511; n--; got++;
    }
    if (!peek) { g_qh = h; g_qn = n; }
    *inout = got;
    return S_OK_;
}
static HRESULT WINAPI d_GetCapabilities(fake_t *s, void *caps) { (void)s; (void)caps; return S_OK_; }
static void *g_dev_vt[32] = {
    f_QI, f_AddRef, f_Release,
    d_GetCapabilities,   /* 3  GetCapabilities */
    f_ni4,               /* 4  EnumObjects */
    f_ni2,               /* 5  GetProperty */
    f_ok2,               /* 6  SetProperty */
    f_ok0,               /* 7  Acquire */
    f_ok0,               /* 8  Unacquire */
    d_GetDeviceState,    /* 9  */
    d_GetDeviceData,     /* 10 */
    f_ok1,               /* 11 SetDataFormat */
    f_ok1,               /* 12 SetEventNotification */
    f_ok2,               /* 13 SetCooperativeLevel */
    f_ni3,               /* 14 GetObjectInfo */
    f_ni1,               /* 15 GetDeviceInfo */
    f_ok2,               /* 16 RunControlPanel */
    f_ok3,               /* 17 Initialize */
    f_ni4,               /* 18 CreateEffect */
    f_ni4,               /* 19 EnumEffects */
    f_ni2,               /* 20 GetEffectInfo */
    f_ni1,               /* 21 GetForceFeedbackState */
    f_ni1,               /* 22 SendForceFeedbackCommand */
    f_ni4,               /* 23 EnumCreatedEffectObjects */
    f_ni1,               /* 24 Escape */
    f_ok0,               /* 25 Poll */
    f_ni4,               /* 26 SendDeviceData */
    f_ni4,               /* 27 EnumEffectsInFile */
    f_ni4,               /* 28 WriteEffectToFile */
    f_ni4,               /* 29 BuildActionMap */
    f_ni4,               /* 30 SetActionMap */
    f_ni1,               /* 31 GetImageInfo */
};
static fake_t *g_kbd, *g_mouse;

static HRESULT WINAPI p_GetCapabilities(fake_pad_t *s, DIDEVCAPS *c)
{
    (void)s;
    const rh_padcfg *k = pad_cfg();
    if (!c || c->dwSize < sizeof(DIDEVCAPS_DX3)) return DIERR_INVALIDPARAM_;
    DWORD n = c->dwSize;
    memset(c, 0, n);
    c->dwSize = n;
    c->dwFlags = DIDC_ATTACHED | DIDC_POLLEDDATAFORMAT | (k->ff ? DIDC_FORCEFEEDBACK | DIDC_FFFADE | DIDC_FFATTACK : 0);
    c->dwDevType = DI8DEVTYPE_GAMEPAD | (DI8DEVTYPEGAMEPAD_STANDARD << 8) | DIDEVTYPE_HID;
    c->dwAxes = (DWORD)k->axes;
    c->dwButtons = (DWORD)k->buttons;
    c->dwPOVs = (DWORD)k->povs;
    if (n >= sizeof(DIDEVCAPS)) { c->dwFFSamplePeriod = k->ff ? 10000 : 0; c->dwFFMinTimeResolution = k->ff ? 10000 : 0; c->dwFirmwareRevision = 1; c->dwHardwareRevision = 1; }
    return S_OK_;
}
static HRESULT WINAPI p_EnumObjects(fake_pad_t *s, LPDIENUMDEVICEOBJECTSCALLBACKA cb, void *ref, DWORD fl)
{
    (void)s;
    const rh_padcfg *k = pad_cfg();
    DIDEVICEOBJECTINSTANCEA o;
    const DWORD types = fl & 0xff;   /* DIDFT_ALL = 0: every object; else the type bits asked */
    for (int i = 0; i < k->axes; i++) {
        if (types && !(types & DIDFT_AXIS)) break;
        memset(&o, 0, sizeof o);
        o.dwSize = sizeof o;
        o.guidType = kAxisGuid[i];
        o.dwOfs = (DWORD)(4 * i);
        o.dwType = DIDFT_ABSAXIS | DIDFT_MAKEINSTANCE(i);
        o.dwFlags = DIDOI_ASPECTPOSITION | (i < k->ff ? DIDOI_FFACTUATOR : 0);
        if (i < k->ff) o.dwType |= DIDFT_FFACTUATOR;
        snprintf(o.tszName, sizeof o.tszName, "%s", kAxisName[i]);
        if (i < k->ff) { o.dwFFMaxForce = 10000; o.dwFFForceResolution = 1; }
        o.wUsagePage = 1; o.wUsage = (WORD)(0x30 + i);
        if (!cb(&o, ref)) return S_OK_;
    }
    for (int i = 0; i < k->povs; i++) {
        if (types && !(types & DIDFT_POV)) break;
        memset(&o, 0, sizeof o);
        o.dwSize = sizeof o; o.guidType = kPovGuid; o.dwOfs = (DWORD)(0x20 + 4 * i);
        o.dwType = DIDFT_POV | DIDFT_MAKEINSTANCE(i);
        snprintf(o.tszName, sizeof o.tszName, "Hat Switch %d", i + 1);
        o.wUsagePage = 1; o.wUsage = 0x39;
        if (!cb(&o, ref)) return S_OK_;
    }
    for (int i = 0; i < k->buttons; i++) {
        if (types && !(types & DIDFT_BUTTON)) break;
        memset(&o, 0, sizeof o);
        o.dwSize = sizeof o; o.guidType = kButtonGuid; o.dwOfs = (DWORD)(0x30 + i);
        o.dwType = DIDFT_PSHBUTTON | DIDFT_MAKEINSTANCE(i);
        snprintf(o.tszName, sizeof o.tszName, "Button %d", i);
        o.wUsagePage = 9; o.wUsage = (WORD)(i + 1);
        if (!cb(&o, ref)) return S_OK_;
    }
    return S_OK_;
}
/* the axis a DIPROPHEADER names (DIPH_BYID: the instance in the type; DIPH_BYOFFSET: the DIJOYSTATE offset); −1 none */
static int pad_axis_of(const DIPROPHEADER *h)
{
    const rh_padcfg *k = pad_cfg();
    int a = -1;
    if (h->dwHow == DIPH_BYID && (h->dwObj & DIDFT_AXIS)) a = (int)DIDFT_GETINSTANCE(h->dwObj);
    else if (h->dwHow == DIPH_BYOFFSET && h->dwObj < 0x18 && !(h->dwObj & 3)) a = (int)(h->dwObj / 4);
    return a >= 0 && a < k->axes ? a : -1;
}
static HRESULT WINAPI p_SetProperty(fake_pad_t *s, REFGUID g, const DIPROPHEADER *h)
{
    if ((uintptr_t)g == 4u /* DIPROP_RANGE = MAKEDIPROP(4) */ && h && h->dwSize >= sizeof(DIPROPRANGE)) {
        const DIPROPRANGE *r = (const DIPROPRANGE *)h;
        if (r->lMin >= r->lMax) return DIERR_INVALIDPARAM_;
        if (h->dwHow == DIPH_DEVICE) {
            for (int a = 0; a < 8; a++) { g_pad_lo[s->idx][a] = r->lMin; g_pad_hi[s->idx][a] = r->lMax; }
            return S_OK_;
        }
        const int a = pad_axis_of(h);
        if (a < 0) return (HRESULT)0x80070002L;   /* DIERR_OBJECTNOTFOUND */
        g_pad_lo[s->idx][a] = r->lMin; g_pad_hi[s->idx][a] = r->lMax;
    }
    return S_OK_;
}
static HRESULT WINAPI p_GetProperty(fake_pad_t *s, REFGUID g, DIPROPHEADER *h)
{
    if ((uintptr_t)g == 4u /* DIPROP_RANGE = MAKEDIPROP(4) */ && h && h->dwSize >= sizeof(DIPROPRANGE)) {
        const int a = h->dwHow == DIPH_DEVICE ? 0 : pad_axis_of(h);
        if (a < 0) return (HRESULT)0x80070002L;
        ((DIPROPRANGE *)h)->lMin = g_pad_lo[s->idx][a]; ((DIPROPRANGE *)h)->lMax = g_pad_hi[s->idx][a];
        return S_OK_;
    }
    return E_NOTIMPL_;
}
static HRESULT WINAPI p_Acquire(fake_pad_t *s) { int was = g_pad_acq[s->idx]; g_pad_acq[s->idx] = 1; return was ? 1 /* S_FALSE */ : S_OK_; }
static HRESULT WINAPI p_Unacquire(fake_pad_t *s) { int was = g_pad_acq[s->idx]; g_pad_acq[s->idx] = 0; return was ? S_OK_ : 1; }
static HRESULT WINAPI p_Poll(fake_pad_t *s) { g_pad_poll++; if (!g_pad_acq[s->idx]) { g_pad_notacq++; return DIERR_NOTACQUIRED_; } return S_OK_; }
static HRESULT WINAPI p_GetDeviceState(fake_pad_t *s, DWORD n, void *buf)
{
    g_pad_gds++;
    if (!g_pad_acq[s->idx]) { g_pad_notacq++; return DIERR_NOTACQUIRED_; }
    const rh_padcfg *k = pad_cfg();
    DIJOYSTATE j;
    memset(&j, 0, sizeof j);
    LONG *ax = &j.lX;   /* lX lY lZ lRx lRy lRz rglSlider[2]: 8 consecutive LONGs */
    const rh_padstate *p = s->idx == k->driven ? &g_pad_level : NULL;   /* the trace drives one pad; the others stay neutral */
    for (int a = 0; a < k->axes; a++) {   /* (absent axes and the sliders read 0) */
        const int64_t lo = g_pad_lo[s->idx][a], hi = g_pad_hi[s->idx][a], v = p ? p->axis[a] : 0;
        ax[a] = (LONG)(lo + (v + 1024) * (hi - lo) / 2048);   /* −1024..1024 onto lo..hi (identity for retail's range) */
    }
    for (int i = 0; i < 4; i++) j.rgdwPOV[i] = p && i < k->povs ? p->pov[i] : 0xffffffffu;
    for (int i = 0; i < 32; i++) j.rgbButtons[i] = p && i < k->buttons ? p->btn[i] : 0;
    if (n != sizeof j) return DIERR_INVALIDPARAM_;   /* only c_dfDIJoystick (retail's 0x548c34) */
    memcpy(buf, &j, sizeof j);
    return S_OK_;
}
/* IDirectInputEffect: QI AddRef Release Initialize GetEffectGuid GetParameters SetParameters Start Stop GetEffectStatus
 * Download Unload Escape */
static HRESULT WINAPI e_SetParameters(fake_pad_t *s, void *p, DWORD fl) { (void)s; (void)p; (void)fl; g_fx_set++; return S_OK_; }
static HRESULT WINAPI e_Start(fake_pad_t *s, DWORD it, DWORD fl)
{
    g_fx_start++;
    if (O.log_input) rh_log("input f%u pad effect %d start (%lu, %lx)\n", g_frame, s->idx, (unsigned long)it, (unsigned long)fl);
    return S_OK_;
}
static HRESULT WINAPI e_Stop(fake_pad_t *s) { (void)s; g_fx_stop++; return S_OK_; }
static HRESULT WINAPI e_GetEffectStatus(fake_pad_t *s, DWORD *st) { (void)s; if (st) *st = 0; return S_OK_; }
static void *g_fx_vt[13];
static HRESULT WINAPI p_CreateEffect(fake_pad_t *s, REFGUID g, const DIEFFECT *e, void **out, void *outer)
{
    (void)s; (void)g; (void)e; (void)outer;
    if (!out) return DIERR_INVALIDPARAM_;
    *out = NULL;
    if (!pad_cfg()->ff) return DIERR_UNSUPPORTED_;
    if (g_nfx == NFX) rh_fatal("dinput: more than %d pad effects", NFX);
    fake_pad_t *f = g_fx[g_nfx];
    if (!f) { f = g_fx[g_nfx] = rh_fixed_alloc(sizeof *f); f->vtbl = g_fx_vt; f->kind = 4; f->idx = g_nfx; }
    g_nfx++; g_fx_made++;
    f->refs = 1;
    *out = f;
    return S_OK_;
}
static HRESULT WINAPI p_SendFFCommand(fake_pad_t *s, DWORD c) { (void)s; (void)c; return pad_cfg()->ff ? S_OK_ : DIERR_UNSUPPORTED_; }
static HRESULT WINAPI p_GetFFState(fake_pad_t *s, DWORD *st) { (void)s; if (st) *st = DIGFFS_POWERON | DIGFFS_EMPTY; return pad_cfg()->ff ? S_OK_ : DIERR_UNSUPPORTED_; }
static void *g_pad_vt[32] = {
    f_QI, f_AddRef, f_Release,
    p_GetCapabilities,   /* 3 */
    p_EnumObjects,       /* 4 */
    p_GetProperty,       /* 5 */
    p_SetProperty,       /* 6 */
    p_Acquire,           /* 7 */
    p_Unacquire,         /* 8 */
    p_GetDeviceState,    /* 9 */
    f_ni4,               /* 10 GetDeviceData (retail polls the state only) */
    f_ok1,               /* 11 SetDataFormat */
    f_ok1,               /* 12 SetEventNotification */
    f_ok2,               /* 13 SetCooperativeLevel */
    f_ni3,               /* 14 GetObjectInfo */
    f_ni1,               /* 15 GetDeviceInfo */
    f_ok2,               /* 16 RunControlPanel */
    f_ok3,               /* 17 Initialize */
    p_CreateEffect,      /* 18 */
    f_ni4,               /* 19 EnumEffects */
    f_ni2,               /* 20 GetEffectInfo */
    p_GetFFState,        /* 21 GetForceFeedbackState */
    p_SendFFCommand,     /* 22 SendForceFeedbackCommand */
    f_ni4,               /* 23 EnumCreatedEffectObjects */
    f_ni1,               /* 24 Escape */
    p_Poll,              /* 25 Poll */
    f_ni4,               /* 26 SendDeviceData */
    f_ni4,               /* 27 EnumEffectsInFile */
    f_ni4,               /* 28 WriteEffectToFile */
    f_ni4,               /* 29 BuildActionMap */
    f_ni4,               /* 30 SetActionMap */
    f_ni1,               /* 31 GetImageInfo */
};
static void *g_fx_vt[13] = {
    f_QI, f_AddRef, f_Release,
    f_ok2,               /* 3 Initialize */
    f_ni1,               /* 4 GetEffectGuid */
    f_ni2,               /* 5 GetParameters */
    e_SetParameters,     /* 6 */
    e_Start,             /* 7 */
    e_Stop,              /* 8 */
    e_GetEffectStatus,   /* 9 */
    f_ok0,               /* 10 Download */
    f_ok0,               /* 11 Unload */
    f_ni1,               /* 12 Escape */
};

static HRESULT WINAPI di_EnumDevices(fake_t *s, DWORD type, void *cb, void *ref, DWORD fl)
{
    (void)s;
    const rh_padcfg *k = pad_cfg();
    if (!k || (type != DI8DEVCLASS_ALL && type != DI8DEVCLASS_GAMECTRL)) {
        rh_log("dinput: EnumDevices(class %lu flags %lx): none (hermetic)\n", (unsigned long)type, (unsigned long)fl);
        return S_OK_;
    }
    if (fl & DIEDFL_FORCEFEEDBACK && !k->ff) {
        rh_log("dinput: EnumDevices(class %lu flags %lx): none (the virtual pad has no force feedback)\n", (unsigned long)type, (unsigned long)fl);
        return S_OK_;
    }
    int n = 0;
    for (int i = 0; i < k->count; i++) {
        DIDEVICEINSTANCEA d;
        memset(&d, 0, sizeof d);
        d.dwSize = sizeof d;
        d.guidInstance = pad_guid(i, 0);
        d.guidProduct = pad_guid(i, 1);
        d.dwDevType = DI8DEVTYPE_GAMEPAD | (DI8DEVTYPEGAMEPAD_STANDARD << 8) | DIDEVTYPE_HID;
        snprintf(d.tszInstanceName, sizeof d.tszInstanceName, "Diorama virtual pad %d", i + 1);
        snprintf(d.tszProductName, sizeof d.tszProductName, "Diorama virtual pad");
        d.wUsagePage = 1; d.wUsage = 5;   /* HID generic desktop / game pad */
        g_pad_enum++; n++;
        if (!((LPDIENUMDEVICESCALLBACKA)cb)(&d, ref)) break;   /* retail's 0x4d0420: stop at the wanted one */
    }
    rh_log("dinput: EnumDevices(class %lu flags %lx): %d virtual pad(s) reported\n", (unsigned long)type, (unsigned long)fl, n);
    return S_OK_;
}
static HRESULT WINAPI di_CreateDevice(fake_t *s, REFGUID g, void **out, void *outer)
{
    (void)s; (void)outer;
    if (g && !memcmp(g, &kGUID_SysKeyboard, sizeof(GUID))) {
        *out = g_kbd; g_kbd->refs++;
        g_kbd_created = 1;
        rh_log("dinput: keyboard = fake (%s)\n", O.record ? "fed by the real keyboard, recorded" : "fed by the trace");
        return S_OK_;
    }
    if (g && !memcmp(g, &kGUID_SysMouse, sizeof(GUID))) {
        *out = g_mouse; g_mouse->refs++;
        rh_log("dinput: mouse = fake (never moves)\n");
        return S_OK_;
    }
    const rh_padcfg *k = pad_cfg();
    for (int i = 0; k && g && i < k->count; i++) {
        const GUID pg = pad_guid(i, 0);
        if (memcmp(g, &pg, sizeof pg)) continue;
        if (!g_pad[i]) {
            g_pad[i] = rh_fixed_alloc(sizeof *g_pad[i]); g_pad[i]->vtbl = g_pad_vt; g_pad[i]->kind = 3; g_pad[i]->idx = i;
            for (int a = 0; a < 8; a++) { g_pad_lo[i][a] = 0; g_pad_hi[i][a] = 65535; }   /* DirectInput's default range */
        }
        g_pad[i]->refs++;
        *out = g_pad[i];
        rh_log("dinput: pad %d = virtual (axes %d, ff %d, buttons %d, povs %d; %s)\n", i + 1, k->axes, k->ff, k->buttons, k->povs, i == k->driven ? "fed by the trace" : "neutral");
        return S_OK_;
    }
    *out = NULL;
    return DIERR_NOTFOUND_;
}
static void *g_di_vt[11] = {
    f_QI, f_AddRef, f_Release,
    di_CreateDevice,     /* 3 */
    di_EnumDevices,      /* 4 */
    f_ni1,               /* 5 GetDeviceStatus */
    f_ok2,               /* 6 RunControlPanel */
    f_ok2,               /* 7 Initialize */
    f_ni3,               /* 8 FindDevice */
    f_ni4,               /* 9 EnumDevicesBySemantics */
    f_ni4,               /* 10 ConfigureDevices */
};
static fake_t *g_di;

static HRESULT WINAPI my_DirectInput8Create(HINSTANCE h, DWORD ver, REFIID iid, void **out, void *outer)
{
    (void)h; (void)iid; (void)outer;
    *out = g_di; g_di->refs++;
    rh_log("dinput: DirectInput8Create(ver %lx) = fake\n", (unsigned long)ver);
    return S_OK_;
}
static SHORT WINAPI my_GetAsyncKeyState(int vk)   /* retail asks for VK_SHIFT only (0x407745) */
{
    return vk == VK_SHIFT && ((g_level[0x2a] | g_level[0x36]) & 0x80) ? (SHORT)0x8000 : 0;
}
static BOOL WINAPI my_GetKeyboardState(PBYTE k)
{
    memset(k, 0, 256);
    k[VK_NUMLOCK] = (BYTE)numlock();
    return TRUE;
}
static VOID WINAPI my_keybd_event(BYTE vk, BYTE sc, DWORD fl, ULONG_PTR x)   /* VK_MENU / VK_NUMLOCK (0x4076e1..) */
{
    (void)x;
    const int up = (fl & KEYEVENTF_KEYUP) != 0;
    if (vk == VK_NUMLOCK && !up) g_numlock = !numlock();
    if (g_kbd_created && sc) enqueue(sc, up ? 0 : 0x80);
    g_vk_inj++;
    rh_log("keybd_event vk %02x scan %02x %s at frame %u (NumLock %u)\n", vk, sc, up ? "up" : "down", g_frame, numlock());
}

void rh_dinput_install(void)
{
    g_kbd = rh_fixed_alloc(sizeof *g_kbd); g_kbd->vtbl = g_dev_vt; g_kbd->refs = 1; g_kbd->kind = 1;
    g_mouse = rh_fixed_alloc(sizeof *g_mouse); g_mouse->vtbl = g_dev_vt; g_mouse->refs = 1; g_mouse->kind = 2;
    g_di = rh_fixed_alloc(sizeof *g_di); g_di->vtbl = g_di_vt; g_di->refs = 1;
    static const char kDev[] = "31124331135223423454322421555442", kDevN[] = "QueryInterface AddRef Release GetCapabilities EnumObjects GetProperty SetProperty Acquire Unacquire GetDeviceState GetDeviceData "
        "SetDataFormat SetEventNotification SetCooperativeLevel GetObjectInfo GetDeviceInfo RunControlPanel Initialize CreateEffect EnumEffects GetEffectInfo GetForceFeedbackState SendForceFeedbackCommand "
        "EnumCreatedEffectObjects Escape Poll SendDeviceData EnumEffectsInFile WriteEffectToFile BuildActionMap SetActionMap GetImageInfo";
    rh_api_vtbl("IDirectInput8", g_di_vt, "31145233465", "QueryInterface AddRef Release CreateDevice EnumDevices GetDeviceStatus RunControlPanel Initialize FindDevice EnumDevicesBySemantics ConfigureDevices");
    rh_api_vtbl("IDirectInputDevice8", g_dev_vt, kDev, kDevN);
    rh_api_vtbl("IDirectInputDevice8", g_pad_vt, kDev, kDevN);
    rh_api_vtbl("IDirectInputEffect", g_fx_vt, "3114233312112", "QueryInterface AddRef Release Initialize GetEffectGuid GetParameters SetParameters Start Stop GetEffectStatus Download Unload Escape");
    iat_override("DirectInput8Create", my_DirectInput8Create);
    iat_override("GetAsyncKeyState", my_GetAsyncKeyState);
    iat_override("GetKeyboardState", my_GetKeyboardState);
    iat_override("keybd_event", my_keybd_event);
    if (O.record)
        for (int sc = 1; sc < 256; sc++) {
            UINT vk = sc < 0x80 ? MapVirtualKeyA((UINT)sc, 3 /* MAPVK_VSC_TO_VK_EX */)
                                : MapVirtualKeyA(0xE000u | (UINT)(sc & 0x7f), 3);
            g_vk_of[sc] = (uint8_t)vk;
        }
}

void rh_dinput_report(void)
{
    rh_log("dinput: GetDeviceState=%ld GetDeviceData=%ld events=%ld\n", g_gds_calls, g_gdd_calls, g_events);
    if (g_vk_down) rh_log("dinput: WM_KEYDOWN posted=%ld, keybd_event=%ld, NumLock %u\n", g_vk_down, g_vk_inj, numlock());
    if (rh_trace_gamepad())
        rh_log("dinput: pad enumerated=%ld GetDeviceState=%ld Poll=%ld not-acquired=%ld; effects made=%ld start=%ld stop=%ld set=%ld\n",
               g_pad_enum, g_pad_gds, g_pad_poll, g_pad_notacq, g_fx_made, g_fx_start, g_fx_stop, g_fx_set);
}

/* rh_snap.c */
void rh_dinput_snapreg(void)
{
    rh_snap_register("di_level", g_level, sizeof g_level);
    rh_snap_register("di_mlev", &g_mlev, sizeof g_mlev); rh_snap_register("di_mprev", &g_mprev, sizeof g_mprev);
    rh_snap_register("di_mhas", &g_mhas, sizeof g_mhas); rh_snap_register("di_q", g_q, sizeof g_q);
    rh_snap_register("di_qh", &g_qh, sizeof g_qh); rh_snap_register("di_qn", &g_qn, sizeof g_qn); rh_snap_register("di_seq", &g_seq, sizeof g_seq);
    rh_snap_register("di_kbd", &g_kbd_created, sizeof g_kbd_created);
    rh_snap_register("di_numlock", &g_numlock, sizeof g_numlock);
    rh_snap_register("di_gds", &g_gds_calls, sizeof g_gds_calls); rh_snap_register("di_gdd", &g_gdd_calls, sizeof g_gdd_calls);
    rh_snap_register("di_events", &g_events, sizeof g_events);
    rh_snap_register("di_pad_level", &g_pad_level, sizeof g_pad_level); rh_snap_register("di_pad_acq", g_pad_acq, sizeof g_pad_acq);
    rh_snap_register("di_pad_lo", g_pad_lo, sizeof g_pad_lo); rh_snap_register("di_pad_hi", g_pad_hi, sizeof g_pad_hi);
    rh_snap_register("di_nfx", &g_nfx, sizeof g_nfx);
    rh_snap_register("di_pad_ctr", &g_pad_enum, sizeof g_pad_enum); rh_snap_register("di_pad_gds", &g_pad_gds, sizeof g_pad_gds);
    rh_snap_register("di_pad_poll", &g_pad_poll, sizeof g_pad_poll); rh_snap_register("di_pad_na", &g_pad_notacq, sizeof g_pad_notacq);
    rh_snap_register("di_fx_ctr", &g_fx_made, sizeof g_fx_made); rh_snap_register("di_fx_start", &g_fx_start, sizeof g_fx_start);
    rh_snap_register("di_fx_stop", &g_fx_stop, sizeof g_fx_stop); rh_snap_register("di_fx_set", &g_fx_set, sizeof g_fx_set);
}
