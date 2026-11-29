#!/usr/bin/env bash
# Build rhost.exe into build/rhost/. The host links at 0x100000 without ASLR so retail's
# 0x400000.. range is ours (a .bss hole reserves it; everything before .bss — .text/.data/.rdata, ~2.1 MB on 2026-11-28 —
# must end below 0x400000: at 0x200000 it grew past it and retail_map's memset zeroed .rdata's tail). Port code for hooks is compiled with the
# port's own -std and FP flags (src/Makefile CFLAGS).
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd); S=$ROOT/src; H=$ROOT/tools/rhost; B=$ROOT/build/rhost
CC=${RHOST_CC:-i686-w64-mingw32-gcc}
# -mwindows: GUI subsystem — no console window of its own (stdout still goes wherever the launcher
# redirects it; rhost.log is the record anyway)
LDF=(-mwindows -Wl,--image-base,0x100000 -Wl,--large-address-aware -Wl,--disable-dynamicbase -static-libgcc)
PORT_FLAGS=(-std=gnu11 -O2 -march=i686 -mfpmath=387 -DDIORAMA_RHOST)
mkdir -p "$B"
# d3dx9_43.dll is DELAY-loaded: a static import maps it before main() can reserve rhost's fixed ranges,
# and its ASLR base (kept while any process has it mapped) can fall inside them (seen: 0x66cb0000, in the
# sound pool). Loaded at its first call instead, it is relocated around them. The delay library lists
# the exports of mingw's own import library.
DLIB=$B/libd3dx9_43_delay.a
if [ ! -s "$DLIB" ]; then
    IMPLIB=$($CC -print-file-name=libd3dx9_43.a)
    { echo "LIBRARY d3dx9_43.dll"; echo "EXPORTS"
      i686-w64-mingw32-nm "$IMPLIB" | awk '$2 == "T" && $3 ~ /^_D3DX/ { print substr($3, 2) }' | sort -u; } > "$B/d3dx9_43.def"
    i686-w64-mingw32-dlltool -k -d "$B/d3dx9_43.def" -y "$DLIB"
fi
# d3d9.dll likewise (seen 2026-10-17: its new ASLR base 0x66d30000, mapped by the static import, failed the sound
# pool's reservation); retail's own d3d9 import, resolved after the reservations, loads it relocated around them.
DLIB9=$B/libd3d9_delay.a
if [ ! -s "$DLIB9" ]; then
    IMPLIB9=$($CC -print-file-name=libd3d9.a)
    { echo "LIBRARY d3d9.dll"; echo "EXPORTS"
      i686-w64-mingw32-nm "$IMPLIB9" | awk '$2 == "T" && $3 ~ /^_[A-Z]/ { print substr($3, 2) }' | sort -u; } > "$B/d3d9.def"
    i686-w64-mingw32-dlltool -k -d "$B/d3d9.def" -y "$DLIB9"
fi
PORT_OBJS=()
for f in nnk mbcs system rterror inflate pacer sysapi ini crandom drawlist d3dbuf rdevice rstate rshader rview rscene rxform rmesh rflush rsprite rtext crt strutil image rfont rmenu pstats rhud rshop rcredits rpicture rtitle gmath rfx ractor ranim rlocus rdialog rparticles rgoxx unpack ani rani rwndtext d3denum gframe gobj gload gregion gfade gupdate gscript rinput rcursor gwnd gdispatch gemotion gwndzzz gwndtext gwnddialog gxx gactor gactmove gactpush gactdraw gacttick ghit gai gcast gactidle gmotion genemy_a genemy_b genemy_c genemy_d gaistep genemy_e genemy_f genemy_g gaim gsound geffect gdamage genemy gactpl gxxnew crtm gshadow gplstate gparticle gpopup gwnddialognew gplitem gactnew gmotobj ranimstep glocus gscr_actor gscr_env gscr_flow gscr_mesh gscr_scene gscr_win gscr_xx gscr_act gscr_obj gscr_sys gscr_wnd gxx2 gxx17 gscript_vm gmgrid gmpanel gmlist gmitem gmenu gshop gshopp gshopu gboss1 gboss2 gboss3 gboss4 gsave gwnddemo gtables gcache gmodel gmisc gdata gminit gdtor gres gmisc2 gaudio gboot gdevice gengine gmovie zinflate gcpu gaudmgr ginifile gxx21 gfile gpath gwndproc gapp gplatform gtarec crt_core crt_heap crt_mem crt_start crt_thread crt_locale crt_mbcs crt_ctype crt_stdio crt_lowio; do
    $CC "${PORT_FLAGS[@]}" -I"$S" -c -o "$B/port_$f.o" "$S/$f.c"
    PORT_OBJS+=("$B/port_$f.o")
done
$CC -std=gnu11 -O2 -Wall -Wno-unused-function -Wno-format-truncation -Wno-cast-function-type ${RHOST_CFLAGS:-} -I"$S" -I"$H" "${LDF[@]}" \
    -o "$B/rhost.exe" \
    "$H"/rhost.c "$H"/rh_heap.c "$H"/rh_files.c "$H"/rh_state.c "$H"/rh_trace.c "$H"/rh_hooks.c "$H"/rh_handles.c \
    "$H"/rh_gdi.c "$H"/rh_scrub.c "$H"/rh_dinput.c "$H"/rh_sound.c "$H"/rh_thread.c "$H"/rh_d3d.c "$H"/rh_d3dpx.c "$H"/rh_d3dprobe.c "$H"/rh_dev.c "$H"/rh_dev_movie.c "$H"/rh_dll.c "$H"/rh_snap.c "$H"/rh_serve.c "$H"/rh_movie.c "$H"/rh_uninit.c "$H"/rh_crt.c "$H"/rh_sa.c \
    "${PORT_OBJS[@]}" "$DLIB" "$DLIB9" -luser32 -lgdi32 -lwinmm -lole32 -luuid -lshell32 -lws2_32
echo "built $B/rhost.exe"
