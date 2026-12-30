#!/usr/bin/env bash
# From unreal/. Same rigs for both versions, including the new Utug face.
set -euo pipefail
data=${1:?Usage: bash Tests/GarageReply.sh DATA UTUG_DATA OUT}
utug=${2:?Utug data}
out=${3:?Output directory}
mkdir -p "$out"
ref=$(mktemp -d "$out/reference.XXXXXXXX")
base=63e35a69f6069c7586af55a6d88a5132c2990f46
git -C .. archive "$base:unreal" Source/Posadka35 Tests/AttachedEyes.h | tar -x -C "$ref"
cp Tests/EmotionFrame.cpp "$ref/Tests/"
compile=("${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic -O2 -UNDEBUG)
"${compile[@]}" "$ref/Tests/EmotionFrame.cpp" -o "$out/before"
"${compile[@]}" Tests/EmotionFrame.cpp -o "$out/after"
for actor in utug hero; do
    rig=$utug
    if [[ $actor == hero ]]; then rig=$data; fi
    "${BPY:-python3}" -B Tests/EmotionView.py "$rig" "$out/after" "$out/$actor" \
        --role "$actor" --garage-previous "$out/before" --samples 16
done
