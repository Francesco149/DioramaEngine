#!/usr/bin/env python3
"""art.py — draws the page's own small pictures: site/wave.png (the ground's tile), site/name.png (the name, 1 bit). Standard library only."""
import os
import struct
import zlib

SITE = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "site")
FONT = {
    "D": "###### .##..## .##..## .##..## .##..## .##..## .##..## .##..## #####.",
    "I": "#### .##. .##. .##. .##. .##. .##. .##. ####",
    "O": ".####. ##..## ##..## ##..## ##..## ##..## ##..## ##..## .####.",
    "R": "#####. .##.## .##.## .##.## .####. .##.## .##.## .##.## ###.##",
    "A": "..##.. ..##.. .####. .#..#. ##..## ###### ##..## ##..## ##..##",
    "M": "##...## ###.### ####### ####### ##.#.## ##.#.## ##...## ##...## ##...##",
    "E": "###### .##..# .##... .##.#. .####. .##.#. .##... .##..# ######",
    "N": "##..## ##..## ###.## ###.## ###### ##.### ##.### ##..## ##..##",
    "G": ".####. ##..## ##.... ##.... ##.### ##..## ##..## ##..## .#####",
}


def png(path, rows, palette, trans=None):
    """rows of palette indexes, 1 bit a pixel"""
    w = len(rows[0])
    raw = b"".join(b"\0" + bytes(sum(b << (7 - i) for i, b in enumerate((r[x:x + 8] + [0] * 8)[:8])) for x in range(0, w, 8)) for r in rows)
    chunk = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    out = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, len(rows), 1, 3, 0, 0, 0)) + chunk(b"PLTE", bytes.fromhex("".join(palette)))
    out += (chunk(b"tRNS", bytes(trans)) if trans else b"") + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    open(path, "wb").write(out)
    print(path, len(out))


def main():
    # three crests of dots, 32 x 16, each row of waves shifted by half a tile
    crest = [3, 2, 1, 1, 0, 0, 0, 1, 1, 2, 3, 4, 5, 5, 5, 4]
    t = [[0] * 32 for _ in range(16)]
    for x in range(32):
        for k, shift in ((1, 0), (9, 8)):
            y = k + crest[(x + shift) % 16]
            if (x + y) % 2 == 0:
                t[y % 16][x] = 1
            if (x + y) % 4 == 1:
                t[(y + 1) % 16][x] = 1
    png(os.path.join(SITE, "wave.png"), t, ("0a1630", "14264a"))
    rows = [[] for _ in range(9)]
    for word in ("DIORAMA", "ENGINE"):
        for ch in word:
            g = FONT[ch].split()
            g = [r.ljust(max(map(len, g)), ".") for r in g]
            assert len(g) == 9, ch
            for y in range(9):
                rows[y] += [int(c == "#") for c in g[y]] + [0]
        for r in rows:
            r += [0] * 4
    big = [[b for b in r for _ in range(3)] for r in rows for _ in range(3)]
    png(os.path.join(SITE, "name.png"), big, ("0a1630", "f3e6a8"), (0, 255))
    print(len(big[0]), "x", len(big))


if __name__ == "__main__":
    main()
