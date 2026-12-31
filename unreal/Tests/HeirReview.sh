#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для отдельного прогона без WAV. CLIPS=1 для Blender.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/HeirCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --heir
    cp "$profile/heir-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/heir-runs.csv" "$w/"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --heir
bash Tests/DawnDirections.sh "$w" Heir >/dev/null
for part in Set Cast Paths Profiles Lines Sound; do
    args=()
    if [[ $part == Cast ]]; then args=("$data" "$utug"); fi
    if [[ $part == Lines ]]; then args=("$w/lines65.json"); fi
    "${cc[@]}" "Tests/Heir$part.cpp" -o "$w/Heir$part"
    "$w/Heir$part" "${args[@]}" > "$w/heir-${part,,}.csv"
done
for file in heir-lines.csv heir-profiles.csv lines65.json; do cmp "$w/$file" "Docs/Handoff/Heir/$file"; done
if [[ ${ROAD:-0} == 1 ]]; then
    python3 -B Tests/HeirRoad.py "$data" "$w"
    python3 -B Tests/HeirPlan.py "$data" "$w"
fi
if [[ ${CLIPS:-0} == 1 ]]; then
    bpy=${BPY:-python3}
    d="$w/scene"; mkdir -p "$d"
    "${cc[@]}" Tests/HeirExport.cpp -o "$d/HeirExport"
    for plan in 1 2 3; do
        "$d/HeirExport" "$data" "$utug" "$d" "$plan" -1 > "$d/plan$plan.csv"
    done
    view=("$bpy" Tests/StarletView.py "$data" "$d" "$utug" --width 576 --threads 4 --samples 3 --heir)
    "${view[@]}" 3 --times 18.48 13.71 6.20
    "${view[@]}" 3 --bare --times 1.00 10.50 31.25
    "${view[@]}" 3 --sequence
    python3 -B Tests/HeirClip.py "$d" "$w"
fi
