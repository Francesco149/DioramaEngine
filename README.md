# DioramaEngine

An open-source C reimplementation of the engine behind **Ys VI: The Ark of Napishtim** (Nihon Falcom, 2003 / XSEED
Games, 2015 Steam release), aiming at a drop-in replacement for `ys6_win_dx9.exe` that behaves exactly like the original
for people who own a legitimate copy of the game.

The name is a nod to how the Napishtim engine stages its worlds: hand-built 3D sets seen from a fixed three-quarter
camera, like a diorama.

This is an **educational reverse-engineering and game-preservation project**. It ships **no game assets, no decompiled
binary and no copyrighted content**: you bring your own copy of the game. MIT licensed (our code only; no rights to the
original game are granted).

![Orjugan takes an Explosion to its core (leg 10)](docs/img/leg10-orjugan-explosion.jpg)

| | | |
|---|---|---|
| ![Piana-Pius at 11 HP (leg 8)](docs/img/leg08-piana-pius.jpg) | ![Gaposdhala (leg 7)](docs/img/leg07b-gaposdhala.jpg) | ![Ud-Meiyu (leg 5)](docs/img/leg05b-ud-meiyu.jpg) |
| ![Ericcil's lightning dash (leg 11)](docs/img/leg11-ericcil-lightning-dash.jpg) | ![The Zemeth Sanctum's movie (leg 11)](docs/img/leg11-zemeth-im01.jpg) | |

