/* crt_core.c — see crt_core.h: errno, the per-thread data (FLS / TLS), the lock table, the encoded pointers, the
 * invalid-parameter / fatal-error / exit paths, atexit, rand, the hooks __init_pointers resets. */
#include "crt_core.h"
#include "crt_locale.h"
#include "retail_data.h"

/* ---- plain-build storage (rhost binds the retail addresses: crt_bind_core.inc) ---- */
static uint32_t s_crtheap, s_maxwait, s_pnh, s_sbh_thr;
static int32_t s_active_heap, s_newmode;
static uint32_t s_flsindex = 0xffffffffu, s_tlsindex = 0xffffffffu, s_fls[4];
static int32_t s_errno_nomem;
static uint32_t s_doserrno_nomem;
static crt_lockent s_locktable[CRT_TOTAL_LOCKS];
static CRITICAL_SECTION s_lclcs[CRT_TOTAL_LOCKS];
static uint32_t s_exit[3], s_onexit[2], s_exit_fn, s_inval, s_app_type = 2, s_error_mode;
static uint8_t s_exitflag;
static uint32_t s_cookie = 0xbb40e64eu, s_cookie_c = 0x44bf19b1u;
static char *s_acmdln, *s_aenvptr, **s_argv, **s_environ, *s_pgmptr;
static char s_pgmname[0x105];
static int32_t s_argc;
static uint32_t s_env_init, s_mbctype_init, s_envstr_mode, s_dyn_tls;
static uint32_t s_sse2, s_sse2_math, s_fpmath_hook, s_adjust_fdiv, s_daz_ok = 1;
static uint32_t s_hooks[6], s_sigs[4], s_watson, s_nomem_once;
static uint8_t s_nomem_obj[12];
static uint32_t s_cfltcvt[10];
static char s_nmsg_buf[0x314];
RETAIL_STATIC(0x53c7c4, const uint16_t, s_kernel32_w, [13]) = { 'K', 'E', 'R', 'N', 'E', 'L', '3', '2', '.', 'D', 'L', 'L', 0 };
/* errtable (.data 0x56c548, read from the exe): {Win32 error, errno} */
RETAIL_STATIC(0x56c548, const int32_t, s_errtable, [45 * 2]) = {
    1, 22, 2, 2, 3, 2, 4, 24, 5, 13, 6, 9, 7, 12, 8, 12, 9, 12, 10, 7, 11, 8, 12, 22, 13, 22, 15, 2, 16, 13, 17, 18,
    18, 2, 33, 13, 53, 2, 65, 13, 67, 2, 80, 17, 82, 13, 83, 13, 87, 22, 89, 11, 108, 13, 109, 32, 112, 28, 114, 9,
    6, 22, 128, 10, 129, 10, 130, 9, 131, 22, 132, 13, 145, 41, 158, 13, 161, 2, 164, 11, 167, 13, 183, 17, 206, 2,
    215, 11, 1816, 12 };
/* the lock kinds of _locktable (1 = one of the preallocated lclcritsects): VC9 mlock.c */
static void s_init_locktable(void) __attribute__((constructor));
static void s_init_locktable(void)
{
    static const uint8_t pre[] = { CRT_SIGNAL_LOCK, CRT_IOB_SCAN_LOCK, CRT_TMPNAM_LOCK, CRT_CONIO_LOCK, CRT_HEAP_LOCK,
                                   CRT_UNDNAME_LOCK, CRT_TIME_LOCK, CRT_ENV_LOCK, CRT_EXIT_LOCK1, CRT_POPEN_LOCK,
                                   CRT_LOCKTAB_LOCK, CRT_OSFHND_LOCK, CRT_SETLOCALE_LOCK, CRT_MB_CP_LOCK,
                                   CRT_TYPEINFO_LOCK, CRT_DEBUG_LOCK };
    for (unsigned i = 0; i < sizeof pre; i++) s_locktable[pre[i]].kind = 1;
}

void WINAPI crt_freefls(void *ptd);
static DWORD WINAPI s_crt_tls_alloc(void *cb);
DWORD WINAPI crt_threadstartex(void *ptd);

crt_core_refs g_crt = {
    .crtheap = &s_crtheap, .active_heap = &s_active_heap, .sbh_threshold = &s_sbh_thr, .newmode = &s_newmode,
    .maxwait = &s_maxwait, .pnhheap = &s_pnh,
    .flsindex = &s_flsindex, .tlsindex = &s_tlsindex, .pfls_alloc = &s_fls[0], .pfls_getvalue = &s_fls[1],
    .pfls_setvalue = &s_fls[2], .pfls_free = &s_fls[3], .errno_noptd = &s_errno_nomem, .doserrno_noptd = &s_doserrno_nomem,
    .errtable = s_errtable, .locktable = s_locktable, .lclcritsects = s_lclcs, .xcptacttab = NULL,
    .kernel32_w = s_kernel32_w,
    .exitflag_lock = &s_exit[0], .exitflag = &s_exit[1], .exitflag_tmp = &s_exitflag, .onexitbegin = &s_onexit[0],
    .onexitend = &s_onexit[1], .exit_fn = &s_exit_fn, .inval_handler = &s_inval, .app_type = &s_app_type,
    .error_mode = &s_error_mode,
    .security_cookie = &s_cookie, .security_cookie_c = &s_cookie_c, .acmdln = &s_acmdln, .aenvptr = &s_aenvptr,
    .argc = &s_argc, .argv = &s_argv, .environ_ = &s_environ, .pgmptr = &s_pgmptr, .pgmname = s_pgmname,
    .env_initialized = &s_env_init, .mbctype_initialized = &s_mbctype_init, .envstr_mode = &s_envstr_mode,
    .dyn_tls_init = &s_dyn_tls,
    .sse2_available = &s_sse2, .use_sse2_mathfcns = &s_sse2_math, .fpmath_hook = &s_fpmath_hook,
    .adjust_fdiv = &s_adjust_fdiv, .daz_ok = &s_daz_ok,
    .sigabrt_act = &s_hooks[0], .purecall = &s_hooks[1], .sigint_act = &s_hooks[2], .sigs = s_sigs,
    .terminate_hook = &s_hooks[3], .watson_flag = &s_watson, .nomem_once = &s_nomem_once, .nomem_obj = s_nomem_obj,
    .image_base = NULL, .cfltcvt_tab = s_cfltcvt, .rterrs = NULL, .nmsg_buf = s_nmsg_buf,
    .freefls = (uint32_t)(uintptr_t)crt_freefls, .crt_tls_alloc = (uint32_t)(uintptr_t)s_crt_tls_alloc,
    .threadstartex = (uint32_t)(uintptr_t)crt_threadstartex,
};
/* PORT-DEBT(crt-plain-defaults, scaffold, 0x52b47c): the plain build has no retail image: image_base / the initializer tables / rterrs /
 * _XcptActTab / the locale's initial structs are bound only by rhost (crt_bind_core.inc); the tables stay NULL here. */

