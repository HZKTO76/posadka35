#!/usr/bin/env bash
# Из unreal/. CLIPS=1 для внешнего ролика с игровыми шумами без голоса.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/Brace}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
bash Tests/Chapters.sh "$w/check"
cp "$w/check/brace-runs.csv" "$w/"
bash Tests/VoiceReview.sh "$w/voices"
for part in Brace Courtesy; do
    bash Tests/DawnDirections.sh "$w" "$part" >"$w/hud-$part.log"
done
bash Tests/StarletWorld.sh "$w" --brace
"$w/StarletWorld" --courtesy >"$w/courtesy-world.csv"
cmp "$w/courtesy-world.csv" Docs/Handoff/Courtesy/courtesy-world.csv
for part in Lines Sound Set Cast Profiles; do
    "${cc[@]}" "Tests/Brace$part.cpp" -o "$w/Brace$part"
done
"$w/BraceLines" "$w/lines56.json" >"$w/brace-lines.csv"
cmp "$w/brace-lines.csv" Docs/Handoff/Brace/brace-lines.csv
cmp "$w/lines56.json" Docs/Handoff/Brace/lines56.json
"$w/BraceProfiles" >"$w/brace-profiles.csv"
"$w/BraceSound" >"$w/brace-sound.csv"
"$w/BraceSet" >"$w/brace-set.csv"
"$w/BraceCast" "$data" "$utug" >"$w/brace-cast.csv"
if [[ ${CLIPS:-0} == 1 ]]; then
    q="$w/shots"
    mkdir -p "$q"
    "${cc[@]}" Tests/BraceExport.cpp -o "$q/BraceExport"
    # В превью показан первый путь. Его стерео остаётся в brace.s16.
    for plan in 2 3 4 1; do
        "$q/BraceExport" "$data" "$utug" "$q" "$plan" -1 >"$q/plan$plan.csv"
    done
    export PYTHONPATH="${TOOLS:-../tools/unreal}${PYTHONPATH:+:$PYTHONPATH}"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$q" "$utug" --width 576 --threads 3 --samples 5 --brace)
    "${view[@]}" 2 --times 10.95
    "${view[@]}" 3 --times 14.90
    "${view[@]}" 1 --times 1 9.70 17.20 21.40
    "${view[@]}" 1 --sequence
    python3 -B Tests/BraceClip.py "$q" "$w"
fi
echo 'Brace OK'
