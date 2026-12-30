#!/usr/bin/env bash
# Из unreal/ после восстановления карты и музыки. Временные профили в OUT.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/River}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG)
bash Tests/RiverSound.sh "$out/sound"
bash Tests/RiverWorld.sh "$out/world"
"${cc[@]}" Tests/Stranded.cpp -o "$out/Stranded"
"${cc[@]}" Tests/RiverProps.cpp -o "$out/Props"
"$out/Stranded" "$out" > "$out/bus.csv"
"$out/Props" "$out" > "$out/props.csv"
bash Tests/ReunionAdapter/run.sh "$out/reunion"
bash Tests/WalkerPair/run.sh "$out/walk"
CLIPS=0 bash Tests/DebtReview.sh "$data" "$out/base"
cp "$out/base/chapters/river-frames.csv" "$out/"
python3 -B Tests/RiverRoute.py "$data" "$out" --ground "$out/base/TrafficGround"
python3 -B Tests/RiverClip.py "$out" --check
