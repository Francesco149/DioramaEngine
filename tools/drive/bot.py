"""bot — closed-loop play for rd: `rd go` (path finding over the walk map) and `rd fight` (rollouts of small fight policies on savestates).

The server's VM has no variables, so steering at a pool object, a path or a fight does not fit one {EXPR} mask (README Open 7). Here the
client decides: every STEP frames one pipelined round trip = run + the state it needs. What is kept is a plain input movie: the best
rollout's, so `rd verify` replays it like any other. Works on both editions through drive.py's VA table (object offsets: gobj.h / gactor.h,
the same in Ys VI and Felghana: position +0x50, volume flags +0xA0, HP +0xD8, kind +0x164)."""
import heapq
import math
import random
import struct
import time

U, D, L, R, Z, X, C, V = (1 << i for i in range(8))
OCT = (R, D | R, D, D | L, L, U | L, U, U | R)
STEP = 4
UP_FOE = 1.2   # a foe this far above Adol's centre is out of the ground combo's reach


def pad(dx, dz, yaw):
    """the arrows that move along the world vector (dx, dz) (drive.py _steer: screen angle − yaw)"""
    if abs(dx) < 1e-6 and abs(dz) < 1e-6:
        return 0
    return OCT[int(math.floor((math.atan2(-dz, dx) - yaw) / (math.pi / 4) + 0.5)) % 8]


class World:
    """the live session's state for a bot, one round trip per step"""

    def __init__(self, DR, r, hpva):
        self.D, self.r, self.lv, self.hpva = DR, r, r.attach(), hpva
        self.ptrs, self.player, self.frames, self.dy = [], 0, 0, 4.0
        self.target = ()                                        # actor kinds aimed at first (a boss's weak part)
        self.step(0, 0)
        self.step(0, 0)

    def pipe(self, lines):
        f = self.lv.f
        f.write(("\n".join(lines) + "\n").encode())
        f.flush()
        out = []
        for ln in lines:
            t = f.readline().decode(errors="replace").rstrip("\n")
            if not t:
                raise self.D.SessionEnded()
            out.append(t)
        return out

    def step(self, mask, n):
        VA = self.D.VA
        lines = [f"run {mask:x}:{n}"] if n else ["ping"]
        fixed = [(VA["players"], 4), (self.hpva["map"], 4), (self.hpva["maxhp"], 8), (VA["busy"], 8), (VA["yaw"], 4),
                 (VA["pools"], 36 * 7), (VA["pools"] + 36 * 21 + 12, 4), (VA["pools"] + 36 * 18 + 12, 4)]
        lines += [f"r {a:x} {k}" for a, k in fixed]
        ps = ([self.player] if self.player else []) + self.ptrs
        lines += [f"r {p + 0x10:x} 352" for p in ps]
        o = self.pipe(lines)
        if not o[0].startswith("ok"):
            raise SystemExit(f"bot: {o[0]}")
        b = [bytes.fromhex(x.split()[1]) if x.startswith("ok") and len(x.split()) > 1 else b"" for x in o[1:]]
        self.frames += n
        self.frame = int(self.D.Live.kv(o[0])["frame"])
        player, self.map = struct.unpack("<I", b[0])[0], struct.unpack("<i", b[1])[0]
        self.maxhp, self.hp = struct.unpack("<2f", b[2])
        self.locked = sum(struct.unpack("<2i", b[3])) != 0
        self.yaw = struct.unpack("<f", b[4])[0]
        # pool 0 the actors; 1..6 the bosses' own (Ellefale: pool 2; the same +0x50 / +0xA0 / +0xD8 as an actor)
        live = tuple(struct.unpack_from("<2I", b[5], 36 * k + 8) for k in range(7))
        self.text, self.dlg = struct.unpack("<I", b[6])[0] != 0, struct.unpack("<I", b[7])[0] != 0
        self.acts, self.x = [], None
        for p, q in zip(ps, b[len(fixed):]):
            if len(q) < 352:
                continue
            f = lambda k: struct.unpack_from("<f", q, k - 0x10)[0]  # noqa: E731
            if p == self.player:
                self.x, self.y, self.z = f(0x50), f(0x54), f(0x58)
            else:
                coll = struct.unpack_from("<I", q, 0xA0 - 0x10)[0]
                self.acts.append(dict(p=p, x=f(0x50), y=f(0x54), z=f(0x58), coll=coll, hp=f(0xD8), kind=struct.unpack_from("<i", q, 0x164 - 0x10)[0],
                                      state=q[1], foe=bool(coll & 0x38) and f(0xD8) > 0))
        if player != self.player or getattr(self, "live", None) != live or self.frames % 32 < n:
            self.player, self.live, pl = player, live, ()
            for q in self.pipe([f"r {va:x} {4 * min(n_, 48)}" for va, n_ in live if va and n_] or ["ping"]):
                q = q.split()
                if len(q) == 2 and len(q[1]) % 8 == 0:
                    pl += struct.unpack(f"<{len(q[1]) // 8}I", bytes.fromhex(q[1]))
            self.ptrs = [p for p in pl if p != player]
        return self

    def foes(self, radius=1e9, dy=None):
        dy = self.dy if dy is None else dy
        if self.x is None:
            return []
        out = [(math.hypot(a["x"] - self.x, a["z"] - self.z), a) for a in self.acts if a["foe"]]
        return sorted([t for t in out if t[0] <= radius and abs(t[1]["y"] - self.y) <= dy], key=lambda t: (t[1]["kind"] not in self.target, t[0]))

    def snap(self):
        return self.r.snap()

    def restore(self, sid):
        self.lv.cmd(f"restore {sid}")
        self.ptrs, self.player = [], 0
        self.step(0, 0)
        self.step(0, 0)

    def free(self, sid):
        self.lv.cmd(f"free {sid}", check=False)


