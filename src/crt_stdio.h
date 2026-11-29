/* crt_stdio.h — the VC9 libcmt stdio / lowio / printf retail ys6_win_dx9.exe reaches (see crt_core.h for the rules).
 *
 * Streams (crt_stdio.c): _iob 0x56c0f0 (20 FILEs of 0x20 bytes, ends at 0x56c370), __piob 0x5e7950 (the _nstream
 * 0x5e8960 stream pointers; entries ≥ 20 are malloc'd _FILEX = FILE + CRITICAL_SECTION, 0x38 bytes), the stream locks,
 * fopen / _fsopen / _openfile / _getstream, fclose, fread / fread_s / _fread_nolock_s / _filbuf / _getbuf, fseek, ftell,
 * _flush / _freebuf, _fileno, sprintf / _output_l (+ its write_char / write_multi_char / write_string helpers), _itoa_s,
 * __cfltcvt_init.
 * Low-level I/O (crt_lowio.c): __pioinfo 0x5e7840 (64 arrays of 32 ioinfo, 0x40 bytes each), _nhandle 0x5e7834, __ioinit,
 * _alloc_osfhnd / _set_osfhnd / _free_osfhnd / _get_osfhandle, the handle locks, _sopen_s → _sopen_helper →
 * _tsopen_nolock, _read / _read_nolock (text mode: CRLF → LF, ^Z = EOF, the pipe look-ahead; UTF-8 / UTF-16LE),
 * _lseek / _lseek_nolock / _lseeki64_nolock, _close / _close_nolock.
 *
 * The Vorbis DLLs reach fread / fseek / fclose / ftell through the game's ov_callbacks 0x4ee070 / 0x4ee080 / 0x4ee0a0 /
 * 0x4ee0b0 (src/gaudio.h) on streams the game opened with fopen(path, "rb") (binary: no translation; 4 KB _getbuf buffer
 * on the first _filbuf). The game's other fopens are "r" (text) existence probes (steam_api.dll, Galaxy.dll,
 * release\data_us.na), closed again unread. */
#pragma once
#include <stdarg.h>
#include <stdint.h>
#include <windows.h>
#include "crt_core.h"

/* ---- FILE (VC9 stdio.h), 0x20 bytes; _FILEX adds the lock ---- */
typedef struct crt_file {
    char *ptr;          /* +0x00 */
    int32_t cnt;        /* +0x04 */
    char *base;         /* +0x08 */
    int32_t flag;       /* +0x0C _IO* */
    int32_t file;       /* +0x10 the lowio handle */
    int32_t charbuf;    /* +0x14 the 2-byte buffer of an unbuffered stream */
    int32_t bufsiz;     /* +0x18 */
    char *tmpfname;     /* +0x1C */
} crt_file;
typedef struct crt_filex { crt_file f; CRITICAL_SECTION lock; } crt_filex;   /* 0x38 (_getstream: _malloc_crt(0x38)) */
enum { CRT_IOREAD = 0x1, CRT_IOWRT = 0x2, CRT_IONBF = 0x4, CRT_IOMYBUF = 0x8, CRT_IOEOF = 0x10, CRT_IOERR = 0x20,
       CRT_IOSTRG = 0x40, CRT_IORW = 0x80, CRT_IOYOURBUF = 0x100, CRT_IOSETVBUF = 0x400, CRT_IOCTRLZ = 0x2000,
       CRT_IOCOMMIT = 0x4000, CRT_IOLOCKED = 0x8000 };
enum { CRT_IOB_ENTRIES = 20, CRT_INTERNAL_BUFSIZ = 4096, CRT_SMALL_BUFSIZ = 512 };

