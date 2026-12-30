#!/usr/bin/env bash
# From unreal/ after Prepare.ps1 or the corresponding character bakes.
set -euo pipefail
out=${1:?Usage: bash Tests/Duo.sh results [PosadkaData [UtugData]]}
data=${2:-Content/PosadkaData}
witness=${3:-"$data"}
mkdir -p "$out"
bash Tests/WalkerPair/run.sh "$out/walk"
bash Tests/DuoSave/run.sh "$out/save"
read -ra opts <<< "${FLAGS:--O2}"
for test in Handoff Story StoryLines StoryLens StoryBrake StoryTraffic StoryCue KrosCue DuoPose; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
        "Tests/$test.cpp" -o "$out/$test"
    args=()
    if [[ $test == DuoPose ]]; then args=("$data" "$out" "$witness"); fi
    "$out/$test" "${args[@]}" > "$out/$test.txt"
    tail -n 1 "$out/$test.txt"
done
"$out/Story" --points | python3 -B Tests/StoryWorld.py "$data/runtime/world.json" > "$out/points.csv"
