#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для отдельного прогона без WAV. FRAMES=1 для Blender.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/ScoreCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --score
    cp "$profile/score-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/score-runs.csv" "$w/"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --score
bash Tests/DawnDirections.sh "$w" Score >/dev/null
for part in Set Cast Lines Sound; do
    args=()
    if [[ $part == Cast ]]; then args=("$data" "$utug"); fi
    if [[ $part == Lines ]]; then args=("$w/lines66.json"); fi
    "${cc[@]}" "Tests/Score$part.cpp" -o "$w/Score$part"
    "$w/Score$part" "${args[@]}" > "$w/score-${part,,}.csv"
done
for file in score-lines.csv lines66.json; do cmp "$w/$file" "Docs/Handoff/Score/$file"; done
if [[ ${ROAD:-0} == 1 ]]; then
    python3 -B Tests/ScoreRoad.py "$data" "$w"
fi
if [[ ${FRAMES:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/ScoreExport.cpp -o "$d/ScoreExport"
    for plan in 1 2; do
        "$d/ScoreExport" "$data" "$utug" "$d" "$plan" -1 > "$d/plan$plan.csv"
    done
    "${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --width 576 --threads 2 \
        --samples 3 --score 1 --times 1 9.95 11.75 19.65 21.63 44.65
    python3 -B Tests/ScoreFrames.py "$d" "$w"
fi
