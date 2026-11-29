# The MSVC 2008 C runtime (VC9 /MT libcmt) — retail's, ported (`src/crt_*.c`; docs/plans/standalone.md step 3)

Ported 2026-11-28/29 (drafted, then integrated: `tools/rhost/rh_msvccrt.inc` binds + rows, `rh_msvccrt_rows.h`). Model:
OpenSummoners `src/msvc_crt.{c,h}`. Every OS effect through one `*_calls` field per retail call site (rhost binds the fields
to retail's IAT slots), CRT state at retail's VAs behind `*_refs`, calls into game code through the retail VA / a gate.

## Files
| file | what |
|---|---|
| `crt_core.h` | shared core: _tiddata offsets (0x214 B), lock numbers, `crt_core_refs g_crt` (~95 globals), `crt_core_calls g_crt_calls` (~110 fields), every core prototype |
| `crt_core.c` | errno family, FLS / TLS / _tiddata, encode / decode, locks, the invalid-parameter / watson / _NMSG_WRITE / _amsg_exit paths, doexit / exit / _cexit, atexit / _onexit, rand / srand, _set_new_handler / _set_new_mode / _set_se_translator, __init_pointers |
| `crt_heap.c` | _heap_init, malloc / free / calloc / realloc / _msize, the `*_crt` variants, _callnewh, operator new / new[] / delete / delete[], _aligned_*, _freea |
| `crt_mem.c` | memcpy (memmove semantics) / memset / memcmp / strlen / strcmp / strchr / strrchr / strcspn / strcpy_s / strcat_s / strncpy_s / memcpy_s, the eh vector ctor / dtor iterators |
| `crt_start.c` | entry 0x4fc75b, __tmainCRTStartup, __security_init_cookie, _cinit / _initterm(_e) (VA → port dispatch), _RTC_*, _setargv / parse_cmdline / _setenvp / __crtGetEnvironmentStringsA / _wincmdln, PE checks, _control87 / _controlfp_s / _hw_cw / __hw_cw_sse2 / __set_fpsr_sse2 / _fpmath / SSE2 probes |
| `crt_thread.c` | _beginthreadex, _threadstartex, _callthreadstartex, _endthreadex |
| `crt_locale.{c,h}`, `crt_mbcs.c`, `crt_ctype.c` | (locale sub-draft) the setlocale chain, the lc_* builders, getqloc, _setmbcp / __initmbctable, _mbschr / _mbsrchr / _ismbblead, the GetStringType / LCMapString / GetLocaleInfo wrappers, _isctype_l / _tolower_l / _stricmp*, strtoxl / strtol / atol |
| `crt_stdio.{c,h}`, `crt_lowio.c` | (stdio sub-draft) _iob / __piob, fopen / _fsopen / _openfile / _getstream, fread / _filbuf / _read (text mode, CRLF, ^Z, UTF-8 / UTF-16LE), fseek / ftell / _lseek, fclose / _close / _freebuf / _flush, the osfhnd table, _ioinit, _sopen_s chain, sprintf / _output_l, _itoa_s; the exit's _endstdio / _flushall / _flsall / _fflush_nolock / _fcloseall / _commit / __termconout |
| `crt_fltcvt.c` | printf's floats: the _cfltcvt_tab entries, _cftoe / _cftof / _cftog / _cftoa (+ `_l`, the `2_l` layouts), _fltout2 / _fptostr / __dtold, $I10_OUTPUT (with __multtenpow12 / __ld12mul inlined), _cropzeros / _forcdecpt, _positive, tolower |
| `crt_fltin.c`, `crt_ld12.h` (+ `crt_ctype.c` atof / _atof_l) | atof: _fltin2, __strgtold12_l (__multtenpow12 / __ld12mul inlined: `crt_ld12.h`, shared with $I10_OUTPUT), __mtold12, _ld12tod (_ld12cvt on the double format, inlined) |
| `tools/rhost/rh_msvccrt.inc`, `rh_msvccrt_rows.h` | the binds (`sa` = --standalone), the gates (WinMain, the initializer tables), the 136 rows |

## Coverage of the worklist's lib=1 rows (202 functions, 44,650 B)
- **Drafted: 196 functions, 44,176 B.** Each one is cited as `FUN_00xxxxxx` in a leading comment.
- **Left: 6 functions, 474 B, none needs a port:**
  - `__ftol2_sse` 0x4f6ad0: already in `src/crt.h` as `crt_ftol`.
  - `__alloca_probe` / `_16` (0x4f6b80, 0x4fba70), `__aulldvrm` 0x4fbca0, `__SEH_prolog4` / `epilog4` (0x502d90, 0x502dd5): compiler helpers. The port's code is gcc's and uses gcc's own helpers (`___chkstk_ms`, libgcc `__udivmoddi4`, no SEH frames).
- **Also drafted, not on the list** (unreached by the corpus, needed for completeness), about 50 functions:
  - Exit chain: doexit / exit / _exit / _cexit / _c_exit, __crtExitProcess / __crtCorExitProcess.
  - Error paths: _invalid_parameter 0x4fbee8, _invoke_watson 0x4fbd81, _NMSG_WRITE 0x4fe680, _FF_MSGBANNER 0x4fe851, _set_error_mode 0x51874a, fast_error_exit 0x4fc56d.
  - Thread data: _freeptd 0x4fecf1, _mtterm 0x4fea0b, _mtdeletelocks 0x502a75, __crtTlsAlloc 0x4fe991, __crt_waiting_on_module_handle 0x4f6c1f.
  - Heap: _aligned_malloc / _aligned_offset_malloc (0x4fad47 / 0x4fac2a, lib=0 rows), _set_new_mode 0x4fccfe.
  - Startup: __security_init_cookie 0x511b89, _RTC_Initialize / _Terminate (0x502bf1 / 0x502c17), the xi entries 0x501a24 / 0x5116a3, the hook setters 0x4fcd43 / 0x503775 / 0x4fbd72 / 0x4ff077 / 0x50365e.
  - Floating point: __set_fpsr_sse2 0x504409, __hw_cw_sse2 0x4f7853.
  - Threads: _endthreadex 0x4fd28a.
  - 20 locale helpers and 5 stdio helpers (listed in the sub-sections below).
- Not ported: `__security_check_cookie` 0x4f6435 (lib=0). It is a compiler helper; gcc code has no /GS checks.

## Integration (2026-11-29): what the hybrid's state diff found
- `__onexitbegin` / `__onexitend` are **0x5e896c / 0x5e8968** (`_initonexit` encodes into 0x5e896c first and copies it; `_onexit`
  appends at the decoded 0x5e8968). Swapped, the atexit table's two pointers were the only differing dwords.
- **Stack addresses in the heap.** `__get_qualified_locale` stores pointers into `_expandlocale`'s LC_STRINGS (ebp − 0x94 =
  its entry ESP − 0x98) in the ptd's `_setloc_struct` (pchLanguage / pchCountry, ptd + 0x9c / + 0xa0): dangling after the call,
  but hashed. The port keeps that buffer at retail's address — setlocale's row passes its entry ESP (`g_crt_setlocale_esp`),
  the chain: nolock E − 0x40 (`__SEH_prolog4(0x14)`), its `_expandlocale` − 0xc4, `_setlocale_set_cat` − 0xb0 → its
  `_expandlocale` − 0x1ec. strtok's ptd + 0x18 (a stack buffer of WinMain's tree) likewise follows retail's ESP.
