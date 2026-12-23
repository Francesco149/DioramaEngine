/* crt_stdio.c — VC9 libcmt streams and printf as retail reaches them (see crt_stdio.h). Ported from retail's statically
 * linked functions (all_ida.c / the asm; VAs per function); OS calls through g_crtio_calls (retail's IAT slots). */
#include "crt_stdio.h"
#include "retail_data.h"

#include <string.h>

/* ---- the default storage (the plain port build; rhost / the standalone bind retail's addresses: crt_bind_stdio.inc) ---- */
static crt_file s_iob[CRT_IOB_ENTRIES];
static crt_file **s_piob;
static int32_t s_nstream;
static crt_ioinfo *s_pioinfo[CRT_IOINFO_ARRAYS];
static int32_t s_nhandle;
/* __badioinfo (.data 0x56ce50): pipech2 0, 0 in retail's image (lowio's _alloc_osfhnd sets 10, 10 on the real entries) */
RETAIL_STATIC(0x56ce50, crt_ioinfo, s_badioinfo, ) = { -1, CRT_FTEXT, 10, { 0, 0 }, 0, { 0 }, 0, { 0, 0 }, 0, 0, 0, 0, { 0 }, 0, { 0 } };
static int32_t s_fmode, s_umaskval, s_commode, s_cflush;
static uint32_t s_enable_percent_n;
static const char *const s_nullstring = "(null)";
RETAIL_STATIC(0x53c844, const uint16_t, s_wnull, [7]) = { '(', 'n', 'u', 'l', 'l', ')', 0 };
static const uint16_t *const s_wnullstring = s_wnull;
static uint32_t s_cfltcvt_tab[10];
static intptr_t s_confh = -2, s_coninpfh = -2;   /* _confh / _coninpfh: _INVALID_HANDLE −2 until a console is opened */
crt_stdio_refs g_crtio = {
    s_iob, &s_piob, &s_nstream, s_pioinfo, &s_nhandle, &s_badioinfo, &s_fmode, &s_umaskval, &s_commode, &s_cflush,
    &s_enable_percent_n,
    NULL,   /* lookuptable: retail's .rdata 0x53c860 (88 + 72 bytes of Microsoft's table: bound, never copied into source) */
    &s_nullstring, &s_wnullstring, s_cfltcvt_tab,
    NULL,   /* lookuptrailbytes: retail's .data 0x56d310 (bound) */
    &s_confh, &s_coninpfh,
};
/* the unported callees have no plain-build default (NULL): rhost binds their retail VAs; PORT-DEBT(crt-stdio-write, stub, 0x500462): the
 * write side: _flsbuf / _write / _chsize_nolock / _mbsnb(i)cmp / wctomb_s still retail) */
crt_stdio_calls g_crtio_calls = {
    EnterCriticalSection, EnterCriticalSection, LeaveCriticalSection, LeaveCriticalSection, EnterCriticalSection,
    GetStartupInfoA, GetFileType, GetStdHandle, GetFileType, SetHandleCount,
    CloseHandle, GetLastError,
    ReadFile, ReadFile, GetLastError, MultiByteToWideChar, GetLastError, ReadFile, GetLastError, GetLastError,
    SetFilePointer, GetLastError,
    SetFilePointer, GetLastError,
    SetStdHandle, SetStdHandle,
    EnterCriticalSection, LeaveCriticalSection, EnterCriticalSection, LeaveCriticalSection,
    CreateFileA, CreateFileA, GetLastError, GetFileType, GetLastError, CloseHandle, CloseHandle, CreateFileA, GetLastError,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    DeleteCriticalSection, FlushFileBuffers, GetLastError, CloseHandle,
};

#define INUSE(f) ((f)->flag & (CRT_IOREAD | CRT_IOWRT | CRT_IORW))
#define ANYBUF(f) ((f)->flag & (CRT_IOMYBUF | CRT_IONBF | CRT_IOYOURBUF))
#define BIGBUF(f) ((f)->flag & (CRT_IOMYBUF | CRT_IOYOURBUF))

/* FUN_004f8b30 / YSF_005301cc (__initstdio): _nstream (0 → 512, at least 20), __piob = _calloc_crt(_nstream, 4) (fallback 20), its first
 * 20 entries = &_iob[i]; _iob[0..2]._file = −2 where the lowio handle is −1 / −2 / 0. Returns 0 or _RT_STDIOINIT (26). */
int32_t crt_initstdio(void)
{
    if (*g_crtio.nstream == 0) *g_crtio.nstream = 512;
    else if (*g_crtio.nstream < CRT_IOB_ENTRIES) *g_crtio.nstream = CRT_IOB_ENTRIES;
    *g_crtio.piob = crt_calloc_crt((uint32_t)*g_crtio.nstream, 4);
    if (*g_crtio.piob == NULL) {
        *g_crtio.nstream = CRT_IOB_ENTRIES;
        *g_crtio.piob = crt_calloc_crt(CRT_IOB_ENTRIES, 4);
        if (*g_crtio.piob == NULL) return 26;
    }
    for (int32_t i = 0; i < CRT_IOB_ENTRIES; ++i) (*g_crtio.piob)[i] = &g_crtio.iob[i];
    for (int32_t i = 0; i < 3; ++i) {
        intptr_t h = g_crtio.pioinfo[0][i].osfhnd;   /* _osfhnd(i): pioinfo[i >> 5] + (i & 31) */
        if (h == -1 || h == -2 || h == 0) g_crtio.iob[i].file = -2;
    }
    return 0;
}

/* FUN_004f8c01 / YSF_0053029d (_lock_file): an _iob stream takes lock _STREAM_LOCKS + index (and sets _IOLOCKED), any other its _FILEX
 * critical section */
void crt_lock_file(crt_file *f)
{
    if (f < g_crtio.iob || f > &g_crtio.iob[CRT_IOB_ENTRIES - 1]) {
        g_crtio_calls.lf_enter(&((crt_filex *)f)->lock);
    } else {
        crt_lock(CRT_STREAM_LOCKS + (int32_t)(f - g_crtio.iob));
        f->flag |= CRT_IOLOCKED;
    }
}

/* FUN_004f8c42 / YSF_005302de (_lock_file2) */
void crt_lock_file2(int32_t i, crt_file *f)
{
    if (i >= CRT_IOB_ENTRIES) {
        g_crtio_calls.lf2_enter(&((crt_filex *)f)->lock);
    } else {
        crt_lock(CRT_STREAM_LOCKS + i);
        f->flag |= CRT_IOLOCKED;
    }
}

