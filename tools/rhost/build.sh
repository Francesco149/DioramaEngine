#!/usr/bin/env bash
# Build rhost.exe into build/rhost/. The host links at 0x200000 without ASLR so retail's
# 0x400000.. range is ours (a .bss hole reserves it). Port code for hooks is compiled with the
# port's own -std and FP flags (src/Makefile CFLAGS).
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd); S=$ROOT/src; H=$ROOT/tools/rhost; B=$ROOT/build/rhost
CC=${RHOST_CC:-i686-w64-mingw32-gcc}
# -mwindows: GUI subsystem — no console window of its own (stdout still goes wherever the launcher
# redirects it; rhost.log is the record anyway)
LDF=(-mwindows -Wl,--image-base,0x200000 -Wl,--large-address-aware -Wl,--disable-dynamicbase -static-libgcc)
PORT_FLAGS=(-std=gnu11 -O2 -march=i686 -mfpmath=387)
mkdir -p "$B"
PORT_OBJS=()
for f in nnk mbcs system rterror inflate pacer sysapi ini crandom drawlist d3dbuf rdevice rstate rshader rview rscene rxform rmesh rflush rsprite rtext crt strutil image rfont rmenu pstats; do
    $CC "${PORT_FLAGS[@]}" -I"$S" -c -o "$B/port_$f.o" "$S/$f.c"
    PORT_OBJS+=("$B/port_$f.o")
done
$CC -std=gnu11 -O2 -Wall -Wno-unused-function -Wno-format-truncation -Wno-cast-function-type ${RHOST_CFLAGS:-} -I"$S" -I"$H" "${LDF[@]}" \
    -o "$B/rhost.exe" \
    "$H"/rhost.c "$H"/rh_heap.c "$H"/rh_files.c "$H"/rh_state.c "$H"/rh_trace.c "$H"/rh_hooks.c "$H"/rh_handles.c \
    "$H"/rh_gdi.c "$H"/rh_scrub.c "$H"/rh_dinput.c "$H"/rh_sound.c "$H"/rh_thread.c "$H"/rh_d3d.c "$H"/rh_d3dpx.c "$H"/rh_movie.c "$H"/rh_uninit.c \
    "${PORT_OBJS[@]}" -luser32 -lgdi32 -lwinmm -lole32 -luuid -lshell32 -ld3d9 -ld3dx9_43
echo "built $B/rhost.exe"