- **`__SEH_prolog4(S)`**: body ESP = entry − 0x24 − S (`tools/ida/spdelta.py` models it since 2026-11-29; before, its depths
  inside such functions lacked S + 0x1c). `__tmainCRTStartup` (S 0x58): body E − 0x7c — WinMain's gate puts its 4 arguments below
  that; `_cinit` at E − 0x84, `_initterm` E − 0x90 (`call eax` at E − 0x98), `_initterm_e` E − 0x94 (`call ecx` at E − 0x9c).

## The heap
Retail's heap is the **system heap**, not the small-block heap:
- `_heap_init` 0x50e45f (48 B) is `HeapCreate(mt == 0, 0x1000, 0)` → `_crtheap` 0x5e759c, then `__active_heap` 0x5e780c = 1 unconditionally. VC9's `__heap_select` / `_GetLinkerVersion` / V6 checks are not in the exe, and nothing else writes 0x5e780c (data_xrefs).
- So, all through retail's IAT slots:
  - malloc: `HeapAlloc(_crtheap, 0, n ? n : 1)`
  - calloc: `HeapAlloc(_crtheap, HEAP_ZERO_MEMORY, total or 1)`, unrounded
  - realloc: `HeapReAlloc(_crtheap, 0, p, n)`
  - free: `HeapFree`
  - _msize: `HeapSize`
