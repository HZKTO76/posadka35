#!/usr/bin/env bash
# From unreal/ after preparing the same P35H, P35M and wardrobe as FirstReview.
set -euo pipefail
data=${1:?Usage: bash Tests/CafeReview.sh PosadkaData UtugData WardrobeData OUT}
utug=$2
wear=$3
out=$4
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
for name in CafeStart CafeFoley CafeCounter CafeStreet CafePose FirstFrame; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
        "Tests/$name.cpp" -o "$out/$name"
done
"$out/CafeCounter" > "$out/Counter.csv"
"$out/CafeStreet" > "$out/Street.txt"
"$out/CafeStart" "$out/cold.raw" "$out/warm.raw" "$out/running.raw" > "$out/Ignition.csv"
"$out/CafeFoley" "$out/intro.s16le" "$out/return.s16le" > "$out/Foley.csv"
"$out/CafePose" "$data" "$utug" "$wear" > "$out/Pose.csv"
python3 -B Tests/CafeRoute.py "$data" "$out"
bash Tests/FirstStage/run.sh "$out/stage"
bash Tests/Chapters.sh "$out/chapters"
if [[ ${RENDER:-0} == 1 ]]; then
    # Use a fresh directory so a previous branch cannot supply stale frames.
    video=$(mktemp -d "$out/cafe.XXXXXXXX")
    "${BPY:-python3}" -B Tests/FirstView.py "$data" "$utug" - "$video" "$wear" \
        --motion "$out/FirstFrame" --width 640 --samples 4 --scope --cafe --fps 12
    python3 -B Tests/CafeClip.py "$video" "$out/intro.s16le"
    echo "$video/TwoKnocks.mp4"
fi