# ------------------------------------------------------------------ fights
def rnd_policy(rng, boost=True, magic=False, boss=False, hover=False):
    """boss: also `circle` (stay at RING, going round, a hop every HOP steps) and `window` (circle while its volume flag 0x80 is on, rush
    while it is off: Dularn's shield), `late` / `early` (rush only the last / first part of the segment). magic + boss: mostly
    `shoot`; CHOLD x STEP frames of C held: the press fires a plain shot at once, held >= ~150 frames the release adds a charged one
    (Felghana, Ignis + Ruby: ~25 damage, no MP beyond the press's 300)"""
    st = ("rush", "hitrun", "jump", "circle", "circle", "window", "window", "late", "early", "early") if boss else ("rush", "rush", "hitrun", "strafe", "jump")
    if magic and boss:
        st = ("shoot",) * 5 + ("circle", "circle", "window", "rush")   # `shoot`: circle and, every SHOT steps, turn to it and let the magic go (C held HOLD steps)
    elif magic:
        st += ("shoot", "shoot")
    if hover:                                                    # `hover` (Ventus): C held HCH steps, jump onto the foe, let go HREL steps on → Adol whirls above it
        st = ("hover", "hover", "hover", "rush", "jump")
    air = dict(hch=rng.choice((40, 44, 50)), hrel=rng.choice((2, 3, 4, 6, 8)), hd=rng.uniform(1.0, 5.0), rush=rng.choice((0, 20, 40, 60)), jd=rng.uniform(0.8, 4.5), jh=rng.choice((1, 2, 3, 4, 5, 6)), zs=tuple(sorted(rng.sample(range(1, 12), rng.choice((1, 2, 3))))),
               cs=rng.choice((None, 2, 3, 4, 5, 6)) if magic else None, jl=rng.choice((10, 12, 14, 18)), jp=rng.choice((0, 1, 3, 6)))
    return dict(**air, shot=rng.choice((8, 10, 14, 20, 30)), chold=rng.choice((0, 36, 40, 42, 46, 52)), ring=rng.uniform(4, 11 if magic or not boss else 18), hop=rng.choice((0, 0, 7, 10, 14, 20)), hop0=rng.randrange(20), cut=rng.uniform(0.25, 0.75), style=rng.choice(st), reach=rng.uniform(1.6, 3.2), period=rng.choice((2, 2, 3, 4)),
                hits=rng.choice((2, 3, 4, 6)), away=rng.choice((3, 5, 8)), side=rng.choice((-1, 1)), boost=boost and rng.random() < 0.6,
                magic=magic and rng.random() < 0.5, wait=rng.choice((0, 0, 0, 4, 8)))


