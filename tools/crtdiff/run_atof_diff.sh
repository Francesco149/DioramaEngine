#!/usr/bin/env bash
# run_atof_diff.sh [N_STRINGS] [N_LD12] — atof_diff.exe (the port's atof core vs retail's, docs/findings/msvc-crt.md
# "atof"): built and run on the farm (tools/farm/farm.py; wine), scratch build/crtdiff/ of its checkout there.
# 2026-11-29 (Windows box): 2M strings, 4M _LDBL12, 1M digit strings → 0 differences; mutations (ties rounded up, the 25th
# digit tested, the denormal shift after the carry) are caught. 2026-12-23 (farm): the same counts, 0 differences.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
N="${1:-2000000}"
NLD="${2:-4000000}"
F=(python3 "$ROOT/tools/farm/farm.py")
"${F[@]}" build bash -c "mkdir -p build/crtdiff && i686-w64-mingw32-gcc -std=gnu11 -O2 -Wall -Wextra -Wno-unused-parameter -Isrc \
    -Wl,--image-base,0x100000 -Wl,--disable-dynamicbase -static -o build/crtdiff/atof_diff.exe tools/crtdiff/atof_diff.c src/crt_fltin.c &&
    python3 tools/crtdiff/gen_atof_strings.py $N build/crtdiff/atof_strings.txt"
"${F[@]}" sh "cd \$DE_FARM_ROOT/wt/$(basename "$ROOT")/build/crtdiff &&
    { wine atof_diff.exe 'C:\\de-rhost\\game\\dx9\\ys6_win_dx9.exe' atof_strings.txt $NLD; r=\$?; rm -f atof_strings.txt; exit \$r; }"
