/* rterror.c — see rterror.h. */
#include "rterror.h"
#include <stdio.h>
#include <stdlib.h>

static rt_handler_t g_handler;

void rt_set_handler(rt_handler_t h) { g_handler = h; }

_Noreturn void rt_throw(int line, const char *file, const char *msg)
{
    if (g_handler) g_handler(line, file, msg);
    /* PORT-DEBT(rterror-report, stub, 0x4c4420): retail's catch site in WinMain is not
     * ported yet — until it is, an unhandled throw prints and aborts */
    fprintf(stderr, "RuntimeError %s(%d): %s\n", file, line, msg);
    abort();
}
