#!/usr/bin/env python3
"""live.py — the product played live on the farm: wine, a real clock, real key presses, real (virtual) sound, pictures.

  tools/standalone/live.py setup                    once: xdotool, ImageMagick, pulseaudio, a wine that decodes movies; a wine prefix of its own
  tools/standalone/live.py start [--fresh] [--no-ini] [--saves DIR] [--ini K=V ..] [--hide F] [--arg A ..]   build/…/product started in a game folder of its own
  tools/standalone/live.py keys "wait:2000 z z:80 Up:1500 z*20/600"   key[:hold ms][*times/every ms]; a+b together; wait:ms
  tools/standalone/live.py shot [NAME]              the screen → $DIORAMA_EPHE/standalone/live-<ed>/NAME.png
  tools/standalone/live.py wm                       a window manager (openbox) on the display: focus back, minimise, maximise, a frame to drag
  tools/standalone/live.py sh CMD | sh - < FILE     a shell command there with the run's environment ($G the game folder, $U its unit, $EXE, xdotool, wine)
  tools/standalone/live.py --original start ..      the original exe live, same folder layout and settings, beside the product (all commands take --original)
  tools/standalone/live.py log [N]                  the log's last lines, the process, the saves
  tools/standalone/live.py stop                     the product, its display and its sound server ended (the folder stays: start again = the user's second start)
  tools/standalone/live.py clean                    + everything of it there removed (both games' folders, the prefix, the packages' links)

--ed ysf (default $DE_ED, else dx9). The folder <farm>/live/<ed>/game holds the user's exe, common.ini with UserProfileHere=1 (saves and settings in
user\\, no real profile), release\\ as links to the farm's copy (the game writes release\\im02.fot: a real folder), the product beside the exe. The
display (:92, 1280x960) and the null-sink sound server are this tool's own; nothing is audible. The run is one systemd unit under a memory cap.
Without `wm` no window manager runs there: after another window took the focus nothing gives it back (retail waits, paused); Print Screen waits for
the settings tool (retail's own endless wait without it): copied in from the user's files when they are here (CONFIG), `--no-config` leaves it out.
Not a parity check (that is `corpus --check --standalone`): it shows that a user's start, play, save, quit and second start work."""
import argparse
import os
import shlex
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools", "farm"))
import farm   # noqa: E402

PRODUCTS = {"dx9": ("build/rhost/diorama-standalone.exe", "ys6_win_dx9.exe", "ys6_win.ini"),
            "ysf": ("build/rhost-ysf/diorama-standalone-felghana.exe", "ysf_win_dx9.exe", "ysf_win.ini")}
CONFIG = {"dx9": [os.path.join(farm.GAMES["dx9"], f) for f in ("config_dx9.exe", "config.exe")], "ysf": [os.path.join(farm.EPHE, "exe", "ysf", "config_dx9.exe")]}
SH = r'''
set -u
R=@R@; ED=@ED@; W=@WHO@; DN=@DN@; EXE=@EXE@; L=$R/live/$ED$W; P=$R/live/pkgs; G=$L/game; U=de-live-$ED$W; X=de-live-x$W; PU=de-live-pulse$W
export WINEPREFIX=$R/live/prefix$W WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml=;d3dx9_43=n" HOME=$R/live/home$W DISPLAY=:$DN LIBGL_ALWAYS_SOFTWARE=1
export PULSE_SERVER=unix:$R/live/pulse$W.sock PATH=$P/wine/bin:$P/openbox/bin:$P/setxkbmap/bin:$R/xorg/bin:$P/xdotool/bin:$P/imagemagick/bin:$P/pulseaudio/bin:$PATH
ulimit -c 0
unit() { systemd-run --quiet --collect --unit="$1" -p MemoryMax="$2" -p MemorySwapMax=0 "${@:3}"; }
envs=(--setenv=WINEPREFIX="$WINEPREFIX" --setenv=WINEDEBUG=-all --setenv=WINEDLLOVERRIDES="$WINEDLLOVERRIDES" --setenv=HOME="$HOME" --setenv=DISPLAY=:$DN
      --setenv=LIBGL_ALWAYS_SOFTWARE=1 --setenv=PULSE_SERVER="$PULSE_SERVER" --setenv=PATH="$PATH")
display() {
    mkdir -p "$HOME"
    [ -e /tmp/.X11-unix/X$DN ] || { unit $X 1G "$R/xorg/bin/Xvfb" :$DN -screen 0 1280x960x24 -nolisten tcp; for _ in $(seq 50); do [ -e /tmp/.X11-unix/X$DN ] && break; sleep 0.1; done; }
    systemctl is-active --quiet $PU || { rm -f "$R/live/pulse$W.sock"; unit $PU 1G "${envs[@]}" "$P/pulseaudio/bin/pulseaudio" -n --daemonize=no --exit-idle-time=-1 --use-pid-file=no \
        --load="module-null-sink sink_name=nowhere" --load="module-native-protocol-unix auth-anonymous=1 socket=$R/live/pulse$W.sock"; for _ in $(seq 50); do [ -e "$R/live/pulse$W.sock" ] && break; sleep 0.1; done; }
}
'''


