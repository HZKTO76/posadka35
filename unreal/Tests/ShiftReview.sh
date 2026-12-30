#!/usr/bin/env bash
# Из unreal/. Включает путь через №25 и все предыдущие сценарии глав.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Shift}
utug=${3:-$data}
w="$out/shift"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/BulletinReview.sh "$data" "$out" "$utug"
cp "$out/bulletin/shift-world.csv" "$out/river/base/chapters/shift-runs.csv" "$w/"
CLIPS=0 bash Tests/ShiftSound.sh "$w"
for name in ShiftCast ShiftClearance ShiftMouth ShiftProps ShiftHud ShiftPaths; do
    "${cc[@]}" "Tests/$name.cpp" -o "$w/$name"
done
"$w/ShiftCast" "$data" "$utug" > "$w/shift-cast.csv"
"$w/ShiftClearance" "$data" "$utug" > "$w/shift-clearance.csv"
"$w/ShiftMouth" "$data" "$utug" > "$w/shift-mouth.csv"
"$w/ShiftHud"
"$w/ShiftPaths" > "$w/shift-paths.csv"
args=()
if [[ ${CLIPS:-0} == 1 ]]; then
    args=("$w")
    "$out/bulletin/BulletinCafe" "$w" > "$w/cafe.csv"
fi
"$w/ShiftProps" "${args[@]}" > "$w/shift-props.csv"