/* ---- ioinfo (VC9 internal.h), 0x40 bytes ---- */
typedef struct crt_ioinfo {
    intptr_t osfhnd;        /* +0x00 the Win32 handle (−1 free, −2 no console handle) */
    uint8_t osfile;         /* +0x04 F* */
    uint8_t pipech;         /* +0x05 the look-ahead byte of a pipe / device (10 = none) */
    uint8_t pad06[2];
    int32_t lockinitflag;   /* +0x08 */
    CRITICAL_SECTION lock;  /* +0x0C (0x18) */
    uint8_t textmode;       /* +0x24 bits 0..6 textmode (0 ANSI, 1 UTF8, 2 UTF16LE), bit 7 unicode */
    uint8_t pipech2[2];     /* +0x25 */
    uint8_t pad27;
    int64_t startpos;       /* +0x28 (UTF-8 reads: the position before) */
    int32_t utf8translations;   /* +0x30 */
    uint8_t dbcsbuffer;     /* +0x34 */
    uint8_t pad35[3];
    int32_t dbcsbufferused; /* +0x38 */
    uint8_t pad3c[4];
} crt_ioinfo;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(crt_file) == 0x20 && sizeof(crt_filex) == 0x38 && sizeof(crt_ioinfo) == 0x40 &&
               __builtin_offsetof(crt_ioinfo, lock) == 0xc && __builtin_offsetof(crt_ioinfo, textmode) == 0x24 &&
               __builtin_offsetof(crt_ioinfo, startpos) == 0x28 && __builtin_offsetof(crt_ioinfo, dbcsbufferused) == 0x38,
               "crt_stdio layouts");
#endif
enum { CRT_FOPEN = 0x01, CRT_FEOFLAG = 0x02, CRT_FCRLF = 0x04, CRT_FPIPE = 0x08, CRT_FNOINHERIT = 0x10,
       CRT_FAPPEND = 0x20, CRT_FDEV = 0x40, CRT_FTEXT = 0x80 };
enum { CRT_IOINFO_L2E = 5, CRT_IOINFO_ARRAY_ELTS = 32, CRT_IOINFO_ARRAYS = 64 };
/* _open flags (VC9 fcntl.h) */
enum { CRT_O_RDONLY = 0, CRT_O_WRONLY = 1, CRT_O_RDWR = 2, CRT_O_APPEND = 8, CRT_O_RANDOM = 0x10, CRT_O_SEQUENTIAL = 0x20,
       CRT_O_TEMPORARY = 0x40, CRT_O_NOINHERIT = 0x80, CRT_O_CREAT = 0x100, CRT_O_TRUNC = 0x200, CRT_O_EXCL = 0x400,
       CRT_O_SHORT_LIVED = 0x1000, CRT_O_TEXT = 0x4000, CRT_O_BINARY = 0x8000, CRT_O_WTEXT = 0x10000,
       CRT_O_U16TEXT = 0x20000, CRT_O_U8TEXT = 0x40000 };

/* ---- the retail globals (addresses in the comments) ---- */
typedef struct crt_stdio_refs {
    crt_file *iob;                        /* 0x56c0f0 _iob[20] (_iob[19] = 0x56c350) */
    crt_file ***piob;                     /* 0x5e7950 __piob */
    int32_t *nstream;                     /* 0x5e8960 _nstream */
    crt_ioinfo **pioinfo;                 /* 0x5e7840 __pioinfo[64] */
    int32_t *nhandle;                     /* 0x5e7834 _nhandle */
    crt_ioinfo *badioinfo;                /* 0x56ce50 __badioinfo (_osfile_safe of −1 / −2) */
    int32_t *fmode;                       /* 0x5e7800 _fmode */
    int32_t *umaskval;                    /* 0x5e6d00 _umaskval */
    int32_t *commode;                     /* 0x5e7744 _commode */
    int32_t *cflush;                      /* 0x5e6d48 _cflush */
    uint32_t *enable_percent_n;           /* 0x5e6d34 __enable_percent_n */
    const uint8_t *lookuptable;           /* .rdata 0x53c860 __lookuptable (output.c: low nibble the class of ch − ' ',
                                           * high nibble the next state at class * 8 + state) */
    const char *const *nullstring;        /* 0x56c540 __nullstring → "(null)" */
    const uint16_t *const *wnullstring;   /* 0x56c544 __wnullstring → L"(null)" */
    uint32_t *cfltcvt_tab;                /* 0x56c6b8 _cfltcvt_tab[10] (raw from __cfltcvt_init, encoded in place by
                                           * _initp_misc_cfltcvt_tab 0x502569 (core / _cinit)) */
    const uint8_t *lookuptrailbytes;      /* .data 0x56d310 _lookuptrailbytes[256] (UTF-8 reads) */
    intptr_t *confh;                      /* 0x56d834 the console output handle (__termconout closes it) */
    intptr_t *coninpfh;                   /* 0x56d830 the console input handle (closed by the same terminator) */
} crt_stdio_refs;
extern crt_stdio_refs g_crtio;

