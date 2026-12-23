/* crt_core.h — the MSVC 2008 (VC9, /MT libcmt) C runtime as retail ys6_win_dx9.exe links it, ported for the standalone
 * (docs/plans/standalone.md step 4): the shared core every crt_*.c uses — the per-thread data (_tiddata, FLS / TLS), errno,
 * the lock table, the encoded pointers, the invalid-parameter / fatal-error paths, the heap entry points (crt_heap.c) and
 * the mem / str primitives (crt_mem.c).
 *
 * Model: OpenSummoners src/msvc_crt.{c,h}. Rules:
 *  - every OS effect through one *_calls field per retail call site (comment: site → [IAT slot] import; depth = ESP below
 *    the function's entry ESP at the call, tools/ida/spdelta.py); rhost binds the fields to retail's IAT slots
 *    (crt_bind.inc), so its deterministic platform (virtual clock, hermetic files, heap arena) stays under the port CRT;
 *  - CRT state lives where retail keeps it: every global behind a *_refs pointer (retail VA in the comment; defaults =
 *    private statics for the plain port build, rhost binds the retail addresses);
 *  - CRT-internal calls between ported functions are direct; calls into game code (WinMain, the static initializers, atexit
 *    callbacks, thread start routines, the new handler) go through the pointer retail calls (a table entry / a decoded
 *    pointer) — in the standalone every such retail VA is a thunk onto its port.
 * Function names: crt_<retail name>; each definition's leading comment cites FUN_00xxxxxx. */
#pragma once
#include <stdint.h>
/* a retail address of the C runtime as this edition has it (written: Ys VI's) */
#ifdef DE_GAME_YSF
#include "crt_va_ysf.h"   /* generated: tools/xgame/crtmap.py */
#define CRT_VA(va) CRT_YSF_##va
#else
#define CRT_VA(va) va
#endif
#include <windows.h>

#define CRT_A(p) ((uint32_t)(uintptr_t)(p))   /* a pointer as retail's 32-bit value */
#define CRT_P(v) ((void *)(uintptr_t)(uint32_t)(v))

/* ---- errno values (VC9 errno.h) ---- */
enum { CRT_EPERM = 1, CRT_ENOENT = 2, CRT_EBADF = 9, CRT_EAGAIN = 11, CRT_ENOMEM = 12, CRT_EACCES = 13, CRT_EEXIST = 17,
       CRT_EINVAL = 22, CRT_EMFILE = 24, CRT_ENOSPC = 28, CRT_ERANGE = 34, CRT_STRUNCATE = 80 };

/* ---- the per-thread data: VC9 _tiddata, 0x214 bytes (_calloc_crt(1, 0x214) in __mtinit / __getptd_noexit) ---- */
enum {
    PTD_TID = 0x00,          /* GetCurrentThreadId */
    PTD_THANDLE = 0x04,      /* −1 for the main thread; _beginthreadex: the thread handle */
    PTD_ERRNO = 0x08,
    PTD_DOSERRNO = 0x0c,
    PTD_FPDS = 0x10,
    PTD_HOLDRAND = 0x14,     /* rand's seed (srand; _initptd: 1) */
    PTD_TOKEN = 0x18,        /* strtok */
    PTD_MTOKEN = 0x20,       /* _mbstok */
    PTD_ERRMSG = 0x24,       /* the blocks _freefls frees: +0x24 +0x2c +0x34 +0x3c +0x40 +0x44 +0x48 */
    PTD_INITADDR = 0x54,     /* _beginthreadex: the start routine */
    PTD_INITARG = 0x58,      /*                 its argument */
    PTD_PXCPTACTTAB = 0x5c,  /* .rdata 0x53c900 _XcptActTab (the default; _freefls frees any other) */
    PTD_TPXCPTINFO = 0x60,
    PTD_TFPECODE = 0x64,
    PTD_MBCINFO = 0x68,      /* pthreadmbcinfo (default 0x56c810 __initialmbcinfo; refcount at +0) */
    PTD_LOCINFO = 0x6c,      /* pthreadlocinfo (default 0x56ce18 → __initiallocinfo 0x56cd40) */
    PTD_OWNLOCALE = 0x70,    /* _ownlocale: 1 (bit 1: _LocaleUpdate's "updated" flag) */
    PTD_TERMINATE = 0x78,
    PTD_TRANSLATOR = 0x80,   /* _set_se_translator */
    PTD_SETLOC = 0x9c,       /* _setloc_struct, 0x134 bytes (crt_locale.h crt_setloc: cachein +0x2c = ptd+0xc8, cacheout +0xaf =
                              * ptd+0x14b — _initptd writes 'C' to both; _Loc_c at ptd+0x1d0) */
    PTD_ENCODE = 0x1f8,      /* GetProcAddress(kernel32, "EncodePointer") */
    PTD_DECODE = 0x1fc,      /*                          "DecodePointer" */
    PTD_SIZE = 0x214
};
#define PTD32(p, o) (*(uint32_t *)((uint8_t *)(p) + (o)))

/* ---- lock numbers (VC9 mtdll.h) ---- */
enum { CRT_SIGNAL_LOCK = 0, CRT_IOB_SCAN_LOCK = 1, CRT_TMPNAM_LOCK = 2, CRT_CONIO_LOCK = 3, CRT_HEAP_LOCK = 4,
       CRT_UNDNAME_LOCK = 5, CRT_TIME_LOCK = 6, CRT_ENV_LOCK = 7, CRT_EXIT_LOCK1 = 8, CRT_POPEN_LOCK = 9,
       CRT_LOCKTAB_LOCK = 10, CRT_OSFHND_LOCK = 11, CRT_SETLOCALE_LOCK = 12, CRT_MB_CP_LOCK = 13, CRT_TYPEINFO_LOCK = 14,
       CRT_DEBUG_LOCK = 15, CRT_STREAM_LOCKS = 16, CRT_LAST_STREAM_LOCK = 16 + 20 - 1, CRT_TOTAL_LOCKS = 36 };

