/* rh_trace.c — the input script (replay) and recorder (human play).
 *
 * Format (.jsonl, one object per line; '#' lines are comments):
 *   {"frame": N, "keys": [DIK, ...]}   from frame N on (N Presents done), EXACTLY these DIK
 *                                      scancodes are held (a LEVEL, sticky until the next
 *                                      entry); openrecet / OpenSummoners schema
 *                                      (up 0xc8 down 0xd0 left 0xcb right 0xcd)
 *   {"frame": N, "pad": {...}}          the virtual game pad's LEVEL from frame N on (sticky; a line may carry "keys"
 *                                      too): "x" "y" "z" "rx" "ry" "rz" "s0" "s1" axes in −1024..1024 (the range retail
 *                                      sets, 0x4d0490; mapped onto whatever range the device has), "pov" hundredths of a
 *                                      degree clockwise from up (−1 centred; a list = POVs 0..3), "buttons" [N, ..] =
 *                                      the ini's "Button N" (1-based: rgbButtons[N − 1]); a field left out = neutral
 *   {"gamepad": {...}}                 the trace has a pad: EnumDevices(GAMECTRL) reports it (rh_dinput.c). Optional
 *                                      fields: "count" pads (1), "axes" X Y Z Rx Ry Rz in that order (6), "ff" the
 *                                      force-feedback actuator axes (2; 0 = CreateEffect unsupported), "buttons" (12),
 *                                      "povs" (1), "driven" the pad the "pad" lines feed (0; the others
 *                                      stay neutral — retail opens pad GamePadID). No such line = no pad (the hermetic default: every older trace)
 *   {"frame": N, "device_lost": K}     after frame N's Present the device is LOST: its TestCooperativeLevel answers
 *                                      D3DERR_DEVICELOST K times, then D3DERR_DEVICENOTRESET until retail Resets it
 *                                      (rh_d3d.c; what an alt-tab out of fullscreen does; no frame passes meanwhile)
 *   {"frame": N, "mouse": {...}}       the mouse from frame N on: "x" "y" the cursor in client pixels and "buttons" [0..3]
 *                                      held (LEVELS, sticky; a field left out keeps its level), "wheel" notches (+ away
 *                                      from the user) at frame N only. No mouse line = the old fixed mouse (GetCursorPos
 *                                      0, 0; DIMOUSESTATE zero): every older trace replays byte-identically
 *   {"frame": N, "blur": K}            after frame N's Present the game window loses the focus (WM_ACTIVATEAPP 0, posted;
 *                                      retail pauses and its pump waits in WaitMessage); K WaitMessage calls later it
 *                                      gets it back (WM_ACTIVATEAPP 1: retail's reset + resume, 0x408720) — rhost.c
 *   {"frame": N, "post": NAME}         after frame N's Present the window gets a message a player's window handling sends:
 *                                      alt-enter, maximize, restore, close, sizemove, … (rhost.c kPost); one per line,
 *                                      several lines may share a frame
 *   {"frame": N, "poke": "VA=V"}         after frame N's Present retail's dword at VA (hex) = V (decimal or 0x..): a state the
 *                                      ("*VA+OFF=V": the dword at OFF in the object VA points at, none there = no poke)
 *                                      play did not make (as {"save_patch"}, mid-play: a map entered on another difficulty)
 *   {"frame": N, "fps": F}               from frame N on a Present lasts 1/F s on the virtual clock (default 60; 1..1000): a
 *                                      display / machine at another rate. Retail's pacer then deals partial sub-steps (F > 60:
 *                                      step 60/F) or several per Present (F < 60)
 *   {"running": "window"}              another instance of the game runs: its window is found ("iconic": minimized), or only
 *                                      its mutex ("mutex")
 *   {"msgbox": 2}                      what a MessageBoxA answers (default 1 = IDOK; 2 = IDCANCEL)
 *   {"numlock": 1}                     NumLock is on at the start (default off; DIK_NUMLOCK 0x45 toggles it): a numpad digit's
 *                                      press then reaches the window procedure as WM_KEYDOWN VK_NUMPADn (rh_dinput.c)
 *   {"savefile": ...} / {"meta": ...}  ignored here (rhost.py stages saves)
 * Frame N = after N Presents (frame 0 = boot until the first Present). The fake
 * keyboard (rh_dinput.c) reports the level via GetDeviceState and synthesizes the matching
 * GetDeviceData edge events at the frame boundary, so record ≡ replay exactly. */