/* ---- printf's float conversion (crt_fltcvt.c): the retail data it reads ---- */
typedef struct crt_fltcvt_refs {
    const uint8_t *pow10pos;              /* .data 0x56d508 _pow10pos (_LDBL12 powers 10^1.., rows of 7; __multtenpow12 indexes
                                           * base − 96 + 84·k + 12·digit) */
    const uint8_t *pow10neg;              /* .data 0x56d668 _pow10neg */
    const int32_t *outputformat;          /* 0x5e7740 _outputformat (bit 0 _TWO_DIGIT_EXPONENT) */
    const char *snan, *ind, *inf, *qnan;  /* .rdata 0x547440 "1#SNAN" / 0x547438 "1#IND" / 0x547430 "1#INF" / 0x547428 "1#QNAN" */
    const char *exp0;                     /* .rdata 0x53c8bc "e+000" (_cftoe2_l) */
} crt_fltcvt_refs;
extern crt_fltcvt_refs g_crtflt;
typedef struct crt_strflt {               /* STRFLT (_fltout2's result) */
    int32_t sign;                         /* '-' or ' ' */
    int32_t decpt;
    int32_t flag;                         /* $I10_OUTPUT's return: 1 a number, 0 INF / NaN */
    char *mantissa;
} crt_strflt;
typedef struct crt_fos {                  /* FOS ($I10_OUTPUT's result, 26 bytes) */
    int16_t exp;
    char sign;
    char manlen;
    char man[22];                         /* MAX_MAN_DIGITS 21 + NUL */
} crt_fos;

/* ---- one field per retail call site: OS calls → retail's IAT slot [VA]; unported retail callees → their VA (rhost:
 * gates); depth = the call's ESP below the function's entry ESP (tools/ida/spdelta.py, arguments included) ---- */
