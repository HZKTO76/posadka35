#!/usr/bin/env bash
# Run from unreal/, pass unpacked PosadkaData, Utug rig, wardrobe and a scratch directory.
set -euo pipefail
data=${1:?PosadkaData}
friend=${2:?Utug}
wear=${3:?wardrobe}
out=${4:?scratch directory}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG)
"${cc[@]}" Tests/GateSound.cpp -o "$out/GateSound"
"$out/GateSound" "$out/reply.raw" "$out/lines.tsv" > "$out/sound.csv"
"${cc[@]}" Tests/GateRide.cpp -o "$out/GateRide"
"${cc[@]}" Tests/TrafficGround.cpp -o "$out/TrafficGround"
python3 -B Tests/GateRoute.py "$data" "$out" --ground "$out/TrafficGround"
"$out/GateRide" "$out/gate-ride.csv" > "$out/ride.csv"
bash Tests/GateStage.sh "$out/stage"
"${cc[@]}" Tests/GatePose.cpp -o "$out/GatePose"
"$out/GatePose" "$data" "$friend" "$wear" > "$out/pose.csv"
bash Tests/FaceStage/run.sh "$data/runtime/hero.rig" "$friend/runtime/utug.rig" "$data/runtime/hero.gait" "$out/faces" "$wear"
bash Tests/ReunionAdapter/run.sh "$out/adapter"
bash Tests/DitchReview.sh "$data" "$out/earlier"
