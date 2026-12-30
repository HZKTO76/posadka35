#!/usr/bin/env bash
# Из unreal/. Реальные StopBeacon и UpdateDitchWorld, интерфейсы UE заменяет тест.
set -euo pipefail
out=${1:?Expected a temporary output directory}
src=Source/Posadka35
mkdir -p "$out"
sed '/^#include/d' "$src/PosadkaDitchWorld.cpp" > "$out/DitchWorld.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
    -I"$out" -I"$src" Tests/DitchWorld.cpp -o "$out/DitchWorld"
"$out/DitchWorld"
