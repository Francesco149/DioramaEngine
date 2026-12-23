#!/usr/bin/env python3
"""probe.py — plays an enemy state no scenario has: a filed play whose monsters run other states' updates (Felghana; docs/plans/ysf-porting.md §7).

  tools/port/probe.py make BASE OLD=NEW [OLD=NEW ..]    tests/scenarios-ysf/tmp-probe-BASE-NEW-NEW..: BASE's trace + one poke a pair at frame 2, retail's
                                                        table of updates (.data 0x591350) at OLD = the VA of NEW's (docs/findings/ysf-enemy-states.tsv)
  tools/port/probe.py expect        after `pb hybrid --only '^tmp-probe'`: each probe's expected.json = its pure run (`pb perturb` compares with it)
  tools/port/probe.py rm            every tmp-probe- gone (never commit one)

BASE's states: the table's `ran` column (game-over: 4 and 5, 3,319 frames; leg-02: 3 .. 5; leg-03: 3 .. 6, 11). The monsters keep their own kind, sprite and stats;
the walk comes from NEW's record, a motion the sprite does not have is refused as in retail. Then as any scenario: pb hybrid / shadow / perturb --only '^tmp-probe'.
"""
import glob
import json
import os
import shutil
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SCEN = os.path.join(ROOT, "tests", "scenarios-ysf")
TABLE = 0x591350


def updates():
    out = {}
    with open(os.path.join(ROOT, "docs/findings/ysf-enemy-states.tsv"), encoding="utf-8") as f:
        next(f)
        for l in f:
            c = l.split("\t")
            out[int(c[0])] = int(c[1], 16)
    return out


def main(a):
    if a[:1] == ["make"] and len(a) > 2:
        va, pairs = updates(), [tuple(int(x) for x in s.split("=")) for s in a[2:]]
        name = "tmp-probe-" + "-".join([a[1]] + [str(n) for _, n in pairs])
        d = os.path.join(SCEN, name)
        os.makedirs(d, exist_ok=True)
        lines = open(os.path.join(SCEN, a[1], "trace.jsonl"), encoding="utf-8").read().rstrip("\n").split("\n")
        assert '"end"' in lines[-1] and not any('"poke"' in l for l in lines), a[1]
        lines[-1:-1] = [json.dumps({"frame": 2, "poke": f"{TABLE + 4 * o:x}={va[n]}"}) for o, n in pairs]
        open(os.path.join(d, "trace.jsonl"), "w", encoding="utf-8").write("\n".join(lines) + "\n")
        shutil.copy(os.path.join(SCEN, a[1], "expected.json"), d)
        print(name)
    elif a == ["expect"]:
        pure = json.load(open(os.path.join(ROOT, "build/rhost-ysf/pure.json")))
        last = {k.split()[0]: r for k, r in pure.items() if k.split()[1] == "whole"}
        for d in sorted(glob.glob(os.path.join(SCEN, "tmp-probe-*"))):
            p, r = os.path.join(d, "expected.json"), last.get(os.path.basename(d))
            if not r:
                print(os.path.basename(d), "no pure run of this build")
                continue
            e = json.load(open(p))
            e.update({k: r[k] for k in ("frame", "mt", "state_sem", "d3d")})
            json.dump(e, open(p, "w"), indent=1)
    elif a == ["rm"]:
        for d in glob.glob(os.path.join(SCEN, "tmp-probe-*")):
            shutil.rmtree(d)
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv[1:])