/* FUN_004f8c74 / YSF_00530310 (_unlock_file) */
void crt_unlock_file(crt_file *f)
{
    if (f < g_crtio.iob || f > &g_crtio.iob[CRT_IOB_ENTRIES - 1]) {
        g_crtio_calls.uf_leave(&((crt_filex *)f)->lock);
    } else {
        f->flag &= ~CRT_IOLOCKED;
        crt_unlock(CRT_STREAM_LOCKS + (int32_t)(f - g_crtio.iob));
    }
}

/* FUN_004f8cb0 / YSF_0053034c (_unlock_file2) */
void crt_unlock_file2(int32_t i, crt_file *f)
{
    if (i >= CRT_IOB_ENTRIES) {
        g_crtio_calls.uf2_leave(&((crt_filex *)f)->lock);
    } else {
        f->flag &= ~CRT_IOLOCKED;
        crt_unlock(CRT_STREAM_LOCKS + i);
    }
}

/* FUN_005049c2 / YSF_005375d0 (_fileno) */
int32_t crt_fileno(crt_file *f)
{
    if (f == NULL) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return -1;
    }
    return f->file;
}

/* FUN_00504dd7 / YSF_00537633 (_flush): a write stream's pending bytes through _write (a short write: _IOERR, −1); a read+write stream
 * drops _IOWRT after; the buffer emptied either way */
int32_t crt_flush(crt_file *f)
{
    int32_t r = 0;
    if ((f->flag & (CRT_IOREAD | CRT_IOWRT)) == CRT_IOWRT && BIGBUF(f)) {
        int32_t n = (int32_t)(f->ptr - f->base);
        if (n > 0) {
            char *base = f->base;
            if (g_crtio_calls.fl_write(crt_fileno(f), base, (uint32_t)n) == n) {
                if (f->flag & CRT_IORW) f->flag &= ~CRT_IOWRT;
            } else {
                f->flag |= CRT_IOERR;
                r = -1;
            }
        }
    }
    f->cnt = 0;
    f->ptr = f->base;
    return r;
}

/* FUN_00505126 / YSF_00537602 (_freebuf): an in-use stream's own buffer (_IOMYBUF) freed, the buffer fields cleared */
void crt_freebuf(crt_file *f)
{
    if (INUSE(f) && (f->flag & CRT_IOMYBUF)) {
        crt_free(f->base);
        f->flag &= ~(CRT_IOMYBUF | CRT_IOSETVBUF);
        f->ptr = NULL;
        f->base = NULL;
        f->cnt = 0;
    }
}

/* FUN_004f8e3f / YSF_0052fdd7 (_fclose_nolock) */
int32_t crt_fclose_nolock(crt_file *f)
{
    int32_t r = -1;
    if (f == NULL) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return -1;
    }
    if (INUSE(f)) {
        r = crt_flush(f);
        crt_freebuf(f);
        if (crt_close(crt_fileno(f)) < 0) {
            r = -1;
        } else if (f->tmpfname != NULL) {
            crt_free(f->tmpfname);
            f->tmpfname = NULL;
        }
    }
    f->flag = 0;
    return r;
}

/* FUN_004f8eb6 / YSF_0052fe4e (fclose): a string stream only cleared (EOF); else under the stream lock */
int32_t crt_fclose(crt_file *f)
{
    int32_t r = -1;
    if (f == NULL) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return -1;
    }
    if (f->flag & CRT_IOSTRG) {
        f->flag = 0;
    } else {
        crt_lock_file(f);
        r = crt_fclose_nolock(f);
        crt_unlock_file(f);
    }
    return r;
}

/* FUN_00504e3f / YSF_0053769b (_fflush_nolock): NULL = every write stream (_flsall(FFLUSHNULL)); else _flush, then _commit for a
 * "c" (_IOCOMMIT) stream */
int32_t crt_fflush_nolock(crt_file *f)
{
    if (f == NULL) return crt_flsall(0);
    if (crt_flush(f) != 0) return -1;
    if (f->flag & CRT_IOCOMMIT) return crt_commit(crt_fileno(f)) != 0 ? -1 : 0;
    return 0;
}

/* FUN_00504e87 / YSF_005376e3 (_flsall): under _IOB_SCAN_LOCK, every in-use __piob stream under its lock (_lock_file2): FLUSHALL (1)
 * flushes each, returns how many succeeded; FFLUSHNULL (0) flushes the write streams, returns −1 if one failed
 * (retail's __try / __finally unlocks; PORT-DEBT(crt-seh)) */
int32_t crt_flsall(int32_t flushflag)
{
    int32_t count = 0, err = 0;
    crt_lock(CRT_IOB_SCAN_LOCK);
    for (int32_t i = 0; i < *g_crtio.nstream; i++) {
        crt_file *f = (*g_crtio.piob)[i];
        if (f == NULL || !INUSE(f)) continue;
        crt_lock_file2(i, f);
        int32_t flag = (*g_crtio.piob)[i]->flag;
        if (flag & (CRT_IOREAD | CRT_IOWRT | CRT_IORW)) {
            if (flushflag == 1) {
                if (crt_fflush_nolock((*g_crtio.piob)[i]) != -1) count++;
            } else if (flushflag == 0 && (flag & CRT_IOWRT)) {
                if (crt_fflush_nolock((*g_crtio.piob)[i]) == -1) err = -1;
            }
        }
        crt_unlock_file2(i, (*g_crtio.piob)[i]);
    }
    crt_unlock(CRT_IOB_SCAN_LOCK);
    return flushflag == 1 ? count : err;
}

/* FUN_00504fb4 / YSF_005377bd (_flushall) */
int32_t crt_flushall(void) { return crt_flsall(1); }

/* FUN_00504d38 / YSF_00537aea (_fcloseall): under _IOB_SCAN_LOCK, the streams from 3 on: the in-use ones fclose'd (counted); a _FILEX
 * slot (≥ 20) loses its lock and block either way */
int32_t crt_fcloseall(void)
{
    int32_t count = 0;
    crt_lock(CRT_IOB_SCAN_LOCK);
    for (int32_t i = 3; i < *g_crtio.nstream; i++) {
        crt_file *f = (*g_crtio.piob)[i];
        if (f == NULL) continue;
        if (INUSE(f) && crt_fclose(f) != -1) count++;
        if (i >= CRT_IOB_ENTRIES) {
            g_crtio_calls.ca_delete(&((crt_filex *)(*g_crtio.piob)[i])->lock);
            crt_free((*g_crtio.piob)[i]);
            (*g_crtio.piob)[i] = NULL;
        }
    }
    crt_unlock(CRT_IOB_SCAN_LOCK);
    return count;
}

