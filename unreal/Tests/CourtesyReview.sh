#!/usr/bin/env bash
# Из unreal/. CLIPS=1 для внешнего ролика с игровыми шумами без голоса.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/Courtesy}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
bash Tests/Chapters.sh "$w/check"
cp "$w/check/courtesy-runs.csv" "$w/"
bash Tests/VoiceReview.sh "$w/voices"
for part in Courtesy BusStop; do
    bash Tests/DawnDirections.sh "$w" "$part" >"$w/hud-$part.log"
done
bash Tests/StarletWorld.sh "$w" --courtesy
"$w/StarletWorld" --busstop >"$w/busstop-world.csv"
cmp "$w/busstop-world.csv" Docs/Handoff/BusStop/busstop-world.csv
for part in Lines Sound Set Cast Focus Paths Profiles; do
    "${cc[@]}" "Tests/Courtesy$part.cpp" -o "$w/Courtesy$part"
done
"$w/CourtesyLines" "$w/lines55.json" >"$w/courtesy-lines.csv"
cmp "$w/courtesy-lines.csv" Docs/Handoff/Courtesy/courtesy-lines.csv
cmp "$w/lines55.json" Docs/Handoff/Courtesy/lines55.json
"$w/CourtesyPaths" >"$w/courtesy-paths.csv"
"$w/CourtesyProfiles" >"$w/courtesy-profiles.csv"
"$w/CourtesySound" >"$w/courtesy-sound.csv"
"$w/CourtesySet" >"$w/courtesy-set.csv"
"$w/CourtesyCast" "$data" "$utug" >"$w/courtesy-cast.csv"
"$w/CourtesyFocus" "$data" "$utug" >"$w/courtesy-focus.csv"
if [[ ${CLIPS:-0} == 1 ]]; then
    q="$w/shots"
    mkdir -p "$q"
    "${cc[@]}" Tests/CourtesyExport.cpp -o "$q/CourtesyExport"
    # В превью показан первый путь. Его стерео остаётся в courtesy.s16.
    for plan in 2 3 4 1; do
        "$q/CourtesyExport" "$data" "$utug" "$q" "$plan" -1 >"$q/plan$plan.csv"
    done
    export PYTHONPATH="${TOOLS:-../tools/unreal}${PYTHONPATH:+:$PYTHONPATH}"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$q" "$utug" --width 576 --threads 3 --samples 5 --courtesy)
    "${view[@]}" 2 --times 16
    cp "$q/t16.00.jpg" "$q/leave.jpg"
    "${view[@]}" 1 --times 6.0 6.58 12 16.25 26
    "${view[@]}" 1 --sequence
    python3 -B Tests/CourtesyClip.py "$q" "$w"
fi
echo 'Courtesy OK'