/* ---- the core's retail globals (crt_core.c / crt_heap.c / crt_mem.c own them; the other modules read them) ---- */
typedef struct crt_lockent { CRITICAL_SECTION *cs; int32_t kind; } crt_lockent;   /* kind 1 = preallocated (lclcritsects) */
typedef struct crt_core_refs {
    /* the heap */
    uint32_t *crtheap;                    /* 0x5e759c _crtheap (HeapCreate) */
    int32_t *active_heap;                 /* 0x5e780c __active_heap (_heap_init: 1 = __SYSTEM_HEAP, never 3 here) */
    uint32_t *sbh_threshold;              /* 0x5e781c __sbh_threshold (read only on the V6 path) */
    int32_t *newmode;                     /* 0x5e75a0 _newmode (_set_new_mode 0x4fccfe) */
    uint32_t *maxwait;                    /* 0x5e7580 __crtheap's _maxwait (the *_crt retry loop) */
    uint32_t *pnhheap;                    /* 0x5e6d60 _pnhHeap: the encoded new handler (_set_new_handler 0x4fcd52) */
    /* per-thread data */
    uint32_t *flsindex;                   /* 0x56c510 __flsindex (−1 none) */
    uint32_t *tlsindex;                   /* 0x56c514 __getvalueindex (holds FlsGetValue's encoded... see crt_core.c) */
    uint32_t *pfls_alloc;                 /* 0x5e7084 gpFlsAlloc (encoded) */
    uint32_t *pfls_getvalue;              /* 0x5e7088 gpFlsGetValue (encoded) */
    uint32_t *pfls_setvalue;              /* 0x5e708c gpFlsSetValue (encoded) */
    uint32_t *pfls_free;                  /* 0x5e7090 gpFlsFree (encoded) */
    int32_t *errno_noptd;                 /* 0x56c6b0 ErrnoNoMem: errno when no _tiddata */
    uint32_t *doserrno_noptd;             /* 0x56c6b4 DoserrorNoMem */
    const int32_t *errtable;              /* .data 0x56c548 errtable: 45 {oserr, errno} pairs */
    crt_lockent *locktable;               /* 0x56c6e0 _locktable[36] */
    CRITICAL_SECTION *lclcritsects;       /* 0x5e73d0 the preallocated critical sections */
    const void *xcptacttab;               /* .rdata 0x53c900 _XcptActTab (the ptd's default) */
    /* __initialmbcinfo 0x56c810 / __ptlocinfo 0x56ce18: crt_locale.h g_crtloc.initialmbcinfo / .ptlocinfo */
    const uint16_t *kernel32_w;           /* .rdata 0x53c7c4 L"KERNEL32.DLL" */
    /* the exit / error paths */
    uint32_t *exitflag_lock;              /* 0x5e6d30 _C_Exit_Done */
    uint32_t *exitflag;                   /* 0x5e6d2c _C_Termination_Done */
    uint8_t *exitflag_tmp;                /* 0x5e6d28 _exitflag */
    uint32_t *onexitbegin;                /* 0x5e896c __onexitbegin (encoded) */
    uint32_t *onexitend;                  /* 0x5e8968 __onexitend (encoded) */
    uint32_t *exit_fn;                    /* 0x56c080 the encoded _exit _amsg_exit calls (__init_pointers) */
    uint32_t *inval_handler;              /* 0x5e6d50 __pInvalidArgHandler (encoded) */
    uint32_t *app_type;                   /* 0x56c410 __app_type (1 console, 2 GUI) */
    uint32_t *error_mode;                 /* 0x5e6d5c __error_mode */
    /* startup */
    uint32_t *security_cookie;            /* 0x56c064 __security_cookie (every /GS function, game code too) */
    uint32_t *security_cookie_c;          /* 0x56c068 __security_cookie_complement */
    char **acmdln;                        /* 0x5e7944 _acmdln (GetCommandLineA) */
    char **aenvptr;                       /* 0x5e6d54 _aenvptr (the environment copy; freed by _setenvp) */
    int32_t *argc;                        /* 0x5e6d04 __argc (game: ParseCommandLine 0x406270) */
    char ***argv;                         /* 0x5e6d08 __argv (game: ParseCommandLine 0x406270) */
    char ***environ_;                     /* 0x5e6d10 _environ */
    char **pgmptr;                        /* 0x5e6d20 _pgmptr (game: SetCurrentDirFromAppPath 0x4c76e0) */
    char *pgmname;                        /* 0x5e75a8 _pgmname[MAX_PATH + 1] (0x5e76ac: its NUL guard) */
    uint32_t *env_initialized;            /* 0x5e8964 __env_initialized */
    uint32_t *mbctype_initialized;        /* 0x5e8970 __mbctype_initialized (else __initmbctable 0x503ee7) */
    uint32_t *envstr_mode;                /* 0x5e76b0 __crtGetEnvironmentStringsA's f_use (1 W, 2 A) */
    uint32_t *dyn_tls_init;               /* 0x5e8974 __dyn_tls_init_callback (NULL here) */
    /* floating point */
    uint32_t *sse2_available;             /* 0x5e7940 __sse2_available (memcpy / memset / _ftol2 / _control87) */
    uint32_t *use_sse2_mathfcns;          /* 0x5e782c __use_sse2_mathfcns */
    uint32_t *fpmath_hook;                /* .rdata 0x53bfb0 _FPinit → __fpmath 0x4f69db (cinit calls it if set) */
    uint32_t *adjust_fdiv;                /* 0x5e6cfc _adjust_fdiv */
    uint32_t *daz_ok;                     /* 0x56ce48 ___set_fpsr_sse2's "DAZ accepted" (cleared when ldmxcsr faults) */
    /* the encoded hooks __init_pointers sets (all to the encoded NULL) */
    uint32_t *sigabrt_act;                /* 0x5e7538 (sub_503775: ctrlc / abort action) */
    uint32_t *purecall;                   /* 0x5e709c __pPurecall (sub_4FF077) */
    uint32_t *sigint_act;                 /* 0x5e7534 (sub_50365E: atomic store) */
    uint32_t *sigs;                       /* 0x5e7520 .. 0x5e752c four signal actions (SetRuntimeState_503162) */
    uint32_t *terminate_hook;             /* 0x5e70a0 __pInconsistency (_initp_eh_hooks: encoded 0x50026d terminate) */
    uint32_t *watson_flag;                /* 0x5e7808 (sub_5110AB: zeroed before _invoke_watson) */
    /* operator new's std::bad_alloc (0x5e6d44 bit 0: built once, 0x5e6d38 the object) */
    uint32_t *nomem_once;                 /* 0x5e6d44 */
    uint8_t *nomem_obj;                   /* 0x5e6d38 std::bad_alloc (12 bytes) */
    const void *ti_badalloc;              /* .rdata 0x54dce8 _TI2?AVbad_alloc@std@@ (the throw info) */
    uint32_t badalloc_dtor;               /* .text 0x52a95a the atexit'd destructor of 0x5e6d38 */
    /* the PE image (__ImageBase 0x400000: _IsNonwritableInCurrentImage, the managed-app test) */
    const uint8_t *image_base;            /* 0x400000 */
    /* the initializer tables (.rdata; entries = retail VAs) */
    const uint32_t *xi_a, *xi_z;          /* 0x52b5e8 .. 0x52b604 C initializers (_initterm_e: int (*)(void)) */
    const uint32_t *xc_a, *xc_z;          /* 0x52b47c .. 0x52b5e4 C++ initializers (90 slots; the static ctors 0x529xxx) */
    const uint32_t *xp_a, *xp_z;          /* 0x52b608 .. 0x52b614 pre-terminators (0x521850, 0x4f8be1) */
    const uint32_t *xt_a, *xt_z;          /* 0x52b618 .. 0x52b61c terminators (empty) */
    const uint32_t *rtc_ia, *rtc_iz;      /* 0x54da4c .. 0x54da4c _RTC_Initialize's table (empty) */
    const uint32_t *rtc_ta, *rtc_tz;      /* 0x54da54 .. 0x54da54 _RTC_Terminate's table (empty) */
    const uint32_t *tls_hook1;            /* .rdata 0x53bfb4 (→ nullsub 0x4f6965: _threadstartex's __dyn_tls hook) */
    const uint32_t *tls_hook2;            /* .rdata 0x53bfb8 (→ 0x4f6965: _endthreadex's) */
    uint32_t *cfltcvt_tab;                /* 0x56c6b8 _cfltcvt_tab[10] (encoded in place by _initp_misc_cfltcvt_tab 0x502569) */
    const int32_t *rterrs;                /* .data 0x56c458 rterrs[23] {code, const char *text} (_NMSG_WRITE) */
    char *nmsg_buf;                       /* 0x5e6d70 outmsg[0x314] ("Runtime Error!\n\nProgram: ...") */
    /* the callbacks retail hands to the OS / its tables: retail VAs (rhost) or the port's own (plain build) — in the
     * standalone a retail VA is only safe if rhost thunks it onto the port */
    uint32_t freefls;                     /* .text 0x4febc2 __freefls@4 (FlsAlloc's callback) */
    uint32_t crt_tls_alloc;               /* .text 0x4fe991 __crtTlsAlloc@4 (the no-FLS fallback) */
    uint32_t threadstartex;               /* .text 0x4fd308 __threadstartex@4 (CreateThread's start routine) */
    uint32_t exit_;                       /* .text 0x4f6f4d _exit (__init_pointers encodes it into 0x56c080) */
    uint32_t terminate_;                  /* .text 0x50026d terminate (_initp_eh_hooks) */
    uint32_t rtc_terminate;               /* .text 0x502c17 _RTC_Terminate (_cinit's atexit) */
    uint32_t cxx_uef;                     /* .text 0x511661 __CxxUnhandledExceptionFilter (xi 0x5116a3) */
} crt_core_refs;
extern crt_core_refs g_crt;

