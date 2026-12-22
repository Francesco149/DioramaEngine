/* ysf/bootwin.c — see ysf/bootwin.h. */
#include "ysf/bootwin.h"
#include <string.h>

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
