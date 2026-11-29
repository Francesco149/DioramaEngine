#!/usr/bin/env python3
"""check_retail_tables.py — every table the port declares with src/retail_data.h (RETAIL_STATIC / RETAIL_GLOBAL) holds
the bytes retail has at its VA.

The rhost builds (rhost.exe, the product) read those tables at the VA — retail's own bytes from the user's exe; the host
builds (build/diorama.exe, tests/) carry the literal transcription instead. This compares the two: the host exe's `.rtab`
registry ({va, our address, size} per table, retail_data.h) against the user's ys6_win_dx9.exe. A .data table compares
its initial value.

  nix develop --command python3 tools/standalone/check_retail_tables.py [--exe build/diorama.exe] [--game-exe F] [-v]
Exit 0 = every table equal (or the game exe absent: skipped with a note, unless --require-game)."""
import argparse
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import prove_no_retail_code as P   # noqa: E402


def read(img, va, n):
    for s in img["secs"]:
        if s["va"] <= va and va + n <= s["va"] + s["vs"]:
            o = va - s["va"]
            b = s["raw"][o:o + n]
            return b + b"\0" * (n - len(b))   # past the raw data: zero-filled (.bss tail)
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--exe", default=os.path.join(P.ROOT, "build", "diorama.exe"))
    ap.add_argument("--game-exe", default=os.path.join(P.GAME, "ys6_win_dx9.exe"))
    ap.add_argument("--require-game", action="store_true")
    ap.add_argument("-v", action="store_true", help="list every table")
    a = ap.parse_args()
    if not os.path.exists(a.game_exe):
        print(f"{'FAIL' if a.require_game else 'skip'}  the game exe {a.game_exe} is absent ($DIORAMA_GAME)")
        return 1 if a.require_game else 0
    ours, retail = P.pe(a.exe), P.pe(a.game_exe)
    rt = [s for s in ours["secs"] if s["name"] == ".rtab"]
    if not rt:
        print(f"FAIL  {a.exe}: no .rtab section (built without src/retail_data.h's registry?)")
        return 1
    raw = rt[0]["raw"]
    bad, n, tot = [], 0, 0
    for o in range(0, len(raw) - 11, 12):
        va, p, size = struct.unpack_from("<III", raw, o)
        if not va:
            continue
        n += 1
        tot += size
        mine, theirs = read(ours, p, size), read(retail, va, size)
        ok = mine is not None and mine == theirs
        if a.v or not ok:
            first = next((i for i in range(size) if mine and theirs and mine[i] != theirs[i]), None)
            print(f"{'ok  ' if ok else 'DIFF'}  retail {va:08x} +{size}" + ("" if ok else
                  f" (ours {p:08x}; first difference at +{first})" if first is not None else " (not in an image)"))
        if not ok:
            bad.append(va)
    print(f"{'PASS' if not bad else 'FAIL'}  {os.path.relpath(a.exe, P.ROOT)}: {n} retail tables ({tot} B) = the bytes at "
          f"their VAs in {os.path.basename(a.game_exe)}" + (f" — {len(bad)} differ" if bad else ""))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