/* ---- the core (crt_core.c) ---- */
int32_t *crt_errno(void);                 /* FUN_00501280 _errno */
uint32_t *crt_doserrno(void);             /* FUN_00501293 __doserrno */
int32_t crt_get_errno_from_oserr(uint32_t oserr);   /* FUN_0050123e */
void crt_dosmaperr(uint32_t oserr);       /* FUN_005012a6 _dosmaperr */
uint8_t *crt_getptd_noexit(void);         /* FUN_004feb2f */
uint8_t *crt_getptd(void);                /* FUN_004feba8 (_amsg_exit(16) on failure) */
void crt_initptd(uint8_t *ptd, uint8_t *locinfo);   /* FUN_004fea48 */
void crt_lock(int32_t n);                 /* FUN_00502bbe _lock */
void crt_unlock(int32_t n);               /* FUN_00502acc _unlock */
int32_t crt_mtinitlocknum(int32_t n);     /* FUN_00502afb */
BOOL crt_init_critsec(CRITICAL_SECTION *cs, DWORD spin);   /* FUN_00503784 __crtInitCritSecAndSpinCount */
uint32_t crt_encode_pointer(uint32_t p);  /* FUN_004fe8a4 */
uint32_t crt_decode_pointer(uint32_t p);  /* FUN_004fe91f */
uint32_t crt_encoded_null(void);          /* FUN_004fe916 */
/* _invalid_parameter(NULL, NULL, NULL, 0, 0) — what every VC9 release-mode check calls (0x4fbee8; returns when a
 * handler is installed, else _invoke_watson: terminates) */
