# DioramaEngine — agent entry point

C reimplementation of the **Ys VI: The Ark of Napishtim** runtime (Nihon Falcom's
"Napishtim" engine; XSEED Steam release, 2018 "gogfixes" build) as a drop-in Win32 +
Direct3D 9 replacement for **`ys6_win_dx9.exe`**. Goal: **full structural parity with the
retail engine**, proven behaviorally against the user's own exe — not an MVP, not
byte-identical. Later maybe: the sibling Napishtim-engine games (Ys: The Oath in
Felghana, Ys Origin) — keep edition-specific facts in tables, don't build for them yet.
Legal line: **never redistribute game assets or decompiled code** (the user owns the game;
we read their files at runtime; never commit game data, decompiler output or saves).

Dense on purpose; auto-loads every session. **The repo is the source of truth**; the
`~/.claude` auto-memory holds pointers only.

## Session start
1. `git log -n 5 --oneline`
2. `docs/FRONT.md` — the active front, ★ next task, human-verification queue.
3. At session end: report pending human items (FRONT §Human queue), ranked by what they unblock.

## Hosts
- **maximus** — this Arch box, primary agent host. Native `python3`/`gcc`/
  `i686-w64-mingw32-gcc`/`wine`; `nix develop --command …` = the pinned devshell.
