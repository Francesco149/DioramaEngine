/* ysf/bootwin.c — see ysf/bootwin.h. */
#include "ysf/bootwin.h"
#include <string.h>
#include "gpath.h"

ybootwin_refs g_ybootwin;

/* 0x4060c2 .. 0x40611a, inside engine_ini: a "sakura" or "ssp" running: the SSTP address. Retail writes the dword 0x2649 over the family and the
 * port (family 9801, port 0) and copies the text "127.0.0.1" with its NUL where the address belongs */
void yboot_sstp(void)
{
    HANDLE m = g_ybootwin.open_mutex(MUTEX_ALL_ACCESS, FALSE, "sakura");         /* 0x4060d4 */
    if (!m) m = g_ybootwin.open_mutex(MUTEX_ALL_ACCESS, FALSE, "ssp");           /* 0x4060e5 */
    if (!m) return;
    g_ybootwin.close(m);                                                         /* 0x4060ec */
    const uint32_t a = 0x2649u;
    memcpy(g_ybootwin.sstp_addr, &a, 4);
    memcpy((uint8_t *)g_ybootwin.sstp_addr + 4, "127.0.0.1", 10);
}

yboot_refs g_yboot;
yboot_calls g_yboot_calls;

/* YSF_004059d0: Steam's interface (the friends) */
void *ysteam_ctx(void) { return *(*g_yboot.steam_ctx)(g_yboot.steam_key); }

/* YSF_004059f0 (EAX the text; Ys VI's net_state, gboot.c): the command line's "-R<n>": n > 1 tells Steam 1, else 0; 0 */
int32_t ynet_state(const char *arg)
{
    if (!*g_yboot.steam_on || *g_yboot.steam_off) return 0;
    const int32_t on = g_yboot_calls.atoi(arg) > 1;
    void *o = ysteam_ctx();
    (*(void (__attribute__((thiscall)) *const **)(void *, int32_t))o)[0x15](o, on);
    return 0;
}

/* YSF_00405c00 (Ys VI's os_at_least, gplatform.c, 6.0 folded in): Windows Vista or later */
int32_t yos_vista(void)
{
    OSVERSIONINFOEXW v;
    memset(&v, 0, sizeof v);
    v.dwOSVersionInfoSize = 0x11c;
    ULONGLONG m = g_yboot_calls.ver_mask(0, VER_MAJORVERSION, VER_GREATER_EQUAL);
    m = g_yboot_calls.ver_mask(m, VER_MINORVERSION, VER_GREATER_EQUAL);
    m = g_yboot_calls.ver_mask(m, VER_SERVICEPACKMAJOR, VER_GREATER_EQUAL);
    v.dwMajorVersion = 6;
    return g_yboot_calls.ver_verify(&v, VER_MINORVERSION | VER_MAJORVERSION | VER_SERVICEPACKMAJOR, m) != 0;
}

/* YSF_00405db0 (EAX; Ys VI's ini_path, gcredits.c): the save directory and "ysf_win.ini"; where the name went */
char *yini_path(char *out)
{
    user_save_path(out, *g_yboot.here);
    char *e = out + strlen(out);
    memcpy(e, "ysf_win.ini", 12);
    return e;
}
