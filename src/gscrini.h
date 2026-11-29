/* gscrini.h — the ini writes a script reaches: ys6_win.ini's path in the save directory (0x406890: 0x4c72b0 + "ys6_win.ini";
 * also 0x40bda0's, unported) and GoScript funcid 278's mark (0x42e600: [game] SukuMizu = the user name's CRC-32 + 0x5A0000A5,
 * xor 0x1834527D, decimal — written by MAP\S_05\S_0550\BIKINI.XSO, its only user).
 * Retail globals through gapp.h g_gapp_init.profile_here; every port → port call with gates of its own (0x4c72b0, the
 * CIniFile members) through gscrini_calls.enter(callee, the call's depth below the caller's entry ESP) / leave(), as gquit.c's
 * GQ_E edges (rhost: the callee's context); GetUserNameA one gscrini_calls field (rhost: retail's IAT). */
#pragma once
#include <stdint.h>
#include <windows.h>

enum { GSI_K_PATH, GSI_K_SUKU, GSI_K_OWN_N = 2,           /* this package's own (rhost: their entry hooks' contexts) */
       GSI_K_USP = GSI_K_OWN_N, GSI_K_GI_INIT, GSI_K_GI_LOAD, GSI_K_GI_SELECT, GSI_K_GI_SINT, GSI_K_GI_SAVE, GSI_K_GI_FREE,
       GSI_K_N };

typedef struct gscrini_calls {
    void (*enter)(int k, uint32_t depth);  /* the edge to callee k at `depth` below the running function's entry ESP */
    void (*leave)(void);
    BOOL (WINAPI *user)(LPSTR b, LPDWORD n);   /* 0x42e6a5 → [0x52b020] GetUserNameA (256; depth 0x260) */
} gscrini_calls;
extern gscrini_calls g_gscrini_calls;

char *ini_user_path(char *out);           /* FUN_00406890 (cdecl: EAX the appended name's start) */
void ini_sukumizu(void);                  /* FUN_0042e600 (cdecl; SEH frame, /GS cookie) */
