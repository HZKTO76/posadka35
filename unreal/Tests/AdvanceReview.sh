#!/usr/bin/env bash
# Из unreal/. По умолчанию без UE и рендера. ROAD=1 для P35M, CLIPS=1 для Cycles.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/AdvanceCheck}
utug=${3:-$data}
song=${4:-Content/PosadkaStory/Music/r02.mp3}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
bash Tests/Chapters.sh "$w/chapters"
cp "$w/chapters/advance-runs.csv" "$w/"
bash Tests/VoiceReview.sh "$w/voices"
bash Tests/StarletWorld.sh "$w" --advance
for part in Window Studio Advance; do bash Tests/DawnDirections.sh "$w" "$part" >/dev/null; done
for part in AdvanceSet AdvanceLines AdvanceCast AdvanceFocus AdvanceCollar AdvanceVoice StudioPaths AdvanceSound; do
    args=()
    link=()
    case "$part" in
        AdvanceVoice) link=("$src/PosadkaMaster.cpp");;
        AdvanceCast|AdvanceFocus|AdvanceCollar) args=("$data" "$utug");;
        AdvanceLines) link=("$src/PosadkaMaster.cpp");;
        AdvanceSound) link=("$src/PosadkaMaster.cpp"); if [[ -f "$song" ]]; then args=("$song"); fi;;
    esac
    "${cc[@]}" "Tests/$part.cpp" "${link[@]}" -o "$w/$part"
    suffix=${part#Advance}
    dest=advance-${suffix,,}
    if [[ $part == StudioPaths ]]; then dest=studio-paths; fi
    "$w/$part" "${args[@]}" > "$w/$dest.csv"
done
"$w/AdvanceSound" > "$w/advance-sound-dry.csv"
cmp "$w/advance-lines.csv" Docs/Handoff/Advance/advance-lines.csv
cmp "$w/studio-paths.csv" Docs/Handoff/Studio/studio-paths.csv
if [[ ${ROAD:-0} == 1 ]]; then
    ground=()
    if [[ -n ${GROUND:-} ]]; then ground=(--ground "$GROUND"); fi
    python3 -B Tests/AdvanceRoad.py "$data" "$w" "${ground[@]}"
    cmp "$w/PosadkaAdvanceRoad.h" "$src/PosadkaAdvanceRoad.h"
fi
if [[ ${CLIPS:-0} == 1 ]]; then
    q="$w/shots"
    mkdir -p "$q"
    "${cc[@]}" Tests/AdvanceExport.cpp "$src/PosadkaMaster.cpp" -o "$q/AdvanceExport"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$q" "$utug" --width 576 --threads 4 --samples 4 --advance)
    for plan in 1 2 3; do
        "$q/AdvanceExport" "$data" "$utug" "$q" "$plan" -1 "$song" > "$q/plan$plan.csv"
        if [[ $plan == 3 ]]; then
            "${view[@]}" 3 --times 7.50 12.25 17.75 26.75 33.25
        else
            "${view[@]}" "$plan" --times 20.05 21.25 23.25
            for f in 20.05 21.25 23.25; do cp "$q/t$f.jpg" "$q/p$plan-$f.jpg"; done
        fi
    done
    "${view[@]}" 3 --sequence
    python3 -B Tests/AdvanceClip.py "$q" "$w"
fi