/* FUN_004f8be1 / YSF_0053027d (_endstdio, the __xp pre-terminator 0x52b610): _flushall; in a returning exit (_exitflag: _cexit) also
 * _fcloseall; __piob freed */
void crt_endstdio(void)
{
    crt_flushall();
    if (*g_crt.exitflag_tmp) crt_fcloseall();
    crt_free(*g_crtio.piob);
}

/* FUN_00505420 / YSF_005371da (_getstream): under _IOB_SCAN_LOCK the first __piob slot not in use and not locked (its lock taken: the
 * _iob ones through _lock_file2 after _mtinitlocknum for 3..19), or the first empty slot gets a new _FILEX (its lock
 * initialized and entered); the stream returned locked, reset (_IOLOCKED kept, _file −1). NULL: none free. */
crt_file *crt_getstream(void)
{
    crt_file *r = NULL;
    crt_file **piob = *g_crtio.piob;
    crt_lock(CRT_IOB_SCAN_LOCK);
    for (int32_t i = 0; i < *g_crtio.nstream; ++i) {
        if (piob[i] == NULL) {
            piob[i] = crt_malloc_crt(sizeof(crt_filex));
            if (piob[i] != NULL) {
                if (crt_init_critsec(&((crt_filex *)piob[i])->lock, 4000)) {
                    g_crtio_calls.gs_enter(&((crt_filex *)piob[i])->lock);
                    r = piob[i];
                    r->flag = 0;
                } else {
                    crt_free(piob[i]);
                    piob[i] = NULL;
                }
            }
            break;
        }
        if (!INUSE(piob[i]) && !(piob[i]->flag & CRT_IOLOCKED)) {
            if ((uint32_t)(i - 3) <= 0x10 && !crt_mtinitlocknum(CRT_STREAM_LOCKS + i)) break;
            crt_lock_file2(i, piob[i]);
            if (!INUSE(piob[i])) {
                r = piob[i];
                break;
            }
            crt_unlock_file2(i, piob[i]);
        }
    }
    if (r != NULL) {
        r->flag &= CRT_IOLOCKED;
        r->cnt = 0;
        r->base = NULL;
        r->ptr = NULL;
        r->tmpfname = NULL;
        r->file = -1;
    }
    crt_unlock(CRT_IOB_SCAN_LOCK);
    return r;
}

/* FUN_00505157 / YSF_00536f11 (_openfile): the mode string → _open flags + stream flags (r / w / a, then + b t c n S R T D N, ","
 * ccs=UTF-8 / UTF-16LE / UNICODE), _sopen_s(…, _S_IREAD | _S_IWRITE), ++_cflush, the stream filled. NULL + EINVAL on
 * a bad mode. */
crt_file *crt_openfile(const char *name, const char *mode, int32_t shflag, crt_file *f)
{
    const crt_stdio_calls *c = &g_crtio_calls;
    int32_t modeflag, streamflag = *g_crtio.commode, commodeset = 0, scanset = 0, encoding = 0, whileflag = 1, fh = 0;
    while (*mode == ' ') ++mode;
    switch (*mode) {
    case 'r':
        modeflag = CRT_O_RDONLY;
        streamflag |= CRT_IOREAD;
        break;
    case 'w':
        modeflag = CRT_O_WRONLY | CRT_O_CREAT | CRT_O_TRUNC;
        streamflag |= CRT_IOWRT;
        break;
    case 'a':
        modeflag = CRT_O_WRONLY | CRT_O_CREAT | CRT_O_APPEND;
        streamflag |= CRT_IOWRT;
        break;
    default:
        goto einval;
    }
    while (*++mode && whileflag) {
        switch (*mode) {
        case ' ': break;
        case '+':
            if (modeflag & CRT_O_RDWR) {
                whileflag = 0;
            } else {
                modeflag = (modeflag & ~(CRT_O_RDONLY | CRT_O_WRONLY)) | CRT_O_RDWR;
                streamflag = (streamflag & ~(CRT_IOREAD | CRT_IOWRT | CRT_IORW)) | CRT_IORW;
            }
            break;
        case 'b':
            if (modeflag & (CRT_O_TEXT | CRT_O_BINARY)) whileflag = 0;
            else modeflag |= CRT_O_BINARY;
            break;
        case 't':
            if (modeflag & (CRT_O_TEXT | CRT_O_BINARY)) whileflag = 0;
            else modeflag |= CRT_O_TEXT;
            break;
        case 'c':
            if (commodeset) whileflag = 0;
            else { commodeset = 1; streamflag |= CRT_IOCOMMIT; }
            break;
        case 'n':
            if (commodeset) whileflag = 0;
            else { commodeset = 1; streamflag &= ~CRT_IOCOMMIT; }
            break;
        case 'S':
            if (scanset) whileflag = 0;
            else { scanset = 1; modeflag |= CRT_O_SEQUENTIAL; }
            break;
        case 'R':
            if (scanset) whileflag = 0;
            else { scanset = 1; modeflag |= CRT_O_RANDOM; }
            break;
        case 'T':
            if (modeflag & CRT_O_SHORT_LIVED) whileflag = 0;
            else modeflag |= CRT_O_SHORT_LIVED;
            break;
        case 'D':
            if (modeflag & CRT_O_TEMPORARY) whileflag = 0;
            else modeflag |= CRT_O_TEMPORARY;
            break;
        case 'N': modeflag |= CRT_O_NOINHERIT; break;
        case ',':
            encoding = 1;
            whileflag = 0;
            break;
        default:
            goto einval;
        }
    }
    if (encoding) {
        while (*mode == ' ') ++mode;
        if (c->of_ccs("ccs", mode, 3) != 0) goto einval;
        mode += 3;
        while (*mode == ' ') ++mode;
        if (*mode != '=') goto einval;
        do ++mode; while (*mode == ' ');
        if (c->of_utf8(mode, "UTF-8", 5) == 0) {
            mode += 5;
            modeflag |= CRT_O_U8TEXT;
        } else if (c->of_utf16(mode, "UTF-16LE", 8) == 0) {
            mode += 8;
            modeflag |= CRT_O_U16TEXT;
        } else if (c->of_unicode(mode, "UNICODE", 7) == 0) {
            mode += 7;
            modeflag |= CRT_O_WTEXT;
        } else {
            goto einval;
        }
    }
    while (*mode == ' ') ++mode;
    if (*mode != 0) goto einval;
    if (crt_sopen_s(&fh, name, modeflag, shflag, 0x180) != 0) return NULL;   /* _S_IREAD | _S_IWRITE */
    ++*g_crtio.cflush;
    f->flag = streamflag;
    f->cnt = 0;
    f->ptr = NULL;
    f->base = NULL;
    f->tmpfname = NULL;
    f->file = fh;
    return f;
einval:
    *crt_errno() = CRT_EINVAL;
    crt_invalid_parameter();
    return NULL;
}

