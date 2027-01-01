#!/usr/bin/env bash
# Из unreal/. Для полного прогона нужны обе модели P35H и данные Читырки.
set -euo pipefail
out=${1:?bash Tests/TwoYears.sh Saved/TwoYears [PosadkaData] [utug] [--local]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mkdir -p "$out"/{scene,audio,car}
flags=(-std=c++20 -pipe -O1 -Wall -Wextra -Werror -pedantic -UNDEBUG -ISource/Posadka35)
for name in Path Sound Set Pose Lens; do
    args=()
    case $name in
        Sound) args=("$out/audio");;
        Pose|Lens) args=("$data" "$utug");;
    esac
    "${CXX:-c++}" "${flags[@]}" -Wshadow "Tests/TwoYears$name.cpp" -o "$out/TwoYears$name"
    "$out/TwoYears$name" "${args[@]}" > "$out/two-years-${name,,}.csv"
done
"${CXX:-c++}" "${flags[@]}" Tests/SpotBrake.cpp -o "$out/car/SpotBrake"
"$out/car/SpotBrake" "$data" "$out/car" --torp > "$out/car/brakes.csv"
"${CXX:-c++}" "${flags[@]}" -Wshadow Tests/WaveExport.cpp -o "$out/WaveExport"
"$out/WaveExport" "$data" "$utug" "$out/scene" 7 893 1 years > "$out/years-marks.txt"
if [[ ${4:-} != --local ]]; then
    bash Tests/ChapterUnity.sh
    bash Tests/StarletWorld.sh "$out/world" --summit
    bash Tests/DawnDirections.sh "$out/screen" Summit
    bash Tests/Cross.sh "$out" "$data" "$utug"
fi
