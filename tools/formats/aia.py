r"""aia — the sprite-animation archives (.AIA) parsed by docs/formats/aia.md and checked.

  python3 tools/formats/aia.py --check     every .AIA: header, entries, frames, palettes, every frame's RLE stream
"""
import collections
import struct
import sys

import gamefs


def stream_end(b, o, w, h):
    """one frame's RLE from b[o] for a w x h rectangle → (end offset, max palette index, rows that overshot)"""
    top, over = -1, 0
    for _y in range(h if w > 0 else 0):
        x = 0
        while x < w:
            v = b[o] << 8 | b[o + 1]
            o += 2
            if v & 0x8000:
                n = v & 0xFFF
                if n:
                    top = max(top, max(b[o:o + n]))
                o += n
            elif v & 0x4000:
                n = v & 0xFFF
                if n:
                    top = max(top, max(b[o + 1:o + 2 * n:2]))
                o += 2 * n
            else:
                n = v
            x += n
        over += x > w
    return o, top, over


def check(game=gamefs.GAME):
    A = gamefs.Archive(game)
    st = collections.Counter()
    val = collections.defaultdict(collections.Counter)
    names = A.names(".AIA")
    for nm in names:
        b = A.get(nm)
        u0, ver, flags, npal, nent, nframe, tw, th, scale, u1c = struct.unpack_from("<IHHIIIHHfI", b, 0)
        st["files"] += 1
        for k, v in (("u32 +0x00", u0), ("version", ver), ("flags", flags), ("scale", scale), ("u32 +0x1C", u1c),
                     ("texture", (tw, th)), ("npal", npal)):
            val[k][v] += 1
        ent = [struct.unpack_from("<i3I", b, 0x20 + 16 * i) for i in range(nent)]
        fo = 0x20 + 16 * nent
        po = fo + 32 * nframe
        so = po + 1024 * npal
        paired = flags & 1
        used, ids = set(), [e[0] for e in ent]
        st["entries"] += nent
        st["file has no id 0"] += 0 not in ids
        st["duplicate ids"] += len(ids) - len(set(ids))
        for i, first, ndir, nk in ent:
            val["directions"][ndir] += 1
            n = ndir * nk * (2 if paired else 1)
            st["entry runs past nframe"] += first + n > nframe
            used.update(range(first, first + n))
        st["frames in no entry"] += nframe - len(used & set(range(nframe)))
        iv = []
        for i in range(nframe):
            off, pal, u6, f8, uc, u10, f14, x0, y0, x1, y1 = struct.unpack_from("<IHHfIIf4H", b, fo + 32 * i)
            st["frames"] += 1
            for k, v in (("frame u16 +0x06", u6), ("frame u32 +0x0C", uc), ("frame u32 +0x10", u10)):
                val[k][v] += 1
            val["frame f32 +0x08"][round(f8, 3)] += 1
            val["frame f32 +0x14"][round(f14, 3)] += 1
            st["palette >= npal"] += pal >= npal
            st["rectangle outside the texture or inverted"] += not (x0 <= x1 <= tw and y0 <= y1 <= th)
            if x1 <= x0 or y1 <= y0:
                st["empty frames"] += 1
                st["empty frame pointing at the end"] += so + off == len(b)
                continue
            end, _top, over = stream_end(b, so + off, x1 - x0, y1 - y0)
            st["stream past the file"] += end > len(b)
            st["frames with a row overshooting"] += bool(over)
            iv.append((so + off, end))
        iv.sort()
        end = so
        for a, e in iv:
            st["stream bytes in no frame"] += max(0, a - end)
            end = max(end, e)
        st["trailing bytes"] += max(0, len(b) - end)
        st["files with trailing bytes"] += end < len(b)
        st["files read past their end"] += end > len(b)
    for k, v in st.items():
        print(f"  {k}: {v}")
    for k, v in val.items():
        print(f"  {k}: {len(v)} values, " + ", ".join(f"{a}×{n}" for a, n in v.most_common(6)))


if __name__ == "__main__":
    if sys.argv[1:] == ["--check"]:
        check()
    else:
        print(__doc__)
