#!/usr/bin/env bash
# From unreal/ after Prepare.ps1. Requires git, a C++20 compiler, bpy 4.3 and FFmpeg.
set -euo pipefail
data=${1:?Usage: bash Tests/SpeechReview.sh DATA UTUG_DATA OUTPUT}
utug=$2
out=$3
base=59f1426dd4ef8647b53820f58c9524608afba87c
mkdir -p "$out"
ref=$(mktemp -d "$out/reference.XXXXXXXX")
git -C .. archive "$base:unreal" Source/Posadka35 Tests/EmotionFrame.cpp | tar -x -C "$ref"
cp Tests/SpeechFrame.cpp "$ref/Tests/"
compile=("${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic -O2 -UNDEBUG)
"${compile[@]}" -DP35_REFERENCE "$ref/Tests/SpeechFrame.cpp" -o "$out/before"
"${compile[@]}" "$ref/Tests/EmotionFrame.cpp" -o "$out/old-portrait"
"${compile[@]}" Tests/SpeechFrame.cpp -o "$out/after"
"${compile[@]}" Tests/EmotionFrame.cpp -o "$out/portrait"
"${BPY:-python3}" -B Tests/SpeechView.py "$data" "$utug" "$out/before" "$out/speech" --after "$out/after" --samples 20
for actor in utug hero; do
    rig=$utug
    if [[ $actor == hero ]]; then rig=$data; fi
    "${BPY:-python3}" -B Tests/EmotionView.py "$rig" "$out/portrait" "$out/$actor" \
        --role "$actor" --previous "$out/old-portrait" --samples 16
done