typedef int32_t (*crt_flsbuf_fn)(int32_t ch, crt_file *f);
typedef int32_t (*crt_write_fn)(int32_t fh, const void *buf, uint32_t n);
typedef int32_t (*crt_mbsncmp_fn)(const char *a, const char *b, uint32_t n);
typedef int32_t (*crt_wctomb_s_fn)(int32_t *ret, char *dst, uint32_t size, uint16_t wc);
typedef struct crt_stdio_calls {
    /* 0x4f8c01 _lock_file */
    void (WINAPI *lf_enter)(LPCRITICAL_SECTION);          /* 0x4f8c39 → [0x52b0f8] EnterCriticalSection; 0xc */
    /* 0x4f8c42 _lock_file2 */
    void (WINAPI *lf2_enter)(LPCRITICAL_SECTION);         /* 0x4f8c6c → [0x52b0f8]; 0x8 */
    /* 0x4f8c74 _unlock_file */
    void (WINAPI *uf_leave)(LPCRITICAL_SECTION);          /* 0x4f8ca8 → [0x52b0fc] LeaveCriticalSection; 0x8 */
    /* 0x4f8cb0 _unlock_file2 */
    void (WINAPI *uf2_leave)(LPCRITICAL_SECTION);         /* 0x4f8cd7 → [0x52b0fc]; 0x8 */
    /* 0x505420 _getstream */
    void (WINAPI *gs_enter)(LPCRITICAL_SECTION);          /* 0x50550a → [0x52b0f8] (the new _FILEX's lock); 0xc */
    /* 0x504720 __ioinit */
    void (WINAPI *io_startup)(LPSTARTUPINFOA);            /* 0x504735 → [0x52b254] GetStartupInfoA; 0xc */
    DWORD (WINAPI *io_ftype_inh)(HANDLE);                 /* 0x50485f → [0x52b1a8] GetFileType (inherited handles); 0xc */
    HANDLE (WINAPI *io_stdh)(DWORD);                      /* 0x5048e9 → [0x52b1e0] GetStdHandle; 0xc */
    DWORD (WINAPI *io_ftype_std)(HANDLE);                 /* 0x5048fb → [0x52b1a8] GetFileType; 0xc */
    UINT (WINAPI *io_hcount)(UINT);                       /* 0x504953 → [0x52b1ac] SetHandleCount; 0xc */
    /* 0x504fbd _close_nolock */
    BOOL (WINAPI *cn_close)(HANDLE);                      /* 0x50500f → [0x52b240] CloseHandle; 0x10 */
    DWORD (WINAPI *cn_err)(void);                         /* 0x505019 → [0x52b234] GetLastError; 0xc */
    /* 0x5128d6 _read_nolock */
    BOOL (WINAPI *rn_read)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);   /* 0x512ad3 → [0x52b084] ReadFile; 0x40 */
    BOOL (WINAPI *rn_peek)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);   /* 0x512b8b → [0x52b084] (the byte after a
                                                                             * buffer-final CR); 0x40 */
    DWORD (WINAPI *rn_peek_err)(void);                    /* 0x512b95 → [0x52b234] GetLastError; 0x2c */
    int (WINAPI *rn_mb2wc)(UINT, DWORD, LPCSTR, int, LPWSTR, int);   /* 0x512ccf → [0x52b200] MultiByteToWideChar (UTF-8);
                                                                      * 0x44 */
    DWORD (WINAPI *rn_mb2wc_err)(void);                   /* 0x512cdc → [0x52b234]; 0x2c */
    BOOL (WINAPI *rn_peekw)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);  /* 0x512db4 → [0x52b084] (UTF-16 CR); 0x40 */
    DWORD (WINAPI *rn_peekw_err)(void);                   /* 0x512dbe → [0x52b234]; 0x2c */
    DWORD (WINAPI *rn_err)(void);                         /* 0x512e5c → [0x52b234] (ReadFile failed); 0x2c */
    /* 0x512f95 _lseek_nolock */
    DWORD (WINAPI *ls_seek)(HANDLE, LONG, PLONG, DWORD);  /* 0x512fc4 → [0x52b080] SetFilePointer; 0x1c */
    DWORD (WINAPI *ls_err)(void);                         /* 0x512fd1 → [0x52b234]; 0x8 */
    /* 0x51911f _lseeki64_nolock */
    DWORD (WINAPI *l64_seek)(HANDLE, LONG, PLONG, DWORD); /* 0x519161 → [0x52b080]; 0x24 */
    DWORD (WINAPI *l64_err)(void);                        /* 0x51916e → [0x52b234]; 0x14 */
    /* 0x51c7af _set_osfhnd */
    BOOL (WINAPI *so_std)(DWORD, HANDLE);                 /* 0x51c806 → [0x52b150] SetStdHandle (console apps); 0x18 */
    /* 0x51c830 _free_osfhnd */
    BOOL (WINAPI *fo_std)(DWORD, HANDLE);                 /* 0x51c88c → [0x52b150]; 0x18 */
    /* 0x51c92d __lock_fhandle */
    void (WINAPI *lk_enter)(LPCRITICAL_SECTION);          /* 0x51c9b0 → [0x52b0f8]; 0xc */
    /* 0x51c9cd _unlock_fhandle */
    void (WINAPI *ul_leave)(LPCRITICAL_SECTION);          /* 0x51c9ec → [0x52b0fc]; 0x8 */
    /* 0x51c9f4 _alloc_osfhnd */
    void (WINAPI *ao_enter)(LPCRITICAL_SECTION);          /* 0x51caa9 → [0x52b0f8]; 0xc */
    void (WINAPI *ao_leave)(LPCRITICAL_SECTION);          /* 0x51cab6 → [0x52b0fc]; 0xc */
    /* 0x51cca4 _tsopen_nolock (CreateFileA loaded into edi at 0x51ceb3) */
    HANDLE (WINAPI *to_open)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);   /* 0x51ced3 → [0x52b224]
                                                          * CreateFileA; 0x5c */
    HANDLE (WINAPI *to_open_w)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE); /* 0x51cf0c → [0x52b224]
                                                          * (retry write-only); 0x5c */
    DWORD (WINAPI *to_err)(void);                         /* 0x51cf31 → [0x52b234]; 0x40 */
    DWORD (WINAPI *to_ftype)(HANDLE);                     /* 0x51cf4d → [0x52b1a8] GetFileType; 0x44 */
    DWORD (WINAPI *to_err2)(void);                        /* 0x51cf72 → [0x52b234]; 0x40 */
    BOOL (WINAPI *to_close)(HANDLE);                      /* 0x51cf84 → [0x52b240] CloseHandle; 0x44 */
    BOOL (WINAPI *to_close2)(HANDLE);                     /* 0x51d349 → [0x52b240] (before the write-only reopen); 0x44 */
    HANDLE (WINAPI *to_open3)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);  /* 0x51d366 → [0x52b224]
                                                          * (reopen OPEN_EXISTING write-only); 0x5c */
    DWORD (WINAPI *to_err3)(void);                        /* 0x51d371 → [0x52b234]; 0x40 */
    /* unported retail callees (gates) */
    crt_flsbuf_fn sp_flsbuf;                              /* 0x4f64b4 → 0x500462 _flsbuf (sprintf's final NUL when the
                                                           * count ran out: never with 0x7fffffff); 0x34 */
    crt_flsbuf_fn wc_flsbuf;                              /* 0x5005e7 → 0x500462 (write_char, below its own entry); 0x8 */
    crt_write_fn fl_write;                                /* 0x504e0d → 0x5199f0 _write (_flush of a write stream); 0x1c */
    crt_write_fn to_write;                                /* 0x51d2a6 → 0x5199f0 (the BOM of a new UTF file); 0x4c */
    int32_t (*to_chsize)(int32_t fh, int32_t size);       /* 0x51d068 → 0x520eb9 _chsize_nolock (text append, ^Z); 0x4c */
    crt_mbsncmp_fn of_ccs;                                /* 0x50532f → 0x51d946 _mbsnbcmp ("ccs"); 0x2c */
    crt_mbsncmp_fn of_utf8;                               /* 0x50535d → 0x51d7c2 _mbsnbicmp ("UTF-8"); 0x2c */
    crt_mbsncmp_fn of_utf16;                              /* 0x50537d → 0x51d7c2 ("UTF-16LE"); 0x2c */
    crt_mbsncmp_fn of_unicode;                            /* 0x50539d → 0x51d7c2 ("UNICODE"); 0x2c */
    crt_wctomb_s_fn ol_wctomb_c;                          /* 0x500bda → 0x519ce5 wctomb_s (%lc / %C); 0x298 */
    crt_wctomb_s_fn ol_wctomb_s;                          /* 0x501140 → 0x519ce5 (%ls / %S / %wZ); 0x298 */
    /* exit (crt_stdio.c / crt_lowio.c) */
    void (WINAPI *ca_delete)(LPCRITICAL_SECTION);         /* 0x504d9a → [0x52b100] DeleteCriticalSection (_fcloseall) */
    BOOL (WINAPI *cm_flush)(HANDLE);                      /* 0x51c75a → [0x52b094] FlushFileBuffers (_commit) */
    DWORD (WINAPI *cm_err)(void);                         /* 0x51c764 → [0x52b234] GetLastError (_commit) */
    BOOL (WINAPI *tc_close)(HANDLE);                      /* 0x521867 / 0x521879 → [0x52b240] CloseHandle (__termconout: one
                                                           * load into esi at 0x521856) */
    /* the float conversions go through _cfltcvt_tab (decoded at 0x500def / 0x500e1e / 0x500e43, called at 0x500df5
     * depth 0x2a4, 0x500e24 / 0x500e49 depth 0x290): no field, the table's own pointers */
} crt_stdio_calls;
extern crt_stdio_calls g_crtio_calls;

