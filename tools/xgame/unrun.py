#!/usr/bin/env python3
"""unrun.py — Felghana's game functions no scenario has ever entered, by area (tools/port/areas.tsv; crt and platform left out).

  DE_ED=ysf python3 tools/rhost/rhost.py coverage -j 3 --target farm      # writes …/<batch>-coverage/coverage_union.tsv
  python3 tools/xgame/unrun.py [UNION.tsv..] [--area A ..] [--callers]    # default: the newest batch's union

Several unions are merged (a full run plus the new scenarios alone). One line per function: VA, bytes, the port's name
(docs/port-ledger-ysf.md) or IDA's; --callers adds who calls it (`ran` marks a caller some scenario did enter: the branch
that leads there is what is missing) and the strings it names. Summary first. Page from it: docs/game-ysf/unrun.md."""
import argparse
import glob
import os
import re
from bisect import bisect_right

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
EPHE = os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine")
IDA = os.path.join(os.environ.get("DIORAMA_IDA_LOCAL", os.path.join(EPHE, "decompiled-ida")), "ysf")
SKIP = ("crt", "platform")


def table(path):
    with open(path, encoding="utf-8", errors="replace") as f:
        head = f.readline().rstrip("\n").split("\t")
        for line in f:
            yield dict(zip(head, line.rstrip("\n").split("\t")))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("union", nargs="*")
    ap.add_argument("--area", action="extend", nargs="+")
    ap.add_argument("--callers", action="store_true")
    a = ap.parse_args()
    unions = a.union or sorted(glob.glob(os.path.join(EPHE, "rhost-runs", "*-coverage", "coverage_union.tsv")))[-1:]
    hit = {int(r["va"], 16) for u in unions for r in table(u)}
    areas = [l.rstrip("\n").split("\t") for l in open(os.path.join(ROOT, "tools", "port", "areas.tsv"), encoding="utf-8") if l[0] not in "#l"]
    lo, names = [int(c[0], 16) for c in areas], [c[1] for c in areas]
    port = {}
    for m in re.finditer(r"^\| `0x([0-9a-f]+)` \| `[^`]*` \| \d+ \| \w+ \| (?:`[^`]*`: `([^`]*)`)?",
                         open(os.path.join(ROOT, "docs", "port-ledger-ysf.md"), encoding="utf-8").read(), re.M):
        port[int(m[1], 16)] = m[2] or "(cited)"
    fns = {int(r["va"], 16): r for r in table(os.path.join(IDA, "functions_ida.tsv"))}
    area = lambda va: names[bisect_right(lo, va) - 1]
    game = [v for v, r in fns.items() if r["flirt_lib"] != "1" and v >= lo[0] and area(v) not in SKIP]
    un = sorted(v for v in game if v not in hit)
    size = lambda vs: sum(int(fns[v]["size"]) for v in vs)
    strs = {}
    if a.callers:
        for r in table(os.path.join(IDA, "data_xrefs.tsv")):
            f = int(r.get("func_va") or "0", 16)
            if r.get("string") and f in fns:
                strs.setdefault(f, []).append(r["string"])
    print(f"# unions: {', '.join(os.path.basename(os.path.dirname(u)) for u in unions)}")
    print(f"never entered: {len(un)} of {len(game)} game functions, {size(un)} of {size(game)} bytes (crt, platform left out); "
          f"{sum(v in port for v in un)} of them ported")
    print("area: unrun/all (bytes unrun; ported among the unrun)")
    for n in names:
        g = [v for v in game if area(v) == n]
        u = [v for v in un if area(v) == n]
        if u:
            print(f"  {n}: {len(u)}/{len(g)} ({size(u)}; {sum(v in port for v in u)})")
    for n in a.area or names:
        u = [v for v in un if area(v) == n]
        if not u:
            continue
        print(f"\n## {n}")
        for v in u:
            line = f"0x{v:x} {int(fns[v]['size']):6d} {port.get(v) or fns[v]['name']}"
            if a.callers:
                cs = [int(c, 16) for c in fns[v]["callers"].split(",") if c]
                line += "  <- " + (",".join(f"{port.get(c) or f'0x{c:x}'}{'(ran)' if c in hit else ''}" for c in cs[:5]) or "pointer only")
                s = strs.get(v)
                if s:
                    line += "  " + repr(s[:3])[:120]
            print(line)


if __name__ == "__main__":
    main()