- **`ssh win`** — Windows desktop (native OpenSSH, PowerShell shell). Game:
  `C:\Program Files (x86)\Steam\steamapps\common\Ys VI\`. IDA Pro 9.4 headless. Our dirs:
  `C:\de-ida\` (IDA DBs + exports), `C:\de-rhost\` (rhost, once built). sshd runs in
  session 0 (no desktop ⇒ no D3D): GUI/D3D jobs go through a queue runner in the logon
  session (openrecet's `tools/rhost/README.md` pattern; ours = task `de-rhost-runner`).
  **Siblings own `C:\orc-*` / `C:\oss-*` and their tasks/processes: never touch them,
  never kill processes by name.**
- `ssh wslop` (WSL) is optional and only up while the owner has a WSL terminal open.

## Paths
- **Ephemeral root** `/mnt/ephemeral/diorama-engine/` (`$DIORAMA_EPHE`):
  `decompiled-ida/<ed>/` (IDA export), `rhost-runs/`. Legacy content from an Aug-2026
  Felghana-era attempt sits in the same root (`chamber*`, `dumps/`, `traces/`, `hud_*/`,
  `ui_textures/`, …): unrelated to this repo, leave it alone.
- **Game copy on maximus:** `/mnt/ephemeral/ys6-decomp/game/` (pristine Steam copy).
- **Read-only references** (never commit to them):
  - `../ys6-decomp` — archived byte-exact decomp of the same exe (owner decision
    2026-10-13: decomp-loop repos become read-only once the rhost method reaches them).
    Its ~2.9k function names feed the IDA knowledge pack as **leads**, never evidence.
  - `../ys-rendering` — format + rendering RE for Felghana/Origin/VI (`.NA/.NI`, `.YMO`,
    `.YCO`, `.SOB`). Enough to render maps; **not ground truth** — verify every field
    against the exe before the port depends on it.
  - `../openrecet`, `../OpenSummoners` — methodology, rhost and tooling origin.

## Methodology (sibling-proven, `docs/plans/phase0-foundation.md`)
**Verification foundation = rhost** (`tools/rhost/`, README): retail runs INSIDE our process,
deterministically — one virtual clock stepping exactly 1/60 s per Present, the sound thread as
a fiber, fixed heap/stacks/handles/ids, scripted DInput8, silent virtual-cursor DSound8,
hermetic files (AppData / Steam / Galaxy whited out). Same save + input ⇒ the same retail state
hash (boot → title: 7 runs, one hash). Windows only, through the `de-rhost-runner` queue.

**Porting loop (per function):**
1. **Read:** IDA pseudocode + disasm: `$DIORAMA_EPHE/decompiled-ida/dx9/all_ida.c`,
   `all_ida.asm`, `functions_ida.tsv` (callers/callees, FLIRT lib flag), `rtti_ida.tsv`
   (classes/vtables), `data_xrefs.tsv`, `strings_ida.tsv`, `imports_ida.tsv`.
   Regenerate: `python3 tools/ida/ida.py export [--kb] [--fresh]`.
2. **Write** the C port with retail semantics; cite the VA (`FUN_00xxxxxx`, see Conventions).
3. **Verify vs retail on identical state:** a wrapper + row in `tools/rhost/rh_hooks.c`
   (+ `VERIFY_HOOKS` in `rhost.py`), then `rhost.py verify` (shadow: per call, or full-state
   `rh_shadow_ex` closures for functions with side effects) and `rhost.py boot|run --hook
   replace:NAME` (hybrid: end state must equal pure retail). Port state that retail keeps in
   globals uses retail-layout structs behind pointers (rhost binds them to retail's addresses);
   OS time and heap blocks retail also sees (`g_sys.new_arr`: retail's CRT `new[]` under rhost)
   go through `src/sysapi.h`; calls into still-retail code (unported callees, callbacks) go through
   one pointer per retail call site, which rhost gates (README: retail call gates). A port fn must
   never call its own retail VA. Pure
   functions: host tests too.
4. **Commit with an evidence line** (`rhost shadow: N calls, 0 divergences; replace: end state
   identical`), or the divergence and why.

## Parity rules
- **Attribute a divergence before suspecting logic:** upstream inputs → RNG → phase → logic.
- **x87:** retail is MSVC 2008 x87 code. `IDirect3D9::CreateDevice` without
  `D3DCREATE_FPU_PRESERVE` drops the calling thread to 24-bit precision — measure retail's
  in-game control word (rhost status line) before porting float code; mind literal types
  (`0.9` ≠ `0.9f`). IDA's `--asm` listing names typed stack slots without `qword ptr` (a double
  temporary reads like a float): read x87 stores / operands with `show.py --raw`.
- **D3DX9 math is a CPU-dispatched system DLL** (`d3dx9_43.dll`, DirectX redist — not a
  game asset): the port imports the same functions rather than re-implementing them
  (openrecet measured its D3DX8 twin differing Intel vs AMD).
- **Rendering:** ground truth = retail's D3D9 call stream on identical state, not
  ys-rendering's interpretation and not screenshots by eye.
- **Full port, not MVP:** shortcuts are tagged `PORT-DEBT(tag, …)` with a row in
  `docs/port-debt.md`. Retire them; don't let them silently cap parity.
- Engine quirks (retail ground truth only) → `docs/findings/engine-quirks.md`.

## Build / run / test
- **Port:** `nix develop --command make -C src -j16` → `build/diorama.exe` (GUI) +
  `build/diorama-debug.exe` (console). Don't override `CC`.
- **Host tests:** `nix develop --command make -C tests run` (ASan/UBSan, native gcc).
- **IDA:** `python3 tools/ida/ida.py export|fetch|status [dx9|dx8] [--kb] [--fresh]`;
  one function: `python3 tools/ida/show.py <va|name> [--asm|--raw|--xrefs]` (`--raw`: objdump of the exe's bytes).
- **rhost:** `python3 tools/rhost/rhost.py boot|run|det|verify|corpus|record|coverage|diff`
  (auto build + stage; results in `$DIORAMA_EPHE/rhost-runs/`). Gates: `det boot -n 3`
  (only `volatile.dx9.txt` slots may differ), `verify` (0 divergences).
- **Port on the desktop:** `python3 tools/rhost/rhost.py port --frames N` (own game dir with
  `UserProfileHere=1`, never the user's profile; prints the `DIORAMA_LOG` milestones).
- **Subagent call budget:** no call blocks > ~4 min (their prompt cache lives ~5): `tools/job run -- CMD…` /
  `tools/job wait ID` (detached, 150 s cap, exit 75 = PENDING); `rd` does it itself (`rd wait ID`).
- **Everything (= CI):** `bash tools/ci/build_all.sh` (port, rhost, asset gate, host suite,
  derived-status freshness). Status pages are derived: `python3 tools/gen_port_ledger.py`
  (the pre-commit hook runs it).
- **Releases (owner 2026-11-28):** rolling `nightly` pre-release, ONLY once the standalone passes
  `tools/ci/standalone_ready` (product exe + a fresh `corpus --check --standalone` PASS in
  `tools/ci/standalone_gate.json`, keyed to a hash of src/ tools/rhost/ tools/standalone/ tests/scenarios/).
  Then `tools/git-hooks/post-commit` → `tools/ci/daily_build.py` (bg, flock, `.git/daily-build.log`): master
  changed + last nightly > 24 h + build_all green → ff push → `gh workflow run nightly.yml`. Not ready = no-op.
- **Game data** for tools on maximus: `$DIORAMA_GAME` (default `/mnt/ephemeral/ys6-decomp/game`).

## Conventions
- **Terse prose** (owner policy, shared with the siblings): telegraphic docs, commits and
  replies; code, hex, identifiers, paths, numbers verbatim. Reasoning depth stays.
- **Batch** independent tool calls. Delegate mechanical/search work to subagents; keep RE
  interpretation, parity adjudication and cross-subsystem decisions (`docs/AGENT-WORKFLOW.md`).
- **Commits:** logical units, without being asked; `master` only, no branches; push only
  when asked. Subject `area: summary` (area ∈ `repo docs ida rhost port formats tools
  tests ci findings`). Trailer = the session's **own exact model name**:
  `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` style — export
  `DIORAMA_AI_COAUTHOR='<Model Name> <noreply@anthropic.com>'` and the commit-msg hook adds
  it. Never write a model name you are not.
- **Provenance:** a port function cites the retail function it mirrors as `FUN_00xxxxxx`
  (8 hex digits) in its leading comment; the knowledge pack and ledger read those. An
  **unported** callee is cited as a bare VA (`0x4xxxxx`) so it doesn't count as ported.
- **Knowledge in `docs/`.** `FRONT.md` holds only open work; resolved arcs move to
  `PROGRESS.md` or findings in the same edit (`docs/DOCUMENTATION.md`).
- **If a tool can't show you something, improve the tool.** Never ship a curve-fit or
  guessed constant in place of retail logic.
- **Human verification:** one-command setup + exactly what to look for.

## Where to read next
- Status / coverage (derived): `docs/STATUS.md`, `docs/port-ledger.md`, `docs/port-debt.md`.
- Binary identity, imports, editions: `docs/reference/vendor-exe.md`.
- What retail does at boot, pacing, threads, config: `docs/findings/in-process-retail-host.md`.
- Phase 0 plan: `docs/plans/phase0-foundation.md`.
- RE writeups: `docs/findings/INDEX.md`; formats: `docs/formats/`.
- History: `docs/PROGRESS.md`. Delegation: `docs/AGENT-WORKFLOW.md`.

## Storage on maximus (2026-11-06)

- **On cold, not local:** `/mnt/ephemeral/diorama-engine/rhost-runs/`, and `/mnt/ephemeral/ys6-decomp/` whole
  (including `ys6-decomp/game`, the retail data this port reads: `offload fetch /mnt/ephemeral/ys6-decomp/game`).
  The rest of `/mnt/ephemeral/diorama-engine/` stays local.
- **Park run output aggressively:** once a batch is no longer needed day to day (the work it was evidence for is committed), `offload park --fast <batch dirs>` — the copy in and out of cold is cheap (~100–250 MB/s), local disk is not.
- Before recreating any of it (re-running a batch, re-extracting, re-exporting, re-downloading), check cold: the stub `OFFLOADED.md` at the old path, `offload where <path>`, `offload list`; `offload fetch <path>` brings back the whole thing or any sub-path (the cold copy stays, so re-parking is cheap). `/mnt/ephemeral` is now a symlink to `~/data` on maximus rootfs (the btrfs array is retired); cold mirrors it 1:1 at `cold:/gigavault/staging/maximus-ephemeral/<same path>`. Policy: maximus `/opt/src/maximus/AGENTS.md` "Disk space".
