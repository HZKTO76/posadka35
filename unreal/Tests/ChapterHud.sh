#!/usr/bin/env bash
# From unreal/. Extract the actual C++ HUD and character gate, outside UE.
set -euo pipefail
out=${1:?Usage: bash Tests/ChapterHud.sh output-directory}
src=Source/Posadka35
mkdir -p "$out"
{
    sed -n '/^bool APosadkaMode::ChapterRole() const/,/^}/p' "$src/PosadkaChapterMode.cpp"
    sed '/^#include/d' "$src/PosadkaChapterHud.cpp" "$src/PosadkaCafeHud.cpp" "$src/PosadkaDebtHud.cpp" "$src/PosadkaFreightHud.cpp" "$src/PosadkaDitchHud.cpp" "$src/PosadkaGateHud.cpp" "$src/PosadkaGarageTakeHud.cpp" "$src/PosadkaBoxHud.cpp" "$src/PosadkaRowHud.cpp" "$src/PosadkaRiverHud.cpp" "$src/PosadkaBeatHud.cpp" "$src/PosadkaSmokeHud.cpp" "$src/PosadkaWardHud.cpp" "$src/PosadkaWestHud.cpp" "$src/PosadkaStarletHud.cpp" "$src/PosadkaStepsHud.cpp" "$src/PosadkaDelightsHud.cpp"
} > "$out/ChapterHud.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    -I"$out" -I"$src" Tests/ChapterHud.cpp -o "$out/check"
"$out/check" "$out/DebtPanel.svg" "$out/Lifebuoy.svg" "$out/Offer.svg" "$out/Bend.svg" "$out/GarageTake.svg"
