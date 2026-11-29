/* rh_dinput.c — a fake DirectInput8 for retail Ys VI: the keyboard is the input script.
 *
 * Retail (FUN_004d0670): DirectInput8Create(hinst, 0x800, IID_IDirectInput8A) → mouse
 * (FUN_004d02f0: CreateDevice(GUID_SysMouse), SetCooperativeLevel, SetDataFormat, SetProperty
 * BUFFERSIZE 16, Acquire), joystick (FUN_004d0500: EnumDevices(DI8DEVCLASS_GAMECTRL) — none
 * here, so it returns E_FAIL, which retail ignores), keyboard (FUN_004d03b0:
 * CreateDevice(GUID_SysKeyboard), SetDataFormat, SetCooperativeLevel, Acquire).
 *
 * Nothing touches real DirectInput: the keyboard reports the trace's held LEVEL for the current
 * frame (GetDeviceState), and level changes at each frame boundary are queued as buffered edge
 * events (GetDeviceData: dwOfs = DIK, dwData 0x80/0, dwTimeStamp = virtual ms, dwSequence
 * monotonic). The mouse never moves. Numpad handling (FUN_00407690) reads GetAsyncKeyState /
 * GetKeyboardState and injects keybd_event: here those see nothing held and inject nothing.
 * --record: the level comes from the real keyboard (GetAsyncKeyState while the game window is
 * foreground), sampled once per frame boundary and written to the trace — the game is fed
 * through the same fake, so a recording replays bit-exactly. (OpenSummoners DI7 origin.) */
#include "rhost.h"

#define S_OK_ 0
#define DIERR_NOTFOUND_  ((HRESULT)0x80070002L)
#define E_NOTIMPL_       ((HRESULT)0x80004001L)

/* the device GUIDs retail passes, read from its .rdata (dinput8.lib's copies; src/retail_data.h's rule: no retail bytes in
 * our binaries): GUID_SysKeyboard {6F1D2B61-D5A0-11CF-BFC7-444553540000}, GUID_SysMouse {6F1D2B60-…} */
#define kGUID_SysKeyboard (*(const GUID *)(uintptr_t)0x548128u)
#define kGUID_SysMouse    (*(const GUID *)(uintptr_t)0x548118u)

typedef struct { void **vtbl; LONG refs; int kind; } fake_t;   /* kind 1 keyboard, 2 mouse */

static uint8_t g_level[256];
typedef struct { DWORD ofs, data, ts, seq; UINT_PTR app; } dod_t;   /* DIDEVICEOBJECTDATA (DI8: 20 bytes) */
static dod_t g_q[512]; static int g_qh, g_qn;
static DWORD g_seq;
static long g_gds_calls, g_gdd_calls, g_events;
static int g_kbd_created;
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
void rh_dinput_frame(uint32_t frame)
{
    uint8_t next[256];
    if (O.record) { record_sample(next); rh_trace_record(frame, next); }
    else memcpy(next, rh_trace_keys(frame), 256);
    level_to(next);
}
/* rh_serve.c: the level for the frame about to run, from the command loop instead of the trace */
void rh_dinput_set(uint32_t frame, const uint8_t keys[256]) { (void)frame; level_to(keys); }
static void level_to(const uint8_t next[256])
{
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

static HRESULT WINAPI di_EnumDevices(fake_t *s, DWORD type, void *cb, void *ref, DWORD fl)
{ (void)s; (void)cb; (void)ref; rh_log("dinput: EnumDevices(class %lu flags %lx): none (hermetic)\n", (unsigned long)type, (unsigned long)fl); return S_OK_; }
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
static SHORT WINAPI my_GetAsyncKeyState(int vk) { (void)vk; return 0; }
static BOOL WINAPI my_GetKeyboardState(PBYTE k) { memset(k, 0, 256); return TRUE; }
static VOID WINAPI my_keybd_event(BYTE vk, BYTE sc, DWORD fl, ULONG_PTR x) { (void)vk; (void)sc; (void)fl; (void)x; }

void rh_dinput_install(void)
{
    g_kbd = rh_fixed_alloc(sizeof *g_kbd); g_kbd->vtbl = g_dev_vt; g_kbd->refs = 1; g_kbd->kind = 1;
    g_mouse = rh_fixed_alloc(sizeof *g_mouse); g_mouse->vtbl = g_dev_vt; g_mouse->refs = 1; g_mouse->kind = 2;
    g_di = rh_fixed_alloc(sizeof *g_di); g_di->vtbl = g_di_vt; g_di->refs = 1;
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
}

/* rh_snap.c */
void rh_dinput_snapreg(void)
{
    rh_snap_register("di_level", g_level, sizeof g_level); rh_snap_register("di_q", g_q, sizeof g_q);
    rh_snap_register("di_qh", &g_qh, sizeof g_qh); rh_snap_register("di_qn", &g_qn, sizeof g_qn); rh_snap_register("di_seq", &g_seq, sizeof g_seq);
    rh_snap_register("di_kbd", &g_kbd_created, sizeof g_kbd_created);
    rh_snap_register("di_gds", &g_gds_calls, sizeof g_gds_calls); rh_snap_register("di_gdd", &g_gdd_calls, sizeof g_gdd_calls);
    rh_snap_register("di_events", &g_events, sizeof g_events);
}
