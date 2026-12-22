/* gfile.c — retail's File class. See gfile.h. Every Win32 call through g_gfile_calls (one field per retail call site);
 * the ported helpers (0x4c1840, 0x4c7740, 0x4c3640, _mbschr / _mbsrchr, the destructor from 0x401190) called directly. */
#include "gfile.h"
#include <stdlib.h>
#include <string.h>
#include "gscr_scene.h"
#include "mbcs.h"
#include "system.h"

static const void *const s_file_vt[9] = { 0 };   /* the port's stand-in for .rdata 0x52bdc0 (nothing in the port dispatches
                                                   * through it) */
static uint32_t s_since_yield;
gfile_refs g_gfile = { s_file_vt, &g_os_index, &s_since_yield, file_done };
static void op_delete(void *p) { free(p); }
gfile_calls g_gfile_calls = {
    SleepEx,
    CreateFileA, CreateFileA,
    CreateFileA, GetFileSize,
    CreateFileA,
    CloseHandle,
    SetFilePointer,
    GetFileSize, SetFilePointer,
    ReadFileEx, SleepEx, ReadFile,
    WriteFileEx, SleepEx, WriteFile,
    FlushFileBuffers,
    GetFileSize,
    CreateFileA, CloseHandle,
    GetFileTime, FileTimeToLocalFileTime, FileTimeToSystemTime,
    CloseHandle,
    op_delete,
    GetFileAttributesA, CreateDirectoryA,
};
#define C (&g_gfile_calls)

/* FUN_00401170 (thiscall): the vtable, handle −1, flags / position / size 0 */
gfile *file_ctor(gfile *f)
{
    f->vt = g_gfile.vt;
    f->h = INVALID_HANDLE_VALUE;
    f->flags = 0;
    f->pos = 0;
    f->size = 0;
    return f;
}

/* FUN_00401190 / YSF_00401d80 (thiscall, retn 4: File's vtable [0]): the destructor (0x4c1da0), then with flags bit 0 operator delete */
gfile *file_vdtor(gfile *f, uint32_t flags)
{
    file_dtor(f);                                                       /* 0x401193 */
    if (flags & 1) C->vd_delete(f);                                     /* 0x4011a0 */
    return f;
}

/* FUN_004c1840 / YSF_00507f80 (cdecl): n more bytes moved synchronously; past 2 MiB (unsigned) a SleepEx(1, TRUE) and the count back to 0.
 * EAX: the count (SleepEx's result when it slept) */
uint32_t io_yield(uint32_t n)
{
    uint32_t r = *g_gfile.since_yield + n;
    *g_gfile.since_yield = r;
    if (r > GFILE_YIELD_BYTES) {
        r = C->yd_sleep(1, TRUE);                                       /* 0x4c1859 */
        *g_gfile.since_yield = 0;
    }
    return r;
}

/* the open's flags: | FILE_FLAG_OVERLAPPED on an OS index ≥ 0xB (unsigned) */
static uint32_t ovl_flags(uint32_t attr) { return *g_gfile.os_index >= 0xbu ? attr | GFILE_OVL : attr; }

/* FUN_004c1870 / YSF_00507fe0 (thiscall, retn 8: vtable [1]): CREATE_ALWAYS for GENERIC_WRITE, no sharing; failing, the path's directories
 * made (0x4c7740, the name stripped) and once more. 0 / 0x80FF0009 */
int32_t file_create(gfile *f, const char *path, uint32_t attr)
{
    const uint32_t fl = ovl_flags(attr);
    f->flags = fl;
    f->h = C->cr_open(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, fl, NULL);      /* 0x4c18a5 */
    if (f->h != INVALID_HANDLE_VALUE) return 0;
    path_mkdirs(path, 1);                                                          /* 0x4c18b2 (EAX unread) */
    f->h = C->cr_open2(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, fl, NULL);     /* 0x4c18c9 */
    return f->h == INVALID_HANDLE_VALUE ? GFILE_E_OPEN : 0;
}