- rhost's heap arena already makes these deterministic. The V6 `__sbh_*` branches (`__active_heap == 3`) are dead code and not ported.
- Unlike OpenSummoners (its `PORT-DEBT(crt-heap)`), the port's startup makes **every pre-WinMain allocation retail makes, in retail's order**, so block addresses can match pure retail:
  - _mtinit's ptd `calloc_crt(1, 0x214)`;
  - the on-demand lock blocks (`malloc_crt(0x18)`, _mtinitlocknum);
  - _ioinit's ioinfo arrays;
  - the environment copy, argv (one block), the _environ strings;
  - __initstdio's __piob + stream locks;
  - the onexit table `calloc_crt(32, 4)`;
  - the setlocale("jpn") blocks.
- To verify: `replace:` rows for malloc / free / new / delete under rhost. The state hash covers the heap.
- Error details kept:
  - free's failure sets errno only, not doserrno.
  - realloc failure: errno from GetLastError, at two sites (0x51c640 without _newmode, 0x51c5b3 when the new handler declines).
  - malloc's out-of-memory stores ENOMEM twice.
  - operator new loops on `_callnewh`, then std::bad_alloc: built once at 0x5e6d38, its destructor atexit'd, copied, thrown. The EH runtime is unported; three call fields lead to it.

## The start-up (retail order, reproduced)
1. **Entry 0x4fc75b:** `__security_init_cookie` 0x511b89. FILETIME ^ pid ^ tid ^ GetTickCount ^ QPC → 0x56c064, complement → 0x56c068. The default value 0xBB40E64E is bumped; a zero high half is filled from the low one.
2. **`__tmainCRTStartup` 0x4fc5dd:** GetStartupInfoA, then the managed-app check (PE32 with a COM directory: no, for this exe).
3. `_heap_init(1)`; failure is R6028.
4. **`_mtinit`:**
   - GetModuleHandleW(L"KERNEL32.DLL") + the four Fls* addresses, or the Tls* fallbacks.
   - TlsAlloc; the TLS slot holds FlsGetValue.
   - `__init_pointers`: every hook = the encoded NULL; the terminate hook; `_exit` encoded into 0x56c080.
   - The four Fls pointers encoded.
   - `_mtinitlocks`: the 16 preallocated CSs from 0x5e73d0, spin 4000.
   - `FlsAlloc(_freefls)`; the main thread's ptd (`_initptd`: _XcptActTab, holdrand 1, cached Encode / DecodePointer, ownlocale 1, 'C' caches, __initialmbcinfo + 1, __ptlocinfo + ref); tid, handle −1.
   - Failure is R6016.
5. `_RTC_Initialize`: empty table.
6. `_ioinit`; failure is R6027.
7. `_acmdln` = GetCommandLineA; `_aenvptr` = __crtGetEnvironmentStringsA (the W block converted to CP_ACP).
8. **`_setargv`:**
   - __initmbctable if needed: `_setmbcp(_MB_CP_ANSI)`.
   - `_pgmname` = GetModuleFileNameA → `_pgmptr` (game reads 0x5e6d20).
   - parse_cmdline twice → one block → `__argc` / `__argv` (game reads 0x5e6d04 / 08). Failure is R6008.
