#!/usr/bin/env bash
# From unreal/. Only UE interfaces are replaced in this stage test.
set -euo pipefail
out=${1:?Expected a temporary output directory}
src=Source/Posadka35
mkdir -p "$out"
sed '/^#include/d' "$src/PosadkaVerseStage.cpp" > "$out/VerseStage.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
    -I"$out" -I"$src" Tests/VerseStage.cpp -o "$out/VerseStage"
"$out/VerseStage"
