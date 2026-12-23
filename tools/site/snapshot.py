#!/usr/bin/env python3
"""snapshot.py — what the web page's two maps need and the public build cannot compute (it has neither the exes nor the coverage runs):
one line per function of each exe with the ranges a play has not run.

  tools/cap python3 tools/site/snapshot.py vi            from $DIORAMA_EPHE/gaps (blocks_in.txt, hitblocks.txt, perturbed.tsv: tools/rhost/blocks.py)
  tools/cap python3 tools/site/snapshot.py f BATCH ..    from the coverage batches of `farm.py scen . --ed ysf --coverage xgame/blocks-ysf.in` (tools/port/blocks.py)

  tools/cap python3 tools/site/snapshot.py saves         site/saves.tsv: the last save each story leg wrote (slot, level, HP, gold, place), read from the kept profiles

Writes site/map-vi.tsv, site/map-f.tsv: `va size kind altered never` (hex, ranges START+LEN joined by blanks). kind:
  g  the game's, its blocks measured            u  the game's, its blocks not measured
  l  C runtime / library (FLIRT)                s  Steam's / Galaxy's glue
  d  dead: no call from a live function, its address nowhere in the exe (fixed point)
altered = never run by a play, compared equal in altered calls; never = neither. Which functions are OURS is not in here: build.py takes that from the
ledgers, so the maps follow the port without a new snapshot; the ranges age until the next one (the date is in the first line).
"""
import datetime
import glob
import hashlib
import importlib.util
import json
import os
import re
import struct
import subprocess
import sys
from bisect import bisect_right

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
EPHE = os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine")
IDA = {"vi": "dx9", "f": "ysf"}
EXE = {"vi": os.path.join(os.environ.get("DIORAMA_GAME", "/mnt/ephemeral/ys6-decomp/game"), "ys6_win_dx9.exe"),
       "f": os.path.join(EPHE, "game", "ysf", "ysf_win_dx9.exe")}
LEDGER = {"vi": "port-ledger.md", "f": "port-ledger-ysf.md"}
PLATFORM = re.compile(r"Listener|Galaxy|Steam|^Handler_|___Handler", re.I)


def functions(ed):
    out = {}
    for l in open(os.path.join(EPHE, "decompiled-ida", IDA[ed], "functions_ida.tsv"), encoding="utf-8"):
        c = l.rstrip("\n").split("\t")
        if c[0] != "va":
            out[int(c[0], 16)] = {"size": int(c[1]), "name": c[2], "lib": c[3] == "1", "callers": [int(x, 16) for x in c[6].split(",") if x]}
    return out


def text(ed):
    b = open(EXE[ed], "rb").read()
    pe = struct.unpack_from("<I", b, 0x3C)[0]
    n, opt = struct.unpack_from("<H", b, pe + 6)[0], struct.unpack_from("<H", b, pe + 20)[0]
    for i in range(n):
        o = pe + 24 + opt + 40 * i
        if b[o:o + 5] == b".text":
            vs, va, _, ra = struct.unpack_from("<4I", b, o + 8)
            return b, 0x400000 + va, vs, ra
    sys.exit("snapshot: no .text")


def dead(ed, F, cited):
    """not cited, no library: nothing live calls it and no byte of the exe holds its address"""
    b = text(ed)[0]
    named = {v for v in F if v not in cited and not F[v]["lib"] and struct.pack("<I", v) in b}
    d = {v for v in F if v not in cited and not F[v]["lib"] and v not in named}
    while True:
        live = {v for v in d if any(c not in d for c in F[v]["callers"])}
        if not live:
            return d
        d -= live


def platform(ed, F, cited):
    if ed == "f":                                        # tools/port/areas.tsv names the stretch
        a = [l.split("\t") for l in open(os.path.join(ROOT, "tools", "port", "areas.tsv"), encoding="utf-8") if l[0] not in "#l"]
        lo = [int(c[0], 16) for c in a]
        return {v for v in F if v not in cited and a[bisect_right(lo, v) - 1][1] == "platform"}
    # Ys VI has no such list. The linker keeps a source file's functions together: a stretch without one ported function that holds a function named after
    # Steam's / Galaxy's classes; and what only the start-up of the platform (src/gplatform.c) or such a function calls.
    glue = {int(m[1], 16) for l in open(os.path.join(ROOT, "docs", LEDGER[ed]), encoding="utf-8") if "gplatform.c" in l for m in [re.match(r"\| `(0x\w+)`", l)] if m}
    s, run = set(), []
    for v in sorted(F) + [None]:
        if v is None or v in cited:
            if any(PLATFORM.search(F[x]["name"]) for x in run):
                s |= {x for x in run if not F[x]["lib"]}
            run = []
        else:
            run.append(v)
    while True:
        more = {v for v in F if v not in cited and v not in s and not F[v]["lib"] and F[v]["callers"] and all(c in s or c in glue for c in F[v]["callers"])}
        if not more:
            return s
        s |= more


def ranges(blocks):
    out = []
    for a, n in sorted(blocks):
        if out and a - out[-1][1] <= 3:
            out[-1][1] = a + n
        else:
            out.append([a, a + n])
    return " ".join(f"{a:x}+{b - a:x}" for a, b in out)


