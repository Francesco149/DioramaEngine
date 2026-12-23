/* crt_lowio.c — VC9 libcmt low-level I/O as retail reaches it (see crt_stdio.h). Ported from retail's statically linked
 * functions (all_ida.c / the asm; VAs per function); every OS call through g_crtio_calls (retail's IAT slots). */
#include "crt_stdio.h"

#define OSFILE(fh) (crt_pioinfo(fh)->osfile)

static int32_t bad_handle(int32_t fh)      /* the shared prologue checks: −2 silently, out of range / not open loudly */
{
    if (fh == -2) {
        *crt_doserrno() = 0;
        *crt_errno() = CRT_EBADF;
        return 1;
    }
    if (fh < 0 || fh >= *g_crtio.nhandle || !(OSFILE(fh) & CRT_FOPEN)) {
        *crt_doserrno() = 0;
        *crt_errno() = CRT_EBADF;
        crt_invalid_parameter();
        return 1;
    }
    return 0;
}

/* FUN_00504720 / YSF_00537896 (__ioinit): the first ioinfo array (32 entries), the handles inherited through STARTUPINFO.lpReserved2
 * (cbReserved2), then stdin / stdout / stderr from GetStdHandle (none: osfhnd −2, FDEV); SetHandleCount(_nhandle) */
int32_t crt_ioinit(void)
{
    const crt_stdio_calls *c = &g_crtio_calls;
    STARTUPINFOA si;
    c->io_startup(&si);   /* inside __try: an exception there is retail's SEH frame's business, not reproduced */
    crt_ioinfo *pio = crt_calloc_crt(CRT_IOINFO_ARRAY_ELTS, sizeof(crt_ioinfo));
    if (!pio) return -1;
    g_crtio.pioinfo[0] = pio;
    *g_crtio.nhandle = CRT_IOINFO_ARRAY_ELTS;
    for (crt_ioinfo *p = pio; p < g_crtio.pioinfo[0] + CRT_IOINFO_ARRAY_ELTS; ++p) {
        p->osfile = 0;
        p->osfhnd = -1;
        p->pipech = 10;
        p->lockinitflag = 0;
        p->textmode = 0;          /* textmode 0, unicode 0 */
        p->pipech2[0] = 10;
        p->pipech2[1] = 10;
        p->dbcsbufferused = 0;
        p->dbcsbuffer = 0;
    }
    if (si.cbReserved2 != 0 && si.lpReserved2 != NULL) {
        int32_t cfi_len = *(int32_t *)si.lpReserved2;
        uint8_t *posfile = si.lpReserved2 + 4;
        HANDLE *posfhnd = (HANDLE *)(posfile + cfi_len);
        if (cfi_len >= CRT_IOINFO_ARRAYS * CRT_IOINFO_ARRAY_ELTS) cfi_len = CRT_IOINFO_ARRAYS * CRT_IOINFO_ARRAY_ELTS;
        for (int32_t i = 1; *g_crtio.nhandle < cfi_len; ++i) {
            crt_ioinfo *q = crt_calloc_crt(CRT_IOINFO_ARRAY_ELTS, sizeof(crt_ioinfo));
            if (!q) {
                cfi_len = *g_crtio.nhandle;
                break;
            }
            g_crtio.pioinfo[i] = q;
            *g_crtio.nhandle += CRT_IOINFO_ARRAY_ELTS;
            for (; q < g_crtio.pioinfo[i] + CRT_IOINFO_ARRAY_ELTS; ++q) {
                q->osfile = 0;
                q->osfhnd = -1;
                q->pipech = 10;
                q->lockinitflag = 0;
                q->textmode &= 0x80;
                q->pipech2[0] = 10;
                q->pipech2[1] = 10;
                q->dbcsbufferused = 0;
                q->dbcsbuffer = 0;
            }
        }
        for (int32_t fh = 0; fh < cfi_len; ++fh, ++posfile, ++posfhnd) {
            if (*posfhnd != INVALID_HANDLE_VALUE && *posfhnd != (HANDLE)(intptr_t)-2 && (*posfile & CRT_FOPEN) &&
                ((*posfile & CRT_FPIPE) || c->io_ftype_inh(*posfhnd) != FILE_TYPE_UNKNOWN)) {
                crt_ioinfo *p = crt_pioinfo(fh);
                p->osfhnd = (intptr_t)*posfhnd;
                p->osfile = *posfile;
                if (!crt_init_critsec(&p->lock, 4000)) return -1;
                p->lockinitflag++;
            }
        }
    }
    for (int32_t fh = 0; fh < 3; ++fh) {
        crt_ioinfo *p = g_crtio.pioinfo[0] + fh;
        if (p->osfhnd == -1 || p->osfhnd == -2) {
            p->osfile = CRT_FOPEN | CRT_FTEXT;
            HANDLE h = c->io_stdh(fh == 0 ? STD_INPUT_HANDLE : fh == 1 ? STD_OUTPUT_HANDLE : STD_ERROR_HANDLE);
            DWORD ht;
            if (h != INVALID_HANDLE_VALUE && h != NULL && (ht = c->io_ftype_std(h)) != FILE_TYPE_UNKNOWN) {
                p->osfhnd = (intptr_t)h;
                if ((ht & 0xff) == FILE_TYPE_CHAR) p->osfile |= CRT_FDEV;
                else if ((ht & 0xff) == FILE_TYPE_PIPE) p->osfile |= CRT_FPIPE;
                if (!crt_init_critsec(&p->lock, 4000)) return -1;
                p->lockinitflag++;
            } else {
                p->osfile |= CRT_FDEV;
                p->osfhnd = -2;
            }
        } else {
            p->osfile |= CRT_FTEXT;
        }
    }
    c->io_hcount((UINT)*g_crtio.nhandle);
    return 0;
}

