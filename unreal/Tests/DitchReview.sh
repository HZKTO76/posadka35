#!/usr/bin/env bash
# From unreal/ after RestoreData. Reuse the same data for the early chapter regression.
set -euo pipefail
data=${1:?path to PosadkaData}
out=${2:?scratch directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -UNDEBUG -Wall -Wextra -Werror -Wshadow -pedantic)
"${cc[@]}" Tests/DitchSound.cpp Source/Posadka35/PosadkaMaster.cpp -o "$out/Sound"
"$out/Sound" Content/PosadkaStory/Music/r02.mp3 "$out/beacon.raw" "$out/rescue.raw" > "$out/sound.csv"
"${cc[@]}" Tests/DitchListen.cpp -o "$out/Listen"
"$out/Listen" "$out/beacon.raw" "$out/approach.raw" > "$out/listen.csv"
"${cc[@]}" Tests/DitchPose.cpp -o "$out/Pose"
"$out/Pose" "$data" > "$out/pose.csv"
python3 -B Tests/DitchReport.py "$out"
sed '/^#include/d' Source/Posadka35/PosadkaDitchCamera.cpp > "$out/DitchCamera.inl"
"${cc[@]}" -I"$out" -ISource/Posadka35 Tests/DitchCamera.cpp -o "$out/Camera"
"$out/Camera"
bash Tests/DitchWorld.sh "$out/world"
bash Tests/DitchCar.sh "$out/car" | tee "$out/car.csv"
bash Tests/FreightReview.sh "$data" "$out/earlier"
python3 -B Tests/DitchRoute.py "$data" "$out" --ground "$out/earlier/TrafficGround"
if [[ ${CLIPS:-0} == 1 ]]; then
    for cue in approach rescue; do
        ffmpeg -v error -y -f s16le -ar 48000 -ac 2 -i "$out/$cue.raw" -c:a aac -b:a 80k -movflags +faststart "$out/$cue.m4a"
        ffmpeg -v error -xerror -i "$out/$cue.m4a" -f null -
    done
fi
