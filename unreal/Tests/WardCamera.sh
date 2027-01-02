#!/usr/bin/env bash
# Из unreal/. Адаптер трансформа, выдачи кадра и видимости поверх кода UE.
set -euo pipefail
out=${1:?Usage: bash Tests/WardCamera.sh output-directory}
src=Source/Posadka35
mkdir -p "$out"
{
    sed -n '/^void APosadkaMode::UpdateWardWorld()/,/^}/p; /^void APosadkaMode::PoseWard()/,/^}/p' "$src/PosadkaWardWorld.cpp"
    sed '/^#include/d' "$src/PosadkaWardCamera.cpp"
} > "$out/WardCamera.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    -I"$src" -I"$out" Tests/WardCamera.cpp -o "$out/WardCamera"
"$out/WardCamera" | tee "$out/ward-camera.csv"
