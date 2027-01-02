#!/usr/bin/env bash
# Из unreal/. Работает без UE. CLIPS=1 включает внешний рендер Blender.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/StudioCheck}
utug=${3:-$data}
song=${4:-Content/PosadkaStory/Music/r02.mp3}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
bash Tests/Chapters.sh "$w/chapters"
cp "$w/chapters/studio-runs.csv" "$w/chapters/studio-trip.csv" "$w/"
python3 -B Tests/OpenAirTrip.py "$w/studio-trip.csv" 52
sed '/^#include/d' "$src/PosadkaChapterSound.cpp" > "$w/ChapterAudio.inl"
"${cc[@]}" Tests/ChapterAudio.cpp "$src/PosadkaMaster.cpp" -o "$w/ChapterAudio"
"$w/ChapterAudio"
bash Tests/StarletWorld.sh "$w" --studio
for part in Window Studio; do bash Tests/DawnDirections.sh "$w" "$part" >/dev/null; done
for name in Set Phones PassSound Lines Cast Focus Grip Exchange Paths Timing Sound Voice; do
    args=()
    link=()
    case "$name" in
        Cast|Focus|Grip) args=("$data" "$utug");;
        Voice) link=("$src/PosadkaMaster.cpp"); args=(Content/PosadkaStory/Voices);;
        Lines) link=("$src/PosadkaMaster.cpp");;
        Sound) link=("$src/PosadkaMaster.cpp"); if [[ -f "$song" ]]; then args=("$song"); fi;;
    esac
    "${cc[@]}" "Tests/Studio$name.cpp" "${link[@]}" -o "$w/Studio$name"
    "$w/Studio$name" "${args[@]}" > "$w/studio-${name,,}.csv"
done
cmp "$w/studio-lines.csv" Docs/Handoff/Studio/studio-lines.csv
if [[ ${ROAD:-0} == 1 ]]; then
    python3 -B Tests/StudioTurn.py "$data" "$w"
    python3 -B Tests/StudioRoad.py "$data" "$w"
    cmp "$w/PosadkaStudioRoad.h" "$src/PosadkaStudioRoad.h"
fi
if [[ ${CLIPS:-0} == 1 ]]; then
    q="$w/shots"
    mkdir -p "$q"
    "${cc[@]}" Tests/StudioExport.cpp "$src/PosadkaMaster.cpp" -o "$q/StudioExport"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$q" "$utug" --width 576 --threads 4 --samples 4 --studio)
    for plan in 2 3; do
        "$q/StudioExport" "$data" "$utug" "$q" "$plan" -1 "$song" > "$q/plan$plan.csv"
        "${view[@]}" "$plan" --times 32.75 34.75 36.5
        if [[ $plan == 2 ]]; then
            for f in 32.75 34.75 36.50; do cp "$q/t$f.jpg" "$q/solo$f.jpg"; done
        fi
    done
    "${view[@]}" 3 --sequence
    python3 -B Tests/StudioClip.py "$q" "$w"
fi
