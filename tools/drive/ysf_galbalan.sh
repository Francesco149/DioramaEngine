# Galbalan (leg-44) helpers, sourced after tools/drive/ysf.sh with DE_ED=ysf; what works and what not: docs/game-ysf/bosses.md §15.
# lp/p1s/p2s = search loops; bot2 (phase 1) / bot3 (phase 2) = candidates from a checkpoint, the first unhurt one kept. None has finished the fight.
# `touch $GAL_STOP-RUN` ends a bot cleanly (a job stop leaves a half-tried candidate applied: reload a checkpoint after it).
GAL_STOP=${GAL_STOP:-${DIORAMA_EPHE:-/mnt/ephemeral/diorama-engine}/ysf-rd/stop}
# gal R LOSS CHUNK [N] [T]: Galbalan stretches: boss -CHUNK losing at most LOSS hp
val() { ./rd eval $1 "$2" | tail -1 | sed 's/.*= //;s/ .*//'; }
A=0x20017eb0
P1=(--actions "1*2 .*2 C*3 .*14" "1*2 .*2 U*3 C*3 .*14" "1*2 .*2 L*3 C*3 .*14" "1*2 .*2 R*3 C*3 .*14" "1*2 C*175 {C}*8 .*3 .*20" "1*2 C*175 {C|X}*14 {C}*8 .*30"
    "1*2 .*2 {X}*12 .*4 C*3 .*16" "1*2 .*2 {X}*12 .*2 {X}*12 .*4 C*3 .*14" "{X}*12 .*2 {X|U}*12 {U}*16" "{X}*12 .*2 {X|L}*12 {L}*16" "{X}*12 .*2 {X|R}*12 {R}*16" "{X}*12 .*2 {X|D}*12 {D}*16"
    "L*8" "R*8" "U*8" "D*8" "L*16" "R*16" ".*16" ".*40")
P2=(--actions "L*8" "R*8" "D*8" "U*8" "L*16" "R*16" ".*8" ".*30" "(Z .*3)x5" "{X}*12 (Z .*3)x4" "{X}*12 .*2 {X}*12 (Z .*3)x4" "{X|U}*12 {U}*6 (Z .*3)x3"
    "{X|L}*12 {L}*6 (Z .*3)x3" "{X|R}*12 {R}*6 (Z .*3)x3" "{X}*12 .*2 {X}*12 .*4 {D|Z}*3 .*20" "{X}*12 .*2 {X|U}*12 {U}*8 (Z .*3)x3"
    "1*2 .*2 C*3 .*10" "1*2 .*2 {X}*12 .*2 {X}*12 .*4 C*3 .*14")