/* FUN_004f8f32 / YSF_0052fcfc (_fsopen): an empty name → EINVAL without the invalid-parameter report (inside retail's __try: the
 * __finally still unlocks the stream it took); no free stream → EMFILE */
crt_file *crt_fsopen(const char *name, const char *mode, int32_t shflag)
{
    if (name == NULL || mode == NULL || *mode == 0) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return NULL;
    }
    crt_file *f = crt_getstream();
    if (f == NULL) {
        *crt_errno() = CRT_EMFILE;
        return NULL;
    }
    crt_file *r;
    if (*name == 0) {
        *crt_errno() = CRT_EINVAL;
        r = NULL;
    } else {
        r = crt_openfile(name, mode, shflag, f);
    }
    crt_unlock_file(f);
    return r;
}

/* FUN_004f8ff6 / YSF_0052fdc0 (fopen): _fsopen(name, mode, _SH_DENYNO) */
crt_file *crt_fopen(const char *name, const char *mode)
{
    return crt_fsopen(name, mode, 0x40);
}

/* FUN_00519acc / YSF_005402e9 (_getbuf): ++_cflush; a 4 KB _malloc_crt buffer (_IOMYBUF), or the 2-byte _charbuf (_IONBF) */
void crt_getbuf(crt_file *f)
{
    ++*g_crtio.cflush;
    f->base = crt_malloc_crt(CRT_INTERNAL_BUFSIZ);
    if (f->base != NULL) {
        f->flag |= CRT_IOMYBUF;
        f->bufsiz = CRT_INTERNAL_BUFSIZ;
    } else {
        f->flag |= CRT_IONBF;
        f->base = (char *)&f->charbuf;
        f->bufsiz = 2;
    }
    f->ptr = f->base;
    f->cnt = 0;
}

/* FUN_005127ab / YSF_0053e1dc (_filbuf): refill through _read (EOF: _IOEOF, error: _IOERR, both −1); text + FEOFLAG on a read-only
 * stream: _IOCTRLZ; a 512-byte own buffer (after fseek) grows back to 4 KB; the first byte returned */
int32_t crt_filbuf(crt_file *f)
{
    if (f == NULL) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return -1;
    }
    if (!INUSE(f) || (f->flag & CRT_IOSTRG)) return -1;
    if (f->flag & CRT_IOWRT) {
        f->flag |= CRT_IOERR;
        return -1;
    }
    f->flag |= CRT_IOREAD;
    if (!ANYBUF(f)) crt_getbuf(f);
    else f->ptr = f->base;
    int32_t bufsiz = f->bufsiz;
    char *base = f->base;
    f->cnt = crt_read(crt_fileno(f), base, (uint32_t)bufsiz);
    if (f->cnt == 0 || f->cnt == -1) {
        f->flag |= f->cnt ? CRT_IOERR : CRT_IOEOF;
        f->cnt = 0;
        return -1;
    }
    if (!(f->flag & (CRT_IOWRT | CRT_IORW)) &&
        (crt_pioinfo_safe(crt_fileno(f))->osfile & (CRT_FTEXT | CRT_FEOFLAG)) == (CRT_FTEXT | CRT_FEOFLAG))
        f->flag |= CRT_IOCTRLZ;
    if (f->bufsiz == CRT_SMALL_BUFSIZ && (f->flag & CRT_IOMYBUF) && !(f->flag & CRT_IOSETVBUF)) f->bufsiz = CRT_INTERNAL_BUFSIZ;
    f->cnt--;
    return (uint8_t)*f->ptr++;
}

/* FUN_004fd4c6 / YSF_005330a8 (_fread_nolock_s): from the buffer, whole multiples of the buffer size straight through _read, the rest
 * through _filbuf; bufsize SIZE_MAX (fread) = unchecked; a too-small buffer: zero-filled, ERANGE, 0 */
uint32_t crt_fread_nolock_s(void *buf, uint32_t bufsize, uint32_t esize, uint32_t n, crt_file *f)
{
    if (esize == 0 || n == 0) return 0;
    if (buf == NULL) goto einval;
    if (f == NULL || n > 0xffffffffu / esize) {
        if (bufsize != 0xffffffffu) memset(buf, 0, bufsize);
        if (f == NULL || n > 0xffffffffu / esize) goto einval;
    }
    char *data = buf;
    uint32_t datasize = bufsize, total = esize * n, count = total;
    uint32_t streambufsize = ANYBUF(f) ? (uint32_t)f->bufsiz : CRT_INTERNAL_BUFSIZ;
    while (count != 0) {
        if (ANYBUF(f) && f->cnt != 0) {
            if (f->cnt < 0) {
                f->flag |= CRT_IOERR;
                return (total - count) / esize;
            }
            uint32_t nb = count < (uint32_t)f->cnt ? count : (uint32_t)f->cnt;
            if (nb > datasize) goto erange_fill;
            crt_memcpy_s(data, datasize, f->ptr, nb);
            count -= nb;
            f->cnt -= (int32_t)nb;
            f->ptr += nb;
            data += nb;
            datasize -= nb;
        } else if (count >= streambufsize) {
            uint32_t nb;
            if (streambufsize) nb = count > 0x7fffffffu ? 0x7fffffffu - 0x7fffffffu % streambufsize : count - count % streambufsize;
            else nb = count > 0x7fffffffu ? 0x7fffffffu : count;
            if (nb > datasize) goto erange_fill;
            int32_t nr = crt_read(crt_fileno(f), data, nb);
            if (nr == 0) {
                f->flag |= CRT_IOEOF;
                return (total - count) / esize;
            }
            if (nr == -1) {
                f->flag |= CRT_IOERR;
                return (total - count) / esize;
            }
            count -= (uint32_t)nr;
            data += nr;
            datasize -= (uint32_t)nr;
        } else {
            int32_t ch = crt_filbuf(f);
            if (ch == -1) return (total - count) / esize;
            if (datasize == 0) goto erange_fill;
            *data++ = (char)ch;
            --count;
            --datasize;
            streambufsize = (uint32_t)f->bufsiz;
        }
    }
    return n;
erange_fill:
    if (bufsize != 0xffffffffu) memset(buf, 0, bufsize);
    *crt_errno() = CRT_ERANGE;
    crt_invalid_parameter();
    return 0;
einval:
    *crt_errno() = CRT_EINVAL;
    crt_invalid_parameter();
    return 0;
}