static LONG WINAPI s_inc(LONG volatile *p) { return InterlockedIncrement(p); }
static LONG WINAPI s_dec(LONG volatile *p) { return InterlockedDecrement(p); }
static int s_msgbox_none(const char *t, const char *c, uint32_t ty) { return 0; }
/* a table entry / callback at its address: int (*)(void) (void ones return garbage, ignored) */
uint32_t crt_call_va(uint32_t va) { return (uint32_t)((int32_t (*)(void))CRT_P(va))(); }
crt_core_calls g_crt_calls = {
    .hi_create = HeapCreate, .ma_alloc = HeapAlloc, .fr_free = HeapFree, .fr_lasterr = GetLastError,
    .ci_alloc = HeapAlloc, .ra_alloc_v6 = HeapAlloc, .ra_realloc_v6 = HeapReAlloc, .ra_lasterr_nh = GetLastError,
    .ra_realloc = HeapReAlloc, .ra_lasterr = GetLastError, .ms_size = HeapSize,
    .mc_sleep = Sleep, .cc_sleep = Sleep, .rc_sleep = Sleep,
    .mt_gmh = GetModuleHandleW, .mt_gpa = GetProcAddress, .mt_tlsalloc = TlsAlloc, .mt_tlsset = TlsSetValue,
    .mt_tid = GetCurrentThreadId, .mt_tlsget_fb = TlsGetValue, .mt_tlsset_fb = TlsSetValue, .mt_tlsfree_fb = TlsFree,
    .ta_alloc = TlsAlloc, .tt_free = TlsFree, .dl_delete = DeleteCriticalSection,
    .gp_lasterr = GetLastError, .gp_tid = GetCurrentThreadId, .gp_setlasterr = SetLastError,
    .ip_gmh = GetModuleHandleW, .ip_gpa = GetProcAddress, .ip_inc = s_inc,
    .ff_dec = s_dec, .fp_tlsget = TlsGetValue, .fp_tlsset = TlsSetValue,
    .fg_tlsget = TlsGetValue, .fg_tlsset = TlsSetValue, .fv_tlsget = TlsGetValue,
    .en_tlsget = TlsGetValue, .en_gmh = GetModuleHandleW, .en_gpa = GetProcAddress,
    .de_tlsget = TlsGetValue, .de_gmh = GetModuleHandleW, .de_gpa = GetProcAddress,
    .wm_sleep = Sleep, .wm_gmh = GetModuleHandleW,
    .ul_leave = LeaveCriticalSection, .lk_enter = EnterCriticalSection, .cs_init = InitializeCriticalSectionAndSpinCount,
    .wa_dbg = IsDebuggerPresent, .wa_setuef = SetUnhandledExceptionFilter, .wa_uef = UnhandledExceptionFilter,
    .wa_curproc = GetCurrentProcess, .wa_term = TerminateProcess,
    .ep_exit = ExitProcess, .ce_gmh = GetModuleHandleW, .ce_gpa = GetProcAddress,
    .nm_modname = GetModuleFileNameA, .nm_stdh = GetStdHandle, .nm_write = WriteFile, .nm_msgbox = s_msgbox_none,
    .st_startinfo = GetStartupInfoA, .st_cmdline = GetCommandLineA, .st_winmain = NULL, .ep_cookie = crt_security_init_cookie,
    .ci_xi = crt_call_va, .ci_xc = crt_call_va, .rt_call = crt_call_va, .dx_call = crt_call_va,
    .sa_modname = GetModuleFileNameA,
    .es_getw = GetEnvironmentStringsW, .es_lasterr = GetLastError, .es_w2mb = WideCharToMultiByte,
    .es_freew = FreeEnvironmentStringsW, .es_geta = GetEnvironmentStrings, .es_freea1 = FreeEnvironmentStringsA,
    .es_freea2 = FreeEnvironmentStringsA,
    .ck_ft = GetSystemTimeAsFileTime, .ck_pid = GetCurrentProcessId, .ck_tid = GetCurrentThreadId,
    .ck_tick = GetTickCount, .ck_qpc = QueryPerformanceCounter,
    .pf_gmh = GetModuleHandleA, .pf_gpa = GetProcAddress, .xu_setuef = SetUnhandledExceptionFilter,
    .bt_create = CreateThread, .bt_lasterr = GetLastError, .ts_lasterr = GetLastError, .ts_exit = ExitThread,
    .ts_tid = GetCurrentThreadId, .et_exit = ExitThread,
};
#define C g_crt_calls

