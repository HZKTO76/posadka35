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
# Фаски теперь уточняются в более широкой области. Проверяем точность
# оптимизации на исходных размерах, оставляя эталон 95c4fb9 неизменным.
# Текущий профиль используется в замере ниже и в check_torn_contact.sh.
echo "Exact comparison at original subdivision margins"
git show 95c4fb9f374a3b1a4e9b27540a2dcb7f39441a8c:unreal/Source/Posadka35/PosadkaTyreCut.h |
    sed 's/namespace PosadkaTyres::Cut/namespace PosadkaTyres::Before/' > "$q/CutBefore.h"
mkdir -p "$q/Tests" "$q/Source/Posadka35"
cp Tests/{CutStock.h,CutEquivalence.cpp} "$q/Tests/"
sed -e 's/ShortWall(Shallow(Stock,F))/ShortWall(false)/' \
    -e 's/PrintMargin=.80,TipMargin=.42,TipInset=.02/PrintMargin=.6,TipMargin=CurlWidth,TipInset=0./' \
    Source/Posadka35/PosadkaTyreCut.h > "$q/Source/Posadka35/PosadkaTyreCut.h"
grep -q 'ShortWall(false)' "$q/Source/Posadka35/PosadkaTyreCut.h"
grep -q 'TipInset=0\.' "$q/Source/Posadka35/PosadkaTyreCut.h"
"${CXX:-g++}" "${flags[@]}" -ITests "$q/Tests/CutEquivalence.cpp" -o "$q/Exact"
"$q/Exact" "$wheels"
echo "Measuring the current production cut"
"${CXX:-g++}" "${flags[@]}" Tests/CutBudget.cpp -o "$q/Bench"
for profile in samara niva_trail steel lanos alloy vaz2112 tico m150; do
    "$q/Bench" "$wheels" "$profile" 2 > "$q/$profile.csv"
    test "$(wc -l < "$q/$profile.csv")" = 97
done
echo "CutBudget OK   $q"
