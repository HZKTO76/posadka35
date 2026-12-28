#!/usr/bin/env bash
# Из unreal/ после check_tyre_stamp.sh. Передать Saved/StampCheck.XXXXXX/after/flex.
set -euo pipefail
cd "$(dirname "$0")/.."
wheels=${1:?Укажите каталог 16 штатных боковин P35M}
mkdir -p Saved
q=$(mktemp -d Saved/CutBudget.XXXXXX)
echo "$q"
flags=(-std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -pedantic -ISource/Posadka35 -I"$q")
if [[ ${SANITIZE:-0} == 1 ]]; then
    flags+=(-O1 -g1 -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all)
fi
git show 95c4fb9f374a3b1a4e9b27540a2dcb7f39441a8c:unreal/Source/Posadka35/PosadkaTyreCut.h |
    sed 's/namespace PosadkaTyres::Cut/namespace PosadkaTyres::Before/' > "$q/CutBefore.h"
"${CXX:-g++}" "${flags[@]}" Tests/CutEquivalence.cpp -o "$q/Exact"
"$q/Exact" "$wheels"
"${CXX:-g++}" "${flags[@]}" Tests/CutBudget.cpp -o "$q/Bench"
for profile in samara niva_trail steel lanos alloy vaz2112 tico m150; do
    "$q/Bench" "$wheels" "$profile" 2 > "$q/$profile.csv"
    test "$(wc -l < "$q/$profile.csv")" = 97
done
echo "CutBudget OK   $q"
