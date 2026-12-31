#!/usr/bin/env bash
# Из unreal/. Маршрут от №45, живой разговор №46 и возврат к старой читке.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Siding}
utug=${3:-$data}
bash Tests/SpareReview.sh "$data" "$out" "$utug"
cp "$out/chapters/siding-runs.csv" "$out/"
bash Tests/DawnDirections.sh "$out" Siding
read -ra flags <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${flags[@]}" -Wall -Wextra -Werror -pedantic -UNDEBUG -ISource/Posadka35)
"${cc[@]}" -Wshadow Tests/SidingSound.cpp -o "$out/SidingSound"
"$out/SidingSound" > "$out/siding-sound.csv"
"${cc[@]}" Tests/TrafficGround.cpp -o "$out/TrafficGround"
python3 -B Tests/SidingRoad.py "$data" "$out" --ground "$out/TrafficGround"
python3 -B Tests/SidingMap.py "$out"
