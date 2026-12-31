#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для отдельной проверки. ROAD=1 для маршрута, FRAMES=1 для Blender.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/MidnightCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --midnight
    cp "$profile/midnight-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/midnight-runs.csv" "$w/"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --midnight
bash Tests/DawnDirections.sh "$w" Midnight >/dev/null
for part in Paths Lines Sound; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines70.json"); fi
    "${cc[@]}" "Tests/Midnight$part.cpp" -o "$w/Midnight$part"
    "$w/Midnight$part" "${args[@]}" > "$w/midnight-${part,,}.csv"
done
for file in midnight-lines.csv lines70.json; do cmp "$w/$file" "Docs/Handoff/Midnight/$file"; done
if [[ ${ROAD:-0} == 1 ]]; then
    python3 -B Tests/MidnightRoad.py "$data" "$w"
fi
"${cc[@]}" Tests/MidnightSet.cpp -o "$w/MidnightSet"
"$w/MidnightSet" "$data" "$utug" > "$w/midnight-rig.csv" 2> "$w/midnight-set.csv" || { cat "$w/midnight-set.csv" >&2; exit 1; }
bash Tests/ChapterUnity.sh
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/MidnightExport.cpp -o "$d/MidnightExport"
    for plan in 1 2 3 4; do
        "$d/MidnightExport" "$data" "$utug" "$d" "$plan" -1 > "$d/plan$plan.csv"
    done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --width 576 --threads 3 --samples 4)

    "${render[@]}" --midnight 1 --times 1.25 3.50 5.9 8.2 11.22 19.34 27.5 29.53 35.45 35.91 38.85 49.5 31.8 45.8 33.4
    "${render[@]}" --midnight 1 --bare --times 1.25 11.22 35.91
    "${render[@]}" --midnight 2 --times 35.65 39.41
    mv "$d/t35.65.jpg" "$d/miss35.65.jpg"
    "${render[@]}" --midnight 4 --times 35.94 42.1 39.75 20.6
    python3 -B Tests/MidnightFrames.py "$d" "$w"
    if [[ ${CLIP:-0} == 1 ]]; then
        "${cc[@]}" Tests/MidnightClip.cpp -o "$d/MidnightClip"
        "$d/MidnightClip" > "$d/button.s16"
        mapfile -t times < <(python3 -c 'print(*(34+i/20 for i in range(78)), sep=chr(10))')
        "${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --width 480 --threads 4 --samples 3 --midnight 1 --times "${times[@]}"
        bash Tests/MidnightClip.sh "$d" "$w/Button.mp4"
    fi
fi
