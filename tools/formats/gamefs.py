r"""gamefs — read-only access to the game's archives for the format parsers (docs/formats/archive.md).

The merged index of release\data.ni + the data_1201 / data_a00 / data_us overlays (mount order FUN_004cff00, src/nnk.c;
later archives replace a name's entry), the `.Z` entries unpacked (src/unpack.c FUN_004c1f00: u32 CRC, u32 size, zlib).
Nothing is written to disk. Game data: $DIORAMA_GAME (default /mnt/ephemeral/ys6-decomp/game).
"""
import os
import struct
import zlib

GAME = os.environ.get("DIORAMA_GAME", "/mnt/ephemeral/ys6-decomp/game")
ARCHIVES = ("data", "data_1201", "data_a00", "data_us")
SEED = 0x7C53F961


def _decrypt(b):
    out, s = bytearray(b), SEED
    for i in range(len(out)):
        s = (s * 15625) & 0xFFFFFFFF
        out[i] = (out[i] - (s >> 16)) & 0xFF
    return bytes(out)


class Archive:
    """name (as stored: upper case, '\\', no DATA\\ prefix) → (archive, size, offset)"""

    def __init__(self, game=GAME):
        self.game = game
        self.ent = {}
        for n in ARCHIVES:
            p = os.path.join(game, "release", n + ".ni")
            if not os.path.exists(p):
                if n == "data":
                    raise SystemExit(f"no {p} (DIORAMA_GAME; on maximus `offload fetch {game}`)")
                continue
            d = open(p, "rb").read()
            cnt, nsz = struct.unpack_from("<II", d, 4)
            rec = _decrypt(d[16:16 + 16 * cnt])
            names = _decrypt(d[16 + 16 * cnt:16 + 16 * cnt + nsz])
            for i in range(cnt):
                _h, sz, off, no = struct.unpack_from("<4I", rec, 16 * i)
                nm = names[no:names.index(b"\0", no)].decode("cp932", "replace")
                self.ent[nm] = (n, sz, off & 0x3FFFFFFF)
        self._fh = {}
        self.broken = set()

    @staticmethod
    def norm(name):
        n = name.replace("/", "\\").upper()
        return n[5:] if n.startswith("DATA\\") else n

    def names(self, ext=None):
        """every logical name (a '.Z' suffix dropped), optionally of one extension ('.YCO')"""
        out = set()
        for k in self.ent:
            n = k[:-2] if k.endswith(".Z") else k
            if ext is None or n.endswith(ext.upper()):
                out.add(n)
        return sorted(out)

    def raw(self, key):
        arc, sz, off = self.ent[key]
        f = self._fh.get(arc)
        if f is None:
            f = self._fh[arc] = open(os.path.join(self.game, "release", arc + ".na"), "rb")
        f.seek(off)
        return f.read(sz)

    def get(self, name):
        """the file's bytes (its `.Z` entry unpacked first, as the engine asks for "%s.z" first), or None"""
        n = self.norm(name)
        if n.endswith(".Z"):
            n = n[:-2]
        if n + ".Z" in self.ent:
            b = self.raw(n + ".Z")
            try:
                return zlib.decompress(b[8:])
            except zlib.error:
                self.broken.add(n)                          # (one shipped entry is all zeros: archive.md quirks)
                return None
        if n in self.ent:
            return self.raw(n)
        return None


def cstr(b, enc="cp932"):
    return b.split(b"\0")[0].decode(enc, "replace")
