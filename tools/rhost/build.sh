#!/usr/bin/env bash
# Build rhost.exe into build/rhost/. The host links at 0x100000 without ASLR so retail's
# 0x400000.. range is ours (a .bss hole reserves it; everything before .bss — .text/.data/.rdata, ~2.1 MB on 2026-11-28 —
# must end below 0x400000: at 0x200000 it grew past it and retail_map's memset zeroed .rdata's tail). Port code for hooks is compiled with the
# port's own -std and FP flags (src/Makefile CFLAGS).
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd); S=$ROOT/src; H=$ROOT/tools/rhost; B=$ROOT/build/rhost
# ED=ysf: Ys: The Oath in Felghana (docs/plans/felghana.md) → build/rhost-ysf/rhost.exe; default (ys6): Ys VI, build/rhost/
ED=${ED:-ys6}
case $ED in ys6) ;; ysf) B=$ROOT/build/rhost-ysf ;; *) echo "build.sh: ED=$ED? (ys6 | ysf)" >&2; exit 2 ;; esac
CC=${RHOST_CC:-i686-w64-mingw32-gcc}
# -mwindows: GUI subsystem — no console window of its own (stdout still goes wherever the launcher
# redirects it; rhost.log is the record anyway)
LDF=(-mwindows -Wl,--image-base,0x100000 -Wl,--large-address-aware -Wl,--disable-dynamicbase -static-libgcc)
# -frounding-math: gcc folds no inexact constant operation (retail runs them at 24-bit precision; docs/findings/constant-folding.md).
# It still folds what is exact in 64 bits: tools/ci/x87_fold_check.py finds those.
# the products' resource: the originals' manifest level (tools/standalone/product.manifest)
product_rc() { i686-w64-mingw32-windres -I "$ROOT/tools/standalone" -o "$1" "$ROOT/tools/standalone/product.rc"; }
PORT_FLAGS=(-std=gnu11 -O2 -march=i686 -mfpmath=387 -frounding-math -DDIORAMA_RHOST)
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
if [ "$ED" = ysf ]; then   # Felghana: the core + tools/rhost/ysf/hooks.c + the port modules its registry names (ysf/ports/*.json)
    python3 "$H/ysf/portreg.py" gen "$B"
    HOST_SRC=(rhost rh_heap rh_files rh_state rh_trace ysf/hooks rh_handles rh_gdi rh_scrub rh_dinput rh_sound rh_thread rh_d3d rh_d3dpx
              rh_d3dprobe rh_dev rh_dev_movie rh_dll rh_snap rh_serve rh_movie rh_uninit rh_sa rh_cpu rh_glyph rh_locale rh_perturb rh_api)
    HFLAGS=(-std=gnu11 -O2 -Wall -Wno-unused-function -Wno-format-truncation -Wno-cast-function-type -DDE_GAME_YSF ${RHOST_CFLAGS:-} -I"$S" -I"$H" -I"$B")
    mkdir -p "$B/o"; rm -f "$B"/o/*.o
    J=$(nproc)
    # sections: a linked source brings functions no module uses yet; the linker drops them with what they would need
    xargs -a "$B/sources.txt" -P "$J" -I{} bash -c 'o=$1/o/port_$(echo "$2" | tr / _).o; shift 2; "$@" -c -o "$o" "'"$S"'/{}.c"' _ "$B" {} \
        $CC "${PORT_FLAGS[@]}" -DDE_GAME_YSF -ffunction-sections -fdata-sections -I"$S"
    printf '%s\n' "${HOST_SRC[@]}" | xargs -P "$J" -I{} bash -c 'o=$1/o/host_$(echo "$2" | tr / _).o; shift 2; "$@" -c -o "$o" "'"$H"'/{}.c"' _ "$B" {} $CC "${HFLAGS[@]}"
    for k in 0 1; do $CC -std=gnu11 -O2 -DMK=$k -c -o "$B/rh_mk$k.o" "$H/rh_mark.c"; done   # rh_perturb.c: the glue's and the port's statics lie between
    $CC -c -o "$B/o/rva.o" "$B/rva.s"   # rhost.o first: its .bss starts with the hole retail maps into
    $CC "${LDF[@]}" -Wl,--gc-sections -Wl,-Map,"$B/rhost.map" -o "$B/rhost.exe" "$B/o/host_rhost.o" $(ls "$B"/o/host_*.o | grep -v '/host_rhost.o\|/host_ysf_hooks.o') "$B/rh_mk0.o" \
        "$B/o/host_ysf_hooks.o" $(ls "$B"/o/port_*.o) "$B/o/rva.o" "$B/rh_mk1.o" "$DLIB" "$DLIB9" -luser32 -lgdi32 -lwinmm -lole32 -luuid -lshell32 -lws2_32
    HOLE=$(i686-w64-mingw32-nm "$B/rhost.exe" | awk '$3=="_g_retail_hole"{print $1}')
    if (( 0x$HOLE > 0x400000 )); then echo "rhost.exe: .text/.data reach past 0x400000 (hole at 0x$HOLE): retail cannot map" >&2; exit 1; fi
    echo "built $B/rhost.exe (Felghana: $(wc -l < "$B/sources.txt") port sources, $(grep -c '^    { .name' "$B/port_rows.inc") functions)"
    # the product: diorama-standalone-felghana.exe — as Ys VI's below: the same port objects, every host file again -DRH_PRODUCT
    P=$B/product; mkdir -p "$P"; rm -f "$P"/*.o
    SPEC=$(DE_ED=ysf python3 "$H/rhost.py" standalone-spec)
    printf '/* generated by tools/rhost/build.sh from rhost.py standalone-spec */\nconst char g_sa_spec[] = "%s";\n' "$SPEC" > "$P/sa_spec.c"
    printf '%s\n' "${HOST_SRC[@]}" rh_product | xargs -P "$J" -I{} bash -c 'o=$1/host_$(echo "$2" | tr / _).o; shift 2; "$@" -c -o "$o" "'"$H"'/{}.c"' _ "$P" {} \
        $CC "${HFLAGS[@]}" -DRH_PRODUCT
    $CC -c -o "$P/sa_spec.o" "$P/sa_spec.c"
    product_rc "$P/res.o"
    X=$B/diorama-standalone-felghana.exe
    $CC "${LDF[@]}" -Wl,--gc-sections -o "$X" "$P/host_rhost.o" $(ls "$P"/host_*.o | grep -v '/host_rhost.o') "$P/sa_spec.o" "$P/res.o" \
        $(ls "$B"/o/port_*.o) "$B/o/rva.o" "$DLIB" "$DLIB9" -luser32 -lgdi32 -lwinmm -lole32 -luuid -lshell32 -lws2_32
    HOLE=$(i686-w64-mingw32-nm "$X" | awk '$3=="_g_retail_hole"{print $1}')
    if (( 0x$HOLE > 0x400000 )); then echo "$X: .text/.data reach past 0x400000 (hole at 0x$HOLE): retail cannot map" >&2; exit 1; fi
    echo "built $X (hook spec $SPEC)"
    exit 0
