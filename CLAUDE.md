# DioramaEngine — agent entry point

C reimplementation of the **Ys VI: The Ark of Napishtim** runtime (Nihon Falcom's
"Napishtim" engine; XSEED Steam release, 2018 "gogfixes" build) as a drop-in Win32 +
Direct3D 9 replacement for **`ys6_win_dx9.exe`**. Goal: **full structural parity with the
retail engine**, proven behaviorally against the user's own exe — not an MVP, not
byte-identical. **Second game, in work since 2026-12-22: Ys: The Oath in Felghana** (`ysf_win_dx9.exe`, tag `ysf`, `DE_ED=ysf`;
`docs/plans/felghana.md`). Ys Origin: later. Edition-specific facts stay in tables.
Legal line: **never redistribute game assets or decompiled code** (the user owns the game;
we read their files at runtime; never commit game data, decompiler output or saves).

Dense on purpose; auto-loads every session.

## Session start
1. `git log -n 5 --oneline`
2. `docs/FRONT.md` — the active front, ★ next task, human-verification queue.
3. At session end: report pending human items (FRONT §Human queue), ranked by what they unblock.

## Hosts
- **maximus** — this Arch box, primary agent host. Native `python3`/`gcc`/
  `i686-w64-mingw32-gcc`/`wine`; `nix develop --command …` = the pinned devshell.
