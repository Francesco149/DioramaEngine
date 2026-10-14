# PORT-DEBT registry

> **DERIVED** by `tools/gen_port_ledger.py` from `PORT-DEBT(tag, kind, retail)` comments in `src/` —
> do not edit. Kinds: `stub` (call boundary wired, body missing), `simplified` (reduced control
> flow), `hardcode` (a constant where retail computes/sources it), `scaffold` (host plumbing with
> no engine counterpart). Retire them; never let one silently cap parity.

**25 open debts** — stub 20, simplified 5, hardcode 0, scaffold 0

| tag | kind | retail | where | what's missing |
|---|---|---|---|---|
| `activate-side-effects` | stub | `0x408720` | src/app.c:107 | working-set sizes, sound pause/resume |
| `wndproc` | simplified | `0x408820` | src/app.c:132 | WM_MOVE (0x4cf230), WM_SETCURSOR, WM_NCMOUSEMOVE, |
| `d3d-config` | simplified | `0x4d8100` | src/app.c:145 | retail enumerates adapters/modes |
| `subsys` | stub | `0x4cff00` | src/app.c:194 | DInput (0x4d0670), OS version (0x4d3e60), DSound (0x4d6570), |
| `engine-config` | simplified | `0x406960` | src/app.c:214 | audio / input / renderer config blocks, |
| `profile-dir` | simplified | `0x4d8b40` | src/app.c:228 | Win9x / pre-Vista branches (fsetup.dll, |
| `engine-ini` | simplified | `0x4068e0` | src/app.c:268 | SSTPEnable, HighResoText |
| `app-init` | stub | `0x40a320` | src/app.c:282 | command line (0x406270), axis tables (0x4347d0), |
| `device-lost` | stub | `0x40ae30` | src/app.c:301 | D3DERR_DEVICENOTRESET → full device reset |
| `frame-pre` | stub | `0x4461d0` | src/app.c:304 |  |
| `lag` | stub | `0x4d3bf0` | src/app.c:305 |  |
| `input-poll` | stub | `0x4d3fe0` | src/app.c:317 |  |
| `update` | stub | `0x4390c0` | src/app.c:320 | the game's per-sub-step update (regions, actors, …) |
| `render` | stub | `0x4dd9b0 / 0x436500 / 0x40bfc0 / 0x40bd20` | src/app.c:322 | the game's render |
| `mode-switch` | stub | `0x40ae30` | src/app.c:352 | windowed ↔ fullscreen device reset |
| `post-init` | stub | `0x40ad10` | src/app.c:368 |  |
| `shutdown` | stub | `0x40a820` | src/app.c:373 | ini write-back, subsystem teardown |
| `se-translator` | stub | `0x4074a0` | src/app.c:397 | structured-exception → C++ translation + crash report |
| `rterror-report` | stub | `0x4c3f70` | src/nnk.c:126 | retail first formats the message together |
| `pacer-lag-hook` | stub | `0x4d3bf0` | src/pacer.c:14 | the lag notification is not ported yet |
| `rterror-report` | stub | `0x4c4420` | src/rterror.c:13 | retail's catch site in WinMain is not |
| `cpu-detect` | stub | `0x4ed790` | src/system.c:101 | CPUID feature detection (and whatever it selects) |
| `crandom-discard` | stub | `0x4dee40` | src/system.c:109 | the CRandom generator and its time-seeded discard |
| `new-handler` | stub | `0x4cfc00` | src/system.c:111 | _set_new_handler / invalid-parameter handler |
| `disk-info` | stub | `0x4cfcf0` | src/system.c:112 | GetDiskFreeSpaceA / GetDriveTypeA of the exe's drive |
