#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для отдельной проверки. ROAD=1 для маршрута, FRAMES=1 для Blender.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/AirliftCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --airlift
    cp "$profile/airlift-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/airlift-runs.csv" "$w/"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --airlift
bash Tests/DawnDirections.sh "$w" Airlift >/dev/null
for part in Paths Lines Sound; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines69.json"); fi
    "${cc[@]}" "Tests/Airlift$part.cpp" -o "$w/Airlift$part"
    "$w/Airlift$part" "${args[@]}" > "$w/airlift-${part,,}.csv"
done
for file in airlift-lines.csv lines69.json; do cmp "$w/$file" "Docs/Handoff/Airlift/$file"; done
if [[ ${ROAD:-0} == 1 ]]; then
    python3 -B Tests/AirliftRoad.py "$data" "$w"
fi
"${cc[@]}" Tests/AirliftSet.cpp -o "$w/AirliftSet"
"$w/AirliftSet" "$data" "$utug" > "$w/airlift-rig.csv" 2> "$w/airlift-set.csv" || { cat "$w/airlift-set.csv" >&2; exit 1; }
if [[ ${FRAMES:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/AirliftExport.cpp -o "$d/AirliftExport"
    for plan in 1 2 3 4; do
        "$d/AirliftExport" "$data" "$utug" "$d" "$plan" -1 > "$d/plan$plan.csv"
    done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --width 576 --threads 3 --samples 4)
    "${render[@]}" --airlift 1 --times 1.1 3.5 6 8.35 10 10.68 16.1 23.95 25.9 28.5 30.9 34
    "${render[@]}" --airlift 1 --bare --times 1.1 6 10.68
    "${render[@]}" --airlift 2 --times 11
    "${render[@]}" --airlift 3 --times 12
    "${render[@]}" --airlift 4 --times 13.8 21.35 23.5
    for t in 13.80 21.35 23.50; do cp "$d/t$t.jpg" "$d/p4_$t.jpg"; done
    "${render[@]}" --airlift 1 --times 13.8 21.35 23.5
    python3 -B Tests/AirliftFrames.py "$d" "$w"
fi
