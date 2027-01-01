#!/usr/bin/env bash
# Из unreal/. Проверка третьего выхода со стороны башни.
set -euo pipefail
out=${1:?bash Tests/Third.sh results [PosadkaData] [UtugBake] [--tape]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mkdir -p "$out"/third/{scene,audio}
cc=("${CXX:-c++}" -std=c++20 -pipe -O1 -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
for name in TapePath TapeSound TapeMotion BogMonitor SummitLines; do
    args=()
    if [[ "$name" == TapeSound ]]; then args=("$out/third/audio"); fi
    "${cc[@]}" "Tests/$name.cpp" -o "$out/third/$name"
    "$out/third/$name" "${args[@]}" > "$out/third/$name.csv"
    echo "$name OK"
done
"${cc[@]}" -O0 Tests/TapeExport.cpp -o "$out/third/TapeExport"
for cue in 49 50 51; do
    "$out/third/TapeExport" "$out/third/scene" "$cue" 720 > "$out/third/end$cue.txt"
done
if [[ ${4:-} == --tape ]]; then exit 0; fi
bash Tests/Stairs.sh "$out/new" "$data" "$utug" --local
for name in TermsPose SurfPose RushPose ApartPose; do
    "${cc[@]}" -O2 "Tests/$name.cpp" -o "$out/new/$name"
    "$out/new/$name" "$data" "$utug" > "$out/new/$name.csv"
done
bash Tests/DawnDirections.sh "$out/screen" Summit
bash Tests/StarletWorld.sh "$out/world" --summit
