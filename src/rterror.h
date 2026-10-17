/* rterror.h — retail's fatal-error path.
 * Retail builds a C++ `RuntimeError` (line, source file, message; ctor 0x4c4420) and throws
 * it (`_CxxThrowException`, throw info `__TI1?AVRuntimeError@@`); WinMain's handler reports
 * it and the game exits. C has no exceptions: rt_throw() hands the same three values to the
 * installed handler, which must not return (the port's shows retail's report and exits;
 * the unit suite longjmps). The message most throw sites pass is first formatted from a
 * status code (0x4c3f70: its name, "(%08xh)", "->" and the site's text); the RuntimeError's
 * own text is "<message>\n<file's base name>(<line>)\n" (0x4c42b0). */
#pragma once
#include <stdint.h>

typedef void (*rt_handler_t)(int line, const char *file, const char *msg);

void rt_set_handler(rt_handler_t h);
_Noreturn void rt_throw(int line, const char *file, const char *msg);

/* FUN_004c3f70 (cdecl): out (n bytes, 0x4c34c0) ← the code's text — last_error 1: the system's message for GetLastError()
 * (FormatMessageA); else "ok." for 0, a 0x80FF00xx code's own (xx 1..0x20), or the named status's (30 names, "" for
 * others) — then "(%08xh)", and with `what` "\r\n" (when not empty) "->" what. EAX out (0x4c34c0's) */
char *rt_format(char *out, uint32_t n, int32_t code, const char *what, int32_t last_error);
/* FUN_004c4420 (thiscall, retn 0Ch: RuntimeError's constructor; EAX obj): obj (512 bytes) ← 0x4c42b0(file, line, msg) */
char *rt_error(char *obj, int32_t line, const char *file, const char *msg);
/* FUN_004c42b0 (thiscall, retn 10h): obj ← "" then "msg\n", "->extra\n", "<file after its last '\\'>(<line>)\n", each when
 * given */
void rt_error_text(char *obj, const char *file, uint32_t line, const char *msg, const char *extra);

#define RT_CODES 30
extern const struct rt_code { uint32_t code; const char *name; } rt_codes[RT_CODES];   /* .rdata 0x535a70 */
extern const char *const rt_own[17];      /* .data 0x569a2c the 0x80FF00xx texts ([0] NULL; 1..16 — retail reads 17..0x20
                                           * past the table, the floats after it) */
