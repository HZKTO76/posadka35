#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для отдельного прогона без WAV. FRAMES=1 для Blender.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/MeetCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --meet
    cp "$profile/meet-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/meet-runs.csv" "$w/"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --meet
bash Tests/DawnDirections.sh "$w" Meet >/dev/null
for part in Valve Paths Lines Sound; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines67.json"); fi
    "${cc[@]}" "Tests/Meet$part.cpp" -o "$w/Meet$part"
    "$w/Meet$part" "${args[@]}" > "$w/meet-${part,,}.csv"
done
for file in meet-lines.csv lines67.json; do cmp "$w/$file" "Docs/Handoff/Meet/$file"; done
if [[ ${ROAD:-0} == 1 ]]; then
    python3 -B Tests/MeetRoad.py "$data" "$w"
fi
args=("$data" "$utug")
if [[ ${FRAMES:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/SpotBrake.cpp -o "$w/SpotBrake"
    "$w/SpotBrake" "$data" "$d" > "$w/spot-brake.csv"
    args+=("$d/spot_torp.p35")
fi
"${cc[@]}" Tests/MeetSet.cpp -o "$w/MeetSet"
"$w/MeetSet" "${args[@]}" > "$w/meet-rig.csv" 2> "$w/set.log" || { cat "$w/set.log" >&2; exit 1; }
grep -v '^sill_cm,' "$w/set.log" > "$w/meet-set.csv"
if [[ ${FRAMES:-0} == 1 ]]; then
    "${cc[@]}" Tests/MeetExport.cpp -o "$d/MeetExport"
    for plan in 1 2 3; do
        "$d/MeetExport" "$data" "$utug" "$d" "$plan" -1 > "$d/plan$plan.csv"
    done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --width 576 --threads 3 --samples 4 --meet 2)
    "${render[@]}" --times 0.4 9 10 14.9 18.5 35.2
    "${render[@]}" --bare --times 0.4 9 14.9
    python3 -B Tests/MeetFrames.py "$d" "$w"
fi
