#!/usr/bin/env bash
# Из unreal/. Заменяем сцену, оставляя реальный код камеры и движения по маршруту.
set -euo pipefail
out=${1:?Usage: bash Tests/WestCamera.sh output-directory}
src=Source/Posadka35
mkdir -p "$out"
sed '/^#include/d' "$src/PosadkaWestCamera.cpp" > "$out/WestCamera.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    -I"$src" -I"$out" Tests/WestCamera.cpp -o "$out/WestCamera"
"$out/WestCamera" | tee "$out/west-camera.csv"
