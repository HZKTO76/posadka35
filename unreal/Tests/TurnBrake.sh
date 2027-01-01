#!/usr/bin/env bash
# Из unreal/ после подготовки P35H и P35G. Сравнение двух версий на одном маршруте.
set -euo pipefail
out=${1:?bash Tests/TurnBrake.sh output [PosadkaData [UtugData [--video]]]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
base=83ed13f35d0a78d9418f438e3ef480ce263bfe84
src=Source/Posadka35
mkdir -p "$out/before" "$out/after"
for file in PosadkaPlant.h PosadkaLocomotion.h; do
    git show "$base:unreal/$src/$file" > "$out/before/$file"
done
read -ra flags <<< "${FLAGS:--O2 -pipe}"
for version in before after; do
    dest="$out/$version"
    includes=()
    args=()
    if [[ $version == before ]]; then
        includes=(-I"$dest")
        args=(--baseline)
    fi
    for test in PivotPaths RunTurns; do
        "${CXX:-c++}" -std=c++20 "${flags[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG \
            "${includes[@]}" -I"$src" "Tests/$test.cpp" -o "$dest/$test"
    done
    "$dest/PivotPaths" "$data" "$utug" > "$dest/PivotPaths.csv"
    "$dest/RunTurns" "$data" "$utug" "$dest/switch.bin" "${args[@]}" > "$dest/RunTurns.csv"
done
python3 -B Tests/PivotCompare.py "$out/before/PivotPaths.csv" "$out/after/PivotPaths.csv" > "$out/Compare.csv"
cat "$out/Compare.csv"
if [[ ${4:-} == --video ]]; then
    "${P35_BPY:-python3}" Tests/PivotView.py "$data" "$out/before/switch.bin" "$out/after/switch.bin" "$out/view" --switch
fi
