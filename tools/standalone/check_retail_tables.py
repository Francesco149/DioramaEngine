#!/usr/bin/env python3
"""check_retail_tables.py — every table the port declares with src/retail_data.h (RETAIL_STATIC / RETAIL_GLOBAL) holds
the bytes retail has at its VA.

The rhost builds (rhost.exe, the product) read those tables at the VA — retail's own bytes from the user's exe; the host
builds (build/diorama.exe, tests/) carry the literal transcription instead. This compares the two: the host exe's `.rtab`
registry ({va, our address, size} per table, retail_data.h) against the user's ys6_win_dx9.exe. A .data table compares
its initial value.

  nix develop --command python3 tools/standalone/check_retail_tables.py [--exe build/diorama.exe] [--game-exe F] [-v]
  .. --ed ysf --game-exe F     Felghana: every YSF_TABLE literal of src/, compiled with -DRD_KEEP_LITERALS (the port has no host exe there). The
shared files' RETAIL_* tables at Felghana's addresses: `tools/port/pb check`. On the farm:
  DE_ED=ysf farm.py build python3 tools/standalone/check_retail_tables.py --ed ysf --require-game --game-exe /data/diorama/de-rhost/game/ysf/ysf_win_dx9.exe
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


def coff_symbols(b):
    """a COFF object's symbols: name -> its bytes to the section's end"""
    nsec, _, symp, nsym = struct.unpack_from("<HIII", b, 2)
    raw = [struct.unpack_from("<II", b, 20 + 40 * i + 16) for i in range(nsec)]   # (size, offset) of the raw data
    strs, out, i = symp + 18 * nsym, {}, 0
    while i < nsym:
        o = symp + 18 * i
        z, at = struct.unpack_from("<II", b, o)
        name = b[strs + at:b.index(b"\0", strs + at)] if not z else b[o:o + 8].rstrip(b"\0")
        val, sec, _, _, aux = struct.unpack_from("<IhHBB", b, o + 8)
        if sec > 0:
            n, p = raw[sec - 1]
            out[name.decode("latin1")] = b[p + val:p + n]
        i += 1 + aux
    return out


def ysf_literals(retail, verbose):
    import re
    import subprocess
    import tempfile
    src = os.path.join(P.ROOT, "src")
    n = tot = bad = 0
    with tempfile.TemporaryDirectory() as tmp:
        for f in sorted(os.listdir(src)) + ["ysf/" + x for x in sorted(os.listdir(os.path.join(src, "ysf")))]:
            text = open(os.path.join(src, f), encoding="utf-8").read() if f.endswith(".c") else ""
            want = set(re.findall(r"\bYSF_TABLE\s*\(\s*(0x[0-9a-f]+)", text))
            if not want:
                continue
            o = os.path.join(tmp, "x.o")
            subprocess.run([os.environ.get("RHOST_CC", "i686-w64-mingw32-gcc"), "-std=gnu11", "-O2", "-march=i686", "-mfpmath=387", "-DDIORAMA_RHOST", "-DDE_GAME_YSF",
                            "-DRD_KEEP_LITERALS", "-I" + src, "-c", "-o", o, os.path.join(src, f)], check=True)
            syms = coff_symbols(open(o, "rb").read())
            for va in sorted(want):
                size = struct.unpack_from("<I", syms["__ylen_" + va])[0] if "__ylen_" + va in syms else 0
                mine, theirs = syms.get("__ylit_" + va, b"")[:size], read(retail, int(va, 16), size) if size else None
                ok = size and len(mine) == size and mine == theirs
                n, tot, bad = n + 1, tot + size, bad + (not ok)
                if verbose or not ok:
                    print(f"{'ok  ' if ok else 'DIFF'}  retail {va} +{size} src/{f}")
    print(f"{'PASS' if n and not bad else 'FAIL'}  {n} YSF_TABLE literals ({tot} B) = Felghana's exe" + (f"; {bad} differ" if bad else ""))
    return 0 if n and not bad else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--exe", default=os.path.join(P.ROOT, "build", "diorama.exe"))
    ap.add_argument("--game-exe", default=os.path.join(P.GAME, P.EXE))
    ap.add_argument("--ed", choices=("dx9", "ysf"), default=P.ED)
    ap.add_argument("--require-game", action="store_true")
    ap.add_argument("-v", action="store_true", help="list every table")
    a = ap.parse_args()
    if not os.path.exists(a.game_exe):
        print(f"{'FAIL' if a.require_game else 'skip'}  the game exe {a.game_exe} is absent ($DIORAMA_GAME)")
        return 1 if a.require_game else 0
    if a.ed == "ysf":
        return ysf_literals(P.pe(a.game_exe), a.v)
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
