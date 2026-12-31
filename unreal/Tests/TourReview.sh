#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для отдельного прогона без WAV. CLIPS=1 для Blender.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/TourCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --tour
    cp "$profile/tour-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/tour-runs.csv" "$w/"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --tour
bash Tests/DawnDirections.sh "$w" Tour >/dev/null
for part in Set Cast Paths Profiles Lines Sound; do
    args=()
    if [[ $part == Cast ]]; then args=("$data" "$utug"); fi
    if [[ $part == Lines ]]; then args=("$w/lines62.json"); fi
    "${cc[@]}" "Tests/Tour$part.cpp" -o "$w/Tour$part"
    "$w/Tour$part" "${args[@]}" > "$w/tour-${part,,}.csv"
done
for file in tour-lines.csv tour-profiles.csv lines62.json; do cmp "$w/$file" "Docs/Handoff/Tour/$file"; done
if [[ ${CLIPS:-0} == 1 ]]; then
    bpy=${BPY:-python3}
    d="$w/scene"; mkdir -p "$d"
    "${cc[@]}" Tests/TourExport.cpp -o "$d/TourExport"
    view=("$bpy" Tests/StarletView.py "$data" "$d" "$utug" --width 576 --threads 4 --samples 3 --tour)
    for plan in 2 3; do
        "$d/TourExport" "$data" "$utug" "$d" "$plan" -1 > "$d/plan$plan.csv"
        if [[ $plan == 2 ]]; then
            "${view[@]}" 2 --times 38.75 43 48 || exit 1
            for t in 38.75 43.00 48.00; do cp "$d/t$t.jpg" "$d/p2-$t.jpg"; done
        else
            "${view[@]}" 3 --sequence
        fi
    done
    python3 -B Tests/TourClip.py "$d" "$w"
fi
