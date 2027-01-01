#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для №86, FRAMES=1 для кадров Blender, CLIP=1 добавляет ролик.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/RoofCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --roof
    cp "$profile/roof-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/roof-runs.csv" "$w/"
    python3 -B Tests/VoiceDelivery.py --through 63 --require-all > "$w/closed.csv"
    python3 -B Tests/VoiceDelivery.py --check-duplicates > "$w/checked.csv"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --roof
bash Tests/DawnDirections.sh "$w" Roof >/dev/null
for part in Lines Sound Endings Set Rig; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines86.json"); fi
    if [[ $part == Rig ]]; then args=("$data" "$utug"); fi
    "${cc[@]}" "Tests/Roof$part.cpp" -o "$w/Roof$part"
    "$w/Roof$part" "${args[@]}" > "$w/roof-${part,,}.csv"
done
"$w/RoofSound" --peaks > "$w/roof-peaks.csv"
for file in roof-lines.csv lines86.json; do cmp "$w/$file" "Docs/Handoff/Roof/$file"; done
bash Tests/ChapterUnity.sh
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/RoofExport.cpp -o "$d/RoofExport"
    for plan in {1..20}; do
        export_mesh=-2
        if [[ $plan == 9 ]]; then export_mesh=-1; fi
        "$d/RoofExport" "$data" "$utug" "$d" "$plan" "$export_mesh" > "$d/plan$plan.csv"
    done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --threads 4 --samples 3)
    "${render[@]}" --roof 9 --width 490 --times 1.01 4.16 7.35 10.64 13.10 16.25 19.25 20.51 21.70 21.98 24.10 27.01 30.44 33.74 36.01 38.03 41.20 44.68 47.03 48.01 49.17 51.73 53.10
    "${render[@]}" --roof 18 --width 490 --times 1.02 21.99 24.11 30.45 33.75 41.21 44.69 47.04 49.18 51.74
    python3 -B Tests/RoofFrames.py "$d" "$w"
    bash Tests/RoofReaction.sh "$data" "$w" "$utug" "$d"
    if [[ ${CLIP:-0} == 1 ]]; then
        "${cc[@]}" Tests/RoofClip.cpp -o "$d/RoofClip"
        "$d/RoofClip" > "$d/roof.s16"
        "${render[@]}" --roof 9 --width 480 --times $(python3 -c 'print(*(15+i/10 for i in range(204)))')
        bash Tests/RoofClip.sh "$d" "$w/Roof.mp4"
    fi
fi
