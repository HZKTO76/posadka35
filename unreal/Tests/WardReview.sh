#!/usr/bin/env bash
# Из unreal/ после восстановления PosadkaData и музыки. CLIPS=1 пишет также AAC.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Ward}
utug=${3:-$data}
w="$out/ward"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG)
CLIPS=0 bash Tests/SmokeReview.sh "$data" "$out" "$utug"
cp "$out/river/base/chapters/ward-runs.csv" "$out/river/world/ward-world.csv" "$w/"
bash Tests/WardCamera.sh "$w"
bash Tests/WardSound.sh "$w"
"${cc[@]}" Tests/WardMotion.cpp -o "$w/WardMotion"
"$w/WardMotion" > "$w/ward-motion.txt"
"${cc[@]}" Tests/WardPose.cpp -o "$w/WardPose"
"${cc[@]}" Tests/WardPush.cpp -o "$w/WardPush"
"$w/WardPose" "$data" > "$w/ward-pose.csv"
"$w/WardPush" "$data" "$utug" > "$w/ward-push.csv"
python3 -B Tests/WardRoute.py "$data" "$w" --ground "$out/TrafficGround"