def fight_run(w, P, frames, radius, home=None):
    """policy P for up to FRAMES frames → why it stopped. A foe above Adol (a flyer, a ledge) is attacked from a jump: within JD, X held
    JH steps, Z at the steps ZS (C at CS), then JP steps before the next one"""
    k, hits, away, jump, air, rest = 0, 0, 0, 0, None, 0
    held, fly, after = 0, None, 0
    end = w.frames + frames
    m0 = w.map
    for _ in range(P["wait"]):
        w.step(0, STEP)
    while w.frames < end:
        if w.hp <= 0:
            return "dead"
        if w.map != m0:
            return "left the room"
        if w.locked or w.text or w.dlg or w.x is None:
            return "locked"
        fs = w.foes(radius)
        if not fs:
            return "clear"
        d, a = fs[0]
        dx, dz = a["x"] - w.x, a["z"] - w.z
        k += 1
        m = 0
        part = 1 - (end - w.frames) / frames
        up = a["y"] - w.y > UP_FOE
        rest = max(rest - 1, 0)
        if P["style"] == "hover" and after <= 0:
            if fly is None and held >= P["hch"] and d < P["hd"]:
                fly = 0
            if fly is None:
                f = max(-1.0, min(1.0, (d - P["ring"] / 2) / 2)) if held < P["hch"] else 1.0
                m = pad(dx * f + P["side"] * dz * (1 - abs(f)), dz * f - P["side"] * dx * (1 - abs(f)), w.yaw) | C
                held += 1
            else:
                m = (pad(dx, dz, w.yaw) if d > 0.6 else 0) | (X if fly < 3 else 0) | (C if fly < P["hrel"] else 0)
                fly += 1
                if fly >= 30:
                    fly, held, after = None, 0, P["rush"]
            w.step(m, STEP)
            continue
        after -= 1
        if air is None and up and d < P["jd"] and not rest and away <= 0:
            air = 0
        if air is not None:
            m = pad(dx, dz, w.yaw) if d > 0.6 or air == 0 else 0
            if air < P["jh"]:
                m |= X
            if air in P["zs"]:
                m |= Z
            if P["cs"] is not None:
                if air == P["cs"]:
                    m |= C
            air += 1
            if air >= P["jl"]:
                air, rest = None, P["jp"]
        elif (P["style"] in ("circle", "shoot") or (P["style"] == "window" and a["coll"] & 0x80) or (P["style"] == "late" and part < P["cut"])
                or (P["style"] == "early" and part > P["cut"])):
            f = max(-1.0, min(1.0, (d - P["ring"]) / 2))           # in / out to the ring, round it otherwise
            m = pad(dx * f + P["side"] * dz * (1 - abs(f)), dz * f - P["side"] * dx * (1 - abs(f)), w.yaw)
            if P["hop"] and (k + P["hop0"]) % P["hop"] < 2:
                m |= X
            if P["style"] == "shoot":
                n = P["shot"] + P["chold"]
                q = k % n
                if q >= P["shot"] - 1:                            # held while circling
                    m |= C
                if q in (P["shot"] - 2, P["shot"] - 1, n - 1, 0): # facing it at the press and at the release
                    m = pad(dx, dz, w.yaw) | (m & (C | X))
        elif away > 0:
            away -= 1
            m = pad(-dx + P["side"] * dz * 0.5, -dz - P["side"] * dx * 0.5, w.yaw)
        elif jump > 0:
            jump -= 1
            m = pad(dx, dz, w.yaw) | (X if jump >= 7 else 0) | (Z if jump in (3, 1) else 0)
        elif d > P["reach"]:
            if P["style"] == "jump" and d < 5:
                jump = 9
            m = pad(dx, dz, w.yaw)
            if P["style"] == "strafe" and d < P["reach"] + 2.5 and k % 6 < 3:
                m = pad(dx + P["side"] * dz, dz - P["side"] * dx, w.yaw)
        else:
            m = pad(dx, dz, w.yaw) if d > 1.0 or k % 4 == 0 else 0
            if k % P["period"] == 0:
                m |= Z
                hits += 1
                if P["style"] in ("hitrun", "strafe") and hits % P["hits"] == 0:
                    away = P["away"]
        if P["boost"] and k % 9 == 0:
            m |= V
        if P["magic"] and k % 7 == 3:
            m |= C
        w.step(m, STEP)
    return "time"


def fight(w, tries=10, seg=240, radius=14.0, maxf=6000, seed=0, magic=False, hpw=1.5, verbose=True, minhp=0.0, boss=False, geo_of=None, dy=None, avoid=(), hover=False):
    """the foes within RADIUS killed: segments of SEG frames, each the best of TRIES random policies from one savestate — score = foes' HP
    taken off (share of their total at the start) + HPW · Adol's HP share kept; a dead / worse-than-MINHP end is refused"""
    rng = random.Random(seed or w.frame)
    if boss:
        w.dy = 1e9
    elif dy:
        w.dy = dy
    t0, f0, hp0 = time.time(), w.frame, w.hp
    total = sum(a["hp"] for _, a in w.foes(radius)) or 1.0
    last, stall = None, 0
    m0 = w.map
    while w.foes(radius) and not w.locked and w.map == m0 and w.frame - f0 < maxf:
        base, bp = w.snap(), last
        h0 = sum(a["hp"] for _, a in w.foes(1e9, 1e9))
        best = None
        for t in range(tries):
            if t:
                w.restore(base)
            P = dict(bp) if (t == 0 and bp) else rnd_policy(rng, magic=magic, boss=boss, hover=hover)
            fs = w.frame
            why = fight_run(w, P, seg, radius)
            h1 = sum(a["hp"] for _, a in w.foes(1e9, 1e9))
            sc = (h0 - h1) / total + hpw * w.hp / max(w.maxhp, 1) - (1e6 if why in ("dead", "left the room") or w.hp <= minhp else 0) + (0.3 - (w.frame - fs) / 4000 if why == "clear" else 0)
            if best is None or sc > best[0]:
                if best:
                    w.free(best[1])
                best = (sc, w.snap(), P, why, w.hp, h1)
            if why in ("clear", "locked") and w.hp >= w.maxhp * 0.98:
                break
        w.restore(best[1])
        w.free(best[1])
        w.free(base)
        if verbose:
            print(f"  f{w.frame}: {best[3]} {best[2]['style']} hp {best[4]:.0f}/{w.maxhp:.0f} foes' hp {h0:.0f} → {best[5]:.0f} ({t + 1} tries)", flush=True)
        if best[0] < -1e5:
            return "every rollout died"
        last = best[2]
        stall = stall + 1 if best[5] >= h0 - 0.5 else 0
        if stall and geo_of and w.foes(radius) and not w.locked:
            approach(w, geo_of, w.foes(radius)[min(stall - 1, len(w.foes(radius)) - 1)][1], avoid=avoid)   # no damage: walk a planned way to one
        if stall >= (12 if boss else 3):
            return "no damage in 3 segments"
    why = "locked (a scene)" if w.locked else "left the room" if w.map != m0 else "clear" if not w.foes(radius) else "the frame cap"
    if verbose:
        print(f"  fight f{f0}..f{w.frame}: {why}; hp {hp0:.0f} → {w.hp:.0f}, {time.time() - t0:.0f} s")
    return why


