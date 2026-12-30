#!/usr/bin/env bash
# Из unreal/ после RestoreData. Требуется C++20, Python, NumPy и Pillow.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Beat}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG)
src=Source/Posadka35
sed '/^#include/d' "$src/PosadkaBeatRider.cpp" > "$out/BeatRider.inl"
"${cc[@]}" -I"$src" -I"$out" Tests/BeatRider.cpp -o "$out/BeatRider"
"$out/BeatRider"
"${cc[@]}" Tests/BeatPose.cpp -o "$out/BeatPose"
"$out/BeatPose" "$data" "${3:-$data}" "$out"
"${cc[@]}" Tests/Gurney.cpp -o "$out/Gurney"
"$out/Gurney" "$out" > "$out/gurney.csv"
bash Tests/BeatSound.sh "$data" "$out/sound"
"${cc[@]}" Tests/TrafficGround.cpp -o "$out/TrafficGround"
python3 -B Tests/BeatRoute.py "$data" "$out" --ground "$out/TrafficGround"
P35_BEAT_PATH="$out/beat-path.csv" CLIPS=0 bash Tests/RiverReview.sh "$data" "$out/river"
cp "$out/river/base/chapters"/beat-{runs,trip}.csv "$out/"
