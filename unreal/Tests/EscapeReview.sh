#!/usr/bin/env bash
# Из unreal/. CLIPS=1 для схемы движения и сравнения мимики вне UE.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/Escape}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
bash Tests/Chapters.sh "$w/check"
cp "$w/check/escape-runs.csv" "$w/"
bash Tests/WalkerPair/run.sh "$w/pair"
bash Tests/VoiceReview.sh "$w/voices"
for part in Escape Eight BankYard; do
    bash Tests/DawnDirections.sh "$w" "$part" >"$w/hud-$part.log"
done
for part in Lines Sound Acting Profiles Patrol Road Chase; do
    "${cc[@]}" "Tests/Escape$part.cpp" -o "$w/Escape$part"
done
"$w/EscapeLines" "$w/lines58.json" >"$w/escape-lines.csv"
cmp "$w/escape-lines.csv" Docs/Handoff/Escape/escape-lines.csv
cmp "$w/lines58.json" Docs/Handoff/Escape/lines58.json
"$w/EscapeSound" >"$w/escape-sound.csv"
"$w/EscapeActing" >"$w/escape-acting.csv"
"$w/EscapeProfiles" >"$w/escape-profiles.csv"
"$w/EscapePatrol" "$data/runtime/traffic.bin" >"$w/escape-patrol.csv"
"$w/EscapeRoad"
"${cc[@]}" Tests/TrafficGround.cpp -o "$w/TrafficGround"
python3 -B Tests/EscapeRoad.py "$data" "$w" --samples "$w/EscapeRoad" --ground "$w/TrafficGround"
"$w/EscapeChase" "$data/runtime/traffic.bin" "$w/escape-map.csv" "$w"
if [[ ${CLIPS:-0} == 1 ]]; then
    python3 -B Tests/EscapeView.py "$w" --movie
    "${cc[@]}" Tests/EmotionFrame.cpp -o "$w/EmotionFrame"
    export PYTHONPATH="${TOOLS:-../tools/unreal}${PYTHONPATH:+:$PYTHONPATH}"
    for role in hero utug; do
        path="$data"
        if [[ $role == utug ]]; then path="$utug"; fi
        "${BPY:-python3}" Tests/EmotionView.py "$path" "$w/EmotionFrame" "$w/portraits/$role" \
            --role "$role" --escape --samples 8 --threads 2
    done
    ffmpeg -loglevel error -y -i "$w/portraits/hero/hero.jpg" -i "$w/portraits/utug/utug.jpg" \
        -filter_complex 'vstack,scale=1020:-2:flags=lanczos' -frames:v 1 -q:v 3 "$w/EscapeFaces.jpg"
fi
echo 'Escape OK'