#include "rhost.h"

typedef struct { uint32_t frame; uint8_t keys[256]; } entry_t;
static entry_t *g_e; static int g_n, g_cap, g_cur;
static uint8_t g_none[256];
typedef struct { uint32_t frame; rh_padstate s; } pentry_t;
static pentry_t *g_pe; static int g_pn, g_pcap, g_pcur;
static char g_running[8];
const char *rh_trace_running(void) { return g_running; }
static int g_numlock_on, g_msgbox = 1 /* IDOK */;
int rh_trace_msgbox(void) { return g_msgbox; }
int rh_trace_numlock(void) { return g_numlock_on; }
static rh_padcfg g_pcfg; static int g_has_pad;
typedef struct { uint32_t frame, n; } lentry_t;
static lentry_t *g_le; static int g_ln, g_lcap, g_lcur;
static lentry_t *g_be; static int g_bn, g_bcap, g_bcur;
static lentry_t g_fe[64]; static int g_fn;      /* the {"fps"} lines */
typedef struct { uint32_t frame, va, v, off; int thru; } kentry_t;   /* thru: the dword is at *va + off */
static kentry_t *g_ke; static int g_kn, g_kcap, g_kcur;
/* where a poke may write: retail's .data, its two heaps */
static int poke_range(uint32_t va)
{
    return (va >= 0x557000u && va < 0x5e8940u) || (va >= 0x20000000u && va < 0x24000000u) || (va >= 0x30000000u && va < 0x34000000u);
}
static lentry_t *g_po; static int g_pon, g_pocap, g_pocur;   /* n = the post's number */
typedef struct { uint32_t frame; rh_mouse m; } mentry_t;
static mentry_t *g_me; static int g_mn, g_mcap, g_mcur;

/* the value of "name" inside [p, e) (a JSON object's text): its start, or NULL */
static const char *jfield(const char *p, const char *e, const char *name)
{
    char k[24]; snprintf(k, sizeof k, "\"%s\"", name);
    for (const char *q = strstr(p, k); q && q < e; q = strstr(q + 1, k)) {
        const char *c = q + strlen(k);
        while (c < e && (*c == ' ' || *c == '\t')) c++;
        if (c < e && *c == ':') { c++; while (c < e && (*c == ' ' || *c == '\t')) c++; return c; }
    }
    return NULL;
}
static long jint(const char *p, const char *e, const char *name, long dflt, int ln)
{
    const char *v = jfield(p, e, name);
    if (!v) return dflt;
    char *end; long r = strtol(v, &end, 0);
    if (end == v) rh_fatal("trace line %d: bad \"%s\"", ln, name);
    return r;
}
/* the object that starts at the '{' after "name": its [b, e) */
static int jobj(const char *line, const char *name, const char **b, const char **e)
{
    const char *v = jfield(line, line + strlen(line), name);
    if (!v || *v != '{') return 0;
    int d = 0;
    for (const char *q = v; *q; q++) {
        if (*q == '{') d++;
        else if (*q == '}' && !--d) { *b = v; *e = q + 1; return 1; }
    }
    return 0;
}
void rh_padstate_neutral(rh_padstate *s)
{
    memset(s, 0, sizeof *s);
    for (int i = 0; i < 4; i++) s->pov[i] = 0xffffffffu;
}
static void pad_parse(const char *b, const char *e, rh_padstate *s, int ln)
{
    static const char *const ax[8] = { "x", "y", "z", "rx", "ry", "rz", "s0", "s1" };
    rh_padstate_neutral(s);
    for (int i = 0; i < 8; i++) {
        long v = jint(b, e, ax[i], 0, ln);
        if (v < -1024 || v > 1024) rh_fatal("trace line %d: pad axis %s = %ld outside -1024..1024", ln, ax[i], v);
        s->axis[i] = (int32_t)v;
    }
    const char *v = jfield(b, e, "pov");
    if (v && *v == '[') {
        int i = 0;
        for (const char *q = v + 1; q < e && *q != ']' && i < 4; i++) {
            char *end; long r = strtol(q, &end, 0);
            if (end == q) rh_fatal("trace line %d: bad pov list", ln);
            s->pov[i] = (uint32_t)r; q = end;
            while (q < e && (*q == ' ' || *q == ',')) q++;
        }
    } else if (v) s->pov[0] = (uint32_t)jint(b, e, "pov", -1, ln);
    v = jfield(b, e, "buttons");
    if (v) {
        if (*v != '[') rh_fatal("trace line %d: bad pad buttons", ln);
        for (const char *q = v + 1; q < e && *q != ']'; ) {
            while (q < e && (*q == ' ' || *q == ',')) q++;
            if (*q == ']') break;
            char *end; long n = strtol(q, &end, 0);
            if (end == q || n < 1 || n > 32) rh_fatal("trace line %d: pad button %ld (1..32)", ln, n);
            s->btn[n - 1] = 0x80; q = end;
        }
    }
}
static FILE *g_rec; static uint8_t g_rec_last[256]; static int g_rec_lines;

