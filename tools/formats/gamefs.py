r"""gamefs — read-only access to the game's archives for the format parsers (docs/formats/archive.md).

The merged index of release\data.ni + the data_1201 / data_a00 / data_us overlays (mount order FUN_004cff00, src/nnk.c;
later archives replace a name's entry), the `.Z` entries unpacked (src/unpack.c FUN_004c1f00: u32 CRC, u32 size, zlib).
Nothing is written to disk. Game data: $DIORAMA_GAME (default /mnt/ephemeral/ys6-decomp/game; with DE_ED=ysf,
Felghana's $DIORAMA_EPHE/game/ysf).
"""
import os
import struct
import zlib

ED = os.environ.get("DE_ED", "dx9")
GAME = os.environ.get("DIORAMA_GAME") or (
    os.path.join(os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine"), "game", "ysf") if ED == "ysf"
    else "/mnt/ephemeral/ys6-decomp/game")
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


def nhash(name):
    """the stored name's hash (FUN_004d2d30)"""
    h, sh = 0, 0
    for c in name:
        h = (h + (((c - 32) & 0xFF) << sh)) & 0xFFFFFFFF
        sh = 0 if sh + 5 >= 25 else sh + 5
    return h % 0xFFF1


def check(game=GAME):
    """every claim of docs/formats/archive.md about the files, over every record of every archive (streamed)"""
    import collections
    merged = {}
    for n in ARCHIVES:
        p = os.path.join(game, "release", n + ".ni")
        if not os.path.exists(p):
            continue
        d = open(p, "rb").read()
        magic, cnt, nsz, flags = struct.unpack_from("<4I", d, 0)
        rec = _decrypt(d[16:16 + 16 * cnt])
        pool = _decrypt(d[16 + 16 * cnt:16 + 16 * cnt + nsz])
        na = os.path.getsize(os.path.join(game, "release", n + ".na"))
        st = collections.Counter()
        spans, used, prev, names = [], 0, -1, set()
        fh = open(os.path.join(game, "release", n + ".na"), "rb")
        for i in range(cnt):
            h, sz, off, no = struct.unpack_from("<4I", rec, 16 * i)
            nm = pool[no:pool.index(b"\0", no)]
            used += len(nm) + 1
            names.add(nm)
            st["hash != hash(name)"] += h != nhash(nm)
            st["table not sorted"] += h < prev
            prev = h
            st["slot bits set"] += off >> 30 != 0
            t = nm.decode("cp932", "replace")               # (decoded: an SJIS trail byte may be a lower-case letter)
            st["lower case / '/' / DATA\\ prefix"] += any("a" <= c <= "z" for c in t) or "/" in t or t.startswith("DATA\\")
            st["past the end of .na"] += off + sz > na
            spans.append((off, off + sz))
            fh.seek(off)
            b = fh.read(sz)
            key = nm.decode("cp932", "replace")
            ext = os.path.splitext(key[:-2] if key.endswith(".Z") else key)[1]
            if key in merged:
                st["overrides an earlier archive"] += 1
            merged[key] = n
            if sz and not any(b):
                st["all zero"] += 1
                print(f"  {n}: all zeros: {key} ({sz} bytes)")
                continue
            if not key.endswith(".Z"):
                st["raw"] += 1
                st[f"raw {ext}"] += 1
                continue
            st[".Z"] += 1
            crc, usize = struct.unpack_from("<II", b, 0)
            z = zlib.decompressobj()
            u = z.decompress(b[8:]) + z.flush()
            st[".Z size != usize"] += len(u) != usize
            st[".Z CRC != header"] += zlib.crc32(u) != crc
            st[".Z stream unfinished"] += not z.eof
            st[".Z bytes after the stream"] += bool(z.unused_data)
            st[".Z stream header not 78 xx"] += b[8] != 0x78
            st["max usize"] = max(st["max usize"], usize)
        spans.sort()
        gap = over = end = 0
        for a, e in spans:
            gap += max(0, a - end)
            over += max(0, min(e, end) - a)
            end = max(end, e)
        gap += na - end
        print(f"{n}.ni: magic {magic:#010x}, {cnt} records, names {nsz} (used {used}), flags {flags}, file = 16+16n+names: "
              f"{len(d) == 16 + 16 * cnt + nsz}; duplicate names {cnt - len(names)}; .na {na}: bytes in no record {gap}, shared {over}")
        print("  " + ", ".join(f"{k} {v}" for k, v in sorted(st.items()) if v))
        nu = os.path.join(game, "release", n + ".nu")
        if os.path.exists(nu):
            u = open(nu, "rb").read()
            hs = sorted(struct.unpack_from("<I", u, i)[0] for i in range(0, len(u) - len(u) % 20, 20))
            years = sorted({struct.unpack_from("<H", u, i + 4)[0] for i in range(0, len(u) - 19, 20)})
            mine = sorted(struct.unpack_from("<I", rec, 16 * i)[0] for i in range(cnt))
            print(f"  {n}.nu: {len(u)} bytes = 20 x {len(u) / 20:g}; its hashes = the .ni's: {hs == mine}; years {years}")


if __name__ == "__main__":
    import sys
    if sys.argv[1:] == ["--check"]:
        check()
    else:
        print(__doc__)