/* FUN_0051c92d / YSF_005419f1 (__lock_fhandle): the entry's critical section, initialized on first use under _LOCKTAB_LOCK */
int32_t crt_lock_fhandle(int32_t fh)
{
    crt_ioinfo *p = crt_pioinfo(fh);
    int32_t ok = 1;
    if (p->lockinitflag == 0) {
        crt_lock(CRT_LOCKTAB_LOCK);
        if (p->lockinitflag == 0) {
            ok = crt_init_critsec(&p->lock, 4000);
            p->lockinitflag++;   /* retail counts the attempt even when the init failed */
        }
        crt_unlock(CRT_LOCKTAB_LOCK);
    }
    if (ok) g_crtio_calls.lk_enter(&crt_pioinfo(fh)->lock);
    return ok;
}

/* FUN_0051c9cd / YSF_00541a91 (_unlock_fhandle) */
void crt_unlock_fhandle(int32_t fh)
{
    g_crtio_calls.ul_leave(&crt_pioinfo(fh)->lock);
}

/* FUN_0051c9f4 / YSF_00541ab8 (_alloc_osfhnd): the first free entry (FOPEN clear) of the allocated arrays, its lock taken; none →
 * a new array of 32 (its first entry), _nhandle += 32; −1 when all 64 arrays are full or an allocation fails */
int32_t crt_alloc_osfhnd(void)
{
    const crt_stdio_calls *c = &g_crtio_calls;
    int32_t fh = -1, failed = 0;
    if (!crt_mtinitlocknum(CRT_OSFHND_LOCK)) return -1;
    crt_lock(CRT_OSFHND_LOCK);
    for (int32_t i = 0; i < CRT_IOINFO_ARRAYS; ++i) {
        crt_ioinfo *p = g_crtio.pioinfo[i];
        if (p == NULL) {
            p = crt_calloc_crt(CRT_IOINFO_ARRAY_ELTS, sizeof(crt_ioinfo));
            if (p != NULL) {
                g_crtio.pioinfo[i] = p;
                *g_crtio.nhandle += CRT_IOINFO_ARRAY_ELTS;
                for (; p < g_crtio.pioinfo[i] + CRT_IOINFO_ARRAY_ELTS; ++p) {
                    p->osfile = 0;
                    p->osfhnd = -1;
                    p->pipech = 10;
                    p->lockinitflag = 0;
                }
                fh = i * CRT_IOINFO_ARRAY_ELTS;
                crt_pioinfo(fh)->osfile = CRT_FOPEN;
                if (!crt_lock_fhandle(fh)) fh = -1;
            }
            break;
        }
        for (; p < g_crtio.pioinfo[i] + CRT_IOINFO_ARRAY_ELTS; ++p) {
            if (p->osfile & CRT_FOPEN) continue;
            if (p->lockinitflag == 0) {
                crt_lock(CRT_LOCKTAB_LOCK);
                if (p->lockinitflag == 0) {
                    if (crt_init_critsec(&p->lock, 4000)) p->lockinitflag++;
                    else failed = 1;
                }
                crt_unlock(CRT_LOCKTAB_LOCK);
            }
            if (!failed) {
                c->ao_enter(&p->lock);
                if (!(p->osfile & CRT_FOPEN)) {
                    p->osfile = CRT_FOPEN;
                    p->osfhnd = -1;
                    fh = i * CRT_IOINFO_ARRAY_ELTS + (int32_t)(p - g_crtio.pioinfo[i]);
                    break;
                }
                c->ao_leave(&p->lock);
            }
        }
        if (fh != -1) break;
    }
    crt_unlock(CRT_OSFHND_LOCK);
    return fh;
}

/* FUN_0051c7af / YSF_00541873 (_set_osfhnd): a console app (__app_type 1) also sets the std handle of fh 0 / 1 / 2 */
int32_t crt_set_osfhnd(int32_t fh, intptr_t h)
{
    if (fh >= 0 && fh < *g_crtio.nhandle && crt_pioinfo(fh)->osfhnd == -1) {
        if (*g_crt.app_type == 1) {
            if (fh == 0) g_crtio_calls.so_std(STD_INPUT_HANDLE, (HANDLE)h);
            else if (fh == 1) g_crtio_calls.so_std(STD_OUTPUT_HANDLE, (HANDLE)h);
            else if (fh == 2) g_crtio_calls.so_std(STD_ERROR_HANDLE, (HANDLE)h);
        }
        crt_pioinfo(fh)->osfhnd = h;
        return 0;
    }
    *crt_errno() = CRT_EBADF;
    *crt_doserrno() = 0;
    return -1;
}