/* FUN_004c18f0 / YSF_00508060 (thiscall, retn 8: vtable [2]): OPEN_EXISTING for GENERIC_READ, FILE_SHARE_READ; overlapped, the size taken.
 * 0 / 0x80FF0009 */
int32_t file_open_read(gfile *f, const char *path, uint32_t attr)
{
    const uint32_t fl = ovl_flags(attr);
    f->flags = fl;
    const HANDLE h = C->or_open(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, fl, NULL);   /* 0x4c191d */
    f->h = h;
    if (h == INVALID_HANDLE_VALUE) return GFILE_E_OPEN;
    if (fl & GFILE_OVL) f->size = C->or_size(h, NULL);                             /* 0x4c1942 */
    return 0;
}

/* FUN_004c1960 / YSF_005080d0 (thiscall, retn 8: vtable [3]): OPEN_EXISTING for GENERIC_WRITE, no sharing — the flags kept with the
 * overlapped bit, the handle opened with the caller's flags as they came (retail: an OS index ≥ 0xB then writes through
 * WriteFileEx on a handle opened without FILE_FLAG_OVERLAPPED). 0 / 0x80FF0009 */
int32_t file_open_write(gfile *f, const char *path, uint32_t attr)
{
    f->flags = attr;
    if (*g_gfile.os_index >= 0xbu) f->flags = attr | GFILE_OVL;
    f->h = C->ow_open(path, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, attr, NULL);   /* 0x4c1991 */
    return f->h != INVALID_HANDLE_VALUE ? 0 : GFILE_E_OPEN;
}

/* FUN_004c19b0 / YSF_00508120 (thiscall: vtable [4]): open — CloseHandle, handle −1, flags and position 0 (the size kept). EAX 0, or the
 * handle (−1) when closed already */
uint32_t file_close(gfile *f)
{
    const HANDLE h = f->h;
    if (h == INVALID_HANDLE_VALUE) return (uint32_t)(uintptr_t)h;
    C->cl_close(h);                                                     /* 0x4c19be */
    f->h = INVALID_HANDLE_VALUE;
    f->flags = 0;
    f->pos = 0;
    return 0;
}

/* FUN_004c19e0 (thiscall): overlapped the position, else SetFilePointer(0, NULL, FILE_CURRENT) */
uint32_t file_tell(const gfile *f)
{
    if (f->flags & GFILE_OVL) return f->pos;
    return C->gp_seek(f->h, 0, NULL, FILE_CURRENT);                     /* 0x4c19f7 */
}

/* FUN_004c1a00 / YSF_00508150 (thiscall, retn 8: vtable [5]): overlapped — FILE_BEGIN pos = d, FILE_CURRENT pos += d, FILE_END pos =
 * GetFileSize − d (retail subtracts), any other 0x80FF000C; else SetFilePointer(d, NULL, method), INVALID_SET_FILE_POINTER
 * 0x80FF000C */
int32_t file_seek(gfile *f, int32_t d, uint32_t method)
{
    if (!(f->flags & GFILE_OVL))
        return C->sk_seek(f->h, d, NULL, method) != INVALID_SET_FILE_POINTER ? 0 : GFILE_E_SEEK;   /* 0x4c1a66 */
    if (method == FILE_BEGIN) { f->pos = (uint32_t)d; return 0; }
    if (method == FILE_CURRENT) { f->pos += (uint32_t)d; return 0; }
    if (method == FILE_END) { f->pos = C->sk_size(f->h, NULL) - (uint32_t)d; return 0; }   /* 0x4c1a3e */
    return GFILE_E_SEEK;
}

/* FUN_004c1a80 / YSF_005081d0 (stdcall, CompletionRoutine): the byte count rides back in hEvent; ERROR_HANDLE_EOF (38) → 0 (nnk.c
 * read_done is the same routine) */
VOID CALLBACK file_done(DWORD err, DWORD n, LPOVERLAPPED ov)
{
    ov->hEvent = (HANDLE)(uintptr_t)(err != ERROR_HANDLE_EOF ? n : 0);
}

