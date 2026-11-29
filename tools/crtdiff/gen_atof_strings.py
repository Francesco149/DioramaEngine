#!/usr/bin/env python3
"""gen_atof_strings.py N OUT — the inputs of atof_diff.exe: N strings (one per line, raw bytes, no NUL / newline inside)
spread over atof's parsing paths: whitespace (" \\t\\n\\r\\v\\f"), signs, leading zeros, integer / fraction / both, the
point first, D / d / E / e exponents (signed, leading zeros, huge: past the 5200 cap), invalid exponents ("1e", "1e+x"),
junk after, junk only, non-ASCII bytes; long digit strings (the 25-digit cap and its 24th-digit bump); printed doubles
(%.15g .. %.25e: every exponent, denormals); the exact decimal midpoints between adjacent doubles (normal and denormal,
± a digit: VC9 rounds a tie down) and the over- / underflow edges. Deterministic (seeded)."""
import random
import struct
import sys
from fractions import Fraction


def dbl(b):
    return struct.unpack("<d", struct.pack("<Q", b))[0]


def exact_dec(fr, digits=40):
    """a Fraction's decimal expansion: '0.000…' / 'NNN.MMM', up to `digits` significant digits (truncated)"""
    n, d = fr.numerator, fr.denominator
    ip, rem = divmod(n, d)
    out = str(ip)
    frac = []
    sig = len(out.lstrip("0"))
    while rem and sig < digits:
        rem *= 10
        q, rem = divmod(rem, d)
        frac.append(str(q))
        if q or sig:
            sig += 1
    return out + ("." + "".join(frac) if frac else "")


def sci(fr, digits):
    """a positive Fraction as d.ddd…e±X with `digits` significant digits, truncated"""
    if fr == 0:
        return "0"
    e = 0
    while fr >= 10:
        fr /= 10
        e += 1
    while fr < 1:
        fr *= 10
        e -= 1
    s = exact_dec(fr, digits)
    return f"{s}e{e}"


def main():
    n, out = int(sys.argv[1]), sys.argv[2]
    rnd = random.Random(20261129)
    ws = [" ", "\t", "\r", "\v", "\f", "  ", " \t "]
    lines = set()

    def add(s):
        if "\n" not in s and "\0" not in s:
            lines.add(s)

    fixed = ["", " ", "+", "-", ".", "-.", "+.", ".e1", "e5", "E", "1e", "1e+", "1e-", "1e+x", "1.e3", "1.", ".5", "-.5e-3",
             "0", "-0", "+0", "00000", "-0.0e0", "0x10", "0x1p3", "inf", "-inf", "nan", "INF", "1d5", "1D-5", "2e5200",
             "2e5201", "1e99999", "1e-99999", "0e99999", "-0e-99999", "1e308", "1.7976931348623157e308",
             "1.7976931348623158e308", "1.7976931348623159e308", "1e309", "2.2250738585072011e-308",
             "2.2250738585072014e-308", "4.9406564584124654e-324", "2.4703282292062327e-324", "2.4703282292062328e-324",
             "5e-324", "3e-324", "2e-324", "1e-324", "1e-400", "1.00000000", "  -1.5e+1junk", "+.000123E-2", "1,5", "1.5.5",
             "--1", "+-1", "1+1", "1e1e1", "  \t\v\f\r 42", "\x81\x40 3", "\xa0 1", "1\xa0", "9" * 30, "0." + "0" * 30 + "1",
             "1" + "0" * 40, "123456789012345678901234567890e-10", "999999999999999999999995", "9999999999999999999999995",
             "99999999999999999999999949999", "0.1", "0.2", "0.3", "3.14159265358979323846264338327950288"]
    for s in fixed:
        add(s)
    # midpoints between adjacent doubles (exact ties) and their neighbours, normal + denormal + the extremes
    picks = [rnd.getrandbits(63) for _ in range(n // 40)] + list(range(1, 2000)) + \
            [0x7fefffffffffffff - k for k in range(200)] + [0x0010000000000000 + k - 100 for k in range(200)]
    for b in picks:
        b = min(b & 0x7fffffffffffffff, 0x7feffffffffffffe)
        lo, hi = Fraction(dbl(b)), Fraction(dbl(b + 1))
        mid = (lo + hi) / 2
        if mid == 0:
            continue
        for dg in (17, 20, 25, 30, 45):
            s = sci(mid, dg)
            add(s)
            if rnd.random() < 0.3:
                add("-" + s)
        exact = exact_dec(mid, 800)
        if len(exact) < 900 and rnd.random() < 0.2:
            add(exact[:1000])
    # printed doubles
    for _ in range(n // 4):
        b = rnd.getrandbits(64)
        if (b >> 52 & 0x7ff) == 0x7ff:
            continue
        x = dbl(b)
        fmt = rnd.choice(["%.15g", "%.16g", "%.17g", "%.20e", "%.25e", "%.6f", "%.3e", "%.1e", "%.40g"])
        add(fmt % x)
    # random structured
    digits = "0123456789"
    while len(lines) < n:
        p = []
        if rnd.random() < 0.3:
            p.append(rnd.choice(ws))
        if rnd.random() < 0.4:
            p.append(rnd.choice("+-"))
        k = rnd.random()
        if k < 0.15:
            p.append("0" * rnd.randint(1, 30))
        il = rnd.choice([0, 0, 1, 2, 3, 5, 8, 12, 17, 20, 24, 25, 26, 30, 40, 60])
        p.append("".join(rnd.choice(digits) for _ in range(il)))
        if rnd.random() < 0.6:
            p.append(".")
            if rnd.random() < 0.3:
                p.append("0" * rnd.randint(1, 40))
            fl = rnd.choice([0, 1, 2, 3, 5, 8, 12, 17, 20, 24, 25, 26, 30, 40, 60])
            p.append("".join(rnd.choice(digits) for _ in range(fl)))
        if rnd.random() < 0.5:
            p.append(rnd.choice("eEdD"))
            if rnd.random() < 0.6:
                p.append(rnd.choice("+-"))
            if rnd.random() < 0.2:
                p.append("0" * rnd.randint(1, 10))
            el = rnd.choice([0, 1, 1, 2, 2, 3, 3, 4, 5, 8])
            p.append("".join(rnd.choice(digits) for _ in range(el)))
        if rnd.random() < 0.25:
            p.append(rnd.choice(["x", "junk", " 5", "e", "+", "-3", ".", ",", "\x81\x40", "\xff", "D", "1"]))
        add("".join(p))
    with open(out, "wb") as f:
        for s in sorted(lines):
            f.write(s.encode("latin-1") + b"\n")
    print(f"{len(lines)} strings → {out}")


if __name__ == "__main__":
    main()
