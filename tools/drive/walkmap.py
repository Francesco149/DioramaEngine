r"""walkmap — a top-down walk map of a Ys VI room from its collision files (`rd map R` / `rd map R floor`).

Source: the game's own archives under $DIORAMA_GAME/release (data.ni/.na + the data_1201 / data_a00 / data_us overlays,
docs/formats/archive.md; read-only, nothing extracted to disk).

How retail picks a room's model (room_files): the map record's directory (+4, "s_46\\s_4699\\") → the map load 0x43fac0
starts the script named after its last directory, "data\\map\\<dir><last>.xso" (script_start 0x43e070) → that script's
funcid 40 (gscript_vm.c; 0x43ecd0 map_objs_load) loads "data\\map\\<dir><name>.sob" → every .SOB record becomes a GoMesh
(pool 12; 0x48f1c0 mesh_setup: its model path +0, its name kept at GoMesh +0x20C) — record 0 is the room's own model.
The model names its collision files in three 80-byte header slots (file offsets 124 / 204 / 284 = model +188 / +268 /
+348, read by 0x48f1c0 into the parts +0x438 / +0x424 / +0x410 through 0x4eb2c0 → 0x4eb110, each "<the model's
dir><name>": "YCO\0", version 1, n, 4 header dwords, then n 96-byte triangles: v0 v1 v2 (9 f32), the normal (3 f32), ...).
Checked over every record (`python3 tools/drive/walkmap.py --check`): the 218 game rooms (records 8..225) all load
"<last>.sob" whose record 0 is "<dir><last>.ymo" (boss rooms' TimeAttack scripts load the same .sob); only the debug
room s_battle1 (229) borrows s_5599's model.
The third slot (`__C`, .ymo +0x11C) is the set actors stand on and slide along (actor_move FUN_0044a810's ground / ceiling
rays + wall sweep; docs/formats/yco.md), so the walk map is drawn from it; `__S` is the visual surface (shadows,
effects), `__W` water. The .SOB's other records place further models (platforms, chests, ...): each one's own `__S` set is added
at its position / Y rotation / scale, and `box_*` models are marked as chests.

Pure functions of the bytes + the live overlays the caller passes; no session access here.
"""
import math
import os
import re
import struct
import zlib

GAME = os.environ.get("DIORAMA_GAME", "/mnt/ephemeral/ys6-decomp/game")
ARCHIVES = ("data", "data_1201", "data_a00", "data_us")       # the mount order (FUN_004cff00): later ones overlay
SEED = 0x7C53F961
FLOOR_NY = 0.35          # |normal.y| at least this = a floor (up) / ceiling (down); below = a wall
YMO_SLOTS = (124, 204, 284)  # __S / __W / __C names in a .YMO (model +188 / +268 / +348)


def _decrypt(b):
    out, s = bytearray(b), SEED
    for i in range(len(out)):
        s = (s * 15625) & 0xFFFFFFFF
        out[i] = (out[i] - (s >> 16)) & 0xFF
    return bytes(out)


class Archive:
    """the merged index (name → archive, size, offset); names as stored: upper case, '\\', no DATA\\ prefix"""
    _cache = {}

    def __init__(self, game=GAME):
        self.game = game
        if game in Archive._cache:
            self.ent = Archive._cache[game]
            return
        ent = {}
        for n in ARCHIVES:
            p = os.path.join(game, "release", n + ".ni")
            if not os.path.exists(p):
                if n == "data":
                    raise SystemExit(f"walk map: no {p} (game data: DIORAMA_GAME; on maximus `offload fetch {game}`)")
                continue
            d = open(p, "rb").read()
            cnt, nsz = struct.unpack_from("<II", d, 4)
            rec = _decrypt(d[16:16 + 16 * cnt])
            names = _decrypt(d[16 + 16 * cnt:16 + 16 * cnt + nsz])
            for i in range(cnt):
                _h, sz, off, no = struct.unpack_from("<4I", rec, 16 * i)
                nm = names[no:names.index(b"\0", no)].decode("cp932", "replace")
                ent[nm] = (n, sz, off & 0x3FFFFFFF)
        self.ent = Archive._cache[game] = ent

    @staticmethod
    def norm(name):
        n = name.replace("/", "\\").upper()
        return n[5:] if n.startswith("DATA\\") else n

    def get(self, name):
        """the file's bytes (the `.Z` entry unpacked when there is one, as the game asks for it first), or None"""
        n = self.norm(name)
        for k, z in ((n + ".Z", True), (n, False)):
            if k in self.ent:
                arc, sz, off = self.ent[k]
                with open(os.path.join(self.game, "release", arc + ".na"), "rb") as f:
                    f.seek(off)
                    b = f.read(sz)
                return zlib.decompress(b[8:]) if z else b
        return None