void crt_invalid_parameter(void);         /* FUN_004fbee8 */
__attribute__((noreturn)) void crt_amsg_exit(int32_t code);   /* FUN_004f6c4f */
void crt_nmsg_write(int32_t code);        /* FUN_004fe680 */
HMODULE crt_waiting_on_module_handle(LPCWSTR name);   /* FUN_004f6c1f */
void crt_lockexit(void);                  /* FUN_004f6cbb */
void crt_unlockexit(void);                /* FUN_004f6cc4 */
void crt_zero_reset(uint32_t *self);      /* FUN_004d31e0 (thiscall) */
uint32_t *crt_zero_init(uint32_t *self);  /* FUN_004e8cd0 (thiscall) */

/* ---- the heap (crt_heap.c): system heap (HeapAlloc on _crtheap), see docs/findings/msvc-crt.md ---- */
int32_t crt_heap_init(int32_t mt);        /* FUN_0050e45f */
void *crt_malloc(uint32_t n);             /* FUN_004fb061 */
void crt_free(void *p);                   /* FUN_004fb15f */
void *crt_calloc_impl(uint32_t num, uint32_t size, int32_t *perr);   /* FUN_00513151 */
void *crt_calloc(uint32_t num, uint32_t size);   /* FUN_004fdf74 */
void *crt_realloc(void *p, uint32_t n);   /* FUN_0051c438 */
uint32_t crt_msize(void *p);              /* FUN_0050b040 */
void *crt_malloc_crt(uint32_t n);         /* FUN_00504c07 */
void *crt_calloc_crt(uint32_t num, uint32_t size);   /* FUN_00504c4c */
void *crt_realloc_crt(void *p, uint32_t n);   /* FUN_00504c98 */
int32_t crt_callnewh(uint32_t n);         /* FUN_004fcd9e _callnewh */
void *crt_new(uint32_t n);                /* FUN_004f87fa operator new */
void *crt_new_arr(uint32_t n);            /* FUN_004f5c68 operator new[] */
void crt_delete(void *p);                 /* FUN_004f5f4d operator delete */
void crt_delete_arr(void *p);             /* FUN_004f5e66 operator delete[] */
void crt_aligned_free(void *p);           /* FUN_004fad2d */
void crt_freea(void *p);                  /* FUN_004fdad0 _freea */

/* ---- mem / str (crt_mem.c): retail's semantics (the *_s error returns + errno); plain bodies where only the result
 * is observable (memcpy's SSE2 / dword paths are an implementation detail: identical bytes) ---- */
void *crt_memcpy(void *d, const void *s, uint32_t n);    /* FUN_004f6600 (memmove semantics: overlap-safe) */
void *crt_memset(void *d, int32_t c, uint32_t n);        /* FUN_004f6a50 */
int32_t crt_memcmp(const void *a, const void *b, uint32_t n);   /* FUN_005096bd */
uint32_t crt_strlen(const char *s);                     /* FUN_004fdfc0 */
int32_t crt_strcmp(const char *a, const char *b);        /* FUN_004fe4c0 */
char *crt_strchr(const char *s, int32_t c);              /* FUN_004fb9b0 */
char *crt_strrchr(const char *s, int32_t c);             /* FUN_004fa970 */
uint32_t crt_strcspn(const char *s, const char *set);    /* FUN_00507860 */
int32_t crt_strcpy_s(char *d, uint32_t n, const char *s);   /* FUN_00504275 */
int32_t crt_strcat_s(char *d, uint32_t n, const char *s);   /* FUN_005077dd */
int32_t crt_strncpy_s(char *d, uint32_t n, const char *s, uint32_t cnt);   /* FUN_005078a6 */
int32_t crt_memcpy_s(void *d, uint32_t dn, const void *s, uint32_t n);    /* FUN_004f720d */

uint32_t crt_set_new_handler(uint32_t fn); /* FUN_004fcd52 (fn: a retail VA / port function; returns the old one) */
int32_t crt_set_new_mode(uint32_t mode);  /* FUN_004fccfe */
__attribute__((noreturn)) void crt_invoke_watson(void);   /* FUN_004fbd81 */
int32_t crt_set_error_mode(int32_t mode); /* FUN_0051874a */
void crt_ff_msgbanner(void);              /* FUN_004fe851 */
__attribute__((noreturn)) void crt_exit(int32_t code);    /* FUN_004f6f37 exit */
__attribute__((noreturn)) void crt__exit(int32_t code);   /* FUN_004f6f4d _exit */
void crt_cexit(void);                     /* FUN_004f6f63 */
void crt_rtc_terminate(void);              /* FUN_00502c17 _RTC_Terminate (the atexit'd one) */
void crt_c_exit(void);                    /* FUN_004f6f72 */
__attribute__((noreturn)) void crt_exit_process(uint32_t code);   /* FUN_004f6ca3 __crtExitProcess */
int32_t crt_atexit(uint32_t fn);          /* FUN_004fa514 (fn: a retail VA or a port function, called as void (*)(void)) */
uint32_t crt_onexit(uint32_t fn);         /* FUN_004fa4d8 */
int32_t crt_initonexit(void);             /* FUN_004fa4a7 (xi) */
void crt_srand(uint32_t seed);            /* FUN_004fb12b */
int32_t crt_rand(void);                   /* FUN_004fb13d */
uint32_t crt_set_se_translator(uint32_t fn);   /* FUN_004f90ae */
void WINAPI crt_freefls(void *ptd);       /* FUN_004febc2 */
void crt_freeptd(uint8_t *ptd);           /* FUN_004fecf1 */
int32_t crt_mtinit(void);                 /* FUN_004fed6b */
void crt_mtterm(void);                    /* FUN_004fea0b */
int32_t crt_mtinitlocks(void);            /* FUN_00502a2a */
void crt_mtdeletelocks(void);             /* FUN_00502a75 */
void *crt_set_flsgetvalue(void);          /* FUN_004fe9ba */
void *crt_fls_getvalue(uint32_t idx);     /* FUN_004fe99a __fls_getvalue@4 */
uint32_t crt_get_flsindex(void);          /* FUN_004fe9b4 __get_flsindex */
BOOL crt_fls_setvalue(uint32_t idx, void *v);   /* FUN_004fe9ee __fls_setvalue@8 */
void crt_init_pointers(void);             /* FUN_004f6f81 */
void *crt_aligned_malloc(uint32_t n, uint32_t align);   /* FUN_004fad47 */
void *crt_aligned_offset_malloc(uint32_t n, uint32_t align, uint32_t off);   /* FUN_004fac2a */
/* the eh vector iterators (stdcall in retail; ctor / dtor: thiscall member functions given as retail VAs or ports) */
typedef void (__attribute__((thiscall)) *crt_member_fn)(void *self);
void crt_vec_ctor(uint8_t *p, uint32_t size, int32_t n, crt_member_fn ctor, crt_member_fn dtor);   /* FUN_004fb1ed */
void crt_vec_dtor(uint8_t *p, uint32_t size, int32_t n, crt_member_fn dtor);                      /* FUN_004fb2c2 */