/* FUN_0051c830 / YSF_005418f4 (_free_osfhnd) */
int32_t crt_free_osfhnd(int32_t fh)
{
    if (fh >= 0 && fh < *g_crtio.nhandle && (crt_pioinfo(fh)->osfile & CRT_FOPEN) && crt_pioinfo(fh)->osfhnd != -1) {
        if (*g_crt.app_type == 1) {
            if (fh == 0) g_crtio_calls.fo_std(STD_INPUT_HANDLE, NULL);
            else if (fh == 1) g_crtio_calls.fo_std(STD_OUTPUT_HANDLE, NULL);
            else if (fh == 2) g_crtio_calls.fo_std(STD_ERROR_HANDLE, NULL);
        }
        crt_pioinfo(fh)->osfhnd = -1;
        return 0;
    }
    *crt_errno() = CRT_EBADF;
    *crt_doserrno() = 0;
    return -1;
}

/* FUN_0051c8b6 / YSF_0054197a (_get_osfhandle) */
intptr_t crt_get_osfhandle(int32_t fh)
{
    if (bad_handle(fh)) return -1;
    return crt_pioinfo(fh)->osfhnd;
}

/* FUN_00504fbd / YSF_00537467 (_close_nolock): CloseHandle unless stdout and stderr share one handle (then the second close of the
 * pair is skipped); the entry freed and its osfile cleared either way */
int32_t crt_close_nolock(int32_t fh)
{
    DWORD err = 0;
    int skip = crt_get_osfhandle(fh) == -1;
    if (!skip && ((fh == 1 && (g_crtio.pioinfo[0][2].osfile & CRT_FOPEN)) || (fh == 2 && (g_crtio.pioinfo[0][1].osfile & CRT_FOPEN)))) {
        intptr_t h2 = crt_get_osfhandle(2);   /* retail's order: 2, then 1 */
        skip = crt_get_osfhandle(1) == h2;
    }
    if (!skip && !g_crtio_calls.cn_close((HANDLE)crt_get_osfhandle(fh))) err = g_crtio_calls.cn_err();
    crt_free_osfhnd(fh);
    crt_pioinfo(fh)->osfile = 0;
    if (err) {
        crt_dosmaperr(err);
        return -1;
    }
    return 0;
}

/* FUN_00505059 / YSF_00537503 (_close) */
int32_t crt_close(int32_t fh)
{
    if (bad_handle(fh)) return -1;
    crt_lock_fhandle(fh);
    int32_t r;
    if (OSFILE(fh) & CRT_FOPEN) {
        r = crt_close_nolock(fh);
    } else {
        *crt_errno() = CRT_EBADF;
        r = -1;
    }
    crt_unlock_fhandle(fh);
    return r;
}

/* FUN_0051c6ce / YSF_00541c52 (_commit): FlushFileBuffers under the handle's lock; a failure → doserrno = its error, EBADF, −1
 * (retail's __try / __finally unlocks) */
int32_t crt_commit(int32_t fh)
{
    if (fh == -2) {
        *crt_errno() = CRT_EBADF;
        return -1;
    }
    if (fh < 0 || (uint32_t)fh >= (uint32_t)*g_crtio.nhandle || !(OSFILE(fh) & CRT_FOPEN)) {
        *crt_errno() = CRT_EBADF;
        crt_invalid_parameter();
        return -1;
    }
    crt_lock_fhandle(fh);
    int32_t r;
    if (OSFILE(fh) & CRT_FOPEN) {
        DWORD err = g_crtio_calls.cm_flush((HANDLE)crt_get_osfhandle(fh)) ? 0 : g_crtio_calls.cm_err();
        r = (int32_t)err;
        if (err != 0) {
            *crt_doserrno() = err;
            *crt_errno() = CRT_EBADF;
            r = -1;
        }
    } else {
        *crt_errno() = CRT_EBADF;
        r = -1;
    }
    crt_unlock_fhandle(fh);
    return r;
}

/* FUN_00521850 / YSF_0054450e (__termconout, the __xp pre-terminator 0x52b60c): the console handles (0x56d834, 0x56d830) closed unless
 * −1 / −2 (never opened) */
void crt_termconout(void)
{
    intptr_t h = *g_crtio.confh;
    if (h != -1 && h != -2) g_crtio_calls.tc_close((HANDLE)h);
    h = *g_crtio.coninpfh;
    if (h != -1 && h != -2) g_crtio_calls.tc_close((HANDLE)h);
}

/* FUN_00512f95 / YSF_0053e9c6 (_lseek_nolock): SetFilePointer (32-bit), FEOFLAG cleared on success */
int32_t crt_lseek_nolock(int32_t fh, int32_t pos, uint32_t method)
{
    HANDLE h = (HANDLE)crt_get_osfhandle(fh);
    if (h == INVALID_HANDLE_VALUE) {
        *crt_errno() = CRT_EBADF;
        return -1;
    }
    DWORD np = g_crtio_calls.ls_seek(h, pos, NULL, method);
    DWORD err = np == INVALID_SET_FILE_POINTER ? g_crtio_calls.ls_err() : 0;
    if (err) {
        crt_dosmaperr(err);
        return -1;
    }
    OSFILE(fh) &= (uint8_t)~CRT_FEOFLAG;
    return (int32_t)np;
}

/* FUN_0051300a / YSF_0053ea3b (_lseek) */
int32_t crt_lseek(int32_t fh, int32_t pos, uint32_t method)
{
    if (bad_handle(fh)) return -1;
    crt_lock_fhandle(fh);
    int32_t r;
    if (OSFILE(fh) & CRT_FOPEN) {
        r = crt_lseek_nolock(fh, pos, method);
    } else {
        *crt_errno() = CRT_EBADF;
        *crt_doserrno() = 0;
        r = -1;
    }
    crt_unlock_fhandle(fh);
    return r;
}