static void add(uint32_t frame, const uint8_t *keys)
{
    if (g_n == g_cap) { g_cap = g_cap ? g_cap * 2 : 256; g_e = realloc(g_e, g_cap * sizeof *g_e); }
    g_e[g_n].frame = frame; memcpy(g_e[g_n].keys, keys, 256); g_n++;
}

void rh_trace_init(void)
{
    if (O.record) {
        g_rec = fopen(O.record, "w");
        if (!g_rec) rh_fatal("cannot write %s", O.record);
        fprintf(g_rec, "# rhost record (ys6 %s): {\"frame\":N,\"keys\":[DIK..]} held levels per Present\n", g_ed->tag);
        fprintf(g_rec, "{\"frame\":0,\"keys\":[]}\n"); fflush(g_rec);
        return;
    }
    if (!O.trace) return;
    FILE *f = fopen(O.trace, "r");
    if (!f) rh_fatal("cannot read trace %s", O.trace);
    char line[8192]; int ln = 0;
    while (fgets(line, sizeof line, f)) {
        ln++;
        char *p = line; while (*p == ' ' || *p == '\t') p++;
        if (*p != '{') continue;
        const char *ob, *oe;
        const char *rn = strstr(p, "\"running\"");
        if (rn && !strstr(p, "\"frame\"") && sscanf(rn + 9, " : \"%7[a-z]\"", g_running) != 1) rh_fatal("trace line %d: running wants \"window\", \"iconic\" or \"mutex\"", ln);
        if (!strstr(p, "\"frame\"") && strstr(p, "\"msgbox\"")) g_msgbox = (int)jint(p, p + strlen(p), "msgbox", 1, ln);
        if (!strstr(p, "\"frame\"") && strstr(p, "\"numlock\"")) g_numlock_on = jint(p, p + strlen(p), "numlock", 0, ln) != 0;
        if (!strstr(p, "\"frame\"") && jobj(p, "gamepad", &ob, &oe)) {
            g_has_pad = 1;
            g_pcfg.count = (int)jint(ob, oe, "count", 1, ln);
            g_pcfg.axes = (int)jint(ob, oe, "axes", 6, ln);
            g_pcfg.ff = (int)jint(ob, oe, "ff", 2, ln);
            g_pcfg.buttons = (int)jint(ob, oe, "buttons", 12, ln);
            g_pcfg.povs = (int)jint(ob, oe, "povs", 1, ln);
            g_pcfg.driven = (int)jint(ob, oe, "driven", 0, ln);
            if (g_pcfg.driven < 0 || g_pcfg.driven >= g_pcfg.count) rh_fatal("trace line %d: gamepad driven %d (0..count-1)", ln, g_pcfg.driven);
            if (g_pcfg.count < 1 || g_pcfg.count > 4 || g_pcfg.axes < 0 || g_pcfg.axes > 6 || g_pcfg.ff < 0 || g_pcfg.ff > g_pcfg.axes ||
                g_pcfg.buttons < 0 || g_pcfg.buttons > 32 || g_pcfg.povs < 0 || g_pcfg.povs > 4)
                rh_fatal("trace line %d: bad gamepad (count 1..4, axes 0..6, ff 0..axes, buttons 0..32, povs 0..4)", ln);
            continue;
        }
        char *fr = strstr(p, "\"frame\""), *ks = strstr(p, "\"keys\"");
        if (fr && jobj(p, "pad", &ob, &oe)) {
            uint32_t frame = strtoul(strchr(fr + 7, ':') + 1, NULL, 0);
            if (g_pn && frame < g_pe[g_pn - 1].frame) rh_fatal("trace line %d: pad frame %u goes backwards", ln, frame);
            if (g_pn == g_pcap) { g_pcap = g_pcap ? g_pcap * 2 : 256; g_pe = realloc(g_pe, g_pcap * sizeof *g_pe); }
            g_pe[g_pn].frame = frame; pad_parse(ob, oe, &g_pe[g_pn].s, ln); g_pn++;
        }
        const char *dl = strstr(p, "\"device_lost\"");
        if (fr && dl) {
            uint32_t frame = strtoul(strchr(fr + 7, ':') + 1, NULL, 0);
            long n = jint(p, p + strlen(p), "device_lost", -1, ln);
            if (n < 1) rh_fatal("trace line %d: device_lost wants K >= 1", ln);
            if (g_ln && frame <= g_le[g_ln - 1].frame) rh_fatal("trace line %d: device_lost frame %u not after the last", ln, frame);
            if (g_ln == g_lcap) { g_lcap = g_lcap ? g_lcap * 2 : 8; g_le = realloc(g_le, g_lcap * sizeof *g_le); }
            g_le[g_ln].frame = frame; g_le[g_ln].n = (uint32_t)n; g_ln++;
        }
        if (fr && jobj(p, "mouse", &ob, &oe)) {
            uint32_t frame = strtoul(strchr(fr + 7, ':') + 1, NULL, 0);
            if (g_mn && frame <= g_me[g_mn - 1].frame) rh_fatal("trace line %d: mouse frame %u not after the last", ln, frame);
            if (g_mn == g_mcap) { g_mcap = g_mcap ? g_mcap * 2 : 64; g_me = realloc(g_me, g_mcap * sizeof *g_me); }
            rh_mouse m = g_mn ? g_me[g_mn - 1].m : (rh_mouse){ 0 };
            m.wheel = 0;
            m.x = (int32_t)jint(ob, oe, "x", m.x, ln);
            m.y = (int32_t)jint(ob, oe, "y", m.y, ln);
            m.wheel = (int32_t)jint(ob, oe, "wheel", 0, ln);
            const char *bv = jfield(ob, oe, "buttons");
            if (bv) {
                const char *b = strchr(bv, '['), *e = b ? strchr(b, ']') : NULL;
                if (!b || !e) rh_fatal("trace line %d: bad mouse buttons", ln);
                memset(m.btn, 0, sizeof m.btn);
                for (const char *q = b + 1; q < e; ) {
                    while (q < e && (*q == ' ' || *q == ',')) q++;
                    if (q >= e) break;
                    char *end; unsigned long v = strtoul(q, &end, 0);
                    if (end == q || v > 3) rh_fatal("trace line %d: mouse button %lu (0..3)", ln, v);
                    m.btn[v] = 0x80; q = end;
                }
            }
            g_me[g_mn].frame = frame; g_me[g_mn].m = m; g_mn++;
        }
        const char *po = strstr(p, "\"post\"");
        if (fr && po) {
            uint32_t frame = strtoul(strchr(fr + 7, ':') + 1, NULL, 0);
            char nm[32] = "";
            if (sscanf(po + 6, " : \"%31[^\"]\"", nm) != 1 || rh_post_known(nm) < 0) rh_fatal("trace line %d: unknown post '%s'", ln, nm);
            if (g_pon && frame < g_po[g_pon - 1].frame) rh_fatal("trace line %d: post frame %u goes backwards", ln, frame);
            if (g_pon == g_pocap) { g_pocap = g_pocap ? g_pocap * 2 : 8; g_po = realloc(g_po, g_pocap * sizeof *g_po); }
            g_po[g_pon].frame = frame; g_po[g_pon].n = (uint32_t)rh_post_known(nm); g_pon++;
        }
        const char *pk = strstr(p, "\"poke\"");
        if (fr && pk) {
            uint32_t frame = strtoul(strchr(fr + 7, ':') + 1, NULL, 0), va = 0, off = 0;
            char vs[24] = "";
            int thru = 0, ok = sscanf(pk + 6, " : \"*%x+%x=%23[0-9a-fxA-F-]\"", &va, &off, vs) == 3;
            if (ok) thru = 1;
            else ok = sscanf(pk + 6, " : \"%x=%23[0-9a-fxA-F-]\"", &va, vs) == 2;
            if (!ok || !poke_range(va) || (va & 3) || (off & 3))
                rh_fatal("trace line %d: poke wants \"VA=V\" or \"*VA+OFF=V\" (a dword of retail's .data, or of its heap)", ln);
            if (g_kn && frame < g_ke[g_kn - 1].frame) rh_fatal("trace line %d: poke frame %u goes backwards", ln, frame);
            if (g_kn == g_kcap) { g_kcap = g_kcap ? g_kcap * 2 : 8; g_ke = realloc(g_ke, g_kcap * sizeof *g_ke); }
            g_ke[g_kn].frame = frame; g_ke[g_kn].va = va; g_ke[g_kn].off = off; g_ke[g_kn].thru = thru;
            g_ke[g_kn].v = (uint32_t)strtol(vs, NULL, 0); g_kn++;
        }
        const char *fp = strstr(p, "\"fps\"");
        if (fr && fp) {
            uint32_t frame = strtoul(strchr(fr + 7, ':') + 1, NULL, 0);
            long n = jint(p, p + strlen(p), "fps", -1, ln);
            if (n < 1 || n > 1000) rh_fatal("trace line %d: fps wants 1..1000", ln);
            if (g_fn && frame <= g_fe[g_fn - 1].frame) rh_fatal("trace line %d: fps frame %u not after the last", ln, frame);
            if (g_fn == (int)(sizeof g_fe / sizeof *g_fe)) rh_fatal("trace line %d: more than %d fps lines", ln, g_fn);
            g_fe[g_fn].frame = frame; g_fe[g_fn].n = (uint32_t)n; g_fn++;
        }
        const char *bl = strstr(p, "\"blur\"");
        if (fr && bl) {
            uint32_t frame = strtoul(strchr(fr + 7, ':') + 1, NULL, 0);
            long n = jint(p, p + strlen(p), "blur", -1, ln);
            if (n < 1) rh_fatal("trace line %d: blur wants K >= 1", ln);
            if (g_bn && frame <= g_be[g_bn - 1].frame) rh_fatal("trace line %d: blur frame %u not after the last", ln, frame);
            if (g_bn == g_bcap) { g_bcap = g_bcap ? g_bcap * 2 : 8; g_be = realloc(g_be, g_bcap * sizeof *g_be); }
            g_be[g_bn].frame = frame; g_be[g_bn].n = (uint32_t)n; g_bn++;
        }
        if (!fr && strstr(p, "\"ids\"")) rh_fatal("trace line %d: legacy ring \"ids\" — convert with rhost.py (needs the key map)", ln);
        if (!fr || !ks) continue;
        uint32_t frame = strtoul(strchr(fr + 7, ':') + 1, NULL, 0);
        uint8_t k[256] = {0};
        char *b = strchr(ks, '['), *e = b ? strchr(b, ']') : NULL;
        if (!b || !e) rh_fatal("trace line %d: bad keys", ln);
        for (char *q = b + 1; q < e; ) {
            while (q < e && (*q == ' ' || *q == ',')) q++;
            if (q >= e) break;
            char *end; unsigned long v = strtoul(q, &end, 0);
            if (end == q || v > 255) rh_fatal("trace line %d: bad scancode", ln);
            k[v] = 0x80; q = end;
        }
        if (g_n && frame < g_e[g_n - 1].frame) rh_fatal("trace line %d: frame %u goes backwards", ln, frame);
        add(frame, k);
    }
    fclose(f);
    if (g_pn && !g_has_pad) rh_fatal("trace: %d \"pad\" line(s) but no {\"gamepad\": ...} line", g_pn);
    rh_log("trace: %d entries, last frame %u\n", g_n, rh_trace_last_frame());
    if (g_mn) rh_log("trace: %d mouse entries (a virtual mouse)\n", g_mn);
    for (int i = 0; i < g_bn; i++) rh_log("trace: focus lost after frame %u (%u WaitMessage calls)\n", g_be[i].frame, g_be[i].n);
    for (int i = 0; i < g_ln; i++) rh_log("trace: device lost after frame %u (%u DEVICELOST answers)\n", g_le[i].frame, g_le[i].n);
    if (g_has_pad)
        rh_log("trace: gamepad count=%d axes=%d ff=%d buttons=%d povs=%d driven=%d, %d pad entries\n", g_pcfg.count, g_pcfg.axes,
               g_pcfg.ff, g_pcfg.buttons, g_pcfg.povs, g_pcfg.driven, g_pn);
}

