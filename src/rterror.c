/* rterror.c — see rterror.h. */
#include "rterror.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ini.h"
#include "mbcs.h"
#ifdef _WIN32
#include <windows.h>
#endif

static rt_handler_t g_handler;

void rt_set_handler(rt_handler_t h) { g_handler = h; }

/* FUN_004f69fe / YSF_005337db (_CxxThrowException): the record template .rdata 0x53bfbc (0xE06D7363, EXCEPTION_NONCONTINUABLE, 3
 * arguments: 0x19930520, the object, the throw info); a throw info with its attribute bit 8 (a pure / WinRT throw) gets the
 * magic 0x1994000 — retail's own never has it. RaiseException straight from the port (rhost: not through retail's IAT
 * slot — its thunk would leave the hook stack for the system stack, and the catch's longjmp would strand that) */
void rt_cxx_throw(void *obj, uint32_t throw_info)
{
#ifdef _WIN32
    ULONG_PTR a[3] = { 0x19930520u, (ULONG_PTR)obj, throw_info };
    if (throw_info && (*(const uint32_t *)(uintptr_t)throw_info & 8)) a[0] = 0x1994000u;
    RaiseException(0xE06D7363u, EXCEPTION_NONCONTINUABLE, 3, a);
#else
    (void)obj;
    (void)throw_info;
#endif
}

_Noreturn void rt_throw(int line, const char *file, const char *msg)
{
    if (g_handler) g_handler(line, file, msg);
#if defined(_WIN32) && defined(DIORAMA_RHOST)
    char obj[512];                                                    /* the thrower's RuntimeError (retail: on its frame) */
    rt_error(obj, line, file, msg);                                   /* 0x4c4420 */
    rt_cxx_throw(obj, RT_TI_RUNTIME_ERROR);                           /* 0x4f69fe */
#endif
    fprintf(stderr, "RuntimeError %s(%d): %s\n", file, line, msg);
    abort();
}

rt_catch_host g_rt_catch_host;
static rt_catch *s_try;
static rt_unwind *s_unw;

void rt_unwind_push(rt_unwind *u, void (*fn)(void *obj), void *obj)
{
    u->fn = fn;
    u->obj = obj;
    if (g_rt_catch_host.save) g_rt_catch_host.save(u->host);
    u->next = s_unw;
    s_unw = u;
}
void rt_unwind_pop(rt_unwind *u) { s_unw = u->next; }

#ifdef _WIN32
/* the catchable type names of a C++ exception's throw info (ThrowInfo +0xc → CatchableTypeArray { n, types[] };
 * CatchableType +4 → TypeDescriptor, its name at +8): 1 RuntimeError, 2 std::bad_alloc (retail's two handlers, in their
 * order), 0 neither / not a C++ exception. A rethrow (`throw;`: no throw info — retail's STL catch (...) blocks) is not
 * matched here: retail's handler finds the exception in flight through its per-thread data, which the port has no view of */
static int rt_cxx_kind(const EXCEPTION_RECORD *er)
{
    if (er->ExceptionCode != 0xE06D7363u || er->NumberParameters != 3) return 0;
    const uint32_t m = (uint32_t)er->ExceptionInformation[0];
    if (m != 0x19930520u && m != 0x19930521u && m != 0x19930522u) return 0;
    const uint32_t ti = (uint32_t)er->ExceptionInformation[2];
    if (!ti) return 0;
    const uint32_t cta = *(const uint32_t *)(uintptr_t)(ti + 12);
    const int32_t n = *(const int32_t *)(uintptr_t)cta;
    int k = 0;
    for (int32_t i = 0; i < n; i++) {
        const uint32_t ct = ((const uint32_t *)(uintptr_t)(cta + 4))[i];
        const char *name = (const char *)(uintptr_t)(*(const uint32_t *)(uintptr_t)(ct + 4) + 8);
        if (!strcmp(name, ".?AVRuntimeError@@")) return 1;
        if (!strcmp(name, ".?AVbad_alloc@std@@")) k = 2;
    }
    return k;
}

/* RtlUnwind to `frame` (each registration above it called with EXCEPTION_UNWINDING, then fs:0 = frame). x86 RtlUnwind keeps
 * no callee-saved register: MSVC's _global_unwind2 saves them around it, as this does */
static void __attribute__((noinline)) rt_rtlunwind(void *frame, EXCEPTION_RECORD *er)
{
    __asm__ volatile("pushl %%ebx\n\tpushl %%esi\n\tpushl %%edi\n\tpushl %%ebp\n\t"
                     "pushl $0\n\tpushl %1\n\tpushl $1f\n\tpushl %0\n\tcall *%2\n"
                     "1:\n\tpopl %%ebp\n\tpopl %%edi\n\tpopl %%esi\n\tpopl %%ebx"
                     : : "r"(frame), "r"(er), "r"(RtlUnwind) : "eax", "ecx", "edx", "memory", "cc");
}

