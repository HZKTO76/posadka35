#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для отдельной проверки. ROAD=1 для маршрута, FRAMES=1 для Blender.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/LeftCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --left
    cp "$profile/left-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/left-runs.csv" "$w/"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --left
bash Tests/DawnDirections.sh "$w" Left >/dev/null
for part in Paths Lines Sound; do
    args=()
    extra=()
    if [[ $part == Lines ]]; then args=("$w/lines68.json"); fi
    if [[ $part == Sound ]]; then
        extra=("$src/PosadkaMaster.cpp")
        track=${TRACK:-Content/PosadkaStory/Music/r02.mp3}
        if [[ -s "$track" ]]; then args=("$track"); fi
    fi
    "${cc[@]}" "Tests/Left$part.cpp" "${extra[@]}" -o "$w/Left$part"
    "$w/Left$part" "${args[@]}" > "$w/left-${part,,}.csv"
done
for file in left-lines.csv lines68.json; do cmp "$w/$file" "Docs/Handoff/Left/$file"; done
if [[ ${ROAD:-0} == 1 ]]; then
    python3 -B Tests/LeftRoad.py "$data" "$w"
fi
"${cc[@]}" Tests/LeftSet.cpp -o "$w/LeftSet"
"$w/LeftSet" "$data" "$utug" > "$w/left-rig.csv" 2> "$w/left-set.csv" || { cat "$w/left-set.csv" >&2; exit 1; }
if [[ ${FRAMES:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/LeftExport.cpp -o "$d/LeftExport"
    for plan in 1 2 3 4 5; do
        "$d/LeftExport" "$data" "$utug" "$d" "$plan" -1 > "$d/plan$plan.csv"
    done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --width 576 --threads 3 --samples 4)
    "${render[@]}" --left 1 --times 1.25 3.50 8.95 18.20 21.10 23.62 24.27 29.50
    "${render[@]}" --left 1 --bare --times 1.25 8.95 29.50
    for plan in 3 4; do
        "${render[@]}" --left "$plan" --times 20.28 21.08
        for t in 20.28 21.08; do cp "$d/t$t.jpg" "$d/p${plan}_$t.jpg"; done
    done
    "${render[@]}" --left 5 --times 14.40 14.70 15.50 16.70 17.50
    python3 -B Tests/LeftFrames.py "$d" "$w"
fi