/* the overlapped transfer's OVERLAPPED: zeroed, Offset the object's position */
static void ovl_at(OVERLAPPED *ov, uint32_t pos)
{
    memset(ov, 0, sizeof *ov);
    ov->Offset = pos;
}

/* FUN_004c1aa0 / YSF_005081f0 (thiscall, retn 0Ch: vtable [6]): overlapped — n clamped to size − pos (pos + n wrapping, unsigned), none:
 * *got 0; ReadFileEx at pos (failing 0x80FF000A, got untouched), the alertable wait, pos and *got += the count —; else n
 * 0: *got 0; ReadFile, *got the count read (also on a failure: then 0x80FF000A), the yield (0x4c1840). 0 */
int32_t file_read(gfile *f, void *buf, uint32_t n, uint32_t *got)
{
    if (f->flags & GFILE_OVL) {
        const uint32_t pos = f->pos;
        if (pos + n > f->size) n = f->size - pos;
        if (n) {
            OVERLAPPED ov;                                              /* var_14 */
            ovl_at(&ov, pos);
            if (!C->rd_readex(f->h, buf, n, &ov, g_gfile.done)) return GFILE_E_READ;   /* 0x4c1b17 */
            C->rd_wait(INFINITE, TRUE);                                 /* 0x4c1b25 */
            const uint32_t k = (uint32_t)(uintptr_t)ov.hEvent;
            f->pos += k;
            if (got) *got = k;
            return 0;
        }
    } else if (n) {
        DWORD k = 0;                                                    /* (retail: n's own argument slot) */
        const BOOL ok = C->rd_read(f->h, buf, n, &k, NULL);             /* 0x4c1b72 */
        if (got) *got = k;
        if (!ok) return GFILE_E_READ;
        io_yield(k);                                                    /* 0x4c1b8b */
        return 0;
    }
    if (got) *got = 0;
    return 0;
}

/* FUN_004c1ba0 / YSF_005082f0 (thiscall, retn 0Ch: vtable [7]): n 0 — *got 0 —; overlapped: WriteFileEx at pos (no clamp; failing
 * 0x80FF000A — retail's read code), the alertable wait, pos and *done += the count; else WriteFile, *done the count (also
 * on a failure: 0x80FF000B), the yield. 0 */
int32_t file_write(gfile *f, const void *buf, uint32_t n, uint32_t *done)
{
    if (!n) {
        if (done) *done = n;
        return 0;
    }
    if (f->flags & GFILE_OVL) {
        OVERLAPPED ov;                                                  /* var_14 */
        ovl_at(&ov, f->pos);
        if (!C->wr_writeex(f->h, buf, n, &ov, g_gfile.done)) return GFILE_E_READ;   /* 0x4c1bff */
        C->wr_wait(INFINITE, TRUE);                                     /* 0x4c1c0d */
        const uint32_t k = (uint32_t)(uintptr_t)ov.hEvent;
        f->pos += k;
        if (done) *done = k;
        return 0;
    }
    DWORD k = 0;
    const BOOL ok = C->wr_write(f->h, buf, n, &k, NULL);                /* 0x4c1c52 */
    if (done) *done = k;
    if (!ok) return GFILE_E_WRITE;
    io_yield(k);                                                        /* 0x4c1c77 */
    return 0;
}

/* FUN_004c1c90 / YSF_005083e0 (thiscall: vtable [8]): closed E_FAIL; FlushFileBuffers 0 / E_FAIL */
int32_t file_flush(gfile *f)
{
    if (f->h == INVALID_HANDLE_VALUE) return GFILE_E_FAIL;
    return C->fl_flush(f->h) ? 0 : GFILE_E_FAIL;                        /* 0x4c1ca1 */
}

