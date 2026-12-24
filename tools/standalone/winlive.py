#!/usr/bin/env python3
"""winlive.py — the product, or the original exe beside it, live on the Windows box's desktop (real D3D9, DirectSound, codecs, clock).

  DE_ED=ysf tools/standalone/winlive.py run [--original] [--fresh] [--no-ini] [--ini K=V ..] [--saves DIR] [--max S] "SCRIPT"
  DE_ED=ysf tools/standalone/winlive.py clean                      its folders on the box removed (both games)

SCRIPT, one token after the other: KEY[+KEY][:hold ms][*times/every ms] · wait:MS · front · pic:NAME (the window) · scr:NAME (the screen inside it) · state · min · restore · snap (Print Screen) · close
  "wait:4000 pic:logo z*6/1500 pic:title down z state"        keys: z x c v up down left right space esc enter alt lshift f1.. n2 n4 n6 n8 1 2 3 tab
The run's own mixer entry is muted before it makes a sound (win/live.ps1), keys go out only while its window is in front, pictures show only its window.
A person sits at that desktop: only with the owner's word. Full screen: only at the desktop's own size (--ini BackBufferWidth=1920 --ini BackBufferHeight=1080), else the desktop changes its mode.
Results: $DIORAMA_EPHE/rhost-runs/<stamp>-winlive-<ed>[-orig]/ (pictures, sheet.png, rhost.log, out.txt).
Under wine, unattended: live.py. Not a parity check (that is `corpus --check --standalone`)."""
import argparse
import datetime
import glob
import hashlib
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools", "rhost"))
import rhost   # noqa: E402

PRODUCT = {"dx9": "build/rhost/diorama-standalone.exe", "ysf": "build/rhost-ysf/diorama-standalone-felghana.exe"}
W = rhost.WROOT + "\\live"


def q(s):
    return "'" + s.replace("'", "''") + "'"


def run(a):
    ed = rhost.ED
    rhost.win_disk_guard()
    name = datetime.datetime.now().strftime("%Y%m%d-%H%M%S") + f"-winlive-{ed}" + ("-orig" if a.original else "")
    d = os.path.join(rhost.LOCAL_RUNS, name)
    os.makedirs(d)
    out = f"{W}\\out-{name}"
    rhost.ssh_win(f"New-Item -ItemType Directory -Force {W},{out} | Out-Null; exit 0")
    args = f"-Ed {ed} -Out {q(out)} -MaxS {a.max} -Script {q(' '.join(a.script))}"
    if not a.original:
        prod = os.path.join(ROOT, PRODUCT[ed])
        sha = hashlib.sha256(open(prod, "rb").read()).hexdigest()[:12]
        rhost.scp(prod, f"{rhost.WIN}:C:/de-rhost/live/{sha}.exe")
        args += f" -Product {q(W + chr(92) + sha + '.exe')}"
    rhost.scp(os.path.join(ROOT, "tools", "standalone", "win", "live.ps1"), f"{rhost.WIN}:C:/de-rhost/live/live.ps1")
    rhost.scp(rhost.INI_TEMPLATE, f"{rhost.WIN}:C:/de-rhost/live/{os.path.basename(rhost.INI_TEMPLATE)}")
    if a.saves:
        rhost.scp(a.saves.rstrip("/"), f"{rhost.WIN}:C:/de-rhost/live/out-{name}/saves", recursive=True)
        args += f" -Saves {q(out + chr(92) + 'saves')}"
    if a.ini:
        args += f" -Ini {q(';'.join(a.ini))}"
    if a.arg:
        args += f" -ExeArgs {q(' '.join(a.arg))}"
    args += " -Original" * a.original + " -Fresh" * a.fresh + " -NoIni" * a.no_ini
    go = os.path.join(d, "go.ps1")
    open(go, "w").write(f"& powershell -NoProfile -ExecutionPolicy Bypass -File {W}\\live.ps1 {args}\r\n")
    rhost.scp(go, f"{rhost.WIN}:C:/de-rhost/live/{name}.ps1")
    txt = rhost.win_job(name, f"{W}\\{name}.ps1", timeout=a.max + 180)
    open(os.path.join(d, "out.txt"), "w").write(txt or "")
    print(txt)
    rhost.scp(f"{rhost.WIN}:C:/de-rhost/live/out-{name}/*", d, recursive=True, check=False)
    rhost.ssh_win(f"Remove-Item -Recurse -Force {out},{W}\\{name}.ps1; exit 0")
    pics = sorted(glob.glob(os.path.join(d, "[0-9][0-9]-*.png")))
    if pics:
        subprocess.run(["magick", "montage", "-label", "%t", *pics, "-geometry", "480x360+4+4", "-tile", "4x", os.path.join(d, "sheet.png")], check=False)
    print(d)


def clean(a):
    print(rhost.ssh_win(f"if (Test-Path {W}) {{ Remove-Item -Recurse -Force {W} }}; Test-Path {W}"))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    s = ap.add_subparsers(required=True)
    p = s.add_parser("run"); p.set_defaults(f=run)
    p.add_argument("script", nargs="+"); p.add_argument("--original", action="store_true"); p.add_argument("--fresh", action="store_true", help="no saves, no settings of an earlier run")
    p.add_argument("--no-ini", action="store_true", help="no settings file: a player's first start (full screen, 640x480: changes the DESKTOP'S MODE, not while a person works there)")
    p.add_argument("--arg", action="append", default=[], help="an argument of the exe (--arg=--shot-every --arg=60: back-buffer pictures)")
    p.add_argument("--ini", action="append", default=[], metavar="K=V"); p.add_argument("--saves", help="a profile folder's files put in first"); p.add_argument("--max", type=int, default=200)
    s.add_parser("clean").set_defaults(f=clean)
    a = ap.parse_args()
    a.f(a)


if __name__ == "__main__":
    main()
