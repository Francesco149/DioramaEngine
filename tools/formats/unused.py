#!/usr/bin/env python3
"""unused.py — the archives' files whose name nothing names (docs/findings/hidden-content.md; reads the game, writes nothing)

  [DIORAMA_GAME=DIR] python3 tools/formats/unused.py [--ext .DDS,.WAV] [--loose]

A file counts as named when its base name (no directory, no extension, upper case) stands as a whole word in the exe or in any other archive file that is not a picture
or a sound: scripts, tables, models, effect lists, cast files. --loose: also the files beside the archives (music, vo). Names the exe builds from numbers (`%03d`) are not known here:
what is printed is a list of candidates, each to be checked against the exe's format strings (printed first)."""
import collections
import glob
import os
import re
import sys

import gamefs

MEDIA = (".DDS", ".BMP", ".TGA", ".PNG", ".WAV", ".OGG", ".AIA", ".YCO")


def words(b):
    return {w.upper() for w in re.findall(rb"[A-Za-z0-9_\-@#]{2,}", b)}


def main():
    arg = sys.argv[1:]
    exts = arg[arg.index("--ext") + 1].upper().split(",") if "--ext" in arg else None
    A = gamefs.Archive(gamefs.GAME)
    exe = b"".join(open(p, "rb").read() for p in glob.glob(os.path.join(gamefs.GAME, "ys*_win_dx9.exe")))
    print("exe formats:", " ".join(sorted({m.decode() for m in re.findall(rb"[\w\\/.%-]*%0?\d*[dsx][\w\\/.%-]*\.[a-z0-9]{2,3}", exe)})))
    # (the texture loader puts `_C_` before a compressed picture's name: H\\_C_NAME.DDS)
    base = lambda n: re.sub(r"^_C_", "", n.rsplit("\\", 1)[-1].rsplit(".", 1)[0])
    want = collections.defaultdict(list)
    for n in A.names():
        want[base(n).encode("cp932", "replace")].append(n)
    seen = collections.defaultdict(set)
    for w in words(exe):
        if w in want:
            seen[w].add("<exe>")
    for n in A.names():
        if n.endswith(MEDIA):
            continue
        b = A.get(n)
        if b:
            for w in words(b):
                if w in want and len(seen[w]) < 3:
                    seen[w].add(n)
    out = collections.defaultdict(list)
    for w, ns in want.items():
        for n in ns:
            if not seen[w] - {n}:
                if exts is None or n.endswith(tuple(exts)):
                    out[n.rsplit("\\", 1)[0]].append(n.rsplit("\\", 1)[-1])
    for d in sorted(out):
        print(f"{d}: {' '.join(sorted(out[d]))}")
    if "--loose" in arg:
        every = set(seen) | words(exe)
        for n in A.names():
            if not n.endswith(MEDIA):
                every |= words(A.get(n) or b"")
        for d in ("music", "vo"):
            fs = sorted(glob.glob(os.path.join(gamefs.GAME, "release", d, "*")))
            un = [os.path.basename(f) for f in fs if os.path.splitext(os.path.basename(f))[0].upper().encode() not in every]
            print(f"release/{d}: {len(fs)} files, {len(un)} not named: {' '.join(un)}")


if __name__ == "__main__":
    main()