/* ---- startup / floating point (crt_start.c) ---- */
__attribute__((noreturn)) void crt_entry(void);   /* FUN_004fc75b (the PE entry) */
int32_t crt_tmain_startup(void);          /* FUN_004fc5dd */
void crt_security_init_cookie(void);      /* FUN_00511b89 */
int32_t crt_cinit(int32_t floatinit);     /* FUN_004f6d86 */
typedef uint32_t (*crt_entry_call)(uint32_t va);   /* calls a table entry by its retail VA */
uint32_t crt_call_va(uint32_t va);        /* the plain call */
void crt_initterm(const uint32_t *a, const uint32_t *z, crt_entry_call call);     /* FUN_004f6ccd */
int32_t crt_initterm_e(const uint32_t *a, const uint32_t *z, crt_entry_call call);   /* FUN_004f6cea */
int32_t crt_setargv(void);                /* FUN_00511997 */
int32_t crt_setenvp(void);                /* FUN_00511710 */
char *crt_get_environment_strings(void);  /* FUN_00511a52 */
char *crt_wincmdln(void);                 /* FUN_005116b1 */
int32_t crt_is_nonwritable(uint32_t va);  /* FUN_00502cd0 */
uint32_t crt_control87(uint32_t nv, uint32_t mask);   /* FUN_004f8054 */
int32_t crt_controlfp_s(uint32_t *cur, uint32_t nv, uint32_t mask);   /* FUN_005042dd */
void crt_fpmath(int32_t floatinit);       /* FUN_004f69db */
int32_t crt_sse2_mathfcns_init(void);     /* FUN_0050b3c1 (xi) */
int32_t crt_get_sse2_info(void);          /* FUN_005019c2 */
int32_t crt_init_sse2_available(void);    /* FUN_00501a24 (xi) */
int32_t crt_init_cxx_uef(void);           /* FUN_005116a3 (xi) */

/* ---- threads (crt_thread.c) ---- */
uint32_t crt_beginthreadex(void *sec, uint32_t stack, uint32_t start, void *arg, uint32_t flags, uint32_t *tid);   /* FUN_004fd38b
                                           * (start: the routine's retail VA / port function, unsigned __stdcall (void *)) */
DWORD WINAPI crt_threadstartex(void *ptd);   /* FUN_004fd308 */
__attribute__((noreturn)) void crt_endthreadex(uint32_t code);   /* FUN_004fd28a */

/* ---- the OS calls, one field per retail call site: site → [IAT slot] import; depth below the function's entry ESP
 * (tools/ida/spdelta.py; the depths inside __SEH_prolog4 functions were taken before spdelta modelled its frame: add
 * S + 0x1c there). A register-loaded slot (mov reg, [IAT]; call reg …) is one field for all its calls. ---- */