/* FUN_004fd6ed / YSF_005332b2 (fread_s) */
uint32_t crt_fread_s(void *buf, uint32_t bufsize, uint32_t esize, uint32_t n, crt_file *f)
{
    if (esize == 0 || n == 0) return 0;
    if (f == NULL) {
        if (bufsize != 0xffffffffu) memset(buf, 0, bufsize);
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return 0;
    }
    crt_lock_file(f);
    uint32_t r = crt_fread_nolock_s(buf, bufsize, esize, n, f);
    crt_unlock_file(f);
    return r;
}

/* FUN_004fd783 / YSF_00533348 (fread): fread_s(buf, SIZE_MAX, …) — the Vorbis read callback (0x4ee070 jmp) */
uint32_t crt_fread(void *buf, uint32_t esize, uint32_t n, crt_file *f)
{
    return crt_fread_s(buf, 0xffffffffu, esize, n, f);
}

/* FUN_004fd8af / YSF_00533474 (_ftell_nolock): the handle's position less what the buffer still holds; text mode counts each LF of
 * the buffer twice (its CR), past the end the ^Z, otherwise the CR the look-ahead consumed (FCRLF) */
int32_t crt_ftell_nolock(crt_file *f)
{
    if (f == NULL) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return -1;
    }
    int32_t fh = crt_fileno(f);
    if (f->cnt < 0) f->cnt = 0;
    int32_t filepos = crt_lseek(fh, 0, FILE_CURRENT);
    if (filepos < 0) return -1;
    if (!BIGBUF(f)) return filepos - f->cnt;
    uint32_t offset = (uint32_t)(f->ptr - f->base);
    if (f->flag & (CRT_IOWRT | CRT_IOREAD)) {
        if (crt_pioinfo(fh)->osfile & CRT_FTEXT)
            for (const char *p = f->base; p < f->ptr; ++p)
                if (*p == '\n') ++offset;
    } else if (!(f->flag & CRT_IORW)) {
        *crt_errno() = CRT_EINVAL;
        return -1;
    }
    if (filepos == 0) return (int32_t)offset;
    if (f->flag & CRT_IOREAD) {
        if (f->cnt == 0) {
            offset = 0;
        } else {
            uint32_t rdcnt = (uint32_t)f->cnt + (uint32_t)(f->ptr - f->base);
            if (crt_pioinfo(fh)->osfile & CRT_FTEXT) {
                if (crt_lseek(fh, 0, FILE_END) == filepos) {
                    const char *end = f->base + rdcnt;   /* the bound is taken before the loop grows rdcnt */
                    for (const char *p = f->base; p < end; ++p)
                        if (*p == '\n') ++rdcnt;
                    if (f->flag & CRT_IOCTRLZ) ++rdcnt;
                } else {
                    if (crt_lseek(fh, filepos, FILE_BEGIN) < 0) return -1;
                    if (rdcnt <= CRT_SMALL_BUFSIZ && (f->flag & CRT_IOMYBUF) && !(f->flag & CRT_IOSETVBUF)) rdcnt = CRT_SMALL_BUFSIZ;
                    else rdcnt = (uint32_t)f->bufsiz;
                    if (crt_pioinfo(fh)->osfile & CRT_FCRLF) ++rdcnt;
                }
            }
            filepos -= (int32_t)rdcnt;
        }
    }
    return filepos + (int32_t)offset;
}

/* FUN_004fda4c / YSF_00533611 (ftell) — the Vorbis tell callback (0x4ee0b0 jmp) */
int32_t crt_ftell(crt_file *f)
{
    if (f == NULL) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return -1;
    }
    crt_lock_file(f);
    int32_t r = crt_ftell_nolock(f);
    crt_unlock_file(f);
    return r;
}

/* FUN_004fd7a0 / YSF_00533365 (_fseek_nolock): SEEK_CUR made absolute through _ftell_nolock, the buffer flushed / dropped, a read+write
 * stream back to neither direction, an own read buffer shrunk to 512 bytes (_filbuf grows it again) */
int32_t crt_fseek_nolock(crt_file *f, int32_t off, int32_t whence)
{
    if (!INUSE(f)) {
        *crt_errno() = CRT_EINVAL;
        return -1;
    }
    f->flag &= ~CRT_IOEOF;
    if (whence == SEEK_CUR) {
        off += crt_ftell_nolock(f);
        whence = SEEK_SET;
    }
    crt_flush(f);
    if (f->flag & CRT_IORW) f->flag &= ~(CRT_IOWRT | CRT_IOREAD);
    else if ((f->flag & CRT_IOREAD) && (f->flag & CRT_IOMYBUF) && !(f->flag & CRT_IOSETVBUF)) f->bufsiz = CRT_SMALL_BUFSIZ;
    return crt_lseek(crt_fileno(f), off, (uint32_t)whence) == -1 ? -1 : 0;
}

/* FUN_004fd82a / YSF_005333ef (fseek) — the Vorbis seek callback (0x4ee080 → its call at 0x4ee08f) */
int32_t crt_fseek(crt_file *f, int32_t off, int32_t whence)
{
    if (f == NULL || (uint32_t)whence > 2) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return -1;
    }
    crt_lock_file(f);
    int32_t r = crt_fseek_nolock(f, off, whence);
    crt_unlock_file(f);
    return r;
}

/* ================================ printf ================================ */

/* FUN_005005c6 (write_char): a counting-only string stream (_IOSTRG, no base: _vscprintf) just counts; else the byte
 * into the buffer, or _flsbuf when the count runs out; *pnum −1 on failure */
void crt_write_char(int32_t ch, crt_file *f, int32_t *pnum)
{
    if (!(f->flag & CRT_IOSTRG) || f->base != NULL) {
        int32_t r;
        if (--f->cnt < 0) {
            r = g_crtio_calls.wc_flsbuf((int8_t)ch, f);
        } else {
            *f->ptr++ = (char)ch;
            r = (uint8_t)ch;
        }
        if (r == -1) {
            *pnum |= -1;
            return;
        }
    }
    ++*pnum;
}

/* FUN_005005f9 (write_multi_char) */
void crt_write_multi_char(int32_t ch, int32_t n, crt_file *f, int32_t *pnum)
{
    while (n > 0) {
        --n;
        crt_write_char(ch, f, pnum);
        if (*pnum == -1) break;
    }
}

/* FUN_0050061f (write_string): byte by byte; an EILSEQ failure writes '?' instead and goes on */
void crt_write_string(const char *s, int32_t n, crt_file *f, int32_t *pnum)
{
    if ((f->flag & CRT_IOSTRG) && f->base == NULL) {
        *pnum += n;
        return;
    }
    while (n > 0) {
        --n;
        crt_write_char(*s, f, pnum);
        ++s;
        if (*pnum == -1) {
            if (*crt_errno() != 42) return;   /* EILSEQ */
            crt_write_char('?', f, pnum);
        }
    }
}

