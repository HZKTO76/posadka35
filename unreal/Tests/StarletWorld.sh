#!/usr/bin/env bash
# Из unreal/. Проверка сцены мотеля с реальными данными и заглушками объектов UE.
set -euo pipefail
out=${1:?Usage: bash Tests/StarletWorld.sh output-directory}
src=Source/Posadka35
mkdir -p "$out"
sed '/^#include/d' "$src/PosadkaStarletWorld.cpp" > "$out/StarletWorld.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    -I"$src" -I"$out" Tests/StarletWorld.cpp -o "$out/StarletWorld"
"$out/StarletWorld" | tee "$out/starlet-world.csv"
"$out/StarletWorld" --dawn | tee "$out/dawn-world.csv"
"$out/StarletWorld" --steps | tee "$out/steps-world.csv"