typedef struct crt_core_calls {
    /* 0x50e45f _heap_init */
    HANDLE (WINAPI *hi_create)(DWORD, SIZE_T, SIZE_T);        /* 0x50e474 → [0x52b0c4] HeapCreate (mt == 0, 0x1000, 0); 0x10 */
    /* 0x4fb061 malloc */
    LPVOID (WINAPI *ma_alloc)(HANDLE, DWORD, SIZE_T);         /* 0x4fb0d8 → edi = [0x52b0c0] HeapAlloc (0, n ? n : 1); 0x1c */
    /* 0x4fb15f free */
    BOOL (WINAPI *fr_free)(HANDLE, DWORD, LPVOID);            /* 0x4fb1c7 → [0x52b0bc] HeapFree (0); 0x14 */
    DWORD (WINAPI *fr_lasterr)(void);                         /* 0x4fb1d8 → [0x52b234] GetLastError; 8 */
    /* 0x513151 _calloc_impl */
    LPVOID (WINAPI *ci_alloc)(HANDLE, DWORD, SIZE_T);         /* 0x51320f → [0x52b0c0] HeapAlloc (HEAP_ZERO_MEMORY); 0x14 */
    /* 0x51c438 realloc */
    LPVOID (WINAPI *ra_alloc_v6)(HANDLE, DWORD, SIZE_T);      /* 0x51c515 → [0x52b0c0] HeapAlloc (the V6 path: dead); 0x14 */
    LPVOID (WINAPI *ra_realloc_v6)(HANDLE, DWORD, LPVOID, SIZE_T);   /* 0x51c56c → [0x52b180] HeapReAlloc (V6: dead); 0x18 */
    DWORD (WINAPI *ra_lasterr_nh)(void);                      /* 0x51c5b3 → [0x52b234] GetLastError (the new handler declined; the V6 path joins it); 8 */
    LPVOID (WINAPI *ra_realloc)(HANDLE, DWORD, LPVOID, SIZE_T);   /* 0x51c5ed → [0x52b180] HeapReAlloc (0); 0x18 */
    DWORD (WINAPI *ra_lasterr)(void);                         /* 0x51c640 → [0x52b234] GetLastError (_newmode 0); 8 */
    /* 0x50b040 _msize */
    SIZE_T (WINAPI *ms_size)(HANDLE, DWORD, LPCVOID);         /* 0x50b0c2 → [0x52b184] HeapSize (0); 0x14 */
    /* 0x504c07 / 0x504c4c / 0x504c98 the *_crt retries */
    void (WINAPI *mc_sleep)(DWORD);                           /* 0x504c28 → [0x52b280] Sleep; 0x10 */
    void (WINAPI *cc_sleep)(DWORD);                           /* 0x504c74 → [0x52b280] Sleep; 0x10 */
    void (WINAPI *rc_sleep)(DWORD);                           /* 0x504cc2 → [0x52b280] Sleep; 0x10 */
    /* 0x4fed6b _mtinit */
    HMODULE (WINAPI *mt_gmh)(LPCWSTR);                        /* 0x4fed75 → [0x52b284] GetModuleHandleW (L"KERNEL32.DLL"); 0xc */
    FARPROC (WINAPI *mt_gpa)(HMODULE, LPCSTR);                /* 0x4fed9c / a9 / b6 / c3 → esi = [0x52b208] GetProcAddress
                                                               * ("FlsAlloc" / "FlsGetValue" / "FlsSetValue" / "FlsFree"); 0xc */
    DWORD (WINAPI *mt_tlsalloc)(void);                        /* 0x4fee13 → [0x52b1d8] TlsAlloc; 4 */
    BOOL (WINAPI *mt_tlsset)(DWORD, LPVOID);                  /* 0x4fee2e → esi = [0x52b1d4] TlsSetValue (index, FlsGetValue); 0xc */
    DWORD (WINAPI *mt_tid)(void);                             /* 0x4feedd → [0x52b228] GetCurrentThreadId; 0x10 */
    /* the fallbacks _mtinit stores when kernel32 has no FLS (their addresses, encoded: IAT slot values) */
    LPVOID (WINAPI *mt_tlsget_fb)(DWORD);                     /* [0x52b1dc] TlsGetValue (as gpFlsGetValue) */
    BOOL (WINAPI *mt_tlsset_fb)(DWORD, LPVOID);               /* [0x52b1d4] TlsSetValue (as gpFlsSetValue) */
    BOOL (WINAPI *mt_tlsfree_fb)(DWORD);                      /* [0x52b1d0] TlsFree (as gpFlsFree) */
    /* 0x4fe991 __crtTlsAlloc@4 */
    DWORD (WINAPI *ta_alloc)(void);                           /* 0x4fe991 → [0x52b1d8] TlsAlloc (jmp-like; the callback ignored); 4 */
    /* 0x4fea0b _mtterm */
    BOOL (WINAPI *tt_free)(DWORD);                            /* 0x4fea36 → [0x52b1d0] TlsFree; 4 / 8 (SEVERAL) */
    /* 0x502a75 _mtdeletelocks */
    void (WINAPI *dl_delete)(LPCRITICAL_SECTION);             /* 0x502a92 / 0x502abc → ebx = [0x52b100] DeleteCriticalSection; 0x10 / 0xc */
    /* 0x4feb2f _getptd_noexit */
    DWORD (WINAPI *gp_lasterr)(void);                         /* 0x4feb33 → [0x52b234] GetLastError; 8 */
    DWORD (WINAPI *gp_tid)(void);                             /* 0x4feb85 → [0x52b228] GetCurrentThreadId; 0x10 */
    void (WINAPI *gp_setlasterr)(DWORD);                      /* 0x4feb9d → [0x52b1cc] SetLastError; 0xc / 0x14 (SEVERAL) */
    /* 0x4fea48 _initptd */
    HMODULE (WINAPI *ip_gmh)(LPCWSTR);                        /* 0x4fea5a → [0x52b284] GetModuleHandleW; 0xc */
    FARPROC (WINAPI *ip_gpa)(HMODULE, LPCSTR);                /* 0x4fea8e / 0x4fea9e → ebx = [0x52b208] GetProcAddress
                                                               * ("EncodePointer" / "DecodePointer"); 0x10 */
    LONG (WINAPI *ip_inc)(LONG volatile *);                   /* 0x4feacd → [0x52b278] InterlockedIncrement; 0xc */
    /* 0x4febc2 _freefls */
    LONG (WINAPI *ff_dec)(LONG volatile *);                   /* 0x4fec60 → [0x52b268] InterlockedDecrement; 0xc */
    /* 0x4fecf1 _freeptd */
    LPVOID (WINAPI *fp_tlsget)(DWORD);                        /* 0x4fed12 / 0x4fed24 → esi = [0x52b1dc] TlsGetValue; 0xc / 0x10 */
    BOOL (WINAPI *fp_tlsset)(DWORD, LPVOID);                  /* 0x4fed57 → [0x52b1d4] TlsSetValue (NULL); 0xc / 0x14 (SEVERAL) */
    /* 0x4fe9ba __set_flsgetvalue */
    LPVOID (WINAPI *fg_tlsget)(DWORD);                        /* 0x4fe9c3 → [0x52b1dc] TlsGetValue; 8 */
    BOOL (WINAPI *fg_tlsset)(DWORD, LPVOID);                  /* 0x4fe9e4 → [0x52b1d4] TlsSetValue; 0xc */
    /* 0x4fe99a __fls_getvalue (InvokeTlsCallback) */
    LPVOID (WINAPI *fv_tlsget)(DWORD);                        /* 0x4fe9a8 → [0x52b1dc] TlsGetValue; 0xc */
    /* 0x4fe8a4 _encode_pointer */
    LPVOID (WINAPI *en_tlsget)(DWORD);                        /* 0x4fe8b6 / 0x4fe8cd → esi = [0x52b1dc] TlsGetValue; 0xc / 0x10 */
    HMODULE (WINAPI *en_gmh)(LPCWSTR);                        /* 0x4fe8e3 → [0x52b284] GetModuleHandleW; 0xc */
    FARPROC (WINAPI *en_gpa)(HMODULE, LPCSTR);                /* 0x4fe8fe → [0x52b208] GetProcAddress ("EncodePointer"); 0x10 */
    /* 0x4fe91f _decode_pointer */
    LPVOID (WINAPI *de_tlsget)(DWORD);                        /* 0x4fe931 / 0x4fe948 → esi = [0x52b1dc] TlsGetValue; 0xc / 0x10 */
    HMODULE (WINAPI *de_gmh)(LPCWSTR);                        /* 0x4fe95e → [0x52b284] GetModuleHandleW; 0xc */
    FARPROC (WINAPI *de_gpa)(HMODULE, LPCSTR);                /* 0x4fe979 → [0x52b208] GetProcAddress ("DecodePointer"); 0x10 */
    /* 0x4f6c1f __crt_waiting_on_module_handle */
    void (WINAPI *wm_sleep)(DWORD);                           /* 0x4f6c2b → [0x52b280] Sleep; 8 / 0xc (SEVERAL) */
    HMODULE (WINAPI *wm_gmh)(LPCWSTR);                        /* 0x4f6c34 → [0x52b284] GetModuleHandleW; 8 */
    /* 0x502acc _unlock / 0x502bbe _lock / 0x503784 __crtInitCritSecAndSpinCount */
    void (WINAPI *ul_leave)(LPCRITICAL_SECTION);              /* 0x502adb → [0x52b0fc] LeaveCriticalSection; 8 */
    void (WINAPI *lk_enter)(LPCRITICAL_SECTION);              /* 0x502be8 → [0x52b0f8] EnterCriticalSection; 0xc */
    BOOL (WINAPI *cs_init)(LPCRITICAL_SECTION, DWORD);        /* 0x50379a → [0x52b1c0] InitializeCriticalSectionAndSpinCount; 0x10 */
    /* 0x4fbd81 _invoke_watson */
    BOOL (WINAPI *wa_dbg)(void);                              /* 0x4fbe5d → [0x52b26c] IsDebuggerPresent; 0x32c */
    LPTOP_LEVEL_EXCEPTION_FILTER (WINAPI *wa_setuef)(LPTOP_LEVEL_EXCEPTION_FILTER);   /* 0x4fbe67 → [0x52b25c]
                                                               * SetUnhandledExceptionFilter (NULL); 0x330 */
    LONG (WINAPI *wa_uef)(EXCEPTION_POINTERS *);              /* 0x4fbe74 → [0x52b260] UnhandledExceptionFilter; 0x330 */
    HANDLE (WINAPI *wa_curproc)(void);                        /* 0x4fbe8f → [0x52b230] GetCurrentProcess; 0x330 */
    BOOL (WINAPI *wa_term)(HANDLE, UINT);                     /* 0x4fbe96 → [0x52b264] TerminateProcess (0xC0000417); 0x330 */
    /* 0x4f6ca3 __crtExitProcess / 0x4f6c78 __crtCorExitProcess */
    void (WINAPI *ep_exit)(UINT);                             /* 0x4f6cb4 → [0x52b27c] ExitProcess; 8 */
    HMODULE (WINAPI *ce_gmh)(LPCWSTR);                        /* 0x4f6c82 → [0x52b284] GetModuleHandleW (L"mscoree.dll"); 8 */
    FARPROC (WINAPI *ce_gpa)(HMODULE, LPCSTR);                /* 0x4f6c92 → [0x52b208] GetProcAddress ("CorExitProcess"); 0xc */
    /* 0x4fe680 _NMSG_WRITE */
    DWORD (WINAPI *nm_modname)(HMODULE, LPSTR, DWORD);        /* 0x4fe723 → [0x52b270] GetModuleFileNameA; 0x24 */
    HANDLE (WINAPI *nm_stdh)(DWORD);                          /* 0x4fe7f6 → [0x52b1e0] GetStdHandle (STD_ERROR_HANDLE); 0x1c */
    BOOL (WINAPI *nm_write)(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED);   /* 0x4fe820 → [0x52b08c] WriteFile; 0x2c */
    int (*nm_msgbox)(const char *text, const char *caption, uint32_t type);   /* 0x4fe7ea → 0x5185e1 __crtMessageBoxA
                                                               * (unported: LoadLibrary user32 …); 0x24 */
    /* 0x4fc5dd __tmainCRTStartup */
    void (WINAPI *st_startinfo)(LPSTARTUPINFOA);              /* 0x4fc5f2 → [0x52b254] GetStartupInfoA; 0xc */
    LPSTR (WINAPI *st_cmdline)(void);                         /* 0x4fc687 → [0x52b258] GetCommandLineA; 8 */
    int (WINAPI *st_winmain)(HINSTANCE, HINSTANCE, LPSTR, int);   /* 0x4fc6eb → 0x40abe0 WinMain (game code); 0x8c */
    /* 0x4fc75b the entry */
    void (*ep_cookie)(void);                                  /* 0x4fc75b → 0x511b89 __security_init_cookie (rhost: its
                                                               * my_security_init_cookie — the default cookie kept) */
    /* the initializer tables' calls (table entries by VA; the ported CRT entries never get here: crt_start.c run_entry) */
    crt_entry_call ci_xi;                                     /* __xi: 0x4f6d01 `call ecx` in _initterm_e (from _cinit 0x4f6dbc) */
    crt_entry_call ci_xc;                                     /* __xc: 0x4f6cdd `call eax` in _initterm (from _cinit 0x4f6ddd) */
    crt_entry_call rt_call;                                   /* _RTC_Initialize / _Terminate's tables (empty) */
    crt_entry_call dx_call;                                   /* doexit: the onexit table 0x4f6e9d, __xp / __xt (_initterm) */
    /* 0x511997 _setargv */
    DWORD (WINAPI *sa_modname)(HMODULE, LPSTR, DWORD);        /* 0x5119c3 → [0x52b270] GetModuleFileNameA (NULL, _pgmname, 0x104); 0x28 */
    /* 0x511a52 __crtGetEnvironmentStringsA */
    LPWCH (WINAPI *es_getw)(void);                            /* 0x511a70 / 0x511aab → esi = [0x52b170] GetEnvironmentStringsW; 0x1c */
    DWORD (WINAPI *es_lasterr)(void);                         /* 0x511a84 → [0x52b234] GetLastError; 0x1c */
    int (WINAPI *es_w2mb)(UINT, DWORD, LPCWCH, int, LPSTR, int, LPCCH, LPBOOL);   /* 0x511ae5 / 0x511b08 → esi = [0x52b128]
                                                               * WideCharToMultiByte (CP_ACP); 0x3c */
    BOOL (WINAPI *es_freew)(LPWCH);                           /* 0x511b1e → [0x52b174] FreeEnvironmentStringsW; 0x20 */
    LPCH (WINAPI *es_geta)(void);                             /* 0x511b31 → [0x52b178] GetEnvironmentStrings; 0x1c */
    BOOL (WINAPI *es_freea1)(LPCH);                           /* 0x511b63 → [0x52b17c] FreeEnvironmentStringsA (no memory); 0x20 */
    BOOL (WINAPI *es_freea2)(LPCH);                           /* 0x511b7c → [0x52b17c] FreeEnvironmentStringsA; 0x20 */
    /* 0x511b89 __security_init_cookie */
    void (WINAPI *ck_ft)(LPFILETIME);                         /* 0x511bc0 → [0x52b168] GetSystemTimeAsFileTime; 0x24 */
    DWORD (WINAPI *ck_pid)(void);                             /* 0x511bcc → [0x52b22c] GetCurrentProcessId; 0x20 */
    DWORD (WINAPI *ck_tid)(void);                             /* 0x511bd4 → [0x52b228] GetCurrentThreadId; 0x20 */
    DWORD (WINAPI *ck_tick)(void);                            /* 0x511bdc → [0x52b16c] GetTickCount; 0x20 */
    BOOL (WINAPI *ck_qpc)(LARGE_INTEGER *);                   /* 0x511be8 → [0x52b104] QueryPerformanceCounter; 0x24 */
    /* 0x5025f3 _ms_p5_mp_test_fdiv (IsProcessorFeaturePresent(PF_FLOATING_POINT_PRECISION_ERRATA)) */
    HMODULE (WINAPI *pf_gmh)(LPCSTR);                         /* 0x5025f8 → [0x52b274] GetModuleHandleA ("KERNEL32"); 4 */
    FARPROC (WINAPI *pf_gpa)(HMODULE, LPCSTR);                /* 0x502608 → [0x52b208] GetProcAddress ("IsProcessorFeaturePresent"); 0xc */
    /* 0x5116a3 the xi entry: SetUnhandledExceptionFilter(__CxxUnhandledExceptionFilter) */
    LPTOP_LEVEL_EXCEPTION_FILTER (WINAPI *xu_setuef)(LPTOP_LEVEL_EXCEPTION_FILTER);   /* 0x5116a8 → [0x52b25c]; 4 */
    /* 0x4fd38b _beginthreadex */
    HANDLE (WINAPI *bt_create)(LPSECURITY_ATTRIBUTES, SIZE_T, LPTHREAD_START_ROUTINE, LPVOID, DWORD, LPDWORD);   /* 0x4fd40c →
                                                               * [0x52b1e4] CreateThread (start = _threadstartex); 0x2c */
    DWORD (WINAPI *bt_lasterr)(void);                         /* 0x4fd416 → [0x52b234] GetLastError; 0x14 */
    /* 0x4fd308 _threadstartex */
    DWORD (WINAPI *ts_lasterr)(void);                         /* 0x4fd335 → [0x52b234] GetLastError; 8 */
    void (WINAPI *ts_exit)(DWORD);                            /* 0x4fd33c → [0x52b1e8] ExitThread; 0xc */
    DWORD (WINAPI *ts_tid)(void);                             /* 0x4fd342 → [0x52b228] GetCurrentThreadId; 8 */
    /* 0x4fd28a _endthreadex */
    void (WINAPI *et_exit)(DWORD);                            /* 0x4fd2c0 → [0x52b1e8] ExitThread; 8 */
    /* the C++ exception of operator new (unported: the EH runtime) */
    void (*nw_badalloc_ctor)(void *obj);                      /* 0x4f8837 → 0x4f87df std::bad_alloc::bad_alloc (thiscall, ECX
                                                               * 0x5e6d38); 0x10 */
    void (*nw_badalloc_copy)(void *dst, const void *src);     /* 0x4f884b → 0x407b40 (thiscall; game-side copy ctor); 0x14 */
    __attribute__((noreturn)) void (*nw_throw)(void *obj, const void *ti);   /* 0x4f8859 → 0x4f69fe _CxxThrowException@8
                                                               * (&_TI2?AVbad_alloc 0x54dce8); 0x18 */
    /* operator new's atexit(0x52a95a: the bad_alloc's destructor) at 0x4f8841 (depth 0x14): crt_atexit, direct */
} crt_core_calls;
extern crt_core_calls g_crt_calls;