/* FUN_004f87c9 (_get_printf_count_output): %n enabled = __enable_percent_n == (__security_cookie | 1) */
int32_t crt_get_printf_count_output(void)
{
    return *g_crtio.enable_percent_n == (*g_crt.security_cookie | 1);
}

/* output.c's flags / states */
enum { FL_SIGN = 0x1, FL_SIGNSP = 0x2, FL_LEFT = 0x4, FL_LEADZERO = 0x8, FL_LONG = 0x10, FL_SHORT = 0x20, FL_SIGNED = 0x40,
       FL_ALTERNATE = 0x80, FL_NEGATIVE = 0x100, FL_FORCEOCTAL = 0x200, FL_LONGDOUBLE = 0x400, FL_WIDECHAR = 0x800,
       FL_LONGLONG = 0x1000, FL_I64 = 0x8000 };
enum { ST_NORMAL, ST_PERCENT, ST_FLAG, ST_WIDTH, ST_DOT, ST_PRECIS, ST_SIZE, ST_TYPE };
#define OL_BUFFERSIZE 512
#define OL_CVTBUFSIZE 349

typedef void (*cfltcvt_fn)(const uint32_t *dbl, char *buf, uint32_t size, int32_t ch, int32_t prec, int32_t caps,
                           const crt_localeinfo *loc);
typedef void (*cvtfix_fn)(char *buf, const crt_localeinfo *loc);

/* FUN_005006a6 (_output_l): the printf engine (ANSI, no positional args). The format walks retail's state table
 * (.rdata 0x53c860); conversions d i u o x X p c C s S Z n e E f g G a A, sizes h l ll w I I32 I64; the float ones
 * through _cfltcvt_tab[6] (_cfltcvt_l) / [9] (_forcdecpt_l, '#' with precision 0) / [8] (_cropzeros_l, %g without '#'),
 * each decoded first (their bodies: crt_fltcvt.c, rows in rh_msvccrt_rows.h; the game's only float formats are "%0.8f"
 * (0x4cb410, the shutdown's ini write) and a debug "MoveRatio:%f" (0x4026f0)). A stream argument (not _IOSTRG)
 * must be ANSI-mode lowio. Returns the chars written, −1 on a write failure; EINVAL −1 for a NULL stream / format or a
 * lead byte ending the format; a disabled %n (the default) is EINVAL −1 too. */
