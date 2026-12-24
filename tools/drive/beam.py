#!/usr/bin/env python3
"""beam.py: a boss fight as a beam search over savestates, on several sessions at once (Felghana's Galbalan first; the core knows no boss).

  DE_ED=ysf python3 tools/drive/beam.py RUN [--boss galbalan|foes] [-j 6] [--epochs N] [--until-act A] [--w 4] [--seed S] ...

Why: the game under rhost is deterministic, so a plan that was seen to survive stays good. Hand-steered `rd search` kept states that were
already doomed (a blow on its way). Here time is cut into bins of BIN frames; each keeps its WIDTH best, different states; every state is
continued by a few short inputs (macros, drawn with weights that depend on what the boss is doing). A beam runs to HORIZON frames past the
root, and only the part up to COMMIT of the best survivor is played: what follows it has been seen to go on for HORIZON − COMMIT frames, and
is handed to the next round as its first candidate, so a round never does worse than the plan it was given.
Each session (one per -j, all at the same root) searches with its own dice; the best path is replayed into the others (same input = same
state). score = the boss's HP taken − w · Adol's HP lost + what the profile adds (a step reached, MP, the boost gauge).
A round that loses too much is searched again, wider; then the round before it is taken back.

Everything is a plain input movie: `rd verify` / `rd gate` replay it like any other. One line per round; stop it cleanly with
`touch $DIORAMA_EPHE/ysf-rd/stop-RUN`."""
import argparse
import math
import os
import random
import signal
import sys
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import drive as DR  # noqa: E402

BIN = 10