9. `_setenvp` → `_environ` (drive entries skipped), `_aenvptr` freed. Failure is R6009.
10. **`_cinit(1)`:**
    - `_FPinit` = __fpmath: `__cfltcvt_init`, `_adjust_fdiv` = IsProcessorFeaturePresent(0), `_setdefaultprecision` = `_controlfp_s(0, _PC_53, _MCW_PC)` (CW stays 0x27F), fnclex.
    - The cfltcvt table encoded.
    - **__xi** (`_initterm_e`, in order): __initstdio 0x4f8b30, __initonexit 0x4fa4a7, `__sse2_available` 0x501a24, __initmbctable 0x503ee7, __sse2_mathfcns_init 0x50b3c1, `SetUnhandledExceptionFilter(__CxxUnhandledExceptionFilter)` 0x5116a3.
    - `atexit(_RTC_Terminate)`.
    - **__xc** (`_initterm`, 0x52b47c..0x52b5e4, 90 slots): the game's static constructors (src/gminit.c), each through its VA.
    - `__dyn_tls_init_callback` 0x5e8974: NULL.
11. `_wincmdln`, then **WinMain(0x400000, NULL, cmdline, wShowWindow or SW_SHOWDEFAULT)**. WinMain then calls `setlocale(LC_ALL, "jpn")` (0x40ac10).
12. `exit(ret)` → doexit: the onexit table last first (the game's teardowns, `_RTC_Terminate` 0x502c17), the __xp pre-terminators (0x52b60c __termconout 0x521850, 0x52b610 _endstdio 0x4f8be1: neither is an IDA function; both called by VA, their rows land on the ports), __xt (empty), ExitProcess.
    - `_endstdio`: `_flushall` 0x504fb4 (= `_flsall(1)`: every in-use stream through `_fflush_nolock` 0x504e3f under `_lock_file2` / `__unlock_file2`), `_fcloseall` 0x504d38 only when `_exitflag` (a returning `_cexit`), then `free(__piob)`. `__termconout` closes the two console handles 0x56d834 / 0x56d830 unless −1 / −2.
- `_initterm` dispatch: table entries are retail VAs. A CRT entry this draft ports runs as the port, because the standalone has no thunks for CRT-internal VAs. Every other entry runs through its VA.

## What the Vorbis DLLs call back into
- `ov_open_callbacks` gets the game thunks 0x4ee070 / 0x4ee080 / 0x4ee0a0 / 0x4ee0b0 (src/gaudio.h). They jump to **fread 0x4fd783, fseek 0x4fd82a (low offset dword), fclose 0x4f8eb6, ftell 0x4fda4c**. These are the worklist's `dll` callers.
- The streams are opened by fopen 0x4f8ff6 (`"rb"`, from 0x4ee7af). Binary mode, the 4 KB `_getbuf` buffer, ftell's buffered-position math: all in `crt_stdio.c`.
- They run on the sound fiber too. Everything is under the stream lock (_lock_file → `_LAST_STREAM_LOCK` range or the FILE's own CS), as in retail.
- The DLLs' own malloc is their own CRT's, not ours.

## setlocale(LC_ALL, "jpn") (call at 0x40ac10)
- "jpn" is an abbreviated language name. `EnumSystemLocalesA(LanguageEnumProc 0x507dc6)` matches it with `__ascii_stricmp` (because `__locale_changed` is still 0).
- The code page comes from LOCALE_IDEFAULTANSICODEPAGE: **"Japanese_Japan.932"**, LCID 0x411. Results:
  - `__lc_codepage` 932, `__mb_cur_max` 2;
  - `_pctype` rebuilt for cp932, with lead bytes 0x81–0x9F / 0xE0–0xFC flagged `_LEADBYTE` (0x8000) only;
  - `__locale_changed` = 1.
- The heap allocations come in a fixed order: ctype ×5, lconv, the time strings, a 0x355 block for the combined name (freed again).
- **`setlocale` has no path to `_setmbcp`:** the mbc tables keep `__initmbctable`'s GetACP() code page. This confirms src/mbcs.h and engine-quirks #1.
- On a 1252 box `_mbschr` / `_mbsrchr` = strchr / strrchr. `_stricmp_l` → `_tolower_l` lowers only A..Z (= `__ascii_stricmp`, all 256 bytes tested). strtol / atol use the cp932 `_pctype`; lead bytes are not spaces.

## stdio notes
- Identified:
  - 504dd7 `_flush`, 504fbd `_close_nolock`, 505059 `_close`, 505126 `_freebuf`, 519acc `_getbuf`
  - 51c7af `_set_osfhnd`, 512f95 `_lseek_nolock`, 521280 `_get_fmode`
  - unflagged: 51911f `_lseeki64_nolock`, 4f8cb0 `_unlock_file2`, 4f87c9 `_get_printf_count_output`
- The game's sprintf conversions: `%s %d %u %c %X %x %%` with widths / zero pads. Floats appear only in `"%0.8f"` (0x4cb410: the shutdown's ini write of GammaValue, reached by quit-title / quit-menu) and a debug `"MoveRatio:%f"`.

## printf's floats (crt_fltcvt.c, 2026-11-29)
- `_output_l` calls the converters through the decoded `_cfltcvt_tab` (0x56c6b8) as retail does: [6] `_cfltcvt_l` 0x5024be, [8] `_cropzeros_l` 0x501aa4 (%g without '#'), [9] `_forcdecpt_l` 0x501a31 ('#', precision 0). Every table entry has a row except `_fassign` / `_fassign_l` (0x501b84 / 0x501b42: scanf's side → `_atoflt` / `_atodbl`; PORT-DEBT(crt-fassign): unported, unreached).
- The chain: `_cftof_l` / `_cftoe_l` / `_cftog_l` → `_fltout2` (`__dtold` → `$I10_OUTPUT(ld, 17, 0)` → 17 significant digits, `strcpy_s` into a 22-byte buffer) → `_fptostr` (round half up at the requested digit) → `_cftof2_l` / `_cftoe2_l` (layout; usercall: EAX / ECX). So %f prints at most 17 significant digits, then '0's (`%.20f` of 0.1 = `0.10000000000000001000`).
- `$I10_OUTPUT` 0x520592 (2343 B, no IDA name): integer only (no x87). The decimal exponent estimate `((expn >> 8) + (manhi >> 24) · 2) · 77 + expn · 0x4d10 − 0x134312f4) >> 16` (sar, then 16 bits), the value scaled by 10^−estimate through `_pow10pos` 0x56d508 / `_pow10neg` 0x56d668 (rows of 7 _LDBL12 per octal digit, base − 96 + 84·k + 12·digit; an entry with extension word ≥ 0x8000 used with its low dword − 1) with `__ld12mul` inlined (5×5 16-bit partial products, round half even on the extension word), once more by 0.1 (an immediate _LDBL12 `cc…cc fb 3f`) when ≥ 1; then ×10 per digit on the 96-bit fraction, the last digit rounds half up. INF / NaN → `"1#INF"` / `"1#IND"` (negative, mantissa c000…0) / `"1#QNAN"` / `"1#SNAN"` (.rdata 0x547430 / 38 / 28 / 40), exp 1, return 0.
- `_cftoe2_l`: `"e+000"` (.rdata 0x53c8bc) with digits added in; `_outputformat` 0x5e7740 bit 0 drops the exponent's leading zero (never set by the game).
- Verified (2026-11-29) by a differential run under wine: retail's code mapped at its VA in a test process, called side by side with the port — 1M random 80-bit `$I10_OUTPUT` inputs (all exponent ranges, ndigits 0..25, F flag) and 960k %e %E %f %g %G %a %A conversions (random / denormal / INF / NaN / decimal-ish doubles, precision 0..119, '#', '.' and ',' locales): 0 differences (mutations of the port are caught).
- **PORT-DEBT(crt-stdio-write):** `_flsbuf` 0x500462, `_write` 0x5199f0, `_chsize_nolock` 0x520eb9, `_mbsnbcmp` / `_mbsnbicmp` (ccs= only) and `wctomb_s` are call fields to their VAs. None is reached by the corpus (the exit's `_flushall` finds no write stream with pending bytes).
- `__lookuptable` (.rdata 0x53c860) and `_lookuptrailbytes` (.data 0x56d310) have no plain-build default (no Microsoft table bytes in source). rhost binds them.

## atof (crt_fltin.c, 2026-11-29: the product's boot crash)
- Callers: the ini's float getter 0x4c8f80 (GammaValue, DeadZone, RunWalkThreshold, MouseSensitivity — `ys6_win.ini` as
  retail / config_dx9.exe write it), the effect table's distances 0x443630 (`gtables.c`), the markup's 16.16 tokens 0x4c37a0
  (`strutil.c`). Until 2026-11-29 the ini's call was a gate to the unported 0x4fbc08 and the other two used mingw's atof:
  every scenario booted from the template ini (no float key), so the gate never saw it, and the product (the real ini) stopped
  at frame 0 ("reached retail code at 004fbc08"). Now all three call `crt_atof` (rows `crt_atof` / `crt_atof_l` fret).
- `atof` 0x4fbc08 → `_atof_l` 0x4fbb5d: _LocaleUpdate; NULL → EINVAL + the handler + 0.0; isspace skipped (the table when
  mb_cur_max ≤ 1, else `_isctype_l`: retail's "jpn" locale has mb_cur_max 2); `_fltin2` 0x50f425 (strlen passed, unused);
  its dval returned in st0 — the flags (overflow / underflow / none) ignored, no ERANGE.
- `_fltin2`: `__strgtold12_l` 0x50fbbf (mult12 0, scale 0, decpt 0, implicit E off) then `_ld12tod` 0x51f078; flags 0x200 no
  digits (dval +0, even after a '-'), 0x80 overflow, 0x100 underflow; nbytes = characters used.
- `__strgtold12_l`: " \t\n\r" skipped; a state machine (sign, leading zeros, digits, the locale's decimal point, D / d / E / e
  exponents with sign and leading zeros, capped at 5201); 25 significant digits kept (integer digits past them bump the
  exponent, fraction digits are dropped); with 25 kept **the 24th digit is bumped when it is ≥ 5** and the 25th dropped
  (quirk #85); trailing zeros dropped; `__mtold12` 0x51fc33 (×10 + digit on 96 bits, normalized; exponent 0x404e − shifts);
  exponent > 5200 → INF, < −5200 → 0; else × 10^e by the same tables / `__ld12mul` as `$I10_OUTPUT` (extension word cleared
  first: mult12 0). *end = the start when nothing parsed, the D / E when its exponent is invalid.
- `_ld12tod` = `_ld12cvt` inlined with the double's FpFormatDescriptor (.data 0x56d4d4: max 1024, min −1023, precision 53,
  exponent width 11, width 64, bias 1023): mantissa + extension word rounded to 53 bits — **an exact tie rounds DOWN**
  (`_RoundMan` adds only when a bit below the round bit is set; quirk #85); zero exponent → 0 (a nonzero mantissa flushed:
  underflow); below min − precision → 0; ≤ min → a denormal (the unrounded mantissa shifted by min − the exponent before the
  carry, rounded again); ≥ max → INF. Integer arithmetic only: the result does not depend on the x87 control word (the
  callers' `fstp dword` does: the ini's float and the tables' distances are rounded to single by the FPU, as retail's).
- Verified (2026-11-29, `tools/crtdiff/run_atof_diff.sh`): retail's image mapped at 0x400000 in a test process on the
  Windows box (wine maps a file view over 0x3c0000..0x443000 before main), its functions called beside the ports: 2M strings
  (whitespace, signs, junk, long digit runs, invalid / huge exponents, '.' and ',' locales, mb_cur_max 1 and 2, the exact
  decimal midpoints between adjacent doubles — normal and denormal — and printed doubles of every exponent), 4M random
  _LDBL12 values (denormal / zero / overflow edges, ties) through `_ld12tod`, 1M digit strings through `__mtold12`: **0
  differences** in all five functions; mutations (ties rounded up, the 25th digit tested, the denormal shift after the carry)
  are caught. 3.9 % of the strings give a different double than glibc's strtod. Host test: `tests/test_crtfltin.c`.

## PORT-DEBT (the derived rows: docs/port-debt.md)
- `crt-seh`: retail's `__try` / `__except` / `__finally` frames are not reproduced. Affected:
  - __crtInitCritSecAndSpinCount's STATUS_NO_MEMORY catch;
  - _IsNonwritableInCurrentImage's fault → FALSE;
  - __set_fpsr_sse2's DAZ fault;
  - the eh vector iterators' unwind (__ArrayUnwind 0x4fb264);
  - __tmainCRTStartup's and _callthreadstartex's `_XcptFilter`.

  Only `_fsopen`'s `__finally` unlock matters, and it is reproduced. None of the others fires on a working run.
- `crt-watson-context`: `_invoke_watson`'s CONTEXT is zeros, not retail's registers. It only runs on the way to TerminateProcess.
- `crt-fdiv`: `_ms_p5_test_fdiv` (the no-IsProcessorFeaturePresent fallback) is taken as 0.
- `crt-plain-defaults` / `crt-locale-defaults`: the plain build has no retail image. The initializer tables, rterrs, _XcptActTab, the "C" locale tables and lc_time stay NULL / empty until rhost binds them. test_core gives the initial locinfo an lc_time.
- `crt-stdio-write`: see the stdio notes above. `crt-cfltcvt` retired 2026-11-29 (crt_fltcvt.c); `crt-fassign`: scanf's `_fassign(_l)` left (unreached).
- `crt-strnicmp`: `_strnicmp` 0x4fdf16 is rebuilt from the VC9 source; it is unreached, used only by LangCountryEnumProc.

## Doubts
1. **The x87 / SSE2 abstract-word tables are transcribed from the asm, not the pseudocode** (IDA mangled `_control87`). Open edge: `(mxcsr & 0x8040) == 0x8040` maps to `_DN_FLUSH` 0x1000000, matching the asm's third `sub 0x40` case. The common words are host-tested.
2. **Through retail's GetProcAddress'd EncodePointer**, the encoded values are per-process. rhost presumably makes them deterministic or ignores them, which matters because the onexit table and hook slots live in hashed .data.
3. **`_initptd` uses `GetModuleHandleW(L"KERNEL32.DLL")` through the IAT;** in the standalone that is the real kernel32.
4. **The gate depths** in `*_calls` comments come from spdelta. SEVERAL sites are marked: SetLastError in `_getptd_noexit`, `_mtterm`'s TlsFree, `_freeptd`'s TlsSetValue, `__crt_waiting_on_module_handle`'s Sleep. Calls through register-loaded IAT slots are one field per load.
5. **doexit's walk is retail's exactly**, including the restart when a callback re-registers (the table grew).
6. **`_NMSG_WRITE`'s message box** goes through `__crtMessageBoxA` 0x5185e1 (unported: it LoadLibrary's user32). A call field.
7. **operator new's bad_alloc path** reaches the unported EH runtime (0x4f87df, 0x407b40, 0x4f69fe). Fine until something fails an allocation.
8. **The __xc table (90 slots)** is called through VAs. Under the plain port build (no image) nothing runs; app.c must keep calling gminit's ctors itself.
