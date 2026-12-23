/* rh_msvccrt.inc — included by rh_hooks.c after rh_gsmall.inc: the ported MSVC 2008 CRT (src/crt_*.c,
 * docs/findings/msvc-crt.md). The binds: every CRT global → retail's address, every OS call → retail's IAT slot (rhost's
 * overrides under it: the heap arena, the virtual clock, the hermetic files, Fls* / Encode/DecodePointer's fixed thunks),
 * the unported callees → their VAs. `sa` (--standalone): the callbacks handed to the OS (FlsAlloc's _freefls,
 * CreateThread's _threadstartex, EnumSystemLocalesA's procs) stay the ports' own (_exit, stored encoded in .data: retail's VA in both); the hybrid passes retail's
 * VAs (what retail itself passes; their rows land on the ports). The rows: rh_msvccrt_rows.h, dispatched by rep_msvccrt.
 * Gates (context GC_CRTENTRY = the PE entry's ESP E; __tmainCRTStartup is entered by `jmp` at E; __SEH_prolog4(0x58):
 * its body ESP E − 0x7c): WinMain 0x4fc6eb (4 arguments, sp E − 0x7c),
 * _cinit (entered at E − 0x84) → _initterm_e (E − 0x94; its `call ecx` 0x4f6d01 at E − 0x9c) / _initterm (E − 0x90; its
 * `call eax` 0x4f6cdd at E − 0x98). An entry hook entered off retail's stack (E below RETAIL_STACK_LO): plain calls. */