/* ---- from the locale fork (crt_locale.h): crt_locupd / crt_locale_update FUN_004f6fcf / crt_locale_update_end (the
 * inlined dtor) / crt_isleadbyte_l FUN_005124c0 ---- */
#include "crt_locale.h"

/* ---- streams (crt_stdio.c) ---- */
int32_t crt_initstdio(void);                                       /* FUN_004f8b30 __initstdio (_initterm_e entry) */
void crt_lock_file(crt_file *f);                                   /* FUN_004f8c01 */
void crt_lock_file2(int32_t i, crt_file *f);                       /* FUN_004f8c42 */
void crt_unlock_file(crt_file *f);                                 /* FUN_004f8c74 */
void crt_unlock_file2(int32_t i, crt_file *f);                     /* FUN_004f8cb0 */
int32_t crt_fclose_nolock(crt_file *f);                            /* FUN_004f8e3f */
int32_t crt_fclose(crt_file *f);                                   /* FUN_004f8eb6 */
crt_file *crt_fsopen(const char *name, const char *mode, int32_t shflag);   /* FUN_004f8f32 */
crt_file *crt_fopen(const char *name, const char *mode);           /* FUN_004f8ff6 */
uint32_t crt_fread_nolock_s(void *buf, uint32_t bufsize, uint32_t esize, uint32_t n, crt_file *f);   /* FUN_004fd4c6 */
uint32_t crt_fread_s(void *buf, uint32_t bufsize, uint32_t esize, uint32_t n, crt_file *f);   /* FUN_004fd6ed */
uint32_t crt_fread(void *buf, uint32_t esize, uint32_t n, crt_file *f);   /* FUN_004fd783 */
int32_t crt_fseek_nolock(crt_file *f, int32_t off, int32_t whence);   /* FUN_004fd7a0 */
int32_t crt_fseek(crt_file *f, int32_t off, int32_t whence);       /* FUN_004fd82a */
int32_t crt_ftell_nolock(crt_file *f);                             /* FUN_004fd8af */
int32_t crt_ftell(crt_file *f);                                    /* FUN_004fda4c */
int32_t crt_fileno(crt_file *f);                                   /* FUN_005049c2 */
int32_t crt_flush(crt_file *f);                                    /* FUN_00504dd7 */
void crt_freebuf(crt_file *f);                                     /* FUN_00505126 */
crt_file *crt_openfile(const char *name, const char *mode, int32_t shflag, crt_file *f);   /* FUN_00505157 */
crt_file *crt_getstream(void);                                     /* FUN_00505420 */
int32_t crt_filbuf(crt_file *f);                                   /* FUN_005127ab */
void crt_getbuf(crt_file *f);                                      /* FUN_00519acc */
int32_t crt_get_fmode(int32_t *pmode);                             /* FUN_00521280 */
/* printf */
void crt_write_char(int32_t ch, crt_file *f, int32_t *pnum);       /* FUN_005005c6 (usercall: AL ch, ECX f, ESI pnum) */
void crt_write_multi_char(int32_t ch, int32_t n, crt_file *f, int32_t *pnum);   /* FUN_005005f9 */
void crt_write_string(const char *s, int32_t n, crt_file *f, int32_t *pnum);    /* FUN_0050061f */
int32_t crt_get_printf_count_output(void);                         /* FUN_004f87c9 */
/* args = the caller's argument area (4-byte slots; doubles 8 bytes) — retail's va_list */
int32_t crt_output_l(crt_file *f, const char *fmt, const crt_localeinfo *plocinfo, const uint32_t *args);   /* FUN_005006a6 */
int32_t crt_sprintf(char *buf, const char *fmt, ...);              /* FUN_004f6444 */
int32_t crt_sprintf_args(char *buf, const char *fmt, const uint32_t *args);   /* FUN_004f6444's body (hooks: retail's
                                                                               * argument area) */