def yco_tris(b):
    """→ [(v0, v1, v2, normal)] of a .YCO (the layout 0x4eb110 copies: 28-byte header, 96-byte triangles)"""
    if not b or b[:4] != b"YCO\0":
        return []
    n = struct.unpack_from("<I", b, 8)[0]
    out = []
    for i in range(n):
        v = struct.unpack_from("<12f", b, 28 + 96 * i)
        out.append(((v[0], v[1], v[2]), (v[3], v[4], v[5]), (v[6], v[7], v[8]), (v[9], v[10], v[11])))
    return out


def ymo_ycos(b):
    """the collision names of a .YMO's three slots (__S, __W, __C; '' = none)"""
    out = []
    for o in YMO_SLOTS:
        s = b[o:o + 80].split(b"\0")[0] if b and len(b) >= o + 80 else b""
        out.append(s.decode("latin1") if re.fullmatch(rb"[A-Za-z0-9_]+\.yco", s, re.I) else "")
    return out


def xso_calls(b, fns):
    """→ [(entry id, funcid, string operand)] of a script image's funcid-FNS calls (opcode 2; gscript_vm.c script_run):
    "XSR\0", ?, n entries (+8); entries at +0x10 (20 bytes: id, prio, code offset, length in dwords, strings); the code
    from +0x10 + 20 n; after an entry's code its string offsets (dwords), the strings past them (xso_ptr 0x490a80)"""
    if not b or b[:4] != b"XSR\0":
        return []
    n = struct.unpack_from("<I", b, 8)[0]
    out, cbase = [], 16 + 20 * n
    for k in range(n):
        eid, _prio, ofs, ln, ns = struct.unpack_from("<iIIIi", b, 16 + 20 * k)
        code, pc = cbase + ofs, 0
        tab = code + 4 * ln
        while pc < ln:
            ins = struct.unpack_from("<I", b, code + 4 * pc)[0]
            pc += 1
            op = ins >> 24
            if op == 2:
                fn = (ins >> 12) & 0xFFF
                if fn in fns:
                    i = struct.unpack_from("<i", b, code + 4 * pc)[0]
                    s = None
                    if i != -1:
                        p = tab + struct.unpack_from("<I", b, tab + 4 * i)[0] + 4 * ns
                        s = b[p:b.index(b"\0", p)].decode("latin1")
                    out.append((eid, fn, s))
                pc += ins & 0xFFF
            elif op in (3, 4, 5, 6, 7, 8, 9, 10, 11, 14, 15, 16, 17, 18, 19):
                pc += 1                                         # (one operand dword)
    return out


def room_files(mapdir, game=GAME):
    """retail's choice of a room's files (see the module doc): → dict(dir, script, sob, model, ycos) — sob '' when the
    map's script loads none (title / demo records), model '' when the .SOB is missing"""
    A = Archive(game)
    d = "MAP\\" + mapdir.replace("/", "\\").strip("\\").upper() + "\\"
    last = d.rstrip("\\").split("\\")[-1]
    script = d + last + ".XSO"
    calls = xso_calls(A.get(script), (40, 55))
    sobs = [c[2] for c in calls if c[1] == 40 and c[2]]
    if not sobs:                                                # one level of called scripts (funcid 55)
        for c in calls:
            if c[1] == 55 and c[2]:
                sobs += [x[2] for x in xso_calls(A.get(d + c[2].upper() + ("" if "." in c[2] else ".XSO")), (40,)) if x[2]]
    sob = d + sobs[0].upper() + ".SOB" if sobs else ""
    objs = sob_objects(A.get(sob)) if sob else []
    model = A.norm(objs[0]["model"]) if objs and objs[0]["type"] != 2 else ""
    ycos = ymo_ycos(A.get(model)) if model else ["", "", ""]
    mdir = model.rsplit("\\", 1)[0] + "\\" if model else d
    return {"dir": d, "script": script, "sobs": sobs, "sob": sob, "objects": objs, "model": model,
            "ycos": [mdir + y.upper() if y else "" for y in ycos]}