*Frames from the agent-played campaign, captured from the verification host replaying the recorded runs. **Video clips,
the route so far and the surprises found along the way: [the campaign showcase](https://claude.ai/artifact/B2F5T2fEG7m6FqUptBAoLH).***

## Status (2026-11-28): the port runs inside the original, not yet on its own

- **Agents are playing the game end to end.** Driver agents play retail Ys VI with no human input, picking the route and
  upgrades from walkthroughs. Legs 2–11 are done: 708,771 frames (about 3 h 17 min of play), from the first boss through
  Ud-Meiyu, Gaposdhala, Piana-Pius, Noodollon and Orjugan to the Zemeth Sanctum, Adol at level 36. Every leg becomes a
  regression test.
- **1,363 port functions run in place of the original**, and on all 24 tests the game still ends in exactly the same
  state as pure retail: same frame count, random-number state, memory state hash and every Direct3D call.
- **The standalone runs (2026-11-29).** `diorama-standalone.exe` plays the game with none of the original's code: it
  takes only the data sections of your own `ys6_win_dx9.exe` (code range filled with traps, every entry a jump into the
  port) and runs on the real platform. On the test machine it boots through the logo movie and the title into a new
  game; the 24 recorded tests replay in this mode with the same end states as the original. Not released yet: the
  release gate also proves the binary carries none of the original's bytes, and today it still embeds data tables
  transcribed into the sources (being moved to run-time reads of your own copy).

**Single source of truth for the port's status: [`docs/STATUS.md`](docs/STATUS.md)**. It is generated from the source
(function and byte coverage, open shortcuts) together with the current front of work. Supporting pages:
[`docs/port-ledger.md`](docs/port-ledger.md) (every ported function), [`docs/port-debt.md`](docs/port-debt.md) (every
known shortcut), [`docs/PROGRESS.md`](docs/PROGRESS.md) (the dated log),
[`docs/findings/engine-quirks.md`](docs/findings/engine-quirks.md) (the original's bugs and oddities, reproduced on purpose).

## How it's verified

Correctness is measured as **behavioural parity with the original binary**, not by eye.

1. **rhost**, an in-process host, runs the original exe inside our own process with a virtual clock (exactly 1/60 s per
   frame), a fixed-address heap, scripted input, a silent sound device and hermetic file access. The same input script
   always produces the same game, bit for bit.
2. **Agents play.** A driver agent gets a task (a start save, steps, the guide sections to follow) and plays through
   `rd`: it presses keys, searches input sequences for a goal, and reads game state by address. A finished run is filed
   as a test: its inputs are replayed three times to prove determinism, and its end state is recorded.
3. **Port, then prove.** Each C function cites the original function it replaces. Under rhost the port replaces the
   original function by function, and the whole port swapped in at once (the *hybrid*) must reproduce every test's
   recorded end state, including the full Direct3D call stream. Code a new leg reaches for the first time is ported next.

The method comes from the sibling projects [OpenSummoners](https://github.com/Francesco149/OpenSummoners) and
[OpenRecet](https://github.com/Francesco149/openrecet).

## Where it's going

- **A fully standalone exe that runs no original code**, as OpenSummoners does for Fortune Summoners. The plan is the
  same: the original exe supplies data only (its data sections and resources, read from your copy at run time), its code
  is never loaded, and every function the game reaches is ours. The test corpus is the gate: every test must replay with
  zero original code. Plan: [`docs/plans/standalone.md`](docs/plans/standalone.md).
- **Documented data.** The file formats (archives, models, maps, scripts, saves) are written up in
  [`docs/formats/`](docs/formats/) as they are verified against the exe, and the goal is to document as much of the
  game's data as possible.
- **Builds:** a rolling `nightly` pre-release (the standalone exe + a README) is published automatically whenever master
  has changed and the last build is more than a day old — once the release gate passes: the full test corpus replayed
  with zero original code, and the exe proven free of the original's code and data
  ([`tools/standalone/prove_no_retail_code.py`](tools/standalone/prove_no_retail_code.py)).

Ys VI comes first. The same engine also runs *Ys: The Oath in Felghana* and *Ys Origin*; supporting them later is a
possibility the code keeps open, not a current goal.

## Building

```sh
nix develop                                 # dev shell: mingw-w64 32-bit cross compiler + tooling
make -C src -j16                            # build/diorama.exe (+ diorama-debug.exe)
bash tools/rhost/build.sh                   # build/rhost/rhost.exe (verification host) + build/rhost/diorama-standalone.exe
make -C tests run                           # host unit tests (ASan/UBSan)
bash tools/ci/build_all.sh                  # everything CI checks (port, rhost + standalone, asset gate, proof, host suite)
```

**Running the standalone:** copy `build/rhost/diorama-standalone.exe` into your Ys VI folder (beside `ys6_win_dx9.exe`;
Steam: `steamapps\common\Ys VI`) and run it, or pass the exe's path as its argument. It refuses any file but the Steam
build's `ys6_win_dx9.exe` (sha256 `8f759b02…`), uses the game's own settings and saves, and logs to
`diorama-standalone\rhost.log` in the game folder. Details: [`tools/standalone/README.md`](tools/standalone/README.md).

The exact reference binary is documented in [`docs/reference/vendor-exe.md`](docs/reference/vendor-exe.md). Running the
verification host needs a Windows machine with the game installed (`tools/rhost/README.md`).

## Repository layout

```
docs/     status, plans, file-format specs, RE findings, the game guide notes the agents keep
src/      the C reimplementation (cross-compiled with mingw32)
tests/    host unit tests; tests/scenarios/ = the recorded runs (inputs + expected end-state hashes only)
tools/    IDA export, the in-process host (rhost), the agent driver (rd), CI helpers
```

## How this is made

The reverse engineering, implementation, documentation and the playing are **AI-assisted and maintainer-directed**:
agents write the ports and play the game, and the repository records evidence for every claim rather than asking to be
trusted.

## Legal

DioramaEngine is an independent, unofficial project and is **not affiliated with or endorsed by Nihon Falcom or XSEED
Games**. It contains none of the original game's code or assets and requires you to own a legitimate copy of Ys VI: The
Ark of Napishtim (Steam App ID 312540). The screenshots above are frames of the original game, shown to illustrate the
project's progress. All trademarks belong to their respective owners. DioramaEngine's own source is released under the
[MIT license](LICENSE).