/* FUN_004c1cc0 (thiscall): closed −1; overlapped the size taken at the open; else GetFileSize(NULL) */
uint32_t file_size(const gfile *f)
{
    if (f->h == INVALID_HANDLE_VALUE) return 0xffffffffu;
    if (f->flags & GFILE_OVL) return f->size;
    return C->gs_size(f->h, NULL);                                      /* 0x4c1cde */
}

/* FUN_004c1cf0 (cdecl): CreateFileA(path, 0, share, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL) opens (closed
 * again): AL 1, else 0 */
uint8_t gfile_exists(const char *path, uint32_t share)
{
    const HANDLE h = C->ex_open(path, 0, share, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);   /* 0x4c1d07 */
    if (h == INVALID_HANDLE_VALUE) return 0;
    C->ex_close(h);                                                     /* 0x4c1d15 */
    return 1;
}

/* FUN_004c1d30 (thiscall, retn 4): st zeroed (16 bytes); the last write time (GetFileTime, the creation / access NULL)
 * to local time (unchecked) to st: AL 1, any failure 0 */
uint8_t file_mtime(gfile *f, SYSTEMTIME *st)
{
    memset(st, 0, sizeof *st);
    FILETIME w = { 0, 0 };                                              /* var_10 */
    if (!C->wt_time(f->h, NULL, NULL, &w)) return 0;                    /* 0x4c1d5a */
    FILETIME l = { 0, 0 };                                              /* var_8 */
    C->wt_local(&w, &l);                                                /* 0x4c1d78 */
    return C->wt_sys(&l, st) ? 1 : 0;                                   /* 0x4c1d84 */
}

/* FUN_004c1da0 / YSF_00507fb0 (thiscall): the vtable written back; then as Close (0x4c19b0, inline). EAX as Close's */
uint32_t file_dtor(gfile *f)
{
    const HANDLE h = f->h;
    f->vt = g_gfile.vt;
    if (h == INVALID_HANDLE_VALUE) return (uint32_t)(uintptr_t)h;
    C->dt_close(h);                                                     /* 0x4c1db4 */
    f->h = INVALID_HANDLE_VALUE;
    f->flags = 0;
    f->pos = 0;
    return 0;
}

/* FUN_004c7740 / YSF_0050a6a0 (cdecl): the path's directories made — a copy (260 bytes, the cookie), its slashes made '\' (0x4c3640),
 * strip_name: cut after the last '\' (_mbsrchr); then each prefix up to a '\' (_mbschr from after the last one), and the
 * whole copy last: not there (GetFileAttributesA −1) → CreateDirectoryA(NULL). EAX: the last GetFileAttributesA + 1 (0:
 * CreateDirectoryA's BOOL instead) */
uint32_t path_mkdirs(const char *path, uint8_t strip_name)
{
    char p[260];                                                        /* var_108 */
    /* PORT-DEBT(mkdirs-copy, simplified, 0x4c7740): a path past 259 characters is truncated — retail's unbounded strcpy
     * into its 260-byte copy overruns the /GS cookie (__security_check_cookie's report) */
    size_t n = strlen(path);
    if (n > sizeof p - 1) n = sizeof p - 1;
    memcpy(p, path, n);
    p[n] = 0;
    path_slashes(p);                                                    /* 0x4c7770 */
    unsigned char *e = mbcs_rchr((const unsigned char *)p, '\\');       /* 0x4c777c */
    if (strip_name && e) e[1] = 0;
    unsigned char keep = 0;               /* bl: retail's stale stack byte until a separator is found (never stored back
                                           * before one) */
    uint32_t r;
    for (unsigned char *s = (unsigned char *)p;;) {
        unsigned char *q = mbcs_chr(s, '\\');                           /* 0x4c77b3 */
        if (q) {
            keep = *q;
            *q = 0;
        }
        r = C->md_attr(p) + 1u;                                         /* 0x4c77cc */
        if (!r) r = (uint32_t)C->md_mkdir(p, NULL);                     /* 0x4c77d9 */
        if (!q) break;
        *q = keep;
        s = q + 1;
    }
    return r;
}