def sob_objects(b):
    """→ [dict(model, pos, rot, scale, label, type)] of a .SOB ("SOB\0", ver, record size, count; records: the model
    path +0, position +0x104, rotation (rx, ry, rz radians) +0x110, scale +0x11C, label +0x128, type +0x148 (2: a skybox))"""
    if not b or b[:4] != b"SOB\0":
        return []
    _ver, sz, cnt = struct.unpack_from("<3I", b, 4)
    out = []
    for i in range(cnt):
        o = 16 + i * sz
        if o + 0x148 > len(b):
            break
        out.append({"model": b[o:o + 0x104].split(b"\0")[0].decode("latin1"),
                    "pos": struct.unpack_from("<3f", b, o + 0x104), "rot": struct.unpack_from("<3f", b, o + 0x110),
                    "scale": struct.unpack_from("<3f", b, o + 0x11C),
                    "label": b[o + 0x128:o + 0x148].split(b"\0")[0].decode("latin1", "replace"),
                    "type": struct.unpack_from("<i", b, o + 0x148)[0]})
    return out


def _xform(tris, pos, ry, sc):
    c, s = math.cos(ry), math.sin(ry)   # D3DXMatrixRotationY (left-handed): x' = x c + z s, z' = −x s + z c

    def p(v):
        x, y, z = v[0] * sc[0], v[1] * sc[1], v[2] * sc[2]
        return (x * c + z * s + pos[0], y + pos[1], -x * s + z * c + pos[2])

    def nrm(n):
        return (n[0] * c + n[2] * s, n[1], -n[0] * s + n[2] * c)
    return [(p(a), p(b), p(d), nrm(n)) for a, b, d, n in tris]


def _xmat(tris, m):
    """triangles from a mesh's local space by its live world matrix (GoMesh +0x160, D3D row vectors: v' = v·M)"""
    def p(v):
        return (v[0] * m[0] + v[1] * m[4] + v[2] * m[8] + m[12], v[0] * m[1] + v[1] * m[5] + v[2] * m[9] + m[13],
                v[0] * m[2] + v[1] * m[6] + v[2] * m[10] + m[14])

    def nrm(n):
        x, y, z = n[0] * m[0] + n[1] * m[4] + n[2] * m[8], n[0] * m[1] + n[1] * m[5] + n[2] * m[9], n[0] * m[2] + n[1] * m[6] + n[2] * m[10]
        k = math.sqrt(x * x + y * y + z * z) or 1.0
        return (x / k, y / k, z / k)
    return [(p(a), p(b), p(d), nrm(n)) for a, b, d, n in tris]


def room(mapdir, game=GAME, live=None):
    """the room's geometry: {'tris': [...], 'chests': [(x, y, z, label)], 'saves': [...], 'objects': n, 'files': [...],
    'model': the room's model (retail's pick: room_files)}. LIVE [rdfix4]: the GoMesh pool's objects now, [{name, world
    (16 f32, +0x160), collides (+0x2BC)}] in live order — each .SOB record past 0 takes the next live GoMesh of its model
    (by name) and is drawn by that one's world matrix (a platform / table / bridge where it is NOW, not where the file put
    it), left out when its collision is off; live GoMeshes no record matched (script-made) are added the same way.
    'moved' / 'off' / 'extra' list what differed from the file"""
    A = Archive(game)
    rf = room_files(mapdir, game)
    d = rf["dir"]
    if not rf["model"]:
        raise SystemExit(f"walk map: {rf['script']} loads no room model ({'no .sob' if not rf['sob'] else rf['sob'] + ' is missing'})")
    s_name = rf["ycos"][2] or rf["ycos"][0] or rf["model"][:-4] + "__S.YCO"   # __C: what actors walk on
    tris, files = yco_tris(A.get(s_name)), [s_name]
    chests, saves, nobj = [], [], 0
    o0 = rf["objects"][0]
    if any(abs(v) > 1e-6 for v in o0["pos"]) or abs(o0["rot"][1]) > 1e-6 or any(abs(v - 1) > 1e-6 for v in o0["scale"]):
        tris = _xform(tris, o0["pos"], o0["rot"][1], o0["scale"])  # (every game room's record 0 sits at the origin, unscaled)
    pool = {}                                                   # live GoMeshes by model, in live order (live[0] = record 0)
    for k, lm in enumerate(live or []):
        if k:
            pool.setdefault(A.norm(lm["name"]), []).append(lm)
    moved, off, extra = [], [], []

    def ccoll(m):
        om = A.get(m)
        sname = ymo_ycos(om)[2] if om is not None else ""      # __C only: a model without one (asiba_02's bare
        if not sname:                                           # ".yco") gives actors nothing to stand on
            return []
        return yco_tris(A.get(m.rsplit("\\", 1)[0] + "\\" + sname))
    for o in rf["objects"][1:]:                                 # record 0 = the room's own model
        if o["type"] == 2:                                      # a skybox (GoSkyBox): no collision
            continue
        m = A.norm(o["model"])
        x, y, z = o["pos"]
        lm = pool[m].pop(0) if pool.get(m) else None
        if lm:
            lx, ly, lz = lm["world"][12:15]
            if math.dist((x, y, z), (lx, ly, lz)) > 0.05:
                moved.append((o["label"] or m.rsplit("\\", 1)[-1], (x, y, z), (lx, ly, lz)))
            x, y, z = lx, ly, lz
        low = m.lower()
        if "\\box" in low or "\\takara" in low:
            chests.append((x, y, z, o["label"]))
        if "save" in low:
            saves.append((x, y, z, o["label"]))
        if lm and not lm["collides"]:
            off.append((o["label"] or m.rsplit("\\", 1)[-1], (x, y, z)))
            continue
        t = ccoll(m)
        if t:
            tris += _xmat(t, lm["world"]) if lm else _xform(t, o["pos"], o["rot"][1], o["scale"])
            nobj += 1
    for m, rest in pool.items():                                # live meshes no record placed (a script made them)
        for lm in rest:
            t = ccoll(m) if lm["collides"] else []
            if t:
                tris += _xmat(t, lm["world"])
                nobj += 1
            extra.append((m.rsplit("\\", 1)[-1], tuple(lm["world"][12:15]), bool(t)))
    return {"tris": tris, "chests": chests, "saves": saves, "objects": nobj, "files": files, "dir": d, "model": rf["model"],
            "sob": rf["sob"], "moved": moved, "off": off, "extra": extra, "live": live is not None}


