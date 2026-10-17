# PORT-DEBT registry

> **DERIVED** by `tools/gen_port_ledger.py` from `PORT-DEBT(tag, kind, retail)` comments in `src/` —
> do not edit. Kinds: `stub` (call boundary wired, body missing), `simplified` (reduced control
> flow), `hardcode` (a constant where retail computes/sources it), `scaffold` (host plumbing with
> no engine counterpart). Retire them; never let one silently cap parity.

**88 open debts** — stub 66, simplified 20, hardcode 0, scaffold 2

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
| `actpl-calls` | stub | `0x437790` | src/gactpl.c:27 | the game over 0x437790 is not ported — the port's own build's player never sees it |
| `act-tick-calls` | stub | `0x440b30` | src/gacttick.c:44 | the map lookup (0x440b30) is not ported — the port's own build finds no map |
| `aistep-calls` | stub | `0x437790` | src/gaistep.c:25 | a boss's ending (0x437790) is not ported — the port's own build skips it |
| `cast-pairs` | scaffold | `0x4cd460` | src/gcast.c:13 | the list's init (0x800 pairs through new[]) is not ported — the port's own |
| `cast-pairs` | scaffold | `0x4cd460` | src/gcast.c:484 | the contacts' and the skip list's init (0x100 entries each through new[]) |
| `gdamage-calls` | stub | `0x429a20` | src/gdamage.c:42 | the effects (0x429a20), statuses (0x44f620), the revival (0x44ef90), GoPopup |
| `dispatch-calls` | stub | `0x491660` | src/gdispatch.c:7 | the interpreter, the demo window's states (0x499cb0 0x499a80), the actors' kind |
| `fxnew-vtables` | stub | `0x429030` | src/geffect.c:35 | free the slot only (0x428110's check and GoParticle's frees not run) |
| `fxnew-calls` | stub | `0x4958c0` | src/geffect.c:58 | the GoXx of ids 110 / 200 (0x4958c0) is not ported — the port's own build makes |
| `emotion-kind-range` | simplified | `0x48d859` | src/gemotion.c:62 | a kind past 3 makes retail read the .rdata after its tables; |
| `enemy-e-calls` | stub | `0x453e80` | src/genemy_e.c:32 | the actor spawn (0x453e80) is not ported — the port's own build spawns no |
| `enemy-f-calls` | stub | `0x453e80` | src/genemy_f.c:31 | the actor spawn (0x453e80), the throw's aim (0x41fdc0: __CIasin) and the |
| `transition-draw` | stub | `0x442af0` | src/gfade.c:15 | the transition's draw callback is not ported — the port's own build queues |
| `map-change-start` | stub | `0x43dcb0` | src/gfade.c:19 | Steam's rich presence and the change's flags are not ported — the port's own |
| `pause-calls` | stub | `0x49ba10` | src/gframe.c:170 | GoWndMain2's constructor and opening (0x49bb60) are not ported — the port's own build |
| `frame-calls` | stub | `0x40ae30` | src/gframe.c:97 | the device reset, the lag notice (0x4d3bf0) and the credits roll's update |
| `diff-mul-range` | simplified | `0x440760` | src/gload.c:137 | a difficulty past 2 makes retail read the floats after the |
| `ctor-unwind` | simplified | `0x43fac0` | src/gload.c:252 | retail's EH frame frees a window's slot if its constructor throws; the |
| `bgm-calls` | stub | `0x4d50a0` | src/gload.c:330 | the music's fade (0x4d4e30) and start are not ported — the port's own build plays |
| `bgm-missing` | stub | `0x43dfa0` | src/gload.c:331 | an unknown music throws RuntimeError in retail; the port goes on |
| `gload-calls` | stub | `0x4d54f0` | src/gload.c:37 | the sounds' fade (0x4d54f0) and the texture sweep (0x4dc250) are not ported — the |
| `mapload-calls` | stub | `0x43f4a0` | src/gload.c:50 | the player's placement, the title's and the demos' |
| `motion-calls` | stub | `0x4044c0` | src/gmotion.c:32 | the script's object / locus / effect / spawn handlers (0x4044c0, 0x44fb50, |
| `rterror-report` | stub | `0x4c3f70` | src/gmotion.c:48 | retail formats the message from E_FAIL (0x80004005) and the text |
| `rterror-report` | stub | `0x4c3f70` | src/gobj.c:40 | retail formats the message from E_OUTOFMEMORY and "capa:%d" |
| `rterror-report` | stub | `0x4c3f70` | src/gplstate.c:116 | retail formats the message from the status code and the archive's name |
| `plstate-calls` | stub | `0x446590` | src/gplstate.c:53 | an item's use (0x446590), a status inflicted (0x44f620), the revival (0x44ef90), |
| `listener` | stub | `0x4d67c0` | src/gregion.c:18 | the 3D sound's listener (DirectSound) is not ported — the port's own build sets |
| `exit-script` | stub | `0x490b30` | src/gregion.c:31 | a scripted exit's GoScript (constructor, init 0x490bc0, start 0x491020) is not |
| `script-calls` | stub | `0x490b30` | src/gscript.c:12 | GoScript's constructor, set-up (0x490bf0) and interpreter (0x491660) are not |
| `script-missing` | stub | `0x43ea52` | src/gscript.c:17 | a missing script throws RuntimeError in retail (its handler up the stack); |
| `update-draws` | stub | `0x437f50` | src/gupdate.c:31 | the lantern's draw and the second HUD record's 0x437440 are not ported — the |
| `update-calls` | stub | `0x4a0a20` | src/gupdate.c:38 | the time attack's start and the objects' virtual updates are not ported — the port's own build calls nothing there |
| `mesh-calls` | stub | `0x4e8850` | src/gupdate.c:429 | a mesh's animation step and pose (0x4e8a00) and its records' draw (0x48f050) are |
| `particle-calls` | stub | `0x42a760` | src/gupdate.c:523 | the particles' step (8 KB), 0x48fe50 and the attack's hit test (0x46f0a0) are |
| `wnd-calls` | stub | `0x49bd50` | src/gwnd.c:16 | the main menu's and the shop's steps (0x49d0a0) are not ported — the port's own |
| `dialog-calls` | stub | `0x49a750` | src/gwnddialog.c:19 | the pick (the line's callback, its label's script 0x43e070) is not ported — the |
| `xx-calls` | stub | `0x44e990` | src/gxx.c:83 | the spring's 0x44e990 (2: zeroes 0x57a0fc..0x57a108) is not ported — the port's |
| `xx1-calls` | stub | `0x446590` | src/gxx.c:86 | sub 1's Catastrophe use (0x446590) and the Steam / Galaxy stats (0x4c03c0) are not |
| `xx26-calls` | stub | `0x4ba010` | src/gxx.c:90 | the mirror's reflection draw (0x4ba010) is not ported — the port's own build clears |
| `xxnew-vtable` | stub | `0x4a2a00` | src/gxxnew.c:45 | frees the slot only (the destructor body 0x4a2a00 — sub 1's airborne count, sub 4's |
| `xxnew-tris` | stub | `0x4a2dd0` | src/gxxnew.c:52 | the decal's per-mesh triangle callback (clips the leaves' triangles into the block) |
| `xxnew-calls` | stub | `0x4b1a10` | src/gxxnew.c:68 | the projectile's set-up (0x4b1a10) and the decal's mesh query (0x48ece0 → the |
| `rterror-report` | stub | `0x4c3f70` | src/nnk.c:139 | retail first formats the message together |
| `pacer-lag-hook` | stub | `0x4d3bf0` | src/pacer.c:14 | the lag notification is not ported yet |
| `cap-difficulty-range` | simplified | `0x445995` | src/pstats.c:110 | a difficulty outside 0..2 makes retail read unrelated .rdata |
| `psupdate-calls` | stub | `0x490520` | src/pstats.c:127 | the level-up's popup (0x490520 0x4901f0) is not ported — the port's own |
| `price-difficulty-range` | simplified | `0x445973` | src/pstats.c:98 | a difficulty past 2 makes retail read the |
| `models-range` | simplified | `0x4287be` | src/ractor.c:16 | a model id of 200 or more makes retail read past its table |
| `cursor-setup` | stub | `0x434f80` | src/rcursor.c:28 | the object's static constructor (the 40 × 40 rect, the clip −48, −48, 736, 576) |
| `rterror-report` | stub | `0x4c3f70` | src/rdevice.c:355 | retail formats the message with the status code (300-byte buffer) |
| `resolve` | stub | `0x4f17f0` | src/rflush.c:16 | the resolve pass (clear + a second flush 0x4f1330 into |
| `effect-calls` | stub | `0x426e10` | src/rfx.c:387 | an effect's one-time check (its id 0x9B spawns 0x4aaa60) is not ported — the |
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
