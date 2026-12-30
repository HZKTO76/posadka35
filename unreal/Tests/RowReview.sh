#!/usr/bin/env bash
# Из unreal/. При CLIPS=1 также выгружаются звуковые сравнения.
set -euo pipefail
data=${1:?PosadkaData}
friend=${2:?Utug}
wear=${3:?wardrobe}
out=${4:?scratch directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG)
bash Tests/GateStage.sh "$out/stage" > "$out/gate.log"
"${cc[@]}" -ISource/Posadka35 -I"$out/stage" Tests/RowStage.cpp -o "$out/RowStage"
"$out/RowStage" > "$out/row-stage.csv"
"${cc[@]}" Tests/RowPose.cpp -o "$out/RowPose"
"$out/RowPose" "$data" "$friend" "$wear" > "$out/row-pose.csv"
"${cc[@]}" Tests/RowFrame.cpp -o "$out/RowFrame"
bash Tests/RowSound.sh "$out/sound"
CLIPS=0 bash Tests/BoxReview.sh "$data" "$friend" "$wear" "$out/boxes"
python3 -B Tests/RowRoute.py "$data" "$out" --ground "$out/boxes/TrafficGround"
