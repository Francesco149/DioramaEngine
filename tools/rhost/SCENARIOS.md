# Scenarios — `tests/scenarios/<name>/trace.jsonl` (Felghana: `tests/scenarios-ysf/`)

A scenario = a start profile + an input trace + the end it must reach (`expected.json`). This page: every line a trace may hold, the virtual
pad, users and code pages, variants, profiles. Recording and filing one: `README.md` §Everyday.

```
# comments
{"meta": {"edition": "dx9"}}                 optional
{"savefile": "@scenario:field-combat"}       optional: the run starts with this AppData profile (below);
                                             "@fresh" (default) | "@scenario:NAME" | a path relative to the
                                             trace (a FALCOM\ys6_win tree or .tar.gz)
{"inputs": "@scenario:field-combat"}         a VARIANT: NAME's input lines (and NAME's start, unless a
                                             savefile is given: then NAME's save_patch / profile_copy / ini come along,
                                             the variant's own on top — rhost.py start_header) — no input lines of its own
{"ini": {"renderer": {"BackBufferWidth": 1280}}}   overrides in the run's ys6_win.ini (section "" = top)
{"cmdline": "\"C:\\Program Files (x86)\\…\\ys6_win_dx9.exe\" -R1"}   the game's own command line (GetCommandLineA;
                                             rhost --cmdline-hex, cp1252 bytes); default "\"<gamedir>\\ys6_win_dx9.exe\""
{"frame": 620, "keys": [28]}                 from frame 620 on (620 Presents done), exactly DIK 0x1c is held
{"frame": 624, "keys": []}                   …released
{"gamepad": {"count": 1, "axes": 6, "ff": 2, "buttons": 12, "povs": 1, "driven": 0}}   the run has virtual game pad(s)
                                             (rh_dinput.c; every field optional, these the defaults); none = no pad
{"frame": 700, "pad": {"x": 0, "y": -1024, "pov": -1, "buttons": [1]}}   the driven pad's LEVEL from frame 700 on:
                                             axes x y z rx ry rz in −1024..1024 (retail's range), pov hundredths of a
                                             degree (−1 centred; a list = POVs 0..3), buttons = the ini's "Button N"
{"frame": 700, "mouse": {"x": 50, "y": 136, "buttons": [0], "wheel": 1}}   the virtual mouse from frame 700 on: x y
                                             (client pixels, from retail's own origin 0x5daba8 — any window position) and
                                             buttons 0..3 held are LEVELS (a field left out keeps its level); wheel = notches
                                             at that frame only (WM_MOUSEWHEEL posted + DIMOUSESTATE lZ). GetCursorPos and
                                             the DInput mouse (motion since the last read) follow it; no mouse line = the
                                             fixed mouse (0, 0; zero state) of every older trace. rd sessions don't drive it
                                             Aiming at 640×480 (measured on the farm, pictures): the game's cursor lands near (1.15 x, 1.2 y) and hit tests take
                                             cursor − 16: to hit the screen's (X, Y) write ((X+16)/1.15, (Y+16)/1.2). `farm.py scen N --real --shot-at F` shows it
{"frame": 1500, "device_lost": 3}            after frame 1500's Present the device is lost: TestCooperativeLevel answers
                                             DEVICELOST 3 times, then DEVICENOTRESET until retail's Reset (0x40ae90 →
                                             0x40ae30 → 0x4d8560); real device and headless alike, no frame passes
{"frame": 1500, "blur": 4}                   after frame 1500's Present the window loses the focus (WM_ACTIVATEAPP 0
                                             posted: 0x408720 pauses); 4 WaitMessage calls later it comes back (WM_ACTIVATEAPP
                                             1: trim, the device reset, resume). device_lost / blur lines are a variant's own
                                             (header lines, kept with `"inputs"`)
{"frame": 1500, "post": "alt-enter"}         after frame 1500's Present the window gets what a player's window handling sends:
                                             alt-enter (windowed ↔ fullscreen + the reset), maximize, restore, close (the
                                             close box / Alt+F4: the run ends as retail quits), sizemove, setcursor-client, … (rhost.c kPost)
{"user": {"name": "山田ソフト表", "acp": 932}}  the Windows user name (the known folder <game>\appdata\<name>, GetUserNameA)
                                             and the ANSI code page retail sees (rhost --user-hex / --acp: rh_files.c)
{"frame": 1500, "poke": "579c2c=2"}          after frame 1500's Present retail's dword at that VA is set: a state the play did not
                                             make, as {"save_patch"} mid-play (579c2c: the difficulty). Say so in the scenario's comment
                                             "*578a80+d8=V": the dword at +0xd8 of the object 0x578a80 points at (players[0], wherever
                                             it was allocated); nothing poked while the pointer is not one into the heaps
{"frame": 600, "fps": 144}                   from frame 600 on a Present lasts 1/144 s on the virtual clock (default 60, 1..1000):
                                             another display or a slower machine. Retail's pacer deals steps of 60 / fps — partial
                                             ones above 60 (actors think every 60th only), several per Present below. Inputs stay
                                             keyed on Presents: scale a 60 fps play's frame numbers by fps / 60 to keep it
{"running": "window"}                        the game is running already: 0x40a530 finds its window ("iconic": minimized → restored) or
                                             only its mutex ("mutex") and quits
{"msgbox": 2}                                what MessageBoxA answers (default 1 = IDOK, 2 = IDCANCEL: the close asked while inactive)
{"numlock": 1}                               NumLock is on at the start (default off; DIK 0x45 toggles it): a numpad digit
                                             (Shift up) then posts WM_KEYDOWN VK_NUMPADn → 0x407690's keybd_events, which turn
                                             it off; F1 always posts its WM_KEYDOWN (Shift + F1: the FPS readout 0x5676ae)
                                             Function keys are DIKs in "keys" like any other: F1 0x3b, F2..F5 0x3c..0x3f, F11 0x57, F12 0x58. A
                                             Felghana run posts those WM_KEYDOWNs too (0x408c70: F2..F5 cheats, F11 / F12 the quick
                                             save), so its trace needs no line of its own: {"frame": 850, "keys": [60]} = F2 down
{"headless": true}                           no real device (rh_dev.c): for a start that goes fullscreen
{"common": {"BaseDir": "\"../dx9\""}}         the run's common.ini = the game's with these keys (the overlay serves it)
{"profile_copy": {"recordc.ta": "record.ta"}}   files copied inside the staged FALCOM\ys6_win before the run
{"save_patch": {"ys6_35.nacci": {"difficulty": 1}}}   a staged start save's fields rewritten (tools/formats/nacci.py:
                                             difficulty 0 Normal / 1 Hard / 2 Nightmare, catastrophe; both CRCs redone, the
                                             file's own seeds); rd: `rd new R --save-patch ys6_NN.nacci:FIELD=V`
{"missing": ["release\\music\\bgmdef.txt"]}  game files absent for the run (rhost --missing, rh_files.c): opens / attribute
                                             queries / a LoadLibraryA that would find them in the game dir fail
{"sstp_host": true}                          a virtual SSTP host (rhost --sstp-host, rhost.c): the mutex "sakura", WSOCK32's
                                             ordinals answered in-process (127.0.0.1:9801 accepts, "SSTP/1.4 200 OK")
```
**The outbox (2026-11-30):** what retail sends out of the process lands in `<run>\outbox\` — `messagebox.txt` (a
MessageBoxA's caption, text, type), `createprocess.txt` (a refused start: the crash reporter's `config.exe -o -v"…"`),
`sstp.txt` (the SSTP request bytes) — and its file hashes are a scenario's `"outbox"` (expected.json; `null` when nothing was
sent: every scenario but the error paths). The error paths (`error-bgmdef`, `error-bgmdef-sstp`, `error-vorbisfile`,
`error-cmdline`): a RuntimeError at start-up through app_main's catch (src/rterror.h RT_TRY: an SEH registration in
retail's own slot of 0x40aa50's frame, rh_gapp.inc `rt_slot_amain`; the hook / gate nesting put back on the catch).
A `{"common"}` with `UserProfileHere` = 1 adds `--profile-here`: rh_files.c moves the staged `appdata\FALCOM\ys6_win` to
`user\<GetUserName>\` (`rhost`, or the `{"user"}` name) — where 0x4c72b0 looks with the flag — and back at the end, so the end
profile is fetched and hashed as always (`profile-here`, `profile-here-sjis`).
A LEVEL format (sticky until the next line) of DirectInput scancodes keyed on the Present
count — the siblings' schema. `rhost.py record` writes the same format.

**The virtual game pad (2026-11-30):** only a trace with a `{"gamepad"}` line has one (a variant inherits its base's
unless it has its own): EnumDevices(GAMECTRL) calls retail's 0x4d0420 per pad with a fixed instance; the device answers
GetCapabilities (gamepad, force feedback when `ff` > 0), EnumObjects (axes in DIJOYSTATE order, the first `ff` FF
actuators; POVs; buttons), DIPROP_RANGE per axis (default 0..65535; retail sets −1024..1024; the trace's −1024..1024 are
mapped onto it), Acquire / Unacquire as a state (Poll / GetDeviceState answer DIERR_NOTACQUIRED while unacquired:
retail acquires only after its rumble effects were made, so `ff: 0` runs input_pad 0x4d0940's re-acquire), GetDeviceState
= DIJOYSTATE (0x50) of the frame's level, CreateEffect (ff > 0: a counted fake effect; else DIERR_UNSUPPORTED). The run's
log: `dinput: pad enumerated=… GetDeviceState=… not-acquired=…; effects made=… start=… stop=…` (`--log-input`: each level
change, each rumble start). rd sessions replaying a pad scenario get its pad (the first session only: a restart replays
the rd movie, keys only); rd commands cannot drive it. Scenarios `pad-play` (field-menus converted: stick + hat +
buttons, a fight in map 23 driven by rd and converted), `pad-play-ini` (DeadZone / RunWalkThreshold / PadAnalog /
ForceFeedback / GamePadID / DoubleClickFrame changed, two pads without force feedback).

**A user name / code page (2026-11-30):** `{"user": {"name", "acp"}}` — the shell's known folder is
`<game>\appdata\<name>` (UTF-16); retail's own WideCharToMultiByte(CP_ACP) (0x4f1050) makes the A path in the code page
`acp` (rhost.c overrides GetACP / GetOEMCP and every CP_ACP / CP_THREAD_ACP conversion: the CRT start-up builds its mbctype
from it), the overlay takes each A path back to UTF-16 in that code page and calls the W function on the real file system
(the run dir holds the name's real directory; the staged appdata\FALCOM is moved under it at start and back at the end).
A name the code page cannot hold comes out as '?' and Windows rejects the path (123), as it would on such a box. Scenarios
`profile-sjis` (932, 山田ソフト表: ソ / 表 end in a 0x5C byte), `profile-latin1` (1252, Jörg Ñúñez), `profile-sjis-1252`
(1252, the Japanese name: no profile, defaults = fullscreen → `{"headless": true}`). `basedir` (common.ini BaseDir),
`ta-records-cata` / `long-game-title-cata` (Catastrophe's record files at boot, `{"profile_copy"}`).

**Variants (2026-10-15)** replay a scenario's input under another config: `field-combat-720p` (1280×720)
and `field-combat-5x4` (1280×1024) run the virtual-640×480 screen scale and the 4:3 fit, which 640×480
never does. Retail's play is NOT resolution-independent: the RNG position drifts between frames 6000
and 6600 (+3 draws at 720p, −1 at 5:4) and the plays part ways later (by frame 26,000 Adol is elsewhere)
— each variant is its own deterministic play (`det -n 2 --d3d` PASS), blessed separately.

**Recording under another config (2026-10-15):** `record NAME --ini SECTION.KEY=VALUE` (repeatable) patches
the run's ys6_win.ini and writes the same `{"ini": …}` line into the trace, so replays run it too — a play
recorded at 1280×720 is its own scenario (not a variant: plays at other sizes part ways, quirk #20).

**The base ini (2026-12-22)** `ys6_win.ini` = a normal installation: every key as the config tool writes it (`ini-config`'s profile),
windowed 640×480. Vertex shaders (WindVS / WaterVS / CloudVS / PointLightVS), 32-bit colour, compressed textures, bump, shadows,
vsync on; `HighResoText=0` (absent: the engine's 1). Until then it named `Device=0` and nothing else, so 0x4d8100 kept 0x4d2c90's zeros.
A start profile has its own `ys6_win.ini` (the tracked plays' saves: 7 lines): `stage_run_dir` adds the template's keys that one does
not name — its own keys (resolution, what the game rewrote) win; a trace's `{"ini"}` goes on top. Options off: `noshader-leg-08`
(wind, water, the lantern) / `-leg-17b`. Two save fields follow these options (`docs/formats/save.md`). Felghana: `ysf_win.ini`,
its chain starts `@fresh`.

**Profiles — saves carried between scenarios (2026-10-15).** Retail keeps config + saves in
`%APPDATA%\FALCOM\ys6_win\` (`ys6_NN.nacci`, slot N+1; the title probes 64 names with `CreateFileA`
and puts the cursor on Load Game when one exists). Every run fetches the tree retail ends with
(`<run>/appdata_end/`); `expected.json` pins it by hash (`"profile": {file: sha256[:16]}`, part of the
corpus and hybrid gates); `corpus --bless` and `record` keep the bytes in `$DIORAMA_EPHE/profiles/<scenario>/`
(saves are never committed). A scenario with `"savefile": "@scenario:NAME"` starts from NAME's stored
profile; missing or not matching NAME's blessed hashes ⇒ rhost.py replays NAME (pure) to regenerate it,
which must reproduce the blessed hashes. So a chain needs only the traces: the save bytes are a
function of (exe, parent trace). Measured: the `field-combat` replay writes `ys6_00.nacci` byte-identical
to the recording's (`dfe94f32…`); a trace from it loads slot 1 into Quatera Woods. Retail never reads a
save's file times (`GetFileTime` / `_findfirst32` users `0x4c1d30`, `0x4c7800` are uncalled), and the save's
own date comes from the virtual clock (04/12/2018 12:06:25 in slot 1).
