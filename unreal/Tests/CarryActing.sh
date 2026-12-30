#!/usr/bin/env bash
# Из unreal/ после Tests/Carry.sh. Используем неизменённые методы FKrosPortrait.
set -euo pipefail
if [[ $# != 2 && $# != 3 ]]; then
    echo "Usage: bash Tests/CarryActing.sh CARRY_RESULTS OUT [capture_second]" >&2
    exit 2
fi
out=$2
mkdir -p "$out"
src=Source/Posadka35
{
    sed '/^#/d' "$src/PosadkaRigStreams.h"
    sed -n '/^FVector KrosVector(/p; /^struct FKrosPortrait$/,/^};$/p' "$src/PosadkaKros.cpp"
} > "$out/KrosPortrait.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    -I"$out" -I"$src" Tests/CarryActing.cpp -o "$out/acting"
"$out/acting" "$@" | tee "$out/acting.csv"