const uint8_t *rh_trace_keys(uint32_t frame)
{
    while (g_cur + 1 < g_n && g_e[g_cur + 1].frame <= frame) g_cur++;
    if (!g_n || g_e[g_cur].frame > frame) return g_none;
    return g_e[g_cur].keys;
}
uint32_t rh_trace_last_frame(void)
{
    uint32_t k = g_n ? g_e[g_n - 1].frame : 0, p = g_pn ? g_pe[g_pn - 1].frame : 0, m = g_mn ? g_me[g_mn - 1].frame : 0;
    if (p > k) k = p;
    return m > k ? m : k;
}
/* the device_lost line due after frame `frame`'s Present: its K, else 0 (each answered once) */
uint32_t rh_trace_devlost(uint32_t frame)
{
    while (g_lcur < g_ln && g_le[g_lcur].frame < frame) g_lcur++;
    if (g_lcur < g_ln && g_le[g_lcur].frame == frame) return g_le[g_lcur++].n;
    return 0;
}
/* the mouse's level at frame (wheel: that frame's line's only); NULL = the trace has no mouse */
const rh_mouse *rh_trace_mouse(uint32_t frame)
{
    static rh_mouse none, cur;
    if (!g_mn) return NULL;
    while (g_mcur + 1 < g_mn && g_me[g_mcur + 1].frame <= frame) g_mcur++;
    if (g_me[g_mcur].frame > frame) return &none;
    cur = g_me[g_mcur].m;
    if (g_me[g_mcur].frame != frame) cur.wheel = 0;
    return &cur;
}
/* the blur line due after frame `frame`'s Present: its K, else 0 */
uint32_t rh_trace_blur(uint32_t frame)
{
    while (g_bcur < g_bn && g_be[g_bcur].frame < frame) g_bcur++;
    if (g_bcur < g_bn && g_be[g_bcur].frame == frame) return g_be[g_bcur++].n;
    return 0;
}
uint64_t rh_trace_time(uint32_t frame, uint32_t rate)
{
    uint64_t t = 0;
    uint32_t from = 0, fps = 60;
    for (int i = 0; i < g_fn && g_fe[i].frame < frame; i++) {
        t += (uint64_t)(g_fe[i].frame - from) * rate / fps;
        from = g_fe[i].frame; fps = g_fe[i].n;
    }
    return t + (uint64_t)(frame - from) * rate / fps;
}
/* the pokes due after frame `frame`'s Present, written */
void rh_trace_pokes(uint32_t frame)
{
    while (g_kcur < g_kn && g_ke[g_kcur].frame < frame) g_kcur++;
    for (; g_kcur < g_kn && g_ke[g_kcur].frame == frame; g_kcur++) {
        uint32_t va = g_ke[g_kcur].va;
        if (g_ke[g_kcur].thru) {                                        /* no object there (yet): no poke */
            const uint32_t o = G32(va);
            if (!poke_range(o) || !poke_range(o + g_ke[g_kcur].off)) continue;
            va = o + g_ke[g_kcur].off;
        }
        rh_log("poke: %08x %d -> %d at frame %u\n", va, (int)G32(va), (int)g_ke[g_kcur].v, frame);
        G32(va) = g_ke[g_kcur].v;
    }
}
int rh_trace_post(uint32_t frame)
{
    while (g_pocur < g_pon && g_po[g_pocur].frame < frame) g_pocur++;
    return g_pocur < g_pon && g_po[g_pocur].frame == frame ? (int)g_po[g_pocur++].n : -1;
}
const rh_padcfg *rh_trace_gamepad(void) { return g_has_pad ? &g_pcfg : NULL; }
/* the pad's level at frame (neutral before the first "pad" line) */
const rh_padstate *rh_trace_pad(uint32_t frame)
{
    static rh_padstate none; static int init;
    if (!init) { rh_padstate_neutral(&none); init = 1; }
    while (g_pcur + 1 < g_pn && g_pe[g_pcur + 1].frame <= frame) g_pcur++;
    if (!g_pn || g_pe[g_pcur].frame > frame) return &none;
    return &g_pe[g_pcur].s;
}