# ------------------------------------------------------------------ the grid
def _floor_samples(tris, x0, z1, step, W, H):
    """{cell: [floor heights]} at the cell centres; walls: {cell: (bottom, top)} along steep triangles' footprints"""
    floors, walls = {}, {}
    for a, b, c, n in tris:
        if n[1] >= FLOOR_NY:
            xs, zs = (a[0], b[0], c[0]), (a[2], b[2], c[2])
            i0, i1 = max(0, int((min(xs) - x0) / step)), min(W - 1, int((max(xs) - x0) / step))
            j0, j1 = max(0, int((z1 - max(zs)) / step)), min(H - 1, int((z1 - min(zs)) / step))
            den = (b[2] - c[2]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[2] - c[2])
            if abs(den) < 1e-12 or i0 > i1 or j0 > j1:
                continue
            for j in range(j0, j1 + 1):
                z = z1 - (j + 0.5) * step
                for i in range(i0, i1 + 1):
                    x = x0 + (i + 0.5) * step
                    l1 = ((b[2] - c[2]) * (x - c[0]) + (c[0] - b[0]) * (z - c[2])) / den
                    l2 = ((c[2] - a[2]) * (x - c[0]) + (a[0] - c[0]) * (z - c[2])) / den
                    l3 = 1 - l1 - l2
                    if l1 >= -1e-4 and l2 >= -1e-4 and l3 >= -1e-4:
                        floors.setdefault((i, j), []).append(l1 * a[1] + l2 * b[1] + l3 * c[1])
        elif n[1] > -FLOOR_NY:                                  # a wall: walk its xz footprint (the longest edge)
            e = max(((a, b), (b, c), (c, a)), key=lambda p: math.hypot(p[0][0] - p[1][0], p[0][2] - p[1][2]))
            ln = math.hypot(e[0][0] - e[1][0], e[0][2] - e[1][2])
            lo, hi = min(a[1], b[1], c[1]), max(a[1], b[1], c[1])
            k = max(1, int(ln / (step * 0.4)) + 1)
            for t in range(k + 1):
                x = e[0][0] + (e[1][0] - e[0][0]) * t / k
                z = e[0][2] + (e[1][2] - e[0][2]) * t / k
                i, j = int((x - x0) / step), int((z1 - z) / step)
                if 0 <= i < W and 0 <= j < H:
                    w = walls.get((i, j))
                    walls[(i, j)] = (min(lo, w[0]), max(hi, w[1])) if w else (lo, hi)
    return floors, walls


def _pick(hs, ref):
    """the floor the player would be on at ref height: the nearest one, one at or below ref + 0.6 preferred"""
    return min(hs, key=lambda h: abs(h - ref) + (0 if h <= ref + 0.6 else 1.0))


