#!/usr/bin/env bash
# tools/ci/nightly_notes.sh — the nightly release's text on stdout (nightly.yml). PREV = the previous nightly's commit (or empty),
# FELGHANA = true when Felghana's product is among the files (nightly_felghana.sh), GITHUB_SHA / GITHUB_REPOSITORY as Actions sets them.
set -euo pipefail
cd "$(dirname "$0")/../.."
prev=${PREV:-}; GITHUB_SHA=${GITHUB_SHA:-$(git rev-parse HEAD)}; GITHUB_REPOSITORY=${GITHUB_REPOSITORY:-Francesco149/DioramaEngine}
echo "Automated nightly build — unsigned, **bring your own game**."
echo
echo "Source commit: \`${GITHUB_SHA}\`"
echo "Built: $(date -u '+%Y-%m-%d %H:%M UTC')"
echo
echo "Ships **no game assets**: each program runs with none of the original game's code and reads only the data in your own files."
echo "It checks that your exe is the supported Steam build and refuses anything else with a message."
echo
echo "| your game (Steam) | take | put it beside | start |"
echo "|---|---|---|---|"
echo "| Ys VI: The Ark of Napishtim | \`diorama-standalone.exe\` | \`ys6_win_dx9.exe\` (sha256 \`8f759b02…\`), in \`steamapps\\common\\Ys VI\` | \`diorama-standalone.exe\` |"
if [ "${FELGHANA:-}" = true ]; then
    echo "| Ys: The Oath in Felghana | \`diorama-standalone-felghana.exe\` | \`ysf_win_dx9.exe\` (sha256 \`94e33171…\`), in \`steamapps\\common\\Ys The Oath in Felghana\` | \`diorama-standalone-felghana.exe\` |"
fi
echo
echo "The \`…-README.txt\` of each says how to run it from elsewhere, where its log goes, what is not done yet. Settings and saves are the game's own: keep backups."
if [ "${FELGHANA:-}" = true ]; then
    echo
    boss=$(awk -F'\t' '$1 == "f" && $3 == "story" && $5 != "" { b = $5 } END { print b }' site/plays.tsv)   # the last story boss a play beats
    place=$(awk -F'\t' '$1 == "f" { p = $9 } END { print p }' site/saves.tsv)   # where the last story save stands
    echo "Felghana is the younger port: played through up to ${boss} (last save: ${place}); what comes after that is checked scene by scene, the ending included, but not yet played in one go. Tried on Windows 11 beside the original (start, first fight, saving, loading, full screen), not yet for hours nor with a gamepad. Keep copies of your saves."
else
    echo
    echo "Ys: The Oath in Felghana is not in this build: its own test run has not passed on this version of the code."
fi
echo
# what a player reads: the web page's news lines (site/news.tsv) the previous nightly did not have
old=$([ -n "$prev" ] && git show "$prev:site/news.tsv" 2>/dev/null || true)
since=$([ -n "$prev" ] && git log -1 --format=%cs "$prev" 2>/dev/null || echo 9999)
news=$(tail -n +2 site/news.tsv | while IFS=$'\t' read -r day what; do
    if [ -n "$old" ]; then grep -qF "$what" <<< "$old" || echo "- $what"; elif [ ! "$day" \< "$since" ]; then echo "- $what"; fi
done)
if [ -n "$news" ]; then
    echo "### What is new"
    echo "$news"
    echo
    echo "Status, quirks and hidden content of both games: https://francesco149.github.io/DioramaEngine/"
    echo
fi
if [ -n "$prev" ] && git merge-base --is-ancestor "$prev" HEAD; then
    n=$(git rev-list --count "$prev..HEAD")
    echo "<details><summary>Changes since the previous nightly (<code>${prev:0:7}</code> → <code>${GITHUB_SHA:0:7}</code>, $n commits)</summary>"
    echo
    echo "[Full diff](https://github.com/${GITHUB_REPOSITORY}/compare/${prev}...${GITHUB_SHA})"
    echo
    if [ "$n" -eq 0 ]; then echo "- (none: a rebuild of the same commit)"; fi
    git log -60 --pretty='- %s (%h)' "$prev..HEAD"
    if [ "$n" -gt 60 ]; then echo "- … and $((n - 60)) more"; fi
    echo
    echo "</details>"
else
    echo "### Recent changes"
    git log -15 --pretty='- %s (%h)'
fi
