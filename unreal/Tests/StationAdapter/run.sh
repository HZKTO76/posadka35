#!/usr/bin/env bash
# From unreal/. Only StationPlate uses the stand-ins, the lens and slot are real.
set -euo pipefail
out=${1:?Usage: bash Tests/StationAdapter/run.sh output-directory}
src=Source/Posadka35
mkdir -p "$out"
sed -n '/^FVector APosadkaMode::StationEye(/,/^}/p; /^PosadkaStory::NumberView APosadkaMode::StationPlate() const$/,/^}/p' \
    "$src/PosadkaStation.cpp" > "$out/StationPlate.inl"
test "$(grep -c '^}' "$out/StationPlate.inl")" -eq 2
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    -I"$out" -I"$src" Tests/StationAdapter/Check.cpp -o "$out/adapter"
"$out/adapter"