static EXCEPTION_DISPOSITION __cdecl rt_seh(EXCEPTION_RECORD *er, void *frame, CONTEXT *cx, void *dc)
{
    (void)cx;
    (void)dc;
    rt_catch *c = s_try;
    if (er->ExceptionFlags & (EXCEPTION_UNWINDING | EXCEPTION_EXIT_UNWIND) || !c || (void *)c->reg != frame) return ExceptionContinueSearch;
    const int k = rt_cxx_kind(er);
    if (!k) return ExceptionContinueSearch;
    rt_rtlunwind(frame, er);
    while (s_unw != c->unw) {                                         /* the port frames' unwind actions, innermost first */
        rt_unwind *u = s_unw;
        s_unw = u->next;
        if (g_rt_catch_host.restore) g_rt_catch_host.restore(u->host);
        u->fn(u->obj);
    }
    if (k == 1) strcpy(c->text, (const char *)(uintptr_t)er->ExceptionInformation[1]);   /* 0x40ab91: the byte loop */
    c->caught = k;
    if (g_rt_catch_host.nlg) {                                        /* _CallCatchBlock2's __NLG_Notify(continuation, 2) */
        g_rt_catch_host.nlg[0] = c->cont[k - 1];
        g_rt_catch_host.nlg[1] = 2;
        g_rt_catch_host.nlg[2] = (uint32_t)(uintptr_t)c->reg + 0xc;   /* 0x40aa50's EBP: its registration is [ebp - 0xc] */
    }
    if (g_rt_catch_host.restore) g_rt_catch_host.restore(c->host);
    if (g_rt_catch_host.caught) g_rt_catch_host.caught(k, k == 1 ? c->text : NULL);
    __builtin_longjmp(c->jb, 1);
}
#endif

void rt_try_enter(rt_catch *c, char *text, uint32_t cont_rt, uint32_t cont_ba)
{
    c->text = text;
    c->caught = 0;
    c->unw = s_unw;
    c->cont[0] = cont_rt;
    c->cont[1] = cont_ba;
    s_try = c;
#ifdef _WIN32
    c->reg = g_rt_catch_host.slot ? g_rt_catch_host.slot() : c->own;
    if (g_rt_catch_host.save) g_rt_catch_host.save(c->host);
    NT_TIB *t = (NT_TIB *)NtCurrentTeb();
    c->reg[0] = t->ExceptionList;
    c->reg[1] = (void *)rt_seh;
    t->ExceptionList = (struct _EXCEPTION_REGISTRATION_RECORD *)c->reg;
#endif
}

void rt_try_leave(rt_catch *c)
{
#ifdef _WIN32
    NT_TIB *t = (NT_TIB *)NtCurrentTeb();
    t->ExceptionList = (struct _EXCEPTION_REGISTRATION_RECORD *)c->reg[0];
#endif
    s_try = NULL;
}

const struct rt_code rt_codes[RT_CODES] = {   /* .rdata 0x535a70 → 0x535b78 … */
    { 0x00000000u, "S_OK" }, { 0x80004005u, "E_FAIL" }, { 0x80070057u, "E_INVALIDARG" }, { 0x80004002u, "E_NOINTERFACE" },
    { 0x8007000eu, "E_OUTOFMEMORY" }, { 0x80004001u, "E_NOTIMPL" }, { 0x80070005u, "E_ACCESSDENIED" },
    { 0x8000ffffu, "E_UNEXPECTED" }, { 0x80040110u, "CLASS_E_NOAGGREGATION" }, { 0x80040154u, "REGDB_E_CLASSNOTREG" },
    { 0x88760821u, "D3DERR_CONFLICTINGRENDERSTATE" }, { 0x8876081eu, "D3DERR_CONFLICTINGTEXTUREFILTER" },
    { 0x88760826u, "D3DERR_CONFLICTINGTEXTUREPALETTE" }, { 0x88760868u, "D3DERR_DEVICELOST" },
    { 0x88760869u, "D3DERR_DEVICENOTRESET" }, { 0x88760827u, "D3DERR_DRIVERINTERNALERROR" }, { 0x8876086cu, "D3DERR_INVALIDCALL" },
    { 0x8876086bu, "D3DERR_INVALIDDEVICE" }, { 0x88760867u, "D3DERR_MOREDATA" }, { 0x8876086au, "D3DERR_NOTAVAILABLE" },
    { 0x88760866u, "D3DERR_NOTFOUND" }, { 0x8876017cu, "D3DERR_OUTOFVIDEOMEMORY" }, { 0x8876081du, "D3DERR_TOOMANYOPERATIONS" },
    { 0x8876081cu, "D3DERR_UNSUPPORTEDALPHAARG" }, { 0x8876081bu, "D3DERR_UNSUPPORTEDALPHAOPERATION" },
    { 0x8876081au, "D3DERR_UNSUPPORTEDCOLORARG" }, { 0x88760819u, "D3DERR_UNSUPPORTEDCOLOROPERATION" },
    { 0x8876081fu, "D3DERR_UNSUPPORTEDFACTORVALUE" }, { 0x88760822u, "D3DERR_UNSUPPORTEDTEXTUREFILTER" },
    { 0x88760818u, "D3DERR_WRONGTEXTUREFORMAT" },
};
const char *const rt_own[17] = {          /* .data 0x569a2c → 0x535e2c … */
    0, "Unknown format.", "Unsupported format.", "Unmatched version.", "Overflow.", "Underflow.", "Broken data.",
    "Undefined symbol.", "Symbol not found.", "Couldn't open file.", "Couldn't read file.", "Couldn't write file.",
    "Couldn't seek file.", "Procedure not found.", "DLL not found.", "Object not found.", "Need DirectX9.",
};

