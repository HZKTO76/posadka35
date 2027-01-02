#!/usr/bin/env bash
# Run from unreal/. Compile the actual mode tick and the free rider update.
set -euo pipefail
out=${1:?Usage: bash Tests/FreeRider/run.sh output-directory}
src=Source/Posadka35
base=Tests/FreeRider
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
{
    echo '#include "Mimic.h"'
    sed '/^#include/d' "$src/PosadkaFreeRider.cpp"
    sed -n '/^void APosadkaMode::Tick(float DeltaSeconds)/,/^}/p' "$src/PosadkaMode.cpp"
    echo '#include "Check.inl"'
} | "${CXX:-c++}" -x c++ -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic -pipe "${opts[@]}" -UNDEBUG \
    -I"$base" -I"$src" - "$src/PosadkaRoadFace.cpp" -o "$out/rider"
"$out/rider"