int32_t crt_xtoa_s(uint32_t val, char *buf, uint32_t size, uint32_t radix, int32_t neg);   /* FUN_0051e2d7 (usercall:
                                                                               * EAX val, ECX buf) */
int32_t crt_itoa_s(int32_t val, char *buf, uint32_t size, int32_t radix);   /* FUN_0051e3b4 */
void crt_cfltcvt_init(void);                                       /* FUN_004f6966 */
/* exit */
int32_t crt_fflush_nolock(crt_file *f);                            /* FUN_00504e3f */
int32_t crt_flsall(int32_t flushflag);                             /* FUN_00504e87 (1 _flushall: the count; 0 fflush(NULL)) */
int32_t crt_flushall(void);                                        /* FUN_00504fb4 */
int32_t crt_fcloseall(void);                                       /* FUN_00504d38 */
void crt_endstdio(void);                                           /* FUN_004f8be1 (an __xp pre-terminator) */
void crt_termconout(void);                                         /* FUN_00521850 (an __xp pre-terminator) */
int32_t crt_commit(int32_t fh);                                    /* FUN_0051c6ce */

/* ---- printf's float conversion (crt_fltcvt.c); dbl = the double's two dwords (retail passes double *) ---- */
int32_t crt_cfltcvt_l(const uint32_t *dbl, char *buf, uint32_t size, int32_t fmt, int32_t prec, int32_t caps,
                      const crt_localeinfo *loc);                  /* FUN_005024be (_cfltcvt_tab[6]) */
