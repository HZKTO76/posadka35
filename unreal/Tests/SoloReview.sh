#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для отдельного прогона без WAV. CLIPS=1 для Blender.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/SoloCheck}
utug=${3:-$data}
music=${4:-Content/PosadkaStory/Music/r02.mp3}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --solo
    cp "$profile/solo-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/solo-runs.csv" "$w/"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --solo
bash Tests/DawnDirections.sh "$w" Solo >/dev/null
for part in Set Cast Paths Profiles Lines Sound; do
    args=(); extra=()
    if [[ $part == Sound ]]; then extra=("$src/PosadkaMaster.cpp"); args=("$music"); fi
    if [[ $part == Cast ]]; then args=("$data" "$utug"); fi
    if [[ $part == Lines ]]; then args=("$w/lines63.json"); fi
    "${cc[@]}" "Tests/Solo$part.cpp" "${extra[@]}" -o "$w/Solo$part"
    if [[ $part == Sound ]]; then "$w/SoloSound" > "$w/solo-dry.csv"; fi
    "$w/Solo$part" "${args[@]}" > "$w/solo-${part,,}.csv"
done
for file in solo-lines.csv solo-profiles.csv lines63.json; do cmp "$w/$file" "Docs/Handoff/Solo/$file"; done
if [[ ${ROAD:-0} == 1 ]]; then python3 -B Tests/SoloRoad.py "$data" "$w"; fi
if [[ ${CLIPS:-0} == 1 ]]; then
    bpy=${BPY:-python3}
    d="$w/scene"; mkdir -p "$d"
    "${cc[@]}" Tests/SoloExport.cpp "$src/PosadkaMaster.cpp" -o "$d/SoloExport"
    view=("$bpy" Tests/StarletView.py "$data" "$d" "$utug" --width 576 --threads 4 --samples 3 --solo)
    for plan in 1 2 3; do
        "$d/SoloExport" "$data" "$utug" "$d" "$plan" -1 "$music" > "$d/plan$plan.csv"
        if [[ $plan == 1 ]]; then
            "${view[@]}" 1 --times 25.75 28.25 31 33.75 || exit 1
            for t in 25.75 28.25 31.00 33.75; do cp "$d/t$t.jpg" "$d/p1-$t.jpg"; done
        elif [[ $plan == 3 ]]; then
            "${view[@]}" 3 --sequence
        fi
    done
    python3 -B Tests/SoloClip.py "$d" "$w"
fi
