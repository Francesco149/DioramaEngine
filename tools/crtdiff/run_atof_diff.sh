#!/usr/bin/env bash
# run_atof_diff.sh [N_STRINGS] [N_LD12] — atof_diff.exe (the port's atof core vs retail's, docs/findings/msvc-crt.md
# "atof"): build (i686 mingw, image base 0x10000000), generate the strings, run on the Windows box ($RHOST_WIN, default
# win; its staged game C:\de-rhost\game\dx9, scratch C:\de-rhost\crtdiff, removed after). Not wine: wine maps a file view
# at 0x3c0000..0x443000 before main, so retail's image base is taken (Windows only reserves it: the harness commits it).
# Build + strings land in $DIORAMA_EPHE/crtdiff/ (never in the repo). 2026-11-29: 2M strings, 4M _LDBL12, 1M digit
# strings → 0 differences in 5 s; mutations (ties rounded up, the 25th digit tested, the denormal shift after the carry)
# are caught.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="${DIORAMA_EPHE:-/mnt/ephemeral/diorama-engine}/crtdiff"
WIN="${RHOST_WIN:-win}"
N="${1:-2000000}"
NLD="${2:-4000000}"
mkdir -p "$OUT"
i686-w64-mingw32-gcc -std=gnu11 -O2 -Wall -Wextra -Wno-unused-parameter -I"$ROOT/src" -Wl,--image-base,0x10000000 -static \
    -o "$OUT/atof_diff.exe" "$ROOT/tools/crtdiff/atof_diff.c" "$ROOT/src/crt_fltin.c"
python3 "$ROOT/tools/crtdiff/gen_atof_strings.py" "$N" "$OUT/atof_strings.txt"
gzip -kf "$OUT/atof_strings.txt"
ssh "$WIN" 'New-Item -ItemType Directory -Force C:\de-rhost\crtdiff | Out-Null' 2>/dev/null
scp -q "$OUT/atof_diff.exe" "$OUT/atof_strings.txt.gz" "$WIN:C:/de-rhost/crtdiff/" 2>/dev/null
ssh "$WIN" '$d = "C:\de-rhost\crtdiff"; $i = [IO.File]::OpenRead("$d\atof_strings.txt.gz"); $o = [IO.File]::Create("$d\atof_strings.txt");
  $z = New-Object IO.Compression.GZipStream($i, [IO.Compression.CompressionMode]::Decompress); $z.CopyTo($o); $o.Close(); $z.Close();
  & "$d\atof_diff.exe" C:\de-rhost\game\dx9\ys6_win_dx9.exe "$d\atof_strings.txt" '"$NLD"'; $r = $LASTEXITCODE;
  Set-Location C:\de-rhost; Remove-Item -Recurse -Force $d; exit $r' 2>&1 | grep -v -i "quantum\|vulnerable\|upgraded"