int32_t crt_cfltcvt(const uint32_t *dbl, char *buf, uint32_t size, int32_t fmt, int32_t prec, int32_t caps);   /* FUN_00502546 */
int32_t crt_cftoe_l(const uint32_t *dbl, char *buf, uint32_t size, int32_t ndec, int32_t caps, const crt_localeinfo *loc);   /* FUN_00501d52 */
int32_t crt_cftoe(const uint32_t *dbl, char *buf, uint32_t size, int32_t ndec, int32_t caps);   /* FUN_00501e22 */
int32_t crt_cftoa_l(const uint32_t *dbl, char *buf, uint32_t size, int32_t ndec, int32_t caps, const crt_localeinfo *loc);   /* FUN_00501e42 */
int32_t crt_cftoa(const uint32_t *dbl, char *buf, uint32_t size, int32_t ndec, int32_t caps);   /* FUN_005021b5 */
int32_t crt_cftof_l(const uint32_t *dbl, char *buf, uint32_t size, int32_t ndec, const crt_localeinfo *loc);   /* FUN_005022cc */
int32_t crt_cftof(const uint32_t *dbl, char *buf, uint32_t size, int32_t ndec);   /* FUN_00502387 */
int32_t crt_cftog_l(const uint32_t *dbl, char *buf, uint32_t size, int32_t ndec, int32_t caps, const crt_localeinfo *loc);   /* FUN_005023a4 */
int32_t crt_cftog(const uint32_t *dbl, char *buf, uint32_t size, int32_t ndec, int32_t caps);   /* FUN_0050249e */
void crt_cropzeros_l(char *buf, const crt_localeinfo *loc);       /* FUN_00501aa4 (_cfltcvt_tab[8]) */
void crt_cropzeros(char *buf);                                     /* FUN_00501bd0 (_cfltcvt_tab[1]) */
void crt_forcdecpt_l(char *buf, const crt_localeinfo *loc);       /* FUN_00501a31 (_cfltcvt_tab[9]) */
void crt_forcdecpt(char *buf);                                     /* FUN_00501bbd (_cfltcvt_tab[3]) */
int32_t crt_positive(const double *d);                             /* FUN_00501b26 (_cfltcvt_tab[4]) */
int32_t crt_fptostr(char *buf, uint32_t size, int32_t digits, crt_strflt *pflt);   /* FUN_0051c121 */
crt_strflt *crt_fltout2(uint32_t lo, uint32_t hi, crt_strflt *flt, char *resultstr, uint32_t size);   /* FUN_0051c298 */
void crt_dtold(uint32_t *ld, const uint32_t *dbl);                 /* FUN_0051c1e0 (__dtold: 10 bytes written) */
int32_t crt_i10_output(uint32_t manlo, uint32_t manhi, uint16_t expw, int32_t ndigits, uint32_t flags,
                       crt_fos *fos);                              /* FUN_00520592 ($I10_OUTPUT; ld by value: 3 dwords) */
