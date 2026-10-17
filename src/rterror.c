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

_Noreturn void rt_throw(int line, const char *file, const char *msg)
{
    if (g_handler) g_handler(line, file, msg);
    /* PORT-DEBT(rterror-report, stub, 0x4c4420): retail's catch site in WinMain is not
     * ported yet — until it is, an unhandled throw prints and aborts */
    fprintf(stderr, "RuntimeError %s(%d): %s\n", file, line, msg);
    abort();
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

/* FUN_004c3f70 (cdecl): see rterror.h. Its two 768-byte buffers: s "unknown code." then zeros; the named codes E_FAIL,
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

/* FUN_004c4420 (thiscall, retn 0Ch): RuntimeError's constructor — its text (0x4c42b0: file, line, msg, no extra); EAX obj */
char *rt_error(char *obj, int32_t line, const char *file, const char *msg)
{
    rt_error_text(obj, file, (uint32_t)line, msg, 0);
    return obj;
}

/* FUN_004c42b0 (thiscall, retn 10h): see rterror.h — each part sprintf'd into a 500-byte buffer and appended (obj 512 bytes;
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
