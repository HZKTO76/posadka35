#!/usr/bin/env bash
# Из unreal/. Проверяем настоящий BankYardWorld на подменных объектах.
set -euo pipefail
out=${1:?Expected a temporary output directory}
src=Source/Posadka35
mkdir -p "$out"
sed '/^#include/d' "$src/PosadkaBankYardWorld.cpp" > "$out/BankYardWorld.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
    -I"$out" -I"$src" Tests/BankYardWorld.cpp -o "$out/BankYardWorld"
"$out/BankYardWorld" | tee "$out/bankyard-world.csv"