def measured(ed, F, batches):
    """→ {function: [(block, bytes, run, altered)]}, plays"""
    starts = sorted(F)
    if ed == "vi":
        vas = lambda n: {int(l.split()[0], 16) for l in open(os.path.join(EPHE, "gaps", n)) if l.strip()}
        B, hit, alt = sorted(vas("blocks_in.txt")), vas("hitblocks.txt"), vas("perturbed.tsv")
        fn = {b: starts[bisect_right(starts, b) - 1] for b in B}
        out = {}
        for b, nx in zip(B, B[1:] + [1 << 32]):
            f = fn[b]
            n = min(nx, f + F[f]["size"]) - b
            if n > 0:
                out.setdefault(f, []).append((b, n, b in hit, b in alt))
        return out, sum(os.path.exists(os.path.join(d, "trace.jsonl")) for d in glob.glob(os.path.join(ROOT, "tests", "scenarios", "*")))
    # by path: tools/rhost has a blocks.py too, and graph() needs that one under the name `blocks`
    spec = importlib.util.spec_from_file_location("ysfblocks", os.path.join(ROOT, "tools", "port", "blocks.py"))
    blocks = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(blocks)
    g = blocks.graph()
    runs = os.path.join(EPHE, "rhost-runs")
    cov = [p for b in batches for p in glob.glob(os.path.join(runs, b, "*", "coverage.txt"))]
    if not cov:
        sys.exit("snapshot: no coverage.txt in " + " ".join(batches))
    hit, alt = blocks.vas(cov), blocks.vas(glob.glob(os.path.join(runs, "*-perturb", "*", "perturb.txt")), "O ")
    return {f: [(b, n, b in hit, b in alt) for b, n in g.blk[f]] for f in g.blk}, len(cov)


def saves():
    """a leg's expected.json names its saves by hash; the files are in the kept profiles. New = not in the profile it started from."""
    sha = lambda p: hashlib.sha256(open(p, "rb").read()).hexdigest()[:16]
    main_co = os.environ.get("DIORAMA_SAVES", "/opt/src/DioramaEngine/tests/scenarios/_saves")
    file = {}
    for d in (os.path.join(EPHE, "profiles"), os.path.join(EPHE, "profiles-ysf"), main_co):
        for p in glob.glob(os.path.join(d, "**", "*.nacci"), recursive=True):
            file[sha(p)] = p
    rows, miss = [], []
    for g, d in (("vi", "scenarios"), ("f", "scenarios-ysf")):
        for t in sorted(glob.glob(os.path.join(ROOT, "tests", d, "leg-*"))):
            name = os.path.basename(t)
            prof = json.load(open(os.path.join(t, "expected.json"))).get("profile") or {}
            head = "".join(l for _, l in zip(range(12), open(os.path.join(t, "trace.jsonl"), encoding="utf-8")))
            ref = (re.search(r'"savefile": "([^"]+)"', head) or [0, "@fresh"])[1]
            if ref.startswith("@scenario:"):
                old = set((json.load(open(os.path.join(ROOT, "tests", d, ref[10:], "expected.json"))).get("profile") or {}).values())
            else:
                old = {sha(p) for p in glob.glob(os.path.join(main_co, os.path.basename(ref), "*.nacci"))}
            new = [(n, h) for n, h in prof.items() if n.endswith(".nacci") and h not in old]
            got = []
            for n, h in new:
                if h not in file:
                    miss.append(f"{name}/{n}")
                    continue
                got.append((n, file[h]))
            for n, p in got:
                out = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "formats", "nacci.py"), "show", p], capture_output=True, text=True).stdout
                m = re.search(r"Lv (\d+) HP (\d+) (?:MP \d+ )?maxHP (\d+) (?:maxMP \d+ )?Exp (\d+) gold (\d+) '([^']*)'", out)
                if not m:
                    sys.exit(f"snapshot: {p}: {out[:200]}")
                rows.append((g, name, int(re.search(r"_(\d+)\.", n)[1]) + 1, *m.groups()))
    last = {}
    for r in rows:                                       # the furthest one: experience, then the slot
        if (r[0], r[1]) not in last or (int(r[6]), r[2]) > (int(last[r[0], r[1]][6]), last[r[0], r[1]][2]):
            last[r[0], r[1]] = r
    with open(os.path.join(ROOT, "site", "saves.tsv"), "w", encoding="utf-8") as f:
        f.write("game\tplay\tslot\tlevel\thp\tmaxhp\texp\tgold\tplace\n" + "".join("\t".join(map(str, r)) + "\n" for r in last.values()))
    print(f"{len(last)} legs with a save; not on disk: {len(miss)} {' '.join(miss[:12])}")


def main():
    ed = (sys.argv[1:2] or [""])[0]
    if ed == "saves":
        return saves()
    if ed not in IDA or (ed == "f") != bool(sys.argv[2:]):
        sys.exit(__doc__)
    F = functions(ed)
    cited = {int(m[1], 16) for m in re.finditer(r"^\| `0x([0-9a-f]+)`", open(os.path.join(ROOT, "docs", LEDGER[ed]), encoding="utf-8").read(), re.M)}
    steam = platform(ed, F, cited)
    gone = dead(ed, F, cited)
    m, plays = measured(ed, F, sys.argv[2:])
    _, lo, size, _ = text(ed)
    rows = []
    for v in sorted(F):
        k = "l" if F[v]["lib"] else "s" if v in steam else "d" if v in gone else "g" if v in m else "u"
        b = m.get(v, [])
        rows.append(f"{v:x}\t{F[v]['size']}\t{k}\t{ranges([x[:2] for x in b if not x[2] and x[3]])}\t{ranges([x[:2] for x in b if not x[2] and not x[3]])}")
    out = os.path.join(ROOT, "site", f"map-{ed}.tsv")
    with open(out, "w", encoding="utf-8") as f:
        f.write(f"# {datetime.date.today()} text {lo:x} {size} plays {plays} — written by tools/site/snapshot.py\nva\tsize\tkind\taltered\tnever\n" + "\n".join(rows) + "\n")
    print(f"{len(rows)} functions, {plays} plays → {out}")


if __name__ == "__main__":
    main()
