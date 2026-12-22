/* rh_locale.c — the reference machine's locale data. The CRT builds its "jpn" locale (WinMain's setlocale) from
 * GetLocaleInfoA / W, and the strings stay in retail's heap; wine's NLS tables spell several otherwise (date formats,
 * the currency sign). Every GetLocaleInfo of retail's and the port's is answered from rh_locale_ref.h, recorded on the
 * Windows box (--log-locale → locale_ref.h in the run dir); a request outside it goes to the host, counted and logged.
 * docs/findings/headless-devices.md §5. */
#include "rhost.h"
#include <windows.h>
#include <string.h>

typedef struct { uint32_t lcid, type; char wide; uint16_t len; const char *bytes; } locref_t;   /* len: chars, as returned */
static const locref_t LOCALE_REF[] = {
#include "rh_locale_ref.h"
    { 0, 0, 0, 0, NULL }
};

uint32_t g_locale_miss;

static const locref_t *ref_of(LCID lcid, LCTYPE type, int wide)
{
    for (const locref_t *r = LOCALE_REF; r->bytes; r++)
        if (r->lcid == lcid && r->type == type && r->wide == wide) return r;
    return NULL;
}

/* --log-locale: each distinct request with the box's own answer, as a table row */
static void log_row(LCID lcid, LCTYPE type, int wide)
{
    static struct { uint32_t lcid, type; char wide; } seen[512];
    static unsigned n;
    for (unsigned i = 0; i < n; i++)
        if (seen[i].lcid == lcid && seen[i].type == type && seen[i].wide == wide) return;
    if (n >= 512) rh_fatal("--log-locale: more than 512 requests");
    seen[n].lcid = lcid; seen[n].type = type; seen[n].wide = (char)wide; n++;
    union { char a[512]; WCHAR w[256]; } b;
    int len = wide ? GetLocaleInfoW(lcid, type, b.w, 256) : GetLocaleInfoA(lcid, type, b.a, 512);
    if (len <= 0) return;
    char path[MAX_PATH], row[2300];
    snprintf(path, sizeof path, "%s\\locale_ref.h", O.rundir);
    int at = snprintf(row, sizeof row, "    { 0x%04lxu, 0x%08lxu, %d, %d, \"", (unsigned long)lcid, (unsigned long)type, wide, len);
    for (int i = 0; i < len * (wide ? 2 : 1); i++) at += snprintf(row + at, sizeof row - (size_t)at, "\\x%02x", (uint8_t)b.a[i]);
    at += snprintf(row + at, sizeof row - (size_t)at, "\" },\n");
    FILE *f = fopen(path, "a");
    if (!f) rh_fatal("--log-locale: cannot write %s", path);
    fputs(row, f);
    fclose(f);
}

static int answer(LCID lcid, LCTYPE type, void *buf, int cch, int wide)
{
    const locref_t *r = O.log_locale ? NULL : ref_of(lcid, type, wide);
    if (!r) {
        if (O.log_locale) log_row(lcid, type, wide);
        else if (g_locale_miss++ < 8) rh_log("locale: MISS lcid %04lx type %08lx %c (frame %u)\n", (unsigned long)lcid, (unsigned long)type, wide ? 'W' : 'A', g_frame);
        return wide ? GetLocaleInfoW(lcid, type, buf, cch) : GetLocaleInfoA(lcid, type, buf, cch);
    }
    if (!cch) return r->len;
    if (cch < r->len || !buf) { SetLastError(ERROR_INSUFFICIENT_BUFFER); return 0; }
    memcpy(buf, r->bytes, (size_t)r->len * (wide ? 2 : 1));
    return r->len;
}

static int WINAPI my_GetLocaleInfoA(LCID l, LCTYPE t, LPSTR b, int n) { return answer(l, t, b, n, 0); }
static int WINAPI my_GetLocaleInfoW(LCID l, LCTYPE t, LPWSTR b, int n) { return answer(l, t, b, n, 1); }

void rh_locale_install(void)
{
    iat_try("GetLocaleInfoA", my_GetLocaleInfoA);
    iat_try("GetLocaleInfoW", my_GetLocaleInfoW);
}
