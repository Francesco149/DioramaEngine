#!/usr/bin/env python3
"""longfight — long fights: every boss and monster room, every difficulty, an Adol who does not die, pure retail against the port.

A temporary play = the developers' event menu's boss row (evmenu.py) and then a seeded random player for thousands of frames. His HP is put
back every 30 frames; the difficulty flags are poked; a boss's HP is put down to a lower phase at a third and at two thirds of the fight.
Monster rooms (the zoo maps): the same, the row's pending map change (Felghana 0x5c423c) overwritten in the frame the row is picked.

  longfight.py probe [--ed ysf|dx9] [--only RE]     where each row's fighters are (pool, address, max HP), from a state dump
  longfight.py gen [--ed ..] [--only RE] [--diffs 0,1,..] [--seeds 1,2] [--frames N]     tests/scenarios[-ysf]/tmp-lf-*
  longfight.py run  (same) [-j N] [--tsv FILE] [--coverage FILE] [--alone-every K] [--keep-dirs]     pure + hybrid (standalone: every Kth)
  longfight.py rm
RE matches a fight's name: b06-d5-s1 = boss row 6, difficulty 5, seed 1; z233-d2-s1 = the zoo map of index 233.
"""
import argparse
import json
import math
import os
import random
import re
import shutil
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evmenu                                                           # noqa: E402

ROOT = evmenu.ROOT
EPHE = evmenu.EPHE
Z, X, C, V, A, S, UP, DOWN, LEFT, RIGHT = 44, 45, 46, 47, 30, 31, 200, 208, 203, 205
ED = {
    # flags: the difficulty's dwords; player: players[0]'s object (deterministic: the same in every run from a new game); an actor's
    # stats at +0xD4 (max HP, HP, .., +0x14 DEF); next: the map change under way; pools: 0x24-byte pools, live at +8, n at +0xC
    "ysf": dict(page=11, pools=0x58eb40, npools=9, player_ptr=0x5945dc, next=0x5c423c, warp_from=0,
                diffs=["VeryEasy", "Easy", "Normal", "Hard", "Nightmare", "Inferno"],
                flags=(0x5c5738, 0x5c5644, 0x5c5648, 0x5c5730),
                values=[(1, 1, 0, 0), (0, 1, 0, 0), (0, 0, 0, 0), (0, 0, 1, 0), (0, 0, 2, 0), (0, 0, 2, 1)],
                zoos=list(range(233, 241)), zoo_row=0, rooms=None, intro=1200),
    # Ys VI: Normal, Hard, Nightmare, Catastrophe (0x57a014 > 0); "e" = the Enemy Balance page: eleven regions at their own level
    "dx9": dict(page=11, pools=0x559d38, npools=9, player_ptr=0x578a80, next=0x579934, diffs=["Normal", "Hard", "Nightmare", "Catastrophe"],
                flags=(0x579c2c, 0x57a014), values=[(0, 0), (1, 0), (2, 0), (0, 1)], zoos=list(range(210, 218)), zoo_row=0, rooms=10),
}
# the boss of each row (Felghana): (its objects, max HP [VeryEasy, Easy / Normal, Hard, Nightmare / Inferno]): objects from `probe`, the HP
# from docs/game-ysf/bosses.md. Row 6, Ligaty: three harpies.
_A, _B, _C = 0x30003aa0, 0x30004460, 0x30004e20
BOSS = {"ysf": {
    0: ([_A], (142, 190, 237, 285)), 1: ([0x200072c0], (300, 400, 600, 800)), 2: ([_A], (525, 700, 875, 1050)),
    3: ([_C], (825, 1100, 1375, 1650)), 4: ([0x2000bd70], (900, 1200, 1500, 1800)), 5: ([0x200118b0], (1500, 2000, 2500, 3000)),
    6: ([_A, _B, _C], (742, 990, 1137, 1485)), 7: ([0x300950f0], (2250, 3000, 3750, 4500)), 8: ([_A], (2034, 2712, 3390, 4068)),
    9: ([_A], (2193, 2925, 3656, 4387)), 10: ([_A], (2475, 3300, 4125, 4950)), 11: ([_A], (2625, 3500, 4375, 5250)),
    12: ([_B], (3000, 4000, 5000, 6000)), 13: ([0x200143c0], (3750, 5000, 6250, 7500)), 14: ([0x20017eb0], (4500, 6000, 7500, 9000)),
},
# Ys VI (max HP at Normal, Hard, Nightmare, Catastrophe: `probe`). Rows 0, 2, 5, 7 have no one fighter to hold.
"dx9": {
    1: ([0x2000d030], (800, 1360, 1920, 800)), 3: ([0x30003920], (1816, 3087, 4176, 1816)), 4: ([0x30003920], (723, 1063, 1525, 723)),
    6: ([0x20010c70], (1200, 1500, 1650, 1200)), 8: ([0x30003920], (2462, 3640, 4680, 2462)), 9: ([0x30003920], (1773, 3180, 4303, 1773)),
    10: ([0x30003920], (952, 1400, 2008, 952)), 11: ([0x30003920], (2508, 4263, 5768, 2508)), 12: ([0x20016700], (2000, 4000, 6000, 2000)),
    13: ([0x30002fa0], (2738, 3504, 4504, 2738)), 14: ([0x200175c0], (3000, 4500, 6000, 3000)),
}}
COLUMN = {"ysf": (0, 1, 1, 2, 3, 3), "dx9": (0, 1, 2, 3)}
PHASES = {1: (1.0, 0.55, 0.2), 2: (1.0, 0.4, 0.08), 3: (0.9, 0.3, 0.1), 4: (0.74, 0.49, 0.24),
          5: (0.6, 0.25, 0.25), 6: (0.45, 0.45, 0.1), 7: (0.25, 0.25, 0.25),
          8: (0.6, 0.14, 0.14), 9: (0.14, 0.14, 0.1), 10: (0.6, 0.1, 0.1), 11: (0.1, 0.1, 0.1)}    # the boss's HP in each third of the fight, put back every 240 frames
