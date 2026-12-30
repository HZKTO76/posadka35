#!/usr/bin/env bash
# From unreal/. Keep the real placement, suspension, traffic lookup and light updates.
set -euo pipefail
out=${1:?Expected a temporary output directory}
src=Source/Posadka35
mkdir -p "$out"
{
    sed -n '/^bool APosadkaCivilCar::SetPanels(/,$p' "$src/PosadkaCivilCar.cpp"
    sed -n '/^PosadkaTraffic::Pose\* APosadkaMode::TrafficCar(/,/^}/p' "$src/PosadkaFlow.cpp"
    sed -n '/^PosadkaTraffic::Pose\* APosadkaMode::PatrolCar(/,/^}/p' "$src/PosadkaPursuit.cpp"
    sed '/^#include/d' "$src/PosadkaDitchCar.cpp"
} > "$out/DitchCar.inl"
read -ra opts <<< "${FLAGS:--O1}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
    -I"$out" -I"$src" Tests/DitchCar.cpp -o "$out/DitchCar"
"$out/DitchCar"