/* FUN_0051911f (_lseeki64_nolock): SetFilePointer with the high dword; −1 low dword + a nonzero GetLastError = failure */
int64_t crt_lseeki64_nolock(int32_t fh, int64_t pos, uint32_t method)
{
    HANDLE h = (HANDLE)crt_get_osfhandle(fh);
    if (h == INVALID_HANDLE_VALUE) {
        *crt_errno() = CRT_EBADF;
        return -1;
    }
    LONG hi = (LONG)(pos >> 32);
    DWORD lo = g_crtio_calls.l64_seek(h, (LONG)(uint32_t)pos, &hi, method);
    if (lo == INVALID_SET_FILE_POINTER) {
        DWORD err = g_crtio_calls.l64_err();
        if (err) {
            crt_dosmaperr(err);
            return -1;
        }
    }
    OSFILE(fh) &= (uint8_t)~CRT_FEOFLAG;
    return (int64_t)(((uint64_t)(uint32_t)hi << 32) | lo);
}

/* FUN_005128d6 / YSF_0053e307 (_read_nolock): ReadFile, then for FTEXT handles the translation in place — ANSI / UTF-8: CRLF → LF, a
 * lone CR kept, ^Z = EOF (FEOFLAG; a device passes it), a buffer-final CR decided by one more byte (devices / pipes keep
 * it in pipech; files seek back unless it was LF); FCRLF = the buffer began with LF. UTF-8: the bytes go to a scratch
 * buffer of max(4, n/2), are translated, a split trailing sequence is held back (pipech) or seeked back, then
 * MultiByteToWideChar(CP_UTF8) into the caller's buffer (utf8translations = the count differed). UTF-16LE: the same
 * on 16-bit units. Returns the bytes stored, −1 on error (errno / _doserrno), 0 at EOF or on a broken pipe. */