FEET = 1.075   # an actor's y above the floor it stands on [RD wm1, map 64: Adol py −2.925 on the y −4.0 floor; DRIVER: ~1.1 on y 0]


def feet(geo, px, py, pz):
    """the floor Adol stands on / will land on: the highest floor under (px, pz) at or below his feet (py − FEET + 0.3);
    none: py − FEET"""
    best = None
    for a, b, c, n in geo["tris"]:
        if n[1] < FLOOR_NY:
            continue
        den = (b[2] - c[2]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[2] - c[2])
        if abs(den) < 1e-12:
            continue
        l1 = ((b[2] - c[2]) * (px - c[0]) + (c[0] - b[0]) * (pz - c[2])) / den
        l2 = ((c[2] - a[2]) * (px - c[0]) + (a[0] - c[0]) * (pz - c[2])) / den
        l3 = 1 - l1 - l2
        if min(l1, l2, l3) >= -1e-4:
            h = l1 * a[1] + l2 * b[1] + l3 * c[1]
            if h <= py - FEET + 0.3 and (best is None or h > best):
                best = h
    return py - FEET if best is None else best


def floors_at(geo, x, z):
    """every floor height under (x, z) (the walkable triangles: |normal.y| ≥ FLOOR_NY)"""
    out = []
    for a, b, c, n in geo["tris"]:
        if n[1] < FLOOR_NY:
            continue
        if not (min(a[0], b[0], c[0]) - 1e-4 <= x <= max(a[0], b[0], c[0]) + 1e-4 and
                min(a[2], b[2], c[2]) - 1e-4 <= z <= max(a[2], b[2], c[2]) + 1e-4):
            continue
        den = (b[2] - c[2]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[2] - c[2])
        if abs(den) < 1e-12:
            continue
        l1 = ((b[2] - c[2]) * (x - c[0]) + (c[0] - b[0]) * (z - c[2])) / den
        l2 = ((c[2] - a[2]) * (x - c[0]) + (a[0] - c[0]) * (z - c[2])) / den
        l3 = 1 - l1 - l2
        if min(l1, l2, l3) >= -1e-4:
            out.append(l1 * a[1] + l2 * b[1] + l3 * c[1])
    return out


def stacked(geo, step=1.0, gap=3.0):
    """the share of the room's floor cells that hold 3+ floors more than GAP apart (ledges stacked over each other): the
    side-view shafts (Kishgal 54 / 55: 0.77) against ordinary rooms (53, Ruins 59 / 60, 196: 0.00) [rdfix4]. The camera's
    pitch does not tell them apart (view dir y −0.34 in 54, −0.31 in 196, −0.28 in Ruins 59)"""
    T = geo["tris"]
    if not T:
        return 0.0
    xs = [v[0] for t in T for v in t[:3]]
    zs = [v[2] for t in T for v in t[:3]]
    x0, z1 = min(xs), max(zs)
    W, H = int((max(xs) - x0) / step) + 1, int((z1 - min(zs)) / step) + 1
    fl, _ = _floor_samples(T, x0, z1, step, W, H)
    multi = 0
    for hs in fl.values():
        hs = sorted(hs)
        lv = [hs[0]]
        for h in hs[1:]:
            if h - lv[-1] > gap:
                lv.append(h)
        multi += len(lv) >= 3
    return multi / max(1, len(fl))


def glyph(dy):
    if abs(dy) < 0.5:
        return "."
    k = int(round(abs(dy)))
    if dy > 0:
        return str(k) if k <= 9 else "^"
    return "abcdefghi"[k - 1] if k <= 9 else "v"


def _snap(v, step, up):
    """v onto the grid whose cell CENTRES are multiples of step (edges at k·step ± step/2)"""
    k = math.ceil(v / step - 0.5) if up else math.floor(v / step + 0.5)
    return k * step + (step / 2 if up else -step / 2)


def zlabel(z, step):
    """a row's label: its centre's z — exact (the grid's centres are multiples of the step)"""
    v = round(z, 2)
    return f"{v:6.0f} " if v == int(v) else f"{v:6g} "