fi
PORT_OBJS=()
for f in nnk mbcs system rterror inflate pacer sysapi ini crandom drawlist d3dbuf rdevice rstate rshader rview rscene rxform rmesh rflush rsprite rtext crt strutil image rfont rmenu pstats rhud rshop rcredits rpicture rtitle gmath rfx ractor ranim rlocus rdialog rparticles rgoxx unpack ani rani rwndtext d3denum gframe gobj gload gregion gfade gupdate gscript rinput rcursor gwnd gdispatch gemotion gwndzzz gwndtext gwnddialog gxx gactor gactmove gactpush gactdraw gacttick ghit gai gcast gactidle gmotion genemy_a genemy_b genemy_c genemy_d gaistep genemy_e genemy_f genemy_g genemy_h gaim gsound geffect gdamage genemy gactpl gxxnew crtm gshadow gplstate gparticle gpopup gwnddialognew gplitem gactnew gmotobj ranimstep glocus gscr_actor gscr_env gscr_flow gscr_mesh gscr_scene gscr_win gscr_xx gscr_act gscr_obj gscr_sys gscr_wnd gxx2 gxx17 gscript_vm gmgrid gmpanel gmlist gmitem gmenu gshop gshopp gshopu gboss1 gboss2 gboss3 gboss4 gboss5 gsave gwnddemo gtables gcache gmodel gmisc gdata gminit gdtor gres gmisc2 gaudio gboot gdevice gengine gmovie zinflate gcpu gaudmgr gaudpause ginifile gxx21 gfile gpath gwndproc gapp gplatform gtarec crt_core crt_heap crt_mem crt_start crt_thread crt_locale crt_mbcs crt_ctype crt_fltin crt_stdio crt_lowio crt_fltcvt gquit gquitdev geax gsstp gteardown gshot gbolt gscrini gcredits gboss7 gboss7s gboss8 gboss8a gboss8m gboss8s; do
    $CC "${PORT_FLAGS[@]}" -I"$S" -c -o "$B/port_$f.o" "$S/$f.c"
    PORT_OBJS+=("$B/port_$f.o")
