/* rterror.h — retail's fatal-error path.
 * Retail builds a C++ `RuntimeError` (line, source file, message; ctor 0x4c4420) and throws
 * it (`_CxxThrowException`, throw info `__TI1?AVRuntimeError@@`); app_main's catch copies its
 * text, the game shuts down and reports it (SSTP / the config tool / a MessageBoxA). C has no exceptions: rt_throw() hands the same three values to the
 * installed handler, which must not return (the port's shows retail's report and exits;
 * the unit suite longjmps). The message most throw sites pass is first formatted from a
 * status code (0x4c3f70: its name, "(%08xh)", "->" and the site's text); the RuntimeError's
 * own text is "<message>\n<file's base name>(<line>)\n" (0x4c42b0). */
#pragma once
#include <stdint.h>

typedef void (*rt_handler_t)(int line, const char *file, const char *msg);

void rt_set_handler(rt_handler_t h);
/* a throw site's `throw RuntimeError(line, file, msg)`: the installed handler first (app.c's shell, the unit suite: it must
 * not return); else, in the rhost builds (pure / hybrid / standalone / the product), the RuntimeError's text built in a
 * 512-byte object here (0x4c4420) and thrown as retail throws it — _CxxThrowException 0x4f69fe: RaiseException(0xE06D7363,
 * EXCEPTION_NONCONTINUABLE, 3, { 0x19930520, &obj, retail's throw info 0x54dbc0 }) — so retail's C++ frames between see it
 * (their unwinds run) and app_main's catch (RT_TRY, the port's or retail's) takes it. Nothing caught it: stderr + abort */
_Noreturn void rt_throw(int line, const char *file, const char *msg);
void rt_cxx_throw(void *obj, uint32_t throw_info);        /* FUN_004f69fe (_CxxThrowException, stdcall: never returns) */
#ifdef DE_GAME_YSF
#define RT_TI_RUNTIME_ERROR 0x56efd4u                      /* .rdata the same in Felghana (thrown at 0x405b97) */
#else
#define RT_TI_RUNTIME_ERROR 0x54dbc0u                      /* .rdata __TI1?AVRuntimeError@@ (one catchable type, 512 bytes) */
#endif

/* app_main's try (FUN_0040aa50: try { … } catch (RuntimeError &e) { strcpy(err, e's text) } catch (std::bad_alloc &) {} —
 * both resume at 0x40ab19, past the try's end; funcinfo 0x54e368, magic 0x19930522). C has no try: RT_TRY registers an
 * SEH frame whose handler (rterror.c) takes a C++ exception (0xE06D7363) whose catchable types name RuntimeError (its text
 * copied to `text`, caught 1) or std::bad_alloc (caught 2) — after RtlUnwind ran the frames between (retail's destructors;
 * the port's frames have none) — and __builtin_longjmp's back: RT_TRY is false the second time. Win32 only (the host
 * builds: RT_TRY is always true, rt_throw goes to the handler). The registration sits where the host says (rhost: retail's
 * own record's slot in 0x40aa50's frame, [ebp−0xc] = entry − 0x10 — on retail's stack, above every gated callee, as SEH's
 * unwind order needs; NULL: in the rt_catch, on the C stack); the host's hook / gate nesting is saved at the try and put
 * back on a catch. One try at a time (retail has one such catch). */
typedef struct rt_unwind rt_unwind;
typedef struct rt_catch {
    void *own[2];                         /* the registration when the host gives no slot (next, handler) */
    void **reg;                           /* the registration in use */
    void *jb[5];                          /* __builtin_setjmp's buffer */
    char *text;                           /* the RuntimeError's text lands here (retail: the 512-byte err) */
    volatile int32_t caught;              /* 0; 1 a RuntimeError; 2 a std::bad_alloc */
    uint32_t host[4];                     /* the host's nesting state at the try */
    rt_unwind *unw;                       /* the port frames' unwind actions outside the try */
    uint32_t cont[2];                     /* retail's continuations for the debugger notice (0x40abb7 / 0x40ab19) */
} rt_catch;
/* a port frame's unwind action (retail: its funcinfo's unwind map — the destructor of a local live in that state): pushed
 * when the local is constructed, popped when retail's state leaves it. A catch runs the ones inside its try, innermost
 * first, each under the host nesting state of its frame (rhost: its gates find their context), after RtlUnwind ran retail's
 * own frames (in a hybrid with retail frames between port frames, retail's order would interleave them) */
struct rt_unwind {
    rt_unwind *next;
    void (*fn)(void *obj);
    void *obj;
    uint32_t host[4];
};
void rt_unwind_push(rt_unwind *u, void (*fn)(void *obj), void *obj);
void rt_unwind_pop(rt_unwind *u);
typedef struct rt_catch_host {
    void **(*slot)(void);                 /* the registration's address (NULL: c->own) */
    void (*save)(uint32_t *s);            /* the host's nesting state … */
    void (*restore)(const uint32_t *s);   /* … put back when a throw lands in the catch */
    uint32_t *nlg;                        /* the CRT's __NLG_Destination + 4 (0x56d414: destination, code, frame), which
                                           * retail's catch leaves at { its continuation, 2, the frame's EBP } */
    void (*caught)(int kind, const char *text);   /* a note (rhost: the log); text: the RuntimeError's, else NULL */
} rt_catch_host;
extern rt_catch_host g_rt_catch_host;
void rt_try_enter(rt_catch *c, char *text, uint32_t cont_rt, uint32_t cont_ba);
void rt_try_leave(rt_catch *c);           /* the try's end (state −1): the registration off fs:0 (caught or not) */
#ifdef _WIN32
#define RT_TRY(c, text, k1, k2) (rt_try_enter((c), (text), (k1), (k2)), __builtin_setjmp((c)->jb) == 0)
#else
#define RT_TRY(c, text, k1, k2) (rt_try_enter((c), (text), (k1), (k2)), 1)
#endif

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
