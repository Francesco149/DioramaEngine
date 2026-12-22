#!/usr/bin/env python3
"""crosswalk.py — match the functions of two Napishtim-engine games (default: Felghana `ysf` → Ys VI `dx9`).

Inputs: two IDA exports of the SAME exporter (tools/ida/ida.py export ysf dx9 yso):
  $DIORAMA_EPHE/decompiled-ida/<ed>/{fingerprints.jsonl,functions_ida.tsv,all_ida.asm}; docs/port-ledger.md (which Ys VI
  functions the port has, and in which src file).
Tiers (a function is matched once, best tier first):
  B  identical bytes with the address operands masked, unique on both sides
  M  identical mnemonic sequence + CFG shape, unique on both sides
  S  the same string literals (unique on both sides), size within 40 %
  P  callees of a matched pair, paired by position (same callee count, close shapes); to a fixpoint
  C  both called at the same place of a matched pair's aligned instructions (calls-<a>-<b>.tsv, written by datawalk.py from
     the previous crosswalk; --iterate runs the two in turns until the counts stand still)
  A  aligned: between two neighbouring anchors (both games link the same objects in the same order) the unmatched functions
     are paired in order by a DP over instruction similarity (opcode sequence ratio + shared constants), ratio ≥ --min
Every pair is a LEAD, never evidence: the port still verifies against the game's own code under rhost.
Out (derived from the user's binaries: never committed): $DIORAMA_EPHE/xgame/<a>-<b>.tsv; stdout = the summary
(docs/findings/engine-overlap.md quotes it).
  python3 tools/xgame/crosswalk.py [A B] [--min 0.55] [--by-file]
"""
import argparse
import bisect
import collections
import difflib
import json
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
EPHE = os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine")
IDA = os.environ.get("DIORAMA_IDA_LOCAL", os.path.join(EPHE, "decompiled-ida"))


def load(ed):
    d = os.path.join(IDA, ed)
    fs = {}
    for line in open(os.path.join(d, "fingerprints.jsonl"), encoding="utf-8"):
        r = json.loads(line)
        fs[r["va"]] = r
    # opcode tokens per function: mnemonic + operand shape (registers / memory / immediate class), addresses dropped
    cur, toks = None, collections.defaultdict(list)
    for line in open(os.path.join(d, "all_ida.asm"), encoding="utf-8", errors="replace"):
        if not line.strip():
            continue
        try:
            va = int(line[:8], 16)
        except ValueError:
            continue
        if va in fs:
            cur = va
        if cur is None:
            continue
        body = line[10:].split(";")[0].strip()
        p = body.split(None, 1)
        if not p:
            continue
        ops = p[1] if len(p) > 1 else ""
        shape = ",".join("m" if "[" in o or "ds:" in o or "ptr" in o else
                         "r" if re.fullmatch(r"\s*(e?[abcd]x|[abcd][lh]|e?[sd]i|e?[sb]p|st(\(\d\))?|xmm\d)\s*", o) else "i"
                         for o in ops.split(",")) if ops else ""
        toks[cur].append(p[0] + " " + shape)
    for va, r in fs.items():
        r["toks"] = toks.get(va, [])
        r["cset"] = set(c for c in r["consts"] if c not in (0, 1, 2, 4, 8, 0xffffffff))
    return fs


def ledger():
    out = {}
    p = os.path.join(ROOT, "docs", "port-ledger.md")
    for l in open(p, encoding="utf-8"):
        m = re.match(r"\| `0x([0-9a-f]+)` \| `([^`]*)` \| (\d+) \| (game|lib) \| (.*?) \| (.*) \|$", l)
        if m:
            src = [s.strip()[4:] for s in m.group(6).split(",") if s.strip().endswith(".c")]
            out[int(m.group(1), 16)] = (m.group(4), m.group(5).strip("`"), ",".join(src))
    return out


def uniq(fs, key):
    idx = collections.defaultdict(list)
    for va, r in fs.items():
        k = key(r)
        if k is not None:
            idx[k].append(va)
    return {k: v[0] for k, v in idx.items() if len(v) == 1}


def close(a, b, tol):
    return abs(a - b) <= tol * max(a, b, 1)


def sim(x, y):
    if not close(x["size"], y["size"], 0.6):
        return 0.0
    a, b = x["toks"], y["toks"]
    if not a or not b:
        return 0.0
    if len(a) > 3000 or len(b) > 3000:      # huge functions: multiset overlap (SequenceMatcher is quadratic)
        ca, cb = collections.Counter(a), collections.Counter(b)
        s = sum((ca & cb).values()) / max(len(a), len(b))
    else:
        m = difflib.SequenceMatcher(None, a, b, autojunk=False)
        if m.real_quick_ratio() < 0.4 or m.quick_ratio() < 0.4:
            return 0.0
        s = m.ratio()
    if x["cset"] or y["cset"]:
        j = len(x["cset"] & y["cset"]) / len(x["cset"] | y["cset"])
        s = 0.75 * s + 0.25 * j
    if x["strs"] and y["strs"]:
        s = 0.8 * s + 0.2 * (len(set(x["strs"]) & set(y["strs"])) / len(set(x["strs"]) | set(y["strs"])))
    return s