int32_t crt_output_l(crt_file *f, const char *format, const crt_localeinfo *plocinfo, const uint32_t *args)
{
    crt_locupd lu;
    char buffer[OL_BUFFERSIZE];   /* MbCh[511] + the last byte (the digit loop's end) */
    char prefix[2];
    char mbbuf[6];
    int32_t charsout = 0, hexadd = 0, flags = 0, fldwidth = 0, precision = 0, prefixlen = 0, textlen = 0, capexp = 0;
    int32_t no_output = 0, bufferiswide = 0, state = ST_NORMAL;
    char *text = buffer;
    char *heapbuf = NULL;
    const uint8_t *fmt = (const uint8_t *)format;
    crt_locale_update(&lu, plocinfo);
    if (f == NULL) goto einval;
    if (!(f->flag & CRT_IOSTRG)) {
        int32_t fh = crt_fileno(f);
        if ((crt_pioinfo_safe(fh)->textmode & 0x7f) != 0 || (crt_pioinfo_safe(fh)->textmode & 0x80)) goto einval;
    }
    if (fmt == NULL) goto einval;
    uint8_t ch = *fmt;
    while (ch != 0) {
        ++fmt;
        if (charsout < 0) break;
        int32_t cls = (uint8_t)(ch - 0x20) > 0x58 ? 0 : (int8_t)g_crtio.lookuptable[(int8_t)ch - 0x20] & 0xf;
        state = (int8_t)g_crtio.lookuptable[cls * 8 + state] >> 4;
        switch (state) {
        case ST_NORMAL:
        normal_state:
            bufferiswide = 0;
            if (crt_isleadbyte_l(ch, &lu.loc)) {
                crt_write_char(ch, f, &charsout);
                ch = *fmt++;
                if (ch == 0) goto einval;
            }
            crt_write_char(ch, f, &charsout);
            break;
        case ST_PERCENT:
            precision = -1;
            capexp = 0;
            no_output = 0;
            fldwidth = 0;
            prefixlen = 0;
            flags = 0;
            bufferiswide = 0;
            break;
        case ST_FLAG:
            switch (ch) {
            case ' ': flags |= FL_SIGNSP; break;
            case '#': flags |= FL_ALTERNATE; break;
            case '+': flags |= FL_SIGN; break;
            case '-': flags |= FL_LEFT; break;
            case '0': flags |= FL_LEADZERO; break;
            default: break;
            }
            break;
        case ST_WIDTH:
            if (ch == '*') {
                fldwidth = (int32_t)*args++;
                if (fldwidth < 0) {
                    flags |= FL_LEFT;
                    fldwidth = -fldwidth;
                }
            } else {
                fldwidth = fldwidth * 10 + (int8_t)ch - '0';
            }
            break;
        case ST_DOT:
            precision = 0;
            break;
        case ST_PRECIS:
            if (ch == '*') {
                precision = (int32_t)*args++;
                if (precision < 0) precision = -1;
            } else {
                precision = precision * 10 + (int8_t)ch - '0';
            }
            break;
        case ST_SIZE:
            switch (ch) {
            case 'I':
                if (fmt[0] == '6' && fmt[1] == '4') {
                    flags |= FL_I64;
                    fmt += 2;
                } else if (fmt[0] == '3' && fmt[1] == '2') {
                    flags &= ~FL_I64;
                    fmt += 2;
                } else if (fmt[0] != 'd' && fmt[0] != 'i' && fmt[0] != 'o' && fmt[0] != 'u' && fmt[0] != 'x' && fmt[0] != 'X') {
                    state = ST_NORMAL;
                    goto normal_state;
                }
                break;
            case 'h': flags |= FL_SHORT; break;
            case 'l':
                if (*fmt == 'l') {
                    ++fmt;
                    flags |= FL_LONGLONG;
                } else {
                    flags |= FL_LONG;
                }
                break;
            case 'w': flags |= FL_WIDECHAR; break;
            default: break;
            }
            break;
        case ST_TYPE: {
            uint32_t radix = 0;
            int is_int = 0;
            switch (ch) {
            case 'C':
                if (!(flags & (FL_SHORT | FL_LONG | FL_WIDECHAR))) flags |= FL_WIDECHAR;
                /* fallthrough */
            case 'c':
                if (flags & (FL_LONG | FL_WIDECHAR)) {
                    uint16_t wc = (uint16_t)*args++;
                    if (g_crtio_calls.ol_wctomb_c(&textlen, buffer, OL_BUFFERSIZE, wc) != 0) no_output = 1;
                } else {
                    buffer[0] = (char)*args++;
                    textlen = 1;
                }
                text = buffer;
                break;
            case 'Z': {
                const int16_t *ps = (const int16_t *)CRT_P(*args++);
                if (ps != NULL && *(char *const *)(ps + 2) != NULL) {
                    text = *(char *const *)(ps + 2);
                    textlen = ps[0];
                    if (flags & FL_WIDECHAR) {
                        textlen /= 2;
                        bufferiswide = 1;
                    } else {
                        bufferiswide = 0;
                    }
                } else {
                    text = (char *)*g_crtio.nullstring;
                    textlen = (int32_t)crt_strlen(text);
                }
                break;
            }
            case 'S':
                if (!(flags & (FL_SHORT | FL_LONG | FL_WIDECHAR))) flags |= FL_WIDECHAR;
                /* fallthrough */
            case 's': {
                int32_t i = precision == -1 ? 0x7fffffff : precision;
                text = (char *)CRT_P(*args++);
                if (flags & (FL_LONG | FL_WIDECHAR)) {
                    if (text == NULL) text = (char *)*g_crtio.wnullstring;
                    bufferiswide = 1;
                    const uint16_t *p = (const uint16_t *)text;
                    while (i != 0) {
                        --i;
                        if (*p == 0) break;
                        ++p;
                    }
                    textlen = (int32_t)(p - (const uint16_t *)text);
                } else {
                    if (text == NULL) text = (char *)*g_crtio.nullstring;
                    const char *p = text;
                    while (i != 0) {
                        --i;
                        if (*p == 0) break;
                        ++p;
                    }
                    textlen = (int32_t)(p - text);
                }
                break;
            }
            case 'n': {
                void *p = CRT_P(*args++);
                if (!crt_get_printf_count_output()) goto einval;
                if (flags & FL_SHORT) *(int16_t *)p = (int16_t)charsout;
                else *(int32_t *)p = charsout;
                no_output = 1;
                break;
            }
            case 'E':
            case 'G':
            case 'A':
                capexp = 1;
                ch = (uint8_t)(ch + ('a' - 'A'));
                /* fallthrough */
            case 'e':
            case 'f':
            case 'g':
            case 'a': {
                uint32_t bufsize = OL_BUFFERSIZE;
                flags |= FL_SIGNED;
                text = buffer;
                if (precision < 0) {
                    precision = 6;
                } else if (precision == 0) {
                    precision = ch == 'g';
                } else {
                    if (precision > OL_BUFFERSIZE) precision = OL_BUFFERSIZE;
                    if (precision > OL_BUFFERSIZE - OL_CVTBUFSIZE) {
                        heapbuf = crt_malloc_crt((uint32_t)(precision + OL_CVTBUFSIZE));
                        if (heapbuf != NULL) {
                            text = heapbuf;
                            bufsize = (uint32_t)(precision + OL_CVTBUFSIZE);
                        } else {
                            precision = OL_BUFFERSIZE - OL_CVTBUFSIZE;
                        }
                    }
                }
                uint32_t dbl[2] = { args[0], args[1] };
                args += 2;
                ((cfltcvt_fn)CRT_P(crt_decode_pointer(g_crtio.cfltcvt_tab[6])))(dbl, text, bufsize, (int8_t)ch, precision,
                                                                                 capexp, &lu.loc);
                if ((flags & FL_ALTERNATE) && precision == 0)
                    ((cvtfix_fn)CRT_P(crt_decode_pointer(g_crtio.cfltcvt_tab[9])))(text, &lu.loc);
                if (ch == 'g' && !(flags & FL_ALTERNATE))
                    ((cvtfix_fn)CRT_P(crt_decode_pointer(g_crtio.cfltcvt_tab[8])))(text, &lu.loc);
                if (*text == '-') {
                    flags |= FL_NEGATIVE;
                    ++text;
                }
                textlen = (int32_t)crt_strlen(text);
                break;
            }
            case 'd':
            case 'i':
                flags |= FL_SIGNED;
                radix = 10;
                is_int = 1;
                break;
            case 'u':
                radix = 10;
                is_int = 1;
                break;
            case 'p':
                precision = 8;
                /* fallthrough */
            case 'X':
                hexadd = 'A' - '9' - 1;
                goto common_hex;
            case 'x':
                hexadd = 'a' - '9' - 1;
            common_hex:
                radix = 16;
                if (flags & FL_ALTERNATE) {
                    prefix[0] = '0';
                    prefix[1] = (char)('x' - 'a' + '9' + 1 + hexadd);
                    prefixlen = 2;
                }
                is_int = 1;
                break;
            case 'o':
                radix = 8;
                if (flags & FL_ALTERNATE) flags |= FL_FORCEOCTAL;
                is_int = 1;
                break;
            default:
                break;   /* an unknown type: the previous text / textlen are written (retail's fall-through) */
            }
            if (is_int) {
                uint64_t number;
                if (flags & (FL_I64 | FL_LONGLONG)) {
                    number = (uint64_t)args[0] | (uint64_t)args[1] << 32;
                    args += 2;
                } else if (flags & FL_SHORT) {
                    uint32_t v = *args++;
                    number = (flags & FL_SIGNED) ? (uint64_t)(int64_t)(int16_t)v : (uint64_t)(uint16_t)v;
                } else {
                    uint32_t v = *args++;
                    number = (flags & FL_SIGNED) ? (uint64_t)(int64_t)(int32_t)v : (uint64_t)v;
                }
                if ((flags & FL_SIGNED) && (int64_t)number < 0) {
                    number = (uint64_t)-(int64_t)number;
                    flags |= FL_NEGATIVE;
                }
                if (!(flags & (FL_I64 | FL_LONGLONG))) number &= 0xffffffffu;
                if (precision < 0) {
                    precision = 1;
                } else {
                    flags &= ~FL_LEADZERO;
                    if (precision > OL_BUFFERSIZE) precision = OL_BUFFERSIZE;
                }
                if (number == 0) prefixlen = 0;
                char *t = &buffer[OL_BUFFERSIZE - 1];
                while (precision-- > 0 || number != 0) {
                    int32_t digit = (int32_t)(number % radix) + '0';   /* __aulldvrm 0x4fbca0: one 64-bit divide */
                    number /= radix;
                    if (digit > '9') digit = (int8_t)(digit + hexadd);
                    *t-- = (char)digit;
                }
                textlen = (int32_t)(&buffer[OL_BUFFERSIZE - 1] - t);
                text = t + 1;
                if ((flags & FL_FORCEOCTAL) && (textlen == 0 || text[0] != '0')) {
                    *--text = '0';
                    ++textlen;
                }
            }
            if (!no_output) {
                if (flags & FL_SIGNED) {
                    if (flags & FL_NEGATIVE) {
                        prefix[0] = '-';
                        prefixlen = 1;
                    } else if (flags & FL_SIGN) {
                        prefix[0] = '+';
                        prefixlen = 1;
                    } else if (flags & FL_SIGNSP) {
                        prefix[0] = ' ';
                        prefixlen = 1;
                    }
                }
                int32_t padding = fldwidth - textlen - prefixlen;
                if (!(flags & (FL_LEFT | FL_LEADZERO))) crt_write_multi_char(' ', padding, f, &charsout);
                crt_write_string(prefix, prefixlen, f, &charsout);
                if ((flags & FL_LEADZERO) && !(flags & FL_LEFT)) crt_write_multi_char('0', padding, f, &charsout);
                if (bufferiswide && textlen > 0) {
                    const uint16_t *p = (const uint16_t *)text;
                    int32_t left = textlen;
                    for (;;) {
                        int32_t mbn;
                        uint16_t wc = *p++;
                        --left;
                        if (g_crtio_calls.ol_wctomb_s(&mbn, mbbuf, sizeof mbbuf, wc) != 0 || mbn == 0) {
                            charsout = -1;
                            break;
                        }
                        crt_write_string(mbbuf, mbn, f, &charsout);
                        if (left == 0) break;
                    }
                } else {
                    crt_write_string(text, textlen, f, &charsout);
                }
                if (charsout >= 0 && (flags & FL_LEFT)) crt_write_multi_char(' ', padding, f, &charsout);
            }
            if (heapbuf != NULL) {
                crt_free(heapbuf);
                heapbuf = NULL;
            }
            break;
        }
        default:
            break;
        }
        ch = *fmt;
    }
    crt_locale_update_end(&lu);
    return charsout;
einval:
    *crt_errno() = CRT_EINVAL;
    crt_invalid_parameter();
    crt_locale_update_end(&lu);
    return -1;
}

