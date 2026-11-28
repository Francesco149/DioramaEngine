r"""walkmap — a top-down walk map of a Ys VI room from its collision files (`rd map R` / `rd map R floor`).

Source: the game's own archives under $DIORAMA_GAME/release (data.ni/.na + the data_1201 / data_a00 / data_us overlays,
docs/formats/archive.md; read-only, nothing extracted to disk). A room = the map record's directory (+4,
"s_20\\s_2007\\"); its model `S_2007.YMO` names its collision files in three 80-byte header slots (file offsets 124 / 204 /
284 = model +188 / +268 / +348, read by GoMesh's set-up 0x48f1c0 into the parts +0x438 / +0x424 / +0x410 through 0x4eb2c0
→ 0x4eb110: "YCO\0", version 1, n, 4 header dwords, then n 96-byte triangles: v0 v1 v2 (9 f32), the normal (3 f32), ...).
The first slot (`__S`) is the solid set the walk map is drawn from (floors + walls); `__W` / `__C` are not drawn (meaning
unconfirmed). The room's `.SOB` places further models (platforms, chests, ...): each one's own `__S` set is added at its
position / Y rotation / scale, and `box_*` models are marked as chests.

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


def sob_objects(b):
    """→ [dict(model, pos, rot, scale, label)] of a .SOB ("SOB\0", ver, record size, count; records: the model path
    +0, position +0x104, rotation (rx, ry, rz radians) +0x110, scale +0x11C, label +0x128)"""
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
                    "label": b[o + 0x128:o + 0x148].split(b"\0")[0].decode("latin1", "replace")})
    return out


def _xform(tris, pos, ry, sc):
    c, s = math.cos(ry), math.sin(ry)   # D3DXMatrixRotationY (left-handed): x' = x c + z s, z' = −x s + z c

    def p(v):
        x, y, z = v[0] * sc[0], v[1] * sc[1], v[2] * sc[2]
        return (x * c + z * s + pos[0], y + pos[1], -x * s + z * c + pos[2])

    def nrm(n):
        return (n[0] * c + n[2] * s, n[1], -n[0] * s + n[2] * c)
    return [(p(a), p(b), p(d), nrm(n)) for a, b, d, n in tris]


def room(mapdir, game=GAME):
    """the room's geometry: {'tris': [...], 'chests': [(x, y, z, label)], 'saves': [...], 'objects': n, 'files': [...]}"""
    A = Archive(game)
    d = "MAP\\" + mapdir.replace("/", "\\").strip("\\").upper() + "\\"
    base = d.rstrip("\\").split("\\")[-1]
    ymo = A.get(d + base + ".YMO")
    if ymo is None:
        raise SystemExit(f"walk map: no {d}{base}.YMO in the archives")
    s_name = ymo_ycos(ymo)[0] or base + "__s.yco"
    tris, files = yco_tris(A.get(d + s_name)), [d + s_name.upper()]
    chests, saves, nobj = [], [], 0
    for o in sob_objects(A.get(d + base + ".SOB"))[1:]:          # record 0 = the room's own model at the origin
        m = A.norm(o["model"])
        x, y, z = o["pos"]
        low = m.lower()
        if "\\box" in low:
            chests.append((x, y, z, o["label"]))
        if "save" in low:
            saves.append((x, y, z, o["label"]))
        om = A.get(m)
        if om is None:
            continue
        s = ymo_ycos(om)[0]
        if not s:
            continue
        od = m.rsplit("\\", 1)[0] + "\\"
        t = yco_tris(A.get(od + s))
        if t:
            tris += _xform(t, o["pos"], o["rot"][1], o["scale"])
            nobj += 1
    return {"tris": tris, "chests": chests, "saves": saves, "objects": nobj, "files": files, "dir": d}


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


def glyph(dy):
    if abs(dy) < 0.5:
        return "."
    k = int(round(abs(dy)))
    if dy > 0:
        return str(k) if k <= 9 else "^"
    return "abcdefghi"[k - 1] if k <= 9 else "v"


def grid(geo, player, actors=(), exits=(), step=1.0, radius=None, width=120, center=None):
    """→ (lines, legend) — the ASCII walk map. player = (x, y, z); actors = [(x, y, z, cls, label)] with cls in 'MN?';
    exits = [(x0, x1, z0, z1, label)]"""
    T = geo["tris"]
    if not T:
        return ["(no collision triangles)"], []
    px, py, pz = player
    ref = feet(geo, px, py, pz)
    cx, cz = center or (px, pz)
    if radius:
        x0, x1, z0, z1 = cx - radius, cx + radius, cz - radius, cz + radius
    else:
        xs = [v[0] for t in T for v in t[:3]]
        zs = [v[2] for t in T for v in t[:3]]
        x0, x1, z0, z1 = min(xs) - 1, max(xs) + 1, min(zs) - 1, max(zs) + 1
    if (x1 - x0) / step > width:
        step = math.ceil((x1 - x0) / width * 4) / 4
    W, H = int(math.ceil((x1 - x0) / step)), int(math.ceil((z1 - z0) / step))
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
        i = int((g - x0) / step)
        if 0 <= i < W:
            tick[i] = "|"
            for k, ch in enumerate(str(g)):
                if i + k < W:
                    lab[i + k] = ch
    out = [f"     x {x0:.0f} … {x1:.0f}, z {z0:.0f} … {z1:.0f}, one cell = {step:g} units (up = +z = U, right = +x = R)",
           "       " + "".join(lab), "       " + "".join(tick)]
    for j in range(H):
        z = z1 - (j + 0.5) * step
        out.append((f"{z:6.0f} " if step >= 1 else f"{z:6.1f} ") + "".join(rows[j]).rstrip())
    out.append("       " + "".join(tick))
    return out, legend


GLYPHS = ("@ Adol   . floor at Adol's height (±0.5)   1-9 ^ that many units higher (^ ≥ 10)   a-i v lower (a = 1 … i = 9, "
          "v ≥ 10)   # wall   ' ' no floor (pit / outside)   = exit box   $ chest   S save   M enemy   N NPC   ? other actor")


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
        d.ellipse([a - 4, b - 4, a + 4, b + 4], fill=(200, 0, 0) if cls == "M" else (0, 160, 0), outline=(0, 0, 0))
    a, b = tp(player[0], player[2])
    d.ellipse([a - 6, b - 6, a + 6, b + 6], fill=(255, 255, 255), outline=(0, 0, 0), width=3)
    for k in range(11):                                         # the height legend
        yy = y0 + (y1 - y0) * k / 10
        d.rectangle([5, 5 + k * 14, 25, 17 + k * 14], fill=col(yy))
        d.text((30, 6 + k * 14), f"{yy:.1f}", fill=(0, 0, 0))
    im.save(path)
    return path
