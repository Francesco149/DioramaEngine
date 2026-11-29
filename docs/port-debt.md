# PORT-DEBT registry

> **DERIVED** by `tools/gen_port_ledger.py` from `PORT-DEBT(tag, kind, retail)` comments in `src/` —
> do not edit. Kinds: `stub` (call boundary wired, body missing), `simplified` (reduced control
> flow), `hardcode` (a constant where retail computes/sources it), `scaffold` (host plumbing with
> no engine counterpart). Retire them; never let one silently cap parity.

**100 open debts** — stub 65, simplified 32, hardcode 1, scaffold 2

Triage (`docs/port-debt-triage.tsv`, hand-maintained, joined by tag + retail VA): **a** 8 (affects the standalone / hybrid on a reachable path), **b** 53 (the port's own legacy build only), **c** 39 (unreachable in the shipped product, or cosmetic)

| class | tag | kind | retail | where | what's missing | path (who reaches it) — coverage |
|---|---|---|---|---|---|---|
| a | `fmod-special` | simplified | `0x50bb34` | src/crt.c:122 | a zero, infinite, NaN or denormal divisor takes the class table's other | any fmod with a zero / inf / NaN / denormal divisor (the class table's other handlers) — no scenario known to; callers' inputs are finite in the corpus |
| a | `atan2-special` | simplified | `0x50ba97` | src/crt.c:87 | zeros, infinities, NaNs and denormals take other handlers of the class | atan2 of zeros / inf / NaN (a zero vector's angle): fpatan answers IEEE's same values for zeros / inf; NaN payload / denormal handling may differ — corpus hybrid-equal (31 + 5) |
| a | `crt-strnicmp` | simplified | `0x4fdf16` | src/crt_ctype.c:426 | the bodies of __ascii_strnicmp / _strnicmp_l rebuilt from the VC9 source, not the asm | every _strnicmp (path / ini compares): body rebuilt from VC9 source; hybrid-equal on all scenarios (no divergence ever seen) |
| a | `sstp-send` | stub | `0x4ba4f0` | src/gapp.c:146 | SSTP's send of a start-up failure text (0x4ba4f0 → 0x4ba240: Winsock to the | start-up failure + [kernel] SSTPEnable=1 + an SSTP host (ukagaka mascot) running: the port answers failed → the crash reporter (gsstp.c) takes the text instead — no scenario |
| a | `scr-obj-calls` | stub | `0x46fb10` | src/gscr_obj.c:48 | the bosses' constructors / set-ups (0x46fb10 0x473180 0x476700 0x478fe0 0x47e8a0 | the late bosses' constructors / set-ups 0x482bd0 0x48b0f0 0x482310 0x487e70 (GoBoss6..8: the Ark) are unported; the standalone stops there — no scenario yet (legs 16+) |
| a | `crt-atof` | simplified | `0x4fbc08` | src/gtables.c:268 | the linked CRT's atof, not VC9's | the markup's number tokens (str_parse_ints) as text is shown — hybrid-equal on every scenario so far; as gtables.c's |
| a | `rterror-report` | stub | `0x4c4420` | src/rterror.c:19 | retail's catch site in WinMain is not | a RuntimeError (missing / corrupt data, a failed resource) ends the standalone with stderr + abort instead of retail's catch (app_init's: its text → shutdown → the crash reporter / MessageBox) — error paths only, no scenario |
| a | `crt-atof` | simplified | `0x4fbc08` | src/strutil.c:86 | the linked CRT's atof, not VC9's (differs only where the two | the markup's number tokens (str_parse_ints) as text is shown — hybrid-equal on every scenario so far; as gtables.c's |
| b | `engine-ini` | simplified | `0x4068e0` | src/app.c:136 | SSTPEnable, HighResoText | app.c's shell only (rhost / product: gapp.c engine_ini, hooked) |
| b | `app-init` | stub | `0x408180` | src/app.c:150 | Steam / Galaxy start-up (0x408180) | app.c's shell only (gapp.c app_init calls gplatform.c platform_startup) |
| b | `app-steam` | stub | `0x40a320` | src/app.c:156 | the Steam / Galaxy objects' config.ini cloud sync (0x5b9558 / 0x5b9554) | app.c's shell only (gapp.c app_init) |
| b | `app-flash` | stub | `0x442810` | src/app.c:178 | flash_layout(0x579628) — the port's own build has no shared 0x579628 yet | app.c's shell only (gapp.c app_init → flash_layout on 0x579628) |
| b | `shutdown` | stub | `0x40a820` | src/app.c:222 | ini write-back, subsystem teardown | app.c's shell only (gapp.c app_main → gquit.c gq_shutdown; scenarios quit-title / quit-menu) |
| b | `se-translator` | stub | `0x4074a0` | src/app.c:248 | structured-exception → C++ translation + crash report | app.c's shell only (see se-translator-port) |
| b | `crt-plain-defaults` | scaffold | `0x52b47c` | src/crt_core.c:71 | the plain build has no retail image: image_base / the initializer tables / rterrs / | plain build scaffold (rhost binds the image's tables) |
| b | `crt-locale-defaults` | scaffold | `0x56cd40` | src/crt_locale.c:42 | the plain port build — the defaults only give the refs valid storage; the "C" tables | plain build scaffold (rhost: retail's "C" tables) |
| b | `actor-tint-range` | simplified | `0x452f47` | src/gactdraw.c:28 | a tint past 3 makes retail read the .rdata after its 4-entry table (the | rhost / product read the table at its VA (= retail's overread); the plain build's table is 0 past 3 |
| b | `gaudmgr-lock` | stub | `0x52a840` | src/gaudmgr.c:47 | the CRT initializer 0x529d80's InitializeCriticalSection; its atexit | plain build: atexit not registered (rhost / product: gteardown.c, hooked) |
| b | `rc-calls` | stub | `0x4e7ff0` | src/gcache.c:22 | the model loader (0x4e7ff0 / 0x4e7fc0), the path helper 0x4c3c90 and the image | plain build: gcache.c's model / image stubs (rhost binds the ported loaders; survey: no gate left) |
| b | `gdamage-calls` | stub | `0x42a260` | src/gdamage.c:46 | a particle's hit start (0x42a260) is not ported — the port's own build starts | plain build (rhost: gmisc2.c particle_hit_start, hooked) |
| b | `dl-calls` | stub | `0x4c1f00` | src/gdata.c:495 | the unpack, the save directory and the clouds are retail's under rhost; the port's | plain build has no refs (rhost: gdata.c ports, hooked) |
| b | `dispatch-calls` | stub | `0x499cb0` | src/gdispatch.c:15 | the demo window's states (0x499cb0 0x499a80) are not ported — the port's | plain build: the demo window's states (rhost: ported + hooked 0x499cb0 / 0x499a80) |
| b | `map-change-start` | stub | `0x43dcb0` | src/gfade.c:18 | Steam's rich presence and the change's flags are not ported — the port's own | plain build (rhost: gmisc.c, hooked) |
| b | `pause-calls` | stub | `0x49ba10` | src/gframe.c:170 | GoWndMain2's constructor and opening (0x49bb60) are not ported — the port's own build | plain build (rhost: gmisc.c main2_new / main2_open, hooked) |
| b | `bgm-calls` | stub | `0x4d50a0` | src/gload.c:333 | the music's start is not ported — the port's own build plays nothing (its fade: | plain build (rhost: gaudio.c, hooked) |
| b | `gload-calls` | stub | `0x4d54f0` | src/gload.c:42 | the sounds' fade (0x4d54f0) and the texture sweep (0x4dc250) are not ported — the | plain build (rhost: hooked ports) |
| b | `mapload-calls` | stub | `0x498350` | src/gload.c:55 | the title's and the demos' windows (0x498350 0x498da0 0x499520), the sounds' | plain build (rhost: hooked ports) |
| b | `gminit-calls` | stub | `0x4eddd0` | src/gminit.c:14 | the sound thread's stop (0x4eddd0 → 0x4edd70) and the EAX listener's | plain build (rhost: gquitdev.c, hooked) |
| b | `static-teardown` | stub | `0x529ed0` | src/gminit.c:476 | the static objects' teardowns these register (.text 0x529ed0 …, run at exit) | plain build (rhost: gteardown.c, hooked) |
| b | `wg-calls` | stub | `0x4c03c0` | src/gmisc.c:54 | Steam's stat (0x4c03c0) is not ported; the port has no Steam (its presence calls never run); the mirror's release 0x4b9cc0 is not | plain build (rhost: gplatform.c platform_stats, hooked; Steam hidden) |
| b | `gmisc2-calls` | stub | `0x4df590` | src/gmisc2.c:57 | the message's text object (0x4df590: its texture and DC) is not created — the | plain build (rhost: the text object's port, hooked) |
| b | `mi-calls` | stub | `0x4de640` | src/gmitem.c:27 | the item picture's load 0x4de640 / release 0x4dc450 are not ported — the port's own | plain build (rhost: gcache.c, hooked) |
| b | `ml-tables` | stub | `0x52db58` | src/gmlist.c:1249 | the panels' row tables (.rdata 0x52db58..0x52dd88), the Wing map's records | plain build lacks the .rdata/.data transcriptions (rhost reads retail's) |
| b | `ml-calls` | stub | `0x43c3d0` | src/gmlist.c:1266 | the save files (0x43ca80 load, 0x43c3d0 save, 0x43c2c0 delete) and the texture cache (0x4de640 / 0x4dc450) are not ported — the port's own build does nothing there | plain build (rhost: gsave.c / gcache.c, hooked) |
| b | `gmpanel-calls` | stub | `0x4d56f0` | src/gmpanel.c:30 | the volumes 0x4d56f0 / 0x4d5720 and the save files | plain build (rhost: hooked ports) |
| b | `plitem-calls` | stub | `0x4de640` | src/gplitem.c:31 | the banner's image texture (0x4de640: the loader 0x4dccd0, its D3D texture) is not | plain build (rhost: gcache.c, hooked) |
| b | `exit-script` | stub | `0x490b30` | src/gregion.c:32 | a scripted exit's GoScript (constructor, init 0x490bc0) is not ported — the port's | plain build (rhost: gmisc.c GoScript ctor / init, hooked) |
| b | `save-calls` | stub | `0x4c72b0` | src/gsave.c:449 | the save directory 0x4c72b0, the clouds (Steam / Galaxy) and the Win32 calls are | plain build has no refs (rhost: gsave.c / gpath.c, hooked) |
| b | `scr-obj-calls` | stub | `0x4de640` | src/gscr_obj.c:45 | an image's texture (0x4de640: the loader 0x4dccd0) is not loaded — the port's | plain build (rhost: gcache.c, hooked) |
| b | `scr-sys-calls` | stub | `0x43dcb0` | src/gscr_sys.c:31 | the map change's start (0x43dcb0: the next map, Steam's rich presence) is not | plain build (rhost: hooked) |
| b | `scrwin-calls` | stub | `0x49a0f0` | src/gscr_win.c:12 | the message's set-up (0x49a0f0: its text substituted, the text object 0x4df590 and | plain build (rhost: gmisc2.c dialog_msg / gshop.c, hooked) |
| b | `dialog-new-calls` | stub | `0x4df590` | src/gscr_wnd.c:42 | GoWndText's text object's texture and DC (0x4df590) are not created — the | plain build (rhost: the text object's port, hooked) |
| b | `scrxx-calls` | stub | `0x4e7f80` | src/gscr_xx.c:26 | the floor shadow's model (0x4e7f80) and the mirror's render target (0x4b9e00: its | plain build (rhost: hooked ports) |
| b | `script-calls` | stub | `0x490b30` | src/gscript.c:13 | GoScript's constructor and set-up (0x490bf0) are not ported — the port's own | plain build (rhost: gmisc.c, hooked) |
| b | `shop3-calls` | stub | `0x4de640` | src/gshopu.c:48 | the texture cache's load 0x4de640 / release 0x4dc450 and the text object's buffers | plain build (rhost: gcache.c, hooked) |
| b | `tables-calls` | stub | `0x440c00` | src/gtables.c:61 | the scenario data 0x440c00, the scene list 0x4418f0, the BGM table 0x443390, the | plain build (rhost: hooked ports) |
| b | `demo-calls` | stub | `0x4f87fa` | src/gwnddemo.c:61 | operator new 0x4f87fa (the movie object's block: the movie, gmovie.c, never comes to | plain build (rhost: hooked ports) |
| b | `dialog-calls` | stub | `0x49a750` | src/gwnddialog.c:19 | the pick (0x49a750: the line's callback; its label's script started by 0x43e070, | plain build (rhost: gmisc2.c dialog_pick, hooked) |
| b | `dialog-new-calls` | stub | `0x4df590` | src/gwnddialognew.c:23 | a text object's texture and DC (0x4df590: D3D CreateTexture, its clear | plain build (rhost: the text object's port, hooked) |
| b | `wndzzz-calls` | stub | `0x498440` | src/gwndzzz.c:31 | the demo window's map (0x498440) and the time attack's start (0x4989e0) are not | plain build (rhost: hooked; the Steam overlay / leaderboard parts: Steam only) |
| b | `ta-calls` | stub | `0x440b30` | src/gwndzzz.c:50 | the map lookup (0x440b30), the map change's start (0x43dcb0) and the records' file | plain build (rhost: hooked ports) |
| b | `xx1-calls` | stub | `0x4c03c0` | src/gxx.c:86 | sub 1's Steam / Galaxy stats (0x4c03c0) are not ported — the port's own build keeps | plain build (rhost: gplatform.c, hooked; Steam hidden) |
| b | `xx26-calls` | stub | `0x4ba010` | src/gxx.c:89 | the mirror's reflection draw (0x4ba010) is not ported — the port's own build clears | plain build (rhost: gboss1.c mirror pass, hooked) |
| b | `pacer-lag-hook` | stub | `0x4d3bf0` | src/pacer.c:15 | the lag notification is not ported yet | plain build (rhost: hooked port) |
| b | `effect-calls` | stub | `0x426e10` | src/rfx.c:466 | an effect's one-time check (0x426e10; its id 0x9B spawns 0x4aaa60, gxxnew.c | plain build (rhost: gdtor.c effect_check, hooked) |
| b | `input-setup` | stub | `0x4d0670` | src/rinput.c:25 | the devices' creation and the key config (0x4d3e60) are not ported — the port's | plain build (rhost: gboot.c devices, hooked) |
| b | `menu-grids` | stub | `0x558738` | src/rmenu.c:18 | the slot grids' initial .data contents (0x558738..0x5598a8: | plain build lacks the .data grids (rhost reads retail's) |
| b | `shop-grids` | stub | `0x559960` | src/rshop.c:13 | the shop's counted grids' .data (0x559960..0x559ba0, beside the | plain build lacks the .data grids |
| b | `sword-table` | stub | `0x558280` | src/rshop.c:18 | the swords' upgrade records (.data: availability, level, STR, cost, | plain build lacks the .data records (game text) |
| b | `upgrade-texts` | stub | `0x52d568` | src/rshop.c:22 | the upgrade result texts (.rdata game text, never committed; the | plain build lacks the .rdata texts (game text, never committed) |
| b | `new-handler` | stub | `0x4cfc00` | src/system.c:52 | the port's own build installs no new handler / CRT mode (C++ runtime calls) | plain build (rhost: gsystem port, hooked) |
| c | `crt-seh-critsec` | simplified | `0x503784` | src/crt_core.c:212 | the __except — on NT 6+ | the __except only fires on NT 5's STATUS_NO_MEMORY raise; NT 6+ reports by return value (product needs NT 6+) |
| c | `crt-watson-context` | simplified | `0x4fbd81` | src/crt_core.c:505 | retail fills the CONTEXT with its own registers / return address; zeros here | the invalid-parameter report (a CRT misuse = crash path); CONTEXT contents only feed the OS report |
| c | `crt-seh-vec` | simplified | `0x4fb264` | src/crt_mem.c:181 | the __finally — a ctor that throws makes retail destroy the built ones (__ArrayUnwind 0x4fb264); | only when a vector element's constructor throws (none of the game's element ctors throws) |
| c | `crt-seh-daz` | simplified | `0x504409` | src/crt_start.c:230 | retail's __except clears the flag when the ldmxcsr faults; every SSE2 CPU this runs on accepts DAZ | the __except fires only if ldmxcsr with DAZ faults: never on an SSE2 CPU (the product requires SSE2) |
| c | `crt-fdiv` | hardcode | `0x5025f3` | src/crt_start.c:289 | the fallback answers 0) | Pentium FDIV probe: IsProcessorFeaturePresent exists on every supported Windows; the fallback never runs |
| c | `crt-seh-start` | simplified | `0x4fc5dd` | src/crt_start.c:599 | the __except(_XcptFilter) around it is not reproduced | __except(_XcptFilter) around main: only an unhandled exception reaches it; retail installs no signal() handler (no import / caller), so _XcptFilter would pass it on = the same crash |
| c | `crt-seh-image` | simplified | `0x502cd0` | src/crt_start.c:95 | retail's __try (any fault → FALSE) is not reproduced; the headers are retail's (mapped) | the __try catches a fault reading the PE headers; the headers are retail's, mapped (never fault) |
| c | `crt-fassign` | stub | `0x501b42` | src/crt_stdio.c:1198 | ) | scanf's float assign: retail has no scanf / _input_l at all (functions_ida.tsv) — the table slot is never called |
| c | `crt-stdio-write` | stub | `0x500462` | src/crt_stdio.c:31 | the | _flsbuf / _write: callers are fprintf (0x408180's Galaxy catch, the Steam / Galaxy glue — DLLs hidden in the product), printf (0x4074a0: crash only) and sprintf's string FILE (count 0x7fffffff: never flushes) |
| c | `crt-seh-thread` | simplified | `0x4fd2c7` | src/crt_thread.c:48 | retail's __except(_XcptFilter) around the call is not reproduced | as crt-seh-start, for the sound thread: only an unhandled exception |
| c | `crtm-x87` | simplified | `0x4fa9e0` | src/crtm.c:10 | the stubs' x87 branch is not ported (never taken in-game) | the math stubs' x87 branch: taken only without SSE2 (the product requires SSE2; MXCSR 0x1FA1) |
| c | `se-translator-port` | stub | `0x4074a0` | src/gapp.c:158 | the port's own build installs no structured-exception translator / crash report | the SE → C++ translator + crash report: only after an access violation / hardware exception (a crash) |
| c | `gboot-calls` | stub | `0x406210` | src/gboot.c:103 | Steam's connection state (0x406210), the achievements query (0x4bfc80), the | Steam's connection state (Steam only: hidden in the product) and the heap touch 0x4cfc20 (NT 5 and older only) |
| c | `credits-calls` | stub | `0x4c1230` | src/gcredits.c:51 | Steam's leaderboard upload (0x4c1230) is not ported — the port has no Steam (its | Steam's leaderboard upload at the credits' end: Steam only (hidden) |
| c | `emotion-kind-range` | simplified | `0x48d859` | src/gemotion.c:63 | a kind past 3 makes retail read the .rdata after its tables; | a GoEmotion kind past 3: kinds come from fixed script data (0..3 only) |
| c | `mkdirs-copy` | simplified | `0x4c7740` | src/gfile.c:268 | a path past 259 characters is truncated — retail's unbounded strcpy | a save path over 259 characters (retail overruns its /GS cookie: a crash); no real AppData path is that long |
| c | `gini-calls` | stub | `0x4093b0` | src/ginifile.c:21 | string::erase (self-assignment only) and the C++ throws are not ported — the | string::erase on a self-assignment and the CIniFile throws: only a malformed ini (hand-edited) — no shipped / tool-written ini reaches it |
| c | `gini-line` | simplified | `0x4c7a00` | src/ginifile.c:850 | retail's 1 KB stack buffer is unchecked (a longer line overruns | an ini line over 1 KB (hand-edited): retail overruns its frame |
| c | `gini-str` | simplified | `0x4c8ca0` | src/ginifile.c:980 | _alloca(len + 1) rounded to 16; a trailing '\' with escapes reads past the | a trailing '\' with escapes in an ini string (hand-edited): retail reads frame padding |
| c | `diff-mul-range` | simplified | `0x440760` | src/gload.c:140 | a difficulty past 2 makes retail read the floats after the | difficulty past 2: the picker offers 0..2 and saves hold 0..2 (rhost reads retail's neighbours anyway) |
| c | `ctor-unwind` | simplified | `0x43fac0` | src/gload.c:255 | retail's EH frame frees a window's slot if its constructor throws; the | a window's constructor throwing (none does) |
| c | `bgm-missing` | stub | `0x43dfa0` | src/gload.c:334 | an unknown music throws RuntimeError in retail; the port | an unknown music id: never with the game's data |
| c | `profile-legacy` | stub | `0x4f1100` | src/gpath.c:10 | the shell's special folder (SHGetSpecialFolderLocation, the fsetup.dll walk) | NT 4 / 5 and Win9x profile paths: the product needs NT 6+ |
| c | `platform-galaxy-eh` | simplified | `0x408395` | src/gplatform.c:69 | Galaxy's two calls run in try blocks (the init's catch clears | Galaxy.dll present only: the product hides it (decision: not worth porting while hidden) |
| c | `platform-glue` | stub | `0x4c1510` | src/gplatform.c:7 | the platform-present paths' glue (the stats object 0x4c1510, the achievements | steam_api.dll / Galaxy.dll present only: the product hides both (decision: not worth porting while hidden) |
| c | `gscr-steam` | stub | `0x4c00d0` | src/gscr_env.c:17 | the achievements' unlock (0x4c00d0: Steam / Galaxy user stats) is not ported — the | the achievements' unlock: Steam / Galaxy flags only (hidden) |
| c | `scr-sys-calls` | stub | `0x4c00d0` | src/gscr_sys.c:34 | the achievements' unlock (0x4c00d0: Steam / Galaxy) is not ported — the port's | the achievements' unlock (Steam / Galaxy only: hidden) |
| c | `script-missing` | stub | `0x43ea52` | src/gscript.c:18 | a missing script throws RuntimeError in retail (its handler up the stack); | a missing script file: never with the game's data |
| c | `svm-calls` | stub | `0x4c03c0` | src/gscript_vm.c:820 | the interpreter's unported callee — Steam / Galaxy's stats report 0x4c03c0 (155 158 | the interpreter's Steam / Galaxy stats report (hidden; rhost: whited out) |
| c | `ctor-unwind` | simplified | `0x499520` | src/gwnddemo.c:400 | retail's EH frame frees the slot if GoMesh's constructor throws | GoMesh's constructor throwing (it never does) |
| c | `proj-caps-range` | simplified | `0x4b409d` | src/gxx17.c:525 | a difficulty past 3 makes retail read the .rdata after its | difficulty past 3: never (0..2) |
| c | `cap-difficulty-range` | simplified | `0x445995` | src/pstats.c:111 | a difficulty outside 0..2 makes retail read unrelated .rdata | difficulty outside 0..2: never |
| c | `price-difficulty-range` | simplified | `0x445973` | src/pstats.c:99 | a difficulty past 2 makes retail read the | difficulty past 2: never |
| c | `models-range` | simplified | `0x4287be` | src/ractor.c:16 | a model id of 200 or more makes retail read past its table | a model id ≥ 200: fixed data stays below |
| c | `save-difficulty-range` | simplified | `0x41d9b1` | src/rmenu.c:141 | a difficulty past 2 makes retail read the | a save's difficulty past 2: never |
| c | `save-difficulty-range` | simplified | `0x41cc78` | src/rmenu.c:246 | as the save list's | difficulty past 2: never |
| c | `rs-filter-range` | simplified | `0x4e1880` | src/rstate.c:147 | TextureFilter >= 9 (a hand-edited ini) makes | ini TextureFilter ≥ 9 (hand-edited; the config tool writes 0..8) |
| c | `rs-lights-range` | simplified | `0x4dae80` | src/rxform.c:121 | a light count past the block (retail reads | a light count past the block: never |
| c | `subst-lone-lead` | simplified | `0x447270` | src/strutil.c:173 | a lead byte last in the string makes retail | a text ending in a lone SJIS lead byte: not in the game's data |

## Decisions (hand-maintained: `docs/port-debt-notes.md`, appended by the generator)

**The SEH rows (crt-seh-*) — does anything rely on SEH at run time? No.** Each `__try` / `__except` / `__finally` the
port leaves out fires only on a fault or a throw that never happens on the product's platform: NT 5's critical-section
raise (crt-seh-critsec), a DAZ fault on a non-SSE2 CPU (crt-seh-daz), a fault reading mapped PE headers (crt-seh-image), a
throwing element constructor (crt-seh-vec), an unhandled exception around `main` / the sound thread (crt-seh-start /
-thread: retail registers no `signal()` handler — no caller of the CRT's signal in functions_ida.tsv — so `_XcptFilter`
passes every exception on, i.e. the same crash as no frame). The game's own C++ `try` / `catch` (RuntimeError) is a
separate row: rterror-report (class a, error paths only).

**Steam / Galaxy (platform-glue, platform-galaxy-eh): not worth porting now.** The product hides steam_api.dll /
Galaxy.dll, so their glue (stats, achievements, cloud, leaderboards; ~4 KB) is unreachable in it; rhost whites the DLLs
out, so the hybrid could never check a port of it either (it needs a live Steam client). Revisit only if the product is
meant to keep achievements: then a Steam-present live check is the gate, not the corpus.

**`src/app.c`'s legacy shell vs the retail-exact boot chain (`src/gapp.c`): keep the plain build as a build check; do not
grow app.c.** Evidence (2026-11-29): gapp.c already IS the boot chain (WinMain 0x40abe0 → app_main 0x40aa50 → app_init
0x40a320 → the window / pump / shutdown, every piece hooked and hybrid-equal); the product runs it. Pointing app.c's
WinMain at `app_winmain` is a one-line change, but the plain build still could not run the game: every module defaults its
retail globals to private statics (0x579628 has five copies), the CRT / locale tables are scaffolds (crt-plain-defaults,
crt-locale-defaults), and the game-text / .data tables are deliberately not transcribed (menu-grids, shop-grids,
sword-table, upgrade-texts, ml-tables: they are the user's data). The shared storage those need is exactly what the
standalone gets from the user's exe at run time. Plan, if a non-rhost exe is ever wanted: (1) move `retail_map.h` + the
`*_bind()` tables out of tools/rhost into src/ (the binds become the port's only defaults), (2) the plain build maps the
user's exe data-only at start-up like `rh_sa.c`, (3) app.c is deleted and WinMain = `app_winmain`; then build/diorama.exe
= diorama-standalone.exe minus rhost's determinism layer, and the class-b rows disappear with the private defaults. Until
then the class-b rows are the plain build's placeholders and cost nothing in the product.