def align(A, B, la, lb, minr):
    """order-preserving best pairing of two unmatched runs"""
    n, m = len(la), len(lb)
    if not n or not m or n * m > 90000:
        return []
    S = [[sim(A[x], B[y]) for y in lb] for x in la]
    D = [[0.0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            best = max(D[i + 1][j], D[i][j + 1])
            if S[i][j] >= minr:
                w = S[i][j] * min(len(A[la[i]]["toks"]), 60)      # long functions weigh more
                best = max(best, D[i + 1][j + 1] + w)
            D[i][j] = best
    out, i, j = [], 0, 0
    while i < n and j < m:
        if S[i][j] >= minr and abs(D[i][j] - (D[i + 1][j + 1] + S[i][j] * min(len(A[la[i]]["toks"]), 60))) < 1e-9:
            out.append((la[i], lb[j], S[i][j]))
            i, j = i + 1, j + 1
        elif D[i + 1][j] >= D[i][j + 1]:
            i += 1
        else:
            j += 1
    return out


def monotone(pairs):
    """the longest chain of pairs increasing on both sides: the anchors whose order agrees"""
    pairs = sorted(pairs)
    tails, back, idx = [], {}, []
    for k, (a, b) in enumerate(pairs):
        p = bisect.bisect_left(tails, b)
        if p == len(tails):
            tails.append(b); idx.append(k)
        else:
            tails[p] = b; idx[p] = k
        back[k] = idx[p - 1] if p else None
    out, k = [], idx[-1] if idx else None
    while k is not None:
        out.append(pairs[k]); k = back[k]
    return out[::-1]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("eds", nargs="*", default=["ysf", "dx9"])
    ap.add_argument("--min-size", type=int, default=8)
    ap.add_argument("--min", type=float, default=0.55)
    ap.add_argument("--iterate", action="store_true", help="crosswalk and datawalk in turns until no pair is added")
    ap.add_argument("--by-file", action="store_true", help="per Ys VI port module: how much of it has a twin")
    a = ap.parse_args()
    ea, eb = a.eds
    if a.iterate:
        import subprocess
        import sys
        f, n = os.path.join(EPHE, "xgame", f"calls-{ea}-{eb}.tsv"), -1
        if os.path.exists(f):
            os.remove(f)
        for _ in range(8):
            for c in (["crosswalk.py", ea, eb, "--min", str(a.min)], ["datawalk.py", ea, eb]):
                subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), c[0])] + c[1:], check=True, stdout=subprocess.DEVNULL)
            k = sum(1 for l in open(os.path.join(EPHE, "xgame", f"{ea}-{eb}.tsv")) if l.split("\t")[6].strip())
            print("pairs:", k, flush=True)
            if k <= n:
                break
            n = k
    A0, B0 = load(ea), load(eb)
    keep = lambda r: r["size"] >= a.min_size and not r["thunk"]
    A = {k: v for k, v in A0.items() if keep(v)}
    B = {k: v for k, v in B0.items() if keep(v)}
    match, tier, score, used = {}, {}, {}, set()

    def take(x, y, t, s=1.0):
        if x in match or y in used:
            return False
        match[x], tier[x], score[x] = y, t, s
        used.add(y)
        return True

    for t, key in (("B", lambda r: (r["bhash"], r["size"])),
                   ("M", lambda r: (r["mhash"], r["nb"], r["ne"]) if r["ninsn"] >= 8 else None),
                   ("S", lambda r: tuple(r["strs"]) if r["strs"] else None)):
        ai = uniq({k: v for k, v in A.items() if k not in match}, key)
        bi = uniq({k: v for k, v in B.items() if k not in used}, key)
        for k, x in ai.items():
            y = bi.get(k)
            if y is not None and (t != "S" or (close(A[x]["size"], B[y]["size"], 0.4) and sim(A[x], B[y]) >= 0.35)):
                take(x, y, t)

    def propagate():
        ch = True
        while ch:
            ch = False
            for x, y in list(match.items()):
                cl, rl = A0[x]["callees"], B0[y]["callees"]
                if len(cl) != len(rl):
                    continue
                for u, v in zip(cl, rl):
                    if u in match or v in used or u not in A or v not in B:
                        continue
                    if close(A[u]["size"], B[v]["size"], 0.25) and sim(A[u], B[v]) >= max(0.6, a.min):
                        ch |= take(u, v, "P", sim(A[u], B[v]))

    propagate()
    cf = os.path.join(EPHE, "xgame", f"calls-{ea}-{eb}.tsv")
    if os.path.exists(cf):
        cand = [l.rstrip("\n").split("\t") for l in open(cf)][1:]
        for u, v, n, _ in sorted(cand, key=lambda c: -int(c[2])):
            u, v = int(u, 16), int(v, 16)
            if u in A and v in B and u not in match and v not in used:
                s = sim(A[u], B[v])
                if s >= 0.3 or int(n) >= 3:
                    take(u, v, "C", s)
        propagate()
    for _ in range(4):
        before = len(match)
        chain = [(0, 0)] + monotone([(x, y) for x, y in match.items()]) + [(1 << 40, 1 << 40)]
        ak, bk = sorted(A), sorted(B)
        for (x0, y0), (x1, y1) in zip(chain, chain[1:]):
            la = [k for k in ak[bisect.bisect_right(ak, x0):bisect.bisect_left(ak, x1)] if k not in match]
            lb = [k for k in bk[bisect.bisect_right(bk, y0):bisect.bisect_left(bk, y1)] if k not in used]
            for x, y, s in align(A, B, la, lb, a.min):
                take(x, y, "A", s)
        propagate()
        if len(match) == before:
            break

    led = ledger() if eb == "dx9" else {}
    os.makedirs(os.path.join(EPHE, "xgame"), exist_ok=True)
    out = os.path.join(EPHE, "xgame", f"{ea}-{eb}.tsv")
    with open(out, "w") as o:
        o.write(f"{ea}_va\t{ea}_name\t{ea}_size\tlib\ttier\tscore\t{eb}_va\t{eb}_name\t{eb}_size\tport_hook\tport_src\n")
        for x in sorted(A):
            y = match.get(x)
            l = led.get(y, ("", "", ""))
            o.write("%06x\t%s\t%d\t%d\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n" % (
                x, A[x]["name"], A[x]["size"], A[x]["lib"], tier.get(x, "-"), "%.2f" % score[x] if y else "",
                "%06x" % y if y else "", B[y]["name"] if y else "", B[y]["size"] if y else "", l[1], l[2]))

    def pct(n, d):
        return 100.0 * n / max(d, 1)
    for label, sel in (("all", lambda r: True), ("game code (FLIRT library excluded)", lambda r: not r["lib"])):
        S = {k: v for k, v in A.items() if sel(v)}
        tot = sum(v["size"] for v in S.values())
        ms = [k for k in S if k in match]
        print(f"{ea} {label}: {len(S)} fns {tot} B; twins in {eb}: {len(ms)} fns ({pct(len(ms), len(S)):.1f} %), "
              f"{sum(S[k]['size'] for k in ms)} B ({pct(sum(S[k]['size'] for k in ms), tot):.1f} %)")
        c = collections.defaultdict(lambda: [0, 0])
        for k in ms:
            g = tier[k] if tier[k] in "BM" else tier[k] + (">=.9" if score[k] >= .9 else ">=.75" if score[k] >= .75 else "<.75")
            c[g][0] += 1; c[g][1] += S[k]["size"]
        print("   " + ", ".join(f"{g}: {n} fns / {b} B ({pct(b, tot):.1f} %)" for g, (n, b) in sorted(c.items())))
        if led:
            pm = [k for k in ms if match[k] in led]
            print(f"   twin already ported for Ys VI: {len(pm)} fns, {sum(S[k]['size'] for k in pm)} B ({pct(sum(S[k]['size'] for k in pm), tot):.1f} %)")
    Bg = {k: v for k, v in B.items() if not v["lib"]}
    bu = [k for k in Bg if k in used]
    print(f"{eb} game code with a {ea} twin: {len(bu)}/{len(Bg)} fns, {pct(sum(Bg[k]['size'] for k in bu), sum(v['size'] for v in Bg.values())):.1f} % of bytes")
    un = sorted((k for k in A if k not in match and not A[k]["lib"]), key=lambda k: -A[k]["size"])
    print(f"largest {ea} game functions without a twin: " + ", ".join(f"{k:x} {A[k]['size']}" for k in un[:25]))
    if a.by_file and led:
        mods = collections.defaultdict(lambda: [0, 0, 0, 0])
        inv = {v: k for k, v in match.items()}
        for y, (kind, hook, src) in led.items():
            if kind != "game" or y not in B:
                continue
            m = mods[src.split(",")[0]]
            m[0] += 1; m[1] += B[y]["size"]
            if y in inv:
                m[2] += 1; m[3] += B[y]["size"]
        for s, (n, b, tn, tb) in sorted(mods.items(), key=lambda kv: -kv[1][1]):
            print(f"  {s:16} {tn:3}/{n:3} fns {tb:6}/{b:6} B {pct(tb, b):5.1f} %")
    print("-> " + out)


if __name__ == "__main__":
    main()
