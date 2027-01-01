#!/usr/bin/env bash
# Из unreal/ после подготовки моделей обоих героев. Старые файлы остаются в Saved.
set -euo pipefail
out=${1:?bash Tests/RailGrip.sh output [PosadkaData [UtugData [--image]]]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
cc=("${CXX:-c++}" -std=c++20 -O1 -pipe -UNDEBUG -Wall -Wextra -Wshadow -Werror -pedantic)
mkdir -p "$out"
for test in RailGrip SurfPose; do
    "${cc[@]}" -I Source/Posadka35 "Tests/$test.cpp" -o "$out/$test"
done
"$out/RailGrip" "$data" "$utug" --baseline > "$out/RailBefore.csv"
"$out/RailGrip" "$data" "$utug" > "$out/RailAfter.csv"
"$out/SurfPose" "$data" "$utug" > "$out/SurfPose.csv"
echo "RailGrip + SurfPose OK"
if [[ ${4:-} == --image ]]; then
    rev=1c0891161ac1be8597750858dd8df7bd3421d534
    old="$out/$rev"
    mkdir -p "$old/Source/Posadka35" "$old/Tests"
    git -C .. archive "$rev:unreal/Source/Posadka35" -- '*.h' '*.inl' | tar -xf - -C "$old/Source/Posadka35"
    git -C .. archive "$rev:unreal/Tests" -- '*.h' 'WaveExport.cpp' | tar -xf - -C "$old/Tests"
    "${cc[@]}" -I "$old/Source/Posadka35" "$old/Tests/WaveExport.cpp" -o "$out/before"
    "${cc[@]}" -I Source/Posadka35 Tests/WaveExport.cpp -o "$out/after"
    export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
    "${P35_BPY:-python3}" Tests/RailView.py "$data" "$utug" "$out/view" "$out/before" "$out/after"
    echo "$out/view/Rail.jpg"
fi
