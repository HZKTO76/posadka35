#!/usr/bin/env bash
# From unreal/ after RestoreData. Tests use the project's map, audio and fixed-step cargo integrator.
set -euo pipefail
data=${1:?path to PosadkaData}
out=${2:?scratch directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -UNDEBUG)
"${cc[@]}" Tests/TrafficGround.cpp -o "$out/TrafficGround"
python3 -B Tests/FreightRoute.py "$data" "$out" --ground "$out/TrafficGround"
cc+=(-Wall -Wextra -Wshadow -Werror -pedantic)
"${cc[@]}" Tests/FreightDrive.cpp -o "$out/Drive"
"$out/Drive" "$out/trace.csv" > "$out/drive.csv"
"${cc[@]}" Tests/VerseSound.cpp Source/Posadka35/PosadkaMaster.cpp -o "$out/Verse"
"$out/Verse" Content/PosadkaStory/Music/r02.mp3 "$out/truth.raw" "$out/excuse.raw" > "$out/verse.csv"
bash Tests/VerseStage.sh "$out/stage"
bash Tests/DebtReview.sh "$data" "$out/earlier"
