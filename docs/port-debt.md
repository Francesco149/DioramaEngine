# PORT-DEBT registry

> **DERIVED** by `tools/gen_port_ledger.py` from `PORT-DEBT(tag, kind, retail)` comments in `src/` —
> do not edit. Kinds: `stub` (call boundary wired, body missing), `simplified` (reduced control
> flow), `hardcode` (a constant where retail computes/sources it), `scaffold` (host plumbing with
> no engine counterpart). Retire them; never let one silently cap parity.

**92 open debts** — stub 70, simplified 20, hardcode 0, scaffold 2

| tag | kind | retail | where | what's missing |
|---|---|---|---|---|
| `rterror-report` | stub | `0x4c3f70` | src/ani.c:51 | retail formats the message from the status code and the |
| `activate-side-effects` | stub | `0x408720` | src/app.c:102 | working-set sizes, sound pause/resume |
| `wndproc` | simplified | `0x408820` | src/app.c:127 | WM_MOVE (0x4cf230), WM_SETCURSOR, WM_NCMOUSEMOVE, |
| `subsys` | stub | `0x4cff00` | src/app.c:189 | DInput (0x4d0670), OS version (0x4d3e60), DSound (0x4d6570), |
| `engine-config` | simplified | `0x406960` | src/app.c:209 | audio / input config blocks, key assignments, priority + affinity |
| `profile-dir` | simplified | `0x4d8b40` | src/app.c:225 | Win9x / pre-Vista branches (fsetup.dll, |
| `engine-ini` | simplified | `0x4068e0` | src/app.c:265 | SSTPEnable, HighResoText |
| `app-init` | stub | `0x40a320` | src/app.c:279 | command line (0x406270), the object pools (0x4347d0, gobj.h), |
| `mode-switch` | stub | `0x40ae30` | src/app.c:313 | windowed ↔ fullscreen device reset |
| `post-init` | stub | `0x40ad10` | src/app.c:329 |  |
| `shutdown` | stub | `0x40a820` | src/app.c:334 | ini write-back, subsystem teardown |
| `se-translator` | stub | `0x4074a0` | src/app.c:360 | structured-exception → C++ translation + crash report |
| `fmod-special` | simplified | `0x50bb34` | src/crt.c:122 | a zero, infinite, NaN or denormal divisor takes the class table's other |
| `atan2-special` | simplified | `0x50ba97` | src/crt.c:87 | zeros, infinities, NaNs and denormals take other handlers of the class |
| `crtm-x87` | simplified | `0x4fa9e0` | src/crtm.c:10 | the stubs' x87 branch is not ported (never taken in-game) |
| `actor-tint-range` | simplified | `0x452f47` | src/gactdraw.c:23 | a tint past 3 makes retail read the .rdata after its 4-entry table (rhost |
| `actor-gauge` | stub | `0x452b00` | src/gactdraw.c:25 | the HP gauge's draw is not ported — the port's own build queues its record with a |
| `rterror-report` | stub | `0x4c3f70` | src/gactnew.c:183 | retail formats the message from E_FAIL (0x80004005) and the .aso's name |
| `rterror-report` | stub | `0x4c3f70` | src/gactnew.c:638 | retail formats the message from the status code and the name (300 bytes) |
| `actnew-calls` | stub | `0x4d3c40` | src/gactnew.c:91 | the cursor's placement on screen (0x4d3c40: the input slots' cursor and |
| `cast-pairs` | scaffold | `0x4cd460` | src/gcast.c:13 | the list's init (0x800 pairs through new[]) is not ported — the port's own |
| `cast-pairs` | scaffold | `0x4cd460` | src/gcast.c:484 | the contacts' and the skip list's init (0x100 entries each through new[]) |
| `gdamage-calls` | stub | `0x42a260` | src/gdamage.c:45 | a particle's hit start (0x42a260) is not ported — the port's own build starts |
| `dispatch-calls` | stub | `0x491660` | src/gdispatch.c:9 | the interpreter (0x491660), the demo window's states (0x499cb0 0x499a80), |
| `fxnew-vtables` | stub | `0x429030` | src/geffect.c:35 | free the slot only (0x428110's check and GoParticle's frees not run) |
| `fxnew-calls` | stub | `0x4958c0` | src/geffect.c:58 | the GoXx of ids 110 / 200 (0x4958c0) is not ported — the port's own build makes |
| `emotion-kind-range` | simplified | `0x48d859` | src/gemotion.c:62 | a kind past 3 makes retail read the .rdata after its tables; |
| `enemy-f-calls` | stub | `0x41fdc0` | src/genemy_f.c:32 | the throw's aim (0x41fdc0: __CIasin) and the vector turn (0x41f8a0: __CIacos) |
| `transition-draw` | stub | `0x442af0` | src/gfade.c:15 | the transition's draw callback is not ported — the port's own build queues |
| `map-change-start` | stub | `0x43dcb0` | src/gfade.c:19 | Steam's rich presence and the change's flags are not ported — the port's own |
| `pause-calls` | stub | `0x49ba10` | src/gframe.c:170 | GoWndMain2's constructor and opening (0x49bb60) are not ported — the port's own build |
| `frame-calls` | stub | `0x40ae30` | src/gframe.c:97 | the device reset, the lag notice (0x4d3bf0) and the credits roll's update |
| `diff-mul-range` | simplified | `0x440760` | src/gload.c:138 | a difficulty past 2 makes retail read the floats after the |
| `ctor-unwind` | simplified | `0x43fac0` | src/gload.c:253 | retail's EH frame frees a window's slot if its constructor throws; the |
| `bgm-calls` | stub | `0x4d50a0` | src/gload.c:331 | the music's fade (0x4d4e30) and start are not ported — the port's own build plays |
| `bgm-missing` | stub | `0x43dfa0` | src/gload.c:332 | an unknown music throws RuntimeError in retail; the port goes on |
| `gload-calls` | stub | `0x4d54f0` | src/gload.c:40 | the sounds' fade (0x4d54f0) and the texture sweep (0x4dc250) are not ported — the |
| `mapload-calls` | stub | `0x498350` | src/gload.c:53 | the title's and the demos' windows (0x498350 0x498da0 0x499520), the sounds' |
| `aim-bolts` | stub | `0x4afb30` | src/glocus.c:56 | GoXx sub 13's set-up (0x4afb30, 1.4 KB: a bolt's segments) is not ported — under |
| `rterror-report` | stub | `0x4c3f70` | src/gmotion.c:45 | retail formats the message from E_FAIL (0x80004005) and the text |
| `rterror-report` | stub | `0x4c3f70` | src/gobj.c:40 | retail formats the message from E_OUTOFMEMORY and "capa:%d" |
| `plitem-calls` | stub | `0x4de640` | src/gplitem.c:31 | the banner's image texture (0x4de640: the loader 0x4dccd0, its D3D texture) is not |
| `rterror-report` | stub | `0x4c3f70` | src/gplstate.c:114 | retail formats the message from the status code and the archive's name |
| `plstate-calls` | stub | `0x4eee90` | src/gplstate.c:56 | the sound device's environment (0x4eee90) is not ported — the port's own build |
| `popup-vtable` | stub | `0x490120` | src/gpopup.c:12 | frees the slot only (the destructor 0x490120's delete[] of the vertices not run); |
| `exit-script` | stub | `0x490b30` | src/gregion.c:30 | a scripted exit's GoScript (constructor, init 0x490bc0, start 0x491020) is not |
| `gscr-steam` | stub | `0x4c00d0` | src/gscr_env.c:17 | the achievements' unlock (0x4c00d0: Steam / Galaxy user stats) is not ported — the |
| `scene-vtables` | stub | `0x48f1a0` | src/gscr_scene.c:25 | the deleting destructors 0x497b50 / 0x48f1a0 free the slot only (the destructors' |
| `rterror-report` | stub | `0x4c3f70` | src/gscr_scene.c:362 | retail formats the message from the status code and the name |
| `scene-calls` | stub | `0x48f1c0` | src/gscr_scene.c:42 | GoMesh's set-up (0x48f1c0: its model, collision, animation) and GoSkyBox's |
| `scrwin-calls` | stub | `0x49a0f0` | src/gscr_win.c:11 | the message's set-up (0x49a0f0: its text substituted, the text object 0x4df590 and |
| `scrxx-calls` | stub | `0x4e7f80` | src/gscr_xx.c:26 | the floor shadow's model (0x4e7f80) and the mirror's render target (0x4b9e00: its |
| `script-calls` | stub | `0x490b30` | src/gscript.c:12 | GoScript's constructor, set-up (0x490bf0) and interpreter (0x491660) are not |
| `script-missing` | stub | `0x43ea52` | src/gscript.c:17 | a missing script throws RuntimeError in retail (its handler up the stack); |
| `update-draws` | stub | `0x437f50` | src/gupdate.c:33 | the lantern's draw and the second HUD record's 0x437440 are not ported — the |
| `update-calls` | stub | `0x4a0a20` | src/gupdate.c:40 | the time attack's start (0x4a0a20) is not ported — the port's own build calls |
| `particle-calls` | stub | `0x48fe50` | src/gupdate.c:532 | 0x48fe50 (+0x250, a whole sub-step) is not ported — the port's own build skips |
| `wnd-calls` | stub | `0x49bd50` | src/gwnd.c:16 | the main menu's and the shop's steps (0x49d0a0) are not ported — the port's own |
| `dialog-calls` | stub | `0x49a750` | src/gwnddialog.c:19 | the pick (0x49a750: the line's callback; its label's script started by 0x43e070, |
| `rterror-report` | stub | `0x4c3f70` | src/gwnddialognew.c:129 | retail formats the message from the status code alone (300-byte |
| `dialog-vtable` | stub | `0x49a8c0` | src/gwnddialognew.c:13 | frees the slot only (the destructor 0x49a8c0's release of the 17 text objects |
| `dialog-new-calls` | stub | `0x4df590` | src/gwnddialognew.c:23 | a text object's texture and DC (0x4df590: D3D CreateTexture, its clear |
| `xx1-calls` | stub | `0x4c03c0` | src/gxx.c:84 | sub 1's Steam / Galaxy stats (0x4c03c0) are not ported — the port's own build keeps |
| `xx26-calls` | stub | `0x4ba010` | src/gxx.c:87 | the mirror's reflection draw (0x4ba010) is not ported — the port's own build clears |
| `xxnew-vtable` | stub | `0x4a2a00` | src/gxxnew.c:55 | frees the slot only (the destructor body 0x4a2a00 — sub 1's airborne count, sub 4's |
| `rterror-report` | stub | `0x4c3f70` | src/nnk.c:139 | retail first formats the message together |
| `pacer-lag-hook` | stub | `0x4d3bf0` | src/pacer.c:14 | the lag notification is not ported yet |
| `cap-difficulty-range` | simplified | `0x445995` | src/pstats.c:111 | a difficulty outside 0..2 makes retail read unrelated .rdata |
| `price-difficulty-range` | simplified | `0x445973` | src/pstats.c:99 | a difficulty past 2 makes retail read the |
| `models-range` | simplified | `0x4287be` | src/ractor.c:16 | a model id of 200 or more makes retail read past its table |
| `cursor-setup` | stub | `0x434f80` | src/rcursor.c:28 | the object's static constructor (the 40 × 40 rect, the clip −48, −48, 736, 576) |
| `rterror-report` | stub | `0x4c3f70` | src/rdevice.c:355 | retail formats the message with the status code (300-byte buffer) |
| `resolve` | stub | `0x4f17f0` | src/rflush.c:16 | the resolve pass (clear + a second flush 0x4f1330 into |
| `effect-calls` | stub | `0x426e10` | src/rfx.c:387 | an effect's one-time check (0x426e10; its id 0x9B spawns 0x4aaa60, gxxnew.c |
| `input-setup` | stub | `0x4d0670` | src/rinput.c:25 | the devices' creation and the key config (0x4d3e60) are not ported — the port's |
| `save-difficulty-range` | simplified | `0x41d9b1` | src/rmenu.c:141 | a difficulty past 2 makes retail read the |
| `menu-grids` | stub | `0x558738` | src/rmenu.c:18 | the slot grids' initial .data contents (0x558738..0x5598a8: |
| `save-difficulty-range` | simplified | `0x41cc78` | src/rmenu.c:246 | as the save list's |
| `rterror-report` | stub | `0x4c3f70` | src/rshader.c:181 | retail formats the message from the status |
| `shop-grids` | stub | `0x559960` | src/rshop.c:13 | the shop's counted grids' .data (0x559960..0x559ba0, beside the |
| `sword-table` | stub | `0x558280` | src/rshop.c:18 | the swords' upgrade records (.data: availability, level, STR, cost, |
| `upgrade-texts` | stub | `0x52d568` | src/rshop.c:22 | the upgrade result texts (.rdata game text, never committed; the |
| `rs-filter-range` | simplified | `0x4e1880` | src/rstate.c:124 | TextureFilter >= 9 (a hand-edited ini) makes |
| `rterror-report` | stub | `0x4c4420` | src/rterror.c:13 | retail's catch site in WinMain is not |
| `title-extra` | stub | `0x49f300` | src/rtitle.c:21 | the title's second overlay (4.7 KB) is not ported; the port draws |
| `rterror-report` | stub | `0x4c3f70` | src/rwndtext.c:96 | retail formats the message from the status code |
| `rs-lights-range` | simplified | `0x4dae80` | src/rxform.c:117 | a light count past the block (retail reads |
| `subst-lone-lead` | simplified | `0x447270` | src/strutil.c:172 | a lead byte last in the string makes retail |
| `crt-atof` | simplified | `0x4fbc08` | src/strutil.c:85 | the linked CRT's atof, not VC9's (differs only where the two |
| `cpu-detect` | stub | `0x4ed790` | src/system.c:102 | CPUID feature detection (and whatever it selects) |
| `new-handler` | stub | `0x4cfc00` | src/system.c:111 | _set_new_handler / invalid-parameter handler |
| `disk-info` | stub | `0x4cfcf0` | src/system.c:112 | GetDiskFreeSpaceA / GetDriveTypeA of the exe's drive |