done
# src/retail_data.h: every RETAIL_STATIC table the port objects reference is the absolute symbol __rva_<va> (retail's
# image is mapped there before the first port instruction); define each one
{ echo "/* generated by tools/rhost/build.sh: the RETAIL_STATIC tables' VAs (src/retail_data.h) */"
  i686-w64-mingw32-nm -u "${PORT_OBJS[@]}" | awk '$2 ~ /^__rva_0x[0-9a-fA-F]+$/ { print $2 }' | sort -u |
      awk '{ v = substr($1, 7); printf ".globl %s\n.set %s, %s\n", $1, $1, v }'; } > "$B/rva.s"
$CC -c -o "$B/rva.o" "$B/rva.s"
PORT_OBJS+=("$B/rva.o")
HOST_SRC=(rhost rh_heap rh_files rh_state rh_trace rh_hooks rh_handles rh_gdi rh_scrub rh_dinput rh_sound rh_thread rh_d3d rh_d3dpx
          rh_d3dprobe rh_dev rh_dev_movie rh_dll rh_snap rh_serve rh_movie rh_uninit rh_crt rh_sa rh_cpu rh_glyph rh_locale rh_perturb rh_api)
HFLAGS=(-std=gnu11 -O2 -Wall -Wno-unused-function -Wno-format-truncation -Wno-cast-function-type ${RHOST_CFLAGS:-} -I"$S" -I"$H")
LIBS=(-luser32 -lgdi32 -lwinmm -lole32 -luuid -lshell32 -lws2_32)
HOST_C=(); for f in "${HOST_SRC[@]}"; do [ $f = rh_hooks ] || HOST_C+=("$H/$f.c"); done
for k in 0 1; do $CC -std=gnu11 -O2 -DMK=$k -c -o "$B/rh_mk$k.o" "$H/rh_mark.c"; done
# rh_hooks and the port's objects between the two marks (rh_perturb.c: their statics)
$CC "${HFLAGS[@]}" "${LDF[@]}" -o "$B/rhost.exe" "${HOST_C[@]}" "$B/rh_mk0.o" "$H/rh_hooks.c" "${PORT_OBJS[@]}" "$B/rh_mk1.o" "$DLIB" "$DLIB9" "${LIBS[@]}"
echo "built $B/rhost.exe"
# ---- the product: diorama-standalone.exe (docs/plans/standalone.md step 5, tools/standalone/README.md) ----
# The same port objects and host, every host file compiled -DRH_PRODUCT: always --standalone on the live platform
# (rh_product.c), retail_map.h's data-only copy the only map (the full-image path is not compiled in), the hook set built
# in (g_sa_spec = rhost.py standalone-spec: the gate's set, so the product runs exactly what the corpus gate proved).
SPEC=$(python3 "$H/rhost.py" standalone-spec)
printf '/* generated by tools/rhost/build.sh from rhost.py standalone-spec */\nconst char g_sa_spec[] = "%s";\n' "$SPEC" > "$B/sa_spec.c"
mkdir -p "$B/product"
printf '%s\n' "${HOST_SRC[@]}" rh_product | xargs -P "$(nproc)" -I{} \
    $CC "${HFLAGS[@]}" -DRH_PRODUCT -c -o "$B/product/{}.o" "$H/{}.c"
PROD_OBJS=(); for f in "${HOST_SRC[@]}" rh_product; do PROD_OBJS+=("$B/product/$f.o"); done
$CC -c -o "$B/product/sa_spec.o" "$B/sa_spec.c"
product_rc "$B/product/res.o"
$CC "${LDF[@]}" -o "$B/diorama-standalone.exe" "${PROD_OBJS[@]}" "$B/product/sa_spec.o" "$B/product/res.o" "${PORT_OBJS[@]}" "$DLIB" "$DLIB9" "${LIBS[@]}"
for x in rhost.exe diorama-standalone.exe; do   # the retail hole: everything before .bss must end below 0x400000
    HOLE=$(i686-w64-mingw32-nm "$B/$x" | awk '$3=="_g_retail_hole"{print $1}')
    if (( 0x$HOLE > 0x400000 )); then echo "$x: .text/.data reach past 0x400000 (hole at 0x$HOLE): retail cannot map" >&2; exit 1; fi
done
echo "built $B/diorama-standalone.exe ($(printf "%s\n" "$SPEC" | tr "," "\n" | wc -l) hooks built in)"