typedef uint32_t (WINAPI *crt_fn1)(uint32_t);
typedef uint32_t (WINAPI *crt_fn2)(uint32_t, uint32_t);
#define CALL1(v, a) (((crt_fn1)CRT_P(v))(a))
#define CALL2(v, a, b) (((crt_fn2)CRT_P(v))((a), (b)))

/* ================================ errno ================================ */

/* FUN_00501280 / YSF_00534c5c (_errno): the thread's _terrno, or the static ErrnoNoMem 0x56c6b0 without _tiddata */
int32_t *crt_errno(void)
{
    uint8_t *p = crt_getptd_noexit();
    return p ? (int32_t *)(p + PTD_ERRNO) : g_crt.errno_noptd;
}

/* FUN_00501293 / YSF_00534c6f (__doserrno) */
uint32_t *crt_doserrno(void)
{
    uint8_t *p = crt_getptd_noexit();
    return p ? (uint32_t *)(p + PTD_DOSERRNO) : g_crt.doserrno_noptd;
}

/* FUN_0050123e / YSF_00534c1a (_get_errno_from_oserr): errtable's 45 pairs, then ERROR_WRITE_PROTECT..ERROR_SHARING_BUFFER_EXCEEDED
 * (19..36) → EACCES, ERROR_INVALID_STARTING_CODESEG..ERROR_INFLOOP_IN_RELOC_CHAIN (188..202) → ENOEXEC, else EINVAL */
int32_t crt_get_errno_from_oserr(uint32_t oserr)
{
    for (uint32_t i = 0; i < 45; i++)
        if (oserr == (uint32_t)g_crt.errtable[2 * i]) return g_crt.errtable[2 * i + 1];
    if (oserr - 19u <= 0x11u) return CRT_EACCES;
    return oserr - 188u <= 0xeu ? 8 : CRT_EINVAL;
}

/* FUN_005012a6 / YSF_00534c82 (_dosmaperr) */
void crt_dosmaperr(uint32_t oserr)
{
    *crt_doserrno() = oserr;
    int32_t e = crt_get_errno_from_oserr(oserr);
    *crt_errno() = e;
}

/* ================================ encoded pointers ================================ */

/* the thread's _tiddata through the FLS slot, or NULL (the common head of _encode_pointer / _decode_pointer: a TLS slot
 * holding FlsGetValue, a valid __flsindex, a non-NULL ptd) */
static uint8_t *ptd_peek(LPVOID (WINAPI *tlsget)(DWORD))
{
    if (!tlsget(*g_crt.tlsindex) || *g_crt.flsindex == 0xffffffffu) return NULL;
    uint32_t fgv = CRT_A(tlsget(*g_crt.tlsindex));
    return CRT_P(CALL1(fgv, *g_crt.flsindex));
}

/* FUN_004fe8a4 / YSF_00534fc1 (_encode_pointer): the ptd's cached EncodePointer (+0x1f8), else kernel32's; none: p unchanged */
uint32_t crt_encode_pointer(uint32_t p)
{
    FARPROC f;
    uint8_t *ptd = ptd_peek(C.en_tlsget);
    if (ptd) {
        f = (FARPROC)CRT_P(PTD32(ptd, PTD_ENCODE));
    } else {
        HMODULE k = C.en_gmh((LPCWSTR)g_crt.kernel32_w);
        if (!k && !(k = crt_waiting_on_module_handle((LPCWSTR)g_crt.kernel32_w))) return p;
        f = C.en_gpa(k, "EncodePointer");
    }
    return f ? CALL1(CRT_A(f), p) : p;
}

/* FUN_004fe916 / YSF_00535033 (_encoded_null) */
uint32_t crt_encoded_null(void) { return crt_encode_pointer(0); }

/* FUN_004fe91f / YSF_0053503c (_decode_pointer): the mirror of _encode_pointer (+0x1fc, "DecodePointer") */
uint32_t crt_decode_pointer(uint32_t p)
{
    FARPROC f;
    uint8_t *ptd = ptd_peek(C.de_tlsget);
    if (ptd) {
        f = (FARPROC)CRT_P(PTD32(ptd, PTD_DECODE));
    } else {
        HMODULE k = C.de_gmh((LPCWSTR)g_crt.kernel32_w);
        if (!k && !(k = crt_waiting_on_module_handle((LPCWSTR)g_crt.kernel32_w))) return p;
        f = C.de_gpa(k, "DecodePointer");
    }
    return f ? CALL1(CRT_A(f), p) : p;
}

/* FUN_004f6c1f (__crt_waiting_on_module_handle): Sleep 1 s, 2 s, … up to 60 s until the module shows up */
HMODULE crt_waiting_on_module_handle(LPCWSTR name)
{
    HMODULE h;
    uint32_t ms = 1000;
    do {
        C.wm_sleep(ms);
        h = C.wm_gmh(name);
        ms += 1000;
    } while (ms <= 60000u && !h);
    return h;
}

/* ================================ locks ================================ */

/* FUN_00503784 / YSF_005363e2 (__crtInitCritSecAndSpinCount): VC9's __try around InitializeCriticalSectionAndSpinCount (a
 * STATUS_NO_MEMORY raise → SetLastError(ERROR_NOT_ENOUGH_MEMORY), FALSE). PORT-DEBT(crt-seh-critsec, simplified, 0x503784): the __except — on NT 6+
 * the call reports failure by its return value; the raise path is not reproduced) */
BOOL crt_init_critsec(CRITICAL_SECTION *cs, DWORD spin)
{
    return C.cs_init(cs, spin);
}

/* FUN_00502a2a (_mtinitlocks): every preallocated lock (kind 1) gets the next lclcritsects entry, spin 4000 */
int32_t crt_mtinitlocks(void)
{
    CRITICAL_SECTION *cs = g_crt.lclcritsects;
    for (int32_t i = 0; i < CRT_TOTAL_LOCKS; i++) {
        if (g_crt.locktable[i].kind == 1) {
            g_crt.locktable[i].cs = cs++;
            if (!crt_init_critsec(g_crt.locktable[i].cs, 0xfa0u)) {
                g_crt.locktable[i].cs = NULL;
                return 0;
            }
        }
    }
    return 1;
}