WM = 'systemctl is-active --quiet de-live-wm$W || { unit de-live-wm$W 1G "${envs[@]}" "$P/openbox/bin/openbox"; sleep 1; };'


def remote(a, body, **kw):
    sh = SH.replace("@R@", farm.R).replace("@ED@", a.ed).replace("@WHO@", "-orig" if a.original else "").replace("@DN@", "93" if a.original else "92")
    sh = sh.replace("@EXE@", PRODUCTS[a.ed][1] if a.original else os.path.basename(PRODUCTS[a.ed][0]))
    return farm.ssh("bash -c " + shlex.quote(sh + body), **kw)


def setup(a):
    # wine's full build: with gstreamer, so that the game's movies are decoded (the farm's own wine has none: 80040217, the movie skipped)
    pk = " ".join(f'nix build --out-link "$P/{n}" nixpkgs#{f} || exit 1;' for n, f in (("xdotool",) * 2, ("imagemagick",) * 2, ("pulseaudio",) * 2, ("openbox",) * 2, ("setxkbmap", "xorg.setxkbmap"), ("wine", "wineWow64Packages.unstableFull")))
    farm.rc(remote(a, f'mkdir -p "$P"; {pk} display; [ -e "$WINEPREFIX/system.reg" ] || {{ wineboot -i >/dev/null 2>&1; wineserver -w; }}; '
                      'for k in Software "Software\\\\Wow6432Node"; do wine reg add "HKLM\\\\$k\\\\Microsoft\\\\Windows NT\\\\CurrentVersion\\\\AeDebug" /v Debugger /t REG_SZ /d none /f >/dev/null 2>&1; done; '
                      'wineserver -w; ls "$WINEPREFIX"'), "setup")


def start(a):
    product, exe, ini = PRODUCTS[a.ed]
    name = os.path.basename(product)
    data = b"" if a.original else open(os.path.join(ROOT, product), "rb").read()
    farm.stage_ref_dlls()
    farm.rc(remote(a, f'''
if systemctl is-active --quiet $U; then echo "running already: stop first"; exit 1; fi
{'rm -rf "$G";' if a.fresh else ''} mkdir -p "$G/release" "$G/user/root"
[ -e "$G/{exe}" ] || cp --no-preserve=mode "$R/de-rhost/game/$ED/{exe}" "$G/{exe}"
for f in "$R/de-rhost/game/$ED/release"/*; do b=$(basename "$f"); [ -e "$G/release/$b" ] || {{ case "$b" in *.fot) cp --no-preserve=mode "$f" "$G/release/$b" ;; *) ln -s "$f" "$G/release/$b" ;; esac; }}; done
printf 'BaseDir=""\\r\\nUserProfileHere=1\\r\\n' > "$G/common.ini"
cp "$R/d3dx9_43.dll" "$G/d3dx9_43.dll"'''), "game folder")
    if not a.original:
        farm.rc(remote(a, f'cat > "$G/{name}"', input=data), "product")
    for tool in CONFIG[a.ed]:                       # the game's own settings tool (the user's copy; Print Screen hands the picture to it)
        if os.path.exists(tool) and not a.no_config:
            farm.rsync([tool, f"{farm.HOST}:{farm.R}/live/{a.ed}{'-orig' if a.original else ''}/game/"], "settings tool")
    if not a.no_ini:
        text = open(os.path.join(ROOT, "tools", "rhost", ini)).read()
        farm.rc(remote(a, f'f="$G/user/root/{ini}"; if [ -e "$f" ]; then cat > /dev/null; else cat > "$f"; fi', input=text.encode()), "ini")
    if a.saves:
        farm.rsync([a.saves.rstrip("/") + "/", f"{farm.HOST}:{farm.R}/live/{a.ed}{'-orig' if a.original else ''}/game/user/root/"], "saves")
    for kv in a.ini:
        k, _ = kv.split("=", 1)
        farm.rc(remote(a, f'sed -i {shlex.quote(f"s/^{k}=.*/{kv}/")} "$G/user/root/{ini}"; grep -a "^{k}=" "$G/user/root/{ini}"'), "ini key")
    for h in a.hide:
        farm.rc(remote(a, f'mv "$G/{h}" "$G/{h}.hidden"'), "hide")
    farm.rc(remote(a, f'display; {WM if a.wm else ""} cd "$G"; unit $U 4G -p TimeoutStopSec=3 "${{envs[@]}}" --working-directory="$G" "$P/wine/bin/wine" "$EXE" {shlex.join(a.arg)}; sleep 8; systemctl is-active $U'), "start")


