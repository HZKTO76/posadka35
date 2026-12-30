#!/usr/bin/env bash
# From unreal/ after RestoreData. Optional third argument contains torp_0.p35.
set -euo pipefail
out=${1:?Usage: bash Tests/Station.sh output [PosadkaData [panels]]}
data=${2:-Content/PosadkaData}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
for t in StationRun StationTraffic TaxiSign; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
        "Tests/$t.cpp" -o "$out/$t"
done
"$out/StationRun" "$data/runtime/traffic.bin" > "$out/road.csv"
"$out/StationTraffic" "$data/runtime/traffic.bin" > "$out/traffic.csv"
roof=()
if [[ -n ${3:-} ]]; then roof+=("$3/torp_0.p35"); fi
"$out/TaxiSign" "$out/taxi.p35" "${roof[@]}" > "$out/sign.txt"
bash Tests/StationAdapter/run.sh "$out/adapter"
python3 -B Tests/StationRoad.py "$data" --summary > "$out/surface.txt" 2>&1
cat "$out/sign.txt" "$out/surface.txt"