/* FUN_00502a75 (_mtdeletelocks): the allocated ones deleted and freed first, then the preallocated ones deleted */
void crt_mtdeletelocks(void)
{
    for (int32_t i = 0; i < CRT_TOTAL_LOCKS; i++) {
        CRITICAL_SECTION *cs = g_crt.locktable[i].cs;
        if (cs && g_crt.locktable[i].kind != 1) {
            C.dl_delete(cs);
            crt_free(cs);
            g_crt.locktable[i].cs = NULL;
        }
    }
    for (int32_t i = 0; i < CRT_TOTAL_LOCKS; i++)
        if (g_crt.locktable[i].cs && g_crt.locktable[i].kind == 1) C.dl_delete(g_crt.locktable[i].cs);
}

/* FUN_00502afb / YSF_00535b12 (_mtinitlocknum): a lock made on first use — 0x18 bytes of _malloc_crt, under _LOCKTAB_LOCK (a racing
 * thread's block freed) */
int32_t crt_mtinitlocknum(int32_t n)
{
    int32_t ok = 1;
    if (!*g_crt.crtheap) {
        crt_ff_msgbanner();
        crt_nmsg_write(30);
        crt_exit_process(0xff);
    }
    if (g_crt.locktable[n].cs) return 1;
    CRITICAL_SECTION *cs = crt_malloc_crt(0x18u);
    if (!cs) {
        *crt_errno() = CRT_ENOMEM;
        return 0;
    }
    crt_lock(CRT_LOCKTAB_LOCK);
    if (g_crt.locktable[n].cs) {
        crt_free(cs);
    } else if (crt_init_critsec(cs, 0xfa0u)) {
        g_crt.locktable[n].cs = cs;
    } else {
        crt_free(cs);
        *crt_errno() = CRT_ENOMEM;
        ok = 0;
    }
    crt_unlock(CRT_LOCKTAB_LOCK);
    return ok;
}

/* FUN_00502bbe / YSF_00535bd5 (_lock) */
void crt_lock(int32_t n)
{
    if (!g_crt.locktable[n].cs && !crt_mtinitlocknum(n)) crt_amsg_exit(17);
    C.lk_enter(g_crt.locktable[n].cs);
}

/* FUN_00502acc / YSF_00535afb (_unlock) */
void crt_unlock(int32_t n)
{
    C.ul_leave(g_crt.locktable[n].cs);
}

/* FUN_004f6cbb / YSF_0052f190 (_lockexit) / FUN_004f6cc4 / YSF_0052f199 (_unlockexit) */
void crt_lockexit(void) { crt_lock(CRT_EXIT_LOCK1); }
void crt_unlockexit(void) { crt_unlock(CRT_EXIT_LOCK1); }

/* ================================ per-thread data ================================ */

/* FUN_004fe991 (__crtTlsAlloc@4): FlsAlloc's stand-in without FLS (the callback ignored) */
static DWORD WINAPI s_crt_tls_alloc(void *cb) { return C.ta_alloc(); }

/* FUN_004fe9ba / YSF_005350d7 (__set_flsgetvalue): the TLS slot holds FlsGetValue (decoded); restored when a thread finds it empty */
void *crt_set_flsgetvalue(void)
{
    void *v = C.fg_tlsget(*g_crt.tlsindex);
    if (!v) {
        v = CRT_P(crt_decode_pointer(*g_crt.pfls_getvalue));
        C.fg_tlsset(*g_crt.tlsindex, v);
    }
    return v;
}

/* FUN_004fe99a / YSF_005350b7 (__fls_getvalue@4): FlsGetValue through the TLS slot */
void *crt_fls_getvalue(uint32_t idx)
{
    return CRT_P(CALL1(CRT_A(C.fv_tlsget(*g_crt.tlsindex)), idx));
}

/* FUN_004fe9ee / YSF_0053510b (__fls_setvalue@8): the decoded gpFlsSetValue */
BOOL crt_fls_setvalue(uint32_t idx, void *v)
{
    return (BOOL)CALL2(crt_decode_pointer(*g_crt.pfls_setvalue), idx, CRT_A(v));
}

/* FUN_004fe9b4 / YSF_005350d1 (__get_flsindex) */
uint32_t crt_get_flsindex(void) { return *g_crt.flsindex; }

/* FUN_004fea48 / YSF_00535165 (_initptd): the defaults of a fresh (zeroed) _tiddata: _XcptActTab, holdrand 1, the cached
 * Encode/DecodePointer, ownlocale 1, the setlocale caches' "C", the mbcinfo __initialmbcinfo (+1 under _MB_CP_LOCK),
 * the locinfo (the caller's, else __ptlocinfo) + a locale reference under _SETLOCALE_LOCK */
