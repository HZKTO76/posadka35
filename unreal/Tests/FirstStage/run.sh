#!/usr/bin/env bash
# From unreal/. Usage: bash Tests/FirstStage/run.sh <temporary output directory>
set -euo pipefail
out=${1:?Expected a temporary directory}
base=$(dirname "$0")
src=Source/Posadka35
mkdir -p "$out"
# Include all complete methods for both takes and their shared stage. Only engine headers are replaced.
sed '/^#include/d' "$src/PosadkaFirstStage.cpp" > "$out/FirstStage.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
    -I"$out" -I"$src" "$base/Mimic.cpp" -o "$out/stage"
"$out/stage" | tee "$out/stage.csv"