# ------------------------------------------------------------------ profiles: what is read, which inputs are tried, what is worth what
class Galbalan:
    """docs/game-ysf/bosses.md §15; src/ysf/boss7a.c (the states), boss7u.c (what each motion does at its frames)"""
    ball_bonus, step_bonus, act_bonus = 120.0, 60.0, 300.0

    def __init__(self, addr=0x20017EB0):
        self.a = a = addr
        part = lambda i: f"u32({a:#x}+0x830+4*{i})"  # noqa: E731
        self.part = part
        near = lambda i, j, off: f"f32(({part(i)} if px > 0 else {part(j)})+{off})"  # noqa: E731
        self.cols = dict(hp="hp", bhp=f"f32({a:#x}+0xd8)", act=f"s32({a:#x}+0x468)", step=f"s32({a:#x}+0x46c)", s0=f"s32({a:#x}+0x370)", s1=f"s32({a:#x}+0x374)",
                         s2=f"s32({a:#x}+0x378)", px="px", py="py", pz="pz", mp="mp", gauge="f32(0x5c5d18)", t=f"u32({a:#x}+0x9a0)",
                         hx=f"f32({part(29)}+0x50)", hy=f"f32({part(29)}+0x54)", hz=f"f32({part(29)}+0x58)",
                         gx=f"f32({part(32)}+0x50)", gy=f"f32({part(32)}+0x54)", gz=f"f32({part(32)}+0x58)", bx=f"f32({a:#x}+0x50)", bz=f"f32({a:#x}+0x58)", m="map",
                         pj=f"count(16, u16(o+0x12) != 6, n=24)")
        self.pads = {}
        for i, x in enumerate((-7.5, -4, 0, 4, 7.5)):
            for j, z in enumerate((-1, 3, 7, 11)):
                self.pads[f"p{i}{j}"] = f"pad({x} - px, pz - {z})"
        self.pads["fb"] = f"pad(f32({part(28)}+0x50) - px, pz - f32({part(28)}+0x58))"      # the forehead
        self.pads["body"] = f"pad(f32({a:#x}+0x50) - px, pz - f32({a:#x}+0x58))"
        self.pads["h1"] = f"pad(f32({part(29)}+0x50) - px, pz - f32({part(29)}+0x58))"
        self.pads["h2"] = f"pad(f32({part(32)}+0x50) - px, pz - f32({part(32)}+0x58))"

    def ok(self, s):
        return s["m"] == 229 and s["hp"] > 0

    def over(self, s):
        return s["bhp"] <= 0

    def cell(self, s):
        return (int(s["px"] // 2.5), int(s["pz"] // 2.5), int(s["py"] // 1.5), int(s["step"]), int(s["act"]), int(s["mp"] // 600), max(0, 60 - int(s["frame"] - s.get("shot", -999))) // 15)

    def gain(self, s, s0):
        g = s0["bhp"] - s["bhp"]
        rank = lambda q: q["act"] * 10 + q["step"]  # noqa: E731
        if s0["act"] == 0 and s["act"] == 0 and s0["step"] == 0 and s["step"] == 1:
            g += self.ball_bonus
        if s["act"] > s0["act"]:
            g += self.act_bonus
        if s["act"] < 1:
            g += 0.035 * (s["mp"] - s0["mp"])
        g += 0.002 * (s["gauge"] - s0["gauge"])
        return g + 0 * rank(s)

    def lean(self, s):
        """a small preference among equals (kept out of the final choice): where to stand for what comes next"""
        g = 0.0
        if s["frame"] - s.get("shot", -999) < 55 and s["act"] == 0 and (s["step"] == 1 or s["s0"] == 9):
            g += 45 if s["step"] == 1 else 60 if s["py"] > 4 or s["frame"] - s["shot"] > 20 else 20      # (in flight)
        if s["act"] == 0:
            g -= 1.0 * abs(s["px"]) + (1.0 * abs(s["pz"] - 9) if s["step"] == 1 else 0.5 * abs(s["pz"] - 8))
        elif s["act"] == 1:
            if s["step"] == 2:
                d = min(math.hypot(s["px"] - max(-8.3, min(8.3, x)), s["pz"] - max(-1.3, min(11.3, z))) + 2 * max(0, y - 2) for x, y, z in ((s["hx"], s["hy"], s["hz"]), (s["gx"], s["gy"], s["gz"])))
                g -= 1.5 * d
            elif s["step"] in (3, 4):
                g -= math.hypot(s["px"] - s["bx"], s["pz"] - min(11.3, s["bz"]))
        else:
            g -= 0.5 * abs(s["px"])
        return g

    def macros(self, s, rng):
        """one input for state S: a list of (mask expression name or None, extra keys, frames)"""
        P = rng.choice([k for k in self.pads if k[0] == "p"])
        n = rng.choice((8, 12, 20, 30))
        ground = s["py"] < 1.3
        air = [([(P, "", n)], 3), ([(None, "", rng.choice((4, 8, 14)))], 2), ([(P, "X", 12), (P, "", rng.choice((2, 8, 16)))], 3), ([(None, "X", 12), (None, "", 3)], 2)]
        move = [([(P, "", n)], 5), ([(None, "", rng.choice((8, 16, 24)))], 2), ([(P, "X", 12), (P, "", rng.choice((4, 14, 24)))], 2), ([(P, "X", rng.choice((2, 4))), (P, "", 20)], 1),
                ([(P, "X", 12), (P, "", rng.choice((2, 6, 12))), (P, "X", 12), (P, "", rng.choice((4, 16, 26)))], 2)]
        o = move if ground else air
        fire = s["mp"] >= 300 and (s["act"] == 0 or s["act"] == 1 and s["step"] in (1, 4) and rng.random() < 0.4)
        if fire:
            o = o + [([("fb", "", 3), ("fb", "C", 3), (None, "", rng.choice((4, 10, 18)))], 7 if s["step"] == 1 else 3),
                     ([("fb", "X", 12), (None, "", rng.choice((2, 6, 12))), ("fb", "X", 12), (None, "", rng.choice((2, 6, 10, 14, 18))), ("fb", "C", 3), (None, "", 8)], (8 if abs(s["px"]) < 3 else 4) if s["s0"] == 9 else 1)]
        if s["act"] >= 1 or s["step"] == 1:
            wt = 3 if s["act"] == 1 and s["step"] in (2, 4) else 1
            for h in ("h1", "h2") if s["step"] != 4 else ("body", "body"):
                o = o + [([(h, "", rng.choice((2, 8, 16)))] + [(h, "Z", 2), (None, "", 4)] * rng.choice((2, 4)), wt), ([(h, "", rng.choice((8, 16, 24)))], wt),
                         ([(h, "X", rng.choice((4, 8, 12)))] + [(h, "Z", 2), (h, "", 4)] * rng.choice((2, 4)), wt)]
            if s["act"] == 2:
                o = o + [([("body", "Z", 2), (None, "", 3)] * rng.choice((1, 2, 3)), 4)]
        if s["gauge"] >= 30000:
            o = o + [([(None, "V", 3), (None, "", 3)], 0.5)]
        ms, ws = zip(*o)
        return rng.choices(ms, ws)[0]


class Foes(Galbalan):
    """a room's one or two common foes, by address (the Dark Shrine's M850): --addr A,B. Sword and Ignis, no boss states"""
    ADDRS = ()

    def __init__(self, addrs, mp):
        self.map = mp
        self.cols = dict(hp="hp", px="px", py="py", pz="pz", mp="mp", gauge="f32(0x5c5d18)", m="map", bhp=" + ".join(f"f32({a:#x}+0xd8)" for a in addrs), combo="u32(0x5c5d0c)")
        self.n = len(addrs)
        self.pads = {}
        for i, a in enumerate(addrs):
            A = f"{a:#x}"
            self.pads[f"h{i}"] = f"pad(f32({A}+0x50) - px, pz - f32({A}+0x58))"
            self.pads[f"q{i}"] = f"pad(px - f32({A}+0x50), f32({A}+0x58) - pz)"
            for k, c in (("x", "0x50"), ("y", "0x54"), ("z", "0x58"), ("h", "0xd8")):
                self.cols[f"{k}{i}"] = f"f32({A}+{c})"
        for i, (x, z) in enumerate(((1, 0), (-1, 0), (0, 1), (0, -1))):
            self.pads[f"d{i}"] = f"pad({x}, {z})"

    def ok(self, s):
        return s["m"] == self.map and s["hp"] > 0

    def cell(self, s):
        return (int(s["px"] // 2), int(s["pz"] // 2), int(s["py"] // 1.5), int(s["bhp"] // 60))

    def gain(self, s, s0):
        return s0["bhp"] - s["bhp"]

    def lean(self, s):
        return -2 * min([math.hypot(s["px"] - s[f"x{i}"], s["pz"] - s[f"z{i}"]) for i in range(self.n) if s[f"h{i}"] > 0] or [0])

    def macros(self, s, rng):
        live = [i for i in range(self.n) if s[f"h{i}"] > 0] or [0]
        i = min(live, key=lambda i: math.hypot(s["px"] - s[f"x{i}"], s["pz"] - s[f"z{i}"])) if rng.random() < 0.7 else rng.choice(live)
        h, d = f"h{i}", rng.choice((f"q{i}", "d0", "d1", "d2", "d3"))
        o = [([(h, "", rng.choice((4, 8, 16, 24)))], 3), ([(h, "Z", 2), (h, "", 4)] * rng.choice((2, 3, 5)), 5), ([(h, "X", 8)] + [(h, "Z", 2), (h, "", 4)] * 3, 3), ([(d, "", rng.choice((8, 16)))], 2),
             ([(d, "X", 12), (d, "", 10)], 1), ([(None, "", 10)], 1)]
        if s["mp"] >= 300:
            o += [([(h, "", 2), (h, "C", 3), (None, "", 12)], 1)]
        if s["gauge"] >= 30000:
            o += [([(None, "V", 3), (None, "", 3)], 0.5)]
        ms, ws = zip(*o)
        return rng.choices(ms, ws)[0]


# ------------------------------------------------------------------ a session
KEYS = {"": 0, "Z": 0x10, "X": 0x20, "C": 0x40, "V": 0x80}


class Sess:
    def __init__(self, lv, prof, vars_, h=None):
        self.lv, self.prof, self.h = lv, prof, h
        self.names = list(prof.cols)
        self.cols = [lv.prog(vars_.program(prof.cols[n])) for n in self.names]
        self.mask = {}
        for p, e in prof.pads.items():
            for k in KEYS:
                if k != "V":
                    self.mask[p, k] = f"p{lv.prog(vars_.compile(f'{e} | {k}' if k else e))}"
        for k, v in KEYS.items():
            self.mask[None, k] = f"{v:x}"

    def pipe(self, lines):
        out = []
        for c in range(0, len(lines), 60):
            part = lines[c:c + 60]
            self.lv.f.write(("\n".join(part) + "\n").encode())
            self.lv.f.flush()
            for ln in part:
                t = self.lv.f.readline().decode(errors="replace").rstrip("\n")
                if not t:
                    raise DR.SessionEnded()
                if not t.startswith("ok"):
                    raise RuntimeError(f"{t}  ({ln[:80]})")
                out.append(t)
        return out

    def segs(self, m):
        return ",".join(f"{self.mask[p, k]}:{n}" for p, k, n in m)

    def state(self, r):
        kv = DR.Live.kv(r)
        s = dict(zip(self.names, (float(x) for x in kv["now"].split(":"))))
        s["frame"] = int(kv["frame"])
        return s

    def run(self, m):
        return self.state(self.pipe([f"run {self.segs(m)} s={','.join(map(str, self.cols))}"])[0])

    @staticmethod
    def shot(m, path, s):
        """s["shot"]: the frame of the last fire shot on the way here (a shot in flight is worth keeping the state for)"""
        s["shot"] = path[2].get("shot", -999) if path else -999
        n = s["frame"]
        for p, k, c in reversed(m):
            n -= c
            if k == "C":
                s["shot"] = n
                break

    def snap(self):
        return int(DR.Live.kv(self.pipe(["snap"])[0])["id"])

    def beam(self, root, s0, seed, frames, commit, width, tries, w, minhp, given=(), deadline=None):
        """→ (score, [macros], state, the commit's index and state, bins reached)"""
        rng, prof = random.Random(seed), self.prof
        S = ",".join(map(str, self.cols))
        bins = {0: [(0.0, root, s0, ())]}              # bin → [(score, savestate, state, path = (parent path, macro, state))]
        done, ticks, best_done, furthest = [], 0, None, 0
        f0 = s0["frame"]

        def score(s):
            return prof.gain(s, s0) - w * (s0["hp"] - s["hp"])

        def put(sc, sid, s, path):
            nonlocal furthest
            if prof.over(s) if hasattr(prof, "over") else s["bhp"] <= 0:
                done.append((sc + 1000 - 0.3 * (s["frame"] - f0), s, path))
                return sid
            b = (s["frame"] - f0) // BIN
            furthest = max(furthest, b)
            if s["frame"] - f0 >= frames:
                done.append((sc, s, path))
                return sid
            bins.setdefault(b, []).append((sc, sid, s, path))
            return 0

        for plan in given:                              # what the last round knew to survive (or a hand-made plan)
            self.pipe([f"restore {root}"])
            path, sc = (), 0.0
            for m in plan:
                s = self.run(m)
                if not prof.ok(s) or s["hp"] < minhp:
                    break
                self.shot(m, path, s)
                path, sc = (path, m, s), score(s)
                sid = self.snap()
                if put(sc, sid, s, path):
                    self.pipe([f"free {sid}"])
                    break
        b = 0
        while b <= frames // BIN + 1:
            cur = bins.pop(b, [])
            if cur:
                cur.sort(key=lambda t: -(t[0] + prof.lean(t[2])))
                keep, seen, drop = [], {}, []
                for t in cur:
                    c = prof.cell(t[2])
                    if len(keep) < width and seen.get(c, 0) < 2:
                        seen[c] = seen.get(c, 0) + 1
                        keep.append(t)
                    else:
                        drop.append(t[1])
                lines, what = [], []
                for sc, sid, s, path in keep:
                    ms = [prof.macros(s, rng) for _ in range(tries if b else tries * 6)]
                    for m in ms:
                        lines += [f"restore {sid}", f"run {self.segs(m)} s={S}", "snap"]
                        what.append((m, path))
                out = self.pipe(lines)
                for i, (m, path) in enumerate(what):
                    s, sid = self.state(out[3 * i + 1]), int(DR.Live.kv(out[3 * i + 2])["id"])
                    self.shot(m, path, s)
                    ticks += int(DR.Live.kv(out[3 * i + 1])["ran"])
                    if not prof.ok(s) or s["hp"] < minhp:
                        drop.append(sid)
                    else:
                        x = put(score(s), sid, s, (path, m, s))
                        if x:
                            drop.append(x)
                drop += [t[1] for t in keep if t[1] != root]
                drop = [d for d in drop if d != root]
                for i in range(0, len(drop), 40):
                    self.pipe(["free " + " ".join(map(str, drop[i:i + 40]))])
                if deadline and time.time() > deadline:
                    break
            b += 1
        for q in bins.values():                         # (a deadline: the savestates left)
            for t in q:
                if t[1] != root:
                    self.pipe([f"free {t[1]}"])
        self.ticks = ticks
        if not done:
            return None, furthest * BIN
        sc, s, path = max(done, key=lambda t: t[0])
        steps = []
        while path:
            steps.append((path[1], path[2]))
            path = path[0]
        return (sc, steps[::-1], s), furthest * BIN


# ------------------------------------------------------------------ the sessions
def sessions(r, prof, jobs):
    """→ ([Sess], [handles to kill]): the run's own session + JOBS − 1 replayed to its head"""
    lv = r.attach()
    r.push_undo()
    S = [Sess(lv, prof, r.vars)]
    errs, hs = [], []
    t0 = time.time()

    def boot(i):
        try:
            h = DR.spawn_live(f"{r.name}-b{i}", r.movie, r.host, r.sha, idle=1800, wait=0)
            hs.append(h)
            S.append(Sess(DR.Live(h["port"]), prof, r.vars, h))
        except BaseException as e:  # noqa: B902
            errs.append(str(e)[:200])

    ts = [threading.Thread(target=boot, args=(i,)) for i in range(1, jobs)]
    [t.start() for t in ts]
    [t.join() for t in ts]
    print(f"[{len(S)} sessions at f{r.movie.frame}, {time.time() - t0:.0f} s{'; ' + errs[0] if errs else ''}]", flush=True)
    return S, hs


def each_of(S, fn):
    """fn(session, i) on all of them at once"""
    out, er = [None] * len(S), []

    def one(i):
        try:
            out[i] = fn(S[i], i)
        except BaseException as e:  # noqa: B902
            er.append(f"session {i}: {type(e).__name__}: {e}")
    th = [threading.Thread(target=one, args=(i,)) for i in range(len(S))]
    [t.start() for t in th]
    [t.join() for t in th]
    if er:
        raise RuntimeError("; ".join(er)[:500])
    return out


def close(S, hs):
    for s in S[1:]:
        s.lv.close()
    ks = [threading.Thread(target=DR.kill_session, args=(h,)) for h in hs]
    [t.start() for t in ks]
    [t.join() for t in ks]


# ------------------------------------------------------------------ the fight
def fight(r, prof, a):
    S, hs = sessions(r, prof, a.jobs)
    each = lambda fn: each_of(S, fn)  # noqa: E731
    stop = os.path.join(DR.EPHE, "ysf-rd", f"stop-{r.name}")
    why = "the round limit"
    try:
        s0 = each(lambda s, i: s.run([(None, "", 1)]))[0]
        roots = [each(lambda s, i: s.snap())]                 # a stack: roots[k][i] = session i's savestate at round k's start
        states, plans, bad, k = [s0], [[]], 0, 0
        best_b, n = s0["bhp"], 0
        while n < a.epochs:
            n += 1
            if os.path.exists(stop):
                os.remove(stop)
                why = "stopped"
                break
            s0, root, given = states[-1], roots[-1], plans[-1]
            t1 = time.time()
            wide = 1 + 0.6 * bad
            res = each(lambda s, i: s.beam(root[i], s0, a.seed + n * 1000 + i, a.horizon, a.commit, int(a.width * wide), a.tries, a.w, a.min_hp, given=[given] if given else []))
            got = [(x[0], i) for i, x in enumerate(res) if x[0]]
            far = max(x[1] for x in res)
            if not got or (max(got, key=lambda t: t[0][0])[0][2]["hp"] < s0["hp"] - a.loss and bad < a.redo):
                bad += 1
                print(f"  round {n} f{s0['frame']}: {'nobody lives past +' + str(far) if not got else 'costs ' + format(s0['hp'] - max(got, key=lambda t: t[0][0])[0][2]['hp'], '.0f')} (again x{wide + 0.6:.1f}) {time.time() - t1:.0f} s", flush=True)
                if not got and bad > 1 and len(roots) > 1:
                    old = roots.pop()
                    states.pop()
                    plans.pop()
                    plans[-1] = []
                    each(lambda s, i: s.pipe([f"free {old[i]}"]))
                    if bad > 4 and len(roots) > 2:
                        old2 = roots.pop()
                        states.pop()
                        plans.pop()
                        each(lambda s, i: s.pipe([f"free {old2[i]}"]))
                if bad > 9:
                    why = "stuck"
                    break
                continue
            bad = 0
            (sc, steps, end), who = max(got, key=lambda t: t[0][0])
            cut = next((j for j, (_m, s) in enumerate(steps) if s["frame"] - s0["frame"] >= a.commit), len(steps) - 1) + 1
            if prof.over(end):
                cut = len(steps)
            todo = [m for m, _s in steps[:cut]]

            def play(s, i):
                s.pipe([f"restore {root[i]}"])
                for m in todo:
                    q = s.run(m)
                return q, s.snap()
            q = each(play)
            s1 = q[0][0]
            if any(x[0]["bhp"] != s1["bhp"] or x[0]["hp"] != s1["hp"] or x[0]["px"] != s1["px"] for x in q):
                print("  [the sessions differ after the same input]", flush=True)
            roots.append([x[1] for x in q])
            states.append(s1)
            plans.append([m for m, _s in steps[cut:]])
            if len(roots) > 12:
                old = roots.pop(0)
                states.pop(0)
                plans.pop(0)
                each(lambda s, i: s.pipe([f"free {old[i]}"]))
            r.sync_movie()
            tk = sum(s.ticks for s in S)
            print(f"  {n} f{s0['frame']}..{s1['frame']}: act {s1.get('act', 0):.0f} step {s1.get('step', 0):.0f} motions {s1.get('s0', 0):.0f}/{s1.get('s1', 0):.0f}/{s1.get('s2', 0):.0f} boss {s0['bhp']:.0f} -> {s1['bhp']:.0f} (plan {end['bhp']:.0f})"
                  f" hp {s0['hp']:.0f} -> {s1['hp']:.0f} (plan {end['hp']:.0f}) mp {s1['mp']:.0f} boost {s1['gauge'] / 300:.0f}% at ({s1['px']:.1f}, {s1['pz']:.1f}) sc {sc:.0f} by {who}, {time.time() - t1:.0f} s, {tk // 1000}k ticks", flush=True)
            if prof.over(s1):
                why = "beaten"
                break
            if a.until_act is not None and s1.get("act", 0) >= a.until_act:
                why = f"act {s1['act']:.0f}"
                break
            if a.until is not None and s1["bhp"] <= a.until:
                why = "the goal"
                break
    finally:
        close(S, hs)
    # the run stands at the last root
    S[0].pipe([f"restore {roots[-1][0]}"])
    r.sync_movie()
    r.save_sess()
    print(f"beam: {why}  " + r.status_line())
    r.close()
    return why


def farm(r, prof, a):
    """--farm: the Dark Shrine's level farm: map 214's two M850 (Lv 48) by its stair to 224, killed by a beam, out and in again
    (they stand again), until --level. A kill's EXP halves per level above theirs; x (1 + combo / 100), the combo outlives the doors"""
    prof.cols["exp"], prof.cols["lvl"] = "exp", "level"
    S, hs = sessions(r, prof, a.jobs)
    each = lambda fn: each_of(S, fn)  # noqa: E731
    V, n, why = r.vars, 0, "the round limit"
    stop = os.path.join(DR.EPHE, "ysf-rd", f"stop-{r.name}")

    def go(mask, until, most=900):
        def one(s, _i):
            m, u = s.lv.prog(V.compile(mask)), s.lv.prog(V.program(until))
            k = DR.Live.kv(s.pipe([f"run p{m}:{most} u={u}"])[0])
            if k["stop"] != "until":
                raise RuntimeError(f"walk: never {until} (f{k['frame']})")
        each(one)

    free = "not pl_locked and player and not wtext and not wdlg"
    try:
        while n < a.epochs and not os.path.exists(stop):
            n += 1
            t0 = time.time()
            if r.ev("map")[0] == 214:
                if r.ev("pz")[0] > 60 and n > 1:
                    go("pad(0 - px, pz - 60)", "map == 224")
                each(lambda s, i: s.pipe(["run 0:4"]))
            if r.ev("map")[0] == 224:
                go("0", free)
                go("pad(0 - px, pz + 10)", "map == 214")
            go("0", free + " and map == 214")
            each(lambda s, i: s.pipe(["run 1000:2,0:4"]))
            door, hp = each(lambda s, i: s.snap()), r.ev("hp")[0]
            for z in (a.near, a.near - 5, a.near - 10, a.near - 15):   # up to where they come down to, no blow on the way
                go("pad(0 - px, pz - 100)", f"pz > {z} or hp < {hp}")
                s0 = each(lambda s, i: s.run([(None, "", 1)]))[0]
                if s0["hp"] >= hp:
                    break
                each(lambda s, i: s.pipe([f"restore {door[i]}"]))
            f0, h0, given, bad = s0["frame"], s0["hp"], [], 0
            again = 0
            root = each(lambda s, i: s.snap())
            while s0["bhp"] > 0 and s0["frame"] - f0 < 3000:
                got = each(lambda s, i: s.beam(root[i], s0, a.seed + s0["frame"] + 7 * bad + 1009 * i, a.horizon, a.commit, a.width + 2 * bad, a.tries, a.w,
                                               a.min_hp, given=[given] if given else [])[0])
                got = max((g for g in got if g), key=lambda t: t[0], default=None)
                if not got or (got[2]["hp"] < s0["hp"] - a.loss and bad < a.redo):
                    bad += 1
                    if bad > 5:                              # nothing lives from here: the room again, a little later
                        again += 1
                        if again > 6:
                            raise RuntimeError("stuck")
                        each(lambda s, i: s.pipe([f"free {root[i]}", f"restore {door[i]}", f"run 0:{17 * again}"]))
                        s0 = each(lambda s, i: s.run([(None, "", 1)]))[0]
                        root, given, bad = each(lambda s, i: s.snap()), [], 0
                    continue
                bad = 0
                _sc, steps, end = got
                cut = len(steps) if end["bhp"] <= 0 else next((j for j, (_m, s) in enumerate(steps) if s["frame"] - s0["frame"] >= a.commit), len(steps) - 1) + 1

                def play(s, i):
                    s.pipe([f"restore {root[i]}"])
                    for m, _s in steps[:cut]:
                        q = s.run(m)
                    s.pipe([f"free {root[i]}"])
                    return q, s.snap()
                q = each(play)
                s0, root, given = q[0][0], [x[1] for x in q], [m for m, _s in steps[cut:]]
            each(lambda s, i: s.pipe([f"free {root[i]}", f"free {door[i]}"]))
            r.sync_movie()
            r.save_sess()
            print(f"  {n} f{f0}..{s0['frame']}: Lv {s0['lvl']:.0f} exp {s0['exp']:.0f} hp {h0:.0f} -> {s0['hp']:.0f} combo {s0['combo']:.0f} boost {s0['gauge'] / 300:.0f}%, {time.time() - t0:.0f} s", flush=True)
            if s0["lvl"] >= a.level:
                why = "the level"
                break
    finally:
        close(S, hs)
    print(f"farm: {why}  " + r.status_line())
    r.close()
    return why


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("run")
    ap.add_argument("--boss", default="galbalan")
    ap.add_argument("--addr", default="0x20017eb0")
    ap.add_argument("-j", "--jobs", type=int, default=6)
    ap.add_argument("--epochs", type=int, default=400)
    ap.add_argument("--horizon", type=int, default=360)
    ap.add_argument("--commit", type=int, default=180)
    ap.add_argument("--width", type=int, default=8)
    ap.add_argument("--tries", type=int, default=5)
    ap.add_argument("--w", type=float, default=4.0, help="boss HP one HP of Adol's is worth")
    ap.add_argument("--loss", type=float, default=30.0, help="a round that costs more is searched again")
    ap.add_argument("--redo", type=int, default=2)
    ap.add_argument("--min-hp", type=float, default=1.0)
    ap.add_argument("--until-act", type=int)
    ap.add_argument("--until", type=float)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--farm", action="store_true", help=farm.__doc__)
    ap.add_argument("--level", type=int, default=51)
    ap.add_argument("--near", type=float, default=92.0)
    a = ap.parse_args()
    signal.signal(signal.SIGTERM, lambda *_: sys.exit("beam: ended by a signal"))      # (tools/job stop: the extra sessions go too)
    r = DR.Run(a.run)
    r.attach()
    if a.boss == "foes":
        prof = Foes([int(x, 16) for x in a.addr.split(",")], int(r.ev("map")[0]))
        prof.over = lambda s: s["bhp"] <= 0
        if a.farm:
            return 0 if farm(r, prof, a) == "the level" else 1
    else:
        prof = Galbalan(int(a.addr, 16))
    return 0 if fight(r, prof, a) in ("beaten", "the goal") or a.until_act is not None else 1


if __name__ == "__main__":
    sys.exit(main())