/* FUN_004f6444 / YSF_0052f00b (sprintf) on retail's argument area: a string FILE on the stack (_IOWRT | _IOSTRG, count 0x7fffffff),
 * _output_l, the terminating NUL (through _flsbuf only if the count ran out) */
int32_t crt_sprintf_args(char *buf, const char *fmt, const uint32_t *args)
{
    if (fmt == NULL || buf == NULL) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return -1;
    }
    crt_file s = { buf, 0x7fffffff, buf, CRT_IOWRT | CRT_IOSTRG, 0, 0, 0, NULL };
    int32_t r = crt_output_l(&s, fmt, NULL, args);
    if (--s.cnt < 0) g_crtio_calls.sp_flsbuf(0, &s);
    else *s.ptr = 0;
    return r;
}

/* FUN_004f6444 (sprintf): i686 cdecl varargs = the 4-byte argument slots retail's va_list walks */
int32_t crt_sprintf(char *buf, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int32_t r = crt_sprintf_args(buf, fmt, (const uint32_t *)(void *)ap);
    va_end(ap);
    return r;
}

/* FUN_0051e2d7 (xtoa_s): digits (a–z above 9) reversed in place; EINVAL for a NULL buffer / no room / radix outside
 * 2..36, ERANGE (buffer emptied) when the digits and NUL don't fit */
int32_t crt_xtoa_s(uint32_t val, char *buf, uint32_t size, uint32_t radix, int32_t neg)
{
    int32_t e;
    if (buf == NULL) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return CRT_EINVAL;
    }
    if (size == 0) goto einval;
    *buf = 0;
    if (size <= (uint32_t)(neg != 0) + 1) goto erange;
    if (radix - 2 > 34) goto einval;
    char *p = buf;
    uint32_t length = 0;
    if (neg) {
        *p++ = '-';
        length = 1;
        val = (uint32_t)-(int32_t)val;
    }
    char *first = p;
    do {
        uint32_t d = val % radix;
        val /= radix;
        *p++ = (char)(d <= 9 ? d + '0' : d + 'a' - 10);
        ++length;
    } while (val != 0 && length < size);
    if (length >= size) {
        *buf = 0;
        goto erange;
    }
    *p-- = 0;
    do {
        char t = *p;
        *p-- = *first;
        *first++ = t;
    } while (first < p);
    return 0;
erange:
    e = CRT_ERANGE;
    goto fail;
einval:
    e = CRT_EINVAL;
fail:
    *crt_errno() = e;
    crt_invalid_parameter();
    return e;
}

/* FUN_0051e3b4 / YSF_00542060 (_itoa_s): negative only in radix 10 */
int32_t crt_itoa_s(int32_t val, char *buf, uint32_t size, int32_t radix)
{
    if (radix == 10 && val < 0) return crt_xtoa_s((uint32_t)val, buf, size, 10, 1);
    return crt_xtoa_s((uint32_t)val, buf, size, (uint32_t)radix, 0);
}

/* FUN_004f6966 / YSF_0053c009 (__cfltcvt_init): the float-conversion table, raw retail VAs (_initp_misc_cfltcvt_tab 0x502569 encodes
 * them later); their rows land on crt_fltcvt.c (_fassign 0x501b84 / _fassign_l 0x501b42: scanf's side, unported and
 * unreached — PORT-DEBT(crt-fassign, stub, 0x501b42)) */
void crt_cfltcvt_init(void)
{
    uint32_t *t = g_crtio.cfltcvt_tab;
    t[0] = CRT_VA(0x502546u);   /* _cfltcvt */
    t[1] = CRT_VA(0x501bd0u);   /* _cropzeros (VC9 cmiscdat.c order) */
    t[2] = CRT_VA(0x501b84u);   /* _fassign */
    t[3] = CRT_VA(0x501bbdu);   /* _forcdecpt */
    t[4] = CRT_VA(0x501b26u);   /* _positive */
    t[5] = CRT_VA(0x502546u);   /* _cfltcvt */
    t[6] = CRT_VA(0x5024beu);   /* _cfltcvt_l (output_l's [6]) */
    t[7] = CRT_VA(0x501b42u);   /* _fassign_l */
    t[8] = CRT_VA(0x501aa4u);   /* _cropzeros_l */
    t[9] = CRT_VA(0x501a31u);   /* _forcdecpt_l */
}
