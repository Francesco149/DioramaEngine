#!/usr/bin/env python3
"""blocks.py — which basic blocks of Felghana's ported functions no filed play has entered in pure retail, and which altered calls did.

  tools/cap python3 tools/port/blocks.py list             $DIORAMA_EPHE/xgame/blocks-ysf.in: the start of every block of every function with a row
                                                          (perturb.py's walk of the code from each entry, jump tables included)
  python3 tools/farm/farm.py scen . --ed ysf -j 3 --coverage $DIORAMA_EPHE/xgame/blocks-ysf.in      pure retail over all plays (it prints the batch)
  tools/cap python3 tools/port/blocks.py map BATCH ..     blocks-ysf.tsv: function, name, module, area, blocks, bytes, blocks / bytes never entered, of those
                                                          blocks / bytes no altered call compared equal either (every *-perturb batch, and blocks-ysf-compared.txt
                                                          = what earlier batches gave), their VAs
  tools/port/blocks.py top [N] [RE]                       the functions by those last bytes (RE on module, area or name); `areas`: the page's table
  tools/port/blocks.py show VA                            the runs of blocks one function is left with: first and last address, bytes

Several batches merge (the new plays alone, beside a full run). crt and platform are left out."""
import glob
import os
import re
import sys
from bisect import bisect_right
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
EPHE = os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine")
OUT = os.path.join(EPHE, "xgame", "blocks-ysf")
ALT = OUT + "-compared.txt"
SKIP = ("crt", "platform")


def graph():
    os.environ["DE_ED"] = "ysf"
    sys.path.insert(0, os.path.join(ROOT, "tools", "rhost"))
    import perturb
    g = perturb.YsfGraph()
    a = [l.split("\t") for l in open(os.path.join(HERE, "areas.tsv"), encoding="utf-8") if l[0] not in "#l"]
    lo, nm = [int(c[0], 16) for c in a], [c[1] for c in a]
    g.area = {f: nm[bisect_right(lo, f) - 1] for f in g.led}
    g.blk = defaultdict(list)
    for b in g.B:
        if g.area[g.fn[b]] not in SKIP and g.led[g.fn[b]][2] not in SKIP and g.ins[b]:
            g.blk[g.fn[b]].append((b, g.ins[b][-1].address + g.ins[b][-1].size - b))
    return g


def vas(paths, tag=None):
    out = set()
    for p in paths:
        for l in open(p, errors="replace"):
            c = l.split()
            if tag is None and c:
                out.add(int(c[0], 16))
            elif tag and l.startswith(tag) and len(c) > 2 and int(c[2]) > 0:
                out.add(int(c[1], 16))
    return out


def compared():
    """blocks an altered call entered with the port equal to retail: every *-perturb batch on disk and what earlier ones gave (ALT; batches are scratch)"""
    alt = vas(glob.glob(os.path.join(EPHE, "rhost-runs", "*-perturb", "*", "perturb.txt")), "O ")
    if os.path.exists(ALT):
        alt |= vas([ALT])
    with open(ALT, "w") as f:
        f.write("".join(f"{b:08x}\n" for b in sorted(alt)))
    return alt


def rows():
    return [l.rstrip("\n").split("\t") for l in open(OUT + ".tsv", encoding="utf-8")][1:]


def main():
    c, a = (sys.argv[1:2] or [""])[0], sys.argv[2:]
    if c == "list":
        g = graph()
        v = [b for f in sorted(g.blk) for b, _ in g.blk[f]]
        with open(OUT + ".in", "w") as f:
            f.write("".join(f"{b:08x}\n" for b in v))
        print(f"{len(v)} blocks of {len(g.blk)} functions → {OUT}.in")
    elif c == "map":
        g = graph()
        runs = os.path.join(EPHE, "rhost-runs")
        cov = [p for b in a for p in glob.glob(os.path.join(runs, os.path.basename(b.rstrip("/")), "*", "coverage.txt"))]
        if not cov:
            sys.exit("blocks: no coverage.txt in " + " ".join(a))
        hit, alt = vas(cov), compared()
        with open(OUT + ".tsv", "w") as f:
            f.write("va\tname\tmodule\tarea\tblocks\tbytes\tnever\tnever_bytes\tleft\tleft_bytes\tleft_vas\n")
            for v in sorted(g.blk):
                n = [x for x in g.blk[v] if x[0] not in hit]
                r = [x for x in n if x[0] not in alt]
                size = lambda k: sum(s for _, s in k)
                f.write("\t".join(map(str, (f"{v:x}", g.led[v][1], g.led[v][2], g.area[v], len(g.blk[v]), size(g.blk[v]), len(n), size(n), len(r), size(r),
                                            " ".join(f"{b:x}+{s:x}" for b, s in r)))) + "\n")
        print(f"{len(cov)} plays → {OUT}.tsv")
    elif c == "top":
        t = sorted((r for r in rows() if len(a) < 2 or re.search(a[1], " ".join(r[1:4]))), key=lambda r: -int(r[9]))
        for r in t[:int(a[0]) if a else 60]:
            print(f"{r[0]} {r[1]:26s} {r[2]:10s} {r[3]:9s} bytes {r[5]:>6s}  never {r[6]:>4s} / {r[7]:>6s}  left {r[8]:>4s} / {r[9]:>6s}")
    elif c == "areas":
        t = defaultdict(lambda: [0] * 5)
        for r in rows():
            for k in (r[3], "all"):
                for i, n in enumerate((1, int(r[5]), int(r[7]), int(r[9]), int(r[7] == r[5]))):
                    t[k][i] += n
        print("| area | functions | bytes | never entered | left after altered calls | functions never entered whole |\n|---|---|---|---|---|---|")
        for k, n in sorted(t.items(), key=lambda x: -x[1][3]):
            print(f"| {k} | {n[0]} | {n[1]} | {n[2]} | {n[3]} | {n[4]} |")
    elif c == "show":
        r = next(r for r in rows() if int(r[0], 16) == int(a[0], 16))
        k = [(int(x, 16), int(y, 16)) for x, y in (z.split("+") for z in r[10].split())]
        out = []
        for b, s in k:
            if out and b - out[-1][1] <= 3:
                out[-1][1] = b + s
            else:
                out.append([b, b + s])
        print(" ".join(f"{x:x}-{y:x}({y - x})" for x, y in out))
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