#include "crt_core.h"
#include "crt_locale.h"
#include "crt_stdio.h"
#include "crt_fltin.h"
#include "strutil.h"
#include "gplitem.h"
#define MV(va) CRT_VA(va)                       /* the address in this edition (crt_core.h; Felghana: src/crt_va_ysf.h) */
#define IAT(T, va) (*(T *const *)(uintptr_t)MV(va))
#define RV(T, va) ((T)(uintptr_t)MV(va))
static void crt_core_bind(int sa)
{
    crt_core_refs *r = &g_crt;
    r->crtheap = RV(uint32_t *, 0x5e759cu);
    r->active_heap = RV(int32_t *, 0x5e780cu);
    r->sbh_threshold = RV(uint32_t *, 0x5e781cu);
    r->newmode = RV(int32_t *, 0x5e75a0u);
    r->maxwait = RV(uint32_t *, 0x5e7580u);
    r->pnhheap = RV(uint32_t *, 0x5e6d60u);
    r->flsindex = RV(uint32_t *, 0x56c510u);
    r->tlsindex = RV(uint32_t *, 0x56c514u);
    r->pfls_alloc = RV(uint32_t *, 0x5e7084u);
    r->pfls_getvalue = RV(uint32_t *, 0x5e7088u);
    r->pfls_setvalue = RV(uint32_t *, 0x5e708cu);
    r->pfls_free = RV(uint32_t *, 0x5e7090u);
    r->errno_noptd = RV(int32_t *, 0x56c6b0u);
    r->doserrno_noptd = RV(uint32_t *, 0x56c6b4u);
    r->errtable = RV(const int32_t *, 0x56c548u);
    r->locktable = RV(crt_lockent *, 0x56c6e0u);
    r->lclcritsects = RV(CRITICAL_SECTION *, 0x5e73d0u);
    r->xcptacttab = RV(const void *, 0x53c900u);
    r->kernel32_w = RV(const uint16_t *, 0x53c7c4u);
    r->exitflag_lock = RV(uint32_t *, 0x5e6d30u);
    r->exitflag = RV(uint32_t *, 0x5e6d2cu);
    r->exitflag_tmp = RV(uint8_t *, 0x5e6d28u);
    r->onexitbegin = RV(uint32_t *, 0x5e896cu);
    r->onexitend = RV(uint32_t *, 0x5e8968u);
    r->exit_fn = RV(uint32_t *, 0x56c080u);
    r->inval_handler = RV(uint32_t *, 0x5e6d50u);
    r->app_type = RV(uint32_t *, 0x56c410u);
    r->error_mode = RV(uint32_t *, 0x5e6d5cu);
    r->security_cookie = RV(uint32_t *, 0x56c064u);
    r->security_cookie_c = RV(uint32_t *, 0x56c068u);
    r->acmdln = RV(char **, 0x5e7944u);
    r->aenvptr = RV(char **, 0x5e6d54u);
    r->argc = RV(int32_t *, 0x5e6d04u);
    r->argv = RV(char ***, 0x5e6d08u);
    r->environ_ = RV(char ***, 0x5e6d10u);
    r->pgmptr = RV(char **, 0x5e6d20u);
    r->pgmname = RV(char *, 0x5e75a8u);
    r->env_initialized = RV(uint32_t *, 0x5e8964u);
    r->mbctype_initialized = RV(uint32_t *, 0x5e8970u);
    r->envstr_mode = RV(uint32_t *, 0x5e76b0u);
    r->dyn_tls_init = RV(uint32_t *, 0x5e8974u);
    r->sse2_available = RV(uint32_t *, 0x5e7940u);
    r->use_sse2_mathfcns = RV(uint32_t *, 0x5e782cu);
    r->fpmath_hook = RV(uint32_t *, 0x53bfb0u);
    r->adjust_fdiv = RV(uint32_t *, 0x5e6cfcu);
    r->daz_ok = RV(uint32_t *, 0x56ce48u);
    r->sigabrt_act = RV(uint32_t *, 0x5e7538u);
    r->purecall = RV(uint32_t *, 0x5e709cu);
    r->sigint_act = RV(uint32_t *, 0x5e7534u);
    r->sigs = RV(uint32_t *, 0x5e7520u);
    r->terminate_hook = RV(uint32_t *, 0x5e70a0u);
    r->watson_flag = RV(uint32_t *, 0x5e7808u);
    r->nomem_once = RV(uint32_t *, 0x5e6d44u);
    r->nomem_obj = RV(uint8_t *, 0x5e6d38u);
    r->ti_badalloc = RV(const void *, 0x54dce8u);
    r->badalloc_dtor = MV(0x52a95au);
    r->image_base = RV(const uint8_t *, 0x400000u);
    r->xi_a = RV(const uint32_t *, 0x52b5e8u); r->xi_z = RV(const uint32_t *, 0x52b604u);
    r->xc_a = RV(const uint32_t *, 0x52b47cu); r->xc_z = RV(const uint32_t *, 0x52b5e4u);
    r->xp_a = RV(const uint32_t *, 0x52b608u); r->xp_z = RV(const uint32_t *, 0x52b614u);
    r->xt_a = RV(const uint32_t *, 0x52b618u); r->xt_z = RV(const uint32_t *, 0x52b61cu);
    r->rtc_ia = RV(const uint32_t *, 0x54da4cu); r->rtc_iz = RV(const uint32_t *, 0x54da4cu);
    r->rtc_ta = RV(const uint32_t *, 0x54da54u); r->rtc_tz = RV(const uint32_t *, 0x54da54u);
    r->tls_hook1 = RV(const uint32_t *, 0x53bfb4u);
    r->tls_hook2 = RV(const uint32_t *, 0x53bfb8u);
    r->cfltcvt_tab = RV(uint32_t *, 0x56c6b8u);
    r->rterrs = RV(const int32_t *, 0x56c458u);
    r->nmsg_buf = RV(char *, 0x5e6d70u);
    if (!sa) {
        r->freefls = MV(0x4febc2u);
        r->crt_tls_alloc = MV(0x4fe991u);
        r->threadstartex = MV(0x4fd308u);
    }
    r->exit_ = MV(0x4f6f4du);                  /* stored encoded in .data (0x56c080): retail's VA in both modes (its row: the port) */
    r->terminate_ = MV(0x50026du);            /* unported (the EH runtime): reached only by terminate() */
    r->rtc_terminate = MV(0x502c17u);         /* run_entry() maps it onto the port */
    r->cxx_uef = MV(0x511661u);               /* unported: runs only on an unhandled exception */

    crt_core_calls *c = &g_crt_calls;
    c->hi_create = IAT(__typeof__(*c->hi_create), 0x52b0c4u);
    c->ma_alloc = c->ci_alloc = c->ra_alloc_v6 = IAT(__typeof__(*c->ma_alloc), 0x52b0c0u);
    c->fr_free = IAT(__typeof__(*c->fr_free), 0x52b0bcu);
    c->ra_realloc_v6 = c->ra_realloc = IAT(__typeof__(*c->ra_realloc), 0x52b180u);
    c->ms_size = IAT(__typeof__(*c->ms_size), 0x52b184u);
    c->fr_lasterr = c->ra_lasterr_nh = c->ra_lasterr = c->gp_lasterr = c->es_lasterr = c->bt_lasterr = c->ts_lasterr =
        IAT(__typeof__(*c->fr_lasterr), 0x52b234u);
    c->mc_sleep = c->cc_sleep = c->rc_sleep = c->wm_sleep = IAT(__typeof__(*c->mc_sleep), 0x52b280u);
    c->mt_gmh = c->ip_gmh = c->en_gmh = c->de_gmh = c->wm_gmh = c->ce_gmh = IAT(__typeof__(*c->mt_gmh), 0x52b284u);
    c->mt_gpa = c->ip_gpa = c->en_gpa = c->de_gpa = c->ce_gpa = c->pf_gpa = IAT(__typeof__(*c->mt_gpa), 0x52b208u);
    c->mt_tlsalloc = c->ta_alloc = IAT(__typeof__(*c->mt_tlsalloc), 0x52b1d8u);
    c->mt_tlsset = c->mt_tlsset_fb = c->fp_tlsset = c->fg_tlsset = IAT(__typeof__(*c->mt_tlsset), 0x52b1d4u);
    c->mt_tlsget_fb = c->fp_tlsget = c->fg_tlsget = c->fv_tlsget = c->en_tlsget = c->de_tlsget =
        IAT(__typeof__(*c->fg_tlsget), 0x52b1dcu);
    c->mt_tlsfree_fb = c->tt_free = IAT(__typeof__(*c->tt_free), 0x52b1d0u);
    c->mt_tid = c->gp_tid = c->ck_tid = c->ts_tid = IAT(__typeof__(*c->mt_tid), 0x52b228u);
    c->dl_delete = IAT(__typeof__(*c->dl_delete), 0x52b100u);
    c->gp_setlasterr = IAT(__typeof__(*c->gp_setlasterr), 0x52b1ccu);
    c->ip_inc = IAT(__typeof__(*c->ip_inc), 0x52b278u);
    c->ff_dec = IAT(__typeof__(*c->ff_dec), 0x52b268u);
    c->ul_leave = IAT(__typeof__(*c->ul_leave), 0x52b0fcu);
    c->lk_enter = IAT(__typeof__(*c->lk_enter), 0x52b0f8u);
    c->cs_init = IAT(__typeof__(*c->cs_init), 0x52b1c0u);
    c->wa_dbg = IAT(__typeof__(*c->wa_dbg), 0x52b26cu);
    c->wa_setuef = c->xu_setuef = IAT(__typeof__(*c->wa_setuef), 0x52b25cu);
    c->wa_uef = IAT(__typeof__(*c->wa_uef), 0x52b260u);
    c->wa_curproc = IAT(__typeof__(*c->wa_curproc), 0x52b230u);
    c->wa_term = IAT(__typeof__(*c->wa_term), 0x52b264u);
    c->ep_exit = IAT(__typeof__(*c->ep_exit), 0x52b27cu);
    c->nm_modname = c->sa_modname = IAT(__typeof__(*c->nm_modname), 0x52b270u);
    c->nm_stdh = IAT(__typeof__(*c->nm_stdh), 0x52b1e0u);
    c->nm_write = IAT(__typeof__(*c->nm_write), 0x52b08cu);
    c->nm_msgbox = RV(__typeof__(c->nm_msgbox), 0x5185e1u);   /* cdecl (text, caption, type): a gate under the hybrid */
    c->st_startinfo = IAT(__typeof__(*c->st_startinfo), 0x52b254u);
    c->st_cmdline = IAT(__typeof__(*c->st_cmdline), 0x52b258u);
    c->st_winmain = RV(__typeof__(c->st_winmain), 0x40abe0u);  /* stdcall WinMain: the port's (standalone thunk) */
    c->es_getw = IAT(__typeof__(*c->es_getw), 0x52b170u);
    c->es_w2mb = IAT(__typeof__(*c->es_w2mb), 0x52b128u);
    c->es_freew = IAT(__typeof__(*c->es_freew), 0x52b174u);
    c->es_geta = IAT(__typeof__(*c->es_geta), 0x52b178u);
    c->es_freea1 = c->es_freea2 = IAT(__typeof__(*c->es_freea1), 0x52b17cu);
    c->ck_ft = IAT(__typeof__(*c->ck_ft), 0x52b168u);
    c->ck_pid = IAT(__typeof__(*c->ck_pid), 0x52b22cu);
    c->ck_tick = IAT(__typeof__(*c->ck_tick), 0x52b16cu);
    c->ck_qpc = IAT(__typeof__(*c->ck_qpc), 0x52b104u);
    c->pf_gmh = IAT(__typeof__(*c->pf_gmh), 0x52b274u);
    c->bt_create = IAT(__typeof__(*c->bt_create), 0x52b1e4u);
    c->ts_exit = c->et_exit = IAT(__typeof__(*c->ts_exit), 0x52b1e8u);
    /* the EH runtime (unported; reached only when operator new fails): thiscall / stdcall at their VAs — the hybrid needs
     * gates with ECX (0x4f87df, 0x407b40) if this path is ever exercised */
    c->nw_badalloc_ctor = RV(__typeof__(c->nw_badalloc_ctor), 0x4f87dfu);
    c->nw_badalloc_copy = RV(__typeof__(c->nw_badalloc_copy), 0x407b40u);
    c->nw_throw = RV(__typeof__(c->nw_throw), 0x4f69feu);
}

