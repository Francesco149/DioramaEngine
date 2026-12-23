# What of the exe is not ours (2026-12-23)

The exe's code: 2,617 functions in `functions_ida.tsv` (1,316,873 bytes) + what IDA has no function for (199 stretches: 103 of them jump tables, the exception handlers' funclets, ~100 initializers / teardowns / callbacks).
Rows + `YSF_` citations cover 2,070 of the 2,617; the other 547 (85,334 bytes):

| what | functions, bytes | who reaches it | port |
|---|---|---|---|
| 0x506ef0 0x507190 SSTP's send | 2, 956 | `yreport_error`: a failure's text with `SSTPEnable` = 1 and a "ghost" running | ported after the count: `bootwin.json` `sstp_post` / `sstp_send`, `src/gsstp.c` (unexercised: a socket) |
| 0x50ccf0 0x42cf10 0x52ef07 0x52ef3f 0x52eeb8 0x52eed5 0x52eee0 0x52ef77 string / vector too long, out of range | 8, 442 | a length past 2^30, an index past the end: `std::length_error` thrown, no `RuntimeError`: ends in WinMain's `catch (...)` | 0x50ccf0 0x52ef07 0x52ef3f ported after the count (`ysf/stl.c`, thrown through `rt_cxx_throw`; unexercised); the rest no: the C has no such path |
| 0x544f10 .. 0x544ff0 `_com_issue_error` | 5, 259 | the movie's smart pointers: an interface refused with anything but `E_NOINTERFACE` | no: a throw as above |
| 0x506340 .. 0x506a80 Steam's leaderboards | 16, 1,634 | seven callers, each behind `0x595340` != 0 (0x421ed7, 0x4df884, 0x4dfa53, 0x4e0bbb, 0x4e2357, 0x4e23d9, 0x4f27e6), which only 0x4078bc sets, Steam present | Steam only |
| 0x5060a0 their object's constructor; 0x4059b0 0x405bc0 0x405be0 0x4bf3d0 0x4bf410 Steam's interfaces by version | 1, 662 + 5 outside the table | 0x4078ac, Steam present | Steam only |
| 0x5022a0 0x5023a0 0x502470 0x5026c0 0x502800 a statistic, an achievement set / asked | 5, 1,235 | the 17 `yach_*` past their first test (both flags 0: back) | Steam / Galaxy only (PORT-DEBT platform-glue) |
| 0x501970 .. 0x505690 Galaxy's listeners, their handlers | 63, 6,427 | 0x5045c0 from the start-up (0x407970: `galaxy_on`) and Galaxy's own calls | Galaxy only |
| 0x5019a0 0x5019c0 0x5019e0 0x5056f0 .. 0x506080 a string stream for them | 11, 4,687 | the two lines above | with them |
| 24 of 5 bytes (0x40ce40 .. 0x4bf430) | 24, 120 | `jmp` to a pool's free, for the unwinder | targets ported; C has no unwinder |
| 0x40ce00 | 1, 4 | GoBase's class byte (24 vtables) | the C reads the byte |
| 0x401cb0 0x40a170 | 2, 20 | the CRT's (`_RTC_NumErrors`, an exception's `what`) | no |
| 0x480980 0x486fc0 | 2, 39 | `anim_ctl_reset` for array constructors; `sqrt` of a float through `_CIsqrt` (no caller) | the C calls the first in a loop |
| 0x51f610 0x51f630 0x51f6a0 0x51f6d0 | 4, 140 | SSE `sqrt`, `1 / sqrt`, their first-call dispatch: only through 0x57c708 / 0x57c70c, which nobody but they reads | dead code |
| import thunks (0x52ef94, 0x52ef9a, 0x544e62 .. 0x544f0a: D3DX9, DirectSound, DirectInput, Imm, dbghelp) | 31, 186 | everybody | the port imports the same functions |
| the C runtime | 372, 68,523 | below | below |

- **The C runtime's rest** (FLIRT's names; `docs/findings/msvc-crt.md` for the same library in Ys VI): `crt.json` + `crtx.json` have every one a play or a port calls with state behind it; helpers of those are inlined in their C (`_setlocale_nolock`,
  `_output_l`, `_doexit` ..). Left: what gcc / mingw brings itself (`_ftol2_sse`, 64-bit division, `_alloca_probe`, the /GS check, `atan2`, `acos`, `atan`, `fmod`, `sqrt`, `ceil`, `floor`, `strncpy`, `strtok`, `qsort`), the V6 small-block
  heap (never chosen), C++'s exception machinery (`rterror.c` does app_main's catch), `_invalid_parameter` / `terminate` paths, Galaxy's and Steam's delay loader (0x52ec70, 573 bytes, tables 0x575f30 / 0x575f50).
- **Outside IDA's table** (found by a walk over every byte no function covers): the 12 menus' constructors 0x4c59e0 .. 0x4dcb30, 0x419400, 0x50a4d0, the teardowns 0x54ea90 .. 0x550730: rows or citations (`statics.json`). 0x50e390 (the input slot
  cleared) is a tail of `GoWndText`'s update: inlined there. 0x4213d0 (`ret`): the save dialog's OK and enemy state 2, a callback. The destructors 0x401c80, 0x401d60, 0x409820 .. 0x529a10 only the exception handlers' funclets jump to.
- **By address, not by name:** every bind, gate and `init` of `ports/*.json` that names code without a row: the leaderboards, the throws above, 0x4213d0; every function pointer in `.data` / `.rdata` to code without a row: Galaxy's and
  Steam's vtables, the CRT's, 0x40ce00, the dead pair. A build without retail's code has nothing else of it to call. The proof is the standalone's (INT3 over the code, the audit), not this walk's.
- **Without a port a player can reach without Steam: nothing** (SSTP's send, the one such at the count, has its rows since). A crash (an access violation) ends the process by itself instead of silently through WinMain's `catch (...)` (PORT-DEBT se-translator-ysf).

## The start-up, a throw

- `ysf/appmain.c`: WinMain, app_main (its registration on retail's own slot, entry ESP - 0x10; `hooks.c` `rt_slot`, `rt_save`), the crash translator. The port's frames pass retail's ESP down (`yapp_init(err, esp - 0x234)`).
  A local with a destructor in a port frame a throw may cross: `rt_unwind_push` / `_pop` where retail's state changes (`yapp_init`).
- A throw at boot, two plays not filed (`pb hybrid` calls a MessageBox trouble): `tmp-NAME/trace.jsonl` = Ys VI's `error-bgmdef` / `error-cmdline` with `"edition": "ysf"` and Felghana's exe in the command line; `farm.py scen
  tmp-NAME --ed ysf`, the same with `"--extra=--hook replace:*"`: equal ends, `rt catch: app_main caught a RuntimeError` in `rhost.log`.