def grid(geo, player, actors=(), exits=(), step=1.0, radius=None, width=120, center=None, lands=(), level=None):
    """→ (lines, legend) — the ASCII walk map. player = (x, y, z); actors = [(x, y, z, cls, label)] with cls in 'MNA?';
    exits = [(x0, x1, z0, z1, label)]; lands = [(x, z, label)]: where intra-map exits put Adol ('+'); level: the floor
    height the map is drawn relative to (default the floor under Adol's feet)"""
    T = geo["tris"]
    if not T:
        return ["(no collision triangles)"], []
    px, py, pz = player
    ref = feet(geo, px, py, pz) if level is None else level
    cx, cz = center or (px, pz)
    if radius:
        x0, x1, z0, z1 = cx - radius, cx + radius, cz - radius, cz + radius
    else:
        xs = [v[0] for t in T for v in t[:3]]
        zs = [v[2] for t in T for v in t[:3]]
        x0, x1, z0, z1 = min(xs) - 1, max(xs) + 1, min(zs) - 1, max(zs) + 1
    if (x1 - x0) / step > width:
        step = math.ceil((x1 - x0) / width * 4) / 4
    # the window snapped so that cell centres sit on multiples of the step: each row's label is its exact centre (an
    # unsnapped window put centres on .5s, and Python's round-half-even printed "82 80 80 78" for 81.5 80.5 79.5 …)
    x0, x1, z0, z1 = _snap(x0, step, False), _snap(x1, step, True), _snap(z0, step, False), _snap(z1, step, True)
    W, H = int(round((x1 - x0) / step)), int(round((z1 - z0) / step))
    floors, walls = _floor_samples(T, x0, z1, step, W, H)
    rows = [[" "] * W for _ in range(H)]
    pick = {}
    for (i, j), hs in floors.items():
        h = pick[(i, j)] = _pick(hs, ref)
        rows[j][i] = glyph(h - ref)
    for (i, j), (lo, hi) in walls.items():
        h = pick.get((i, j))
        if h is not None and hi > h + 0.8 and lo < h + 1.5:
            rows[j][i] = "#"

    def at(x, z):
        i, j = int((x - x0) / step), int((z1 - z) / step)
        return (i, j) if 0 <= i < W and 0 <= j < H else None
    legend = []
    for k, (ex0, ex1, ez0, ez1, lab) in enumerate(exits):
        for j in range(H):
            z = z1 - (j + 0.5) * step
            for i in range(W):
                x = x0 + (i + 0.5) * step
                if ex0 <= x <= ex1 and ez0 <= z <= ez1:
                    rows[j][i] = "="
        c = at((ex0 + ex1) / 2, (ez0 + ez1) / 2)
        if c:                                    # a one-cell box still shows
            rows[c[1]][c[0]] = "="
        legend.append(f"= exit {lab}" + ("" if (ex0 <= x1 and ex1 >= x0 and ez0 <= z1 and ez1 >= z0) else "  (off the window)"))
    for x, y, z, lab in geo["chests"]:
        c = at(x, z)
        if c:
            rows[c[1]][c[0]] = "$"
        legend.append(f"$ chest {lab or '?'} ({x:.1f}, y{y:.1f}, {z:.1f})")
    for x, y, z, lab in geo["saves"]:
        c = at(x, z)
        if c:
            rows[c[1]][c[0]] = "S"
        legend.append(f"S save ({x:.1f}, y{y:.1f}, {z:.1f})")
    for x, z, lab in lands:
        c = at(x, z)
        if c and rows[c[1]][c[0]] != "=":
            rows[c[1]][c[0]] = "+"                         # (the exit's own legend line gives its coordinates)
    for x, y, z, cls, lab in actors:
        c = at(x, z)
        if c:
            rows[c[1]][c[0]] = cls
        legend.append(f"{cls} {lab} ({x:.1f}, y{y:.1f}, {z:.1f})  d {math.hypot(x - px, z - pz):.1f}"
                      + ("" if c else "  (off the window)"))
    c = at(px, pz)
    if c:
        rows[c[1]][c[0]] = "@"
    # x ruler: a tick + label every 10 units
    lab = [" "] * W
    tick = [" "] * W
    for g in range(int(math.floor(x0 / 10)) * 10, int(x1) + 10, 10):
        i = int(math.floor((g - x0) / step))
        if 0 <= i < W:
            tick[i] = "|"
            for k, ch in enumerate(str(g)):
                if i + k < W:
                    lab[i + k] = ch
    out = [f"     x {x0:g} … {x1:g}, z {z0:g} … {z1:g}, one cell = {step:g} units (up = +z = U, right = +x = R)",
           "       " + "".join(lab), "       " + "".join(tick)]
    for j in range(H):
        z = z1 - (j + 0.5) * step
        out.append(zlabel(z, step) + "".join(rows[j]).rstrip())
    out.append("       " + "".join(tick))
    return out, legend


