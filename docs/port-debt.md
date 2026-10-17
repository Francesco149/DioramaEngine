# PORT-DEBT registry

> **DERIVED** by `tools/gen_port_ledger.py` from `PORT-DEBT(tag, kind, retail)` comments in `src/` —
> do not edit. Kinds: `stub` (call boundary wired, body missing), `simplified` (reduced control
> flow), `hardcode` (a constant where retail computes/sources it), `scaffold` (host plumbing with
> no engine counterpart). Retire them; never let one silently cap parity.

**93 open debts** — stub 68, simplified 23, hardcode 0, scaffold 2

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
| `actor-tint-range` | simplified | `0x452f47` | src/gactdraw.c:22 | a tint past 3 makes retail read the .rdata after its 4-entry table (rhost |
| `actor-gauge` | stub | `0x452b00` | src/gactdraw.c:24 | the HP gauge's draw is not ported — the port's own build queues its record with a |
| `actor-shadow` | stub | `0x426b50` | src/gactdraw.c:30 | the blob shadow (0x431990 / 0x4307e0: into a scene triangle list) is not ported — |
| `actor-calls` | stub | `0x44d0e0` | src/gactor.c:31 | state 1's death 0x44d0e0 is not ported — the port's own build's state-1 actors |
| `actpl-calls` | stub | `0x450ad0` | src/gactpl.c:19 | the player state 0x450ad0 and the game over 0x437790 are not ported — the |
| `act-tick-calls` | stub | `0x449c30` | src/gacttick.c:39 | the ripples' random point (0x449c30), the footprints and dust (0x4aae70, |
| `aistep-calls` | stub | `0x4ab970` | src/gaistep.c:24 | the hit reaction's and the death's other effects (0x4ab970, 0x4a87a0, 0x4aaa60) |
| `cast-pairs` | scaffold | `0x4cd460` | src/gcast.c:13 | the list's init (0x800 pairs through new[]) is not ported — the port's own |
| `cast-pairs` | scaffold | `0x4cd460` | src/gcast.c:484 | the contacts' and the skip list's init (0x100 entries each through new[]) |
| `ci-pow` | simplified | `0x4fa9e0` | src/gdamage.c:40 | MSVC's __CIpow (under rhost its SSE2 branch) is not ported — the C library's pow |
| `gdamage-calls` | stub | `0x429a20` | src/gdamage.c:52 | the effects (0x429a20), bursts (0x4a9f90, 0x4a7dd0), blood (0x4aaa60), statuses |
| `dispatch-calls` | stub | `0x491660` | src/gdispatch.c:7 | the interpreter, the demo window's states (0x499cb0 0x499a80), the actors' kind |
| `fxnew-vtables` | stub | `0x429030` | src/geffect.c:34 | free the slot only (0x428110's check and GoParticle's frees not run) |
| `fxnew-calls` | stub | `0x4a12e0` | src/geffect.c:55 | the GoXx objects (0x4958c0, GoXx's constructor 0x4a12e0, the attack area's setup |
| `emotion-kind-range` | simplified | `0x48d859` | src/gemotion.c:62 | a kind past 3 makes retail read the .rdata after its tables; |
| `ci-pow` | simplified | `0x4fa9e0` | src/genemy_c.c:31 | MSVC's __CIpow (under rhost its SSE2 branch __CIpow_pentium4: the CW's low 7 |
| `enemy-d-calls` | stub | `0x4b1fd0` | src/genemy_d.c:22 | the projectiles (GoXx, 0x4b1fd0) are not ported — the port's own build |
| `enemy-e-calls` | stub | `0x4aaa60` | src/genemy_e.c:30 | the blood (0x4aaa60), the actor spawn (0x453e80), GoXx's construction and |
| `enemy-f-calls` | stub | `0x453e80` | src/genemy_f.c:30 | the actor spawn (0x453e80), the projectiles (0x4b1fd0), the particles |
| `transition-draw` | stub | `0x442af0` | src/gfade.c:15 | the transition's draw callback is not ported — the port's own build queues |
| `map-change-start` | stub | `0x43dcb0` | src/gfade.c:19 | Steam's rich presence and the change's flags are not ported — the port's own |
| `pause-calls` | stub | `0x49ba10` | src/gframe.c:170 | GoWndMain2's constructor and opening (0x49bb60) are not ported — the port's own build |
| `frame-calls` | stub | `0x40ae30` | src/gframe.c:97 | the device reset, the lag notice (0x4d3bf0) and the credits roll's update |
| `ghit-calls` | stub | `0x4aaa60` | src/ghit.c:27 | the blood (0x4aaa60) is not ported — the port's own build bleeds nothing |
| `diff-mul-range` | simplified | `0x440760` | src/gload.c:136 | a difficulty past 2 makes retail read the floats after the |
| `ctor-unwind` | simplified | `0x43fac0` | src/gload.c:251 | retail's EH frame frees a window's slot if its constructor throws; the |
| `bgm-calls` | stub | `0x4d50a0` | src/gload.c:329 | the music's fade (0x4d4e30) and start are not ported — the port's own build plays |
| `bgm-missing` | stub | `0x43dfa0` | src/gload.c:330 | an unknown music throws RuntimeError in retail; the port goes on |
| `gload-calls` | stub | `0x4d54f0` | src/gload.c:36 | the sounds' fade (0x4d54f0) and the texture sweep (0x4dc250) are not ported — the |
| `mapload-calls` | stub | `0x43f4a0` | src/gload.c:48 | the player's placement, the title's and the demos' |
| `motion-calls` | stub | `0x4044c0` | src/gmotion.c:25 | the script's object / locus / effect / spawn handlers and the two point effects |
| `rterror-report` | stub | `0x4c3f70` | src/gmotion.c:44 | retail formats the message from E_FAIL (0x80004005) and the text |
| `rterror-report` | stub | `0x4c3f70` | src/gobj.c:40 | retail formats the message from E_OUTOFMEMORY and "capa:%d" |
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
| `xx-calls` | stub | `0x44e990` | src/gxx.c:81 | the spring's 0x44e990 (2: zeroes 0x57a0fc..0x57a108) is not ported — the port's |
| `xx1-calls` | stub | `0x4a80b0` | src/gxx.c:84 | sub 1's sparkles (0x4a80b0), bounce drops (0x4aace0), Catastrophe use (0x446590) |
| `xx26-calls` | stub | `0x4ba010` | src/gxx.c:90 | the mirror's reflection draw (0x4ba010) and its two set-ups (0x431990, 0x4307e0) |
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
| `gamma-pow` | simplified | `0x4fa9e0` | src/rdevice.c:285 | the C library's pow, not MSVC's __CIpow (its x87 fyl2x / |
| `rterror-report` | stub | `0x4c3f70` | src/rdevice.c:356 | retail formats the message with the status code (300-byte buffer) |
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
| `ci-acos` | simplified | `0x4fa710` | src/rview.c:20 | MSVC's __CIacos / __CIatan (under rhost their SSE2 branches) are not ported — |
| `rterror-report` | stub | `0x4c3f70` | src/rwndtext.c:96 | retail formats the message from the status code |
| `rs-lights-range` | simplified | `0x4dae80` | src/rxform.c:117 | a light count past the block (retail reads |
| `subst-lone-lead` | simplified | `0x447270` | src/strutil.c:172 | a lead byte last in the string makes retail |
| `crt-atof` | simplified | `0x4fbc08` | src/strutil.c:85 | the linked CRT's atof, not VC9's (differs only where the two |
| `cpu-detect` | stub | `0x4ed790` | src/system.c:102 | CPUID feature detection (and whatever it selects) |
| `new-handler` | stub | `0x4cfc00` | src/system.c:111 | _set_new_handler / invalid-parameter handler |
| `disk-info` | stub | `0x4cfcf0` | src/system.c:112 | GetDiskFreeSpaceA / GetDriveTypeA of the exe's drive |