int32_t crt_read_nolock(int32_t fh, void *outbuf, uint32_t cnt)
{
    const crt_stdio_calls *c = &g_crtio_calls;
    char *buffer = outbuf;
    uint32_t bytes_read = 0, inputsize = cnt;
    int32_t retval = -2;
    DWORD os_read;
    if (fh == -2) {
        *crt_doserrno() = 0;
        *crt_errno() = CRT_EBADF;
        return -1;
    }
    if (fh < 0 || fh >= *g_crtio.nhandle) {
        *crt_doserrno() = 0;
        *crt_errno() = CRT_EBADF;
        crt_invalid_parameter();
        return -1;
    }
    crt_ioinfo *pio = crt_pioinfo(fh);
    if (!(pio->osfile & CRT_FOPEN)) {
        *crt_doserrno() = 0;
        *crt_errno() = CRT_EBADF;
        crt_invalid_parameter();
        return -1;
    }
    if (cnt > 0x7fffffffu) goto einval;
    if (cnt == 0 || (pio->osfile & CRT_FEOFLAG)) return 0;
    if (buffer == NULL) goto einval;
    int8_t tmode = (int8_t)((int8_t)(pio->textmode << 1) >> 1);   /* the 7-bit field, sign-extended as retail does */
    char *p;
    if (tmode == 1) {          /* UTF-8: a scratch buffer of max(4, cnt / 2) */
        if (cnt & 1) goto einval;
        cnt = cnt >> 1 < 4 ? 4 : cnt >> 1;
        p = crt_malloc_crt(cnt);
        if (p == NULL) {
            *crt_errno() = CRT_ENOMEM;
            *crt_doserrno() = ERROR_NOT_ENOUGH_MEMORY;
            return -1;
        }
        crt_pioinfo(fh)->startpos = crt_lseeki64_nolock(fh, 0, FILE_CURRENT);
    } else if (tmode == 2) {
        if (cnt & 1) goto einval;
        cnt &= ~1u;
        p = buffer;
    } else {
        p = buffer;
    }
    char *const pbuf = p;      /* lpMultiByteStr: the translation's buffer */
    /* the look-ahead bytes a previous read of a pipe / device kept */
    pio = crt_pioinfo(fh);
    if ((pio->osfile & (CRT_FPIPE | CRT_FDEV)) && pio->pipech != 10 && cnt != 0) {
        *p++ = (char)pio->pipech;
        cnt--;
        bytes_read = 1;
        crt_pioinfo(fh)->pipech = 10;
        if (tmode != 0) {
            if (crt_pioinfo(fh)->pipech2[0] != 10 && cnt != 0) {
                *p++ = (char)crt_pioinfo(fh)->pipech2[0];
                cnt--;
                bytes_read = 2;
                crt_pioinfo(fh)->pipech2[0] = 10;
                if (tmode == 1 && crt_pioinfo(fh)->pipech2[1] != 10 && cnt != 0) {
                    *p++ = (char)crt_pioinfo(fh)->pipech2[1];
                    cnt--;
                    bytes_read = 3;
                    crt_pioinfo(fh)->pipech2[1] = 10;
                }
            }
        }
    }
    if (!c->rn_read((HANDLE)crt_pioinfo(fh)->osfhnd, p, cnt, &os_read, NULL) || (int32_t)os_read < 0 || os_read > cnt) {
        DWORD err = c->rn_err();
        if (err == ERROR_ACCESS_DENIED) {
            *crt_errno() = CRT_EBADF;
            *crt_doserrno() = err;
            retval = -1;
            goto done;
        }
        if (err == ERROR_BROKEN_PIPE) {
            retval = 0;
            goto done;
        }
        crt_dosmaperr(err);
        retval = -1;
        goto done;
    }
    bytes_read += os_read;
    uint8_t *osf = &crt_pioinfo(fh)->osfile;
    if (!(*osf & CRT_FTEXT)) goto done;
    if (tmode != 2) {          /* ANSI / UTF-8: bytes */
        if (os_read != 0 && *pbuf == '\n') *osf |= CRT_FCRLF;
        else *osf &= (uint8_t)~CRT_FCRLF;
        char *src = pbuf, *dst = pbuf, *end = pbuf + bytes_read;
        while (src < end) {
            char ch = *src;
            if (ch == 26) {
                uint8_t *of = &crt_pioinfo(fh)->osfile;
                if (*of & CRT_FDEV) *dst++ = *src;
                else *of |= CRT_FEOFLAG;
                break;
            }
            if (ch != '\r') {
                *dst++ = ch;
                ++src;
                continue;
            }
            if (src < end - 1) {
                if (src[1] == '\n') {
                    src += 2;
                    *dst++ = '\n';
                } else {
                    ++src;
                    *dst++ = '\r';
                }
                continue;
            }
            ++src;             /* a CR at the buffer's end: one more byte decides */
            char peek;
            DWORD n1;
            if ((!c->rn_peek((HANDLE)crt_pioinfo(fh)->osfhnd, &peek, 1, &n1, NULL) && c->rn_peek_err() != 0) || n1 == 0) {
                *dst++ = '\r';
            } else if (crt_pioinfo(fh)->osfile & (CRT_FDEV | CRT_FPIPE)) {
                if (peek == '\n') {
                    *dst++ = '\n';
                } else {
                    *dst++ = '\r';
                    crt_pioinfo(fh)->pipech = (uint8_t)peek;
                }
            } else if (dst == pbuf && peek == '\n') {
                *dst++ = '\n';
            } else {
                crt_lseeki64_nolock(fh, -1, FILE_CURRENT);
                if (peek != '\n') *dst++ = '\r';
            }
        }
        bytes_read = (uint32_t)(dst - pbuf);
        if (tmode == 1 && dst != pbuf) {   /* UTF-8: hold back a split trailing sequence, then convert */
            char *q = dst - 1;
            if ((int8_t)*q < 0) {
                int32_t back = 1;
                while (g_crtio.lookuptrailbytes[(uint8_t)*q] == 0 && back <= 4 && q >= pbuf) {
                    --q;
                    ++back;
                }
                if (g_crtio.lookuptrailbytes[(uint8_t)*q] == 0) {
                    *crt_errno() = 42;   /* EILSEQ */
                    retval = -1;
                    goto done;
                }
                if (g_crtio.lookuptrailbytes[(uint8_t)*q] + 1 == back) {
                    q += back;
                } else if (crt_pioinfo(fh)->osfile & (CRT_FPIPE | CRT_FDEV)) {
                    char *r = q + 1;
                    crt_pioinfo(fh)->pipech = (uint8_t)*q;
                    if (back >= 2) crt_pioinfo(fh)->pipech2[0] = (uint8_t)*r++;
                    if (back == 3) crt_pioinfo(fh)->pipech2[1] = (uint8_t)*r++;
                    q = r - back;
                } else {
                    crt_lseeki64_nolock(fh, -(int64_t)back, FILE_CURRENT);
                }
            } else {
                ++q;
            }
            int32_t nb = (int32_t)(q - pbuf);
            int32_t nw = c->rn_mb2wc(CP_UTF8, 0, pbuf, nb, (LPWSTR)buffer, (int)(inputsize >> 1));
            if (nw == 0) {
                crt_dosmaperr(c->rn_mb2wc_err());
                retval = -1;
                goto done;
            }
            crt_pioinfo(fh)->utf8translations = nw != nb;
            bytes_read = (uint32_t)nw * 2;
        }
    } else {                   /* UTF-16LE: 16-bit units */
        if (os_read != 0 && *(uint16_t *)pbuf == '\n') *osf |= CRT_FCRLF;
        else *osf &= (uint8_t)~CRT_FCRLF;
        char *src = pbuf, *dst = pbuf, *end = pbuf + bytes_read;
        while (src < end) {
            uint16_t wc = *(uint16_t *)src;
            if (wc == 26) {
                uint8_t *of = &crt_pioinfo(fh)->osfile;
                if (*of & CRT_FDEV) {
                    *(uint16_t *)dst = wc;
                    dst += 2;
                } else {
                    *of |= CRT_FEOFLAG;
                }
                break;
            }
            if (wc != '\r') {
                *(uint16_t *)dst = wc;
                dst += 2;
                src += 2;
                continue;
            }
            if (src < end - 2) {
                if (((uint16_t *)src)[1] == '\n') {
                    src += 4;
                    *(uint16_t *)dst = '\n';
                } else {
                    src += 2;
                    *(uint16_t *)dst = '\r';
                }
                dst += 2;
                continue;
            }
            src += 2;
            uint16_t peek;
            DWORD n1;
            if ((!c->rn_peekw((HANDLE)crt_pioinfo(fh)->osfhnd, &peek, 2, &n1, NULL) && c->rn_peekw_err() != 0) || n1 == 0) {
                *(uint16_t *)dst = '\r';
                dst += 2;
            } else if (crt_pioinfo(fh)->osfile & (CRT_FDEV | CRT_FPIPE)) {
                if (peek == '\n') {
                    *(uint16_t *)dst = '\n';
                } else {
                    *(uint16_t *)dst = '\r';
                    crt_pioinfo(fh)->pipech = (uint8_t)peek;
                    crt_pioinfo(fh)->pipech2[0] = (uint8_t)(peek >> 8);
                    crt_pioinfo(fh)->pipech2[1] = 10;
                }
                dst += 2;
            } else if (dst == pbuf && peek == '\n') {
                *(uint16_t *)dst = '\n';
                dst += 2;
            } else {
                crt_lseeki64_nolock(fh, -2, FILE_CURRENT);
                if (peek != '\n') {
                    *(uint16_t *)dst = '\r';
                    dst += 2;
                }
            }
        }
        bytes_read = (uint32_t)(dst - pbuf);
    }
done:
    if (pbuf != buffer) crt_free(pbuf);
    return retval == -2 ? (int32_t)bytes_read : retval;
einval:
    *crt_doserrno() = 0;
    *crt_errno() = CRT_EINVAL;
    crt_invalid_parameter();
    return -1;
}

