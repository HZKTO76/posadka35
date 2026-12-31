#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для отдельной проверки. ROAD=1 для маршрута, FRAMES=1 для Blender, CLIP=1 для видео.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/RelayCheck}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --relay
    cp "$profile/relay-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/relay-runs.csv" "$w/"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --relay
bash Tests/DawnDirections.sh "$w" Relay >/dev/null
for part in Paths Lines Sound; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines71.json"); fi
    "${cc[@]}" "Tests/Relay$part.cpp" -o "$w/Relay$part"
    "$w/Relay$part" "${args[@]}" > "$w/relay-${part,,}.csv"
done
for file in relay-lines.csv lines71.json; do cmp "$w/$file" "Docs/Handoff/Relay/$file"; done
if [[ ${ROAD:-0} == 1 ]]; then
    python3 -B Tests/RelayRoad.py "$data" "$w"
fi
"${cc[@]}" Tests/RelaySet.cpp -o "$w/RelaySet"
"$w/RelaySet" "$data" "$utug" > "$w/relay-rig.csv" 2> "$w/relay-set.csv" || { cat "$w/relay-set.csv" >&2; exit 1; }
bash Tests/ChapterUnity.sh
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/RelayExport.cpp -o "$d/RelayExport"
    for plan in 1 2 3 4; do
        "$d/RelayExport" "$data" "$utug" "$d" "$plan" -1 > "$d/plan$plan.csv"
    done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --width 576 --threads 3 --samples 4)

    "${render[@]}" --relay 1 --times 1.1 3.55 5.94 8.38 9.8 10.38 10.6 11 11.43 11.7 12.9 15.4 17.64 20.1 22.6 24.1 24.99 25.16 27.8 33.4 37.8 40
    "${render[@]}" --relay 4 --times 25.04 28.2 33.11 36.25 38.1
    "${render[@]}" --relay 2 --times 12.5 14.3 40.2
    "${render[@]}" --relay 1 --bare --times 1.1 10.38 24.99
    python3 -B Tests/RelayFrames.py "$d" "$w"
    if [[ ${CLIP:-0} == 1 ]]; then
        film="$w/film"
        mkdir -p "$film"
        cp "$d"/{RelayExport,parts71.txt,relay1_*.p35} "$film/"
        "${cc[@]}" Tests/RelayClip.cpp -o "$w/RelayClip"
        "$w/RelayClip" > "$film/relay.s16"
        mapfile -t times < <(python3 -c 'print(*(10+i/20 for i in range(36)), *(24.6+i/20 for i in range(48)), sep=chr(10))')
        "${BPY:-python3}" Tests/StarletView.py "$data" "$film" "$utug" --width 480 --threads 4 --samples 3 --relay 1 --times "${times[@]}"
        bash Tests/RelayClip.sh "$film" "$w/Relay.mp4"
    fi
fi
