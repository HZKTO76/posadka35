#!/usr/bin/env bash
# Из unreal/. Заглушки объектов UE, настоящие методы режима, фазы и сетки.
set -euo pipefail
out=${1:?Usage: bash Tests/FairWorld.sh output-directory}
mkdir -p "$out"
src=Source/Posadka35
sed '/^#include/d' "$src/PosadkaFairWorld.cpp" > "$out/FairWorld.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    -I"$src" -I"$out" Tests/FairWorld.cpp -o "$out/FairWorld"
"$out/FairWorld"