# back R N: rewind N frames
back() { ./rd rewind $1 --to $(( $(val $1 frame) - $2 )) --yes >/dev/null; echo "back to $(val $1 frame) boss $(val $1 "f32($A+0xd8)") hp $(val $1 hp) st $(val $1 "s32($A+0x46c)") gauge $(val $1 'f32(0x5c5d18)') mp $(val $1 mp)"; }
# dc R F HPMIN: dodge the body's charge until frame F
dc() {
    ./rd search $1 --goal "frame >= $2 and hp >= $3" --avoid "hp < $3 or map != 229" --cell "(px // 1, pz // 1, py // 1, frame // 10)" --score "frame + hp * 10" \
        --apply-best --time-limit ${4:-60} --settle 0 --no-shorten --actions ".*6" "L*8" "R*8" "D*8" "U*8" "DL*8" "DR*8" "{X}*12 .*2 {X}*12" "{X}*12 L*12" "{X}*12 R*12" \
        "3*2 .*2 C*3 .*5" "C*3 .*5" "C*30 .*4" 2>&1 | grep -E "found:|PENDING" | cut -c1-80
    echo "dc: hp $(val $1 hp) frame $(val $1 frame) st $(val $1 "s32($A+0x46c)") px $(val $1 px) pz $(val $1 pz) mp $(val $1 mp)"
}
# probe R HPMIN F: can frame F be reached unhurt at all (nothing applied): a doomed state costs 10 s, not three searches
probe() {
    ./rd search $1 --goal "frame >= $3" --avoid "hp < $2 or map != 229" --cell "(px // 2, pz // 2, py // 2, frame // 10)" --time-limit 8 --no-shorten \
        --actions "L*8" "R*8" "U*8" "D*8" ".*8" "{X}*12 .*2 {X}*12" "{X}*12 L*12" "{X}*12 R*12" 2>&1 | grep -q "found: true"
}
# lp R GOAL CHUNK LOSS ROUNDS [PRE]: search -> no progress -> rewind further -> search again, checkpoint on progress
# stops at act 2 or boss <= GOAL. FN = the search (ph by default), T = its time limit
lp() {
    local r=$1 goal=$2 chunk=$3 loss=$4 n=$5 pre=${6:-L} i b h f f2 b2 h2 k=0 a
    local fm=0 bm=999999
    local f0=${FL:-0}
    local back_=(12 24 40 70 120 200 300)
    for ((i = 0; i < n; i++)); do
        b=$(val $r "f32($A+0xd8)"); b=${b%.*}; h=$(val $r hp); h=${h%.*}; f=$(val $r frame); a=$(val $r "u32($A+0x468)")
        ((h <= 0)) && { back $r 200; continue; }
        ((a == 2 && ${ANYACT:-0} == 0)) && { echo "LP ACT2 hp $h boss $b frame $f"; ./rd ck $r save ${pre}act2 >/dev/null; break; }
        ((b <= goal)) && { echo "LP GOAL hp $h boss $b frame $f"; break; }
        if probe $r $((h - loss > 1 ? h - loss : 1)) $((f + ${PF:-40})); then
            ${FN:-ph} $r $((b - chunk > goal ? b - chunk : goal)) $((h - loss > 1 ? h - loss : 1)) ${T:-60} >/dev/null
        fi
        f2=$(val $r frame); b2=$(val $r "f32($A+0xd8)"); b2=${b2%.*}; h2=$(val $r hp); h2=${h2%.*}
        echo "LP $i frame $f -> $f2 boss $b -> $b2 hp $h -> $h2 act $(val $r "u32($A+0x468)") st $(val $r "s32($A+0x46c)") k $k"
        if ((f2 - f < 8 || h2 <= 0)); then
            local d=${back_[$k]}; ((f2 - d < f0)) && d=$((f2 - f0)); ((d > 0)) && back $r $d; ((k < 6)) && k=$((k + 1))
        else
            ./rd ck $r save $pre$i >/dev/null; ((b2 < bm || f2 > fm + 90)) && k=0
            ((b2 < bm)) && bm=$b2; ((f2 > fm)) && fm=$f2
        fi
    done
    echo "LP END frame $(val $r frame) boss $(val $r "f32($A+0xd8)") hp $(val $r hp) act $(val $r "u32($A+0x468)") st $(val $r "s32($A+0x46c)")"
}
# sf R GOAL AVOIDHP T [SETTLE]: search, apply only a FOUND path, then give back the last GB (24) frames when they held no damage,
# so the run never stands where no continuation is known
sf() {
    local r=$1 g=$2 hpm=$3 t=$4 f b e
    f=$(val $r frame)
    ./rd search $r --goal "$g" --avoid "hp < $hpm or map != 229" --cell "(px // 3, pz // 3, py // 2, f32($A+0xd8) // 60, mp // 500, frame // 20, s32($A+0x46c), s32($A+0x370))" \
        --score "-f32($A+0xd8) + 4 * hp + mp // 100 + min(frame, $((f + 300))) // 5 + ${SC:-0}" --apply -j ${J:-1} --time-limit $t --settle ${ST:-0} --no-shorten \
        "${ACTS[@]}" 2>&1 | grep -E "found:|PENDING" | cut -c1-80
    e=$(val $r frame)
    ((e - f <= ${GB:-24} + 6)) && return
    b=$(val $r "f32($A+0xd8)")
    [ "$(./rd eval $r "f32($A+0xd8)" --at-frame $((e - ${GB:-24})) | tail -1 | sed 's/.*= //;s/ .*//')" = "$b" ] && back $r ${GB:-24} >/dev/null
}
# p1s R BGOAL HPMIN T: phase 1 by step. step 0: reach the ball (motion 9), then fire into it (-> step 1). step 1: keep firing
p1s() {
    local f st s0 b g f2; f=$(val $1 frame); st=$(val $1 "s32($A+0x46c)"); s0=$(val $1 "s32($A+0x370)"); b=$(val $1 "f32($A+0xd8)"); b=${b%.*}
    if ((st == 1)); then g="f32($A+0xd8) <= $((b - ${PER:-100})) and frame >= $((f + ${W:-50}))"
    elif ((s0 == 9)); then g="s32($A+0x46c) == 1 and frame >= $((f + 40))"
    else g="(s32($A+0x370) == 9 and frame >= $((f + 40))) or frame >= $((f + 150))"; fi
    local SC="0"
    local t=$4 fb="frame >= $((f + 100))"
    ACTS=("${P1[@]}" "(1*2 .*2 U*3 C*3 .*20)x3" "1*2 .*2 {X}*12 .*2 {X}*12 .*16 U*3 C*3 .*14")
    ((st == 0 && s0 == 9)) && { SC="25 * min(py, 9) - 4 * abs(px) + 3 * pz"; t=${TB:-90}; fb="frame >= $((f + 150))"; g="s32($A+0x46c) == 1"
        ACTS=(--actions "1*2 .*2 U*3 C*3 .*14" "1*2 .*2 {X}*12 .*2 {X}*12 .*4 U*3 C*3 .*20" "1*2 .*2 {X}*12 .*4 U*3 C*3 .*16" "1*2 .*2 {X}*12 .*2 {X}*12 .*16 U*3 C*3 .*14" "{X}*12 .*2 {X|U}*12 {U}*16"
            "{X}*12 .*2 {X|L}*12 {L}*16" "{X}*12 .*2 {X|R}*12 {R}*16" "L*16" "R*16" "U*16" "D*16" ".*16" ".*40"); }
    sf $1 "$g" $3 $t
    f2=$(val $1 frame)
    ((f2 - f < 8 && st == 1)) && sf $1 "f32($A+0xd8) <= $((b - 60)) and frame >= $((f + ${W:-50}))" $3 $4
    f2=$(val $1 frame)
    ((f2 - f < 8)) && sf $1 "$fb" $3 $4
    f2=$(val $1 frame)
    ((f2 - f < 8)) && sf $1 "frame >= $((f + 60))" $3 $4
}
# p2s R BGOAL HPMIN T: phase 2 by step, HP kept. 2 = the hands, 3 = fade and charge (dodge to step 4), 4 = the body, else wait
p2s() {
    local f st b g f2; f=$(val $1 frame); st=$(val $1 "s32($A+0x46c)"); b=$(val $1 "f32($A+0xd8)"); b=${b%.*}
    if ((st == 2)); then g="(f32($A+0xd8) <= $((b - ${PER:-60})) or s32($A+0x46c) == 3 or u32($A+0x468) == 2) and frame >= $((f + ${W:-50}))"
    elif ((st == 3)); then g="(s32($A+0x46c) == 4 or u32($A+0x468) == 2) and frame >= $((f + 40))"
    elif ((st == 4)); then g="(f32($A+0xd8) <= $((b - ${PER:-60})) or s32($A+0x46c) != 4 or u32($A+0x468) == 2) and frame >= $((f + ${W:-50}))"
    else g="(s32($A+0x46c) == 2 and frame >= $((f + 40))) or frame >= $((f + 150))"; fi
    local SC="0" h="u32($A+0x830+4*29)" k="u32($A+0x830+4*32)"
    ((st == 2)) && SC="-15 * min(hypot(px - f32($h+0x50), pz - f32($h+0x58)), hypot(px - f32($k+0x50), pz - f32($k+0x58)))"
    ((st == 4)) && SC="-8 * hypot(px - f32($A+0x50), pz - f32($A+0x58))"
    ACTS=("${P2[@]}"); sf $1 "$g" $3 $4
    f2=$(val $1 frame)
    ((f2 - f < 8)) && sf $1 "frame >= $((f + 100))" $3 $4
}
# bot1 R N: phase 1 scripted (no search): open -> under the forehead (0, 11.3) and fire; ball (motion 9) -> (0, 8), double jump, fire;
# a hit = load and try dodges, then a survival search. Stops at boss < 4000 / act 1
st_() { ./rd eval $1 "f32($A+0xd8)" hp frame "s32($A+0x46c)" "s32($A+0x370)" "u32($A+0x468)" px pz mp 2>&1 | grep ' = ' | sed 's/.*= //;s/ .*//;s/\..*//' | tr '\n' ' '; }
pl() { ./rd play $1 "$2" --avoid "hp < $3" >/dev/null 2>&1; local h; h=$(val $1 hp); ((${h%.*} >= $3)); }
# bot2 R N: phase 1 by trial: from each checkpoint the candidates in turn; taken = the first with damage and no hit, else the first with no hit.
# none = back 3 steps and the order turned round
S1="1*2 .*2 U*3 C*3 .*22"
cand() { local r=$1 c=$2 h=$3 w; if [[ $c == W*\;* ]]; then w=${c%%;*}; w=${w#W}; c=${c#*;}; ./rd walk $r ${w%,*} ${w#*,} --n 60 >/dev/null 2>&1; fi; pl $r "$c" $h; }
bot2() {
    local r=$1 n=$2 i b h f st s0 act px pz mp c got safe cs k=0 dooms=0 best=999999
    local DG=(".*24" "L*30" "R*30" "X*12 .*2 X*12 .*24" "D*30" "U*30" "X*12 .*2 X*12 L*24" "X*12 .*2 X*12 R*24" "L*12 D*24" "R*12 D*24")
    for ((i = 0; i < n; i++)); do
        [[ -e $GAL_STOP-$r ]] && { echo "BOT stopped"; break; }
        read -r b h f st s0 act px pz mp <<<"$(st_ $r)"
        ((act != 0 || b < 4000)) && { echo "BOT END act $act boss $b hp $h frame $f"; break; }
        ./rd ck $r save b$((k % 8)) >/dev/null
        if ((st == 1 && (px > 1 || px < -1 || pz < 8))); then
            ACTS=(--actions "L*8" "R*8" "U*8" "D*8" "L*20" "R*20" "U*20" "D*20" ".*12" "{X}*12 .*2 {X}*12 L*20" "{X}*12 .*2 {X}*12 R*20" "{X}*12 .*2 {X}*12 U*20")
            sf $r "abs(px) < 1.2 and pz > 8 and frame >= $((f + 30))" $h 12 >/dev/null
            [ "$(val $r frame)" != "$f" ] && { echo "BOT $i home f $f px $px pz $pz $(date +%T)"; k=$((k + 1)); continue; }
        fi
        if ((st == 1 && mp < 600)); then cs=(".*45" "${DG[@]}")
        elif ((st == 1)); then
            cs=("W0,11.3;$S1" "W0,8;$S1" "$S1" "L*16 $S1" "R*16 $S1" "X*12 .*2 U*3 C*3 .*30" "X*12 .*2 X*12 .*4 U*3 C*3 .*30" "W1.5,9;$S1" "W-1.5,9;$S1" "D*16 $S1" "${DG[@]}")
        elif ((s0 == 9 && mp >= 300)); then
            cs=("W0,8;1*2 .*2 X*12 .*2 X*12 .*16 U*3 C*3 .*44" "W0,8;1*2 .*2 X*12 .*2 X*12 .*10 U*3 C*3 .*44" "W0,9;1*2 .*2 X*12 .*2 X*12 .*22 U*3 C*3 .*44" "W0,11;1*2 .*2 X*12 .*2 X*12 .*16 U*3 C*3 .*44" "W0,6;1*2 .*2 X*12 .*2 X*12 .*13 U*3 C*3 .*44" "${DG[@]}")
        else cs=(".*24" "${DG[@]}"); fi
        if ((st != 1 && s0 == 9 && mp >= 300)); then local J5=("${cs[@]:0:5}"); cs=("${J5[@]:$((i % 5))}" "${J5[@]:0:$((i % 5))}" "${DG[@]}"); fi
        ((dooms)) && mapfile -t cs < <(printf '%s\n' "${cs[@]}" | shuf)
        got= safe= tried=0
        for c in "${cs[@]}"; do
            ./rd ck $r load b$((k % 8)) >/dev/null
            if cand $r "$c" $h; then
                local b2; b2=$(val $r "f32($A+0xd8)"); b2=${b2%.*}
                got=1; break
                [[ -z $safe ]] && safe=$c
                ((++tried >= ${MT:-3})) && break
            fi
        done
        if [[ -z $got ]]; then
            if [[ -n $safe ]]; then ./rd ck $r load b$((k % 8)) >/dev/null; cand $r "$safe" $h
            else
                ./rd ck $r load b$((k % 8)) >/dev/null
                ACTS=("${P1[@]}"); sf $r "frame >= $((f + 70))" $h 30 >/dev/null
                if [ "$(val $r frame)" != "$f" ]; then k=$((k + 1)); echo "BOT $i searched out f $f -> $(val $r frame) $(date +%T)"; continue; fi
                ((dooms++)); k=$((k > 3 ? k - 3 : 0))
                if ((dooms % 5 == 0)); then back $r $((dooms * 20)) >/dev/null; k=0; else ./rd ck $r load b$((k % 8)) >/dev/null; fi
                echo "BOT doomed at $f ($dooms)"; continue
            fi
        fi
        k=$((k + 1))
        echo "BOT $i f $f boss $b hp $h st $st s0 $s0 mp $mp px $px pz $pz tried $tried dooms $dooms $(date +%T)"
    done
}
# bot3 R N: phase 2 (act 1) by trial. A hand low on or beside the platform -> walk to its inner side and slash; step 4 -> at the body; else keep alive near (0, 6)
hands_at() { local r=$1 p e=(); for p in 29 32; do e+=("f32(u32($A+0x830+4*$p)+0x50)" "f32(u32($A+0x830+4*$p)+0x54)" "f32(u32($A+0x830+4*$p)+0x58)"); done
    ./rd eval $r "${e[@]}" "f32($A+0x50)" "f32($A+0x58)" 2>&1 | grep ' = ' | sed 's/.*= //;s/ .*//' | tr '\n' ' '; }
bot3() {
    local r=$1 n=$2 i b h f st s0 act px pz mp c got safe cs k=0 dooms=0 H a b2 best
    local DG=(".*24" "L*30" "R*30" "U*30" "D*30" "X*12 .*2 X*12 .*24" "X*12 .*2 X*12 L*24" "X*12 .*2 X*12 R*24" "X*12 .*2 X*12 U*24" "X*12 .*2 X*12 D*24" "L*12 D*24" "R*12 D*24")
    for ((i = 0; i < n; i++)); do
        [[ -e $GAL_STOP-$r ]] && { echo "BOT stopped"; break; }
        read -r b h f st s0 act px pz mp <<<"$(st_ $r)"
        ((h <= 0)) && { echo "BOT dead"; break; }
        ((act != 1 && act != 0)) && { echo "BOT END act $act boss $b hp $h frame $f"; ./rd ck $r save act2 >/dev/null; break; }
        ./rd ck $r save b$((k % 8)) >/dev/null
        cs=()
        if ((st == 2)); then
            read -r -a H <<<"$(hands_at $r)"
            while read -r c; do [[ -n $c ]] && cs+=("$c"); done < <(python3 -I -c '
import sys
v=[float(x) for x in sys.argv[1:7]]
for j in (0,3):
    x,y,z=v[j:j+3]
    if y>2.6 or abs(x)>11.6 or z<-2.5 or z>12.8: continue
    s=1 if x>0 else -1
    d="R" if s>0 else "L"
    for off in (1.8,2.8):
        tx=max(-8.2,min(8.2,x-s*off)); tz=max(-1.2,min(11.2,z))
        print("W%.2f,%.2f;%s*2 .*2 (Z .*3)x5"%(tx,tz,d))
        print("W%.2f,%.2f;%s*2 .*2 X*12 (Z .*3)x4"%(tx,tz,d))
' "${H[@]:0:6}")
        elif ((st == 4)); then
            read -r -a H <<<"$(hands_at $r)"
            local bx=${H[6]%.*} bz=${H[7]%.*}
            ((bx > 7)) && bx=7; ((bx < -7)) && bx=-7
            cs=("W$bx,11;U*2 .*2 (Z .*3)x5" "W$bx,11;U*2 .*2 X*12 (Z .*3)x4" "W$bx,9;U*2 .*2 X*12 .*2 X*12 (Z .*3)x4" "1*2 .*2 U*3 C*3 .*22" "1*2 .*2 X*12 .*4 U*3 C*3 .*22" "W0,6;(Z .*3)x5")
        fi
        local na=${#cs[@]}
        cs+=("${DG[@]}")
        ((dooms)) && mapfile -t cs < <(printf '%s\n' "${cs[@]}" | shuf)
        got= safe= best=
        local j=0
        for c in "${cs[@]}"; do
            ./rd ck $r load b$((k % 8)) >/dev/null
            if cand $r "$c" $h; then
                b2=$(val $r "f32($A+0xd8)"); b2=${b2%.*}
                ((b2 < b || $(val $r "s32($A+0x46c)") != st || na == 0 || (st != 2 && st != 4))) && { got=1; break; }
                [[ -z $safe ]] && safe=$c
                ((++j >= na + 1)) && break
            fi
        done
        if [[ -z $got ]]; then
            if [[ -n $safe ]]; then ./rd ck $r load b$((k % 8)) >/dev/null; cand $r "$safe" $h
            else
                ./rd ck $r load b$((k % 8)) >/dev/null
                ACTS=("${P1[@]}"); sf $r "frame >= $((f + 70))" $h 30 >/dev/null
                if [ "$(val $r frame)" != "$f" ]; then k=$((k + 1)); echo "BOT $i searched out f $f -> $(val $r frame) $(date +%T)"; continue; fi
                ((dooms++)); k=$((k > 3 ? k - 3 : 0))
                if ((dooms % 5 == 0)); then back $r $((dooms * 20)) >/dev/null; k=0; else ./rd ck $r load b$((k % 8)) >/dev/null; fi
                echo "BOT doomed at $f ($dooms)"; continue
            fi
        fi
        k=$((k + 1))
        echo "BOT $i f $f boss $b hp $h st $st mp $mp px $px pz $pz na $na got ${got:-0} dooms $dooms $(date +%T)"
    done
}
