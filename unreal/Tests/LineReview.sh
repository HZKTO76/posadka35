#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 для №81. CLIP=1 добавляет схему, видео и звуки.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/LineCheck}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
for part in Lines Sound Endings; do
    args=()
    if [[ $part == Lines ]]; then args=("$w/lines81.json"); fi
    "${cc[@]}" "Tests/Line$part.cpp" -o "$w/Line$part"
    "$w/Line$part" "${args[@]}" > "$w/line-${part,,}.csv"
done
for file in line-lines.csv lines81.json; do cmp "$w/$file" "Docs/Handoff/Line/$file"; done
"${cc[@]}" -O2 Tests/TrafficGround.cpp -o "$w/TrafficGround"
python3 -B Tests/LineRoad.py "$data" "$w" --ground "$w/TrafficGround"
python3 -B Tests/LinePatrol.py "$data" "$w" "$w"
"${cc[@]}" -O2 Tests/LinePatrol.cpp -o "$w/LinePatrol"
"$w/LinePatrol" "$data/runtime/traffic.bin" "$w" "$w"
bash Tests/DawnDirections.sh "$w" Line >/dev/null
bash Tests/ChapterUnity.sh
if [[ ${CLIP:-0} == 1 ]]; then
    python3 -B Tests/LineMap.py "$data" "$w"
    python3 -B Tests/LineView.py "$w"
    for take in Call Gate; do
        "$w/LineSound" "--${take,,}" | ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i pipe:0 \
            -c:a aac -b:a 64k -movflags +faststart "$w/$take.m4a"
    done
fi
profile=$(mktemp -d "$w/profile.XXXXXXXX")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" Tests/ChapterMode.cpp -o "$w/ChapterMode"
    mode="$w/ChapterMode"
    "$mode" "$profile" --line
    cp "$profile/line-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    mode="$w/chapters/ChapterMode"
    cp "$w/chapters/line-runs.csv" "$w/"
    python3 -B Tests/VoiceDelivery.py --through 63 --require-all > "$w/closed.csv"
    bash Tests/VoiceReview.sh "$w/voices"
fi
"$mode" "$profile" --line-replay "$w"
cp "$profile/line-replay.csv" "$w/"
