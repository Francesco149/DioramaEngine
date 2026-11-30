#!/usr/bin/env bash
# run_crt_special_diff.sh [N_PAIRS_PER_CW] [N_STRINGS] [--mutate] — crt_special_diff.exe (the port's _CIatan2 / _CIfmod and
# _strnicmp family vs retail's, docs/findings/msvc-crt.md "atan2 / fmod special classes", "strnicmp"): build (i686 mingw,
# image base 0x10000000), run on the Windows box ($RHOST_WIN, default win; its staged game C:\de-rhost\game\dx9, scratch
# C:\de-rhost\crtdiff-sp, removed after). --mutate: also build three mutated ports (a copy of src/crt.c / crt_ctype.c
# with one retail detail changed each) and require every one to FAIL. Build output: $DIORAMA_EPHE/crtdiff-sp/ (never in
# the repo). 2026-11-30 (300000 1000000 --mutate): atan2 / fmod 1,829,400 calls each, strnicmp 9.9M calls, 0 differences; the
# three mutants FAIL. `crt_special_diff.exe <exe> show atan2|fmod <cw> <se:mant> <se:mant> ...` prints single cases.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="${DIORAMA_EPHE:-/mnt/ephemeral/diorama-engine}/crtdiff-sp"
WIN="${RHOST_WIN:-win}"
N="${1:-200000}"
NS="${2:-500000}"
MUT="${3:-}"
mkdir -p "$OUT"
build() {   # build <exe> <crt.c> <crt_ctype.c>
    i686-w64-mingw32-gcc -std=gnu11 -O2 -march=i686 -mfpmath=387 -Wall -Wextra -Wno-unused-parameter -I"$ROOT/src" -Wl,--image-base,0x10000000 \
        -static -o "$1" "$ROOT/tools/crtdiff/crt_special_diff.c" "$2" "$3" "$ROOT/src/crt_locale.c"
}
build "$OUT/crt_special_diff.exe" "$ROOT/src/crt.c" "$ROOT/src/crt_ctype.c"
EXES=(crt_special_diff.exe)
if [ "$MUT" = "--mutate" ]; then
    mkdir -p "$OUT/mut"
    # m1: the underflow's denormal rounded instead of truncated (the shift loop's sticky bit added back)
    sed 's/                        b >>= 1;/                        b = (b >> 1) + (k == 1 \&\& (b \& 1));/' "$ROOT/src/crt.c" > "$OUT/mut/crt_m1.c"
    # m2: fmod / atan2 of a quiet NaN raises the invalid flag (type 7 treated as 1)
    sed 's/case 7: x->type = 1; goto tail;/case 7: x->type = 1; f = 8; break;/' "$ROOT/src/crt.c" > "$OUT/mut/crt_m2.c"
    # m3: __ascii_strnicmp returns the difference (the VC9 C source's) instead of the sign
    sed 's/if (f != l) return f < l ? -1 : 1;/if (f != l) return f - l;/' "$ROOT/src/crt_ctype.c" > "$OUT/mut/crt_ctype_m3.c"
    cp "$ROOT/src/crt.c" "$OUT/mut/crt_m3.c"
    cp "$ROOT/src/crt_ctype.c" "$OUT/mut/crt_ctype_m1.c"; cp "$ROOT/src/crt_ctype.c" "$OUT/mut/crt_ctype_m2.c"
    cmp -s "$ROOT/src/crt_ctype.c" "$OUT/mut/crt_ctype_m3.c" && { echo "mutation m3 did not apply"; exit 2; }
    for m in 1 2; do cmp -s "$ROOT/src/crt.c" "$OUT/mut/crt_m$m.c" && { echo "mutation m$m did not apply"; exit 2; }; done
    for m in 1 2 3; do
        build "$OUT/mut_m$m.exe" "$OUT/mut/crt_m$m.c" "$OUT/mut/crt_ctype_m$m.c"
        EXES+=("mut_m$m.exe")
    done
fi
D='C:\de-rhost\crtdiff-sp'
ssh "$WIN" "New-Item -ItemType Directory -Force $D | Out-Null" 2>/dev/null
for e in "${EXES[@]}"; do scp -q "$OUT/$e" "$WIN:C:/de-rhost/crtdiff-sp/" 2>/dev/null; done
# the real run: N pairs per CW, NS string pairs; the mutants: a short run each, which must FAIL
ssh "$WIN" '$d = "C:\de-rhost\crtdiff-sp"; $g = "C:\de-rhost\game\dx9\ys6_win_dx9.exe"; $rc = 0;
  & "$d\crt_special_diff.exe" $g '"$N $NS"'; $rc = $LASTEXITCODE;
  foreach ($m in @(Get-ChildItem "$d\mut_m*.exe" -ErrorAction SilentlyContinue)) {
    $o = & $m.FullName $g 20000 20000 | Select-Object -Last 1; $x = $LASTEXITCODE;
    Write-Output ("mutant " + $m.Name + ": exit " + $x + " (" + $o + ")"); if ($x -ne 1) { $rc = 3 } }
  Set-Location C:\de-rhost; Remove-Item -Recurse -Force $d; exit $rc' 2>&1 | grep -v -i "quantum\|vulnerable\|upgraded"
