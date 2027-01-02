#!/usr/bin/env bash
# Из unreal/ — bash Tests/RiverShot.sh
set -euo pipefail
src=Source/Posadka35
out=$(mktemp -d "${TMPDIR:-/tmp}/RiverShot.XXXXXXXX")
trap 'rm -f "$out/RiverShot.inl" "$out/check" && rmdir "$out"' EXIT
{
    sed -n '/^bool APosadkaMode::TickRiver(/,/^}/p' "$src/PosadkaRiverMode.cpp"
    sed -n '/^void APosadkaMode::PoseRiver(/,/^}/p' "$src/PosadkaRiverWorld.cpp"
    sed -n '/^bool APosadkaWalker::RiverCamera(/,/^}/p' "$src/PosadkaRiverCamera.cpp"
    sed -n '/^bool APosadkaWalker::YardCamera(/,/^}/p' "$src/PosadkaSmokeCamera.cpp"
    # Правило возврата после предметного кадра в обычный вид от плеча.
    echo 'void APosadkaWalker::Shoulder(FVector Offset,double ArmFraction) {'
    sed -n '/^void APosadkaWalker::CalcCamera(/,/^}/ { /const bool bShow = Offset.Size()/,/else if (Hero->IsVisible())/p; }' "$src/PosadkaWalker.cpp"
    echo '}'
} > "$out/RiverShot.inl"
"${CXX:-g++}" -std=c++20 -Os -pipe -s -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG \
    -I"$src" -I"$out" Tests/RiverShot.cpp -o "$out/check"
"$out/check"