static void crt_locale_bind(int sa)
{
    crt_locale_refs *r = &g_crtloc;
    r->globallocalestatus = RV(int32_t *, 0x56cd30u);
    r->clocale = RV(const char *, 0x56cd38u);
    r->ptlocinfo = RV(crt_locinfo **, 0x56ce18u);
    r->initiallocinfo = RV(crt_locinfo *, 0x56cd40u);
    r->initiallocalestructinfo = RV(crt_localeinfo *, 0x56ce20u);
    r->ptmbcinfo = RV(crt_mbcinfo **, 0x56cc38u);
    r->initialmbcinfo = RV(crt_mbcinfo *, 0x56c810u);
    r->locale_changed = RV(int32_t *, 0x5e6d4cu);
    r->lc_codepage = RV(uint32_t *, 0x5e7570u);
    r->lc_collate_cp = RV(uint32_t *, 0x5e7574u);
    r->lc_handle = RV(uint32_t *, 0x5e7558u);
    r->lc_clike = RV(int32_t *, 0x56ce1cu);
    r->lc_time_curr = RV(uint32_t **, 0x56cf50u);
    r->lconv = RV(char ***, 0x56cf88u);
    r->pctype = RV(const uint16_t **, 0x56ce90u);
    r->mb_cur_max = RV(int32_t *, 0x56cf8cu);
    r->mbcodepage = RV(uint32_t *, 0x5e754cu);
    r->ismbcodepage = RV(int32_t *, 0x5e7550u);
    r->mblcid = RV(uint32_t *, 0x5e7554u);
    r->mbulinfo = RV(uint16_t *, 0x5e7540u);
    r->mbctype = RV(uint8_t *, 0x56ca30u);
    r->mbcasemap = RV(uint8_t *, 0x56cb38u);
    r->fsystemset = RV(int32_t *, 0x5e753cu);
    r->rgctypeflag = RV(const uint8_t *, 0x56cc3cu);
    r->rgcode_page_info = RV(const crt_cpinfo_rg *, 0x56cc40u);
    r->lconv_c = RV(char **, 0x56cf58u);
    r->lc_time_c = RV(uint32_t *, 0x56ce98u);
    r->ctype_c = RV(const uint16_t *, 0x53cac0u);
    r->clmap_c = RV(const uint8_t *, 0x53cf48u);
    r->cumap_c = RV(const uint8_t *, 0x53d0c8u);
    r->ctype_loc_style = RV(const uint16_t **, 0x56c370u);
    r->first_127char = RV(const char *, 0x53c0d0u);
    r->catname = RV(const char *const *, 0x53c088u);
    r->rg_language = RV(const crt_rg_name *, 0x53d808u);
    r->rg_country = RV(const crt_rg_name *, 0x53da10u);
    r->default_country = RV(const uint16_t *, 0x53dac8u);
    r->wtest = RV(const uint16_t *, 0x53daf8u);
    r->lcdata_w = RV(uint16_t *, 0x5e7094u);
    r->gst_mode = RV(int32_t *, 0x5e7588u);
    r->lcmap_mode = RV(int32_t *, 0x5e76b4u);
    r->gli_mode = RV(int32_t *, 0x5e773cu);
    if (!sa) {   /* the hybrid: retail's VAs (what retail hands EnumSystemLocalesA; their rows land on the ports) */
        r->enum_language = RV(LOCALE_ENUMPROCA, 0x507dc6u);
        r->enum_country = RV(LOCALE_ENUMPROCA, 0x507ae8u);
        r->enum_langcountry = RV(LOCALE_ENUMPROCA, 0x507bf4u);
    }   /* the standalone: the ports' own (the plain defaults) */

    crt_locale_calls *c = &g_crtloc_calls;
    typedef LONG (WINAPI *il_t)(LONG volatile *);
    c->alr_inc = c->um_inc = c->sp_inc = IAT(__typeof__(*c->alr_inc), 0x52b278u);
    c->rlr_dec = c->ga_dec1 = c->ga_dec2 = c->sc_dec = c->um_dec = c->sp_dec1 = c->sp_dec2 = c->it_dec = c->in_dec =
        c->im_dec1 = c->im_dec2 = c->ic_dec1 = c->ic_dec2 = IAT(__typeof__(*c->rlr_dec), 0x52b268u);
    c->gli_err = c->gst_err = c->lm_err = c->gla_err = IAT(__typeof__(*c->gli_err), 0x52b234u);
    c->sul_cpinfo = c->sm_cpinfo = c->ic_cpinfo = c->cc_cpinfo = IAT(__typeof__(*c->sul_cpinfo), 0x52b1bcu);
    c->gs_oemcp = IAT(__typeof__(*c->gs_oemcp), 0x52b1b4u);
    c->gs_acp = c->pc_acp = IAT(__typeof__(*c->gs_acp), 0x52b1b8u);
    c->sm_valid = c->gq_validcp = IAT(__typeof__(*c->sm_valid), 0x52b1b0u);
    c->pc_gli1 = c->pc_gli2 = c->ce_gli = c->td_gli = c->lc_gli = c->le_gli = c->gq_gli = c->gla_a = c->gac_gli =
        IAT(__typeof__(*c->pc_gli1), 0x52b198u);
    c->glc_enum = c->gl_enum = c->gq_enum = IAT(__typeof__(*c->glc_enum), 0x52b194u);
    c->gq_udlcid = IAT(__typeof__(*c->gq_udlcid), 0x52b19cu);
    c->gq_validloc = IAT(__typeof__(*c->gq_validloc), 0x52b190u);
    c->gst_w1 = c->gst_w2 = IAT(__typeof__(*c->gst_w1), 0x52b188u);
    c->gst_a = IAT(__typeof__(*c->gst_a), 0x52b18cu);
    c->gst_mb2w = c->lm_mb2w = c->cc_mb2w = IAT(__typeof__(*c->gst_mb2w), 0x52b200u);
    c->lm_w1 = c->lm_w2 = c->lm_w3 = IAT(__typeof__(*c->lm_w1), 0x52b160u);
    c->lm_wc2mb = c->gla_wc2mb = c->cc_wc2mb1 = c->cc_wc2mb2 = IAT(__typeof__(*c->lm_wc2mb), 0x52b128u);
    c->lm_a1 = c->lm_a2 = IAT(__typeof__(*c->lm_a1), 0x52b164u);
    c->liq_w = c->gla_w = IAT(__typeof__(*c->liq_w), 0x52b15cu);
    (void)sizeof(il_t);
}

