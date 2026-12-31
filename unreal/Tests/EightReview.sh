#!/usr/bin/env bash
# Из unreal/. CLIPS=1 для внешнего ролика с игровыми шумами без голоса.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/Eight}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
bash Tests/Chapters.sh "$w/check"
cp "$w/check/eight-runs.csv" "$w/"
bash Tests/VoiceReview.sh "$w/voices"
for part in Eight Brace; do
    bash Tests/DawnDirections.sh "$w" "$part" >"$w/hud-$part.log"
done
bash Tests/StarletWorld.sh "$w" --eight
"$w/StarletWorld" --brace >"$w/brace-world.csv"
cmp "$w/brace-world.csv" Docs/Handoff/Brace/brace-world.csv
for part in Lines Sound Set Cast Profiles; do
    "${cc[@]}" "Tests/Eight$part.cpp" -o "$w/Eight$part"
done
"$w/EightLines" "$w/lines57.json" >"$w/eight-lines.csv"
cmp "$w/eight-lines.csv" Docs/Handoff/Eight/eight-lines.csv
cmp "$w/lines57.json" Docs/Handoff/Eight/lines57.json
"$w/EightProfiles" >"$w/eight-profiles.csv"
"$w/EightSound" >"$w/eight-sound.csv"
"$w/EightSet" >"$w/eight-set.csv"
"$w/EightCast" "$data" "$utug" >"$w/eight-cast.csv"
if [[ ${CLIPS:-0} == 1 ]]; then
    q="$w/shots"
    mkdir -p "$q"
    "${cc[@]}" Tests/EightExport.cpp -o "$q/EightExport"
    # В превью показан сбой во второй четвёрке. Его стерео остаётся в eight.s16.
    for plan in 1 2 4 3; do
        "$q/EightExport" "$data" "$utug" "$q" "$plan" -1 >"$q/plan$plan.csv"
    done
    export PYTHONPATH="${TOOLS:-../tools/unreal}${PYTHONPATH:+:$PYTHONPATH}"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$q" "$utug" --width 576 --threads 3 --samples 5 --eight)
    "${view[@]}" 3 --times 0.8 2.51 4.5 6.25 7.6 8.96 10.86 12.7 15.31 17.07 23.13 24.98 28.5 37
    "${view[@]}" 2 --times 24.99
    "${view[@]}" 3 --sequence
    python3 -B Tests/EightClip.py "$q" "$w"
fi
echo 'Eight OK'
