#!/usr/bin/env python3
"""evmenu — every row of the developers' event menu (docs/findings/hidden-content.md) as a temporary play, pure retail against the port.

A new game with the menu's switch held (Felghana flag 108 = 0x5c5640, Ys VI flag 87 = 0x579c24), the cursor to the row (sub-pages and a
scene's own questions too: the rows are the funcid-85 calls of the menu map's scripts), then Z at a fixed beat with a short walk now and then.

  evmenu.py [--ed ysf|dx9] list
  evmenu.py [--ed ..] gen  [--only RE] [--after N] [--poke F[-L/S]:VA=V].. [--pause F-L --hold F:DIK:N.. --post F:NAME]   tests/scenarios[-ysf]/tmp-ev-<row>/trace.jsonl (never commit them; `rm`)
  evmenu.py [--ed ..] run  [--only RE] [-j N] [--modes pure,hybrid,standalone] [--extra ARGS] [--tsv FILE] [--coverage FILE]
  evmenu.py [--ed ..] rm
RE matches the row's key "04-02 Main4 > Speaking with Berhardt". `run` needs a farm build (farm.py build); results → --tsv (appended).
"""
import argparse
import json
import os
import re
import shutil
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools", "formats"))
EPHE = os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine")
ED = {
    "ysf": dict(game=os.path.join(EPHE, "game", "ysf"), dir="MAP\\S_11\\S_1112\\", root="S_1112", flag="5c5640",
                scen="tests/scenarios-ysf", newgame=(480, 560, 640), poke=(481, 880), menu=900, watch="5c4238,5c4380"),
    "dx9": dict(game=os.environ.get("DIORAMA_GAME", "/mnt/ephemeral/ys6-decomp/game"), dir="MAP\\S_05\\S_0551\\", root="S_0551",
                flag="579c24", scen="tests/scenarios", newgame=(103, 308, 455, 546), poke=(549, 1090), menu=1100, watch="579930,579a6c"),
}
Z, UP, DOWN, LEFT, RIGHT = 44, 200, 208, 203, 205
# scenes that play on for a long while (the epilogue to the credits; a last fight's aftermath)
LONG = {"ysf": r"^(08-|11-14|07-(09|10|11))", "dx9": r"(Ending|Napishtim)"}


def rows(ed):
    """[(key, [cursor index per page], [label per page])], leaves of the menu tree, in the menu's own order"""
    import gamefs
    import xso
    E = ED[ed]
    A = gamefs.Archive(E["game"])

    def page(name):
        b = A.get(E["dir"] + name.upper() + ".XSO")
        if b is None:
            return []
        x = xso.parse(b)
        ent = x["entries"][0]
        ss = xso.strings(b, x["base"], ent)
        return [(ss[d[0]], ss[d[1]] if 0 <= d[1] < len(ss) else None)
                for _pc, op, fn, d in xso.walk(b, x["base"], ent) if op == 2 and fn == 85]

    out = []

    def walk(name, idx, labs, seen):
        for i, (text, target) in enumerate(page(name)):
            if target in ("Back",) or text in ("Back", "Return"):
                continue
            sub = page(target) if target and target.upper() not in seen else []
            if sub:
                walk(target, idx + [i], labs + [text], seen | {target.upper()})
            else:
                key = "-".join(f"{n:02d}" for n in idx + [i]) + " " + " > ".join(t.replace("\\x1", "Adol") for t in labs + [text])
                out.append((key, idx + [i], labs + [text]))

    walk(E["root"], [], [], {E["root"]})
    return out


def scen_name(ed, idx):
    return f"tmp-ev-{'f' if ed == 'ysf' else 'v'}-" + "-".join(f"{n:02d}" for n in idx)


def trace(ed, idx, after, pokes=(), pause=None, holds=(), posts=()):
    E = ED[ed]
    ev = [(0, {"frame": 0, "keys": []})]

    def tap(f, k, hold=4):
        ev.append((f, {"frame": f, "keys": [k]}))
        ev.append((f + hold, {"frame": f + hold, "keys": []}))

    for f in E["newgame"]:
        tap(f, Z, 5)
    for f in range(*E["poke"], 4):
        ev.append((f, {"frame": f, "poke": E["flag"] + "=1"}))
    f = E["menu"]
    for level, n in enumerate(idx):
        if level:
            f += 130                    # the next page is up well within this
        for _ in range(n):
            tap(f, DOWN)
            f += 14
        tap(f + 6, Z)
        f += 6
    picked, end = f, f + after
    f, walks = f + 90, 0
    p0, p1 = map(int, pause.split("-")) if pause else (end, end)
    next_walk = picked + 900
    while f < end:
        if p0 <= f < p1:
            f, next_walk = p1, p1 + 900
        elif f >= next_walk:
            d = (UP, RIGHT, DOWN, LEFT)[walks % 4]
            tap(f, d, 90)
            f += 120
            walks += 1
            next_walk = f + 780
        else:
            tap(f, Z)
            f += 30
    for p in pokes:                       # FRAME[-LAST/STEP]:VA=VALUE (a signed decimal dword)
        when, what = p.split(":", 1)
        first, _, rest = when.partition("-")
        last, _, step = rest.partition("/")
        for g in range(int(first), int(last or first) + 1, int(step or 1)):
            ev.append((g, {"frame": g, "poke": what}))
    for h in holds:                       # FRAME:DIK:FRAMES, a key held: the walk a scene waits for (in --pause)
        g, k, n = map(int, h.split(":"))
        tap(g, k, n)
    ev.append((end, {"frame": end, "keys": []}))
    for p in posts:                       # FRAME:NAME (SCENARIOS.md "post": close = the player closes the window, the ini is written)
        g, name = p.split(":")
        ev.append((int(g), {"frame": int(g), "post": name}))
    ev.sort(key=lambda x: x[0])
    head = ['{"meta": {"edition": "%s"}}' % ed, f"# tools/drive/evmenu.py: the developers' event menu, row {'-'.join(map(str, idx))} (picked by f{picked})"]
    return "\n".join(head + [json.dumps(e) for _, e in ev]) + "\n", picked


