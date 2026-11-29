# PORT-DEBT registry

> **DERIVED** by `tools/gen_port_ledger.py` from `PORT-DEBT(tag, kind, retail)` comments in `src/` —
> do not edit. Kinds: `stub` (call boundary wired, body missing), `simplified` (reduced control
> flow), `hardcode` (a constant where retail computes/sources it), `scaffold` (host plumbing with
> no engine counterpart). Retire them; never let one silently cap parity.

**122 open debts** — stub 87, simplified 32, hardcode 1, scaffold 2

| tag | kind | retail | where | what's missing |
|---|---|---|---|---|
| `engine-ini` | simplified | `0x4068e0` | src/app.c:136 | SSTPEnable, HighResoText |
| `app-init` | stub | `0x408180` | src/app.c:150 | Steam / Galaxy start-up (0x408180) |
| `app-steam` | stub | `0x40a320` | src/app.c:156 | the Steam / Galaxy objects' config.ini cloud sync (0x5b9558 / 0x5b9554) |
| `app-flash` | stub | `0x442810` | src/app.c:178 | flash_layout(0x579628) — the port's own build has no shared 0x579628 yet |
| `shutdown` | stub | `0x40a820` | src/app.c:222 | ini write-back, subsystem teardown |
| `se-translator` | stub | `0x4074a0` | src/app.c:248 | structured-exception → C++ translation + crash report |
| `fmod-special` | simplified | `0x50bb34` | src/crt.c:122 | a zero, infinite, NaN or denormal divisor takes the class table's other |
| `atan2-special` | simplified | `0x50ba97` | src/crt.c:87 | zeros, infinities, NaNs and denormals take other handlers of the class |
| `crt-seh-critsec` | simplified | `0x503784` | src/crt_core.c:211 | the __except — on NT 6+ |
| `crt-watson-context` | simplified | `0x4fbd81` | src/crt_core.c:504 | retail fills the CONTEXT with its own registers / return address; zeros here |
| `crt-plain-defaults` | scaffold | `0x52b47c` | src/crt_core.c:70 | the plain build has no retail image: image_base / the initializer tables / rterrs / |
| `crt-strnicmp` | simplified | `0x4fdf16` | src/crt_ctype.c:426 | the bodies of __ascii_strnicmp / _strnicmp_l rebuilt from the VC9 source, not the asm |
| `crt-locale-defaults` | scaffold | `0x56cd40` | src/crt_locale.c:42 | the plain port build — the defaults only give the refs valid storage; the "C" tables |
| `crt-seh-vec` | simplified | `0x4fb264` | src/crt_mem.c:181 | the __finally — a ctor that throws makes retail destroy the built ones (__ArrayUnwind 0x4fb264); |
| `crt-seh-daz` | simplified | `0x504409` | src/crt_start.c:230 | retail's __except clears the flag when the ldmxcsr faults; every SSE2 CPU this runs on accepts DAZ |
| `crt-fdiv` | hardcode | `0x5025f3` | src/crt_start.c:289 | the fallback answers 0) |
| `crt-seh-start` | simplified | `0x4fc5dd` | src/crt_start.c:599 | the __except(_XcptFilter) around it is not reproduced |
| `crt-seh-image` | simplified | `0x502cd0` | src/crt_start.c:95 | retail's __try (any fault → FALSE) is not reproduced; the headers are retail's (mapped) |
| `crt-stdio-write` | stub | `0x500462` | src/crt_stdio.c:27 | the |
| `crt-cfltcvt` | stub | `0x502546` | src/crt_stdio.c:691 | those bodies are not ported — none is reached by the corpus; the game's |
| `crt-seh-thread` | simplified | `0x4fd2c7` | src/crt_thread.c:48 | retail's __except(_XcptFilter) around the call is not reproduced |
| `crtm-x87` | simplified | `0x4fa9e0` | src/crtm.c:10 | the stubs' x87 branch is not ported (never taken in-game) |
| `actor-tint-range` | simplified | `0x452f47` | src/gactdraw.c:23 | a tint past 3 makes retail read the .rdata after its 4-entry table (rhost |
| `actor-gauge` | stub | `0x452b00` | src/gactdraw.c:25 | the HP gauge's draw is not ported — the port's own build queues its record with a |
| `app-calls` | stub | `0x40a820` | src/gapp.c:145 | the shutdown 0x40a820 (the ini written back, the teardown), SSTP's report 0x4ba4f0 |
| `sstp` | stub | `0x4ba200` | src/gapp.c:15 | SSTP (the "Sakura" scripting bridge: its window 0x4ba200, its address 0x406150) is not |
| `se-translator-port` | stub | `0x4074a0` | src/gapp.c:159 | the port's own build installs no structured-exception translator / crash report |
| `gaudmgr-lock` | stub | `0x52a840` | src/gaudmgr.c:47 | the CRT initializer 0x529d80's InitializeCriticalSection; its atexit |
| `gboot-calls` | stub | `0x406210` | src/gboot.c:101 | Steam's connection state (0x406210), the achievements query (0x4bfc80), the |
| `rc-calls` | stub | `0x4e7ff0` | src/gcache.c:22 | the model loader (0x4e7ff0 / 0x4e7fc0), the path helper 0x4c3c90 and the image |
| `gdamage-calls` | stub | `0x42a260` | src/gdamage.c:45 | a particle's hit start (0x42a260) is not ported — the port's own build starts |
| `dl-calls` | stub | `0x4c1f00` | src/gdata.c:495 | the unpack, the save directory and the clouds are retail's under rhost; the port's |
| `dispatch-calls` | stub | `0x499cb0` | src/gdispatch.c:13 | the demo window's states (0x499cb0 0x499a80), |
| `fxnew-vtables` | stub | `0x429030` | src/geffect.c:36 | free the slot only (0x428110's check and GoParticle's frees not run) |
| `emotion-kind-range` | simplified | `0x48d859` | src/gemotion.c:62 | a kind past 3 makes retail read the .rdata after its tables; |
| `gengine-calls` | stub | `0x4eee40` | src/gengine.c:87 | the EAX listener's init (0x4eee40) and environment (0x4eee90) are not ported — |
| `transition-draw` | stub | `0x442af0` | src/gfade.c:15 | the transition's draw callback is not ported — the port's own build queues |
| `map-change-start` | stub | `0x43dcb0` | src/gfade.c:19 | Steam's rich presence and the change's flags are not ported — the port's own |
| `mkdirs-copy` | simplified | `0x4c7740` | src/gfile.c:268 | a path past 259 characters is truncated — retail's unbounded strcpy |
| `pause-calls` | stub | `0x49ba10` | src/gframe.c:170 | GoWndMain2's constructor and opening (0x49bb60) are not ported — the port's own build |
| `gini-calls` | stub | `0x4093b0` | src/ginifile.c:21 | string::erase (self-assignment only) and the C++ throws are not ported — the |
| `gini-line` | simplified | `0x4c7a00` | src/ginifile.c:850 | retail's 1 KB stack buffer is unchecked (a longer line overruns |
| `gini-str` | simplified | `0x4c8ca0` | src/ginifile.c:980 | _alloca(len + 1) rounded to 16; a trailing '\' with escapes reads past the |
| `diff-mul-range` | simplified | `0x440760` | src/gload.c:139 | a difficulty past 2 makes retail read the floats after the |
| `ctor-unwind` | simplified | `0x43fac0` | src/gload.c:254 | retail's EH frame frees a window's slot if its constructor throws; the |
| `bgm-calls` | stub | `0x4d50a0` | src/gload.c:332 | the music's start is not ported — the port's own build plays nothing (its fade: |
| `bgm-missing` | stub | `0x43dfa0` | src/gload.c:333 | an unknown music throws RuntimeError in retail; the port |
| `gload-calls` | stub | `0x4d54f0` | src/gload.c:41 | the sounds' fade (0x4d54f0) and the texture sweep (0x4dc250) are not ported — the |
| `mapload-calls` | stub | `0x498350` | src/gload.c:54 | the title's and the demos' windows (0x498350 0x498da0 0x499520), the sounds' |
| `aim-bolts` | stub | `0x4afb30` | src/glocus.c:56 | GoXx sub 13's set-up (0x4afb30, 1.4 KB: a bolt's segments) is not ported — under |
| `gminit-calls` | stub | `0x4eddd0` | src/gminit.c:14 | the sound thread's stop (0x4eddd0 → 0x4edd70) and the EAX listener's |
| `static-teardown` | stub | `0x529ed0` | src/gminit.c:512 | the static objects' teardowns these register (.text 0x529ed0 …, run at exit) |
| `wg-vtables` | stub | `0x491640` | src/gmisc.c:41 | the port's GoWndMain2 / GoScript deleting destructors free the slot only (retail's |
| `wg-calls` | stub | `0x4c03c0` | src/gmisc.c:54 | Steam's stat (0x4c03c0) is not ported; the port has no Steam (its presence calls never run); the mirror's release 0x4b9cc0 is not |
| `gmisc2-picks` | stub | `0x499250` | src/gmisc2.c:42 | the mode picker's Catastrophe Mode (0x499250) and Cancel (0x499410) are not |
| `gmisc2-calls` | stub | `0x4df590` | src/gmisc2.c:53 | the message's text object (0x4df590: its texture and DC) is not created — the |
| `mi-calls` | stub | `0x4de640` | src/gmitem.c:27 | the item picture's load 0x4de640 / release 0x4dc450 are not ported — the port's own |
| `ml-tables` | stub | `0x52db58` | src/gmlist.c:1249 | the panels' row tables (.rdata 0x52db58..0x52dd88), the Wing map's records |
| `ml-calls` | stub | `0x43c3d0` | src/gmlist.c:1266 | the save files (0x43ca80 load, 0x43c3d0 save, 0x43c2c0 delete) and the texture cache (0x4de640 / 0x4dc450) are not ported — the port's own build does nothing there |
| `movie-calls` | stub | `0x40bda0` | src/gmovie.c:107 | the credits roll's end (0x40bda0) is not ported — the port's own build ends |
| `gmpanel-calls` | stub | `0x4d56f0` | src/gmpanel.c:30 | the volumes 0x4d56f0 / 0x4d5720 and the save files |
| `profile-legacy` | stub | `0x4f1100` | src/gpath.c:10 | the shell's special folder (SHGetSpecialFolderLocation, the fsetup.dll walk) |
| `platform-galaxy-eh` | simplified | `0x408395` | src/gplatform.c:69 | Galaxy's two calls run in try blocks (the init's catch clears |
| `platform-glue` | stub | `0x4c1510` | src/gplatform.c:7 | the platform-present paths' glue (the stats object 0x4c1510, the achievements |
| `plitem-calls` | stub | `0x4de640` | src/gplitem.c:31 | the banner's image texture (0x4de640: the loader 0x4dccd0, its D3D texture) is not |
| `plstate-calls` | stub | `0x4eee90` | src/gplstate.c:56 | the sound device's environment (0x4eee90) is not ported — the port's own build |
| `popup-vtable` | stub | `0x490120` | src/gpopup.c:12 | frees the slot only (the destructor 0x490120's delete[] of the vertices not run); |
| `exit-script` | stub | `0x490b30` | src/gregion.c:31 | a scripted exit's GoScript (constructor, init 0x490bc0) is not ported — the port's |
| `save-calls` | stub | `0x4c72b0` | src/gsave.c:442 | the save directory 0x4c72b0, the clouds (Steam / Galaxy) and the Win32 calls are |
| `gscr-steam` | stub | `0x4c00d0` | src/gscr_env.c:17 | the achievements' unlock (0x4c00d0: Steam / Galaxy user stats) is not ported — the |
| `scr-obj-calls` | stub | `0x4de640` | src/gscr_obj.c:45 | an image's texture (0x4de640: the loader 0x4dccd0) is not loaded — the port's |
| `scr-obj-calls` | stub | `0x46fb10` | src/gscr_obj.c:48 | the bosses' constructors / set-ups (0x46fb10 0x473180 0x476700 0x478fe0 0x47e8a0 |
| `scene-vtables` | stub | `0x48f1a0` | src/gscr_scene.c:25 | the deleting destructors 0x497b50 / 0x48f1a0 free the slot only (the destructors' |
| `scene-calls` | stub | `0x48f1c0` | src/gscr_scene.c:42 | GoMesh's set-up (0x48f1c0: its model, collision, animation) and GoSkyBox's |
| `scr-sys-calls` | stub | `0x43dcb0` | src/gscr_sys.c:30 | the map change's start (0x43dcb0: the next map, Steam's rich presence) is not |
| `scr-sys-calls` | stub | `0x4c00d0` | src/gscr_sys.c:33 | the achievements' unlock (0x4c00d0: Steam / Galaxy) is not ported — the port's |
| `scr-sys-calls` | stub | `0x40c0c0` | src/gscr_sys.c:36 | the clear record's save (0x40c0c0) is not ported — the port's own build keeps it |
| `scrwin-calls` | stub | `0x49a0f0` | src/gscr_win.c:12 | the message's set-up (0x49a0f0: its text substituted, the text object 0x4df590 and |
| `wndtext-vtable` | stub | `0x49d8c0` | src/gscr_wnd.c:30 | frees the slot only (the destructor 0x49d8c0's release of the text object |
| `dialog-new-calls` | stub | `0x4df590` | src/gscr_wnd.c:42 | GoWndText's text object's texture and DC (0x4df590) are not created — the |
| `scrxx-calls` | stub | `0x4e7f80` | src/gscr_xx.c:26 | the floor shadow's model (0x4e7f80) and the mirror's render target (0x4b9e00: its |
| `script-calls` | stub | `0x490b30` | src/gscript.c:13 | GoScript's constructor and set-up (0x490bf0) are not ported — the port's own |
| `script-missing` | stub | `0x43ea52` | src/gscript.c:18 | a missing script throws RuntimeError in retail (its handler up the stack); |
| `svm-calls` | stub | `0x42e600` | src/gscript_vm.c:818 | the interpreter's two unported callees — 0x42e600 (funcid 278) and Steam / Galaxy's |
| `shop3-calls` | stub | `0x4de640` | src/gshopu.c:47 | the texture cache's load 0x4de640 / release 0x4dc450 and the text object's buffers |
| `crt-atof` | simplified | `0x4fbc08` | src/gtables.c:267 | the linked CRT's atof, not VC9's |
| `tables-calls` | stub | `0x440c00` | src/gtables.c:60 | the scenario data 0x440c00, the scene list 0x4418f0, the BGM table 0x443390, the |
| `update-draws` | stub | `0x437440` | src/gupdate.c:40 | the second HUD record's 0x437440 is not ported — the port's own build queues no |
| `ctor-unwind` | simplified | `0x499520` | src/gwnddemo.c:399 | retail's EH frame frees the slot if GoMesh's constructor throws |
| `demo-calls` | stub | `0x4f87fa` | src/gwnddemo.c:60 | operator new 0x4f87fa (the movie object's block: the movie, gmovie.c, never comes to |
| `dialog-calls` | stub | `0x49a750` | src/gwnddialog.c:19 | the pick (0x49a750: the line's callback; its label's script started by 0x43e070, |
| `dialog-vtable` | stub | `0x49a8c0` | src/gwnddialognew.c:13 | frees the slot only (the destructor 0x49a8c0's release of the 17 text objects |
| `dialog-new-calls` | stub | `0x4df590` | src/gwnddialognew.c:23 | a text object's texture and DC (0x4df590: D3D CreateTexture, its clear |
| `wndproc-calls` | stub | `0x430410` | src/gwndproc.c:19 | the PNG screenshot (Print Screen) and the sound pause 0x4d4a60 are not ported — |
| `wndzzz-calls` | stub | `0x498440` | src/gwndzzz.c:30 | the demo window's map (0x498440) and the time attack's start (0x4989e0) are not |
| `tpick-calls` | stub | `0x499200` | src/gwndzzz.c:371 | the mode picker's picks (0x499200 Standard, 0x499250 Catastrophe, 0x499410 Cancel: |
| `ta-calls` | stub | `0x440b30` | src/gwndzzz.c:49 | the map lookup (0x440b30), the map change's start (0x43dcb0) and the records' file |
| `xx1-calls` | stub | `0x4c03c0` | src/gxx.c:84 | sub 1's Steam / Galaxy stats (0x4c03c0) are not ported — the port's own build keeps |
| `xx26-calls` | stub | `0x4ba010` | src/gxx.c:87 | the mirror's reflection draw (0x4ba010) is not ported — the port's own build clears |
| `proj-caps-range` | simplified | `0x4b409d` | src/gxx17.c:522 | a difficulty past 3 makes retail read the .rdata after its |
| `xx2-ribbon` | stub | `0x4a4dd0` | src/gxx2.c:46 | sub 2's trail draw (0x4a4dd0, 1.6 KB: the ribbon from the ring's points) is not |
| `xxnew-vtable` | stub | `0x4a2a00` | src/gxxnew.c:55 | frees the slot only (the destructor body 0x4a2a00 — sub 1's airborne count, sub 4's |
| `pacer-lag-hook` | stub | `0x4d3bf0` | src/pacer.c:14 | the lag notification is not ported yet |
| `cap-difficulty-range` | simplified | `0x445995` | src/pstats.c:111 | a difficulty outside 0..2 makes retail read unrelated .rdata |
| `price-difficulty-range` | simplified | `0x445973` | src/pstats.c:99 | a difficulty past 2 makes retail read the |
| `models-range` | simplified | `0x4287be` | src/ractor.c:16 | a model id of 200 or more makes retail read past its table |
| `cursor-setup` | stub | `0x434e80` | src/rcursor.c:28 | the window's scale and clip (0x434e80 / 0x434f10) are not ported — the port's own |
| `resolve` | stub | `0x4f17f0` | src/rflush.c:16 | the resolve pass (clear + a second flush 0x4f1330 into |
| `effect-calls` | stub | `0x426e10` | src/rfx.c:387 | an effect's one-time check (0x426e10; its id 0x9B spawns 0x4aaa60, gxxnew.c |
| `input-setup` | stub | `0x4d0670` | src/rinput.c:25 | the devices' creation and the key config (0x4d3e60) are not ported — the port's |
| `save-difficulty-range` | simplified | `0x41d9b1` | src/rmenu.c:141 | a difficulty past 2 makes retail read the |
| `menu-grids` | stub | `0x558738` | src/rmenu.c:18 | the slot grids' initial .data contents (0x558738..0x5598a8: |
| `save-difficulty-range` | simplified | `0x41cc78` | src/rmenu.c:246 | as the save list's |
| `shop-grids` | stub | `0x559960` | src/rshop.c:13 | the shop's counted grids' .data (0x559960..0x559ba0, beside the |
| `sword-table` | stub | `0x558280` | src/rshop.c:18 | the swords' upgrade records (.data: availability, level, STR, cost, |
| `upgrade-texts` | stub | `0x52d568` | src/rshop.c:22 | the upgrade result texts (.rdata game text, never committed; the |
| `rs-filter-range` | simplified | `0x4e1880` | src/rstate.c:124 | TextureFilter >= 9 (a hand-edited ini) makes |
| `rterror-report` | stub | `0x4c4420` | src/rterror.c:19 | retail's catch site in WinMain is not |
| `rs-lights-range` | simplified | `0x4dae80` | src/rxform.c:121 | a light count past the block (retail reads |
| `subst-lone-lead` | simplified | `0x447270` | src/strutil.c:173 | a lead byte last in the string makes retail |
| `crt-atof` | simplified | `0x4fbc08` | src/strutil.c:86 | the linked CRT's atof, not VC9's (differs only where the two |
| `new-handler` | stub | `0x4cfc00` | src/system.c:52 | the port's own build installs no new handler / CRT mode (C++ runtime calls) |