def approach(w, geo_of, foe, near=2.0, maxf=900, avoid=()):
    """walk the planned path (drops, jumps) to within NEAR of FOE's footprint: a foe behind a wall, up a stair, on a lower floor"""
    WM, geo = geo_of()
    fx, fy, fz = foe["x"], foe["y"], foe["z"]
    fl = [h for h in WM.floors_at(geo, fx, fz) if h <= fy + 0.5]
    y = max(fl) if fl else None
    nav = Nav(WM, geo)

    def est(n):
        x, z = nav.pos(n)
        return max(0.0, math.hypot(x - fx, z - fz) - near)

    def goal(n):
        x, z = nav.pos(n)
        return math.hypot(x - fx, z - fz) <= near and (y is None or abs(n[2] - y) < 1.2)

    why = go(w, geo_of, goal, est, avoid=avoid, maxf=maxf, verbose=False, npcs=False)
    print(f"  f{w.frame}: approach ({fx:.0f}, {fz:.0f}): {why}", flush=True)
    return why


# ------------------------------------------------------------------ the charged volley (a ranged boss: Felghana's Ellefale)
def volley(w, frames=3000, tries=14, anchor=(0.0, 14.0), charge=46, seed=0, verbose=True, retries=5):
    """C held for CHARGE x STEP frames, then released facing the foe (Ignis + gem: the press is a plain shot, the release the charged
    one). The dodge is searched on savestates: 8 steps at a time, the first move (toward ANCHOR first) that loses no HP within the next
    14 steps, else the one that keeps the most. Until the foes are dead, FRAMES, or death."""
    rng = random.Random(seed or w.frame)
    f0 = w.frame

    def total():
        return sum(a["hp"] for a in w.acts if a["foe"])

    def aim():
        fs = sorted((a for a in w.acts if a["foe"]), key=lambda a: -a["hp"])
        return pad(fs[0]["x"] - w.x, fs[0]["z"] - w.z, w.yaw) if fs and w.x is not None else 0

    def home():
        dx, dz = anchor[0] - w.x, anchor[1] - w.z
        return pad(dx, dz, w.yaw) if math.hypot(dx, dz) > 1.0 else 0

    def chunk(first, move, jump, n=8, look=5):
        """run one option (JUMP: the step X goes down, None = no jump) → (hp after the look-ahead, distance from the anchor after)"""
        for i in range(n):
            w.step((first if i == 0 else move) | C | (X if jump is not None and jump <= i < jump + 3 else 0), STEP)
        d, mid = math.hypot(anchor[0] - w.x, anchor[1] - w.z), w.snap()
        for i in range(look):
            w.step(C, STEP)
        hp = w.hp
        w.restore(mid)
        w.free(mid)
        return hp, d

    def cycle():
        """one charge and release from the current state"""
        h0 = total()
        for k in range(charge // 8 + 1):
            base, hp = w.snap(), w.hp
            first = aim() if k == 0 else None
            alts = [(m, j) for j in (None, 0, 2, 4, 6) for m in (0, U, D, L, R) if j is not None or m]
            rng.shuffle(alts)
            best = None
            for t, (m, j) in enumerate([(home(), None)] + alts[:tries - 1]):
                if t:
                    w.restore(base)
                got, d = chunk(m if first is None else first, m, j)
                sc = got * 100 - d
                if best is None or sc > best[0]:
                    if best:
                        w.free(best[1])
                    best = (sc, w.snap(), got)
                if got >= hp:
                    break
            w.restore(best[1])
            w.free(best[1])
            w.free(base)
            if w.hp <= 0 or w.locked or w.dlg:
                return
        # the release: facing the foe, a few variants of the moment; the one that takes the most HP off the foe and keeps Adol's
        base, best = w.snap(), None
        for t in range(6):
            if t:
                w.restore(base)
            for i in range(t // 2):
                w.step(C, STEP)
            w.step(aim() | C, STEP)
            w.step(aim() | (X if t % 2 else 0), STEP)
            for i in range(3):
                w.step(X if t % 2 and i < 1 else 0, STEP)
            mid = w.snap()
            for i in range(20):
                w.step(0, STEP)
            sc = (h0 - total()) * 3 + w.hp
            w.restore(mid)
            w.free(mid)
            if best is None or sc > best[0]:
                if best:
                    w.free(best[1])
                best = (sc, w.snap())
        w.restore(best[1])
        w.free(best[1])
        w.free(base)

    while w.frame - f0 < frames and total() > 0 and not w.locked and not w.dlg:
        h0, hp0 = total(), w.hp
        base, best = w.snap(), None
        for t in range(retries):   # a whole cycle again with other dice while it costs HP
            if t:
                w.restore(base)
            cycle()
            sc = w.hp * 6 + (h0 - total()) - (1e6 if w.hp <= 0 else 0)
            if best is None or sc > best[0]:
                if best:
                    w.free(best[1])
                best = (sc, w.snap())
            if w.locked or w.dlg or (w.hp >= hp0 and h0 - total() >= 25):
                break
        w.restore(best[1])
        w.free(best[1])
        w.free(base)
        if verbose:
            print(f"  f{w.frame}: volley: foe hp {h0:.0f} → {total():.0f} (+ in flight), Adol {hp0:.0f} → {w.hp:.0f} at ({w.x:.1f}, {w.z:.1f}), {t + 1} tries", flush=True)
        if w.hp <= 0:
            return "dead"
    return "locked (a scene)" if w.locked or w.dlg else "clear" if total() <= 0 else "the frame cap"


# ------------------------------------------------------------------ path finding
class Box:
    """an entry's box (map_exits: origin, [x0 y0 z0 x1 y1 z1], angle): the offsets turned by the angle about the origin"""

    def __init__(self, org, box, ang):
        self.o, self.b, self.c, self.s = org, box, math.cos(ang), math.sin(ang)
        self.y0, self.y1 = org[1] + box[1], org[1] + box[4]
        mx, mz = (box[0] + box[3]) / 2, (box[2] + box[5]) / 2
        self.center = org[0] + mx * self.c + mz * self.s, org[2] - mx * self.s + mz * self.c

    def dist(self, x, z):
        dx, dz = x - self.o[0], z - self.o[2]
        lx, lz = dx * self.c - dz * self.s, dx * self.s + dz * self.c
        return math.hypot(max(self.b[0] - lx, 0, lx - self.b[3]), max(self.b[2] - lz, 0, lz - self.b[5]))


class Nav:
    """a grid (S units) over the room's collision (walkmap.room): nodes = (i, j, floor height), 8 neighbours; a step up ≤ UP, a drop ≤
    DROP; walls between knee and head height block; jumps (≤ JUMPUP up, ≤ JUMPLEN across) at a price. JUMP = 2: Felghana's double
    jump (measured: X*12 .*3 X*12 rises 5.8 against a plain jump's 2.95), DJUMPUP / DJUMPLEN, at a higher price"""
    S, UP, JUMPUP, JUMPLEN = 0.5, 0.75, 2.4, 5.0
    DJUMPUP, DJUMPLEN = 6.1, 9.0

    def __init__(self, WM, geo, drop=1.0, jump=False, avoid=()):
        self.WM, self.drop, self.jump = WM, drop, jump
        pts = [p for t in geo["tris"] for p in t[:3]]
        self.x0, self.z1 = min(p[0] for p in pts) - 1, max(p[2] for p in pts) + 1
        self.W, self.H = int((max(p[0] for p in pts) + 1 - self.x0) / self.S) + 1, int((self.z1 - min(p[2] for p in pts) + 1) / self.S) + 1
        fl, _ = WM._floor_samples([t for t in geo["tris"] if t[3][1] >= WM.FLOOR_NY], self.x0, self.z1, self.S, self.W, self.H)
        self.walls = self._walls(geo["tris"])
        self.fl = {}
        for c, hs in fl.items():
            o = []
            for h in sorted(hs):
                if not o or h - o[-1] > 0.3:
                    o.append(h)
                else:
                    o[-1] = h
            self.fl[c] = o
        self.bad, self.boxes = {}, list(avoid)

    def _walls(self, tris):
        """{cell: [(bottom, top)]}: every steep triangle's vertical span at its xz footprint, touching spans joined — not one span
        per cell: a side-on shaft (Felghana's S_2002) stacks ten ledges' faces over a cell"""
        S, out = self.S, {}
        for a, b, c, n in tris:
            if abs(n[1]) >= self.WM.FLOOR_NY:
                continue
            e = max(((a, b), (b, c), (c, a)), key=lambda p: math.hypot(p[0][0] - p[1][0], p[0][2] - p[1][2]))
            dx, dz = e[1][0] - e[0][0], e[1][2] - e[0][2]
            ln2 = dx * dx + dz * dz
            k = max(1, int(math.sqrt(ln2) / (S * 0.4)) + 1)
            pr = sorted((((p[0] - e[0][0]) * dx + (p[2] - e[0][2]) * dz) / ln2 if ln2 > 1e-9 else 0.0, p[1]) for p in (a, b, c))
            for t in range(k + 1):
                u = t / k
                ys = []                                          # the triangle cut at u along its footprint
                for (u0, y0), (u1, y1) in ((pr[0], pr[1]), (pr[1], pr[2]), (pr[0], pr[2])):
                    if u0 - 1e-6 <= u <= u1 + 1e-6:
                        ys += [y0, y1] if u1 - u0 < 1e-6 else [y0 + (y1 - y0) * (u - u0) / (u1 - u0)]
                if ys:
                    out.setdefault(self.cell(e[0][0] + dx * u, e[0][2] + dz * u), []).append((min(ys), max(ys)))
        for c, v in out.items():
            v.sort()
            m = [v[0]]
            for lo, hi in v[1:]:
                if lo <= m[-1][1] + 0.05:
                    m[-1] = (m[-1][0], max(hi, m[-1][1]))
                else:
                    m.append((lo, hi))
            out[c] = m
        return out

    def cell(self, x, z):
        return int((x - self.x0) / self.S), int((self.z1 - z) / self.S)

    def pos(self, c):
        return self.x0 + (c[0] + 0.5) * self.S, self.z1 - (c[1] + 0.5) * self.S

    def blocked(self, c, h):
        for lo, hi in self.walls.get(c, ()):
            if hi > h + 0.8 and lo < h + 1.9:
                return True
        if self.bad.get(c, 0) >= 1:
            return True
        if self.boxes:
            x, z = self.pos(c)
            for b in self.boxes:
                if b.y0 - 1 <= h + 1.075 <= b.y1 + 1 and b.dist(x, z) <= 0.5:
                    return True
        return False

    def edge(self, c, h):
        """no floor at this level there, or a wall"""
        return not any(abs(v - h) < 1.0 for v in self.fl.get(c, ())) or any(hi > h + 0.8 and lo < h + 1.9 for lo, hi in self.walls.get(c, ()))

    def near(self, x, y, z, rad=3):
        """the node nearest to the point (feet height y)"""
        i, j = self.cell(x, z)
        best = None
        for a in range(-rad, rad + 1):
            for b in range(-rad, rad + 1):
                for h in self.fl.get((i + a, j + b), ()):
                    if y is not None and h > y + 1.0:
                        continue
                    d = math.hypot(a, b) + (abs(h - y) * 2 if y is not None else 0) + (3 if self.blocked((i + a, j + b), h) else 0)
                    if best is None or d < best[0]:
                        best = (d, (i + a, j + b, h))
        return best and best[1]

    def path(self, start, goal, est, limit=400000):
        """A*: START node → a node for which GOAL(node) holds; EST(node) = a lower bound → [node] or None"""
        openq, g, prev, n = [(est(start), 0, start)], {start: 0.0}, {start: None}, 0
        self.closest = (1e9, start)
        while openq:
            _f, _c, cur = heapq.heappop(openq)
            if goal(cur):
                out = [cur]
                while prev[cur]:
                    cur = prev[cur]
                    out.append(cur)
                return out[::-1]
            self.closest = min(self.closest, (est(cur), cur))
            n += 1
            if n > limit:
                return None
            i, j, h = cur
            gc = g[cur]
            if _f > gc + est(cur) + 1e-6:
                continue
            for di in (-1, 0, 1):
                for dj in (-1, 0, 1):
                    if not (di or dj):
                        continue
                    c, ln = (i + di, j + dj), math.hypot(di, dj) * self.S
                    nxt = [v for v in self.fl.get(c, ()) if h - self.drop <= v <= h + self.UP]
                    ok = False
                    for v in nxt:
                        if self.blocked(c, v):
                            continue
                        if di and dj and (self.blocked((i + di, j), v) or self.blocked((i, j + dj), v)):
                            continue
                        ok = True
                        cost = gc + ln + 0.6 * sum(1 for q in ((1, 0), (-1, 0), (0, 1), (0, -1)) if self.edge((c[0] + q[0], c[1] + q[1]), v)) * self.S
                        t = (c[0], c[1], v)
                        if cost < g.get(t, 1e18):
                            g[t], prev[t] = cost, cur
                            heapq.heappush(openq, (cost + est(t), n, t))
                    if not ok and self.drop > 1.2:               # walk off a ledge: past its face's cells, nothing in the way up here
                        for k in range(1, 5):
                            c = (i + di * k, j + dj * k)
                            if self.blocked(c, h):
                                break
                            vs = [v for v in self.fl.get(c, ()) if h - self.drop <= v <= h + self.UP and not self.blocked(c, v)]
                            if vs:
                                v = max(vs)
                                t, cost = (c[0], c[1], v), gc + ln * k + 2
                                if cost < g.get(t, 1e18):
                                    g[t], prev[t] = cost, cur
                                    heapq.heappush(openq, (cost + est(t), n, t))
                                break
                    if self.jump and (not ok or self.jump == 2):   # (2: also up onto a ledge that overhangs walkable floor)
                        up, far = (self.DJUMPUP, self.DJUMPLEN) if self.jump == 2 else (self.JUMPUP, self.JUMPLEN)
                        for k in range(1, int(far / ln) + 1):
                            c = (i + di * k, j + dj * k)
                            if self.blocked(c, h + up):
                                break
                            for v in self.fl.get(c, ()):
                                if ok and v <= h + self.UP:
                                    continue
                                if self.jump == 2 and any(max(h, v) + 0.8 < f < max(h, v) + 6.0 for m in range(1, k)
                                                          for f in self.fl.get((i + di * m, j + dj * m), ())):
                                    continue                 # (a platform in the way of the flight)
                                if h - 6 <= v <= h + up and not self.blocked(c, v) and (k > 1 or v > h + self.UP or v < h - self.drop):
                                    t = (c[0], c[1], v)
                                    cost = gc + ln * k + 6
                                    if self.jump == 2:       # short hops first: a stair of ledges is taken one at a time
                                        cost += (ln * k / 2) ** 2 + max(0.0, v - h)
                                    if cost < g.get(t, 1e18):
                                        g[t], prev[t] = cost, cur
                                        heapq.heappush(openq, (cost + est(t), n, t))
        return None


LADDER = ((1.0, False), (2.3, False), (1.0, True), (4.5, False), (4.5, True), (9.0, True), (4.5, 2), (9.0, 2))


def go(w, geo_of, goal, est, avoid=(), drop=None, jump=False, maxf=4000, fightr=0.0, until=None, verbose=True, fight_kw=None, npcs=True,
       djump=False):
    """walk to a node where GOAL holds; GEO_OF() = the room's geometry now. → 'there' | 'map' | 'locked' | 'text' | 'no path' | 'stuck' | …"""
    WM, geo = geo_of()
    nav = Nav(WM, geo, drop or 1.0, jump, avoid)
    ladder, said = drop is None, None
    end, m0, fails = w.frame + maxf, w.map, 0
    while w.frame < end:
        if w.map != m0:
            return "map"
        for c in [c for c, v in nav.bad.items() if v == 2]:
            del nav.bad[c]
        for a in (w.acts if npcs else ()):
            if not a["foe"] and a["coll"] & 0x80 and abs(a["y"] - w.y) < 3 and math.hypot(a["x"] - w.x, a["z"] - w.z) > 1.2:
                i, j = nav.cell(a["x"], a["z"])
                for q in range(-1, 2):
                    for s in range(-1, 2):
                        nav.bad.setdefault((i + q, j + s), 2)
        st = nav.near(w.x, w.y - WM.FEET, w.z)
        if not st:
            return "off the map"
        for nav.drop, nav.jump in [s for s in LADDER if djump or s[1] != 2] if ladder else ((drop, jump),):   # stairs first; then ledges to drop from; then jumps
            path = nav.path(st, goal, est)
            if path:
                break
        if ladder and path and (nav.drop, nav.jump) != LADDER[0] and (nav.drop, nav.jump) != said:
            said = nav.drop, nav.jump
            print(f"  [f{w.frame}: the way needs drops of up to {nav.drop:g}" + (" and double jumps]" if nav.jump == 2 else " and jumps]" if nav.jump else "]"))
        if not path:
            c = nav.closest[1]
            print(f"  no path: the nearest reachable point is ({nav.pos(c)[0]:.1f}, y{c[2]:.1f}, {nav.pos(c)[1]:.1f}), {nav.closest[0]:.1f} short")
            return "no path"
        pts = [(*nav.pos(p), p[2]) for p in path]
        i, best, idle = 0, 1e9, 0
        while w.frame < end:
            if w.map != m0:
                return "map"
            if w.hp <= 0:
                return "dead"
            if w.locked:
                return "locked"
            if w.text or w.dlg:
                return "text"
            if until and until(w):
                return "until"
            if fightr and w.foes(fightr, 2.5):
                why = fight(w, radius=fightr + 4, verbose=verbose, **(fight_kw or {}))
                if why not in ("clear", "no damage in 3 segments"):
                    return why
                if why != "clear":
                    fightr = 0.0
                break                                            # plan again from here
            near = min(range(i, min(i + 12, len(pts))), key=lambda k: math.hypot(pts[k][0] - w.x, pts[k][1] - w.z) + abs(pts[k][2] + WM.FEET - w.y))
            i = max(i, near)
            if (i >= len(pts) - 1 or math.hypot(pts[-1][0] - w.x, pts[-1][1] - w.z) < 0.45) and abs(pts[-1][2] + WM.FEET - w.y) < 1.6:
                return "there"
            tgt = min(i + 2, len(pts) - 1)
            seg_jump = any(math.hypot(pts[k + 1][0] - pts[k][0], pts[k + 1][1] - pts[k][1]) > 0.75 or pts[k + 1][2] - pts[k][2] > nav.UP
                           for k in range(i, min(i + 1, len(pts) - 1)))
            if seg_jump:
                q = pts[i + 1]
                hop = X if q[2] > pts[i][2] - 0.5 or math.hypot(q[0] - pts[i][0], q[1] - pts[i][1]) > 2.6 else 0   # else: walk off
                dbl = nav.jump == 2 and hop and (q[2] - pts[i][2] > nav.JUMPUP or math.hypot(q[0] - pts[i][0], q[1] - pts[i][1]) > nav.JUMPLEN)
                from_ = (w.x, w.z, w.y)
                for _ in range(2):                               # line up on the take-off cell, facing the landing
                    w.step(pad(q[0] - w.x, q[1] - w.z, w.yaw), 2)
                for t in range(32 if dbl else 18):
                    dq = math.hypot(q[0] - w.x, q[1] - w.z)
                    press = hop if (t < 4 or 5 <= t < 9 if dbl else t < 5) else 0      # (double: X 12 frames, up 3, 12 again)
                    push = dq > 0.3 and (not dbl or q[2] - pts[i][2] < 1.5 or math.hypot(q[0] - pts[i][0], q[1] - pts[i][1]) > 2 or w.y - WM.FEET > q[2] - 0.6)  # (a face stops a jump pushed into it)
                    w.step((pad(q[0] - w.x, q[1] - w.z, w.yaw) if push else 0) | press, 3)
                    if w.map != m0 or w.locked or w.x is None or (t > (10 if dbl else 5) and dq < 0.5 and abs(w.y - WM.FEET - q[2]) < 0.3):
                        break
                still = w.map == m0 and w.x is not None and math.hypot(w.x - from_[0], w.z - from_[1]) < 0.3 and abs(w.y - from_[2]) < 0.3
                if still:                                        # (nothing moved: something the grid does not show)
                    nav.bad[path[i + 1][:2]] = 1
                    fails += 1
                    if verbose:
                        print(f"  [f{w.frame}: jump from ({pts[i][0]:.1f}, {pts[i][1]:.1f}, y{pts[i][2]:.1f}) to ({q[0]:.1f}, {q[1]:.1f}, y{q[2]:.1f}) did not move him]")
                    if fails > 12:
                        return "stuck"
                if w.map == m0 and w.x is not None and abs(w.y - WM.FEET - q[2]) > 1.0 and not (
                        pts[i][2] + 1.0 < w.y - WM.FEET < q[2]):     # (short but on a higher step: plan again from there)
                    fails += 1
                    if verbose:
                        print(f"  [f{w.frame}: {'double ' if dbl else ''}jump from ({pts[i][0]:.1f}, {pts[i][1]:.1f}, y{pts[i][2]:.1f}) to ({q[0]:.1f}, {q[1]:.1f}, y{q[2]:.1f}) fell short: at ({w.x:.1f}, {w.z:.1f}, y{w.y - WM.FEET:.1f})]")
                    if fails > 12:
                        return "jump failed"
                    nav.bad[path[i + 1][:2]] = 1
                break
            w.step(pad(pts[tgt][0] - w.x, pts[tgt][1] - w.z, w.yaw), STEP)
            if w.x is None:
                continue
            left = (len(pts) - i) * nav.S + math.hypot(pts[tgt][0] - w.x, pts[tgt][1] - w.z)
            if left < best - 0.15:
                best, idle = left, 0
            else:
                idle += 1
            if idle > 9:
                fails += 1
                c = path[min(i + 1, len(path) - 1)][:2]
                nav.bad[c] = 1
                a = path[min(i + 2, len(path) - 1)][:2]
                nav.bad[a] = 1
                if fails > 14:
                    return "stuck"
                for _ in range(3):                               # step back before the new plan
                    w.step(pad(w.x - pts[tgt][0] + 0.3, w.z - pts[tgt][1], w.yaw), STEP)
                break
    return "the frame cap"
