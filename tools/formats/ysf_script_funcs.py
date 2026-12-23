#!/usr/bin/env python3
"""ysf_script_funcs — Felghana: which script functions (funcids of the GoScript interpreter, YSF_004b63c0) the scenarios have run, and which
shipped scripts call the others: the playing agent's list (docs/findings/ysf-script-funcs.md).

  python3 tools/formats/ysf_script_funcs.py BATCH_DIR [--write]      BATCH_DIR: a `pb hybrid` batch over all scenarios (its logs' `script-ran` lines)
"""
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gamefs
import xso

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
DOC = os.path.join(ROOT, "docs", "findings", "ysf-script-funcs.md")
GAME = os.path.join(os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine"), "game", "ysf")


def cases():
    """funcid → what its case in src/ysf/script.c does (its first line)"""
    t = open(os.path.join(ROOT, "src", "ysf", "script.c")).read()
    t = t[t.index("switch (fn)"):]
    out = {}
    for m in re.finditer(r"^        ((?:case \d+: ?)+)(.*(?:\n(?!        case |        default).*){0,8})", t, re.M):
        body = " ".join(re.sub(r"/\*.*?\*/", "", m[2], flags=re.S).split())
        for n in re.findall(r"\d+", m[1]):
            out[int(n)] = body.replace("continue;", "").strip(" {") or "nothing"
    return out


def main():
    d = sys.argv[1]
    ran, by = collections.Counter(), collections.defaultdict(set)
    for n in sorted(os.listdir(d)):
        p = os.path.join(d, n, "rhost.log")
        for l in open(p, errors="replace") if os.path.exists(p) else []:
            if l.startswith("script-ran"):
                for t in l.split()[1:]:
                    ran[int(t.split(":")[0])] += int(t.split(":")[1])
                    by[int(t.split(":")[0])].add(n)
    A = gamefs.Archive(GAME)
    use, calls, files = collections.defaultdict(collections.Counter), collections.Counter(), 0
    for nm in A.names(".XSO"):
        b = A.get(nm)
        try:
            x = xso.parse(b)
        except (TypeError, ValueError):
            print("skipped", nm)
            continue
        files += 1
        for ent in x["entries"]:
            for _, op, fn, o in xso.walk(b, x["base"], ent):
                if op == 2:
                    use[fn][nm] += 1
                    calls[fn] += 1
    C = cases()
    left = [f for f in sorted(use) if not ran[f]]
    L = ["# Felghana — script functions no scenario has run", "",
         f"Generated: `python3 tools/formats/ysf_script_funcs.py BATCH --write` (BATCH = a `pb hybrid` over all scenarios; the port counts, `g_yscript_ran`). "
         f"{files:,} shipped scripts call {len(use)} funcids; **{len(use) - len(left)} run by the {len({n for s in by.values() for n in s})} scenarios, {len(left)} never**. "
         "Altered calls cannot reach these: the interpreter opens windows, maps and music mid-call, and its cases need operands of the script's own.", "",
         "Scripts: those with the fewest others first are the cheapest way in. `case` = the first line of its body in `src/ysf/script.c`.", "",
         "| funcid | calls | scripts | where (up to 6) | case |", "|---|---|---|---|---|"]
    for f in left:
        w = [re.sub(r"^MAP\\S_\d\d\\", "", n).replace("\\", "/").removesuffix(".XSO") for n, _ in use[f].most_common(6)]
        L.append(f"| {f} | {calls[f]} | {len(use[f])} | {' '.join(w)} | `{C.get(f, 'NO CASE')[:90].replace('|', chr(92) + '|')}` |")
    cover = collections.Counter(nm for f in left for nm in use[f])
    L += ["", "Scripts that call the most of them: " + ", ".join(f"`{n}` {k}" for n, k in cover.most_common(25)) + ".", "",
          "In the interpreter, but in no shipped script (dead for the game): " + " ".join(str(f) for f in sorted(C) if f not in use) + ".", "",
          "Run by one scenario only: " + ", ".join(f"{f} ({next(iter(s))})" for f, s in sorted(by.items()) if len(s) == 1) + "."]
    t = "\n".join(L) + "\n"
    if "--write" in sys.argv:
        open(DOC, "w").write(t)
    print(t if "--write" not in sys.argv else L[2])


if __name__ == "__main__":
    main()