static void crt_stdio_bind(void)
{
    crt_stdio_calls *c = &g_crtio_calls;
    g_crtio = (crt_stdio_refs){
        RV(crt_file *, 0x56c0f0u),            /* _iob */
        RV(crt_file ***, 0x5e7950u),          /* __piob */
        RV(int32_t *, 0x5e8960u),             /* _nstream */
        RV(crt_ioinfo **, 0x5e7840u),         /* __pioinfo */
        RV(int32_t *, 0x5e7834u),             /* _nhandle */
        RV(crt_ioinfo *, 0x56ce50u),          /* __badioinfo */
        RV(int32_t *, 0x5e7800u),             /* _fmode */
        RV(int32_t *, 0x5e6d00u),             /* _umaskval */
        RV(int32_t *, 0x5e7744u),             /* _commode */
        RV(int32_t *, 0x5e6d48u),             /* _cflush */
        RV(uint32_t *, 0x5e6d34u),            /* __enable_percent_n */
        RV(const uint8_t *, 0x53c860u),       /* __lookuptable */
        RV(const char *const *, 0x56c540u),   /* __nullstring */
        RV(const uint16_t *const *, 0x56c544u),   /* __wnullstring */
        RV(uint32_t *, 0x56c6b8u),            /* _cfltcvt_tab */
        RV(const uint8_t *, 0x56d310u),       /* _lookuptrailbytes */
        RV(intptr_t *, 0x56d834u),            /* the console output handle */
        RV(intptr_t *, 0x56d830u),            /* the console input handle */
    };
    g_crtflt = (crt_fltcvt_refs){
        RV(const uint8_t *, 0x56d508u), RV(const uint8_t *, 0x56d668u),   /* _pow10pos / _pow10neg */
        RV(const int32_t *, 0x5e7740u),                                   /* _outputformat */
        RV(const char *, 0x547440u), RV(const char *, 0x547438u), RV(const char *, 0x547430u), RV(const char *, 0x547428u),
        RV(const char *, 0x53c8bcu),                                      /* "e+000" */
    };
    g_crtfltin = (crt_fltin_refs){
        RV(const uint8_t *, 0x56d508u), RV(const uint8_t *, 0x56d668u),   /* _pow10pos / _pow10neg */
        RV(const int32_t *, 0x56d4d4u),                                   /* _ld12tod's FpFormatDescriptor (double) */
    };
    c->ca_delete = IAT(__typeof__(*c->ca_delete), 0x52b100u);
    c->cm_flush = IAT(__typeof__(*c->cm_flush), 0x52b094u);
    c->cm_err = IAT(__typeof__(*c->cm_err), 0x52b234u);
    c->tc_close = IAT(__typeof__(*c->tc_close), 0x52b240u);
    c->lf_enter = c->lf2_enter = c->gs_enter = c->lk_enter = c->ao_enter = IAT(__typeof__(*c->lf_enter), 0x52b0f8u);
    c->uf_leave = c->uf2_leave = c->ul_leave = c->ao_leave = IAT(__typeof__(*c->uf_leave), 0x52b0fcu);
    c->io_startup = IAT(__typeof__(*c->io_startup), 0x52b254u);
    c->io_ftype_inh = c->io_ftype_std = c->to_ftype = IAT(__typeof__(*c->io_ftype_inh), 0x52b1a8u);
    c->io_stdh = IAT(__typeof__(*c->io_stdh), 0x52b1e0u);
    c->io_hcount = IAT(__typeof__(*c->io_hcount), 0x52b1acu);
    c->cn_close = c->to_close = c->to_close2 = IAT(__typeof__(*c->cn_close), 0x52b240u);
    c->cn_err = c->rn_peek_err = c->rn_mb2wc_err = c->rn_peekw_err = c->rn_err = c->ls_err = c->l64_err = c->to_err =
        c->to_err2 = c->to_err3 = IAT(__typeof__(*c->cn_err), 0x52b234u);
    c->rn_read = c->rn_peek = c->rn_peekw = IAT(__typeof__(*c->rn_read), 0x52b084u);
    c->rn_mb2wc = IAT(__typeof__(*c->rn_mb2wc), 0x52b200u);
    c->ls_seek = c->l64_seek = IAT(__typeof__(*c->ls_seek), 0x52b080u);
    c->so_std = c->fo_std = IAT(__typeof__(*c->so_std), 0x52b150u);
    c->to_open = c->to_open_w = c->to_open3 = IAT(__typeof__(*c->to_open), 0x52b224u);
    c->sp_flsbuf = c->wc_flsbuf = RV(crt_flsbuf_fn, 0x500462u);
    c->fl_write = c->to_write = RV(crt_write_fn, 0x5199f0u);
    c->to_chsize = RV(int32_t (*)(int32_t, int32_t), 0x520eb9u);
    c->of_ccs = RV(crt_mbsncmp_fn, 0x51d946u);
    c->of_utf8 = c->of_utf16 = c->of_unicode = RV(crt_mbsncmp_fn, 0x51d7c2u);
    c->ol_wctomb_c = c->ol_wctomb_s = RV(crt_wctomb_s_fn, 0x519ce5u);
}