/* the system's text for GetLastError() (FormatMessageA, FORMAT_MESSAGE_ALLOCATE_BUFFER | FROM_SYSTEM, the system's default
 * language 0x800) copied into s — kept as it is when the lookup fails (the host build: always) */
static void rt_last_error(char *s, size_t n)
{
#ifdef _WIN32
    char *buf = 0;
    if (FormatMessageA(0x1100, 0, GetLastError(), 0x800, (char *)&buf, 0, 0)) {
        snprintf(s, n, "%s", buf);
        LocalFree(buf);
    }
#else
    (void)s;
    (void)n;
#endif
}

/* FUN_004c3f70 / YSF_00507b10 (cdecl; Felghana: no last_error): see rterror.h. Its two 768-byte buffers: s "unknown code." then zeros; the named codes E_FAIL,
 * E_NOINTERFACE, E_ACCESSDENIED, E_OUTOFMEMORY first copy a phrase ("Failed." …) that the table search's s[0] = 0 then
 * overwrites (every code but 0, a last error or a 0x80FF00xx: s emptied, then the table's name when found). A 0x80FF0011 ..
 * 0x80FF0020 code reads past the 16 texts in retail (the floats after them as pointers): "" here. The end found by _mbschr */
char *rt_format(char *out, uint32_t n, int32_t code, const char *what, int32_t last_error)
{
    char s[768], t[768];
    memset(t, 0, sizeof t);
    memset(s, 0, sizeof s);
    strcpy(s, "unknown code.");                                        /* .rdata 0x535b68 */
    const uint32_t c = (uint32_t)code;
    if (last_error == 1) {
        rt_last_error(s, sizeof s);
    } else if (c == 0) {
        strcpy(s, "ok.");
    } else if ((c & 0xffff0000u) == 0x80ff0000u && (c & 0xffffu) >= 1 && (c & 0xffffu) <= 0x20) {
        const uint32_t k = c & 0xffffu;
        snprintf(s, sizeof s, "%s", k <= 16 ? rt_own[k] : "");
    } else {
        s[0] = 0;
        for (uint32_t i = 0; i < RT_CODES; i++)
            if (c == rt_codes[i].code) {
                strcpy(s, rt_codes[i].name);
                break;
            }
    }
    char *e = (char *)mbcs_chr((const unsigned char *)s, 0);
    if (!e) e = s + strlen(s);                                        /* a lead byte last: retail's sprintf at NULL faults */
    snprintf(e, sizeof s - (size_t)(e - s), "(%08xh)", c);           /* .rdata 0x535a38 */
    strcpy(t, s);
    if (what) {
        if (t[0]) strncat(t, "\r\n", sizeof t - strlen(t) - 1);      /* 0x535a34 */
        strncat(t, "->", sizeof t - strlen(t) - 1);                  /* 0x535a30 */
        strncat(t, what, sizeof t - strlen(t) - 1);
    }
    return ini_strncpy_mb(out, t, (int)n);
}

/* FUN_004c4420 / YSF_00507f60 (thiscall, retn 0Ch): RuntimeError's constructor — its text (0x4c42b0: file, line, msg, no extra); EAX obj */
char *rt_error(char *obj, int32_t line, const char *file, const char *msg)
{
    rt_error_text(obj, file, (uint32_t)line, msg, 0);
    return obj;
}

/* FUN_004c42b0 / YSF_00507e40 (thiscall, retn 10h; Felghana: no extra): see rterror.h — each part sprintf'd into a 500-byte buffer and appended (obj 512 bytes;
 * the file copied into 264 bytes, its base after the last '\\' by _mbsrchr) */
void rt_error_text(char *obj, const char *file, uint32_t line, const char *msg, const char *extra)
{
    char buf[500];
    obj[0] = 0;
    if (msg) {
        snprintf(buf, sizeof buf, "%s\n", msg);                       /* .rdata 0x535f64 */
        strncat(obj, buf, 511 - strlen(obj));
    }
    if (extra) {
        snprintf(buf, sizeof buf, "->%s\n", extra);                   /* 0x535f5c */
        strncat(obj, buf, 511 - strlen(obj));
    }
    if (file) {
        char f[264];
        snprintf(f, sizeof f, "%s", file);
        const unsigned char *p = mbcs_rchr((const unsigned char *)f, '\\');
        snprintf(buf, sizeof buf, "%s(%u)\n", p ? (const char *)p + 1 : f, line);   /* 0x535f54 */
        strncat(obj, buf, 511 - strlen(obj));
    }
}