def keys(a):
    def one(t):
        t, _, rep = t.partition("*")
        k, _, hold = t.partition(":")
        if k == "wait":
            return f"sleep {int(hold) / 1000}"
        ks = " ".join(shlex.quote(x) for x in k.split("+"))
        s = f"xdotool keydown {ks}; sleep {int(hold or 80) / 1000}; xdotool keyup {ks}"
        if not rep:
            return s + "; sleep 0.12"
        n, _, every = rep.partition("/")
        return f"for _ in $(seq {int(n)}); do {s}; sleep {int(every or 400) / 1000}; done"
    farm.rc(remote(a, "\n".join(one(t) for x in a.keys for t in x.split())), "keys")


def shot(a):
    d = os.path.join(farm.EPHE, "standalone", f"live-{a.ed}{'-orig' if a.original else ''}")
    os.makedirs(d, exist_ok=True)
    p = remote(a, "import -window root -crop 660x520+0+0 +repage png:-" if not a.full else "import -window root png:-", capture_output=True)
    farm.rc(p, "shot")
    f = os.path.join(d, a.name + ".png")
    open(f, "wb").write(p.stdout)
    print(f)


def log(a):
    remote(a, f'systemctl is-active $U; tail -n {a.n} "$G/diorama-standalone/rhost.log"; ls -lat "$G/user/root" | head -12')


def stop(a):
    remote(a, 'for u in $U de-live-wm$W $PU $X; do systemctl stop $u 2>/dev/null; done; sleep 1; systemctl list-units "de-live*" --no-legend')


def sh(a):
    sys.exit(remote(a, "\n" + (sys.stdin.read() if a.cmd == ["-"] else " ".join(a.cmd))).returncode)


def wm(a):
    farm.rc(remote(a, "display; " + WM + " systemctl is-active de-live-wm$W"), "wm")


def clean(a):
    for a.original in (False, True):
        stop(a)
    remote(a, 'rm -rf "$R/live"')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--ed", choices=PRODUCTS, default=os.environ.get("DE_ED") or "dx9")
    ap.add_argument("--original", action="store_true", help="the user's own exe instead of the product: a folder, prefix, display (:93) and units of its own")
    s = ap.add_subparsers(dest="c", required=True)
    s.add_parser("setup").set_defaults(f=setup)
    p = s.add_parser("start"); p.set_defaults(f=start)
    p.add_argument("--fresh", action="store_true", help="a new folder: no saves, no settings")
    p.add_argument("--no-ini", action="store_true", help="no settings file: what a user who never ran the config tool has (full screen)")
    p.add_argument("--wm", action="store_true", help="a window manager first (as `wm`, but the game's window is managed from the start)")
    p.add_argument("--no-config", action="store_true", help="without the game's settings tool in the folder")
    p.add_argument("--saves", help="a profile folder's files put in first (saves, settings: $DIORAMA_EPHE/profiles-ysf/leg-03)")
    p.add_argument("--ini", action="append", default=[], help="K=V: a key of the settings file changed")
    p.add_argument("--hide", action="append", default=[], help="a file of the game folder renamed F.hidden first")
    p.add_argument("--arg", action="append", default=[], help="an argument of the product (--arg=--shot-every --arg=600)")
    p = s.add_parser("keys"); p.add_argument("keys", nargs="+"); p.set_defaults(f=keys)
    p = s.add_parser("shot"); p.add_argument("name", nargs="?", default="shot"); p.add_argument("--full", action="store_true", help="the whole screen, not the 640x480 window"); p.set_defaults(f=shot)
    p = s.add_parser("log"); p.add_argument("n", nargs="?", type=int, default=12); p.set_defaults(f=log)
    p = s.add_parser("sh"); p.add_argument("cmd", nargs="+", help="- = from stdin"); p.set_defaults(f=sh)
    s.add_parser("wm").set_defaults(f=wm)
    s.add_parser("stop").set_defaults(f=stop)
    s.add_parser("clean").set_defaults(f=clean)
    a = ap.parse_args()
    a.f(a)


if __name__ == "__main__":
    main()
