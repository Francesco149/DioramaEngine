# tools/drive/ysf.sh: Felghana driver helpers, sourced by zsh / bash from the repo root (`. tools/drive/ysf.sh`).
# R = an rd run. None of them loops on a failure: each prints where it stands and returns.
#   adv R            Z through texts and 'Acquired' boxes until control, a real choice (>= 2 rows), a shop or the menu
#   tk R N           walk to actor N (`rd map R actors`), talk, adv
#   ex R N [args]    walk out of exit N (`rd map R exits`); args go to `rd go` (--fight 8)
#   pk R ROW         move the dialog cursor to ROW, Z, adv
#   sv R ROW [F]     at a monument of this room: open it (fights within F first), cursor to ROW (0..7), write (an
#                    occupied slot is overwritten), close; prints main2_state and the row's summary
#   here R           actors and exits of this map

export RD_CALL_BUDGET=${RD_CALL_BUDGET:-170} RD_AUTO_KEEP=4 RD_AUTO_EVERY=3000 RD_CK_RETAKE=2   # (savestate pool: long runs exhaust it)

_ysf_quiet="''  ''"
_ysf_done="(player and not pl_locked and not wtext and not wdlg and map > 2) or (wdlg and dlg_items >= 2) or shopwin or menu"

adv() {
    local i
    for i in 1 2 3; do
        [ "$(./rd eval "$1" "$_ysf_done" | sed 's/.*= //;s/ .*//')" = 1 ] && break   # (a tap on a settled field would talk again)
        ./rd tap "$1" Z --gap 22 --n 400 --until "$_ysf_done" --max 9000 --watch "speaker(),text()" --rows ${ROWS:-6} \
            | sed 1,2d | grep -v "$_ysf_quiet" | cut -c1-170
        ./rd play "$1" ".*24" >/dev/null
        [ "$(./rd eval "$1" "$_ysf_done" | sed 's/.*= //;s/ .*//')" = 1 ] && break
    done
    ./rd map "$1" dialog | sed -n '2,12p' | grep -v "no dialog"
    ./rd eval "$1" frame map gold raval level exp hp pl_locked | sed 's/ *(0x.*//;s/.*= //' | tr '\n' ' '; echo " <- frame map gold raval level exp hp locked"
}
tk() { ./rd go "$1" actor "$2" --talk | cut -c1-150; adv "$1"; }
ex() { local r=$1 n=$2; shift 2; ./rd go "$r" exit "$n" "$@" | cut -c1-170; }
pk() {
    ./rd play "$1" ".*24" >/dev/null
    ./rd play "$1" ".*20 {(D if dlg_cursor < $2 else (U if dlg_cursor > $2 else 0)) if frame % 8 < 2 else 0}*160" --until "wdlg and dlg_cursor == $2" | sed -n 1p | cut -c1-90
    ./rd play "$1" ".*8 Z*3 .*60" | sed -n 1p | cut -c1-90
    adv "$1"
}
sv() {
    ./rd go "$1" save --talk --fight ${3:-0} | cut -c1-150 || return
    ./rd play "$1" ".*30 {(D if loadcur < $2 else (U if loadcur > $2 else 0)) if frame % 10 < 2 else 0}*200" --until "main2_state == 4 and frame % 10 == 9 and loadcur == $2" | cut -c1-60
    ./rd play "$1" ".*4 Z*3 .*40" >/dev/null
    [ "$(./rd eval "$1" 'main2_state == 5' | sed 's/.*= //;s/ .*//')" = 1 ] && ./rd play "$1" "L*3 .*12 Z*3 .*50" >/dev/null
    ./rd eval "$1" main2_state "s32(0x594974+176*$2)" "str(0x594978+176*$2)" | cut -c1-90 | tr '\n' ' '; echo
    ./rd play "$1" "X*3 .*60" --until "main2_state == -1" | cut -c1-70
}
# jmp R X Z [HOLD]: a running jump toward the WORLD point (camera-independent, unlike raw arrows); prints where he landed
jmp() {
    local d="pad($2 - px, pz - ($3))"
    ./rd play "$1" "{$d}*5 {$d | X}*${4:-14} {$d}*14 .*40" | tail -1 | cut -c1-60
    ./rd eval "$1" map px py pz hp | sed 's/ *(0x.*//' | tr '\n' ' '; echo
}
# hop R M COST X Z   one leg of a way past foes by search: within 4 of (X, Z) of map M, losing at most COST hp (C = a fire shot)
hop() {
    local r=$1 m=$2 h
    h=$(./rd eval "$r" hp | sed 's/.*= //;s/ .*//')
    timeout 200 ./rd search "$r" --goal "map == $m and hypot(px - ($4), pz - ($5)) < 4" --avoid "hp < $((h - $3 > 1 ? h - $3 : 1)) or map != $m" \
        --cell "(px // 3, pz // 3, py // 2)" --score "-hypot(px - ($4), pz - ($5))" --apply-best --time-limit 60 \
        --actions "R*12" "L*12" "U*12" "D*12" "UL*12" "UR*12" "DL*12" "DR*12" "L*8 X*12" "D*8 X*12" "R*8 X*12" "U*8 X*12" \
                  "DL*8 X*12" "DR*8 X*12" "Z .*7" "C .*11" ".*12" 2>&1 | tail -1 | cut -c1-90
    ./rd eval "$r" map hp mp px pz | sed 's/ *(0x.*//;s/.*= //' | tr '\n' ' '; echo " <- map hp mp px pz"
}
# gyl R: from the bracelet room (116, Ventus taken) through S_3599 to Guilen's intro, past the holes
gyl() {
    ./rd go "$1" exit 0 | tail -1 | cut -c1-60; ./rd play "$1" ".*30" >/dev/null; ./rd play "$1" "R*40 .*20" >/dev/null; ROWS=2 adv "$1" | tail -1
    ./rd play "$1" "R*900" --until "pl_locked or hp < 10" | tail -1 | cut -c1-60; ROWS=2 adv "$1" | tail -1; ./rd play "$1" ".*150" >/dev/null
}
# clr R: the room's foes killed (flyers and lower floors too), then where Adol stands
clr() {
    timeout 200 ./rd fight "$1" --radius 90 --tries 12 --seg 160 --max 4000 --min-hp 20 2>&1 | grep -E "fight f|PENDING|Error|no foe|every" | cut -c1-100
    ./rd eval "$1" frame map level exp hp gold raval | sed 's/ *(0x.*//;s/.*= //' | tr '\n' ' '; echo " <- frame map level exp hp gold raval"
}
here() { ./rd map "$1" actors | sed 1,3d | cut -c1-125; ./rd map "$1" exits | sed 1,2d | cut -c1-175; }
# way R M X Z [HPMIN [T]]: one search for a way past foes to within TOL (4) of (X, Z) of map M, never under HPMIN hp: walks,
# dash jumps, whirls, one far goal. The Dark Shrine's Levynades and skeletons are passed at no cost where `rd go` dies and short
# `wps` legs stall. Fails with "fires inside EVERY first action" = a hit is already on its way: start from an earlier state
way() {
    local r=$1 a d
    a=()
    for d in L R U D UL UR DL DR; do a+=("$d*12" "{$d|X}*12 $d*16" "{$d|X}*12 $d*4 {$d|X}*12 $d*16" "{$d|X}*12 $d*4 {$d|X}*12 $d*4 {$d|C}*3 $d*30"); done
    ./rd search $r --goal "map == $2 and hypot(px - ($3), pz - ($4)) < ${TOL:-4}" --avoid "hp < ${5:-100} or map != $2 or py < ${PYMIN:--99}" \
        --cell "(px // 3, pz // 3, py // 3)" --score "-hypot(px - ($3), pz - ($4))" --settle 16 --apply-best --time-limit ${6:-110} \
        --shorten-time 4 --actions "${a[@]}" ".*20" "Z .*7" 2>&1 | grep -E "found:|PENDING|rror|fires inside|applied" | cut -c1-120
    ./rd eval $r map px py pz hp mp | sed 's/ *(0x.*//;s/.*= //' | tr '\n' ' '; echo " <- map px py pz hp mp"
}
# leap R X Z Y GOAL [HPMIN [T [PYMIN]]]: a long double jump + whirl toward (X, Z) onto a floor at Y, many timings of the three
# presses, until GOAL (your own expression: a ledge behind a moving roller, a terrace over a drop)
leap() {
    local r=$1 d="pad($2 - px, pz - ($3))" a k j
    a=()
    for k in 4 10 16; do for j in 6 14 24 34; do a+=("{$d}*3 {$d|X}*12 {$d}*$k {$d|X}*12 {$d}*$j {$d|C}*3 {$d}*50 .*20"); done; done
    for k in 4 12; do a+=("{$d}*3 {$d|X}*12 {$d}*$k {$d|X}*12 {$d}*40 .*20" "{X}*12 .*4 {X}*12 .*4 {$d|C}*3 {$d}*50 .*20"); done
    ./rd search $r --goal "$5" --avoid "hp < ${6:-80} or py < ${8:-8}" --cell "(px // 2, py // 2, pz // 2, frame // 8)" \
        --score "-(abs(px - ($2)) + abs(pz - ($3)) + 2 * abs(py - ($4) - 1.075))" --apply-best --min-score ${MINS:--5} \
        --time-limit ${7:-70} --shorten-time 4 --actions "${a[@]}" "L*6" "R*6" "D*6" "U*6" ".*11" 2>&1 | grep -E "found:|PENDING|NOT applied|applied:" | cut -c1-110
    ./rd eval $r map px py pz hp | sed 's/ *(0x.*//;s/.*= //' | tr '\n' ' '; echo " <- map px py pz hp"
}
# ld R N : at the title of a fresh run (--from end:…): Load Game → save No.N+1 (0-based; 8 a page, R turns) → confirm → in the map
ld() {
    ./rd play "$1" ".*600" --until "wdlg and frame > 420" >/dev/null
    ./rd play "$1" ".*24 D*3 .*20 Z*3 .*60" >/dev/null
    local pg
    for ((pg = 0; pg < $2 / 8; pg++)); do ./rd play "$1" ".*10 R*3 .*30" >/dev/null; done
    ./rd play "$1" "{D if loadcur < $2 % 8 and frame % 10 < 2 else 0}*100" --until "loadcur == $2 % 8" >/dev/null
    ./rd play "$1" ".*12 Z*3 .*40" >/dev/null
    ./rd play "$1" "{Z if frame % 14 < 2 else 0}*400" --until "map > 2 and player and map != 3" | tail -1 | cut -c1-240
}
# mapof R          the current map id
# to R M1 M2 ..    a route: from map to map by the exit leading there (FIGHT=U fights within U, GX=(more `rd go` args));
#                  stops at the first leg that does not arrive (a scene is tapped through first)
mapof() { ./rd eval "$1" map | sed 's/.*= //;s/ .*//'; }
to() {
    local r=$1 m i; shift
    for m in "$@"; do
        [ "$(mapof "$r")" = "$m" ] && continue
        i=$(./rd map "$r" exits | awk -v m="$m" '$2 == m { print $1; exit }')
        [ -n "$i" ] || { echo "to: no exit to $m in map $(mapof "$r")"; return 1; }
        ./rd go "$r" exit "$i" --fight ${FIGHT:-0} --max ${MAXF:-14000} ${GX[@]+"${GX[@]}"} | grep -v "^  f\|fight f" | cut -c1-150 | tail -3
        ./rd play "$r" ".*16" >/dev/null
        [ "$(./rd eval "$r" 'pl_locked or wtext or wdlg' | sed 's/.*= //;s/ .*//')" = 1 ] && adv "$r" | tail -3
        [ "$(mapof "$r")" = "$m" ] || { echo "to: stopped in map $(mapof "$r"), wanted $m"; return 1; }
    done
    ./rd eval "$r" frame map level exp hp gold raval | sed 's/ *(0x.*//;s/.*= //' | tr '\n' ' '; echo " <- frame map level exp hp gold raval"
}
# cross R M HPFLOOR X Z   a damage-free way to map M by search (goal map == M, never under HPFLOOR hp, never a third map), heading
#                  toward (X, Z) = the exit's side of this room; for rooms where `to` with FIGHT=0 walks into the foes (ruins:
#                  10-50 HP a room) and fights cannot finish (flyers, lower floors). HPFLOOR = the hp held now keeps it damage-free
cross() {
    local r=$1 m=$2 h=$3 gx=$4 gz=$5 here_
    ./rd play "$r" ".*16" >/dev/null
    here_=$(mapof "$r")
    ./rd search "$r" --goal "map == $m" --avoid "hp < $h or map not in ($here_, $m)" --cell "(map, px // 4, pz // 4, py // 2)" \
        --score "-hypot(px - ($gx), pz - ($gz))" --apply-best --time-limit 90 \
        --actions "R*12" "L*12" "U*12" "D*12" "UL*12" "UR*12" "DL*12" "DR*12" "L*8 X*12" "R*8 X*12" "U*8 X*12" "D*8 X*12" ".*12" \
        2>&1 | tail -1 | cut -c1-150
    ./rd eval "$r" map hp px pz frame | sed 's/ *(0x.*//' | tr '\n' ' '; echo
}
# armory R         in town (map 34) into the armory (map 24): `rd go exit 0` finds no path to that door
armory() { ./rd go "$1" -1.6 14.4 --tol 0.4 | tail -c 60; echo; ./rd play "$1" "U*40 R*40 .*20" --until "map == 24" | head -1 | cut -c1-60; }
# temper R KEYS    in the smith's window: per key a press (D U = cursor), Z Z = temper the piece under it; gold / raval after
temper() { local r=$1 k; shift; for k in "$@"; do ./rd play "$r" ".*10 ${k}*3 .*50" --watch "gold,raval,shopwin" --every 50 | tail -1 | sed "s/\$/ <- $k/"; done; }
# farm2 R N [TARGET]   R in map 110 (S_3501), cleared: N rounds of 110 -> S_3500 -> 110 (respawn) -> clear; EXP to Lv TARGET
farm2() {
    local r=$1 n=$2 i
    for ((i = 0; i < n; i++)); do
        ex $r 0 >/dev/null 2>&1; ex $r 0 >/dev/null 2>&1
        [ "$(mapof $r)" = 110 ] || { echo "farm2: in map $(mapof $r)"; return 1; }
        clr $r | tail -1
        [ "$(./rd eval $r "level >= ${3:-17} or hp < 60" | sed 's/.*= //;s/ .*//')" = 1 ] && break
    done
}
# bossloop R SEED   a Ventus boss (Guilen: kinds 75..77) in 240-frame chunks of `rd fight --boss --hover`; a chunk that
# dies, or loses > 12 hp for < 60 damage, is redone from its start with another seed. Returns after ~150 s: call again
bossloop() {
    local r=$1 s=$2 h0 h1 f0 f1 out t0=$SECONDS
    while ((SECONDS - t0 < 150)); do
        ./rd ck $r save bl >/dev/null
        h0=$(./rd eval $r hp | sed 's/.*= //;s/ .*//')
        out=$(./rd fight $r --boss --hover --radius 80 --tries 24 --seg 240 --max 240 --min-hp 12 --seed $s 2>&1)
        s=$((s + 17))
        h1=$(./rd eval $r hp | sed 's/.*= //;s/ .*//')
        if echo "$out" | grep -q "clear  frame\|: clear;"; then echo "clear, hp $h1"; return 0; fi
        f0=$(echo "$out" | sed -n "s/.*foes' hp \([0-9]*\) → \([0-9]*\).*/\1/p" | head -1)
        f1=$(echo "$out" | sed -n "s/.*foes' hp \([0-9]*\) → \([0-9]*\).*/\2/p" | tail -1)
        if echo "$out" | grep -q "every rollout died" || { ((h0 - h1 > 12 && ${f0:-0} - ${f1:-0} < 60)); }; then
            ./rd ck $r load bl >/dev/null; continue
        fi
        echo "hp $h0 -> $h1, boss $f0 -> $f1"
    done
}
# vj R X Z [N]: Ventus jump toward the world point (X, Z): jump, the whirl 6 frames in (+3.85 against +2.95 plain: the
# Depths' +3 ledges), ~900 MP a time
vj() {
    local d="pad($2 - px, pz - ($3))"
    ./rd play "$1" "{$d}*4 {$d | X}*6 {$d | C}*3 {$d}*${4:-45} .*30" | tail -1 | cut -c1-40
    ./rd eval "$1" map px py pz hp mp | sed 's/ *(0x.*//;s/.*= //' | tr '\n' ' '; echo " <- map px py pz hp mp"
}
# gl R X Z [K]: Ventus glide toward (X, Z): charge (175 frames), jump, let go in the air, one more whirl K frames later
# (that hover carries ~20 units on the level)
gl() {
    local d="pad($2 - px, pz - ($3))"
    ./rd play "$1" ".*600" --until "mp >= 2900" >/dev/null
    ./rd play "$1" "C*175 {$d | C | X}*14 {$d | C}*10 {$d}*${4:-50} {$d | C}*3 {$d}*60 .*30" | tail -1 | cut -c1-40
    ./rd eval "$1" map px py pz hp mp | sed 's/ *(0x.*//;s/.*= //' | tr '\n' ' '; echo " <- map px py pz hp mp"
}
# snipe R ADDR [LOSS [S]]: one foe (ADDR = first column of `rd map R actors`) killed by search, losing at most LOSS hp;
# Ignis selected (`1`), so `C` shoots from a distance
snipe() {
    local r=$1 A=$2 h m
    h=$(./rd eval $r hp | sed 's/.*= //;s/ .*//'); m=$(mapof $r)
    timeout 180 ./rd search $r --goal "f32($A+0xd8) <= 0" --avoid "hp < $(( ${h%.*} - ${3:-0} )) or map != $m" \
        --cell "(px // 2, py // 3, pz // 2, frame // 90, f32($A+0xd8) // 40)" --apply-best --time-limit ${4:-90} \
        --score "-f32($A+0xd8) - 4 * abs(hypot(px - f32($A+0x50), py - f32($A+0x54)) - 6)" \
        --actions "L*10" "R*10" "D*8" "U*8" "{L|X}*12 L*16" "{R|X}*12 R*16" "C*3 .*20" "L*3 C*3 .*20" "R*3 C*3 .*20" "Z .*7" "X*12 Z .*7" ".*30" \
        2>&1 | grep -E "found:|PENDING" | cut -c1-90
    ./rd eval $r level exp hp mp "f32($A+0xd8)" | sed 's/.*= //;s/ .*//' | tr '\n' ' '; echo " <- level exp hp mp foe-hp"
}
# kl R ADDR.. [-- LOSS 0 by default]: each foe (0xADDR = first column of `rd map R actors`) killed by repeated search stretches,
# losing at most ${LOSS:-0} hp a stretch (M420 / M480 / M470 die without any damage); PYMIN=0.9 SETTLE=30 on platforms
kl1() {
    local r=$1 A=$2 B="f32($2+0xd8)" P="pad(f32($2+0x50) - px, pz - f32($2+0x58))" b h m t0=$SECONDS
    while ((SECONDS - t0 < ${3:-100})); do
        b=$(./rd eval $r "$B" | sed 's/.*= //;s/ .*//'); h=$(./rd eval $r hp | sed 's/.*= //;s/ .*//'); m=$(mapof $r)
        [ "${b%.*}" -le 0 ] && break
        [ "$(./rd eval $r pl_locked | sed 's/.*= //;s/ .*//')" = 1 ] && break
        timeout 90 ./rd search $r --goal "$B <= $((${b%.*} > 200 ? ${b%.*} - 200 : 0))" \
            --avoid "py < ${PYMIN:--99} or hp < $((${h%.*} > ${LOSS:-0} ? ${h%.*} - ${LOSS:-0} : 1)) or map != $m" \
            --cell "(px // 2, py // 2, pz // 2, $B // 50, frame // 45)" --score "-$B + 4 * hp - hypot(px - f32($A+0x50), pz - f32($A+0x58))" \
            --apply-best --time-limit 30 --shorten-time 4 --settle ${SETTLE:-0} \
            --actions "{$P}*10" "(Z .*3)x5" "{$P}*4 (Z .*3)x6" "X*12 (Z .*3)x5" "{$P|X}*8 (Z .*3)x6" "C*3 .*20" "C*150 .*30" \
                      "L*12" "R*12" "U*12" "D*12" "{X}*12 {$P}*8" ".*16" >/dev/null 2>&1
        echo "$A $b -> $(./rd eval $r "$B" | sed 's/.*= //;s/ .*//') hp $h -> $(./rd eval $r hp | sed 's/.*= //;s/ .*//')"
        [ "$(./rd eval $r "$B >= $b and hp == $h" | sed 's/.*= //;s/ .*//')" = 1 ] && break
    done
}
kl() { local r=$1 a; shift; for a in "$@"; do ((SECONDS > ${MOBT:-150})) && break; kl1 $r $a; done; }
# mobs R: the addresses of the room's live hostile actors; kla R: kl on each (~2.5 min; call again while mobs lists any)
mobs() { ./rd map "$1" actors | awk '{ for (i = 4; i <= NF; i++) if ($i == "hostile" && $(i + 1) != "off" && $(i - 1) + 0 > 0) print "0x" $2 }'; }
kla() { local r=$1; SECONDS=0; kl $r $(mobs $r); ./rd eval $r map level exp hp gold | sed 's/.*= //;s/ .*//' | tr '\n' ' '; echo "<- map level exp hp gold; left: $(mobs $r | tr '\n' ' ')"; }
# corr R LV [ROUNDS]: the castle's East Corridors 1 <-> 2 (maps 161 / 162) as a farm without damage: cross to the other room by
# search (its spears), kl every foe, until level LV. ~1200 EXP a room at Lv 31; run it under tools/job (> 4 min a few rounds)
corr() {
    local r=$1 i j m bad=0
    for ((i = 0; i < ${3:-20}; i++)); do
        [ "$(./rd eval $r "level >= $2" | sed 's/.*= //;s/ .*//')" = 1 ] && break
        m=$(mapof $r)
        ./rd ck $r save corr >/dev/null
        if [ -n "$(mobs $r)" ]; then
            for j in 1 2; do [ -n "$(mobs $r)" ] && { MOBT=240; kla $r >/dev/null; }; done
        fi
        if [ $m = 161 ]; then cross $r 162 $(./rd eval $r hp | sed 's/.*= //;s/ .*//') 73 3 >/dev/null; else cross $r 161 $(./rd eval $r hp | sed 's/.*= //;s/ .*//') -3 0 >/dev/null; fi
        ./rd play $r ".*16" >/dev/null
        echo "round $i: $(./rd eval $r frame map level exp hp gold | sed 's/.*= //;s/ .*//' | tr '\n' ' ')"
        [ "$(mapof $r)" != $m ] && bad=0 || { ((++bad < 4)) || { echo "corr: no way out of $m"; break; }; }
    done
}
# leg R X Z [TOL]: onto the platform at (X, Z) over gaps (S_5009's trap floor), standing (py 1.075) after 30 idle frames,
# no damage; take the waypoints of `rd go R exit N --plan` one by one (26 of them cross S_5009)
leg() {
    local r=$1 x=$2 z=$3 m h P
    m=$(mapof $r); h=$(./rd eval $r hp | sed 's/.*= //;s/ .*//')
    P="pad($x - px, pz - ($z))"
    timeout 100 ./rd search $r --goal "hypot(px - ($x), pz - ($z)) < ${4:-1.8} and abs(py - 1.075) < 0.2" \
        --avoid "py < -2 or map != $m or hp < $h" --cell "(px // 1, pz // 1, py // 1)" --score "-hypot(px - ($x), pz - ($z))" \
        --apply-best --settle 30 --time-limit 50 --shorten-time 4 \
        --actions "{$P}*4" "{$P}*10" "{$P}*3 {$P | X}*12 {$P}*14" "{$P | X}*6 {$P}*18" "{$P | X}*14 {$P}*3 {$P | X}*12 {$P}*16" \
                  "{$P}*8 {$P | X}*14 {$P}*3 {$P | X}*12 {$P}*16" "D*5" "L*5" "R*5" "U*5" "DL*5" "UL*5" ".*16" 2>&1 | grep -E "found:|PENDING" | cut -c1-80
    ./rd eval $r map px py pz hp | sed 's/ *(0x.*//;s/.*= //' | tr '\n' ' '; echo " <- map px py pz hp  (leg $x $z)"
}
# bosshp R ADDR [LOSS [S]]: a boss that is not an actor (HP = f32(ADDR+0xd8), position +0x50 / +0x58; Gildias 0x300950f0):
# stretches of -300 by search (moves, C tackles, sword strings), each losing at most LOSS hp, for ~2 min; call again
bosshp() {
    local r=$1 A=$2 B="f32($2+0xd8)" P="pad(f32($2+0x50) - px, pz - f32($2+0x58))" t0=$SECONDS m b h
    m=$(mapof $r)
    while ((SECONDS - t0 < 110)); do
        b=$(./rd eval $r "$B" | tail -1 | sed 's/.*= //;s/ .*//'); h=$(./rd eval $r hp | tail -1 | sed 's/.*= //;s/ .*//')
        ((${b%.*} <= 0)) && break
        timeout 100 ./rd search $r --goal "$B <= $((${b%.*} > ${CHUNK:-300} ? ${b%.*} - ${CHUNK:-300} : 0))" \
            --avoid "hp < $((${h%.*} > ${3:-40} ? ${h%.*} - ${3:-40} : 1)) or map != $m" --cell "(px // 3, pz // 3, $B // 40, frame // 60)" \
            --score "-$B + ${HPW:-0} * hp" --apply-best --time-limit ${4:-50} --shorten-time 8 --settle ${SETTLE:-0} \
            --actions "{$P}*12" "{$P}*4 C*3 .*20" "{$P}*4 C*30 .*20" "{$P|X}*12 {$P}*8 C*3 .*20" "(Z .*3)x5" "X*12 (Z .*3)x5" \
                      "{$P|X}*8 (Z .*3)x6" "L*12" "R*12" "D*12" ".*30" ${BX[@]+"${BX[@]}"} >/dev/null 2>&1
        echo "boss $b -> $(./rd eval $r "$B" | tail -1 | sed 's/.*= //;s/ .*//') hp $h -> $(./rd eval $r hp | tail -1 | sed 's/.*= //;s/ .*//')"
        [ "$(./rd eval $r "$B >= $b" | tail -1 | sed 's/.*= //;s/ .*//')" = 1 ] && break
    done
}
# faleon R ADDR LOSS [S]: Death Faleon (kind 78, a colour = the one weapon that hurts him: 1 / 2 / 3 among the actions; V = boost
# when the gauge f32(0x5c5d18) is at 30000) by bosshp's stretches
faleon() {
    local P="pad(f32($2+0x50) - px, pz - f32($2+0x58))"
    BX=("1*2 .*2 {$P}*4 C*3 .*16" "2*2 .*2 {$P}*4 C*3 .*16" "3*2 .*2 {$P}*4 C*3 .*16" "1*2 .*2 {$P}*4 (Z .*3)x6" \
        "2*2 .*2 {$P}*4 (Z .*3)x6" "3*2 .*2 {$P}*4 (Z .*3)x6" "V*3 .*3 {$P}*4 (Z .*3)x6" "{X}*12 .*2 {$P | X}*12 {$P}*10 (Z .*3)x4" \
        "{X}*12 .*2 {X}*12 D*20" "U*12" "3*2 {$P}*4 C*60 .*10") bosshp "$@"
}
# greedy R ADDR [W [S [N]]]: N stretches for a boss phase where every way costs HP: no goal, the best path by W * hp - boss hp
# (W = the boss HP one of Adol's is worth) after S s of search, judged 20 idle frames on
greedy() {
    local r=$1 A=$2 B="f32($2+0xd8)" P="pad(f32($2+0x50) - px, pz - f32($2+0x58))" i b h
    for ((i = 0; i < ${5:-2}; i++)); do
        b=$(./rd eval $r "$B" | tail -1 | sed 's/.*= //;s/ .*//'); h=$(./rd eval $r hp | tail -1 | sed 's/.*= //;s/ .*//')
        ((${b%.*} <= 0 || ${h%.*} <= 0)) && break
        ./rd search $r --goal "$B <= 0" --avoid "hp <= 0 or map != $(mapof $r)" --cell "(px // 3, pz // 3, $B // 30, hp // 6, frame // 40)" \
            --score "${3:-6} * hp - $B" --settle 20 --apply-best --time-limit ${4:-60} --shorten-time 8 \
            --actions "1*2 .*2 {$P}*4 C*3 .*14" "2*2 .*2 {$P}*4 C*3 .*14" "3*2 .*2 {$P}*4 C*3 .*14" "1*2 .*2 {$P}*4 (Z .*3)x5" \
                "2*2 .*2 {$P}*4 (Z .*3)x5" "3*2 .*2 {$P}*4 (Z .*3)x5" "(Z .*3)x5" "V*3 .*3 {$P}*4 (Z .*3)x6" "{$P}*12" "L*10" "R*10" "U*10" "D*10" \
                "{X}*12 .*2 {$P | X}*12 {$P}*10 (Z .*3)x4" "{X}*12 .*2 {X}*12 L*20" "{X}*12 .*2 {X}*12 R*20" "{$P | X}*10 (Z .*3)x5" 2>&1 | grep -E "best score|PENDING" | cut -c1-60
        echo "boss $b -> $(./rd eval $r "$B" | tail -1 | sed 's/.*= //;s/ .*//') hp $h -> $(./rd eval $r hp | tail -1 | sed 's/.*= //;s/ .*//')"
    done
}
# dodge R N LOSS: N frames on, losing at most LOSS hp (walks and double jumps), by search
dodge() {
    local f h
    f=$(./rd eval $1 frame | tail -1 | sed 's/.*= //;s/ .*//'); h=$(./rd eval $1 hp | tail -1 | sed 's/.*= //;s/ .*//')
    ./rd search $1 --goal "frame >= $((f + $2))" --avoid "hp < $((${h%.*} > $3 ? ${h%.*} - $3 : 1))" --cell "(px // 3, pz // 3, py // 2, frame // 30)" \
        --score "frame + 20 * hp" --apply-best --min-score $((f + 40 + 20 * ${h%.*} - 20 * $3)) --time-limit 30 --shorten-time 3 \
        --actions ".*10" "L*12" "R*12" "U*12" "D*12" "UL*12" "UR*12" "DL*12" "DR*12" "{X}*12 .*2 {X}*12 L*24" "{X}*12 .*2 {X}*12 R*24" \
                  "{X}*12 .*2 {X}*12 U*24" "{X}*12 .*2 {X}*12 D*24" 2>&1 | grep -E "found:|PENDING" | cut -c1-60
}
# fight R ADDR FLOOR [ROUNDS]: a colour-changing boss (Death Faleon) by turns: one search for any damage (all three weapons,
# charged ones too; judged 20 frames on) losing at most `loss`, else a dodge (MP comes back meanwhile); `loss` grows while nothing
# is found. Stops with hp <= FLOOR; a line per turn
fight() {
    local r=$1 A=$2 B="f32($2+0xd8)" P="pad(f32($2+0x50) - px, pz - f32($2+0x58))" i b h b1 h1 loss=0 f0
    for ((i = 0; i < ${4:-30}; i++)); do
        b=$(./rd eval $r "$B" | tail -1 | sed 's/.*= //;s/ .*//'); h=$(./rd eval $r hp | tail -1 | sed 's/.*= //;s/ .*//')
        ((${b%.*} <= 0 || ${h%.*} <= $3)) && break
        ./rd ck $r save ft$((i % 6)) >/dev/null
        ./rd search $r --goal "$B <= $((${b%.*} > 90 ? ${b%.*} - 90 : 0))" --avoid "hp < $((${h%.*} > loss ? ${h%.*} - loss : 1)) or map != $(mapof $r)" \
            --cell "(px // 2, pz // 2, py // 2, $B // 25, mp // 600, frame // 60)" --score "-$B + 3 * hp + mp // 100" --settle 20 \
            --apply-best --time-limit 40 --shorten-time 5 --actions "{$P}*10" "{$P}*4 (Z .*3)x6" "X*12 (Z .*3)x5" "{$P|X}*8 (Z .*3)x6" \
            "1*2 .*2 {$P}*4 C*3 .*14" "2*2 .*2 {$P}*3 C*3 .*14" "3*2 .*2 {$P}*4 C*3 .*14" "1*2 {$P}*4 (Z .*3)x5" "2*2 {$P}*4 (Z .*3)x5" \
            "3*2 {$P}*4 (Z .*3)x5" "C*90 .*10" "C*170" "{$P|X}*8 {$P|C}*3 {$P}*16" "V*3 .*3 {$P}*4 (Z .*3)x6" ".*30" "L*12" "R*12" "U*12" "D*12" \
            "{X}*12 .*2 {$P | X}*12 {$P}*10 (Z .*3)x4" "{X}*12 .*4 {X}*12 L*16" >/dev/null 2>&1
        b1=$(./rd eval $r "$B" | tail -1 | sed 's/.*= //;s/ .*//')
        if [ "${b1%.*}" -ge "${b%.*}" ]; then
            f0=$(./rd eval $r frame | tail -1 | sed 's/.*= //;s/ .*//'); dodge $r 120 $loss >/dev/null
            [ "$(./rd eval $r frame | tail -1 | sed 's/.*= //;s/ .*//')" = "$f0" ] && dodge $r 90 45 >/dev/null   # (no clean way out: pay)
            loss=$((loss < 28 ? loss + 7 : 28))
        else
            loss=$((loss > 14 ? loss - 14 : 0))
        fi
        h1=$(./rd eval $r hp | tail -1 | sed 's/.*= //;s/ .*//')
        echo "turn $i: boss $b -> $b1 hp $h -> $h1 mp $(./rd eval $r mp | tail -1 | sed 's/.*= //;s/ .*//') frame $(./rd eval $r frame | tail -1 | sed 's/.*= //;s/ .*//')"
    done
}
# bs R POOL DMG LOSS [S]: one stretch of a boss fight by search: the boss (object pool POOL) -DMG hp, losing at most LOSS;
# macros: jump attacks at where it is now, moves, waits. Call it in its hover windows, again until it is dead
bs() {
    local r=$1 B="total($2, f32(o+0xd8), f32(o+0xd8) > 0)" dmg=$3 loss=$4 h b bx bz P
    h=$(./rd eval $r hp | sed 's/.*= //;s/ .*//'); b=$(./rd eval $r "$B" | sed 's/.*= //;s/ .*//')
    bx=$(./rd eval $r "f32(first($2, f32(o+0xd8) > 0)+0x50)" | sed 's/.*= //;s/ .*//')
    bz=$(./rd eval $r "f32(first($2, f32(o+0xd8) > 0)+0x58)" | sed 's/.*= //;s/ .*//')
    P="pad($bx - px, pz - ($bz))"
    ./rd search $r --goal "$B <= $((b > dmg ? b - dmg : 0))" --avoid "hp < $((h - loss > 1 ? h - loss : 1))" --score "-$B" \
        --cell "(px // 1, py // 2, frame // 30)" --apply-best --min-score -$((b - 30)) --time-limit ${5:-100} \
        --actions "{$P}*4 {$P | X}*8 (Z .*3)x6 .*8" "(Z .*3)x5" "X*12 (Z .*3)x6" "L*12" "R*12" ".*12" ".*60" \
                  "L*8 X*12 (Z .*3)x4" "R*8 X*12 (Z .*3)x4" "X*6 C*3 .*12" "{$P}*30" 2>&1 | grep -E "applied|PENDING" | cut -c1-60
    echo "boss $b -> $(./rd eval $r "$B" | sed 's/.*= //;s/ .*//')  hp $h -> $(./rd eval $r hp | sed 's/.*= //;s/ .*//')"
}
# vs R GOAL X Y [L|R] [T]   double jump + Ventus whirl by search (Ventus selected, `2`): until GOAL, scored toward (X, Y =
#                  Adol's height). Crosses the mine's ~10-unit gaps; a whirl costs ~900 of 3000 MP
vs() {
    local d=${5:-L}
    ./rd search "$1" --goal "$2" --avoid "map != $(mapof "$1") or hp < 20" --cell "(px // 1, py // 2)" \
        --score "-hypot(px - ($3), py - ($4))" --settle 30 --time-limit ${6:-80} --apply-best \
        --actions "$d*10" "{$d|X}*12 $d*8" "{$d|X}*12 $d*4 {$d|X}*12 $d*12" "{$d|X}*12 $d*4 {$d|X}*12 $d*2 {$d|C}*3 $d*30" \
                  "{X}*12 .*2 {X}*12 .*2 {C}*3 $d*24" ".*20" 2>&1 | grep -E "found:|PENDING|holds" | cut -c1-100
    ./rd eval "$1" map px py hp mp | sed 's/ *(0x.*//;s/.*= //' | tr '\n' ' '; echo " <- map px py hp mp"
}
# wps R LOSS X,Z,Y ..   a climb past foes by search, waypoint by waypoint (`rd go R exit N --plan` prints them), losing at most
#                      LOSS hp a leg, never leaving the map; stops at the first leg it cannot reach (double jumps in the actions)
wps() {
    local r=$1 loss=$2 m w h x z y d a out py
    shift 2
    m=$(mapof "$r")
    for w in "$@"; do
        IFS=, read -r x z y <<<"$w"
        h=$(./rd eval "$r" hp | sed 's/.*= //;s/ .*//')
        py=$(./rd eval "$r" py | sed 's/.*= //;s/ .*//')
        a=()
        for d in L R U D UL UR DL DR; do a+=("$d*8" "{$d|X}*12 $d*16" "{$d|X}*12 $d*4 {$d|X}*12 $d*16" "{X}*12 .*4 {X}*12 $d*24"); done
        out=$(timeout 100 ./rd search "$r" --goal "hypot(px - ($x), pz - ($z)) < 2.2 and abs(py - ($y) - 1.075) < 1.8" \
            --avoid "hp < $((h - loss > 1 ? h - loss : 1)) or py < min($py, $y) - 3 or map != $m" --cell "(px // 1.5, pz // 1.5, py // 2)" \
            --score "-(abs(px - ($x)) + abs(pz - ($z)) + abs(py - ($y) - 1.075) * 2)" --settle 16 --time-limit 50 --shorten-time 3 \
            --apply-best --actions "${a[@]}" ".*16" 2>&1)
        echo "$w: $(echo "$out" | grep -oE 'found: false|goal holds|PENDING' | head -1) $(./rd eval "$r" hp px py pz | sed 's/.*= //;s/ .*//' | tr '\n' ' ')"
        echo "$out" | grep -q 'goal holds' || break
    done
}
# gom R : the room's live GoMeshes, one a line: address, model, x y z (moving platforms, cogs, buckets)
gom() {
    local r=$1 n i a base
    base=$(./rd eval $r "u32(0x58eb40+12*0x24+8)" | tail -1 | sed 's/.*= //;s/ .*//')
    n=$(./rd eval $r "u32(0x58eb40+12*0x24+0xc)" | tail -1 | sed 's/.*= //;s/ .*//')
    local ex=()
    for ((i = 0; i < n; i++)); do ex+=("u32($base+4*$i)"); done
    for a in $(./rd eval $r "${ex[@]}" | grep -oE '= [0-9]+ ' | grep -oE '[0-9]+'); do
        echo "$a $(./rd eval $r "str($a+0x20c)" "f32($a+0x190)" "f32($a+0x194)" "f32($a+0x198)" | sed 's/.*= //;s/ *(0x.*//' | tr '\n' ' ')"
    done
}
# gs R X Z Y [T [LOSS]]: onto the platform at (X, Z) with its top at Y, standing 24 idle frames later (double jumps, the Ventus
# whirl; PYMIN = never below this height)
gs() {
    local r=$1 x=$2 z=$3 y=$4 h m d a
    m=$(mapof $r); h=$(./rd eval $r hp | sed 's/.*= //;s/ .*//')
    a=()
    for d in L R U D UL UR DL DR; do a+=("$d*8" "{$d|X}*12 $d*16" "{$d|X}*12 $d*4 {$d|X}*12 $d*16" "{$d|X}*12 $d*4 {$d|X}*12 $d*4 {$d|C}*3 $d*30" "{X}*12 .*4 {X}*12 $d*24"); done
    timeout 200 ./rd search $r --goal "map == $m and hypot(px - ($x), pz - ($z)) < ${TOL:-2.0} and abs(py - ($y) - 1.075) < 0.4" \
        --avoid "hp < $((h - ${6:-40} > 1 ? h - ${6:-40} : 1)) or map != $m or py < ${PYMIN:--99}" --cell "(px // 1.5, pz // 1.5, py // 2, mp // 900)" \
        --score "-(hypot(px - ($x), pz - ($z)) + abs(py - ($y) - 1.075) * 2)" --settle 24 --time-limit ${5:-90} --shorten-time 4 \
        --apply-best --actions "${a[@]}" ".*30" 2>&1 | grep -E "found:|PENDING|bad expression" | cut -c1-90
    ./rd eval $r map px py pz hp mp | sed 's/ *(0x.*//;s/.*= //' | tr '\n' ' '; echo " <- map px py pz hp mp (target $x $z $y)"
}
# zir R ADDR [LOSS [CHUNK [S]]]: one search stretch on a boss that only takes hits from behind (Zirduros, kind 79: its facing
# f32(ADDR+0x42c)): boss hp -CHUNK losing at most LOSS; V boost among the actions
zir() {
    local r=$1 A=$2 loss=${3:-30} chunk=${4:-150} b h B bx bz Y P Q BH
    B="f32($A+0xd8)"; bx="f32($A+0x50)"; bz="f32($A+0x58)"; Y="f32($A+0x42c)"
    P="pad($bx - px, pz - $bz)"
    Q="pad($bx - 3.5 * cos($Y) - px, pz - ($bz - 3.5 * sin($Y)))"
    BH="(cos(atan2(pz - $bz, px - $bx) - $Y) < -0.6)"
    b=$(./rd eval $r "$B" | tail -1 | sed 's/.*= //;s/ .*//'); h=$(./rd eval $r hp | tail -1 | sed 's/.*= //;s/ .*//')
    ./rd search $r --goal "$B <= $((${b%.*} > chunk ? ${b%.*} - chunk : 0))" \
        --avoid "hp < $((${h%.*} > loss ? ${h%.*} - loss : 1)) or map != $(mapof $r)" \
        --cell "(px // 2, pz // 2, py // 2, $B // 40, frame // 45, $BH)" --score "-$B + 3 * hp + 30 * $BH" \
        --settle 16 --apply-best --time-limit ${5:-60} --shorten-time 6 \
        --actions "{$Q}*10" "{$Q}*20" "{$P}*4 (Z .*3)x6" "{$Q}*8 {$P}*2 (Z .*3)x5" "(Z .*3)x6" \
            "{$P|X}*12 .*2 {$P|X}*12 {$P}*8 (Z .*3)x3" "{$P|X}*12 {$P}*8 (Z .*3)x5" "{$Q|X}*12 .*2 {$Q|X}*12 {$Q}*16" \
            "{X}*12 .*2 {$P|X}*12 {$P}*14 (Z .*3)x4" "L*10" "R*10" "U*10" "D*10" ".*16" "V*3 .*3 {$P}*4 (Z .*3)x8" 2>&1 \
        | grep -E "found:|best score|PENDING|applied NOTHING|rror" | cut -c1-90
    echo "boss $b -> $(./rd eval $r "$B" | tail -1 | sed 's/.*= //;s/ .*//') hp $h -> $(./rd eval $r hp | tail -1 | sed 's/.*= //;s/ .*//')"
}
# up R GOAL SCORE CELL [T [LOSS [PYMIN]]]: a climb by search among moving platforms: your own GOAL and SCORE, CELL = what else
# tells states apart (a platform's f32(OBJ+0x194) // 1, mp // 900); double jumps and whirls; holds SETTLE (60) idle frames
up() {
    local r=$1 goal=$2 score=$3 cell=$4 T=${5:-100} L=${6:-40} PM=${7:--99} h a d m
    h=$(./rd eval $r hp | sed 's/.*= //;s/ .*//'); m=$(mapof $r)
    a=()
    for d in L R U D UL UR DL DR; do a+=("$d*8" "{$d|X}*12 $d*16" "{$d|X}*12 $d*4 {$d|X}*12 $d*16" "{$d|X}*12 $d*4 {$d|X}*12 $d*4 {$d|C}*3 $d*30" "{X}*12 .*4 {X}*12 $d*24"); done
    ./rd search $r --goal "$goal" --avoid "hp < $((h - L > 1 ? h - L : 1)) or map != $m or py < $PM" \
        --cell "(px // 1.5, pz // 1.5, py // 2, $cell)" --score "$score" --settle ${SETTLE:-60} --time-limit $T --shorten-time 4 \
        --apply-best --actions "${a[@]}" ".*30" ".*60" 2>&1 | grep -E "found:|PENDING|bad expression|WARN|rror" | cut -c1-110
    ./rd eval $r map px py pz hp mp | sed 's/ *(0x.*//;s/.*= //' | tr '\n' ' '; echo " <- map px py pz hp mp"
}
# lev R N LEVEL    the Dark Shrine's level farm: map 214's two M850 (Lv 48) by its stair to 224, N rounds of kill both (kl1, no damage) → 224 →
#                  back (they stand again; the combo outlives the doors: x 2 EXP), until LEVEL. A kill's EXP halves per level above theirs
lev() {
    local r=$1 n=$2 want=$3 i k m p l=0
    for ((i = 0; i < n; i++)); do
        [ "$(mapof $r)" = 224 ] && FIGHT=0 to $r 214 >/dev/null
        [ "$(mapof $r)" = 214 ] || { echo "lev: in map $(mapof $r)"; return 1; }
        m=$(./rd eval $r hp | sed 's/.*= //;s/ .*//')
        ./rd play $r "1*2 .*4" >/dev/null
        ((l)) || way $r 214 0 ${LEVZ:-96} $m 25 >/dev/null
        for k in 1 2 3 4 5 6; do
            p=$(./rd map $r actors | awk '$3 == 171 && /M850/ { for (j = 1; j <= NF; j++) if ($j ~ /\)$/) { if ($(j + 1) > 0) print $2; break } }' | head -1)
            [ -n "$p" ] || break
            LOSS=$((k > 3 ? 60 : 0)) SETTLE=0 kl1 $r 0x$p 60 | tail -1
        done
        ./rd eval $r level exp hp "u32(0x5c5d0c)" frame | sed 's/ *(0x.*//;s/.*= //' | tr '\n' ' '; echo "<- $i $(date +%T) level exp hp combo frame"
        [ "$(./rd eval $r "level >= $want" | sed 's/.*= //;s/ .*//')" = 1 ] && break
        FIGHT=0 to $r 224 | tail -1
    done
}
# visit R M [BACK]  into map M, every npc there talked to once (companions left out), then to map BACK
visit() {
    local r=$1 m=$2 n
    to $r $m | tail -1; [ "$(mapof $r)" = $m ] || return 1
    for n in $(./rd map $r actors | awk '$1 ~ /^[0-9]+$/ && $3 != 87 && $3 != 13 && /npc +84/ { print $1 }'); do
        echo "-- $m: $n"; tk $r $n | cut -c1-110 | grep -v "^  fr\|talking\|earlier rows"
        [ "$(mapof $r)" = $m ] || return 1
    done
    [ -z "$3" ] || to $r $3 | tail -1
}
# ending R   from Galbalan's death (map 229) to the title: the scenes in 228, down the stair to Chester, home, every goodbye in the town, the town road
#            (no way back: the harbour, the credits). Stops before the road with WAIT=1
ending() {
    local r=$1 n m
    ./rd play $r ".*1500" --until "map == 228" | tail -1 | cut -c1-60; ROWS=2 adv $r
    ./rd walk $r 0 5 --n 400 --off-ledge --until "pl_locked" | tail -1 | cut -c1-60; ROWS=2 adv $r
    [ "$(mapof $r)" = 34 ] || { echo "ending: in map $(mapof $r)"; return 1; }
    [ "$(./rd eval $r pl_locked | sed 's/.*= //;s/ .*//')" = 1 ] && ROWS=2 adv $r
    bye $r && [ -z "$WAIT" ] && { to $r 36; ROWS=4 adv $r; }
}
# bye R      the goodbyes: everybody in the town's street, then the houses
bye() {
    local r=$1 n
    for n in 6 8 13 11 12 15 7 10 9 3 5 4; do [ "$(mapof $r)" = 34 ] || return 1; tk $r $n | grep "text:\|wdlg" | cut -c1-90; done
    for n in 30 31 32 28 20; do visit $r $n 34 | grep "text:\|--\|to:" | cut -c1-90; done
    armory $r >/dev/null; ./rd play $r ".*20" >/dev/null; [ "$(mapof $r)" = 24 ] && visit $r 24 34 | grep "text:\|--" | cut -c1-90
    [ "$(mapof $r)" = 34 ]
}