/* FUN_00512e98 / YSF_0053e8c9 (_read) */
int32_t crt_read(int32_t fh, void *buf, uint32_t n)
{
    if (bad_handle(fh)) return -1;
    if (n > 0x7fffffffu) {
        *crt_doserrno() = 0;
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return -1;
    }
    crt_lock_fhandle(fh);
    int32_t r;
    if (OSFILE(fh) & CRT_FOPEN) {
        r = crt_read_nolock(fh, buf, n);
    } else {
        *crt_errno() = CRT_EBADF;
        *crt_doserrno() = 0;
        r = -1;
    }
    crt_unlock_fhandle(fh);
    return r;
}

/* FUN_0051cca4 (_tsopen_nolock): the _open flags → CreateFileA's access / share / disposition / attributes, a handle
 * entry (*punlock = 1: its lock is held), the file type (FDEV / FPIPE), FTEXT unless binary; text + read-write: a final
 * ^Z checked (the read's == 0 test is retail's: never true for a 1-byte read that found the byte); the UTF modes read or
 * write a BOM; read+write opened for write-only append reopened write-only. Returns 0 or the errno value. */
int32_t crt_tsopen_nolock(int32_t *pfh, int32_t *punlock, const char *path, int32_t oflag, int32_t shflag, int32_t pmode)
{
    const crt_stdio_calls *c = &g_crtio_calls;
    int32_t fmode = 0;
    int8_t tmode = 0;          /* __IOINFO_TM_ANSI */
    uint8_t fileflags;
    SECURITY_ATTRIBUTES sa;
    DWORD access, share, create, attrib;
    sa.nLength = sizeof sa;
    sa.lpSecurityDescriptor = NULL;
    if (oflag & CRT_O_NOINHERIT) {
        sa.bInheritHandle = FALSE;
        fileflags = CRT_FNOINHERIT;
    } else {
        sa.bInheritHandle = TRUE;
        fileflags = 0;
    }
    if (crt_get_fmode(&fmode) != 0) crt_invalid_parameter();   /* _ERRCHECK → _invoke_watson 0x4fbd81: unreachable */
    if (!(oflag & CRT_O_BINARY) && ((oflag & (CRT_O_TEXT | CRT_O_WTEXT | CRT_O_U16TEXT | CRT_O_U8TEXT)) || fmode != CRT_O_BINARY))
        fileflags |= CRT_FTEXT;
    switch (oflag & 3) {
    case CRT_O_RDONLY: access = GENERIC_READ; break;
    case CRT_O_WRONLY:
        if ((oflag & CRT_O_APPEND) && (oflag & (CRT_O_WTEXT | CRT_O_U16TEXT | CRT_O_U8TEXT))) access = GENERIC_READ | GENERIC_WRITE;
        else access = GENERIC_WRITE;
        break;
    case CRT_O_RDWR: access = GENERIC_READ | GENERIC_WRITE; break;
    default: goto einval;
    }
    switch (shflag) {
    case 0x10: share = 0; break;                                      /* _SH_DENYRW */
    case 0x20: share = FILE_SHARE_READ; break;                        /* _SH_DENYWR */
    case 0x30: share = FILE_SHARE_WRITE; break;                       /* _SH_DENYRD */
    case 0x40: share = FILE_SHARE_READ | FILE_SHARE_WRITE; break;     /* _SH_DENYNO (fopen) */
    case 0x80: share = access == GENERIC_READ ? FILE_SHARE_READ : 0; break;   /* _SH_SECURE */
    default: goto einval;
    }
    switch (oflag & (CRT_O_CREAT | CRT_O_EXCL | CRT_O_TRUNC)) {
    case 0:
    case CRT_O_EXCL: create = OPEN_EXISTING; break;
    case CRT_O_CREAT: create = OPEN_ALWAYS; break;
    case CRT_O_CREAT | CRT_O_EXCL:
    case CRT_O_CREAT | CRT_O_TRUNC | CRT_O_EXCL: create = CREATE_NEW; break;
    case CRT_O_CREAT | CRT_O_TRUNC: create = CREATE_ALWAYS; break;
    case CRT_O_TRUNC:
    case CRT_O_TRUNC | CRT_O_EXCL: create = TRUNCATE_EXISTING; break;
    default: goto einval;
    }
    attrib = FILE_ATTRIBUTE_NORMAL;
    if ((oflag & CRT_O_CREAT) && !((pmode & ~*g_crtio.umaskval) & 0x80)) attrib = FILE_ATTRIBUTE_READONLY;   /* _S_IWRITE */
    if (oflag & CRT_O_TEMPORARY) {
        attrib |= FILE_FLAG_DELETE_ON_CLOSE;
        access |= DELETE;
        share |= FILE_SHARE_DELETE;
    }
    if (oflag & CRT_O_SHORT_LIVED) attrib |= FILE_ATTRIBUTE_TEMPORARY;
    if (oflag & CRT_O_SEQUENTIAL) attrib |= FILE_FLAG_SEQUENTIAL_SCAN;
    else if (oflag & CRT_O_RANDOM) attrib |= FILE_FLAG_RANDOM_ACCESS;
    if ((*pfh = crt_alloc_osfhnd()) == -1) {
        *crt_doserrno() = 0;
        *pfh = -1;
        *crt_errno() = CRT_EMFILE;
        return *crt_errno();
    }
    *punlock = 1;
    HANDLE h = c->to_open(path, access, share, &sa, create, attrib, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        if ((access & (GENERIC_READ | GENERIC_WRITE)) != (GENERIC_READ | GENERIC_WRITE) || !(oflag & CRT_O_WRONLY) ||
            (access &= ~GENERIC_READ, (h = c->to_open_w(path, access, share, &sa, create, attrib, NULL)) == INVALID_HANDLE_VALUE)) {
            crt_pioinfo(*pfh)->osfile &= (uint8_t)~CRT_FOPEN;
            crt_dosmaperr(c->to_err());
            return *crt_errno();
        }
    }
    DWORD type = c->to_ftype(h);
    if (type == FILE_TYPE_UNKNOWN) {
        crt_pioinfo(*pfh)->osfile &= (uint8_t)~CRT_FOPEN;
        DWORD err = c->to_err2();
        crt_dosmaperr(err);
        c->to_close(h);
        if (err == 0) *crt_errno() = CRT_EACCES;
        return *crt_errno();
    }
    if (type == FILE_TYPE_CHAR) fileflags |= CRT_FDEV;
    else if (type == FILE_TYPE_PIPE) fileflags |= CRT_FPIPE;
    crt_set_osfhnd(*pfh, (intptr_t)h);
    fileflags |= CRT_FOPEN;
    crt_pioinfo(*pfh)->osfile = fileflags;
    crt_pioinfo(*pfh)->textmode &= 0x80;
    const uint8_t devpipe = fileflags & (CRT_FDEV | CRT_FPIPE);
    if (!devpipe && (fileflags & CRT_FTEXT) && (oflag & CRT_O_RDWR)) {
        int32_t fpos = crt_lseek_nolock(*pfh, -1, FILE_END);
        if (fpos == -1) {
            if (*crt_doserrno() != ERROR_NEGATIVE_SEEK) goto close_fail;
        } else {
            char ch = 0;
            if ((crt_read_nolock(*pfh, &ch, 1) == 0 && ch == 26 && c->to_chsize(*pfh, fpos) == -1) ||
                crt_lseek_nolock(*pfh, 0, FILE_BEGIN) == -1)
                goto close_fail;
        }
    }
    if (fileflags & CRT_FTEXT) {
        if (!(oflag & (CRT_O_TEXT | CRT_O_WTEXT | CRT_O_U16TEXT | CRT_O_U8TEXT))) {
            if (fmode & (CRT_O_TEXT | CRT_O_WTEXT | CRT_O_U16TEXT | CRT_O_U8TEXT))
                oflag |= fmode & (CRT_O_TEXT | CRT_O_WTEXT | CRT_O_U16TEXT | CRT_O_U8TEXT);
            else
                oflag |= CRT_O_TEXT;
        }
        switch (oflag & (CRT_O_TEXT | CRT_O_WTEXT | CRT_O_U16TEXT | CRT_O_U8TEXT)) {
        case CRT_O_TEXT: tmode = 0; break;
        case CRT_O_WTEXT:
        case CRT_O_WTEXT | CRT_O_TEXT:
            if ((oflag & (CRT_O_WRONLY | CRT_O_CREAT | CRT_O_TRUNC)) == (CRT_O_WRONLY | CRT_O_CREAT | CRT_O_TRUNC)) tmode = 2;
            break;
        case CRT_O_U16TEXT:
        case CRT_O_U16TEXT | CRT_O_TEXT: tmode = 2; break;
        case CRT_O_U8TEXT:
        case CRT_O_U8TEXT | CRT_O_TEXT: tmode = 1; break;
        default: break;
        }
        if ((oflag & (CRT_O_WTEXT | CRT_O_U16TEXT | CRT_O_U8TEXT)) && !(fileflags & CRT_FDEV)) {
            uint32_t bom = 0;
            int write_bom = 0, read_bom = 0;
            switch (access & (GENERIC_READ | GENERIC_WRITE)) {
            case GENERIC_WRITE:
                if (create == 0) break;
                if (create == CREATE_NEW || create == CREATE_ALWAYS || create == TRUNCATE_EXISTING) {
                    write_bom = 1;
                } else if (create == OPEN_EXISTING || create == OPEN_ALWAYS) {
                    if (crt_lseeki64_nolock(*pfh, 0, FILE_END) != 0) {
                        if (crt_lseeki64_nolock(*pfh, 0, FILE_BEGIN) == -1) goto close_fail;
                    } else {
                        write_bom = 1;
                    }
                }
                break;
            case GENERIC_READ:
                read_bom = 1;
                break;
            case GENERIC_READ | GENERIC_WRITE:
                if (create == 0) break;
                if (create == CREATE_NEW || create == CREATE_ALWAYS || create == TRUNCATE_EXISTING) {
                    write_bom = 1;
                } else if (create == OPEN_EXISTING || create == OPEN_ALWAYS) {
                    if (crt_lseeki64_nolock(*pfh, 0, FILE_END) == 0) {
                        write_bom = 1;
                    } else {
                        if (crt_lseeki64_nolock(*pfh, 0, FILE_BEGIN) == -1) goto close_fail;
                        read_bom = 1;
                    }
                }
                break;
            default: break;
            }
            if (write_bom) {
                int32_t n = 0, done = 0;
                if (tmode == 1) { bom = 0xbfbbef; n = 3; }
                else if (tmode == 2) { bom = 0xfeff; n = 2; }
                while (done < n) {
                    int32_t w = c->to_write(*pfh, (char *)&bom + done, (uint32_t)(n - done));
                    if (w == -1) goto close_fail;
                    done += w;
                }
            } else if (read_bom) {
                int32_t n = crt_read_nolock(*pfh, &bom, 3);
                if (n == -1) goto close_fail;
                if (n == 3 && bom == 0xbfbbef) {
                    tmode = 1;
                } else if (n == 2 || n == 3) {
                    if ((uint16_t)bom == 0xfffe) {
                        crt_close_nolock(*pfh);
                        *crt_errno() = CRT_EINVAL;
                        return CRT_EINVAL;
                    }
                    if ((uint16_t)bom == 0xfeff) {
                        if (crt_lseek_nolock(*pfh, 2, FILE_BEGIN) == -1) goto close_fail;
                        tmode = 2;
                    } else if (crt_lseek_nolock(*pfh, 0, FILE_BEGIN) == -1) {
                        goto close_fail;
                    }
                } else if (crt_lseek_nolock(*pfh, 0, FILE_BEGIN) == -1) {
                    goto close_fail;
                }
            }
        }
    }
    {
        crt_ioinfo *p = crt_pioinfo(*pfh);
        p->textmode = (uint8_t)((p->textmode & 0x80) | (tmode & 0x7f));
        p->textmode = (uint8_t)((p->textmode & 0x7f) | (((oflag >> 16) & 1) << 7));   /* unicode = _O_WTEXT */
    }
    if (!devpipe && (oflag & CRT_O_APPEND)) crt_pioinfo(*pfh)->osfile |= CRT_FAPPEND;
    if ((access & (GENERIC_READ | GENERIC_WRITE)) == (GENERIC_READ | GENERIC_WRITE) && (oflag & CRT_O_WRONLY)) {
        c->to_close2(h);
        h = c->to_open3(path, access & ~GENERIC_READ, share, &sa, OPEN_EXISTING, attrib, NULL);
        if (h == INVALID_HANDLE_VALUE) {
            crt_dosmaperr(c->to_err3());
            crt_pioinfo(*pfh)->osfile &= (uint8_t)~CRT_FOPEN;
            crt_free_osfhnd(*pfh);
            return *crt_errno();
        }
        crt_pioinfo(*pfh)->osfhnd = (intptr_t)h;
    }
    return 0;
close_fail:
    crt_close_nolock(*pfh);
    return *crt_errno();
einval:
    *crt_doserrno() = 0;
    *pfh = -1;
    *crt_errno() = CRT_EINVAL;
    crt_invalid_parameter();
    return CRT_EINVAL;
}