DUEL = 20                         # seeds from here on: the duelist (`player`), the boss low throughout
OPENED = 30                       # .. and Galbalan opened in act 0 (full HP for two thirds), as by a charged fire on his forehead
INTRO = 1200                      # Z at a beat after the pick: the talk before a fight
BEAT = 30


def f32bits(x):
    return struct.unpack("<i", struct.pack("<f", x))[0]


# ---- the random player ------------------------------------------------------------------------------------------------------
def player(seed, first, last):
    """{frame: keys held from it on}: runs about, hits, jumps, each magic (tapped and charged), boost, stands"""
    r = random.Random(seed)
    lv = {}
    f = first
    n = int(seed.rsplit("-", 1)[1])
    if n >= DUEL:                                                 # stands where he is, face to the boss (up), and swings: strikes shots back
        while f < last:
            lv[f] = [UP] if (f - first) % 400 < 12 else []        # turned again after a knock-back
            f += 12
            for _ in range(r.randint(8, 24)):
                gap = r.randint(4, 12) if n % 2 else 7
                lv[f], lv[f + 4] = [Z], []
                f += 4 + gap
        return lv
    dirs = [[UP], [DOWN], [LEFT], [RIGHT], [UP, LEFT], [UP, RIGHT], [DOWN, LEFT], [DOWN, RIGHT]]
    back = {UP: DOWN, DOWN: UP, LEFT: RIGHT, RIGHT: LEFT}
    d = r.choice(dirs)

    def hold(n, keys):
        nonlocal f
        lv[f] = sorted(set(keys))
        f += n

    while f < last:
        m = r.choices(["run", "combo", "jump", "double", "thrust", "magic", "charge", "switch", "boost", "stand"],
                      [24, 22, 10, 7, 6, 10, 7, 4, 3, 5])[0]
        d = [back[k] for k in d] if r.random() < 0.35 else r.choice(dirs)
        if m == "run":
            hold(r.randint(12, 70), d)
        elif m == "combo":
            for _ in range(r.randint(2, 9)):
                hold(r.randint(3, 6), d + [Z])
                hold(r.randint(3, 9), d if r.random() < 0.7 else [])
        elif m == "jump":
            hold(r.randint(6, 22), d + [X])
            hold(4, d + [X, Z])
            hold(r.randint(8, 30), d)
        elif m == "double":
            hold(r.randint(8, 18), d + [X])
            hold(3, d)
            hold(r.randint(8, 18), d + [X])
            hold(4, d + [Z])
            hold(r.randint(10, 30), d)
        elif m == "thrust":
            hold(r.randint(14, 24), d + [X])
            hold(r.randint(12, 40), [DOWN, Z])
            hold(8, [])
        elif m == "magic":
            for _ in range(r.randint(1, 4)):
                hold(r.randint(3, 40), d + [C] if r.random() < 0.3 else [C])
                hold(r.randint(6, 30), d)
        elif m == "charge":
            hold(r.randint(80, 200), [C])
            if r.random() < 0.5:
                hold(r.randint(10, 20), d + [C, X])
                hold(r.randint(20, 90), d + [C])
            hold(r.randint(10, 40), d)
        elif m == "switch":
            hold(4, [r.choice([A, S])])
            hold(6, [])
        elif m == "boost":
            hold(4, [V])
            hold(6, [])
        else:
            hold(r.randint(30, 180), [])
    return lv


