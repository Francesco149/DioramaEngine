#!/usr/bin/env bash
# remote.sh — the farm host's side of tools/farm/farm.py (staged to $ROOT/remote.sh by `farm.py setup`).
#   remote.sh env CMD..            CMD with the wine environment
#   remote.sh display              the shared Xvfb (:91), started when absent: the Windows box's desktop, 1920×1080 — a
#                                  smaller screen clamps a 1280×1024 window (wine's max track size: its client read 1007)
#   remote.sh run RUNDIR           one rhost run (RUNDIR/cmd.txt = the argument words, one per line, hex) in a global slot
#   remote.sh batch BATCH J LIMIT  every run dir of runs/BATCH, J at once, each under LIMIT seconds; '=== name rc secs' lines
#   remote.sh hold UNIT CMD..      CMD, ended with everything in the systemd scope UNIT (this call's own) once the caller is gone
# batch, hold: stdin is the caller's hold on the work (farm.py keeps its end open): it closes when farm.py or its ssh dies, however
# they die, and the work here ends with it.
ROOT=${DE_FARM_ROOT:-/data/diorama}
held() {   # PID END..: wait for PID; when the caller's end of fd 3 closes first, END
    local work=$1 rc; shift
    ( while IFS= read -r -u 3 _; do :; done; trap '' TERM; "$@" ) < /dev/null > /dev/null 2>&1 &
    local watch=$!
    wait "$work"; rc=$?
    kill "$watch" 2>/dev/null; wait "$watch" 2>/dev/null   # (once it has begun to END, that kill does nothing: END ends PID first, and is finished here)
    return $rc
}
if [ "$1" = hold ]; then   # (before the exports: CMD keeps the caller's own environment)
    exec 3<&0 < /dev/null
    "${@:3}" 3<&- &
    held $! systemctl kill --signal=KILL "$2.scope"; exit
fi
# d3dx9_43=n: Microsoft's, staged beside the exe by farm.py (wine's own computes other low bits)
export WINEPREFIX=$ROOT/prefix-1080 WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml=;d3dx9_43=n" HOME=$ROOT/home DISPLAY=:91 DE_FARM_ROOT=$ROOT
export PATH=$ROOT/wine/bin:$ROOT/xorg/bin:$PATH LIBGL_ALWAYS_SOFTWARE=1
SLOTS=${DE_FARM_SLOTS:-10}
ulimit -c 0   # no core dumps: a crashed run says what it has to in rhost.log (16 of them took 0.7 GB of the system disk)
display() {
    [ -e /tmp/.X11-unix/X91 ] && return 0
    ( flock 9; [ -e /tmp/.X11-unix/X91 ] || { systemd-run --quiet --unit=de-xvfb-1080 --collect "$ROOT/xorg/bin/Xvfb" :91 -screen 0 1920x1080x24 -nolisten tcp
      for _ in $(seq 50); do [ -e /tmp/.X11-unix/X91 ] && break; sleep 0.1; done; } ) 9> "$ROOT/.display.lock"
}
prefix() {
    [ -e "$WINEPREFIX/system.reg" ] && return 0
    ( flock 9; [ -e "$WINEPREFIX/system.reg" ] || { wineboot -i >/dev/null 2>&1; wineserver -w; ln -sfn "$ROOT/de-rhost" "$WINEPREFIX/drive_c/de-rhost"; } ) 9> "$ROOT/.prefix.lock"
}
nodebugger() {   # a crash ends the process: wine's default starts `winedbg --auto`, which outlives the run and holds what it inherited
    [ -e "$WINEPREFIX/.no-debugger" ] && return 0
    ( flock 9; [ -e "$WINEPREFIX/.no-debugger" ] || {
        for k in Software Software\\Wow6432Node; do wine reg add "HKLM\\$k\\Microsoft\\Windows NT\\CurrentVersion\\AeDebug" /v Debugger /t REG_SZ /d none /f >/dev/null 2>&1 || exit; done
        touch "$WINEPREFIX/.no-debugger"; } ) 9> "$ROOT/.prefix.lock"
}
run1() {   # RUNDIR LIMIT
    local r=$1 lim=$2 i=0 fd t0 rc args=()
    while :; do   # a global slot: every agent's runs on this host share SLOTS
        exec {fd}> "$ROOT/slots/$i"
        if flock -n $fd; then break; fi
        exec {fd}>&-; i=$((i + 1)); if [ $i -ge "$SLOTS" ]; then i=0; sleep 0.5; fi
    done
    while IFS= read -r h; do args+=("$(printf '%b' "$(sed 's/../\\x&/g' <<< "$h")")"); done < "$r/cmd.txt"
    t0=$(date +%s)
    ( exec {fd}>&-; cd "$r" && exec timeout -k 10 "$lim" wine "${args[@]}" > stdout.txt 2> stderr.txt ); rc=$?
    exec {fd}>&-
    for d in appdata screenshot outbox; do [ -d "$r/$d" ] && cp -a "$r/$d" "$r/${d}_end"; done   # the end state, never over the input
    echo "=== $(basename "$r") rc=$rc $(( $(date +%s) - t0 ))s"
    grep -aE 'FATAL|DIVERGE|diverged=[1-9]|^STATE-MISMATCH|^STANDALONE-HIT|STALL|SNAP-TEST' "$r/rhost.log" 2>/dev/null | head -${DE_FARM_LINES:-8}
    grep -aE '^RESULT' "$r/rhost.log" 2>/dev/null | tail -1
}
batch_pids() {   # the processes of batch $1 (its run directories in their command lines: run1's shells, timeout, wine's); the patterns
    # come by a pipe, or grep would find itself
    grep -alF -f <(printf '%s\n' "\\runs\\$1\\" "/runs/$1/") /proc/[0-9]*/cmdline 2>/dev/null | tr -dc '0-9\n'
}
end_batch() {   # BATCH XARGS_PID: by name, never the whole scope: a wineserver this batch started serves the other batches too
    local i p
    kill -KILL "$2" 2>/dev/null                    # first: it starts no further run
    for i in $(seq 40); do
        p=$(batch_pids "$1"); [ -n "$p" ] || break
        kill -KILL $p 2>/dev/null; sleep 0.25
    done
}
case "$1" in
env) shift; display; prefix; nodebugger; exec "$@" ;;
display) display ;;
run) display; prefix; nodebugger; run1 "$2" "${3:-3600}" ;;
batch)
    exec 3<&0 < /dev/null
    display; prefix; nodebugger; mkdir -p "$ROOT/slots"
    export -f run1; export ROOT SLOTS
    xargs -0 -P "$3" -I{} bash -c 'run1 "$1" "$2"' _ {} "${4:-3600}" < <(for d in "$ROOT/de-rhost/runs/$2"/*/; do printf '%s\0' "${d%/}"; done) 3<&- &
    held $! end_batch "$2" $! ;;
esac