void rh_trace_record(uint32_t frame, const uint8_t keys[256])
{
    if (!g_rec || !memcmp(keys, g_rec_last, 256)) return;
    memcpy(g_rec_last, keys, 256);
    fprintf(g_rec, "{\"frame\":%u,\"keys\":[", frame);
    int first = 1;
    for (int i = 0; i < 256; i++) if (keys[i] & 0x80) { fprintf(g_rec, first ? "%d" : ",%d", i); first = 0; }
    fprintf(g_rec, "]}\n"); fflush(g_rec);
    g_rec_lines++;
}

void rh_trace_finish(void)
{
    if (g_rec) { fprintf(g_rec, "{\"frame\":%u,\"keys\":[],\"end\":1}\n", g_frame); fclose(g_rec); g_rec = NULL; }
}

const char *rh_trace_status(void)
{
    static char b[96];
    if (O.record) snprintf(b, sizeof b, "recorded=%d", g_rec_lines);
    else snprintf(b, sizeof b, "trace_entries=%d complete=%d", g_n, g_n ? (g_frame >= rh_trace_last_frame()) : 1);
    return b;
}

/* rh_snap.c: the replay cursor (forward-only: a restore must rewind it) */
void rh_trace_snapreg(void) { rh_snap_register("trace_cur", &g_cur, sizeof g_cur); rh_snap_register("trace_pcur", &g_pcur, sizeof g_pcur);
                             rh_snap_register("trace_lcur", &g_lcur, sizeof g_lcur);
                             rh_snap_register("trace_bcur", &g_bcur, sizeof g_bcur);
                             rh_snap_register("trace_mcur", &g_mcur, sizeof g_mcur); }

int rh_trace_done(uint32_t frame) { return frame > rh_trace_last_frame(); }