void crt_initptd(uint8_t *ptd, uint8_t *locinfo)
{
    HMODULE k = C.ip_gmh((LPCWSTR)g_crt.kernel32_w);
    if (!k) k = crt_waiting_on_module_handle((LPCWSTR)g_crt.kernel32_w);
    PTD32(ptd, PTD_PXCPTACTTAB) = CRT_A(g_crt.xcptacttab);
    PTD32(ptd, PTD_HOLDRAND) = 1;
    if (k) {
        PTD32(ptd, PTD_ENCODE) = CRT_A(C.ip_gpa(k, "EncodePointer"));
        PTD32(ptd, PTD_DECODE) = CRT_A(C.ip_gpa(k, "DecodePointer"));
    }
    PTD32(ptd, PTD_OWNLOCALE) = 1;
    ptd[0xc8] = 'C';
    ptd[0x14b] = 'C';
    PTD32(ptd, PTD_MBCINFO) = CRT_A(g_crtloc.initialmbcinfo);
    crt_lock(CRT_MB_CP_LOCK);
    C.ip_inc((LONG volatile *)CRT_P(PTD32(ptd, PTD_MBCINFO)));
    crt_unlock(CRT_MB_CP_LOCK);
    crt_lock(CRT_SETLOCALE_LOCK);
    PTD32(ptd, PTD_LOCINFO) = CRT_A(locinfo);
    if (!locinfo) PTD32(ptd, PTD_LOCINFO) = CRT_A(*g_crtloc.ptlocinfo);
    crt_addlocaleref((crt_locinfo *)CRT_P(PTD32(ptd, PTD_LOCINFO)));
    crt_unlock(CRT_SETLOCALE_LOCK);
}

/* FUN_004feb2f / YSF_0053524c (_getptd_noexit): the thread's _tiddata from FLS, made (calloc_crt(1, 0x214) + _initptd, tid, handle −1)
 * on first use; GetLastError preserved */
uint8_t *crt_getptd_noexit(void)
{
    DWORD err = C.gp_lasterr();
    uint32_t idx = *g_crt.flsindex;
    uint8_t *ptd = CRT_P(CALL1(CRT_A(crt_set_flsgetvalue()), idx));
    if (!ptd) {
        ptd = crt_calloc_crt(1, PTD_SIZE);
        if (ptd) {
            if (crt_fls_setvalue(*g_crt.flsindex, ptd)) {
                crt_initptd(ptd, NULL);
                PTD32(ptd, PTD_TID) = C.gp_tid();
                PTD32(ptd, PTD_THANDLE) = 0xffffffffu;
            } else {
                crt_free(ptd);
                ptd = NULL;
            }
        }
    }
    C.gp_setlasterr(err);
    return ptd;
}

/* FUN_004feba8 / YSF_005352c5 (_getptd) */
uint8_t *crt_getptd(void)
{
    uint8_t *p = crt_getptd_noexit();
    if (!p) crt_amsg_exit(16);
    return p;
}

/* FUN_004febc2 / YSF_005352df (_freefls@4): FlsAlloc's callback — the ptd's blocks (+0x24 +0x2c +0x34 +0x3c +0x40 +0x44 +0x48, a
 * non-default _XcptActTab), its mbcinfo reference (freed at 0 unless __initialmbcinfo), its locale reference (freed
 * at 0 unless __ptlocinfo / __initiallocinfo), then the ptd */
void WINAPI crt_freefls(void *block)
{
    uint8_t *p = block;
    static const uint8_t offs[] = { 0x24, 0x2c, 0x34, 0x3c, 0x40, 0x44, 0x48 };
    if (!p) return;
    for (unsigned i = 0; i < sizeof offs; i++)
        if (PTD32(p, offs[i])) crt_free(CRT_P(PTD32(p, offs[i])));
    if (PTD32(p, PTD_PXCPTACTTAB) != CRT_A(g_crt.xcptacttab)) crt_free(CRT_P(PTD32(p, PTD_PXCPTACTTAB)));
    crt_lock(CRT_MB_CP_LOCK);
    void *mb = CRT_P(PTD32(p, PTD_MBCINFO));
    if (mb && C.ff_dec((LONG volatile *)mb) == 0 && mb != (void *)g_crtloc.initialmbcinfo) crt_free(mb);
    crt_unlock(CRT_MB_CP_LOCK);
    crt_lock(CRT_SETLOCALE_LOCK);
    crt_locinfo *li = CRT_P(PTD32(p, PTD_LOCINFO));
    if (li) {
        crt_removelocaleref(li);
        if (li != *g_crtloc.ptlocinfo && li != g_crtloc.initiallocinfo && *(int32_t *)li == 0) crt_freetlocinfo(li);
    }
    crt_unlock(CRT_SETLOCALE_LOCK);
    crt_free(p);
}

/* FUN_004fecf1 (_freeptd): NULL = the current thread's; its FLS slot cleared, _freefls; the TLS slot cleared */
void crt_freeptd(uint8_t *ptd)
{
    if (*g_crt.flsindex != 0xffffffffu) {
        if (!ptd && C.fp_tlsget(*g_crt.tlsindex)) {
            uint32_t idx = *g_crt.flsindex;
            ptd = CRT_P(CALL1(CRT_A(C.fp_tlsget(*g_crt.tlsindex)), idx));
        }
        CALL2(crt_decode_pointer(*g_crt.pfls_setvalue), *g_crt.flsindex, 0);
        crt_freefls(ptd);
    }
    if (*g_crt.tlsindex != 0xffffffffu) C.fp_tlsset(*g_crt.tlsindex, NULL);
}

/* FUN_004fea0b (_mtterm) */
void crt_mtterm(void)
{
    if (*g_crt.flsindex != 0xffffffffu) {
        CALL1(crt_decode_pointer(*g_crt.pfls_free), *g_crt.flsindex);
        *g_crt.flsindex = 0xffffffffu;
    }
    if (*g_crt.tlsindex != 0xffffffffu) {
        C.tt_free(*g_crt.tlsindex);
        *g_crt.tlsindex = 0xffffffffu;
    }
    crt_mtdeletelocks();
}

/* FUN_004fed6b (_mtinit): kernel32's Fls* (or the Tls* fallbacks), a TLS slot holding FlsGetValue, __init_pointers,
 * the four pointers encoded, the locks, the FLS slot (callback _freefls), the main thread's _tiddata */
