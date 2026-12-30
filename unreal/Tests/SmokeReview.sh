#!/usr/bin/env bash
# Из unreal/ после RestoreData. C++20, Python с NumPy и Pillow.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Smoke}
yard="$out/smoke"
mkdir -p "$yard"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG)
CLIPS=0 bash Tests/BeatReview.sh "$data" "$out" "${3:-$data}"
cp "$out/river/base/chapters/smoke-runs.csv" "$yard/"
"${cc[@]}" Tests/SmokeGate.cpp -o "$yard/SmokeGate"
"$yard/SmokeGate" "$yard" > "$yard/smoke-gate.csv"
"${cc[@]}" Tests/SmokePlume.cpp -o "$yard/SmokePlume"
"$yard/SmokePlume" > "$yard/smoke-plume.csv"
"$yard/SmokePlume" --frame > "$yard/smoke-frame.csv"
bash Tests/SmokeSound.sh "$yard"
python3 -B Tests/SmokeRoute.py "$data" "$yard" --ground "$out/TrafficGround"
"${cc[@]}" Tests/SmokeTraverse.cpp -o "$yard/SmokeTraverse"
"$yard/SmokeTraverse" "$yard/smoke-path.csv" > "$yard/smoke-walk.csv"