/* ---- gates ---- */
static long g_mcg[4];
#ifdef DE_GAME_YSF
static uint32_t g_mc_entry;
#endif
static uint32_t mc_entry_esp(void)   /* E, or 0: no context / entered off retail's stack (plain call) */
{
#ifdef DE_GAME_YSF
    uint32_t e = g_mc_entry;
#else
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_CRTENTRY) return 0;
    uint32_t e = g_gc_esp[g_gc_n - 1];
#endif
    return e >= RETAIL_STACK_LO ? e : 0;
}
static int WINAPI b_mc_winmain(HINSTANCE h, HINSTANCE p, LPSTR cmd, int show)
{
    uint32_t e = mc_entry_esp();
    g_mcg[0]++;
    if (!e) return ((int (WINAPI *)(HINSTANCE, HINSTANCE, LPSTR, int))(uintptr_t)MV(0x40abe0u))(h, p, cmd, show);
    const uint32_t a[4] = { A(h), A(p), A(cmd), (uint32_t)show };
    return (int)gate_call(MV(0x40abe0u), e - 0x7cu, 0, a, 4);   /* the body ESP: the arguments below it */
}
static uint32_t b_mc_xc(uint32_t va)   /* _initterm's `call eax` 0x4f6cdd (the __xc table, from _cinit) */
{
    uint32_t e = mc_entry_esp();
    g_mcg[1]++;
    return e ? gate_call(va, e - 0x98u, 0, NULL, 0) : crt_call_va(va);
}
static uint32_t b_mc_xi(uint32_t va)   /* _initterm_e's `call ecx` 0x4f6d01 (the __xi table, from _cinit) */
{
    uint32_t e = mc_entry_esp();
    g_mcg[2]++;
    return e ? gate_call(va, e - 0x9cu, 0, NULL, 0) : crt_call_va(va);
}
static void b_mc_cookie(void) { *(uint32_t *)(uintptr_t)MV(0x56c068u) = ~*(uint32_t *)(uintptr_t)MV(0x56c064u); }   /* rhost.c
                                           * my_security_init_cookie: the default cookie kept (deterministic) */

#ifndef DE_GAME_YSF
/* the vorbisfile callbacks (src/gaudio.c ga_cb_*: the game's thunks 0x4ee070 / 0x4ee080 / 0x4ee0a0 / 0x4ee0b0 jmp to the
 * CRT): straight to the ported stdio (no gates: they run on the sound fiber too) */
static uint32_t b_mc_fread(void *b, uint32_t s, uint32_t n, void *f) { g_mcg[3]++; return crt_fread(b, s, n, f); }
static int32_t b_mc_fseek(void *f, int32_t off, int32_t wh) { return crt_fseek(f, off, wh); }
static int32_t b_mc_fclose(void *f) { return crt_fclose(f); }
static int32_t b_mc_ftell(void *f) { return crt_ftell(f); }
#endif
static void msvccrt_bind(void)
{
    int sa = O.standalone;
    crt_core_bind(sa);
    crt_locale_bind(sa);
    crt_stdio_bind();
    g_crt_calls.st_winmain = b_mc_winmain;
    g_crt_calls.ci_xc = b_mc_xc;
    g_crt_calls.ci_xi = b_mc_xi;
    g_crt_calls.ep_cookie = b_mc_cookie;
#ifndef DE_GAME_YSF   /* Felghana: the registry, tools/rhost/ysf/ports, binds theirs */
    /* the port's own callers of the CRT: straight to the ports (one CRT state: retail's) */
    g_sys.new_arr = crt_new_arr;
    g_sys.delete_arr = crt_delete_arr;
    g_sys.control87 = crt_control87;
    g_crtm_errno = (int *(*)(void))crt_errno;
    g_mbcs_chr = crt_mbschr;
    g_mbcs_rchr = crt_mbsrchr;
    g_mbcs_tok = crt_mbstok;
    g_str_atof = crt_atof;
    g_gaudio_calls.cb_fread = b_mc_fread;
    g_gaudio_calls.cb_fseek = b_mc_fseek;
    g_gaudio_calls.cb_fclose = b_mc_fclose;
    g_gaudio_calls.cb_ftell = b_mc_ftell;
#endif
}
#undef IAT
#undef RV
#undef MV