int32_t crt_mtinit(void)
{
    HMODULE k = C.mt_gmh((LPCWSTR)g_crt.kernel32_w);
    if (!k) k = crt_waiting_on_module_handle((LPCWSTR)g_crt.kernel32_w);
    if (!k) {
        crt_mtterm();
        return 0;
    }
    *g_crt.pfls_alloc = CRT_A(C.mt_gpa(k, "FlsAlloc"));
    *g_crt.pfls_getvalue = CRT_A(C.mt_gpa(k, "FlsGetValue"));
    *g_crt.pfls_setvalue = CRT_A(C.mt_gpa(k, "FlsSetValue"));
    *g_crt.pfls_free = CRT_A(C.mt_gpa(k, "FlsFree"));
    if (!*g_crt.pfls_alloc || !*g_crt.pfls_getvalue || !*g_crt.pfls_setvalue || !*g_crt.pfls_free) {
        *g_crt.pfls_getvalue = CRT_A(C.mt_tlsget_fb);
        *g_crt.pfls_alloc = g_crt.crt_tls_alloc;
        *g_crt.pfls_setvalue = CRT_A(C.mt_tlsset_fb);
        *g_crt.pfls_free = CRT_A(C.mt_tlsfree_fb);
    }
    *g_crt.tlsindex = C.mt_tlsalloc();
    if (*g_crt.tlsindex == 0xffffffffu || !C.mt_tlsset(*g_crt.tlsindex, CRT_P(*g_crt.pfls_getvalue))) return 0;
    crt_init_pointers();
    *g_crt.pfls_alloc = crt_encode_pointer(*g_crt.pfls_alloc);
    *g_crt.pfls_getvalue = crt_encode_pointer(*g_crt.pfls_getvalue);
    *g_crt.pfls_setvalue = crt_encode_pointer(*g_crt.pfls_setvalue);
    *g_crt.pfls_free = crt_encode_pointer(*g_crt.pfls_free);
    if (crt_mtinitlocks()) {
        *g_crt.flsindex = CALL1(crt_decode_pointer(*g_crt.pfls_alloc), g_crt.freefls);
        if (*g_crt.flsindex != 0xffffffffu) {
            uint8_t *ptd = crt_calloc_crt(1, PTD_SIZE);
            if (ptd && CALL2(crt_decode_pointer(*g_crt.pfls_setvalue), *g_crt.flsindex, CRT_A(ptd))) {
                crt_initptd(ptd, NULL);
                PTD32(ptd, PTD_THANDLE) = 0xffffffffu;
                PTD32(ptd, PTD_TID) = C.mt_tid();
                return 1;
            }
        }
    }
    crt_mtterm();
    return 0;
}

/* ================================ hooks / error paths ================================ */

/* FUN_004fcd43 / FUN_00503775 / FUN_004fbd72 / FUN_004ff077 / FUN_0050365e / FUN_00503162 / FUN_005002f1 and
 * FUN_004f6f81 (__init_pointers): every hook = the encoded NULL (the new handler 0x5e6d60, the abort action 0x5e7538,
 * the invalid-parameter handler 0x5e6d50, _purecall 0x5e709c, the ctrl-C action 0x5e7534 (InterlockedExchange in
 * retail: a plain store here, single-threaded at startup), the four signal actions 0x5e7520..), nullsub 0x502fac,
 * the terminate hook = encoded terminate 0x50026d, _exit's encoded address for _amsg_exit */
void crt_init_pointers(void)
{
    uint32_t n = crt_encoded_null();
    *g_crt.pnhheap = n;
    *g_crt.sigabrt_act = n;
    *g_crt.inval_handler = n;
    *g_crt.purecall = n;
    *g_crt.sigint_act = n;
    for (int i = 0; i < 4; i++) g_crt.sigs[i] = n;
    *g_crt.terminate_hook = crt_encode_pointer(g_crt.terminate_);
    *g_crt.exit_fn = crt_encode_pointer(g_crt.exit_);
}

/* FUN_005110ab (zeroes 0x5e7808) + FUN_004fbd81 (_invoke_watson): a fake STATUS_INVALID_CRUNTIME_PARAMETER
 * (0xC0000417) record to the unhandled-exception filter, then TerminateProcess.
 * PORT-DEBT(crt-watson-context, simplified, 0x4fbd81): retail fills the CONTEXT with its own registers / return address; zeros here */
void crt_invoke_watson(void)
{
    static EXCEPTION_RECORD er;
    static CONTEXT ctx;
    EXCEPTION_POINTERS ep = { &er, &ctx };
    er.ExceptionCode = 0xC0000417u;
    er.ExceptionFlags = EXCEPTION_NONCONTINUABLE;
    ctx.ContextFlags = 0x10001u;
    BOOL dbg = C.wa_dbg();
    C.wa_setuef(NULL);
    if (!C.wa_uef(&ep) && !dbg) *g_crt.watson_flag = 0;
    C.wa_term(C.wa_curproc(), 0xC0000417u);
    __builtin_unreachable();
}

/* FUN_004fbee8 / YSF_00532244 (_invalid_parameter): the installed handler (none in this game: _set_invalid_parameter_handler is never
 * called), else 0x5e7808 = 0 and _invoke_watson */
void crt_invalid_parameter(void)
{
    uint32_t h = crt_decode_pointer(*g_crt.inval_handler);
    if (h) {
        ((void (*)(const wchar_t *, const wchar_t *, const wchar_t *, unsigned, uintptr_t))CRT_P(h))(NULL, NULL, NULL, 0, 0);
        return;
    }
    *g_crt.watson_flag = 0;
    crt_invoke_watson();
}

/* FUN_0051874a (_set_error_mode): 0..2 set (old returned), 3 query */
int32_t crt_set_error_mode(int32_t mode)
{
    if (mode >= 0 && mode <= 2) {
        int32_t old = (int32_t)*g_crt.error_mode;
        *g_crt.error_mode = (uint32_t)mode;
        return old;
    }
    if (mode == 3) return (int32_t)*g_crt.error_mode;
    *crt_errno() = CRT_EINVAL;
    crt_invalid_parameter();
    return -1;
}

