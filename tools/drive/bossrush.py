#!/usr/bin/env python3
"""bossrush — a whole Boss Rush from the title as a temporary play: every boss is put to 0 health in turn, the records are written.

The bosses' places are found run by run from state dumps (heap addresses are the same in every run): the first fighter with a big
maximum HP that no poke has put down yet gets the next poke. An Adol whose HP is put back every 30 frames; Z at a beat.

  tools/cap python3 tools/drive/bossrush.py [--row 0] [--diff-rows N]     → tests/scenarios-ysf/tmp-rush (farm runs, -j 1)
"""
import argparse
import json
import math
import os
import shutil
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, "tools", "rhost"))
import rhs                                                              # noqa: E402
sys.path.insert(0, HERE)
import longfight                                                        # noqa: E402

POOLS, PLAYER, Z, ENTER, DOWN = 0x58eb40, 0x5945dc, 44, 28, 208


def f32(x):
    return struct.unpack("<i", struct.pack("<f", x))[0]


def trace(row, kills, end, diff=None):
    ev = []

    def tap(f, k):
        ev.extend(({"frame": f, "keys": [k]}, {"frame": f + 1, "keys": []}))
    for f, k in ((401, ENTER), (522, DOWN), (532, DOWN), (543, Z), (634, Z)):
        tap(f, k)
    f = 725
    for _ in range(row):
        tap(f, DOWN)
        f += 9
    tap(f, Z)
    for g in range(f + 300, f + 900, 30):                  # the talk before the first fight
        ev.extend(({"frame": g, "keys": [Z]}, {"frame": g + 4, "keys": []}))
    ev += [{"frame": g, "keys": k} for g, k in longfight.player("rush", f + 900, end).items()]
    for g in range(f + 600, end, 30):
        for off in (0xd4, 0xd8):
            ev.append({"frame": g, "poke": f"*{PLAYER:x}+{off:x}={f32(3000.0)}"})
    if diff is not None:                                   # the difficulty, past the menu (0x5c5648: 2 = Nightmare)
        ev += [{"frame": g, "poke": f"5c5648={diff}"} for g in range(640, end, 30)]
    for g, va, at in kills:
        for k in (0, 30, 60):
            ev.append({"frame": g + k, "poke": f"{va:x}=0"})
        for k in range(90, 690, 45):                  # one that wants a last blow: Adol beside it, swinging
            ang = k * 0.07
            for off, v in ((0x50, at[0] + 0.8 * math.cos(ang)), (0x54, at[1] + 0.5), (0x58, at[2] + 0.8 * math.sin(ang))):
                ev.append({"frame": g + k, "poke": f"*{PLAYER:x}+{off:x}={f32(v)}"})
    ev = [e for e in ev if e["frame"] < end]
    ev.append({"frame": end, "keys": []})
    ev.sort(key=lambda e: e["frame"])
    head = ['{"meta": {"edition": "ysf"}}', '{"savefile": "@fresh"}',
            '{"ini": {"game": {"GameClearFlag": "3", "GameClearFlagNightMare": "1", "GameClearFlagEasy": "3"}}}']
    return "\n".join(head + ["# tools/drive/bossrush.py"] + [json.dumps(e) for e in ev]) + "\n"


def fighters(path):
    D = rhs.Dump(path)

    def u(va):
        for lo, hi in D.ranges:
            if lo <= va < hi:
                return D.words[lo][(va - lo) // 4]
        return 0

    def fl(va):
        return struct.unpack("<f", struct.pack("<I", u(va)))[0]
    out = []
    for k in range(9):
        p = POOLS + 0x24 * k
        live, cnt = u(p + 8), u(p + 0xc)
        for i in range(min(cnt, 64)):
            o = u(live + 4 * i)
            if o and o != u(PLAYER) and 100.0 <= fl(o + 0xd4) < 1e6 and fl(o + 0xd8) > 1.0:      # 1: beaten, its death playing
                out.append((o, fl(o + 0xd4), fl(o + 0xd8), k, [fl(o + 0x50 + 4 * j) for j in range(3)]))
    return out, u(0x5c4238)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--row", type=int, default=0)
    ap.add_argument("--name", default="tmp-rush")
    ap.add_argument("--steps", type=int, default=30)
    ap.add_argument("--diff", type=int)
    a = ap.parse_args()
    d = os.path.join(ROOT, "tests", "scenarios-ysf", a.name)
    os.makedirs(d, exist_ok=True)
    state = d + ".state.json"
    st = json.load(open(state)) if os.path.exists(state) else {"kills": [], "last": 725, "empty": 0}
    for _ in range(a.steps):
        marks = [st["last"] + x for x in (700, 1400, 2400)]
        open(os.path.join(d, "trace.jsonl"), "w").write(trace(a.row, st["kills"], marks[-1] + 2, a.diff))
        p = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "farm", "farm.py"), "scen", f"^{a.name}$", "--ed", "ysf",
                            "-j", "1", "--extra=--dump-at " + ",".join(map(str, marks)), "--fetch", "state_*.rhs"],
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        bdir = next(l.split(": ", 1)[1][:-1] for l in p.stdout.splitlines() if l.startswith("[pure: "))
        print(next((l for l in p.stdout.splitlines() if l.startswith(a.name)), p.stdout[-800:]), flush=True)
        run = os.path.join(bdir, a.name)
        hit, mp = None, 0
        for x in sorted((x for x in os.listdir(run) if x.endswith(".rhs")), key=lambda x: int("".join(c for c in x if c.isdigit()))):
            frame = int("".join(c for c in x if c.isdigit()))
            found, mp = fighters(os.path.join(run, x))
            print(f"  f{frame} map {mp}: " + " ".join(f"{o:x}:{mx:g}/{hp:g}@p{k}" for o, mx, hp, k, _p in found[:6]), flush=True)
            if found:
                big = max(f[1] for f in found)
                hit = (frame, [(f[0], f[4]) for f in found if f[1] >= big * 0.6])
                break
        shutil.rmtree(bdir)
        if hit:
            st["kills"] += [(hit[0] + 4, o + 0xd8, at) for o, at in hit[1]]
            st["last"], st["empty"] = hit[0] + 4, 0
        else:
            st["last"] = marks[-1]
            st["empty"] += 1
        json.dump(st, open(state, "w"))
        if st["empty"] >= 3 or mp == 1 and st["kills"]:                  # over: back at the title
            print("no fighter any more", st["kills"])
            break


if __name__ == "__main__":
    main()
