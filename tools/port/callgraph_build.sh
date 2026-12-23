#!/usr/bin/env bash
# callgraph_build.sh ED (ysf | dx9) — the port's and the host's objects as callgraph.py reads them: every call of the C still a call (nothing inlined, cloned or
# tail-called), a section a function and a variable. On the farm, started by `callgraph.py --build`; result build/callgraph/ED.tar.gz.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd); ED=$1; B=$ROOT/build/callgraph/$ED; S=$ROOT/src; H=$ROOT/tools/rhost
rm -rf "$B"; mkdir -p "$B/o" "$B/gen"
F=(-std=gnu11 -O1 -march=i686 -mfpmath=387 -frounding-math -DDIORAMA_RHOST -w -fno-inline -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf -fno-partial-inlining -fno-ipa-pure-const
   -fno-optimize-sibling-calls -fno-reorder-functions -ffunction-sections -fdata-sections -I"$S" -I"$H" -I"$B/gen")
CC=i686-w64-mingw32-gcc
if [ "$ED" = ysf ]; then
    F+=(-DDE_GAME_YSF); python3 "$H/ysf/portreg.py" gen "$B/gen"; cp "$B/gen/sources.txt" "$B/list"; HOST=ysf/hooks
else
    sed -n 's/^for f in \(nnk .*\); do$/\1/p' "$H/build.sh" | tr ' ' '\n' > "$B/list"; HOST=rh_hooks
fi
[ -s "$B/list" ]
xargs -a "$B/list" -P "${J:-3}" -I{} bash -c 'o=$1/o/port_$(echo "$2" | tr / _).o; shift 2; nice "$@" -c -o "$o" "'"$S"'/{}.c"' _ "$B" {} $CC "${F[@]}"
nice $CC "${F[@]}" -c -o "$B/o/host_hooks.o" "$H/$HOST.c"
tar -C "$B/o" -czf "$B.tar.gz" .
echo "$ED: $(ls "$B/o" | wc -l) objects"