GLYPHS = ("@ Adol   . floor at Adol's height (±0.5)   1-9 ^ that many units higher (^ ≥ 10)   a-i v lower (a = 1 … i = 9, "
          "v ≥ 10)   # wall   ' ' no floor (pit / outside)   = exit box   + where an exit in this map lands   $ chest   S save   "
          "M hostile   A ally   N NPC   ? other actor")


def png(geo, player, actors, exits, path, scale=8.0):
    """a height-coloured top-down picture (absolute y: blue low → red high) with the same markers"""
    import colorsys
    from PIL import Image, ImageDraw
    T = [t for t in geo["tris"] if t[3][1] >= FLOOR_NY]
    if not T:
        return None
    xs = [v[0] for t in T for v in t[:3]]
    zs = [v[2] for t in T for v in t[:3]]
    x0, x1, z0, z1 = min(xs) - 2, max(xs) + 2, min(zs) - 2, max(zs) + 2
    ys = [sum(v[1] for v in t[:3]) / 3 for t in T]
    y0, y1 = min(ys), max(ys)
    W, H = int((x1 - x0) * scale) + 1, int((z1 - z0) * scale) + 1
    im = Image.new("RGB", (W, H), (255, 255, 255))
    d = ImageDraw.Draw(im)

    def tp(x, z):
        return ((x - x0) * scale, (z1 - z) * scale)

    def col(y):
        r, g, b = colorsys.hsv_to_rgb(0.7 * (1 - (y - y0) / max(1e-6, y1 - y0)), 0.85, 0.95)
        return (int(r * 255), int(g * 255), int(b * 255))
    for k in sorted(range(len(T)), key=lambda k: ys[k]):
        d.polygon([tp(v[0], v[2]) for v in T[k][:3]], fill=col(ys[k]))
    for g in range(int(math.floor(x0 / 10)) * 10, int(x1) + 1, 10):
        d.line([tp(g, z0), tp(g, z1)], fill=(0, 0, 0) if g == 0 else (150, 150, 150))
        d.text(tp(g + 0.3, z1 - 0.3), str(g), fill=(0, 0, 0))
    for g in range(int(math.floor(z0 / 10)) * 10, int(z1) + 1, 10):
        d.line([tp(x0, g), tp(x1, g)], fill=(0, 0, 0) if g == 0 else (150, 150, 150))
        d.text(tp(x0 + 0.3, g), str(g), fill=(0, 0, 0))
    for ex0, ex1, ez0, ez1, lab in exits:
        d.rectangle([tp(ex0, ez1), tp(ex1, ez0)], outline=(0, 0, 0), width=2)
        d.text(tp(ex0, ez1), lab.split()[0], fill=(0, 0, 0))
    for x, y, z, lab in geo["chests"]:
        a, b = tp(x, z)
        d.rectangle([a - 4, b - 4, a + 4, b + 4], fill=(255, 215, 0), outline=(0, 0, 0))
    for x, y, z, cls, lab in actors:
        a, b = tp(x, z)
        d.ellipse([a - 4, b - 4, a + 4, b + 4], fill={"M": (200, 0, 0), "A": (0, 90, 230)}.get(cls, (0, 160, 0)), outline=(0, 0, 0))
    a, b = tp(player[0], player[2])
    d.ellipse([a - 6, b - 6, a + 6, b + 6], fill=(255, 255, 255), outline=(0, 0, 0), width=3)
    for k in range(11):                                         # the height legend
        yy = y0 + (y1 - y0) * k / 10
        d.rectangle([5, 5 + k * 14, 25, 17 + k * 14], fill=col(yy))
        d.text((30, 6 + k * 14), f"{yy:.1f}", fill=(0, 0, 0))
    im.save(path)
    return path


