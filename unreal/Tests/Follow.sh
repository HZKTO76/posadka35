#!/usr/bin/env bash
# Run from unreal/ with the baked P35H files. Final comparison poses use 60 Hz.
set -euo pipefail
out=${1:?Usage: bash Tests/Follow.sh results [PosadkaData [UtugData]]}
data=${2:-Content/PosadkaData}
witness=${3:-"$data"}
mkdir -p "$out"
for test in FollowAdapter WalkerPair DuoSave; do bash "Tests/$test/run.sh" "$out/$test"; done
read -ra opts <<< "${FLAGS:--O2}"
for test in Footing FollowObstacles WalkTalk Handoff Story StoryLines StoryLens StoryBrake StoryTraffic StoryCue KrosCue Follow FollowPose; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
        "Tests/$test.cpp" -o "$out/$test"
    if [[ $test != Follow && $test != FollowPose ]]; then
        "$out/$test" > "$out/$test.txt"
        tail -n 2 "$out/$test.txt"
    fi
done
"$out/Story" --points | python3 -B Tests/StoryWorld.py "$data/runtime/world.json" > "$out/points.csv"
for hz in 30 120 60; do
    "$out/Follow" "$hz" > "$out/path$hz.csv"
    "$out/FollowPose" "$data" "$out/path$hz.csv" "$out" 1.5 7.5 "$witness" | tee "$out/metrics$hz.txt"
    cp "$out/Footfall.csv" "$out/Footfall$hz.csv"
done
