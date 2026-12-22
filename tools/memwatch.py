#!/usr/bin/env python3
"""memwatch.py — a memory guard for ONE agent session: any process below ROOT_PID that grows past --max MB is killed (that process only),
before the box runs out: a global OOM takes the whole VS Code scope with it, every session in it included (2026-12-22, an uncapped python3
at 18 GB). Detached; ends with ROOT_PID. Names in KEEP (the agent itself, its helpers) are only reported.
  setsid -f python3 tools/memwatch.py ROOT_PID [--max 3000]     log: $DIORAMA_EPHE/memwatch.log
"""
import argparse
import os
import signal
import time

KEEP = ("claude", "node", "electron", "code-oss", "ssh", "zsh", "bash", "fish")
PAGE = os.sysconf("SC_PAGE_SIZE")


def table():
    t = {}
    for p in os.listdir("/proc"):
        if p.isdigit():
            try:
                s = open(f"/proc/{p}/stat").read()
                n = s[s.index("(") + 1:s.rindex(")")]
                f = s[s.rindex(")") + 2:].split()
                t[int(p)] = (int(f[1]), n, int(f[21]) * PAGE >> 20)      # ppid, name, RSS in MB
            except (OSError, ValueError, IndexError):
                pass
    return t


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("root", type=int)
    ap.add_argument("--max", type=int, default=3000)
    a = ap.parse_args()
    log = open(os.path.join(os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine"), "memwatch.log"), "a", buffering=1)
    say = lambda m: log.write(time.strftime("%F %T ") + m + "\n")
    say(f"watching {a.root}, limit {a.max} MB")
    told = set()
    while os.path.exists(f"/proc/{a.root}"):
        t = table()
        for p, (pp, name, rss) in t.items():
            if rss <= a.max:
                continue
            q = pp
            while q in t and q not in (a.root, 1):
                q = t[q][0]
            if q != a.root or p in told:
                continue
            try:
                cmd = open(f"/proc/{p}/cmdline", "rb").read().replace(b"\0", b" ").decode(errors="replace")[:400]
            except OSError:
                continue
            if name in KEEP:
                say(f"large, left alone: {p} {name} {rss} MB: {cmd}"); told.add(p)
            else:
                os.kill(p, signal.SIGKILL)
                say(f"KILLED {p} {name} {rss} MB: {cmd}")
        time.sleep(0.5)
    say(f"{a.root} is gone")


if __name__ == "__main__":
    main()
