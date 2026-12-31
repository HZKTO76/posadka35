#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для отдельного прогона без WAV. CLIPS=1 для Blender.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/CinemaCheck}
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
    "$w/ChapterMode" "$profile" --cinema
    cp "$profile/cinema-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/cinema-runs.csv" "$w/"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --cinema
bash Tests/DawnDirections.sh "$w" Cinema >/dev/null
for part in Set Cast Paths Profiles Lines Sound; do
    args=(); extra=()
    if [[ $part == Sound ]]; then extra=("$src/PosadkaMaster.cpp"); args=("$music"); fi
    if [[ $part == Cast ]]; then args=("$data" "$utug"); fi
    if [[ $part == Lines ]]; then args=("$w/lines64.json"); fi
    "${cc[@]}" "Tests/Cinema$part.cpp" "${extra[@]}" -o "$w/Cinema$part"
    if [[ $part == Sound ]]; then "$w/CinemaSound" > "$w/cinema-dry.csv"; fi
    "$w/Cinema$part" "${args[@]}" > "$w/cinema-${part,,}.csv"
done
for file in cinema-lines.csv cinema-profiles.csv lines64.json; do cmp "$w/$file" "Docs/Handoff/Cinema/$file"; done
if [[ ${CLIPS:-0} == 1 ]]; then
    bpy=${BPY:-python3}
    d="$w/scene"; mkdir -p "$d"
    "${cc[@]}" Tests/CinemaExport.cpp "$src/PosadkaMaster.cpp" -o "$d/CinemaExport"
    for plan in 1 2 3; do
        "$d/CinemaExport" "$data" "$utug" "$d" "$plan" -1 "$music" > "$d/plan$plan.csv"
    done
    view=("$bpy" Tests/StarletView.py "$data" "$d" "$utug" --width 576 --threads 4 --samples 3 --cinema)
    "${view[@]}" 3 --bare --times 1.50 5.50 8.75 11.25
    "${view[@]}" 3 --sequence
    python3 -B Tests/CinemaClip.py "$d" "$w"
fi
