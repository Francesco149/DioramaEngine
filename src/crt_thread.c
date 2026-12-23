/* crt_thread.c — _beginthreadex and the thread start thunk (the game's sound thread: src/gaudmgr.h's _beginthreadex call
 * 0x4fd38b). The new thread's _tiddata is made by the creator (inheriting its locale), handed to CreateThread as the
 * start parameter of _threadstartex, which installs it in FLS (or, when the thread already has one, copies the start
 * routine / argument / handle over and frees the passed block), then calls the routine and _endthreadex's its result. */
#include "crt_core.h"

#define C g_crt_calls

/* FUN_004fd38b / YSF_00532ff8 (_beginthreadex): NULL routine → EINVAL; ptd = _calloc_crt(1, 0x214) + _initptd(the creator's locinfo),
 * handle −1, +0x54 routine, +0x58 argument; CreateThread(_threadstartex, ptd) (tid out: the caller's, else a dummy);
 * failure → the ptd freed, errno from GetLastError */
uint32_t crt_beginthreadex(void *sec, uint32_t stack, uint32_t start, void *arg, uint32_t flags, uint32_t *tid)
{
    DWORD err = 0, dummy;
    if (!start) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return 0;
    }
    crt_set_flsgetvalue();
    uint8_t *ptd = crt_calloc_crt(1, PTD_SIZE);
    if (ptd) {
        uint8_t *me = crt_getptd();
        crt_initptd(ptd, CRT_P(PTD32(me, PTD_LOCINFO)));
        PTD32(ptd, PTD_THANDLE) = 0xffffffffu;
        PTD32(ptd, PTD_INITARG) = CRT_A(arg);
        PTD32(ptd, PTD_INITADDR) = start;
        HANDLE h = C.bt_create((LPSECURITY_ATTRIBUTES)sec, stack, (LPTHREAD_START_ROUTINE)CRT_P(g_crt.threadstartex), ptd,
                               flags, tid ? (LPDWORD)tid : &dummy);
        if (h) return CRT_A(h);
        err = C.bt_lasterr();
    }
    crt_free(ptd);
    if (err) crt_dosmaperr(err);
    return 0;
}

/* FUN_004fd28a / YSF_00532ef7 (_endthreadex): the TLS hook (.rdata 0x53bfb8 → nullsub: nothing), the thread's ptd freed, ExitThread */
void crt_endthreadex(uint32_t code)
{
    uint8_t *ptd = crt_getptd_noexit();
    if (ptd) crt_freeptd(ptd);
    C.et_exit(code);
    __builtin_unreachable();
}

/* FUN_004fd2c7 (_callthreadstartex): the routine of the thread's ptd (stdcall), its result to _endthreadex.
 * PORT-DEBT(crt-seh-thread, simplified, 0x4fd2c7): retail's __except(_XcptFilter) around the call is not reproduced */
static __attribute__((noreturn)) void callthreadstartex(void)
{
    uint8_t *ptd = crt_getptd();
    uint32_t r = ((uint32_t (WINAPI *)(void *))CRT_P(PTD32(ptd, PTD_INITADDR)))(CRT_P(PTD32(ptd, PTD_INITARG)));
    crt_endthreadex(r);
}

/* FUN_004fd308 / YSF_00532f75 (_threadstartex@4): FLS getter restored; a ptd already there (made by a DLL notification) takes the
 * routine / argument / handle and the passed block is freed; else the passed block is installed (failure: ExitThread
 * (GetLastError)) and gets its tid; the TLS hook (.rdata 0x53bfb4 → nullsub: nothing); _callthreadstartex */
DWORD WINAPI crt_threadstartex(void *param)
{
    uint8_t *p = param;
    crt_set_flsgetvalue();
    uint8_t *ptd = crt_fls_getvalue(crt_get_flsindex());
    if (ptd) {
        PTD32(ptd, PTD_INITADDR) = PTD32(p, PTD_INITADDR);
        PTD32(ptd, PTD_INITARG) = PTD32(p, PTD_INITARG);
        PTD32(ptd, PTD_THANDLE) = PTD32(p, PTD_THANDLE);
        crt_freefls(p);
    } else {
        if (!crt_fls_setvalue(crt_get_flsindex(), p))
            C.ts_exit(C.ts_lasterr());
        PTD32(p, PTD_TID) = C.ts_tid();
    }
    callthreadstartex();
}
