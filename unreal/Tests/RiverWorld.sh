#!/usr/bin/env bash
# Из unreal/. Реальные методы режима, данные геометрии и позы, компоненты вместо UE.
set -euo pipefail
out=${1:?Expected a temporary directory}
src=Source/Posadka35
mkdir -p "$out"
sed '/^#include/d' "$src/PosadkaRiverWorld.cpp" "$src/PosadkaSmokeWorld.cpp" "$src/PosadkaWardWorld.cpp" > "$out/RiverWorld.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    -I"$src" -I"$out" Tests/RiverWorld.cpp -o "$out/RiverWorld"
"$out/RiverWorld" "$out/ward-world.csv" | tee "$out/river-world.csv"
