#!/usr/bin/env bash
# Из unreal/. Проверяем настоящий BoxWorld, подменяя вызовы движка.
set -euo pipefail
out=${1:?Expected a temporary output directory}
src=Source/Posadka35
mkdir -p "$out"
sed '/^#include/d' "$src/PosadkaBoxWorld.cpp" > "$out/BoxWorld.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
    -I"$out" -I"$src" Tests/BoxWorld.cpp -o "$out/BoxWorld"
"$out/BoxWorld" | tee "$out/box-world.csv"
