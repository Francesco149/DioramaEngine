# tools/drive/ysf.sh: Felghana driver helpers, sourced by zsh / bash from the repo root (`. tools/drive/ysf.sh`).
# R = an rd run. None of them loops on a failure: each prints where it stands and returns.
#   adv R            Z through texts and 'Acquired' boxes until control, a real choice (>= 2 rows), a shop or the menu
#   tk R N           walk to actor N (`rd map R actors`), talk, adv
#   ex R N [args]    walk out of exit N (`rd map R exits`); args go to `rd go` (--fight 8)
#   pk R ROW         move the dialog cursor to ROW, Z, adv
#   sv R ROW [F]     at a monument of this room: open it (fights within F first), cursor to ROW (0..7), write (an
#                    occupied slot is overwritten), close; prints main2_state and the row's summary
#   here R           actors and exits of this map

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
here() { ./rd map "$1" actors | sed 1,3d | cut -c1-125; ./rd map "$1" exits | sed 1,2d | cut -c1-175; }