/* FUN_004fe851 (_FF_MSGBANNER): console reporting → the "\r\n" banner + "runtime error " lines (codes 252, 255) */
void crt_ff_msgbanner(void)
{
    if (crt_set_error_mode(3) == 1 || (crt_set_error_mode(3) == 0 && *g_crt.app_type == 1)) {
        crt_nmsg_write(252);
        crt_nmsg_write(255);
    }
}

/* FUN_004fe680 (_NMSG_WRITE): the rterrs text of `code` — to stderr (console mode), else (code ≠ 252) the message box
 * "Runtime Error!\n\nProgram: <path, …-shortened to 60>\n\n<text>" through __crtMessageBoxA (unported, a call field) */
void crt_nmsg_write(int32_t code)
{
    uint32_t i;
    if (!g_crt.rterrs) return;   /* the plain build has no rterrs table (crt-plain-defaults) */
    for (i = 0; i < 23; i++)
        if (g_crt.rterrs[2 * i] == code) break;
    if (i >= 23) return;
    const char *text = CRT_P(g_crt.rterrs[2 * i + 1]);
    if (crt_set_error_mode(3) == 1 || (crt_set_error_mode(3) == 0 && *g_crt.app_type == 1)) {
        HANDLE h = C.nm_stdh(STD_ERROR_HANDLE);
        if (h && h != INVALID_HANDLE_VALUE) {
            DWORD w;
            C.nm_write(h, text, crt_strlen(text), &w, NULL);
        }
    } else if (code != 252) {
        char *buf = g_crt.nmsg_buf, *prog = buf + 0x19;   /* 0x5e6d70; the program name at 0x5e6d89 */
        if (crt_strcpy_s(buf, 0x314u, "Runtime Error!\n\nProgram: ")) crt_invoke_watson();
        prog[0x104] = 0;   /* 0x5e6e8d */
        if (!C.nm_modname(NULL, prog, 0x104u) && crt_strcpy_s(prog, 0x2fbu, "<program name unknown>")) crt_invoke_watson();
        if (crt_strlen(prog) + 1 > 0x3cu) {
            char *dots = prog + crt_strlen(prog) - 0x3b;
            if (crt_strncpy_s(dots, (uint32_t)(buf + 0x314 - dots), "...", 3)) crt_invoke_watson();
        }
        if (crt_strcat_s(buf, 0x314u, "\n\n")) crt_invoke_watson();
        if (crt_strcat_s(buf, 0x314u, text)) crt_invoke_watson();
        C.nm_msgbox(buf, "Microsoft Visual C++ Runtime Library", 0x12010u);
    }
}

/* FUN_004f6c4f (_amsg_exit): banner, message, then the encoded _exit(255) */
void crt_amsg_exit(int32_t code)
{
    crt_ff_msgbanner();
    crt_nmsg_write(code);
    ((void (*)(int))CRT_P(crt_decode_pointer(*g_crt.exit_fn)))(255);
    __builtin_unreachable();
}

/* ================================ exit ================================ */

/* FUN_004f6c78 (__crtCorExitProcess): a managed host's CorExitProcess, if mscoree.dll is loaded */
static void cor_exit_process(uint32_t code)
{
    static const uint16_t mscoree[] = { 'm', 's', 'c', 'o', 'r', 'e', 'e', '.', 'd', 'l', 'l', 0 };
    HMODULE m = C.ce_gmh((LPCWSTR)mscoree);
    if (m) {
        FARPROC f = C.ce_gpa(m, "CorExitProcess");
        if (f) ((void (WINAPI *)(uint32_t))CRT_P(CRT_A(f)))(code);
    }
}

/* FUN_004f6ca3 (__crtExitProcess) */
void crt_exit_process(uint32_t code)
{
    cor_exit_process(code);
    C.ep_exit(code);
    __builtin_unreachable();
}

/* FUN_004f6ccd (_initterm) lives in crt_start.c; doexit needs it */
/* FUN_004f6e0b (doexit): under _EXIT_LOCK1, once: the onexit table last-first (each slot cleared before its call; the
 * walk restarts when a callback grew the table), the pre-terminators (__xp) — skipped by _exit / _c_exit (quick) —
 * then the terminators (__xt); retcaller (cexit) returns, else ExitProcess */
static void doexit(uint32_t code, int32_t quick, int32_t retcaller)
{
    crt_lock(CRT_EXIT_LOCK1);
    if (*g_crt.exitflag_lock != 1) {
        *g_crt.exitflag = 1;
        *g_crt.exitflag_tmp = (uint8_t)retcaller;
        if (!quick) {
            uint32_t *begin = CRT_P(crt_decode_pointer(*g_crt.onexitbegin));
            if (begin) {
                uint32_t *end = CRT_P(crt_decode_pointer(*g_crt.onexitend)), *b0 = begin, *e0 = end;
                while (--end >= begin) {
                    if (*end == crt_encoded_null()) continue;
                    if (end < begin) break;
                    uint32_t fn = crt_decode_pointer(*end);
                    *end = crt_encoded_null();
                    C.dx_call(fn);
                    uint32_t *nb = CRT_P(crt_decode_pointer(*g_crt.onexitbegin));
                    uint32_t *ne = CRT_P(crt_decode_pointer(*g_crt.onexitend));
                    if (b0 != nb || e0 != ne) {
                        b0 = begin = nb;
                        e0 = end = ne;
                    }
                }
            }
            crt_initterm(g_crt.xp_a, g_crt.xp_z, C.dx_call);
        }
        crt_initterm(g_crt.xt_a, g_crt.xt_z, C.dx_call);
    }
    if (retcaller) {
        crt_unlock(CRT_EXIT_LOCK1);
        return;
    }
    *g_crt.exitflag_lock = 1;
    crt_unlock(CRT_EXIT_LOCK1);
    crt_exit_process(code);
}

