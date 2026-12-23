/* ysf/appmain.c — see ysf/appmain.h. */
#include "ysf/appmain.h"
#include <string.h>
#include "crt_core.h"
#include "crt_locale.h"
#include "gapp.h"
#include "rterror.h"
#include "system.h"
#include "ysf/engcfg.h"
#include "ysf/frame.h"

yamain_refs g_yamain;
yamain_calls g_yamain_calls;
uint32_t g_yamain_esp;
#define R g_yamain
#define K g_yamain_calls

/* YSF_004086c0 (Ys VI's app_main, gapp.c): inside the try the system (a 10 MiB scratch block), NT 6+ the working set 32 / 128 MiB, the
 * app's start (a failure's text into err), the device's post-init, 500 ms of alertable sleep, the pump. A RuntimeError: its text into
 * err (0x4087be), a std::bad_alloc: nothing (0x4087e9); both go on behind the try. Then the shutdown, the report of err */
int32_t yapp_main(HINSTANCE hinst, uint32_t esp)
{
    char err[512];
    g_yamain_esp = esp;
    *R.hinst = hinst;
    memset(err, 0, sizeof err);
    rt_catch c;
    if (RT_TRY(&c, err, 0x4087e7u, 0x408789u)) {
        system_startup(0xa00000);
        if (*g_system.os_index >= 0xB) K.ws_set(K.process(), 0x2000000, 0x8000000);
        *R.in_pump = 0;
        yapp_init(err, g_yamain_esp - 0x234);
        ygd_post_init();
        K.sleep(500, TRUE);
        *R.in_pump = 1;
        app_pump();
        *R.quitting = 1;
    }
    rt_try_leave(&c);
    *R.in_pump = 0;
    yapp_shutdown();
    yreport_error(err);
    return 0;
}

/* YSF_00408800 (Ys VI's 0x4074a0): the translator of structured exceptions: Steam's minidump, else one of its own (type 0x50). The name it means to
 * give, "_%8d_crash_%d_%d_%d_%02d%02d%02d.mdmp" over the path's ".exe", goes to printf instead of sprintf (0x4088dd): it opens the running exe
 * itself for writing, which Windows refuses (quirk 113). Its printfs ("CreateFile failed. ..") are left out: a windowed program has no stdout */
void ycrash_dump(uint32_t code, EXCEPTION_POINTERS *ep)
{
    if (*R.steam_on && !*R.steam_off) {
        (*R.steam_comment)("");
        (*R.steam_dump)(code, ep, 0x1343b1b);
        return;
    }
    char path[0x104];
    K.module(g_yapp_calls.exe(NULL), path, sizeof path);
    HANDLE f = K.create(path, GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!f || f == INVALID_HANDLE_VALUE) return;
    MINIDUMP_EXCEPTION_INFORMATION e = { K.thread_id(), ep, FALSE };
    MINIDUMP_CALLBACK_INFORMATION c = { NULL, NULL };
    const DWORD pid = K.process_id();
    K.dump(K.process(), pid, f, (MINIDUMP_TYPE)0x50, ep ? &e : NULL, NULL, &c);
    K.close(f);
}

/* YSF_004089f0 (Ys VI's app_winmain): setlocale(LC_ALL, "jpn"); without a debugger the translator of structured exceptions (0x408800, the
 * minidump) and a try around app_main whose catch (...) ends with -1.
 * PORT-DEBT(se-translator-ysf, stub, 0x4089f0): no catch (...) around the port's frames, so nobody calls the translator: a crash ends the
 * process by itself (retail: silently, exit code -1) */
int32_t yapp_winmain(HINSTANCE h, uint32_t esp)
{
    g_crt_setlocale_esp = esp - 0x30;                                              /* it leaves addresses of its frame behind */
    crt_setlocale(0, "jpn");
    g_crt_setlocale_esp = 0;
    if (!K.debugger()) crt_set_se_translator(0x408800u);
    return yapp_main(h, esp - 0x2c);
}
