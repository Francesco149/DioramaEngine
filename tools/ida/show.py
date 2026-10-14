#!/usr/bin/env python3
"""show.py — print one function from the IDA export by VA or name.

  python3 tools/ida/show.py 4d3850            # pseudocode
  python3 tools/ida/show.py 4d3850 --asm      # disassembly
  python3 tools/ida/show.py 4d3850 --xrefs    # callers / callees / data refs
  python3 tools/ida/show.py ArchiveFile__Load # by (sub)name, first match
  --ed dx8 selects the edition (default dx9).
"""
import argparse, os, re, sys

EPHE = os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine")


def load_funcs(d):
    rows = {}
    with open(os.path.join(d, "functions_ida.tsv"), encoding="utf-8") as f:
        next(f)
        for line in f:
            c = line.rstrip("\n").split("\t")
            rows[int(c[0], 16)] = c
    return rows


def resolve(funcs, key):
    try:
        va = int(key, 16)
        if va in funcs:
            return va
        best = max((v for v in funcs if v <= va), default=None)
        if best is not None and va < best + int(funcs[best][1]):
            return best
    except ValueError:
        pass
    for v, c in sorted(funcs.items()):
        if key in c[2]:
            return v
    sys.exit("no function matches %s" % key)


def block(path, va, header):
    want = re.compile(header % va)
    out, on = [], False
    with open(path, encoding="utf-8") as f:
        for line in f:
            if want.search(line):
                on = True
            elif on and line.startswith("/* ===== "):
                break
            if on:
                out.append(line)
    return "".join(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("key")
    ap.add_argument("--ed", default="dx9")
    ap.add_argument("--asm", action="store_true")
    ap.add_argument("--xrefs", action="store_true")
    a = ap.parse_args()
    d = os.path.join(EPHE, "decompiled-ida", a.ed)
    funcs = load_funcs(d)
    va = resolve(funcs, a.key)
    c = funcs[va]
    if a.xrefs:
        name = lambda x: funcs[int(x, 16)][2] if x and int(x, 16) in funcs else "?"
        print("%08x %s size=%s cc=%s proto=%s" % (va, c[2], c[1], c[4], c[8]))
        print("callers:", ", ".join("%s(%s)" % (x, name(x)) for x in c[6].split(",") if x))
        print("callees:", ", ".join("%s(%s)" % (x, name(x)) for x in c[7].split(",") if x))
        with open(os.path.join(d, "data_xrefs.tsv"), encoding="utf-8") as f:
            refs = sorted({(l.split("\t")[0], l.split("\t")[1], l.split("\t")[4].strip()) for l in f
                           if l.split("\t")[2] == "%08x" % va})
        print("data:", ", ".join("%s %s(%s)" % (k, t, n) for t, n, k in refs))
        return
    if a.asm:
        lines = []
        with open(os.path.join(d, "all_ida.asm"), encoding="utf-8") as f:
            on = False
            for line in f:
                if line.startswith("%08x " % va):
                    on = True
                if on:
                    if line == "\n":
                        break
                    lines.append(line)
        sys.stdout.write("".join(lines))
    else:
        sys.stdout.write(block(os.path.join(d, "all_ida.c"), va, r"^/\* ===== .* @ 0x%08x "))


if __name__ == "__main__":
    main()
