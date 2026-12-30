#!/usr/bin/env bash
# Из unreal/. Вынесены ровно та же вставка DrawMap и та же проверка
# передачи ключей, что используются в свободной поездке.
set -euo pipefail
out=${1:?Usage: bash Tests/DawnDirections.sh output-directory}
src=Source/Posadka35
mkdir -p "$out"
sed '/^#include/d' "$src/PosadkaDawnHud.cpp" > "$out/DawnHud.inl"
sed -n '/^bool APosadkaMode::CanPassKey()/,/^}$/p' "$src/PosadkaDuo.cpp" > "$out/DawnJourney.inl"
sed '/^#include/d' "$src/PosadkaDawnMode.cpp" >> "$out/DawnJourney.inl"
sed -n '/^FVector2D EastSouth(/,/^}$/p' "$src/PosadkaHud.cpp" > "$out/DawnAxes.inl"
sed -n '/^    const float Right = W-338/p
/^    const FVector2D Extent = Bounds.GetSize()/,/^    auto Project = /p
/^    if (Mode.bChapters .*Mode.Motel.Trip.Route ||/,/^    }$/p' "$src/PosadkaHud.cpp" > "$out/DawnMap.inl"
sed -n '/^#define TEXT/,/^}$/p' Tests/ChapterHud.cpp > "$out/DawnText.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    -I"$src" -I"$out" Tests/DawnDirections.cpp -o "$out/DawnDirections"
"$out/DawnDirections" | tee "$out/dawn-directions.csv"
