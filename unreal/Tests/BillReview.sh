#!/usr/bin/env bash
# Из unreal/. Включает путь через №26 и все предыдущие сценарии глав.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Bill}
utug=${3:-$data}
w="$out/bill"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/ShiftReview.sh "$data" "$out" "$utug"
cp "$out/bulletin/bill-world.csv" "$out/river/base/chapters/bill-runs.csv" "$w/"
CLIPS=0 bash Tests/BillSound.sh "$w"
for name in BillCast BillRoom BillCart BillHud BillPassage; do
    "${cc[@]}" "Tests/$name.cpp" -o "$w/$name"
done
args=()
if [[ ${CLIPS:-0} == 1 ]]; then
    args=("$w")
fi
"$w/BillCast" "$data" "$utug" "${args[@]}" > "$w/bill-cast.csv"
"$w/BillRoom" "${args[@]}" > "$w/bill-room.csv"
"$w/BillCart" "${args[@]}" > "$w/bill-cart.csv"
"$w/BillPassage" > "$w/bill-passage.csv"
"$w/BillHud"
for door in 1 2; do
    for flag in "" "--miss"; do
        replay=("$door")
        if [[ -n $flag ]]; then replay+=("$flag"); fi
        "$w/BillHud" --frames "${replay[@]}" > /dev/null
        "$w/BillHud" --audio "${replay[@]}" > /dev/null
    done
done
python3 -B Tests/BillRates.py "$w"