- **The farm** (`ampere`, wine, headless; `tools/farm/farm.py`) — first target for builds and runs: same hashes as the Windows box.
- **`ssh win`** — Windows desktop: real-device samples, pictures, IDA exports (native OpenSSH, PowerShell shell). Game:
  `C:\Program Files (x86)\Steam\steamapps\common\Ys VI\`. IDA Pro 9.4 headless. Our dirs:
  `C:\de-ida\` (IDA DBs + exports), `C:\de-rhost\` (rhost). GUI/D3D jobs go through a queue runner in the logon
  session (openrecet's `tools/rhost/README.md` pattern; ours = task `de-rhost-runner`).
- `ssh wslop` (WSL) is optional and only up while the owner has a WSL terminal open.

## Paths
- **Ephemeral root** `/mnt/ephemeral/diorama-engine/` (`$DIORAMA_EPHE`):
  `decompiled-ida/<ed>/` (IDA export; ed = `dx9` Ys VI, `ysf` Felghana, `dx8`, `yso` Origin), `rhost-runs/`. Legacy content from an Aug-2026
  Felghana-era attempt sits in the same root (`chamber*`, `dumps/`, `traces/`, `hud_*/`,
  `ui_textures/`, …): unrelated to this repo, leave it alone.
- **Game copies on maximus:** Ys VI `/mnt/ephemeral/ys6-decomp/game/` (pristine Steam copy), Felghana `$DIORAMA_EPHE/game/ysf/`.
- **Read-only references** (never commit to them):
  - `../ys6-decomp` — archived byte-exact decomp of the same exe (owner decision
    2026-10-13: decomp-loop repos become read-only once the rhost method reaches them).
    Its ~2.9k function names feed the IDA knowledge pack as **leads**, never evidence.
  - `../ys-rendering` — format + rendering RE for Felghana/Origin/VI (`.NA/.NI`, `.YMO`,
    `.YCO`, `.SOB`). Enough to render maps; **not ground truth** — verify every field
    against the exe before the port depends on it.
  - `../openrecet`, `../OpenSummoners` — methodology, rhost and tooling origin.

## Methodology
**Verification foundation = rhost** (`tools/rhost/`, README): retail runs INSIDE our process,
deterministically — one virtual clock stepping exactly 1/60 s per Present, the sound thread as
a fiber, fixed heap/stacks/handles/ids, scripted DInput8, silent virtual-cursor DSound8,
hermetic files (the profile / Steam / Galaxy whited out). Same save + input ⇒ the same retail state
hash. Runs on the farm (default) or, `--target win`, on Windows through the `de-rhost-runner` queue.

**Porting loop (per function):**
1. **Read:** IDA pseudocode + disasm: `$DIORAMA_EPHE/decompiled-ida/dx9/all_ida.c`,
   `all_ida.asm`, `functions_ida.tsv` (callers/callees, FLIRT lib flag), `rtti_ida.tsv`
   (classes/vtables), `data_xrefs.tsv`, `strings_ida.tsv`, `imports_ida.tsv`. Felghana: `…/ysf/`, `show.py --ed ysf`.
   Regenerate: `python3 tools/ida/ida.py export [--kb] [--fresh]`.
2. **Write** the C port with retail semantics; cite the VA (`FUN_00xxxxxx`, see Conventions).
3. **Verify vs retail on identical state:** a wrapper + row in `tools/rhost/rh_hooks.c`
   (+ `VERIFY_HOOKS` in `rhost.py`; Felghana: `tools/rhost/ysf/ports/<module>.json`, manual `docs/plans/ysf-porting.md`), then `rhost.py verify` (shadow: per call, or full-state
   `rh_shadow_ex` closures for functions with side effects) and `rhost.py boot|run --hook
   replace:NAME` (hybrid: end state must equal pure retail). Port state that retail keeps in
   globals uses retail-layout structs behind pointers (rhost binds them to retail's addresses);
   OS time and heap blocks retail also sees (`g_sys.new_arr`: retail's CRT `new[]` under rhost)
   go through `src/sysapi.h`; calls into still-retail code (unported callees, callbacks) go through
   one pointer per retail call site, which rhost gates (`HOOKS.md`: retail call gates). A port fn must
   never call its own retail VA. Pure
   functions: host tests too.
4. **Commit with an evidence line** (`rhost shadow: N calls, 0 divergences; replace: end state
   identical`), or the divergence and why.

## Parity rules
- **Attribute a divergence before suspecting logic:** upstream inputs → RNG → phase → logic.
- **x87:** retail is MSVC 2008 x87 code. `IDirect3D9::CreateDevice` without
  `D3DCREATE_FPU_PRESERVE` drops the calling thread to 24-bit precision: in game the control
  word is `007f` (rhost status line `cw=`), both games; mind literal types
  (`0.9` ≠ `0.9f`). IDA's `--asm` listing names typed stack slots without `qword ptr` (a double
  temporary reads like a float): read x87 stores / operands with `show.py --raw`.
- **Constant folding:** gcc folds constant FP ops in full precision, retail runs them at 24 bits. `tools/ci/x87_fold_check.py`
  (in `build_all.sh`) finds such folds; keep the operand at run time with `x87_rt()` (`docs/findings/constant-folding.md`).
- **D3DX9 math is a CPU-dispatched system DLL** (`d3dx9_43.dll`, DirectX redist — not a
  game asset): the port imports the same functions rather than re-implementing them
  (openrecet measured its D3DX8 twin differing Intel vs AMD).
- **Calls into Windows** are in neither the state hash nor the D3D stream: after touching one, `python3 tools/rhost/apicmp.py run [--ed ysf] --only RE` (retail's calls and
  arguments against the port's; harmless ones: `api_known.tsv`). Pass the number retail pushes and check its name (`BLACK_BRUSH` stood for 5 = `NULL_BRUSH`).
- **Rendering:** ground truth = retail's D3D9 call stream on identical state, not
  ys-rendering's interpretation and not screenshots by eye.
- **Full port, not MVP:** shortcuts are tagged `PORT-DEBT(tag, …)` with a row in
  `docs/port-debt.md`. Retire them; don't let them silently cap parity.
- Engine quirks (retail ground truth only) → `docs/findings/engine-quirks.md`.

## Build / run / test
- **Port:** `nix develop --command make -C src -j16` → `build/diorama.exe` (GUI) +
  `build/diorama-debug.exe` (console). Don't override `CC`.
- **Host tests:** `nix develop --command make -C tests run` (ASan/UBSan, native gcc).
- **IDA:** `python3 tools/ida/ida.py export|fetch|status [dx9|dx8|ysf|yso] [--kb] [--fresh]`;
  one function: `python3 tools/ida/show.py <va|name> [--asm|--raw|--xrefs]` (`--raw`: objdump of the exe's bytes).
- **rhost:** `python3 tools/rhost/rhost.py boot|run|det|verify|corpus|record|coverage|diff`
  (auto build + stage; `DE_ED=ysf` = Felghana; results in `$DIORAMA_EPHE/rhost-runs/`). Runs on the farm (wine, ampere), same
  `expected.json` as the Windows box (`--target win`, only when needed). Traces: `SCENARIOS.md`; hooks: `HOOKS.md`. Gates: `det boot -n 3`
  (only `volatile.dx9.txt` slots may differ), `verify` (0 divergences).
- **Port on the desktop:** `python3 tools/rhost/rhost.py port --frames N` (own game dir with
  `UserProfileHere=1`, never the user's profile; prints the `DIORAMA_LOG` milestones).
- Long jobs: `tools/job run -- CMD…` / `tools/job wait ID` (detached, 110 s cap, exit 75 = PENDING), `tools/job stop ID`; `rd wait ID`.
- **Everything (= CI):** `bash tools/ci/build_all.sh` (port, rhost, asset gate, host suite,
  derived-status freshness). Status pages are derived: `python3 tools/gen_port_ledger.py`
  (the pre-commit hook runs it).
- **Releases (owner 2026-11-28):** rolling `nightly` pre-release, ONLY once the standalone passes
  `tools/ci/standalone_ready` (product exe + a fresh `corpus --check --standalone` PASS in
  `tools/ci/standalone_gate.json`, keyed to a hash of src/ tools/rhost/ tools/standalone/ tests/scenarios/).
  Felghana's exe ships in the same nightly (owner 2026-12-23), only on its own fresh record (`standalone_gate_ysf.json`, `standalone_ready --ed ysf`); a stale one never blocks Ys VI.
  **On demand, never waited for (owner 2026-12-25):** something worth shipping + records fresh → the session releases at once: news line, commit,
  `JOB_MEM=8000 tools/job run -- python3 tools/ci/daily_build.py --force` (skips the age rule only; no commit while it runs), then checks the downloaded assets.
  Safety net: `tools/git-hooks/post-commit` → `daily_build.py` (bg, flock, `.git/daily-build.log`): master changed + last nightly
  > 24 h + build_all green → ff push → `gh workflow run nightly.yml`. Not ready = no-op.
- **Web page** (owner 2026-12-23): https://francesco149.github.io/DioramaEngine/ = `site/` + ledgers, gate records, scenarios, `docs/findings/engine-quirks.md` + `site/quirks.tsv`,
  `docs/findings/hidden-content.md`, built by `tools/site/build.py --check`, deployed by a push of master. A new play: a line in `site/plays.tsv`; a new quirk: a line in `site/quirks.tsv`.
- **Game data** for tools on maximus: `$DIORAMA_GAME` (default `/mnt/ephemeral/ys6-decomp/game`).
- **Memory:** python / analysis on maximus runs under `tools/cap CMD…` (2 GB; `CAP_MB=3000` at most).

## Conventions
- **Terse prose** (owner policy, shared with the siblings): telegraphic docs, commits and
  replies; code, hex, identifiers, paths, numbers verbatim. Reasoning depth stays.
- Delegate mechanical/search work to subagents; keep RE
  interpretation, parity adjudication and cross-subsystem decisions (`docs/AGENT-WORKFLOW.md`).
- **Commits:** logical units, without being asked; `master` only, no branches; push only
  when asked. Subject `area: summary` (area ∈ `repo docs ida rhost port formats tools
  tests ci findings`). Trailer = the session's **own exact model name**: export
  `DIORAMA_AI_COAUTHOR='<Model Name> <noreply@anthropic.com>'` and the commit-msg hook adds
  it. Never write a model name you are not.
- **Pre-commit counts the work tree:** the hook regenerates STATUS / ledgers from it, so commit (or `git stash push -u`, when
  no other agent shares the tree) unrelated port code before a partial commit; check `git show --stat HEAD`.
- **Agents play, not humans** (owner, 2026-11-18): never queue gameplay recordings; new coverage = an rd task.
- **Provenance:** a port function cites the retail function it mirrors as `FUN_00xxxxxx`
  (8 hex digits; Felghana's: `YSF_00xxxxxx`) in its leading comment; the knowledge pack and ledger read those. An
  **unported** callee is cited as a bare VA (`0x4xxxxx`) so it doesn't count as ported.
- **Knowledge in `docs/`.** `FRONT.md` holds only open work; resolved arcs move to
  `PROGRESS.md` or findings in the same edit (`docs/DOCUMENTATION.md`).
- Never ship a curve-fit or
  guessed constant in place of retail logic.
- **Human verification:** one-command setup + exactly what to look for.

## Where to read next
- Status / coverage (derived): `docs/STATUS.md`, `docs/port-ledger.md`, `docs/port-debt.md`.
- Binary identity, imports, editions: `docs/reference/vendor-exe.md`.
- What retail does at boot, pacing, threads, config: `docs/findings/in-process-retail-host.md`.
- Felghana: `docs/plans/felghana.md`, `docs/plans/ysf-porting.md`, `docs/ysf-port/`, `docs/game-ysf/`. Standalone: `docs/plans/standalone.md`.
- RE writeups: `docs/findings/INDEX.md`; formats: `docs/formats/`.
- History: `docs/PROGRESS.md`. Delegation: `docs/AGENT-WORKFLOW.md`.

## Storage on maximus

- **On cold, not local:** `/mnt/ephemeral/ys6-decomp/` except `game/` (its `OFFLOADED.md`), older `rhost-runs/`. Local:
  `ys6-decomp/game`, the retail data this port reads (gone? `offload fetch` it), the rest of `/mnt/ephemeral/diorama-engine/`.