/* FUN_0051d479 (_sopen_helper): validation, then _tsopen_nolock inside __try; the handle's lock released (and FOPEN
 * cleared on failure) when it was taken */
int32_t crt_sopen_helper(const char *path, int32_t oflag, int32_t shflag, int32_t pmode, int32_t *pfh, int32_t secure)
{
    int32_t unlock = 0;
    if (pfh == NULL || (*pfh = -1, path == NULL) || (secure && (pmode & ~0x180) != 0)) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return CRT_EINVAL;
    }
    int32_t r = crt_tsopen_nolock(pfh, &unlock, path, oflag, shflag, pmode);
    if (unlock) {
        if (r) crt_pioinfo(*pfh)->osfile &= (uint8_t)~CRT_FOPEN;
        crt_unlock_fhandle(*pfh);
    }
    if (r) *pfh = -1;
    return r;
}

/* FUN_0051d577 / YSF_00541353 (_sopen_s) */
int32_t crt_sopen_s(int32_t *pfh, const char *path, int32_t oflag, int32_t shflag, int32_t pmode)
{
    return crt_sopen_helper(path, oflag, shflag, pmode, pfh, 1);
}

/* FUN_00521280 / YSF_00544055 (_get_fmode) */
int32_t crt_get_fmode(int32_t *pmode)
{
    if (pmode == NULL) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return CRT_EINVAL;
    }
    *pmode = *g_crtio.fmode;
    return 0;
}
