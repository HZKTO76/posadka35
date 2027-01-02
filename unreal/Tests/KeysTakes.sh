#!/usr/bin/env bash
# Из unreal/ — bash Tests/KeysTakes.sh Content/PosadkaStory/Voices/Keys Saved/Keys
set -euo pipefail
keys=${1:?Content/PosadkaStory/Voices/Keys}
out=${2:?Saved/Keys}
mkdir -p "$out"
python3 -B Tests/KeysTakes.py
src=Source/Posadka35
sed '/^#include/d' "$src/PosadkaKeysLines.cpp" > "$out/KeysLoader.inl"
"${CXX:-c++}" -std=c++20 -O1 -UNDEBUG -Wall -Wextra -Werror -Wshadow -pedantic -I"$src" -I"$out" \
    Tests/KeysTakes.cpp -o "$out/KeysTakes"
"$out/KeysTakes" "$keys" "$out/encore-gain.csv" > "$out/keys-takes.csv"