/* ---- the rows (rh_msvccrt_rows.h): cdecl unless the row pops (stdcall / thiscall: ECX) ---- */
#ifdef DE_GAME_YSF   /* its rows: ysf/ports/crt.json (tools/xgame/crtmap.py --ports), each naming its case below by Ys VI's address */
#define MC_ECX f->in.ecx
#define MC_ESP f->in.esp
#define r_st0 r_st
#define MC_KEY mc_key
static void rep_msvccrt(hframe *f, uint32_t mc_key)
#else
#define MC_ECX f->ecx
#define MC_ESP f->esp
#define MC_KEY f->h->va
static long g_mcr[MC_N];
static void rep_msvccrt(hframe *f)
#endif
#define P(x) ((void *)(uintptr_t)(x))
#define R(x) (f->r_eax = (uint32_t)(uintptr_t)(x))
{
    const uint32_t *a = f->a;
#ifndef DE_GAME_YSF
    g_mcr[f->h - &H[H_MC_FIRST]]++;
#endif
    switch (MC_KEY) {
    /* the heap */
    case 0x50e45fu: R(crt_heap_init((int32_t)a[0])); break;
    case 0x4fb061u: R(crt_malloc(a[0])); break;
    case 0x4fb15fu: crt_free(P(a[0])); break;
    case 0x513151u: R(crt_calloc_impl(a[0], a[1], P(a[2]))); break;
    case 0x4fdf74u: R(crt_calloc(a[0], a[1])); break;
    case 0x51c438u: R(crt_realloc(P(a[0]), a[1])); break;
    case 0x50b040u: R(crt_msize(P(a[0]))); break;
    case 0x504c07u: R(crt_malloc_crt(a[0])); break;
    case 0x504c4cu: R(crt_calloc_crt(a[0], a[1])); break;
    case 0x504c98u: R(crt_realloc_crt(P(a[0]), a[1])); break;
    case 0x4fcd9eu: R(crt_callnewh(a[0])); break;
    case 0x4f87fau: R(crt_new(a[0])); break;
    case 0x4f5c68u: R(crt_new_arr(a[0])); break;
    case 0x4f5f4du: crt_delete(P(a[0])); break;
    case 0x4f5e66u: crt_delete_arr(P(a[0])); break;
    case 0x4fad47u: R(crt_aligned_malloc(a[0], a[1])); break;
    case 0x4fac2au: R(crt_aligned_offset_malloc(a[0], a[1], a[2])); break;
    case 0x4fad2du: crt_aligned_free(P(a[0])); break;
    case 0x4fdad0u: crt_freea(P(a[0])); break;
    case 0x4fcd52u: R(crt_set_new_handler(a[0])); break;
    case 0x4fccfeu: R(crt_set_new_mode(a[0])); break;
    /* the core */
    case 0x501280u: R(crt_errno()); break;
    case 0x501293u: R(crt_doserrno()); break;
    case 0x5012a6u: crt_dosmaperr(a[0]); R(crt_errno()); break;   /* retail returns _errno()'s pointer */
    case 0x50123eu: R(crt_get_errno_from_oserr(a[0])); break;
    case 0x4feba8u: R(crt_getptd()); break;
    case 0x4feb2fu: R(crt_getptd_noexit()); break;
    case 0x4fea48u: crt_initptd(P(a[0]), P(a[1])); break;
    case 0x502bbeu: crt_lock((int32_t)a[0]); break;
    case 0x502accu: crt_unlock((int32_t)a[0]); break;
    case 0x502afbu: R(crt_mtinitlocknum((int32_t)a[0])); break;
    case 0x503784u: R(crt_init_critsec(P(a[0]), a[1])); break;
    case 0x4fe8a4u: R(crt_encode_pointer(a[0])); break;
    case 0x4fe91fu: R(crt_decode_pointer(a[0])); break;
    case 0x4fe916u: R(crt_encoded_null()); break;
    case 0x4fbee8u: crt_invalid_parameter(); break;
    case 0x4f6f4du: crt__exit((int32_t)a[0]);
    case 0x4fa514u: R(crt_atexit(a[0])); break;
    case 0x4fa4d8u: R(crt_onexit(a[0])); break;
    case 0x4fa4a7u: R(crt_initonexit()); break;
    case 0x4f6cbbu: crt_lockexit(); break;
    case 0x4f6cc4u: crt_unlockexit(); break;
    case 0x4fb12bu: crt_srand(a[0]); break;
    case 0x4fb13du: R(crt_rand()); break;
    case 0x4f90aeu: R(crt_set_se_translator(a[0])); break;
    case 0x4febc2u: crt_freefls(P(a[0])); break;
    case 0x4fe9bau: R(crt_set_flsgetvalue()); break;
    case 0x4fe99au: R(crt_fls_getvalue(a[0])); break;
    case 0x4fe9eeu: R(crt_fls_setvalue(a[0], P(a[1]))); break;
    case 0x4fe9b4u: R(crt_get_flsindex()); break;
    case 0x4d31e0u: crt_zero_reset(P(MC_ECX)); break;
    case 0x4e8cd0u: R(crt_zero_init(P(MC_ECX))); break;
    case 0x4f8054u: R(crt_control87(a[0], a[1])); break;
    case 0x5042ddu: R(crt_controlfp_s(P(a[0]), a[1], a[2])); break;
    case 0x50b3c1u: R(crt_sse2_mathfcns_init()); break;
    case 0x501a24u: R(crt_init_sse2_available()); break;
    case 0x5116a3u: R(crt_init_cxx_uef()); break;
    /* mem / str */
    case 0x4f6600u: R(crt_memcpy(P(a[0]), P(a[1]), a[2])); break;
    case 0x4f6a50u: R(crt_memset(P(a[0]), (int32_t)a[1], a[2])); break;
    case 0x5096bdu: R(crt_memcmp(P(a[0]), P(a[1]), a[2])); break;
    case 0x4fdfc0u: R(crt_strlen(P(a[0]))); break;
    case 0x4fe4c0u: R(crt_strcmp(P(a[0]), P(a[1]))); break;
    case 0x4fb9b0u: R(crt_strchr(P(a[0]), (int32_t)a[1])); break;
    case 0x4fa970u: R(crt_strrchr(P(a[0]), (int32_t)a[1])); break;
    case 0x507860u: R(crt_strcspn(P(a[0]), P(a[1]))); break;
    case 0x504275u: R(crt_strcpy_s(P(a[0]), a[1], P(a[2]))); break;
    case 0x5077ddu: R(crt_strcat_s(P(a[0]), a[1], P(a[2]))); break;
    case 0x5078a6u: R(crt_strncpy_s(P(a[0]), a[1], P(a[2]), a[3])); break;
    case 0x4f720du: R(crt_memcpy_s(P(a[0]), a[1], P(a[2]), a[3])); break;
    case 0x4fb1edu: crt_vec_ctor(P(a[0]), a[1], (int32_t)a[2], (crt_member_fn)P(a[3]), (crt_member_fn)P(a[4])); break;
    case 0x4fb2c2u: crt_vec_dtor(P(a[0]), a[1], (int32_t)a[2], (crt_member_fn)P(a[3])); break;
    /* threads */
    case 0x4fd38bu: R(crt_beginthreadex(P(a[0]), a[1], a[2], P(a[3]), a[4], P(a[5]))); break;
    case 0x4fd308u: R(crt_threadstartex(P(a[0]))); break;
    case 0x4fd28au: crt_endthreadex(a[0]);
    /* locale / mbcs / ctype */
    case 0x4fa27du:   /* retail's frames below its entry ESP hold the qualified-locale names (crt_locale.c) */
        g_crt_setlocale_esp = MC_ESP >= RETAIL_STACK_LO ? MC_ESP : 0;
        R(crt_setlocale((int32_t)a[0], P(a[1])));
        g_crt_setlocale_esp = 0;
        break;
    case 0x4f6fcfu: R(crt_locale_update(P(MC_ECX), P(a[0]))); break;
    case 0x4f7123u: R(crt_mbschr(P(a[0]), a[1])); break;
    case 0x4f71f6u: R(crt_mbsrchr(P(a[0]), a[1])); break;
    case 0x4f7067u: R(crt_mbschr_l(P(a[0]), a[1], P(a[2]))); break;
    case 0x4f713au: R(crt_mbsrchr_l(P(a[0]), a[1], P(a[2]))); break;
    case 0x52000du: R(crt_ismbblead(a[0])); break;
    case 0x4fc25eu: R(crt_mbstok(P(a[0]), P(a[1]))); break;
    case 0x503ee7u: R(crt_initmbctable()); break;
    case 0x503d4du: R(crt_setmbcp((int32_t)a[0])); break;
    case 0x4f8dedu: R(crt_stricmp_x(P(a[0]), P(a[1]))); break;
    case 0x4f8d18u: R(crt_stricmp_l(P(a[0]), P(a[1]), P(a[2]))); break;
    case 0x4f8cdfu: R(crt_ascii_stricmp(P(a[0]), P(a[1]))); break;
    case 0x4fcc6du: R(crt_strtol(P(a[0]), P(a[1]), (int32_t)a[2])); break;
    case 0x4fca3eu: R(crt_strtoxl(P(a[0]), P(a[1]), P(a[2]), (int32_t)a[3], (int32_t)a[4])); break;
    case 0x4f6babu: R(crt_atol(P(a[0]))); break;
    /* atof (crt_ctype.c) + its core (crt_fltin.c) */
    case 0x4fbc08u: f->r_st0 = crt_atof(P(a[0])); break;                 /* st0 (fret row) */
    case 0x4fbb5du: f->r_st0 = crt_atof_l(P(a[0]), P(a[1])); break;
    case 0x50f425u: R(crt_fltin2(P(a[0]), P(a[1]), (int32_t)a[2], (int32_t)a[3], (int32_t)a[4], P(a[5]))); break;
    case 0x50fbbfu: R(crt_strgtold12_l(P(a[0]), P(a[1]), P(a[2]), (int32_t)a[3], (int32_t)a[4], (int32_t)a[5], (int32_t)a[6],
                                       P(a[7]))); break;
    case 0x51fc33u: crt_mtold12(P(a[0]), a[1], P(a[2])); R(a[2]); break;   /* retail returns ld12 */
    case 0x51f078u: R(crt_ld12tod(P(a[0]), P(a[1]))); break;
    case 0x4fd08du: R(crt_tolower_l((int32_t)a[0], P(a[1]))); break;
    case 0x50f4ccu: R(crt_isctype_l((int32_t)a[0], (int32_t)a[1], P(a[2]))); break;
    case 0x5124c0u: R(crt_isleadbyte_l((int32_t)a[0], P(a[1]))); break;
    case 0x51897fu: R(crt_isdigit((int32_t)a[0])); break;
    case 0x507dc6u: R(crt_language_enum_proc(P(a[0]))); break;
    case 0x507ae8u: R(crt_country_enum_proc(P(a[0]))); break;
    case 0x507bf4u: R(crt_langcountry_enum_proc(P(a[0]))); break;
    /* stdio / lowio / printf */
    case 0x4f8ff6u: R(crt_fopen(P(a[0]), P(a[1]))); break;
    case 0x4f8f32u: R(crt_fsopen(P(a[0]), P(a[1]), (int32_t)a[2])); break;
    case 0x4f8eb6u: R(crt_fclose(P(a[0]))); break;
    case 0x4f8e3fu: R(crt_fclose_nolock(P(a[0]))); break;
    case 0x4fd783u: R(crt_fread(P(a[0]), a[1], a[2], P(a[3]))); break;
    case 0x4fd6edu: R(crt_fread_s(P(a[0]), a[1], a[2], a[3], P(a[4]))); break;
    case 0x4fd4c6u: R(crt_fread_nolock_s(P(a[0]), a[1], a[2], a[3], P(a[4]))); break;
    case 0x4fd82au: R(crt_fseek(P(a[0]), (int32_t)a[1], (int32_t)a[2])); break;
    case 0x4fd7a0u: R(crt_fseek_nolock(P(a[0]), (int32_t)a[1], (int32_t)a[2])); break;
    case 0x4fda4cu: R(crt_ftell(P(a[0]))); break;
    case 0x4fd8afu: R(crt_ftell_nolock(P(a[0]))); break;
    case 0x5049c2u: R(crt_fileno(P(a[0]))); break;
    case 0x4f6444u: R(crt_sprintf_args(P(a[0]), P(a[1]), (const uint32_t *)P(MC_ESP + 12u))); break;
    case 0x51e3b4u: R(crt_itoa_s((int32_t)a[0], P(a[1]), a[2], (int32_t)a[3])); break;
    case 0x4f8b30u: R(crt_initstdio()); break;
    case 0x504720u: R(crt_ioinit()); break;
    case 0x4f6966u: crt_cfltcvt_init(); break;
    case 0x4f8c01u: crt_lock_file(P(a[0])); break;
    case 0x4f8c74u: crt_unlock_file(P(a[0])); break;
    case 0x4f8c42u: crt_lock_file2((int32_t)a[0], P(a[1])); break;
    case 0x5127abu: R(crt_filbuf(P(a[0]))); break;
    case 0x512e98u: R(crt_read((int32_t)a[0], P(a[1]), a[2])); break;
    case 0x5128d6u: R(crt_read_nolock((int32_t)a[0], P(a[1]), a[2])); break;
    case 0x51300au: R(crt_lseek((int32_t)a[0], (int32_t)a[1], a[2])); break;
    case 0x512f95u: R(crt_lseek_nolock((int32_t)a[0], (int32_t)a[1], a[2])); break;
    case 0x505059u: R(crt_close((int32_t)a[0])); break;
    case 0x504fbdu: R(crt_close_nolock((int32_t)a[0])); break;
    case 0x504dd7u: R(crt_flush(P(a[0]))); break;
    case 0x505126u: crt_freebuf(P(a[0])); break;
    case 0x505420u: R(crt_getstream()); break;
    case 0x505157u: R(crt_openfile(P(a[0]), P(a[1]), (int32_t)a[2], P(a[3]))); break;
    case 0x519accu: crt_getbuf(P(a[0])); break;
    case 0x51c8b6u: R(crt_get_osfhandle((int32_t)a[0])); break;
    case 0x51c92du: R(crt_lock_fhandle((int32_t)a[0])); break;
    case 0x51c9cdu: crt_unlock_fhandle((int32_t)a[0]); break;
    case 0x51c9f4u: R(crt_alloc_osfhnd()); break;
    case 0x51c7afu: R(crt_set_osfhnd((int32_t)a[0], (intptr_t)a[1])); break;
    case 0x51c830u: R(crt_free_osfhnd((int32_t)a[0])); break;
    case 0x51d577u: R(crt_sopen_s(P(a[0]), P(a[1]), (int32_t)a[2], (int32_t)a[3], (int32_t)a[4])); break;
    case 0x521280u: R(crt_get_fmode(P(a[0]))); break;
    /* the exit's stdio */
    case 0x502c17u: crt_rtc_terminate(); break;
    case 0x521850u: crt_termconout(); break;
    case 0x4f8be1u: crt_endstdio(); break;
    case 0x504fb4u: R(crt_flushall()); break;
    case 0x504e87u: R(crt_flsall((int32_t)a[0])); break;
    case 0x504e3fu: R(crt_fflush_nolock(P(a[0]))); break;
    case 0x504d38u: R(crt_fcloseall()); break;
    case 0x51c6ceu: R(crt_commit((int32_t)a[0])); break;
    case 0x4f8cb0u: crt_unlock_file2((int32_t)a[0], P(a[1])); break;
    case 0x4fb86cu: R(crt_itoa((int32_t)a[0], P(a[1]), (int32_t)a[2])); break;
    /* printf's floats */
    case 0x5024beu: R(crt_cfltcvt_l(P(a[0]), P(a[1]), a[2], (int32_t)a[3], (int32_t)a[4], (int32_t)a[5], P(a[6]))); break;
    case 0x502546u: R(crt_cfltcvt(P(a[0]), P(a[1]), a[2], (int32_t)a[3], (int32_t)a[4], (int32_t)a[5])); break;
    case 0x501d52u: R(crt_cftoe_l(P(a[0]), P(a[1]), a[2], (int32_t)a[3], (int32_t)a[4], P(a[5]))); break;
    case 0x501e22u: R(crt_cftoe(P(a[0]), P(a[1]), a[2], (int32_t)a[3], (int32_t)a[4])); break;
    case 0x501e42u: R(crt_cftoa_l(P(a[0]), P(a[1]), a[2], (int32_t)a[3], (int32_t)a[4], P(a[5]))); break;
    case 0x5021b5u: R(crt_cftoa(P(a[0]), P(a[1]), a[2], (int32_t)a[3], (int32_t)a[4])); break;
    case 0x5022ccu: R(crt_cftof_l(P(a[0]), P(a[1]), a[2], (int32_t)a[3], P(a[4]))); break;
    case 0x502387u: R(crt_cftof(P(a[0]), P(a[1]), a[2], (int32_t)a[3])); break;
    case 0x5023a4u: R(crt_cftog_l(P(a[0]), P(a[1]), a[2], (int32_t)a[3], (int32_t)a[4], P(a[5]))); break;
    case 0x50249eu: R(crt_cftog(P(a[0]), P(a[1]), a[2], (int32_t)a[3], (int32_t)a[4])); break;
    case 0x501aa4u: crt_cropzeros_l(P(a[0]), P(a[1])); break;
    case 0x501bd0u: crt_cropzeros(P(a[0])); break;
    case 0x501a31u: crt_forcdecpt_l(P(a[0]), P(a[1])); break;
    case 0x501bbdu: crt_forcdecpt(P(a[0])); break;
    case 0x501b26u: R(crt_positive(P(a[0]))); break;
    case 0x51c121u: R(crt_fptostr(P(a[0]), a[1], (int32_t)a[2], P(a[3]))); break;
    case 0x51c298u: R(crt_fltout2(a[0], a[1], P(a[2]), P(a[3]), a[4])); break;
    case 0x51c1e0u: crt_dtold(P(a[0]), P(a[1])); R(a[0]); break;   /* retail returns pld */
    case 0x520592u: R(crt_i10_output(a[0], a[1], (uint16_t)a[2], (int32_t)a[3], a[4], P(a[5]))); break;
    case 0x4fd1a2u: R(crt_tolower((int32_t)a[0])); break;
    /* the entry: never returns (exit → ExitProcess) */
    case 0x4fc75bu:
#ifdef DE_GAME_YSF
        g_mc_entry = MC_ESP;
#else
        gc_push(GC_CRTENTRY, MC_ESP);
#endif
        crt_entry();
    default: rh_fatal("rep_msvccrt: no row %08x", MC_KEY);
    }
#ifdef DE_GAME_YSF
    __asm__ volatile("fnstcw %0" : "=m"(*(uint16_t *)f->in.fpu));   /* the glue gives the caller its x87 state back: with the control word as it is now */
#undef r_st0
#endif
}
#undef P
#undef R
#ifndef DE_GAME_YSF
static void msvccrt_rows(void)   /* rh_hooks_install */
{
    for (int k = 0; k < MC_N; k++)
        H[H_MC_FIRST + k] = (hook_t){ MC_ROWS[k].name, MC_ROWS[k].va, MC_ROWS[k].pops, NULL, NULL, rep_msvccrt, .entry = 1,
                                      .fret = MC_ROWS[k].fret };
}
#endif
