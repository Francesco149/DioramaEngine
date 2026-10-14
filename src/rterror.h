/* rterror.h — retail's fatal-error path.
 * Retail builds a C++ `RuntimeError` (line, source file, message; ctor 0x4c4420) and throws
 * it (`_CxxThrowException`, throw info `__TI1?AVRuntimeError@@`); WinMain's handler reports
 * it and the game exits. C has no exceptions: rt_throw() hands the same three values to the
 * installed handler, which must not return (the port's shows retail's report and exits;
 * the unit suite longjmps). */
#pragma once

typedef void (*rt_handler_t)(int line, const char *file, const char *msg);

void rt_set_handler(rt_handler_t h);
_Noreturn void rt_throw(int line, const char *file, const char *msg);