int32_t crt_tolower(int32_t c);                                    /* FUN_004fd1a2 */

/* ---- low-level I/O (crt_lowio.c) ---- */
static inline crt_ioinfo *crt_pioinfo(int32_t fh)                  /* _pioinfo(fh) */
{
    return g_crtio.pioinfo[fh >> CRT_IOINFO_L2E] + (fh & (CRT_IOINFO_ARRAY_ELTS - 1));
}
static inline crt_ioinfo *crt_pioinfo_safe(int32_t fh)             /* _pioinfo_safe: −1 / −2 → __badioinfo */
{
    return (fh == -1 || fh == -2) ? g_crtio.badioinfo : crt_pioinfo(fh);
}
int32_t crt_ioinit(void);                                          /* FUN_00504720 */
int32_t crt_alloc_osfhnd(void);                                    /* FUN_0051c9f4 */
int32_t crt_set_osfhnd(int32_t fh, intptr_t h);                    /* FUN_0051c7af */
int32_t crt_free_osfhnd(int32_t fh);                               /* FUN_0051c830 */
intptr_t crt_get_osfhandle(int32_t fh);                            /* FUN_0051c8b6 */
int32_t crt_lock_fhandle(int32_t fh);                              /* FUN_0051c92d */
void crt_unlock_fhandle(int32_t fh);                               /* FUN_0051c9cd */
int32_t crt_tsopen_nolock(int32_t *pfh, int32_t *punlock, const char *path, int32_t oflag, int32_t shflag,
                          int32_t pmode);                          /* FUN_0051cca4 (usercall: EAX pfh) */
int32_t crt_sopen_helper(const char *path, int32_t oflag, int32_t shflag, int32_t pmode, int32_t *pfh,
                         int32_t secure);                          /* FUN_0051d479 */
int32_t crt_sopen_s(int32_t *pfh, const char *path, int32_t oflag, int32_t shflag, int32_t pmode);   /* FUN_0051d577 */
int32_t crt_read_nolock(int32_t fh, void *buf, uint32_t n);        /* FUN_005128d6 */
int32_t crt_read(int32_t fh, void *buf, uint32_t n);               /* FUN_00512e98 */
int32_t crt_lseek_nolock(int32_t fh, int32_t pos, uint32_t method);   /* FUN_00512f95 */
int32_t crt_lseek(int32_t fh, int32_t pos, uint32_t method);       /* FUN_0051300a */
int64_t crt_lseeki64_nolock(int32_t fh, int64_t pos, uint32_t method);   /* FUN_0051911f */
int32_t crt_close_nolock(int32_t fh);                              /* FUN_00504fbd */
int32_t crt_close(int32_t fh);                                     /* FUN_00505059 */
