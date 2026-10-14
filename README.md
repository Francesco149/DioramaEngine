# DioramaEngine

An open-source, clean-room-style C reimplementation of the engine behind
**Ys VI: The Ark of Napishtim** (Nihon Falcom, 2003 / XSEED Games, 2015) —
aiming at a drop-in replacement for `ys6_win_dx9.exe` that behaves like the
original for people who own a legitimate copy of the game.

The name is a nod to how the Napishtim engine stages its worlds: hand-built
3D sets viewed from a fixed three-quarter camera, like a diorama.

This is an **educational reverse-engineering and game-preservation
project**. It ships **no game assets, no decompiled binary, and no
copyrighted content** — you bring your own copy of the game. MIT licensed
(our code only; no rights to the original game are granted).

## Status — just started, not playable

The project began on 2026-10-14. Right now it is tooling and
documentation: the reference binary is pinned, a headless IDA export
pipeline runs, and the verification harness is being built. See
[`docs/FRONT.md`](docs/FRONT.md) for the current front and
[`docs/PROGRESS.md`](docs/PROGRESS.md) for the dated log.

Ys VI comes first. The same engine also runs *Ys: The Oath in Felghana* and
*Ys Origin*; supporting them later is a possibility the code keeps open, not
a current goal.

## How it's verified

Correctness is measured as **behavioural parity against the original
binary**, not guesswork. The original exe runs *inside* a host process
(`tools/rhost/`) with virtual clocks, a fixed-address heap, scripted input and
hermetic file access, so the same input script always produces the same
retail state. Port functions are then compared against retail on identical
state, call by call. The method comes from the sibling projects
[OpenRecet](https://github.com/Francesco149/openrecet) and
[OpenSummoners](https://github.com/Francesco149/OpenSummoners).

## Building

```sh
nix develop            # dev shell: mingw-w64 32-bit cross compiler + tooling
make -C src            # cross-compiles build/diorama.exe (+ diorama-debug.exe)
make -C tests run      # host unit tests (ASan/UBSan)
```

The exact reference binary is documented in
[`docs/reference/vendor-exe.md`](docs/reference/vendor-exe.md).

## Repository layout

```
docs/     plans, file-format specs, RE findings, reference-binary identity
src/      the C reimplementation (cross-compiled with mingw32)
tests/    host unit tests
tools/    IDA export, in-process retail host, extractors, CI helpers
```

## How this is made

This project's reverse-engineering, implementation, and documentation are
**AI-assisted and maintainer-directed**; the repository records evidence for
every claim rather than asking to be trusted.

## Legal

DioramaEngine is an independent, unofficial project and is **not affiliated
with or endorsed by Nihon Falcom or XSEED Games**. It contains none of the
original game's assets or code and requires you to own a legitimate copy of
Ys VI: The Ark of Napishtim (Steam App ID 312540). All trademarks belong to
their respective owners. DioramaEngine's own source is released under the
[MIT license](LICENSE).
