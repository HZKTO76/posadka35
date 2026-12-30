#!/usr/bin/env bash
# Из unreal/. CLIPS=1 добавит обе десятисекундные пробы с r02.
set -euo pipefail
data=${1:?PosadkaData}
friend=${2:?Utug}
wear=${3:?wardrobe}
out=${4:?scratch directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG)
bash Tests/BoxWorld.sh "$out/world"
bash Tests/Soundcheck.sh "$out/mix"
"${cc[@]}" Tests/SpotterPose.cpp -o "$out/SpotterPose"
"$out/SpotterPose" "$data" "$friend" "$wear" > "$out/spotter.csv"
"${cc[@]}" Tests/SpotterFrame.cpp -o "$out/SpotterFrame"
"${cc[@]}" Tests/BoxDrive.cpp -o "$out/BoxDrive"
"$out/BoxDrive" > "$out/flat.csv"
"${cc[@]}" Tests/TrafficGround.cpp -o "$out/TrafficGround"
python3 -B Tests/BoxRoute.py "$data" "$out" --ground "$out/TrafficGround"
"$out/BoxDrive" "$out/box-height.csv" > "$out/drive.csv"
CLIPS=0 bash Tests/GateReview.sh "$data" "$friend" "$wear" "$out/earlier"