def side_png(geo, player, actors, exits, path, scale=9.0):
    """a side view for stacked rooms (shafts): x right, height up; every floor under the z lines within ±1.5 of the player's,
    with the same actor / chest markers, exit boxes (x0, x1, y0, y1, label) and a 5-unit grid. None: no floor at all"""
    from PIL import Image, ImageDraw
    T = [t for t in geo["tris"] if t[3][1] >= FLOOR_NY]
    if not T:
        return None
    xs = [v[0] for t in T for v in t[:3]]
    ys = [v[1] for t in T for v in t[:3]]
    x0, x1, y0, y1 = min(xs) - 2, max(xs) + 2, min(ys) - 4, max(ys) + 6
    W, H = int((x1 - x0) * scale) + 1, int((y1 - y0) * scale) + 1
    im = Image.new("RGB", (W, H), (255, 255, 255))
    d = ImageDraw.Draw(im)

    def tp(x, y):
        return ((x - x0) * scale, (y1 - y) * scale)
    for g in range(int(math.floor(x0 / 5)) * 5, int(x1) + 1, 5):
        d.line([tp(g, y0), tp(g, y1)], fill=(220, 220, 220))
        d.text(tp(g + 0.3, y1 - 0.3), str(g), fill=(0, 0, 0))
    for g in range(int(math.floor(y0 / 5)) * 5, int(y1) + 1, 5):
        d.line([tp(x0, g), tp(x1, g)], fill=(220, 220, 220))
        d.text(tp(x0 + 0.3, g + 1.5), str(g), fill=(0, 0, 0))
    zs = [player[2] + dz for dz in (-1.5, -0.75, 0.0, 0.75, 1.5)]
    x = x0
    while x <= x1:
        for z in zs:
            for h in floors_at(geo, x, z):
                a, b = tp(x, h)
                d.rectangle([a, b, a + 2, b + 2], fill=(30, 30, 30))
        x += 2.0 / scale
    for ex0, ex1, ey0, ey1, lab in exits:
        d.rectangle([tp(ex0, ey1), tp(ex1, ey0)], outline=(200, 0, 200), width=2)
        d.text(tp(ex0 + 0.3, ey1 - 0.3), lab, fill=(200, 0, 200))
    for cx, cy, cz, lab in geo["chests"]:
        a, b = tp(cx, cy)
        d.rectangle([a - 4, b - 4, a + 4, b + 4], fill=(255, 215, 0), outline=(0, 0, 0))
    for ax, ay, az, cls, lab in actors:
        a, b = tp(ax, ay - FEET)
        d.ellipse([a - 4, b - 8, a + 4, b], fill={"M": (200, 0, 0), "A": (0, 90, 230)}.get(cls, (0, 160, 0)))
    a, b = tp(player[0], player[1] - FEET)
    d.ellipse([a - 5, b - 10, a + 5, b], fill=(0, 120, 255), outline=(0, 0, 0), width=2)
    im.save(path)
    return path


def check_rooms(game=GAME):
    """every map record of the scene list (data\\map\\scenelist.sl: u32 0, count, 232-byte records, the directory +4, the
    name +0x54) through room_files: → [(index, dir, name, model, note)] — note '' when retail's pick is the record's own
    "<dir><last>.ymo" (what the walk map used to assume) and its __C set (what actors walk on) exists"""
    A = Archive(game)
    sl = A.get("MAP\\SCENELIST.SL")
    out = []
    for i in range(struct.unpack_from("<I", sl, 4)[0]):
        r = sl[8 + 232 * i:8 + 232 * (i + 1)]
        d = r[4:84].split(b"\0")[0].decode("latin1")
        nm = r[0x54:0x54 + 48].split(b"\0")[0].decode("cp932", "replace")
        if not d.startswith("s_"):
            out.append((i, d, nm, "", "no room (title / demo / empty record)"))
            continue
        rf = room_files(d, game)
        last = rf["dir"].rstrip("\\").split("\\")[-1]
        notes = []
        if not rf["sob"]:
            notes.append("its script loads no .sob")
        elif len(set(x.upper() for x in rf["sobs"])) > 1:
            notes.append("several .sob: " + " ".join(rf["sobs"]))
        if rf["model"] and rf["model"] != rf["dir"] + last + ".YMO":
            notes.append("model " + rf["model"])
        if rf["model"] and not (rf["ycos"][2] and yco_tris(A.get(rf["ycos"][2]))):
            notes.append("no __C triangles")
        out.append((i, d, nm, rf["model"], "; ".join(notes)))
    return out


if __name__ == "__main__":
    import sys
    if sys.argv[1:] == ["--check"]:
        rows = check_rooms()
        rooms = [x for x in rows if x[3]]
        odd = [x for x in rooms if x[4]]
        print(f"{len(rows)} map records: {len(rows) - len(rooms)} without a room (title / demos / record 0), {len(rooms)} rooms; "
              f"{len(rooms) - len(odd)} resolve (script → .sob record 0) to their own <dir><last>.ymo with a __C set; the rest:")
        for i, d, nm, model, note in odd:
            print(f"  {i:4d} {d:18s} {nm:28s} {note}")
    else:
        print("python3 tools/drive/walkmap.py --check   (every map record's room model, by retail's rule)")