/* FUN_00502c17 / YSF_00535c2e (_RTC_Terminate, _cinit's atexit entry — doexit calls it through its VA): __rtc_taa..__rtc_tzz (0x54da54,
 * empty). crt_start.c's run_entry keeps its own copy for the _initterm path. */
void crt_rtc_terminate(void) { crt_initterm(g_crt.rtc_ta, g_crt.rtc_tz, C.rt_call); }

void crt_exit(int32_t code) { doexit((uint32_t)code, 0, 0); __builtin_unreachable(); }   /* FUN_004f6f37 */
void crt__exit(int32_t code) { doexit((uint32_t)code, 1, 0); __builtin_unreachable(); }  /* FUN_004f6f4d / YSF_0052f3aa */
void crt_cexit(void) { doexit(0, 0, 1); }                                                 /* FUN_004f6f63 */
void crt_c_exit(void) { doexit(0, 1, 1); }                                                /* FUN_004f6f72 */

/* ================================ atexit ================================ */

/* FUN_004fa4a7 / YSF_0052f60e (__initonexit, an xi entry): the onexit table = 32 slots of _calloc_crt, begin = end (encoded) */
int32_t crt_initonexit(void)
{
    uint32_t *t = crt_calloc_crt(0x20u, 4);
    *g_crt.onexitbegin = crt_encode_pointer(CRT_A(t));
    *g_crt.onexitend = *g_crt.onexitbegin;
    if (!t) return 24;
    *t = 0;
    return 0;
}

/* FUN_004fa3ed (_onexit_nolock): append fn (encoded); a full table grows by min(size, 2 KB), else by 16 bytes */
static uint32_t onexit_nolock(uint32_t fn)
{
    uint8_t *begin = CRT_P(crt_decode_pointer(*g_crt.onexitbegin));
    uint8_t *end = CRT_P(crt_decode_pointer(*g_crt.onexitend));
    if (end < begin) return 0;
    uint32_t used = (uint32_t)(end - begin);
    if (used >= 0xfffffffcu) return 0;
    uint32_t sz = crt_msize(begin);
    if (sz < used + 4) {
        uint32_t grow = sz < 0x800u ? sz : 0x800u;
        uint8_t *nb = NULL;
        if (sz + grow >= sz) nb = crt_realloc_crt(begin, sz + grow);
        if (!nb) {
            if (sz + 16 < sz || !(nb = crt_realloc_crt(begin, sz + 16))) return 0;
        }
        end = nb + 4 * (used >> 2);
        *g_crt.onexitbegin = crt_encode_pointer(CRT_A(nb));
    }
    *(uint32_t *)end = crt_encode_pointer(fn);
    *g_crt.onexitend = crt_encode_pointer(CRT_A(end + 4));
    return fn;
}

/* FUN_004fa4d8 / YSF_0052f63f (_onexit) */
uint32_t crt_onexit(uint32_t fn)
{
    crt_lockexit();
    uint32_t r = onexit_nolock(fn);
    crt_unlockexit();
    return r;
}

/* FUN_004fa514 / YSF_0052f67b (atexit): 0 on success, −1 */
int32_t crt_atexit(uint32_t fn)
{
    return (crt_onexit(fn) != 0) - 1;
}

/* ================================ misc ================================ */

/* FUN_004fb12b / YSF_00531773 (srand) */
void crt_srand(uint32_t seed) { PTD32(crt_getptd(), PTD_HOLDRAND) = seed; }

/* FUN_004fb13d / YSF_00531785 (rand): holdrand · 214013 + 2531011, bits 16..30 */
int32_t crt_rand(void)
{
    uint8_t *p = crt_getptd();
    uint32_t v = PTD32(p, PTD_HOLDRAND) * 214013u + 2531011u;
    PTD32(p, PTD_HOLDRAND) = v;
    return (int32_t)((v >> 16) & 0x7fffu);
}

/* FUN_004f90ae / YSF_0053146f (_set_se_translator): the ptd's +0x80 */
uint32_t crt_set_se_translator(uint32_t fn)
{
    uint32_t old = PTD32(crt_getptd(), PTD_TRANSLATOR);
    PTD32(crt_getptd(), PTD_TRANSLATOR) = fn;
    return old;
}

/* FUN_004fcd52 / YSF_00532867 (_set_new_handler): under _HEAP_LOCK, the old one decoded, the new one encoded */
uint32_t crt_set_new_handler(uint32_t fn)
{
    crt_lock(CRT_HEAP_LOCK);
    uint32_t old = crt_decode_pointer(*g_crt.pnhheap);
    *g_crt.pnhheap = crt_encode_pointer(fn);
    crt_unlock(CRT_HEAP_LOCK);
    return old;
}

/* FUN_004fccfe / YSF_005328c5 (_set_new_mode): 0 / 1 (old returned), else EINVAL, −1 */
int32_t crt_set_new_mode(uint32_t mode)
{
    if (mode < 2) {
        int32_t old = *g_crt.newmode;
        *g_crt.newmode = (int32_t)mode;
        return old;
    }
    *crt_errno() = CRT_EINVAL;
    crt_invalid_parameter();
    return -1;
}

/* FUN_004d31e0 / FUN_004e8cd0 (FLIRT-flagged one-liners: `*this = 0` — a Concurrency::details::_NonReentrantLock
 * reset / a zeroing ctor; game objects (gtables / gres call them), kept here because the worklist counts them CRT) */
void crt_zero_reset(uint32_t *self) { *self = 0; }
uint32_t *crt_zero_init(uint32_t *self) { *self = 0; return self; }
