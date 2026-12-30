#!/usr/bin/env bash
# Из каталога unreal/. Сначала проверяем, что есть и маршрут, и его привязка к UE.
set -euo pipefail
out=${1:?Usage: bash Tests/WestStream.sh output-directory}
src=Source/Posadka35
for f in "$src"/Posadka{WestRoad.h,WestStream.cpp,Mode.cpp} Tests/WestStream.cpp; do
    [[ -f "$f" ]] || { echo "Run from unreal/ (missing $f)" >&2; exit 1; }
done
mkdir -p "$out"
sed '/^#include/d' "$src/PosadkaWestStream.cpp" > "$out/WestStream.inl"
sed -n '/^void APosadkaMode::Stream(/,/^}/p' "$src/PosadkaMode.cpp" |
    sed -n '/const double Gap =/,/^        if (bInRange)$/ { /if (bInRange)/!p; }' > "$out/WestTileLayers.inl"
grep -q 'bWestStream' "$out/WestTileLayers.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    -I"$src" -I"$out" Tests/WestStream.cpp -o "$out/WestStream"
"$out/WestStream" | tee "$out/west-stream.txt"
