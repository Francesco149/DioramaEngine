# DioramaEngine

A C reimplementation of the engine behind **Ys VI: The Ark of Napishtim** and **Ys: The Oath in Felghana** (Nihon Falcom; XSEED's Steam
releases). It is meant to behave exactly like the original programs, their mistakes included, for people who own the games.

**[The web page](https://francesco149.github.io/DioramaEngine/)**: a map of both programs, the quirks of the originals, cut and hidden content, every recorded play.
**[Nightly build](https://github.com/Francesco149/DioramaEngine/releases/tag/nightly)**: both games, playable.

![The core of the Ark, drawn by the port](site/img/vi-ark.jpg)

The name is a nod to how the engine stages its worlds: hand-built 3D sets seen from a fixed camera, like a diorama. This is an educational
reverse-engineering and preservation project. It ships **no game assets and no decompiled code**; you bring your own copy.

## Status (2026-12-24)

- **Both games** run without any of the original's code. All recorded plays, 166 of Ys VI and 113 of Felghana, end exactly like the original.
- **To play Ys VI**, put the nightly's `diorama-standalone.exe` beside your `ys6_win_dx9.exe` and start it.
- **To play Felghana**, put `diorama-standalone-felghana.exe` beside your `ysf_win_dx9.exe`. It is new: keep copies of your saves.
- **The story:** Ys VI is played from start to end. Felghana is played up to the last of its fifteen bosses; that fight and the ending are checked as single scenes.
- **Not done:** Steam's achievements, leaderboards and cloud saves in either game; branches no play has reached are read, not all compared.

Current numbers, generated from the source: [`docs/STATUS.md`](docs/STATUS.md). Also: every ported function ([Ys VI](docs/port-ledger.md),
[Felghana](docs/port-ledger-ysf.md)), [known shortcuts](docs/port-debt.md), [dated log](docs/PROGRESS.md), [quirks](docs/findings/engine-quirks.md), [file formats](docs/formats/).

## How it is verified

The original is the judge, not the eye.

1. A test host (`tools/rhost/`) runs the original exe inside our own process with a fixed clock (1/60 s per frame), fixed memory addresses,
   scripted input and a silent sound device. The same input always gives the same game, bit for bit.
2. AI agents play the games through that host. Each finished play is kept as a test: its inputs, and hashes of how it ended.
3. Each C function names the original function it replaces. With all of them swapped into the original, every play must end the same: frame,
   memory, random numbers, saves and the full Direct3D call stream.
4. The standalone program runs with a stop instruction in place of every byte of the original's code and must pass the same plays. A static
   check ([`prove_no_retail_code.py`](tools/standalone/prove_no_retail_code.py)) shows the exe carries none of that code.

The method comes from the sibling projects [OpenSummoners](https://github.com/Francesco149/OpenSummoners) and [OpenRecet](https://github.com/Francesco149/openrecet).

## Building

```sh
nix develop                                 # dev shell: mingw-w64 32-bit cross compiler + tooling
make -C src -j16                            # build/diorama.exe (+ diorama-debug.exe)
bash tools/rhost/build.sh                   # build/rhost/rhost.exe (verification host) + build/rhost/diorama-standalone.exe
ED=ysf bash tools/rhost/build.sh            # the same host for Felghana: build/rhost-ysf/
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
tests/    host unit tests; tests/scenarios/ = tests/scenarios-ysf/ = the recorded plays (inputs + expected end-state hashes only)
site/     the web page's texts and pictures (built by tools/site/build.py)
tools/    IDA export, the in-process host (rhost), the agent driver (rd), CI helpers
```

## How this is made

The reverse engineering, implementation, documentation and the playing are **AI-assisted and maintainer-directed**:
agents write the ports and play the game, and the repository records evidence for every claim rather than asking to be
trusted.

## Legal

DioramaEngine is an independent, unofficial project and is **not affiliated with or endorsed by Nihon Falcom or XSEED
Games**. It contains none of the original games' code or assets and requires you to own them. The screenshots are frames drawn by the port from the owner's copy, shown to illustrate the project. All trademarks belong to their respective owners. DioramaEngine's own source is released under the
[MIT license](LICENSE).
