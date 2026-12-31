#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для отдельной проверки. FRAMES=1 для Blender, CLIP=1 для видео.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/BackwaterCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --backwater
    cp "$profile/backwater-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/backwater-runs.csv" "$w/"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --backwater
bash Tests/DawnDirections.sh "$w" Backwater >/dev/null
for part in Paths Lines Sound; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines74.json"); fi
    "${cc[@]}" "Tests/Backwater$part.cpp" -o "$w/Backwater$part"
    "$w/Backwater$part" "${args[@]}" > "$w/backwater-${part,,}.csv"
done
for file in backwater-lines.csv lines74.json; do cmp "$w/$file" "Docs/Handoff/Backwater/$file"; done
"${cc[@]}" Tests/BackwaterSet.cpp -o "$w/BackwaterSet"
"$w/BackwaterSet" "$data" "$utug" > "$w/backwater-rig.csv" 2> "$w/backwater-set.csv" || { cat "$w/backwater-set.csv" >&2; exit 1; }
"${cc[@]}" Tests/BackwaterBelt.cpp -o "$w/BackwaterBelt"
"$w/BackwaterBelt" "$data" "$utug" > "$w/backwater-belt.csv"
"${cc[@]}" Tests/BackwaterDock.cpp -o "$w/BackwaterDock"
"$w/BackwaterDock" > "$w/backwater-dock.csv"
bash Tests/ChapterUnity.sh
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/BackwaterExport.cpp -o "$d/BackwaterExport"
    for plan in 1 2 3 4; do
        "$d/BackwaterExport" "$data" "$utug" "$d" "$plan" -1 > "$d/plan$plan.csv"
    done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --width 576 --threads 4 --samples 4)
    "${render[@]}" --backwater 1 --times 1.3 3.2 5.97 7.73 9.55 11.3 13.77 15.69 17.5 19.95 21.20 21.40 21.98 22.91 23.40 25.5 27.2 30.1 33.1 35.8 37.25
    "${render[@]}" --backwater 2 --times 9.56 30.11 35.81
    python3 -B Tests/BackwaterFrames.py "$d" "$w"
    if [[ ${CLIP:-0} == 1 ]]; then
        film="$w/film"
        mkdir -p "$film"
        cp "$d"/{BackwaterExport,parts74.txt,backwater1_*.p35} "$film/"
        "${cc[@]}" Tests/BackwaterClip.cpp -o "$w/BackwaterClip"
        "$w/BackwaterClip" > "$film/backwater.s16"
        mapfile -t times < <(python3 -c 'print(*(19.65+i/20 for i in range(140)), sep=chr(10))')
        "${BPY:-python3}" Tests/StarletView.py "$data" "$film" "$utug" --width 480 --threads 4 --samples 3 --backwater 1 --times "${times[@]}"
        bash Tests/BackwaterClip.sh "$film" "$w/Backwater.mp4"
    fi
fi