# ---- traces -----------------------------------------------------------------------------------------------------------------
def fight_name(ed, kind, n, diff, seed):
    return f"tmp-lf-{'f' if ed == 'ysf' else 'v'}-{kind}{n:02d}-d{diff}-s{seed}"


def put_beside(ed, fight, spots, first, last):
    """pokes that put Adol beside one of the fighters' first spots: monsters in turn, a boss at every distance and height"""
    kind, n, _diff, seed = fight
    r = random.Random(f"spots-{kind}{n}-{seed}")
    out, k = [], r.randrange(len(spots))
    for f in range(first, last, 600):
        x, y, z = spots[k % len(spots)]
        k += 1
        far = r.choice([1.5, 1.5, 2.5] if kind != "b" else [0.5, 1.5, 3.0, 6.0, 11.0, 17.0])
        ang = r.uniform(0, 2 * math.pi)
        up = r.choice([0.5, 0.5, 0.5, 4.0, 9.0]) if kind == "b" else 0.5
        for off, v in ((0x50, x + far * math.cos(ang)), (0x54, y + up), (0x58, z + far * math.sin(ang))):
            out.append({"frame": f, "poke": f"*{ED[ed]['player_ptr']:x}+{off:x}={f32bits(v)}"})
    return out


def trace(ed, fight, frames, intro=INTRO, probe=False, spots=None, zoo_row=None):
    """fight = (kind 'b'|'z', row or map index, difficulty, seed)"""
    E = ED[ed]
    kind, n, diff, seed = fight
    row = n if kind in "be" else E["zoo_row"] if zoo_row is None else zoo_row
    text, picked = evmenu.trace(ed, [E["rooms"] if kind == "e" else E["page"], row], 1)
    lines = text.splitlines()
    head, ev = lines[:2], [json.loads(x) for x in lines[2:]]
    ev = [e for e in ev if e["frame"] <= picked + 4]              # the menu walked, the row picked
    end = picked + frames

    def poke(f, va, v):
        ev.append({"frame": f, "poke": f"{va:x}={v}"})

    for f in range(picked + BEAT, min(picked + intro, end), BEAT):
        ev.append({"frame": f, "keys": [Z]})
        ev.append({"frame": f + 4, "keys": []})
    lv = player(f"{kind}{n}-{seed}", picked + intro, end) if not probe else {}
    ev += [{"frame": f, "keys": k} for f, k in lv.items() if f < end]
    hp = f32bits(3000.0)                                          # players[0], wherever it was allocated
    for f in range(picked + 40, end, BEAT):
        for off in (0xd4, 0xd8):
            ev.append({"frame": f, "poke": f"*{E['player_ptr']:x}+{off:x}={hp}"})
    for f in range(picked - 100, end, BEAT):
        for va, v in zip(E["flags"], E["values"][diff]):
            poke(f, va, v)
    if not probe:
        if kind == "b" and row in BOSS[ed]:
            objs, mx = BOSS[ed][row]
            phases = PHASES.get(seed) or ((1.0, 1.0, 0.1) if seed >= OPENED else (0.1,) * 3 if seed >= DUEL else None) or random.Random(seed).choice([(1.0, 0.7, 0.3), (1.0, 0.5, 0.05), (1.0, 0.33, 0.15)])
            last = end - 1500                                   # then 1 HP: the next hit ends it, its death and what follows
            for f in range(picked + intro, last, 240):
                v = f32bits(mx[COLUMN[ed][diff]] * phases[min(2, 3 * (f - picked - intro) // (last - picked - intro))])
                for o in objs:
                    poke(f, o + 0xd8, v)
            for o in objs:
                poke(last, o + 0xd8, f32bits(1.0))
            if ed == "ysf" and row == 14 and seed >= OPENED:        # Galbalan's forehead "hit by fire" (+0x464 bit 1) for a third: act 0's step 1
                for f in range(picked + intro, picked + intro + 2 * (last - picked - intro) // 3, 10):
                    poke(f, objs[0] + 0x464, 2)
            if seed >= 3 and len(objs) > 1:                     # partners: one of them down from the second third on
                gone = objs[seed % len(objs)]
                third = picked + intro + (last - picked - intro) // 3
                ev = [e for e in ev if not (e["frame"] >= third and str(e.get("poke", "")).startswith(f"{gone + 0xd8:x}="))]
                poke(third, gone + 0xd8, f32bits(1.0))
    if spots:
        ev += put_beside(ed, fight, spots, picked + intro, end - 1500)
    if kind == "z":
        poke(picked, E["next"], n)
    ev.append({"frame": end, "keys": []})
    ev.sort(key=lambda e: e["frame"])
    head[1] = f"# tools/drive/longfight.py: {kind}{n} difficulty {diff} seed {seed} (row picked f{picked})"
    return "\n".join(head + [json.dumps(e) for e in ev]) + "\n", picked


def fights(a):
    E = ED[a.ed]
    out = []
    diffs = [int(x) for x in a.diffs.split(",")] if a.diffs else list(range(len(E["diffs"])))
    seeds = [int(x) for x in a.seeds.split(",")]
    rows = [r[1][0] for r in evmenu.rows(a.ed)]
    for kind, ns in (("b", range(rows.count(E["page"]))), ("e", range(rows.count(E["rooms"]))),
                     ("z", [int(x) for x in a.zoos.split(",")] if getattr(a, "zoos", None) else E["zoos"])):
        for n in ns:
            for d in diffs:
                for s in seeds:
                    nm = fight_name(a.ed, kind, n, d, s)
                    if not a.only or re.search(a.only, nm):
                        out.append((nm, (kind, n, d, s)))
    return out


def fight_trace(a, f):
    spots = None
    if a.spots:
        with open(a.spots) as fh:
            tab = json.load(fh)
        key = [v for k, v in tab.items() if f"-{f[0]}{f[1]:02d}-d" in k]
        spots = key[0] if key and key[0] else None
    return trace(a.ed, f, a.frames, spots=spots, zoo_row=a.zoo_row)[0]


def scen_dir(ed, name):
    return os.path.join(ROOT, evmenu.ED[ed]["scen"], name)


def write(ed, name, text):
    os.makedirs(scen_dir(ed, name), exist_ok=True)
    open(os.path.join(scen_dir(ed, name), "trace.jsonl"), "w").write(text)


def farm(ed, names, j, extra, mode="pure", more=()):
    """one batch; ({name: (status, {k: v})}, batch directory)"""
    cmd = [sys.executable, os.path.join(ROOT, "tools", "farm", "farm.py"), "scen", "^(" + "|".join(names) + ")$", "--ed", ed, "-j", str(j),
           "--extra=" + extra] + (["--" + mode] if mode != "pure" else []) + list(more)
    p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    res, bdir = {}, None
    for line in p.stdout.splitlines():
        m = re.match(rf"\[{mode}: (.*)\]$", line)
        if m:
            bdir = m[1]
        m = re.match(rf"(tmp-lf-\S+)\s+{mode}\s+(.*)$", line)
        if m:
            f = m[2].split()
            res[m[1]] = (f[0], dict(x.split("=", 1) for x in f[1:] if "=" in x))
    if not bdir:
        print(p.stdout[-3000:])
        sys.exit(f"longfight: the {mode} batch did not report")
    return res, bdir


# ---- probe ------------------------------------------------------------------------------------------------------------------
def probe(a):
    sys.path.insert(0, os.path.join(ROOT, "tools", "rhost"))
    import rhs
    E = ED[a.ed]
    sel = fights(argparse.Namespace(ed=a.ed, diffs=a.diffs or "2", seeds="1", only=a.only, zoos=a.zoos))
    at, spots = {}, {}
    for name, f in sel:
        text, picked = trace(a.ed, f, a.frames or 2400, intro=a.frames or 2400, probe=True)
        write(a.ed, name, text)
        at[name] = picked
    names = list(at)
    res, bdir = farm(a.ed, names, a.j, "", more=["--dump-at", "end"])
    bdirs = [bdir]
    if True:
        for name in names:
            d = os.path.join(bdir, name)
            dumps = [x for x in os.listdir(d) if x.endswith(".rhs")]
            if not dumps:
                print(name, "no dump", res.get(name))
                continue
            D = rhs.Dump(os.path.join(d, dumps[0]))

            def u(va):
                for lo, hi in D.ranges:
                    if lo <= va < hi:
                        return D.words[lo][(va - lo) // 4]
                return 0

            def fl(va):
                return struct.unpack("<f", struct.pack("<I", u(va)))[0]

            found = []
            for k in range(E["npools"]):
                p = E["pools"] + 0x24 * k
                live, cnt = u(p + 8), u(p + 0xc)
                for i in range(min(cnt, 64)):
                    o = u(live + 4 * i)
                    if o and o != u(E["player_ptr"]) and 1.0 <= fl(o + 0xd4) < 1e6:
                        found.append((fl(o + 0xd4), k, o, fl(o + 0xd8), [round(fl(o + 0x50 + 4 * j), 2) for j in range(3)]))
            found.sort(key=lambda x: (-x[1], -x[0], x[2]))
            print(name, "map", u(int(evmenu.ED[a.ed]["watch"].split(",")[0], 16)), "player", hex(u(E["player_ptr"])), "|",
                  " | ".join(f"p{k} {o:x} {mx:g}/{hp:g}" for mx, k, o, hp, _xyz in found[:a.top]))
            if a.spots:
                spots[name] = [x[4] for x in found]
    for name, _f in sel:
        shutil.rmtree(scen_dir(a.ed, name))
    for b in bdirs:
        shutil.rmtree(b)
    if a.spots:
        json.dump(spots, open(a.spots, "w"))


# ---- run --------------------------------------------------------------------------------------------------------------------
def trail(log, map_var, watch_hp):
    """the maps seen at the status lines, the boss's HP at each"""
    maps, boss = [], []
    for line in open(log, errors="replace"):
        if not line.startswith("frame "):
            continue
        d = dict(re.findall(r" ([0-9a-f]{6,8})=(-?\d+)", line))
        if map_var in d and (not maps or maps[-1] != int(d[map_var])):
            maps.append(int(d[map_var]))
        if watch_hp and watch_hp in d:
            boss.append(struct.unpack("<f", struct.pack("<i", int(d[watch_hp])))[0])
    return maps, boss


def run(a):
    sel = fights(a)
    info = {}
    for name, f in sel:
        write(a.ed, name, fight_trace(a, f))
        info[name] = f
    results = {}
    names = [n for n, _ in sel]
    chunk = a.chunk
    bad = 0
    for c0 in range(0, len(names), chunk):
        part = names[c0:c0 + chunk]
        bosses = sorted({BOSS[a.ed][info[n][1]][0][0] + 0xd8 for n in part if info[n][0] == "b" and info[n][1] in BOSS[a.ed]})
        watch = evmenu.ED[a.ed]["watch"].split(",")[0]
        dirs = {}
        alone = [n for i, n in enumerate(names) if n in part and a.alone_every and i % a.alone_every == 0]
        jobs = [("pure", part), ("hybrid", part)] + ([("standalone", alone)] if alone else [])
        for mode, ns in jobs:
            extra = f"--watch {','.join([watch] + [f'{b:x}' for b in bosses[:15]])} --log-every 300"
            more = ["--coverage", a.coverage] if a.coverage and mode == "pure" else []
            res, dirs[mode] = farm(a.ed, ns, a.j, extra, mode, more)
            for n, r in res.items():
                results.setdefault(n, {})[mode] = r
        lines = []
        for n in part:
            r = results.get(n, {})
            ref = r.get("pure", ("NONE", {}))
            modes = ["pure", "hybrid"] + (["standalone"] if n in alone else [])
            differ = [m for m in modes if m not in r or r[m][0] != ref[0]
                      or any(r[m][1].get(k) != ref[1].get(k) for k in ("f", "mt", "sem", "d3d"))]
            if ref[0] not in ("ok", "exit"):
                differ = differ or ["pure:" + ref[0]]
            kind, row = info[n][0], info[n][1]
            log = os.path.join(dirs["pure"], n, "rhost.log")
            w = f"{BOSS[a.ed][row][0][0] + 0xd8:x}" if kind == "b" and row in BOSS[a.ed] else None
            maps, hps = trail(log, watch, w) if os.path.exists(log) else ([], [])
            tag = "DIFF " + ",".join(f"{m}:{r.get(m, ('NONE',))[0]}@{r.get(m, (0, {}))[1].get('f')}" for m in differ) if differ else "equal " + ",".join(modes)
            bad += bool(differ)
            lines.append("\t".join([n, ref[0], str(ref[1].get("f")), ">".join(map(str, maps[-4:])),
                                    "/".join(f"{h:g}" for h in hps[6::8][:5]) or "-", tag, ",".join(dirs.values()) if differ else ""]))
        for line in lines:
            if a.verbose or "DIFF" in line:
                print(line)
        print(f"longfight: {c0 + len(part)}/{len(names)} run, {bad} differ", flush=True)
        if a.tsv:
            open(a.tsv, "a").write("".join(line + "\n" for line in lines))
        if a.coverage:
            with open(a.coverage + ".batches", "a") as fh:
                fh.write(dirs["pure"] + "\n")
        for mode, d in dirs.items():                                       # this run's own batches: logs only kept where they differ
            keep = [ln.split("\t")[0] for ln in lines if "\tDIFF" in ln]
            for n in os.listdir(d):
                p = os.path.join(d, n)
                if n in keep or not os.path.isdir(p) or a.keep_dirs:
                    continue
                if a.coverage and mode == "pure":
                    for x in os.listdir(p):
                        if x != "coverage.txt":
                            q = os.path.join(p, x)
                            shutil.rmtree(q) if os.path.isdir(q) else os.remove(q)
                else:
                    shutil.rmtree(p)
    if not a.keep:
        for n in names:
            shutil.rmtree(scen_dir(a.ed, n))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("cmd", choices=["probe", "gen", "run", "rm"])
    ap.add_argument("--ed", choices=ED, default="ysf")
    ap.add_argument("--only")
    ap.add_argument("--diffs")
    ap.add_argument("--seeds", default="1,2")
    ap.add_argument("--frames", type=int)
    ap.add_argument("-j", type=int, default=6)
    ap.add_argument("--tsv")
    ap.add_argument("--coverage", help="function / block VAs: first-hit coverage of the pure runs; BATCH dirs appended to FILE.batches")
    ap.add_argument("--alone-every", type=int, default=3, help="every Kth fight runs standalone too")
    ap.add_argument("--chunk", type=int, default=48)
    ap.add_argument("--keep", action="store_true", help="keep the traces")
    ap.add_argument("--keep-dirs", action="store_true")
    ap.add_argument("--verbose", action="store_true")
    ap.add_argument("--spots", help="probe: write where each row's fighters stand (JSON); gen / run: put Adol beside them in turn")
    ap.add_argument("--zoos", help="map indices for the z fights instead of the edition's monster rooms")
    ap.add_argument("--zoo-row", type=int, help="the boss row whose Adol goes to the monster rooms (its level; default 0)")
    ap.add_argument("--top", type=int, default=4, help="probe: fighters listed per row")
    a = ap.parse_args()
    if a.cmd == "probe":
        probe(a)
    elif a.cmd == "rm":
        d = os.path.join(ROOT, evmenu.ED[a.ed]["scen"])
        gone = [n for n in os.listdir(d) if n.startswith("tmp-lf-")]
        for n in gone:
            shutil.rmtree(os.path.join(d, n))
        print(f"removed {len(gone)}")
    else:
        a.frames = a.frames or 12000
        if a.cmd == "gen":
            for name, f in fights(a):
                write(a.ed, name, fight_trace(a, f))
            print(f"{len(fights(a))} traces")
        else:
            run(a)


if __name__ == "__main__":
    main()
