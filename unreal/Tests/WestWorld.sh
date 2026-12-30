#!/usr/bin/env bash
# Из unreal/. Реальная сцена, контроллер и данные мешей. Движок заменён стендом.
set -euo pipefail
out=${1:?Usage: bash Tests/WestWorld.sh output-directory}
src=Source/Posadka35
mkdir -p "$out"
sed '/^#include/d' "$src/PosadkaWestMode.cpp" "$src/PosadkaWestWorld.cpp" "$src/PosadkaWestSignals.cpp" > "$out/WestWorld.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    -I"$out" -I"$src" Tests/WestWorld.cpp -o "$out/WestWorld"
"$out/WestWorld" | tee "$out/west-world.csv"