def selected(a):
    return [r for r in rows(a.ed) if not a.only or re.search(a.only, r[0])]


def gen(a):
    sel = selected(a)
    for key, idx, _labs in sel:
        d = os.path.join(ROOT, ED[a.ed]["scen"], scen_name(a.ed, idx))
        os.makedirs(d, exist_ok=True)
        after = a.after or (45000 if re.search(LONG[a.ed], key) else 9000)
        open(os.path.join(d, "trace.jsonl"), "w").write(trace(a.ed, idx, after, a.poke or (), a.pause, a.hold or (), a.post or ())[0])
    return sel


def trail(log):
    """the maps (in the order seen at the status lines) and the player's HP at the last one"""
    maps, hp = [], None
    for l in open(log, errors="replace"):
        m = re.match(r"frame \d+ .*?cw=\w+ \w+=(-?\d+) \w+=(-?\d+)", l)
        if m:
            if not maps or maps[-1] != int(m[1]):
                maps.append(int(m[1]))
            hp = struct.unpack("<f", struct.pack("<i", int(m[2])))[0]
    return maps, hp


def run(a):
    sel = gen(a)
    names = {scen_name(a.ed, idx): key for key, idx, _l in sel}
    rx = "^(" + "|".join(names) + ")$"
    res, dirs = {}, {}
    extra = f"--watch {ED[a.ed]['watch']} --log-every 300 {a.extra or ''}".strip()
    for mode in a.modes.split(","):
        cmd = [sys.executable, os.path.join(ROOT, "tools", "farm", "farm.py"), "scen", rx, "--ed", a.ed, "-j", str(a.j), "--extra=" + extra]
        cmd += ["--" + mode] if mode != "pure" else []
        cmd += ["--coverage", a.coverage] if a.coverage else []      # the VAs to watch; each run's coverage.txt lands in its batch
        p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        for l in p.stdout.splitlines():
            m = re.match(rf"\[{mode}: (.*)\]$", l)
            if m:
                dirs[mode] = m[1]
            m = re.match(rf"(tmp-ev-\S+)\s+{mode}\s+(.*)$", l)
            if m and m[1] in names:
                f = m[2].split()
                res.setdefault(m[1], {})[mode] = (f[0], dict(x.split("=", 1) for x in f[1:] if "=" in x))
        if mode not in dirs:
            print(p.stdout[-3000:])
            sys.exit(f"evmenu: the {mode} batch did not report")
        print(f"{mode}: {dirs[mode]}", flush=True)
    lines, bad = [], 0
    for n, key in names.items():
        r = res.get(n, {})
        ref = r.get("pure") or next(iter(r.values()), ("NONE", {}))
        same = {m: all(v[1].get(k) == ref[1].get(k) for k in ("f", "mt", "sem", "d3d")) and v[0] == ref[0] for m, v in r.items()}
        differ = [m for m in a.modes.split(",") if not same.get(m)]
        log = os.path.join(dirs.get("pure") or next(iter(dirs.values())), n, "rhost.log")
        maps, hp = trail(log) if os.path.exists(log) else ([], None)
        bad += bool(differ)
        lines.append("\t".join([key, n, ref[0], str(ref[1].get("f")), ">".join(map(str, maps)), f"{hp:g}" if hp is not None else "-",
                                "DIFF " + ",".join(f"{m}:{r.get(m, ('NONE',))[0]}@{r.get(m, (0, {}))[1].get('f')}" for m in differ) if differ else "equal " + ",".join(r)]))
    for l in lines:
        print(l)
    if a.tsv:
        open(a.tsv, "a").write("".join(l + "\n" for l in lines))
    print(f"evmenu: {len(lines)} rows, {bad} differ")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("cmd", choices=["list", "gen", "run", "rm"])
    ap.add_argument("--ed", choices=ED, default="ysf")
    ap.add_argument("--only")
    ap.add_argument("--after", type=int, help="frames after the row is picked (default 9000; the endings 45000)")
    ap.add_argument("-j", type=int, default=3)
    ap.add_argument("--modes", default="pure,hybrid,standalone")
    ap.add_argument("--extra")
    ap.add_argument("--post", action="append", help="FRAME:NAME, a window message (close, alt-enter, ..)")
    ap.add_argument("--pause", help="FIRST-LAST: no generated presses or walks in these frames")
    ap.add_argument("--hold", action="append", help="FRAME:DIK:FRAMES, a key held")
    ap.add_argument("--poke", action="append", help="FRAME[-LAST/STEP]:VA=VALUE, a state the play did not make (a boss at 0 HP)")
    ap.add_argument("--tsv")
    ap.add_argument("--coverage")
    a = ap.parse_args()
    if a.cmd == "list":
        for r in selected(a):
            print(r[0])
    elif a.cmd == "gen":
        print(f"{len(gen(a))} traces")
    elif a.cmd == "run":
        run(a)
    else:
        d = os.path.join(ROOT, ED[a.ed]["scen"])
        gone = [n for n in os.listdir(d) if n.startswith("tmp-ev-")]
        for n in gone:
            shutil.rmtree(os.path.join(d, n))
        print(f"removed {len(gone)}")


if __name__ == "__main__":
    main()
