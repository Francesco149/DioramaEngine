/* rh_msvccrt_rows.h — the hook rows of the ported MSVC 2008 CRT (src/crt_*.c; rh_msvccrt.inc's rep_msvccrt dispatches by
 * VA). Included by rh_hooks.c before its row enum (MC_N rows at H_MC_FIRST) and parsed by rhost.py (crt_hooks(): the names
 * join REPLACE_HOOKS). Replace mode, entry hooks: every caller (retail call sites, gates, pointers: the OS's FLS / thread
 * callbacks, EnumSystemLocalesA, vorbisfile through the game's thunks) lands on the port.
 * Columns: name, VA, the bytes the function pops (stdcall / thiscall), batch (1 the heap, 2 the rest, 3 the entry), fret
 * (1: returns a double in st0; omitted = 0).
 * Not rows: the CRT's internal helpers whose every caller is ported (reached only from retail CRT code that no longer runs),
 * the usercall ones (_hw_cw EBX, parse_cmdline EDX/EDI, _write_char / _write_string ESI/EDI), compiler helpers. */
#pragma once
#include <stdint.h>

typedef struct { const char *name; uint32_t va; uint8_t pops, batch, fret; } mc_row;
static const mc_row MC_ROWS[] = {
    /* ---- 1: the heap (crt_heap.c) ---- */
    { "crt_heap_init", 0x50e45fu, 0, 1 },        { "crt_malloc", 0x4fb061u, 0, 1 },        { "crt_free", 0x4fb15fu, 0, 1 },
    { "crt_calloc_impl", 0x513151u, 0, 1 },      { "crt_calloc", 0x4fdf74u, 0, 1 },        { "crt_realloc", 0x51c438u, 0, 1 },
    { "crt_msize", 0x50b040u, 0, 1 },            { "crt_malloc_crt", 0x504c07u, 0, 1 },    { "crt_calloc_crt", 0x504c4cu, 0, 1 },
    { "crt_realloc_crt", 0x504c98u, 0, 1 },      { "crt_callnewh", 0x4fcd9eu, 0, 1 },      { "crt_new", 0x4f87fau, 0, 1 },
    { "crt_new_arr", 0x4f5c68u, 0, 1 },          { "crt_delete", 0x4f5f4du, 0, 1 },        { "crt_delete_arr", 0x4f5e66u, 0, 1 },
    { "crt_aligned_malloc", 0x4fad47u, 0, 1 },   { "crt_aligned_offset_malloc", 0x4fac2au, 0, 1 },
    { "crt_aligned_free", 0x4fad2du, 0, 1 },     { "crt_freea", 0x4fdad0u, 0, 1 },
    { "crt_set_new_handler", 0x4fcd52u, 0, 1 },  { "crt_set_new_mode", 0x4fccfeu, 0, 1 },
    /* ---- 2: the core (crt_core.c) ---- */
    { "crt_errno", 0x501280u, 0, 2 },            { "crt_doserrno", 0x501293u, 0, 2 },      { "crt_dosmaperr", 0x5012a6u, 0, 2 },
    { "crt_errno_from_oserr", 0x50123eu, 0, 2 }, { "crt_getptd", 0x4feba8u, 0, 2 },        { "crt_getptd_noexit", 0x4feb2fu, 0, 2 },
    { "crt_initptd", 0x4fea48u, 0, 2 },          { "crt_lock", 0x502bbeu, 0, 2 },          { "crt_unlock", 0x502accu, 0, 2 },
    { "crt_mtinitlocknum", 0x502afbu, 0, 2 },    { "crt_init_critsec", 0x503784u, 0, 2 },
    { "crt_encode_pointer", 0x4fe8a4u, 0, 2 },   { "crt_decode_pointer", 0x4fe91fu, 0, 2 }, { "crt_encoded_null", 0x4fe916u, 0, 2 },
    { "crt_invalid_parameter", 0x4fbee8u, 0, 2 },
    { "crt__exit", 0x4f6f4du, 0, 2 },            /* _amsg_exit's encoded target (.data 0x56c080: retail's VA in both modes) */
    { "crt_atexit", 0x4fa514u, 0, 2 },           { "crt_onexit", 0x4fa4d8u, 0, 2 },        { "crt_initonexit", 0x4fa4a7u, 0, 2 },
    { "crt_lockexit", 0x4f6cbbu, 0, 2 },         { "crt_unlockexit", 0x4f6cc4u, 0, 2 },
    { "crt_srand", 0x4fb12bu, 0, 2 },            { "crt_rand", 0x4fb13du, 0, 2 },          { "crt_set_se_translator", 0x4f90aeu, 0, 2 },
    { "crt_freefls", 0x4febc2u, 4, 2 },          { "crt_set_flsgetvalue", 0x4fe9bau, 0, 2 }, { "crt_fls_getvalue", 0x4fe99au, 4, 2 },
    { "crt_fls_setvalue", 0x4fe9eeu, 8, 2 },     { "crt_get_flsindex", 0x4fe9b4u, 0, 2 },
    { "crt_zero_reset", 0x4d31e0u, 0, 2 },       { "crt_zero_init", 0x4e8cd0u, 0, 2 },
    /* the floating point (crt_start.c) */
    { "crt_control87", 0x4f8054u, 0, 2 },        { "crt_controlfp_s", 0x5042ddu, 0, 2 },
    { "crt_sse2_mathfcns_init", 0x50b3c1u, 0, 2 }, { "crt_init_sse2_available", 0x501a24u, 0, 2 },
    { "crt_init_cxx_uef", 0x5116a3u, 0, 2 },
    /* mem / str (crt_mem.c) */
    { "crt_memcpy", 0x4f6600u, 0, 2 },           { "crt_memset", 0x4f6a50u, 0, 2 },        { "crt_memcmp", 0x5096bdu, 0, 2 },
    { "crt_strlen", 0x4fdfc0u, 0, 2 },           { "crt_strcmp", 0x4fe4c0u, 0, 2 },        { "crt_strchr", 0x4fb9b0u, 0, 2 },
    { "crt_strrchr", 0x4fa970u, 0, 2 },          { "crt_strcspn", 0x507860u, 0, 2 },       { "crt_strcpy_s", 0x504275u, 0, 2 },
    { "crt_strcat_s", 0x5077ddu, 0, 2 },         { "crt_strncpy_s", 0x5078a6u, 0, 2 },     { "crt_memcpy_s", 0x4f720du, 0, 2 },
    { "crt_vec_ctor", 0x4fb1edu, 0x14, 2 },      { "crt_vec_dtor", 0x4fb2c2u, 0x10, 2 },
    /* threads (crt_thread.c) */
    { "crt_beginthreadex", 0x4fd38bu, 0, 2 },    { "crt_threadstartex", 0x4fd308u, 4, 2 }, { "crt_endthreadex", 0x4fd28au, 0, 2 },
    /* locale / mbcs / ctype (crt_locale.c, crt_mbcs.c, crt_ctype.c) */
    { "crt_setlocale", 0x4fa27du, 0, 2 },        { "crt_locale_update", 0x4f6fcfu, 4, 2 },
    { "crt_mbschr", 0x4f7123u, 0, 2 },           { "crt_mbsrchr", 0x4f71f6u, 0, 2 },       { "crt_mbschr_l", 0x4f7067u, 0, 2 },
    { "crt_mbsrchr_l", 0x4f713au, 0, 2 },        { "crt_ismbblead", 0x52000du, 0, 2 },     { "crt_initmbctable", 0x503ee7u, 0, 2 },
    { "crt_mbstok", 0x4fc25eu, 0, 2 },
    { "crt_setmbcp", 0x503d4du, 0, 2 },          { "crt_stricmp", 0x4f8dedu, 0, 2 },       { "crt_stricmp_l", 0x4f8d18u, 0, 2 },
    { "crt_ascii_stricmp", 0x4f8cdfu, 0, 2 },    { "crt_strtol", 0x4fcc6du, 0, 2 },        { "crt_strtoxl", 0x4fca3eu, 0, 2 },
    { "crt_atol", 0x4f6babu, 0, 2 },             { "crt_tolower_l", 0x4fd08du, 0, 2 },     { "crt_isctype_l", 0x50f4ccu, 0, 2 },
    { "crt_isleadbyte_l", 0x5124c0u, 0, 2 },     { "crt_isdigit", 0x51897fu, 0, 2 },
    { "crt_language_enum_proc", 0x507dc6u, 4, 2 }, { "crt_country_enum_proc", 0x507ae8u, 4, 2 },
    { "crt_langcountry_enum_proc", 0x507bf4u, 4, 2 },
    /* stdio / lowio / printf (crt_stdio.c, crt_lowio.c) */
    { "crt_fopen", 0x4f8ff6u, 0, 2 },            { "crt_fsopen", 0x4f8f32u, 0, 2 },        { "crt_fclose", 0x4f8eb6u, 0, 2 },
    { "crt_fclose_nolock", 0x4f8e3fu, 0, 2 },    { "crt_fread", 0x4fd783u, 0, 2 },         { "crt_fread_s", 0x4fd6edu, 0, 2 },
    { "crt_fread_nolock_s", 0x4fd4c6u, 0, 2 },   { "crt_fseek", 0x4fd82au, 0, 2 },         { "crt_fseek_nolock", 0x4fd7a0u, 0, 2 },
    { "crt_ftell", 0x4fda4cu, 0, 2 },            { "crt_ftell_nolock", 0x4fd8afu, 0, 2 },  { "crt_fileno", 0x5049c2u, 0, 2 },
    { "crt_sprintf", 0x4f6444u, 0, 2 },          { "crt_itoa_s", 0x51e3b4u, 0, 2 },        { "crt_initstdio", 0x4f8b30u, 0, 2 },
    { "crt_ioinit", 0x504720u, 0, 2 },           { "crt_cfltcvt_init", 0x4f6966u, 0, 2 },  { "crt_lock_file", 0x4f8c01u, 0, 2 },
    { "crt_unlock_file", 0x4f8c74u, 0, 2 },      { "crt_lock_file2", 0x4f8c42u, 0, 2 },    { "crt_filbuf", 0x5127abu, 0, 2 },
    { "crt_read", 0x512e98u, 0, 2 },             { "crt_read_nolock", 0x5128d6u, 0, 2 },   { "crt_lseek", 0x51300au, 0, 2 },
    { "crt_lseek_nolock", 0x512f95u, 0, 2 },     { "crt_close", 0x505059u, 0, 2 },         { "crt_close_nolock", 0x504fbdu, 0, 2 },
    { "crt_flush", 0x504dd7u, 0, 2 },            { "crt_freebuf", 0x505126u, 0, 2 },       { "crt_getstream", 0x505420u, 0, 2 },
    { "crt_openfile", 0x505157u, 0, 2 },         { "crt_getbuf", 0x519accu, 0, 2 },        { "crt_get_osfhandle", 0x51c8b6u, 0, 2 },
    { "crt_lock_fhandle", 0x51c92du, 0, 2 },     { "crt_unlock_fhandle", 0x51c9cdu, 0, 2 }, { "crt_alloc_osfhnd", 0x51c9f4u, 0, 2 },
    { "crt_set_osfhnd", 0x51c7afu, 0, 2 },       { "crt_free_osfhnd", 0x51c830u, 0, 2 },   { "crt_sopen_s", 0x51d577u, 0, 2 },
    { "crt_get_fmode", 0x521280u, 0, 2 },
    /* the exit's stdio (crt_stdio.c, crt_lowio.c, crt_core.c): doexit's onexit entry _RTC_Terminate, the __xp pre-terminators
     * __termconout 0x521850 / _endstdio 0x4f8be1 (no IDA functions), _flushall → _flsall → _fflush_nolock → _commit */
    { "crt_rtc_terminate", 0x502c17u, 0, 2 },   { "crt_termconout", 0x521850u, 0, 2 },  { "crt_endstdio", 0x4f8be1u, 0, 2 },
    { "crt_flushall", 0x504fb4u, 0, 2 },        { "crt_flsall", 0x504e87u, 0, 2 },      { "crt_fflush_nolock", 0x504e3fu, 0, 2 },
    { "crt_fcloseall", 0x504d38u, 0, 2 },       { "crt_commit", 0x51c6ceu, 0, 2 },      { "crt_unlock_file2", 0x4f8cb0u, 0, 2 },
    { "crt_itoa", 0x4fb86cu, 0, 2 },            /* src/gplitem.c */
    /* printf's floats (crt_fltcvt.c): the _cfltcvt_tab entries, the converters, $I10_OUTPUT */
    { "crt_cfltcvt_l", 0x5024beu, 0, 2 },       { "crt_cfltcvt", 0x502546u, 0, 2 },     { "crt_cftoe_l", 0x501d52u, 0, 2 },
    { "crt_cftoe", 0x501e22u, 0, 2 },           { "crt_cftoa_l", 0x501e42u, 0, 2 },     { "crt_cftoa", 0x5021b5u, 0, 2 },
    { "crt_cftof_l", 0x5022ccu, 0, 2 },         { "crt_cftof", 0x502387u, 0, 2 },       { "crt_cftog_l", 0x5023a4u, 0, 2 },
    { "crt_cftog", 0x50249eu, 0, 2 },           { "crt_cropzeros_l", 0x501aa4u, 0, 2 }, { "crt_cropzeros", 0x501bd0u, 0, 2 },
    { "crt_forcdecpt_l", 0x501a31u, 0, 2 },     { "crt_forcdecpt", 0x501bbdu, 0, 2 },   { "crt_positive", 0x501b26u, 0, 2 },
    { "crt_fptostr", 0x51c121u, 0, 2 },         { "crt_fltout2", 0x51c298u, 0, 2 },     { "crt_dtold", 0x51c1e0u, 0, 2 },
    { "crt_i10_output", 0x520592u, 0, 2 },      { "crt_tolower", 0x4fd1a2u, 0, 2 },
    /* atof (crt_ctype.c: atof / _atof_l; crt_fltin.c: _fltin2, __strgtold12_l, __mtold12, _ld12tod) */
    { "crt_atof", 0x4fbc08u, 0, 2, 1 },         { "crt_atof_l", 0x4fbb5du, 0, 2, 1 },   { "crt_fltin2", 0x50f425u, 0, 2 },
    { "crt_strgtold12_l", 0x50fbbfu, 0, 2 },    { "crt_mtold12", 0x51fc33u, 0, 2 },     { "crt_ld12tod", 0x51f078u, 0, 2 },
    /* ---- 3: the entry (crt_start.c: the whole start-up, WinMain and the initializer tables through gates) ---- */
    { "crt_entry", 0x4fc75bu, 0, 3 },
};
#define MC_N ((int)(sizeof MC_ROWS / sizeof MC_ROWS[0]))
